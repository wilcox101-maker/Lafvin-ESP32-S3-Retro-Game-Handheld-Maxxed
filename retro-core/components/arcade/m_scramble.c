// Konami Scramble board and its relatives: Galaxian video with stars and shots, two 8255s, and a sound board
// with its own Z80 and two AY-3-8910. Scramble, The End, Super Cobra, Tazz-Mania, Lost Tomb, Anteater, Turtles, Amidar.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
// Board facts: MAME src/mame/galaxian/galaxian.cpp and galaxian_v.cpp (BSD-3-Clause, Aaron Giles, Couriersud and
// others), src/devices/machine/i8255.cpp (BSD-3-Clause, Curt Coder) for what the 8255 does to its pins.
#include <stdlib.h>
#include <string.h>
#include "arcade.h"

enum { R_CPU, R_SOUND, R_GFX = 3, R_PROM };
enum { V_SCRAMBLE, V_THEEND, V_SCOBRA, V_TAZMANIA, V_LOSTTOMB, V_ANTEATER, V_TURTLES, V_AMIDAR };
enum { MAP_THEEND, MAP_SCOBRA, MAP_TURTLES };
enum { PEN_BLUE = 32, PEN_BLACK, PEN_YELLOW, PEN_WHITE, PEN_MAGENTA, PEN_BG = 40, PEN_STAR = 64 };

#define SOUND_CLOCK (14318181 / 8) // The sound CPU and the AYs share it
#define LINES       264
#define LINE_CYCLES 192 // 18.432 MHz / 6 = 3.072 MHz, 384 pixels of 6.144 MHz per line
#define STAR_PERIOD 131071
#define STARS       256

typedef struct
{
    uint8_t ctrl, out[3];
} ppi_t; // 8255 in mode 0, all the board uses

typedef struct
{
    uint8_t ram[0x800], vram[0x400], obj[0x100], sound_ram[0x400];
    uint8_t irq_enable, nmi_line, flip_x, flip_y;
    uint8_t stars_on, bg_on, bg_rgb, blink;
    uint32_t blink_time;  // In frames, 16.16
    uint32_t star_origin; // The End: where in the star generator's cycle the picture starts
    ppi_t ppi[2];
    uint8_t latch, control;
    uint16_t prot_state;
    uint8_t prot_result;
    uint32_t sound_frac, sound_total; // Cycles handed to the sound CPU: fraction of the current line, and all
    ay_t ay[2];
} state_t;

#define S     ((state_t *)arc.state)
#define MAIN  (&arc.cpu[0])
#define SOUND (&arc.cpu[1])

static arc_gfx_t tiles, sprites;
static uint32_t pressed;
static int variant, map_kind, line_now;
static uint32_t star_at[STARS]; // Where in the generator's cycle each star sits
static uint8_t star_colour[STARS];

// ---- Inputs ----

#define KEY(button, bit) \
    if (pressed & (button)) v &= ~(bit)

