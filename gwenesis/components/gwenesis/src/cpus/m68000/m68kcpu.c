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

/* The 68000 of the Mega Drive app: the part around the instructions. See m68kcpu.h for what changed from Musashi. */

#include <string.h>
#include "m68kcpu.h"
#include "m68kops.h"
#ifndef M68K_NO_SAVES
#include "gwenesis_savestate.h"
#endif

m68ki_cpu_core m68k;

/* ------------------------- Exception Processing ------------------------- */

static void m68ki_exception(uint vector, uint pc)
{
	uint sr = m68ki_get_sr();

	FLAG_T1 = 0;
	m68ki_set_s_flag(SFLAG_SET);
	m68ki_push_32(pc);
	m68ki_push_16(sr);
	m68ki_jump(m68ki_read_32(vector << 2));
}

/* Service an interrupt request */
static __attribute__((noinline)) void m68ki_exception_interrupt(uint int_level)
{
	CPU_STOPPED = 0;

	/* The Mega Drive has no vectors of its own on the bus: the level gives the vector */
	m68k.int_ack_callback(int_level);
	m68ki_exception(EXCEPTION_INTERRUPT_AUTOVECTOR + int_level, REG_PC);

	/* If vector is uninitialized, call the uninitialized interrupt vector */
	if(REG_PC == 0)
		m68ki_jump(m68ki_read_32(EXCEPTION_UNINITIALIZED_INTERRUPT << 2));

	FLAG_INT_MASK = int_level << 8;

	/* 44 cycles (68000 User's Manual, table 8-14) for an acknowledge cycle of 4. An autovector is acknowledged in
	 * step with the E clock, a tenth of the 68000's (User's Manual, appendix B): 10 to 19 cycles, 14 on average */
	USE_CYCLES(54);
}

static inline void m68ki_check_interrupts(void)
{
	if(CPU_INT_LEVEL > FLAG_INT_MASK)
		m68ki_exception_interrupt(CPU_INT_LEVEL >> 8);
}

static void m68ki_set_sr(uint value)
{
	FLAG_T1 = BIT_F(value);
	FLAG_INT_MASK = value & 0x0700;
	m68ki_set_ccr(value);
	m68ki_set_s_flag((value >> 11) & 4);
	m68ki_check_interrupts();
}

/* ------------------------- Divide, Decimal, Check ------------------------ */

/* Times and flags in this part, also the ones that Motorola leaves undefined, are those of the 68000 test data that
 * tools/tests/gwenesis/m68000.sh runs. The functions for a division return its time without the operand's */

static uint m68ki_divide_by_zero(void)
{
	FLAG_N = NFLAG_CLEAR;
	FLAG_Z = ZFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	m68ki_exception(EXCEPTION_ZERO_DIVIDE, REG_PC);
	return 38;
}

static void m68ki_divide_overflow(void)
{
	FLAG_N = NFLAG_SET;
	FLAG_Z = ZFLAG_CLEAR;
	FLAG_V = VFLAG_SET;
	FLAG_C = CFLAG_CLEAR;
}

static void m68ki_divide_result(uint quotient, uint remainder)
{
	DX = (remainder << 16) | MASK_OUT_ABOVE_16(quotient);
	FLAG_N = NFLAG_16(quotient);
	FLAG_Z = MASK_OUT_ABOVE_16(quotient);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}

static uint m68ki_divu(uint dividend, uint divisor)
{
	if(divisor == 0)
		return m68ki_divide_by_zero();

	if((dividend >> 16) >= divisor)
	{
		m68ki_divide_overflow();
		return 10;
	}

	m68ki_divide_result(dividend / divisor, dividend % divisor);

	/* One bit of the quotient after another: shift the dividend, subtract the divisor when it fits. When the shift
	 * pushes a bit out, it fits for certain and the comparison is saved. The last bit has a fixed time */
	uint time = 76;
	uint rest = dividend;
	divisor <<= 16;
	for(int bit = 0; bit < 15; bit++)
	{
		uint out = rest & 0x80000000;
		rest <<= 1;
		if(out)
			rest -= divisor;
		else if(rest >= divisor)
		{
			rest -= divisor;
			time += 2;
		}
		else
			time += 4;
	}
	return time;
}

