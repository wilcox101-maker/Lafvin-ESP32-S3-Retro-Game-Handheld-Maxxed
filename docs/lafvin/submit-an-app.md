# Submit an app

You wrote something for the LAFVIN kit and want it on the [Apps page](apps.md)? Send its source code as a pull request.
We read it, build it ourselves, and it is listed once the owner of this project says yes.

**Why so strict:** an app has the whole kit to itself. It can write to the flash and to the card, and nothing holds it back. The
automatic checks prove that a file is the one we listed. They can't prove that it does no harm; only reading the source
does that.

## What we need

1. **The source, in a folder of its own:** `extras/<id>/`. The id has at most 15 characters: `a-z`, `0-9` and `-`.
   Start from `extras/kit-test`; [Making an app](apps.md#making-an-app) has the build steps (ESP-IDF v5.3.2).
2. **An open-source licence** that lets us build the app and pass on the file, with its text in the folder. The same goes for every
   library, font, picture and sound in it: name each with its version, where it came from, and its licence.
3. **What it does,** in one or two sentences of at most 199 characters, for someone who has never seen it.
4. **What it touches:** the files it reads and writes on the card, and every server it talks to and why.
5. **How you tried it:** on a kit, in the emulator, or not yet. "Not yet" is fine, and the list will say so.

It has to be built with `extras/kit`, or the kit won't install it: that code hands the next start back to the launcher, so
that RESET always leads out of an app. The finished file must fit 1,920 KB.

## What to leave out

- **No built files** (`.bin`, `.elf`, `.a`, `.o`). We list only what we built from source we read.
- **No change to `store/`.** The list and the files in it are ours to write.
- No games, ROMs or BIOS files, and no code or artwork you have no right to pass on.
- No code that is hidden, scrambled or downloaded while it runs.
- Nothing that collects data about people, shows adverts, or writes to the flash outside its own slot.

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