static uint8_t port_in(int port)
{
    uint8_t v = 0xFF;
    if (variant == V_TAZMANIA || variant == V_ANTEATER || variant == V_LOSTTOMB)
    {
        // Lost Tomb has two sticks: the pad is the left one (walk), and the right one (shoot) while B is held
        bool aim = variant == V_LOSTTOMB && (pressed & ARC_FIRE2);
        if (port == 0)
        {
            if (variant == V_LOSTTOMB)
            {
                KEY(ARC_START2, 0x01);
                KEY(ARC_START, 0x02);
            }
            else
            {
                KEY(ARC_FIRE, variant == V_TAZMANIA ? 0x02 : 0x01);
                if (variant == V_TAZMANIA)
                    KEY(ARC_FIRE2, 0x01);
            }
            if (!aim)
            {
                KEY(ARC_UP, 0x04);
                KEY(ARC_DOWN, 0x08);
                KEY(ARC_RIGHT, 0x10);
                KEY(ARC_LEFT, 0x20);
            }
            KEY(ARC_COIN, 0x80);
            return v;
        }
        if (port == 1)
        {
            if (aim)
            {
                KEY(ARC_UP, 0x04);
                KEY(ARC_DOWN, 0x08);
                KEY(ARC_RIGHT, 0x10);
                KEY(ARC_LEFT, 0x20);
            }
            if (variant == V_LOSTTOMB)
                KEY(ARC_FIRE, 0x40);
            return (v & 0xFC) | (arc.dip[0] & 0x03);
        }
        if (variant != V_LOSTTOMB)
        {
            KEY(ARC_START, 0x01);
            KEY(ARC_START2, 0x40);
        }
        return (v & 0xF1) | (arc.dip[1] & 0x0E);
    }
    bool stick = variant != V_THEEND, two = variant <= V_SCOBRA; // The End moves left and right only
    switch (port)
    {
    case 0:
        if (two)
            KEY(ARC_FIRE2, 0x02);
        KEY(ARC_FIRE, 0x08);
        KEY(ARC_RIGHT, 0x10);
        KEY(ARC_LEFT, 0x20);
        KEY(ARC_COIN, 0x80);
        return v;
    case 1:
        KEY(ARC_START2, 0x40);
        KEY(ARC_START, 0x80);
        return (v & 0xFC) | (arc.dip[0] & 0x03);
    default:
        if (stick)
        {
            KEY(ARC_UP, 0x10);
            KEY(ARC_DOWN, 0x40);
        }
        if (variant <= V_THEEND) // Two more pins of the protection chip: its top answer bit, upside down
            v = (v & 0x5F) | ((S->prot_result & 0x80) ? 0 : 0xA0);
        return (v & 0xF1) | (arc.dip[1] & 0x0E);
    }
}

// Scramble and The End: a programmed logic chip takes nibbles from the second 8255 and answers with one.
// What it does inside is not known; this is MAME's working model of it (theend_protection_w).
static void protection(uint8_t nibble)
{
    S->prot_state = (S->prot_state << 4) | (nibble & 0x0F);
    int num1 = (S->prot_state >> 8) & 0x0F, num2 = (S->prot_state >> 4) & 0x0F;
    switch (S->prot_state & 0x0F)
    {
    case 0x6: S->prot_result ^= 0x80; break;
    case 0x9: S->prot_result = (num1 + 1 > 15 ? 15 : num1 + 1) << 4; break;
    case 0xB: S->prot_result = (num2 > num1 ? num2 - num1 : 0) << 4; break;
    case 0xA: S->prot_result = 0; break;
    case 0xF: S->prot_result = (num1 > num2 ? num1 - num2 : 0) << 4; break;
    }
}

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
    else if (variant <= V_THEEND)
        protection(v);
}

static bool ppi_is_input(const ppi_t *p, int port) { return p->ctrl & (port == 0 ? 0x10 : 0x02); }
static uint8_t ppi_c_inputs(const ppi_t *p) { return ((p->ctrl & 0x08) ? 0xF0 : 0) | ((p->ctrl & 0x01) ? 0x0F : 0); }
static void ppi_c_out(int chip) { ppi_pin_out(chip, 2, S->ppi[chip].out[2] | ppi_c_inputs(&S->ppi[chip])); }

static void ppi_mode(int chip, uint8_t ctrl)
{
    ppi_t *p = &S->ppi[chip];
    p->ctrl = ctrl;
    memset(p->out, 0, sizeof(p->out));
    for (int port = 0; port < 2; port++)
        ppi_pin_out(chip, port, ppi_is_input(p, port) ? 0xFF : 0); // Pins of an input port float high
    ppi_c_out(chip);
}

static uint8_t ppi_pin_in(int chip, int port)
{
    if (chip == 0)
        return port_in(port);
    if (port != 2)
        return 0;
    switch (variant)
    {
    case V_SCRAMBLE:
    case V_THEEND: return S->prot_result;
    case V_SCOBRA:
    case V_TURTLES: return 0x00;
    case V_AMIDAR: return arc.dip[2]; // Coin switches
    default: return 0xFF;
    }
}

static uint8_t ppi_read(int chip, int reg)
{
    const ppi_t *p = &S->ppi[chip];
    if (reg == 3)
        return p->ctrl;
    if (reg == 2)
    {
        uint8_t mask = ppi_c_inputs(p);
        return (ppi_pin_in(chip, 2) & mask) | (p->out[2] & ~mask);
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
            p->out[2] = (p->out[2] & ~(1 << (d >> 1 & 7))) | ((d & 1) << (d >> 1 & 7)), ppi_c_out(chip);
    }
    else if (reg == 2)
        p->out[2] = d, ppi_c_out(chip);
    else if (!ppi_is_input(p, reg))
        p->out[reg] = d, ppi_pin_out(chip, reg, d);
}