static uint m68ki_divs(uint dividend, uint divisor)
{
	if(divisor == 0)
		return m68ki_divide_by_zero();

	int minus = BIT_1F(dividend) != 0, divisor_minus = BIT_1F(divisor) != 0;
	uint a = minus ? -dividend : dividend, b = divisor_minus ? -divisor : divisor;

	/* The 68000 divides without the signs, and finds the first kind of overflow before it starts */
	if((a >> 16) >= b)
	{
		m68ki_divide_overflow();
		return minus ? 18 : 16;
	}

	uint quotient = a / b, remainder = a % b;
	uint time = 120 + 2 * (15 - m68ki_count_bits(quotient >> 1));
	time += minus ? (divisor_minus ? 4 : 6) : (divisor_minus ? 2 : 0);

	/* The other kind only shows once the quotient gets its sign */
	if(quotient > 0x7fff + (uint)(minus ^ divisor_minus))
		m68ki_divide_overflow();
	else
		m68ki_divide_result(minus ^ divisor_minus ? -quotient : quotient, minus ? -remainder : remainder);
	return time;
}

static uint m68ki_abcd(uint dst, uint src)
{
	dst &= 0xff;
	src &= 0xff;
	/* A binary addition, then 6 for each digit that went over 9 or over 15 */
	uint sum = dst + src + XFLAG_AS_1();
	uint over_15 = ((dst & src) | (~sum & (dst | src))) & 0x88;
	uint over_9 = (((sum + 0x66) ^ sum) & 0x110) >> 1;
	uint digits = over_15 | over_9;
	uint res = sum + digits - (digits >> 2);

	FLAG_X = FLAG_C = ((over_15 | (sum & ~res)) & 0x80) << 1;
	FLAG_V = ~sum & res;
	FLAG_N = NFLAG_8(res);
	FLAG_Z |= res & 0xff;
	return res & 0xff;
}

static uint m68ki_sbcd(uint dst, uint src)
{
	dst &= 0xff;
	src &= 0xff;
	/* A binary subtraction, then 6 less for each digit that borrowed */
	uint diff = dst - src - XFLAG_AS_1();
	uint digits = ((~dst & src) | (diff & (~dst | src))) & 0x88;
	uint res = diff - (digits - (digits >> 2));

	FLAG_X = FLAG_C = ((digits | (~diff & res)) & 0x80) << 1;
	FLAG_V = diff & ~res;
	FLAG_N = NFLAG_8(res);
	FLAG_Z |= res & 0xff;
	return res & 0xff;
}

static void m68ki_chk(uint value, uint bound)
{
	sint src = MAKE_INT_16(value);
	sint limit = MAKE_INT_16(bound);

	FLAG_Z = ZFLAG_16(src);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_N = src < 0 ? NFLAG_SET : NFLAG_CLEAR;

	if(src >= 0 && src <= limit)
	{
		USE_CYCLES(10);
		return;
	}
	m68ki_exception(EXCEPTION_CHK, REG_PC);
	/* It looks at the upper bound first, and is 2 cycles faster when that comparison looks or is too high */
	USE_CYCLES(src > limit || MAKE_INT_16(src - limit) > 0 ? 38 : 40);
}

/* ------------------------------- Interface ------------------------------- */

void m68k_run(uint target)
{
	/* Make sure CPU is not already ahead */
	if(m68k.cycles >= target)
		return;

	m68ki_check_interrupts();

	if(CPU_STOPPED)
	{
		m68k.cycles = target;
		return;
	}

	m68k.cycle_end = target;

	while(m68k.cycles < target)
	{
		REG_IR = m68ki_read_imm_16();
		uint time = m68ki_jump_table[REG_IR]();
		USE_CYCLES(time);
	}
}

int m68k_cycles_run(void)
{
	return m68k.cycle_end - m68k.cycles;
}

int m68k_cycles_master(void)
{
	return m68k.cycles;
}

void m68k_set_irq(uint int_level)
{
	CPU_INT_LEVEL = int_level << 8;
}

void m68k_update_irq(uint mask)
{
	CPU_INT_LEVEL |= mask << 8;
}

static int default_int_ack_callback(int int_level)
{
	CPU_INT_LEVEL = 0;
	return M68K_INT_ACK_AUTOVECTOR;
}

void m68k_set_int_ack_callback(int (*callback)(int int_level))
{
	m68k.int_ack_callback = callback ? callback : default_int_ack_callback;
}

