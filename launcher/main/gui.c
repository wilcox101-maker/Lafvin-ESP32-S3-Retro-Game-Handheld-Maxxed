#include <ctype.h>
#include <rg_system.h>
#include <string.h>
#include <stdlib.h>

#include "applications.h"
#include "gui.h"
#include "store.h"

#define HEADER_HEIGHT       (50)
#define LOGO_WIDTH          (46)
#define PREVIEW_HEIGHT      ((int)(gui.height * 0.70f))
#define PREVIEW_WIDTH       ((int)(gui.width * 0.50f))

retro_gui_t gui;

#define SETTING_SELECTED_TAB    "SelectedTab"     // the tab's number, written by versions without groups
#define SETTING_SELECTED_NAME   "SelectedTabName"
#define SETTING_START_SCREEN    "StartScreen"
#define SETTING_STARTUP_MODE    "StartupMode"
#define SETTING_LANGUAGE        "Language"
#define SETTING_COLOR_THEME     "ColorTheme"
#define SETTING_SHOW_PREVIEW    "ShowPreview"
#define SETTING_SCREENSAVER     "ScreenSaver"
#define SETTING_BOOT_SCREEN     "BootScreen"
#define SETTING_SCROLL_MODE     "ScrollMode"
#define SETTING_LAYOUT          "Layout"
#define SETTING_HIDE_TAB(name)  strcat((char[99]){"HideTab."}, (name))

static int max_visible_lines(const tab_t *tab, int *_line_height)
{
    if (gui.layout != LAYOUT_CLASSIC && gui.layout_lines > 0 && !_line_height)
        return gui.layout_lines;
    int line_height = TEXT_RECT("ABC123", 0).height;
    if (_line_height) *_line_height = line_height;
    return (gui.height - (HEADER_HEIGHT + 6) - (tab->navpath ? line_height : 0)) / line_height;
}

void gui_init(bool cold_boot)
{
    gui = (retro_gui_t){
        .selected_tab = rg_settings_get_number(NS_APP, SETTING_SELECTED_TAB, 0),
        .startup_mode = rg_settings_get_number(NS_APP, SETTING_STARTUP_MODE, 0),
        .language     = rg_settings_get_number(NS_APP, SETTING_LANGUAGE, 0),
        .color_theme  = rg_settings_get_number(NS_APP, SETTING_COLOR_THEME, 0),
        .start_screen = rg_settings_get_number(NS_APP, SETTING_START_SCREEN, START_SCREEN_AUTO),
        .show_preview = rg_settings_get_number(NS_APP, SETTING_SHOW_PREVIEW, PREVIEW_MODE_SAVE_COVER),
        .scroll_mode  = rg_settings_get_number(NS_APP, SETTING_SCROLL_MODE, SCROLL_MODE_CENTER),
        .boot_screen  = RG_MAX(RG_MIN(rg_settings_get_number(NS_APP, SETTING_BOOT_SCREEN, 3500), BOOT_SCREEN_MAX), 0),
        .screensaver  = rg_settings_get_number(NS_APP, SETTING_SCREENSAVER, 2),
        .layout       = rg_gui_get_look(), // kept by rg_gui so every app's menus match
        .width        = rg_display_get_width(),
        .height       = rg_display_get_height(),
    };
    // Auto: Show carousel on cold boot, browser on warm boot (after cleanly exiting an emulator)
    gui.browse = gui.start_screen == START_SCREEN_BROWSER || (gui.start_screen == START_SCREEN_AUTO && !cold_boot);
    gui.theme = &gui.themes[gui.color_theme % RG_COUNT(gui.themes)];
    gui.http_lock = false;
    gui.low_memory_mode = rg_system_get_app()->lowMemoryMode;
    gui.surface = rg_surface_create(gui.width, gui.height, RG_PIXEL_565_LE, MEM_SLOW);
    gui_update_theme();
}

void gui_event(gui_event_t event, tab_t *tab)
{
    if (tab && tab->event_handler)
        (*tab->event_handler)(event, tab);
}

// Which group each tab belongs to, and the order of the tabs inside it. A tab that isn't here goes to Others.
static const struct {const char *name; tab_group_t group;} tab_groups[] = {
    {"favorite", GROUP_MINE},
    {"recent",   GROUP_MINE},
    {"nes",      GROUP_NINTENDO},
    {"snes",     GROUP_NINTENDO},
    {"gb",       GROUP_NINTENDO},
    {"gbc",      GROUP_NINTENDO},
    {"gba",      GROUP_NINTENDO},
    {"gw",       GROUP_NINTENDO},
    {"sg1",      GROUP_SEGA},
    {"sms",      GROUP_SEGA},
    {"gg",       GROUP_SEGA},
    {"md",       GROUP_SEGA},
    {"col",      GROUP_OTHERS},
    {"pce",      GROUP_OTHERS},
    {"lnx",      GROUP_OTHERS},
    {"pico8",    GROUP_OTHERS},
    {"arc",      GROUP_ARCADE},
    {"pin",      GROUP_PINBALL},
    {"upb",      GROUP_PINBALL},
    {"c64",      GROUP_COMPUTERS},
    {"msx",      GROUP_COMPUTERS},
    {"zx",       GROUP_COMPUTERS},
    {"vic20",    GROUP_COMPUTERS},
    {"doom",     GROUP_PORTS},
    {"quake",    GROUP_PORTS},
    {"tyrian",   GROUP_PORTS},
    {"music",    GROUP_MEDIA},
    {"video",    GROUP_MEDIA},
    {"pictures", GROUP_MEDIA},
    {"radio",    GROUP_MEDIA},
    {"browser",  GROUP_MEDIA},
    {"apps",     GROUP_APPS},
};

static int tab_rank(const char *name)
{
    for (int i = 0; i < (int)RG_COUNT(tab_groups); ++i)
    {
        if (strcmp(tab_groups[i].name, name) == 0)
            return i;
    }
    return -1;
}

const char *gui_get_group_name(tab_group_t group)
{
    switch (group)
    {
        case GROUP_MINE:      return "My games";
        case GROUP_NINTENDO:  return "Nintendo";
        case GROUP_SEGA:      return "Sega";
        case GROUP_OTHERS:    return "Others";
        case GROUP_ARCADE:    return "Arcade";
        case GROUP_PINBALL:   return "Pinball";
        case GROUP_COMPUTERS: return "Computers";
        case GROUP_PORTS:     return "Ports";
        case GROUP_MEDIA:     return "Media";
        case GROUP_APPS:      return "Apps";
        default:              return "";
    }
}

// Puts the tabs in the order of their groups, once all of them are added, and opens the one last used. From_start: the
// first one, so that the console starts at the top of the systems page when it is switched on.
void gui_sort_tabs(bool from_start)
{
    // The number saved by an older version counts in the order the tabs were added, so look it up before sorting
    const tab_t *selected = gui_get_tab(gui.selected_tab);
    char *name = rg_settings_get_string(NS_APP, SETTING_SELECTED_NAME, NULL);
    for (size_t i = 0; name && i < gui.tabs_count; ++i)
    {
        if (strcmp(gui.tabs[i]->name, name) == 0)
            selected = gui.tabs[i];
    }
    free(name);

    // Insertion sort: tabs of equal rank keep the order they were added in
    for (size_t i = 1; i < gui.tabs_count; ++i)
    {
        tab_t *tab = gui.tabs[i];
        const int rank = tab_rank(tab->name);
        size_t j = i;
        for (; j > 0; --j)
        {
            const tab_t *prev = gui.tabs[j - 1];
            if (prev->group < tab->group || (prev->group == tab->group && tab_rank(prev->name) <= rank))
                break;
            gui.tabs[j] = gui.tabs[j - 1];
        }
        gui.tabs[j] = tab;
    }

    gui.selected_tab = 0;
    for (size_t i = 0; i < gui.tabs_count; ++i)
    {
        if (gui.tabs[i] == selected && !from_start)
            gui.selected_tab = i;
    }
}

// The number of the next shown tab in a direction, going round at the ends. With other_group it is the first shown
// tab of the next group, otherwise the next one of the same group. Returns from if there is no other.
int gui_find_tab(int from, int step, bool other_group)
{
    const int count = gui.tabs_count;
    const tab_t *start = gui_get_tab(from);
    int found = -1;
    for (int i = 1; start && i < count; ++i)
    {
        const int index = (((from + i * step) % count) + count) % count;
        const tab_t *tab = gui.tabs[index];
        if (!tab->enabled || (tab->group != start->group) != other_group)
            continue;
        if (found >= 0 && tab->group != gui.tabs[found]->group)
            break;
        found = index;
        if (!other_group || step > 0)
            break; // going back to another group, carry on to its first tab
    }
    return found >= 0 ? found : from;
}

tab_t *gui_add_tab(const char *name, const char *desc, void *arg, void *event_handler)
{
    RG_ASSERT_ARG(name && desc);

    tab_t *tab = calloc(1, sizeof(tab_t));

    snprintf(tab->name, sizeof(tab->name), "%s", name);
    snprintf(tab->desc, sizeof(tab->desc), "%s", desc);
    const int rank = tab_rank(name);
    tab->group = rank < 0 ? GROUP_OTHERS : tab_groups[rank].group;
    sprintf(tab->status[1].left, "Loading...");

    tab->event_handler = event_handler;
    tab->initialized = false;
    tab->enabled = !rg_settings_get_number(NS_APP, SETTING_HIDE_TAB(name), 0);
    tab->arg = arg;
    tab->listbox = (listbox_t){
        .items = calloc(10, sizeof(listbox_item_t)),
        .capacity = 10,
        .length = 0,
        .cursor = 0,
        .sort_mode = SORT_TEXT_ASC,
    };

    gui.tabs[gui.tabs_count++] = tab;

    RG_LOGI("Tab '%s' added at index %d\n", tab->name, gui.tabs_count - 1);

    return tab;
}

void gui_init_tab(tab_t *tab)
{
    if (!tab || tab->initialized)
        return;

    tab->initialized = true;
    // tab->status[0] = 0;

    gui_event(TAB_INIT, tab);
    gui_scroll_list(tab, SCROLL_SET, tab->listbox.cursor);
}

void gui_deinit_tab(tab_t *tab)
{
    if (!tab || !tab->initialized)
        return;

    // FIXME: Maybe the other images should be freed too?
    gui_event(TAB_DEINIT, tab);
    gui_set_preview(tab, NULL);
    gui_resize_list(tab, 10);

    tab->initialized = false;
}

tab_t *gui_get_tab(int index)
{
    return (index >= 0 && index < gui.tabs_count) ? gui.tabs[index] : NULL;
}

void gui_invalidate(void)
{
    for (size_t i = 0; i < gui.tabs_count; ++i)
        gui_deinit_tab(gui.tabs[i]);
    // Kick the user out of the tab and only re-init upon manual re-entry
    gui.browse = false;
    // gui_init_tab(gui_get_current_tab());
}

rg_image_t *gui_get_image(const char *type, const char *subtype)
{
    char name[64];

    if (gui.low_memory_mode)
        return NULL;

    if (subtype && *subtype)
        snprintf(name, sizeof(name), "%s_%s.png", type, subtype);
    else
        snprintf(name, sizeof(name), "%s.png", type);

    // Try to get image from theme
    rg_image_t *img = rg_gui_get_theme_image(name);
    if (img)
        return img;

    // Then fallback to built-in images
    for (const binfile_t **img = builtin_images; *img; img++)
    {
        if (strcmp((*img)->name, name) == 0)
            return rg_surface_load_image((*img)->data, (*img)->size, 0);
    }

    return NULL;
}

tab_t *gui_get_current_tab(void)
{
    tab_t *tab = gui_get_tab(gui.selected_tab);
    if (!tab)
        RG_LOGE("current tab is NULL!");
    return tab;
}

tab_t *gui_set_current_tab(int index)
{
    tab_t *prev_tab = gui_get_tab(gui.selected_tab);
    tab_t *curr_tab;

    index %= (int)gui.tabs_count;

    if (index < 0)
        index += gui.tabs_count;

    gui.selected_tab = index;

    curr_tab = gui_get_tab(gui.selected_tab);

    if (prev_tab && prev_tab != curr_tab)
    {
        // FIXME: We should recompress the images rather than fully free them, because if a custom theme is
        //        used then it means that we're constantly reloading from SD Card which is very slow...
        rg_surface_free(prev_tab->background), prev_tab->background = NULL;
        // rg_surface_free(prev_tab->banner), prev_tab->banner = NULL;
        // rg_surface_free(prev_tab->logo), prev_tab->logo = NULL;
    }

    return curr_tab;
}

