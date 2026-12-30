/*
 *                                  MUSASHI
 *                                Version 4.60
 *
 * A portable Motorola M680x0 processor emulation engine.
 * Copyright Karl Stenerud.  All rights reserved.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.

 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */

/* The 68000 of the Mega Drive app, as the rest of Gwenesis sees it. See m68kcpu.h for what changed from Musashi. */

#ifndef M68K__HEADER
#define M68K__HEADER

/* Another memory can be put under the processor for a test */
#ifdef M68K_BUS_HEADER
#include M68K_BUS_HEADER
#else
#include "m68k_bus.h"
#endif

/* Words in the cartridge and in the work RAM are in the byte order of the ESP32 */
#define ROM_SWAP
#define RAM_SWAP

/* An interrupt acknowledge callback returns this: the vector follows from the level */
#define M68K_INT_ACK_AUTOVECTOR    0xffffffff

typedef enum
{
	M68K_REG_D0, M68K_REG_D1, M68K_REG_D2, M68K_REG_D3, M68K_REG_D4, M68K_REG_D5, M68K_REG_D6, M68K_REG_D7,
	M68K_REG_A0, M68K_REG_A1, M68K_REG_A2, M68K_REG_A3, M68K_REG_A4, M68K_REG_A5, M68K_REG_A6, M68K_REG_A7,
	M68K_REG_PC,  /* Program Counter */
	M68K_REG_SR,  /* Status Register */
	M68K_REG_SP,  /* The current Stack Pointer (located in A7) */
	M68K_REG_USP, /* User Stack Pointer */
	M68K_REG_ISP, /* Interrupt Stack Pointer */
	M68K_REG_IR   /* Instruction register */
} m68k_register_t;

typedef struct
{
	unsigned int cycles;     /* Master clock cycles since the start of the frame */
	unsigned int cycle_end;  /* Where the current m68k_run() stops */
	unsigned int dar[16];    /* Data and Address Registers */
	unsigned int pc;         /* Program Counter */
	unsigned int ir;         /* Instruction Register */
	unsigned int x_flag;     /* Extend */
	unsigned int n_flag;     /* Negative */
	unsigned int not_z_flag; /* Zero, inverted for speedups */
	unsigned int v_flag;     /* Overflow */
	unsigned int c_flag;     /* Carry */
	unsigned int s_flag;     /* Supervisor */
	unsigned int t1_flag;    /* Trace: kept, but not acted on */
	unsigned int int_mask;   /* I0-I2 */
	unsigned int int_level;  /* State of interrupt pins IPL0-IPL2 */
	unsigned int stopped;    /* Stopped state */
	unsigned int sp[5];      /* User (0) and Interrupt (4) Stack Pointers */
	int (*int_ack_callback)(int int_level);
} m68ki_cpu_core;

extern m68ki_cpu_core m68k;

void m68k_init(void);
void m68k_pulse_reset(void);

/* Run until the master clock reaches `target`; the last instruction may go past it */
void m68k_run(unsigned int target);

/* Master clock cycles left in the current run, and the master clock itself */
int m68k_cycles_run(void);
int m68k_cycles_master(void);

/* Set the interrupt level, or add to its bits */
void m68k_set_irq(unsigned int int_level);
void m68k_update_irq(unsigned int mask);
void m68k_set_int_ack_callback(int (*callback)(int int_level));

unsigned int m68k_get_reg(m68k_register_t reg);
void m68k_set_reg(m68k_register_t reg, unsigned int value);

void gwenesis_m68k_save_state(void);
void gwenesis_m68k_load_state(void);

#endif /* M68K__HEADER */
