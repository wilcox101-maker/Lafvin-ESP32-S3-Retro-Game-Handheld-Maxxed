// Konami Scramble board and its relatives: Galaxian video with stars and shots, two 8255s, and a sound board
// with its own Z80 and two AY-3-8910. Scramble, The End, Super Cobra, Tazz-Mania, Lost Tomb, Anteater, Turtles, Amidar.
// And the board they all come from: Namco's Galaxian with its sound made of timers and gates, Moon Cresta on the
// same board with more graphics, and Jump Bug with one AY-3-8910 in place of the sound circuit.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
// Board facts: MAME src/mame/galaxian/galaxian.cpp and galaxian_v.cpp (BSD-3-Clause, Aaron Giles, Couriersud and
// others), src/devices/machine/i8255.cpp (BSD-3-Clause, Curt Coder) for what the 8255 does to its pins, and
// galaxian_a.cpp with src/devices/sound/disc_*.hxx (BSD-3-Clause, Couriersud, Derrick Renaud, K. Wilkins) for the
// Galaxian sound circuit: part values and the way MAME works each stage out.
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "arcade.h"

enum { R_CPU, R_SOUND, R_GFX = 3, R_PROM };
enum {
    V_SCRAMBLE, V_THEEND, V_SCOBRA, V_TAZMANIA, V_LOSTTOMB, V_ANTEATER, V_TURTLES, V_AMIDAR,
    V_GALAXIAN, V_MOONCRST, V_JUMPBUG, V_ARMORCAR, V_MOONWAR, V_RESCUE, V_MINEFLD, V_SUPERBON
};
enum { MAP_THEEND, MAP_SCOBRA, MAP_TURTLES, MAP_GALAXIAN, MAP_MOONCRST, MAP_JUMPBUG };
enum { PEN_BLUE = 32, PEN_BLACK, PEN_YELLOW, PEN_WHITE, PEN_MAGENTA, PEN_SHOT, PEN_BG = 40, PEN_STAR = 64, PEN_SHADE = 128 };

#define SOUND_CLOCK (14318181 / 8) // The sound CPU and the AYs share it
#define LINES       264
#define LINE_CYCLES 192 // 18.432 MHz / 6 = 3.072 MHz, 384 pixels of 6.144 MHz per line
#define STAR_PERIOD 131071
#define STARS       256

typedef struct
{
    uint8_t ctrl, out[3];
} ppi_t; // 8255 in mode 0, all the board uses

// The Galaxian sound circuit: what the program latched, and where each timer, capacitor and filter stands
typedef struct
{
    uint8_t lfo, fs[3], hit, fire, vol[2], pitch;
    uint8_t note_load, note_count, noise_bit, bg_high[3], fire_high;
    uint32_t note_frac, noise_frac, rng;
    float lfo_cap, bg_phase[3], bg_filter, fire_phase, fire_cv, fire_cap, fire_edge, hit_cap;
    float x1, x2, y1, y2, amp_cap;
} gal_t;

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
    uint8_t dial; // Moon War: the knob's counter (low four bits) and its last direction (bit 4)
    uint32_t sound_frac, sound_total; // Cycles handed to the sound CPU: fraction of the current line, and all
    ay_t ay[2];
    uint8_t bank[5];
    gal_t gal;
} state_t;

#define S     ((state_t *)arc.state)
#define MAIN  (&arc.cpu[0])
#define SOUND (&arc.cpu[1])

static arc_gfx_t tiles, sprites;
static uint32_t pressed;
static int variant, map_kind, line_now;
#define NAMCO (map_kind >= MAP_GALAXIAN) // No 8255s, no sound CPU, switches read 1 when closed
// Rescue and Minefield: Stern's later use of the Super Cobra board, with a shaded background behind the picture.
// MAME still runs them in its older driver, whose picture rules differ in small ways; they are followed here.
#define STERN (variant == V_RESCUE || variant == V_MINEFLD)
#define OLD_STARS 252
typedef struct { uint16_t x; uint8_t y, colour; } old_star_t;
static old_star_t *old_stars;
static uint32_t star_at[STARS]; // Where in the generator's cycle each star sits
static uint8_t star_colour[STARS];

// ---- Inputs ----

#define KEY(button, bit) \
    if (pressed & (button)) v &= ~(bit)

#define ON(button, bit) \
    if (pressed & (button)) v |= (bit)

static uint8_t namco_in(int port)
{
    uint8_t v = 0;
    if (port == 0)
    {
        ON(ARC_COIN, 0x01);
        ON(ARC_LEFT, 0x04);
        ON(ARC_RIGHT, 0x08);
        ON(ARC_FIRE, 0x10);
        if (variant == V_JUMPBUG)
        {
            ON(ARC_DOWN, 0x40);
            ON(ARC_UP, 0x80);
        }
        return v;
    }
    if (port == 1)
    {
        ON(ARC_START, 0x01);
        ON(ARC_START2, 0x02);
        return v | (arc.dip[0] & 0xC0);
    }
    return arc.dip[1] & 0x0F;
}

