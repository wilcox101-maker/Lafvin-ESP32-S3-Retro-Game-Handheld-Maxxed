// Plays a SNES game without a screen and checks the save states: check <rom> [frames]
// With SHOTS=<name> the picture halfway and the last one are kept as <name>-1.ppm and <name>-2.ppm.
// Prints two numbers, one made of every picture and one of every sound, to compare two versions of the core with.
// HIDE=n hides n frames after every drawn one, as the kit does. With ALONE=1 one thread does everything; otherwise the
// sound processor and the drawing have a thread each, as on the kit, and the numbers must be the same.
// KEEP=<file> keeps the save, and what the 200 frames after it gave in <file>.txt. OLD=<file> loads such a save, made by
// another version of the core with the same game and frames, and expects the same 200 frames. Every version must still
// load the saves of the released ones: 1.0.20 is 04fef12. (The files hold the game's data: keep them to yourself.)
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "snes_core.h"

#define PIXELS (SNES_CORE_WIDTH * SNES_CORE_HEIGHT)
static uint16_t pictures[2][SNES_CORE_WIDTH * SNES_CORE_ROWS], *picture = pictures[0]; // the last one finished
static sem_t work, draw_work;
static int hide;
static uint32_t picture_number;
static int at, moving; // frames played, frames that differ from the one before

void *snes_core_fast_memory(size_t size) { return calloc(1, size); }

static void wake(void) { sem_post(&work); }
static void *helper(void *arg)
{
    for (;;)
    {
        sem_wait(&work);
        while (snes_core_help()) continue;
    }
}

static void draw_wake(void) { sem_post(&draw_work); }
static void *drawer(void *arg)
{
    for (;;)
    {
        sem_wait(&draw_work);
        while (snes_core_draw()) continue;
    }
}

// Called by the drawing thread too, but only for one picture at a time
static void finished(uint16_t *p)
{
    moving += memcmp(p, picture, PIXELS * 2) != 0;
    picture = p;
    for (int i = 0; i < PIXELS; i++) picture_number = (picture_number ^ p[i]) * 16777619u;
}

static void shot(int n)
{
    char name[600];
    if (!getenv("SHOTS") || !*getenv("SHOTS")) return;
    snprintf(name, sizeof(name), "%s-%d.ppm", getenv("SHOTS"), n);
    FILE *f = fopen(name, "wb");
    if (!f) return;
    fprintf(f, "P6 %d %d 255\n", SNES_CORE_WIDTH, SNES_CORE_HEIGHT);
    for (int i = 0; i < SNES_CORE_WIDTH * SNES_CORE_HEIGHT; i++)
        fputc(picture[i] >> 11 << 3, f), fputc((picture[i] >> 5 & 63) << 2, f), fputc((picture[i] & 31) << 3, f);
    fclose(f);
}

#define START 2166136261u
static uint32_t play(int frames, uint32_t h)
{
    static int16_t sound[2 * SNES_CORE_SAMPLES_PAL];
    int samples = snes_core_is_pal() ? SNES_CORE_SAMPLES_PAL : SNES_CORE_SAMPLES_NTSC;
    for (; frames--; at++)
    {
        int k = at / 20 % 12; // Start, B, then right for a while
        static int next;
        bool draw = at % (hide + 1) == 0;
#ifdef SNES_CORE_BEFORE_DRAWER // to compare with a version that had no such thread
        snes_core_frame(pictures[next], at <= 200 ? 0 : k == 0 ? SNES_PAD_START : k == 4 ? SNES_PAD_B : k > 6 ? SNES_PAD_RIGHT : 0, draw);
        if (draw) finished(pictures[next]);
#else
        if (draw && snes_core_unfinished() > 1) snes_core_finish(); // its memory is still in use
        snes_core_frame(pictures[next], at <= 200 ? 0 : k == 0 ? SNES_PAD_START : k == 4 ? SNES_PAD_B : k > 6 ? SNES_PAD_RIGHT : 0, draw);
#endif
        next ^= draw;
        snes_core_sound(sound, samples);
        for (int i = 0; i < samples * 2; i++) h = (h ^ (uint16_t)sound[i]) * 16777619u;
    }
#ifndef SNES_CORE_BEFORE_DRAWER
    snes_core_finish();
#endif
    return h;
}

