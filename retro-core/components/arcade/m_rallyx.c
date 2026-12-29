// Namco Rally-X board: Rally-X and New Rally-X. One Z80, Namco's three-voice sound, a playfield that scrolls
// both ways beside a fixed radar column, and small "dots" for the radar blips.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
// Board facts: MAME src/mame/namco/rallyx.cpp and rallyx_v.cpp (BSD-3-Clause, Nicola Salmoria); how a flipped
// tilemap is placed: src/emu/tilemap.cpp (BSD-3-Clause, Aaron Giles).
// Not here: the crash sound. The board makes it with a circuit of its own, and MAME plays a recording instead.
//
// Konami built four games on the same video board, with their own sound board in place of Namco's: the one from
// Time Pilot (a second Z80 and two AY-3-8910s; MAME src/mame/shared/timeplt_a.cpp, Nicola Salmoria). Jungler and
// Tactician show the whole picture, Loco-Motion and Commando (Sega) hide the last four columns. The monitor
// stands on its side in all four, there are stars behind the picture, and the interrupt is the NMI.
#include <string.h>
#include "arcade.h"

enum { R_CPU, R_SOUND_CPU, R_GFX = 3, R_DOTS, R_PROM, R_SOUND };
enum { V_RALLYX, V_NRALLYX, V_JUNGLER, V_LOCOMOTN, V_TACTCIAN, V_COMMSEGA };

#define W 288 // What the board draws; Loco-Motion and Commando show the first 256 of it
#define H 224
#define SOUND_CLOCK 1789772 // 14.31818 MHz / 8, for the sound CPU and both sound chips
#define TIMER_LOOP  5120    // Sound CPU cycles in one round of the note timer
#define STARS       1000

typedef struct
{
    uint8_t vram[0x1000], ram[0x800]; // vram: radar codes, playfield codes, radar colours, playfield colours
    uint8_t dot_attr[16];
    uint8_t scroll_x, scroll_y, latch;
    wsg_t wsg;
} state_t;

typedef struct // The Konami games: the same, and the sound board
{
    state_t base;
    uint8_t sound_ram[0x400], command, nmi_line;
    uint32_t sound_frac, sound_total; // Cycles handed to the sound CPU: fraction of the current line; place in the timer
    ay_t ay[2];
} kstate_t;

#define S     ((state_t *)arc.state)
#define K     ((kstate_t *)arc.state)
#define CPU   (&arc.cpu[0])
#define SOUND (&arc.cpu[1])

static arc_gfx_t tiles, sprites;
static uint8_t lut[256];
static int variant, width, first_sprite;
static bool konami;
static struct { uint16_t x; uint8_t y, colour; } *stars;
static int star_count;
static uint8_t *above; // For each pixel of the picture: 1 a tile that covers sprites, 2 a sprite
static uint32_t pressed;

static uint8_t rd(uint16_t a)
{
    uint8_t v = 0xFF;
    switch (a)
    {
    case 0xA000:
        if (pressed & ARC_FIRE) v &= ~0x02;
        if (pressed & ARC_LEFT) v &= ~0x04;
        if (pressed & ARC_RIGHT) v &= ~0x08;
        if (pressed & ARC_DOWN) v &= ~0x10;
        if (pressed & ARC_UP) v &= ~0x20;
        if (pressed & ARC_START) v &= ~0x40;
        if ((pressed & ARC_COIN) && (S->latch & 0x40)) v &= ~0x80; // The coin slot is shut until the game opens it
        return v;
    case 0xA080:
        if (pressed & ARC_START2) v &= ~0x40;
        return v; // Bit 0 high: upright cabinet
    case 0xA100:
        return arc.dip[0];
    }
    return 0;
}

static void wr(uint16_t a, uint8_t d)
{
    if ((a & 0xFFF0) == 0xA000)
        S->dot_attr[a & 15] = d;
    else if ((a & 0xFFE0) == 0xA100)
        wsg_write(&S->wsg, a & 0x1F, d);
    else if (a == 0xA130)
        S->scroll_x = d;
    else if (a == 0xA140)
        S->scroll_y = d;
    else if ((a & 0xFFF8) == 0xA180) // 0 crash sound, 1 interrupt on, 2 sound on (not wired up in New Rally-X), 3 flip
    {
        int bit = 1 << (a & 7);
        S->latch = (d & 1) ? S->latch | bit : S->latch & ~bit;
        if (bit == 2 && !(d & 1))
            z80_irq(CPU, false);
    }
}

