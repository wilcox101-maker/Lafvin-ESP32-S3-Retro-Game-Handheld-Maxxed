// The picture chip's work, on the chip's other core.
// Copyright (C) 2026 wilcox101-maker. Licence: MIT, like the core around it (see LICENSE).
//
// Drawing takes up to half of a drawn frame, and the game never sees the picture: it only writes to the picture chip.
// So while a picture is drawn the main core plays on and writes down what happens to the chip, in order: registers,
// DMA, "now line 17". A second task plays that list back on the one Ppu there is, line by line, and so draws exactly
// what the main core would have drawn.
//
// The Ppu has one owner at a time, whoever holds pic_lock. The main core owns it in hidden frames, once the list is
// empty: drawing costs nothing there and the writes go straight in. It takes it back early when the game reads
// something only the Ppu knows (its memories, the sprite flags), when the list is full and when a state is saved, and
// does what is left of the list itself. So the result never depends on how fast the other core is.
//
// pic_lock is an atomic_int and not an atomic_flag for the reason given at apu_lock (snes.c).
#include <stdatomic.h>
#include <string.h>
#include "picture.h"
#include "snes.h"
#include "snes_perf.h"

#ifndef PIC_LIST_WORDS // the test tries a short one too
#define PIC_LIST_WORDS 8192 // a power of 2; a picture's list is 1,000 to 6,000 words
#endif
#define MASK (PIC_LIST_WORDS - 1)
#define DMA_BLOCK 128 // bytes

// A word of the list: what in the upper 4 bits. A register is adr << 8 | val
enum { W_REG, W_LINE, W_SHOW, W_HIDE, W_OVERSCAN, W_VBLANK, W_END, W_DMA, W_SKIP };
#define WORD(what, arg) ((uint32_t)(what) << 28 | (uint32_t)(arg))

static uint32_t *list;
static atomic_uint head, tail;      // words written down and published, words done; both only count up
static unsigned at, room;           // the main core's own: words written down, and how far it may go before asking
static atomic_int pic_lock = 1;
static bool mine = true;            // the main core holds pic_lock
static bool drawing;                // this frame has a picture and it isn't finished yet
static unsigned asked;              // times the Ppu itself was needed since the last line

#define PICTURES 4
static uint16_t *pictures[PICTURES]; // handed over with the list
static unsigned begun;
static atomic_uint done;

static void (*wake_helper)(void);
static void (*picture_finished)(uint16_t *);

// What the game may read while the Ppu belongs to the other core
static int seen_m7a, seen_m7b;
static uint8_t seen_m7prev;
static bool seen_even;
bool pic_overscan;

bool pic_init(void)
{
    return list || (list = malloc(PIC_LIST_WORDS * sizeof(*list)));
}

void pic_set_helper(void (*wake)(void), void (*finished)(uint16_t *picture))
{
    wake_helper = wake;
    picture_finished = finished;
}

static void show(Ppu *ppu, uint16_t *picture)
{
    g_ppu_skip_render = !picture;
    if (picture)
        PpuBeginDrawing(ppu, (uint8_t *)picture, 256 * 2, 0);
}

static void draw_line(Ppu *ppu, int line)
{
    SNES_PERF_BEGIN(start);
    ppu_runLine(ppu, line);
    SNES_PERF_END(snes_perf_ppu, start);
}

static void end(void)
{
    uint16_t *picture = pictures[atomic_load_explicit(&done, memory_order_relaxed) % PICTURES];
    if (picture_finished)
        picture_finished(picture);
    atomic_fetch_add_explicit(&done, 1, memory_order_release);
}

