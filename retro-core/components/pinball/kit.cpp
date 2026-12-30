#include <strings.h>
// The engine's front door for the kit and the PC test: start, one step, picture, palette (spacecadet.h).
// Takes the place of the Nintendo DS port's winmain.cpp, nds_input.cpp and ndsfb_graphics.cpp.
// Copyright (C) 2026 wilcox101-maker. Licence: MIT, as the engine (see LICENSE).
#include "pch.h"
#include "winmain.h"

#include "options.h"
#include "pb.h"
#include "pinball.h"
#include "render.h"
#include "Sound.h"
#include "surround.h"
#include "spacecadet.h"
#include "ft_text.h"

int winmain::bQuit = 0;
int winmain::activated;
int winmain::DispFrameRate = 0;
int winmain::DispGRhistory = 0;
int winmain::single_step = 0;
int winmain::last_mouse_x;
int winmain::last_mouse_y;
int winmain::mouse_down;
int winmain::no_time_loss;

std::string winmain::DatFileName;
bool winmain::ShowSpriteViewer = false;
bool winmain::LaunchBallEnabled = true;
bool winmain::HighScoresEnabled = true;
bool winmain::DemoActive = false;
std::string winmain::BasePath;
std::string winmain::FpsDetails;
double winmain::UpdateToFrameRatio;
optionsStruct& winmain::Options = options::Options;

uint32_t nds_input::Held, nds_input::Down, nds_input::Up;

#ifdef ESP_PLATFORM
#include <esp_heap_caps.h>
// The firmware keeps blocks under 32 KB in the chip's own small memory when it can. The game's pictures and sounds
// (about 4 MB, most of them small blocks) would fill it, so anything of 256 bytes or more goes to the PSRAM first.
void* operator new(size_t size)
{
	void* block = size >= 256
		? heap_caps_malloc_prefer(size, 2, MALLOC_CAP_SPIRAM, MALLOC_CAP_DEFAULT)
		: malloc(size ? size : 1);
	if (!block)
	{
		pin_fatal("Out of memory.");
		abort();
	}
	return block;
}
void* operator new[](size_t size) { return operator new(size); }
void operator delete(void* block) noexcept { free(block); }
void operator delete[](void* block) noexcept { free(block); }
void operator delete(void* block, size_t) noexcept { free(block); }
void operator delete[](void* block, size_t) noexcept { free(block); }
#endif

uint32_t pin_random_seed = 1;

void pin_sound_rate(int rate);
void pin_music_rate(int sample_rate);

static uint32_t palette[256];
// Each colour as RGB565 spread over 32 bits (green in the top half), so that one multiply weighs all three parts
static uint32_t spread[256];
// For each output column and row: the first of the two source pixels blended, and the weight (0-8) of the second
static uint16_t col_src[PIN_OUT_WIDTH], row_src[PIN_OUT_HEIGHT];
static uint8_t col_w[PIN_OUT_WIDTH], row_w[PIN_OUT_HEIGHT];
static int out_w, out_h, out_top;
// The rows above and below the game's picture, drawn once
static std::vector<uint16_t> bands;

static void scale_tables(int w, int h)
{
	// Fit the width, keep the shape, centre top to bottom
	out_w = PIN_OUT_WIDTH;
	out_h = h * PIN_OUT_WIDTH / w;
	if (out_h > PIN_OUT_HEIGHT)
		out_h = PIN_OUT_HEIGHT;
	out_top = (PIN_OUT_HEIGHT - out_h) / 2;
	for (int x = 0; x < out_w; x++)
	{
		// The centre of output pixel x, in source pixels, times 8
		int pos = ((2 * x + 1) * w * 8 / out_w - 8) / 2;
		pos = std::max(0, std::min(pos, (w - 2) * 8));
		col_src[x] = static_cast<uint16_t>(pos / 8);
		col_w[x] = static_cast<uint8_t>(pos % 8);
	}
	for (int y = 0; y < out_h; y++)
	{
		int pos = ((2 * y + 1) * h * 8 / out_h - 8) / 2;
		pos = std::max(0, std::min(pos, (h - 2) * 8));
		row_src[y] = static_cast<uint16_t>(pos / 8);
		row_w[y] = static_cast<uint8_t>(pos % 8);
	}
	bands.assign(PIN_OUT_WIDTH * (PIN_OUT_HEIGHT - out_h), 0);
	if (!surround::picture)
		return;
	auto at = bands.begin();
	for (int y = 0; y < PIN_OUT_HEIGHT; y++)
	{
		if (y >= out_top && y < out_top + out_h)
			continue;
		for (int x = 0; x < PIN_OUT_WIDTH; x++)
		{
			auto c = surround::colour((2 * x + 1) * w / (2 * out_w), (y - out_top) * h / out_h).rgba;
			int nudge = (x ^ y) & 1 ? 3 : 0;
			auto c565 = std::min(c.Red + nudge, 255) >> 3 << 11 | std::min(c.Green + nudge / 2, 255) >> 2 << 5 | std::min(c.Blue + nudge, 255) >> 3;
			*at++ = static_cast<uint16_t>(c565 << 8 | c565 >> 8);
		}
	}
}

