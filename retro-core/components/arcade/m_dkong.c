// Nintendo Donkey Kong board (TKG-04): Z80, an 8257 that copies the sprite list, an 8035 for the tunes, and
// transistor circuits for the walk, jump and stomp sounds.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
// Board facts: MAME src/mame/nintendo/dkong.cpp, dkong_v.cpp and dkong_a.cpp (BSD-3-Clause, Couriersud),
// src/devices/machine/i8257.cpp (BSD-3-Clause, Curt Coder, Carl), src/emu/resnet.cpp (BSD-3-Clause, Couriersud) for
// the colour circuit, src/lib/util/palette.cpp (BSD-3-Clause, Aaron Giles) for the brightness scaling MAME applies.
// The three sound circuits are a simpler model built from the part values and circuit descriptions in dkong_a.cpp.
#include <math.h>
#include <string.h>
#include "arcade.h"
#include "mcs48.h"

enum { R_CPU, R_SOUND, R_TILES = 3, R_SPRITES, R_PROM };

#define LINES       264
#define LINE_CYCLES 192 // 61.44 MHz / 20 = 3.072 MHz, 384 pixels of 6.144 MHz per line
#define MCU_LINE    25  // 6 MHz / 15 = 400 kHz
#define MCU_FRAME   (LINES * MCU_LINE)

typedef struct
{
    uint16_t address, count;
    uint8_t mode; // 1: port to memory, 2: memory to port
} dma_channel_t;

typedef struct
{
    float cv, phase, lfo, step, duty;
    uint32_t n;
} vco_t; // A 555 whose pitch a slow oscillator and the sound's own switch pull about

typedef struct
{
    uint8_t ram[0xC00], sprite_ram[0x400], vram[0x400];
    uint8_t nmi_mask, nmi_line, flip, sprite_bank, palette_bank;
    uint8_t latch_3d, latch_6h, p1, p2, struck, primed;
    dma_channel_t dma[4];
    uint8_t dma_mode, dma_status, dma_msb, dma_request, dma_last, dma_latch;
    mcs48_regs_t mcu;
    float dac_env, lp_x1, lp_x2, lp_y1, lp_y2, dc_x, dc_y;
    vco_t jump, walk;
    float jump_env, jump_lp, stomp_env, stomp_lp, walk_cap, walk_x, walk_y, noise_phase;
    int32_t pulse[3]; // Samples left of the pulse that starts each sound
    uint32_t lfsr;
    uint8_t was_on, noise_out, noise_count;
} state_t;

#define S    ((state_t *)arc.state)
#define MAIN (&arc.cpu[0])

static arc_gfx_t tiles, sprites;
static uint32_t pressed;
static mcs48_t mcu;
static uint16_t *dac; // What the 8035 had on port 1 during each of its cycles this frame; bit 8: P2.7
static int dac_filled, mcu_given;

// ---- 8257 ----

// The board wires two channels as a pair: 0 reads memory into a latch, 1 writes the latch to memory. The Z80 stands
// still meanwhile, four clocks for each byte.
static void dma_run(void)
{
    for (int guard = 0; guard < 0x8000; guard++)
    {
        int ch = -1;
        for (int i = 1; i <= 4 && ch < 0; i++)
        {
            int n = (S->dma_mode & 0x10) ? (S->dma_last + i) & 3 : i - 1; // Bit 4: take turns
            if (S->dma_request & S->dma_mode & (1 << n))
                ch = n;
        }
        if (ch < 0)
            break;
        S->dma_last = ch;
        dma_channel_t *c = &S->dma[ch];
        int page = c->address >> Z80_PAGE_BITS, at = c->address & ((1 << Z80_PAGE_BITS) - 1);
        if (c->mode == 2)
        {
            uint8_t v = MAIN->rd[page] ? MAIN->rd[page][at] : 0;
            if (ch == 0)
                S->dma_latch = v;
        }
        else if (c->mode == 1 && MAIN->wr[page])
            MAIN->wr[page][at] = ch == 1 ? S->dma_latch : 0;
        bool done = c->count == 0, reload = (S->dma_mode & 0x80) && ch == 2;
        if (done)
        {
            S->dma_status |= 1 << ch;
            if (reload)
                S->dma[2] = S->dma[3];
            else if (S->dma_mode & 0x40) // Stop at the end of the count
                S->dma_mode &= ~(1 << ch);
        }
        if (!(reload && done))
            c->count = (c->count - 1) & 0x3FFF, c->address++;
        MAIN->r.cycles -= 4;
    }
}