static void out(uint16_t port, uint8_t d)
{
    if ((port & 0xFF) == 0)
        CPU->r.irq_vector = d;
}

// ---- The Konami games ----

static uint8_t rd_konami(uint16_t a)
{
    uint8_t v = 0xFF;
    switch (a)
    {
    case 0xA000:
        if ((pressed & ARC_FIRE2) && variant == V_TACTCIAN) v &= ~0x02;
        if (pressed & (variant == V_COMMSEGA ? ARC_FIRE2 : ARC_FIRE)) v &= ~0x08;
        if (pressed & ARC_LEFT) v &= ~0x10;
        if (pressed & ARC_RIGHT) v &= ~0x20;
        if (pressed & ARC_COIN) v &= ~0x80;
        return v;
    case 0xA080:
        if (pressed & ARC_UP) v &= ~0x01;
        if (pressed & ARC_START2) v &= ~0x40;
        if (pressed & ARC_START) v &= ~0x80;
        return v;
    case 0xA100: // The switches on the sound board, with "down" on the top bit
        v = arc.dip[0] | 0x80;
        if (pressed & ARC_DOWN) v &= ~0x80;
        if (variant == V_COMMSEGA)
            v = (pressed & ARC_FIRE) ? v & ~0x40 : v | 0x40;
        return v;
    case 0xA180:
        return arc.dip[1];
    }
    return 0;
}

static void wr_konami(uint16_t a, uint8_t d)
{
    if (a == 0xA100)
        K->command = d;
    else if (a == 0xA130)
        S->scroll_x = d;
    else if (a == 0xA140)
        S->scroll_y = d;
    else if ((a & 0xFFF8) == 0xA180) // 0 interrupt the sound CPU, 1 interrupt on, 2 mute, 3 flip, 7 stars
    {
        int bit = 1 << (a & 7);
        if (bit == 1 && (d & 1) && !(S->latch & 1)) // A flip-flop, cleared when the sound CPU takes the interrupt
            z80_irq_hold(SOUND);
        if (bit == 2 && !(d & 1))
            K->nmi_line = 0;
        S->latch = (d & 1) ? S->latch | bit : S->latch & ~bit;
    }
    else if ((a & 0xFF00) == 0xA000 && a != 0xA080)
        S->dot_attr[a & 15] = d;
}

// A chain of counters from the sound CPU's clock: divide by 512, then by ten in the uneven way a 74LS90 counts.
// The sound program times its notes with it.
static uint8_t sound_timer(void)
{
    static const uint8_t steps[10] = {0x00, 0x10, 0x20, 0x30, 0x40, 0x90, 0xA0, 0xB0, 0xA0, 0xD0};
    return steps[(K->sound_total + TIMER_LOOP * 16 - SOUND->r.cycles) % TIMER_LOOP / 512];
}

static uint8_t sound_rd(uint16_t a)
{
    if ((a & 0xD000) != 0x4000) // 4000 and 6000: the chips' data
        return 0xFF;
    int chip = a >> 13 & 1, reg = K->ay[chip].latch;
    if (reg > 15)
        return 0xFF;
    if (chip == 0 && reg == 14)
        return K->command;
    if (chip == 0 && reg == 15)
        return sound_timer();
    return K->ay[chip].regs[reg];
}

static void sound_wr(uint16_t a, uint8_t d)
{
    if (a < 0x4000 || a >= 0x8000) // 3000-3FFF: the address itself sets the output filters, which are not here
        return;
    ay_t *ay = &K->ay[a >> 13 & 1];
    if (a & 0x1000)
        ay->latch = d;
    else if (ay->latch < 16)
        ay_write(ay, d);
}

static void map(void)
{
    z80_map(CPU, 0x8000, 0x8FFF, S->vram, S->vram);
    z80_map(CPU, 0x9800, 0x9FFF, S->ram, S->ram);
    if (!konami)
    {
        CPU->read = rd, CPU->write = wr, CPU->out = out;
        z80_map(CPU, 0x0000, 0x3FFF, arc.rom[R_CPU], NULL);
        return;
    }
    CPU->read = rd_konami, CPU->write = wr_konami;
    z80_map(CPU, 0x0000, 0x7FFF, arc.rom[R_CPU], NULL);
    SOUND->read = sound_rd, SOUND->write = sound_wr;
    z80_map(SOUND, 0x0000, 0x1FFF, arc.rom[R_SOUND_CPU], NULL);
    for (int a = 0x2000; a < 0x3000; a += 0x400)
        z80_map(SOUND, a, a + 0x3FF, K->sound_ram, K->sound_ram);
}

