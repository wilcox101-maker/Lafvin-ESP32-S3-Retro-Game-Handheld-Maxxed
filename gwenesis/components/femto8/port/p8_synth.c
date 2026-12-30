// PICO-8's sound: 64 sound effects of 32 notes and 64 music patterns, read from the cart's memory
// while they play, on four channels. All integer arithmetic, at PICO-8's own 22050 Hz.
//
// Written for this port, because femto8's own sound has no phaser, loops, instruments or filters.
// Where the behaviour comes from: the PICO-8 manual (sfx, music, stat, SFX instruments, effects) and
// the memory map at pico-8.fandom.com (note bits, filter bits, 0x5f40 to 0x5f43). The wave shapes and
// the tick of 183 samples are the figures the PICO-8 community has published from measurements, best
// known from zepto8. Filters (noiz, buzz, detune, reverb, dampen) are approximations by ear of what the
// manual describes; nothing here was compared with a recording of PICO-8 itself.
//
// Copyright (C) 2026 wilcox101-maker. Licence: MIT, as femto8's own (../LICENSE).
#include <rg_system.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "p8_audio.h"
#include "p8_emu.h"

#define RATE         SAMPLE_RATE
#define TICK         183        // samples; a note lasts this times the SFX's speed
#define NOTES        32
#define STEP         16         // pitch and volume are worked out once per this many samples
#define KEYS         128
#define PCM_SIZE     2048
#define PCM_REPEAT   4          // 5512 Hz
#define REVERB_SIZE  (TICK * 4)

enum { FX_NONE, FX_SLIDE, FX_VIBRATO, FX_DROP, FX_FADE_IN, FX_FADE_OUT, FX_ARP_FAST, FX_ARP_SLOW };

// One run through an SFX: a channel's effect, a channel's music, or the instrument of a note
typedef struct
{
    int sfx;                    // -1: silent
    int note, pos;              // which note, how many samples into it
    int notes_left;             // counts down when sfx() was given a length, else -1
    bool released;              // sfx(-2): leave the loop
    int prev_key, prev_vol;     // of the note before, for slides (key and volume in 1/256)
    int32_t age;                // samples since the start
} run_t;

typedef struct
{
    run_t run, instrument;
    int instrument_of;          // the SFX the instrument is, or -1
    uint32_t phase, phase2;
    int32_t noise;
    int gain;                   // the volume the last step ended on, so that there are no clicks
    int shape, filters;         // what sounded last, for the same reason
    uint32_t step, step2;
} voice_t;

typedef struct
{
    voice_t effect, music;      // music goes on unheard while an effect plays on its channel
    int32_t low;                // dampen
    int16_t reverb[REVERB_SIZE];
    int reverb_at;
} channel_t;

static channel_t channels[CHANNEL_COUNT];
static uint32_t key_step[KEYS + 1];     // how far the phase moves in a sample, for each key
static rg_mutex_t *lock;
static bool held;
static uint32_t random_state = 0x1234567;

static struct
{
    int pattern;                // -1: none
    int length, pos;            // of the pattern, in samples
    int played;                 // stat(55)
    int reserved;               // channels that sfx() may not pick by itself
    int32_t fade, fade_step;    // 0 to 1 << 24, and its change per sample
} song = {.pattern = -1};

static uint8_t pcm[PCM_SIZE];
static int pcm_read, pcm_count, pcm_repeat;
static int32_t pcm_low;

// ------------------------------------------------------------------ the cart's memory

static const uint8_t *sfx_data(int sfx) { return m_memory + MEMORY_SFX + 68 * (sfx & 63); }
static int sfx_speed(int sfx) { return RG_MAX(sfx_data(sfx)[65], 1); }

static unsigned sfx_note(int sfx, int note)
{
    const uint8_t *data = sfx_data(sfx) + (note & 31) * 2;
    return data[0] | data[1] << 8;
}

