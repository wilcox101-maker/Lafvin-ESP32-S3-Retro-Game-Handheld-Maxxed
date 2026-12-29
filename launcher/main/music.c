// The Music tab: lists the folders and MP3 files in /music and plays them.
//
// Decoding runs on the launcher's main task, which also reads the keys and draws. A second, small task passes the
// decoded sound on to the speaker. Between them sits a buffer of about half a second, which covers the card's slow
// moments (up to 168 ms were seen on a kit) and the time a page takes to draw.
#include <rg_system.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "gui.h"
#include "mp3file.h"
#include "music.h"

#define BLOCKS 24 // of 1152 stereo frames, 26 ms each at 44100 Hz: 0.6 s, 110 KB of PSRAM

typedef struct
{
    int generation; // blocks of an older generation are thrown away (after a seek or another track)
    int sample_rate;
    int position_ms;
    int count;
    int16_t pcm[MP3FILE_MAX_FRAMES * 2];
} block_t;

typedef struct
{
    block_t *blocks;
    unsigned head, tail; // head is written by the decoder only, tail by the speaker task only
    int generation;
    int position_ms;
    bool paused, quit, finished;
} player_t;

typedef struct
{
    uint32_t name; // offset in names
    bool is_folder;
} entry_t;

static const char *current_path = NULL;
static entry_t *entries = NULL;
static size_t entries_count = 0, entries_capacity = 0;
static char *names = NULL; // one block for all names: thousands of small ones would fill the internal RAM
static size_t names_size = 0, names_capacity = 0;

#define LOAD(var)       __atomic_load_n(&(var), __ATOMIC_ACQUIRE)
#define STORE(var, val) __atomic_store_n(&(var), (val), __ATOMIC_RELEASE)

static void speaker_task(void *arg)
{
    static const rg_audio_frame_t silence[128] = {0};
    player_t *p = arg;
    int idle = 0;

    while (!LOAD(p->quit))
    {
        const block_t *block = NULL;
        if (p->tail != LOAD(p->head))
        {
            block = &p->blocks[p->tail % BLOCKS];
            if (block->generation != LOAD(p->generation))
            {
                STORE(p->tail, p->tail + 1);
                continue;
            }
        }
        if (!block || LOAD(p->paused))
        {
            // The sound chip repeats its last buffers when nothing new comes: fill them with silence, then rest
            if (idle < 8)
                rg_audio_submit(silence, RG_COUNT(silence));
            else
                rg_task_delay(10);
            idle++;
            continue;
        }
        idle = 0;
        rg_audio_set_sample_rate(block->sample_rate); // does nothing when it is the same
        STORE(p->position_ms, block->position_ms);
        rg_audio_submit((const rg_audio_frame_t *)block->pcm, block->count);
        STORE(p->tail, p->tail + 1);
    }
    STORE(p->finished, true);
}

// Next track from this list position in the given direction, or -1
static int find_track(const tab_t *tab, int index, int direction)
{
    for (; index >= 0 && index < tab->listbox.length; index += direction)
    {
        const entry_t *entry = tab->listbox.items[index].arg;
        if (entry && !entry->is_folder)
            return index;
    }
    return -1;
}

