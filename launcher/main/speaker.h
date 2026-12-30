#pragma once

#include <stdbool.h>
#include <stdint.h>

// Plays decoded sound from a buffer of about half a second, on a task of its own. One user at a time.
// Above the system's 100% volume it can go on for some dB, with a limiter that keeps the peaks clean.

#define SPEAKER_MAX_FRAMES 1152 // stereo frames in one buffer
#define SPEAKER_MAX_BOOST  6    // dB, twice the amplitude

bool speaker_open(void);
void speaker_close(void); // also puts the launcher's sample rate back
// Where the next piece goes (SPEAKER_MAX_FRAMES stereo frames), or NULL while everything is full
int16_t *speaker_buffer(void);
void speaker_submit(int count, int sample_rate, int position_ms);
void speaker_flush(int position_ms); // drops what has not been played yet
void speaker_pause(bool paused);
bool speaker_is_empty(void);
void speaker_change_volume(int direction); // 1 up, -1 down
const char *speaker_volume_text(void);     // "100% +3 dB"
int speaker_position(void); // of the sound that is being played now, in ms