#define NOTE_KEY(n)  ((n) & 63)
#define NOTE_WAVE(n) ((n) >> 6 & 7)
#define NOTE_VOL(n)  ((n) >> 9 & 7)
#define NOTE_FX(n)   ((n) >> 12 & 7)
#define NOTE_IS_INSTRUMENT(n) ((n) >> 15 & 1)

static bool sfx_loops(int sfx)
{
    const uint8_t *data = sfx_data(sfx);
    return data[67] > data[66];
}

// With a loop start but no end, the start is the number of notes
static int sfx_notes(int sfx)
{
    const uint8_t *data = sfx_data(sfx);
    return data[67] == 0 && data[66] > 0 ? RG_MIN(data[66], NOTES) : NOTES;
}

// ------------------------------------------------------------------ runs

static void run_start(run_t *run, int sfx, int first, int count)
{
    *run = (run_t){.sfx = sfx, .note = first, .notes_left = count > 0 ? count : -1, .prev_key = 24 * 256};
}

static void run_advance(run_t *run, int samples)
{
    run->pos += samples;
    run->age += samples;
    if (run->pos < TICK * sfx_speed(run->sfx))
        return;
    const unsigned note = sfx_note(run->sfx, run->note);
    run->prev_key = NOTE_KEY(note) * 256;
    run->prev_vol = NOTE_VOL(note) * 256;
    run->pos = 0;
    run->note++;
    if (sfx_loops(run->sfx) && !run->released && run->note >= sfx_data(run->sfx)[67])
        run->note = sfx_data(run->sfx)[66];
    if (run->note >= sfx_notes(run->sfx) || (run->notes_left > 0 && --run->notes_left == 0))
        run->sfx = -1;
}

static uint32_t step_of_key(int key) // key in 1/256 of a semitone
{
    key = RG_MIN(RG_MAX(key, 0), (KEYS - 1) * 256);
    const uint32_t low = key_step[key >> 8], high = key_step[(key >> 8) + 1];
    return low + (uint32_t)((uint64_t)(high - low) * (key & 255) >> 8);
}

typedef struct { int key, vol; uint32_t scale; unsigned note; } tone_t; // scale: of the frequency, 65536 = 1

static tone_t run_tone(const run_t *run)
{
    const int speed = sfx_speed(run->sfx), length = TICK * speed;
    const int t = (int64_t)run->pos * 65536 / length;
    unsigned note = sfx_note(run->sfx, run->note);
    const int effect = NOTE_FX(note);

    if (effect >= FX_ARP_FAST)
    {
        // Steps through its group of four notes, every 4 or 8 ticks, or 2 or 4 when the SFX is fast
        const int ticks = (effect == FX_ARP_FAST ? 4 : 8) / (speed <= 8 ? 2 : 1);
        note = sfx_note(run->sfx, (run->note & ~3) | ((run->note * speed + run->pos / TICK) / ticks & 3));
    }
    tone_t tone = {NOTE_KEY(note) * 256, NOTE_VOL(note) * 256, 65536, note};
    switch (effect)
    {
        case FX_SLIDE:
            tone.key = run->prev_key + (int)((int64_t)(tone.key - run->prev_key) * t >> 16);
            tone.vol = run->prev_vol + (int)((int64_t)(tone.vol - run->prev_vol) * t >> 16);
            break;
        case FX_VIBRATO:
        {
            // A triangle of 7.5 Hz, a quarter of a semitone up and down
            const int period = RATE * 2 / 15, at = run->age % period;
            const int up = at < period / 2 ? at : period - at;
            tone.key += up * 256 / period - 64;
            break;
        }
        case FX_DROP: tone.scale = 65536 - t; break;
        case FX_FADE_IN: tone.vol = (int64_t)tone.vol * t >> 16; break;
        case FX_FADE_OUT: tone.vol = (int64_t)tone.vol * (65536 - t) >> 16; break;
    }
    return tone;
}

// ------------------------------------------------------------------ waves