// The star generator: a shift register clocked once a pixel. A star shows where its top bits read a set pattern.
static bool make_stars(void)
{
    stars = arc_alloc(STARS * sizeof(*stars), false);
    if (!stars)
        return false;
    uint32_t generator = 0;
    star_count = 0;
    for (int y = 0; y < 256; y++)
        for (int x = 0; x < 288; x++)
        {
            generator <<= 1;
            if (((~generator >> 17) ^ (generator >> 5)) & 1)
                generator |= 1;
            int colour = ~(generator >> 8) & 0x3F;
            if ((~generator >> 16 & 1) && (generator & 0xFE) == 0xFE && colour && star_count < STARS)
                stars[star_count].x = x, stars[star_count].y = y, stars[star_count++].colour = colour;
        }
    return true;
}

static bool init(void)
{
    static const arc_gfx_layout_t tile_layout = {
        8, 8, 2, 256, {0, 4}, {64, 65, 66, 67, 0, 1, 2, 3}, {0, 8, 16, 24, 32, 40, 48, 56}, 128};
    static const arc_gfx_layout_t sprite_layout = {
        16, 16, 2, 64, {0, 4},
        {64, 65, 66, 67, 128, 129, 130, 131, 192, 193, 194, 195, 0, 1, 2, 3},
        {0, 8, 16, 24, 32, 40, 48, 56, 256, 264, 272, 280, 288, 296, 304, 312}, 512};
    // Konami's: the two bit planes the other way round; the sprite's columns in another order; more of both in
    // the three later games
    static const arc_gfx_layout_t k_tile_layout = {
        8, 8, 2, 256, {4, 0}, {64, 65, 66, 67, 0, 1, 2, 3}, {0, 8, 16, 24, 32, 40, 48, 56}, 128};
    static const arc_gfx_layout_t k_sprite_layout = {
        16, 16, 2, 64, {4, 0},
        {64, 65, 66, 67, 0, 1, 2, 3, 192, 193, 194, 195, 128, 129, 130, 131},
        {0, 8, 16, 24, 32, 40, 48, 56, 256, 264, 272, 280, 288, 296, 304, 312}, 512};
    static const int rg[3] = {1000, 470, 220};
    uint8_t *rom = arc.rom[R_CPU];
    variant = arc.game->variant;
    konami = variant >= V_JUNGLER;
    width = (variant == V_LOCOMOTN || variant == V_COMMSEGA) ? 256 : W;
    first_sprite = variant == V_COMMSEGA ? 0 : 0x14; // Commando uses the whole list
    if (konami)
    {
        arc_gfx_layout_t t = k_tile_layout, sp = k_sprite_layout;
        if (variant != V_JUNGLER)
            t.count = 512, sp.count = 128;
        above = arc_alloc(W * H, false);
        if (!above || !make_stars() || !arc_decode_gfx(&tiles, arc.rom[R_GFX], &t) || !arc_decode_gfx(&sprites, arc.rom[R_GFX], &sp))
            return false;
        // The colour resistors work against 1k to ground here, so nothing reaches full brightness; the stars have
        // their own two resistors a gun (150 and 100 ohms) and 64 colours
        static const float mho[3] = {1 / 1000.f, 1 / 470.f, 1 / 220.f};
        for (int i = 0; i < 32; i++)
        {
            uint8_t v = arc.rom[R_PROM][i];
            float r = 0, g = 0, b = 0, all = mho[0] + mho[1] + mho[2] + 1 / 1000.f;
            for (int bit = 0; bit < 3; bit++)
            {
                if (v >> bit & 1) r += mho[bit] / all;
                if (v >> (bit + 3) & 1) g += mho[bit] / all;
                if (bit && (v >> (bit + 5) & 1)) b += mho[bit] / (all - mho[0]);
            }
            arc.palette[i] = (uint32_t)(r * 255 + 0.5f) << 16 | (uint32_t)(g * 255 + 0.5f) << 8 | (uint32_t)(b * 255 + 0.5f);
        }
        for (int i = 0; i < 64; i++)
        {
            static const uint8_t level[4] = {0, 102, 153, 255};
            arc.palette[32 + i] = level[i & 3] << 16 | level[i >> 2 & 3] << 8 | level[i >> 4 & 3];
        }
        for (int i = 0; i < 256; i++)
            lut[i] = arc.rom[R_PROM][0x20 + i] & 0x0F;
        arc.palette_dirty = true;
        map();
        return true;
    }
    if (variant == V_NRALLYX)
    {
        // New Rally-X's four program ROMs each hold two halves that sit 4 KB apart. The files are read in behind
        // the program's own space and the halves copied to where the Z80 finds them.
        static const uint8_t place[4][2] = {{0x00, 0x10}, {0x08, 0x18}, {0x20, 0x30}, {0x28, 0x38}};
        for (int file = 0; file < 4; file++)
            for (int half = 0; half < 2; half++)
                memcpy(rom + place[file][half] * 0x100, rom + 0x4000 + file * 0x1000 + half * 0x800, 0x800);
    }
    above = arc_alloc(W * H, false);
    if (!above || !arc_decode_gfx(&tiles, arc.rom[R_GFX], &tile_layout) ||
        !arc_decode_gfx(&sprites, arc.rom[R_GFX], &sprite_layout))
        return false;
    for (int i = 0; i < 32; i++)
    {
        // As Pac-Man's, but blue has 1k to ground as well, so it never reaches full brightness
        uint8_t v = arc.rom[R_PROM][i];
        float blue = ((v & 0x40 ? 1 / 470.f : 0) + (v & 0x80 ? 1 / 220.f : 0)) / (1 / 470.f + 1 / 220.f + 1 / 1000.f);
        arc.palette[i] = arc_resistors(rg, 3, v & 7) << 16 | arc_resistors(rg, 3, (v >> 3) & 7) << 8 |
                         (uint8_t)(255 * blue + 0.5f);
    }
    for (int i = 0; i < 256; i++)
        lut[i] = arc.rom[R_PROM][0x20 + i] & 0x0F;
    map();
    return true;
}

