// Namco Galaga board: Galaga, Dig Dug. Three Z80s that share one memory map.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
// Board facts: MAME src/mame/namco/galaga.cpp, galaga_v.cpp, digdug.cpp, namco06.cpp, starfield_05xx.cpp and
// devices/machine/er2055.cpp (BSD-3-Clause; Nicola Salmoria, Aaron Giles, Mike Harris, Robert Hildinger and others).
// The 51xx and 53xx input chips are written here from how MAME's notes describe what they answer; their own
// programs are not used. The 54xx explosion noise chip is not there yet: see README.md.
#include <string.h>
#include "arcade.h"

enum { R_MAIN, R_SUB, R_SUB2, R_CHARS, R_SPRITES, R_PROM, R_SOUND, R_BG };
enum { V_GALAGA, V_DIGDUG };
enum { BLACK = 96, MAX_STARS = 136 };

typedef struct
{
    uint8_t vram[0x800], ram1[0x400], ram2[0x400], ram3[0x400]; // The last 128 bytes of ram1-3 are the sprites
    uint8_t latch, video_latch;
    // 06xx: passes bytes between the main CPU and the custom chips, one per NMI
    uint8_t io_control, io_stretch;
    uint32_t granted;      // Main CPU cycles handed out since reset
    uint32_t nmi_at;       // When the 06xx next pulls NMI
    // 51xx: coins, credits, controls
    uint8_t in_count, mode, coin_args, remap, credits;
    uint8_t coins[2], coins_per_credit[2], credits_per_coin[2];
    uint8_t last_coins, last_buttons;
    uint8_t dip_count; // 53xx
    // Star field (Galaga)
    uint16_t star_phase;
    uint8_t star_speed, star_sets, star_on, star_count;
    struct { uint16_t x; uint8_t y, colour; } stars[MAX_STARS];
    // EAROM (Dig Dug): high scores
    uint8_t earom[64], earom_addr, earom_data, earom_control;
    wsg_t wsg;
} state_t;

#define S    ((state_t *)arc.state)
#define MAIN (&arc.cpu[0])
#define SUB  (&arc.cpu[1])
#define SUB2 (&arc.cpu[2])

static arc_gfx_t chars, sprites, bg_tiles;
static uint8_t char_lut[256], sprite_lut[256], bg_lut[256];
static uint32_t pressed;
static bool digdug;
static struct { uint16_t index; uint8_t set, colour; } *star_table; // The 256 places in the 05xx's sequence that light up

// ---- 51xx ----

static uint8_t buttons_port(void) // Active low
{
    uint8_t v = 0xFF;
    if (pressed & ARC_FIRE) v &= ~0x01;
    if (pressed & ARC_START) v &= ~0x04;
    if (pressed & ARC_START2) v &= ~0x08;
    if (pressed & ARC_COIN) v &= ~0x10;
    return v;
}

static uint8_t stick_port(void)
{
    uint8_t v = 0xFF;
    if (digdug)
    {
        if (pressed & ARC_UP) v &= ~0x01;
        if (pressed & ARC_DOWN) v &= ~0x04;
    }
    if (pressed & ARC_RIGHT) v &= ~0x02;
    if (pressed & ARC_LEFT) v &= ~0x08;
    return v;
}

static void n51_write(uint8_t data)
{
    state_t *s = S;
    data &= 7;
    if (s->coin_args)
    {
        switch (s->coin_args--)
        {
        case 4: s->coins_per_credit[0] = data; break;
        case 3: s->credits_per_coin[0] = data; break;
        case 2: s->coins_per_credit[1] = data; break;
        case 1: s->credits_per_coin[1] = data; break;
        }
        return;
    }
    switch (data)
    {
    case 1: s->coin_args = 4, s->credits = 0; break; // Coinage follows
    case 2: s->mode = 1, s->in_count = 0; break;     // Count credits, watch the start buttons
    case 3: s->remap = 0; break;
    case 4: s->remap = 1; break;                     // Report the stick as a direction number
    case 5: s->mode = 0, s->in_count = 0; break;     // Report the switches as they are
    }
}

