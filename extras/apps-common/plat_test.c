// Stand-in for plat_kit.c in the tests, on a PC and in QEMU alike: keys come from the file test/keys.txt on the card,
// the time only moves when the app waits, and every picture gives a checksum, so both must print the same.
// Lines of keys.txt: press A | press OPTION+A | hold A 900 | wait 1000 | shot name | dump name | time 1798650000 (at the top) | # comment
// MIT licence, see extras/LICENCE.txt.
#include "ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef ESP_PLATFORM
#include <esp_heap_caps.h>
#include <esp_rom_sys.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#define print esp_rom_printf
#else
#define print printf
#endif

static int64_t clock_ms;
static time_t wall = 1798650000; // 30 December 2026, 17:00 UTC
static const uint16_t *shown;
static uint16_t *sent; // what the screen shows: parts are sent on their own
static uint32_t sound_sum;
static char *script, *line;

static uint32_t checksum(uint32_t sum, const void *data, size_t size)
{
    for (const uint8_t *c = data; size--; c++)
        sum = (sum ^ *c) * 16777619; // FNV-1a
    return sum;
}

#ifdef ESP_PLATFORM
// Leaves no more fast memory than the launcher has while Wi-Fi is on: 63 KB, in pieces of up to 31 KB. The kit's
// screen and sound need about 25 KB of it, which nothing in QEMU asks for, so that goes as well.
static void squeeze(void)
{
    const uint32_t kind = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
    print("TEST memory at the start: %d KB fast, largest %d KB\n", (int)heap_caps_get_free_size(kind) / 1024, (int)heap_caps_get_largest_free_block(kind) / 1024);
    while (heap_caps_get_largest_free_block(kind) > 31 * 1024)
        if (!heap_caps_malloc(heap_caps_get_largest_free_block(kind) - 31 * 1024 > 2048 ? heap_caps_get_largest_free_block(kind) - 31 * 1024 : 2048, kind))
            break;
    while (heap_caps_get_free_size(kind) > 38 * 1024)
        if (!heap_caps_malloc(2048, kind))
            break;
    print("TEST memory left: %d KB fast, largest %d KB\n", (int)heap_caps_get_free_size(kind) / 1024, (int)heap_caps_get_largest_free_block(kind) / 1024);
}
#endif

static void finish(const char *why)
{
#ifdef ESP_PLATFORM
    const uint32_t kind = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
    print("TEST least memory: %d KB fast, %d KB main, stack left %d\n", (int)heap_caps_get_minimum_free_size(kind) / 1024,
          (int)heap_caps_get_minimum_free_size(MALLOC_CAP_SPIRAM) / 1024, (int)uxTaskGetStackHighWaterMark(NULL));
#endif
    print("TEST sound %08x\nTEST end: %s\n", (unsigned)sound_sum, why);
#ifdef ESP_PLATFORM
    while (true)
        vTaskDelay(100);
#else
    exit(0);
#endif
}

static void take_picture(const char *name)
{
    print("TEST shot %s %08x\n", name, (unsigned)(shown ? checksum(2166136261u, shown, KIT_WIDTH * KIT_HEIGHT * 2) : 0));
#ifndef ESP_PLATFORM
    char path[256];
    snprintf(path, sizeof(path), "%s/%s.ppm", getenv("SHOTS") ? getenv("SHOTS") : ".", name);
    FILE *fp = shown ? fopen(path, "wb") : NULL;
    if (!fp)
        return;
    fprintf(fp, "P6\n%d %d\n255\n", KIT_WIDTH, KIT_HEIGHT);
    for (int i = 0; i < KIT_WIDTH * KIT_HEIGHT; i++)
    {
        const uint16_t c = shown[i];
        fputc((c >> 11) * 255 / 31, fp);
        fputc((c >> 5 & 63) * 255 / 63, fp);
        fputc((c & 31) * 255 / 31, fp);
    }
    fclose(fp);
#endif
}

static void start(void)
{
    static const char none[] = "";
#ifdef ESP_PLATFORM
    squeeze();
#endif
    script = card_load(CARD "/test/keys.txt", NULL, 256 * 1024);
    line = script ? script : strdup(none);
    if (strncmp(line, "time ", 5) == 0)
        wall = atoll(line + 5);
}

