// Checks the way of the Mega Drive's sound from the chips to the speaker: gwenesis/main/mix.h and the noise channel.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gwenesis_sn76489.h"
#include "mix.h"

int16_t gwenesis_sn76489_buffer[60000];
int sn76489_index, sn76489_clock;
typedef void SaveState;
SaveState *saveGwenesisStateOpenForRead(const char *n) { return 0; }
SaveState *saveGwenesisStateOpenForWrite(const char *n) { return 0; }
void saveGwenesisStateSetBuffer(SaveState *s, const char *n, void *b, int l) {}
void saveGwenesisStateGetBuffer(SaveState *s, const char *n, void *b, int l) {}

static int bad;
static void check(const char *what, int ok) { printf("%s: %s\n", what, ok ? "ok" : "WRONG"), bad |= !ok; }

#define N 53267
static int16_t fm[N], psg[N], out[N + 2];
// Loudness of a tone after the mixer, as a part of what went in
static double tone(double hz)
{
    for (int i = 0; i < N; i++)
        fm[i] = lrint(8000 * sin(2 * M_PI * hz * i / N));
    double sum = 0;
    int n = md_mix(&(md_mix_t){0}, fm, NULL, N, out);
    for (int i = 0; i < n; i++)
        sum += out[2 * i] * (double)out[2 * i];
    return sqrt(sum / n) / (8000 / sqrt(2));
}

int main(void)
{
    check("400 Hz stays", fabs(tone(400) - 1) < 0.01);
    check("6 kHz stays", tone(6000) > 0.9);
    check("20 kHz does not come back as 6.6 kHz", tone(20000) < 0.12);

    for (int i = 0; i < N; i++)
        fm[i] = 1000, psg[i] = 3000;
    md_mix(&(md_mix_t){0}, fm, psg, 888, out);
    check("both chips are heard", out[400] == 3000);
    check("left and right are the same", out[400] == out[401]);
    md_mix(&(md_mix_t){0}, NULL, psg, 888, out);
    check("a chip switched off is silent", out[400] == 2000);
    for (int i = 0; i < N; i++)
        fm[i] = 32000, psg[i] = 9000;
    md_mix(&(md_mix_t){0}, fm, psg, 888, out);
    check("too loud stops at the limit", out[400] == 32767);
    // The most both chips can give: the FM chip at its limit, three tones of 3100 and the noise, 0 to 6200
    int wrapped = 0;
    for (int i = 0; i < N; i++)
        fm[i] = i / 60 % 2 ? 32767 : -32768, psg[i] = i / 60 % 2 ? 15500 : -9300;
    int n = md_mix(&(md_mix_t){0}, fm, psg, N, out);
    for (int i = 4; i < n; i++) // Away from the edges of the square wave the sign must be that of the input
        wrapped += (2 * i - 3) / 60 == (2 * i + 3) / 60 && (out[2 * i] > 0) != ((2 * i) / 60 % 2);
    check("both chips at full level never wrap round", !wrapped);

    md_mix_t m = {0};
    int a = md_mix(&m, fm, NULL, 1057, out), b = md_mix(&m, fm, NULL, 1057, out);
    check("two PAL frames lose no sample", a == 528 && b == 529);

    // White noise at full volume, all tones off
    gwenesis_SN76489_Init(3579545, 888 * 60, 1009);
    gwenesis_SN76489_Write(0xE4, 0), gwenesis_SN76489_Write(0xF0, 0);
    gwenesis_SN76489_run(50000 * 1009);
    int changes = 0;
    for (int i = 40001; i < 50000; i++)
        changes += gwenesis_sn76489_buffer[i] != gwenesis_sn76489_buffer[i - 1];
    check("white noise goes on", changes > 300);
    return bad;
}