static uint8_t n51_stick(int player)
{
    //                               LDRU LDR  LDU  LD   LRU  LR   LU   L    DRU  DR   DU   D    RU   R    U    none
    static const uint8_t map[16] = {0xF, 0xE, 0xD, 0x5, 0xC, 0x9, 0x7, 0x6, 0xB, 0x3, 0xA, 0x4, 0x1, 0x2, 0x0, 0x8};
    state_t *s = S;
    uint8_t stick = (stick_port() >> (player * 4)) & 0x0F, bit = 1 << player;
    uint8_t in = ~buttons_port(), toggle = in ^ s->last_buttons;
    s->last_buttons = (s->last_buttons & ~bit) | (in & bit);
    if (s->remap)
        stick = map[stick];
    if (!(toggle & in & bit))
        stick |= 0x10; // Low for the one read in which fire went down
    if (!(in & bit))
        stick |= 0x20; // Low while fire is held
    return stick;
}

static uint8_t n51_read(void)
{
    state_t *s = S;
    int step = s->in_count++ % 3;
    if (s->mode == 0)
        return step == 0 ? buttons_port() : step == 1 ? stick_port() : 0;
    if (step)
        return n51_stick(step - 1);

    uint8_t in = ~buttons_port(), pushed = (in ^ s->last_coins) & in;
    s->last_coins = in;
    if (s->coins_per_credit[0] == 0)
        s->credits = 100; // Free play
    else if (s->credits < 99)
    {
        for (int slot = 0; slot < 2; slot++)
            if ((pushed & (0x10 << slot)) && ++s->coins[slot] >= s->coins_per_credit[slot])
            {
                s->credits += s->credits_per_coin[slot];
                s->coins[slot] -= s->coins_per_credit[slot];
            }
    }
    if (s->mode == 1)
    {
        if ((pushed & 0x04) && s->credits >= 1)
            s->credits -= 1, s->mode = 2;
        else if ((pushed & 0x08) && s->credits >= 2)
            s->credits -= 2, s->mode = 2;
    }
    return (s->credits / 10) << 4 | s->credits % 10;
}

// ---- 06xx ----

static inline uint32_t now(void) { return S->granted - MAIN->r.cycles; }

static void io_control(uint8_t data)
{
    state_t *s = S;
    s->io_control = data;
    if (data & 0xE0)
    {
        // NMIs on the edges of a 48 kHz clock divided by 1 to 128; a read skips the first, to give the chip time
        s->io_stretch = (data >> 4) & 1;
        s->nmi_at = (now() / 64 + 1) * 64;
        if ((data & 0x11) == 0x11)
            s->in_count = 0;
        if ((data & 0x12) == 0x12)
            s->dip_count = 0;
    }
    // The main CPU's time slice was planned without this: end it here
    s->granted -= MAIN->r.cycles;
    MAIN->r.cycles = 0;
}

static void run_main(int cycles)
{
    state_t *s = S;
    uint32_t target = s->granted + cycles;
    while ((int32_t)(target - now()) > 0)
    {
        uint32_t until = target;
        if (s->io_control & 0xE0)
        {
            if ((int32_t)(s->nmi_at - now()) <= 0)
            {
                if (!s->io_stretch)
                    z80_nmi(MAIN);
                s->io_stretch = 0;
                s->nmi_at += 64 << (s->io_control >> 5);
            }
            if ((int32_t)(s->nmi_at - until) < 0)
                until = s->nmi_at;
        }
        int grant = until - s->granted;
        if (grant < 0)
            grant = 0;
        s->granted += grant;
        z80_run(MAIN, grant);
    }
}

// ---- Memory ----

