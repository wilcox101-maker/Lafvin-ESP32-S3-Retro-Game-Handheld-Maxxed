// The buffer covers the card's slow moments (up to 168 ms were seen on a kit) and the time a page takes to draw
#include <rg_system.h>
#include <stdlib.h>
#include <string.h>

#include "loudness.h"
#include "speaker.h"

// A single speaker on an amplifier that plays only one side gets the average of both
#ifndef RG_AUDIO_MONO_SPEAKER
#define RG_AUDIO_MONO_SPEAKER 0
#endif

#define BLOCKS 24 // 26 ms each at 44100 Hz: 0.6 s, 110 KB of PSRAM

typedef struct
{
    int generation; // blocks of an older generation are thrown away
    int sample_rate;
    int position_ms;
    int count;
    int16_t pcm[SPEAKER_MAX_FRAMES * 2];
} block_t;

static struct
{
    block_t *blocks;
    unsigned head, tail; // head is written by the decoder only, tail by the speaker task only
    int generation;
    int position_ms;
    int old_sample_rate;
    int boost; // dB
    loudness_t loudness; // the speaker task's
    bool paused, quit, finished;
} speaker;

#define LOAD(var)       __atomic_load_n(&(var), __ATOMIC_ACQUIRE)
#define STORE(var, val) __atomic_store_n(&(var), (val), __ATOMIC_RELEASE)

static const char *SETTING_BOOST = "MusicBoost";

static void submit(int16_t *pcm, int count)
{
    // The boost starts where the system's volume ends, also when that is turned down somewhere else
    const int boost = rg_audio_get_volume() == 100 ? LOAD(speaker.boost) : 0;
    loudness_process(&speaker.loudness, pcm, count, boost, RG_AUDIO_MONO_SPEAKER);
    rg_audio_submit((const rg_audio_frame_t *)pcm, count);
}

static void speaker_task(void *arg)
{
    int idle = 0;

    while (!LOAD(speaker.quit))
    {
        block_t *block = NULL;
        if (speaker.tail != LOAD(speaker.head))
        {
            block = &speaker.blocks[speaker.tail % BLOCKS];
            if (block->generation != LOAD(speaker.generation))
            {
                STORE(speaker.tail, speaker.tail + 1);
                continue;
            }
        }
        if (!block || LOAD(speaker.paused))
        {
            // The sound chip repeats its last buffers when nothing new comes: fill them with silence, then rest
            if (idle < 8)
            {
                int16_t silence[128 * 2] = {0}; // the first of these lets out what the limiter still holds
                submit(silence, 128);
            }
            else
                rg_task_delay(10);
            idle++;
            continue;
        }
        idle = 0;
        rg_audio_set_sample_rate(block->sample_rate); // does nothing when it is the same
        STORE(speaker.position_ms, block->position_ms);
        submit(block->pcm, block->count);
        STORE(speaker.tail, speaker.tail + 1);
    }
    STORE(speaker.finished, true);
}

bool speaker_open(void)
{
    memset(&speaker, 0, sizeof(speaker));
    loudness_init(&speaker.loudness);
    speaker.boost = RG_MIN(RG_MAX((int)rg_settings_get_number(NS_APP, SETTING_BOOST, 0), 0), SPEAKER_MAX_BOOST);
    speaker.old_sample_rate = rg_audio_get_sample_rate();
    speaker.blocks = rg_alloc(BLOCKS * sizeof(block_t), MEM_SLOW | MEM_NOPANIC);
    if (speaker.blocks && rg_task_create("speaker", &speaker_task, NULL, 4 * 1024, RG_TASK_PRIORITY_3, 1))
        return true;
    free(speaker.blocks);
    return false;
}

void speaker_close(void)
{
    STORE(speaker.quit, true);
    while (!LOAD(speaker.finished))
        rg_task_delay(10);
    rg_audio_set_mute(true); // empties the sound chip's buffers
    rg_audio_set_sample_rate(speaker.old_sample_rate);
    rg_audio_set_mute(false);
    free(speaker.blocks);
    speaker.blocks = NULL;
}

int16_t *speaker_buffer(void)
{
    if (speaker.head - LOAD(speaker.tail) >= BLOCKS)
        return NULL;
    return speaker.blocks[speaker.head % BLOCKS].pcm;
}

void speaker_submit(int count, int sample_rate, int position_ms)
{
    block_t *block = &speaker.blocks[speaker.head % BLOCKS];
    block->generation = speaker.generation;
    block->sample_rate = sample_rate;
    block->position_ms = position_ms;
    block->count = count;
    STORE(speaker.head, speaker.head + 1);
}

void speaker_flush(int position_ms)
{
    STORE(speaker.generation, speaker.generation + 1);
    STORE(speaker.position_ms, position_ms);
}

void speaker_pause(bool paused)
{
    STORE(speaker.paused, paused);
}

bool speaker_is_empty(void)
{
    return speaker.head == LOAD(speaker.tail);
}

void speaker_change_volume(int direction)
{
    const int volume = rg_audio_get_volume(), boost = speaker.boost + direction;
    if (volume < 100 || boost < 0)
    {
        STORE(speaker.boost, 0); // it was turned down in a menu: come back to a plain 100% first
        rg_audio_set_volume(volume + direction);
        return;
    }
    STORE(speaker.boost, RG_MIN(boost, SPEAKER_MAX_BOOST));
    rg_settings_set_number(NS_APP, SETTING_BOOST, speaker.boost);
}

const char *speaker_volume_text(void)
{
    static char text[16];
    const int volume = rg_audio_get_volume();
    if (volume == 100 && speaker.boost)
        snprintf(text, sizeof(text), "100%% +%d dB", speaker.boost);
    else
        snprintf(text, sizeof(text), "%d%%", volume);
    return text;
}

int speaker_position(void)
{
    return LOAD(speaker.position_ms);
}
