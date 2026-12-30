// Host test of the arcade's rule for leaving out pictures (retro-core/main/arcade_pace.h), with a model of the
// sound buffer and frame times worked out from a kit's log (bench row 111, Xevious on 1.46-lafvin.16).
// cc -I retro-core/main tools/tests/test_arcade_pace.c -o /tmp/t && /tmp/t
#include <stdio.h>
#include "arcade_pace.h"

#define PERIOD 16500 // 60.606 pictures a second
#define SPARE  6000  // The sound runs dry when the game lags more: 720 samples of buffer, 528 a frame, 32 kHz

static pace_t p;
static bool skip;
static int failed;

// Returns pictures left out per 1000 frames. dry: frames in which the sound stopped. spread: us up and down by turns
static int play(const char *name, int frames, int draw, int game, int spread, int *dry)
{
    int left_out = 0, lag = 0;
    *dry = 0;
    for (int i = 0; i < frames; i++)
    {
        int work = game + (skip ? 0 : draw) + ((i / 4) % 2 ? spread : -spread);
        lag += work + 150 - PERIOD; // 150 us: handing over the sound
        if (lag < 0)
            lag = 0;
        if (lag > SPARE)
            (*dry)++, lag = SPARE;
        left_out += skip;
        skip = pace_next(&p, work, PERIOD, !skip, false);
    }
    left_out = left_out * 1000 / frames;
    printf("%-34s %4d of 1000 left out, sound dry %d times, level %d\n", name, left_out, *dry, p.level);
    return left_out;
}

#define CHECK(x) do { if (!(x)) printf("FAILED line %d: %s\n", __LINE__, #x), failed = 1; } while (0)

int main(void)
{
    int dry, n;
    n = play("calm, 84% busy", 600, 7460, 6400, 400, &dry);
    CHECK(n == 0 && !dry && p.level == 0);
    n = play("Xevious' busy scene, 99%", 600, 9940, 6400, 300, &dry);
    CHECK(n < 100 && !dry && p.level == 0);
    n = play("3% too much, as on the kit", 600, 10600, 6400, 300, &dry);
    CHECK(n > 0 && n < 200 && !dry && p.level == 0); // The system's rule left out 500
    n = play("calm again", 600, 7460, 6400, 400, &dry);
    CHECK(n < 5 && !dry && p.level == 0); // Every picture is back at once
    n = play("NES, SMB3: 26% + 20% to draw", 600, 3300, 4300, 400, &dry);
    CHECK(n == 0 && !dry && p.level == 0);
    n = play("30% too much", 600, 15000, 6400, 300, &dry);
    CHECK(n > 250 && n <= 500 && !dry); // Every second: time won cannot be saved up beyond a full sound buffer
    n = play("the game alone takes too long", 600, 9000, 18000, 0, &dry);
    CHECK(n > 800 && n < 850 && p.level == 5); // Slow, but still a picture in six
    n = play("calm after that", 600, 7460, 6400, 400, &dry);
    CHECK(n < 10 && p.level == 0);

    // One hitch of a tenth of a second (the card) costs a few pictures, not a stretch of them
    skip = pace_next(&p, 100000, PERIOD, true, false);
    n = play("after a hitch", 60, 7460, 6400, 400, &dry);
    CHECK(n <= 60);
    // The screen is still busy with the last picture
    CHECK(pace_next(&(pace_t){0}, 5000, PERIOD, true, true));
    CHECK(!pace_next(&(pace_t){0}, 5000, PERIOD, false, true));
    puts(failed ? "FAILED" : "OK");
    return failed;
}
