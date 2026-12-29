// Host test for launcher/main/mp3file.c. Give it an MP3 file, and optionally what the file should hold.
//   cc -O2 -Ilauncher/main tools/tests/test_mp3file.c launcher/main/mp3file.c -lm -o /tmp/test_mp3file
//   /tmp/test_mp3file song.mp3 [reference.pcm (s16le, the file's own channels)] [seconds] [title] [artist]
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mp3file.h"

static int failures = 0;
#define CHECK(cond, ...) do { printf((cond) ? "ok    " : "FAIL  "); printf(__VA_ARGS__); printf("\n"); failures += !(cond); } while (0)

int main(int argc, char **argv)
{
    static int16_t pcm[MP3FILE_MAX_FRAMES * 2];
    if (argc < 2)
        return 2;
    void *scratch = malloc(mp3file_scratch_size());
    mp3file_t *mp3 = mp3file_open(argv[1], scratch);
    if (argc > 2 && !strcmp(argv[2], "bad"))
    {
        CHECK(!mp3, "refuses %s", argv[1]);
        return failures;
    }
    CHECK(mp3 != NULL, "opens %s", argv[1]);
    if (!mp3)
        return 1;
    const mp3file_info_t *info = mp3file_info(mp3);
    printf("      %d Hz, %d channels, %d kbit/s, %d s, '%s' by '%s', scratch %d bytes\n", info->sample_rate, info->channels,
           info->bitrate, info->duration, info->title, info->artist, (int)mp3file_scratch_size());

    FILE *ref = argc > 2 && argv[2][0] ? fopen(argv[2], "rb") : NULL;
    long total = 0, compared = 0;
    double error = 0;
    int n;
    while ((n = mp3file_read(mp3, pcm)) > 0)
    {
        for (int i = 0; ref && i < n; i++)
        {
            int16_t want[2];
            if (fread(want, 2, info->channels, ref) != (size_t)info->channels)
                break;
            for (int c = 0; c < info->channels; c++, compared++)
                error += pow(pcm[i * 2 + c] - want[c], 2);
        }
        total += n;
    }
    if (ref)
    {
        double rms = compared ? sqrt(error / compared) : 1e9;
        CHECK(compared > 0 && rms < 1.0, "same sound as the reference (%ld samples, RMS difference %.3f)", compared, rms);
        fclose(ref);
    }
    const double seconds = (double)total / info->sample_rate;
    CHECK(total > 0, "plays to the end: %.2f s", seconds);
    if (argc > 3)
    {
        CHECK(fabs(seconds - atof(argv[3])) < 0.2, "length %.2f s, expected %s", seconds, argv[3]);
        CHECK(abs(info->duration - (int)atof(argv[3])) <= 1, "duration shown %d s", info->duration);
    }
    if (argc > 4)
        CHECK(!strcmp(info->title, argv[4]), "title '%s'", info->title);
    if (argc > 5)
        CHECK(!strcmp(info->artist, argv[5]), "artist '%s'", info->artist);
    if (info->duration > 3)
    {
        int half = mp3file_seek(mp3, info->duration / 2);
        for (total = 0; (n = mp3file_read(mp3, pcm)) > 0;)
            total += n;
        double rest = (double)total / info->sample_rate;
        CHECK(fabs(half + rest - seconds) < 1.5, "seek to %d s leaves %.2f s", half, rest);
        CHECK(mp3file_seek(mp3, info->duration + 100) == info->duration, "seek past the end stops at the end");
        mp3file_read(mp3, pcm);
        CHECK(mp3file_seek(mp3, -5) == 0 && mp3file_read(mp3, pcm) > 0, "seek before the start plays from the start");
    }
    mp3file_close(mp3);
    free(scratch);
    return failures != 0;
}