static void earom_update(void)
{
    state_t *s = S;
    if ((s->earom_control & 0x06) == 0) // C1 and C2 low: write (bits can only be cleared)
        s->earom[s->earom_addr] &= s->earom_data;
    else if ((s->earom_control & 0x06) == 0x04) // C2 alone: erase
        s->earom[s->earom_addr] = 0xFF;
}

static void earom_control(uint8_t data)
{
    state_t *s = S;
    // Kept as: bit 0 clock, bit 1 C1 (the board inverts data bit 1), bit 2 C2, bit 3 chip select
    uint8_t old = s->earom_control, v = (old & 1) | (~data & 2) | (data & 0x0C);
    s->earom_control = v;
    if ((v & 8) && v != old)
        earom_update();
    old = v;
    s->earom_control = v = (v & ~1) | (data & 1);
    if ((v & 8) && v != old && !(v & 1)) // Falling clock
    {
        if (v & 2)
            s->earom_data = s->earom[s->earom_addr];
        earom_update();
    }
}

static uint8_t rd(uint16_t a)
{
    state_t *s = S;
    if (a >= 0x6800 && a < 0x6808 && !digdug)
        return ((arc.dip[1] >> (a & 7)) & 1) | ((arc.dip[0] >> (a & 7)) & 1) << 1;
    if (a >= 0x7000 && a < 0x7100)
    {
        if (!(s->io_control & 0x10))
            return 0;
        uint8_t v = 0xFF;
        if (s->io_control & 1)
            v &= n51_read();
        if ((s->io_control & 2) && digdug)
            v &= arc.dip[s->dip_count++ & 1];
        return v;
    }
    if (a == 0x7100)
        return s->io_control;
    if (digdug && a >= 0xB800 && a < 0xB840)
        return s->earom_data;
    return 0;
}

static void set_latch(int bit, int on)
{
    state_t *s = S;
    uint8_t old = s->latch;
    s->latch = (old & ~(1 << bit)) | (on << bit);
    if (bit == 0 && !on)
        z80_irq(MAIN, false);
    if (bit == 1 && !on)
        z80_irq(SUB, false);
    if (bit == 3 && ((old ^ s->latch) & 8))
    {
        // Low holds the two other CPUs and the custom chips in reset
        z80_reset(SUB), z80_reset(SUB2);
        s->in_count = s->mode = s->coin_args = s->remap = s->credits = s->dip_count = 0;
        memset(s->coins, 0, 6);
    }
}

static void wr(uint16_t a, uint8_t d)
{
    state_t *s = S;
    if (a >= 0x6800 && a < 0x6820)
        wsg_write(&s->wsg, a & 0x1F, d);
    else if (a >= 0x6820 && a < 0x6828)
        set_latch(a & 7, d & 1);
    else if (a >= 0x7000 && a < 0x7100)
    {
        if (!(s->io_control & 0x10) && (s->io_control & 1))
            n51_write(d);
    }
    else if (a == 0x7100)
        io_control(d);
    else if (a >= 0xA000 && a < 0xA008)
        s->video_latch = (s->video_latch & ~(1 << (a & 7))) | (d & 1) << (a & 7);
    else if (digdug && a >= 0xB800 && a < 0xB840)
        s->earom_addr = a & 0x3F, s->earom_data = d;
    else if (digdug && a == 0xB840)
        earom_control(d);
}

static uint16_t star_step(uint16_t v) // 16-bit shift register, taps 16, 13, 11 and 6
{
    return (v >> 1) | (uint16_t)((v ^ (v >> 3) ^ (v >> 5) ^ (v >> 10)) << 15);
}

