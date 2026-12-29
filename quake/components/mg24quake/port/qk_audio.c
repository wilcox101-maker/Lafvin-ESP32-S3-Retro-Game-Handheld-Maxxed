// Quake's sound through Retro-Go's audio. The engine mixes 8 bit stereo into a ring a little ahead
// of the play position; this task plays the ring.
// After esp_audio.c of recrof/Quake-ESP32S3. GPL-2.0-or-later
#include <rg_system.h>
#include <string.h>
#include "audio.h"
#include "quake_port.h"

#define CHUNK_FRAMES 128        // much less than AUDIO_BUFFER_DELAY; over 10 ms, so that a silent sink sleeps
#define CHUNK_US     (CHUNK_FRAMES * 1000000 / AUDIO_SAMPLE_RATE)

int8_t audioBuffer[AUDIO_BUFFER_LENGTH * 2];
static volatile uint32_t playIndex;
static bool started;
#ifdef QK_SELFTEST
int qk_test_peak;
#endif

static void audio_task(void *arg)
{
    rg_audio_frame_t out[CHUNK_FRAMES];
    const uint8_t *in = (const uint8_t *)audioBuffer;
    int64_t due = rg_system_timer();
    while (1)
    {
        uint32_t index = playIndex;
        for (int i = 0; i < CHUNK_FRAMES; i++)
        {
            uint32_t frame = ((index + i) & (AUDIO_BUFFER_LENGTH - 1)) * 2;
            out[i].left = (in[frame] - 128) * 256;
            out[i].right = (in[frame + 1] - 128) * 256;
#ifdef QK_SELFTEST
            qk_test_peak = RG_MAX(qk_test_peak, abs(out[i].left));
#endif
        }
        playIndex = (index + CHUNK_FRAMES) & (AUDIO_BUFFER_LENGTH - 1);
        rg_audio_submit(out, CHUNK_FRAMES);
        // Retro-Go's audio lock is held while a chunk waits for room. Without a pause between two
        // chunks nobody else ever gets it, and quitting the game crashed on that.
        rg_task_delay(10);
        // rg_audio_submit() returns at once while the sound device is being changed
        due += CHUNK_US;
        int64_t ahead = due - rg_system_timer();
        if (ahead > 200000)     // more than the sound chip's own buffers hold
            rg_task_delay(10);
        else if (ahead < 0)
            due = rg_system_timer();
    }
}

uint32_t audioGetPlayIndex(void)
{
    return playIndex;
}

// called by the engine (snd_sdl.c), after a map change too
void initAudio(void)
{
    memset(audioBuffer, 0x80, sizeof(audioBuffer));
    if (!started)
        started = rg_task_create("qk_audio", &audio_task, NULL, 3072, RG_TASK_PRIORITY_7, 1) != NULL;
}
