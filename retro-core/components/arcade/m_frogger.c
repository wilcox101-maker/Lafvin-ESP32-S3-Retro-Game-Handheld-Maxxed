// Konami Frogger board (Galaxian video, a sound board with its own Z80 and one AY-3-8910).
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
// Board facts: MAME src/mame/galaxian/galaxian.cpp and galaxian_v.cpp (BSD-3-Clause, Aaron Giles, Couriersud and
// others), src/devices/machine/i8255.cpp (BSD-3-Clause, Curt Coder) for what the 8255 does to its pins.
#include <string.h>
#include "arcade.h"

enum { R_CPU, R_SOUND, R_GFX = 3, R_PROM };
enum { PEN_WATER = 32, PEN_BLACK };

#define SOUND_CLOCK (14318181 / 8) // The sound CPU and the AY share it
#define LINES       264
#define LINE_CYCLES 192 // 18.432 MHz / 6 = 3.072 MHz, 384 pixels of 6.144 MHz per line

typedef struct
{
    uint8_t ctrl, out[3];
} ppi_t; // 8255 in mode 0, all the board uses

typedef struct
{
    uint8_t ram[0x800], vram[0x400], obj[0x100], sound_ram[0x400];
    uint8_t irq_enable, nmi_line, flip_x, flip_y;
    ppi_t ppi[2];
    uint8_t latch, control;
    uint32_t sound_frac, sound_total; // Cycles handed to the sound CPU: fraction of the current line, and all
    ay_t ay;
} state_t;

#define S     ((state_t *)arc.state)
#define MAIN  (&arc.cpu[0])
#define SOUND (&arc.cpu[1])

static arc_gfx_t tiles, sprites;
static uint32_t pressed;

// ---- 8255 ----

static void ppi_pin_out(int chip, int port, uint8_t v)
{
    if (chip != 1)
        return;
    if (port == 0)
        S->latch = v;
    else if (port == 1)
    {
        if ((S->control & 0x08) && !(v & 0x08)) // A flip-flop, cleared when the sound CPU takes the interrupt
            z80_irq_hold(SOUND);
        S->control = v;
    }
}

static bool ppi_is_input(const ppi_t *p, int port) { return p->ctrl & (port == 0 ? 0x10 : 0x02); }

static void ppi_mode(int chip, uint8_t ctrl)
{
    ppi_t *p = &S->ppi[chip];
    p->ctrl = ctrl;
    memset(p->out, 0, sizeof(p->out));
    for (int port = 0; port < 2; port++)
        ppi_pin_out(chip, port, ppi_is_input(p, port) ? 0xFF : 0); // Pins of an input port float high
}

static uint8_t ppi_pin_in(int chip, int port)
{
    uint8_t v = 0xFF;
    if (chip == 1)
        return 0;
    switch (port)
    {
    case 0:
        if (pressed & ARC_RIGHT) v &= ~0x10;
        if (pressed & ARC_LEFT) v &= ~0x20;
        if (pressed & ARC_COIN) v &= ~0x80;
        return v;
    case 1:
        if (pressed & ARC_START2) v &= ~0x40;
        if (pressed & ARC_START) v &= ~0x80;
        return (v & 0xFC) | (arc.dip[0] & 0x03);
    default:
        if (pressed & ARC_UP) v &= ~0x10;
        if (pressed & ARC_DOWN) v &= ~0x40;
        return (v & 0xF1) | (arc.dip[1] & 0x0E);
    }
}

static uint8_t ppi_read(int chip, int reg)
{
    const ppi_t *p = &S->ppi[chip];
    if (reg == 3)
        return p->ctrl;
    if (reg == 2)
    {
        uint8_t in = ppi_pin_in(chip, 2), mask = ((p->ctrl & 0x08) ? 0xF0 : 0) | ((p->ctrl & 0x01) ? 0x0F : 0);
        return (in & mask) | (p->out[2] & ~mask);
    }
    return ppi_is_input(p, reg) ? ppi_pin_in(chip, reg) : p->out[reg];
}

static void ppi_write(int chip, int reg, uint8_t d)
{
    ppi_t *p = &S->ppi[chip];
    if (reg == 3)
    {
        if (d & 0x80)
            ppi_mode(chip, d);
        else // Set or clear one bit of port C
            p->out[2] = (p->out[2] & ~(1 << (d >> 1 & 7))) | ((d & 1) << (d >> 1 & 7));
    }
    else if (reg == 2)
        p->out[2] = d;
    else if (!ppi_is_input(p, reg))
        p->out[reg] = d, ppi_pin_out(chip, reg, d);
}