static bool init(void)
{
    static const arc_gfx_layout_t two_planes = {
        8, 8, 2, 256, {0, 4}, {64, 65, 66, 67, 0, 1, 2, 3}, {0, 8, 16, 24, 32, 40, 48, 56}, 128};
    static const arc_gfx_layout_t one_plane = {
        8, 8, 1, 256, {0}, {7, 6, 5, 4, 3, 2, 1, 0}, {0, 8, 16, 24, 32, 40, 48, 56}, 64};
    static arc_gfx_layout_t sprite_layout = {
        16, 16, 2, 128, {0, 4},
        {0, 1, 2, 3, 64, 65, 66, 67, 128, 129, 130, 131, 192, 193, 194, 195},
        {0, 8, 16, 24, 32, 40, 48, 56, 256, 264, 272, 280, 288, 296, 304, 312}, 512};
    const uint8_t *prom = arc.rom[R_PROM];
    digdug = arc.game->variant == V_DIGDUG;
    sprite_layout.count = digdug ? 256 : 128;
    if (!digdug) // In Galaga's flipped set (the second half of the ROM) the two bytes of each row are the other way round
        for (int i = 0x800; i < 0x1000; i += 16)
            for (int k = 0; k < 8; k++)
            {
                uint8_t t = arc.rom[R_CHARS][i + k];
                arc.rom[R_CHARS][i + k] = arc.rom[R_CHARS][i + k + 8];
                arc.rom[R_CHARS][i + k + 8] = t;
            }
    if (!arc_decode_gfx(&chars, arc.rom[R_CHARS], digdug ? &one_plane : &two_planes) ||
        !arc_decode_gfx(&sprites, arc.rom[R_SPRITES], &sprite_layout) ||
        (digdug && !arc_decode_gfx(&bg_tiles, arc.rom[R_BG], &two_planes)))
        return false;

    for (int i = 0; i < 32; i++)
    {
        uint8_t v = prom[i];
        int r = 0x21 * (v & 1) + 0x47 * (v >> 1 & 1) + 0x97 * (v >> 2 & 1);
        int g = 0x21 * (v >> 3 & 1) + 0x47 * (v >> 4 & 1) + 0x97 * (v >> 5 & 1);
        int b = 0x47 * (v >> 6 & 1) + 0x97 * (v >> 7 & 1);
        arc.palette[i] = r << 16 | g << 8 | b;
    }
    for (int i = 0; i < 64; i++) // Star colours: two bits each of red, green and blue
    {
        static const uint8_t level[4] = {0x00, 0x47, 0x97, 0xDE};
        arc.palette[32 + i] = level[i & 3] << 16 | level[(i >> 2) & 3] << 8 | level[(i >> 4) & 3];
    }
    arc.palette[BLACK] = 0;
    for (int i = 0; i < 256; i++)
    {
        if (digdug)
            sprite_lut[i] = (prom[0x20 + i] & 0x0F) | 0x10, bg_lut[i] = prom[0x120 + i] & 0x0F;
        else
            char_lut[i] = (prom[0x20 + i] & 0x0F) | 0x10, sprite_lut[i] = prom[0x120 + i] & 0x0F;
    }

    if (!digdug)
    {
        if (!(star_table = arc_alloc(256 * sizeof(*star_table), false)))
            return false;
        uint16_t v = 0x7FFF;
        for (int i = 0, n = 0; i < 65535 && n < 256; i++, v = star_step(v))
            if ((v & 0xFA14) == 0x7800)
            {
                star_table[n].index = i;
                star_table[n].set = (v >> 9 & 2) | (v >> 8 & 1);
                star_table[n++].colour = ~((v >> 5 & 7) | (v << 3 & 0x18) | (v << 2 & 0x20)) & 0x3F;
            }
    }

    for (int i = 0; i < 3; i++)
    {
        z80_t *c = &arc.cpu[i];
        c->read = rd, c->write = wr;
        z80_map(c, 0x0000, 0x3FFF, arc.rom[i], NULL);
        z80_map(c, 0x8000, 0x87FF, S->vram, S->vram);
        z80_map(c, 0x8800, 0x8BFF, S->ram1, S->ram1);
        z80_map(c, 0x9000, 0x93FF, S->ram2, S->ram2);
        z80_map(c, 0x9800, 0x9BFF, S->ram3, S->ram3);
    }
    return true;
}