static void reset(void)
{
    if (konami)
        ay_reset(&K->ay[0]), ay_reset(&K->ay[1]);
    else
        S->wsg.enable = 1;
}

// 18.432 MHz / 6 = 3.072 MHz, 264 lines of 192 cycles. The interrupt comes as the beam leaves the picture and
// stays until the program switches it off.
static void ARC_HOT frame(uint32_t buttons)
{
    pressed = buttons;
    if (!konami)
    {
        if (S->latch & 0x02)
            z80_irq(CPU, true);
        z80_run(CPU, 264 * 192);
        return;
    }
    kstate_t *k = K;
    if ((S->latch & 0x02) && !k->nmi_line) // The line stays up until the program takes it down
        k->nmi_line = 1, z80_nmi(CPU);
    for (int line = 0; line < 264; line++)
    {
        z80_run(CPU, 192);
        k->sound_frac += (uint32_t)(65536.0 * SOUND_CLOCK / 60.606 / 264);
        int n = k->sound_frac >> 16;
        k->sound_frac &= 0xFFFF;
        k->sound_total = (k->sound_total + n) % TIMER_LOOP;
        z80_run(SOUND, n);
    }
}

// One 8x8 character at every place it shows inside the clip; one whose colour has bit 5 set covers sprites
static void ARC_HOT tile(uint8_t *fb, int pitch, const arc_clip_t *clip, const state_t *s, int at, bool flip, int x, int y)
{
    uint8_t attr = s->vram[at + 0x800];
    if (variant >= V_LOCOMOTN) // 512 characters: one more bit from the colour byte, and one flip bit for both ways
    {
        int code = (s->vram[at] & 0x7F) | (attr & 0x40) << 1 | (s->vram[at] & 0x80) << 1;
        arc_draw(fb, pitch, clip, &tiles, code, lut + (attr & 0x3F) * 4, !!(attr & 0x80) ^ flip, !!(attr & 0x80) ^ flip, x, y);
    }
    else
        arc_draw(fb, pitch, clip, &tiles, s->vram[at], lut + (attr & 0x3F) * 4, !(attr & 0x40) ^ flip, !!(attr & 0x80) ^ flip, x, y);
    if (!(attr & 0x20) || variant == V_JUNGLER) // Jungler has no characters in front of sprites
        return;
    int x0 = x < clip->x0 ? clip->x0 : x, x1 = x + 7 > clip->x1 ? clip->x1 : x + 7;
    for (int row = y < 0 ? 0 : y; row <= y + 7 && row < H; row++)
        if (x0 <= x1)
            memset(above + row * W + x0, 1, x1 - x0 + 1);
}

