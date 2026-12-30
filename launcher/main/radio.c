// The Radio tab: plays MP3 internet radio. The station lists are .m3u and .pls files in /radio.
//
// One task fetches the stream into a buffer of about 4 seconds, and connects again when the line drops. The launcher's
// main task decodes from there for the speaker task, as the music player does.
#include <rg_system.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "gui.h"
#include "media.h"
#include "mp3file.h"
#include "radio.h"
#include "speaker.h"
#include "station.h"
#include "store.h"

#if defined(RG_STATIONS_LIST_URL) && defined(RG_EXTRAS_LIST_URL) && defined(RG_ENABLE_NETWORKING) // store_download needs the last two
#define HAVE_FINDER 1
#endif

#define BUFFER_SIZE (64 * 1024) // a power of two; 4 s at 128 kbit/s, 1.6 s at 320
#define START_SIZE  (24 * 1024) // play from here on
#define RETRIES     3

typedef struct // shared by the player and the fetching task; the last one to leave frees it
{
    int users;
    bool quit;
    char *url;
    uint8_t *data;
    unsigned head, tail; // head is written by the fetching task only, tail by the player only
    const char *failed;  // why it gave up
    int reconnects;
    bool connected;
    int titles;          // counts up when title changes
    char title[128];
    char name[64];
} stream_t;

static int streams_open; // a closed one may still wait for the network for a few seconds

#define LOAD(var)       __atomic_load_n(&(var), __ATOMIC_ACQUIRE)
#define STORE(var, val) __atomic_store_n(&(var), (val), __ATOMIC_RELEASE)

static void leave_stream(stream_t *s)
{
    if (__atomic_sub_fetch(&s->users, 1, __ATOMIC_ACQ_REL) > 0)
        return;
    free(s->url);
    free(s->data);
    free(s);
    __atomic_sub_fetch(&streams_open, 1, __ATOMIC_ACQ_REL);
}

static void wait_or_quit(stream_t *s, int ms)
{
    for (; ms > 0 && !LOAD(s->quit); ms -= 50)
        rg_task_delay(50);
}

// Why a connection ended or never came about, for the log. No address in it: some hold a key.
static void log_reconnect(stream_t *s, const rg_http_req_t *req, int tries, int64_t since, unsigned received)
{
    if (LOAD(s->quit))
        return;
    __atomic_add_fetch(&s->reconnects, 1, __ATOMIC_ACQ_REL);
    const char *next = tries >= RETRIES ? "giving up" : "trying again";
    const int seconds = (rg_system_timer() - since) / 1000000;
    if (!req)
        RG_LOGW("no answer after %d s, %s", seconds, next);
    else if (received == 0)
        RG_LOGW("refused: status %d, type '%.32s', %s", req->status_code, req->content_type, next);
    else
        RG_LOGW("line dropped after %d s and %u KB, %s", seconds, received / 1024, next);
}

