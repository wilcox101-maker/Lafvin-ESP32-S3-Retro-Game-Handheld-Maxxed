# Markdown

Reads and writes Markdown notes in the folder `notes` on the card of the LAFVIN Retro Game Kit.

![Reading, a table, ticking a box, a suggested word; the second press, shortcuts, letter keys, the Terminal look](../../docs/lafvin/images/app-markdown.png)

**State:** 1.0 ran on a kit from the card (2026-12-30): reading, colours, shortcuts, saving and opening again. 1.1, which
begins with the letter keys instead of the six tiles, was installed over Wi-Fi from the Apps page and runs.

## Reading

Headings, bold, italic, code, lists, to-do boxes, quotes, tables, links (marked, not followed), code blocks. UP and DOWN
move, LEFT and RIGHT turn the page. SELECT goes to a to-do box and A ticks it in the file. OPTION changes the colours, MENU has
the contents and three letter sizes. A edits, B goes back.

Not shown: pictures (their description is), HTML tags, emoji, Chinese, Japanese and Korean letters.

## Typing

The letter keys come first. MENU changes to the six tiles, and the app remembers it.

| Button | Letter keys | Six tiles |
|---|---|---|
| Arrows, B, A | arrows move, A types, B deletes | first the tile, then the letter |
| START | space | space |
| SELECT | delete | delete |
| OPTION | take the grey word | take the grey word |
| OPTION + arrows | move the cursor | move the cursor |
| OPTION + A | Markdown shortcuts | Markdown shortcuts |
| OPTION + B, START, SELECT | word back, end of line, delete a word | the same |
| MENU | save and read, undo, the other way to type | the same |

Shortcuts: heading, bold, italic, to-do, list; under "More" numbered list, quote, code, code block, strike through, link, table,
line, today's date, further in and out. Bold, italic, code and strike through go round the word at the cursor, and off again.
ENTER in a list goes on with the list, and ends it on an empty item. Sentences begin with a capital by themselves.

**Why tiles as well:** counted over this project's own guides (172,000 characters), a letter takes 2.0 presses with the tiles and 3.9 with
the letter keys. Codes on a few buttons are proven: [H4-Writer](https://www.yorku.ca/mack/uist2011.html) needs 2.3 presses on
four buttons, and people reached 20 words a minute after ten sessions. How fast these tiles are has not been measured.

## What it touches

| On the card | |
|---|---|
| `notes/` and the folders in it | reads and writes `.md`, `.markdown`, `.txt`, and deletes one when asked; a new note gets its name from its first words |
| `notes/welcome.md` | written once, when there is no folder `notes` |
| `retro-go/app-data/markdown.txt` | letter size, colours, way to type |
| `retro-go/app-data/markdown-draft.txt` | what is typed and not saved yet, 3 seconds after the last button |
| `retro-go/config/global.json` | read: look, volume, light, time zone |
| `retro-go/cache/clock.bin` | the time for the launcher, as in the other extra apps |

It talks to no server and has no Wi-Fi code.

A note is saved beside the old one (`name.md.new`) first, then takes its place. If the power goes in between, the next start
finishes that, or brings up the draft. Line ends (Windows or Unix) and a byte order mark stay as they were.

Limits: 512 KB a file, UTF-8 only. A file made to be too much (over 20,000 paragraphs, say) shows its beginning and says so.

## Building and testing

ESP-IDF v5.3.2, from this folder: `idf.py build`. From the top of the repository:

    tools/tests/apps/run.sh markdown /tmp/md              # on the PC: presses the keys in keys.txt, saves pictures
    ASCII=1 tools/tests/apps/run.sh markdown /tmp/md && \
        tools/tests/apps/qemu.sh markdown /tmp/md         # the same in the chip emulator, picture for picture
    tools/tests/apps/markdown/hostile.sh /tmp/hostile     # broken, huge and hostile files, under memory checks
    tools/tests/apps/markdown/cut.sh /tmp/cut             # power cut after every single change to the card

## Whose work is in it

| Part | Version | From | Licence |
|---|---|---|---|
| The app, its word list | 1.0 | written for this project | MIT, `LICENCE.txt` |
| `main/md4c.c`, `md4c.h`, `entity.c`, `entity.h`, unchanged | 0.6.0, commit 7fc1815 | [MD4C](https://github.com/mity/md4c) by Martin Mitáš | MIT, `MD4C-LICENCE.md` |
| `../apps-common` with its letters | this repository | this project; Noto fonts by Google | MIT; OFL 1.1, `../apps-common/fonts/OFL.txt` |
| `../kit` | this repository | this project | MIT, `../LICENCE.txt` |

The order of the words was counted in public domain books from Project Gutenberg; `tools/make_word_list.py` names them.
