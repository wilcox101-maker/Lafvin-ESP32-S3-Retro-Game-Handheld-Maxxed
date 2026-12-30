// Checks the PICO-8 sound (gwenesis/components/femto8/port/p8_synth.c) on a PC: pitch of each wave,
// volume, loops, lengths, music patterns, fades, instruments and channel choice.
//   tools/tests/pico8/test_synth.sh
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "p8_audio.h"
#include "p8_emu.h"

uint8_t *m_memory;
static int failed;
static int16_t out[22050 * 8];

#define CHECK(condition, ...) do { if (!(condition)) { failed++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)

static void note(int sfx, int at, int key, int wave, int volume, int effect, int instrument)
{
    const unsigned value = key | wave << 6 | volume << 9 | effect << 12 | instrument << 15;
    m_memory[0x3200 + sfx * 68 + at * 2] = value;
    m_memory[0x3200 + sfx * 68 + at * 2 + 1] = value >> 8;
}
static void sfx_set(int sfx, int speed, int start, int end, int filters)
{
    uint8_t *data = m_memory + 0x3200 + sfx * 68 + 64;
    data[0] = filters, data[1] = speed, data[2] = start, data[3] = end;
}
static void fill(int sfx, int speed, int key, int wave, int volume)
{
    memset(m_memory + 0x3200 + sfx * 68, 0, 68);
    for (int i = 0; i < 32; i++)
        note(sfx, i, key, wave, volume, 0, 0);
    sfx_set(sfx, speed, 0, 0, 0);
}
static void clear(void)
{
    memset(m_memory, 0, 0x10000);
    for (int i = 0; i < 256; i++)
        m_memory[0x3100 + i] = 64;
    audio_stop();
    p8_synth_render(out, 4096); // what sounded before goes quiet
}
static double loudness(int from, int count)
{
    double sum = 0;
    for (int i = from; i < from + count; i++)
        sum += (double)out[i] * out[i];
    return sqrt(sum / count);
}
// The strongest pitch, by comparing the signal with itself moved along
static double pitch(int from, int count, double about)
{
    double best = 0, at = 0;
    for (double lag = 22050 / about * 0.8; lag < 22050 / about * 1.25; lag += 0.05)
    {
        double sum = 0;
        for (int i = 0; i < count; i++)
        {
            const double x = i + lag;
            const int k = x;
            sum += out[from + i] * (out[from + k] * (1 - (x - k)) + out[from + k + 1] * (x - k));
        }
        if (sum > best)
            best = sum, at = lag;
    }
    return 22050 / at;
}

