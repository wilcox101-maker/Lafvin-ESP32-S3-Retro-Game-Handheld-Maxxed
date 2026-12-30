// TYRTEST=1 at build time: buttons are pressed by this file and the state is reported over the serial
// port, for runs in QEMU, which has no buttons and no screen (tools/lafvin/tyrian_qemu.sh). The kit's
// own builds leave all of it out.
//   TYRTEST ...              every 5 seconds: lowest free stack of the game's task, free memory
//   GBAPIC <n> <y> <hex>     the panel's picture, one row a line, for tools/lafvin/gba_qemu_pics.py
#ifdef TYR_SELFTEST
#include <rg_system.h>
#include <stdio.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <stdlib.h>
#include <string.h>
#include <esp_attr.h>
#include <esp_heap_caps.h>

extern const uint16_t *rg_display_capture(void);
// Not among Tyrian's other variables: when Doom runs, those have gone to the heap
static DRAM_ATTR int64_t start_time;
static DRAM_ATTR bool playing_tyrian;

// {wait this long after the last one, press these, for this long}, in ms
static const struct { uint16_t wait, hold; uint32_t keys; } script[] = {
    {6000, 150, RG_KEY_A}, {4000, 150, RG_KEY_A}, {4000, 150, RG_KEY_A}, // Christmas question, the makers' pictures
    {4000, 150, RG_KEY_A}, {2500, 150, RG_KEY_A}, {2500, 150, RG_KEY_A}, // new game, one player, episode 1
    {2500, 150, RG_KEY_A},                                               // normal
    {4000, 150, RG_KEY_UP}, {800, 150, RG_KEY_UP}, {800, 150, RG_KEY_A}, // play next level
    {3000, 150, RG_KEY_A},                                               // the first one
    {6000, 6000, RG_KEY_A}, {100, 700, RG_KEY_LEFT}, {100, 5000, RG_KEY_A}, {100, 700, RG_KEY_RIGHT | RG_KEY_A},
    {100, 5000, RG_KEY_A},
    {500, 150, RG_KEY_MENU}, {5000, 150, RG_KEY_B},                      // our menu, and back
    {1000, 150, RG_KEY_OPTION}, {5000, 150, RG_KEY_B},                   // the options, and back
    {500, 5000, RG_KEY_A}, {500, 150, RG_KEY_MENU}, {1500, 150, RG_KEY_DOWN}, {1000, 150, RG_KEY_A}, // Tyrian's menu
};

// Stands in for Retro-Go's own through the linker's --wrap (see CMakeLists.txt)
uint32_t __wrap_rg_input_read_gamepad(void)
{
    int now = (rg_system_timer() - start_time) / 1000, at = 0;
    if (!playing_tyrian)
        return 0;
    for (size_t i = 0; i < RG_COUNT(script); i++)
    {
        at += script[i].wait;
        if (now >= at && now < at + script[i].hold)
            return script[i].keys;
        at += script[i].hold;
    }
    return 0;
}

static void report_task(void *arg)
{
    char *line = malloc(320 * 4 + 1);
    uint16_t *picture = heap_caps_malloc(320 * 240 * 2, MALLOC_CAP_SPIRAM);
    for (int n = 1;; n++)
    {
        rg_task_delay(5000);
        TaskHandle_t engine = xTaskGetHandle(playing_tyrian ? "tyrian" : "main");
        printf("TYRTEST %d s, stack left %d, internal %d (block %d), external %d (block %d)\n", n * 5,
               engine ? (int)uxTaskGetStackHighWaterMark(engine) : -1,
               (int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
               (int)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
               (int)heap_caps_get_free_size(MALLOC_CAP_SPIRAM), (int)heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM));
        const uint16_t *panel = rg_display_capture();
        if (panel && picture) // printing takes seconds, and the game goes on
            memcpy(picture, panel, 320 * 240 * 2);
        for (int y = 0; panel && picture && y < 240; y++)
        {
            for (int x = 0; x < 320; x++)
                sprintf(line + x * 4, "%04x", (picture[y * 320 + x] >> 8) | ((picture[y * 320 + x] & 0xFF) << 8));
            printf("GBAPIC %d %d %s\n", n * 5, y, line);
        }
    }
}

void tyr_selftest_start(bool tyrian)
{
    start_time = rg_system_timer();
    playing_tyrian = tyrian;
    rg_task_create("selftest", &report_task, NULL, 4096, tyrian ? RG_TASK_PRIORITY_1 : RG_TASK_PRIORITY_6, 1);
}
#endif