static void reset(void)
{
    S->wsg.enable = 1;
    memset(S->earom, 0xFF, sizeof(S->earom));
}

// Where the stars are this frame. The chip's shift register runs on through the frame and repeats after 65535
// steps, one short of the 256 x 256 field, which is what makes the stars drift; speed adds or drops steps.
static void star_frame(void)
{
    static const int8_t extra[8] = {0, 1, 2, 3, -4, -3, -2, -1};
    state_t *s = S;
    s->star_count = 0;
    if (!s->star_on)
        return;
    uint32_t first = s->star_phase + 22 * 256 + extra[s->star_speed];
    for (int i = 0; i < 256; i++)
    {
        uint32_t d = (star_table[i].index + 2 * 65535 - first) % 65535;
        int set = star_table[i].set;
        if (d < 224 * 256 && (set == (s->star_sets & 1) || set == (s->star_sets >> 1 | 2)) && s->star_count < MAX_STARS)
        {
            s->stars[s->star_count].x = (d & 255) + 16;
            s->stars[s->star_count].y = d >> 8;
            s->stars[s->star_count++].colour = star_table[i].colour;
        }
    }
    s->star_phase = (first + 224 * 256 + 10 * 256) % 65535;
}

// 264 lines of 192 CPU cycles, counted from the start of vertical blanking (line 224)
static void IRAM_ATTR frame(uint32_t buttons)
{
    state_t *s = S;
    pressed = buttons;
    int line = 224;
    do
    {
        if (line == 224)
        {
            if (s->latch & 1)
                z80_irq(MAIN, true);
            if (s->latch & 2)
                z80_irq(SUB, true);
        }
        else if (line == 0 && !digdug)
        {
            s->star_speed = s->video_latch & 7;
            s->star_sets = (s->video_latch >> 3) & 3;
            s->star_on = (s->video_latch >> 5) & 1;
            if (!s->star_on)
                s->star_phase = 0;
        }
        run_main(192);
        if (s->latch & 8)
        {
            if ((line == 64 || line == 192) && !(s->latch & 4))
                z80_nmi(SUB2);
            z80_run(SUB, 192);
            z80_run(SUB2, 192);
        }
        line = line == 263 ? 0 : line + 1;
    } while (line != 224);
    if (!digdug)
        star_frame();
}

static inline int tile_index(int col, int row) // The 36 x 28 picture inside the 32 x 32 tile memory
{
    row += 2, col -= 2;
    return (col & 0x20) ? row + ((col & 0x1F) << 5) : col + (row << 5);
}

static void draw_sprite(uint8_t *fb, int pitch, const arc_clip_t *clip, int code, int colour, int skip, bool flipx,
                        bool flipy, int wide, int tall, int x, int y, int wrap)
{
    for (int j = 0; j <= tall; j++)
        for (int i = 0; i <= wide; i++)
        {
            int part = code + ((j ^ (tall & flipy)) << 1 | (i ^ (wide & flipx)));
            int px = x + 16 * i;
            if (wrap)
                px &= 0xFF;
            arc_draw_mask(fb, pitch, clip, &sprites, part, sprite_lut + colour * 4, skip, flipx, flipy, px, y + 16 * j);
            if (wrap)
                arc_draw_mask(fb, pitch, clip, &sprites, part, sprite_lut + colour * 4, skip, flipx, flipy, px + 256,
                              y + 16 * j);
        }
}