static uint8_t dma_read(int reg)
{
    uint8_t v = 0;
    if (reg < 8)
    {
        const dma_channel_t *c = &S->dma[reg >> 1];
        if (reg & 1) // The board has the chip's read and write pins swapped, so the two mode bits trade places
            v = S->dma_msb ? (c->count >> 8) | (c->mode == 1 ? 0x80 : c->mode == 2 ? 0x40 : 0) : c->count & 0xFF;
        else
            v = S->dma_msb ? c->address >> 8 : c->address & 0xFF;
        S->dma_msb ^= 1;
    }
    else if (reg == 8)
        v = S->dma_status, S->dma_status &= 0xF0;
    return v;
}

static void dma_write(int reg, uint8_t d)
{
    if (reg < 8)
    {
        int ch = reg >> 1;
        dma_channel_t *c = &S->dma[ch];
        if (!(reg & 1))
            c->address = S->dma_msb ? (c->address & 0x00FF) | d << 8 : (c->address & 0xFF00) | d;
        else if (S->dma_msb)
        {
            c->count = (c->count & 0x00FF) | (d & 0x3F) << 8;
            c->mode = (d >> 6) == 1 ? 2 : (d >> 6) == 2 ? 1 : d >> 6;
        }
        else
            c->count = (c->count & 0xFF00) | d;
        if ((S->dma_mode & 0x80) && ch == 2) // Channel 3 keeps what channel 2 starts again from
            S->dma[3] = *c;
        S->dma_msb ^= 1;
    }
    else if (reg == 8)
        S->dma_mode = d;
    dma_run();
}

// ---- Main CPU ----

static uint8_t rd(uint16_t a)
{
    uint8_t v = 0;
    if ((a & 0xFFF0) == 0x7800)
        return dma_read(a & 15);
    switch (a)
    {
    case 0x7C00:
        if (pressed & ARC_RIGHT) v |= 0x01;
        if (pressed & ARC_LEFT) v |= 0x02;
        if (pressed & ARC_UP) v |= 0x04;
        if (pressed & ARC_DOWN) v |= 0x08;
        if (pressed & ARC_FIRE) v |= 0x10;
        return v;
    case 0x7D00:
        if (pressed & ARC_START) v |= 0x04;
        if (pressed & ARC_START2) v |= 0x08;
        if (!(S->p2 & 0x10)) v |= 0x40; // The 8035 says it has the command
        if (pressed & ARC_COIN) v |= 0x80;
        return v;
    case 0x7D80:
        return arc.dip[0];
    }
    return 0; // 7C80: the second player's stick on a cocktail table
}

static void wr(uint16_t a, uint8_t d)
{
    if ((a & 0xFFF0) == 0x7800)
        dma_write(a & 15, d);
    else if (a == 0x7C00)
        S->latch_3d = d;
    else if ((a & 0xFFF8) == 0x7D00) // Eight one-bit latches: 0 walk, 1 jump, 2 stomp, 3 to 5 for the 8035
    {
        int bit = 1 << (a & 7);
        S->latch_6h = (d & 1) ? S->latch_6h | bit : S->latch_6h & ~bit;
        if (d & 1)
            S->struck |= bit;
    }
    else if (a == 0x7D80)
        mcs48_irq(&mcu, d != 0);
    else if (a == 0x7D82)
        S->flip = d & 1;
    else if (a == 0x7D83)
        S->sprite_bank = d & 1;
    else if (a == 0x7D84)
    {
        S->nmi_mask = d & 1;
        if (!S->nmi_mask)
            S->nmi_line = 0;
    }
    else if (a == 0x7D85)
    {
        S->dma_request = (d & 1) ? S->dma_request | 3 : S->dma_request & ~3;
        dma_run();
    }
    else if (a == 0x7D86 || a == 0x7D87)
        S->palette_bank = (d & 1) ? S->palette_bank | (1 << (a & 1)) : S->palette_bank & ~(1 << (a & 1));
}

// ---- 8035 ----

static void dac_fill(void)
{
    int pos = mcu_given - S->mcu.cycles;
    if (pos > MCU_FRAME)
        pos = MCU_FRAME;
    uint16_t v = S->p1 | (S->p2 & 0x80) << 1;
    while (dac_filled < pos)
        dac[dac_filled++] = v;
}

