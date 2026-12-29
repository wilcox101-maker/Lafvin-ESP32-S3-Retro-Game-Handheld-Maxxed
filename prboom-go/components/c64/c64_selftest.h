#pragma once
// C64TEST=<frames> at build time: the game plays itself and reports over the serial port, for runs
// in QEMU (tools/lafvin/c64_qemu.sh). Save, load and both resets happen near the end.
extern "C" const uint16_t *rg_display_capture(void) __attribute__((weak));

static uint32_t c64_selftest_keys(int frame)
{
    if (frame >= 300 && frame < 420) // the on-screen keyboard, one key typed
    {
        if (frame == 300) keyboard.open = true;
        if (frame == 419) keyboard.open = false;
        keyboard.update(false, false, false, frame % 20 == 0, frame == 360 || frame == 361, false);
        return 0;
    }
    if (frame > 700 && (frame / 50) % 2)
        return (frame % 50) < 8 ? (uint32_t)RG_KEY_A : (uint32_t)(frame / 100 % 2 ? RG_KEY_LEFT : RG_KEY_RIGHT);
    return 0;
}

static void c64_selftest_frame(int frame, const uint8_t *pixels, const int16_t *sound, int samples, int us)
{
    static int total, worst;
    static uint32_t loudest;
    total += us;
    if (us > worst) worst = us;
    for (int i = 0; i < samples; ++i)
        if ((uint32_t)abs(sound[i]) > loudest) loudest = abs(sound[i]);

    if (frame % 100 == 0)
    {
        const rg_stats_t stats = rg_system_get_stats();
        printf("C64TEST frame %d ram %08x pic %08x loudest %u us %d worst %d stack %d int %d ext %d at %d ms\n", frame,
               (unsigned)FrodoCRC32(TheC64->RAM, 65536), (unsigned)FrodoCRC32(pixels, DISPLAY_X * DISPLAY_Y),
               (unsigned)loudest, total / 100, worst, stats.freeStackMain, stats.freeMemoryInt, stats.freeMemoryExt, (int)(rg_system_timer() / 1000));
        total = worst = 0;
        loudest = 0;
    }
    if ((frame % 500 == 0 || frame == 400) && rg_display_capture)
    {
        static char line[320 * 4 + 1];
        const uint16_t *panel = rg_display_capture();
        for (int y = 0; panel && y < 240; y++)
        {
            for (int x = 0; x < 320; x++)
                sprintf(line + x * 4, "%04x", (panel[y * 320 + x] >> 8) | ((panel[y * 320 + x] & 0xFF) << 8));
            printf("GBAPIC %u %d %s\n", (unsigned)frame, y, line);
        }
    }
    const int left = C64_SELFTEST - frame;
    if (left == 400) printf("C64TEST save %d\n", rg_emu_save_state(0));
    if (left == 300) printf("C64TEST load %d\n", rg_emu_load_state(0));
    if (left == 250) printf("C64TEST soft reset %d\n", rg_emu_reset(false));
    if (left == 200) printf("C64TEST hard reset %d\n", rg_emu_reset(true));
    if (left == 0)
    {
        printf("C64TEST done\n");
        while (1) rg_task_delay(1000);
    }
}