static void fetch_task(void *arg)
{
    stream_t *s = arg;
    uint8_t *chunk = malloc(1024);
    icy_t *icy = calloc(1, sizeof(icy_t));
    rg_http_cfg_t config = RG_HTTP_DEFAULT_CONFIG();
    config.timeout_ms = 5000;
    config.icy_metadata = true;

    for (int tries = 0; chunk && icy && !LOAD(s->quit); tries++)
    {
        const char *reason = "The station does not answer";
        if (tries > 0)
            wait_or_quit(s, 1000 * tries);
        const int64_t since = rg_system_timer();
        unsigned received = 0;
        rg_http_req_t *req = LOAD(s->quit) ? NULL : rg_network_http_open(s->url, &config);
        if (req && req->status_code != 200)
            reason = "The station refuses.\nIts address may be old.";
        else if (req && req->content_type[0] && !strstr(req->content_type, "audio/mp") && !strstr(req->content_type, "octet-stream"))
            reason = "This is not an MP3 station", tries = RETRIES; // audio/mpeg, audio/mp3; AAC is audio/aac or aacp
        else if (req)
        {
            icy_reset(icy, req->icy_interval);
            memcpy(s->name, req->icy_name, sizeof(s->name));
            STORE(s->connected, true);
            int length;
            while (!LOAD(s->quit) && (length = rg_network_http_read(req, chunk, 1024)) > 0)
            {
                received += length;
                length = icy_filter(icy, chunk, length);
                if (icy->new_title)
                {
                    icy->new_title = false;
                    STORE(s->titles, s->titles + 1); // odd while it changes
                    memcpy(s->title, icy->title, sizeof(s->title));
                    STORE(s->titles, s->titles + 1);
                }
                while (BUFFER_SIZE - (s->head - LOAD(s->tail)) < (unsigned)length && !LOAD(s->quit))
                    rg_task_delay(20);
                for (int done = 0; done < length && !LOAD(s->quit);)
                {
                    const unsigned at = s->head % BUFFER_SIZE;
                    const int part = RG_MIN(length - done, (int)(BUFFER_SIZE - at));
                    memcpy(s->data + at, chunk + done, part);
                    STORE(s->head, s->head + part);
                    done += part;
                }
                tries = 0;
            }
            STORE(s->connected, false);
        }
        log_reconnect(s, req, tries, since, received);
        rg_network_http_close(req);
        if (tries >= RETRIES)
        {
            STORE(s->failed, reason);
            break;
        }
    }
    if (!chunk || !icy)
        STORE(s->failed, "Not enough memory");
    free(chunk);
    free(icy);
    leave_stream(s);
}

static stream_t *open_stream(const char *url)
{
    while (LOAD(streams_open) > 1) // one that is still closing is fine, more would use up the memory for tasks
        rg_task_delay(50);
    stream_t *s = calloc(1, sizeof(stream_t));
    if (!s)
        return NULL;
    __atomic_add_fetch(&streams_open, 1, __ATOMIC_ACQ_REL);
    s->users = 1;
    s->url = strdup(url);
    s->data = rg_alloc(BUFFER_SIZE, MEM_SLOW | MEM_NOPANIC);
    if (s->url && s->data)
    {
        s->users = 2;
        if (rg_task_create("radio", &fetch_task, s, 8 * 1024, RG_TASK_PRIORITY_2, 0))
            return s;
        s->users = 1;
    }
    leave_stream(s);
    return NULL;
}

static void close_stream(stream_t *s)
{
    if (!s)
        return;
    STORE(s->quit, true);
    leave_stream(s);
}

typedef struct // for the log, from one station's start to its end
{
    int64_t started, first_sound, next_line;
    int collected;   // times it had to collect sound again
    unsigned lowest; // fill of the buffer while it plays, since the last line
} log_t;

static void log_start(log_t *log, int station, int count, const station_t *s)
{
    *log = (log_t){.started = rg_system_timer()};
    RG_LOGI("station %d of %d: %.64s (%s)", station + 1, count, s->name ? s->name : "no name",
            strncasecmp(s->url, "https:", 6) == 0 ? "https" : "http");
}

// A line every 30 seconds: how full the buffer is, and how close it came to running dry
static void log_buffer(log_t *log, unsigned ready)
{
    const int64_t now = rg_system_timer();
    if (ready < log->lowest)
        log->lowest = ready;
    if (now < log->next_line)
        return;
    if (log->next_line)
        RG_LOGI("buffer %u of %d KB, lowest %u KB", ready / 1024, BUFFER_SIZE / 1024, log->lowest / 1024);
    log->next_line = now + 30000000;
    log->lowest = ready;
}

static void log_end(const log_t *log, int station, stream_t *s, int64_t samples, int sample_rate, const char *why)
{
    RG_LOGI("station %d ends (%s): %d s, sound for %d s, collected again %d times, lost the line %d times", station + 1, why,
            (int)((rg_system_timer() - log->started) / 1000000), sample_rate ? (int)(samples / sample_rate) : 0, log->collected,
            LOAD(s->reconnects));
}

