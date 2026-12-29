// OPTION > Frame skip, and the pacing behind it, for the emulators that can leave a picture out.
// Copyright (C) 2026 wilcox101-maker. Licence: GPL-2.0.
#pragma once

#include <rg_system.h>

// After rg_system_reinit(): reads this system's saved choice
void frame_skip_init(void);
// For the options menu
rg_gui_event_t frame_skip_update_cb(rg_gui_option_t *option, rg_gui_event_t event);
// Before a menu opens: its top line shows the number of pictures left out for each one drawn
void frame_skip_show(void);
// After every frame: how many of the next pictures to leave out. work: us the frame took, without waiting for the
// sound. period: us it may take at normal speed. display_busy: the last picture was still on its way to the screen
int frame_skip_next(int skipFrames, int work, int period, bool drawn, bool display_busy);