static uint8_t mcu_port_r(int port)
{
    if (port == 1)
        return 0xFF;
    return ((S->p2 & ~0x20) | (S->latch_6h & 0x08) << 2) ^ 0x20;
}

static void mcu_port_w(int port, uint8_t d)
{
    dac_fill();
    if (port == 1)
        S->p1 = d;
    else
        S->p2 = d;
}

// Port 2 picks what the 8035 sees outside itself: the command from the main CPU, or a page of the tune ROM
static uint8_t mcu_ext_r(uint8_t address)
{
    if (S->p2 & 0x40)
        return ~S->latch_3d & 0x0F;
    return arc.rom[R_SOUND][0x1000 + (S->p2 & 7) * 256 + address];
}

static uint8_t mcu_bus_r(void) { return mcu_ext_r(0); }
static void mcu_ext_w(uint8_t address, uint8_t d) {}
static bool mcu_test_r(int pin) { return !(S->latch_6h & (pin ? 0x10 : 0x20)); }

// ---- Colours ----

// One gun: the PROM's outputs through resistors, a pull-up, an amplifier and the monitor's input stage
static int gun(int bits, int count, const int *ohms, int pull_up, bool blue)
{
    double g = 1.0 / pull_up, v = 5.0 / pull_up;
    for (int i = 0; i < count; i++)
        if (!(bits >> i & 1))
            g += 1.0 / ohms[i], v += 0.05 / ohms[i];
    if (v / g <= 4.0) // Otherwise the outputs that are high pass no current
        for (int i = 0; i < count; i++)
            if (bits >> i & 1)
                g += 1.0 / (ohms[i] + 50), v += 4.0 / (ohms[i] + 50);
    v /= g;
    v = blue ? (v - 0.7 > 0 ? v - 0.7 : 0) : (v > 0.7 ? v : 0.7);
    v = 5.0 - v - 0.7;
    v = v < 0 ? 0 : v > 3.6 ? 3.6 : v;
    return (int)(v / 3.6 * 255 + 0.4);
}

static int clamp8(int v) { return v < 0 ? 0 : v > 255 ? 255 : v; }

static void make_palette(void)
{
    static const int rg[3] = {1000, 470, 220}, b[2] = {470, 220};
    const uint8_t *p = arc.rom[R_PROM];
    int rgb[256][3], ymin = 255000, ymax = 0;
    for (int i = 0; i < 256; i++)
    {
        rgb[i][0] = gun(p[256 + i] >> 1 & 7, 3, rg, 470, false);
        rgb[i][1] = gun((p[256 + i] << 2 & 4) | (p[i] >> 2 & 3), 3, rg, 470, false);
        rgb[i][2] = gun(p[i] & 3, 2, b, 680, true);
        if (!(i & 3)) // The first colour of each four switches the PROMs off: black
            rgb[i][0] = rgb[i][1] = rgb[i][2] = 0;
        int y = 299 * rgb[i][0] + 587 * rgb[i][1] + 114 * rgb[i][2];
        ymin = y < ymin ? y : ymin, ymax = y > ymax ? y : ymax;
    }
    for (int i = 0; i < 256; i++) // Stretched so that the darkest is black and the brightest full, as MAME does
    {
        int y = 299 * rgb[i][0] + 587 * rgb[i][1] + 114 * rgb[i][2];
        int u = (rgb[i][2] - y / 1000) * 492 / 1000, v = (rgb[i][0] - y / 1000) * 877 / 1000;
        int target = ymax > ymin ? (y - ymin) * 256 / (ymax - ymin) : 0;
        arc.palette[i] = clamp8(target + 1140 * v / 1000) << 16 |
                         clamp8(target - 395 * u / 1000 - 581 * v / 1000) << 8 | clamp8(target + 2032 * u / 1000);
    }
    arc.palette_dirty = true;
}

// ---- Sound circuits ----

static struct
{
    float dt, dac_decay, b0, b1, b2, a1, a2, dc;
    float lfo[2], cv_r[2][2], cv_k[2][2], cv_i[2], cv_r3[2], rc_up[2], rc_down[2];
    float fall[2], rise[2], lp[2], walk_k[3], walk_hp, noise_step;
    int pulse;
} K;

static float rate_of(float seconds) { return 1.f - expf(-K.dt / seconds); }

