// Quake for Retro-Go on the LAFVIN Retro Game Kit.
// Engine: id Software's Quake, reworked by Nicola Wrachien (MG24Quake) and brought to the ESP32-S3
// by recrof (Quake-ESP32S3). See components/mg24quake/README.md. GPL-2.0-or-later.
#include <rg_system.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <string.h>
#include "quake_port.h"
#include "audio.h"

// The author gives the game 40 KB; starting a level was seen to use 36 of them
#define GAME_STACK (44 * 1024)

static bool screenshot_handler(const char *filename, int width, int height)
{
    rg_surface_t *frame = rg_surface_create(320, 200, RG_PIXEL_PAL565_BE, MEM_SLOW);
    if (!frame)
        return false;
    qk_video_copy(frame->data);
    memcpy(frame->palette, qk_video_palette(), 256 * 2);
    bool ok = rg_surface_save_image_file(frame, filename, width, height);
    rg_surface_free(frame);
    return ok;
}

static bool save_state_handler(const char *filename)
{
    return quake_save_to(filename);
}

static bool load_state_handler(const char *filename)
{
    return quake_load_from(filename);
}

static bool reset_handler(bool hard)
{
    if (hard)
        quake_new_game();
    else
        quake_restart_level();
    return true;
}

static void event_handler(int event, void *arg)
{
    if (event == RG_EVENT_REDRAW)
        qk_video_redraw();
    else if (event == RG_EVENT_SHUTDOWN)
        quake_shutdown();
}

static void game_task(void *arg)
{
    const rg_handlers_t handlers = {
        .loadState = &load_state_handler,
        .saveState = &save_state_handler,
        .reset = &reset_handler,
        .screenshot = &screenshot_handler,
        .event = &event_handler,
    };
    rg_app_t *app = rg_system_init(AUDIO_SAMPLE_RATE, &handlers, NULL);
    rg_system_set_tick_rate(30);

    // 320x200 was drawn for a 4:3 screen: fill the panel unless told otherwise
    if (rg_settings_get_number(NS_APP, "DispScaling", -1) < 0)
        rg_display_set_scaling(RG_DISPLAY_SCALING_FULL);

    qk_video_init();
    char *saves = rg_emu_get_path(RG_PATH_SAVE_SRAM, app->romPath);
    if (extMemInit(app->romPath, saves) != 0)
    {
        rg_gui_alert("Quake", extMemError());
        rg_system_exit();
    }
    free(saves);
    quake_run();
}

void app_main(void)
{
    if (xTaskCreatePinnedToCore(game_task, "quake", GAME_STACK, NULL, uxTaskPriorityGet(NULL), NULL, 0) != pdPASS)
        RG_PANIC("No memory for the game task");
    vTaskDelete(NULL);
}