// Does what is written down, until a line is drawn or the list is empty. Only for the holder of pic_lock.
static void do_some(Ppu *ppu)
{
    const unsigned to = atomic_load_explicit(&head, memory_order_acquire);
    unsigned i = atomic_load_explicit(&tail, memory_order_relaxed);
    bool drawn = false;
    while (i != to && !drawn)
    {
        const uint32_t w = list[i++ & MASK];
        switch (w >> 28)
        {
        case W_REG: ppu_write(ppu, w >> 8 & 0xff, w & 0xff); break;
        case W_LINE: draw_line(ppu, w & 0x1ff); drawn = true; break;
        case W_SHOW: show(ppu, pictures[w % PICTURES]); break;
        case W_HIDE: show(ppu, NULL); break;
        case W_OVERSCAN: ppu_checkOverscan(ppu); break;
        case W_VBLANK: ppu_handleVblank(ppu); break;
        case W_END: end(); break;
        case W_DMA:
        {
            uint8_t regs[4];
            for (int k = 0; k < 4; k++)
                regs[k] = w >> (10 + k * 4) & 15 | (w >> 26 & 1 ? 0x20 : w >> 27 & 1 ? 0x10 : 0);
            const unsigned n = w & 0xff;
            ppu_dma_write(ppu, regs, w >> 8 & 3, (const uint8_t *)&list[i & MASK], n);
            i += (n + 3) / 4;
            break;
        }
        case W_SKIP: i += w & 0xffff; break;
        }
    }
    atomic_store_explicit(&tail, i, memory_order_release);
}

static bool empty(void)
{
    return atomic_load_explicit(&tail, memory_order_acquire) == at;
}

bool pic_help(Ppu *ppu)
{
    if (atomic_load_explicit(&tail, memory_order_relaxed) == atomic_load_explicit(&head, memory_order_relaxed))
        return false;
    if (atomic_exchange_explicit(&pic_lock, 1, memory_order_acquire))
        return false; // The main core does the rest
    do_some(ppu);
    atomic_store_explicit(&pic_lock, 0, memory_order_release);
    return true;
}

static void lock(void)
{
    SNES_PERF_BEGIN(start);
    while (atomic_exchange_explicit(&pic_lock, 1, memory_order_acquire))
        continue;
    SNES_PERF_END(snes_perf_wait, start);
}

void pic_take(Ppu *ppu)
{
    if (mine)
        return;
    atomic_store_explicit(&head, at, memory_order_release);
    lock();
    SNES_PERF_BEGIN(start);
    while (!empty())
        do_some(ppu);
    SNES_PERF_END(snes_perf_took, start);
    mine = true;
}

static void give(Ppu *ppu)
{
    seen_m7a = ppu->m7matrix[0], seen_m7b = ppu->m7matrix[1], seen_m7prev = ppu->m7prev;
    seen_even = ppu->evenFrame;
    mine = false;
    atomic_store_explicit(&pic_lock, 0, memory_order_release);
}

static void publish(void)
{
    atomic_store_explicit(&head, at, memory_order_release);
    wake_helper();
}

// The list is full: the main core helps until a quarter of it is free
static void make_room(Ppu *ppu, unsigned words)
{
    room = atomic_load_explicit(&tail, memory_order_acquire) + PIC_LIST_WORDS;
    if ((int)(room - at) >= (int)words)
        return;
    atomic_store_explicit(&head, at, memory_order_release);
    lock();
    SNES_PERF_BEGIN(start);
    while ((room = atomic_load_explicit(&tail, memory_order_relaxed) + PIC_LIST_WORDS) - at < PIC_LIST_WORDS / 4 + words)
        do_some(ppu);
    SNES_PERF_END(snes_perf_took, start);
    atomic_store_explicit(&pic_lock, 0, memory_order_release);
}

static inline void put(Ppu *ppu, uint32_t word)
{
    if (at == room)
        make_room(ppu, 1);
    list[at++ & MASK] = word;
}

void pic_begin(Ppu *ppu, uint16_t *picture)
{
    drawing = picture;
    asked = 0;
    if (picture)
    {
        if (pic_unfinished() == PICTURES - 1) // the slot after these is still read
            pic_take(ppu);
        pictures[begun % PICTURES] = picture;
        if (mine && wake_helper)
            give(ppu);
    }
    if (mine)
        show(ppu, picture);
    else
        put(ppu, picture ? WORD(W_SHOW, begun % PICTURES) : WORD(W_HIDE, 0));
    begun += drawing;
}

