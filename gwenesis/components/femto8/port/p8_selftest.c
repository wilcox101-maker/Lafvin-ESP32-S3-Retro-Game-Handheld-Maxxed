// P8TEST=1 at build time: buttons are pressed by this file and the state is reported over the serial
// port, for runs in QEMU, which has no buttons and no screen (tools/lafvin/pico8_qemu.sh). The kit's
// own builds leave all of it out.
//   P8TEST ...              every 5 seconds: lowest free stack of the game's task, free memory
//   GBAPIC <n> <y> <hex>     the panel's picture, one row a line, for tools/lafvin/gba_qemu_pics.py
#ifdef P8_SELFTEST
#include <rg_system.h>
#include <stdio.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <stdlib.h>
#include <string.h>
#include <esp_heap_caps.h>

extern const uint16_t *rg_display_capture(void);
static int64_t start_time;

// {wait this long after the last one, press these, for this long}, in ms
static const struct { uint16_t wait, hold; uint32_t keys; } script[] = {
    {6000, 200, RG_KEY_A}, {4000, 200, RG_KEY_B},                        // most title screens want one of the two
    {3000, 1500, RG_KEY_RIGHT}, {300, 300, RG_KEY_A}, {1000, 800, RG_KEY_LEFT}, {300, 300, RG_KEY_B},
    {2000, 200, RG_KEY_START}, {4000, 200, RG_KEY_START},                // PICO-8's own menu, and back
    {3000, 200, RG_KEY_MENU}, {5000, 200, RG_KEY_B},                     // ours, and back
    {2000, 200, RG_KEY_MENU}, {1500, 200, RG_KEY_DOWN}, {800, 200, RG_KEY_A}, // restart the cart
};

// Stands in for Retro-Go's own through the linker's --wrap (see CMakeLists.txt)
uint32_t __wrap_rg_input_read_gamepad(void)
{
    int now = (rg_system_timer() - start_time) / 1000, at = 0;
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
        TaskHandle_t engine = xTaskGetHandle("pico8");
        printf("P8TEST %d s, stack left %d, internal %d (block %d), external %d (block %d)\n", n * 5,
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

// The kit starts with less internal memory than QEMU does (96 KB free of 185, in small pieces), and
// that once kept the game from starting. Takes away what QEMU has too much of; "TestFree" in the
// app's settings is what to leave, in KB. "TestPiece" cuts what is left into pieces of that many KB
// at most, as a Bluetooth pad's radio does by taking its share before the game starts
static void take_memory(void)
{
    const size_t leave = rg_settings_get_number(NS_APP, "TestFree", 96) * 1024;
    const size_t piece = rg_settings_get_number(NS_APP, "TestPiece", 64) * 1024;
    size_t largest;
    while ((largest = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)) > piece + 1024)
        if (!heap_caps_malloc(RG_MAX(largest - piece - 512, 1024), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT))
            break;
    while (heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) > leave + 1024)
        if (!heap_caps_malloc(1024, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT))
            break;
    printf("P8TEST start, internal %d (block %d)\n", (int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
           (int)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
}

void p8_selftest_start(void)
{
    take_memory();
    start_time = rg_system_timer();
    rg_task_create("selftest", &report_task, NULL, 4096, RG_TASK_PRIORITY_1, 1);
}
#endif
