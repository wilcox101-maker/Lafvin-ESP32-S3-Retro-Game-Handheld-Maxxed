/*
 * 68000 instructions that differ from Musashi's on the LAFVIN kit's Mega Drive. make_ops.py puts them in the place of
 * the ones with the same name in m68k_in.c. Same layout, same licence (MIT): derived from Musashi 4.60, copyright
 * 1998-2001 Karl Stenerud; the full text is in m68kcpu.h.
 */

Rows of the table that differ: name, size, processing, ea, pattern, allowed ea, modes, cycles.

M68KMAKE_TABLE_START
add       32  er    d     1101...010000...  ..........  U . . . .   8   .   .   .   .
add       32  er    a     1101...010001...  ..........  U . . . .   8   .   .   .   .
and       32  er    d     1100...010000...  ..........  U . . . .   8   .   .   .   .
or        32  er    d     1000...010000...  ..........  U . . . .   8   .   .   .   .
sub       32  er    d     1001...010000...  ..........  U . . . .   8   .   .   .   .
sub       32  er    a     1001...010001...  ..........  U . . . .   8   .   .   .   .
adda      32  .     d     1101...111000...  ..........  U . . . .   8   .   .   .   .
adda      32  .     a     1101...111001...  ..........  U . . . .   8   .   .   .   .
suba      32  .     d     1001...111000...  ..........  U . . . .   8   .   .   .   .
suba      32  .     a     1001...111001...  ..........  U . . . .   8   .   .   .   .
addq      16  .     a     0101...001001...  ..........  U . . . .   8   .   .   .   .
chk       16  .     d     0100...110000...  ..........  U . . . .   0   .   .   .   .
chk       16  .     .     0100...110......  A+-DXWLdxI  U . . . .   0   .   .   .   .
andi      32  .     d     0000001010000...  ..........  U . . . .  16   .   .   .   .
bchg      32  r     d     0000...101000...  ..........  U . . . .   6   .   .   .   .
bchg      32  s     d     0000100001000...  ..........  U . . . .  10   .   .   .   .
bclr      32  r     d     0000...110000...  ..........  U . . . .   8   .   .   .   .
bclr      32  s     d     0000100010000...  ..........  U . . . .  12   .   .   .   .
bset      32  r     d     0000...111000...  ..........  U . . . .   6   .   .   .   .
bset      32  s     d     0000100011000...  ..........  U . . . .  10   .   .   .   .
reset      0  .     .     0100111001110000  ..........  S . . . .   0   .   .   .   .
tas        8  .     .     0100101011......  A+-DXWL...  U . . . .  10   .   .   .   .
divs      16  .     d     1000...111000...  ..........  U . . . .   0   .   .   .   .
divs      16  .     .     1000...111......  A+-DXWLdxI  U . . . .   0   .   .   .   .
divu      16  .     d     1000...011000...  ..........  U . . . .   0   .   .   .   .
divu      16  .     .     1000...011......  A+-DXWLdxI  U . . . .   0   .   .   .   .

Handlers.

M68KMAKE_OP(divs, 16, ., d)
{
	USE_CYCLES(m68ki_divs(DX, MAKE_INT_16(DY)));
}

M68KMAKE_OP(divs, 16, ., .)
{
	USE_CYCLES(m68ki_divs(DX, MAKE_INT_16(M68KMAKE_GET_OPER_AY_16)));
}

M68KMAKE_OP(divu, 16, ., d)
{
	USE_CYCLES(m68ki_divu(DX, MASK_OUT_ABOVE_16(DY)));
}

M68KMAKE_OP(divu, 16, ., .)
{
	USE_CYCLES(m68ki_divu(DX, M68KMAKE_GET_OPER_AY_16));
}

M68KMAKE_OP(stop, 0, ., .)
{
	if(!FLAG_S)
	{
		m68ki_exception_privilege_violation();
		return;
	}
	uint new_sr = OPER_I_16();
	CPU_STOPPED = STOP_LEVEL_STOP;
	m68ki_set_sr(new_sr);
	/* Unless an interrupt came in at once, the rest of the time goes by */
	if(CPU_STOPPED)
		m68k.cycles = m68k.cycle_end - CYC * CLOCKS_PER_CYCLE;
}

