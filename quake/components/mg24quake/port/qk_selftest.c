// QKTEST=1 at build time: Quake plays itself and reports over the serial port, for runs in QEMU
// (target lafvin-qemu, tools/lafvin/quake_qemu.sh). Never part of a normal build.
//   QKTEST <text>       progress
//   GBAPIC N y <hex>    the panel picture, one line per row (tools/lafvin/gba_qemu_pics.py)
#ifdef QK_SELFTEST
#include <rg_system.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "quakedef.h"
#include "quake_port.h"
#undef printf
#undef sprintf

uint32_t qk_test_stamp;             // changed: savegames look like another firmware's
extern int qk_test_peak;
extern const uint16_t *rg_display_capture(void) __attribute__((weak));
#define KIT_DATA 11264
static int frame;
extern int _heap_start;

// {from this frame, for so many frames, hold these}
static const struct { int from, frames; uint32_t buttons; } script[] = {
    {40, 2, RG_KEY_START},                      // Quake's menu over the title demo
    {50, 2, RG_KEY_A}, {60, 2, RG_KEY_A},       // single player, new game
    {90, 30, RG_KEY_UP}, {125, 10, RG_KEY_RIGHT}, {140, 20, RG_KEY_UP | RG_KEY_A},
    {165, 6, RG_KEY_B}, {180, 20, RG_KEY_OPTION | RG_KEY_LEFT},
    {262, 60, RG_KEY_UP}, {330, 12, RG_KEY_A}, {345, 4, RG_KEY_SELECT}, {352, 10, RG_KEY_A},
    {420, 2, RG_KEY_START}, {426, 2, RG_KEY_UP}, {432, 2, RG_KEY_A}, // Quit, asks, B says no
    {440, 2, RG_KEY_B},
    {446, 2, RG_KEY_START}, {454, 40, RG_KEY_SELECT | RG_KEY_UP}, {500, 40, RG_KEY_SELECT | RG_KEY_DOWN}, // looks up, then down
};

// What the kit takes from internal RAM and this target does not: fixed data (compare _heap_start of both
// builds' .elf files), the screen's line buffers (ili9341.h), sound buffers (i2s.c, 4 x 180 frames), the
// screen task's stack, and room for the SPI and SD card drivers.
static volatile uint8_t kit_data[KIT_DATA];
void qk_selftest_kit_memory(void)
{
    static const uint16_t sizes[] = {2560, 2560, 2560, 2560, 2560, 720, 720, 720, 720, 1536, 1024, 1024, 1024};
    kit_data[rg_system_timer() & 1023] = 1; // keeps it in the program
    for (int i = 0; i < RG_COUNT(sizes); i++)
        if (!heap_caps_malloc(sizes[i], MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL))
            printf("QKTEST no room for the kit's drivers: FAILED\n");
    printf("QKTEST before the game: internal %d largest %d heap from %p\n", (int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
           (int)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL), &_heap_start);
}

uint32_t qk_selftest_buttons(void)
{
    for (int i = 0; i < RG_COUNT(script); i++)
        if (frame >= script[i].from && frame < script[i].from + script[i].frames)
            return script[i].buttons;
    return 0;
}

static void picture_only(void)
{
    const uint16_t *panel = rg_display_capture ? rg_display_capture() : NULL;
    static char line[320 * 4 + 1];
    for (int y = 0; panel && y < 240; y++)
    {
        for (int x = 0; x < 320; x++)
            sprintf(line + x * 4, "%04x", (panel[y * 320 + x] >> 8) | ((panel[y * 320 + x] & 0xFF) << 8));
        printf("GBAPIC %d %d %s\n", frame, y, line);
    }
}

static void picture(void)
{
    qk_video_wait();
    rg_task_delay(20);
    picture_only();
}