// ---- Main CPU ----

static uint8_t rd(uint16_t a)
{
    uint8_t v = 0xFF;
    switch (map_kind)
    {
    case MAP_THEEND:
        if (a >= 0x8000) // Each chip answers to its own address line
        {
            if (a & 0x0100) v &= ppi_read(0, a & 3);
            if (a & 0x0200) v &= ppi_read(1, a & 3);
        }
        else if ((a & 0xF800) == 0x5000)
            v = S->obj[a & 0xFF];
        return v;
    case MAP_SCOBRA:
        switch (a & 0xB800)
        {
        case 0x9000: return S->obj[a & 0xFF];
        case 0x9800: return ppi_read(0, a & 3);
        case 0xA000: return ppi_read(1, a & 3);
        }
        return v;
    default:
        switch (a & 0xB800)
        {
        case 0x9800: return S->obj[a & 0xFF];
        case 0xB000: return ppi_read(0, a >> 4 & 3);
        case 0xB800: return ppi_read(1, a >> 4 & 3);
        }
        return v;
    }
}

static void irq_enable(uint8_t d)
{
    S->irq_enable = d & 1; // Clears the flip-flop that holds the NMI line
    if (!S->irq_enable)
        S->nmi_line = 0;
}

static void stars_enable(uint8_t d)
{
    if (!S->stars_on && (d & 1)) // The generator starts counting from where the beam is now
    {
        // 10: the write comes at the end of a 13-cycle `ld (nn),a`, which is not counted yet. Other instructions
        // put the stars a few pixels to the side of where the board would, which nobody can tell
        int vpos = (240 + line_now) % LINES, hpos = (LINE_CYCLES - MAIN->r.cycles + 10) * 6;
        S->star_origin = (STAR_PERIOD - (vpos * 512 + hpos) % STAR_PERIOD) % STAR_PERIOD;
    }
    S->stars_on = d & 1;
}

static void latch_w(int reg, uint8_t d) // 74LS259 of the Scramble and Super Cobra layouts
{
    switch (reg)
    {
    case 1: irq_enable(d); break;
    case 3: S->bg_on = d & 1; break;
    case 4: stars_enable(d); break;
    case 6: S->flip_x = d & 1; break;
    case 7: S->flip_y = d & 1; break;
    }
}

static void wr(uint16_t a, uint8_t d)
{
    switch (map_kind)
    {
    case MAP_THEEND:
        if (a >= 0x8000)
        {
            if (a & 0x0100) ppi_write(0, a & 3, d);
            if (a & 0x0200) ppi_write(1, a & 3, d);
        }
        else if ((a & 0xF800) == 0x5000)
            S->obj[a & 0xFF] = d;
        else if ((a & 0xF800) == 0x6800)
            latch_w(a & 7, d);
        break;
    case MAP_SCOBRA:
        switch (a & 0xB800)
        {
        case 0x9000: S->obj[a & 0xFF] = d; break;
        case 0x9800: ppi_write(0, a & 3, d); break;
        case 0xA000: ppi_write(1, a & 3, d); break;
        case 0xA800: latch_w(a & 7, d); break;
        }
        break;
    default:
        switch (a & 0xB800)
        {
        case 0x9800: S->obj[a & 0xFF] = d; break;
        case 0xB000: ppi_write(0, a >> 4 & 3, d); break;
        case 0xB800: ppi_write(1, a >> 4 & 3, d); break;
        case 0xA000:
            switch (a >> 3 & 7)
            {
            case 0: S->bg_rgb = (S->bg_rgb & ~1) | (d & 1); break;
            case 1: irq_enable(d); break;
            case 2: S->flip_y = d & 1; break;
            case 3: S->flip_x = d & 1; break;
            case 4: S->bg_rgb = (S->bg_rgb & ~2) | (d & 1) << 1; break;
            case 5: S->bg_rgb = (S->bg_rgb & ~4) | (d & 1) << 2; break;
            }
            break;
        }
    }
}

// ---- Sound CPU ----