static int noise_step(voice_t *voice, uint32_t step, bool harsh)
{
    random_state ^= random_state << 13;
    random_state ^= random_state >> 17;
    random_state ^= random_state << 5;
    const int32_t white = (int32_t)(random_state >> 18) - 8192;
    // The higher the note, the less the noise is smoothed
    const uint32_t scale = harsh ? 65536 : (uint32_t)(((uint64_t)step << 16) / key_step[63]);
    voice->noise += (int64_t)(white * 16 - voice->noise) * scale / (65536 + scale); // 1/16 more precise
    return voice->noise * 3 / 32;
}

// 8192 is 1.0. phase: 1 << 32 is one turn
static int wave(int shape, uint32_t phase, bool buzz)
{
    const int p = phase >> 16; // 0 to 65535
    switch (shape)
    {
        case 0: // triangle
        {
            const int v = abs(p - 32768) / 4 - 4096;
            return buzz ? (v * 3 + (p >> 3) - 4096) / 4 : v;
        }
        case 1: // tilted saw
        {
            const int top = buzz ? 63897 : 57344;
            return p < top ? p * 8192 / top - 4096 : (65535 - p) * 8192 / (65536 - top) - 4096;
        }
        case 2: // saw
        {
            const int v = (p < 32768 ? p : p - 65536) * 10 / 122;
            return buzz ? v + (((p * 2) & 65535) - 32768) / 40 : v;
        }
        case 3: return p < (buzz ? 26214 : 32768) ? 2048 : -2048;       // square
        case 4: return p < (buzz ? 16711 : 20710) ? 2048 : -2048;       // pulse
        case 5: // organ: two triangles, the second lower
        {
            const int v = p < 32768 ? 3 * 8192 - abs(p * 3 - 6 * 8192) : 8192 - abs(p * 2 - 12 * 8192);
            return buzz ? (v < 0 ? v / 5 : v / 9) : v / 9;
        }
    }
    return 0;
}

static int voice_sample(voice_t *voice)
{
    int sample;
    const bool buzz = voice->filters & 4;
    if (voice->shape == 6)
        sample = noise_step(voice, voice->step, voice->filters & 2);
    else if (voice->shape == 7) // phaser: a triangle and another, half as loud and slightly slower
        sample = (3 * 8192 - abs((int)(voice->phase >> 16) - 32768) - abs((int)(voice->phase2 >> 16) - 32768) / 2) / 6;
    else
    {
        sample = wave(voice->shape, voice->phase, buzz);
        if (voice->filters / 8 % 3)
            sample = (sample * 2 + wave(voice->shape, voice->phase2, buzz)) * 3 / 8;
    }
    voice->phase += voice->step;
    voice->phase2 += voice->step2;
    return sample;
}

// Adds one voice's next samples to out
static void voice_render(voice_t *voice, int32_t *out, int count, bool audible, bool half_speed)
{
    run_t *run = &voice->run;
    while (count > 0 && run->sfx >= 0)
    {
        const int slow = half_speed ? 2 : 1;
        int left = (TICK * sfx_speed(run->sfx) - run->pos) * slow;
        int n = RG_MIN(RG_MIN(count, STEP), RG_MAX(left, 1));
        tone_t tone = run_tone(run);
        int filters = sfx_data(run->sfx)[64], shape = NOTE_WAVE(tone.note);
        uint32_t step = step_of_key(tone.key);

        if (NOTE_IS_INSTRUMENT(tone.note))
        {
            // The note plays SFX 0 to 7 as its instrument, from the start unless the note before was the same
            const bool same = voice->instrument_of == shape && voice->instrument.sfx >= 0 && run->prev_vol > 0 &&
                              run->prev_key == NOTE_KEY(tone.note) * 256 && NOTE_FX(tone.note) != FX_DROP;
            if (run->pos == 0 ? !same : voice->instrument_of != shape)
                run_start(&voice->instrument, shape, 0, 0);
            voice->instrument_of = shape;
            if (voice->instrument.sfx >= 0)
            {
                const tone_t inner = run_tone(&voice->instrument);
                filters = sfx_data(shape)[64];
                step = step_of_key(tone.key + inner.key - 24 * 256);
                step = (uint64_t)step * inner.scale >> 16;
                tone.vol = tone.vol * inner.vol / (7 * 256);
                shape = NOTE_WAVE(inner.note);
                run_advance(&voice->instrument, RG_MAX(n / slow, 1));
            }
            else
                tone.vol = 0;
        }
        else
            voice->instrument_of = -1;

        step = ((uint64_t)step * tone.scale >> 16) / slow;
        voice->shape = shape;
        voice->filters = filters;
        voice->step = step;
        // The second voice of the phaser (109/110 of the note) and of the detune filter
        voice->step2 = shape == 7 ? step / 110 * 109 : filters / 8 % 3 == 2 ? step / 2 : step - step / 128;

        const int from = voice->gain, target = audible ? tone.vol : 0;
        if (from | target)
            for (int i = 0; i < n; i++) // 1.0 at full volume is 16384
                out[i] += voice_sample(voice) * (from + (target - from) * (i + 1) / n) / (7 * 128);
        voice->gain = target;
        out += n;
        count -= n;
        run_advance(run, RG_MAX(n / slow, 1));
    }
    // Let the last note go quiet rather than break off
    for (int i = 0; run->sfx < 0 && voice->gain > 0 && i < count; i++)
    {
        voice->gain = RG_MAX(voice->gain - 24, 0);
        out[i] += voice_sample(voice) * voice->gain / (7 * 128);
    }
}