static void sound_setup(void)
{
    static const float r1[2] = {10e3f, 1e3f}, r2[2] = {10e3f, 10e3f}, r3[2] = {10e3f, 12e3f}, r4[2] = {1.2e3f, 1.2e3f};
    static const float cap[2] = {10e-6f, 3.3e-6f}, timing[2] = {47e-9f, 33e-9f};
    K.dt = 1.f / arc.sample_rate;
    K.dac_decay = expf(-K.dt / (10e3f * 10e-6f));
    // The filter behind the converter: two 5.6k resistors, 22 nF and 10 nF: 1916 Hz, Q 0.74
    float w = 2 * 3.14159265f * 1916 * K.dt, alpha = sinf(w) / (2 * 0.74f), a0 = 1 + alpha;
    K.b0 = K.b2 = (1 - cosf(w)) / 2 / a0, K.b1 = (1 - cosf(w)) / a0;
    K.a1 = -2 * cosf(w) / a0, K.a2 = (1 - alpha) / a0;
    K.dc = 1.f - 2 * 3.14159265f * 16 * K.dt;
    K.lfo[0] = K.dt / (2.2f * 18e3f * 3.3e-6f), K.lfo[1] = K.dt / (2.2f * 4.3e3f * 10e-6f);
    for (int n = 0; n < 2; n++) // 0 jump, 1 walk
    {
        float in[2] = {1 / (1 / (r1[n] + r2[n]) + 1 / r3[n]), 1 / (1 / r2[n] + 1 / r3[n])};
        for (int on = 0; on < 2; on++)
        {
            K.cv_r[n][on] = 1 / (1 / (in[!on] + r4[n]) + 1 / 3333.3f);
            K.cv_k[n][on] = rate_of(K.cv_r[n][on] * cap[n]);
        }
        K.cv_i[n] = 5 / (r1[n] + r2[n]), K.cv_r3[n] = r3[n];
        K.rc_up[n] = 74e3f * timing[n], K.rc_down[n] = 27e3f * timing[n] * 0.6931f;
    }
    K.fall[0] = rate_of(10e3f * 4.7e-6f), K.rise[0] = rate_of(110e3f * 4.7e-6f), K.lp[0] = rate_of(150 * 1e-6f);
    K.fall[1] = rate_of(10e3f * 3.3e-6f), K.rise[1] = rate_of(110e3f * 3.3e-6f), K.lp[1] = rate_of(750 * 1e-6f);
    K.walk_k[0] = rate_of(15.7e3f * 3.3e-6f), K.walk_k[1] = rate_of(6.609e3f * 3.3e-6f);
    K.walk_k[2] = rate_of(4.7e3f * 3.3e-6f);
    K.walk_hp = 1.f - K.dt / (11.2e3f * 4.7e-6f);
    K.noise_step = 4000 * K.dt; // The noise register steps at 3.072 MHz / 768
    K.pulse = 0.0285f * arc.sample_rate; // How long the 1 uF at the switch keeps its transistor on
}

static float ARC_HOT vco(vco_t *v, int n, bool on)
{
    v->lfo += K.lfo[n];
    if (v->lfo >= 1)
        v->lfo -= 1;
    float current = 1e-3f + (on ? K.cv_i[n] : 0) + (v->lfo < 0.5f ? 5 / K.cv_r3[n] : 0);
    v->cv += (current * K.cv_r[n][on] - v->cv) * K.cv_k[n][on];
    if (!(v->n++ & 15)) // The pitch moves slowly: work it out now and then
    {
        float cv = v->cv < 0.5f ? 0.5f : v->cv > 4.8f ? 4.8f : v->cv;
        float up = K.rc_up[n] * logf((5 - cv / 2) / (5 - cv));
        v->step = K.dt / (up + K.rc_down[n]), v->duty = up / (up + K.rc_down[n]);
    }
    v->phase += v->step;
    if (v->phase >= 1)
        v->phase -= 1;
    return v->phase < v->duty ? 4.5f : 0;
}

// A capacitor the start pulse empties and a large resistor fills: what stands above it is heard
static float ARC_HOT burst(float *env, float *lp, int32_t *pulse, int n, float tone)
{
    if (*pulse > 0)
        (*pulse)--, *env -= *env * K.fall[n];
    else
        *env += (5 - *env) * K.rise[n];
    float x = *env - 0.4f > tone - 0.8f ? *env - 0.4f : tone - 0.8f;
    *lp += (x - *lp) * K.lp[n];
    return *lp * 0.72f;
}

