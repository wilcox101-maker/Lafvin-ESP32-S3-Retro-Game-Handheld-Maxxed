// The Video tab: plays the AVI files in /video (Motion JPEG pictures, MP3 or PCM sound).
//
// Every Motion JPEG picture stands on its own, so two tasks, one on each processor core, decode two pictures at the same
// time. The launcher's main task reads the file, decodes the sound, shows each picture when the sound has got there, and
// leaves out pictures that would come too late.
#include <rg_system.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "avi.h"
#include "gui.h"
#include "jpegframe.h"
#include "media.h"
#include "mp3file.h"
#include "speaker.h"
#include "video.h"

#define SLOTS      5           // pictures held at once: one on screen, two in the decoders, two ready
#define JPEG_MAX   (64 * 1024) // the PC tool's pictures are 5 to 25 KB
#define SOUND_SIZE (64 * 1024)
#define WORKERS    2

enum { SLOT_FREE, SLOT_LOADED, SLOT_DECODING, SLOT_READY, SLOT_SHOWN };

typedef struct
{
    int state; // the main task moves it on from FREE, READY and SHOWN, the decoders from LOADED and DECODING
    int frame;
    size_t size;
    uint8_t *jpeg;
    rg_surface_t *surface;
    bool has_bar; // the time and volume were drawn over it
} slot_t;

static struct // stays in internal RAM, where the processor's compare-and-set works
{
    slot_t slots[SLOTS];
    void *work[WORKERS];
    int left, top; // of the picture on the screen
    int good, bad; // pictures decoded, and refused or damaged
    int running;
    bool quit;
} video;

#define LOAD(var)       __atomic_load_n(&(var), __ATOMIC_ACQUIRE)
#define STORE(var, val) __atomic_store_n(&(var), (val), __ATOMIC_RELEASE)