static void where(const char *what, bool ok)
{
    printf("QKTEST frame %d %s %s: active %d signon %d health %d ammo %d pos %d %d %d stack %d sound %d\n", frame, what, ok ? "ok" : "FAILED",
           sv.active, _g->cls.signon, _g->cl.stats[STAT_HEALTH], _g->cl.stats[STAT_AMMO],
           (int)_g->r_refdef.vieworg[0], (int)_g->r_refdef.vieworg[1], (int)_g->r_refdef.vieworg[2], (int)uxTaskGetStackHighWaterMark(NULL), qk_test_peak);
    qk_test_peak = 0;
}

// The kit's own menu over the game, then a restart into the saved state, as "Resume" does
static void menu_task(void *arg)
{
    rg_task_delay(3000);
    picture_only();
    printf("QKTEST restarting with resume\n");
    const rg_app_t *app = rg_system_get_app();
    rg_system_switch_app(app->configNs, app->configNs, app->romPath, RG_BOOT_RESUME);
}

void qk_selftest_frame(void)
{
    static int64_t start;
    static bool resumed;
    if (frame++ == 0)   // saving a state sets the flag too
        resumed = rg_system_get_app()->bootFlags & RG_BOOT_RESUME;
    if (resumed)
    {
        if (frame == 20)
        {
            picture();
            where("resumed", sv.active);
            printf("QKTEST done\n");
        }
        return;
    }
    if (frame % 25 == 0)
    {
        int64_t now = rg_system_timer();
        printf("QKTEST frame %d ms %d internal %d largest %d psram %d stack %d\n", frame, (int)((now - start) / 25000),
               (int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL), (int)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL),
               (int)heap_caps_get_free_size(MALLOC_CAP_SPIRAM), (int)uxTaskGetStackHighWaterMark(NULL));
        start = now;
    }
    static int weapon;
    int pitch = _g->cl.viewangles[PITCH];
    switch (frame)
    {
    case 344: weapon = _g->cl.stats[STAT_ACTIVEWEAPON]; break;
    case 368: where("next weapon", weapon != _g->cl.stats[STAT_ACTIVEWEAPON]); break;
    case 452: weapon = _g->cl.stats[STAT_ACTIVEWEAPON]; printf("QKTEST pitch %d\n", pitch); break;
    case 492: printf("QKTEST pitch %d weapon %d\n", pitch, _g->cl.stats[STAT_ACTIVEWEAPON]);
        where("look up", pitch < -20 && weapon == _g->cl.stats[STAT_ACTIVEWEAPON]); picture(); break;
    case 542: printf("QKTEST pitch %d\n", pitch);
        where("look down", pitch > -20 && weapon == _g->cl.stats[STAT_ACTIVEWEAPON]); break;
    case 30: case 46: case 56: case 88: case 120: case 158: case 200: case 236: case 246: case 320: case 340: case 360: case 388: case 398:
    case 424: case 436: case 450: picture(); where("picture", true); break;
    case 210: where("before save", true); where("state save", rg_emu_save_state(0)); break;
    case 212: Cmd_ExecuteString("map e1m3", src_command); break;
    case 240: where("on e1m3", true); where("state load", rg_emu_load_state(0)); break;
    case 250: quake_restart_level(); where("restart", sv.active); break;
    case 260: Cmd_ExecuteString("map e1m3", src_command); break;
    case 370: where("before save", true); Cmd_ExecuteString("save s0", src_command); break;
    case 372: quake_new_game(); where("new game", sv.active); break;
    case 380: Cmd_ExecuteString("load s0", src_command); break;
    case 384: where("load s0", sv.active); break;
    case 390: qk_test_stamp = 1; Cmd_ExecuteString("load s0", src_command); break;
    case 396: where("load from another build", sv.active); qk_test_stamp = 0; break;
    case 400: qk_video_redraw(); break;
    case 410: Host_WriteConfiguration(); where("settings", !extMemCommitFailed()); break;
    case 550:
        rg_task_create("qk_test", &menu_task, NULL, 4096, RG_TASK_PRIORITY_2, 1);
        rg_gui_game_menu();
        break;
    }
}
#endif