// A chain of counters from the 14.318 MHz clock, 40960 clocks long. The sound program times its notes with it.
static uint8_t sound_timer(void)
{
    uint32_t t = (uint32_t)(((uint64_t)(S->sound_total - SOUND->r.cycles) * 8) % 40960);
    uint8_t top = t >= 20480;
    if (top)
        t -= 20480;
    return top << 7 | (t >> 14 & 1) << 6 | (t >> 13 & 1) << 5 | (t >> 11 & 1) << 4 | 0x0E;
}

static uint8_t sound_rd(uint16_t a) { return 0xFF; }
static void sound_wr(uint16_t a, uint8_t d) {} // 9000-9fff: switches capacitors into the output filters

static uint8_t ay_read(int chip)
{
    int reg = S->ay[chip].latch & 15;
    if (chip == 0 && reg == 14)
        return S->latch;
    if (chip == 0 && reg == 15)
        return sound_timer();
    return S->ay[chip].regs[reg];
}

static uint8_t sound_in(uint16_t port)
{
    uint8_t v = 0xFF;
    if (port & 0x20) v &= ay_read(1);
    if (port & 0x80) v &= ay_read(0);
    return v;
}

static void ay_data(int chip, uint8_t d)
{
    if (S->ay[chip].latch < 16) // The chip answers only to register addresses with the top four bits clear
        ay_write(&S->ay[chip], d);
}

static void sound_out(uint16_t port, uint8_t d)
{
    if (port & 0x10)
        S->ay[1].latch = d;
    else if (port & 0x20)
        ay_data(1, d);
    if (port & 0x40)
        S->ay[0].latch = d;
    else if (port & 0x80)
        ay_data(0, d);
}