// ---- Main CPU ----

static uint8_t rd(uint16_t a)
{
    if (a >= 0xC000) // Both chips answer when both of their address lines are high
    {
        uint8_t v = 0xFF;
        if (a & 0x1000) v &= ppi_read(1, a >> 1 & 3);
        if (a & 0x2000) v &= ppi_read(0, a >> 1 & 3);
        return v;
    }
    if ((a & 0xF800) == 0xB000)
        return S->obj[a & 0xFF];
    return 0xFF; // 8800: the watchdog, which this core leaves out
}

static void wr(uint16_t a, uint8_t d)
{
    if (a >= 0xC000)
    {
        if (a & 0x1000) ppi_write(1, a >> 1 & 3, d);
        if (a & 0x2000) ppi_write(0, a >> 1 & 3, d);
    }
    else if ((a & 0xF800) == 0xB000)
        S->obj[a & 0xFF] = d;
    else if ((a & 0xF81C) == 0xB808)
    {
        S->irq_enable = d & 1; // Clears the flip-flop that holds the NMI line
        if (!S->irq_enable)
            S->nmi_line = 0;
    }
    else if ((a & 0xF81C) == 0xB80C)
        S->flip_y = d & 1;
    else if ((a & 0xF81C) == 0xB810)
        S->flip_x = d & 1;
}

// ---- Sound CPU ----

// A chain of counters from the 14.318 MHz clock, 40960 clocks long. The sound program times its notes with it.
static uint8_t sound_timer(void)
{
    uint32_t t = (uint32_t)(((uint64_t)(S->sound_total - SOUND->r.cycles) * 8) % 40960);
    uint8_t top = t >= 20480;
    if (top)
        t -= 20480;
    uint8_t v = top << 7 | (t >> 14 & 1) << 6 | (t >> 13 & 1) << 5 | (t >> 11 & 1) << 4 | 0x0E;
    return (v & 0xD7) | (v & 0x20) >> 2 | (v & 0x08) << 2; // Frogger's board has bits 3 and 5 crossed
}

static uint8_t sound_rd(uint16_t a) { return 0; }
static void sound_wr(uint16_t a, uint8_t d) {} // 6000-7fff: switches capacitors into the output filter

static uint8_t sound_in(uint16_t port)
{
    if (!(port & 0x40))
        return 0xFF;
    int reg = S->ay.latch & 15;
    return reg == 14 ? S->latch : reg == 15 ? sound_timer() : S->ay.regs[reg];
}

static void sound_out(uint16_t port, uint8_t d)
{
    if (port & 0x40)
    {
        if (S->ay.latch < 16) // The chip answers only to register addresses with the top four bits clear
            ay_write(&S->ay, d);
    }
    else if (port & 0x80)
        S->ay.latch = d;
}

static void map(void)
{
    MAIN->read = rd, MAIN->write = wr;
    z80_map(MAIN, 0x0000, 0x3FFF, arc.rom[R_CPU], NULL);
    z80_map(MAIN, 0x8000, 0x87FF, S->ram, S->ram);
    z80_map(MAIN, 0xA800, 0xABFF, S->vram, S->vram);
    z80_map(MAIN, 0xAC00, 0xAFFF, S->vram, S->vram);
    SOUND->read = sound_rd, SOUND->write = sound_wr, SOUND->in = sound_in, SOUND->out = sound_out;
    for (int high = 0; high <= 0x8000; high += 0x8000) // A15 is not connected
    {
        z80_map(SOUND, high, high + 0x1FFF, arc.rom[R_SOUND], NULL);
        for (int m = 0x4000; m < 0x6000; m += 0x400)
            z80_map(SOUND, high + m, high + m + 0x3FF, S->sound_ram, S->sound_ram);
    }
}

// One colour gun: resistors from the PROM's bits to the output, 470 ohms from there to ground
static void gun_weights(const int *ohms, int count, float *w)
{
    for (int n = 0; n < count; n++)
    {
        float down = 1.f / 470;
        for (int j = 0; j < count; j++)
            if (j != n)
                down += 1.f / ohms[j];
        w[n] = 224.f * (1 / down) / (ohms[n] + 1 / down);
    }
}