void gui_set_status(tab_t *tab, const char *left, const char *right)
{
    if (!tab)
        tab = gui_get_current_tab();
    if (tab && left)
        strcpy(tab->status[1].left, left);
    if (tab && right)
        strcpy(tab->status[1].right, right);
}

void gui_update_theme(void)
{
    // Load our four color schemes from gui theme
    gui.themes[0].background = rg_gui_get_theme_color("launcher_1", "background", C_BLACK);
    gui.themes[0].foreground = rg_gui_get_theme_color("launcher_1", "foreground", C_SNOW);
    gui.themes[0].list.standard_bg = rg_gui_get_theme_color("launcher_1", "list_standard_bg", C_TRANSPARENT);
    gui.themes[0].list.standard_fg = rg_gui_get_theme_color("launcher_1", "list_standard_fg", C_GRAY);
    gui.themes[0].list.selected_bg = rg_gui_get_theme_color("launcher_1", "list_selected_bg", C_TRANSPARENT);
    gui.themes[0].list.selected_fg = rg_gui_get_theme_color("launcher_1", "list_selected_fg", C_WHITE);

    gui.themes[1].background = rg_gui_get_theme_color("launcher_2", "background", C_BLACK);
    gui.themes[1].foreground = rg_gui_get_theme_color("launcher_2", "foreground", C_SNOW);
    gui.themes[1].list.standard_bg = rg_gui_get_theme_color("launcher_2", "list_standard_bg", C_TRANSPARENT);
    gui.themes[1].list.standard_fg = rg_gui_get_theme_color("launcher_2", "list_standard_fg", C_GRAY);
    gui.themes[1].list.selected_bg = rg_gui_get_theme_color("launcher_2", "list_selected_bg", C_TRANSPARENT);
    gui.themes[1].list.selected_fg = rg_gui_get_theme_color("launcher_2", "list_selected_fg", C_GREEN);

    gui.themes[2].background = rg_gui_get_theme_color("launcher_3", "background", C_BLACK);
    gui.themes[2].foreground = rg_gui_get_theme_color("launcher_3", "foreground", C_SNOW);
    gui.themes[2].list.standard_bg = rg_gui_get_theme_color("launcher_3", "list_standard_bg", C_TRANSPARENT);
    gui.themes[2].list.standard_fg = rg_gui_get_theme_color("launcher_3", "list_standard_fg", C_GRAY);
    gui.themes[2].list.selected_bg = rg_gui_get_theme_color("launcher_3", "list_selected_bg", C_WHITE);
    gui.themes[2].list.selected_fg = rg_gui_get_theme_color("launcher_3", "list_selected_fg", C_BLACK);

    gui.themes[3].background = rg_gui_get_theme_color("launcher_4", "background", C_BLACK);
    gui.themes[3].foreground = rg_gui_get_theme_color("launcher_4", "foreground", C_SNOW);
    gui.themes[3].list.standard_bg = rg_gui_get_theme_color("launcher_4", "list_standard_bg", C_TRANSPARENT);
    gui.themes[3].list.standard_fg = rg_gui_get_theme_color("launcher_4", "list_standard_fg", C_DARK_GRAY);
    gui.themes[3].list.selected_bg = rg_gui_get_theme_color("launcher_4", "list_selected_bg", C_WHITE);
    gui.themes[3].list.selected_fg = rg_gui_get_theme_color("launcher_4", "list_selected_fg", C_BLACK);

    // Flush our image cache to make sure the new images are loaded next time
    for (size_t i = 0; i < gui.tabs_count; ++i)
    {
        tab_t *tab = gui.tabs[i];
        rg_surface_free(tab->background), tab->background = NULL;
        rg_surface_free(tab->banner), tab->banner = NULL;
        rg_surface_free(tab->logo), tab->logo = NULL;
    }
}

void gui_save_config(void)
{
    if (gui_get_tab(gui.selected_tab))
        rg_settings_set_string(NS_APP, SETTING_SELECTED_NAME, gui.tabs[gui.selected_tab]->name);
    rg_settings_set_number(NS_APP, SETTING_START_SCREEN, gui.start_screen);
    rg_settings_set_number(NS_APP, SETTING_SHOW_PREVIEW, gui.show_preview);
    rg_settings_set_number(NS_APP, SETTING_SCROLL_MODE, gui.scroll_mode);
    rg_settings_set_number(NS_APP, SETTING_BOOT_SCREEN, gui.boot_screen);
    rg_settings_set_number(NS_APP, SETTING_SCREENSAVER, gui.screensaver);
    rg_settings_set_number(NS_APP, SETTING_COLOR_THEME, gui.color_theme);
    rg_settings_set_number(NS_APP, SETTING_STARTUP_MODE, gui.startup_mode);
    for (int i = 0; i < gui.tabs_count; i++)
        rg_settings_set_number(NS_APP, SETTING_HIDE_TAB(gui.tabs[i]->name), !gui.tabs[i]->enabled);
    rg_settings_commit();
}

listbox_item_t *gui_get_selected_item(tab_t *tab)
{
    if (tab && gui.browse)
    {
        listbox_t *list = &tab->listbox;
        if (list->cursor >= 0 && list->cursor < list->length)
            return &list->items[list->cursor];
    }
    return NULL;
}

static int list_comp_text_asc(const listbox_item_t *a, const listbox_item_t *b)
{
    return a->group == b->group ? strcasecmp(a->text, b->text) : ((int)a->group - b->group);
}

static int list_comp_text_desc(const listbox_item_t *a, const listbox_item_t *b)
{
    return a->group == b->group ? strcasecmp(b->text, a->text) : ((int)a->group - b->group);
}

static int list_comp_id_asc(const listbox_item_t *a, const listbox_item_t *b)
{
    return a->group == b->group ? ((int)a->order - b->order) : ((int)a->group - b->group);
}

static int list_comp_id_desc(const listbox_item_t *a, const listbox_item_t *b)
{
    return a->group == b->group ? ((int)b->order - a->order) : ((int)a->group - b->group);
}

void gui_sort_list(tab_t *tab)
{
    void *comp[] = {&list_comp_id_asc, &list_comp_id_desc, &list_comp_text_asc, &list_comp_text_desc};
    size_t sort_mode = tab->listbox.sort_mode - 1;

    if (!tab->listbox.length || sort_mode > RG_COUNT(comp) - 1)
        return;

    qsort((void*)tab->listbox.items, tab->listbox.length, sizeof(listbox_item_t), comp[sort_mode]);
}

void gui_resize_list(tab_t *tab, int new_size)
{
    listbox_t *list = &tab->listbox;

    if (new_size == list->length)
        return;

    // Always grow but only shrink past a certain threshold
    if (new_size >= list->capacity || list->capacity - new_size >= 20)
    {
        list->capacity = new_size + 10;
        list->items = realloc(list->items, list->capacity * sizeof(listbox_item_t));
        RG_LOGI("Resized list '%s' from %d to %d items (new capacity: %d)\n",
            tab->name, list->length, new_size, list->capacity);
    }

    for (int i = list->length; i < list->capacity; i++)
        memset(&list->items[i], 0, sizeof(listbox_item_t));

    list->length = new_size;

    if (list->cursor >= new_size)
        list->cursor = new_size ? new_size - 1 : 0;
}

void gui_scroll_list(tab_t *tab, scroll_whence_t mode, int arg)
{
    listbox_t *list = &tab->listbox;
    int list_length = list->length;
    int old_cursor = list->cursor;
    int new_cursor = RG_MAX(RG_MIN(old_cursor, list_length - 1), 0);

    if (list_length == 0)
    {
        // new_cursor = -1;
        new_cursor = 0;
    }
    else if (mode == SCROLL_SET)
    {
        new_cursor = arg;
    }
    else if (mode == SCROLL_LINE)
    {
        new_cursor += arg;
        // In line mode we wrap around
        if (new_cursor > list_length - 1)
            new_cursor = 0;
        else if (new_cursor < 0)
            new_cursor = list_length - 1;
    }
    else if (mode == SCROLL_PAGE)
    {
        new_cursor += arg * max_visible_lines(tab, NULL);
        // In page mode we stop at the edges
        if (new_cursor > list_length - 1)
            new_cursor = list_length - 1;
        else if (new_cursor < 0)
            new_cursor = 0;
    }

    // Check for invalid cursor
    if (new_cursor < 0 || new_cursor > list_length - 1)
    {
        RG_LOGW("Invalid cursor position: %d, list length: %d", new_cursor, list_length);
        new_cursor = 0; // -1;
    }

    if (list_length > 0 && list->items[new_cursor].arg)
        sprintf(tab->status[0].left, "%d / %d", (new_cursor + 1) % 10000, list_length % 10000);
    else
        strcpy(tab->status[0].left, "List empty");

    // if (new_cursor != old_cursor)
    {
        list->cursor = new_cursor;
        gui_event(TAB_SCROLL, tab);
    }
}

// ---- Extra layouts. Each draws the whole page into gui.surface, which gui_redraw sends in one go. ----

#define RGB565(r, g, b) ((rg_color_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))

static const char *item_text(const listbox_t *list, int idx)
{
    return (idx >= 0 && idx < list->length) ? list->items[idx].text : "";
}

// The system's own icon, shown by every look; NULL when memory is short or the tab has none
static rg_image_t *tab_logo(tab_t *tab)
{
    if (!tab->logo)
        tab->logo = gui_get_image("logo", tab->name);
    return tab->logo;
}

// The icon reduced to the bulletin board's eight colours
static void draw_logo_8_colours(int x, int y, const rg_image_t *logo)
{
    static const uint8_t pal[8][3] = {{0, 0, 0}, {120, 120, 120}, {255, 255, 255}, {255, 85, 255},
                                      {85, 255, 255}, {255, 255, 85}, {85, 255, 85}, {85, 85, 255}};
    uint16_t line[LOGO_WIDTH];
    const int w = RG_MIN(logo->width, LOGO_WIDTH), h = RG_MIN(logo->height, HEADER_HEIGHT);
    for (int row = 0; row < h; row++)
    {
        const uint16_t *src = (const uint16_t *)((const uint8_t *)logo->data + row * logo->stride);
        for (int col = 0; col < w; col++)
        {
            const int r = ((src[col] >> 11) & 0x1F) << 3, g = ((src[col] >> 5) & 0x3F) << 2, b = (src[col] & 0x1F) << 3;
            int best = 0, best_d = INT32_MAX;
            for (int i = 0; i < 8; i++)
            {
                const int dr = r - pal[i][0], dg = g - pal[i][1], db = b - pal[i][2];
                const int d = dr * dr + dg * dg + db * db;
                if (d < best_d)
                    best_d = d, best = i;
            }
            line[col] = RGB565(pal[best][0], pal[best][1], pal[best][2]);
        }
        rg_gui_copy_buffer(x, y + row, w, 1, w * 2, line, false);
    }
}

// Breaks a line at its spaces, so that it fits the width. Only words wider than that are cut.
static void wrap_words(char *out, size_t size, const char *text, int width, uint32_t flags)
{
    char *line = out, *space = NULL;
    snprintf(out, size, "%s", text);
    for (char *ptr = out; *ptr; ptr++)
    {
        if (*ptr != ' ')
            continue;
        *ptr = 0;
        const bool fits = rg_gui_draw_text(0, 0, 0, line, 0, 0, flags | RG_TEXT_DUMMY_DRAW).width <= width;
        *ptr = ' ';
        if (!fits && space)
        {
            *space = '\n';
            line = space + 1;
        }
        space = ptr;
    }
    if (space && space >= line && rg_gui_draw_text(0, 0, 0, line, 0, 0, flags | RG_TEXT_DUMMY_DRAW).width > width)
        *space = '\n';
}