static float ARC_HOT circuits(uint8_t on)
{
    state_t *s = S;
    // Stomp: noise
    s->noise_phase += K.noise_step;
    while (s->noise_phase >= 1)
    {
        s->noise_phase -= 1;
        uint8_t bit = (s->lfsr >> 10 ^ s->lfsr >> 23) & 1;
        s->lfsr = (s->lfsr << 1 | !bit) & 0xFFFFFF;
        if (bit && !s->noise_out)
            s->noise_count = (s->noise_count + 1) & 7;
        s->noise_out = bit;
    }
    float sum = burst(&s->stomp_env, &s->stomp_lp, &s->pulse[2], 1, s->noise_count > 3 ? 5 : 0);
    sum += burst(&s->jump_env, &s->jump_lp, &s->pulse[1], 0, vco(&s->jump, 0, on & 2));
    // Walk: the 555 chops a voltage that dies away as a capacitor fills
    bool high = vco(&s->walk, 1, on & 1) > 0.6f;
    float x = 0;
    if (on & 1)
    {
        s->walk_cap += (5 - s->walk_cap) * K.walk_k[high];
        x = high ? 0 : (5 - s->walk_cap) * 0.637f;
    }
    else
        s->walk_cap -= s->walk_cap * K.walk_k[2];
    s->walk_y = K.walk_hp * (s->walk_y + x - s->walk_x), s->walk_x = x;
    return sum + s->walk_y * 0.5f;
}

static void ARC_HOT audio(int16_t *out, int count)
{
    state_t *s = S;
    uint8_t on = (s->latch_6h | s->struck) & 7;
    for (int n = 0; n < 3; n++)
        if ((on & ~s->was_on) >> n & 1)
            s->pulse[n] = K.pulse;
    s->was_on = s->latch_6h & 7, s->struck = 0;
    for (int i = 0; i < count; i++)
    {
        int a = i * MCU_FRAME / count, b = (i + 1) * MCU_FRAME / count, level = 0;
        for (int k = a; k < b; k++)
            level += dac[k] & 0xFF;
        // P2.7 low lets a capacitor run down, and the note dies away with it
        s->dac_env = (dac[a] & 0x100) ? 1 : s->dac_env * K.dac_decay;
        float x = level * (5.f / 256) / (b - a) * s->dac_env;
        if (!s->primed) // No thump at power-on from the level everything rests at
            s->lp_x1 = s->lp_x2 = s->lp_y1 = s->lp_y2 = x;
        float y = K.b0 * x + K.b1 * s->lp_x1 + K.b2 * s->lp_x2 - K.a1 * s->lp_y1 - K.a2 * s->lp_y2;
        s->lp_x2 = s->lp_x1, s->lp_x1 = x, s->lp_y2 = s->lp_y1, s->lp_y1 = y;
        float sum = y * 0.9f + circuits(on);
        if (!s->primed)
            s->primed = 1, s->dc_x = sum;
        s->dc_y = K.dc * (s->dc_y + sum - s->dc_x), s->dc_x = sum;
        int v = s->dc_y * 9600; // All four go into the mixer through 47k; the level is set to match MAME's
        out[i] = v < -32768 ? -32768 : v > 32767 ? 32767 : v;
    }
}

// ---- Board ----

static void map(void)
{
    MAIN->read = rd, MAIN->write = wr;
    z80_map(MAIN, 0x0000, 0x4FFF, arc.rom[R_CPU], NULL);
    z80_map(MAIN, 0x6000, 0x6BFF, S->ram, S->ram);
    z80_map(MAIN, 0x7000, 0x73FF, S->sprite_ram, S->sprite_ram);
    z80_map(MAIN, 0x7400, 0x77FF, S->vram, S->vram);
    mcu.r = &S->mcu, mcu.rom = arc.rom[R_SOUND];
    mcu.bus_r = mcu_bus_r, mcu.ext_r = mcu_ext_r, mcu.ext_w = mcu_ext_w;
    mcu.port_r = mcu_port_r, mcu.port_w = mcu_port_w, mcu.test_r = mcu_test_r;
}

