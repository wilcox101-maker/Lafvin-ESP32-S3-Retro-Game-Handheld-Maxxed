// MSXTEST=1 at build time, for Espressif's QEMU (tools/lafvin/msx_qemu.py): the buttons are pressed from a list, and
// the serial port reports the time of a frame and shows pictures.
// Copyright (C) 2026 wilcox101-maker. Licence: GPL-2.0 (see COPYING in the repository root).
//
//   MSXTEST <frame> drawn <us> hidden <us> ...   means since the last report
//   GBAPIC <frame> <y> <hex>                     the picture, for tools/lafvin/gba_qemu_pics.py
#pragma once

static unsigned st_frame;
static volatile bool st_loaded;
static bool is_fmsx_state(const char *filename);

// The kit has less internal memory left than QEMU: leaves "TestFree" KB, in pieces of "TestPiece" KB at most (both in
// the app's settings). The same way as PICO-8's test does it
static void selftest_take_memory(void)
{
    const uint32_t caps = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
    const size_t leave = rg_settings_get_number(NS_APP, "TestFree", 96) * 1024;
    const size_t piece = rg_settings_get_number(NS_APP, "TestPiece", 31) * 1024;
    size_t largest;
    while ((largest = heap_caps_get_largest_free_block(caps)) > piece + 1024)
        if (!heap_caps_malloc(RG_MAX(largest - piece - 512, 1024), caps))
            break;
    while (heap_caps_get_free_size(caps) > leave + 1024)
        if (!heap_caps_malloc(1024, caps))
            break;
    printf("MSXTEST start internal %d piece %d\n", (int)heap_caps_get_free_size(caps), (int)heap_caps_get_largest_free_block(caps));
}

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

// A save of the old emulator: a new one must not destroy it, and loading it must end in a message
static void selftest_write(const char *path)
{
    size_t size = 5000; // Writing is slow in QEMU
    char *data = rg_alloc(size, MEM_SLOW);
    memset(data, 0x55, size);
    memcpy(data, "STE\032\003", 5);
    rg_storage_mkdir(rg_dirname(path));
    printf("MSXTEST old save written %d\n", rg_storage_write_file(path, data, size, 0));
    free(data);
}

static void selftest_end(void *arg)
{
    rg_task_delay(4000); // By now the message is on the screen and waits for a button
    printf("MSXTEST old save still there %d, message shown %d\n", is_fmsx_state(arg), !st_loaded);
    printf("MSXTEST ALLDONE\n");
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
    if (st_frame == 1090)
        selftest_write(rg_emu_get_path(RG_PATH_SAVE_STATE + 0, app->romPath));
    if (st_frame == 1100) // Save, go on, and come back: the pictures at 1100 and 1200 may then differ only by time
    {
        char kept[RG_PATH_MAX + 8];
        snprintf(kept, sizeof(kept), "%s.fmsx", rg_emu_get_path(RG_PATH_SAVE_STATE + 0, app->romPath));
        printf("MSXTEST save %d\n", rg_emu_save_state(0));
        printf("MSXTEST old save kept %d\n", is_fmsx_state(kept));
    }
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
    {
        char *path = rg_emu_get_path(RG_PATH_SAVE_STATE + 1, app->romPath);
        selftest_write(path);
        rg_task_create("selftest", &selftest_end, path, 4096, RG_TASK_PRIORITY_5, -1);
        rg_emu_load_state(1);
        st_loaded = true;
    }
}