void m68k_init(void)
{
	m68k_set_int_ack_callback(NULL);
}

void m68k_pulse_reset(void)
{
	CPU_STOPPED = 0;
	FLAG_T1 = 0;
	FLAG_INT_MASK = 0x0700;
	CPU_INT_LEVEL = 0;
	m68ki_set_s_flag(SFLAG_SET);

	/* Read the initial stack pointer and program counter */
	m68ki_jump(0);
	REG_SP = m68ki_read_imm_32();
	m68ki_jump(m68ki_read_imm_32());

	USE_CYCLES(40);
}

uint m68k_get_reg(m68k_register_t reg)
{
	switch(reg)
	{
		case M68K_REG_PC:  return REG_PC;
		case M68K_REG_SR:  return m68ki_get_sr();
		case M68K_REG_SP:  return REG_SP;
		case M68K_REG_USP: return FLAG_S ? REG_USP : REG_SP;
		case M68K_REG_ISP: return FLAG_S ? REG_SP : REG_ISP;
		case M68K_REG_IR:  return REG_IR;
		default:           return reg <= M68K_REG_A7 ? REG_DA[reg] : 0;
	}
}

void m68k_set_reg(m68k_register_t reg, uint value)
{
	switch(reg)
	{
		case M68K_REG_PC:  m68ki_jump(value); return;
		case M68K_REG_SR:  m68ki_set_sr(value); return;
		case M68K_REG_SP:  REG_SP = value; return;
		case M68K_REG_USP: *(FLAG_S ? &REG_USP : &REG_SP) = value; return;
		case M68K_REG_ISP: *(FLAG_S ? &REG_SP : &REG_ISP) = value; return;
		case M68K_REG_IR:  REG_IR = MASK_OUT_ABOVE_16(value); return;
		default:           if(reg <= M68K_REG_A7) REG_DA[reg] = value; return;
	}
}

#ifndef M68K_NO_SAVES
/* The same names and values as before the change of processor code, so saved games load in both directions */
void gwenesis_m68k_save_state(void)
{
	SaveState *state = saveGwenesisStateOpenForWrite("m68k");

	saveGwenesisStateSetBuffer(state, "REG_D", REG_DA, sizeof(REG_DA));
	saveGwenesisStateSet(state, "SR", m68ki_get_sr());
	saveGwenesisStateSet(state, "REG_PC", REG_PC);
	saveGwenesisStateSet(state, "REG_SP", REG_SP);
	saveGwenesisStateSet(state, "REG_USP", REG_USP);
	saveGwenesisStateSet(state, "REG_ISP", REG_ISP);
	saveGwenesisStateSet(state, "REG_IR", REG_IR);
	saveGwenesisStateSet(state, "m68k_cycle_end", m68k.cycle_end);
	saveGwenesisStateSet(state, "m68k_cycles", m68k.cycles);
	saveGwenesisStateSet(state, "m68k_int_level", CPU_INT_LEVEL);
	saveGwenesisStateSet(state, "m68k_stopped", CPU_STOPPED);
}

void gwenesis_m68k_load_state(void)
{
	SaveState *state = saveGwenesisStateOpenForRead("m68k");
	saveGwenesisStateGetBuffer(state, "REG_D", REG_DA, sizeof(REG_DA));

	uint sr = saveGwenesisStateGet(state, "SR");

	/* Not m68ki_set_sr(): it could take an interrupt and swap the stack pointers */
	FLAG_T1 = BIT_F(sr);
	FLAG_S = (sr >> 11) & 4;
	FLAG_INT_MASK = sr & 0x0700;
	m68ki_set_ccr(sr);
	REG_PC = saveGwenesisStateGet(state, "REG_PC");
	REG_SP = saveGwenesisStateGet(state, "REG_SP");
	REG_USP = saveGwenesisStateGet(state, "REG_USP");
	REG_ISP = saveGwenesisStateGet(state, "REG_ISP");
	REG_IR = saveGwenesisStateGet(state, "REG_IR");
	m68k.cycle_end = saveGwenesisStateGet(state, "m68k_cycle_end");
	m68k.cycles = saveGwenesisStateGet(state, "m68k_cycles");
	CPU_INT_LEVEL = saveGwenesisStateGet(state, "m68k_int_level");
	CPU_STOPPED = saveGwenesisStateGet(state, "m68k_stopped");
}
#endif
