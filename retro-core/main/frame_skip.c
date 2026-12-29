// OPTION > Frame skip, and the pacing behind it, for the emulators that can leave a picture out.
// Copyright (C) 2026 wilcox101-maker. Licence: GPL-2.0.
#include "frame_skip.h"
#include "arcade_pace.h"

#include <string.h>

static const char *SETTING_HALFPICTURES = "halfpictures";

static bool halfPictures;
static pace_t pace;

void frame_skip_init(void)
{
    halfPictures = rg_settings_get_number(NS_APP, SETTING_HALFPICTURES, 0);
    pace = (pace_t){0};
}

rg_gui_event_t frame_skip_update_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event == RG_DIALOG_PREV || event == RG_DIALOG_NEXT)
    {
        halfPictures = !halfPictures;
        rg_settings_set_number(NS_APP, SETTING_HALFPICTURES, halfPictures);
    }

    strcpy(option->value, halfPictures ? "1" : _("Auto"));

    return RG_DIALOG_VOID;
}

void frame_skip_show(void)
{
    rg_app_t *app = rg_system_get_app();
    if (app->frameskip < 0)
        app->frameskip = pace.level;
}

int frame_skip_next(int skipFrames, int work, int period, bool drawn, bool display_busy)
{
    rg_app_t *app = rg_system_get_app();
    float speed = rg_system_get_app_speed();

    if (!halfPictures && speed <= 1.f)
    {
        app->frameskip = -1; // Below 0 the system leaves it to us
        return pace_next(&pace, work, period / speed, drawn, display_busy);
    }

    if (skipFrames > 0)
        return skipFrames - 1;

    // Fast forward, or one picture in two asked for: the system's fixed step
    return app->frameskip = RG_MAX(app->frameskip, 1);
}