// The radar blips: 4x4 shapes from a PROM. Colour 3 is see-through.
static void ARC_HOT dots(uint8_t *fb, int pitch, const state_t *s, bool second)
{
    for (int offs = first_sprite; offs < 0x20; offs++)
    {
        uint8_t attr = s->dot_attr[offs & 15];
        int x = s->vram[0x20 + offs] + ((~attr & 1) << 8) - ((s->latch & 0x08) ? 3 : 0), y = 253 - s->vram[0x820 + offs] - 16;
        const uint8_t *shape = arc.rom[R_DOTS] + (((attr & 0x0E) >> 1) ^ 7) * 16;
        if (konami) // The ninth bit of x and the shape sit elsewhere in the byte; no shift when flipped
        {
            x = s->vram[0x20 + offs] + ((~attr & 8) << 5), y -= variant != V_JUNGLER;
            shape = arc.rom[R_DOTS] + ((attr & 7) ^ 7) * 16;
        }
        for (int row = 0; row < 4; row++)
            for (int col = 0; col < 4; col++)
            {
                int px = x + col, py = y + row, v = shape[row * 4 + col] & 3;
                if (v == 3 || px < 0 || px >= width || py < 0 || py >= H)
                    continue;
                uint8_t *p = fb + py * pitch + px;
                if (!second)
                    *p = 16 + v;
                else if (above[py * W + px] & 2) // Over a sprite the blip only switches to the second sixteen colours
                    *p = 16 | (*p & 15);
            }
    }
}

static void ARC_HOT render(uint8_t *fb, int pitch)
{
    const state_t *s = S;
    bool flip = s->latch & 0x08;
    int edge = width - 224, dx = konami ? 0 : 3; // Rally-X's playfield sits three pixels to the right
    const arc_clip_t field = {flip ? edge : 0, 0, flip ? width - 1 : 223, H - 1}, radar = {flip ? 0 : 224, 0, flip ? edge - 1 : width - 1, H - 1};
    memset(above, 0, W * H);
    // The playfield is 256 pixels each way and comes round again; 224 columns of it show
    for (int row = 0; row < 32; row++)
        for (int col = 0; col < 32; col++)
        {
            int x, y;
            if (!flip)
                x = (col * 8 + dx - s->scroll_x) & 255, y = (row * 8 - s->scroll_y) & 255;
            else
                x = (width - 8 - col * 8 - dx + s->scroll_x) & 255, y = (248 - row * 8 + s->scroll_y) & 255;
            for (int wy = y - 16; wy > -8; wy -= 256)
                for (int wx = x - 256; wx < W; wx += 256)
                    tile(fb, pitch, &field, s, 0x400 + row * 32 + col, flip, wx, wy);
        }
    // The radar: eight columns of the first kilobyte, the last four of them shown first
    for (int row = 2; row < 30; row++)
        for (int col = 0; col < 8; col++)
        {
            int x = flip ? (width - 8 - col * 8) & 63 : 224 + ((col - 4) & 7) * 8;
            tile(fb, pitch, &radar, s, row * 32 + col, flip, x, (flip ? 248 - row * 8 : row * 8) - 16);
        }
    dots(fb, pitch, s, false);
    // Sprites: the last one in the list is drawn first and stays on top
    for (int offs = 0x1E; offs >= first_sprite; offs -= 2)
    {
        int x = s->vram[offs + 1] + ((s->vram[0x800 + offs + 1] & 0x80) << 1), y = 241 - s->vram[0x800 + offs] - 16;
        const uint8_t *pens = lut + (s->vram[0x800 + offs + 1] & 0x3F) * 4;
        const uint8_t *src = sprites.pixels + (s->vram[offs] >> 2) * 256;
        bool fx = s->vram[offs] & 1, fy = s->vram[offs] & 2;
        if (variant >= V_LOCOMOTN) // 128 sprites, one flip bit for both ways
        {
            uint8_t v = s->vram[offs];
            src = sprites.pixels + ((v >> 2 & 0x1F) | (v & 1) << 5 | (v & 0x80) >> 1) * 256, fx = fy;
        }
        for (int row = 0; row < 16; row++)
        {
            int py = y + row;
            if (py < 0 || py >= H)
                continue;
            for (int col = 0; col < 16; col++)
            {
                int px = x + col;
                uint8_t c = pens[src[(fy ? 15 - row : row) * 16 + (fx ? 15 - col : col)]];
                if (px < 0 || px >= width || !c || above[py * W + px])
                    continue;
                fb[py * pitch + px] = c, above[py * W + px] = 2;
            }
        }
    }
    dots(fb, pitch, s, true);
    if (konami && (s->latch & 0x80)) // Stars, where nothing else is: on every other line, in alternate blocks of eight
        for (int i = 0; i < star_count; i++)
        {
            int x = stars[i].x, y = stars[i].y;
            if (!((y ^ x >> 3) & 1) || x >= width || y < 16 || y >= 240)
                continue;
            if (flip)
                x = 255 - x, y = 255 - y;
            uint8_t *p = fb + (y - 16) * pitch + x;
            if (x >= 0 && !*p)
                *p = 32 + stars[i].colour;
        }
}