static bool init(void)
{
    static const arc_gfx_layout_t tile_layout = {
        8, 8, 2, 256, {0x4000, 0}, {0, 1, 2, 3, 4, 5, 6, 7}, {0, 8, 16, 24, 32, 40, 48, 56}, 64};
    static const arc_gfx_layout_t sprite_layout = {
        16, 16, 2, 128, {0x8000, 0},
        {0, 1, 2, 3, 4, 5, 6, 7, 0x4000, 0x4001, 0x4002, 0x4003, 0x4004, 0x4005, 0x4006, 0x4007},
        {0, 8, 16, 24, 32, 40, 48, 56, 64, 72, 80, 88, 96, 104, 112, 120}, 128};
    dac = arc_alloc(MCU_FRAME * sizeof(*dac), false);
    if (!dac || !arc_decode_gfx(&tiles, arc.rom[R_TILES], &tile_layout) ||
        !arc_decode_gfx(&sprites, arc.rom[R_SPRITES], &sprite_layout))
        return false;
    memcpy(arc.rom[R_SOUND] + 0x800, arc.rom[R_SOUND], 0x800); // The 2 KB program answers in both halves
    make_palette();
    sound_setup();
    map();
    return true;
}

static void reset(void)
{
    S->dma_last = 3;
    S->jump_env = S->stomp_env = 5; // Both capacitors full, so that neither sound plays at power-on
    S->jump_lp = S->stomp_lp = 4.6f;
    S->dac_env = 1;
    dac_filled = mcu_given = 0;
    mcs48_reset(&mcu);
}

static void ARC_HOT frame(uint32_t buttons)
{
    pressed = buttons;
    dac_filled = mcu_given = 0;
    if (S->nmi_mask && !S->nmi_line) // The beam leaves the picture
        S->nmi_line = 1, z80_nmi(MAIN);
    for (int line = 0; line < LINES; line++)
    {
        z80_run(MAIN, LINE_CYCLES);
        mcu_given += MCU_LINE;
        mcs48_run(&mcu, MCU_LINE);
    }
    mcu_given = MCU_FRAME + (S->mcu.cycles < 0 ? S->mcu.cycles : 0);
    dac_fill();
    while (dac_filled < MCU_FRAME)
        dac[dac_filled] = dac[dac_filled - 1], dac_filled++;
}

static void ARC_HOT render(uint8_t *fb, int pitch)
{
    const state_t *s = S;
    static const arc_clip_t full = {0, 0, 255, 223};
    static uint8_t pens[256];
    if (!pens[255])
        for (int i = 0; i < 256; i++)
            pens[i] = i;
    const uint8_t *codes = arc.rom[R_PROM] + 0x200; // One colour for each four rows of a column
    for (int row = 2; row < 30; row++)
        for (int col = 0; col < 32; col++)
        {
            int x = col * 8, y = row * 8;
            if (s->flip)
                x = 248 - x, y = 248 - y;
            int colour = (codes[col + 32 * (row / 4)] & 0x0F) + 16 * s->palette_bank;
            arc_draw(fb, pitch, &full, &tiles, s->vram[row * 32 + col], pens + colour * 4, s->flip, s->flip, x,
                     y - 16);
        }
    // The board picks, line by line, the first 16 sprites that touch the line. A sprite that runs off one side
    // comes back in at the other.
    const uint8_t *list = s->sprite_ram + (s->sprite_bank << 9);
    for (int line = 16; line < 240; line++)
    {
        uint8_t *dst = fb + (line - 16) * pitch;
        int v = (line - 1) & 0xFF, add = s->flip ? 0xF8 : 0xFA, found = 0;
        if (s->flip)
            v ^= 0xFF;
        for (int offs = 0; offs < 0x200 && found < 16; offs += 4)
        {
            int t = list[offs] + add + v;
            if ((t & 0xF0) != 0xF0)
                continue;
            found++;
            int code = ((list[offs + 1] & 0x7F) + ((list[offs + 2] & 0x40) << 1)) % sprites.count;
            const uint8_t *colour = pens + ((list[offs + 2] & 0x0F) + 16 * s->palette_bank) * 4;
            bool fx = list[offs + 2] & 0x80, fy = list[offs + 1] & 0x80;
            int x = (list[offs + 3] + 0xF8) & 0xFF, row = t & 0x0F;
            if (s->flip)
                x = (x ^ 0xFF) - 15, fx = !fx;
            const uint8_t *src = sprites.pixels + code * 256 + (fy ? 15 - row : row) * 16;
            for (int px = 0; px < 16; px++)
            {
                uint8_t p = src[fx ? 15 - px : px];
                if (p)
                    dst[(x + px) & 0xFF] = colour[p];
            }
        }
    }
}