static void play(tab_t *tab, int index)
{
    player_t player = {0};
    void *scratch = rg_alloc(mp3file_scratch_size(), MEM_FAST | MEM_NOPANIC);
    player.blocks = rg_alloc(BLOCKS * sizeof(block_t), MEM_SLOW | MEM_NOPANIC);
    if (!scratch || !player.blocks || !rg_task_create("music", &speaker_task, &player, 4 * 1024, RG_TASK_PRIORITY_3, 1))
    {
        free(scratch);
        free(player.blocks);
        rg_gui_alert(_("Music"), _("Not enough memory"));
        return;
    }

    const int64_t repeat_first = 400000;
    const int old_sample_rate = rg_audio_get_sample_rate();
    int tracks = 0, track = 0, direction = 1, base_ms = 0, seek_to = -1;
    int64_t samples = 0, key_time = 0, next_repeat = 0;
    uint32_t held = rg_input_read_gamepad(), swallow = held; // the A that started it
    bool dark = false, redraw = true, at_end = false, was_held = false, any_played = false;
    int drawn_second = -1;
    mp3file_t *mp3 = NULL;

    for (int i = 0; i < tab->listbox.length; i++)
        tracks += find_track(tab, i, 1) == i;

    while (true)
    {
        if (!mp3) // open the track at index, or the nearest one that can be played
        {
            char path[RG_PATH_MAX + 1];
            const entry_t *entry = tab->listbox.items[index].arg;
            snprintf(path, sizeof(path), "%s/%s", current_path, names + entry->name);
            mp3 = mp3file_open(path, scratch);
            if (!mp3)
            {
                RG_LOGW("Can't play '%s'", path);
                if (!any_played)
                    break;
                int next = find_track(tab, index + direction, direction);
                if (next < 0 && direction < 0) // nothing playable before it: turn round
                {
                    direction = 1;
                    next = find_track(tab, index + 1, 1);
                }
                if (next < 0)
                    break;
                index = next;
                continue;
            }
            any_played = true;
            tab->listbox.cursor = index;
            track = 0;
            for (int i = 0; i <= index; i++)
                track += find_track(tab, i, 1) == i;
            base_ms = 0, samples = 0, seek_to = -1, at_end = false, redraw = true;
        }
        const mp3file_info_t *info = mp3file_info(mp3);

        // Keys
        const int64_t now = rg_system_timer();
        const uint32_t keys = rg_input_read_gamepad();
        const uint32_t pressed = keys & ~held, released = held & ~keys;
        held = keys;
        swallow &= keys | released;
        int change = 0;
        bool stop = false;
        if (pressed)
        {
            key_time = now;
            next_repeat = now + repeat_first;
            was_held = false;
        }
        if (pressed && dark) // the key only brings the screen back
        {
            rg_display_set_dark(false);
            dark = false;
            redraw = true;
            swallow |= pressed;
        }
        const uint32_t active = keys & ~swallow, up = released & ~swallow;
        bool repeat = (pressed & active) != 0;
        if (active && now >= next_repeat)
        {
            repeat = was_held = true;
            next_repeat = now + ((active & (RG_KEY_UP | RG_KEY_DOWN)) ? 50000 : 250000);
        }
        if (repeat && (active & (RG_KEY_UP | RG_KEY_DOWN)))
        {
            rg_audio_set_volume(rg_audio_get_volume() + ((active & RG_KEY_UP) ? 1 : -1));
            redraw = true;
        }
        if (was_held && repeat && (active & (RG_KEY_LEFT | RG_KEY_RIGHT)) && info->duration > 0)
        {
            // 5 seconds a step at first, 15 after three seconds of holding. The sound follows on release.
            const int step = now - key_time > 3000000 ? 15 : 5;
            if (seek_to < 0)
                seek_to = LOAD(player.position_ms) / 1000;
            seek_to += (active & RG_KEY_RIGHT) ? step : -step;
            seek_to = RG_MIN(RG_MAX(seek_to, 0), RG_MAX(info->duration - 1, 0));
            redraw = true;
        }
        if (up & (RG_KEY_LEFT | RG_KEY_RIGHT))
        {
            if (seek_to >= 0)
            {
                STORE(player.generation, player.generation + 1);
                base_ms = mp3file_seek(mp3, seek_to) * 1000;
                STORE(player.position_ms, base_ms);
                samples = 0, seek_to = -1, at_end = false, redraw = true;
            }
            else if (!was_held)
                change = (up & RG_KEY_RIGHT) ? 1 : -1;
        }
        if (pressed & active & RG_KEY_A)
        {
            STORE(player.paused, !player.paused);
            redraw = true;
        }
        if (pressed & active & RG_KEY_SELECT)
        {
            rg_display_set_dark(true);
            dark = true;
        }
        if (pressed & active & RG_KEY_B)
            stop = true;
        swallow &= keys;

        // Sound
        if (gui.http_lock) // the file server is writing to the card; what is decoded already plays on
        {
            rg_task_delay(10);
        }
        else if (!at_end && player.head - LOAD(player.tail) < BLOCKS)
        {
            block_t *block = &player.blocks[player.head % BLOCKS];
            block->count = mp3file_read(mp3, block->pcm);
            if (block->count > 0)
            {
                block->generation = player.generation;
                block->sample_rate = info->sample_rate;
                block->position_ms = base_ms + (int)(samples * 1000 / info->sample_rate);
                samples += block->count;
                STORE(player.head, player.head + 1);
            }
            else
                at_end = true;
        }
        else if (at_end && player.head == LOAD(player.tail))
            change = 2; // played to the end
        else
            rg_task_delay(10); // one tick: less would not let anything else run

        if (stop)
            break;
        if (change)
        {
            int next = find_track(tab, index + (change < 0 ? -1 : 1), change < 0 ? -1 : 1);
            if (change < 0 && (next < 0 || LOAD(player.position_ms) > 3000)) // back to the start first
                next = index;
            if (next < 0 && change == 1)
                next = index; // already the last one: stay
            else
            {
                if (next < 0)
                    break; // the end of the list
                STORE(player.generation, player.generation + 1);
                STORE(player.position_ms, 0);
                STORE(player.paused, false);
                mp3file_close(mp3);
                mp3 = NULL;
                direction = change < 0 ? -1 : 1;
                index = next;
                continue;
            }
        }

        // Screen
        const int second = seek_to >= 0 ? seek_to : LOAD(player.position_ms) / 1000;
        if (!dark && (redraw || second != drawn_second))
        {
            char details[32];
            const char *name = names + ((entry_t *)tab->listbox.items[index].arg)->name;
            char title[96];
            snprintf(title, sizeof(title), "%s", info->title[0] ? info->title : name);
            if (!info->title[0] && strrchr(title, '.'))
                *strrchr(title, '.') = 0;
            snprintf(details, sizeof(details), "%d kbps  %d.%d kHz", info->bitrate, info->sample_rate / 1000, info->sample_rate / 100 % 10);
            gui_draw_player(&(gui_player_t){
                .tab = tab,
                .title = title,
                .artist = info->artist,
                .details = details,
                .track = track,
                .tracks = tracks,
                .position = second,
                .duration = info->duration,
                .volume = rg_audio_get_volume(),
                .paused = player.paused,
            });
            drawn_second = second;
            redraw = false;
        }

        if (!player.paused)
            rg_input_reset_last_activity(); // no auto sleep while music plays
        rg_system_tick(0);
    }

    STORE(player.quit, true);
    while (!LOAD(player.finished))
        rg_task_delay(10); // one tick: less would not let anything else run
    if (dark)
        rg_display_set_dark(false);
    mp3file_close(mp3);
    rg_audio_set_mute(true); // empties the sound chip's buffers
    rg_audio_set_sample_rate(old_sample_rate);
    rg_audio_set_mute(false);
    free(player.blocks);
    free(scratch);
    rg_settings_commit(); // the volume
    if (!any_played)
        rg_gui_alert(_("Music"), _("This file can't be played"));
    rg_input_wait_for_key(RG_KEY_ANY, false, 2000);
    gui.joystick = 0;
    gui.idle_counter = 0;
}