// Draws a system's full name in the space given. It takes the first of these that shows every letter: the user's
// font at double height (if big), the user's font, then smaller fonts; long names break at their spaces.
// If none does, the smallest gets one line that ends in "..", never a second line that the next row covers.
// NAME_CENTRED puts it in the middle of the height.
// Returns the height used. With C_NONE as the shadow colour there is no shadow.
#define NAME_CENTRED (1 << 16)
static int draw_name(int x, int y, int width, int height, const char *name, rg_color_t color, rg_color_t shadow,
                     rg_color_t back, bool big, uint32_t align)
{
    static const int8_t smaller[] = {-1, 5, 3, 0}; // the user's font, Vera 11, DejaVu 12, basic 8
    char text[80];
    int used = 0;
    for (int i = big ? 0 : 1; i <= (int)RG_COUNT(smaller) && !used; i++)
    {
        const uint32_t flags = RG_TEXT_MULTILINE | (i == 0 ? RG_TEXT_BIGGER : 0);
        const int font = smaller[i ? i - 1 : 0];
        const int user_font = rg_gui_use_font(font);
        const int line = rg_gui_draw_text(0, 0, 0, "A", 0, 0, flags | RG_TEXT_DUMMY_DRAW).height;
        int lines = 1;
        wrap_words(text, sizeof(text), name, width, flags);
        for (const char *ptr = text; *ptr; ptr++)
            lines += *ptr == '\n';
        const bool fits = lines * line <= height &&
                          rg_gui_draw_text(0, 0, 0, text, 0, 0, flags | RG_TEXT_DUMMY_DRAW).width <= width;
        if (!fits && i == (int)RG_COUNT(smaller))
        {
            lines = 1;
            snprintf(text, sizeof(text) - 2, "%s", name);
            for (size_t len = strlen(text); len > 0; len--)
            {
                if ((text[len] & 0xC0) == 0x80)
                    continue; // the middle of a letter
                strcpy(text + len, "..");
                if (rg_gui_draw_text(0, 0, 0, text, 0, 0, RG_TEXT_DUMMY_DRAW).width <= width)
                    break;
            }
        }
        if (fits || i == (int)RG_COUNT(smaller))
        {
            if (align & NAME_CENTRED)
                y += RG_MAX(height - lines * line, 0) / 2;
            align &= ~NAME_CENTRED;
            if (shadow != C_NONE)
                rg_gui_draw_text(x + 1, y + 1, width, text, shadow, back, flags | align);
            used = rg_gui_draw_text(x, y, width, text, color, back, flags | align).height;
        }
        rg_gui_use_font(user_font);
    }
    return used;
}

// A banner is the maker's logo, which often leaves part of the name out (LYNX, GENESIS), so Classic also writes
// the full name. One-word names (Arcade, DOOM) are whole on their banners.
static bool needs_name(const tab_t *tab)
{
    return tab->banner && strchr(tab->desc, ' ');
}

// What A does with the chosen line, for the hints at the bottom
static const char *action_name(const tab_t *tab)
{
    return strcmp(tab->name, "apps") == 0 || strcmp(tab->name, "pictures") == 0 ? "open" : "play";
}

// The full name of the system that the chosen game in Favorites or Recently played belongs to, or NULL
static const char *selected_system(const tab_t *tab)
{
    const listbox_t *list = &tab->listbox;
    if (strcmp(tab->name, "favorite") != 0 && strcmp(tab->name, "recent") != 0)
        return NULL;
    if (list->cursor < 0 || list->cursor >= list->length || !list->items[list->cursor].arg)
        return NULL;
    const retro_file_t *file = list->items[list->cursor].arg;
    return file->app ? file->app->description : NULL;
}

// Side wheel: titles turn on a dark panel on the left, the chosen game's picture sits on the right
static void draw_wheel(tab_t *tab)
{
    const rg_color_t dark = RGB565(28, 28, 28), paper = RGB565(244, 241, 234), yellow = RGB565(255, 204, 51);
    const rg_color_t greys[4] = {0, RGB565(160, 160, 160), RGB565(110, 110, 110), RGB565(72, 72, 72)};
    const listbox_t *list = &tab->listbox;
    const int split = gui.width * 150 / 320;
    const int line = rg_gui_draw_text(0, 0, 0, "A", 0, 0, RG_TEXT_DUMMY_DRAW).height;
    const int bar_height = line * 2 + 4, step = line + 5;
    const int centre = gui.height * 100 / 240;
    char buffer[96];

    rg_gui_draw_rect(0, 0, split, gui.height, 0, 0, dark);
    rg_gui_draw_rect(split, 0, gui.width - split, gui.height, 0, 0, paper);
    const rg_image_t *logo = tab_logo(tab);
    const int name_x = logo ? 6 + LOGO_WIDTH + 6 : 8;
    if (logo)
        rg_gui_draw_image(6, 4, LOGO_WIDTH, HEADER_HEIGHT, false, logo);
    const int name_h = draw_name(name_x, 4, split - name_x, HEADER_HEIGHT + 2, tab->desc, yellow, C_NONE, dark, false, 0);

    // Rows above and below the chosen one fade with distance
    int above = (centre - bar_height / 2 - line - 12) / step, below = (gui.height - line - 8 - centre - bar_height / 2) / step;
    above = RG_MIN(above, 3);
    // The rows above start below the icon and the name
    above = RG_MIN(above, (centre - bar_height / 2 - (4 + RG_MAX(name_h, logo ? HEADER_HEIGHT : 0) + 2)) / step);
    below = RG_MIN(below, 3);
    for (int k = 1; k <= above; k++)
        rg_gui_draw_text(8, centre - bar_height / 2 - k * step, split - 10, item_text(list, list->cursor - k), greys[k], dark, 0);
    for (int k = 1; k <= below; k++)
        rg_gui_draw_text(8, centre + bar_height / 2 + 5 + (k - 1) * step, split - 10, item_text(list, list->cursor + k), greys[k], dark, 0);
    gui.layout_lines = above + below + 1;

    rg_gui_draw_rect(0, centre - bar_height / 2, split + 8, bar_height, 0, 0, yellow);
    if (list->length)
        rg_gui_draw_text(8, centre - line, split - 4, item_text(list, list->cursor), C_BLACK, yellow, RG_TEXT_BIGGER);

    snprintf(buffer, sizeof(buffer), "%d / %d", list->length ? list->cursor + 1 : 0, list->length);
    rg_gui_draw_text(8, gui.height - line - 4, split - 10, buffer, greys[2], dark, 0);

    // Picture box on the paper side: the game's cover or save picture, kept in proportion
    const char *system = selected_system(tab); // two lines below the picture
    const int note_y = gui.height - line * (system ? 3 : 2) - 12;
    const int box_x = split + 20, box_y = 22, box_w = gui.width - split - 34, box_h = note_y - 10 - box_y;
    if (tab->preview && tab->preview->width > 0 && tab->preview->height > 0)
    {
        int w = box_w, h = tab->preview->height * box_w / tab->preview->width;
        if (h > box_h)
        {
            h = box_h;
            w = tab->preview->width * box_h / tab->preview->height;
        }
        int x = box_x + (box_w - w) / 2, y = box_y + (box_h - h) / 2;
        rg_gui_draw_rect(x + 3, y + 3, w, h, 0, 0, dark);
        rg_gui_draw_image(x, y, w, h, true, tab->preview);
    }
    else
    {
        rg_gui_draw_rect(box_x + 3, box_y + 3, box_w, box_h, 0, 0, dark);
        rg_gui_draw_rect(box_x, box_y, box_w, box_h, 0, 0, greys[2]);
        rg_gui_draw_text(box_x + 4, box_y + box_h / 2 - line, box_w - 8, list->length ? item_text(list, list->cursor) : tab->desc,
                         C_WHITE, greys[2], RG_TEXT_MULTILINE | RG_TEXT_ALIGN_CENTER);
    }
    const char *status = tab->status[1].left; // the count is on the left already
    draw_name(split + 2, note_y, gui.width - split - 4, gui.height - line - 4 - note_y, (*status || !system) ? status : system,
              greys[3], C_NONE, paper, false, RG_TEXT_ALIGN_CENTER);
    char hints[50];
    snprintf(hints, sizeof(hints), "A %s  B systems", action_name(tab));
    rg_gui_draw_text(split + 2, gui.height - line - 4, gui.width - split - 4, hints, greys[2], paper, RG_TEXT_ALIGN_CENTER);
    rg_gui_draw_icons();
}

// Draws one run of fixed-width text and returns the x position after it
static int term_text(int x, int y, const char *text, rg_color_t fg, rg_color_t bg)
{
    return x + rg_gui_draw_text(x, y, 0, text, fg, bg, RG_TEXT_MONOSPACE | RG_TEXT_NO_PADDING).width;
}

// Bulletin board: fixed-width text in eight colours on black
static void draw_terminal(tab_t *tab)
{
    const rg_color_t black = C_BLACK, grey = RGB565(120, 120, 120), white = C_WHITE, magenta = RGB565(255, 85, 255);
    const rg_color_t cyan = RGB565(85, 255, 255), yellow = RGB565(255, 255, 85), green = RGB565(85, 255, 85);
    static const char *const banner[3] = { // 39 columns, every letter 4 wide with a 1 column gap
        " __   __  ___   __   __        __   __ ",
        "|__) |_    |   |__) /  \\  --  / _  /  \\",
        "|  \\ |__   |   |  \\ \\__/      \\__| \\__/",
    };
    const listbox_t *list = &tab->listbox;
    // The fixed 8 pixel wide font gives 40 columns on a 320 pixel screen whatever font the user picked
    const int user_font = rg_gui_use_font(1);
    const rg_rect_t cell = rg_gui_draw_text(0, 0, 0, "M", 0, 0, RG_TEXT_MONOSPACE | RG_TEXT_NO_PADDING | RG_TEXT_DUMMY_DRAW);
    const int cw = RG_MAX(cell.width, 1), ch = cell.height + 1;
    const int cols = RG_MIN(gui.width / cw, 90);
    char buffer[128], rule[96];
    int y = 2, x;

    rg_gui_draw_rect(0, 0, gui.width, gui.height, 0, 0, black);

    if (cols >= 39 && gui.height >= ch * 15) // the banner needs 39 columns and leaves 10 rows for games
    {
        for (int i = 0; i < 3; i++, y += ch)
            term_text(0, y, banner[i], i < 1 ? magenta : cyan, black);
    }
    else
    {
        term_text(cw, y, RG_PROJECT_NAME, magenta, black);
        y += ch;
    }

    memset(rule, '=', cols);
    rule[cols] = 0;
    term_text(0, y, rule, grey, black);
#ifdef RG_PROJECT_NAME_SUFFIX
    if (y > 2 * ch) // the banner only says RETRO-GO
        term_text(cw * (cols - (int)strlen(RG_PROJECT_NAME_SUFFIX) - 2), y, " " RG_PROJECT_NAME_SUFFIX " ", magenta, black);
#endif
    y += ch;

    // Systems as a row of tabs with their full names: the open one in brackets, then those that fit whole
    x = cw;
    for (int i = 0; i < (int)gui.tabs_count; i++)
    {
        const tab_t *other = gui.tabs[(gui.selected_tab + i) % gui.tabs_count];
        if (i > 0 && !other->enabled)
            continue;
        snprintf(buffer, sizeof(buffer), i == 0 ? "[%s]" : "%s", other->desc);
        if (i > 0 && x + (int)strlen(buffer) * cw > gui.width)
            break;
        x = term_text(x, y, buffer, i == 0 ? yellow : grey, black) + cw;
    }
    if (selected_system(tab)) // Favorites and Recently played: the chosen game's system on a line of its own
    {
        y += ch;
        term_text(cw * 2, y, selected_system(tab), cyan, black);
    }
    y += ch + 4;
    memset(rule, '-', cols);

    int rows = (gui.height - y - ch * 2 - 2) / ch;
    rows = RG_MAX(rows, 1);
    gui.layout_lines = rows;
    const int list_top = y;
    int first = list->cursor - rows / 2;
    first = RG_MIN(first, list->length - rows);
    first = RG_MAX(first, 0);
    for (int i = 0; i < rows; i++, y += ch)
    {
        int idx = first + i;
        if (idx >= list->length)
            continue;
        if (idx == list->cursor)
        {
            rg_gui_draw_rect(0, y - 1, gui.width, ch, 0, 0, magenta);
            snprintf(buffer, sizeof(buffer), " >%02d %s", idx + 1, list->items[idx].text);
            buffer[cols] = 0;
            term_text(0, y, buffer, black, magenta);
        }
        else
        {
            snprintf(buffer, sizeof(buffer), "  %02d ", idx + 1);
            x = term_text(0, y, buffer, grey, black);
            snprintf(buffer, sizeof(buffer), "%s", list->items[idx].text);
            buffer[RG_MAX(cols - 5, 0)] = 0;
            term_text(x, y, buffer, white, black);
        }
    }
    if (list->length == 0)
        term_text(cw * 2, y - rows * ch, tab->desc, white, black);

    // The system's icon in the list's top right corner, in the eight colours
    const rg_image_t *logo = tab_logo(tab);
    if (logo && gui.width >= LOGO_WIDTH * 4)
    {
        const int lx = gui.width - LOGO_WIDTH - 4;
        rg_gui_draw_rect(lx - 4, list_top - 1, LOGO_WIDTH + 8, HEADER_HEIGHT + 4, 0, 0, black);
        draw_logo_8_colours(lx, list_top, logo);
    }

    y = gui.height - ch * 2;
    term_text(0, y, rule, grey, black);
    y += ch;
    x = term_text(cw, y, "A", cyan, black);
    snprintf(buffer, sizeof(buffer), ":%s ", action_name(tab));
    x = term_text(x, y, buffer, grey, black);
    x = term_text(x, y, "B", cyan, black);
    x = term_text(x, y, ":systems ", grey, black);
    x = term_text(x, y, "MENU", cyan, black);
    term_text(x, y, ":opts", grey, black);
    snprintf(buffer, sizeof(buffer), "%02d/%d", list->length ? list->cursor + 1 : 0, list->length);
    term_text(gui.width - ((int)strlen(buffer) + 1) * cw, y, buffer, yellow, black);
    // Free memory indicator for the eight-colour count: green dot when a save picture or cover is loaded
    if (tab->preview)
        term_text(gui.width - cw * 2, 2, "*", green, black);
    rg_gui_use_font(user_font);
}

