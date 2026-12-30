// Host test for launcher/main/avi.c and jpegframe.c. Prints what it finds; the last pictures can be written as .ppm.
//   cc -O2 -Ilauncher/main tools/tests/test_avi.c launcher/main/avi.c launcher/main/jpegframe.c launcher/main/tjpgd.c -o /tmp/test_avi
//   /tmp/test_avi film.avi [bad | frames to expect] [raw rgb24 reference, one picture after the other]
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "avi.h"
#include "jpegframe.h"

static int failures = 0;
#define CHECK(cond, ...) do { printf((cond) ? "ok    " : "FAIL  "); printf(__VA_ARGS__); printf("\n"); failures += !(cond); } while (0)

int main(int argc, char **argv)
{
    static uint16_t pixels[640 * 480];
    static uint8_t want[640 * 480 * 3];
    const char *reason = NULL;
    avi_t *avi = argc > 1 ? avi_open(argv[1], &reason) : NULL;
    if (argc > 2 && !strcmp(argv[2], "bad"))
    {
        CHECK(!avi, "refuses %s: %s", argv[1], reason);
        avi_close(avi);
        return failures;
    }
    CHECK(avi != NULL, "opens (%s)", reason ? reason : "fine");
    if (!avi)
        return 1;
    const avi_info_t *info = avi_info(avi);
    printf("      %dx%d, %d pictures at %.2f a second, sound 0x%02x %d Hz %d channels\n", info->width, info->height, info->frames,
           (double)info->rate / info->scale, info->audio_format, info->audio_rate, info->audio_channels);

    FILE *ref = argc > 3 ? fopen(argv[3], "rb") : NULL;
    void *work = malloc(JPEGFRAME_WORK_SIZE);
    int frames = 0, decoded = 0;
    size_t size, sound = 0;
    double error = 0;
    avi_chunk_t type;
    jpegframe_init();
    while ((type = avi_next(avi, &size)) != AVI_END)
    {
        uint8_t *data = malloc(size + 1);
        if (!avi_read(avi, data, size))
        {
            free(data);
            break;
        }
        if (type == AVI_AUDIO)
            sound += size;
        else
        {
            frames++;
            const bool good = size == 0 || jpegframe_decode(data, size, work, pixels, 640, 640, 480);
            decoded += good;
            if (ref && size && good && fread(want, info->width * info->height * 3, 1, ref) == 1)
                for (int i = 0; i < info->width * info->height; i++)
                {
                    const uint16_t p = pixels[i / info->width * 640 + i % info->width];
                    error += pow((p >> 11) * 255 / 31.0 - want[i * 3], 2) + pow(((p >> 5) & 63) * 255 / 63.0 - want[i * 3 + 1], 2)
                             + pow((p & 31) * 255 / 31.0 - want[i * 3 + 2], 2);
                }
        }
        free(data);
    }
    printf("      %d pictures found, %d decoded, %d bytes of sound\n", frames, decoded, (int)sound);
    if (argc > 2)
        CHECK(frames == atoi(argv[2]) && decoded == frames && info->frames == frames, "all %s pictures", argv[2]);
    if (ref)
    {
        const double rms = sqrt(error / ((double)decoded * info->width * info->height * 3));
        CHECK(rms < 8, "looks like the reference (RMS difference %.2f of 255)", rms);
        fclose(ref);
    }
    if (info->frames > 20)
    {
        const int half = avi_seek(avi, frames / 2);
        int rest = 0;
        while ((type = avi_next(avi, &size)) != AVI_END)
            rest += type == AVI_VIDEO;
        CHECK(half == frames / 2 && abs(half + rest - frames) <= 2, "seek to %d leaves %d", half, rest);
        CHECK(avi_seek(avi, 1 << 30) == frames - 1 && avi_seek(avi, -7) == 0, "seek past both ends");
    }
    avi_close(avi);
    free(work);
    return failures != 0;
}
