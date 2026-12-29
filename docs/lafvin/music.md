# Music

The launcher's Music tab plays MP3 files from the card. It has not been tried on a kit yet: it was written and tested on
a PC.

![The music player in the four themes: Side wheel, Neon grid, Terminal and Classic](images/music.png)

Put your own MP3 files in a folder named `music` on the card, with folders inside it if you like. START and SELECT
move between the tabs until Music shows. A file with a title and artist in its tag shows those; the others show the file name.

| Button | In the player |
|---|---|
| A | Pause and play |
| B | Stop, back to the list |
| LEFT, RIGHT | Previous and next track. After three seconds, LEFT first goes back to the start of the track |
| LEFT, RIGHT held | Move through the track, faster after three seconds; the sound follows when you let go |
| UP, DOWN | Volume, 1% a step |
| SELECT | Screen off to save power. Any button turns it on again and does nothing else |

The folder plays in order, by name, and stops after its last track. A file that can't be played is stepped over. Auto
sleep waits while music plays and works as usual when it is paused.

## Limits

- MP3 only (constant and variable bit rate, mono and stereo).
- Music stops when you leave the player: it can't play behind the menus or a game.
- A variable bit rate file without the usual frame count at its start (most encoders write one) shows a wrong length, and
  moving through it lands in the wrong place. It still plays to the end.
- Letters that the menu fonts lack, such as Japanese, show as boxes.

## How it fits

- The decoder is [minimp3](https://github.com/lieff/minimp3) by lieff (CC0, public domain), commit `928adbca`. One change:
  its 16 KB of working memory is given to it, because that much does not fit on the launcher's stack.
- Decoding runs on the launcher's main task. A small second task feeds the sound chip from a buffer of 0.6 seconds,
  which covers a slow moment of the card (up to 168 ms were seen on a kit) and the time a page takes to draw.
- The speaker runs at the file's own sample rate, so nothing is resampled.
- The memory (110 KB of PSRAM, 16 KB of fast RAM) is taken when a track starts and given back when the player closes.

Host test: `tools/tests/test_mp3file.c`.
