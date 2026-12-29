#pragma once
// GBATEST=1 at build time: the game plays itself and reports over the serial port, for runs in
// QEMU (target lafvin-qemu) or on a board with nobody at the buttons. See docs/lafvin/gba.md.
//   GBATEST frame N video H audio A ms M   every 300 frames; H and A are running hashes
//   GBAPIC N y <hex>                        the panel picture, one line per row, at chosen frames
#ifdef GBSP_SELFTEST
extern const uint16_t *rg_display_capture(void) __attribute__((weak));
static uint32_t st_frame, st_video, st_audio = 2166136261u;
static int64_t st_t0;

// START or A for 8 frames every 2 seconds, then the d-pad and A/B in turn: enough to get through
// title screens and to move something in most games
static uint32_t gbsp_selftest_keys(void)
{
    static const uint32_t menu[] = {RG_KEY_START, RG_KEY_A, RG_KEY_A};
    static const uint32_t play[] = {RG_KEY_RIGHT, RG_KEY_RIGHT | RG_KEY_A, RG_KEY_UP, RG_KEY_LEFT | RG_KEY_B, RG_KEY_DOWN, RG_KEY_A};
    uint32_t phase = st_frame / 120;
    if (st_frame < GBSP_SELFTEST_MENU_FRAMES)
        return st_frame % 120 < 8 ? menu[phase % 3] : 0;
    return (st_frame / 30) % 2 ? play[(st_frame / 60) % 6] : 0;
}

/* Stands in for the game menu: the code around rg_gui_game_menu() in main.c runs as on the kit
 * (ROM cache block released and restored), and this does what the menu entries would do. */
static bool gbsp_selftest_menu_due(void)
{
    static uint32_t last;
    if (st_frame < 1000 || st_frame % 120 != 40 || st_frame >= 1000 + 120 * 4 || st_frame == last)
        return false;
    last = st_frame;   /* the menu pass skips the frame, so the counter stands still */
    return true;
}

static void gbsp_selftest_menu(void)
{
    static int step;
    bool ok = true;
    switch (step++)
    {
    case 0: ok = rg_emu_save_state(0); break;
    case 1: ok = rg_emu_load_state(0); break;
    case 2: ok = rg_emu_reset(false); break;
    case 3: ok = rg_emu_reset(true); break;
    }
    printf("GBATEST menu step %d %s\n", step, ok ? "ok" : "FAILED");
}

static void gbsp_selftest_frame(const uint16_t *screen, const int16_t *audio, size_t samples)
{
    uint32_t h = 2166136261u;
    for (int i = 0; i < 240 * 160; i++)
        h = (h ^ screen[i]) * 16777619u;
    st_video = st_video * 31 + h;
    for (size_t i = 0; i < samples; i++)
        st_audio = (st_audio ^ (uint16_t)audio[i]) * 16777619u;
    if (!st_t0)
        st_t0 = rg_system_timer();
    st_frame++;
    if (st_frame % 300 == 0)
        printf("GBATEST frame %u video %08x audio %08x ms %.1f dynarec %d\n", (unsigned)st_frame, (unsigned)st_video,
               (unsigned)st_audio, (rg_system_timer() - st_t0) / 1000.0 / st_frame, GBSP_SELFTEST_ENGINE);
    if (st_frame % GBSP_SELFTEST_PIC_EVERY == 0 && rg_display_capture)
    {
        const uint16_t *panel = rg_display_capture();
        for (int y = 0; panel && y < 240; y++)
        {
            char line[320 * 4 + 1];
            for (int x = 0; x < 320; x++)
                sprintf(line + x * 4, "%04x", (panel[y * 320 + x] >> 8) | ((panel[y * 320 + x] & 0xFF) << 8));
            printf("GBAPIC %u %d %s\n", (unsigned)st_frame, y, line);
        }
    }
    if (st_frame >= GBSP_SELFTEST_FRAMES)
    {
        printf("GBATEST done\n");
        while (1)
            rg_task_delay(1000);
    }
}
#endif