static void audio(int16_t *out, int count)
{
    int32_t mix[count];
    memset(mix, 0, sizeof(mix));
    if (konami)
    {
        ay_mix(&K->ay[0], SOUND_CLOCK, mix, count, arc.sample_rate);
        ay_mix(&K->ay[1], SOUND_CLOCK, mix, count, arc.sample_rate);
        for (int i = 0; i < count; i++)
        {
            int32_t v = (S->latch & 0x04) ? 0 : mix[i] * 9 / 10; // MAME's level: three outputs a chip at 0.6 each
            out[i] = v > 32767 ? 32767 : v < -32768 ? -32768 : v;
        }
        return;
    }
    wsg_mix(&S->wsg, arc.rom[R_SOUND], mix, count, arc.sample_rate);
    for (int i = 0; i < count; i++)
        out[i] = mix[i] > 32767 ? 32767 : mix[i];
}

#define COINS {"Coins per game", "1|2|Two games a coin|Free play", 0, 0xC0, {0xC0, 0x40, 0x80, 0x00}}
#define BOARD(name, dip, ...)                                                                                   \
    static const arc_dip_t name##_dips[] = {__VA_ARGS__, {0}};                                                  \
    static const arc_board_t name##_board = {                                                                   \
        .width = W, .height = H, .rotate = 0, .fps = 60.606f, .state_size = sizeof(state_t),                    \
        .init = init, .reset = reset, .frame = frame, .render = render, .audio = audio, .restored = map,        \
        .dips = name##_dips, .dip_default = {dip}}

BOARD(rallyx, 0xCB, COINS,
      {"Cars and rank", "1 medium|1 hard|2 easy|2 medium|2 hard|3 easy|3 medium|3 hard", 0, 0x38,
       {0x10, 0x28, 0x00, 0x18, 0x30, 0x08, 0x20, 0x38}},
      {"Bonus car", "None|First|Second|Third", 0, 0x06, {0x00, 0x02, 0x04, 0x06}});
BOARD(nrallyx, 0xC3, COINS,
      {"Cars and rank", "1 medium|1 hard|2 medium|2 hard|3 easy|3 medium|3 hard|4 easy", 0, 0x38,
       {0x10, 0x28, 0x18, 0x30, 0x00, 0x20, 0x38, 0x08}},
      {"Bonus car", "None|First|Second|Third", 0, 0x06, {0x00, 0x02, 0x04, 0x06}});

#define KONAMI(name, w, dip0, dip1, ...)                                                                        \
    static const arc_dip_t name##_dips[] = {__VA_ARGS__, {0}};                                                  \
    static const arc_board_t name##_board = {                                                                   \
        .width = w, .height = H, .rotate = 90, .fps = 60.606f, .state_size = sizeof(kstate_t),                  \
        .init = init, .reset = reset, .frame = frame, .render = render, .audio = audio, .restored = map,        \
        .dips = name##_dips, .dip_default = {dip0, dip1}}

