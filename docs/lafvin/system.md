# System page

MENU > System in the launcher. LEFT and RIGHT step between its two pages, A opens the controls, B goes back. It
follows the chosen look (Options > Theme), and nothing on it runs while it is closed.

![System page, app sizes and controls in Classic, Side wheel, Terminal and Neon grid](images/system-page.png)

The pictures come from the launcher on a PC, so the figures in them are examples and the controls
are fewer than on the kit.

## Page 1: System

| Row | What it is |
|---|---|
| Fast memory | The chip's own memory: free and total. Games' tasks and the radio need it |
| Main memory | The 8 MB memory chip in the module |
| Card | Free and total space, in units of 1,024 like Windows |
| Largest piece | The largest free piece of fast memory. A task needs its memory in one piece, so this can run out first |
| Chip | The chip's own temperature sensor. It reads the chip, which is warmer than the room. "n/a" if it gives no answer |
| Speed | The processor's clock |
| Wi-Fi | Off, connecting, or the signal strength |
| BT pad | State of the Bluetooth pad support |
| On for | Time since the last start. A game is a start of its own, so it begins again after one |
| Battery | Only with the gauge described in the target's `config.h`. The kit has no battery and nothing to measure one with |
| Version | The installed firmware |

The memory figures are the launcher's. A game has its own: see About > Debug menu while it runs.

The network's name and address and the serial number are left out on purpose, so that a photo of the screen gives nothing
away. Options > Wi-Fi options still shows the first two.

## Page 2: Apps in flash

Each app's size and the slot it has to fit in, read from the flash itself. "Spare" is the slot kept free for later.

## Controls

A opens brightness, volume, theme, Wi-Fi, Bluetooth pad, auto sleep, screen speed, the speed test, Sleep, Restart and
Shut down. Apart from Restart, they are the settings and actions of the other menus, in one place.

## How it reads them

- Memory: ESP-IDF's `heap_caps_get_info`, as in the Debug menu.
- Card: FatFs `f_getfree`. It takes the free count from the card's FSINFO sector. Without a valid one it reads the whole
  file table, which is up to about 4 MB on a 32 GB card, so that runs in a task of its own while the page says "reading...".
- Temperature: ESP-IDF's
  [temperature sensor driver](https://docs.espressif.com/projects/esp-idf/en/v5.3.3/esp32s3/api-reference/peripherals/temp_sensor.html)
  in its -10 to 80 C range (error under 1 C). It is on only while the page is open. The driver waits for
  the sensor without a time limit, so the page first checks, for a few milliseconds, that the sensor answers.
- App sizes: the image header and its segment headers.

Others with such a page: [Batocera](https://wiki.batocera.org/menu_tree) lists disk usage, temperature and processor;
[muOS](https://muos.dev/tour/modules/muxinfo) has storage space and device details.

Seen on a PC in all four looks. In QEMU, which has no temperature sensor, the memory, card and app figures were read for
real. It works on the kit (2026-12-30).
