// Kit test on a PC: made-up facts, buttons from a list, and a picture of every page. Also checks buttons.c.
// MIT licence, see extras/LICENCE.txt.
#include "../../../../extras/kit-test/main/facts.h"
#include "../../../../extras/kit/kit_font.h"
#include <assert.h>
#include <kit.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int frame, shots;
static uint16_t last[KIT_WIDTH * KIT_HEIGHT];
static int light = -1;

// One letter a step of 10 frames, held for the first 5: u d l r a b s(tart) e(select) m(enu) o(ption), . = nothing,
// M = menu for 70 frames, ! = take a picture
static const char *keys = ".!da!rrrrrrr!r!r!bda!uura!s.b!da!rrr!bda!a!b!da!a!bda!bda!bda!a!bdaua!ldrbsemoa!M!M";

bool kit_card_ready(void) { return true; }
void *kit_card(void) { return NULL; }
const char *kit_file(void) { return ""; }
bool kit_sound_start(int rate) { return true; }
void kit_sound(const int16_t *samples, size_t frames, int volume) { assert(volume >= 10 && volume <= 100); }
void led_set(int red, int green, int blue) { light = red | green | blue; }
void wait_frame(void) {}
void buttons_watch(bool on) {}

void kit_fill(uint16_t *screen, int x, int y, int width, int height, uint16_t color) // as in kit_screen.c
{
    for (int row = y < 0 ? 0 : y; row < y + height && row < KIT_HEIGHT; row++)
        for (int col = x < 0 ? 0 : x; col < x + width && col < KIT_WIDTH; col++)
            screen[row * KIT_WIDTH + col] = color;
}

int kit_text(uint16_t *screen, int x, int y, int scale, uint16_t color, const char *text)
{
    const int from = x;
    for (; *text; text++, x += 6 * scale)
    {
        const uint8_t *rows = kit_font[*text >= 32 && *text < 127 ? *text - 32 : '?' - 32];
        for (int row = 0; row < 7; row++)
            for (int col = 0; col < 5; col++)
                if (rows[row] >> (4 - col) & 1)
                    kit_fill(screen, x + col * scale, y + row * scale, scale, scale, color);
    }
    if (from < 0 || x > KIT_WIDTH + scale || y < 0 || y + 7 * scale > KIT_HEIGHT)
    {
        printf("text leaves the screen at %d,%d to %d\n", from, y, x);
        exit(1);
    }
    return x;
}

void kit_show(const uint16_t *pixels, int stride, int x, int y, int width, int height)
{
    memcpy(last, pixels, sizeof(last));
}

uint32_t kit_buttons(void)
{
    static const char letters[] = "udlrabsemo"; // the order of the bits in kit.h
    static int step;
    if (!*keys)
    {
        puts("The keys ended and the app did not");
        exit(1);
    }
    while (*keys == '!')
    {
        char name[32];
        snprintf(name, sizeof(name), "page-%02d.ppm", shots++);
        FILE *fp = fopen(name, "wb");
        fprintf(fp, "P6\n%d %d\n255\n", KIT_WIDTH, KIT_HEIGHT);
        for (int i = 0; i < KIT_WIDTH * KIT_HEIGHT; i++)
        {
            const uint8_t rgb[3] = {(last[i] >> 11) * 255 / 31, (last[i] >> 5 & 63) * 255 / 63, (last[i] & 31) * 255 / 31};
            fwrite(rgb, 1, 3, fp);
        }
        fclose(fp);
        keys++;
    }
    uint32_t held = 0;
    const char *found = strchr(letters, *keys);
    if (*keys == 'M')
        held = step < 70 ? KIT_MENU : 0;
    else if (*keys && found && step < 5)
        held = 1u << (found - letters);
    for (int ms = 0; ms < 17; ms++)
        buttons_step(held, frame * 17 + ms);
    frame++;
    if (++step == (*keys == 'M' ? 90 : 25))
        step = 0, keys++;
    return held;
}

#define FACTS(name, ...) int name(lines_t out) \
{ \
    static const char *const text[] = {__VA_ARGS__}; \
    const int count = sizeof(text) / sizeof(text[0]); \
    for (int i = 0; i < count; i++) \
        assert(snprintf(out[i], sizeof(out[0]), "%s", text[i]) < (int)sizeof(out[0])); \
    return count; \
}
FACTS(facts_card, "Type      SDHC", "Name      SC32G, revision 8.0", "Maker     03 (SanDisk)", "Made      2024-05", "Size      30436 MB",
      "Bus       SPI, 1 bit, 20.0 MHz", "Its block 4096 KB (erased in one go)", "Files     FAT32, clusters of 32 KB", "Space     30416 MB, 21780 MB free")
FACTS(facts_card_speed, "Reading   1020 KB/s in a row", "          5.2 ms for 4 KB anywhere")
FACTS(facts_memory, "KB                  all   free lowest  largest", "Fast (in the chip)  376    321    318      240", "Of that for DMA     369    314    311      240",
      "Main (PSRAM)       8192   8038   8016     7936", "lowest: least free since the start", "largest: biggest piece in one go")
FACTS(facts_memory_speed, "Reading   fast 640 MB/s, main 62 MB/s")
FACTS(facts_chip, "Chip      ESP32-S3, revision 0.2", "Cores     2 at 240 MHz", "Radio     Wi-Fi 4 (2.4 GHz), Bluetooth LE 5", "Flash     16 MB, id C84018",
      "PSRAM     8 MB", "Inside    41 C, 106 F (the chip, not the room)", "Started   by the launcher, 12 s ago", "Built     ESP-IDF v5.3.2")
FACTS(facts_flash, "Part         from      KB   holds", "nvs          9000      16   data", "otadata      D000       8   data", "phy_init     F000       4   data",
      "launcher    10000    2048   1.46-lafvin.19.1", "retro-core 210000    2048   1.46-lafvin.19.1", "extra      E20000    1920   1.1")
FACTS(facts_wifi, "3 found. Signal in dBm: -50 strong, -80 weak", "Signal  Channel  Lock   Name", "  -48      6     WPA2   Example network one", "  -71     11     WPA3   (hidden)",
      "  -83      1     open   Example of twenty-seven let")

static void check_buttons(void)
{
    // A press at 100 ms that bounces twice, held until 350, and a spike of 2 ms at 500
    for (uint32_t ms = 0; ms < 700; ms++)
    {
        const bool down = (ms >= 100 && ms < 350 && ms != 102 && ms != 104) || ms == 500 || ms == 501;
        buttons_step(down ? KIT_A : 0, ms);
    }
    assert(button_times[4].presses == 1 && button_times[4].held_ms == 250 && button_times[4].bounces == 6);
    for (int i = 0; i < 10; i++)
        assert(i == 4 || !button_times[i].presses);
    memset(button_times, 0, sizeof(button_times[0]) * 10);
}

int main(void)
{
    check_buttons();
    kit_main();
    assert(light == 0); // never left on
    printf("Kit test: all passed, %d pictures\n", shots);
    return 0;
}
