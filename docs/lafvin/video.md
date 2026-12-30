# Video

The launcher's Video tab plays films from the card, full screen with sound. It has not been tried on a kit yet: it was
written and tested on a PC, and how many pictures a second the kit manages is not known.

![The video player in the four themes: Side wheel, Neon grid, Terminal and Classic](images/video.png)

The kit can't play films as they come from a camera or the web. A small tool on the PC turns them into files that it can
play. It needs Python 3 and [ffmpeg](https://ffmpeg.org):

    python tools/lafvin/convert_video.py film.mp4 "folder with films"

Copy the finished `.avi` files from the new `video` folder to a folder named `video` on the card, with folders inside it if
you like. START and SELECT move between the tabs until Video shows.

`tools/lafvin/make_test_film.py` draws a test film: a TV test pattern with a picture counter, a hand, and a lamp that flashes
with a beep. It shows pictures that are left out, sound that drifts away from the picture, and lost edges or greys.

| Button | In the player |
|---|---|
| A | Pause and play |
| B | Stop, back to the list |
| LEFT, RIGHT | 10 seconds back or on |
| LEFT, RIGHT held | Move through the film, faster after three seconds; it jumps when you let go |
| UP, DOWN | Volume, 1% a step; above 100% on to [+6 dB](music.md#louder-than-100) |

The name, time and volume show for two seconds after a button and while the film is paused. Auto sleep waits while a film
plays and works as usual when it is paused.

## Files

The tool makes 20 pictures a second that fit 320x240, at about 10 MB a minute. `--fps` and `--quality` change that. If a film
looks jerky on the kit, try `--fps 15`; if fine detail looks blocky, try `--quality 4`.

AVI files from elsewhere play if they hold Motion JPEG pictures no larger than 320x240 in 4:2:0 colour (ffmpeg's `yuvj420p`)
and MP3 or 16-bit PCM sound of 8 to 48 kHz, or no sound. The player says so when a file does not fit.

## Limits

- The player goes back to the list at the end of a film and does not remember the place.
- No subtitles, and only the first sound track.
- A file whose end is missing plays as far as it goes, but can't be moved through, because the index is at its end.
- One picture may take up 64 KB. The tool's take 5 to 25 KB.

## How it fits

- Every Motion JPEG picture stands on its own, so two tasks decode two pictures at the same time, one on each processor
  core. The main task reads the file, decodes the sound and shows each picture when the sound has got there. Pictures that
  would come too late are left out, so the sound never waits for them.
- The picture decoder is [TJpgDec](http://elm-chan.org/fsw/tjpgd/) R0.03 by ChaN (free to use, notice kept in the file), as
  carried by LVGL 9.2.2 (MIT). `jpegframe.c` turns its blocks straight into screen colours. The sound decoder is the
  [Music tab](music.md)'s. The idea of Motion JPEG in AVI on this chip comes from
  [tinytron](https://github.com/t0mg/tinytron) (MIT), which plays 288x240 at up to 25 pictures a second without sound; none
  of its code is used.
- Espressif measured the same decoder at 56 to 60 ms for a 320x180 picture on one core of this chip (`esp_jpeg`, README),
  which is why both cores work and why the tool makes 20 pictures a second.
- The memory (1.2 MB of PSRAM, up to 48 KB of fast RAM) is taken when a film starts and given back when the player closes.

Host test: `tools/tests/test_avi.c`.