KONAMI(jungler, W, 0x7F, 0xBF, {"Lives", "3|255 (test)", 1, 0x80, {0x80, 0x00}});
KONAMI(locomotn, 256, 0x76, 0xFF, {"Lives", "3|4|5|255", 0, 0x30, {0x30, 0x20, 0x10, 0x00}},
       {"Intermissions", "On|Off", 0, 0x02, {0x02, 0x00}}, {"Demo sounds", "On|Off", 0, 0x01, {0x00, 0x01}});
KONAMI(tactcian, W, 0x40, 0x00, {"Lives", "3|4|5|255", 0, 0x30, {0x00, 0x10, 0x20, 0x30}},
       {"Bonus life", "10,000|20,000", 0, 0x01, {0x00, 0x01}});
KONAMI(commsega, 256, 0x3F, 0x7F, {"Lives", "3|4|5|6", 1, 0x03, {0x03, 0x02, 0x01, 0x00}},
       {"Difficulty", "Easy|Hard", 1, 0x40, {0x40, 0x00}});

#define REST(palette, crc1, table, crc2)                                                                        \
    {"rx1-6.8m", 0x3c16f62c, R_DOTS, 0x00, 0x100}, {palette, crc1, R_PROM, 0x00, 0x20},                         \
    {table, crc2, R_PROM, 0x20, 0x100}, {"rx1-5.3p", 0x4bad7017, R_SOUND, 0x00, 0x100}, {0}

static const arc_rom_t rallyx_roms[] = {
    {"1b", 0x5882700d, R_CPU, 0x0000, 0x1000},         {"rallyxn.1e", 0xed1eba2b, R_CPU, 0x1000, 0x1000},
    {"rallyxn.1h", 0x4f98dd1c, R_CPU, 0x2000, 0x1000}, {"rallyxn.1k", 0x9aacccf0, R_CPU, 0x3000, 0x1000},
    {"8e", 0x277c1de5, R_GFX, 0x0000, 0x1000},         REST("rx1-1.11n", 0xc7865434, "rx1-7.8p", 0x834d4fda)};

// The program files go in behind the 16 KB the Z80 sees; init() sorts them
static const arc_rom_t nrallyx_roms[] = {
    {"nrx_prg1.1d", 0xba7de9fc, R_CPU, 0x4000, 0x1000}, {"nrx_prg2.1e", 0xeedfccae, R_CPU, 0x5000, 0x1000},
    {"nrx_prg3.1k", 0xb4d5d34a, R_CPU, 0x6000, 0x1000}, {"nrx_prg4.1l", 0x7da5496d, R_CPU, 0x7000, 0x1000},
    {"nrx_chg1.8e", 0x1fff38a4, R_GFX, 0x0000, 0x0800}, {"nrx_chg2.8d", 0x85d9fffd, R_GFX, 0x0800, 0x0800},
    REST("nrx1-1.11n", 0xa0a49017, "nrx1-7.8p", 0x4e46f485)};

#define SIZES(cpu) {[R_CPU] = cpu, [R_GFX] = 0x1000, [R_DOTS] = 0x100, [R_PROM] = 0x120, [R_SOUND] = 0x100}
const arc_game_t arc_rallyx = {"rallyx", NULL, "Rally-X", &rallyx_board, V_RALLYX, rallyx_roms, SIZES(0x4000)};
const arc_game_t arc_nrallyx = {"nrallyx", NULL, "New Rally-X", &nrallyx_board, V_NRALLYX, nrallyx_roms, SIZES(0x8000)};

// ---- Konami's games on this board ----

#define KSIZES(cpu, snd, gfx) {[R_CPU] = cpu, [R_SOUND_CPU] = snd, [R_GFX] = gfx, [R_DOTS] = 0x100, [R_PROM] = 0x120}
#define KREST(dots, crc0, palette, crc1, table, crc2)                                                           \
    {dots, crc0, R_DOTS, 0x00, 0x100}, {palette, crc1, R_PROM, 0x00, 0x20}, {table, crc2, R_PROM, 0x20, 0x100}, {0}

static const arc_rom_t jungler_roms[] = {
    {"jungr1", 0x5bd6ad15, R_CPU, 0x0000, 0x1000}, {"jungr2", 0xdc99f1e3, R_CPU, 0x1000, 0x1000},
    {"jungr3", 0x3dcc03da, R_CPU, 0x2000, 0x1000}, {"jungr4", 0xf92e9940, R_CPU, 0x3000, 0x1000},
    {"1b", 0xf86999c3, R_SOUND_CPU, 0x0000, 0x1000},
    {"5k", 0x924262bf, R_GFX, 0x0000, 0x0800},     {"5m", 0x131a08ac, R_GFX, 0x0800, 0x0800},
    KREST("82s129.10g", 0xc59c51b7, "18s030.8b", 0x55a7e6d1, "tbp24s10.9d", 0xd223f7b8)};

