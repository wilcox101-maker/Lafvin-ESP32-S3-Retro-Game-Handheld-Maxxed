// The Pictures tab: shows the JPEG and PNG files in /pictures one at a time, or by themselves as a slide show.
#include <rg_system.h>
#include <stdio.h>
#include <string.h>

#include "gui.h"
#include "media.h"
#include "picture.h"
#include "pictures.h"

#define SLIDE_TIME 10000000 // us
#define IDLE_TIME  30000000 // without a button, then the slideshow starts by itself
#define ZOOM_SPEED 240     // pixels a second

static const char *SETTING_SLIDESHOW = "Slideshow";

#define DIRECTIONS (RG_KEY_LEFT | RG_KEY_RIGHT | RG_KEY_UP | RG_KEY_DOWN)

static void show(rg_surface_t *surface)
{
#ifdef RG_GUI_DUMP_FRAMES
    gui_dump_surface("picture", surface);
#endif
    rg_display_submit(surface, 0);
}

rg_gui_event_t pictures_slideshow_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    bool on = rg_settings_get_number(NS_APP, SETTING_SLIDESHOW, 1);
    if (event == RG_DIALOG_PREV || event == RG_DIALOG_NEXT || event == RG_DIALOG_ENTER)
    {
        on = !on;
        rg_settings_set_number(NS_APP, SETTING_SLIDESHOW, on);
        rg_settings_commit();
    }
    strcpy(option->value, on ? "30 seconds" : _("Off"));
    return RG_DIALOG_VOID;
}

static const char *load_picture(tab_t *tab, int index, rg_surface_t *surface, bool say_loading, int *width, int *height)
{
    char path[RG_PATH_MAX + 1];
    media_path(tab, index, path, sizeof(path));
    const int size = rg_storage_stat(path).size;
    if (say_loading && size > 500000) // seconds rather than a moment
        rg_gui_draw_message("%s", _("Loading..."));
    const char *reason = picture_load(path, surface->data, surface->width, surface->height, width, height);
    if (reason)
        RG_LOGW("Can't show '%s' (%d bytes): %s", path, size, reason);
    return reason;
}

// Twice the size on the screen, with the directions to move about. width, height: the size of the whole picture on the screen.
// Returns the surface that it showed last.
static int zoom(tab_t *tab, int index, rg_surface_t *surfaces[2], int current, int width, int height, media_keys_t *keys)
{
    rg_surface_t *large = rg_surface_create(gui.width * 2, gui.height * 2, RG_PIXEL_565_LE, MEM_SLOW | MEM_NOPANIC);
    int large_width, large_height; // less than twice the size for a small picture: picture_load doesn't enlarge
    if (!large || load_picture(tab, index, large, true, &large_width, &large_height))
    {
        rg_surface_free(large);
        rg_gui_alert(_("Pictures"), _("Not enough memory"));
        return current;
    }

    int x = width - gui.width / 2, y = height - gui.height / 2; // the middle
    int64_t last = rg_system_timer();
    bool redraw = true;
    while (true)
    {
        media_read_keys(keys);
        if (keys->pressed & (RG_KEY_START | RG_KEY_A | RG_KEY_B))
            break;
        const int64_t now = rg_system_timer();
        const int step = RG_MIN((int)((now - last) * ZOOM_SPEED / 1000000), 24);
        const uint32_t held = keys->held & ~keys->swallow & DIRECTIONS;
        if (!held)
            last = now;
        else if (step > 0)
        {
            x += ((held & RG_KEY_RIGHT) ? step : 0) - ((held & RG_KEY_LEFT) ? step : 0);
            y += ((held & RG_KEY_DOWN) ? step : 0) - ((held & RG_KEY_UP) ? step : 0);
            last = now;
            redraw = true;
        }
        if (redraw)
        {
            rg_surface_t *surface = surfaces[current ^= 1];
            rg_display_sync(true);
            picture_window(large->data, large_width, large_height, width * 2, height * 2, surface->data, gui.width, gui.height, &x, &y);
            show(surface);
            redraw = false;
        }
        rg_system_tick(0);
        rg_task_delay(10);
    }
    rg_surface_free(large);
    return current;
}

