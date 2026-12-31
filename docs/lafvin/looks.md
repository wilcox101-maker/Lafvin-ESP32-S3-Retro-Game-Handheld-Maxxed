# Looks, screen saver and Shut down

The pictures here come from the launcher running on a PC, with made-up game names. On the kit, the owner has seen
all four looks, their screen savers and Shut down work (2026-12-29).

## Looks

Options > Theme steps through four looks with left and right. The choice covers every menu, in games too.

| Look | What it is |
|---|---|
| Classic | Retro-Go's own launcher. Only this look uses themes from the card: press A on Theme to pick one from `retro-go/themes` |
| Side wheel | The default. Titles on the left, one large cover on the right |
| Terminal | An eight-colour text screen. It shows no covers |
| Neon grid | An 80s sunset over a grid floor |

**Neon grid**, and the Options box in the same colours:

![Neon grid](images/neon-grid.png)

**Side wheel** (the cover is a made-up one):

![Side wheel](images/side-wheel.png)

**Terminal**:

![Terminal](images/terminal.png)

## Systems in groups

The systems page lists ten groups on the left and the chosen group's systems on the right. It opens at power-on, and
with B from a game list. After a game the launcher still returns to the list. Options > Launcher options > Start screen
sets it to always (Carousel) or never (Browser) open first.

| Group | What is in it |
|---|---|
| My games | Favorites, Recently played |
| Nintendo | NES, Super Nintendo, Game Boy, Game Boy Color, Game Boy Advance, Game & Watch |
| Sega | Master System, Game Gear, Mega Drive |
| Others | ColecoVision, PC Engine, Lynx, PICO-8 |
| Arcade | Arcade |
| Pinball | Pinball (Space Cadet, Full Tilt), Ultimate Pinball |
| Computers | Commodore 64, MSX, ZX Spectrum, VIC-20 |
| Ports | DOOM, Quake, Tyrian |
| Media | Music |
| Apps | Apps ([extra apps from outside the firmware](apps.md)) |

- UP and DOWN choose a group, A or RIGHT goes to its systems, A opens one, B or LEFT goes back. A group with one
  system, such as Arcade or Apps, opens at once.
- SELECT and START still step through every system, now in the order above.
- Classic keeps its carousel, with the group's name above the system: UP and DOWN go to the next group, LEFT and RIGHT
  to the next system.
- A system hidden with Hide tabs is not listed, and a group with nothing to show is not either.

The table is `tab_groups` in `launcher/main/gui.c`; a tab that isn't in it goes to Others. Batocera's EmulationStation
does the same job with a [manufacturer bar on B](https://wiki.batocera.org/emulationstation_overview). Seen on a PC only,
not yet on the kit.

![The systems page in Side wheel, Terminal and Neon grid](images/systems-page.png)

## System names in full

Every place that names a system uses its full name: the header in all four looks, the menu inside a game, Hide tabs and
the "Scanning" message. A long name breaks at its spaces or takes a smaller font instead of being cut. Favorites and
Recently played show the full name of the chosen game's system in the header, and only game titles in the list. All
names come from one list, `rg_emu_get_system_name()` in `rg_system.c`. Seen on a PC only, not yet on the kit.

![Before and after in Classic, Side wheel, Terminal and Neon grid](images/full-names.png)

![In-game menu, Hide tabs and Favorites](images/full-names-menus.png)

## System icons

Game Boy Advance, Arcade and Pinball have icons of their own, drawn for this firmware by `tools/lafvin/make_icons.py`.
The open system's icon shows in all four looks. They have not been seen on the kit yet.

![The three icons](images/console-icons-large.png)

![The icons in Classic, Side wheel, Terminal and Neon grid](images/console-icons.png)

## Switching on

The name shows for 3.5 seconds in the chosen look, just for fun. Any button skips it and does nothing else. Launcher
options > Boot screen sets the time from Off to 10.0 seconds, in steps of half a second. Then the
launcher opens at the top of the systems page. That is only for switching on and RESET: after a game its list opens as
before, and waking from sleep has no boot screen. (Espressif's `reset_reason.c` reports RESET and power the same way.) A
game that was running when the power went still starts again by itself; Launcher options > Startup app changes that.
Other systems do it alike: Batocera shows its splash at boot only and can be told to leave it out.
Seen on a PC only, not yet on the kit.

![The boot screen in Classic, Side wheel, Terminal and Neon grid](images/boot-screens.png)

## Screen saver

After two idle minutes the game list gives way to a screen saver in the same look. Any button ends it and does nothing
else. Options > Launcher options > Screen saver sets it to off, 1, 2, 5 or 10 minutes.

![Two moments of the saver, then the list it returns to: Neon grid, Terminal, Side wheel](images/screen-savers.png)

## Shut down

MENU > Shut down in the launcher, or Save & Shut down in a game. It saves settings, closes every file, releases the
card, and then shows an old television being switched off: static, a line, a dot. After that it says that it is safe to
switch off. The card is closed before the show begins, so pulling the plug early does no harm. Only RESET or power starts
the console again.