static uint8_t port_in(int port)
{
    uint8_t v = 0xFF;
    if (variant == V_MOONWAR) // A knob, and four buttons: fire A, thrust B, shield up, hyperflip down
    {
        if (port == 0)
        {
            v = 0xE0 | S->dial;
            KEY(ARC_COIN, 0x80);
            return v;
        }
        if (port == 1)
        {
            KEY(ARC_START, 0x04);
            KEY(ARC_START2, 0x08);
            KEY(ARC_DOWN, 0x10);
            KEY(ARC_UP, 0x20);
            KEY(ARC_FIRE2, 0x40);
            KEY(ARC_FIRE, 0x80);
            return (v & 0xFC) | (arc.dip[0] & 0x03);
        }
        return 0xF1 | (arc.dip[1] & 0x0E);
    }
    if (variant == V_SUPERBON) // Lost Tomb's wiring with one stick: A fires, B is "hold"
    {
        if (port == 0)
        {
            KEY(ARC_START2, 0x01);
            KEY(ARC_START, 0x02);
            KEY(ARC_UP, 0x04);
            KEY(ARC_DOWN, 0x08);
            KEY(ARC_RIGHT, 0x10);
            KEY(ARC_LEFT, 0x20);
            KEY(ARC_COIN, 0x80);
            return v;
        }
        if (port == 1)
        {
            KEY(ARC_FIRE2, 0x08);
            KEY(ARC_FIRE, 0x40);
            return (v & 0xFC) | (arc.dip[0] & 0x03);
        }
        return (v & 0xF1) | (arc.dip[1] & 0x0E);
    }
    if (STERN) // Two sticks, as Lost Tomb: the pad flies, and aims the gun while B is held; A is the bomb
    {
        bool aim = pressed & ARC_FIRE2;
        if (port == 0)
        {
            KEY(ARC_FIRE, 0x01);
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
            return (v & 0xFC) | (arc.dip[0] & 0x03);
        }
        KEY(ARC_START, 0x01);
        KEY(ARC_START2, 0x40);
        return (v & 0xF1) | (arc.dip[1] & 0x0E);
    }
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
    bool stick = variant != V_THEEND, two = variant <= V_SCOBRA || variant == V_ARMORCAR; // The End moves left and right only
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
    case V_RESCUE:
    case V_MINEFLD:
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
    case MAP_TURTLES:
        switch (a & 0xB800)
        {
        case 0x9800: return S->obj[a & 0xFF];
        case 0xB000: return ppi_read(0, a >> 4 & 3);
        case 0xB800: return ppi_read(1, a >> 4 & 3);
        }
        return v;
    case MAP_JUMPBUG:
        switch (a & 0xF800)
        {
        case 0x5000: return S->obj[a & 0xFF];
        case 0x6000: return namco_in(0);
        case 0x6800: return namco_in(1);
        case 0x7000: return namco_in(2);
        }
        if (a >= 0xB000) // A protection chip that answers at four addresses
            switch (a & 0xFFF)
            {
            case 0x114: return 0x4F;
            case 0x118: return 0xD3;
            case 0x214: return 0xCF;
            case 0x235: return 0x02;
            }
        return v;
    default: // Galaxian, and Moon Cresta with everything 4000 higher
        switch ((a - (map_kind == MAP_MOONCRST ? 0x4000 : 0)) & 0xF800)
        {
        case 0x5800: return S->obj[a & 0xFF];
        case 0x6000: return namco_in(0);
        case 0x6800: return namco_in(1);
        case 0x7000: return namco_in(2);
        }
        return v; // 7800: the watchdog, which this code does not have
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
        int vpos = 240 + line_now, hpos = (LINE_CYCLES - MAIN->r.cycles + 10) * 6;
        if (hpos >= LINE_CYCLES * 6) // The instruction ran over the end of the line
            hpos -= LINE_CYCLES * 6, vpos++;
        vpos %= LINES;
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

static void ay_data(int chip, uint8_t d);

static void gal_latch(int reg, uint8_t on)
{
    gal_t *g = &S->gal;
    switch (reg)
    {
    case 0:
    case 1:
    case 2: g->fs[reg] = on; break;
    case 3: g->hit = on; break;
    case 5: g->fire = on; break;
    case 6:
    case 7: g->vol[reg - 6] = on; break;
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
    case MAP_JUMPBUG:
        switch (a & 0xF800)
        {
        case 0x5000: S->obj[a & 0xFF] = d; break;
        case 0x5800:
            if (a & 0x100)
                S->ay[0].latch = d;
            else
                ay_data(0, d);
            break;
        case 0x6000:
            if ((a & 7) >= 2 && (a & 7) <= 6)
                S->bank[(a & 7) - 2] = d;
            break;
        case 0x7000: latch_w(a & 7, d); break;
        }
        break;
    case MAP_GALAXIAN:
    case MAP_MOONCRST:
    {
        bool moon = map_kind == MAP_MOONCRST;
        switch ((a - (moon ? 0x4000 : 0)) & 0xF800)
        {
        case 0x5800: S->obj[a & 0xFF] = d; break;
        case 0x6000: // Lamps and coin counter, or Moon Cresta's graphics bank, then the speed of the background hum
            if (a & 4)
                S->gal.lfo = (S->gal.lfo & ~(1 << (a & 3))) | (d & 1) << (a & 3);
            else if (moon && (a & 3) < 3)
                S->bank[a & 3] = d;
            break;
        case 0x6800: gal_latch(a & 7, d & 1); break;
        case 0x7000:
            if (moon && !(a & 7)) // Its interrupt switch sits one address lower
                irq_enable(d);
            else if (moon ? (a & 7) != 1 : true)
                latch_w(a & 7, d);
            break;
        case 0x7800: S->gal.pitch = d; break;
        }
        break;
    }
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
    if (NAMCO)
    {
        z80_map(MAIN, 0x0000, 0x3FFF, arc.rom[R_CPU], NULL);
        if (map_kind == MAP_JUMPBUG)
        {
            z80_map(MAIN, 0x8000, 0xAFFF, arc.rom[R_CPU] + 0x8000, NULL);
            z80_map(MAIN, 0x4000, 0x47FF, S->ram, S->ram);
            z80_map(MAIN, 0x4800, 0x4BFF, S->vram, S->vram);
            z80_map(MAIN, 0x4C00, 0x4FFF, S->vram, S->vram);
        }
        else
        {
            int base = map_kind == MAP_MOONCRST ? 0x8000 : 0x4000;
            for (int m = 0; m < 0x800; m += 0x400)
            {
                z80_map(MAIN, base + m, base + m + 0x3FF, S->ram, S->ram);
                z80_map(MAIN, base + 0x1000 + m, base + 0x13FF + m, S->vram, S->vram);
            }
        }
        return;
    }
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
        if (variant == V_RESCUE)
            from = (i & 0xA7F) | (B(3) ^ B(10)) << 7 | (B(1) ^ B(7)) << 8 | (B(0) ^ B(8)) << 10;
        else if (variant == V_MINEFLD)
            from = (i & 0xD5F) | (B(3) ^ B(7)) << 5 |
                   (B(2) ^ B(9) ^ (B(0) & B(5)) ^ (B(3) & B(7) & (B(0) ^ B(5)))) << 7 | (B(0) ^ B(5) ^ (B(3) & B(7))) << 9;
        else if (variant == V_ANTEATER)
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

// ---- The Galaxian sound circuit ----
// Four voices: a note from a counter chain, a hum from three 555 timers swept by a slow fourth, the player's shot
// (another 555, pushed about by noise) and the hit (noise through a filter). Each stage is worked out the way
// MAME's discrete sound code does it, with the part values of its galaxian_a.cpp; the noise itself is this code's.

static float gal_dac[16], gal_dt, gal_a1, gal_a2, gal_b0, gal_in, gal_offset;
static float k_bg, k_fire_env, k_hit_env, k_fire_cv, k_edge, k_amp;
static uint32_t note_step, noise_step;

static void gal_init(void)
{
    static const double ladder[4] = {1e6, 470e3, 220e3, 100e3};
    double rate = arc.sample_rate, dt = 1 / rate, g = 1 / 15e3 + 1 / 330e3;
    for (int b = 0; b < 4; b++)
        g += 1 / ladder[b];
    for (int i = 0; i < 16; i++)
    {
        double current = 4.4 / 15e3; // 5 V less a diode, through 15k
        for (int b = 0; b < 4; b++)
            if (i >> b & 1)
                current += 4.0 / ladder[b];
        gal_dac[i] = current / g;
    }
    // The hit's band-pass filter: 150k and 22k in, 470k across, two 0.01 uF
    double rt = 1 / (1 / 150e3 + 1 / 22e3), fc = 1 / (2 * M_PI * sqrt(rt * 470e3 * 1e-16));
    double d = 2e-8 / sqrt(470e3 / rt * 1e-16), gain = -470e3 / rt * 0.5;
    double wc = rate * 2 * tan(M_PI * fc / rate), t2 = 2 * rate, den = t2 * t2 + d * wc * t2 + wc * wc;
    gal_a1 = 2 * (wc * wc - t2 * t2) / den;
    gal_a2 = (t2 * t2 - d * wc * t2 + wc * wc) / den;
    gal_b0 = gain * d * wc * t2 / den;
    gal_in = rt / 150e3, gal_offset = -2.0 * rt / 150e3 - 2.0 * rt / 22e3; // Against the 2 V the amplifier rests at
    gal_dt = dt;
    k_bg = 1 - exp(-dt / (10e3 / 3 * 0.1e-6));
    k_fire_env = 1 - exp(-dt / (100e3 * 1e-6));
    k_hit_env = 1 - exp(-dt / (172e3 * 2.2e-6));
    k_fire_cv = 1 - exp(-dt / (2.2e3 * 47e-6));
    k_edge = 1 - exp(-dt / ((variant == V_MOONCRST ? 2200.0 : 1 / (1 / 2200.0 + 1 / 10e3)) * 0.01e-6));
    k_amp = 1 - exp(-dt / (100e3 * 0.1e-6));
    note_step = (uint32_t)(1536000.0 * 65536 / rate);
    noise_step = (uint32_t)(7920.0 * 65536 / rate); // The noise is looked at once every other line
}

// A 555 running free for one sample: returns the part of the sample its output was high
static inline float timer_555(float *phase, uint8_t *high, float t_high, float t_low)
{
    float left = gal_dt, sum = 0;
    for (;;)
    {
        float t = *high ? t_high : t_low, rest = (1 - *phase) * t;
        if (left < rest)
        {
            *phase += left / t;
            return (*high ? sum + left : sum) / gal_dt;
        }
        if (*high)
            sum += rest;
        left -= rest, *high ^= 1, *phase = 0;
    }
}

static void gal_mix(int16_t *out, int count)
{
    gal_t *g = &S->gal;
    static const float bg_charge[3] = {570e3f * 0.01e-6f, 430e3f * 0.01e-6f, 320e3f * 0.01e-6f};
    static const float bg_discharge[3] = {470e3f * 0.00693e-6f, 330e3f * 0.00693e-6f, 220e3f * 0.00693e-6f};
    bool moon = variant == V_MOONCRST;
    float bg_log = 0, fire_log = 0;
    bool bg_runs = false, fire_runs = false;
    for (int n = 0; n < count; n++)
    {
        // Note: 1.536 MHz into an 8-bit counter that reloads from the pitch latch, then a 4-bit counter
        g->note_frac += note_step;
        uint32_t clocks = g->note_frac >> 16;
        g->note_frac &= 0xFFFF;
        if (g->pitch != 0xFF)
        {
            while (clocks >= 256u - g->note_load)
                clocks -= 256u - g->note_load, g->note_load = g->pitch, g->note_count++;
            g->note_load += clocks;
        }
        float qa = (g->note_count & 1) ? 4.f : 0, qc = (g->note_count & 4) ? 4.f : 0, qd = (g->note_count & 8) ? 4.f : 0;
        g->noise_frac += noise_step;
        if (g->noise_frac >> 16)
        {
            g->noise_frac &= 0xFFFF;
            for (int i = 0; i < 16; i++)
                g->rng = ((g->rng << 1) | (((g->rng >> 4) ^ ~(g->rng >> 16)) & 1)) & 0x1FFFF;
            g->noise_bit = g->rng & 1;
        }
        // Hum: a slow sawtooth, quicker the lower the four-bit latch's voltage, bends three timers together
        float current = (5 - 0.7f - gal_dac[g->lfo & 15]) / 100e3f;
        if (current > 0)
        {
            g->lfo_cap += current * gal_dt / 1e-6f;
            if (g->lfo_cap >= 10.f / 3)
                g->lfo_cap = 5.f / 3;
        }
        if (!(n & 7))
        {
            float cv = g->lfo_cap * (10 / 7.0149f) - 50.f / 47;
            cv = cv < 0 ? 0 : cv > 5 ? 5 : cv;
            bg_runs = cv >= 0.25f && cv < 4.9f;
            if (bg_runs && (g->fs[0] | g->fs[1] | g->fs[2]))
                bg_log = logf((5 - cv / 2) / (5 - cv));
            cv = 0.18033f * 4 * g->noise_bit + 0.81967f * g->fire_cv;
            fire_runs = cv >= 0.25f && cv < 4.9f;
            if (fire_runs)
                fire_log = logf((5 - cv / 2) / (5 - cv));
        }
        float bg = 0;
        for (int k = 0; k < 3; k++)
        {
            if (!g->fs[k])
                g->bg_phase[k] = 0, g->bg_high[k] = 1;
            else if (bg_runs)
                bg += timer_555(&g->bg_phase[k], &g->bg_high[k], bg_charge[k] * bg_log, bg_discharge[k]);
            else
                bg += g->bg_high[k];
        }
        g->bg_filter += (bg * (4.5f / 3) - g->bg_filter) * k_bg;
        // Shot: the timer's pitch climbs as a capacitor empties; its output chops a level that dies away
        g->fire_cv += ((g->fire ? 0 : 4.f) - g->fire_cv) * k_fire_cv;
        if (fire_runs)
            timer_555(&g->fire_phase, &g->fire_high, 320e-6f * fire_log, 152.5e-6f);
        float level = g->fire ? 3.3f : 0, diff = level - g->fire_cap, fire = 0;
        if (g->fire_high) // Taken as on or off for the whole sample, as MAME does
            g->fire_cap += diff < 0 ? diff * k_fire_env : diff, fire = g->fire_cap;
        else if (diff > 0)
            g->fire_cap = level;
        g->fire_edge += (fire - g->fire_edge) * k_edge;
        fire -= g->fire_edge;
        // Hit: noise chops a level that dies away, then the band-pass filter
        level = g->hit ? 3.3f : 0, diff = level - g->hit_cap;
        float hit = 0;
        if (g->noise_bit)
            g->hit_cap += diff < 0 ? diff * k_hit_env : diff, hit = g->hit_cap;
        else if (diff > 0)
            g->hit_cap = level;
        float x = hit * gal_in + gal_offset;
        float y = -gal_a1 * g->y1 - gal_a2 * g->y2 + gal_b0 * (x - g->x2) + 2.f;
        y = y < 0 ? 0 : y > 3.5f ? 3.5f : y;
        g->x2 = g->x1, g->x1 = x, g->y2 = g->y1, g->y1 = y - 2.f;
        // The mixing resistors; two of them are switched in by the volume latches
        float i = qa / 33e3f + qc / 22e3f, r = 1 / 33e3f + 1 / 22e3f, v;
        if (g->vol[0])
            i += qc / 10e3f, r += 1 / 10e3f;
        if (g->vol[1])
            i += qd / 15e3f, r += 1 / 15e3f;
        if (moon) // One stage on Moon Cresta's board
        {
            i += g->bg_filter / 15e3f + y / 1320.f + fire / 2200.f;
            v = i / (r + 1 / 15e3f + 1 / 1320.f + 1 / 2200.f);
        }
        else
        {
            v = (i + g->bg_filter / 5100.f) / (r + 1 / 5100.f);
            v = (v / 5100.f + y / 1320.f + fire / 2200.f) / (1 / 5100.f + 1 / 1320.f + 1 / 2200.f + 1 / 10e3f);
        }
        g->amp_cap += (v - g->amp_cap) * k_amp;
        int32_t sample = (int32_t)((v - g->amp_cap) * 32767);
        out[n] = sample > 32767 ? 32767 : sample < -32768 ? -32768 : sample;
    }
}

// The older driver's colours, stars and shaded background (MAME galaxold_v.cpp)
static bool old_init(void)
{
    static const uint8_t star_level[4] = {0x00, 0x88, 0xCC, 0xFF};
    for (int i = 0; i < 32; i++)
    {
        uint8_t v = arc.rom[R_PROM][i];
        int r = 0x21 * (v & 1) + 0x47 * (v >> 1 & 1) + 0x97 * (v >> 2 & 1);
        int g = 0x21 * (v >> 3 & 1) + 0x47 * (v >> 4 & 1) + 0x97 * (v >> 5 & 1);
        int b = 0x52 * (v >> 6 & 1) + 0xAD * (v >> 7);
        arc.palette[i] = r << 16 | g << 8 | b;
    }
    arc.palette[PEN_SHOT] = 0xEFEF00;
    for (int i = 0; i < 64; i++)
        arc.palette[PEN_STAR + i] = star_level[i & 3] << 16 | star_level[i >> 2 & 3] << 8 | star_level[i >> 4 & 3];
    // Rescue: 128 steps of blue. Minefield: blue, then 120 steps of brown; at two columns a step, which is finer
    // than the kit's screen shows, so that both fit the 256 colours a picture has here
    if (variant == V_RESCUE)
        for (int i = 0; i < 128; i++)
            arc.palette[PEN_SHADE + i] = i << 8 | i * 2;
    else
        for (int k = 0; k < 64; k++)
        {
            int i = k * 2;
            arc.palette[PEN_SHADE + k] = i << 8 | i * 2;
            arc.palette[PEN_SHADE + 64 + k] = (i * 3 / 2) << 16 | (i * 3 / 4) << 8 | i / 2;
        }
    // The star generator as that driver steps it: 252 stars in a 512 by 256 field
    if (!old_stars && !(old_stars = arc_alloc(OLD_STARS * sizeof(old_star_t), false)))
        return false;
    uint32_t generator = 0;
    int n = 0;
    for (int y = 0; y < 256; y++)
        for (int x = 0; x < 512; x++)
        {
            generator = (generator << 1) | (((~generator >> 16) ^ (generator >> 4)) & 1);
            int colour = ~(generator >> 8) & 0x3F;
            if (((~generator >> 16) & 1) && (generator & 0xFF) == 0xFF && colour && n < OLD_STARS)
                old_stars[n++] = (old_star_t){x, y, colour};
        }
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
    static const uint8_t kinds[] = {MAP_THEEND, MAP_THEEND,  MAP_SCOBRA,   MAP_SCOBRA,   MAP_SCOBRA,  MAP_SCOBRA,
                                    MAP_TURTLES, MAP_TURTLES, MAP_GALAXIAN, MAP_MOONCRST, MAP_JUMPBUG,
                                    MAP_SCOBRA,  MAP_SCOBRA,  MAP_SCOBRA,   MAP_SCOBRA,   MAP_SCOBRA};
    variant = arc.game->variant;
    map_kind = kinds[variant];
    if ((variant == V_ANTEATER || variant == V_LOSTTOMB || STERN) && !decode_gfx())
        return false;
    if (variant == V_SUPERBON) // The first ROM is XORed by two address lines (worked out by Chris Hardy, in MAME)
        for (int i = 0; i < 0x1000; i++)
            arc.rom[R_CPU][i] ^= (i & 0x200) ? ((i & 0x80) ? 0x10 : 0x12) : ((i & 0x80) ? 0x82 : 0x92);
    if (variant == V_MOONCRST) // Its program ROMs have data lines crossed and flipped by the data itself
        for (int i = 0; i < 0x4000; i++)
        {
            uint8_t d = arc.rom[R_CPU][i], v = d ^ ((d & 0x02) ? 0x40 : 0) ^ ((d & 0x20) ? 0x04 : 0);
            if (!(i & 1))
                v = (v & 0xBB) | (v & 0x04) << 4 | (v & 0x40) >> 4;
            arc.rom[R_CPU][i] = v;
        }
    // Two bit planes, each half of the graphics ROMs, however many of those the board has
    arc_gfx_layout_t tile_sized = tile_layout, sprite_sized = sprite_layout;
    uint32_t gfx_size = arc.game->region_size[R_GFX];
    tile_sized.count = gfx_size / 16, sprite_sized.count = gfx_size / 64;
    tile_sized.plane[1] = sprite_sized.plane[1] = gfx_size * 4;
    if (!arc_decode_gfx(&tiles, arc.rom[R_GFX], &tile_sized) ||
        !arc_decode_gfx(&sprites, arc.rom[R_GFX], &sprite_sized))
        return false;
    gal_init();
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
    if (STERN && !old_init())
        return false;
    map();
    return true;
}

static void reset(void)
{
    ay_reset(&S->ay[0]), ay_reset(&S->ay[1]);
    if (!NAMCO)
        ppi_mode(0, 0x9B), ppi_mode(1, 0x9B);
    S->gal.bg_high[0] = S->gal.bg_high[1] = S->gal.bg_high[2] = S->gal.fire_high = 1;
}

static void frame(uint32_t buttons)
{
    pressed = buttons;
    if (variant == V_MOONWAR) // One bar of the knob's wheel a frame while the pad is held, as MAME's keys turn it
    {
        if (buttons & ARC_RIGHT)
            S->dial = 0x10 | ((S->dial + 1) & 0x0F);
        else if (buttons & ARC_LEFT)
            S->dial = (S->dial + 1) & 0x0F;
    }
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
        if (NAMCO)
            continue;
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
    bool drift = variant == V_THEEND || NAMCO; // Their stars do not blink
    int width = variant == V_JUMPBUG ? 232 : 256; // Jump Bug keeps them out of its score column
    int blink = drift ? 3 : s->blink & 3;
    for (int n = 0; n < STARS; n++)
    {
        uint32_t at = drift ? (star_at[n] + STAR_PERIOD - s->star_origin) % STAR_PERIOD : star_at[n];
        int y = at >> 9, x = (at & 511) >> 1;
        if (y < 16 || y >= 240 || x >= width || !((y ^ (x >> 3)) & 1) || !(star_colour[n] & blink_mask[blink]) ||
            (blink == 2 && !(y & 2)))
            continue;
        fb[(y - 16) * pitch + x] = PEN_STAR + star_colour[n];
    }
}

static void draw_shot(uint8_t *fb, int pitch, int which, int x, int y)
{
    int from = x - 4, to = x - 1, pen = which == 7 ? PEN_YELLOW : PEN_WHITE;
    if (map_kind == MAP_SCOBRA || variant == V_SCRAMBLE || variant == V_JUMPBUG) // Two pixels, all yellow
        from = x - 6, to = x - 5, pen = PEN_YELLOW;
    else if (variant == V_THEEND && which == 7) // Green and blue guns exchanged
        pen = PEN_MAGENTA;
    for (x = from; x <= to; x++)
        if (x >= 0 && x < 256)
            fb[y * pitch + x] = pen;
}

static inline void old_dot(uint8_t *fb, int pitch, int x, int y, int pen)
{
    if (x >= 0 && x < 256 && y >= 16 && y < 240)
        fb[(y - 16) * pitch + x] = pen;
}

// Rescue and Minefield, as MAME's older driver draws them: shade, stars on the upper half, characters, shots, sprites
static void render_old(uint8_t *fb, int pitch)
{
    const state_t *s = S;
    static const arc_clip_t full = {0, 0, 255, 223};
    static const uint8_t straight[32] = {0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15,
                                         16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31};
    uint8_t shade[256];
    for (int x = 0; x < 256; x++) // The shade does not turn round with the picture
        shade[x] = !s->bg_on ? PEN_BLACK
                   : variant == V_RESCUE ? PEN_SHADE + (x < 128 ? x : x < 248 ? x - 120 : 0)
                   : PEN_SHADE + (x < 128 ? x / 2 : x < 248 ? 64 + (x - 128) / 2 : 0);
    for (int y = 0; y < 224; y++)
        memcpy(fb + y * pitch, shade, 256);
    if (s->stars_on)
        for (int n = 0; n < OLD_STARS; n++)
        {
            int x = old_stars[n].x >> 1, y = old_stars[n].y, colour = old_stars[n].colour, blink = s->blink & 3;
            if (x >= 128 || !((y ^ (x >> 3)) & 1) || (blink == 0 && !(colour & 1)) || (blink == 1 && !(colour & 4)) ||
                (blink == 2 && !(y & 2)))
                continue;
            old_dot(fb, pitch, s->flip_x ? 255 - x : x, s->flip_y ? 255 - y : y, PEN_STAR + colour);
        }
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
                arc_draw_mask(fb, pitch, &full, &tiles, s->vram[row * 32 + col], pens, -1, s->flip_x, s->flip_y, x, y - 16);
        }
    }
    for (int n = 0; n < 8; n++) // Shots: two pixels square, all eight wherever they are
    {
        const uint8_t *shot = s->obj + 0x60 + n * 4;
        int y = 255 - shot[1], x = 255 - shot[3] - 6;
        if (s->flip_y)
            y = 255 - y;
        for (int i = 0; i < 4; i++)
            old_dot(fb, pitch, x + (i & 1), y + (i >> 1), PEN_SHOT);
    }
    arc_clip_t clip = full;
    if (s->flip_x)
        clip.x1 = 238;
    else
        clip.x0 = 17;
    for (int n = 7; n >= 0; n--)
    {
        const uint8_t *o = s->obj + 0x40 + n * 4;
        uint8_t x = o[3] + 1, y = o[0];
        bool fx = o[1] & 0x40, fy = o[1] & 0x80;
        if (s->flip_x) x = 240 - x, fx = !fx;
        if (s->flip_y) fy = !fy;
        else y = 240 - y;
        if (n < 3)
            y++;
        arc_draw_mask(fb, pitch, &clip, &sprites, o[1] & 0x3F, straight + (o[2] & 7) * 4, -1, fx, fy, x, y - 16);
    }
}

static void render(uint8_t *fb, int pitch)
{
    const state_t *s = S;
    static const arc_clip_t full = {0, 0, 255, 223};
    if (STERN)
    {
        render_old(fb, pitch);
        return;
    }
    static const uint8_t straight[32] = {0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15,
                                         16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31};
    int back = map_kind == MAP_TURTLES ? PEN_BG + s->bg_rgb
               : map_kind == MAP_SCOBRA || variant == V_SCRAMBLE ? (s->bg_on ? PEN_BLUE : PEN_BLACK) : PEN_BLACK;
    const uint8_t *bank = s->bank;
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
            if (y <= 8 || y >= 240)
                continue;
            int code = s->vram[row * 32 + col];
            if ((code & 0xC0) == 0x80) // Moon Cresta and Jump Bug: a quarter of the characters comes from a bank
            {
                if (variant == V_MOONCRST && bank[2])
                    code = ((code & 0x3F) | bank[0] << 6 | bank[1] << 7 | 0x100) % tiles.count;
                else if (variant == V_JUMPBUG && (bank[2] & 1))
                    code += 128 + ((bank[0] & 1) << 6) + ((bank[1] & 1) << 7) + ((~bank[4] & 1) << 8);
            }
            arc_draw_mask(fb, pitch, &full, &tiles, code, pens, -1, s->flip_x, s->flip_y, x, y - 16);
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
        int code = o[1] & 0x3F;
        if ((code & 0x30) == 0x20)
        {
            if (variant == V_MOONCRST && bank[2])
                code = ((code & 0x0F) | bank[0] << 4 | bank[1] << 5 | 0x40) % sprites.count;
            else if (variant == V_JUMPBUG && (bank[2] & 1))
                code += 32 + ((bank[0] & 1) << 4) + ((bank[1] & 1) << 5) + ((~bank[4] & 1) << 6);
        }
        arc_draw_mask(fb, pitch, &clip, &sprites, code, straight + (o[2] & 7) * 4, -1, fx, fy, x, y - 16);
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
    if (map_kind == MAP_GALAXIAN || map_kind == MAP_MOONCRST)
    {
        gal_mix(out, count);
        return;
    }
    int32_t mix[count];
    memset(mix, 0, sizeof(mix));
    if (variant == V_JUMPBUG)
    {
        ay_mix(&S->ay[0], 1536000, mix, count, arc.sample_rate);
        for (int i = 0; i < count; i++)
            out[i] = mix[i] * 3 / 4; // Level by MAME's
        return;
    }
    int load = STERN ? AY_LOAD_PLAIN : AY_LOAD_KONAMI; // MAME's older driver takes the chips straight to the speaker
    ay_mix_load(&S->ay[0], SOUND_CLOCK, mix, count, arc.sample_rate, load);
    ay_mix_load(&S->ay[1], SOUND_CLOCK, mix, count, arc.sample_rate, load);
    bool mute = S->control & 0x10;
    for (int i = 0; i < count; i++)
        out[i] = mute ? 0 : STERN ? mix[i] * 6 / 25 : mix[i] * 7 / 10; // Levels by MAME's, the second after its filter model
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
BOARD(armorcar, 0x01, 0x0A, 0, {"Lives", "3|5", 0, 0x01, {0x01, 0x00}});
BOARD(moonwar, 0x00, 0x02, 0, {"Lives", "3|4|5", 0, 0x03, {0x00, 0x01, 0x02}});
BOARD(rescue, 0x01, 0x02, 0, {"Lives", "3|5", 0, 0x01, {0x01, 0x00}}, {"Difficulty", "Easy|Hard", 1, 0x08, {0x00, 0x08}});
BOARD(minefld, 0x01, 0x0E, 0, {"Lives", "3|5", 0, 0x01, {0x01, 0x00}},
      {"Difficulty", "Easy|Medium|Hard|Hardest", 1, 0x0C, {0x0C, 0x08, 0x04, 0x00}});
BOARD(superbon, 0x01, 0x02, 0, {"Lives", "3|5", 0, 0x03, {0x01, 0x02}});
BOARD(tazmania, 0x01, 0x0A, 0, {"Lives", "3|5", 0, 0x01, {0x01, 0x00}});
BOARD(losttomb, 0x01, 0x02, 0, {"Lives", "3|5", 0, 0x03, {0x01, 0x02}});
BOARD(anteater, 0x01, 0x0A, 0, {"Lives", "3|5", 0, 0x01, {0x01, 0x00}});
BOARD(turtles, 0x01, 0x00, 0, {"Lives", "3|4|5", 0, 0x03, {0x00, 0x01, 0x02}}, COINS);
BOARD(amidar, 0x03, 0x00, 0xFF, {"Lives", "3|4|5", 0, 0x03, {0x03, 0x02, 0x01}},
      {"Bonus life", "30000, 70000|50000, 80000", 1, 0x04, {0x00, 0x04}});
#define theend_board scramble_board
BOARD(galaxian, 0x00, 0x04, 0, {"Lives", "2|3", 1, 0x04, {0x00, 0x04}},
      {"Bonus life", "7000|10000|12000|20000", 1, 0x03, {0x00, 0x01, 0x02, 0x03}},
      {"Coins per game", "1|2", 0, 0xC0, {0x00, 0x40}});
BOARD(mooncrst, 0x80, 0x00, 0, {"Bonus life", "30000|50000", 0, 0x40, {0x00, 0x40}});
BOARD(jumpbug, 0x00, 0x01, 0, {"Lives", "3|4|5", 1, 0x03, {0x01, 0x02, 0x03}},
      {"Difficulty", "Easy|Hard", 0, 0x40, {0x00, 0x40}});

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
SET(armorcar, "Armored Car", V_ARMORCAR,
    P("cpu.2c", 0x0d7bfdfb, 0x0000), P("cpu.2e", 0x76463213, 0x1000), P("cpu.2f", 0x2cc6d5f0, 0x2000),
    P("cpu.2h", 0x61278dbb, 0x3000), P("cpu.2j", 0xfb158d8c, 0x4000), A8("sound.5c", 0x54ee7753, 0x0000),
    A8("sound.5d", 0x5218fec0, 0x0800), G("cpu.5f", 0x8a3da4d1, "cpu.5h", 0x85bdb113), C("82s123.6e", 0x9b87f90d));
SET(moonwar, "Moon War", V_MOONWAR,
    P("mw2.2c", 0x7c11b4d9, 0x0000), P("mw2.2e", 0x1b6362be, 0x1000), P("mw2.2f", 0x4fd8ba4b, 0x2000),
    P("mw2.2h", 0x56879f0d, 0x3000), A8("moon_war_ii_ra20_5c.5c", 0xc26231eb, 0x0000),
    A8("moon_war_ii_ra20_5d.5d", 0xbb48a646, 0x0800),
    G("moon_war_ii_ra20_5f.5f", 0xc5fa1aa0, "moon_war_ii_ra20_5h.5h", 0xa6ccc652),
    C("moonwar_ii_color_6ea1.6e", 0x99614c6c));
SET(rescue, "Rescue", V_RESCUE,
    P("rb15acpu.bin", 0xd7e654ba, 0x0000), P("rb15bcpu.bin", 0xa93ea158, 0x1000), P("rb15ccpu.bin", 0x058cd3d0, 0x2000),
    P("rb15dcpu.bin", 0xd6505742, 0x3000), P("rb15ecpu.bin", 0x604df3a4, 0x4000), A8("rb15csnd.bin", 0x8b24bf17, 0x0000),
    A8("rb15dsnd.bin", 0xd96e4fb3, 0x0800), G("rb15fcpu.bin", 0x4489d20c, "rb15hcpu.bin", 0x5512c547),
    C("rescue.clr", 0x40c6bcbd));
SET(minefld, "Minefield", V_MINEFLD,
    P("ma22c", 0x1367a035, 0x0000), P("ma22e", 0x68946d21, 0x1000), P("ma22f", 0x7663aee5, 0x2000),
    P("ma22h", 0x9787475d, 0x3000), P("ma22j", 0x2ceceb54, 0x4000), P("ma22l", 0x85138fc9, 0x5000),
    A8("ma15c", 0x8bef736b, 0x0000), A8("ma15d", 0xf67b3f97, 0x0800), G("ma15f", 0x9f703006, "ma15h", 0xed0dccb1),
    C("minefld.clr", 0x1877368e));
SET(superbon, "Agent Super Bond", V_SUPERBON,
    P("2d.cpu", 0x60c0ba18, 0x0000), P("2e.cpu", 0xddcf44bf, 0x1000), P("2f.cpu", 0xbb66c2d5, 0x2000),
    P("2h.cpu", 0x74f4f04d, 0x3000), P("2j.cpu", 0x78effb08, 0x4000), P("2l.cpu", 0xe9dcecbd, 0x5000),
    P("2m.cpu", 0x3ed0337e, 0x6000), A8("5c", 0xb899be2a, 0x0000), A8("5d.snd", 0x80640a04, 0x0800),
    G("5f.cpu", 0x5b9d4686, "5h.cpu", 0x58c29927), C("82s123.6e", 0x9b87f90d));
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

#define NAMCO_SET(id, title, variant, cpu, gfx, ...)                                                            \
    static const arc_rom_t id##_roms[] = {__VA_ARGS__, {0}};                                                    \
    const arc_game_t arc_##id = {#id, NULL, title, &id##_board, variant, id##_roms,                             \
                                 {[R_CPU] = cpu, [R_GFX] = gfx, [R_PROM] = 0x20}}
#define G8(file, crc, at) {file, crc, R_GFX, at, 0x800}

NAMCO_SET(galaxian, "Galaxian", V_GALAXIAN, 0x4000, 0x1000,
          P8("galmidw.u", 0x745e2d61, 0x0000), P8("galmidw.v", 0x9c999a40, 0x0800), P8("galmidw.w", 0xb5894925, 0x1000),
          P8("galmidw.y", 0x6b3ca10b, 0x1800), P8("7l", 0x1b933207, 0x2000),
          G("1h.bin", 0x39fb43a4, "1k.bin", 0x7e3f56a2), C("6l.bpr", 0xc3ac9467));
NAMCO_SET(mooncrst, "Moon Cresta", V_MOONCRST, 0x4000, 0x2000,
          P8("mc1", 0x7d954a7a, 0x0000), P8("mc2", 0x44bb7cfa, 0x0800), P8("mc3", 0x9c412104, 0x1000),
          P8("mc4", 0x7e9b1ab5, 0x1800), P8("mc5.7r", 0x16c759af, 0x2000), P8("mc6.8d", 0x69bcafdb, 0x2800),
          P8("mc7.8e", 0xb50dbc46, 0x3000), P8("mc8", 0x18ca312b, 0x3800),
          G8("mcs_b", 0xfb0f1f81, 0x0000), G8("mcs_d", 0x13932a15, 0x0800), G8("mcs_a", 0x631ebb5a, 0x1000),
          G8("mcs_c", 0x24cfd145, 0x1800), C("mmi6331.6l", 0x6a0c7d87));
NAMCO_SET(jumpbug, "Jump Bug", V_JUMPBUG, 0xB000, 0x3000,
          P("jb1", 0x415aa1b7, 0x0000), P("jb2", 0xb1c27510, 0x1000), P("jb3", 0x97c24be2, 0x2000),
          P("jb4", 0x66751d12, 0x3000), P("jb5", 0xe2d66faf, 0x8000), P("jb6", 0x49e0bdfd, 0x9000),
          P8("jb7", 0x83d71302, 0xA000),
          G8("jbl", 0x9a091b0a, 0x0000), G8("jbm", 0x8a0fc082, 0x0800), G8("jbn", 0x155186e0, 0x1000),
          G8("jbi", 0x7749b111, 0x1800), G8("jbj", 0x06e8d7df, 0x2000), G8("jbk", 0xb8dbddf3, 0x2800),
          C("l06_prom.bin", 0x6a0c7d87));
