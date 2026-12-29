// Settings of the Quake engine for Retro-Go. Replaces the board_config.h of recrof/Quake-ESP32S3:
// screen, sound, card and buttons belong to Retro-Go here, so only the memory sizes are left.
// GPL-2.0-or-later
#pragma once
#define INTERNAL_FLASH_CACHE_SIZE       (1024 * 1024)   // PSRAM that stands in for the MG24's flash (skins, models)
#define EXT_CACHE_BLOCK_SIZE            8192            // PAK bytes per read from the card (power of 2)
#define EXT_CACHE_PSRAM_RESERVE         (512 * 1024)    // PSRAM left for Retro-Go's menus and screenshots
