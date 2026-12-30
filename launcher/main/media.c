// The tabs that list a folder of music or video files: folders inside it, sorting, and what the players need to
// find the next file.
#include <rg_system.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "media.h"

#ifdef ESP_PLATFORM
#include <esp_heap_caps.h>
#endif

#define FAST_RESERVE (20 * 1024)

typedef struct
{
    uint32_t name; // offset in names
    bool is_folder;
} entry_t;

typedef struct
{
    const char *root, *what, *extensions;
    void (*play)(tab_t *tab, int index);
    const char *action_label;
    char *(*action)(bool *play_it);
    const char *path;
    entry_t *entries;
    size_t entries_count, entries_capacity;
    char *names; // one block for all names: thousands of small ones would fill the internal RAM
    size_t names_size, names_capacity;
} media_t;

static const entry_t action_entry = {.is_folder = true}; // so that the players pass over it

static int scan_folder_cb(const rg_scandir_t *item, void *arg)
{
    media_t *m = arg;
    if (!item->is_dir && !rg_extension_match(item->basename, m->extensions))
        return RG_SCANDIR_CONTINUE;
    if (item->basename[0] == '.') // hidden, or the "._" files that a Mac leaves behind
        return RG_SCANDIR_CONTINUE;

    const size_t len = strlen(item->basename) + 1;
    if (m->entries_count + 1 > m->entries_capacity)
    {
        const size_t capacity = m->entries_capacity * 2 + 256; // over 1 KB, so that it goes to PSRAM
        entry_t *grown = realloc(m->entries, capacity * sizeof(entry_t));
        if (!grown)
            return RG_SCANDIR_STOP;
        m->entries = grown;
        m->entries_capacity = capacity;
    }
    if (m->names_size + len > m->names_capacity)
    {
        const size_t capacity = m->names_capacity * 2 + 4096;
        char *grown = realloc(m->names, capacity);
        if (!grown)
            return RG_SCANDIR_STOP;
        m->names = grown;
        m->names_capacity = capacity;
    }
    memcpy(m->names + m->names_size, item->basename, len);
    m->entries[m->entries_count++] = (entry_t){.name = m->names_size, .is_folder = item->is_dir};
    m->names_size += len;
    return RG_SCANDIR_CONTINUE;
}

static void scan_folder(tab_t *tab, const char *path, const char *selection)
{
    media_t *m = tab->arg;
    const bool is_root = strcmp(path, m->root) == 0;
    m->path = rg_unique_string(path);
    m->entries_count = m->names_size = 0;

    memset(&tab->status, 0, sizeof(tab->status));
    tab->navpath = is_root ? NULL : rg_relpath(m->path); // B leaves the folder while this is set

    rg_storage_scandir(m->path, scan_folder_cb, m, 0);

    const int actions = is_root && m->action ? 1 : 0;
    gui_resize_list(tab, m->entries_count + actions);
    tab->listbox.cursor = 0;
    for (size_t i = 0; i < m->entries_count; i++)
    {
        listbox_item_t *item = &tab->listbox.items[i];
        const char *name = m->names + m->entries[i].name;
        if (m->entries[i].is_folder)
            snprintf(item->text, sizeof(item->text), "[%.80s]", name);
        else
            snprintf(item->text, sizeof(item->text), "%.*s", (int)(strrchr(name, '.') - name), name);
        item->group = m->entries[i].is_folder ? 1 : 2;
        item->arg = &m->entries[i];
    }
    if (actions)
    {
        listbox_item_t *item = &tab->listbox.items[m->entries_count];
        snprintf(item->text, sizeof(item->text), "[%s]", m->action_label);
        item->group = 0;
        item->arg = (void *)&action_entry;
    }
    gui_sort_list(tab);

    if (m->entries_count == 0)
    {
        gui_resize_list(tab, actions + 4);
        listbox_item_t *item = &tab->listbox.items[actions];
        for (int i = 0; i < 4; i++)
            item[i].arg = NULL;
        snprintf(item[0].text, sizeof(item[0].text), "%s", _("Nothing here yet"));
        sprintf(item[1].text, " ");
        snprintf(item[2].text, sizeof(item[2].text), _("Place %s files in: %s"), m->what, rg_relpath(m->path));
        snprintf(item[3].text, sizeof(item[3].text), "%s", _("You can hide this tab in the menu"));
    }
    for (int i = 0; selection && i < tab->listbox.length; i++)
    {
        const entry_t *entry = tab->listbox.items[i].arg;
        if (entry && entry != &action_entry && strcmp(m->names + entry->name, selection) == 0)
            tab->listbox.cursor = i;
    }
    gui_scroll_list(tab, SCROLL_SET, tab->listbox.cursor);
}