static bool init(void)
{
    static const arc_gfx_layout_t tile_layout = {
        8, 8, 2, 256, {0, 0x4000}, {0, 1, 2, 3, 4, 5, 6, 7}, {0, 8, 16, 24, 32, 40, 48, 56}, 64};
    static const arc_gfx_layout_t sprite_layout = {
        16, 16, 2, 64, {0, 0x4000},
        {0, 1, 2, 3, 4, 5, 6, 7, 64, 65, 66, 67, 68, 69, 70, 71},
        {0, 8, 16, 24, 32, 40, 48, 56, 128, 136, 144, 152, 160, 168, 176, 184}, 256};
    static const int ohms[3] = {1000, 470, 220};
    // Two ROMs sit in sockets wired with data lines 0 and 1 crossed
    for (int i = 0; i < 0x800; i++)
    {
        uint8_t *p = &arc.rom[R_SOUND][i], *q = &arc.rom[R_GFX][0x800 + i];
        *p = (*p & 0xFC) | (*p & 1) << 1 | (*p >> 1 & 1);
        *q = (*q & 0xFC) | (*q & 1) << 1 | (*q >> 1 & 1);
    }
    if (!arc_decode_gfx(&tiles, arc.rom[R_GFX], &tile_layout) ||
        !arc_decode_gfx(&sprites, arc.rom[R_GFX], &sprite_layout))
        return false;
    float w[3], wb[2];
    gun_weights(ohms, 3, w), gun_weights(ohms + 1, 2, wb);
    // MAME scales to 224 so that Galaxian's stars and shots have room above; Frogger has neither but looks the same
    float scale = 224.f / (w[0] + w[1] + w[2] > wb[0] + wb[1] ? w[0] + w[1] + w[2] : wb[0] + wb[1]);
    for (int i = 0; i < 32; i++)
    {
        uint8_t v = arc.rom[R_PROM][i];
        int rgb[3] = {v & 7, v >> 3 & 7, 0};
        for (int k = 0; k < 2; k++)
            rgb[k] = scale * ((rgb[k] & 1) * w[0] + (rgb[k] >> 1 & 1) * w[1] + (rgb[k] >> 2) * w[2]) + 0.5f;
        rgb[2] = scale * ((v >> 6 & 1) * wb[0] + (v >> 7) * wb[1]) + 0.5f;
        arc.palette[i] = rgb[0] << 16 | rgb[1] << 8 | rgb[2];
    }
    arc.palette[PEN_WATER] = 0x000047;
    arc.palette[PEN_BLACK] = 0;
    map();
    return true;
}

static void reset(void)
{
    ay_reset(&S->ay);
    ppi_mode(0, 0x9B), ppi_mode(1, 0x9B);
}

static void ARC_HOT frame(uint32_t buttons)
{
    pressed = buttons;
    if (S->irq_enable && !S->nmi_line) // The beam leaves the picture
        S->nmi_line = 1, z80_nmi(MAIN);
    for (int line = 0; line < LINES; line++)
    {
        z80_run(MAIN, LINE_CYCLES);
        S->sound_frac += (uint32_t)(65536.0 * SOUND_CLOCK * LINE_CYCLES / 3072000);
        int n = S->sound_frac >> 16;
        S->sound_frac &= 0xFFFF;
        S->sound_total += n;
        z80_run(SOUND, n);
    }
}

// Frogger passes the colour number's bits around: 0 goes to 2
static const uint8_t *pens_of(uint8_t attr)
{
    static const uint8_t pens[32] = {0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15,
                                     16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31};
    return pens + (((attr >> 1) & 3) | ((attr << 2) & 4)) * 4;
}

static uint8_t swap_nibbles(uint8_t v) { return v >> 4 | v << 4; } // As the board wires them into its adder

static void ARC_HOT render(uint8_t *fb, int pitch)
{
    const state_t *s = S;
    static const arc_clip_t full = {0, 0, 255, 223};
    // The top half of the upright picture (the river) has a blue background
    for (int y = 0; y < 224; y++)
    {
        memset(fb + y * pitch, s->flip_x ? PEN_BLACK : PEN_WATER, 128);
        memset(fb + y * pitch + 128, s->flip_x ? PEN_WATER : PEN_BLACK, 128);
    }
    // Each column of characters scrolls on its own. Lines 16 to 239 of the 256 are on the screen
    for (int col = 0; col < 32; col++)
    {
        int scroll = swap_nibbles(s->obj[col * 2]);
        const uint8_t *pens = pens_of(s->obj[col * 2 + 1]);
        for (int row = 0; row < 32; row++)
        {
            int x = col * 8, y = (row * 8 - scroll) & 0xFF;
            if (s->flip_x) x = 248 - x;
            if (s->flip_y) y = 248 - y;
            if (y > 8 && y < 240)
                arc_draw_mask(fb, pitch, &full, &tiles, s->vram[row * 32 + col], pens, -1, s->flip_x, s->flip_y,
                              x, y - 16);
        }
    }
    arc_clip_t clip = full; // The line buffer loses 16 pixels at one side
    if (s->flip_x)
        clip.x1 = 238;
    else
        clip.x0 = 17;
    for (int n = 7; n >= 0; n--) // Lower numbers on top
    {
        const uint8_t *o = s->obj + 0x40 + n * 4;
        uint8_t y = 240 - (swap_nibbles(o[0]) - (n < 3)), x = o[3] + 1; // The first three sit one line lower
        bool fx = o[1] & 0x40, fy = o[1] & 0x80;
        if (s->flip_x) x = 240 - x, fx = !fx;
        if (s->flip_y) y = 240 - y, fy = !fy;
        arc_draw_mask(fb, pitch, &clip, &sprites, o[1] & 0x3F, pens_of(o[2]), -1, fx, fy, x, y - 16);
    }
}

