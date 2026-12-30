// Checks that a loaded pinball game goes on exactly as the saved one did. Run it twice, in one empty folder:
//   save_test TABLE.DAT write FRAMES   plays, saves every 10 seconds, and notes a number for every frame's picture
//   save_test TABLE.DAT check FRAMES   a fresh start: loads each save, saves it again (the file must be the same),
//                                      plays on to the next one and compares every picture and then the whole state
// Copyright (C) 2026 wilcox101-maker. Licence: MIT, as the engine.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "spacecadet.h"

static const int STEP = 607; // a little over 10 seconds, so that the saves do not fall in step with the buttons

void pin_fatal(const char *message)
{
    printf("stopped: %s\n", message);
    exit(1);
}

static uint32_t mix(uint32_t n)
{
    n = (n ^ n >> 16) * 0x45d9f3bu;
    n = (n ^ n >> 16) * 0x45d9f3bu;
    return n ^ n >> 16;
}

// Made-up play that depends on nothing but the frame's number
static uint32_t buttons(int n)
{
    return (mix(n / 9) % 3 == 0 ? PIN_KEY_LEFT : 0) | (mix(n / 11 + 5000000) % 3 == 0 ? PIN_KEY_RIGHT : 0) |
           (n % 240 < 70 ? PIN_KEY_PLUNGER : 0) | (mix(n) % 700 == 7 ? PIN_KEY_NUDGE_UP : 0) |
           (mix(n) % 900 == 8 ? PIN_KEY_NUDGE_LEFT : 0);
}

static uint32_t play(int n)
{
    // The high score list belongs to the machine, not to the saved game, and the table reacts to a new best score
    if (n % STEP == 0)
        for (int i = 0; i < 5; i++)
            pin_set_high_score(i, 0);
    static int16_t sound[400];
    if (n % 5000 == 4999)
        pin_new_game();
    pin_frame(buttons(n), 1000.0f / 60.0f);
    pin_audio(sound, 367);
    int w, h;
    const uint8_t *picture = pin_picture(&w, &h);
    uint32_t sum = 2166136261u;
    for (int i = 0; i < w * h; i++)
        sum = (sum ^ picture[i]) * 16777619u;
    return sum;
}

static std::vector<uint8_t> contents(const std::string &name)
{
    std::vector<uint8_t> all;
    if (FILE *f = fopen(name.c_str(), "rb"))
    {
        uint8_t part[4096];
        for (size_t got; (got = fread(part, 1, sizeof part, f)) > 0;)
            all.insert(all.end(), part, part + got);
        fclose(f);
    }
    return all;
}

int main(int argc, char **argv)
{
    if (argc < 4)
    {
        printf("usage: save_test TABLE.DAT write|check FRAMES\n");
        return 2;
    }
    const bool check = !strcmp(argv[2], "check");
    const int frames = atoi(argv[3]);
    if (const char *error = pin_init(argv[1], 22050))
        pin_fatal(error);

    auto save_name = [](int n) { return "save-" + std::to_string(n) + ".pin"; };
    std::vector<uint32_t> sums(frames);
    if (!check)
    {
        for (int n = 0; n < frames; n++)
        {
            if (n % STEP == 0 && !pin_save_state(save_name(n).c_str()))
                printf("frame %d: could not save\n", n);
            sums[n] = play(n);
        }
        FILE *f = fopen("frames.bin", "wb");
        fwrite(sums.data(), 4, frames, f);
        fclose(f);
        printf("%d saves written, the last of %zu bytes\n", (frames - 1) / STEP + 1, contents(save_name((frames - 1) / STEP * STEP)).size());
        return 0;
    }

    FILE *f = fopen("frames.bin", "rb");
    if (!f || fread(sums.data(), 4, frames, f) != (size_t)frames)
        pin_fatal("no frames.bin, run \"write\" first");
    fclose(f);
    int bad = 0, saves = 0;
    std::vector<int> starts;
    for (int n = 0; n < frames; n += STEP)
        starts.push_back(n);
    // Backwards, so that each load has a different game to clear away
    std::reverse(starts.begin(), starts.end());
    for (int start : starts)
    {
        saves++;
        auto trouble = [&](const char *what, int n) { bad++; printf("save %d: %s at frame %d\n", start, what, n); };
        if (int why = pin_load_state(save_name(start).c_str()))
        {
            trouble(why == PIN_LOAD_OTHER ? "refused" : "not read", start);
            continue;
        }
        pin_save_state("again.pin");
        if (contents("again.pin") != contents(save_name(start)))
            trouble("saved again, the file differs", start);
        int end = std::min(start + STEP, frames), n = start;
        while (n < end && play(n) == sums[n])
            n++;
        if (n < end)
            trouble("the picture differs", n);
        else if (end < frames)
        {
            pin_save_state("again.pin");
            if (contents("again.pin") != contents(save_name(end)))
                trouble("the state differs", end);
        }
    }
    printf("%d saves checked, %d faults\n", saves, bad);
    return bad != 0;
}