#ifdef RG_GUI_DUMP_FRAMES // development aid for the SDL2 build: pages also go to .ppm files
static void dump_surface(const char *prefix, int number, const rg_surface_t *surface)
{
    char dump_name[64];
    snprintf(dump_name, sizeof(dump_name), "%s-%03d.ppm", prefix, number);
    FILE *dump = fopen(dump_name, "wb");
    if (dump)
    {
        fprintf(dump, "P6 %d %d 255\n", surface->width, surface->height);
        for (int y = 0; y < surface->height; y++)
        {
            const uint16_t *line = (const uint16_t *)((const uint8_t *)surface->data + y * surface->stride);
            for (int x = 0; x < surface->width; x++)
            {
                uint16_t c = line[x];
                fputc((c >> 11) << 3, dump);
                fputc(((c >> 5) & 0x3F) << 2, dump);
                fputc((c & 0x1F) << 3, dump);
            }
        }
        fclose(dump);
    }
}
static void dump_frame(const char *prefix, int number)
{
    dump_surface(prefix, number, gui.surface);
}

void gui_dump_surface(const char *prefix, const rg_surface_t *surface)
{
    static int number = 0;
    dump_surface(prefix, number++, surface);
}

#endif

// One pixel wide line straight into the page (the grid floor needs slanted lines)
static void neon_line(int x0, int y0, int x1, int y1, rg_color_t color)
{
    int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx + dy;
    for (;;)
    {
        if (x0 >= 0 && x0 < gui.surface->width && y0 >= 0 && y0 < gui.surface->height)
            ((uint16_t *)((uint8_t *)gui.surface->data + y0 * gui.surface->stride))[x0] = color;
        if (x0 == x1 && y0 == y1)
            break;
        int e2 = 2 * err;
        if (e2 >= dy)
            err += dy, x0 += sx;
        if (e2 <= dx)
            err += dx, y0 += sy;
    }
}

// The neon sunset and grid floor. The cross lines of the floor move towards the viewer with phase (0-7).
static void neon_backdrop(int phase, int floor_bottom)
{
    const rg_color_t night = RGB565(10, 2, 28), pink = RGB565(255, 40, 180), cyan = RGB565(90, 250, 255);
    const int W = gui.width, H = gui.height, horizon = H * 150 / 240;

    // Sky: deep purple getting lighter towards the horizon
    for (int y = 0; y < horizon; y += 2)
    {
        int t = y * 255 / horizon;
        rg_gui_draw_rect(0, y, W, 2, 0, 0, RGB565(16 + t * 50 / 255, 6 + t * 4 / 255, 40 + t * 50 / 255));
    }
    // Sun: yellow to pink, with gaps in its lower part
    const int cx = W * 250 / 320, r = H * 52 / 240, cy = horizon - r * 32 / 52;
    for (int y = cy - r; y <= cy; y++)
    {
        int d = cy - y, half = 0;
        while ((half + 1) * (half + 1) + d * d <= r * r)
            half++;
        if (d < r * 22 / 52 && d % 7 >= 5)
            continue;
        int t = (r - d) * 255 / r;
        rg_gui_draw_rect(cx - half, y, half * 2 + 1, 1, 0, 0, RGB565(255, 220 - t * 170 / 255, 60 + t * 90 / 255));
    }
    // Floor
    rg_gui_draw_rect(0, horizon, W, H - horizon, 0, 0, night);
    const int depth = floor_bottom - horizon;
    for (int i = 0; i <= 8; i++)
    {
        int k = i * 8 + (phase & 7); // 0..71, squared for perspective
        if (k > 0 && k <= 64)
            rg_gui_draw_rect(0, horizon + depth * k * k / 4096, W, 1, 0, 0, pink);
    }
    for (int i = -12; i <= 12; i++)
        neon_line(W / 2 + i * W / 40, horizon, W / 2 + i * W * 3 / 16, floor_bottom, pink);
    rg_gui_draw_rect(0, horizon, W, 1, 0, 0, cyan);
}

// Neon grid: an 80's sunset over a grid floor, titles in cyan and pink
static void draw_neon(tab_t *tab)
{
    const rg_color_t night = RGB565(10, 2, 28), pink = RGB565(255, 40, 180), cyan = RGB565(90, 250, 255);
    const rg_color_t lilac = RGB565(214, 180, 255), rose = RGB565(255, 150, 230), panel = RGB565(20, 8, 48);
    const listbox_t *list = &tab->listbox;
    const int W = gui.width, H = gui.height;
    const int line = rg_gui_draw_text(0, 0, 0, "A", 0, 0, RG_TEXT_DUMMY_DRAW).height;
    const int foot = line + 4, horizon = H * 150 / 240;
    const int depth = H - foot - horizon;
    char buffer[96];

    neon_backdrop(0, H - foot);

    // The system's full name with a pink shadow, then the count
    const rg_image_t *logo = tab_logo(tab);
    const int tx = logo ? 8 + LOGO_WIDTH + 8 : 8;
    if (logo) // the system's icon in a cyan frame with a pink shadow
    {
        rg_gui_draw_rect(9, 7, LOGO_WIDTH + 2, HEADER_HEIGHT + 2, 0, 0, pink);
        rg_gui_draw_rect(6, 4, LOGO_WIDTH + 2, HEADER_HEIGHT + 2, 1, cyan, C_NONE);
        rg_gui_draw_image(7, 5, LOGO_WIDTH, HEADER_HEIGHT, false, logo);
    }
    int y = 4 + draw_name(tx, 4, W - tx - 34, line * 2 + 2, tab->desc, cyan, pink, C_TRANSPARENT, true, 0) + 2;
    const char *system = selected_system(tab);
    snprintf(buffer, sizeof(buffer), "%s%s%d/%d", system ?: "", system ? "  " : "", list->length ? list->cursor + 1 : 0, list->length);
    draw_name(tx + 2, y, W - tx - 6, line, buffer, rose, C_NONE, C_TRANSPARENT, false, 0);
    y += line + 6;
    if (logo)
        y = RG_MAX(y, 5 + HEADER_HEIGHT + 8);

    // Titles on the left; the chosen one on a pink bar
    const int list_w = W * 196 / 320, step = line + 2;
    rg_gui_draw_rect(0, horizon, list_w + 8, depth, 0, 0, night); // keeps titles readable below the horizon
    rg_gui_draw_rect(list_w + 8, horizon, 1, depth, 0, 0, cyan);
    int rows = (H - foot - 4 - y) / step;
    rows = RG_MAX(rows, 1);
    gui.layout_lines = rows;
    int first = list->cursor - rows / 2;
    first = RG_MIN(first, list->length - rows);
    first = RG_MAX(first, 0);
    for (int i = 0; i < rows; i++, y += step)
    {
        int idx = first + i;
        if (idx >= list->length)
            continue;
        if (idx == list->cursor)
        {
            rg_gui_draw_rect(4, y - 1, list_w, step, 0, 0, pink);
            rg_gui_draw_text(8, y, list_w - 8, list->items[idx].text, C_WHITE, pink, 0);
        }
        else
            rg_gui_draw_text(8, y, list_w - 8, list->items[idx].text, (idx & 1) ? lilac : cyan, C_TRANSPARENT, 0);
    }

    // The game's cover or save picture stands in front of the sun
    if (tab->preview && tab->preview->width > 0 && tab->preview->height > 0)
    {
        const int box_x = list_w + 12, box_w = W - box_x - 8, box_y = 4 + line * 3 + 8, box_h = H - foot - 10 - box_y;
        int w = box_w, h = tab->preview->height * box_w / tab->preview->width;
        if (h > box_h)
        {
            h = box_h;
            w = tab->preview->width * box_h / tab->preview->height;
        }
        int x = box_x + (box_w - w) / 2, py = box_y + (box_h - h) / 2;
        rg_gui_draw_rect(x + 3, py + 3, w, h, 0, 0, pink);
        rg_gui_draw_rect(x - 1, py - 1, w + 2, h + 2, 1, cyan, C_NONE);
        rg_gui_draw_image(x, py, w, h, true, tab->preview);
    }

    rg_gui_draw_rect(0, H - foot, W, foot, 0, 0, panel);
    rg_gui_draw_rect(0, H - foot, W, 1, 0, 0, cyan);
    char hints[50];
    snprintf(hints, sizeof(hints), "A %s  B systems  SEL/START next", action_name(tab));
    rg_gui_draw_text(6, H - foot + 3, W - 12, hints, rose, panel, 0);
    rg_gui_draw_icons();
}