static uint32_t button(const char *name)
{
    const char *more = strchr(name, '+'); // held together
    if (more)
    {
        char one[16];
        snprintf(one, sizeof(one), "%.*s", (int)(more - name), name);
        return button(one) | button(more + 1);
    }
    static const char *const names[] = {"UP", "DOWN", "LEFT", "RIGHT", "A", "B", "START", "SELECT", "MENU", "OPTION"};
    for (int i = 0; i < 10; i++)
        if (strcmp(names[i], name) == 0)
            return 1u << i;
    print("TEST unknown button %s\n", name);
    return 0;
}

uint32_t plat_buttons(void)
{
    static int64_t until, quiet_until;
    static uint32_t held;
    if (clock_ms < until)
        return held;
    if (clock_ms < quiet_until)
        return 0;
    held = 0;
    while (*line)
    {
        char command[16] = "", name[64] = "";
        int ms = 0;
        const int fields = sscanf(line, "%15s %63s %d", command, name, &ms);
        const bool empty = *line == '\n';
        line += strcspn(line, "\n");
        line += *line == '\n';
        if (empty || fields < 1 || command[0] == '#' || strcmp(command, "time") == 0)
            continue;
        if (strcmp(command, "shot") == 0)
        {
            take_picture(name);
            continue;
        }
#ifdef ESP_PLATFORM
        if (strcmp(command, "dump") == 0) // the whole picture on the serial line, to see why a checksum differs
        {
            for (int i = 0; shown && i < KIT_WIDTH * KIT_HEIGHT; i++)
                print("%s%04x", i % KIT_WIDTH ? "" : "\nDUMP ", shown[i]);
            print("\n");
            continue;
        }
#endif
        if (strcmp(command, "wait") == 0)
            quiet_until = clock_ms + atoi(name);
        else
        {
            if (strcmp(command, "dump") == 0)
                continue;
            held = button(name);
            until = clock_ms + (strcmp(command, "hold") == 0 ? ms : 40);
            quiet_until = until + 40;
        }
        return held;
    }
    finish("no more keys");
    return 0;
}

int64_t plat_ms(void)
{
    return clock_ms;
}

time_t plat_time(void)
{
    return wall + clock_ms / 1000;
}

int64_t plat_time_ms(void)
{
    return wall * 1000LL + clock_ms;
}

void plat_set_time(time_t now)
{
    wall = now - clock_ms / 1000;
}

void plat_delay(int ms)
{
    clock_ms += ms;
#ifdef ESP_PLATFORM
    static int count;
    if (++count % 64 == 0)
        vTaskDelay(1); // the other tasks want to live too
#endif
}

void plat_show_part(const uint16_t *screen, int x, int y, int width, int height)
{
    if (!sent)
        shown = sent = plat_alloc(KIT_WIDTH * KIT_HEIGHT * 2);
    for (int row = y; sent && row < y + height; row++)
        memcpy(sent + row * KIT_WIDTH + x, screen + row * KIT_WIDTH + x, width * 2);
}

void plat_show(const uint16_t *screen)
{
    plat_show_part(screen, 0, 0, KIT_WIDTH, KIT_HEIGHT);
}

void plat_light(int percent)
{
    print("TEST light %d\n", percent);
}

void plat_sound(const int16_t *samples, size_t frames, int volume)
{
    static size_t rest;
    sound_sum = checksum(sound_sum + volume, samples, frames * 4);
    rest += frames;
    clock_ms += rest / 32;
    rest %= 32;
}

bool plat_card_space(uint64_t *total, uint64_t *free)
{
    *total = 32ull << 30;
    *free = 30ull << 30;
    return true;
}

void *plat_alloc(size_t size)
{
    static bool started;
    if (!started)
    {
        started = true;
        start();
    }
#ifdef ESP_PLATFORM
    return heap_caps_calloc(1, size, MALLOC_CAP_SPIRAM);
#else
    return calloc(1, size);
#endif
}

void plat_restart(void)
{
    finish("back to the launcher");
}