// ------------------------------------------------------------------ music

static int pattern_sfx(int pattern, int channel)
{
    const int value = m_memory[MEMORY_MUSIC + 4 * pattern + channel];
    return value & 64 ? -1 : value & 63;
}

static void song_stop(void)
{
    song.pattern = -1;
    song.reserved = 0;
    for (int i = 0; i < CHANNEL_COUNT; i++)
        channels[i].music.run.sfx = -1;
}

static void song_pattern(int pattern)
{
    int length = 0, longest = 0;
    for (int i = 0; i < CHANNEL_COUNT; i++)
    {
        const int sfx = pattern < MUSIC_COUNT ? pattern_sfx(pattern, i) : -1;
        channels[i].music.run.sfx = -1;
        if (sfx < 0)
            continue;
        run_start(&channels[i].music.run, sfx, 0, 0);
        const int samples = sfx_notes(sfx) * sfx_speed(sfx) * TICK;
        // The first channel that doesn't loop says how long the pattern is
        if (!length && !sfx_loops(sfx))
            length = samples;
        longest = RG_MAX(longest, samples);
    }
    if (!longest)
    {
        song_stop();
        return;
    }
    song.pattern = pattern;
    song.length = length ? length : longest;
    song.pos = 0;
}

static void song_next(void)
{
    const uint8_t *flags = m_memory + MEMORY_MUSIC + 4 * song.pattern;
    int next = song.pattern + 1;
    if (flags[2] & 128)
    {
        song_stop();
        return;
    }
    if (flags[1] & 128)
    {
        next = song.pattern;
        while (next > 0 && !(m_memory[MEMORY_MUSIC + 4 * next] & 128))
            next--;
    }
    song.played++;
    song_pattern(next);
}

// ------------------------------------------------------------------ mixing

static int32_t low_pass(channel_t *channel, int32_t sample, int level)
{
    channel->low += (sample * 16 - channel->low) * (level == 1 ? 6 : level == 2 ? 3 : 1) / 16;
    return channel->low / 16;
}