// The systems page of the side wheel, the terminal and the neon grid: groups on the left, the systems of the
// chosen group on the right. The bright bar is in the column that UP and DOWN move in.
static void draw_systems(tab_t *current)
{
    const bool terminal = gui.layout == LAYOUT_TERMINAL, neon = gui.layout == LAYOUT_NEON;
    const int W = gui.width, H = gui.height;
    // Terminal: the 8 pixel font gives 40 columns, 10 for the groups, 1 between, 29 for the longest system name
    const int user_font = terminal ? rg_gui_use_font(1) : -1;
    const uint32_t flags = terminal ? RG_TEXT_MONOSPACE | RG_TEXT_NO_PADDING : 0;
    const rg_rect_t cell = rg_gui_draw_text(0, 0, 0, "M", 0, 0, flags | RG_TEXT_DUMMY_DRAW);
    const int line = cell.height, foot = line + 4;
    const int split = terminal ? cell.width * 10 : W * 104 / 320;
    const int right = terminal ? cell.width * 11 : split;
    const int pad = terminal ? 0 : 8;
    const int top = 5 + HEADER_HEIGHT + 6;
    rg_color_t left_back, right_back, left_ink, right_ink, bar, bar_ink, rest, rest_ink, title, hint, foot_back;

    if (terminal)
    {
        left_back = right_back = foot_back = C_BLACK, left_ink = right_ink = C_WHITE;
        bar = RGB565(255, 85, 255), bar_ink = C_BLACK, rest = RGB565(120, 120, 120), rest_ink = C_BLACK;
        title = RGB565(255, 255, 85), hint = RGB565(120, 120, 120);
        rg_gui_draw_rect(0, 0, W, H, 0, 0, C_BLACK);
        rg_gui_draw_rect(0, top - 4, W, 1, 0, 0, hint);
        rg_gui_draw_rect(0, H - foot, W, 1, 0, 0, hint);
    }
    else if (neon)
    {
        left_back = RGB565(20, 8, 48), right_back = RGB565(10, 2, 28), foot_back = left_back;
        left_ink = RGB565(90, 250, 255), right_ink = RGB565(214, 180, 255);
        bar = RGB565(255, 40, 180), bar_ink = C_WHITE, rest = RGB565(90, 40, 120), rest_ink = C_WHITE;
        title = RGB565(90, 250, 255), hint = RGB565(255, 150, 230);
        neon_backdrop(0, H - foot);
        rg_gui_draw_rect(0, top - 3, split, H - foot - top + 3, 0, 0, left_back);
        rg_gui_draw_rect(split, top - 3, W - split, H - foot - top + 3, 0, 0, right_back);
        rg_gui_draw_rect(split, top - 3, 1, H - foot - top + 3, 0, 0, title);
        rg_gui_draw_rect(0, top - 3, W, 1, 0, 0, title);
        rg_gui_draw_rect(0, H - foot, W, foot, 0, 0, foot_back);
        rg_gui_draw_rect(0, H - foot, W, 1, 0, 0, title);
    }
    else
    {
        left_back = foot_back = RGB565(28, 28, 28), right_back = RGB565(244, 241, 234);
        left_ink = RGB565(160, 160, 160), right_ink = RGB565(72, 72, 72);
        bar = RGB565(255, 204, 51), bar_ink = C_BLACK, rest = RGB565(110, 110, 110), rest_ink = C_WHITE;
        title = bar, hint = left_ink;
        rg_gui_draw_rect(0, 0, W, H, 0, 0, left_back);
        rg_gui_draw_rect(split, top - 3, W - split, H - foot - top + 3, 0, 0, right_back);
    }

    // The chosen system's icon and full name
    const rg_image_t *logo = tab_logo(current);
    if (logo && terminal)
        draw_logo_8_colours(4, 4, logo);
    else if (logo)
        rg_gui_draw_image(7, 5, LOGO_WIDTH, HEADER_HEIGHT, false, logo);
    const int title_x = logo ? 7 + LOGO_WIDTH + 8 : 8;
    draw_name(title_x, 5, W - title_x - 34, HEADER_HEIGHT, current->desc, title, neon ? bar : C_NONE,
              neon ? C_TRANSPARENT : foot_back, true, 0);

    // The groups that have a shown system, and the systems of the current one
    int groups[GROUP_COUNT], systems[RG_COUNT(gui.tabs)];
    int groups_count = 0, systems_count = 0, group_cursor = 0, system_cursor = 0;
    for (int i = 0; i < (int)gui.tabs_count; i++)
    {
        const tab_t *tab = gui.tabs[i];
        if (!tab->enabled && tab != current)
            continue;
        if (!groups_count || groups[groups_count - 1] != (int)tab->group)
            groups[groups_count++] = tab->group;
        if (tab->group != current->group)
            continue;
        group_cursor = groups_count - 1;
        if (tab == current)
            system_cursor = systems_count;
        systems[systems_count++] = i;
    }

    const int height = H - foot - 2 - top;
    // A group of one has nothing to choose: it opens from the left, and isn't listed again when it has the group's name
    const bool alone = systems_count == 1;
    if (alone)
        gui.pick_system = false;
    if (alone && strcmp(current->desc, gui_get_group_name(current->group)) == 0)
        systems_count = 0;
    // The Apps group shows what is installed instead; those rows can't be chosen here
    const bool list_apps = systems_count == 0 && current->group == GROUP_APPS;
    int apps_count = 0;
    while (list_apps && store_get_installed(apps_count))
        apps_count++;

    // All groups at once: draw_name takes a smaller font if the user's is too tall for that
    const int step = RG_MAX(terminal ? line : 9, RG_MIN(line + 6, height / GROUP_COUNT));
    const int rows = RG_MAX(height / step, 1);
    for (int column = 0; column < 2; column++)
    {
        const int count = !column ? groups_count : list_apps ? apps_count : systems_count;
        const int cursor = !column ? group_cursor : list_apps ? -1 : system_cursor;
        const int x = column ? right : 0, w = column ? W - right : split;
        const bool active = gui.pick_system == (column == 1);
        const int first = RG_MAX(RG_MIN(cursor - rows / 2, count - rows), 0);
        for (int i = 0; i < rows && first + i < count; i++)
        {
            const int idx = first + i, y = top + i * step;
            const char *text = !column ? gui_get_group_name(groups[idx]) : list_apps ? store_get_installed(idx)->name : gui.tabs[systems[idx]]->desc;
            if (list_apps && column && i == rows - 1 && idx < count - 1)
                text = "...";
            rg_color_t ink = column ? right_ink : left_ink, back = column ? right_back : left_back;
            if (idx == cursor)
            {
                back = active ? bar : rest, ink = active ? bar_ink : rest_ink;
                rg_gui_draw_rect(x + (neon && column), y, w - (neon && column), step, 0, 0, back);
            }
            if (terminal)
                term_text(x, y + (step - line) / 2, text, ink, back);
            else
                draw_name(x + pad, y, w - pad - 2, step, text, ink, C_NONE, back, false, NAME_CENTRED);
        }
    }

    if (list_apps && !apps_count)
    {
        const int w = W - right - pad - 2;
        if (terminal)
            term_text(right, top + (step - line) / 2, "No apps installed yet", right_ink, right_back);
        else
            draw_name(right + pad, top, w, step, "No apps installed yet", right_ink, C_NONE, right_back, false, NAME_CENTRED);
    }

    const char *hints = gui.pick_system ? "A open  B groups  UP/DOWN system" : alone ? "A open  UP/DOWN group" : "A choose  UP/DOWN group";
    rg_gui_draw_text(terminal ? 0 : 6, H - foot + 3, W - 6, hints, hint, foot_back, flags);
    if (terminal)
        rg_gui_use_font(user_font);
    rg_gui_draw_icons();
}

const char *gui_wait_for_network(void)
{
#ifdef RG_ENABLE_NETWORKING
    const bool waits = rg_network_get_info().state == RG_NETWORK_CONNECTING;
    const char *problem = rg_gui_wait_for_network();
    if (waits)
        gui_redraw(); // the box is gone
    return problem;
#else
    return "This build has no Wi-Fi.";
#endif
}

void gui_redraw(void)
{
    if (gui.layout != rg_gui_get_look()) // Options > Theme changed the look
    {
        gui.layout = rg_gui_get_look();
        gui.layout_lines = 0;
    }

    if (gui.page) // a page covers the launcher, also behind its own dialogs
    {
        gui.page();
        return;
    }

    rg_display_sync(true);
    rg_gui_set_surface(gui.surface);

    tab_t *tab = gui_get_current_tab();
    if (!tab)
    {
        RG_LOGW("No tab to redraw...");
    }
    else if (!gui.browse && gui.layout != LAYOUT_CLASSIC)
    {
        draw_systems(tab);
    }
    else if (gui.browse && gui.layout == LAYOUT_WHEEL)
    {
        draw_wheel(tab);
    }
    else if (gui.browse && gui.layout == LAYOUT_TERMINAL)
    {
        draw_terminal(tab);
    }
    else if (gui.browse && gui.layout == LAYOUT_NEON)
    {
        draw_neon(tab);
    }
    else if (gui.browse)
    {
        gui_draw_background(tab, 4);
        gui_draw_header(tab, 0);
        gui_draw_status(tab);
        gui_draw_list(tab);
        gui_draw_preview(tab);
    }
    else
    {
        gui_draw_background(tab, 0);
        gui_draw_header(tab, (gui.height - HEADER_HEIGHT) / 2);
        if (needs_name(tab))
            draw_name(LOGO_WIDTH + 12, (gui.height + HEADER_HEIGHT) / 2 - 16, gui.width - LOGO_WIDTH - 16, 18, tab->desc,
                      gui.theme->foreground, C_NONE, C_TRANSPARENT, false, 0);
        // The group stands above the system: UP and DOWN go to the next group, LEFT and RIGHT to the next system
        if (strcmp(tab->desc, gui_get_group_name(tab->group)) != 0)
            rg_gui_draw_text(LOGO_WIDTH + 12, (gui.height - HEADER_HEIGHT) / 2 - 18, 0, gui_get_group_name(tab->group),
                             gui.theme->foreground, C_TRANSPARENT, 0);
        // gui_draw_tab_indicator();
    }

    rg_gui_set_surface(NULL);
#ifdef RG_GUI_DUMP_FRAMES
    static int frame_number = 0;
    dump_frame("frame", frame_number++);
#endif
    rg_display_submit(gui.surface, 0);
}

static void format_time(char *out, size_t size, int seconds)
{
    if (seconds >= 3600)
        snprintf(out, size, "%d:%02d:%02d", seconds / 3600, seconds / 60 % 60, seconds % 60);
    else
        snprintf(out, size, "%d:%02d", seconds / 60, seconds % 60);
}

static void player_terminal(const gui_player_t *p, const char *times)
{
    const rg_color_t black = C_BLACK, grey = RGB565(120, 120, 120), white = C_WHITE, magenta = RGB565(255, 85, 255);
    const rg_color_t cyan = RGB565(85, 255, 255), yellow = RGB565(255, 255, 85), green = RGB565(85, 255, 85);
    const int user_font = rg_gui_use_font(1);
    const rg_rect_t cell = rg_gui_draw_text(0, 0, 0, "M", 0, 0, RG_TEXT_MONOSPACE | RG_TEXT_NO_PADDING | RG_TEXT_DUMMY_DRAW);
    const int cw = RG_MAX(cell.width, 1), ch = cell.height + 1;
    const int cols = RG_MIN(gui.width / cw, 90) - 2;
    char buffer[128], rule[96];
    int x, y = 4;

    rg_gui_draw_rect(0, 0, gui.width, gui.height, 0, 0, black);
    memset(rule, '-', cols);
    rule[cols] = 0;
    x = term_text(cw, y, p->is_radio ? "RADIO" : "MUSIC", magenta, black);
    snprintf(buffer, sizeof(buffer), "  %02d/%d", p->track, p->tracks);
    x = term_text(x, y, buffer, yellow, black);
    x = term_text(x, y, "  ", yellow, black);
    snprintf(buffer, sizeof(buffer), "%s", p->paused ? "PAUSED" : p->status ? p->status : "PLAYING");
    for (char *c = buffer; *c; c++)
        *c = toupper((unsigned char)*c);
    term_text(x, y, buffer, p->paused || p->status ? yellow : green, black);
    y += ch;
    term_text(cw, y, rule, grey, black);
    y += ch * 2;
    wrap_words(buffer, sizeof(buffer), p->title, cols * cw, RG_TEXT_MONOSPACE | RG_TEXT_NO_PADDING);
    y += rg_gui_draw_text(cw, y, cols * cw, buffer, white, black, RG_TEXT_MULTILINE | RG_TEXT_MONOSPACE | RG_TEXT_NO_PADDING).height + 4;
    if (p->artist[0])
        rg_gui_draw_text(cw, y, cols * cw, p->artist, cyan, black, RG_TEXT_MONOSPACE | RG_TEXT_NO_PADDING);

    const int inner = cols - 2;
    y = gui.height - ch * 8;
    const int full = p->duration > 0 ? RG_MIN(inner, (int)((int64_t)inner * p->position / p->duration)) : 0;
    buffer[0] = '[';
    for (int i = 0; i < inner; i++)
        buffer[i + 1] = i < full ? '#' : '.';
    strcpy(buffer + inner + 1, "]");
    if (!p->is_radio)
        term_text(cw, y, buffer, magenta, black);
    y += ch;
    x = term_text(cw, y, times, yellow, black);
    snprintf(buffer, sizeof(buffer), "  volume %s", p->volume);
    term_text(x, y, buffer, cyan, black);
    y += ch;
    term_text(cw, y, p->details, grey, black);

    y = gui.height - ch * 4;
    term_text(cw, y, rule, grey, black);
    term_text(cw, y + ch, "A:pause  B:stop  UP/DOWN:volume", grey, black);
    term_text(cw, y + ch * 2, p->can_save ? "LEFT/RIGHT:station START:save SEL:dark" : p->is_radio ? "LEFT/RIGHT:station  SEL:dark" : "LEFT/RIGHT:track, hold:seek  SEL:dark", grey, black);
    rg_gui_use_font(user_font);
}