static void audio(int16_t *out, int count)
{
    int32_t mix[count];
    memset(mix, 0, sizeof(mix));
    ay_mix_load(&S->ay, SOUND_CLOCK, mix, count, arc.sample_rate, AY_LOAD_KONAMI);
    bool mute = S->control & 0x10;
    for (int i = 0; i < count; i++)
        out[i] = mute ? 0 : mix[i];
}

static const arc_dip_t dips[] = {
    {"Lives", "3|5|7", 0, 0x03, {0x00, 0x01, 0x02}},
    {"Coins per game", "1|2", 1, 0x06, {0x00, 0x02}},
    {0},
};

static const arc_board_t board = {
    .width = 256, .height = 224, .rotate = 90, .fps = 60.606f, .state_size = sizeof(state_t),
    .init = init, .reset = reset, .frame = frame, .render = render, .audio = audio,
    .dips = dips, .dip_default = {0x00, 0x00},
};

#define REST(s1, s2, s3, g1, g2)                                                                        \
    {s1, 0xe8ab0256, R_SOUND, 0x0000, 0x800}, {s2, 0x7380a48f, R_SOUND, 0x0800, 0x800},                 \
    {s3, 0x31d7eb27, R_SOUND, 0x1000, 0x800}, {g1, 0x05f7d883, R_GFX, 0x0000, 0x800},                   \
    {g2, 0xf524ee30, R_GFX, 0x0800, 0x800}, {"pr-91.6l", 0x413703bf, R_PROM, 0x00, 0x20}, {0}
#define SEGA_REST REST("epr-608.ic32", "epr-609.ic33", "epr-610.ic34", "epr-607.ic101", "epr-606.ic102")

static const arc_rom_t frogger_roms[] = {
    {"frogger.26", 0x597696d6, R_CPU, 0x0000, 0x1000}, {"frogger.27", 0xb6e6fcc3, R_CPU, 0x1000, 0x1000},
    {"frsm3.7", 0xaca22ae0, R_CPU, 0x2000, 0x1000},
    REST("frogger.608", "frogger.609", "frogger.610", "frogger.607", "frogger.606")};

static const arc_rom_t froggers1_roms[] = {
    {"epr-26.ic5", 0x597696d6, R_CPU, 0x0000, 0x1000}, {"epr-27.ic6", 0xb6e6fcc3, R_CPU, 0x1000, 0x1000},
    {"epr-34.ic7", 0xed866bab, R_CPU, 0x2000, 0x1000}, SEGA_REST};

static const arc_rom_t froggers2_roms[] = {
    {"epr-1012.ic5", 0xefab0c79, R_CPU, 0x0000, 0x1000}, {"epr-1013a.ic6", 0xaeca9c13, R_CPU, 0x1000, 0x1000},
    {"epr-1014.ic7", 0xdd251066, R_CPU, 0x2000, 0x1000}, {"epr-1015.ic8", 0xbf293a02, R_CPU, 0x3000, 0x1000},
    SEGA_REST};

#define SIZES {[R_CPU] = 0x4000, [R_SOUND] = 0x2000, [R_GFX] = 0x1000, [R_PROM] = 0x20}
const arc_game_t arc_frogger = {"frogger", NULL, "Frogger", &board, 0, frogger_roms, SIZES};
const arc_game_t arc_froggers1 = {"froggers1", "frogger", "Frogger (Sega, set 1)", &board, 0, froggers1_roms, SIZES};
const arc_game_t arc_froggers2 = {"froggers2", "frogger", "Frogger (Sega, set 2)", &board, 0, froggers2_roms, SIZES};
