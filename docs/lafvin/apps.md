# Apps page: extra apps from outside the firmware

The Apps page lists programs that are not part of this firmware. Each is a program of its own, with
its own licence and source. The kit downloads one only when you choose it, and you can remove it again.

![The Apps page in Classic, Side wheel, Terminal and Neon grid](images/apps-page.png)

What there is: [benchtested.dev/lafvin](https://benchtested.dev/lafvin/). To offer an app of your own, see
[Submit an app](submit-an-app.md).

The pictures come from the launcher on a PC, with the list of 31 December 2026. The list holds no games and no BIOS files, and it never will.

**State:** works on the kit: five apps were installed, updated, opened and left again over Wi-Fi (2026-12-30 and 31). Removing
one has no result yet.

## Using it

1. Switch Wi-Fi on (Options > Wi-Fi options), open Apps and choose **[Refresh the list]**. The list is kept on the card, so the
   tab also works without Wi-Fi later.
2. Choose an app to see whether it is on the kit, its version, licence and source. **Install** asks once more, downloads
   and checks it, and offers to open it.
3. **Open** starts an installed app that has no games of its own, and exiting it comes back to this page. An app that plays games gets a tab of its own after the
   launcher has started again; put your own games in the folder it names.
4. **Remove** deletes the app. Games and saves stay.

Holding MENU for a moment exits an app without a menu of its own; what the button does after that counts only once it was let go. RESET always leads back to the launcher while an extra app runs.

## Where an app lives

Installed apps stay on the card in `retro-go/apps`. The flash has one slot for them, `extra` (1,920 KB, reserved since
.17), and a chosen app is copied there when it is started. The same app again needs no copy. Installing a firmware image
empties the slot, which does no harm: the next start fills it from the card.

## What is checked

| When | Check |
|---|---|
| Reading the list | It carries the owner's signature and is not older than the last one. It is for this kit; every entry has a licence, a source and an https address; the app fits the slot. Other entries are left out |
| After the download, and at every start | Size and SHA-256 are those of the list; made for the ESP32-S3; built with `extras/kit`; it is the app it claims to be |
| Copying to the slot | Every block is read back. The first sector is erased first and written last, so a copy cut short is not an app |
| Before the restart | ESP-IDF checks the slot once more (`esp_ota_set_boot_partition`) |

The owner signs the list ([how](signing.md)), and firmware from build .20 on takes no other. Builds before that don't check it, so there the list
is only as trustworthy as the site and the GitHub repository it comes from. The signature covers each app too, through its size and SHA-256.
An app has the whole chip to itself, so it could write to the flash and the card. List only apps built from source
that was read.

**Why an app can't lock the kit up.** The chip's boot loader starts the app that a small table in flash names, and with
a broken one it goes on to another slot, which need not be the launcher (`bootloader_utility.c` in ESP-IDF 5.3.2). So the
launcher names the slot only after the checks, and the app's first act, before screen or card, is to name the launcher
again. It does so even before the app's C++ constructors run, so an app that crashes there can't start for ever either.
A crash, a hang or RESET then ends in the launcher. Espressif describes the same for a factory app in
[Switching between firmware binaries](https://developer.espressif.com/blog/2024/07/switch-between-firmware-binaries/).
That code is in `extras/kit/kit_boot.c`, and only apps that carry its mark are installed.

## The list

The kit reads `https://benchtested.dev/lafvin/apps.json`, and if that fails `store/apps.json` on this repository's main
branch (`RG_EXTRAS_LIST_URL` and `RG_EXTRAS_LIST_URL_2` in the target's `config.h`). Keep the two the same. The app files
themselves stay on GitHub. A file `retro-go/apps/source.txt` on the card with one https address in it takes the place of both.

The list is signed ([how](signing.md)): `apps.json.sig` lies beside it, and the kit reads the list only after that signature
fits one of the two public keys in the firmware. Each signed list has a `"number"`, and the kit refuses one that is lower than the
highest it has taken (kept in `retro-go/apps/number.txt`). When a check fails, the list on the card stays. A list of your
own from `source.txt` needs no signature and no number, and the page calls it "your own, unsigned list". All downloads, also where
an address leads on to another, are https only.

```json
{
  "format": 1,
  "kit": "lafvin-retro-game",
  "number": 1,
  "apps": [
    {
      "id": "kit-test",
      "name": "Kit test",
      "version": "1.0",
      "about": "Shows the buttons, colours, card and sound.",
      "licence": "MIT",
      "source": "https://...",
      "download": "https://....bin",
      "size": 361344,
      "sha256": "64 digits"
    }
  ]
}
```

An app that plays games adds `"folder": "name"` (in `roms/`) and `"extensions": "abc def"`. At most 32 apps and 64 KB.

    python tools/lafvin/make_store_entry.py app.bin --name "..." --about "..." --licence MIT --source URL --download URL
    python tools/lafvin/make_store_entry.py --check store/apps.json --official

The first makes an entry from a built app; the second checks our list and the app files beside it (`--fetch`: what the
addresses give instead).

**The list is treated as hostile.** `tools/lafvin/store_list.py` refuses the whole list if anything in it is not
expressly allowed: an unknown field, a field that is there twice, a text that is too long or has HTML, control or invisible
characters, a source that is not on GitHub, GitLab or Codeberg, or a download that is not
`store/<id>-<version>.bin` of this repository. A field that is there twice matters because the readers differ: Python
and browsers take the last one, the kit's cJSON the first, so such a list could show one app and install another.
CI checks this for every pull request, and the site checks it again, with a copy of the rules, before it copies anything.
These rules are stricter than the kit's own, which also has to read lists that other people make.

To add or update an app: put the built file in `store/` as `<id>-<version>.bin`, add its entry to `store/apps.json`, and
run `tools/lafvin/make_notices.py store/LICENCES.txt --apps` (a part with another licence goes in that script's `APPS`).
The site copies the list from here once an hour. The files are not a GitHub release, because the kit's updater shows
every release of this repository. The kit offers an update only when the version in the list is newer than the installed
one; 1.10 is newer than 1.9.

## Making an app

`extras/kit` has the start code, screen, buttons, sound and card. It is MIT and written for this project from ESP-IDF's
documentation, its public domain examples and the [kit's guide](https://lafvin-retro-game-kit.readthedocs.io/en/latest/assembly.html).
It holds no Retro-Go code and must not get any, so that an app's licence need not fit the GPL. Between the launcher and
an app there is only a file, `retro-go/apps/launch.txt`, with the app's id and the path of the game.

`extras/kit-test` is the example:

    cd extras/kit-test && idf.py build      # ESP-IDF v5.3.2; build/kit-test.bin is the app

The project's name is the app's id. `kit_main()` is the app's own start, and returning from it goes back to the launcher.

## Tests

- `tools/tests/test_extras.c`, on a PC: list rules, damaged files, and a power cut after every single write.
- `tools/tests/test_store_list.py`, on a PC: over 60 hostile lists and 6,000 randomly changed ones. Each list that passes must
  mean the same to the kit's code, which runs beside it (`store_list_kit.c`).
- `tools/tests/signature/run.sh`, on a PC: the kit's signature check with good and forged lists and firmware files.
- `tools/lafvin/store_qemu.sh`, in the chip emulator: the list and an app over TLS from a stand-in for GitHub, with a wrong
  server, a missing, an empty, a cut, a changed, an older and an unsigned list, and a wrong file; then copy and start, start without a copy, a crashing app, a damaged
  file. Its keys are made new for each run. The emulator has no screen, sound, buttons, card or Wi-Fi.