static void map(void)
{
    MAIN->read = rd, MAIN->write = wr;
    if (map_kind == MAP_THEEND)
    {
        z80_map(MAIN, 0x0000, 0x3FFF, arc.rom[R_CPU], NULL);
        z80_map(MAIN, 0x4000, 0x47FF, S->ram, S->ram);
        z80_map(MAIN, 0x4800, 0x4BFF, S->vram, S->vram);
        z80_map(MAIN, 0x4C00, 0x4FFF, S->vram, S->vram);
    }
    else
    {
        z80_map(MAIN, 0x0000, 0x7FFF, arc.rom[R_CPU], NULL);
        int vram = map_kind == MAP_SCOBRA ? 0x8800 : 0x9000;
        for (int high = 0; high <= 0x4000; high += 0x4000) // A14 is not looked at above 8000
        {
            z80_map(MAIN, 0x8000 + high, 0x87FF + high, S->ram, S->ram);
            z80_map(MAIN, vram + high, vram + high + 0x3FF, S->vram, S->vram);
            z80_map(MAIN, vram + high + 0x400, vram + high + 0x7FF, S->vram, S->vram);
        }
    }
    SOUND->read = sound_rd, SOUND->write = sound_wr, SOUND->in = sound_in, SOUND->out = sound_out;
    z80_map(SOUND, 0x0000, 0x1FFF, arc.rom[R_SOUND], NULL);
    for (int m = 0x8000; m < 0x10000; m += 0x400)
        if (!(m & 0x1000))
            z80_map(SOUND, m, m + 0x3FF, S->sound_ram, S->sound_ram);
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

// Anteater and Lost Tomb: the graphics ROMs' address lines are mixed through a few gates
static bool decode_gfx(void)
{
    uint8_t *gfx = arc.rom[R_GFX], *src = arc_alloc(0x1000, false);
    if (!src)
        return false;
    memcpy(src, gfx, 0x1000);
    for (int i = 0; i < 0x1000; i++)
    {
#define B(n) (i >> (n) & 1)
        int from;
        if (variant == V_ANTEATER)
            from = (i & 0x9BF) | (B(4) ^ B(9) ^ (B(2) & B(10))) << 6 | (B(2) ^ B(10)) << 9 | (B(0) ^ B(6) ^ 1) << 10;
        else
            from = (i & 0xA7F) | ((B(1) & B(8)) | ((1 ^ B(1)) & B(10))) << 7 | (B(7) ^ (B(1) & (B(7) ^ B(10)))) << 8 |
                   ((B(1) & B(7)) | ((1 ^ B(1)) & B(8))) << 10;
#undef B
        gfx[i] = src[from];
    }
    free(src);
    return true;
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
    static const uint8_t star_level[4] = {0, 194, 214, 255}; // 150 and 100 ohms a gun, squeezed in above the picture's
    variant = arc.game->variant;
    map_kind = variant <= V_THEEND ? MAP_THEEND : variant >= V_TURTLES ? MAP_TURTLES : MAP_SCOBRA;
    if ((variant == V_ANTEATER || variant == V_LOSTTOMB) && !decode_gfx())
        return false;
    if (!arc_decode_gfx(&tiles, arc.rom[R_GFX], &tile_layout) ||
        !arc_decode_gfx(&sprites, arc.rom[R_GFX], &sprite_layout))
        return false;
    float w[3], wb[2];
    gun_weights(ohms, 3, w), gun_weights(ohms + 1, 2, wb);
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
    arc.palette[PEN_BLUE] = 0x000056; // 390 ohms on the blue gun
    arc.palette[PEN_BLACK] = 0;
    arc.palette[PEN_YELLOW] = 0xFFFF00;
    arc.palette[PEN_WHITE] = 0xFFFFFF;
    arc.palette[PEN_MAGENTA] = 0xFF00FF;
    for (int i = 0; i < 8; i++) // Turtles: one switched resistor per gun, 390, 470 and 390 ohms
        arc.palette[PEN_BG + i] = ((i & 1) ? 0x550000 : 0) | ((i & 2) ? 0x004700 : 0) | ((i & 4) ? 0x000055 : 0);
    for (int i = 0; i < 64; i++)
        arc.palette[PEN_STAR + i] = star_level[(i >> 5 & 1) | (i >> 3 & 2)] << 16 |
                                    star_level[(i >> 3 & 1) | (i >> 1 & 2)] << 8 | star_level[(i >> 1 & 1) | (i << 1 & 2)];
    // The star generator: a 17-bit shift register clocked twice a pixel. A star shows where its top eight bits
    // are ones and its lowest is zero, which happens 256 times in its cycle; six more bits give the colour.
    uint32_t reg = 0;
    for (int i = 0, n = 0; i < STAR_PERIOD; i++)
    {
        if ((reg & 0x1FE01) == 0x1FE00 && n < STARS)
            star_at[n] = i, star_colour[n++] = (~reg & 0x1F8) >> 3;
        reg = (reg >> 1) | ((((reg >> 12) ^ ~reg) & 1) << 16);
    }
    map();
    return true;
}

static void reset(void)
{
    ay_reset(&S->ay[0]), ay_reset(&S->ay[1]);
    ppi_mode(0, 0x9B), ppi_mode(1, 0x9B);
}

static void ARC_HOT frame(uint32_t buttons)
{
    pressed = buttons;
    // The stars blink on a 555 timer: 100k, 10k and 10 uF give 0.8316 s, 50.4 frames
    S->blink_time += 65536;
    if (S->blink_time >= (uint32_t)(0.693 * 120000 * 0.00001 * 60.606 * 65536))
        S->blink_time -= (uint32_t)(0.693 * 120000 * 0.00001 * 60.606 * 65536), S->blink++;
    // The End: the generator's cycle is one clock longer or shorter than a frame, so its stars drift
    S->star_origin = (S->star_origin + (S->flip_x ? 1 : STAR_PERIOD - 1)) % STAR_PERIOD;
    if (S->irq_enable && !S->nmi_line) // The beam leaves the picture
        S->nmi_line = 1, z80_nmi(MAIN);
    for (line_now = 0; line_now < LINES; line_now++)
    {
        z80_run(MAIN, LINE_CYCLES);
        S->sound_frac += (uint32_t)(65536.0 * SOUND_CLOCK * LINE_CYCLES / 3072000);
        int n = S->sound_frac >> 16;
        S->sound_frac &= 0xFFFF;
        S->sound_total += n;
        z80_run(SOUND, n);
    }
}

static void draw_stars(uint8_t *fb, int pitch)
{
    const state_t *s = S;
    static const uint8_t blink_mask[4] = {0x20, 0x08, 0xFF, 0xFF};
    bool drift = variant == V_THEEND; // Its stars do not blink
    int blink = drift ? 3 : s->blink & 3;
    for (int n = 0; n < STARS; n++)
    {
        uint32_t at = drift ? (star_at[n] + STAR_PERIOD - s->star_origin) % STAR_PERIOD : star_at[n];
        int y = at >> 9, x = (at & 511) >> 1;
        if (y < 16 || y >= 240 || !((y ^ (x >> 3)) & 1) || !(star_colour[n] & blink_mask[blink]) ||
            (blink == 2 && !(y & 2)))
            continue;
        fb[(y - 16) * pitch + x] = PEN_STAR + star_colour[n];
    }
}

static void draw_shot(uint8_t *fb, int pitch, int which, int x, int y)
{
    int from = x - 4, to = x - 1, pen = which == 7 ? PEN_YELLOW : PEN_WHITE;
    if (map_kind == MAP_SCOBRA || variant == V_SCRAMBLE) // Two pixels, all yellow
        from = x - 6, to = x - 5, pen = PEN_YELLOW;
    else if (variant == V_THEEND && which == 7) // Green and blue guns exchanged
        pen = PEN_MAGENTA;
    for (x = from; x <= to; x++)
        if (x >= 0 && x < 256)
            fb[y * pitch + x] = pen;
}

static void ARC_HOT render(uint8_t *fb, int pitch)
{
    const state_t *s = S;
    static const arc_clip_t full = {0, 0, 255, 223};
    static const uint8_t straight[32] = {0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15,
                                         16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31};
    int back = map_kind == MAP_TURTLES ? PEN_BG + s->bg_rgb : variant != V_THEEND && s->bg_on ? PEN_BLUE : PEN_BLACK;
    for (int y = 0; y < 224; y++)
    {
        memset(fb + y * pitch, back, 256);
        if (variant == V_ANTEATER) // The blue stops part of the way across, as on the cabinet
            memset(fb + y * pitch + (s->flip_x ? 0 : 56), PEN_BLACK, 200);
    }
    if (s->stars_on && map_kind != MAP_TURTLES)
        draw_stars(fb, pitch);
    // Each column of characters scrolls on its own. Lines 16 to 239 of the 256 are on the screen
    for (int col = 0; col < 32; col++)
    {
        int scroll = s->obj[col * 2];
        const uint8_t *pens = straight + (s->obj[col * 2 + 1] & 7) * 4;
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
        uint8_t y = 240 - (o[0] - (n < 3)), x = o[3] + 1; // The first three sit one line lower
        bool fx = o[1] & 0x40, fy = o[1] & 0x80;
        if (s->flip_x) x = 240 - x, fx = !fx;
        if (s->flip_y) y = 240 - y, fy = !fy;
        arc_draw_mask(fb, pitch, &clip, &sprites, o[1] & 0x3F, straight + (o[2] & 7) * 4, -1, fx, fy, x, y - 16);
    }
    // Shots: eight of them, each a short dash on the line whose number matches
    const uint8_t *shot = s->obj + 0x60;
    for (int y = 16; y < 240; y++)
    {
        int shell = -1, missile = -1;
        uint8_t line = s->flip_y ? ((y - 1) ^ 255) : (y - 1); // The first three match a line early
        for (int which = 0; which < 3; which++)
            if ((uint8_t)(shot[which * 4 + 1] + line) == 0xFF)
                shell = which;
        line = s->flip_y ? (y ^ 255) : y;
        for (int which = 3; which < 8; which++)
            if ((uint8_t)(shot[which * 4 + 1] + line) == 0xFF)
            {
                if (which != 7)
                    shell = which;
                else
                    missile = which;
            }
        if (shell >= 0)
            draw_shot(fb, pitch, shell, 255 - shot[shell * 4 + 3], y - 16);
        if (missile >= 0)
            draw_shot(fb, pitch, missile, 255 - shot[missile * 4 + 3], y - 16);
    }
}

static void audio(int16_t *out, int count)
{
    int32_t mix[count];
    memset(mix, 0, sizeof(mix));
    ay_mix(&S->ay[0], SOUND_CLOCK, mix, count, arc.sample_rate);
    ay_mix(&S->ay[1], SOUND_CLOCK, mix, count, arc.sample_rate);
    bool mute = S->control & 0x10;
    for (int i = 0; i < count; i++)
        out[i] = mute ? 0 : mix[i] * 7 / 10; // Level after the board's filter stage, by MAME's model of it
}

#define COINS {"Coins per game", "1|2", 1, 0x06, {0x00, 0x02}}
#define BOARD(name, dip0, dip1, dip2, ...)                                                                      \
    static const arc_dip_t name##_dips[] = {__VA_ARGS__, {0}};                                                  \
    static const arc_board_t name##_board = {                                                                   \
        .width = 256, .height = 224, .rotate = 90, .fps = 60.606f, .state_size = sizeof(state_t),               \
        .init = init, .reset = reset, .frame = frame, .render = render, .audio = audio,                         \
        .dips = name##_dips, .dip_default = {dip0, dip1, dip2}}

BOARD(scramble, 0x00, 0x00, 0, {"Lives", "3|4|5", 0, 0x03, {0x00, 0x01, 0x02}}, COINS);
BOARD(scobra, 0x01, 0x02, 0, {"Lives", "3|4", 0, 0x02, {0x00, 0x02}}, {"Continue", "Yes|No", 0, 0x01, {0x01, 0x00}});
BOARD(tazmania, 0x01, 0x0A, 0, {"Lives", "3|5", 0, 0x01, {0x01, 0x00}});
BOARD(losttomb, 0x01, 0x02, 0, {"Lives", "3|5", 0, 0x03, {0x01, 0x02}});
BOARD(anteater, 0x01, 0x0A, 0, {"Lives", "3|5", 0, 0x01, {0x01, 0x00}});
BOARD(turtles, 0x01, 0x00, 0, {"Lives", "3|4|5", 0, 0x03, {0x00, 0x01, 0x02}}, COINS);
BOARD(amidar, 0x03, 0x00, 0xFF, {"Lives", "3|4|5", 0, 0x03, {0x03, 0x02, 0x01}},
      {"Bonus life", "30000, 70000|50000, 80000", 1, 0x04, {0x00, 0x04}});
#define theend_board scramble_board

#define SET(id, title, variant, ...)                                                                            \
    static const arc_rom_t id##_roms[] = {__VA_ARGS__, {0}};                                                    \
    const arc_game_t arc_##id = {#id, NULL, title, &id##_board, variant, id##_roms,                             \
                                 {[R_CPU] = 0x8000, [R_SOUND] = 0x2000, [R_GFX] = 0x1000, [R_PROM] = 0x20}}
