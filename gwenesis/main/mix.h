// Puts the Mega Drive's two sound chips together and halves the sample rate for the speaker.
// Host test: tools/tests/gwenesis/sound.sh
#pragma once
#include <stdint.h>

// The levels Genesis Plus GX uses: its PSG swings over 2800 * 1.5, Gwenesis's over 2 * 3100, with the FM chip alike
#define PSG_NUM 2
#define PSG_DEN 3

typedef struct {
    int history[7]; // The newest sample is the last
    int odd;        // A sample is waiting for its partner (a PAL frame has an odd number of them)
} md_mix_t;

static inline int md_mix_clamp(int v) { return v > 32767 ? 32767 : v < -32768 ? -32768 : v; }

// fm and psg: count samples of 53267 Hz, one channel; NULL for a chip that is switched off.
// out: pairs of left and right with the same sound, at half the rate. Returns how many.
// The kit's amplifier plays the left channel only, so two samples in a row must not be sent as left and right. The
// filter (-1 0 9 16 9 0 -1, over 32) takes away what the lower rate cannot hold and would return as false tones.
static inline int md_mix(md_mix_t *m, const int16_t *fm, const int16_t *psg, int count, int16_t *out)
{
    int *h = m->history, pairs = 0;
    for (int i = 0; i < count; i++)
    {
        for (int j = 0; j < 6; j++)
            h[j] = h[j + 1];
        h[6] = (fm ? fm[i] : 0) + (psg ? psg[i] * PSG_NUM / PSG_DEN : 0);
        if ((m->odd ^= 1))
            continue;
        out[0] = out[1] = md_mix_clamp((16 * h[3] + 9 * (h[2] + h[4]) - (h[0] + h[6])) >> 5);
        out += 2, pairs++;
    }
    return pairs;
}