static void render(uint8_t *fb, int pitch)
{
    static const arc_clip_t full = {0, 0, 287, 223}, middle = {16, 0, 271, 223};
    const state_t *s = S;
    bool flip = s->video_latch >> 7;
    const uint8_t *obj = s->ram1 + 0x380, *pos = s->ram2 + 0x380, *attr = s->ram3 + 0x380;

    if (!digdug)
    {
        for (int y = 0; y < 224; y++)
            memset(fb + y * pitch, BLACK, 288);
        for (int i = 0; i < s->star_count; i++)
            fb[s->stars[i].y * pitch + s->stars[i].x] = 32 + s->stars[i].colour;
        for (int o = 0; o < 0x80; o += 2)
        {
            int tall = attr[o] >> 3 & 1;
            int x = pos[o + 1] - 40 + 0x100 * (attr[o + 1] & 3);
            int y = ((256 - pos[o] + 1 - 16 * tall) & 0xFF) - 32;
            draw_sprite(fb, pitch, &full, obj[o] & 0x7F, obj[o + 1] & 0x3F, 0x0F, (attr[o] & 1) ^ flip,
                        (attr[o] >> 1 & 1) ^ flip, attr[o] >> 2 & 1, tall, x, y, 0);
        }
    }
    for (int row = 0; row < 28; row++)
        for (int col = 0; col < 36; col++)
        {
            int i = tile_index(col, row), code = s->vram[i];
            int x = flip ? 280 - col * 8 : col * 8, y = flip ? 216 - row * 8 : row * 8;
            // The second half of the character ROM is the first half mirrored, for the flipped screen
            if (!digdug)
            {
                arc_draw_mask(fb, pitch, &full, &chars, (code & 0x7F) | flip << 7,
                              char_lut + (s->vram[i + 0x400] & 0x3F) * 4, 0x1F, false, flip, x, y);
                continue;
            }
            int tile = arc.rom[R_BG][0x1000 + (i | (s->video_latch & 3) << 10)];
            int colour = ((s->video_latch & 8) ? 0x0F : tile >> 4) | (s->video_latch & 0x30);
            arc_draw(fb, pitch, &full, &bg_tiles, tile, bg_lut + colour * 4, flip, flip, x, y);
            uint8_t pens[2] = {0, (s->video_latch & 4) ? code & 0x0F : ((code >> 4) & 0x0E) | ((code >> 3) & 2)};
            arc_draw_mask(fb, pitch, &full, &chars, (code & 0x7F) | flip << 7, pens, -1, false, flip, x, y);
        }
    if (digdug)
        for (int o = 0; o < 0x80; o += 2)
        {
            int code = obj[o], big = code >> 7;
            if (big)
                code = (code & 0xC0) | ((code & 0x3F) << 2);
            int y = ((256 - pos[o] + 1 - 16 * big) & 0xFF) - 32;
            draw_sprite(fb, pitch, &middle, code, obj[o + 1] & 0x3F, 0x1F, (attr[o] & 1) ^ flip,
                        (attr[o] >> 1 & 1) ^ flip, big, big, pos[o + 1] - 39, y, 1);
        }
}

static void audio(int16_t *out, int count)
{
    int32_t mix[count];
    memset(mix, 0, sizeof(mix));
    wsg_mix(&S->wsg, arc.rom[R_SOUND], mix, count, arc.sample_rate);
    for (int i = 0; i < count; i++)
        out[i] = mix[i];
}

static const arc_dip_t galaga_dips[] = {
    {"Lives", "2|3|4|5", 1, 0xC0, {0x00, 0x80, 0x40, 0xC0}},
    {"Difficulty", "Easy|Medium|Hard|Hardest", 0, 0x03, {0x03, 0x00, 0x01, 0x02}},
    {"Coins", "1 coin 1 play|Free play", 1, 0x07, {0x07, 0x00}},
    {0},
};

static const arc_dip_t digdug_dips[] = {
    {"Lives", "1|2|3|5", 0, 0xC0, {0x00, 0x40, 0x80, 0xC0}},
    {"Difficulty", "Easy|Medium|Hard|Hardest", 1, 0x03, {0x00, 0x02, 0x01, 0x03}},
    {"Continue", "Yes|No", 1, 0x08, {0x00, 0x08}},
    {0},
};