M68KMAKE_OP(rte, 32, ., .)
{
	if(!FLAG_S)
	{
		m68ki_exception_privilege_violation();
		return;
	}
	uint new_sr = m68ki_pull_16();
	m68ki_jump(m68ki_pull_32());
	m68ki_set_sr(new_sr);
}

M68KMAKE_OP(movem, 32, re, pd)
{
	uint register_list = OPER_I_16();
	uint ea = AY;
	uint count = 0;

	for(uint* reg = REG_DA + 15; register_list; reg--, register_list >>= 1)
		if(register_list & 1)
		{
			ea -= 4;
			m68ki_write_32_pd(ea, *reg);
			count++;
		}
	AY = ea;

	USE_CYCLES(count<<CYC_MOVEM_L);
}

M68KMAKE_OP(move, 32, pd, d)
{
	uint res = DY;

	m68ki_write_32_pd(EA_AX_PD_32(), res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}

M68KMAKE_OP(move, 32, pd, a)
{
	uint res = AY;

	m68ki_write_32_pd(EA_AX_PD_32(), res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}

M68KMAKE_OP(move, 32, pd, .)
{
	uint res = M68KMAKE_GET_OPER_AY_32;

	m68ki_write_32_pd(EA_AX_PD_32(), res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}

M68KMAKE_OP(chk, 16, ., d)
{
	m68ki_chk(DX, DY);
	return;
}

M68KMAKE_OP(chk, 16, ., .)
{
	m68ki_chk(DX, M68KMAKE_GET_OPER_AY_16);
	return;
}

M68KMAKE_OP(bchg, 32, r, d)
{
	uint bit = DX & 0x1f;
	uint* r_dst = &DY;

	FLAG_Z = *r_dst & (1u << bit);
	*r_dst ^= (1u << bit);
	if(bit > 15)
		USE_CYCLES(2);
}

M68KMAKE_OP(bchg, 32, s, d)
{
	uint bit = OPER_I_8() & 0x1f;
	uint* r_dst = &DY;

	FLAG_Z = *r_dst & (1u << bit);
	*r_dst ^= (1u << bit);
	if(bit > 15)
		USE_CYCLES(2);
}

M68KMAKE_OP(bclr, 32, r, d)
{
	uint bit = DX & 0x1f;
	uint* r_dst = &DY;

	FLAG_Z = *r_dst & (1u << bit);
	*r_dst &= ~(1u << bit);
	if(bit > 15)
		USE_CYCLES(2);
}

M68KMAKE_OP(bclr, 32, s, d)
{
	uint bit = OPER_I_8() & 0x1f;
	uint* r_dst = &DY;

	FLAG_Z = *r_dst & (1u << bit);
	*r_dst &= ~(1u << bit);
	if(bit > 15)
		USE_CYCLES(2);
}

M68KMAKE_OP(bset, 32, r, d)
{
	uint bit = DX & 0x1f;
	uint* r_dst = &DY;

	FLAG_Z = *r_dst & (1u << bit);
	*r_dst |= (1u << bit);
	if(bit > 15)
		USE_CYCLES(2);
}

M68KMAKE_OP(bset, 32, s, d)
{
	uint bit = OPER_I_8() & 0x1f;
	uint* r_dst = &DY;

	FLAG_Z = *r_dst & (1u << bit);
	*r_dst |= (1u << bit);
	if(bit > 15)
		USE_CYCLES(2);
}

M68KMAKE_OP(mulu, 16, ., d)
{
	uint* r_dst = &DX;
	uint x = DY;
	uint res = MASK_OUT_ABOVE_16(x) * MASK_OUT_ABOVE_16(*r_dst);

	/* 2 cycles for every bit of the operand that is set */
	USE_CYCLES(2 * m68ki_count_bits(MASK_OUT_ABOVE_16(x)));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}

M68KMAKE_OP(mulu, 16, ., .)
{
	uint* r_dst = &DX;
	uint x = M68KMAKE_GET_OPER_AY_16;
	uint res = MASK_OUT_ABOVE_16(x) * MASK_OUT_ABOVE_16(*r_dst);

	/* 2 cycles for every bit of the operand that is set */
	USE_CYCLES(2 * m68ki_count_bits(MASK_OUT_ABOVE_16(x)));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}

M68KMAKE_OP(muls, 16, ., d)
{
	uint* r_dst = &DX;
	uint x = DY;
	uint res = MAKE_INT_16(x) * MAKE_INT_16(*r_dst);

	/* 2 cycles for every place where the bits of the operand change */
	USE_CYCLES(2 * m68ki_count_bits((x ^ (x << 1)) & 0xffff));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}

M68KMAKE_OP(muls, 16, ., .)
{
	uint* r_dst = &DX;
	uint x = M68KMAKE_GET_OPER_AY_16;
	uint res = MAKE_INT_16(x) * MAKE_INT_16(*r_dst);

	/* 2 cycles for every place where the bits of the operand change */
	USE_CYCLES(2 * m68ki_count_bits((x ^ (x << 1)) & 0xffff));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}

M68KMAKE_OP(abcd, 8, rr, .)
{
	uint* r_dst = &DX;
	*r_dst = MASK_OUT_BELOW_8(*r_dst) | m68ki_abcd(*r_dst, DY);
}

M68KMAKE_OP(abcd, 8, mm, ay7)
{
	uint src = OPER_A7_PD_8();
	uint ea  = EA_AX_PD_8();
	m68ki_write_8(ea, m68ki_abcd(m68ki_read_8(ea), src));
}

M68KMAKE_OP(abcd, 8, mm, axy7)
{
	uint src = OPER_A7_PD_8();
	uint ea  = EA_A7_PD_8();
	m68ki_write_8(ea, m68ki_abcd(m68ki_read_8(ea), src));
}

M68KMAKE_OP(abcd, 8, mm, .)
{
	uint src = OPER_AY_PD_8();
	uint ea  = EA_AX_PD_8();
	m68ki_write_8(ea, m68ki_abcd(m68ki_read_8(ea), src));
}

M68KMAKE_OP(abcd, 8, mm, ax7)
{
	uint src = OPER_AY_PD_8();
	uint ea  = EA_A7_PD_8();
	m68ki_write_8(ea, m68ki_abcd(m68ki_read_8(ea), src));
}

M68KMAKE_OP(sbcd, 8, rr, .)
{
	uint* r_dst = &DX;
	*r_dst = MASK_OUT_BELOW_8(*r_dst) | m68ki_sbcd(*r_dst, DY);
}

M68KMAKE_OP(sbcd, 8, mm, ay7)
{
	uint src = OPER_A7_PD_8();
	uint ea  = EA_AX_PD_8();
	m68ki_write_8(ea, m68ki_sbcd(m68ki_read_8(ea), src));
}

M68KMAKE_OP(sbcd, 8, mm, axy7)
{
	uint src = OPER_A7_PD_8();
	uint ea  = EA_A7_PD_8();
	m68ki_write_8(ea, m68ki_sbcd(m68ki_read_8(ea), src));
}

M68KMAKE_OP(sbcd, 8, mm, .)
{
	uint src = OPER_AY_PD_8();
	uint ea  = EA_AX_PD_8();
	m68ki_write_8(ea, m68ki_sbcd(m68ki_read_8(ea), src));
}

M68KMAKE_OP(sbcd, 8, mm, ax7)
{
	uint src = OPER_AY_PD_8();
	uint ea  = EA_A7_PD_8();
	m68ki_write_8(ea, m68ki_sbcd(m68ki_read_8(ea), src));
}

M68KMAKE_OP(nbcd, 8, ., d)
{
	uint* r_dst = &DY;
	*r_dst = MASK_OUT_BELOW_8(*r_dst) | m68ki_sbcd(0, *r_dst);
}

M68KMAKE_OP(nbcd, 8, ., .)
{
	uint ea = M68KMAKE_GET_EA_AY_8;
	m68ki_write_8(ea, m68ki_sbcd(0, m68ki_read_8(ea)));
}