// Writes the stations to one file in the radio folder. Returns the file's name, for free(), or NULL when nothing was saved.
static char *save_stations(const station_t *stations, int count, const char *title)
{
    char name[72], path[RG_PATH_MAX + 1], message[128];
    station_file_name(title, name, sizeof(name) - 4);
    strcat(name, ".m3u");
    snprintf(path, sizeof(path), RG_BASE_PATH_RADIO "/%s", name);
    snprintf(message, sizeof(message), "%s\n%s", name, _("is there already. Replace it?"));
    if (rg_storage_exists(path) && !rg_gui_confirm(_("Radio"), message, false))
        return NULL;

    rg_storage_mkdir(RG_BASE_PATH_RADIO);
    FILE *fp = fopen(path, "wb");
    bool good = fp && fputs("#EXTM3U\n", fp) >= 0;
    for (int i = 0; good && i < count; i++)
        good = fprintf(fp, "#EXTINF:-1,%s\n%s\n", stations[i].name, stations[i].url) > 0;
    if (fp && fclose(fp) != 0)
        good = false;
    if (!good)
    {
        remove(path);
        rg_gui_alert(_("Radio"), _("The card can't be written.\nIs it full?"));
        return NULL;
    }
    return strdup(name);
}

// Plays one station after the other, as the user picks them. Returns the last one. saved: NULL when the stations come from a
// file. Else START saves the one that plays, and *saved becomes the name of its file, for free().
static int play_stations(tab_t *tab, const station_t *stations, int count, int station, const char *file_title, char **saved)
{
    if (rg_network_get_info().state != RG_NETWORK_CONNECTED)
    {
        rg_gui_alert(_("Radio"), _("Wi-Fi is not connected.\nSee Wi-Fi options in the menu."));
        return station;
    }

    const char *reason = NULL;
    // All in PSRAM: a safe connection takes 33 KB of fast memory (seen on a kit), and nothing else here is in a hurry
    void *scratch = rg_alloc(mp3file_scratch_size(), MEM_SLOW | MEM_NOPANIC);
    void *mp3 = rg_alloc(mp3stream_size(), MEM_SLOW | MEM_NOPANIC);
    uint8_t *input = rg_alloc(4096, MEM_SLOW | MEM_NOPANIC);
    const bool speaker_good = scratch && mp3 && input && speaker_open();
    if (!speaker_good)
        reason = "Not enough memory";

    stream_t *s = NULL;
    media_keys_t keys = {.held = rg_input_read_gamepad()};
    keys.swallow = keys.held; // the A that started it
    int sample_rate = 0, drawn_titles = -1, drawn_second = -1, input_size = 0;
    int64_t samples = 0, saved_at = 0;
    bool dark = false, redraw = true, paused = false, filling = true;
    const char *status = NULL, *drawn_status = NULL;
    log_t log = {0};

    while (speaker_good)
    {
        if (!s)
        {
            s = open_stream(stations[station].url);
            if (!s)
            {
                reason = "Not enough memory";
                break;
            }
            log_start(&log, station, count, &stations[station]);
            mp3stream_init(mp3, scratch);
            samples = 0, sample_rate = 0, input_size = 0, filling = true, redraw = true;
        }

        // Keys
        media_read_keys(&keys);
        int change = 0;
        if (keys.pressed && dark) // the key only brings the screen back
        {
            rg_display_set_dark(false);
            dark = false;
            redraw = true;
            keys.swallow |= keys.held;
            keys.pressed = keys.repeat = 0;
        }
        if (keys.repeat & (RG_KEY_UP | RG_KEY_DOWN))
        {
            speaker_change_volume((keys.repeat & RG_KEY_UP) ? 1 : -1);
            redraw = true;
        }
        if (keys.pressed & (RG_KEY_LEFT | RG_KEY_RIGHT))
            change = (keys.pressed & RG_KEY_RIGHT) ? 1 : -1;
        if (keys.pressed & RG_KEY_A)
        {
            paused = !paused;
            speaker_pause(paused);
            redraw = true;
        }
        if (keys.pressed & RG_KEY_SELECT)
        {
            rg_display_set_dark(true);
            dark = true;
        }
        if (keys.pressed & RG_KEY_B)
            break;
        if ((keys.pressed & RG_KEY_START) && saved)
        {
            speaker_pause(true); // it may have to ask
            char *name = save_stations(&stations[station], 1, stations[station].name);
            speaker_pause(paused);
            if (name)
            {
                free(*saved);
                *saved = name;
                saved_at = rg_system_timer();
            }
            keys.held = keys.swallow = rg_input_read_gamepad();
            redraw = true;
        }
        if (change && count > 1)
        {
            log_end(&log, station, s, samples, sample_rate, "another station");
            station = (station + change + count) % count;
            close_stream(s);
            s = NULL;
            speaker_flush(0);
            speaker_pause(paused = false);
            continue;
        }

        // Sound
        const unsigned ready = LOAD(s->head) - s->tail;
        const char *failed = LOAD(s->failed);
        if (filling && (ready >= START_SIZE || failed))
            filling = false;
        if (!filling && !failed && !paused)
            log_buffer(&log, ready);
        const int part = RG_MIN((int)ready, 4096 - input_size);
        if (!filling && part > 0)
        {
            const unsigned at = s->tail % BUFFER_SIZE, first = RG_MIN((unsigned)part, BUFFER_SIZE - at);
            memcpy(input + input_size, s->data + at, first);
            memcpy(input + input_size + first, s->data, part - first);
            STORE(s->tail, s->tail + part);
            input_size += part;
        }
        int16_t *pcm = filling ? NULL : speaker_buffer();
        if (pcm && (input_size == 4096 || failed))
        {
            int rate = 0, used = 0;
            const int frames = mp3stream_decode(mp3, input, input_size, pcm, &rate, &used);
            if (frames > 0)
            {
                if (!log.first_sound)
                {
                    log.first_sound = rg_system_timer();
                    const int ms = (log.first_sound - log.started) / 1000;
                    RG_LOGI("first sound after %d.%d s, %d Hz", ms / 1000, ms / 100 % 10, rate);
                }
                sample_rate = rate;
                speaker_submit(frames, rate, (int)(samples * 1000 / rate));
                samples += frames;
            }
            if (used <= 0) // no sound in all of it
                used = input_size;
            input_size -= used;
            memmove(input, input + used, input_size);
        }
        else
        {
            if (!filling && !failed && speaker_is_empty()) // the network is too slow: collect some again
            {
                filling = true;
                log.collected++;
                RG_LOGW("ran dry after %d s of sound, %s", sample_rate ? (int)(samples / sample_rate) : 0,
                        LOAD(s->connected) ? "still connected" : "not connected");
            }
            rg_task_delay(10);
        }
        if (failed && ready == 0 && input_size == 0 && speaker_is_empty())
        {
            reason = failed;
            break;
        }

        // Screen
        const int titles = LOAD(s->titles), second = speaker_position() / 1000;
        status = !filling ? NULL : LOAD(s->connected) ? _("Buffering") : _("Connecting");
        const bool just_saved = saved_at && rg_system_timer() - saved_at < 2000000;
        if (just_saved)
            status = _("Saved");
        if (!dark && (redraw || second != drawn_second || titles != drawn_titles || status != drawn_status))
        {
            char title[128], details[32] = "";
            const char *name = stations[station].name;
            memcpy(title, s->title, sizeof(title));
            if (LOAD(s->titles) != titles || (titles & 1))
                continue; // it changed just now: the next round has it
            if (!name)
                name = LOAD(s->connected) && s->name[0] ? s->name : file_title;
            if (sample_rate)
                snprintf(details, sizeof(details), "MP3  %d.%d kHz", sample_rate / 1000, sample_rate / 100 % 10);
            gui_draw_player(&(gui_player_t){
                .tab = tab,
                .title = title[0] ? title : name,
                .artist = title[0] ? name : "",
                .details = details,
                .track = station + 1,
                .tracks = count,
                .position = second,
                .volume = speaker_volume_text(),
                .paused = paused && !just_saved,
                .status = status,
                .is_radio = true,
                .can_save = saved != NULL,
            });
            drawn_second = second, drawn_titles = titles, drawn_status = status;
            redraw = false;
        }

        if (!paused)
            rg_input_reset_last_activity(); // no auto sleep while it plays
        rg_system_tick(0);
    }

    if (s)
        log_end(&log, station, s, samples, sample_rate, reason ? "it failed" : "B");
    close_stream(s);
    if (speaker_good)
        speaker_close();
    if (dark)
        rg_display_set_dark(false);
    free(input);
    free(mp3);
    free(scratch);
    rg_settings_commit(); // the volume
    if (reason)
        rg_gui_alert(_("Radio"), _(reason));
    rg_input_wait_for_key(RG_KEY_ANY, false, 2000);
    gui.joystick = 0;
    gui.idle_counter = 0;
    return station;
}