#define BOARD(dip_list, a, b)                                                                                \
    {.width = 288, .height = 224, .rotate = 90, .fps = 60.606f, .state_size = sizeof(state_t), .init = init, \
     .reset = reset, .frame = frame, .render = render, .audio = audio, .dips = dip_list, .dip_default = {a, b}}
static const arc_board_t galaga_board = BOARD(galaga_dips, 0xF7, 0x97);
static const arc_board_t digdug_board = BOARD(digdug_dips, 0x99, 0x24);

#define GALAGA(name, m1, c1, m2, c2, m3, c3, m4, c4, s1, d1, s2, d2, ch, sp1, sp2)                               \
    static const arc_rom_t name##_roms[] = {                                                                     \
        {m1, c1, R_MAIN, 0x0000, 0x1000},      {m2, c2, R_MAIN, 0x1000, 0x1000},                                 \
        {m3, c3, R_MAIN, 0x2000, 0x1000},      {m4, c4, R_MAIN, 0x3000, 0x1000},                                 \
        {s1, d1, R_SUB, 0x0000, 0x1000},       {s2, d2, R_SUB2, 0x0000, 0x1000},                                 \
        {ch, 0x58b2f47c, R_CHARS, 0, 0x1000},  {sp1, 0xad447c80, R_SPRITES, 0x0000, 0x1000},                     \
        {sp2, 0xdd6f1afc, R_SPRITES, 0x1000, 0x1000},                                                            \
        {"prom-5.5n", 0x54603c6b, R_PROM, 0x000, 0x020}, {"prom-4.2n", 0x59b6edab, R_PROM, 0x020, 0x100},        \
        {"prom-3.1c", 0x4a04bb6b, R_PROM, 0x120, 0x100}, {"prom-1.1d", 0x7a2815b4, R_SOUND, 0, 0x100}, {0}}

GALAGA(galaga, "gg1_1b.3p", 0xab036c9f, "gg1_2b.3m", 0xd9232240, "gg1_3.2m", 0x753ce503, "gg1_4b.2l", 0x499fcc76,
       "gg1_5b.3f", 0xbb5caae3, "gg1_7b.2c", 0xd016686b, "gg1_9.4l", "gg1_11.4d", "gg1_10.4f");
GALAGA(galagao, "gg1-1.3p", 0xa3a0f743, "gg1-2.3m", 0x43bb0d5c, "gg1-3.2m", 0x753ce503, "gg1-4.2l", 0x83874442,
       "gg1-5.3f", 0x3102fccd, "gg1-7.2c", 0x8995088d, "gg1-9.4l", "gg1-11.4d", "gg1-10.4f");
GALAGA(galagamw, "3200a.bin", 0x3ef0b053, "3300b.bin", 0x1b280831, "3400c.bin", 0x16233d33, "3500d.bin", 0x0aaf5c23,
       "3600e.bin", 0xbc556e76, "3700g.bin", 0xb07f0aa4, "2600j.bin", "2800l.bin", "2700k.bin");

#define DIGDUG(name, m1, c1, m2, c2, m3, c3, m4, c4, s1, d1, s2, d2, s3, ch, cc, p1, p2, q2, p3, p4, bt, bc, bm, mc, \
               pr1, pr2, pr3, snd)                                                                                    \
    static const arc_rom_t name##_roms[] = {                                                                         \
        {m1, c1, R_MAIN, 0x0000, 0x1000},      {m2, c2, R_MAIN, 0x1000, 0x1000},                                     \
        {m3, c3, R_MAIN, 0x2000, 0x1000},      {m4, c4, R_MAIN, 0x3000, 0x1000},                                     \
        {s1, d1, R_SUB, 0x0000, 0x1000},       {s2, d2, R_SUB, 0x1000, 0x1000},                                      \
        {s3, 0xa41bce72, R_SUB2, 0, 0x1000},   {ch, cc, R_CHARS, 0, 0x0800},                                         \
        {p1, 0xe22957c8, R_SPRITES, 0x0000, 0x1000}, {p2, q2, R_SPRITES, 0x1000, 0x1000},                            \
        {p3, 0x458499e9, R_SPRITES, 0x2000, 0x1000}, {p4, 0xc58252a0, R_SPRITES, 0x3000, 0x1000},                    \
        {bt, bc, R_BG, 0x0000, 0x1000},        {bm, mc, R_BG, 0x1000, 0x1000},                                       \
        {pr1, 0x4cb9da99, R_PROM, 0x000, 0x020}, {pr2, 0x00c7c419, R_PROM, 0x020, 0x100},                            \
        {pr3, 0xe9b3e08e, R_PROM, 0x120, 0x100}, {snd, 0x7a2815b4, R_SOUND, 0, 0x100}, {0}}