// Nothing is drawn after the start of the vertical blank, so the picture goes to the screen there
void pic_end(Ppu *ppu)
{
    if (!drawing)
        return;
    drawing = false;
    if (mine)
        end();
    else
        put(ppu, WORD(W_END, 0)), publish();
}

int pic_unfinished(void)
{
    return begun - atomic_load_explicit(&done, memory_order_acquire);
}

uint8_t pic_read(Ppu *ppu, uint8_t adr)
{
    if (!mine)
    {
        if (!(adr >= 0x38 && adr <= 0x3b) && adr != 0x3e)
            return ppu_read_seen(ppu, adr, seen_m7a, seen_m7b, seen_even);
        pic_take(ppu);
    }
    asked++;
    return ppu_read(ppu, adr);
}

void pic_write(Ppu *ppu, uint8_t adr, uint8_t val)
{
    if (adr == 0x33)
        pic_overscan = val & 4;
    if (mine)
    {
        ppu_write(ppu, adr, val);
        return;
    }
    if (adr >= 0x0d && adr <= 0x20) // see ppu_write
    {
        if (adr == 0x1b)
            seen_m7a = (int16_t)(val << 8 | seen_m7prev);
        else if (adr == 0x1c)
            seen_m7b = (int16_t)(val << 8 | seen_m7prev);
        if (adr >= 0x1b || adr <= 0x0e)
            seen_m7prev = val;
    }
    put(ppu, WORD(W_REG, adr << 8 | val));
}

void pic_dma_write(Ppu *ppu, const uint8_t regs[4], unsigned oi, const uint8_t *buf, uint32_t n)
{
    if (mine)
    {
        ppu_dma_write(ppu, regs, oi, buf, n);
        return;
    }
    // See ppu_dma_ports: all four are $2104, all are $2122, or each is $2118 or $2119
    uint32_t ports = regs[0] >= 0x20 ? 1 << 26 : regs[0] >= 0x10 ? 1 << 27 : 0;
    for (int k = 0; k < 4; k++)
        ports |= (regs[k] & 15) << (10 + k * 4);
    while (n)
    {
        const unsigned k = n < DMA_BLOCK ? n : DMA_BLOCK, words = (k + 3) / 4;
        if ((int)(room - at) < (int)(2 * words + 2))
            make_room(ppu, 2 * words + 2);
        const unsigned left = PIC_LIST_WORDS - 1 - (at & MASK); // after this word, before the list starts again
        if (left < words)
            list[at & MASK] = WORD(W_SKIP, left), at += left + 1;
        list[at++ & MASK] = WORD(W_DMA, ports | (oi & 3) << 8 | k);
        memcpy(&list[at & MASK], buf, k);
        at += words, buf += k, oi += k, n -= k;
    }
}

bool pic_check_overscan(Ppu *ppu)
{
    if (mine)
        return ppu_checkOverscan(ppu);
    put(ppu, WORD(W_OVERSCAN, 0));
    return pic_overscan;
}

void pic_vblank(Ppu *ppu)
{
    if (mine)
        ppu_handleVblank(ppu);
    else
        put(ppu, WORD(W_VBLANK, 0));
    pic_end(ppu);
}

void pic_line(Ppu *ppu, int line)
{
    if (mine)
    {
        // The game asked the Ppu for something. When it stops asking, the other core goes on
        if (drawing && wake_helper && asked < 2)
            give(ppu);
    }
    else if (!drawing && empty())
        pic_take(ppu);
    asked = 0;
    if (mine)
    {
        draw_line(ppu, line);
        return;
    }
    if (line == 0)
        seen_even = !seen_even;
    put(ppu, WORD(W_LINE, line));
    if (line & 7)
        atomic_store_explicit(&head, at, memory_order_release);
    else
        publish();
}
