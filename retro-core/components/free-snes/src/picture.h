// The picture chip's work, on the chip's other core: see picture.c
// Copyright (C) 2026 wilcox101-maker. Licence: MIT, like the core around it (see LICENSE).
#pragma once
#include "ppu.h"

extern bool pic_overscan; // SETINI's overscan bit as the game wrote it last: the scheduler asks for it

bool pic_init(void);
void pic_set_helper(void (*wake)(void), void (*finished)(uint16_t *picture));
bool pic_help(Ppu *ppu);

// The main core's side. pic_begin and pic_end go around every frame; picture is NULL for a hidden one.
void pic_begin(Ppu *ppu, uint16_t *picture);
void pic_end(Ppu *ppu);
int pic_unfinished(void);
void pic_take(Ppu *ppu); // everything written down is done, and the Ppu may be touched

uint8_t pic_read(Ppu *ppu, uint8_t adr);
void pic_write(Ppu *ppu, uint8_t adr, uint8_t val);
void pic_dma_write(Ppu *ppu, const uint8_t regs[4], unsigned oi, const uint8_t *buf, uint32_t n);
bool pic_check_overscan(Ppu *ppu);
void pic_vblank(Ppu *ppu);
void pic_line(Ppu *ppu, int line);
