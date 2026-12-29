// Runs Space Cadet on a PC with no screen: scripted buttons, pictures and sound written to files.
// Needs your own copy of the game's data files (they are not in this repository). See README.md here.
// Copyright (C) 2026 wilcox101-maker. Licence: MIT, as the engine.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "spacecadet.h"

void pin_fatal(const char *message)
{
    printf("stopped: %s\n", message);
    exit(1);
}

static void write_ppm(const char *name, int w, int h, const std::vector<uint8_t> &rgb)
{
    FILE *f = fopen(name, "wb");
    fprintf(f, "P6\n%d %d\n255\n", w, h);
    fwrite(rgb.data(), 1, rgb.size(), f);
    fclose(f);
}

int main(int argc, char **argv)
{
    if (argc < 2)
    {
        printf("usage: harness FOLDER/ [frames] [idle|soak]   (FOLDER holds PINBALL.DAT; pictures go to the current folder;\n"
               "       with \"idle\" no button is pressed, so the sound file holds the music alone;\n"
               "       with \"soak\" the buttons are pressed at made-up moments, for long unattended runs)\n");
        return 2;
    }
    const bool soak = argc > 3 && !strcmp(argv[3], "soak");
    const int rate = 22050, frames = argc > 2 ? atoi(argv[2]) : 1500;
    const char *error = pin_init(argv[1], rate);
    if (error)
        pin_fatal(error);

    FILE *pcm = fopen("sound.raw", "wb");
    std::vector<int16_t> samples(rate / 60 + 1);
    std::vector<uint16_t> small(PIN_OUT_WIDTH * PIN_OUT_HEIGHT);
    long loud = 0;
    for (int n = 0; n < frames; n++)
    {
        // Every 10 seconds: hold the plunger for a second and a bit. The flippers take turns all the time.
        uint32_t pad = argc > 3 && !soak ? 0 : (n % 600 > 300 && n % 600 < 380 ? PIN_KEY_PLUNGER : 0) | (n / 20 % 2 ? PIN_KEY_LEFT : PIN_KEY_RIGHT);
        if (soak)
        {
            // Long unattended play: each flipper flips at made-up moments, the plunger fires every four seconds,
            // a bump now and then, and a new game every three minutes. Same buttons on every run.
            static uint32_t seed = 12345, held = 0;
            seed = seed * 1664525u + 1013904223u;
            if ((seed >> 24) < 20)
                held ^= PIN_KEY_LEFT;
            if ((seed >> 16 & 255) < 20)
                held ^= PIN_KEY_RIGHT;
            pad = held | (n % 240 < 70 ? PIN_KEY_PLUNGER : 0) | ((seed >> 8 & 4095) == 7 ? PIN_KEY_NUDGE_UP : 0);
            if (n % 10800 == 10799)
                pin_new_game();
        }
        pin_frame(pad, 1000.0f / 60.0f);
        int count = (int)((long long)rate * (n + 1) / 60 - (long long)rate * n / 60); // long long: past 97,000 frames an int overflows
        pin_audio(samples.data(), count);
        fwrite(samples.data(), 2, count, pcm);
        for (int i = 0; i < count; i++)
            loud += samples[i] > 1000 || samples[i] < -1000;

        if (pin_high_scores_changed())
            printf("frame %d: a score went into the high score list; best is now %d\n", n, pin_high_score(0));

        // PIN_NO_PICTURES=1 leaves the pictures out, for long runs
        if (!getenv("PIN_NO_PICTURES") && ((soak ? n % 1800 == 1799 : n % 60 == 59) || n == frames - 1))
        {
            int w, h;
            const uint8_t *picture = pin_picture(&w, &h);
            const uint32_t *palette = pin_palette();
            std::vector<uint8_t> rgb(w * h * 3);
            for (int i = 0; i < w * h; i++)
            {
                uint32_t c = palette[picture[i]];
                rgb[i * 3] = c >> 16, rgb[i * 3 + 1] = c >> 8, rgb[i * 3 + 2] = c;
            }
            char name[64];
            snprintf(name, sizeof name, "frame-%04d.ppm", n);
            write_ppm(name, w, h, rgb);

            pin_scale(small.data());
            rgb.resize(PIN_OUT_WIDTH * PIN_OUT_HEIGHT * 3);
            for (int i = 0; i < PIN_OUT_WIDTH * PIN_OUT_HEIGHT; i++)
            {
                uint16_t c = small[i] << 8 | small[i] >> 8;
                rgb[i * 3] = (c >> 11) * 255 / 31, rgb[i * 3 + 1] = (c >> 5 & 63) * 255 / 63, rgb[i * 3 + 2] = (c & 31) * 255 / 31;
            }
            snprintf(name, sizeof name, "kit-%04d.ppm", n);
            write_ppm(name, PIN_OUT_WIDTH, PIN_OUT_HEIGHT, rgb);
        }
    }
    fclose(pcm);
    printf("high scores:");
    for (int i = 0; i < 5; i++)
        printf(" %d", pin_high_score(i));
    printf("\n");
    printf("%d frames, music %s, sound files %s, %ld samples louder than 1000 of %ld\n", frames, pin_has_music() ? "found" : "missing", pin_has_sound() ? "found" : "missing",
           loud, (long)rate * frames / 60);
    return 0;
}