static int scan_folder_cb(const rg_scandir_t *item, void *arg)
{
    if (!item->is_dir && !rg_extension_match(item->basename, "mp3"))
        return RG_SCANDIR_CONTINUE;
    if (item->basename[0] == '.') // hidden, or the "._" files that a Mac leaves behind
        return RG_SCANDIR_CONTINUE;

    const size_t len = strlen(item->basename) + 1;
    if (entries_count + 1 > entries_capacity)
    {
        const size_t capacity = entries_capacity * 2 + 256; // over 1 KB, so that it goes to PSRAM
        entry_t *grown = realloc(entries, capacity * sizeof(entry_t));
        if (!grown)
            return RG_SCANDIR_STOP;
        entries = grown;
        entries_capacity = capacity;
    }
    if (names_size + len > names_capacity)
    {
        const size_t capacity = names_capacity * 2 + 4096;
        char *grown = realloc(names, capacity);
        if (!grown)
            return RG_SCANDIR_STOP;
        names = grown;
        names_capacity = capacity;
    }
    memcpy(names + names_size, item->basename, len);
    entries[entries_count++] = (entry_t){.name = names_size, .is_folder = item->is_dir};
    names_size += len;
    return RG_SCANDIR_CONTINUE;
}

static void scan_folder(tab_t *tab, const char *path, const char *selection)
{
    const bool is_root = strcmp(path, RG_BASE_PATH_MUSIC) == 0;
    current_path = rg_unique_string(path);
    entries_count = names_size = 0;

    memset(&tab->status, 0, sizeof(tab->status));
    tab->navpath = is_root ? NULL : rg_relpath(current_path); // B leaves the folder while this is set

    rg_storage_scandir(current_path, scan_folder_cb, NULL, 0);

    gui_resize_list(tab, entries_count);
    tab->listbox.cursor = 0;
    for (size_t i = 0; i < entries_count; i++)
    {
        listbox_item_t *item = &tab->listbox.items[i];
        const char *name = names + entries[i].name;
        if (entries[i].is_folder)
            snprintf(item->text, sizeof(item->text), "[%.80s]", name);
        else
            snprintf(item->text, sizeof(item->text), "%.*s", (int)strlen(name) - 4, name);
        item->group = entries[i].is_folder ? 1 : 2;
        item->arg = &entries[i];
    }
    gui_sort_list(tab);

    if (entries_count == 0)
    {
        gui_resize_list(tab, 4);
        for (int i = 0; i < 4; i++)
            tab->listbox.items[i].arg = NULL;
        snprintf(tab->listbox.items[0].text, sizeof(tab->listbox.items[0].text), "%s", _("No music here yet"));
        sprintf(tab->listbox.items[1].text, " ");
        snprintf(tab->listbox.items[2].text, sizeof(tab->listbox.items[2].text), _("Place MP3 files in: %s"), rg_relpath(current_path));
        snprintf(tab->listbox.items[3].text, sizeof(tab->listbox.items[3].text), "%s", _("You can hide this tab in the menu"));
    }
    for (int i = 0; selection && i < tab->listbox.length; i++)
    {
        const entry_t *entry = tab->listbox.items[i].arg;
        if (entry && strcmp(names + entry->name, selection) == 0)
            tab->listbox.cursor = i;
    }
    gui_scroll_list(tab, SCROLL_SET, tab->listbox.cursor);
}