static void render_part(int16_t *mono, int count)
{
    static int32_t effect[256], music[256];
    static int32_t mix[256];
    const uint8_t *registers = m_memory + 0x5f40;
    memset(mix, 0, count * sizeof(*mix));

    const int fade_from = song.fade >> 12; // 0 to 4096
    song.fade = RG_MIN(RG_MAX((int64_t)song.fade + (int64_t)song.fade_step * count, 0), 1 << 24);
    if (song.pattern >= 0 && song.fade_step < 0 && song.fade == 0)
        song_stop();
    const int fade_to = song.fade >> 12;

    for (int c = 0; c < CHANNEL_COUNT; c++)
    {
        channel_t *channel = &channels[c];
        const bool half = registers[0] >> c & 0x11;
        const run_t *run = channel->effect.run.sfx >= 0 ? &channel->effect.run : &channel->music.run;
        const int filters = run->sfx >= 0 ? sfx_data(channel->effect.instrument_of >= 0 && run == &channel->effect.run ?
                                                     channel->effect.instrument_of : run->sfx)[64] : 0;
        memset(effect, 0, count * sizeof(*effect));
        memset(music, 0, count * sizeof(*music));
        const bool effect_on = channel->effect.run.sfx >= 0;
        voice_render(&channel->effect, effect, count, true, half);
        if (channel->music.run.sfx >= 0 || channel->music.gain)
            voice_render(&channel->music, music, count, !effect_on, half);

        const int reverb = registers[1] >> c & 1 ? 2 : registers[1] >> c & 16 ? 1 : filters / 24 % 3;
        int dampen = (registers[3] >> c & 1 ? 2 : 0) + (registers[3] >> c & 16 ? 1 : 0);
        dampen = RG_MAX(dampen, filters / 72 % 3);
        const bool distort = registers[2] >> c & 0x11;

        for (int i = 0; i < count; i++)
        {
            int32_t sample = effect[i] + music[i] * (fade_from + (fade_to - fade_from) * i / count) / 4096;
            if (distort)
                sample = sample / 1024 * 1024 * 5 / 4;
            const int at = channel->reverb_at;
            if (reverb)
                sample += channel->reverb[(at + REVERB_SIZE - (reverb == 1 ? TICK * 2 : TICK * 4 - 1)) % REVERB_SIZE] / 2;
            sample = RG_MIN(RG_MAX(sample, -32768), 32767);
            channel->reverb[at] = sample;
            channel->reverb_at = at + 1 == REVERB_SIZE ? 0 : at + 1;
            if (dampen)
                sample = low_pass(channel, sample, dampen);
            mix[i] += sample;
        }
    }

    const bool smooth_pcm = !(m_memory[MEMORY_MISCFLAGS] & 0x20);
    for (int i = 0; i < count; i++)
    {
        if (pcm_count > 0)
        {
            const int32_t sample = (pcm[pcm_read] - 128) * 128;
            pcm_low = smooth_pcm ? (sample + pcm_low * 3) / 4 : sample;
            mix[i] += pcm_low;
            if (++pcm_repeat >= PCM_REPEAT)
            {
                pcm_repeat = 0;
                pcm_read = (pcm_read + 1) % PCM_SIZE;
                pcm_count--;
            }
        }
        mono[i] = RG_MIN(RG_MAX(mix[i], -32768), 32767);
    }
}

void p8_synth_render(int16_t *mono, int count)
{
    rg_mutex_take(lock, -1);
    while (count > 0)
    {
        int n = RG_MIN(count, 256);
        if (held || m_memory[MEMORY_AUDIO_PAUSE] == 1)
            memset(mono, 0, n * sizeof(*mono));
        else
        {
            if (song.pattern >= 0)
                n = RG_MIN(n, RG_MAX(song.length - song.pos, 1));
            render_part(mono, n);
            if (song.pattern >= 0 && (song.pos += n) >= song.length)
                song_next();
        }
        mono += n;
        count -= n;
    }
    rg_mutex_give(lock);
}

// ------------------------------------------------------------------ what femto8 calls

void audio_init(void)
{
    lock = rg_mutex_create();
    for (int key = 0; key <= KEYS; key++) // key 33 is A at 440 Hz
        key_step[key] = (uint32_t)(440.0 * pow(2.0, (key - 33) / 12.0) / RATE * 4294967296.0);
    audio_stop();
}

void audio_pause(void) { held = true; }
void audio_resume(void) { held = false; }
void audio_close(void) {}
void audio_set_volume(uint8_t volume) {} // Retro-Go's own volume is used

