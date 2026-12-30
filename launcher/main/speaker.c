// The buffer covers the card's slow moments (up to 168 ms were seen on a kit) and the time a page takes to draw
#include <rg_system.h>
#include <stdlib.h>
#include <string.h>

#include "speaker.h"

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
    bool paused, quit, finished;
} speaker;

#define LOAD(var)       __atomic_load_n(&(var), __ATOMIC_ACQUIRE)
#define STORE(var, val) __atomic_store_n(&(var), (val), __ATOMIC_RELEASE)

static void speaker_task(void *arg)
{
    static const rg_audio_frame_t silence[128] = {0};
    int idle = 0;

    while (!LOAD(speaker.quit))
    {
        const block_t *block = NULL;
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
                rg_audio_submit(silence, RG_COUNT(silence));
            else
                rg_task_delay(10);
            idle++;
            continue;
        }
        idle = 0;
        rg_audio_set_sample_rate(block->sample_rate); // does nothing when it is the same
        STORE(speaker.position_ms, block->position_ms);
        rg_audio_submit((const rg_audio_frame_t *)block->pcm, block->count);
        STORE(speaker.tail, speaker.tail + 1);
    }
    STORE(speaker.finished, true);
}

bool speaker_open(void)
{
    memset(&speaker, 0, sizeof(speaker));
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

int speaker_position(void)
{
    return LOAD(speaker.position_ms);
}
