// SNESTEST=1 at build time, for Espressif's QEMU (tools/lafvin/snes_qemu.py): the buttons are pressed from a list, and
// the serial port reports the time of a frame and shows pictures.
// Copyright (C) 2026 wilcox101-maker. Licence: GPL-2.0 (see COPYING in the repository root).
//
//   SNESTEST <frame> drawn <us> hidden <us> ...   means since the last report
//   GBAPIC <frame> <y> <hex>                     the picture, for tools/lafvin/gba_qemu_pics.py
#pragma once

#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#define ST_START RG_KEY_START // in the set of buttons a new kit has (snes_buttons.h)
static unsigned st_frame;
static volatile bool st_loaded;
static bool is_snes9x_state(const char *filename);

static uint32_t selftest_buttons(void)
{
    // The same as tools/tests/snes/check.c: Start, B (the kit's A), then right for a while
    int k = st_frame / 20 % 12;
    return st_frame <= 200 ? 0 : k == 0 ? ST_START : k == 4 ? RG_KEY_A : k > 6 ? RG_KEY_RIGHT : 0;
}

// A save of the old emulator: a new one must not destroy it, and loading it must end in a message
static void selftest_write(const char *path)
{
    size_t size = 5000;
    char *data = rg_alloc(size, MEM_SLOW);
    memset(data, 0x55, size);
    memcpy(data, OLD_STATE, strlen(OLD_STATE));
    rg_storage_mkdir(rg_dirname(path));
    printf("SNESTEST old save written %d\n", rg_storage_write_file(path, data, size, 0));
    free(data);
}

static void selftest_end(void *arg)
{
    rg_task_delay(4000); // By now the message is on the screen and waits for a button
    printf("SNESTEST old save still there %d, message shown %d\n", is_snes9x_state(arg), !st_loaded);
    printf("SNESTEST ALLDONE\n");
}

static void selftest_frame(const rg_surface_t *s, bool drawn, int work)
{
    static int64_t sum[2];
    static int count[2], worst;
    sum[drawn] += work, count[drawn]++, worst = RG_MAX(worst, work);
    if (++st_frame % 300 == 0)
    {
        printf("SNESTEST %u drawn %d hidden %d worst %d stack %d internal %d external %d\n", st_frame,
               (int)(sum[1] / RG_MAX(count[1], 1)), (int)(sum[0] / RG_MAX(count[0], 1)), worst,
               (int)uxTaskGetStackHighWaterMark(NULL), (int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
               (int)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
        sum[0] = sum[1] = count[0] = count[1] = worst = 0;
    }
    if (st_frame == 1090)
        selftest_write(rg_emu_get_path(RG_PATH_SAVE_STATE + 0, app->romPath));
    if (st_frame == 1100) // Save, go on, and come back: the pictures at 1100 and 1200 may then differ only by time
    {
        char kept[RG_PATH_MAX + 8];
        snprintf(kept, sizeof(kept), "%s.snes9x", rg_emu_get_path(RG_PATH_SAVE_STATE + 0, app->romPath));
        printf("SNESTEST save %d\n", rg_emu_save_state(0));
        printf("SNESTEST old save kept %d\n", is_snes9x_state(kept));
    }
    if (st_frame == 1150)
        printf("SNESTEST load %d\n", rg_emu_load_state(0));
    if (drawn && (st_frame == 590 || st_frame == 1100 || st_frame == 1200 || st_frame == 1250 || st_frame == 1800))
    {
        snes_core_finish();
        show_picture(true);
        s = currentUpdate;
        static char line[320 * 4 + 1];
        for (int y = 0; y < 240; y++)
        {
            for (int x = 0; x < 320; x++)
            {
                const uint8_t *p = (uint8_t *)s->data + ((y - 8) * 256 + x - 32) * 2;
                bool in = y >= 8 && y < 232 && x >= 32 && x < 288;
                sprintf(line + x * 4, "%02X%02X", in ? p[0] : 0, in ? p[1] : 0);
            }
            printf("GBAPIC %u %d %s\n", st_frame, y, line);
        }
    }
    if (st_frame == 1810)
    {
        char *path = rg_emu_get_path(RG_PATH_SAVE_STATE + 1, app->romPath);
        selftest_write(path);
        rg_task_create("selftest", &selftest_end, path, 4096, RG_TASK_PRIORITY_5, -1);
        rg_emu_load_state(1);
        st_loaded = true;
    }
}
