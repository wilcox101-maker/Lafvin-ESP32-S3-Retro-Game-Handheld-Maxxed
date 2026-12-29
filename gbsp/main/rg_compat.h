#pragma once
// This app's frontend was written against a newer Retro-Go core (DynaMight1124/retro-go) than the
// one in this fork. These are the only two calls whose shape differs.
#include <rg_system.h>
#include <rg_display.h>

typedef struct
{
    int sampleRate, frameRate;
    bool storageRequired, romRequired; // rg_system_init() here always asks for both
    rg_handlers_t handlers;
} rg_config_t;

static inline rg_app_t *gbsp_system_init(const rg_config_t *config)
{
    rg_app_t *app = rg_system_init(config->sampleRate, &config->handlers, NULL);
    app->tickRate = config->frameRate;
    app->frameTime = 1000000 / config->frameRate;
    return app;
}

// A frame stays queued until the display task has finished reading it
static inline bool rg_display_is_busy(void)
{
    return !rg_display_sync(false);
}