// The music player's screen, in the chosen look
void gui_draw_player(const gui_player_t *p)
{
    char times[32], buffer[128];
    format_time(times, sizeof(times), p->position);
    if (p->duration > 0)
    {
        size_t len = strlen(times);
        snprintf(times + len, sizeof(times) - len, " / ");
        format_time(times + len + 3, sizeof(times) - len - 3, p->duration);
    }

    rg_display_sync(true);
    rg_gui_set_surface(gui.surface);
    if (gui.layout == LAYOUT_TERMINAL)
    {
        player_terminal(p, times);
    }
    else
    {
        const int W = gui.width, H = gui.height;
        const int line = rg_gui_draw_text(0, 0, 0, "A", 0, 0, RG_TEXT_DUMMY_DRAW).height;
        const int top = 5 + HEADER_HEIGHT + 8, foot = line * 2 + 8, box_x = 10, box_w = W - 20, box_h = H - foot - 6 - top;
        rg_color_t card, frame, ink, dim, accent, groove, head;

        if (gui.layout == LAYOUT_NEON)
        {
            card = RGB565(20, 8, 48), frame = RGB565(90, 250, 255), ink = C_WHITE, dim = RGB565(214, 180, 255);
            accent = RGB565(255, 40, 180), groove = RGB565(60, 30, 100), head = RGB565(90, 250, 255);
            neon_backdrop(0, H - foot);
            rg_gui_draw_rect(0, H - foot, W, foot, 0, 0, card);
            rg_gui_draw_rect(box_x + 3, top + 3, box_w, box_h, 0, 0, accent);
        }
        else if (gui.layout == LAYOUT_WHEEL)
        {
            card = RGB565(244, 241, 234), frame = card, ink = RGB565(28, 28, 28), dim = RGB565(110, 110, 110);
            accent = RGB565(255, 204, 51), groove = RGB565(205, 200, 190), head = accent;
            rg_gui_draw_rect(0, 0, W, H, 0, 0, RGB565(28, 28, 28));
        }
        else
        {
            card = C_BLACK, frame = C_DIM_GRAY, ink = C_WHITE, dim = C_GRAY, accent = C_FOREST_GREEN, groove = C_DIM_GRAY, head = C_WHITE;
            gui_draw_background(p->tab, 4);
        }

        const rg_image_t *logo = tab_logo(p->tab);
        const int head_x = logo ? box_x + LOGO_WIDTH + 8 : box_x;
        if (logo)
            rg_gui_draw_image(box_x, 5, LOGO_WIDTH, HEADER_HEIGHT, false, logo);
        rg_gui_draw_text(head_x, 5, 0, p->paused ? _("Paused") : p->status ? p->status : _("Playing"), head, C_TRANSPARENT, RG_TEXT_BIGGER);
        snprintf(buffer, sizeof(buffer), "%d / %d", p->track, p->tracks);
        rg_gui_draw_text(head_x + 2, 5 + line * 2, 0, buffer, head, C_TRANSPARENT, 0);

        rg_gui_draw_rect(box_x, top, box_w, box_h, 1, frame, card);
        const int x = box_x + 8, w = box_w - 16;
        int y = top + 6;
        const bool wide = rg_gui_draw_text(0, 0, 0, p->title, 0, 0, RG_TEXT_BIGGER | RG_TEXT_DUMMY_DRAW).width > w;
        wrap_words(buffer, sizeof(buffer), p->title, wide ? w : 9999, 0);
        y += rg_gui_draw_text(x, y, w, buffer, ink, card, wide ? RG_TEXT_MULTILINE : RG_TEXT_BIGGER).height + 2;
        if (p->artist[0])
            rg_gui_draw_text(x, y, w, p->artist, dim, card, 0);

        // From the bottom of the card up: volume, times, progress
        y = top + box_h - line - 5;
        snprintf(buffer, sizeof(buffer), _("Volume %s"), p->volume);
        rg_gui_draw_text(x, y, w / 2, buffer, dim, card, 0);
        rg_gui_draw_text(x + w / 2, y, w - w / 2, p->details, dim, card, RG_TEXT_ALIGN_RIGHT);
        y -= line + 2;
        rg_gui_draw_text(x, y, w, times, ink, card, 0);
        y -= 10;
        if (!p->is_radio)
            rg_gui_draw_rect(x, y, w, 7, 0, 0, groove);
        if (p->duration > 0)
        {
            const int full = RG_MIN(w, (int)((int64_t)w * p->position / p->duration));
            if (full > 0)
                rg_gui_draw_rect(x, y, full, 7, 0, 0, accent);
            rg_gui_draw_rect(RG_MIN(x + full, x + w - 3), y - 2, 3, 11, 0, 0, ink);
        }

        const rg_color_t hint = gui.layout == LAYOUT_WHEEL ? RGB565(160, 160, 160) : dim;
        rg_gui_draw_text(box_x, H - foot + 3, box_w, "A pause  B stop  UP/DOWN volume", hint, C_TRANSPARENT, 0);
        const char *keys = p->can_save ? "LEFT/RIGHT station  START save  SELECT dark"
                         : p->is_radio ? "LEFT/RIGHT station  SELECT dark" : "LEFT/RIGHT track, hold to seek  SELECT dark";
        rg_gui_draw_text(box_x, H - foot + 3 + line, box_w, keys, hint, C_TRANSPARENT, 0);
    }
    rg_gui_set_surface(NULL);
#ifdef RG_GUI_DUMP_FRAMES
    static int frame_number = 0;
    dump_frame("player", frame_number++);
#endif
    rg_display_submit(gui.surface, 0);
}

static void figures_terminal(const gui_figures_t *f)
{
    const rg_color_t black = C_BLACK, grey = RGB565(120, 120, 120), white = C_WHITE, magenta = RGB565(255, 85, 255);
    const rg_color_t cyan = RGB565(85, 255, 255), yellow = RGB565(255, 255, 85);
    const int user_font = rg_gui_use_font(1);
    const rg_rect_t cell = rg_gui_draw_text(0, 0, 0, "M", 0, 0, RG_TEXT_MONOSPACE | RG_TEXT_NO_PADDING | RG_TEXT_DUMMY_DRAW);
    const int cw = RG_MAX(cell.width, 1), ch = cell.height + 1;
    const int cols = RG_MIN(gui.width / cw, 90) - 2, right = cw * (cols + 1);
    char buffer[128], rule[96];
    int y = 4;

    rg_gui_draw_rect(0, 0, gui.width, gui.height, 0, 0, black);
    memset(rule, '-', cols);
    rule[cols] = 0;
    term_text(cw, y, f->title, magenta, black);
    snprintf(buffer, sizeof(buffer), "%d/%d", f->page, f->pages);
    term_text(right - (int)strlen(buffer) * cw, y, buffer, yellow, black);
    y += ch;
    term_text(cw, y, rule, grey, black);
    y += ch;

    // A blank line between the rows if there is room for it; one line a row if there isn't room for two
    const int rows = (gui.height - y - ch * 2 - 4) / ch;
    const int gap = f->meters_count * 3 + f->facts_count <= rows ? ch : 0;
    const bool compact = f->meters_count * 2 + f->facts_count > rows;
    for (int i = 0; i < f->meters_count; i++)
    {
        const gui_meter_t *m = &f->meters[i];
        term_text(cw, y, m->label, white, black);
        const int inner = compact ? RG_MAX(cols - 26, 4) : cols - 2, full = inner * RG_MAX(m->percent, 0) / 100;
        if (!compact)
        {
            term_text(right - (int)strlen(m->value) * cw, y, m->value, cyan, black);
            y += ch;
        }
        buffer[0] = '[';
        for (int c = 0; c < inner; c++)
            buffer[c + 1] = c < full ? '#' : '.';
        strcpy(buffer + inner + 1, "]");
        term_text(compact ? right - (inner + 7) * cw : cw, y, buffer, m->percent < 0 ? grey : magenta, black);
        if (compact)
        {
            snprintf(buffer, sizeof(buffer), "%4d%%", m->percent);
            term_text(right - cw * 5, y, m->percent < 0 ? "    -" : buffer, cyan, black);
        }
        y += ch + gap;
    }
    for (int i = 0; i < f->facts_count; i++, y += ch)
    {
        term_text(cw, y, f->facts[i].label, grey, black);
        term_text(cw * 16, y, f->facts[i].value, white, black);
    }

    term_text(cw, gui.height - ch * 2 - 2, rule, grey, black);
    term_text(cw, gui.height - ch - 2, f->hint, grey, black);
    rg_gui_use_font(user_font);
}

#define FIGURES_BAR 5

// Does everything fit a box of this size in the current font?
static bool figures_fit(const gui_figures_t *f, int width, int height)
{
    #define WIDTH(text) (rg_gui_draw_text(0, 0, 0, (text), 0, 0, RG_TEXT_DUMMY_DRAW).width)
    const int line = rg_gui_draw_text(0, 0, 0, "A", 0, 0, RG_TEXT_DUMMY_DRAW).height;
    if (f->meters_count * (line + FIGURES_BAR + 2) + f->facts_count * line > height)
        return false;
    for (int i = 0; i < f->meters_count; i++)
        if (WIDTH(f->meters[i].label) + WIDTH(f->meters[i].value) + 6 > width)
            return false;
    return true;
    #undef WIDTH
}

// A page of figures, in the chosen look
void gui_draw_figures(const gui_figures_t *f)
{
    rg_display_sync(true);
    rg_gui_set_surface(gui.surface);
    if (gui.layout == LAYOUT_TERMINAL)
    {
        figures_terminal(f);
    }
    else
    {
        const int W = gui.width, H = gui.height;
        const int user_line = rg_gui_draw_text(0, 0, 0, "A", 0, 0, RG_TEXT_DUMMY_DRAW).height;
        const int top = user_line * 2 + 8, foot = user_line + 7, box_x = 6, box_w = W - 12, box_h = H - foot - 5 - top;
        const int x = box_x + 7, w = box_w - 14;
        rg_color_t card, frame, ink, dim, accent, groove, head, hint;

        if (gui.layout == LAYOUT_NEON)
        {
            card = RGB565(20, 8, 48), frame = head = RGB565(90, 250, 255), ink = C_WHITE, dim = hint = RGB565(214, 180, 255);
            accent = RGB565(255, 40, 180), groove = RGB565(60, 30, 100);
            neon_backdrop(0, H - foot);
            rg_gui_draw_rect(0, H - foot, W, foot, 0, 0, card);
            rg_gui_draw_rect(box_x + 3, top + 3, box_w, box_h, 0, 0, accent);
        }
        else if (gui.layout == LAYOUT_WHEEL)
        {
            card = frame = RGB565(244, 241, 234), ink = RGB565(28, 28, 28), dim = RGB565(110, 110, 110), hint = RGB565(160, 160, 160);
            accent = head = RGB565(255, 204, 51), groove = RGB565(205, 200, 190);
            rg_gui_draw_rect(0, 0, W, H, 0, 0, RGB565(28, 28, 28));
        }
        else
        {
            card = C_BLACK, frame = groove = C_DIM_GRAY, ink = head = C_WHITE, dim = hint = C_DARK_GRAY, accent = C_FOREST_GREEN;
            rg_gui_draw_rect(0, 0, W, H, 0, 0, gui.theme->background);
        }

        char buffer[16];
        snprintf(buffer, sizeof(buffer), "%d / %d", f->page, f->pages);
        rg_gui_draw_text(box_x + 2, 4, 0, f->title, head, C_TRANSPARENT, RG_TEXT_BIGGER);
        rg_gui_draw_text(W / 2, 4 + user_line / 2, W / 2 - box_x - 2, buffer, head, C_TRANSPARENT, RG_TEXT_ALIGN_RIGHT);
        rg_gui_draw_text(box_x + 2, H - foot + 4, box_w, f->hint, hint, C_TRANSPARENT, 0);
        rg_gui_draw_rect(box_x, top, box_w, box_h, 1, frame, card);

        // The user's font, or the first smaller one that shows everything
        static const int8_t fonts[] = {-1, 5, 3, 0}; // Vera 11, DejaVu 12, basic 8 (the lowest)
        int user_font = -1;
        for (size_t i = 0; i < RG_COUNT(fonts); i++)
        {
            const int previous = rg_gui_use_font(fonts[i]);
            if (i == 0)
                user_font = previous;
            if (figures_fit(f, w, box_h - 8))
                break;
        }
        const int line = rg_gui_draw_text(0, 0, 0, "A", 0, 0, RG_TEXT_DUMMY_DRAW).height;
        const int rows = f->meters_count + f->facts_count;
        const int spare = box_h - 8 - f->meters_count * (line + FIGURES_BAR + 2) - f->facts_count * line;
        const int gap = rows > 0 ? RG_MAX(RG_MIN(spare / rows, 9), 0) : 0;
        int y = top + 4;
        for (int i = 0; i < f->meters_count; i++)
        {
            const gui_meter_t *m = &f->meters[i];
            rg_gui_draw_text(x, y, w, m->label, ink, card, 0);
            const int value_w = rg_gui_draw_text(0, 0, 0, m->value, 0, 0, RG_TEXT_DUMMY_DRAW).width;
            rg_gui_draw_text(x + w - value_w, y, value_w, m->value, dim, card, 0);
            y += line + 1;
            rg_gui_draw_rect(x, y, w, FIGURES_BAR, 0, 0, groove);
            const int full = w * RG_MIN(RG_MAX(m->percent, 0), 100) / 100;
            if (full > 0)
                rg_gui_draw_rect(x, y, full, FIGURES_BAR, 0, 0, accent);
            y += FIGURES_BAR + 1 + gap;
        }
        for (int i = 0; i < f->facts_count; i++, y += line + gap)
        {
            rg_gui_draw_text(x, y, w / 3, f->facts[i].label, dim, card, 0);
            rg_gui_draw_text(x + w / 3 + 4, y, w * 2 / 3 - 4, f->facts[i].value, ink, card, 0);
        }
        rg_gui_use_font(user_font);
    }
    rg_gui_set_surface(NULL);
#ifdef RG_GUI_DUMP_FRAMES
    static int frame_number = 0;
    dump_frame("system", frame_number++);
#endif
    rg_display_submit(gui.surface, 0);
}

