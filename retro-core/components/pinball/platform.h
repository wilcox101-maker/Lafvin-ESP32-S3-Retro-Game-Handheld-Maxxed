// What the pinball engine needs from the machine it runs on (kit: main_pinball.c, PC test: tools/tests/pinball).
// Copyright (C) 2026 wilcox101-maker. Licence: MIT, as the engine (see LICENSE).
#pragma once
#include <stdint.h>

// The engine came by way of the Nintendo DS port, which uses these short type names and 20.12 fixed point
typedef int16_t s16;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint8_t u8;
typedef int32_t s32;
#define inttof32(n) ((n) * (1 << 12))
#define f32toint(n) ((n) / (1 << 12))
static inline int32_t divf32(int32_t a, int32_t b) { return (int32_t)(((int64_t)a << 12) / b); }

// The DS port halves every picture on a DS and keeps full size on a DSi. The kit has the memory for full size.
namespace dsi { static inline bool isDSi() { return true; } }

// Buttons held this frame, set by pin_frame()
enum { PIN_LEFT = 1, PIN_RIGHT = 2, PIN_PLUNGER = 4, PIN_NUDGE_LEFT = 8, PIN_NUDGE_RIGHT = 16, PIN_NUDGE_UP = 32 };
class nds_input
{
public:
	static uint32_t Held, Down, Up;
	static bool LaunchBallDown() { return Down & PIN_PLUNGER; }
	static bool LaunchBallUp() { return Up & PIN_PLUNGER; }
	static bool MoveLeftPaddleDown() { return Down & PIN_LEFT; }
	static bool MoveLeftPaddleUp() { return Up & PIN_LEFT; }
	static bool MoveRightPaddleDown() { return Down & PIN_RIGHT; }
	static bool MoveRightPaddleUp() { return Up & PIN_RIGHT; }
	static bool NudgeLeftDown() { return Down & PIN_NUDGE_LEFT; }
	static bool NudgeLeftUp() { return Up & PIN_NUDGE_LEFT; }
	static bool NudgeRightDown() { return Down & PIN_NUDGE_RIGHT; }
	static bool NudgeRightUp() { return Up & PIN_NUDGE_RIGHT; }
	static bool NudgeUpDown() { return Down & PIN_NUDGE_UP; }
	static bool NudgeUpUp() { return Up & PIN_NUDGE_UP; }
	static bool SkipError() { return true; }
};

// Music: music.cpp plays the game's PINBALL.MID with its own small synthesizer
class midi
{
public:
	static int play_pb_theme();
	static int play_track(int number, bool replay);
	static int music_stop();
	static int music_init();
	static void music_shutdown();
};
