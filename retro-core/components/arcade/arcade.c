// Shared parts of the arcade boards: game list, ROM loading, graphics decoding, drawing, save states.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
#include <stdio.h>
#include <string.h>
#include "arcade.h"

arc_t arc;

extern const arc_game_t *const arc_game_list[];

const arc_game_t *const *arc_games(void) { return arc_game_list; }

const arc_game_t *arc_find(const char *set)
{
    for (const arc_game_t *const *g = arc_game_list; *g; g++)
        if (!strcasecmp((*g)->set, set))
            return *g;
    return NULL;
}

const char *arc_load(const arc_game_t *game, int sample_rate, arc_loader_t loader)
{
    static char error[96];
    memset(&arc, 0, sizeof(arc));
    arc.game = game;
    arc.sample_rate = sample_rate;
    arc.palette_dirty = true;
    memcpy(arc.dip, game->board->dip_default, sizeof(arc.dip));

    for (int i = 0; i < ARC_MAX_REGIONS; i++)
    {
        // Program ROMs (the first three regions) are read all the time, graphics only while drawing
        if (game->region_size[i] && !(arc.rom[i] = arc_alloc(game->region_size[i], i < ARC_MAX_CPUS)))
            return "Not enough memory";
    }
    for (const arc_rom_t *r = game->roms; r->name; r++)
    {
        uint8_t *dst = arc.rom[r->region] + r->offset;
        if (!loader(game->set, r->name, r->crc, dst, r->size) &&
            !(game->parent && loader(game->parent, r->name, r->crc, dst, r->size)))
        {
            snprintf(error, sizeof(error), game->parent ? "%s.zip lacks %s (%s.zip may have it)" : "%s.zip lacks %s",
                     game->set, r->name, game->parent);
            return error;
        }
    }
    if (!(arc.state = arc_alloc(game->board->state_size, true)))
        return "Not enough memory";
    for (int i = 0; i < ARC_MAX_CPUS; i++)
        z80_init(&arc.cpu[i]);
    if (!game->board->init())
        return "Not enough memory";
    arc_reset();
    return NULL;
}

void arc_reset(void)
{
    for (int i = 0; i < ARC_MAX_CPUS; i++)
        z80_reset(&arc.cpu[i]);
    memset(arc.state, 0, arc.game->board->state_size);
    arc.game->board->reset();
}

// Save state: header, the CPUs' registers, the board's state
typedef struct
{
    char magic[4];
    char set[12];
    uint32_t size;
} arc_state_header_t;

size_t arc_state_size(void)
{
    return sizeof(arc_state_header_t) + sizeof(z80_regs_t) * ARC_MAX_CPUS + arc.game->board->state_size;
}

static arc_state_header_t make_header(void)
{
    arc_state_header_t h = {.magic = "ARC1", .size = arc_state_size()};
    snprintf(h.set, sizeof(h.set), "%s", arc.game->set);
    return h;
}

void arc_state_save(void *out)
{
    uint8_t *p = out;
    arc_state_header_t h = make_header();
    memcpy(p, &h, sizeof(h)), p += sizeof(h);
    for (int i = 0; i < ARC_MAX_CPUS; i++)
        memcpy(p, &arc.cpu[i].r, sizeof(z80_regs_t)), p += sizeof(z80_regs_t);
    memcpy(p, arc.state, arc.game->board->state_size);
}

bool arc_state_load(const void *in, size_t size)
{
    const uint8_t *p = in;
    arc_state_header_t h = make_header();
    if (size != h.size || memcmp(p, &h, sizeof(h)))
        return false;
    p += sizeof(h);
    for (int i = 0; i < ARC_MAX_CPUS; i++)
        memcpy(&arc.cpu[i].r, p, sizeof(z80_regs_t)), p += sizeof(z80_regs_t);
    memcpy(arc.state, p, arc.game->board->state_size);
    if (arc.game->board->restored)
        arc.game->board->restored();
    arc.palette_dirty = true;
    return true;
}

bool arc_decode_gfx(arc_gfx_t *gfx, const uint8_t *src, const arc_gfx_layout_t *l)
{
    gfx->width = l->width;
    gfx->height = l->height;
    gfx->count = l->count;
    uint8_t *p = gfx->pixels = arc_alloc(l->count * l->width * l->height, false);
    if (!p || !(gfx->plain = arc_alloc(l->count, false)))
        return false;
    for (int n = 0; n < l->count; n++)
    {
        const uint8_t *first = p;
        for (int y = 0; y < l->height; y++)
            for (int x = 0; x < l->width; x++)
            {
                uint8_t v = 0;
                for (int b = 0; b < l->planes; b++)
                {
                    uint32_t bit = n * l->step + l->plane[b] + l->x[x] + l->y[y];
                    v = (v << 1) | ((src[bit >> 3] >> (7 - (bit & 7))) & 1);
                }
                *p++ = v;
            }
        gfx->plain[n] = memcmp(first, first + 1, l->width * l->height - 1) ? 0xFF : *first;
    }
    return true;
}

