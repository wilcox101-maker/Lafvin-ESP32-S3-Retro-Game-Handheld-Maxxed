# Submit an app

You wrote something for the LAFVIN kit and want it on the [Apps page](apps.md)? Send its source code as a pull request.
We read it, build it ourselves, and it is listed once the owner of this project says yes.

**Why so strict:** an app has the whole kit to itself. It can write to the flash and to the card, and nothing holds it back. The
automatic checks prove that a file is the one we listed. They can't prove that it does no harm; only reading the source
does that.

## What we need

Everything goes in one folder, `extras/<id>/`. The pull request's own text can be one line.

| In the folder | |
|---|---|
| Its name | The app's id: at most 15 of `a-z`, `0-9` and `-`. `project(<id>)` in `CMakeLists.txt` has to be the same |
| The source | Start from [`extras/kit-test`](../../extras/kit-test); [Making an app](apps.md#making-an-app) has the build steps (ESP-IDF v5.3.2) |
| `version.txt` | The version alone, such as `1.0`: at most 15 letters, digits, `.` and `-`. Every new build we list needs a new one |
| `LICENCE.txt` | The text of an open-source licence that lets us build the app and pass on the file. The texts for other people's work go beside it |
| `README.md` | The points below |

The `README.md` says:

1. **The app's name for the list,** at most 31 characters, and not one that another app has or could be mistaken for.
2. **What it does,** in one or two sentences of at most 170 characters, for someone who has never seen it. (The kit shows 199;
   the rest is for our note "Not tried on a real kit yet.")
3. **What it touches:** the files it reads and writes on the card, and every server it talks to and why.
4. **How you tried it:** on a kit, in the emulator, or not yet. "Not yet" is fine, and the list will say so.
5. **Whose work is in it:** every library, font, picture and sound with its version, where it came from, and its licence. The
   list has 63 characters for all licences together, such as "MIT, fonts OFL 1.1".

A screenshot is welcome but not needed: the site shows one picture for each app, and we make it when we test.

## What you can use

- **`extras/kit`: required.** The start code, screen, buttons, sound and card. Without it the kit won't install the app: that
  code hands the next start back to the launcher, so that RESET always leads out of an app.
- **`extras/apps-common`: welcome.** What our own apps share: the launcher's four looks, letters, lists, menus, and saving files
  so that a power cut doesn't spoil them (`include/ui.h`). MIT, its fonts OFL 1.1. `extras/desk-clock` is a small example. If you need a
  change there, say why in the pull request.
- **The tests in `tools/tests/apps`: welcome.** With `apps-common` your app also runs on a PC and in the chip emulator, pressing the
  keys you write down in `tools/tests/apps/<id>/keys.txt`; [Extra apps](extra-apps.md) has the commands.

## What the kit gives an app

| | |
|---|---|
| Flash | 1,920 KB for the finished file |
| Main memory (PSRAM) | 8 MB on the chip; take large pieces from there |
| Fast memory | Little: our apps are tested with 36 KB free and no piece above 25 KB. Keep large buffers out of it |
| Stack of `kit_main()` | 8 KB, or 12 KB with the settings of `apps-common` |
| Settings and own data | On the card in `retro-go/app-data/`, in files that begin with your app's id |
| The player's files | In a folder of its own at the top of the card, such as `books` |

## What to leave out

- **No built files** (`.bin`, `.elf`, `.a`, `.o`). We list only what we built from source we read.
- **No change to `store/`.** The list and the files in it are ours to write.
- No games, ROMs or BIOS files, and no code or artwork you have no right to pass on.
- No code that is hidden, scrambled or downloaded while it runs.
- Nothing that collects data about people, shows adverts, or writes to the flash outside its own slot.

## Check it yourself

    python3 tools/lafvin/check_submission.py extras/<id>            # the folder
    cd extras/<id> && idf.py build && cd ../..
    python3 tools/lafvin/check_submission.py --built extras/<id>    # the finished app, the way the kit does

GitHub does the same with every pull request that adds or changes an app. A first pull request here may wait until one of
us starts the check. A green check means that the app is complete and builds, not that it is accepted.

## What happens then

1. Someone reads all of the source, and may ask about it in the pull request.
2. We build it, run it through the same checks as the kit, and try it on a PC or a kit where we can.
3. The owner of this project says yes or no.
4. We put the built file and its entry in the list, with your licence and a link to the source. The site shows it within
   about an hour.

An update goes the same way. An app that turns out to do harm is taken off the list; the kits that have it keep it until
their owners remove it, because the list can't delete anything from a card.

Not sure whether it fits?
[Open an issue](https://github.com/wilcox101-maker/Lafvin-ESP32-S3-Retro-Game-Handheld-Maxxed/issues) before you write it.