void audio_stop(void)
{
    rg_mutex_take(lock, -1);
    song_stop();
    song.fade_step = 0;
    song.played = 0;
    for (int i = 0; i < CHANNEL_COUNT; i++)
    {
        channels[i].effect.run.sfx = -1;
        channels[i].effect.instrument_of = channels[i].music.instrument_of = -1;
    }
    pcm_count = 0;
    held = false;
    rg_mutex_give(lock);
}

static int pick_channel(void)
{
    int best = -1;
    for (int i = 0; i < CHANNEL_COUNT; i++) // one without any sound
        if (!(song.reserved >> i & 1) && channels[i].effect.run.sfx < 0 && channels[i].music.run.sfx < 0)
            return i;
    for (int i = 0; i < CHANNEL_COUNT; i++) // then one with music that isn't reserved
        if (!(song.reserved >> i & 1) && channels[i].effect.run.sfx < 0)
            return i;
    for (int i = 0; i < CHANNEL_COUNT; i++) // then the oldest effect
        if (!(song.reserved >> i & 1) && (best < 0 || channels[i].effect.run.age > channels[best].effect.run.age))
            best = i;
    return best;
}

void audio_sound(int32_t index, int32_t channel, uint32_t start, uint32_t length)
{
    rg_mutex_take(lock, -1);
    if (index < 0 || channel == -2)
    {
        for (int i = 0; i < CHANNEL_COUNT; i++)
        {
            run_t *run = &channels[i].effect.run;
            if (index >= 0 ? run->sfx == index : (channel < 0 || channel == i))
            {
                if (index == -2)
                    run->released = true;
                else
                    run->sfx = -1;
            }
        }
    }
    else if (index < SOUND_COUNT && channel < CHANNEL_COUNT && start < NOTES)
    {
        const int at = channel < 0 ? pick_channel() : channel;
        if (at >= 0)
        {
            run_start(&channels[at].effect.run, index, start, length);
            channels[at].effect.instrument_of = -1;
        }
    }
    rg_mutex_give(lock);
}

void audio_music(int32_t index, int32_t fade_ms, int32_t mask)
{
    rg_mutex_take(lock, -1);
    const int32_t step = fade_ms > 0 ? RG_MAX((1 << 24) / RG_MAX(fade_ms * 22, 1), 1) : 0;
    if (index < 0)
    {
        if (step && song.pattern >= 0)
            song.fade_step = -step;
        else
            song_stop();
    }
    else if (index < MUSIC_COUNT)
    {
        song.played = 0;
        song.fade = step ? 0 : 1 << 24;
        song.fade_step = step;
        song_pattern(index);
        song.reserved = song.pattern >= 0 ? mask & 15 : 0;
    }
    rg_mutex_give(lock);
}

int32_t audio_stat(int32_t index)
{
    if (index >= 16 && index <= 26) // the same figures, by their older numbers
        index += 30;
    if (index >= 46 && index <= 53)
    {
        const channel_t *channel = &channels[(index - 46) & 3];
        const run_t *run = channel->effect.run.sfx >= 0 ? &channel->effect.run : &channel->music.run;
        const int sfx = run->sfx;
        return sfx < 0 ? -1 : index < 50 ? sfx : run->note;
    }
    switch (index)
    {
        case 54: return song.pattern;
        case 55: return song.pattern >= 0 ? song.played : -1;
        case 56: return song.pattern >= 0 ? song.pos / TICK : 0;
        case 57: return song.pattern >= 0;
    }
    return 0;
}

void audio_pcm_write(unsigned address, unsigned length)
{
    if (address >= MEMORY_SIZE)
        return;
    rg_mutex_take(lock, -1);
    length = RG_MIN(RG_MIN(length, MEMORY_SIZE - address), (unsigned)(PCM_SIZE - pcm_count));
    for (unsigned i = 0; i < length; i++)
        pcm[(pcm_read + pcm_count++) % PCM_SIZE] = m_memory[address + i];
    rg_mutex_give(lock);
}

int16_t audio_pcm_buffered(void) { return pcm_count; }
int16_t audio_pcm_app_buffer(void) { return PCM_SIZE / 4; }
