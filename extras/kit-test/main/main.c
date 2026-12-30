// Kit test: shows the buttons, the screen's colours, the card and a tone. The first extra app, and the example to
// start another one from. MIT licence, see extras/LICENCE.txt.
#include <kit.h>

#include <dirent.h>
#include <esp_heap_caps.h>
#include <esp_log.h>
#include <esp_rom_sys.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RATE 32000

static const struct {const char *name; uint32_t button; int x, y;} buttons[] = {
    {"UP", KIT_UP, 44, 84}, {"DOWN", KIT_DOWN, 44, 132}, {"LEFT", KIT_LEFT, 8, 108}, {"RIGHT", KIT_RIGHT, 80, 108},
    {"SELECT", KIT_SELECT, 126, 132}, {"START", KIT_START, 174, 132}, {"MENU", KIT_MENU, 126, 84}, {"OPTION", KIT_OPTION, 174, 84},
    {"B", KIT_B, 230, 120}, {"A", KIT_A, 272, 96},
};

#ifdef KIT_CRASH // for store_qemu.sh: an app that never gets as far as its start
__attribute__((constructor)) static void crash(void)
{
    esp_rom_printf("test: crashing before the start\n");
    abort();
}
#endif

static int count_files(const char *path)
{
    int count = 0;
    DIR *dir = opendir(path);
    while (dir && readdir(dir))
        count++;
    if (dir)
        closedir(dir);
    return count;
}

void kit_main(void)
{
    const uint16_t black = KIT_RGB(0, 0, 0), white = KIT_RGB(255, 255, 255), grey = KIT_RGB(70, 70, 80), green = KIT_RGB(40, 200, 90);
    uint16_t *screen = heap_caps_malloc(KIT_WIDTH * KIT_HEIGHT * 2, MALLOC_CAP_SPIRAM);
    const bool sound = kit_sound_start(RATE);
    const int files = kit_card_ready() ? count_files("/sd") : -1;
    char line[64];
    uint32_t seen = 0, drawn = ~0u;
    float phase = 0;
    int held_exit = 0;

    ESP_LOGI("test", "file '%s', card %s, %d entries, sound %s", kit_file(), kit_card_ready() ? "ready" : "missing", files, sound ? "on" : "off");
#ifdef KIT_QEMU
    if (strcmp(kit_file(), "crash") == 0)
        abort();
    return; // nobody can press a button there
#endif
    if (!screen)
        return;

    while (held_exit < 60) // MENU held for about a second
    {
        const uint32_t held = kit_buttons();
        seen |= held;
        held_exit = held & KIT_MENU ? held_exit + 1 : 0;

        if (held != drawn)
        {
            drawn = held;
            kit_fill(screen, 0, 0, KIT_WIDTH, KIT_HEIGHT, black);
            kit_text(screen, 8, 6, 2, white, "KIT TEST");
            for (int i = 0; i < 32; i++) // every step of each colour
            {
                kit_fill(screen, 8 + i * 9, 28, 9, 12, KIT_RGB(i * 8, 0, 0));
                kit_fill(screen, 8 + i * 9, 40, 9, 12, KIT_RGB(0, i * 8, 0));
                kit_fill(screen, 8 + i * 9, 52, 9, 12, KIT_RGB(0, 0, i * 8));
            }
            for (size_t i = 0; i < sizeof(buttons) / sizeof(buttons[0]); i++)
            {
                const bool now = held & buttons[i].button, before = seen & buttons[i].button;
                kit_fill(screen, buttons[i].x, buttons[i].y, 40, 18, now ? white : before ? green : grey);
                kit_text(screen, buttons[i].x + 3, buttons[i].y + 6, 1, now ? black : white, buttons[i].name);
            }
            if (files < 0)
                snprintf(line, sizeof(line), "Card: not found");
            else
                snprintf(line, sizeof(line), "Card: ready, %d names in the top folder", files);
            kit_text(screen, 8, 168, 1, white, line);
            snprintf(line, sizeof(line), "Sound: %s", sound ? "hold A for a tone, left then right side" : "failed");
            kit_text(screen, 8, 182, 1, white, line);
            snprintf(line, sizeof(line), "Free memory: %d KB fast, %d KB main", (int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024,
                     (int)heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024);
            kit_text(screen, 8, 196, 1, white, line);
            kit_text(screen, 8, 222, 1, white, "Hold MENU or press RESET to go back");
            kit_show(screen, KIT_WIDTH, 0, 0, KIT_WIDTH, KIT_HEIGHT);
        }

        if (sound)
        {
            // One 60th of a second: the I2S buffer paces the loop
            static int16_t samples[RATE / 60 * 2];
            static int time;
            for (int i = 0; i < RATE / 60; i++, time++)
            {
                const int16_t value = held & KIT_A ? (int16_t)(sinf(phase) * 12000) : 0;
                const bool right = time / RATE & 1;
                samples[i * 2] = right ? 0 : value;
                samples[i * 2 + 1] = right ? value : 0;
                phase += 2 * (float)M_PI * 440 / RATE;
                if (phase > 2 * (float)M_PI)
                    phase -= 2 * (float)M_PI;
            }
            kit_sound(samples, RATE / 60, 50);
        }
        vTaskDelay(1);
    }
}
