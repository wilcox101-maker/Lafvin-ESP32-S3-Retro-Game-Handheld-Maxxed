// ZXTEST=1 at build time, for Espressif's QEMU (tools/lafvin/zx_qemu.py): the buttons are pressed from a list, and
// the serial port reports the time of a frame and shows pictures.
// Copyright (C) 2026 wilcox101-maker. Licence: GPL-2.0 (see COPYING in the repository root).
//
//   ZXTEST <frame> drawn <us> hidden <us> ...   means since the last report
//   GBAPIC <frame> <y> <hex>                    the picture, for tools/lafvin/gba_qemu_pics.py
#pragma once
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

static unsigned st_frame;

static uint32_t selftest_buttons(void)
{
    static const struct {unsigned from, to; uint32_t button;} script[] = {
        {500, 505, RG_KEY_START}, {600, 660, RG_KEY_RIGHT}, {700, 710, RG_KEY_A}, {760, 765, RG_KEY_SELECT},
        {775, 780, RG_KEY_UP}, {790, 852, RG_KEY_A}, {860, 865, RG_KEY_B},
    };
    uint32_t down = 0;
    for (size_t i = 0; i < RG_COUNT(script); i++)
        if (st_frame >= script[i].from && st_frame < script[i].to)
            down |= script[i].button;
    return down;
}

static bool selftest_draws(void) { return st_frame % 2 || st_frame % 50 == 0; }

static void selftest_frame(const rg_surface_t *s, bool drawn, int work)
{
    static int64_t sum[2];
    static int count[2], worst;
    sum[drawn] += work, count[drawn]++, worst = RG_MAX(worst, work);
    if (++st_frame % 100 == 0)
    {
        printf("ZXTEST %u drawn %d hidden %d worst %d stack %d internal %d piece %d external %d tape %d\n", st_frame,
               (int)(sum[1] / RG_MAX(count[1], 1)), (int)(sum[0] / RG_MAX(count[0], 1)), worst,
               (int)uxTaskGetStackHighWaterMark(NULL), (int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
               (int)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL), (int)heap_caps_get_free_size(MALLOC_CAP_SPIRAM),
               zx_tape_playing());
        sum[0] = sum[1] = count[0] = count[1] = worst = 0;
    }
    if (st_frame == 900) // Save, go on, and come back: the pictures at 902 and 952 are then the same
        printf("ZXTEST save %d\n", rg_emu_save_state(0));
    if (st_frame == 950)
        printf("ZXTEST load %d\n", rg_emu_load_state(0));
    if (drawn && (st_frame == 650 || st_frame == 850 || st_frame == 902 || st_frame == 952))
    {
        static char line[ZX_WIDTH * 4 + 1];
        for (int y = 0; y < ZX_HEIGHT; y++)
        {
            for (int x = 0; x < ZX_WIDTH; x++)
                sprintf(line + x * 4, "%04X", __builtin_bswap16(s->palette[((uint8_t *)s->data)[y * ZX_WIDTH + x]]));
            printf("GBAPIC %u %d %s\n", st_frame, y, line);
        }
    }
    if (st_frame == 1000)
        printf("ZXTEST ALLDONE\n");
}