static const arc_dip_t dips[] = {
    {"Lives", "3|4|5|6", 0, 0x03, {0x00, 0x01, 0x02, 0x03}},
    {"Bonus life at", "7000|10000|15000|20000", 0, 0x0C, {0x00, 0x04, 0x08, 0x0C}},
    {"Coins per game", "1|2", 0, 0x70, {0x00, 0x10}},
    {0},
};

static const arc_board_t board = {
    .width = 256, .height = 224, .rotate = 270, .fps = 60.606f, .state_size = sizeof(state_t),
    .init = init, .reset = reset, .frame = frame, .render = render, .audio = audio, .restored = map,
    .dips = dips, .dip_default = {0x80},
};

#define REST(c2)                                                                                              \
    {"s_3i_b.bin", 0x45a4ed06, R_SOUND, 0x0000, 0x800}, {"s_3j_b.bin", 0x4743fe92, R_SOUND, 0x1000, 0x800},   \
    {"v_5h_b.bin", 0x12c8c95d, R_TILES, 0x0000, 0x800}, c2,                                                   \
     {"l_4m_b.bin", 0x59f8054d, R_SPRITES, 0x0000, 0x800},                                                 \
    {"l_4n_b.bin", 0x672e4714, R_SPRITES, 0x0800, 0x800}, {"l_4r_b.bin", 0xfeaa59ee, R_SPRITES, 0x1000, 0x800}, \
    {"l_4s_b.bin", 0x20f2ef7e, R_SPRITES, 0x1800, 0x800}, {"c-2k.bpr", 0xe273ede5, R_PROM, 0x000, 0x100},     \
    {"c-2j.bpr", 0xd6412358, R_PROM, 0x100, 0x100}, {"v-5e.bpr", 0xb869b8f5, R_PROM, 0x200, 0x100}, {0}
#define US_TILES {"v_3pt.bin", 0x15e9c5e9, R_TILES, 0x0800, 0x800}
#define JP_TILES {"v_5k_b.bin", 0x3684f914, R_TILES, 0x0800, 0x800}

static const arc_rom_t dkong_roms[] = {
    {"c_5et_g.bin", 0xba70b88b, R_CPU, 0x0000, 0x1000}, {"c_5ct_g.bin", 0x5ec461ec, R_CPU, 0x1000, 0x1000},
    {"c_5bt_g.bin", 0x1c97d324, R_CPU, 0x2000, 0x1000}, {"c_5at_g.bin", 0xb9005ac0, R_CPU, 0x3000, 0x1000},
    REST(US_TILES)};

static const arc_rom_t dkongo_roms[] = {
    {"c_5f_b.bin", 0x424f2b11, R_CPU, 0x0000, 0x1000}, {"c_5ct_g.bin", 0x5ec461ec, R_CPU, 0x1000, 0x1000},
    {"c_5h_b.bin", 0x1d28895d, R_CPU, 0x2000, 0x1000}, {"tkg3c.5k", 0x553b89bb, R_CPU, 0x3000, 0x1000},
    REST(US_TILES)};

static const arc_rom_t dkongj_roms[] = {
    {"c_5f_b.bin", 0x424f2b11, R_CPU, 0x0000, 0x1000}, {"5g.cpu", 0xd326599b, R_CPU, 0x1000, 0x1000},
    {"5h.cpu", 0xff31ac89, R_CPU, 0x2000, 0x1000}, {"c_5k_b.bin", 0x394d6007, R_CPU, 0x3000, 0x1000},
    REST(JP_TILES)};

#define SIZES {[R_CPU] = 0x5000, [R_SOUND] = 0x1800, [R_TILES] = 0x1000, [R_SPRITES] = 0x2000, [R_PROM] = 0x300}
const arc_game_t arc_dkong = {"dkong", NULL, "Donkey Kong (US set 1)", &board, 0, dkong_roms, SIZES};
const arc_game_t arc_dkongo = {"dkongo", "dkong", "Donkey Kong (US set 2)", &board, 0, dkongo_roms, SIZES};
const arc_game_t arc_dkongj = {"dkongj", "dkong", "Donkey Kong (Japan set 1)", &board, 0, dkongj_roms, SIZES};
