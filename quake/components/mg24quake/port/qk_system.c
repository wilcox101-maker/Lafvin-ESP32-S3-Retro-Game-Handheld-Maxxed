// Start, main loop and saves of Quake under Retro-Go.
// After esp_main.c of recrof/Quake-ESP32S3 (from MG24Quake by Nicola Wrachien). GPL-2.0-or-later
#include <rg_system.h>
#include "quakedef.h"
#include "esp_parallel.h"
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "quake_port.h"
#undef printf
#undef snprintf
#undef vsnprintf

#define MIN_FRAME_US 16000          // the engine itself skips anything shorter than 1/72 s

void qk_close_menu(void);           // menu.c
#ifdef QK_SELFTEST
void qk_selftest_frame(void);
#endif

void NVIC_SystemReset(void)         // Quake's own Quit
{
    rg_system_exit();
}

unsigned int I_GetTimeMicrosecs(void)
{
    return (unsigned int)rg_system_timer();
}

float Sys_FloatTime(void)
{
    return rg_system_timer() * (1.0f / 1000000.0f);
}

void Sys_Error(char *error, ...)
{
    static char message[128];
    va_list args;
    va_start(args, error);
    vsnprintf(message, sizeof(message), error, args);
    va_end(args);
    RG_PANIC(message);
}

bool quake_save_to(const char *filename)
{
    remove(filename);
    extMemRedirect(filename);
    char command[16];
    snprintf(command, sizeof(command), "save s%d", QK_STATE_SLOT);
    if (!_g->cls.demoplayback)
        Cmd_ExecuteString(command, src_command);
    bool ok = !extMemCommitFailed() && rg_storage_exists(filename);
    extMemRedirect(NULL);
    return ok;
}

bool quake_load_from(const char *filename)
{
    if (!rg_storage_exists(filename))
        return false;
    extMemRedirect(filename);
    char command[16];
    snprintf(command, sizeof(command), "load s%d", QK_STATE_SLOT);
    qk_close_menu();
    Cmd_ExecuteString(command, src_command);
    extMemRedirect(NULL);
    return sv.active;
}

void quake_restart_level(void)
{
    qk_close_menu();
    Cmd_ExecuteString("restart", src_command);
}

void quake_new_game(void)
{
    qk_close_menu();
    _g->cls.demonum = -1;
    if (sv.active)
        Cmd_ExecuteString("disconnect", src_command);
    Cmd_ExecuteString("map start", src_command);
}

void quake_shutdown(void)
{
    if (host_initialized)
        Host_WriteConfiguration();
}

static bool resumeWanted;

// Called once a frame from Sys_SendKeyEvents(). A level may only be started from there or later in
// Host_Frame(): the engine stops for good if the server's messages are not read in the same frame.
void qk_frame_start(void)
{
    if (resumeWanted)
    {
        resumeWanted = false;
        rg_emu_load_state(rg_system_get_app()->saveSlot);
    }
#ifdef QK_SELFTEST
    qk_selftest_frame();
#endif
}

extern int64_t qk_menu_time;     // qk_input.c

void quake_run(void)
{
    const rg_app_t *app = rg_system_get_app();
    bool resume = app->bootFlags & RG_BOOT_RESUME;

    parallelInit();
    Z_Init();
    Cvar_Init();
    memset(_g, 0, sizeof(global_data_t));
    Host_Init(NULL);
    RG_LOGI("Quake started, internal RAM free %d KB, largest %d KB, stack free %d",
            (int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024,
            (int)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL) / 1024,
            (int)uxTaskGetStackHighWaterMark(NULL));

    // First start: running is the better default for a kit without a run button. After that the
    // player's own choice counts (Quake's Options, Always run).
    if (!extMemSettingsSaved())
        Cbuf_AddText("cl_forwardspeed 400\ncl_backspeed 400\n");
    if (resume)
        _g->cls.demonum = -1;       // straight into the saved game, no title demo first
    resumeWanted = resume;

    // The engine adds each frame's time to a float. Many tiny steps would be rounded away after a
    // minute or two and the game would stand still, so it is only called when a frame is due.
    int64_t last = rg_system_timer() - MIN_FRAME_US;
    while (1)
    {
        int64_t start = rg_system_timer();
        if (start - last < MIN_FRAME_US)
        {
            rg_usleep(MIN_FRAME_US - (start - last));
            start = rg_system_timer();
        }
        Host_Frame((start - last) * (1.0f / 1000000.0f));
        last = start;
        rg_system_tick(RG_MAX(rg_system_timer() - start - qk_menu_time, 0)); // a menu is not work
        qk_menu_time = 0;
    }
}