static void event_handler(gui_event_t event, tab_t *tab)
{
    media_t *m = tab->arg;
    listbox_item_t *item = gui_get_selected_item(tab);
    const entry_t *entry = item ? item->arg : NULL;

    if (event == TAB_INIT)
    {
        scan_folder(tab, m->path, NULL);
    }
    else if (event == TAB_ENTER || event == TAB_LEAVE || event == TAB_SCROLL)
    {
        gui_set_status(tab, NULL, "");
        gui_set_preview(tab, NULL);
    }
    else if (event == TAB_ACTION && entry)
    {
        if (entry == &action_entry)
        {
            bool play_it = false;
            char *made = m->action(&play_it);
            if (made)
            {
                scan_folder(tab, m->root, made);
                const entry_t *chosen = tab->listbox.items[tab->listbox.cursor].arg;
                if (play_it && chosen && !chosen->is_folder)
                {
                    m->play(tab, tab->listbox.cursor);
                    gui_scroll_list(tab, SCROLL_SET, tab->listbox.cursor);
                }
                free(made);
            }
            gui_redraw();
        }
        else if (entry->is_folder)
        {
            char path[RG_PATH_MAX + 1];
            if (snprintf(path, sizeof(path), "%s/%s", m->path, m->names + entry->name) < (int)sizeof(path))
                scan_folder(tab, path, NULL);
        }
        else
        {
            m->play(tab, tab->listbox.cursor);
            gui_scroll_list(tab, SCROLL_SET, tab->listbox.cursor);
        }
    }
    else if (event == TAB_BACK && tab->navpath)
    {
        char *selection = strdup(rg_basename(m->path));
        scan_folder(tab, rg_dirname(m->path), selection);
        free(selection);
    }
}

void media_add_tab(const char *name, const char *desc, const char *root, const char *what, const char *extensions,
                   void (*play)(tab_t *tab, int index))
{
    media_t *m = calloc(1, sizeof(media_t));
    if (!m)
        return;
    m->root = m->path = rg_unique_string(root);
    m->what = what;
    m->extensions = extensions;
    m->play = play;
    gui_add_tab(name, desc, m, event_handler);
}

void media_add_action(const char *tab_name, const char *label, char *(*action)(bool *play_it))
{
    for (size_t i = 0; i < gui.tabs_count; i++)
    {
        if (strcmp(gui.tabs[i]->name, tab_name) != 0)
            continue;
        media_t *m = gui.tabs[i]->arg;
        m->action_label = label;
        m->action = action;
    }
}

const char *media_name(const tab_t *tab, int index)
{
    const media_t *m = tab->arg;
    return m->names + ((const entry_t *)tab->listbox.items[index].arg)->name;
}

void media_title(const tab_t *tab, int index, char *out, size_t size)
{
    snprintf(out, size, "%s", media_name(tab, index));
    char *dot = strrchr(out, '.');
    if (dot && dot != out)
        *dot = 0;
}

void media_path(const tab_t *tab, int index, char *out, size_t size)
{
    snprintf(out, size, "%s/%s", ((const media_t *)tab->arg)->path, media_name(tab, index));
}

int media_find(const tab_t *tab, int index, int direction)
{
    for (; index >= 0 && index < tab->listbox.length; index += direction)
    {
        const entry_t *entry = tab->listbox.items[index].arg;
        if (entry && !entry->is_folder)
            return index;
    }
    return -1;
}

int media_count(const tab_t *tab, int last)
{
    int count = 0;
    for (int i = 0; i <= last && i < tab->listbox.length; i++)
        count += media_find(tab, i, 1) == i;
    return count;
}

void media_read_keys(media_keys_t *k)
{
    const int64_t now = rg_system_timer();
    const uint32_t down = rg_input_read_gamepad();
    const uint32_t pressed = down & ~k->held, released = k->held & ~down;

    if (pressed)
    {
        k->since = now;
        k->next_repeat = now + 400000;
        k->was_held = false;
    }
    k->held = down;
    k->pressed = k->repeat = pressed & ~k->swallow;
    k->released = released & ~k->swallow;
    k->swallow &= down;

    const uint32_t active = down & ~k->swallow;
    if (active && now >= k->next_repeat)
    {
        k->repeat = active;
        k->was_held = true;
        k->next_repeat = now + ((active & (RG_KEY_UP | RG_KEY_DOWN)) ? 50000 : 250000);
    }
}

void *media_alloc_fast(size_t size)
{
#ifdef ESP_PLATFORM
    const uint32_t caps = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
    if (heap_caps_get_free_size(caps) < size + FAST_RESERVE || heap_caps_get_largest_free_block(caps) < size)
        return rg_alloc(size, MEM_SLOW | MEM_NOPANIC);
#endif
    return rg_alloc(size, MEM_FAST | MEM_NOPANIC);
}