static void decoder_task(void *arg)
{
    void *work = arg;
    while (!LOAD(video.quit))
    {
        slot_t *slot = NULL;
        for (int i = 0; i < SLOTS; i++) // the oldest picture first
            if (LOAD(video.slots[i].state) == SLOT_LOADED && (!slot || video.slots[i].frame < slot->frame))
                slot = &video.slots[i];
        int expected = SLOT_LOADED;
        if (!slot)
            rg_task_delay(10);
        else if (__atomic_compare_exchange_n(&slot->state, &expected, SLOT_DECODING, false, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
        {
            rg_surface_t *s = slot->surface;
            // A damaged picture is shown as far as it goes
            const bool good = jpegframe_decode(slot->jpeg, slot->size, work, (uint16_t *)s->data + video.top * s->width + video.left, s->width,
                             s->width - video.left, s->height - video.top);
            __atomic_add_fetch(good ? &video.good : &video.bad, 1, __ATOMIC_RELAXED);
            STORE(slot->state, SLOT_READY);
        }
    }
    __atomic_sub_fetch(&video.running, 1, __ATOMIC_ACQ_REL);
}

static bool open_slots(void)
{
    memset(&video, 0, sizeof(video));
    for (int i = 0; i < SLOTS; i++)
    {
        video.slots[i].jpeg = rg_alloc(JPEG_MAX, MEM_SLOW | MEM_NOPANIC);
        video.slots[i].surface = rg_surface_create(gui.width, gui.height, RG_PIXEL_565_LE, MEM_SLOW | MEM_NOPANIC);
        if (!video.slots[i].jpeg || !video.slots[i].surface)
            return false;
    }
    for (int i = 0; i < WORKERS; i++)
        if (!(video.work[i] = media_alloc_fast(JPEGFRAME_WORK_SIZE)))
            return false;
    for (int i = 0; i < WORKERS; i++)
        if (rg_task_create(i ? "video1" : "video0", &decoder_task, video.work[i], 4 * 1024, RG_TASK_PRIORITY_1, i))
            __atomic_add_fetch(&video.running, 1, __ATOMIC_ACQ_REL);
    return LOAD(video.running) > 0; // one decoder is enough to play, only slower
}

static void close_slots(void)
{
    STORE(video.quit, true);
    while (LOAD(video.running) > 0)
        rg_task_delay(10);
    rg_display_sync(true); // it may still be reading the last picture
    for (int i = 0; i < SLOTS; i++)
    {
        free(video.slots[i].jpeg);
        if (video.slots[i].surface)
            rg_surface_free(video.slots[i].surface);
    }
    for (int i = 0; i < WORKERS; i++)
        free(video.work[i]);
}

static slot_t *find_slot(int state)
{
    for (int i = 0; i < SLOTS; i++)
        if (LOAD(video.slots[i].state) == state)
            return &video.slots[i];
    return NULL;
}

// The oldest picture that has not been shown, whether it is decoded yet or not
static slot_t *next_slot(void)
{
    slot_t *next = NULL;
    for (int i = 0; i < SLOTS; i++)
    {
        const int state = LOAD(video.slots[i].state);
        if (state != SLOT_FREE && state != SLOT_SHOWN && (!next || video.slots[i].frame < next->frame))
            next = &video.slots[i];
    }
    return next;
}

static void drop_pictures(void)
{
    for (int i = 0; i < SLOTS; i++)
    {
        slot_t *slot = &video.slots[i];
        int expected = SLOT_LOADED;
        if (__atomic_compare_exchange_n(&slot->state, &expected, SLOT_FREE, false, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
            continue;
        while (LOAD(slot->state) == SLOT_DECODING)
            rg_task_delay(10);
        if (LOAD(slot->state) == SLOT_READY)
            STORE(slot->state, SLOT_FREE);
    }
}

static void release(slot_t *slot)
{
    if (slot->has_bar) // the decoders only fill the picture, not the black around it
        memset(slot->surface->data, 0, slot->surface->stride * slot->surface->height);
    slot->has_bar = false;
    STORE(slot->state, SLOT_FREE);
}

static void show(slot_t *slot)
{
#ifdef RG_GUI_DUMP_FRAMES // development aid for the SDL2 build, like the launcher's pages
    gui_dump_surface("video", slot->surface);
#endif
    rg_display_submit(slot->surface, 0);
}

static void play(tab_t *tab, int index)
{
    char path[RG_PATH_MAX + 1], title[96];
    const char *reason = NULL;
    media_path(tab, index, path, sizeof(path));
    media_title(tab, index, title, sizeof(title));

    avi_t *avi = avi_open(path, &reason);
    if (!avi)
    {
        rg_gui_alert(_("Video"), _(reason));
        return;
    }
    const avi_info_t *info = avi_info(avi);
    if (info->width > gui.width || info->height > gui.height)
    {
        char text[80];
        snprintf(text, sizeof(text), _("The picture is %dx%d.\nThe screen shows up to %dx%d."), info->width, info->height, gui.width, gui.height);
        avi_close(avi);
        rg_gui_alert(_("Video"), text);
        return;
    }

    // The tasks' stacks have to be in fast memory, so they come first; the pictures need the rest more than the sound does
    const bool speaker_good = speaker_open(), slots_good = open_slots();
    void *scratch = media_alloc_fast(mp3file_scratch_size());
    void *mp3 = rg_alloc(mp3stream_size(), MEM_SLOW | MEM_NOPANIC);
    uint8_t *sound = rg_alloc(SOUND_SIZE, MEM_SLOW | MEM_NOPANIC);
    if (!scratch || !mp3 || !sound || !slots_good || !speaker_good)
    {
        rg_gui_alert(_("Video"), _("Not enough memory"));
        goto done;
    }
    video.left = (gui.width - info->width) / 2;
    video.top = (gui.height - info->height) / 2;
    jpegframe_init();
    mp3stream_init(mp3, scratch);

    #define FRAME_MS(n) ((int)((int64_t)(n) * 1000 * info->scale / info->rate))
    const int duration = FRAME_MS(info->frames) / 1000;
    media_keys_t keys = {.held = rg_input_read_gamepad()};
    keys.swallow = keys.held;

    size_t size = 0, sound_pos = 0, sound_len = 0; // the sound waiting in the buffer: where it starts, how much
    int pending = -1, frame = 0, base_ms = 0, seek_to = -1, last_position = -1, shown = 0, late = 0;
    int64_t samples = 0, bar_until = rg_system_timer() + 2000000;
    bool filling = true, paused = false, ended = false, redraw = false, jumped = false;
    int clock_ms = 0;        // where the film is
    int64_t clock_time = 0;  // and when it was there
    slot_t *on_screen = NULL;
    speaker_pause(true);

    while (true)
    {
        bool busy = false;
        const int64_t now = rg_system_timer();
        const bool running = !paused && !filling;
        int seek_ms = -1;

        // Time follows the sound. Without any it goes on by itself.
        if (running && !speaker_is_empty() && speaker_position() != last_position)
        {
            clock_ms = last_position = speaker_position();
            clock_time = now;
        }
        const int film_ms = clock_ms + (running ? (int)((now - clock_time) / 1000) : 0);

        if (LOAD(video.bad) >= SLOTS && LOAD(video.good) == 0)
        {
            reason = "These pictures can't be decoded.\nConvert the file on a PC.";
            break;
        }

        // Keys
        media_read_keys(&keys);
        if (keys.repeat & (RG_KEY_UP | RG_KEY_DOWN))
        {
            rg_audio_set_volume(rg_audio_get_volume() + ((keys.repeat & RG_KEY_UP) ? 1 : -1));
            bar_until = now + 2000000;
            redraw = true;
        }
        if (keys.pressed & RG_KEY_A)
        {
            clock_ms = film_ms;
            clock_time = now;
            paused = !paused;
            speaker_pause(paused || filling);
            bar_until = now + 2000000;
            redraw = true;
        }
        if (keys.pressed & RG_KEY_B)
            break;
        if (keys.was_held && (keys.repeat & (RG_KEY_LEFT | RG_KEY_RIGHT)) && duration > 0)
        {
            // Four steps a second: a whole film in about 25 seconds, a long one in steps of half a minute, then a minute
            const int step = RG_MIN(RG_MAX(duration / 100, 2), 30) * (now - keys.since > 3000000 ? 2 : 1);
            seek_to = (seek_to < 0 ? film_ms / 1000 : seek_to) + ((keys.repeat & RG_KEY_RIGHT) ? step : -step);
            seek_to = RG_MIN(RG_MAX(seek_to, 0), duration);
            bar_until = now + 2000000;
            redraw = true;
        }
        if ((keys.released & (RG_KEY_LEFT | RG_KEY_RIGHT)) && duration > 0)
        {
            if (seek_to >= 0)
                seek_ms = seek_to * 1000;
            else if (!keys.was_held)
                seek_ms = RG_MAX(film_ms + ((keys.released & RG_KEY_RIGHT) ? 10000 : -10000), 0);
            seek_to = -1;
        }
        if (seek_ms >= 0)
        {
            const int found = avi_seek(avi, (int)((int64_t)seek_ms * info->rate / info->scale / 1000));
            if (found >= 0)
            {
                drop_pictures();
                frame = found;
                clock_ms = base_ms = FRAME_MS(found);
                clock_time = now;
                samples = 0, sound_pos = sound_len = 0, pending = -1, last_position = -1;
                ended = false, filling = true, jumped = true;
                mp3stream_reset(mp3);
                speaker_pause(true);
                speaker_flush(base_ms);
            }
            bar_until = now + 2000000;
            redraw = true;
            continue;
        }

        // The file
        if (pending < 0 && !ended && !gui.http_lock) // locked: the file server is writing to the card
        {
            pending = avi_next(avi, &size);
            busy = true;
        }
        if (pending == AVI_END)
        {
            ended = true;
            pending = -1;
        }
        else if (pending == AVI_VIDEO)
        {
            slot_t *slot = find_slot(SLOT_FREE);
            if (size == 0 || size > JPEG_MAX || (running && FRAME_MS(frame + 1) < film_ms))
            {
                late += size > 0;
                frame++;
                pending = -1;
            }
            else if (slot)
            {
                if (!avi_read(avi, slot->jpeg, size))
                    ended = true;
                slot->size = size;
                slot->frame = frame++;
                STORE(slot->state, ended ? SLOT_FREE : SLOT_LOADED);
                pending = -1;
                busy = true;
            }
        }
        else if (pending == AVI_AUDIO)
        {
            if (size > SOUND_SIZE)
                pending = -1;
            else if (sound_len + size <= SOUND_SIZE)
            {
                if (sound_pos + sound_len + size > SOUND_SIZE)
                {
                    memmove(sound, sound + sound_pos, sound_len);
                    sound_pos = 0;
                }
                if (avi_read(avi, sound + sound_pos + sound_len, size))
                    sound_len += size;
                else
                    ended = true;
                pending = -1;
                busy = true;
            }
        }

        // Sound
        int16_t *pcm = sound_len ? speaker_buffer() : NULL;
        if (pcm)
        {
            int count = 0, used = 0, rate = info->audio_rate;
            if (info->audio_format == 0x55)
            {
                // A frame is only recognised with the start of the next one behind it, so wait for more unless it's the end
                if (sound_len >= 4096 || ended || pending == AVI_VIDEO)
                    count = mp3stream_decode(mp3, sound + sound_pos, sound_len, pcm, &rate, &used);
            }
            else
            {
                const int channels = info->audio_channels;
                const int16_t *in = (const int16_t *)(sound + sound_pos); // always whole samples, so it stays even
                count = RG_MIN((int)sound_len / 2 / channels, SPEAKER_MAX_FRAMES);
                for (int i = 0; i < count; i++)
                {
                    pcm[i * 2] = in[i * channels];
                    pcm[i * 2 + 1] = in[i * channels + channels - 1];
                }
                used = count ? count * 2 * channels : (int)sound_len;
            }
            if (count > 0)
            {
                speaker_submit(count, rate, base_ms + (int)(samples * 1000 / rate));
                samples += count;
            }
            if (used > 0)
            {
                sound_len -= used;
                sound_pos = sound_len ? sound_pos + used : 0;
                busy = true;
            }
            else if (ended || sound_len >= 16384)
                sound_len = 0; // what is left is not a whole frame, or no sound at all
        }

        // Pictures
        slot_t *slot = next_slot();
        while (slot && running && LOAD(slot->state) == SLOT_READY && FRAME_MS(slot->frame + 1) <= film_ms)
        {
            slot_t *old = slot; // the one after it is due already
            int expected = SLOT_READY;
            __atomic_compare_exchange_n(&old->state, &expected, SLOT_SHOWN, false, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE);
            slot = next_slot();
            if (!slot || LOAD(slot->state) != SLOT_READY) // nothing newer is ready: better late than never
            {
                STORE(old->state, SLOT_READY);
                slot = old;
                break;
            }
            release(old);
            late++;
        }
        if (filling && !busy && (!slot || LOAD(slot->state) == SLOT_READY)
            && !find_slot(SLOT_LOADED) && !find_slot(SLOT_DECODING)) // nothing more can be got ready: go
        {
            filling = false;
            clock_time = rg_system_timer();
            speaker_pause(paused);
        }
        const bool due = slot && LOAD(slot->state) == SLOT_READY && !filling
                         && (paused ? jumped : jumped || FRAME_MS(slot->frame) <= film_ms); // a jump shows its picture at once
        if ((due || (redraw && on_screen && (paused || seek_to >= 0))) && rg_display_sync(false))
        {
            if (due)
            {
                if (on_screen)
                    release(on_screen);
                on_screen = slot;
                STORE(slot->state, SLOT_SHOWN);
                jumped = false;
                shown++;
            }
            if (now < bar_until || paused)
            {
                char note[32];
                snprintf(note, sizeof(note), _("Volume %d%%"), rg_audio_get_volume());
                gui_draw_video_bar(on_screen->surface, title, paused ? _("Paused") : note, seek_to >= 0 ? seek_to : film_ms / 1000, duration);
                on_screen->has_bar = true;
            }
            show(on_screen);
            redraw = false;
            busy = true;
        }
        if (ended && pending < 0 && !filling && !slot && speaker_is_empty() && !paused)
        {
            if (shown == 0)
                reason = "There are no pictures in this file";
            break;
        }

        if (!paused)
            rg_input_reset_last_activity(); // no auto sleep while it plays
        rg_system_tick(0);
        if (!busy)
            rg_task_delay(10);
    }
    RG_LOGI("Video: %d pictures shown, %d left out, %d damaged", shown, late, LOAD(video.bad));

done:
    if (speaker_good)
        speaker_close();
    close_slots();
    avi_close(avi);
    free(mp3);
    free(sound);
    free(scratch);
    rg_settings_commit(); // the volume
    if (reason)
        rg_gui_alert(_("Video"), _(reason));
    rg_input_wait_for_key(RG_KEY_ANY, false, 2000);
    gui.joystick = 0;
    gui.idle_counter = 0;
}

void video_init(void)
{
    media_add_tab("video", "Video", RG_BASE_PATH_VIDEO, "AVI", "avi", play);
}
