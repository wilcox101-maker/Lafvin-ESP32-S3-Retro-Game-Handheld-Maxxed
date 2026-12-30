// The surround of the table: see surround.h. All drawn from sums; nothing in it comes from the game's own art except the
// tint, which is the table's average colour.
// Copyright (C) 2026 wilcox101-maker. Licence: MIT, as the engine (see LICENSE).
#include "pch.h"
#include "surround.h"

gdrv_bitmap8* surround::picture = nullptr;

struct edge_line
{
	float base, slope;
	float at(float y) const { return base + slope * y; }
};
static edge_line left_side, right_side;
static float tint[3];
static int screen_h;

static float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

// The straight line that lies as close as it can to the left edge without crossing it
static edge_line lean_on(const std::vector<int>& edge)
{
	edge_line best{0, 0};
	float best_sum = -1e9f;
	int h = static_cast<int>(edge.size());
	for (int s = -60; s <= 20; s++)
	{
		float slope = s / 100.0f, base = 1e9f;
		for (int y = 0; y < h; y++)
			base = std::min(base, edge[y] - slope * y);
		float sum = base + slope * h / 2;
		if (sum > best_sum)
			best_sum = sum, best = {base, slope};
	}
	return best;
}

ColorRgba surround::colour(int x, int y)
{
	float l = left_side.at(y), r = right_side.at(y);
	bool on_left = x < (l + r) / 2;
	float d = on_left ? l - x : x - r; // how far outside the table
	float down = clamp01(static_cast<float>(y) / screen_h);
	float t = 0, white = 0;
	float rail = 8 + 9 * down; // the rail's width, growing towards the player
	if (y >= screen_h && d < rail)
	{
		// The cabinet's front edge, below the game's picture
		float k = (y - screen_h) / 18.0f;
		t = 0.50f - 0.35f * k;
		white = k < 0.2f ? 0.22f : 0.06f * (1 - k);
	}
	else if (d < 0)
		t = 0.10f; // inside the cabinet, between the rails and the table's own edge
	else if (d < rail)
	{
		float k = d / rail;
		t = 0.55f - 0.30f * k;
		white = k < 0.35f ? 0.20f : 0.05f;
		if (!on_left)
			t *= 0.8f, white *= 0.8f;
	}
	else // the room, darker next to the cabinet
		t = (0.24f + 0.18f * down) * (0.2f + 0.8f * clamp01((d - rail) / 50));
	ColorRgba c{};
	uint8_t v[3];
	for (int i = 0; i < 3; i++)
		v[i] = static_cast<uint8_t>(255 * clamp01(tint[i] * t + white));
	c.rgba.Red = v[0], c.rgba.Green = v[1], c.rgba.Blue = v[2];
	return c;
}

// The palette's nearest colour, remembered for each step of 8
static uint8_t nearest(int r, int g, int b, std::vector<int16_t>& known)
{
	r = std::max(0, std::min(r, 255)) >> 3, g = std::max(0, std::min(g, 255)) >> 3, b = std::max(0, std::min(b, 255)) >> 3;
	auto& found = known[r << 10 | g << 5 | b];
	if (found < 0)
	{
		int best = 1 << 30;
		for (int i = 0; i < 256; i++)
		{
			auto c = gdrv::current_palette[i].rgba;
			int dr = c.Red - (r * 8 + 4), dg = c.Green - (g * 8 + 4), db = c.Blue - (b * 8 + 4);
			int miss = dr * dr * 2 + dg * dg * 4 + db * db;
			// 255 without depth means "nothing here" to zdrv::paint
			if (i != 255 && miss < best)
				best = miss, found = static_cast<int16_t>(i);
		}
	}
	return static_cast<uint8_t>(found);
}