DIGDUG(digdug, "dd1a.1", 0xa80ec984, "dd1a.2", 0x559f00bd, "dd1a.3", 0x8cbc6fe1, "dd1a.4", 0xd066f830, "dd1a.5",
       0x6687933b, "dd1a.6", 0x843d857f, "dd1.7", "dd1.9", 0xf14a6fe1, "dd1.15", "dd1.14", 0x2829ec99, "dd1.13",
       "dd1.12", "dd1.11", 0x7b383983, "dd1.10b", 0x2cf399c2, "136007.113", "136007.111", "136007.112", "136007.110");
DIGDUG(digdug1, "dd1.1", 0xb9198079, "dd1.2", 0xb2acbe49, "dd1.3", 0xd6407b49, "dd1.4b", 0xf4cebc16, "dd1.5b",
       0x370ef9b4, "dd1.6b", 0x361eeb71, "dd1.7", "dd1.9", 0xf14a6fe1, "dd1.15", "dd1.14", 0x2829ec99, "dd1.13",
       "dd1.12", "dd1.11", 0x7b383983, "dd1.10b", 0x2cf399c2, "136007.113", "136007.111", "136007.112", "136007.110");
DIGDUG(digdugat, "136007.201", 0x23d0b1a4, "136007.202", 0x5453dc1f, "136007.203", 0xc9077dfa, "136007.204",
       0xa8fc8eac, "136007.205", 0x5ba385c5, "136007.206", 0x382b4011, "136007.107", "136007.108", 0x3d24a3af,
       "136007.116", "136007.117", 0xa3bbfd85, "136007.118", "136007.119", "136007.115", 0x754539be, "136007.114",
       0xd6822397, "136007.113", "136007.111", "136007.112", "136007.110");

#define SIZES(spr, bg)                                                                                         \
    {[R_MAIN] = 0x4000, [R_SUB] = 0x4000, [R_SUB2] = 0x4000, [R_CHARS] = 0x1000, [R_SPRITES] = spr,           \
     [R_PROM] = 0x220, [R_SOUND] = 0x100, [R_BG] = bg}
const arc_game_t arc_galaga = {"galaga", NULL, "Galaga", &galaga_board, V_GALAGA, galaga_roms, SIZES(0x2000, 0)};
const arc_game_t arc_galagao = {"galagao", "galaga", "Galaga (older)", &galaga_board, V_GALAGA, galagao_roms, SIZES(0x2000, 0)};
const arc_game_t arc_galagamw = {"galagamw", "galaga", "Galaga (Midway)", &galaga_board, V_GALAGA, galagamw_roms, SIZES(0x2000, 0)};
const arc_game_t arc_digdug = {"digdug", NULL, "Dig Dug", &digdug_board, V_DIGDUG, digdug_roms, SIZES(0x4000, 0x2000)};
const arc_game_t arc_digdug1 = {"digdug1", "digdug", "Dig Dug (rev 1)", &digdug_board, V_DIGDUG, digdug1_roms, SIZES(0x4000, 0x2000)};
const arc_game_t arc_digdugat = {"digdugat", "digdug", "Dig Dug (Atari)", &digdug_board, V_DIGDUG, digdugat_roms, SIZES(0x4000, 0x2000)};