static void event_handler(gui_event_t event, tab_t *tab)
{
    listbox_item_t *item = gui_get_selected_item(tab);
    entry_t *entry = item ? item->arg : NULL;

    if (event == TAB_INIT)
    {
        scan_folder(tab, current_path, NULL);
    }
    else if (event == TAB_ENTER || event == TAB_LEAVE || event == TAB_SCROLL)
    {
        gui_set_status(tab, NULL, "");
        gui_set_preview(tab, NULL);
    }
    else if (event == TAB_ACTION && entry)
    {
        if (entry->is_folder)
        {
            char path[RG_PATH_MAX + 1];
            if (snprintf(path, sizeof(path), "%s/%s", current_path, names + entry->name) < (int)sizeof(path))
                scan_folder(tab, path, NULL);
        }
        else
        {
            play(tab, tab->listbox.cursor);
            gui_scroll_list(tab, SCROLL_SET, tab->listbox.cursor);
        }
    }
    else if (event == TAB_BACK && tab->navpath)
    {
        char *selection = strdup(rg_basename(current_path));
        scan_folder(tab, rg_dirname(current_path), selection);
        free(selection);
    }
}

void music_init(void)
{
    current_path = rg_unique_string(RG_BASE_PATH_MUSIC);
    gui_add_tab("music", "Music", NULL, event_handler);
}
