# Pictures

The launcher's Pictures tab shows JPG and PNG files from the card, one at a time or as a slide show. It has not been tried
on a kit yet: it was written and tested on a PC.

Put the files in a folder named `pictures` on the card, with folders inside it if you like. START and SELECT move between
the tabs until Pictures shows.

| Button | While a picture shows |
|---|---|
| LEFT, RIGHT | Previous and next picture; after the last comes the first |
| A | Slide show on and off, 5 seconds a picture |
| UP or DOWN | Name and number on and off |
| B | Back to the list |

Pictures are made smaller to fit the screen, never larger, and turned the way the camera was held. Auto sleep waits during a
slide show.

## Limits

- Progressive JPEG files, which some websites use, can't be shown: save them as baseline JPEG first.
- PNG files up to 1 million pixels (1280x720 fits, 1920x1080 does not), because the whole picture has to be in memory. JPEG files
  have no such limit, but a photo of several megabytes takes some seconds: the card reads about 1 MB a second.
- See-through parts of a PNG file show black.

## How it fits

- Each screen pixel is the average of the picture's pixels that fall on it. For photos of at least eight times the size
  shown, the averages of 8x8 pixels that a JPEG file already holds are used, which leaves out most of the decoding.
- JPEG: [TJpgDec](http://elm-chan.org/fsw/tjpgd/), as in the [Video tab](video.md). PNG: LodePNG, which Retro-Go already has.

Host test: `tools/tests/test_picture.c`.