static void play(tab_t *tab, int index)
{
    char path[RG_PATH_MAX + 1], title[96];
    char *text = NULL;
    station_t stations[STATION_MAX];
    size_t length = 0;
    media_path(tab, index, path, sizeof(path));
    media_title(tab, index, title, sizeof(title));
    const int count = rg_storage_read_file(path, (void **)&text, &length, 0) && (text = realloc(text, length + 1))
                      ? (text[length] = 0, station_parse_list(text, stations, STATION_MAX)) : 0;
    if (count > 0)
        play_stations(tab, stations, count, 0, title, NULL);
    else
        rg_gui_alert(_("Radio"), _("No station in this file"));
    free(text);
}

#ifdef HAVE_FINDER
#define LIST_PATH   RG_BASE_PATH "/stations.m3u"
#define LIST_TEMP   RG_BASE_PATH "/stations.tmp"
#define LIST_SIZE   (32 * 1024)
#define LIST_LENGTH 250
#define GENRES      30

static char *read_list(listed_station_t *stations, int *count, const char *path)
{
    char *text = NULL;
    size_t length = 0;
    *count = 0;
    if (rg_storage_stat(path).size > LIST_SIZE || !rg_storage_read_file(path, (void **)&text, &length, 0))
        return NULL;
    char *list = rg_alloc(length + 1, MEM_SLOW | MEM_NOPANIC); // it stays while a station plays, which needs the fast memory
    if (list)
    {
        memcpy(list, text, length);
        list[length] = 0;
        *count = station_parse_catalogue(list, stations, LIST_LENGTH);
    }
    free(text);
    if (*count > 0)
        return list;
    free(list);
    return NULL;
}