const char* pin_init(const char* folder, int sample_rate)
{
	static std::string error;
	std::set_new_handler(winmain::memalloc_failure);
	// "folder" is the game's folder (ending in a slash) or the table file picked in it
	std::string base = folder, table;
	auto slash = base.find_last_of("/\\");
	if (slash != std::string::npos && slash + 1 < base.size())
	{
		table = base.substr(slash + 1);
		base.resize(slash + 1);
	}
	winmain::BasePath = base;
	pinball::quickFlag = 0;
	winmain::DatFileName = options::get_string("Pinball Data", pinball::get_rc_string(168, 0));
	// Full Tilt! Pinball's own Space Cadet table: picked by name, or the only table in the folder
	pb::FullTiltMode = false;
	bool cadet = strcasecmp(table.c_str(), "CADET.DAT") == 0;
	if (table.empty())
	{
		FILE* plain = fopen(pinball::make_path_name(winmain::DatFileName).c_str(), "rb");
		if (plain)
			fclose(plain);
		cadet = !plain;
	}
	pb::FullTiltTable = strcasecmp(table.c_str(), "DRAGON.DAT") == 0 ? 1 : strcasecmp(table.c_str(), "PIRATES.DAT") == 0 ? 2 : 0;
	if (cadet || pb::FullTiltTable)
	{
		winmain::DatFileName = table.empty() ? "CADET.DAT" : table;
		pb::FullTiltMode = true;
	}

	// the table's messages are read from the player's own copy of the game, next to the table file
	ft_text::unload();
	if (pb::FullTiltTable == 1)
		ft_text::load(pinball::make_path_name("DRAGON.EXE"));
	if (pb::FullTiltTable == 2)
		ft_text::load(pinball::make_path_name("PIRATES.EXE"));

	pin_sound_rate(sample_rate);
	pin_music_rate(sample_rate);
	options::init();
	Sound::Init(options::Options.SoundChannels, true);
	midi::music_init();
	if (pb::init())
	{
		error = "Could not find " + winmain::DatFileName + " in " + winmain::BasePath;
		return error.c_str();
	}
	pb::reset_table();
	pb::firsttime_setup();

	for (int i = 0; i < 256; i++)
	{
		auto c = gdrv::current_palette[i].rgba;
		palette[i] = static_cast<uint32_t>(c.Red << 16 | c.Green << 8 | c.Blue);
		uint32_t c565 = static_cast<uint32_t>((c.Red >> 3) << 11 | (c.Green >> 2) << 5 | (c.Blue >> 3));
		spread[i] = (c565 | c565 << 16) & 0x07E0F81F;
	}
	scale_tables(render::vscreen->Width, render::vscreen->Height);

	pb::replay_level(0);
	return nullptr;
}

void pin_new_game(void)
{
	winmain::new_game();
}

void pin_start(void)
{
	if (pb::game_mode == 1)
		winmain::pause();
	else
		winmain::new_game();
}

void pin_frame(uint32_t buttons, float ms)
{
	nds_input::Down = buttons & ~nds_input::Held;
	nds_input::Up = ~buttons & nds_input::Held;
	nds_input::Held = buttons;
	pb::keydown();
	pb::keyup();
	if (!winmain::single_step)
		pb::frame(ms);
}

const uint8_t* pin_picture(int* width, int* height)
{
	*width = render::vscreen->Width;
	*height = render::vscreen->Height;
	return render::vscreen->BmpBufPtr1;
}

const uint32_t* pin_palette(void)
{
	return palette;
}

void pin_scale(uint16_t* out)
{
	auto screen = render::vscreen;
	memcpy(out, bands.data(), PIN_OUT_WIDTH * out_top * 2);
	memcpy(out + PIN_OUT_WIDTH * (out_top + out_h), bands.data() + PIN_OUT_WIDTH * out_top,
	       PIN_OUT_WIDTH * (PIN_OUT_HEIGHT - out_top - out_h) * 2);
	out += PIN_OUT_WIDTH * out_top;
	for (int y = 0; y < out_h; y++)
	{
		auto row0 = screen->BmpBufPtr1 + row_src[y] * screen->Stride;
		auto row1 = row0 + screen->Stride;
		uint32_t wy = row_w[y];
		for (int x = 0; x < out_w; x++)
		{
			uint32_t sx = col_src[x], wx = col_w[x];
			// Weights are eighths each way, so the four add up to 64; the spread form has 5 spare bits per part,
			// so blend across first (sum 8), then down (sum 8), dropping 3 bits each time
			uint32_t top = (spread[row0[sx]] * (8 - wx) + spread[row0[sx + 1]] * wx) >> 3 & 0x07E0F81F;
			uint32_t low = (spread[row1[sx]] * (8 - wx) + spread[row1[sx + 1]] * wx) >> 3 & 0x07E0F81F;
			uint32_t mix = (top * (8 - wy) + low * wy) >> 3 & 0x07E0F81F;
			uint32_t c = (mix | mix >> 16) & 0xFFFF;
			*out++ = static_cast<uint16_t>(c << 8 | c >> 8);
		}
	}
}

void winmain::memalloc_failure()
{
	pin_fatal("Out of memory.");
}

void winmain::end_pause()
{
	if (single_step)
	{
		pb::pause_continue();
		no_time_loss = 1;
	}
}

void winmain::new_game()
{
	end_pause();
	pb::replay_level(0);
}

void winmain::pause()
{
	pb::pause_continue();
	no_time_loss = 1;
}

void winmain::UpdateFrameRate()
{
}

void winmain::PrintFatalError(const char* message, ...)
{
	char text[160];
	va_list args;
	va_start(args, message);
	vsnprintf(text, sizeof text, message, args);
	va_end(args);
	pin_fatal(text);
	abort();
}