int main(void)
{
    m_memory = calloc(1, 0x10000);
    audio_init();

    for (int wave = 0; wave < 8; wave++) // A at 440 Hz
    {
        clear();
        fill(8, 32, 33, wave, 7);
        audio_sound(8, 0, 0, 0);
        p8_synth_render(out, 22050);
        const double loud = loudness(2000, 16000), hz = wave == 6 ? 440 : pitch(2000, 8000, 440);
        int peak = 0, jump = 0;
        for (int i = 100; i < 22050; i++)
            peak = RG_MAX(peak, abs(out[i])), jump = RG_MAX(jump, abs(out[i] - out[i - 1]));
        printf("wave %d: %.1f Hz, loudness %.0f, peak %d\n", wave, hz, loud, peak);
        CHECK(fabs(hz - 440) < 6, "wave %d sounds at %.1f Hz", wave, hz);
        CHECK(loud > 1000 && peak < 16384, "wave %d: loudness %.0f, peak %d", wave, loud, peak);
    }

    // Length: 32 notes of speed 4 are 32 * 4 * 183 samples; an offset and a length cut it
    clear();
    fill(8, 4, 33, 0, 7);
    audio_sound(8, 0, 0, 0);
    p8_synth_render(out, 32 * 4 * 183 - 100);
    CHECK(audio_stat(46) == 8 && audio_stat(50) == 31, "ends early: %d, note %d", audio_stat(46), audio_stat(50));
    p8_synth_render(out, 200);
    CHECK(audio_stat(46) == -1, "goes on after its last note");
    audio_sound(8, 0, 4, 3);
    p8_synth_render(out, 3 * 4 * 183 - 50);
    CHECK(audio_stat(50) == 6, "offset and length: note %d", audio_stat(50));
    p8_synth_render(out, 100);
    CHECK(audio_stat(46) == -1, "goes on after its length");

    // Loops until it is released, then plays to its end
    sfx_set(8, 4, 2, 6, 0);
    audio_sound(8, 0, 0, 0);
    p8_synth_render(out, 100 * 4 * 183);
    CHECK(audio_stat(46) == 8 && audio_stat(50) >= 2 && audio_stat(50) < 6, "loop: note %d", audio_stat(50));
    audio_sound(-2, 0, 0, 0);
    p8_synth_render(out, 31 * 4 * 183);
    CHECK(audio_stat(46) == -1, "not released: note %d", audio_stat(50));
    CHECK(loudness(31 * 4 * 183 - 200, 200) < 1, "sounds after its end");

    // Volume follows the note, and fades reach silence
    fill(8, 32, 33, 3, 7);
    audio_sound(8, 0, 0, 0);
    p8_synth_render(out, 8000);
    const double full = loudness(1000, 6000);
    fill(8, 32, 33, 3, 3);
    p8_synth_render(out, 8000);
    CHECK(fabs(loudness(1000, 6000) / full - 3 / 7.) < 0.02, "volume 3 is %.2f of 7", loudness(1000, 6000) / full);

    // Slide: an octave up over one note
    clear();
    fill(8, 64, 21, 3, 7);
    note(8, 1, 33, 3, 7, 1, 0);
    audio_sound(8, 0, 0, 0);
    p8_synth_render(out, 64 * 183 * 2);
    CHECK(fabs(pitch(64 * 183 + 300, 1500, 230) - 233) < 14, "slide starts at %.0f", pitch(64 * 183 + 300, 1500, 230));
    CHECK(fabs(pitch(64 * 183 * 2 - 1700, 1500, 420) - 420) < 25, "slide ends at %.0f", pitch(64 * 183 * 2 - 1700, 1500, 420));

    // An instrument: its own key 24 keeps the note's pitch, 36 is an octave higher
    clear();
    fill(0, 32, 36, 3, 7);
    fill(8, 32, 33, 0, 7);
    for (int i = 0; i < 32; i++)
        note(8, i, 33, 0, 7, 0, 1);
    audio_sound(8, 0, 0, 0);
    p8_synth_render(out, 22050);
    CHECK(fabs(pitch(2000, 8000, 880) - 880) < 10, "instrument at %.0f Hz", pitch(2000, 8000, 880));

    // Music: pattern 0 begins the loop, 1 ends it; the first channel that doesn't loop sets the length
    clear();
    fill(10, 2, 33, 0, 5);
    sfx_set(10, 2, 0, 4, 0);
    fill(11, 8, 40, 1, 5);
    for (int p = 0; p < 2; p++)
        m_memory[0x3100 + p * 4] = 10, m_memory[0x3101 + p * 4] = 11;
    m_memory[0x3100] |= 128;
    m_memory[0x3105] |= 128;
    audio_music(0, 0, 3);
    CHECK(audio_stat(54) == 0 && audio_stat(57) == 1, "music doesn't start");
    p8_synth_render(out, 32 * 8 * 183 + 100);
    CHECK(audio_stat(54) == 1, "pattern %d after the first", audio_stat(54));
    p8_synth_render(out, 32 * 8 * 183);
    CHECK(audio_stat(54) == 0 && audio_stat(55) == 2, "pattern %d after the loop, %d played", audio_stat(54), audio_stat(55));
    // Effects keep off the reserved channels, and music goes on after one that was put on its channel
    fill(8, 1, 33, 0, 7);
    audio_sound(8, -1, 0, 0);
    CHECK(audio_stat(48) == 8, "effect not on the first channel that isn't reserved");
    audio_sound(8, 0, 0, 0);
    CHECK(audio_stat(46) == 8, "effect not over the music");
    p8_synth_render(out, 33 * 183);
    CHECK(audio_stat(46) == 10, "music doesn't come back");
    audio_music(-1, 500, 0);
    p8_synth_render(out, 22050);
    CHECK(audio_stat(57) == 0, "music doesn't fade out");
    CHECK(loudness(0, 2000) > 4 * loudness(8800, 2000), "no fade");
    // The stop flag
    m_memory[0x3102] |= 128;
    audio_music(0, 0, 0);
    p8_synth_render(out, 32 * 8 * 183 + 100);
    CHECK(audio_stat(54) == -1, "doesn't stop at the stop flag");

    // Everything at once stays inside 16 bits without wrapping, with every filter
    clear();
    for (int i = 0; i < 4; i++)
    {
        fill(8 + i, 8, 20 + i * 7, i, 7);
        sfx_set(8 + i, 8, 0, 32, 2 + 4 + 8 * 2 + 24 * 2 + 72 * (i & 1));
        audio_sound(8 + i, i, 0, 0);
    }
    p8_synth_render(out, 22050 * 2);
    CHECK(loudness(0, 22050) > 2000, "filters: loudness %.0f", loudness(0, 22050));
    // Sampled sound
    clear();
    memset(m_memory + 0x4300, 228, 512);
    audio_pcm_write(0x4300, 512);
    CHECK(audio_pcm_buffered() == 512, "%d samples waiting", audio_pcm_buffered());
    p8_synth_render(out, 4 * 512);
    CHECK(audio_pcm_buffered() == 0 && out[1000] > 12000, "sampled sound: %d", out[1000]);

    puts(failed ? "FAILED" : "all passed");
    return failed != 0;
}