static const arc_rom_t locomotn_roms[] = {
    {"1a.cpu", 0xb43e689a, R_CPU, 0x0000, 0x1000}, {"2a.cpu", 0x529c823d, R_CPU, 0x1000, 0x1000},
    {"3.cpu", 0xc9dbfbd1, R_CPU, 0x2000, 0x1000},  {"4.cpu", 0xcaf6431c, R_CPU, 0x3000, 0x1000},
    {"5.cpu", 0x64cf8dd6, R_CPU, 0x4000, 0x1000},  {"1b_s1.bin", 0xa1105714, R_SOUND_CPU, 0x0000, 0x1000},
    {"5l_c1.bin", 0x5732eda9, R_GFX, 0x0000, 0x1000}, {"c2.cpu", 0xc3035300, R_GFX, 0x1000, 0x1000},
    KREST("10g.bpr", 0x2ef89356, "8b.bpr", 0x75b05da0, "9d.bpr", 0xaa6cf063)};

static const arc_rom_t tactcian_roms[] = {
    {"tacticia.001", 0x99163e39, R_CPU, 0x0000, 0x1000}, {"tacticia.002", 0x6d3e8a69, R_CPU, 0x1000, 0x1000},
    {"tacticia.003", 0x0f71d0fa, R_CPU, 0x2000, 0x1000}, {"tacticia.004", 0x5e15f3b3, R_CPU, 0x3000, 0x1000},
    {"tacticia.005", 0x76456106, R_CPU, 0x4000, 0x1000}, {"tacticia.006", 0xb33ca9ea, R_CPU, 0x5000, 0x1000},
    {"tacticia.s2", 0x97d145a7, R_SOUND_CPU, 0x0000, 0x1000}, {"tacticia.s1", 0x067f781b, R_SOUND_CPU, 0x1000, 0x1000},
    {"tacticia.c1", 0x5d3ee965, R_GFX, 0x0000, 0x1000},  {"tacticia.c2", 0xe8c59c4f, R_GFX, 0x1000, 0x1000},
    KREST("tact6301.004", 0x88b0b511, "tact6331.002", 0xb7ef83b7, "tact6301.003", 0xa92796f2)};

static const arc_rom_t commsega_roms[] = {
    {"csega1", 0x92de3405, R_CPU, 0x0000, 0x1000}, {"csega2", 0xf14e2f9a, R_CPU, 0x1000, 0x1000},
    {"csega3", 0x941dbf48, R_CPU, 0x2000, 0x1000}, {"csega4", 0xe0ac69b4, R_CPU, 0x3000, 0x1000},
    {"csega5", 0xbc56ebd0, R_CPU, 0x4000, 0x1000}, {"csega8", 0x588b4210, R_SOUND_CPU, 0x0000, 0x1000},
    {"csega7", 0xe8e374f9, R_GFX, 0x0000, 0x1000}, {"csega6", 0xcf07fd5e, R_GFX, 0x1000, 0x1000},
    KREST("gg3.bpr", 0xae7fd962, "gg1.bpr", 0xf69e585a, "gg2.bpr", 0x0b756e30)};

const arc_game_t arc_jungler = {"jungler", NULL, "Jungler", &jungler_board, V_JUNGLER, jungler_roms, KSIZES(0x8000, 0x2000, 0x1000)};
const arc_game_t arc_locomotn = {"locomotn", NULL, "Loco-Motion", &locomotn_board, V_LOCOMOTN, locomotn_roms, KSIZES(0x8000, 0x2000, 0x2000)};
const arc_game_t arc_tactcian = {"tactcian", NULL, "Tactician", &tactcian_board, V_TACTCIAN, tactcian_roms, KSIZES(0x8000, 0x2000, 0x2000)};
const arc_game_t arc_commsega = {"commsega", NULL, "Commando (Sega)", &commsega_board, V_COMMSEGA, commsega_roms, KSIZES(0x8000, 0x2000, 0x2000)};