static int next_picture(const tab_t *tab, int index, int direction)
{
    const int next = media_find(tab, index + direction, direction);
    return next >= 0 ? next : media_find(tab, direction > 0 ? 0 : tab->listbox.length - 1, direction); // round to the other end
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
    int64_t next_slide = 0, last_key = rg_system_timer();
    bool load = true, slides = false, bar = true, bar_shown = false;
    bool by_itself = false; // the slideshow started without a button
    int current = 0, failed = 0, width = 0, height = 0;
    const char *reason = NULL;
    keys.swallow = keys.held;

    while (surfaces[0] && surfaces[1])
    {
        if (load)
        {
            char title[96], note[48];
            rg_surface_t *surface = surfaces[current ^= 1];

            rg_display_sync(true);
            media_title(tab, index, title, sizeof(title));
            tab->listbox.cursor = index;
            reason = load_picture(tab, index, surface, !slides, &width, &height);
            if (reason)
            {
                rg_gui_set_surface(surface);
                rg_gui_draw_text(RG_GUI_CENTER, RG_GUI_CENTER, 0, _(reason), C_WHITE, C_BLACK, RG_TEXT_MULTILINE);
                rg_gui_set_surface(NULL);
            }
            if (reason && slides && ++failed < total) // step over it, unless there is nothing else
            {
                index = next_picture(tab, index, 1);
                current ^= 1; // the other one is still on the screen
                rg_system_tick(0);
                continue;
            }
            if (reason && slides)
                slides = false, bar = true;
            failed = 0;
            bar_shown = bar || reason;
            if (bar_shown)
            {
                snprintf(note, sizeof(note), reason ? "%d / %d" : "START: 2x   %d / %d", media_count(tab, index), total);
                gui_draw_video_bar(surface, title, note, 0, -1);
            }
            show(surface);
            load = false;
            next_slide = rg_system_timer() + SLIDE_TIME;
        }

        media_read_keys(&keys);
        int change = 0;
        if (keys.held)
            last_key = rg_system_timer();
        if (slides && keys.pressed) // any button stops it, on this picture, and does nothing else
        {
            slides = by_itself = false;
            bar = true; // from the next picture on
            keys.swallow |= keys.held;
            keys.pressed = keys.repeat = 0;
        }
        if (keys.repeat & (RG_KEY_LEFT | RG_KEY_RIGHT))
            change = (keys.repeat & RG_KEY_RIGHT) ? 1 : -1;
        if (keys.pressed & (RG_KEY_UP | RG_KEY_DOWN))
        {
            bar = !bar_shown;
            load = true;
        }
        if (keys.pressed & RG_KEY_A)
        {
            slides = true;
            bar = false;
            load = true;
        }
        if ((keys.pressed & RG_KEY_START) && !reason)
        {
            current = zoom(tab, index, surfaces, current, width, height, &keys);
            last_key = rg_system_timer();
            bar = load = true;
            continue;
        }
        if (keys.pressed & (RG_KEY_MENU | RG_KEY_OPTION))
        {
            const rg_gui_option_t options[] = {
                {0, "Slideshow", "-", RG_DIALOG_FLAG_NORMAL, &pictures_slideshow_cb},
                RG_DIALOG_END,
            };
            rg_gui_dialog(_("Pictures"), options, 0);
            last_key = rg_system_timer();
            bar = bar_shown;
            load = true;
            continue;
        }
        if (keys.pressed & RG_KEY_B)
            break;
        if (!slides && total > 1 && rg_system_timer() - last_key >= IDLE_TIME && rg_settings_get_number(NS_APP, SETTING_SLIDESHOW, 1))
        {
            slides = by_itself = true;
            bar = false;
            change = 1;
        }
        if (slides)
        {
            if (!by_itself)
                rg_input_reset_last_activity(); // no auto sleep during a slideshow that somebody started
            if (!load && !change && rg_system_timer() >= next_slide)
                change = 1;
        }
        if (change)
        {
            const int next = next_picture(tab, index, change);
            load = next != index;
            index = next;
            next_slide = rg_system_timer() + SLIDE_TIME;
        }
        const int64_t before = rg_system_timer();
        rg_system_tick(0);
        if (rg_system_timer() - before > 500000) // it slept in there
        {
            slides = by_itself = false;
            last_key = rg_system_timer();
        }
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
