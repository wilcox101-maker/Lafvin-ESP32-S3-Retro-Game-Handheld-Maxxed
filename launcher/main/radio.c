// The Radio tab: plays MP3 internet radio. The station lists are .m3u and .pls files in /radio.
//
// One task fetches the stream into a buffer of about 4 seconds, and connects again when the line drops. The launcher's
// main task decodes from there for the speaker task, as the music player does.
#include <rg_system.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "gui.h"
#include "media.h"
#include "mp3file.h"
#include "radio.h"
#include "speaker.h"
#include "station.h"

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

static void play(tab_t *tab, int index)
{
    if (rg_network_get_info().state != RG_NETWORK_CONNECTED)
    {
        rg_gui_alert(_("Radio"), _("Wi-Fi is not connected.\nSee Wi-Fi options in the menu."));
        return;
    }

    char path[RG_PATH_MAX + 1], file_title[96];
    char *text = NULL;
    station_t stations[STATION_MAX];
    size_t length = 0;
    media_path(tab, index, path, sizeof(path));
    media_title(tab, index, file_title, sizeof(file_title));
    const int count = rg_storage_read_file(path, (void **)&text, &length, 0) && (text = realloc(text, length + 1))
                      ? (text[length] = 0, station_parse_list(text, stations, STATION_MAX)) : 0;
    if (count == 0)
    {
        free(text);
        rg_gui_alert(_("Radio"), _("No station in this file"));
        return;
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
    int station = 0, sample_rate = 0, drawn_titles = -1, drawn_second = -1, input_size = 0;
    int64_t samples = 0;
    bool dark = false, redraw = true, paused = false, filling = true;
    const char *status = NULL, *drawn_status = NULL;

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
            rg_audio_set_volume(rg_audio_get_volume() + ((keys.repeat & RG_KEY_UP) ? 1 : -1));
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
        if (change && count > 1)
        {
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
                filling = true;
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
                .volume = rg_audio_get_volume(),
                .paused = paused,
                .status = status,
                .is_radio = true,
            });
            drawn_second = second, drawn_titles = titles, drawn_status = status;
            redraw = false;
        }

        if (!paused)
            rg_input_reset_last_activity(); // no auto sleep while it plays
        rg_system_tick(0);
    }

    close_stream(s);
    if (speaker_good)
        speaker_close();
    if (dark)
        rg_display_set_dark(false);
    free(input);
    free(mp3);
    free(scratch);
    free(text);
    rg_settings_commit(); // the volume
    if (reason)
        rg_gui_alert(_("Radio"), _(reason));
    rg_input_wait_for_key(RG_KEY_ANY, false, 2000);
    gui.joystick = 0;
    gui.idle_counter = 0;
}

void radio_init(void)
{
    media_add_tab("radio", "Radio", RG_BASE_PATH_RADIO, "M3U or PLS", "m3u pls", play);
}