// Name, time and place in the film, over the lower edge of the picture. A duration below 0 leaves the time and place out.
void gui_draw_video_bar(rg_surface_t *picture, const char *title, const char *note, int position, int duration)
{
    static const rg_color_t colours[LAYOUT_COUNT][3] = { // back, text, bar
        [LAYOUT_CLASSIC] = {C_BLACK, C_WHITE, C_FOREST_GREEN},
        [LAYOUT_WHEEL] = {RGB565(28, 28, 28), C_WHITE, RGB565(255, 204, 51)},
        [LAYOUT_TERMINAL] = {C_BLACK, RGB565(85, 255, 255), RGB565(255, 85, 255)},
        [LAYOUT_NEON] = {RGB565(20, 8, 48), RGB565(90, 250, 255), RGB565(255, 40, 180)},
    };
    const rg_color_t *c = colours[gui.layout % LAYOUT_COUNT];
    char times[40];
    size_t len;

    format_time(times, sizeof(times), position);
    if (duration > 0)
    {
        len = strlen(times);
        snprintf(times + len, sizeof(times) - len, " / ");
        format_time(times + len + 3, sizeof(times) - len - 3, duration);
    }
    rg_gui_set_surface(picture);
    const int line = rg_gui_draw_text(0, 0, 0, "A", 0, 0, RG_TEXT_DUMMY_DRAW).height;
    const int W = picture->width, bar = duration < 0 ? 0 : line + 10, y = picture->height - line - 4 - bar;
    rg_gui_draw_rect(0, y, W, picture->height - y, 0, 0, c[0]);
    if (duration < 0)
    {
        const int note_width = rg_gui_draw_text(0, 0, 0, note, 0, 0, RG_TEXT_DUMMY_DRAW).width;
        rg_gui_draw_text(6, y + 2, W - 18 - note_width, title, c[1], c[0], 0);
        rg_gui_draw_text(W - 6 - note_width, y + 2, note_width, note, c[1], c[0], 0);
        rg_gui_set_surface(NULL);
        return;
    }
    rg_gui_draw_text(6, y + 2, W - 12, title, c[1], c[0], 0);
    rg_gui_draw_text(6, y + 2 + line, W / 2, times, c[1], c[0], 0);
    rg_gui_draw_text(W / 2, y + 2 + line, W / 2 - 6, note, c[1], c[0], RG_TEXT_ALIGN_RIGHT);
    rg_gui_draw_rect(6, y + line * 2 + 5, W - 12, 4, 0, 0, C_DIM_GRAY);
    if (duration > 0 && position > 0)
        rg_gui_draw_rect(6, y + line * 2 + 5, RG_MAX(1, (int)((int64_t)(W - 12) * RG_MIN(position, duration) / duration)), 4, 0, 0, c[2]);
    rg_gui_set_surface(NULL);
}

// Screen saver for the game list: nothing stays in one place, and it wears the chosen look.
// Any key ends it; the key does nothing else. Auto sleep still counts from the last key.
void gui_screensaver(void)
{
    static const char *const word = RG_PROJECT_NAME;
    const int W = gui.width, H = gui.height;
    const int64_t started = rg_input_get_last_activity();
    int x = W / 4, y = H / 4, dx = 2, dy = 1, frame = 0, tint = 0;

    while (!rg_input_read_gamepad() && rg_input_get_last_activity() == started)
    {
        rg_display_sync(true);
        rg_gui_set_surface(gui.surface);
        const rg_rect_t box = rg_gui_draw_text(0, 0, 0, word, 0, 0, RG_TEXT_BIGGER | RG_TEXT_DUMMY_DRAW);
        if (gui.layout == LAYOUT_NEON)
        {
            neon_backdrop(frame, H);
            const int top = H * 150 / 240 - box.height - 4; // the word drifts across the sky only
            if (y > top)
                y = top, dy = -1;
            rg_gui_draw_text(x + 1, y + 1, 0, word, RGB565(255, 40, 180), C_TRANSPARENT, RG_TEXT_BIGGER);
            rg_gui_draw_text(x, y, 0, word, RGB565(90, 250, 255), C_TRANSPARENT, RG_TEXT_BIGGER);
        }
        else if (gui.layout == LAYOUT_TERMINAL)
        {
            static const rg_color_t tints[6] = {RGB565(255, 85, 255), RGB565(85, 255, 255), RGB565(255, 255, 85),
                                                RGB565(85, 255, 85), C_WHITE, RGB565(255, 85, 85)};
            rg_gui_draw_rect(0, 0, W, H, 0, 0, C_BLACK);
            rg_gui_draw_text(x, y, 0, "> " RG_PROJECT_NAME "_", tints[tint % 6], C_BLACK, 0);
        }
        else
        {
            const bool wheel = gui.layout == LAYOUT_WHEEL;
            const rg_color_t back = wheel ? RGB565(28, 28, 28) : C_BLACK, ink = wheel ? RGB565(255, 204, 51) : C_WHITE;
            rg_gui_draw_rect(0, 0, W, H, 0, 0, back);
            rg_gui_draw_rect(x - 6, y - 4, box.width + 12, box.height + 8, 0, 0, ink);
            rg_gui_draw_text(x, y, 0, word, back, ink, RG_TEXT_BIGGER);
        }
        rg_gui_set_surface(NULL);
#ifdef RG_GUI_DUMP_FRAMES
        if (frame % 25 == 0)
            dump_frame("saver", frame);
#endif
        rg_display_submit(gui.surface, 0);

        x += dx;
        y += dy;
        if (x < 8 || x + box.width > W - 8)
            dx = -dx, x += dx * 2, tint++;
        if (y < 6 || y + box.height > H - 6)
            dy = -dy, y += dy * 2, tint++;
        frame++;
        rg_system_tick(0); // lets auto sleep take over when its time comes
        rg_task_delay(70);
    }
    rg_input_wait_for_key(RG_KEY_ANY, false, 2000);
    gui.joystick = 0;
    gui.idle_counter = 0;
    gui_redraw();
}