#define P8(file, crc, at) {file, crc, R_CPU, at, 0x800}
#define P(file, crc, at)  {file, crc, R_CPU, at, 0x1000}
#define A8(file, crc, at) {file, crc, R_SOUND, at, 0x800}
#define A(file, crc, at)  {file, crc, R_SOUND, at, 0x1000}
#define G(file1, crc1, file2, crc2) {file1, crc1, R_GFX, 0x000, 0x800}, {file2, crc2, R_GFX, 0x800, 0x800}
#define C(file, crc) {file, crc, R_PROM, 0x00, 0x20}

SET(scramble, "Scramble", V_SCRAMBLE,
    P8("s1.2d", 0xea35ccaa, 0x0000), P8("s2.2e", 0xe7bba1b3, 0x0800), P8("s3.2f", 0x12d7fc3e, 0x1000),
    P8("s4.2h", 0xb59360eb, 0x1800), P8("s5.2j", 0x4919a91c, 0x2000), P8("s6.2l", 0x26a4547b, 0x2800),
    P8("s7.2m", 0x0bb49470, 0x3000), P8("s8.2p", 0x6a5740e5, 0x3800),
    A8("ot1.5c", 0xbcd297f0, 0x0000), A8("ot2.5d", 0xde7912da, 0x0800), A8("ot3.5e", 0xba2fa933, 0x1000),
    G("c2.5f", 0x4708845b, "c1.5h", 0x11fd2887), C("c01s.6e", 0x4e3caeab));