void surround::draw(gdrv_bitmap8* screen, gdrv_bitmap8* table, zmap_header_type* depth)
{
	delete picture;
	picture = nullptr;
	int w = std::min(table->Width, screen->Width), h = std::min(table->Height, screen->Height);
	screen_h = screen->Height;
	picture = new gdrv_bitmap8(screen->Width, screen->Height, false);
	auto pixel = [&](int x, int y) -> uint8_t& { return table->BmpBufPtr1[y * table->Stride + x]; };
	auto mark = [&](int x, int y) -> uint8_t& { return picture->BmpBufPtr1[y * picture->Stride + x]; };
	memset(picture->BmpBufPtr1, 0, picture->Stride * picture->Height);

	// What is outside the table: empty places that hang together with the picture's left or right edge
	std::vector<std::pair<int16_t, int16_t>> todo;
	auto visit = [&](int x, int y)
	{
		if (x >= 0 && y >= 0 && x < w && y < h && !mark(x, y) && !pixel(x, y) &&
			depth->ZPtr1[y * depth->Stride + x] == 0xFFFF)
			mark(x, y) = 1, todo.push_back({static_cast<int16_t>(x), static_cast<int16_t>(y)});
	};
	for (int y = 0; y < h; y++)
		visit(0, y), visit(w - 1, y);
	while (!todo.empty())
	{
		auto at = todo.back();
		todo.pop_back();
		visit(at.first - 1, at.second), visit(at.first + 1, at.second);
		visit(at.first, at.second - 1), visit(at.first, at.second + 1);
	}

	// The table's two sides and its average colour
	std::vector<int> left(h, w), right(h, w);
	float sum[3] = {1, 1, 1};
	for (int y = 0; y < h; y++)
		for (int x = 0; x < w; x++)
			if (!mark(x, y))
			{
				left[y] = std::min(left[y], x);
				right[y] = std::min(right[y], -x);
				auto c = gdrv::current_palette[pixel(x, y)].rgba;
				sum[0] += c.Red, sum[1] += c.Green, sum[2] += c.Blue;
			}
	left_side = lean_on(left);
	right_side = lean_on(right);
	right_side = {-right_side.base, -right_side.slope};
	float most = std::max(sum[0], std::max(sum[1], sum[2])), least = std::min(sum[0], std::min(sum[1], sum[2]));
	for (int i = 0; i < 3; i++)
		tint[i] = 0.35f + 0.65f * (sum[i] - least) / (most - least + 1), tint[i] *= 0.8f;

	// The panel's box on the screen: the surround stays out of it
	int x0 = screen->Width, x1 = -1, y0 = screen->Height, y1 = -1;
	for (int y = 0; y < screen->Height; y++)
		for (int x = 0; x < screen->Width; x++)
			if (screen->BmpBufPtr1[y * screen->Stride + x])
				x0 = std::min(x0, x), x1 = std::max(x1, x), y0 = std::min(y0, y), y1 = std::max(y1, y);

	std::vector<int16_t> known(32 * 32 * 32, -1);
	// Few of the palette's colours are this dim, so what one dot gets wrong is passed on to its neighbours
	std::vector<int16_t> owed((screen->Width + 2) * 3), next(owed.size());
	for (int y = 0; y < screen->Height; y++)
	{
		owed.swap(next);
		std::fill(next.begin(), next.end(), 0);
		for (int x = 0; x < screen->Width; x++)
		{
			bool panel = x >= x0 && x <= x1 && y >= y0 && y <= y1;
			bool outside = !panel && (x >= w || y >= h || mark(x, y));
			// The panel is kept too: a loaded game is drawn again from this picture
			mark(x, y) = panel ? screen->BmpBufPtr1[y * screen->Stride + x] : 0;
			if (!outside)
				continue;
			auto c = colour(x, y).rgba;
			auto here = &owed[(x + 1) * 3], below = &next[(x + 1) * 3];
			int want[3] = {c.Red + here[0] / 16, c.Green + here[1] / 16, c.Blue + here[2] / 16};
			uint8_t best = nearest(want[0], want[1], want[2], known);
			auto got = gdrv::current_palette[best].rgba;
			int miss[3] = {want[0] - got.Red, want[1] - got.Green, want[2] - got.Blue};
			for (int i = 0; i < 3; i++)
			{
				here[i + 3] += miss[i] * 7;
				below[i - 3] += miss[i] * 3, below[i] += miss[i] * 5, below[i + 3] += miss[i];
			}
			mark(x, y) = best;
			screen->BmpBufPtr1[y * screen->Stride + x] = best;
			if (x < w && y < h)
				pixel(x, y) = best;
		}
	}
}