// One line of 8 big letters, made of squares. Only the first columns are drawn, 0 to 48.
static void boot_word(int x, int y, int size, const char *word, int columns, rg_color_t color)
{
    static const struct {char letter; uint8_t rows[7];} letters[] = { // 5 squares wide, the highest bit is on the left
        {'-', {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}}, {'A', {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
        {'D', {0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E}}, {'E', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}},
        {'G', {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0E}}, {'M', {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}},
        {'O', {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}}, {'R', {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}},
        {'T', {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}}, {'X', {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11}},
    };
    for (int i = 0; word[i]; i++)
    {
        for (size_t l = 0; l < RG_COUNT(letters); l++)
        {
            if (letters[l].letter != word[i])
                continue;
            for (int cell = 0; cell < 35; cell++)
            {
                const int column = i * 6 + cell % 5;
                if (column < columns && x + column * size >= 0 && (letters[l].rows[cell / 5] & (0x10 >> (cell % 5))))
                    rg_gui_draw_rect(x + column * size, y + cell / 5 * size, size, size, 0, 0, color);
            }
        }
    }
}

// Just for fun when the console is switched on: the name, in the chosen look. Any key ends it and does nothing else.
void gui_boot_screen(void)
{
    static const char *const words[2] = {"RETRO-GO", "REMAXXED"};
    const int W = gui.width, H = gui.height;
    const int size = RG_MAX(RG_MIN(W * 5 / 320, H * 5 / 240), 1), word_w = 47 * size, x = (W - word_w) / 2;
    const int64_t started = rg_system_timer();
    const int moving = RG_MAX(RG_MIN(gui.boot_screen * 5 / 9, 2000), 1);
    int now = 0, frame = 0;
    const char *version = rg_system_get_app()->version;

    while (now < gui.boot_screen && !rg_input_read_gamepad())
    {
        const int percent = RG_MIN(now * 100 / moving, 100); // the rest of the time it stands still
        const int columns = 48 * percent / 100;

        rg_display_sync(true);
        rg_gui_set_surface(gui.surface);
        if (gui.layout == LAYOUT_NEON)
        {
            const int size = RG_MAX(RG_MIN(W * 4 / 320, H * 4 / 240), 1), x = (W - 47 * size) / 2; // stays above the sun
            const int away = (W + x) * (100 - percent) * (100 - percent) / 10000; // slows down as it arrives
            const int y = H * 8 / 240;
            neon_backdrop(now / 60, H);
            for (int i = 0; i < 2; i++)
            {
                const int word_x = x + (i ? away : -away), word_y = y + i * size * 8;
                boot_word(word_x + 2, word_y + 2, size, words[i], 48, RGB565(20, 8, 48));
                boot_word(word_x, word_y, size, words[i], 48, i ? RGB565(255, 40, 180) : RGB565(90, 250, 255));
            }
            rg_gui_draw_text(0, H - 24, W, version, RGB565(90, 250, 255), C_TRANSPARENT, RG_TEXT_ALIGN_CENTER);
        }
        else if (gui.layout == LAYOUT_TERMINAL)
        {
            const rg_color_t grey = RGB565(120, 120, 120), green = RGB565(85, 255, 85), yellow = RGB565(255, 255, 85);
            const int user_font = rg_gui_use_font(1);
            const int line = rg_gui_draw_text(0, 0, 0, "M", 0, 0, RG_TEXT_MONOSPACE | RG_TEXT_NO_PADDING | RG_TEXT_DUMMY_DRAW).height + 3;
            const rg_stats_t stats = rg_system_get_stats();
            char text[64];
            int y = 8;

            rg_gui_draw_rect(0, 0, W, H, 0, 0, C_BLACK);
            snprintf(text, sizeof(text), RG_PROJECT_NAME " %s", version);
            term_text(8, y, text, C_WHITE, C_BLACK);
            snprintf(text, sizeof(text), "MEMORY %d KB", (stats.totalMemoryInt + stats.totalMemoryExt) / 1024 * RG_MIN(percent * 2, 100) / 100);
            y += line;
            int end = term_text(8, y, text, grey, C_BLACK);
            if (percent >= 50)
                term_text(end, y, " OK", green, C_BLACK);
            y += line;
            if (percent >= 60)
            {
                end = term_text(8, y, "CARD", grey, C_BLACK);
                term_text(end, y, " OK", green, C_BLACK);
            }
            for (int i = 0; i < 2; i++)
                boot_word(x, H * 80 / 240 + i * size * 9, size, words[i], columns, i ? RGB565(85, 255, 255) : RGB565(255, 85, 255));
            if (percent >= 100)
                term_text(8, H - line * 2, "PRESS ANY KEY", yellow, C_BLACK);
            if ((now / 200) & 1)
                rg_gui_draw_rect(8 + (percent >= 100 ? 14 * 8 : 0), H - line * 2, 8, line - 3, 0, 0, yellow);
            rg_gui_use_font(user_font);
        }
        else
        {
            const bool wheel = gui.layout == LAYOUT_WHEEL;
            const rg_color_t back = wheel ? RGB565(28, 28, 28) : C_BLACK, ink = wheel ? RGB565(255, 204, 51) : C_WHITE;
            const int y = (H - size * 16) / 2 - 8, pad = size * 3;
            rg_gui_draw_rect(0, 0, W, H, 0, 0, back);
            boot_word(x, y, size, words[0], columns, ink);
            // The second word is cut out of a bar that opens with it
            if (columns > 0)
                rg_gui_draw_rect(x - pad, y + size * 10 - pad / 2, (word_w + pad * 2) * percent / 100, size * 7 + pad, 0, 0, ink);
            boot_word(x, y + size * 10, size, words[1], columns, back);
            rg_gui_draw_text(0, H - 24, W, version, wheel ? RGB565(160, 160, 160) : C_DARK_GRAY, back, RG_TEXT_ALIGN_CENTER);
        }
        rg_gui_set_surface(NULL);
#ifdef RG_GUI_DUMP_FRAMES
        dump_frame("boot", now);
#endif
        rg_display_submit(gui.surface, 0);
        frame++;
        rg_system_tick(0);
        rg_task_delay(10);
        now = (rg_system_timer() - started) / 1000;
    }
    RG_LOGI("Boot screen: %d pictures in %d ms\n", frame, now);
    rg_input_wait_for_key(RG_KEY_ANY, false, 2000);
}

void gui_draw_preview(tab_t *tab)
{
    if (tab->preview)
    {
        int height = RG_MIN(tab->preview->height, PREVIEW_HEIGHT);
        int width = RG_MIN(tab->preview->width, PREVIEW_WIDTH);
        rg_gui_draw_image(-width, -height, width, height, true, tab->preview);
    }
}

void gui_draw_background(tab_t *tab, int shade)
{
    // We can't losslessly change shade, must reload!
    if (tab->background && tab->background_shade > 0 && tab->background_shade != shade)
    {
        rg_surface_free(tab->background);
        tab->background = NULL;
    }

    if (!tab->background)
    {
        tab->background = gui_get_image("background", tab->name); // Try background_<tabname>.png
        if (!tab->background)
            tab->background = gui_get_image("background", NULL); // Fallback to a background.png
        tab->background_shade = 0;
        if (tab->background && (tab->background->width != gui.width || tab->background->height != gui.height))
        {
            rg_image_t *temp = rg_surface_resize(tab->background, gui.width, gui.height);
            if (temp)
            {
                rg_surface_free(tab->background);
                tab->background = temp;
            }
        }
    }

    if (tab->background && tab->background_shade != shade && shade > 0)
    {
        rg_image_t *img = tab->background;
        for (int y = 0; y < img->height; ++y)
        {
            uint16_t *line = img->data + y * img->stride;
            for (int x = 0; x < img->width; ++x)
            {
                int pixel = line[x];
                int r = ((pixel >> 11) & 0x1F) / shade;
                int g = ((pixel >> 5) & 0x3F) / shade;
                int b = ((pixel) & 0x1F) / shade;
                line[x] = ((r & 0x1F) << 11) | ((g & 0x3F) << 5) | ((b & 0x1F) << 0);
            }
        }
        tab->background_shade = shade;
    }

    if (tab->background)
        rg_gui_draw_image(0, 0, gui.width, gui.height, false, tab->background);
    else
        rg_gui_draw_rect(0, 0, gui.width, gui.height, 0, 0, gui.theme->background);
}

void gui_draw_header(tab_t *tab, int offset)
{
    if (!tab->banner)
        tab->banner = gui_get_image("banner", tab->name);
    if (!tab->logo)
        tab->logo = gui_get_image("logo", tab->name);

    rg_gui_draw_image(0, offset, LOGO_WIDTH, HEADER_HEIGHT, false, tab->logo);
    if (tab->banner)
        rg_gui_draw_image(LOGO_WIDTH + 1, offset + 8, 0, HEADER_HEIGHT - 8, false, tab->banner);
    else
        draw_name(LOGO_WIDTH + 8, offset + 6, gui.width - LOGO_WIDTH - 42, HEADER_HEIGHT - 22, tab->desc,
                  gui.theme->foreground, C_NONE, C_TRANSPARENT, true, 0);
}

void gui_draw_tab_indicator(void)
{
    char buffer[64] = {0};
    memset(buffer, '-', gui.tabs_count);
    rg_gui_draw_text(RG_GUI_CENTER, RG_GUI_BOTTOM, 0, buffer, C_DIM_GRAY, C_TRANSPARENT, RG_TEXT_BIGGER|RG_TEXT_MONOSPACE);
    memset(buffer, ' ', gui.tabs_count);
    buffer[gui.selected_tab] = '-';
    rg_gui_draw_text(RG_GUI_CENTER, RG_GUI_BOTTOM, 0, buffer, C_SNOW, C_TRANSPARENT, RG_TEXT_BIGGER|RG_TEXT_MONOSPACE);
}

void gui_draw_status(tab_t *tab)
{
    const int status_x = LOGO_WIDTH + 12;
    const int status_y = HEADER_HEIGHT - 16;
    char *txt_left = tab->status[tab->status[1].left[0] ? 1 : 0].left;
    char *txt_right = tab->status[tab->status[1].right[0] ? 1 : 0].right;
    const int left_width = rg_gui_draw_text(0, 0, 0, txt_left, 0, 0, RG_TEXT_DUMMY_DRAW).width + 4;
    const char *system = selected_system(tab) ?: (needs_name(tab) ? tab->desc : "");

    draw_name(status_x + left_width, status_y, gui.width - status_x - left_width, 18, *txt_right ? txt_right : system,
              gui.theme->foreground, C_NONE, C_TRANSPARENT, false, RG_TEXT_ALIGN_RIGHT);
    rg_gui_draw_text(status_x, status_y, 0, txt_left, gui.theme->foreground, C_TRANSPARENT, RG_TEXT_ALIGN_LEFT);
    rg_gui_draw_icons();
}

void gui_draw_list(tab_t *tab)
{
    rg_color_t fg[2] = {gui.theme->list.standard_fg, gui.theme->list.selected_fg};
    rg_color_t bg[2] = {gui.theme->list.standard_bg, gui.theme->list.selected_bg};

    const listbox_t *list = &tab->listbox;
    int line_height, top = HEADER_HEIGHT + 6;
    int lines = max_visible_lines(tab, &line_height);
    int line_offset = 0;

    if (tab->navpath)
    {
        char buffer[64];
        snprintf(buffer, 63, "[%s]",  tab->navpath);
        top += rg_gui_draw_text(0, top, gui.width, buffer, gui.theme->foreground, C_TRANSPARENT, 0).height;
    }

    top += ((gui.height - top) - (lines * line_height)) / 2;

    if (gui.scroll_mode == SCROLL_MODE_PAGING)
    {
        line_offset = (list->cursor / lines) * lines;
    }
    else // (gui.scroll_mode == SCROLL_MODE_CENTER)
    {
        line_offset = list->cursor - (lines / 2);
    }

    for (int i = 0; i < lines; i++)
    {
        int idx = line_offset + i;
        int selected = idx == list->cursor;
        char *label = (idx >= 0 && idx < list->length) ? list->items[idx].text : "";
        top += rg_gui_draw_text(0, top, gui.width, label, fg[selected], bg[selected], 0).height;
    }
}

void gui_set_preview(tab_t *tab, rg_image_t *preview)
{
    if (!tab)
        return;

    if (tab->preview)
        rg_surface_free(tab->preview);

    tab->preview = preview;
}

void gui_load_preview(tab_t *tab)
{
    listbox_item_t *item = gui_get_selected_item(tab);
    bool show_missing_cover = false;
    uint32_t order;

    gui_set_preview(tab, NULL);

    if (!item || !item->arg || gui.low_memory_mode)
        return;

    switch (gui.show_preview)
    {
        case PREVIEW_MODE_COVER_SAVE:
            show_missing_cover = true;
            order = 0x4123;
            break;
        case PREVIEW_MODE_SAVE_COVER:
            show_missing_cover = true;
            order = 0x1234;
            break;
        case PREVIEW_MODE_COVER_ONLY:
            show_missing_cover = true;
            order = 0x0123;
            break;
        case PREVIEW_MODE_SAVE_ONLY:
            show_missing_cover = false;
            order = 0x0004;
            break;
        default:
            show_missing_cover = false;
            order = 0x0000;
    }

    retro_file_t *file = item->arg;
    retro_app_t *app = file->app;
    uint32_t errors = 0;

    while (order && !tab->preview)
    {
        char path[RG_PATH_MAX + 1];
        size_t path_len = 0;
        int type = order & 0xF;

        order >>= 4;

        // Give up on any button press to improve responsiveness
        if ((gui.joystick |= rg_input_read_gamepad()))
            break;

        if (file->missing_cover & (1 << type))
            continue;

        if (type == 0x1 && app->use_crc_covers && application_get_file_crc32(file)) // Game cover (old format)
            path_len = snprintf(path, RG_PATH_MAX, "%s/%X/%08X.art", app->paths.covers, (int)(file->checksum >> 28), (int)file->checksum);
        else if (type == 0x2 && app->use_crc_covers && application_get_file_crc32(file)) // Game cover (png)
            path_len = snprintf(path, RG_PATH_MAX, "%s/%X/%08X.png", app->paths.covers, (int)(file->checksum >> 28), (int)file->checksum);
        else if (type == 0x3) // Game cover (based on filename)
        {
            path_len = snprintf(path, RG_PATH_MAX, "%s/%s", app->paths.covers, file->name);
            if (path_len < RG_PATH_MAX - 3) // Don't bother if we already have an overflow
                strcpy(path + path_len - strlen(rg_extension(file->name) ?: ""), "png");
        }
        else if (type == 0x4 && file->saves > 0) // Save state screenshot (png)
        {
            snprintf(path, RG_PATH_MAX, "%s/%s", file->folder, file->name);
            uint8_t last_used_slot = rg_emu_get_last_used_slot(path);
            if (last_used_slot != 0xFF)
            {
                char *preview = rg_emu_get_path(RG_PATH_SCREENSHOT + last_used_slot, path);
                path_len = snprintf(path, RG_PATH_MAX, "%s", preview);
                free(preview);
            }
        }

        if (path_len > 0 && path_len < RG_PATH_MAX)
        {
            RG_LOGD("Looking for %s", path);
            gui_set_preview(tab, rg_surface_load_image_file(path, 0));
            // A PICO-8 cart saved as a picture is its own cover
            if (type == 0x3 && !tab->preview && strcmp(app->short_name, "pico8") == 0 && rg_extension_match(file->name, "png"))
            {
                snprintf(path, RG_PATH_MAX, "%s/%s", file->folder, file->name);
                gui_set_preview(tab, rg_surface_load_image_file(path, 0));
            }
            // if (!tab->preview && rg_storage_exists(path))
            //     errors++;
        }

        file->missing_cover |= (tab->preview ? 0 : 1) << type;
    }

    if (!tab->preview && file->checksum && (show_missing_cover || errors))
    {
        RG_LOGD("No image found for '%s'\n", file->name);
        gui_set_status(tab, NULL, errors ? "Bad cover" : ""); // no cover: the header names the system there
        // gui_draw_status(tab);
        // tab->preview = gui_get_image("cover", file->app);
    }
}
