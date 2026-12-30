// Host test for launcher/main/loudness.c, the boost above 100% volume.
//   cc -O2 -Ilauncher/main tools/tests/test_loudness.c launcher/main/loudness.c -lm -o /tmp/test_loudness
//   /tmp/test_loudness
//   /tmp/test_loudness 6 in.pcm out.pcm [mono]     boosts a file (s16le stereo) by 6 dB, for listening and measuring
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "loudness.h"

#define N 88200
static int16_t in[N * 2], out[N * 2];
static int failures = 0;
#define CHECK(cond, ...) do { printf((cond) ? "ok    " : "FAIL  "); printf(__VA_ARGS__); printf("\n"); failures += !(cond); } while (0)

static void run(int boost, bool mono)
{
    static const int sizes[] = {1152, 576, 1, 128, 63, 65, 1000};
    loudness_t l;
    loudness_init(&l);
    memcpy(out, in, sizeof(in));
    for (int at = 0, i = 0; at < N; i++)
    {
        const int count = sizes[i % 7] < N - at ? sizes[i % 7] : N - at;
        loudness_process(&l, out + at * 2, count, boost, mono);
        at += count;
    }
}

static void sine(double hz, double level)
{
    for (int i = 0; i < N; i++)
        in[i * 2] = in[i * 2 + 1] = level * 32767 * sin(2 * M_PI * hz * i / 44100);
}

// Everything in out but the sine itself, against the sine, in percent, over the last second
static double distortion(double hz, double *level)
{
    double s = 0, c = 0, all = 0;
    for (int i = N - 44100; i < N; i++)
    {
        const double w = 2 * M_PI * hz * i / 44100;
        s += out[i * 2] * sin(w), c += out[i * 2] * cos(w), all += (double)out[i * 2] * out[i * 2];
    }
    s /= 22050, c /= 22050;
    const double wanted = (s * s + c * c) / 2;
    *level = sqrt(s * s + c * c) / 32767;
    return 100 * sqrt(fmax(all / 44100 - wanted, 0) / wanted);
}

int main(int argc, char **argv)
{
    const int delay = LOUDNESS_CHUNK * 2;
    double level;
    if (argc > 3)
    {
        FILE *from = fopen(argv[2], "rb"), *to = fopen(argv[3], "wb");
        loudness_t l;
        size_t n;
        loudness_init(&l);
        while (from && to && (n = fread(in, 4, 1152, from)) > 0)
        {
            loudness_process(&l, in, n, atoi(argv[1]), argc > 4);
            fwrite(in, 4, n, to);
        }
        return 0;
    }

    for (int i = 0; i < N * 2; i++)
        in[i] = rand();
    run(0, false);
    CHECK(!memcmp(out + delay * 2, in, sizeof(in) - delay * 4), "no boost: the same samples, up to full scale");
    int wrong = 0;
    for (int i = 0; i < N * 2; i++)
        in[i] = rand() % 20000 - 10000; // room for the mix
    run(0, true);
    for (int i = N - 4410; i < N - delay; i++) // once the gain has settled
        wrong += abs(out[(i + delay) * 2] - (int)((in[i * 2] + in[i * 2 + 1]) * sqrt(0.5))) > 10 || out[(i + delay) * 2 + 1] != out[(i + delay) * 2];
    CHECK(!wrong, "mono: 0.707 of each side, on both");
    double one = 0, mix = 0; // two sides that have nothing in common, and full scale
    for (int i = 0; i < N * 2; i++)
        in[i] = 32767 * sin(2 * M_PI * (i & 1 ? 440 : 1000) * (i / 2) / 44100) * 0.7;
    run(0, true);
    for (int i = N - 44100; i < N; i++)
        one += (double)in[i * 2] * in[i * 2], mix += (double)out[i * 2] * out[i * 2];
    CHECK(fabs(10 * log10(mix / one)) < 0.1, "mono: two different sides are as loud as one of them alone (%.2f dB)", 10 * log10(mix / one));
    sine(200, 1);
    run(0, true);
    double full = distortion(200, &level);
    CHECK(level > 0.99 && level <= 1.001 && full < 1, "mono: the same full tone on both sides stays at full scale: %.3f, %.2f%% distortion", level, full);

    sine(1000, 0.25);
    run(6, false);
    double d = distortion(1000, &level);
    CHECK(fabs(level - 0.25 * pow(10, 0.3)) < 0.001 && d < 0.1, "a quiet tone: %.3f of full scale from 0.250, %.3f%% distortion", level, d);
    for (int hz = 100; hz <= 8000; hz *= 3)
    {
        sine(hz, 0.9);
        run(6, false);
        d = distortion(hz, &level);
        CHECK(d < 1 && level > 0.9, "a loud tone at %d Hz: %.3f of full scale from 0.900, %.2f%% distortion", hz, level, d);
    }

    // Peaks of any size out of silence: the cast at the end must never have to cut
    for (int i = 0; i < N; i++)
        in[i * 2] = in[i * 2 + 1] = rand() % 500 == 0 ? (rand() & 1 ? 32767 : -32768) : (rand() % 6000) - 3000;
    run(6, false);
    double worst = 0;
    for (int i = 1000; i < N - delay; i++)
        if (abs(in[i * 2]) >= 32767)
            worst = fmax(worst, fabs(out[(i + delay) * 2]));
    CHECK(worst <= 32768, "single peaks stay at full scale: %.0f", worst);
    return failures;
}
