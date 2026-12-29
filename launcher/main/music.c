// The Music tab: plays the MP3 files in /music.
//
// Decoding runs on the launcher's main task, which also reads the keys and draws; speaker.c plays what it decodes.
#include <rg_system.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "gui.h"
#include "media.h"
#include "mp3file.h"
#include "music.h"
#include "speaker.h"

static void play(tab_t *tab, int index)
{
    void *scratch = rg_alloc(mp3file_scratch_size(), MEM_FAST | MEM_NOPANIC);
    if (!scratch || !speaker_open())
    {
        free(scratch);
        rg_gui_alert(_("Music"), _("Not enough memory"));
        return;
    }

    const int tracks = media_count(tab, tab->listbox.length);
    int track = 0, direction = 1, base_ms = 0, seek_to = -1;
    int64_t samples = 0;
    media_keys_t keys = {.held = rg_input_read_gamepad()};
    keys.swallow = keys.held; // the A that started it
    bool dark = false, redraw = true, at_end = false, paused = false, any_played = false;
    int drawn_second = -1;
    int16_t *pcm;
    mp3file_t *mp3 = NULL;

    while (true)
    {
        if (!mp3) // open the track at index, or the nearest one that can be played
        {
            char path[RG_PATH_MAX + 1];
            media_path(tab, index, path, sizeof(path));
            mp3 = mp3file_open(path, scratch);
            if (!mp3)
            {
                RG_LOGW("Can't play '%s'", path);
                if (!any_played)
                    break;
                int next = media_find(tab, index + direction, direction);
                if (next < 0 && direction < 0) // nothing playable before it: turn round
                {
                    direction = 1;
                    next = media_find(tab, index + 1, 1);
                }
                if (next < 0)
                    break;
                index = next;
                continue;
            }
            any_played = true;
            tab->listbox.cursor = index;
            track = media_count(tab, index);
            base_ms = 0, samples = 0, seek_to = -1, at_end = false, redraw = true;
        }
        const mp3file_info_t *info = mp3file_info(mp3);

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
        if (keys.was_held && (keys.repeat & (RG_KEY_LEFT | RG_KEY_RIGHT)) && info->duration > 0)
        {
            // 5 seconds a step at first, 15 after three seconds of holding. The sound follows on release.
            const int step = rg_system_timer() - keys.since > 3000000 ? 15 : 5;
            if (seek_to < 0)
                seek_to = speaker_position() / 1000;
            seek_to += (keys.repeat & RG_KEY_RIGHT) ? step : -step;
            seek_to = RG_MIN(RG_MAX(seek_to, 0), RG_MAX(info->duration - 1, 0));
            redraw = true;
        }
        if (keys.released & (RG_KEY_LEFT | RG_KEY_RIGHT))
        {
            if (seek_to >= 0)
            {
                base_ms = mp3file_seek(mp3, seek_to) * 1000;
                speaker_flush(base_ms);
                samples = 0, seek_to = -1, at_end = false, redraw = true;
            }
            else if (!keys.was_held)
                change = (keys.released & RG_KEY_RIGHT) ? 1 : -1;
        }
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

        // Sound
        if (gui.http_lock) // the file server is writing to the card; what is decoded already plays on
        {
            rg_task_delay(10);
        }
        else if (!at_end && (pcm = speaker_buffer()))
        {
            const int count = mp3file_read(mp3, pcm);
            if (count > 0)
            {
                speaker_submit(count, info->sample_rate, base_ms + (int)(samples * 1000 / info->sample_rate));
                samples += count;
            }
            else
                at_end = true;
        }
        else if (at_end && speaker_is_empty())
            change = 2; // played to the end
        else
            rg_task_delay(10); // one tick: less would not let anything else run

        if (change)
        {
            int next = media_find(tab, index + (change < 0 ? -1 : 1), change < 0 ? -1 : 1);
            if (change < 0 && (next < 0 || speaker_position() > 3000)) // back to the start first
                next = index;
            if (next < 0 && change == 1)
                next = index; // already the last one: stay
            else
            {
                if (next < 0)
                    break; // the end of the list
                speaker_flush(0);
                speaker_pause(paused = false);
                mp3file_close(mp3);
                mp3 = NULL;
                direction = change < 0 ? -1 : 1;
                index = next;
                continue;
            }
        }

        // Screen
        const int second = seek_to >= 0 ? seek_to : speaker_position() / 1000;
        if (!dark && (redraw || second != drawn_second))
        {
            char details[32];
            char title[96];
            if (info->title[0])
                snprintf(title, sizeof(title), "%s", info->title);
            else
                media_title(tab, index, title, sizeof(title));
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
                .paused = paused,
            });
            drawn_second = second;
            redraw = false;
        }

        if (!paused)
            rg_input_reset_last_activity(); // no auto sleep while music plays
        rg_system_tick(0);
    }

    speaker_close();
    if (dark)
        rg_display_set_dark(false);
    mp3file_close(mp3);
    free(scratch);
    rg_settings_commit(); // the volume
    if (!any_played)
        rg_gui_alert(_("Music"), _("This file can't be played"));
    rg_input_wait_for_key(RG_KEY_ANY, false, 2000);
    gui.joystick = 0;
    gui.idle_counter = 0;
}

void music_init(void)
{
    media_add_tab("music", "Music", RG_BASE_PATH_MUSIC, "MP3", "mp3", play);
}
