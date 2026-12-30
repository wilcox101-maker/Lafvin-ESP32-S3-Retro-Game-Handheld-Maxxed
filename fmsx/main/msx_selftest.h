// MSXTEST=1 at build time, for Espressif's QEMU (tools/lafvin/msx_qemu.py): the buttons are pressed from a list, and
// the serial port reports the time of a frame and shows pictures.
// Copyright (C) 2026 wilcox101-maker. Licence: GPL-2.0 (see COPYING in the repository root).
//
//   MSXTEST <frame> drawn <us> hidden <us> ...   means since the last report
//   GBAPIC <frame> <y> <hex>                     the picture, for tools/lafvin/gba_qemu_pics.py
#pragma once

static unsigned st_frame;

static uint32_t selftest_buttons(void)
{
    static const struct {unsigned from, to; uint32_t button;} script[] = {
        {600, 610, RG_KEY_A}, {700, 710, RG_KEY_A}, {900, 910, RG_KEY_A}, {1000, 1060, RG_KEY_RIGHT},
        {1210, 1215, RG_KEY_SELECT}, {1225, 1230, RG_KEY_RIGHT}, {1240, 1245, RG_KEY_A}, {1330, 1335, RG_KEY_B},
    };
    uint32_t down = 0;
    for (size_t i = 0; i < RG_COUNT(script); i++)
        if (st_frame >= script[i].from && st_frame < script[i].to)
            down |= script[i].button;
    return down;
}

static void selftest_frame(const rg_surface_t *s, bool drawn, int work)
{
    static int64_t sum[2];
    static int count[2], worst;
    sum[drawn] += work, count[drawn]++, worst = RG_MAX(worst, work);
    if (++st_frame % 300 == 0)
    {
        printf("MSXTEST %u drawn %d hidden %d worst %d stack %d internal %d external %d\n", st_frame,
               (int)(sum[1] / RG_MAX(count[1], 1)), (int)(sum[0] / RG_MAX(count[0], 1)), worst,
               (int)uxTaskGetStackHighWaterMark(NULL), (int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
               (int)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
        sum[0] = sum[1] = count[0] = count[1] = worst = 0;
    }
    if (st_frame == 1100) // Save, go on, and come back: the pictures at 1100 and 1200 may then differ only by time
        printf("MSXTEST save %d\n", rg_emu_save_state(0));
    if (st_frame == 1150)
        printf("MSXTEST load %d\n", rg_emu_load_state(0));
    if (drawn && (st_frame == 590 || st_frame == 1100 || st_frame == 1200 || st_frame == 1250 || st_frame == 1800))
    {
        static char line[320 * 4 + 1];
        for (int y = 0; y < 240; y++)
        {
            for (int x = 0; x < 320; x++)
            {
                const uint8_t *p = (uint8_t *)s->data + ((y - 6) * 256 + x - 32) * 2;
                bool in = y >= 6 && y < 234 && x >= 32 && x < 288;
                sprintf(line + x * 4, "%02X%02X", in ? p[0] : 0, in ? p[1] : 0);
            }
            printf("GBAPIC %u %d %s\n", st_frame, y, line);
        }
    }
    if (st_frame == 1810)
        printf("MSXTEST ALLDONE\n");
}
