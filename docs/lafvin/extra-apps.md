# Extra apps: Desk clock, Book reader, Save keeper

Three apps for the [Apps page](apps.md). Each does something the firmware doesn't, runs without Wi-Fi, takes the look
chosen in the launcher (Classic, Side wheel, Terminal, Neon grid). In the list of books, saves or notes MENU
exits at once; on the other pages it is MENU > Exit. RESET leads back to the launcher too. A setting in a menu changes in place: A or LEFT/RIGHT, as often as you like, while the page behind it follows; B
closes the menu.

![The three apps in the four looks](images/extra-apps-looks.png)

**State:** tested on a PC and in the chip emulator. On 2026-12-30 version 1.0 of all three started from the launcher on a
kit and came back to it, and Desk clock 1.1 and Markdown 1.1 ran there too. The owner updated all five apps over Wi-Fi
to the next versions (1.2, Save keeper 1.1) and called them working. Exiting in one step (1.3, Save keeper 1.2) works
on the kit too (2026-12-31).

**Why these three.** Clocks and book readers are among the most fetched programs for comparable devices: in the
[M5Burner list](http://m5burner-api.m5stack.com/api/firmware) (read 2026-12-30) Evil Clock had 17,070 downloads and EDC
Book reader 18,185. Clocks and timers also fill the
[Flipper Zero tools list](https://awesome-flipper.com/application/lab.flipper.net/tools/). Save keeper is there because
the kit holds one copy of every save on one card.

## Desk clock

![The three faces, alarm, timer, stopwatch, a ringing alarm, the clock alone and setting the time](images/app-desk-clock.png)

START goes to the next page: clock, alarm, timer, stopwatch. The clock has 12 or 24 hours and can dim itself from 22:00
to 7:00. OPTION changes its face: digits, analog (the second hand
sweeps) or 7 segments. LEFT/RIGHT change the light. The alarm has three sounds and five more minutes on A;
the timer rings with the sound and loudness chosen there.

- **The alarm and the timer ring only while the app is open.** The menu says so next to Exit. The kit can't wake itself from the launcher or a game.
- The kit has no clock chip that runs while it is off. The time is the launcher's, set by Wi-Fi; without Wi-Fi, set it by
  hand (MENU > Set the time). It drifts, and it is wrong after the kit was off until it is set again.

## Book reader

![The shelf, a page, the menu, chapters, and a page and menu in light colours](images/app-book-reader.png)

Reads `.epub` (2 and 3) and `.txt` from the folder `books` on the card, with folders in it. LEFT/RIGHT turn the page,
START/SELECT go to the next or previous chapter, OPTION switches between dark and light, MENU has chapters, Go to, three letter sizes, three colour sets and the
light. Every book opens where it was left.

- No books come with it. Free ones: [Project Gutenberg](https://www.gutenberg.org/), [Standard Ebooks](https://standardebooks.org/).
  What is free to copy differs by country.
- Not shown: pictures, a book's own styles, Chinese, Japanese and Korean letters. Ancient Greek accents show as "?".
- Not opened: books with copy protection, UTF-16 text, a single chapter over 3 MB. The app says so.

## Save keeper

![The list, all backed up, one game's backups, and putting one back](images/app-save-keeper.png)

Copies saves and save states to `retro-go/backups/<system>/<game>/backup-NNN` on the same card, one game or all at once,
and puts an old one back. Every copy is read back and compared. A save that hasn't changed isn't copied again.

- Before it puts a backup back, it backs up the save that is there now. Replacing and deleting always ask first, with
  "No" chosen.
- It guards against a spoilt or overwritten save, **not against a lost or broken card**: copy `retro-go` to a PC for that.

## Markdown

Reads and writes Markdown notes in the folder `notes`. It has a page of its own: [Markdown](../../extras/markdown/README.md).

## Files on the card

| File | Used by |
|---|---|
| `retro-go/config/global.json` | read: `Look`, `Volume`, `DispBacklight`, `Timezone` (a POSIX rule, up to 63 characters, with summer time if it has one) |
| `retro-go/cache/clock.bin` | the time, written when an app ends and read by the launcher at its start |
| `retro-go/saves/<system>/<game file>[-N].sav/.sram/.png` | Save keeper; the names are those of `rg_emu_get_path()` |
| `retro-go/app-data/` | settings and places in books |
| `retro-go/backups/` | Save keeper's copies |

Removing an app leaves its data and all backups.

## Building and testing

    cd extras/desk-clock && idf.py build                         # ESP-IDF v5.3.2; same for book-reader, save-keeper
    tools/tests/apps/run.sh desk-clock /tmp/clock                # on the PC: presses the keys in keys.txt, saves pictures
    ASCII=1 tools/tests/apps/run.sh desk-clock /tmp/clock && \
        tools/tests/apps/qemu.sh desk-clock /tmp/clock           # the same in the chip emulator, picture for picture
    ZONE=EST5EDT,M3.2.0,M11.1.0 tools/tests/apps/run.sh desk-clock /tmp/zone 1 tools/tests/apps/desk-clock/summer.txt
                                                                 # the night summer time begins; winter.txt: ends
    tools/tests/apps/save-keeper/cut.sh /tmp/cut                 # power cut after every single change to the card

The book reader's PC build needs [miniz](https://github.com/richgel999/miniz) 3.0.2 (`MINIZ=folder`); on the chip the
same unpacker is in ROM. The PC runs use address and undefined behaviour checks. In the emulator the apps get 36 KB of fast memory, with
no piece above 25 KB: what the kit has left in the launcher, less the screen's and sound's share. The
emulator has no screen, speaker, buttons or real card.

## Licences

The apps and `extras/apps-common` are MIT, written for this project, with no Retro-Go code. The letters are Google's Noto
fonts under the SIL Open Font License 1.1 (`extras/apps-common/fonts/OFL.txt`), made into pictures by
`tools/lafvin/make_app_fonts.py`. ESP-IDF, which every app is built with, has its own licences, mostly Apache 2.0.

## Kit test

Looks at the kit's parts, one page each. It writes nothing to the card or the flash. B goes back; on the BUTTONS page, where
B is under test too, MENU held for a second does.

- **Buttons:** where they sit on the board, how long the last press was, and how often the contact bounced. A button that
  shows many bounces or presses by itself is worn or dirty.
- **Screen, sound, light:** colours, edges and single dots; a tone, its loudness and a slide from 100 Hz to 8 kHz; the
  colours of the RGB light on the board.
- **Card:** type, name, maker, date, size, bus and its clock, file system, free space. A reads for a few seconds and shows the speed.
- **Memory:** all, free, lowest since the start and largest piece, for the fast memory in the chip and the main memory.
- **Chip and flash:** model, clock, temperature inside the chip, why it started last, and what is in each part of the flash.
- **Wi-Fi:** the networks around and their strength. It only listens and doesn't connect.