// The numbers of 200 frames
static uint64_t try(void)
{
    picture_number = START;
    uint32_t sound = play(200, START);
    return (uint64_t)picture_number << 32 | sound;
}

static void copy(const char *from, const char *to, long size, int change)
{
    static char data[1 << 20];
    FILE *f = fopen(from, "rb");
    size_t n = fread(data, 1, sizeof(data), f);
    fclose(f);
    if (size < 0) size += n;
    if (change >= 0) data[change] ^= 1;
    f = fopen(to, "wb");
    fwrite(data, 1, size, f);
    fclose(f);
}

#define EXPECT(what) do { if (!(what)) { printf("FAILED: %s\n", #what); return 1; } } while (0)

int main(int argc, char **argv)
{
    FILE *f = argc > 1 ? fopen(argv[1], "rb") : NULL;
    if (!f) return puts("check <rom> [frames]"), 2;
    fseek(f, 0, SEEK_END);
    size_t size = ftell(f);
    uint8_t *rom = malloc(size);
    rewind(f);
    EXPECT(fread(rom, size, 1, f) == 1);
    const char *why = snes_core_start(rom, size);
    if (why) return printf("not started: %s\n", why), 3;
    if (!getenv("ALONE"))
    {
        pthread_t thread;
        sem_init(&work, 0, 0);
        snes_core_set_helper(&wake);
        pthread_create(&thread, NULL, &helper, NULL);
    }
#ifndef SNES_CORE_BEFORE_DRAWER
    bool alone = getenv("ALONE");
    snes_core_set_drawer(alone ? NULL : &draw_wake, &finished);
    if (!alone)
    {
        pthread_t thread;
        sem_init(&draw_work, 0, 0);
        pthread_create(&thread, NULL, &drawer, NULL);
    }
#endif
    if (getenv("HIDE")) hide = atoi(getenv("HIDE"));
    picture_number = START;
    int frames = argc > 2 ? atoi(argv[2]) : 3000;
    uint32_t number = play(frames / 2, START);
    shot(1);
    number = play(frames - frames / 2, number);
    shot(2);
    printf("%08x %08x moving %d ", picture_number, number, moving);

    char name[64], bad[64];
    snprintf(name, sizeof(name), "/tmp/snes-check-%d.sav", getpid());
    snprintf(bad, sizeof(bad), "%s.bad", name);
    EXPECT(snes_core_save(name));
    int start = at;
    uint64_t first = try();
    at = start;
    EXPECT(snes_core_load(name));
    EXPECT(try() == first);
    if (getenv("KEEP"))
    {
        char text[600];
        snprintf(text, sizeof(text), "%s.txt", getenv("KEEP"));
        EXPECT(snes_core_load(name) && snes_core_save(getenv("KEEP")));
        f = fopen(text, "w");
        EXPECT(f && fprintf(f, "%016llx\n", (unsigned long long)first) > 0 && fclose(f) == 0);
    }
    if (getenv("OLD"))
    {
        char text[600];
        unsigned long long before;
        snprintf(text, sizeof(text), "%s.txt", getenv("OLD"));
        f = fopen(text, "r");
        EXPECT(f && fscanf(f, "%llx", &before) == 1 && fclose(f) == 0);
        EXPECT(first == before);
        EXPECT(snes_core_load(getenv("OLD")));
        at = start;
        EXPECT(try() == before);
        printf("old save all right ");
    }
    // Files that must be refused, and leave the running game alone
    EXPECT(snes_core_load(name));
    copy(name, bad, -1, -1);
    EXPECT(!snes_core_load(bad));
    copy(name, bad, 0, -1);
    EXPECT(!snes_core_load(bad));
    copy(name, bad, 100, 0);
    EXPECT(!snes_core_load(bad));
    EXPECT(!snes_core_load("/nowhere"));
    at = start;
    EXPECT(try() == first);
    snes_core_reset(true);
    play(60, START);
    remove(name), remove(bad);
    puts("saves all right");
    return 0;
}