SET(theend, "The End", V_THEEND,
    P8("ic13_1t.bin", 0x93e555ba, 0x0000), P8("ic14_2t.bin", 0x2de7ad27, 0x0800), P8("ic15_3t.bin", 0x035f750b, 0x1000),
    P8("ic16_4t.bin", 0x61286b5c, 0x1800), P8("ic17_5t.bin", 0x434a8f68, 0x2000), P8("ic18_6t.bin", 0xdc4cc786, 0x2800),
    A8("ic56_1.bin", 0x7a141f29, 0x0000), A8("ic55_2.bin", 0x218497c1, 0x0800),
    G("ic30_2c.bin", 0x68ccf7bf, "ic31_1c.bin", 0x4a48c999), C("6331-1j.86", 0x24652bc4));
SET(scobra, "Super Cobra", V_SCOBRA,
    P("epr1265.2c", 0xa0744b3f, 0x0000), P("2e", 0x8e7245cd, 0x1000), P("epr1267.2f", 0x47a4e6fb, 0x2000),
    P("2h", 0x7244f21c, 0x3000), P("epr1269.2j", 0xe1f8a801, 0x4000), P("2l", 0xd52affde, 0x5000),
    A8("5c", 0xd4346959, 0x0000), A8("5d", 0xcc025d95, 0x0800), A8("5e", 0x1628c53f, 0x1000),
    G("epr1274.5h", 0x64d113b4, "epr1273.5f", 0xa96316d3), C("82s123.6e", 0x9b87f90d));
