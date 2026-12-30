#pragma once

#include <rg_system.h>

void pictures_init(void);
rg_gui_event_t pictures_slideshow_cb(rg_gui_option_t *option, rg_gui_event_t event); // an option: 30 seconds or Off
