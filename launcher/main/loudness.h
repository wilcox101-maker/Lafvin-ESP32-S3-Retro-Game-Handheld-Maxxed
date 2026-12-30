#pragma once

#include <stdbool.h>
#include <stdint.h>

// Makes sound louder than the recording, without clipping: a limiter with look-ahead turns the gain down before a peak
// arrives and lets it come back slowly. No retro-go calls in here, so that tools/tests/test_loudness.c can run it on a PC.

#define LOUDNESS_CHUNK 64 // stereo frames; the sound comes out two of these later (3 ms at 44100 Hz)

typedef struct
{
    int16_t delay[2][LOUDNESS_CHUNK * 2];
    float target[2];     // the highest gain each of these chunks can take
    float gain, step;    // of the chunk that is coming out
    float peak, boost;
    int pos, chunk;
} loudness_t;

void loudness_init(loudness_t *l);
// boost_db: 0 leaves stereo sound as it is. mono: both sides get 0.707 of left plus 0.707 of right, limited to full scale.
void loudness_process(loudness_t *l, int16_t *stereo, int count, int boost_db, bool mono);
