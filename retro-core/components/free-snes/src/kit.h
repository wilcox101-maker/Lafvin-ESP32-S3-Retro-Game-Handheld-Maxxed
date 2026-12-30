// Included before every file of this core (CMakeLists.txt): settings and names.
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include "names.h"
#define section(x) unused // the other project puts its fast code in sections of its own chip
#define TARGET_GNW
#define GNW_SNES_CORE
#define PPU_RGB565
#define SECOND_CORE
#define SNES_PPU_DIRECT_MATH
#define SNES_DIRECT_VIDEO
#define SNES_SPC_IDLE_SKIP 1
#define SNES_DSP_IDLE_SKIP_VOICE 1
#define SNES_PPU_OPAQUE_TILE 1
#define SNES_PPU_BLEND_LUT 1
#define SNES_PPU_VIRGIN_Z 1
#define SNES_SKIP_SPRITE_EVAL_ON_SKIP 1
#define SNES_IDLE_SKIP 1
#define SNES_SA1 1
#define IS_LITTLE_ENDIAN
