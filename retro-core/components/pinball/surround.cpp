// The surround of the table: see surround.h. All drawn from sums; nothing in it comes from the game's own art.
// Copyright (C) 2026 wilcox101-maker. Licence: MIT, as the engine (see LICENSE).
#include "pch.h"
#include "surround.h"
#include <array>
#include "GroupData.h"
#include "pb.h"

gdrv_bitmap8* surround::picture = nullptr;

struct edge_line
{
	float base, slope;
	float at(float y) const { return base + slope * y; }
};
static edge_line left_side, right_side;
// Brown wood, and the light on its edges. (The first version took the table's average colour: dark red on Dragon's
// Keep, purple on Space Cadet. On the kit that did not look like wood.)
static const float wood[3] = {0.80f, 0.47f, 0.20f}, shine[3] = {1.0f, 0.82f, 0.58f};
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
		v[i] = static_cast<uint8_t>(255 * clamp01(wood[i] * t + shine[i] * white));
	c.rgba.Red = v[0], c.rgba.Green = v[1], c.rgba.Blue = v[2];
	return c;
}

// The palette entries that none of the table's pictures use. There are always some: Windows keeps 1-9 and 246-254 for
// itself, so the game's artists had to leave them alone.
static std::vector<uint8_t> free_colours()
{
	bool used[256]{};
	used[0] = used[255] = true; // black, and "nothing here"
	for (const auto group : pb::record_table->Groups)
		for (int i = 0; i <= 2; i++)
		{
			auto bmp = group->GetBitmap(i);
			if (!bmp || bmp->BitmapType == BitmapTypes::None)
				continue;
			for (int y = 0; y < bmp->Height; y++)
				for (int x = 0; x < bmp->Width; x++)
					used[bmp->BmpBufPtr1[y * bmp->Stride + x]] = true;
		}
	std::vector<uint8_t> found;
	for (int i = 0; i < 256; i++)
		if (!used[i])
			found.push_back(static_cast<uint8_t>(i));
	return found;
}

static int brightness(ColorRgba c) { return c.rgba.Red * 2 + c.rgba.Green * 4 + c.rgba.Blue; }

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

	// The table's two sides
	std::vector<int> left(h, w), right(h, w);
	for (int y = 0; y < h; y++)
		for (int x = 0; x < w; x++)
			if (!mark(x, y))
				left[y] = std::min(left[y], x), right[y] = std::min(right[y], -x);
	left_side = lean_on(left);
	right_side = lean_on(right);
	right_side = {-right_side.base, -right_side.slope};

	// The panel's box on the screen: the surround stays out of it
	int x0 = screen->Width, x1 = -1, y0 = screen->Height, y1 = -1;
	for (int y = 0; y < screen->Height; y++)
		for (int x = 0; x < screen->Width; x++)
			if (screen->BmpBufPtr1[y * screen->Stride + x])
				x0 = std::min(x0, x), x1 = std::max(x1, x), y0 = std::min(y0, y), y1 = std::max(y1, y);

	// The game's own colours hold hardly any dim browns, so the entries it leaves free become shades of the wood: the
	// surround's brightness cut into equal steps, each the average of what falls in it
	auto shades = free_colours();
	int steps = static_cast<int>(shades.size());
	if (!steps)
		return;
	auto outside_at = [&](int x, int y)
	{
		return !(x >= x0 && x <= x1 && y >= y0 && y <= y1) && (x >= w || y >= h || mark(x, y));
	};
	// Every third dot of every third row is plenty for this
	int least = 1 << 30, most = 0;
	for (int y = 0; y < screen->Height; y += 3)
		for (int x = 0; x < screen->Width; x += 3)
			if (outside_at(x, y))
			{
				int b = brightness(colour(x, y));
				least = std::min(least, b), most = std::max(most, b);
			}
	auto step_of = [&](int b) { return clamp01(static_cast<float>(b - least) / (most - least + 1)) * steps; };
	std::vector<std::array<int, 4>> sums(steps);
	for (int y = 0; y < screen->Height; y += 3)
		for (int x = 0; x < screen->Width; x += 3)
			if (outside_at(x, y))
			{
				auto c = colour(x, y);
				auto& s = sums[std::min(static_cast<int>(step_of(brightness(c))), steps - 1)];
				s[0] += c.rgba.Red, s[1] += c.rgba.Green, s[2] += c.rgba.Blue, s[3]++;
			}
	for (int i = 0; i < steps; i++)
	{
		auto& c = gdrv::current_palette[shades[i]];
		int n = std::max(sums[i][3], 1);
		c.rgba.Red = static_cast<uint8_t>(sums[i][0] / n), c.rgba.Green = static_cast<uint8_t>(sums[i][1] / n);
		c.rgba.Blue = static_cast<uint8_t>(sums[i][2] / n), c.rgba.Alpha = 0xFF;
		gdrv::opaque[shades[i]] = true;
	}
	auto nearest = [&](const int* want)
	{
		int best = 1 << 30;
		uint8_t found = shades[0];
		for (int i = 0; i < steps; i++)
		{
			auto c = gdrv::current_palette[shades[i]].rgba;
			int dr = c.Red - want[0], dg = c.Green - want[1], db = c.Blue - want[2];
			int miss = dr * dr * 2 + dg * dg * 4 + db * db;
			if (sums[i][3] && miss < best)
				best = miss, found = shades[i];
		}
		return found;
	};
	// What one dot gets wrong is passed on to its neighbours, so that the steps do not show
	std::vector<int16_t> owed((screen->Width + 2) * 3), next(owed.size());
	for (int y = 0; y < screen->Height; y++)
	{
		owed.swap(next);
		std::fill(next.begin(), next.end(), 0);
		for (int x = 0; x < screen->Width; x++)
		{
			bool panel = x >= x0 && x <= x1 && y >= y0 && y <= y1;
			bool outside = outside_at(x, y);
			// The panel is kept too: a loaded game is drawn again from this picture
			mark(x, y) = panel ? screen->BmpBufPtr1[y * screen->Stride + x] : 0;
			if (!outside)
				continue;
			auto c = colour(x, y).rgba;
			auto here = &owed[(x + 1) * 3], below = &next[(x + 1) * 3];
			int want[3] = {c.Red + here[0] / 16, c.Green + here[1] / 16, c.Blue + here[2] / 16};
			uint8_t best = nearest(want);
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