// Both draw functions share the clipping; the compiler drops the unused half of the inner loop
static inline __attribute__((always_inline)) void draw(uint8_t *fb, int pitch, const arc_clip_t *clip,
                                                       const arc_gfx_t *gfx, int code, const uint8_t *pens, bool mask,
                                                       int skip, bool flipx, bool flipy, int x, int y)
{
    int w = gfx->width, h = gfx->height;
    int x0 = x < clip->x0 ? clip->x0 - x : 0, x1 = x + w - 1 > clip->x1 ? clip->x1 - x : w - 1;
    int y0 = y < clip->y0 ? clip->y0 - y : 0, y1 = y + h - 1 > clip->y1 ? clip->y1 - y : h - 1;
    if (x0 > x1 || y0 > y1)
        return;
    const uint8_t *src = gfx->pixels + (code % gfx->count) * w * h;
    for (int j = y0; j <= y1; j++)
    {
        const uint8_t *s = src + (flipy ? h - 1 - j : j) * w + (flipx ? w - 1 - x0 : x0);
        int step = flipx ? -1 : 1;
        uint8_t *d = fb + (y + j) * pitch + x + x0;
        // One loop for each kind, so that the kind is not asked again for every pixel
        if (!mask)
            for (int i = x0; i <= x1; i++, s += step)
                *d++ = pens[*s];
        else if (skip < 0)
            for (int i = x0; i <= x1; i++, s += step, d++)
            {
                uint8_t v = *s;
                if (v)
                    *d = pens[v];
            }
        else
            for (int i = x0; i <= x1; i++, s += step, d++)
            {
                uint8_t pen = pens[*s];
                if (pen != skip)
                    *d = pen;
            }
    }
}

void ARC_HOT arc_draw(uint8_t *fb, int pitch, const arc_clip_t *clip, const arc_gfx_t *gfx, int code,
                        const uint8_t *pens, bool flipx, bool flipy, int x, int y)
{
    // A whole character of 8 columns, the case of nearly every call: eight pixels a row with nothing to test
    int h = gfx->height;
    if (gfx->width == 8 && x >= clip->x0 && x + 7 <= clip->x1 && y >= clip->y0 && y + h - 1 <= clip->y1)
    {
        const uint8_t *s = gfx->pixels + (code % gfx->count) * 8 * h + (flipy ? (h - 1) * 8 : 0);
        int down = flipy ? -8 : 8;
        uint8_t *d = fb + y * pitch + x;
        if (flipx)
            for (; h--; s += down, d += pitch)
            {
                d[0] = pens[s[7]], d[1] = pens[s[6]], d[2] = pens[s[5]], d[3] = pens[s[4]];
                d[4] = pens[s[3]], d[5] = pens[s[2]], d[6] = pens[s[1]], d[7] = pens[s[0]];
            }
        else
            for (; h--; s += down, d += pitch)
            {
                d[0] = pens[s[0]], d[1] = pens[s[1]], d[2] = pens[s[2]], d[3] = pens[s[3]];
                d[4] = pens[s[4]], d[5] = pens[s[5]], d[6] = pens[s[6]], d[7] = pens[s[7]];
            }
        return;
    }
    draw(fb, pitch, clip, gfx, code, pens, false, 0, flipx, flipy, x, y);
}

void ARC_HOT arc_draw_mask(uint8_t *fb, int pitch, const arc_clip_t *clip, const arc_gfx_t *gfx, int code,
                             const uint8_t *pens, int skip, bool flipx, bool flipy, int x, int y)
{
    // Most of a layer that lies over another one is empty: no need to look at 64 pixels to draw none
    uint8_t v = gfx->plain ? gfx->plain[code % gfx->count] : 0xFF;
    if (v != 0xFF && (skip < 0 ? !v : pens[v] == skip))
        return;
    draw(fb, pitch, clip, gfx, code, pens, true, skip, flipx, flipy, x, y);
}

uint8_t arc_resistors(const int *ohms, int count, unsigned bits)
{
    float on = 0, all = 0;
    for (int i = 0; i < count; i++)
    {
        all += 1.f / ohms[i];
        if (bits & (1 << i))
            on += 1.f / ohms[i];
    }
    return 255.f * on / all + 0.5f;
}

uint32_t arc_rgb332(uint8_t v)
{
    static const int ohms[3] = {1000, 470, 220};
    return arc_resistors(ohms, 3, v & 7) << 16 | arc_resistors(ohms, 3, (v >> 3) & 7) << 8 |
           arc_resistors(ohms + 1, 2, v >> 6);
}

void ARC_HOT arc_upright(const uint8_t *raster, uint8_t *out, int out_pitch)
{
    int w = arc.game->board->width, h = arc.game->board->height;
    bool clockwise = arc.game->board->rotate == 90;
    if (arc.game->board->rotate == 0) // The monitor lies flat: nothing to turn
    {
        for (int y = 0; y < h; y++)
            memcpy(out + y * out_pitch, raster + y * w, w);
        return;
    }
    for (int y = 0; y < w; y++, out += out_pitch)
    {
        // Clockwise: the raster's left edge becomes the top, its bottom edge the left
        const uint8_t *src = clockwise ? raster + (h - 1) * w + y : raster + (w - 1 - y);
        int step = clockwise ? -w : w;
        for (int x = 0; x < h; x++, src += step)
            out[x] = *src;
    }
}
