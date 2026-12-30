// The kit's wiring, from LAFVIN's assembly guide: https://lafvin-retro-game-kit.readthedocs.io/en/latest/assembly.html
// The guide names GPIO8 for the amplifier's data pin; the kit's own firmware, and ours on a real kit, use GPIO3.
#pragma once

#define PIN_LCD_LIGHT 6
#define PIN_LCD_CS    7
#define PIN_LCD_DC    15
#define PIN_LCD_RESET 16
#define PIN_LCD_DATA  17
#define PIN_LCD_CLOCK 18

#define PIN_CARD_CS    1
#define PIN_CARD_CLOCK 2
#define PIN_CARD_MISO  41
#define PIN_CARD_MOSI  42

#define PIN_SOUND_BCLK 9
#define PIN_SOUND_WS   10
#define PIN_SOUND_DATA 3

#define PIN_UP     11
#define PIN_DOWN   12
#define PIN_LEFT   13
#define PIN_RIGHT  14
#define PIN_A      21
#define PIN_B      47
#define PIN_START  39
#define PIN_SELECT 40
#define PIN_MENU   5
#define PIN_OPTION 4
