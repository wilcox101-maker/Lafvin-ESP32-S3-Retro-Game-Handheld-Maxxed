#include "loudness.h"

#include <math.h>
#include <string.h>

#define FULL_SCALE 32767.f
// The average of two different sides is about 3 dB quieter than either of them. This makes up for it: 0.707 of each side, the
// weights FFmpeg uses (libswresample/rematrix.c). What is alike on both sides comes out 3 dB louder, up to full scale.
#define MONO_GAIN 1.41421356f
#define RELEASE 0.007f // of the way back per chunk: 0.2 s at 44100 Hz, slow enough not to follow single bass waves

void loudness_init(loudness_t *l)
{
    memset(l, 0, sizeof(*l));
    l->target[0] = l->target[1] = l->gain = l->boost = 1.f;
}

// l->chunk was just filled, and the other one comes out next. The gain moves in a straight line within a chunk, and at the
// border between two chunks it is never more than either can take. So no sample can pass full scale.
static void next_chunk(loudness_t *l, int boost_db, bool mono)
{
    const int filled = l->chunk, next = filled ^ 1;
    const float peak = l->peak;

    l->target[filled] = peak * l->boost > FULL_SCALE ? FULL_SCALE / peak : l->boost;
    float end = l->gain + (l->boost - l->gain) * RELEASE;
    if (l->boost - end < 0.0001f)
        end = l->boost;
    end = fminf(end, fminf(l->target[next], l->target[filled]));
    l->step = (end - l->gain) / LOUDNESS_CHUNK;
    l->chunk = next;
    l->pos = 0;
    l->peak = 0;
    l->boost = powf(10.f, boost_db / 20.f) * (mono ? MONO_GAIN : 1.f);
}

void loudness_process(loudness_t *l, int16_t *stereo, int count, int boost_db, bool mono)
{
    for (int i = 0; i < count; i++, stereo += 2)
    {
        int left = stereo[0], right = stereo[1];
        if (mono)
            left = right = (left + right) / 2;
        const float a = left < 0 ? ~left : left, b = right < 0 ? ~right : right; // -32768 is as loud as 32767
        l->peak = a > l->peak ? a : l->peak;
        l->peak = b > l->peak ? b : l->peak;

        int16_t *delayed = &l->delay[l->chunk][l->pos * 2];
        l->gain += l->step;
        const float out_left = delayed[0] * l->gain, out_right = delayed[1] * l->gain;
        delayed[0] = left, delayed[1] = right;
        stereo[0] = out_left > FULL_SCALE ? 32767 : out_left < -FULL_SCALE - 1 ? -32768 : out_left; // rounding only
        stereo[1] = out_right > FULL_SCALE ? 32767 : out_right < -FULL_SCALE - 1 ? -32768 : out_right;
        if (++l->pos == LOUDNESS_CHUNK)
            next_chunk(l, boost_db, mono);
    }
}
