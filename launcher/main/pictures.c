// The Pictures tab: shows the JPEG and PNG files in /pictures one at a time, or by themselves as a slide show.
#include <rg_system.h>
#include <stdio.h>
#include <string.h>

#include "gui.h"
#include "media.h"
#include "picture.h"
#include "pictures.h"

#define SLIDE_TIME 5000000 // us

static void show(rg_surface_t *surface)
{
#ifdef RG_GUI_DUMP_FRAMES
    gui_dump_surface("picture", surface);
#endif
    rg_display_submit(surface, 0);
}

static void play(tab_t *tab, int index)
{
    // The display reads a surface after rg_display_submit has returned, so the next picture is made in the other one
    rg_surface_t *surfaces[2] = {
        rg_surface_create(gui.width, gui.height, RG_PIXEL_565_LE, MEM_SLOW | MEM_NOPANIC),
        rg_surface_create(gui.width, gui.height, RG_PIXEL_565_LE, MEM_SLOW | MEM_NOPANIC),
    };
    const int total = media_count(tab, tab->listbox.length - 1);
    media_keys_t keys = {.held = rg_input_read_gamepad()};
    int64_t next_slide = 0;
    bool load = true, slides = false, bar = true;
    int current = 0;
    keys.swallow = keys.held;

    while (surfaces[0] && surfaces[1])
    {
        if (load)
        {
            char path[RG_PATH_MAX + 1], title[96], note[32];
            rg_surface_t *surface = surfaces[current ^= 1];

            rg_display_sync(true);
            media_path(tab, index, path, sizeof(path));
            media_title(tab, index, title, sizeof(title));
            tab->listbox.cursor = index;
            if (!slides && rg_storage_stat(path).size > 500000) // seconds rather than a moment
                rg_gui_draw_message("%s", _("Loading..."));
            const char *reason = picture_load(path, surface->data, gui.width, gui.height);
            if (reason)
            {
                RG_LOGW("Can't show '%s' (%d bytes): %s", path, (int)rg_storage_stat(path).size, reason);
                rg_gui_set_surface(surface);
                rg_gui_draw_text(RG_GUI_CENTER, RG_GUI_CENTER, 0, _(reason), C_WHITE, C_BLACK, RG_TEXT_MULTILINE);
                rg_gui_set_surface(NULL);
            }
            if (bar || reason)
            {
                snprintf(note, sizeof(note), "%d / %d", media_count(tab, index), total);
                gui_draw_video_bar(surface, title, note, 0, -1);
            }
            show(surface);
            load = false;
            next_slide = rg_system_timer() + SLIDE_TIME;
        }

        media_read_keys(&keys);
        int change = 0;
        if (keys.repeat & (RG_KEY_LEFT | RG_KEY_RIGHT))
            change = (keys.repeat & RG_KEY_RIGHT) ? 1 : -1;
        if (keys.pressed & (RG_KEY_UP | RG_KEY_DOWN))
        {
            bar = !bar;
            load = true;
        }
        if (keys.pressed & RG_KEY_A)
        {
            slides = !slides;
            bar = !slides;
            load = true;
        }
        if (keys.pressed & RG_KEY_B)
            break;
        if (slides)
        {
            rg_input_reset_last_activity(); // no auto sleep during a slide show
            if (!load && !change && rg_system_timer() >= next_slide)
                change = 1;
        }
        if (change)
        {
            int next = media_find(tab, index + change, change);
            if (next < 0) // round to the other end
                next = media_find(tab, change > 0 ? 0 : tab->listbox.length - 1, change);
            load = next != index;
            index = next;
            next_slide = rg_system_timer() + SLIDE_TIME;
        }
        rg_system_tick(0);
        rg_task_delay(10);
    }

    rg_display_sync(true);
    const bool good = surfaces[0] && surfaces[1];
    for (int i = 0; i < 2; i++)
        if (surfaces[i])
            rg_surface_free(surfaces[i]);
    if (!good)
        rg_gui_alert(_("Pictures"), _("Not enough memory"));
    rg_input_wait_for_key(RG_KEY_ANY, false, 2000);
    gui.joystick = 0;
    gui.idle_counter = 0;
}

void pictures_init(void)
{
    media_add_tab("pictures", "Pictures", RG_BASE_PATH_PICTURES, "JPG or PNG", "jpg jpeg png", play);
}
