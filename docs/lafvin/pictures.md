# Pictures

The launcher's Pictures tab shows JPG and PNG files from the card, one at a time or as a slide show. On a kit, JPG files
showed on 1.46-lafvin.19 (the owner, 2026-12-30). PNG files were black there; that is fixed since .19.1, not yet seen on a
kit. The 2x zoom has only been tested on a PC.

Put the files in a folder named `pictures` on the card, with folders inside it if you like. START and SELECT move between
the tabs until Pictures shows.

| Button | While a picture shows |
|---|---|
| LEFT, RIGHT | Previous and next picture; after the last comes the first |
| A | Slideshow, 10 seconds a picture. Any button stops it and stays on that picture |
| START | Twice the size; the direction buttons then move about. START, A or B goes back to the whole picture |
| UP or DOWN | Name and number on and off |
| MENU or OPTION | Slideshow by itself: 30 seconds or Off |
| B | Back to the list |

Pictures are made smaller to fit the screen, never larger (the zoom doubles small ones too), and turned the way the camera
was held.

After 30 seconds without a button the slideshow starts by itself, unless that is off (also in the launcher's options while
the Pictures tab shows). It goes through the folder in order and round again, steps over files that can't be shown, and
doesn't start in the zoom. The screen saver stays away while a picture shows. Auto sleep waits only during a slideshow that
A started: one that started by itself ends when the kit goes to sleep.

## Limits

- Progressive JPEG files, which some websites use, can't be shown: save them as baseline JPEG first.
- Interlaced PNG files, which are rare, up to 1 million pixels. Other PNG files and JPEG files have no such limit, but a file of
  several megabytes takes some seconds: the card reads about 1 MB a second.
- See-through parts of a PNG file show light grey.

## How it fits

- Each screen pixel is the average of the picture's pixels that fall on it. For photos of at least eight times the size
  shown, the averages of 8x8 pixels that a JPEG file already holds are used, which leaves out most of the decoding.
- The zoom loads the file once more at twice the size, so it shows detail that the whole picture can't, and moving about
  needs no card. It takes 600 KB of PSRAM.
- JPEG: [TJpgDec](http://elm-chan.org/fsw/tjpgd/). PNG: unpacked line by line with miniz
  and turned to colours with LodePNG, both of which Retro-Go already has.

Host test: `tools/tests/test_picture.c`.