// The newest list, or the one from last time when that can't be had
static char *get_list(listed_station_t *stations, int *count)
{
    static const char *const addresses[] = {RG_STATIONS_LIST_URL, RG_STATIONS_LIST_URL_2};
    const char *error = NULL;
    char *text = NULL;
    for (size_t i = 0; i < RG_COUNT(addresses) && !text; i++)
    {
        error = store_download(addresses[i], LIST_TEMP, LIST_SIZE, _("Reading the stations"), "There is no list of stations yet.");
        if (!error && (text = read_list(stations, count, LIST_TEMP)))
        {
            remove(LIST_PATH);
            rename(LIST_TEMP, LIST_PATH);
        }
        else if (!error)
            error = "The list can't be read.";
    }
    remove(LIST_TEMP);
    if (!text && !(text = read_list(stations, count, LIST_PATH)))
        rg_gui_alert(_("Radio"), _(error));
    return text;
}

static char *find_stations(bool *play_it)
{
    listed_station_t *stations = rg_alloc(LIST_LENGTH * sizeof(listed_station_t), MEM_SLOW | MEM_NOPANIC);
    rg_gui_option_t *options = rg_alloc((STATION_MAX + 2) * sizeof(rg_gui_option_t), MEM_SLOW | MEM_NOPANIC);
    station_t *shown = rg_alloc(STATION_MAX * sizeof(station_t), MEM_SLOW | MEM_NOPANIC); // the ones of the chosen genre
    int count = 0, genre = 0;
    char *text = stations && options && shown ? get_list(stations, &count) : NULL, *made = NULL;

    while (text && !*play_it)
    {
        const char *genres[GENRES];
        int genres_count = 0;
        for (int i = 0; i < count; i++)
        {
            int known = 0;
            while (known < genres_count && strcmp(genres[known], stations[i].genre) != 0)
                known++;
            if (known == genres_count && known < GENRES)
                genres[genres_count++] = stations[i].genre;
        }
        for (int i = 0; i < genres_count; i++)
            options[i] = (rg_gui_option_t){i, genres[i], NULL, RG_DIALOG_FLAG_NORMAL, NULL};
        options[genres_count] = (rg_gui_option_t)RG_DIALOG_END;
        gui_redraw();
        genre = rg_gui_dialog(_("Find stations"), options, genre);
        if (genre == RG_DIALOG_CANCELLED)
            break;

        int rows = 0, choice = 0;
        for (int i = 0; i < count && rows < STATION_MAX; i++)
            if (strcmp(stations[i].genre, genres[genre]) == 0)
                shown[rows++] = (station_t){(char *)stations[i].name, (char *)stations[i].url};
        while (!*play_it)
        {
            options[0] = (rg_gui_option_t){-1, _("All of these, in one file"), NULL, RG_DIALOG_FLAG_NORMAL, NULL};
            for (int i = 0; i < rows; i++)
                options[i + 1] = (rg_gui_option_t){i, shown[i].name, NULL, RG_DIALOG_FLAG_NORMAL, NULL};
            options[rows + 1] = (rg_gui_option_t)RG_DIALOG_END;
            gui_redraw();
            choice = rg_gui_dialog(genres[genre], options, choice + 1);
            if (choice == RG_DIALOG_CANCELLED)
                break;
            if (choice >= 0)
            {
                const rg_gui_option_t actions[] = {
                    {0, _("Listen"), NULL, RG_DIALOG_FLAG_NORMAL, NULL},
                    {1, _("Save to Radio"), NULL, RG_DIALOG_FLAG_NORMAL, NULL},
                    RG_DIALOG_END,
                };
                gui_redraw();
                const intptr_t action = rg_gui_dialog(shown[choice].name, actions, 0);
                if (action == 0)
                    choice = play_stations(gui_get_current_tab(), shown, rows, choice, genres[genre], &made);
                if (action != 1)
                    continue;
            }
            char *saved = choice < 0 ? save_stations(shown, rows, genres[genre])
                                     : save_stations(&shown[choice], 1, shown[choice].name);
            if (!saved)
                continue;
            free(made);
            made = saved;
            gui_redraw();
            if (choice < 0)
                *play_it = rg_gui_confirm(_("Saved in the radio folder"), _("Play it now?"), true);
            else
                rg_gui_alert(shown[choice].name, _("Saved in the Radio tab"));
        }
    }
    free(text);
    free(options);
    free(shown);
    free(stations);
    return made;
}
#endif

void radio_init(void)
{
    media_add_tab("radio", "Radio", RG_BASE_PATH_RADIO, "M3U or PLS", "m3u pls", play);
#ifdef HAVE_FINDER
    media_add_action("radio", _("Find stations"), find_stations);
#endif
}
