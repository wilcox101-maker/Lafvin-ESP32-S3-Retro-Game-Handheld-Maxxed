/*
 *  Display_rg.cpp - display class for Retro-Go (takes the place of Frodo's Display.cpp)
 *
 *  After Display.cpp of Frodo, Copyright (C) Christian Bauer, GPL v2 or later. The VIC draws colour
 *  numbers into the buffer FrodoFrameBuffer() names; the app sends finished frames to the screen.
 */

#include "sysdeps.h"

#include "Display.h"
#include "C64.h"
#include "Prefs.h"
#include "esp32_platform.h"

Display::Display(C64 * c64) : the_c64(c64) { }
Display::~Display() { }

void Display::Pause() { }
void Display::Resume() { }
void Display::NewPrefs(const Prefs *) { }
void Display::Update() { }
void Display::SetSpeedometer(int) { }

void Display::SetLEDs(int l0, int, int, int)
{
	if (l0 != led_state[0]) {
		led_state[0] = l0;
		FrodoDriveLED(l0);
	}
}

void Display::ShowNotification(std::string s)
{
	FrodoNotify(s);
}

uint8_t * Display::BitmapBase()
{
	return FrodoFrameBuffer();
}

int Display::BitmapXMod()
{
	return DISPLAY_X;
}

bool Display::NumLock()
{
	return false;
}