SET(tazmania, "Tazz-Mania", V_TAZMANIA,
    P("2c.cpu", 0x932c5a06, 0x0000), P("2e.cpu", 0xef17ce65, 0x1000), P("2f.cpu", 0x43c7c39d, 0x2000),
    P("2h.cpu", 0xbe829694, 0x3000), P("2j.cpu", 0x6e197271, 0x4000), P("2k.cpu", 0xa1eb453b, 0x5000),
    A8("rom0.snd", 0xb8d741f1, 0x0000), G("5f.cpu", 0x2c5b612b, "5h.cpu", 0x3f5ff3ac), C("colr6f.cpu", 0xfce333c7));
SET(losttomb, "Lost Tomb", V_LOSTTOMB,
    P("2c", 0xd6176d2c, 0x0000), P("2e", 0xa5f55f4a, 0x1000), P("2f", 0x0169fa3c, 0x2000),
    P("2h-easy", 0x054481b6, 0x3000), P("2j", 0x249ee040, 0x4000), P("2l", 0xc7d2e608, 0x5000),
    P("2m", 0xbc4bc5b1, 0x6000), A8("5c", 0xb899be2a, 0x0000), A8("5d", 0x6907af31, 0x0800),
    G("5f", 0x61f137e7, "5h", 0x5581de5f), C("ltprom", 0x1108b816));
SET(anteater, "Anteater", V_ANTEATER,
    P("ra1-2c", 0x58bc9393, 0x0000), P("ra1-2e", 0x574fc6f6, 0x1000), P("ra1-2f", 0x2f7c1fe5, 0x2000),
    P("ra1-2h", 0xae8a5da3, 0x3000), A8("ra4-5c", 0x87300b4f, 0x0000), A8("ra4-5d", 0xaf4e5ffe, 0x0800),
    G("ra6-5f", 0x4c3f8a08, "ra6-5h", 0xb30c7c9f), C("colr6f.cpu", 0xfce333c7));
SET(turtles, "Turtles", V_TURTLES,
    P("turt_vid.2c", 0xec5e61fb, 0x0000), P("turt_vid.2e", 0xfd10821e, 0x1000), P("turt_vid.2f", 0xddcfc5fa, 0x2000),
    P("turt_vid.2h", 0x9e71696c, 0x3000), P("turt_vid.2j", 0xfcd49fef, 0x4000),
    A("turt_snd.5c", 0xf0c30f9a, 0x0000), A("turt_snd.5d", 0xaf5fc43c, 0x1000),
    G("turt_vid.5h", 0xe5999d52, "turt_vid.5f", 0xc3ffd655), C("turtles.clr", 0xf3ef02dd));
SET(amidar, "Amidar", V_AMIDAR,
    P("1.2c", 0x621b74de, 0x0000), P("2.2e", 0x38538b98, 0x1000), P("3.2f", 0x099ecb24, 0x2000),
    P("4.2h", 0xba149a93, 0x3000), P("5.2j", 0xeecc1abf, 0x4000),
    A("s1.5c", 0x8ca7b750, 0x0000), A("s2.5d", 0x9b5bdc0a, 0x1000),
    G("c2.5f", 0x2cfe5ede, "c2.5d", 0x57c4fd0d), C("amidar.clr", 0xf940dcc3));
