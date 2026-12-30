/*
 * The 68000's instructions. Written by tools/lafvin/musashi/make_ops.py from m68k_in.c and m68k_md.c: change those.
 *
 * From Musashi 4.60, copyright 1998-2001 Karl Stenerud, MIT licence (the full text is in m68kcpu.h).
 */

static int op_1010(void)
{
	enum { CYC = 4 };
	m68ki_exception_1010();
	return CYC;
}

static int op_1111(void)
{
	enum { CYC = 4 };
	m68ki_exception_1111();
	return CYC;
}

static int op_abcd_8_rr(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DX;
	*r_dst = MASK_OUT_BELOW_8(*r_dst) | m68ki_abcd(*r_dst, DY);
	return CYC;
}

static int op_abcd_8_mm_ax7(void)
{
	enum { CYC = 18 };
	uint src = OPER_AY_PD_8();
	uint ea  = EA_A7_PD_8();
	m68ki_write_8(ea, m68ki_abcd(m68ki_read_8(ea), src));
	return CYC;
}

static int op_abcd_8_mm_ay7(void)
{
	enum { CYC = 18 };
	uint src = OPER_A7_PD_8();
	uint ea  = EA_AX_PD_8();
	m68ki_write_8(ea, m68ki_abcd(m68ki_read_8(ea), src));
	return CYC;
}

static int op_abcd_8_mm_axy7(void)
{
	enum { CYC = 18 };
	uint src = OPER_A7_PD_8();
	uint ea  = EA_A7_PD_8();
	m68ki_write_8(ea, m68ki_abcd(m68ki_read_8(ea), src));
	return CYC;
}

static int op_abcd_8_mm(void)
{
	enum { CYC = 18 };
	uint src = OPER_AY_PD_8();
	uint ea  = EA_AX_PD_8();
	m68ki_write_8(ea, m68ki_abcd(m68ki_read_8(ea), src));
	return CYC;
}

static int op_add_8_er_d(void)
{
	enum { CYC = 4 };
	uint* r_dst = &DX;
	uint src = MASK_OUT_ABOVE_8(DY);
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_add_8_er_ai(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DX;
	uint src = OPER_AY_AI_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_add_8_er_pi(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DX;
	uint src = OPER_AY_PI_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_add_8_er_pi7(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DX;
	uint src = OPER_A7_PI_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_add_8_er_pd(void)
{
	enum { CYC = 10 };
	uint* r_dst = &DX;
	uint src = OPER_AY_PD_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_add_8_er_pd7(void)
{
	enum { CYC = 10 };
	uint* r_dst = &DX;
	uint src = OPER_A7_PD_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_add_8_er_di(void)
{
	enum { CYC = 12 };
	uint* r_dst = &DX;
	uint src = OPER_AY_DI_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_add_8_er_ix(void)
{
	enum { CYC = 14 };
	uint* r_dst = &DX;
	uint src = OPER_AY_IX_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_add_8_er_aw(void)
{
	enum { CYC = 12 };
	uint* r_dst = &DX;
	uint src = OPER_AW_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_add_8_er_al(void)
{
	enum { CYC = 16 };
	uint* r_dst = &DX;
	uint src = OPER_AL_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_add_8_er_pcdi(void)
{
	enum { CYC = 12 };
	uint* r_dst = &DX;
	uint src = OPER_PCDI_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_add_8_er_pcix(void)
{
	enum { CYC = 14 };
	uint* r_dst = &DX;
	uint src = OPER_PCIX_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_add_8_er_i(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DX;
	uint src = OPER_I_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_add_16_er_d(void)
{
	enum { CYC = 4 };
	uint* r_dst = &DX;
	uint src = MASK_OUT_ABOVE_16(DY);
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_add_16_er_a(void)
{
	enum { CYC = 4 };
	uint* r_dst = &DX;
	uint src = MASK_OUT_ABOVE_16(AY);
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_add_16_er_ai(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DX;
	uint src = OPER_AY_AI_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_add_16_er_pi(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DX;
	uint src = OPER_AY_PI_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_add_16_er_pd(void)
{
	enum { CYC = 10 };
	uint* r_dst = &DX;
	uint src = OPER_AY_PD_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_add_16_er_di(void)
{
	enum { CYC = 12 };
	uint* r_dst = &DX;
	uint src = OPER_AY_DI_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_add_16_er_ix(void)
{
	enum { CYC = 14 };
	uint* r_dst = &DX;
	uint src = OPER_AY_IX_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_add_16_er_aw(void)
{
	enum { CYC = 12 };
	uint* r_dst = &DX;
	uint src = OPER_AW_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_add_16_er_al(void)
{
	enum { CYC = 16 };
	uint* r_dst = &DX;
	uint src = OPER_AL_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_add_16_er_pcdi(void)
{
	enum { CYC = 12 };
	uint* r_dst = &DX;
	uint src = OPER_PCDI_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_add_16_er_pcix(void)
{
	enum { CYC = 14 };
	uint* r_dst = &DX;
	uint src = OPER_PCIX_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_add_16_er_i(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DX;
	uint src = OPER_I_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_add_32_er_d(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DX;
	uint src = DY;
	uint dst = *r_dst;
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
	return CYC;
}

static int op_add_32_er_a(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DX;
	uint src = AY;
	uint dst = *r_dst;
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
	return CYC;
}

static int op_add_32_er_ai(void)
{
	enum { CYC = 14 };
	uint* r_dst = &DX;
	uint src = OPER_AY_AI_32();
	uint dst = *r_dst;
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
	return CYC;
}

static int op_add_32_er_pi(void)
{
	enum { CYC = 14 };
	uint* r_dst = &DX;
	uint src = OPER_AY_PI_32();
	uint dst = *r_dst;
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
	return CYC;
}

static int op_add_32_er_pd(void)
{
	enum { CYC = 16 };
	uint* r_dst = &DX;
	uint src = OPER_AY_PD_32();
	uint dst = *r_dst;
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
	return CYC;
}

static int op_add_32_er_di(void)
{
	enum { CYC = 18 };
	uint* r_dst = &DX;
	uint src = OPER_AY_DI_32();
	uint dst = *r_dst;
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
	return CYC;
}

static int op_add_32_er_ix(void)
{
	enum { CYC = 20 };
	uint* r_dst = &DX;
	uint src = OPER_AY_IX_32();
	uint dst = *r_dst;
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
	return CYC;
}

static int op_add_32_er_aw(void)
{
	enum { CYC = 18 };
	uint* r_dst = &DX;
	uint src = OPER_AW_32();
	uint dst = *r_dst;
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
	return CYC;
}

static int op_add_32_er_al(void)
{
	enum { CYC = 22 };
	uint* r_dst = &DX;
	uint src = OPER_AL_32();
	uint dst = *r_dst;
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
	return CYC;
}

static int op_add_32_er_pcdi(void)
{
	enum { CYC = 18 };
	uint* r_dst = &DX;
	uint src = OPER_PCDI_32();
	uint dst = *r_dst;
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
	return CYC;
}

static int op_add_32_er_pcix(void)
{
	enum { CYC = 20 };
	uint* r_dst = &DX;
	uint src = OPER_PCIX_32();
	uint dst = *r_dst;
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
	return CYC;
}

static int op_add_32_er_i(void)
{
	enum { CYC = 16 };
	uint* r_dst = &DX;
	uint src = OPER_I_32();
	uint dst = *r_dst;
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
	return CYC;
}

static int op_add_8_re_ai(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_AI_8();
	uint src = MASK_OUT_ABOVE_8(DX);
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_add_8_re_pi(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_PI_8();
	uint src = MASK_OUT_ABOVE_8(DX);
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_add_8_re_pi7(void)
{
	enum { CYC = 12 };
	uint ea = EA_A7_PI_8();
	uint src = MASK_OUT_ABOVE_8(DX);
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_add_8_re_pd(void)
{
	enum { CYC = 14 };
	uint ea = EA_AY_PD_8();
	uint src = MASK_OUT_ABOVE_8(DX);
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_add_8_re_pd7(void)
{
	enum { CYC = 14 };
	uint ea = EA_A7_PD_8();
	uint src = MASK_OUT_ABOVE_8(DX);
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_add_8_re_di(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_DI_8();
	uint src = MASK_OUT_ABOVE_8(DX);
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_add_8_re_ix(void)
{
	enum { CYC = 18 };
	uint ea = EA_AY_IX_8();
	uint src = MASK_OUT_ABOVE_8(DX);
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_add_8_re_aw(void)
{
	enum { CYC = 16 };
	uint ea = EA_AW_8();
	uint src = MASK_OUT_ABOVE_8(DX);
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_add_8_re_al(void)
{
	enum { CYC = 20 };
	uint ea = EA_AL_8();
	uint src = MASK_OUT_ABOVE_8(DX);
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_add_16_re_ai(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_AI_16();
	uint src = MASK_OUT_ABOVE_16(DX);
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_add_16_re_pi(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_PI_16();
	uint src = MASK_OUT_ABOVE_16(DX);
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_add_16_re_pd(void)
{
	enum { CYC = 14 };
	uint ea = EA_AY_PD_16();
	uint src = MASK_OUT_ABOVE_16(DX);
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_add_16_re_di(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_DI_16();
	uint src = MASK_OUT_ABOVE_16(DX);
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_add_16_re_ix(void)
{
	enum { CYC = 18 };
	uint ea = EA_AY_IX_16();
	uint src = MASK_OUT_ABOVE_16(DX);
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_add_16_re_aw(void)
{
	enum { CYC = 16 };
	uint ea = EA_AW_16();
	uint src = MASK_OUT_ABOVE_16(DX);
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_add_16_re_al(void)
{
	enum { CYC = 20 };
	uint ea = EA_AL_16();
	uint src = MASK_OUT_ABOVE_16(DX);
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_add_32_re_ai(void)
{
	enum { CYC = 20 };
	uint ea = EA_AY_AI_32();
	uint src = DX;
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_add_32_re_pi(void)
{
	enum { CYC = 20 };
	uint ea = EA_AY_PI_32();
	uint src = DX;
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_add_32_re_pd(void)
{
	enum { CYC = 22 };
	uint ea = EA_AY_PD_32();
	uint src = DX;
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_add_32_re_di(void)
{
	enum { CYC = 24 };
	uint ea = EA_AY_DI_32();
	uint src = DX;
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_add_32_re_ix(void)
{
	enum { CYC = 26 };
	uint ea = EA_AY_IX_32();
	uint src = DX;
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_add_32_re_aw(void)
{
	enum { CYC = 24 };
	uint ea = EA_AW_32();
	uint src = DX;
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_add_32_re_al(void)
{
	enum { CYC = 28 };
	uint ea = EA_AL_32();
	uint src = DX;
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_adda_16_d(void)
{
	enum { CYC = 8 };
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + MAKE_INT_16(DY));
	return CYC;
}

static int op_adda_16_a(void)
{
	enum { CYC = 8 };
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + MAKE_INT_16(AY));
	return CYC;
}

static int op_adda_16_ai(void)
{
	enum { CYC = 12 };
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_AY_AI_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
	return CYC;
}

static int op_adda_16_pi(void)
{
	enum { CYC = 12 };
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_AY_PI_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
	return CYC;
}

static int op_adda_16_pd(void)
{
	enum { CYC = 14 };
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_AY_PD_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
	return CYC;
}

static int op_adda_16_di(void)
{
	enum { CYC = 16 };
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_AY_DI_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
	return CYC;
}

static int op_adda_16_ix(void)
{
	enum { CYC = 18 };
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_AY_IX_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
	return CYC;
}

static int op_adda_16_aw(void)
{
	enum { CYC = 16 };
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_AW_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
	return CYC;
}

static int op_adda_16_al(void)
{
	enum { CYC = 20 };
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_AL_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
	return CYC;
}

static int op_adda_16_pcdi(void)
{
	enum { CYC = 16 };
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_PCDI_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
	return CYC;
}

static int op_adda_16_pcix(void)
{
	enum { CYC = 18 };
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_PCIX_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
	return CYC;
}

static int op_adda_16_i(void)
{
	enum { CYC = 12 };
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_I_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
	return CYC;
}

static int op_adda_32_d(void)
{
	enum { CYC = 8 };
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + DY);
	return CYC;
}

static int op_adda_32_a(void)
{
	enum { CYC = 8 };
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + AY);
	return CYC;
}

static int op_adda_32_ai(void)
{
	enum { CYC = 14 };
	uint src = OPER_AY_AI_32();
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
	return CYC;
}

static int op_adda_32_pi(void)
{
	enum { CYC = 14 };
	uint src = OPER_AY_PI_32();
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
	return CYC;
}

static int op_adda_32_pd(void)
{
	enum { CYC = 16 };
	uint src = OPER_AY_PD_32();
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
	return CYC;
}

static int op_adda_32_di(void)
{
	enum { CYC = 18 };
	uint src = OPER_AY_DI_32();
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
	return CYC;
}

static int op_adda_32_ix(void)
{
	enum { CYC = 20 };
	uint src = OPER_AY_IX_32();
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
	return CYC;
}

static int op_adda_32_aw(void)
{
	enum { CYC = 18 };
	uint src = OPER_AW_32();
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
	return CYC;
}

static int op_adda_32_al(void)
{
	enum { CYC = 22 };
	uint src = OPER_AL_32();
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
	return CYC;
}

static int op_adda_32_pcdi(void)
{
	enum { CYC = 18 };
	uint src = OPER_PCDI_32();
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
	return CYC;
}

static int op_adda_32_pcix(void)
{
	enum { CYC = 20 };
	uint src = OPER_PCIX_32();
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
	return CYC;
}

static int op_adda_32_i(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_32();
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
	return CYC;
}

static int op_addi_8_d(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DY;
	uint src = OPER_I_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_addi_8_ai(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_8();
	uint ea = EA_AY_AI_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_addi_8_pi(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_8();
	uint ea = EA_AY_PI_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_addi_8_pi7(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_8();
	uint ea = EA_A7_PI_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_addi_8_pd(void)
{
	enum { CYC = 18 };
	uint src = OPER_I_8();
	uint ea = EA_AY_PD_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_addi_8_pd7(void)
{
	enum { CYC = 18 };
	uint src = OPER_I_8();
	uint ea = EA_A7_PD_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_addi_8_di(void)
{
	enum { CYC = 20 };
	uint src = OPER_I_8();
	uint ea = EA_AY_DI_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_addi_8_ix(void)
{
	enum { CYC = 22 };
	uint src = OPER_I_8();
	uint ea = EA_AY_IX_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_addi_8_aw(void)
{
	enum { CYC = 20 };
	uint src = OPER_I_8();
	uint ea = EA_AW_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_addi_8_al(void)
{
	enum { CYC = 24 };
	uint src = OPER_I_8();
	uint ea = EA_AL_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_addi_16_d(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DY;
	uint src = OPER_I_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_addi_16_ai(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_16();
	uint ea = EA_AY_AI_16();
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_addi_16_pi(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_16();
	uint ea = EA_AY_PI_16();
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_addi_16_pd(void)
{
	enum { CYC = 18 };
	uint src = OPER_I_16();
	uint ea = EA_AY_PD_16();
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_addi_16_di(void)
{
	enum { CYC = 20 };
	uint src = OPER_I_16();
	uint ea = EA_AY_DI_16();
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_addi_16_ix(void)
{
	enum { CYC = 22 };
	uint src = OPER_I_16();
	uint ea = EA_AY_IX_16();
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_addi_16_aw(void)
{
	enum { CYC = 20 };
	uint src = OPER_I_16();
	uint ea = EA_AW_16();
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_addi_16_al(void)
{
	enum { CYC = 24 };
	uint src = OPER_I_16();
	uint ea = EA_AL_16();
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_addi_32_d(void)
{
	enum { CYC = 16 };
	uint* r_dst = &DY;
	uint src = OPER_I_32();
	uint dst = *r_dst;
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
	return CYC;
}

static int op_addi_32_ai(void)
{
	enum { CYC = 28 };
	uint src = OPER_I_32();
	uint ea = EA_AY_AI_32();
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_addi_32_pi(void)
{
	enum { CYC = 28 };
	uint src = OPER_I_32();
	uint ea = EA_AY_PI_32();
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_addi_32_pd(void)
{
	enum { CYC = 30 };
	uint src = OPER_I_32();
	uint ea = EA_AY_PD_32();
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_addi_32_di(void)
{
	enum { CYC = 32 };
	uint src = OPER_I_32();
	uint ea = EA_AY_DI_32();
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_addi_32_ix(void)
{
	enum { CYC = 34 };
	uint src = OPER_I_32();
	uint ea = EA_AY_IX_32();
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_addi_32_aw(void)
{
	enum { CYC = 32 };
	uint src = OPER_I_32();
	uint ea = EA_AW_32();
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_addi_32_al(void)
{
	enum { CYC = 36 };
	uint src = OPER_I_32();
	uint ea = EA_AL_32();
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_addq_8_d(void)
{
	enum { CYC = 4 };
	uint* r_dst = &DY;
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_addq_8_ai(void)
{
	enum { CYC = 12 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_AI_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_addq_8_pi(void)
{
	enum { CYC = 12 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_PI_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_addq_8_pi7(void)
{
	enum { CYC = 12 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_A7_PI_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_addq_8_pd(void)
{
	enum { CYC = 14 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_PD_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_addq_8_pd7(void)
{
	enum { CYC = 14 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_A7_PD_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_addq_8_di(void)
{
	enum { CYC = 16 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_DI_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_addq_8_ix(void)
{
	enum { CYC = 18 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_IX_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_addq_8_aw(void)
{
	enum { CYC = 16 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AW_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_addq_8_al(void)
{
	enum { CYC = 20 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AL_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_addq_16_d(void)
{
	enum { CYC = 4 };
	uint* r_dst = &DY;
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_addq_16_a(void)
{
	enum { CYC = 8 };
	uint* r_dst = &AY;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + (((REG_IR >> 9) - 1) & 7) + 1);
	return CYC;
}

static int op_addq_16_ai(void)
{
	enum { CYC = 12 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_AI_16();
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_addq_16_pi(void)
{
	enum { CYC = 12 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_PI_16();
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_addq_16_pd(void)
{
	enum { CYC = 14 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_PD_16();
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_addq_16_di(void)
{
	enum { CYC = 16 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_DI_16();
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_addq_16_ix(void)
{
	enum { CYC = 18 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_IX_16();
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_addq_16_aw(void)
{
	enum { CYC = 16 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AW_16();
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_addq_16_al(void)
{
	enum { CYC = 20 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AL_16();
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_addq_32_d(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DY;
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint dst = *r_dst;
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
	return CYC;
}

static int op_addq_32_a(void)
{
	enum { CYC = 8 };
	uint* r_dst = &AY;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + (((REG_IR >> 9) - 1) & 7) + 1);
	return CYC;
}

static int op_addq_32_ai(void)
{
	enum { CYC = 20 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_AI_32();
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;


	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_addq_32_pi(void)
{
	enum { CYC = 20 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_PI_32();
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;


	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_addq_32_pd(void)
{
	enum { CYC = 22 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_PD_32();
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;


	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_addq_32_di(void)
{
	enum { CYC = 24 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_DI_32();
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;


	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_addq_32_ix(void)
{
	enum { CYC = 26 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_IX_32();
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;


	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_addq_32_aw(void)
{
	enum { CYC = 24 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AW_32();
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;


	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_addq_32_al(void)
{
	enum { CYC = 28 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AL_32();
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;


	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_addx_8_rr(void)
{
	enum { CYC = 4 };
	uint* r_dst = &DX;
	uint src = MASK_OUT_ABOVE_8(DY);
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src + dst + XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;
	return CYC;
}

static int op_addx_16_rr(void)
{
	enum { CYC = 4 };
	uint* r_dst = &DX;
	uint src = MASK_OUT_ABOVE_16(DY);
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src + dst + XFLAG_AS_1();

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);

	res = MASK_OUT_ABOVE_16(res);
	FLAG_Z |= res;

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
	return CYC;
}

static int op_addx_32_rr(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DX;
	uint src = DY;
	uint dst = *r_dst;
	uint res = src + dst + XFLAG_AS_1();

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);

	res = MASK_OUT_ABOVE_32(res);
	FLAG_Z |= res;

	*r_dst = res;
	return CYC;
}

static int op_addx_8_mm_ax7(void)
{
	enum { CYC = 18 };
	uint src = OPER_AY_PD_8();
	uint ea  = EA_A7_PD_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst + XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	m68ki_write_8(ea, res);
	return CYC;
}

static int op_addx_8_mm_ay7(void)
{
	enum { CYC = 18 };
	uint src = OPER_A7_PD_8();
	uint ea  = EA_AX_PD_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst + XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	m68ki_write_8(ea, res);
	return CYC;
}

static int op_addx_8_mm_axy7(void)
{
	enum { CYC = 18 };
	uint src = OPER_A7_PD_8();
	uint ea  = EA_A7_PD_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst + XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	m68ki_write_8(ea, res);
	return CYC;
}

static int op_addx_8_mm(void)
{
	enum { CYC = 18 };
	uint src = OPER_AY_PD_8();
	uint ea  = EA_AX_PD_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst + XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	m68ki_write_8(ea, res);
	return CYC;
}

static int op_addx_16_mm(void)
{
	enum { CYC = 18 };
	uint src = OPER_AY_PD_16();
	uint ea  = EA_AX_PD_16();
	uint dst = m68ki_read_16(ea);
	uint res = src + dst + XFLAG_AS_1();

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);

	res = MASK_OUT_ABOVE_16(res);
	FLAG_Z |= res;

	m68ki_write_16(ea, res);
	return CYC;
}

static int op_addx_32_mm(void)
{
	enum { CYC = 30 };
	uint src = OPER_AY_PD_32();
	uint ea  = EA_AX_PD_32();
	uint dst = m68ki_read_32(ea);
	uint res = src + dst + XFLAG_AS_1();

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);

	res = MASK_OUT_ABOVE_32(res);
	FLAG_Z |= res;

	m68ki_write_32(ea, res);
	return CYC;
}

static int op_and_8_er_d(void)
{
	enum { CYC = 4 };
	FLAG_Z = MASK_OUT_ABOVE_8(DX &= (DY | 0xffffff00));

	FLAG_N = NFLAG_8(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_8_er_ai(void)
{
	enum { CYC = 8 };
	FLAG_Z = MASK_OUT_ABOVE_8(DX &= (OPER_AY_AI_8() | 0xffffff00));

	FLAG_N = NFLAG_8(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_8_er_pi(void)
{
	enum { CYC = 8 };
	FLAG_Z = MASK_OUT_ABOVE_8(DX &= (OPER_AY_PI_8() | 0xffffff00));

	FLAG_N = NFLAG_8(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_8_er_pi7(void)
{
	enum { CYC = 8 };
	FLAG_Z = MASK_OUT_ABOVE_8(DX &= (OPER_A7_PI_8() | 0xffffff00));

	FLAG_N = NFLAG_8(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_8_er_pd(void)
{
	enum { CYC = 10 };
	FLAG_Z = MASK_OUT_ABOVE_8(DX &= (OPER_AY_PD_8() | 0xffffff00));

	FLAG_N = NFLAG_8(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_8_er_pd7(void)
{
	enum { CYC = 10 };
	FLAG_Z = MASK_OUT_ABOVE_8(DX &= (OPER_A7_PD_8() | 0xffffff00));

	FLAG_N = NFLAG_8(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_8_er_di(void)
{
	enum { CYC = 12 };
	FLAG_Z = MASK_OUT_ABOVE_8(DX &= (OPER_AY_DI_8() | 0xffffff00));

	FLAG_N = NFLAG_8(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_8_er_ix(void)
{
	enum { CYC = 14 };
	FLAG_Z = MASK_OUT_ABOVE_8(DX &= (OPER_AY_IX_8() | 0xffffff00));

	FLAG_N = NFLAG_8(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_8_er_aw(void)
{
	enum { CYC = 12 };
	FLAG_Z = MASK_OUT_ABOVE_8(DX &= (OPER_AW_8() | 0xffffff00));

	FLAG_N = NFLAG_8(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_8_er_al(void)
{
	enum { CYC = 16 };
	FLAG_Z = MASK_OUT_ABOVE_8(DX &= (OPER_AL_8() | 0xffffff00));

	FLAG_N = NFLAG_8(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_8_er_pcdi(void)
{
	enum { CYC = 12 };
	FLAG_Z = MASK_OUT_ABOVE_8(DX &= (OPER_PCDI_8() | 0xffffff00));

	FLAG_N = NFLAG_8(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_8_er_pcix(void)
{
	enum { CYC = 14 };
	FLAG_Z = MASK_OUT_ABOVE_8(DX &= (OPER_PCIX_8() | 0xffffff00));

	FLAG_N = NFLAG_8(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_8_er_i(void)
{
	enum { CYC = 8 };
	FLAG_Z = MASK_OUT_ABOVE_8(DX &= (OPER_I_8() | 0xffffff00));

	FLAG_N = NFLAG_8(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_16_er_d(void)
{
	enum { CYC = 4 };
	FLAG_Z = MASK_OUT_ABOVE_16(DX &= (DY | 0xffff0000));

	FLAG_N = NFLAG_16(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_16_er_ai(void)
{
	enum { CYC = 8 };
	FLAG_Z = MASK_OUT_ABOVE_16(DX &= (OPER_AY_AI_16() | 0xffff0000));

	FLAG_N = NFLAG_16(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_16_er_pi(void)
{
	enum { CYC = 8 };
	FLAG_Z = MASK_OUT_ABOVE_16(DX &= (OPER_AY_PI_16() | 0xffff0000));

	FLAG_N = NFLAG_16(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_16_er_pd(void)
{
	enum { CYC = 10 };
	FLAG_Z = MASK_OUT_ABOVE_16(DX &= (OPER_AY_PD_16() | 0xffff0000));

	FLAG_N = NFLAG_16(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_16_er_di(void)
{
	enum { CYC = 12 };
	FLAG_Z = MASK_OUT_ABOVE_16(DX &= (OPER_AY_DI_16() | 0xffff0000));

	FLAG_N = NFLAG_16(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_16_er_ix(void)
{
	enum { CYC = 14 };
	FLAG_Z = MASK_OUT_ABOVE_16(DX &= (OPER_AY_IX_16() | 0xffff0000));

	FLAG_N = NFLAG_16(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_16_er_aw(void)
{
	enum { CYC = 12 };
	FLAG_Z = MASK_OUT_ABOVE_16(DX &= (OPER_AW_16() | 0xffff0000));

	FLAG_N = NFLAG_16(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_16_er_al(void)
{
	enum { CYC = 16 };
	FLAG_Z = MASK_OUT_ABOVE_16(DX &= (OPER_AL_16() | 0xffff0000));

	FLAG_N = NFLAG_16(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_16_er_pcdi(void)
{
	enum { CYC = 12 };
	FLAG_Z = MASK_OUT_ABOVE_16(DX &= (OPER_PCDI_16() | 0xffff0000));

	FLAG_N = NFLAG_16(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_16_er_pcix(void)
{
	enum { CYC = 14 };
	FLAG_Z = MASK_OUT_ABOVE_16(DX &= (OPER_PCIX_16() | 0xffff0000));

	FLAG_N = NFLAG_16(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_16_er_i(void)
{
	enum { CYC = 8 };
	FLAG_Z = MASK_OUT_ABOVE_16(DX &= (OPER_I_16() | 0xffff0000));

	FLAG_N = NFLAG_16(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_32_er_d(void)
{
	enum { CYC = 8 };
	FLAG_Z = DX &= DY;

	FLAG_N = NFLAG_32(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_32_er_ai(void)
{
	enum { CYC = 14 };
	FLAG_Z = DX &= OPER_AY_AI_32();

	FLAG_N = NFLAG_32(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_32_er_pi(void)
{
	enum { CYC = 14 };
	FLAG_Z = DX &= OPER_AY_PI_32();

	FLAG_N = NFLAG_32(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_32_er_pd(void)
{
	enum { CYC = 16 };
	FLAG_Z = DX &= OPER_AY_PD_32();

	FLAG_N = NFLAG_32(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_32_er_di(void)
{
	enum { CYC = 18 };
	FLAG_Z = DX &= OPER_AY_DI_32();

	FLAG_N = NFLAG_32(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_32_er_ix(void)
{
	enum { CYC = 20 };
	FLAG_Z = DX &= OPER_AY_IX_32();

	FLAG_N = NFLAG_32(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_32_er_aw(void)
{
	enum { CYC = 18 };
	FLAG_Z = DX &= OPER_AW_32();

	FLAG_N = NFLAG_32(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_32_er_al(void)
{
	enum { CYC = 22 };
	FLAG_Z = DX &= OPER_AL_32();

	FLAG_N = NFLAG_32(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_32_er_pcdi(void)
{
	enum { CYC = 18 };
	FLAG_Z = DX &= OPER_PCDI_32();

	FLAG_N = NFLAG_32(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_32_er_pcix(void)
{
	enum { CYC = 20 };
	FLAG_Z = DX &= OPER_PCIX_32();

	FLAG_N = NFLAG_32(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_32_er_i(void)
{
	enum { CYC = 16 };
	FLAG_Z = DX &= OPER_I_32();

	FLAG_N = NFLAG_32(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_and_8_re_ai(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_AI_8();
	uint res = DX & m68ki_read_8(ea);

	FLAG_N = NFLAG_8(res);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_and_8_re_pi(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_PI_8();
	uint res = DX & m68ki_read_8(ea);

	FLAG_N = NFLAG_8(res);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_and_8_re_pi7(void)
{
	enum { CYC = 12 };
	uint ea = EA_A7_PI_8();
	uint res = DX & m68ki_read_8(ea);

	FLAG_N = NFLAG_8(res);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_and_8_re_pd(void)
{
	enum { CYC = 14 };
	uint ea = EA_AY_PD_8();
	uint res = DX & m68ki_read_8(ea);

	FLAG_N = NFLAG_8(res);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_and_8_re_pd7(void)
{
	enum { CYC = 14 };
	uint ea = EA_A7_PD_8();
	uint res = DX & m68ki_read_8(ea);

	FLAG_N = NFLAG_8(res);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_and_8_re_di(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_DI_8();
	uint res = DX & m68ki_read_8(ea);

	FLAG_N = NFLAG_8(res);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_and_8_re_ix(void)
{
	enum { CYC = 18 };
	uint ea = EA_AY_IX_8();
	uint res = DX & m68ki_read_8(ea);

	FLAG_N = NFLAG_8(res);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_and_8_re_aw(void)
{
	enum { CYC = 16 };
	uint ea = EA_AW_8();
	uint res = DX & m68ki_read_8(ea);

	FLAG_N = NFLAG_8(res);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_and_8_re_al(void)
{
	enum { CYC = 20 };
	uint ea = EA_AL_8();
	uint res = DX & m68ki_read_8(ea);

	FLAG_N = NFLAG_8(res);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_and_16_re_ai(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_AI_16();
	uint res = DX & m68ki_read_16(ea);

	FLAG_N = NFLAG_16(res);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_and_16_re_pi(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_PI_16();
	uint res = DX & m68ki_read_16(ea);

	FLAG_N = NFLAG_16(res);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_and_16_re_pd(void)
{
	enum { CYC = 14 };
	uint ea = EA_AY_PD_16();
	uint res = DX & m68ki_read_16(ea);

	FLAG_N = NFLAG_16(res);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_and_16_re_di(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_DI_16();
	uint res = DX & m68ki_read_16(ea);

	FLAG_N = NFLAG_16(res);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_and_16_re_ix(void)
{
	enum { CYC = 18 };
	uint ea = EA_AY_IX_16();
	uint res = DX & m68ki_read_16(ea);

	FLAG_N = NFLAG_16(res);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_and_16_re_aw(void)
{
	enum { CYC = 16 };
	uint ea = EA_AW_16();
	uint res = DX & m68ki_read_16(ea);

	FLAG_N = NFLAG_16(res);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_and_16_re_al(void)
{
	enum { CYC = 20 };
	uint ea = EA_AL_16();
	uint res = DX & m68ki_read_16(ea);

	FLAG_N = NFLAG_16(res);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_and_32_re_ai(void)
{
	enum { CYC = 20 };
	uint ea = EA_AY_AI_32();
	uint res = DX & m68ki_read_32(ea);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_32(ea, res);
	return CYC;
}

static int op_and_32_re_pi(void)
{
	enum { CYC = 20 };
	uint ea = EA_AY_PI_32();
	uint res = DX & m68ki_read_32(ea);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_32(ea, res);
	return CYC;
}

static int op_and_32_re_pd(void)
{
	enum { CYC = 22 };
	uint ea = EA_AY_PD_32();
	uint res = DX & m68ki_read_32(ea);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_32(ea, res);
	return CYC;
}

static int op_and_32_re_di(void)
{
	enum { CYC = 24 };
	uint ea = EA_AY_DI_32();
	uint res = DX & m68ki_read_32(ea);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_32(ea, res);
	return CYC;
}

static int op_and_32_re_ix(void)
{
	enum { CYC = 26 };
	uint ea = EA_AY_IX_32();
	uint res = DX & m68ki_read_32(ea);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_32(ea, res);
	return CYC;
}

static int op_and_32_re_aw(void)
{
	enum { CYC = 24 };
	uint ea = EA_AW_32();
	uint res = DX & m68ki_read_32(ea);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_32(ea, res);
	return CYC;
}

static int op_and_32_re_al(void)
{
	enum { CYC = 28 };
	uint ea = EA_AL_32();
	uint res = DX & m68ki_read_32(ea);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_32(ea, res);
	return CYC;
}

static int op_andi_16_toc(void)
{
	enum { CYC = 20 };
	m68ki_set_ccr(m68ki_get_ccr() & OPER_I_8());
	return CYC;
}

static int op_andi_16_tos(void)
{
	enum { CYC = 20 };
	if(FLAG_S)
	{
		uint src = OPER_I_16();
		m68ki_trace_t0();
		m68ki_set_sr(m68ki_get_sr() & src);
		return CYC;
	}
	m68ki_exception_privilege_violation();
	return CYC;
}

static int op_andi_8_d(void)
{
	enum { CYC = 8 };
	FLAG_Z = MASK_OUT_ABOVE_8(DY &= (OPER_I_8() | 0xffffff00));

	FLAG_N = NFLAG_8(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_andi_8_ai(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_8();
	uint ea = EA_AY_AI_8();
	uint res = src & m68ki_read_8(ea);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_8(ea, res);
	return CYC;
}

static int op_andi_8_pi(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_8();
	uint ea = EA_AY_PI_8();
	uint res = src & m68ki_read_8(ea);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_8(ea, res);
	return CYC;
}

static int op_andi_8_pi7(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_8();
	uint ea = EA_A7_PI_8();
	uint res = src & m68ki_read_8(ea);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_8(ea, res);
	return CYC;
}

static int op_andi_8_pd(void)
{
	enum { CYC = 18 };
	uint src = OPER_I_8();
	uint ea = EA_AY_PD_8();
	uint res = src & m68ki_read_8(ea);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_8(ea, res);
	return CYC;
}

static int op_andi_8_pd7(void)
{
	enum { CYC = 18 };
	uint src = OPER_I_8();
	uint ea = EA_A7_PD_8();
	uint res = src & m68ki_read_8(ea);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_8(ea, res);
	return CYC;
}

static int op_andi_8_di(void)
{
	enum { CYC = 20 };
	uint src = OPER_I_8();
	uint ea = EA_AY_DI_8();
	uint res = src & m68ki_read_8(ea);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_8(ea, res);
	return CYC;
}

static int op_andi_8_ix(void)
{
	enum { CYC = 22 };
	uint src = OPER_I_8();
	uint ea = EA_AY_IX_8();
	uint res = src & m68ki_read_8(ea);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_8(ea, res);
	return CYC;
}

static int op_andi_8_aw(void)
{
	enum { CYC = 20 };
	uint src = OPER_I_8();
	uint ea = EA_AW_8();
	uint res = src & m68ki_read_8(ea);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_8(ea, res);
	return CYC;
}

static int op_andi_8_al(void)
{
	enum { CYC = 24 };
	uint src = OPER_I_8();
	uint ea = EA_AL_8();
	uint res = src & m68ki_read_8(ea);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_8(ea, res);
	return CYC;
}

static int op_andi_16_d(void)
{
	enum { CYC = 8 };
	FLAG_Z = MASK_OUT_ABOVE_16(DY &= (OPER_I_16() | 0xffff0000));

	FLAG_N = NFLAG_16(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_andi_16_ai(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_16();
	uint ea = EA_AY_AI_16();
	uint res = src & m68ki_read_16(ea);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_16(ea, res);
	return CYC;
}

static int op_andi_16_pi(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_16();
	uint ea = EA_AY_PI_16();
	uint res = src & m68ki_read_16(ea);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_16(ea, res);
	return CYC;
}

static int op_andi_16_pd(void)
{
	enum { CYC = 18 };
	uint src = OPER_I_16();
	uint ea = EA_AY_PD_16();
	uint res = src & m68ki_read_16(ea);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_16(ea, res);
	return CYC;
}

static int op_andi_16_di(void)
{
	enum { CYC = 20 };
	uint src = OPER_I_16();
	uint ea = EA_AY_DI_16();
	uint res = src & m68ki_read_16(ea);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_16(ea, res);
	return CYC;
}

static int op_andi_16_ix(void)
{
	enum { CYC = 22 };
	uint src = OPER_I_16();
	uint ea = EA_AY_IX_16();
	uint res = src & m68ki_read_16(ea);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_16(ea, res);
	return CYC;
}

static int op_andi_16_aw(void)
{
	enum { CYC = 20 };
	uint src = OPER_I_16();
	uint ea = EA_AW_16();
	uint res = src & m68ki_read_16(ea);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_16(ea, res);
	return CYC;
}

static int op_andi_16_al(void)
{
	enum { CYC = 24 };
	uint src = OPER_I_16();
	uint ea = EA_AL_16();
	uint res = src & m68ki_read_16(ea);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_16(ea, res);
	return CYC;
}

static int op_andi_32_d(void)
{
	enum { CYC = 16 };
	FLAG_Z = DY &= (OPER_I_32());

	FLAG_N = NFLAG_32(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_andi_32_ai(void)
{
	enum { CYC = 28 };
	uint src = OPER_I_32();
	uint ea = EA_AY_AI_32();
	uint res = src & m68ki_read_32(ea);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_32(ea, res);
	return CYC;
}

static int op_andi_32_pi(void)
{
	enum { CYC = 28 };
	uint src = OPER_I_32();
	uint ea = EA_AY_PI_32();
	uint res = src & m68ki_read_32(ea);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_32(ea, res);
	return CYC;
}

static int op_andi_32_pd(void)
{
	enum { CYC = 30 };
	uint src = OPER_I_32();
	uint ea = EA_AY_PD_32();
	uint res = src & m68ki_read_32(ea);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_32(ea, res);
	return CYC;
}

static int op_andi_32_di(void)
{
	enum { CYC = 32 };
	uint src = OPER_I_32();
	uint ea = EA_AY_DI_32();
	uint res = src & m68ki_read_32(ea);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_32(ea, res);
	return CYC;
}

static int op_andi_32_ix(void)
{
	enum { CYC = 34 };
	uint src = OPER_I_32();
	uint ea = EA_AY_IX_32();
	uint res = src & m68ki_read_32(ea);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_32(ea, res);
	return CYC;
}

static int op_andi_32_aw(void)
{
	enum { CYC = 32 };
	uint src = OPER_I_32();
	uint ea = EA_AW_32();
	uint res = src & m68ki_read_32(ea);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_32(ea, res);
	return CYC;
}

static int op_andi_32_al(void)
{
	enum { CYC = 36 };
	uint src = OPER_I_32();
	uint ea = EA_AL_32();
	uint res = src & m68ki_read_32(ea);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_32(ea, res);
	return CYC;
}

static int op_asr_8_s(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src >> shift;

	if(shift != 0 && CPU_TYPE_IS_010_LESS(CPU_TYPE))
		USE_CYCLES(shift<<CYC_SHIFT);

	if(GET_MSB_8(src))
		res |= m68ki_shift_8_table[shift];

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_X = FLAG_C = src << (9-shift);
	return CYC;
}

static int op_asr_16_s(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src >> shift;

	if(shift != 0 && CPU_TYPE_IS_010_LESS(CPU_TYPE))
		USE_CYCLES(shift<<CYC_SHIFT);

	if(GET_MSB_16(src))
		res |= m68ki_shift_16_table[shift];

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_X = FLAG_C = src << (9-shift);
	return CYC;
}

static int op_asr_32_s(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = *r_dst;
	uint res = src >> shift;

	if(shift != 0 && CPU_TYPE_IS_010_LESS(CPU_TYPE))
		USE_CYCLES(shift<<CYC_SHIFT);

	if(GET_MSB_32(src))
		res |= m68ki_shift_32_table[shift];

	*r_dst = res;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_X = FLAG_C = src << (9-shift);
	return CYC;
}

static int op_asr_8_r(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint shift = DX & 0x3f;
	uint src = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src >> shift;

	if(shift != 0 )
	{
		if (CPU_TYPE_IS_010_LESS(CPU_TYPE))
			USE_CYCLES(shift<<CYC_SHIFT);

		if(shift < 8)
		{
			if(GET_MSB_8(src))
				res |= m68ki_shift_8_table[shift];

			*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

			FLAG_X = FLAG_C = src << (9-shift);
			FLAG_N = NFLAG_8(res);
			FLAG_Z = res;
			FLAG_V = VFLAG_CLEAR;
			return CYC;
		}

		if(GET_MSB_8(src))
		{
			*r_dst |= 0xff;
			FLAG_C = CFLAG_SET;
			FLAG_X = XFLAG_SET;
			FLAG_N = NFLAG_SET;
			FLAG_Z = ZFLAG_CLEAR;
			FLAG_V = VFLAG_CLEAR;
			return CYC;
		}

		*r_dst &= 0xffffff00;
		FLAG_C = CFLAG_CLEAR;
		FLAG_X = XFLAG_CLEAR;
		FLAG_N = NFLAG_CLEAR;
		FLAG_Z = ZFLAG_SET;
		FLAG_V = VFLAG_CLEAR;
		return CYC;
	}

	FLAG_C = CFLAG_CLEAR;
	FLAG_N = NFLAG_8(src);
	FLAG_Z = src;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_asr_16_r(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint shift = DX & 0x3f;
	uint src = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src >> shift;

	if(shift != 0)
	{
		if (CPU_TYPE_IS_010_LESS(CPU_TYPE))
			USE_CYCLES(shift<<CYC_SHIFT);

		if(shift < 16)
		{
			if(GET_MSB_16(src))
				res |= m68ki_shift_16_table[shift];

			*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

			FLAG_C = FLAG_X = (src >> (shift - 1))<<8;
			FLAG_N = NFLAG_16(res);
			FLAG_Z = res;
			FLAG_V = VFLAG_CLEAR;
			return CYC;
		}

		if(GET_MSB_16(src))
		{
			*r_dst |= 0xffff;
			FLAG_C = CFLAG_SET;
			FLAG_X = XFLAG_SET;
			FLAG_N = NFLAG_SET;
			FLAG_Z = ZFLAG_CLEAR;
			FLAG_V = VFLAG_CLEAR;
			return CYC;
		}

		*r_dst &= 0xffff0000;
		FLAG_C = CFLAG_CLEAR;
		FLAG_X = XFLAG_CLEAR;
		FLAG_N = NFLAG_CLEAR;
		FLAG_Z = ZFLAG_SET;
		FLAG_V = VFLAG_CLEAR;
		return CYC;
	}

	FLAG_C = CFLAG_CLEAR;
	FLAG_N = NFLAG_16(src);
	FLAG_Z = src;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_asr_32_r(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DY;
	uint shift = DX & 0x3f;
	uint src = *r_dst;
	uint res = src >> shift;

	if(shift != 0)
	{
		if (CPU_TYPE_IS_010_LESS(CPU_TYPE))
			USE_CYCLES(shift<<CYC_SHIFT);

		if(shift < 32)
		{
			if(GET_MSB_32(src))
				res |= m68ki_shift_32_table[shift];

			*r_dst = res;

			FLAG_C = FLAG_X = (src >> (shift - 1))<<8;
			FLAG_N = NFLAG_32(res);
			FLAG_Z = res;
			FLAG_V = VFLAG_CLEAR;
			return CYC;
		}

		if(GET_MSB_32(src))
		{
			*r_dst = 0xffffffff;
			FLAG_C = CFLAG_SET;
			FLAG_X = XFLAG_SET;
			FLAG_N = NFLAG_SET;
			FLAG_Z = ZFLAG_CLEAR;
			FLAG_V = VFLAG_CLEAR;
			return CYC;
		}

		*r_dst = 0;
		FLAG_C = CFLAG_CLEAR;
		FLAG_X = XFLAG_CLEAR;
		FLAG_N = NFLAG_CLEAR;
		FLAG_Z = ZFLAG_SET;
		FLAG_V = VFLAG_CLEAR;
		return CYC;
	}

	FLAG_C = CFLAG_CLEAR;
	FLAG_N = NFLAG_32(src);
	FLAG_Z = src;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_asr_16_ai(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_AI_16();
	uint src = m68ki_read_16(ea);
	uint res = src >> 1;

	if(GET_MSB_16(src))
		res |= 0x8000;

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = FLAG_X = src << 8;
	return CYC;
}

static int op_asr_16_pi(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_PI_16();
	uint src = m68ki_read_16(ea);
	uint res = src >> 1;

	if(GET_MSB_16(src))
		res |= 0x8000;

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = FLAG_X = src << 8;
	return CYC;
}

static int op_asr_16_pd(void)
{
	enum { CYC = 14 };
	uint ea = EA_AY_PD_16();
	uint src = m68ki_read_16(ea);
	uint res = src >> 1;

	if(GET_MSB_16(src))
		res |= 0x8000;

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = FLAG_X = src << 8;
	return CYC;
}

static int op_asr_16_di(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_DI_16();
	uint src = m68ki_read_16(ea);
	uint res = src >> 1;

	if(GET_MSB_16(src))
		res |= 0x8000;

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = FLAG_X = src << 8;
	return CYC;
}

static int op_asr_16_ix(void)
{
	enum { CYC = 18 };
	uint ea = EA_AY_IX_16();
	uint src = m68ki_read_16(ea);
	uint res = src >> 1;

	if(GET_MSB_16(src))
		res |= 0x8000;

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = FLAG_X = src << 8;
	return CYC;
}

static int op_asr_16_aw(void)
{
	enum { CYC = 16 };
	uint ea = EA_AW_16();
	uint src = m68ki_read_16(ea);
	uint res = src >> 1;

	if(GET_MSB_16(src))
		res |= 0x8000;

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = FLAG_X = src << 8;
	return CYC;
}

static int op_asr_16_al(void)
{
	enum { CYC = 20 };
	uint ea = EA_AL_16();
	uint src = m68ki_read_16(ea);
	uint res = src >> 1;

	if(GET_MSB_16(src))
		res |= 0x8000;

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = FLAG_X = src << 8;
	return CYC;
}

static int op_asl_8_s(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = MASK_OUT_ABOVE_8(*r_dst);
	uint res = MASK_OUT_ABOVE_8(src << shift);

	if(shift != 0 && CPU_TYPE_IS_010_LESS(CPU_TYPE))
		USE_CYCLES(shift<<CYC_SHIFT);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_X = FLAG_C = src << shift;
	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	src &= m68ki_shift_8_table[shift + 1];
	FLAG_V = (!(src == 0 || (src == m68ki_shift_8_table[shift + 1] && shift < 8)))<<7;
	return CYC;
}

static int op_asl_16_s(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = MASK_OUT_ABOVE_16(*r_dst);
	uint res = MASK_OUT_ABOVE_16(src << shift);

	if(shift != 0 && CPU_TYPE_IS_010_LESS(CPU_TYPE))
		USE_CYCLES(shift<<CYC_SHIFT);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_X = FLAG_C = src >> (8-shift);
	src &= m68ki_shift_16_table[shift + 1];
	FLAG_V = (!(src == 0 || src == m68ki_shift_16_table[shift + 1]))<<7;
	return CYC;
}

static int op_asl_32_s(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = *r_dst;
	uint res = MASK_OUT_ABOVE_32(src << shift);

	if(shift != 0 && CPU_TYPE_IS_010_LESS(CPU_TYPE))
		USE_CYCLES(shift<<CYC_SHIFT);

	*r_dst = res;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_X = FLAG_C = src >> (24-shift);
	src &= m68ki_shift_32_table[shift + 1];
	FLAG_V = (!(src == 0 || src == m68ki_shift_32_table[shift + 1]))<<7;
	return CYC;
}

static int op_asl_8_r(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint shift = DX & 0x3f;
	uint src = MASK_OUT_ABOVE_8(*r_dst);
	uint res = MASK_OUT_ABOVE_8(src << shift);

	if(shift != 0)
	{
		if (CPU_TYPE_IS_010_LESS(CPU_TYPE))
			USE_CYCLES(shift<<CYC_SHIFT);

		if(shift < 8)
		{
			*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;
			FLAG_X = FLAG_C = src << shift;
			FLAG_N = NFLAG_8(res);
			FLAG_Z = res;
			src &= m68ki_shift_8_table[shift + 1];
			FLAG_V = (!(src == 0 || src == m68ki_shift_8_table[shift + 1]))<<7;
			return CYC;
		}

		*r_dst &= 0xffffff00;
		FLAG_X = FLAG_C = ((shift == 8 ? src & 1 : 0))<<8;
		FLAG_N = NFLAG_CLEAR;
		FLAG_Z = ZFLAG_SET;
		FLAG_V = (!(src == 0))<<7;
		return CYC;
	}

	FLAG_C = CFLAG_CLEAR;
	FLAG_N = NFLAG_8(src);
	FLAG_Z = src;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_asl_16_r(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint shift = DX & 0x3f;
	uint src = MASK_OUT_ABOVE_16(*r_dst);
	uint res = MASK_OUT_ABOVE_16(src << shift);

	if(shift != 0)
	{
		if (CPU_TYPE_IS_010_LESS(CPU_TYPE))
			USE_CYCLES(shift<<CYC_SHIFT);

		if(shift < 16)
		{
			*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
			FLAG_X = FLAG_C = (src << shift) >> 8;
			FLAG_N = NFLAG_16(res);
			FLAG_Z = res;
			src &= m68ki_shift_16_table[shift + 1];
			FLAG_V = (!(src == 0 || src == m68ki_shift_16_table[shift + 1]))<<7;
			return CYC;
		}

		*r_dst &= 0xffff0000;
		FLAG_X = FLAG_C = ((shift == 16 ? src & 1 : 0))<<8;
		FLAG_N = NFLAG_CLEAR;
		FLAG_Z = ZFLAG_SET;
		FLAG_V = (!(src == 0))<<7;
		return CYC;
	}

	FLAG_C = CFLAG_CLEAR;
	FLAG_N = NFLAG_16(src);
	FLAG_Z = src;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_asl_32_r(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DY;
	uint shift = DX & 0x3f;
	uint src = *r_dst;
	uint res = MASK_OUT_ABOVE_32(src << shift);

	if(shift != 0)
	{
		if (CPU_TYPE_IS_010_LESS(CPU_TYPE))
			USE_CYCLES(shift<<CYC_SHIFT);

		if(shift < 32)
		{
			*r_dst = res;
			FLAG_X = FLAG_C = (src >> (32 - shift)) << 8;
			FLAG_N = NFLAG_32(res);
			FLAG_Z = res;
			src &= m68ki_shift_32_table[shift + 1];
			FLAG_V = (!(src == 0 || src == m68ki_shift_32_table[shift + 1]))<<7;
			return CYC;
		}

		*r_dst = 0;
		FLAG_X = FLAG_C = ((shift == 32 ? src & 1 : 0))<<8;
		FLAG_N = NFLAG_CLEAR;
		FLAG_Z = ZFLAG_SET;
		FLAG_V = (!(src == 0))<<7;
		return CYC;
	}

	FLAG_C = CFLAG_CLEAR;
	FLAG_N = NFLAG_32(src);
	FLAG_Z = src;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_asl_16_ai(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_AI_16();
	uint src = m68ki_read_16(ea);
	uint res = MASK_OUT_ABOVE_16(src << 1);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_X = FLAG_C = src >> 7;
	src &= 0xc000;
	FLAG_V = (!(src == 0 || src == 0xc000))<<7;
	return CYC;
}

static int op_asl_16_pi(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_PI_16();
	uint src = m68ki_read_16(ea);
	uint res = MASK_OUT_ABOVE_16(src << 1);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_X = FLAG_C = src >> 7;
	src &= 0xc000;
	FLAG_V = (!(src == 0 || src == 0xc000))<<7;
	return CYC;
}

static int op_asl_16_pd(void)
{
	enum { CYC = 14 };
	uint ea = EA_AY_PD_16();
	uint src = m68ki_read_16(ea);
	uint res = MASK_OUT_ABOVE_16(src << 1);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_X = FLAG_C = src >> 7;
	src &= 0xc000;
	FLAG_V = (!(src == 0 || src == 0xc000))<<7;
	return CYC;
}

static int op_asl_16_di(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_DI_16();
	uint src = m68ki_read_16(ea);
	uint res = MASK_OUT_ABOVE_16(src << 1);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_X = FLAG_C = src >> 7;
	src &= 0xc000;
	FLAG_V = (!(src == 0 || src == 0xc000))<<7;
	return CYC;
}

static int op_asl_16_ix(void)
{
	enum { CYC = 18 };
	uint ea = EA_AY_IX_16();
	uint src = m68ki_read_16(ea);
	uint res = MASK_OUT_ABOVE_16(src << 1);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_X = FLAG_C = src >> 7;
	src &= 0xc000;
	FLAG_V = (!(src == 0 || src == 0xc000))<<7;
	return CYC;
}

static int op_asl_16_aw(void)
{
	enum { CYC = 16 };
	uint ea = EA_AW_16();
	uint src = m68ki_read_16(ea);
	uint res = MASK_OUT_ABOVE_16(src << 1);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_X = FLAG_C = src >> 7;
	src &= 0xc000;
	FLAG_V = (!(src == 0 || src == 0xc000))<<7;
	return CYC;
}

static int op_asl_16_al(void)
{
	enum { CYC = 20 };
	uint ea = EA_AL_16();
	uint src = m68ki_read_16(ea);
	uint res = MASK_OUT_ABOVE_16(src << 1);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_X = FLAG_C = src >> 7;
	src &= 0xc000;
	FLAG_V = (!(src == 0 || src == 0xc000))<<7;
	return CYC;
}

static int op_bhi_8(void)
{
	enum { CYC = 10 };
	if(COND_HI())
	{
		m68ki_trace_t0();
		m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
		return CYC;
	}
	USE_CYCLES(CYC_BCC_NOTAKE_B);
	return CYC;
}

static int op_bls_8(void)
{
	enum { CYC = 10 };
	if(COND_LS())
	{
		m68ki_trace_t0();
		m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
		return CYC;
	}
	USE_CYCLES(CYC_BCC_NOTAKE_B);
	return CYC;
}

static int op_bcc_8(void)
{
	enum { CYC = 10 };
	if(COND_CC())
	{
		m68ki_trace_t0();
		m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
		return CYC;
	}
	USE_CYCLES(CYC_BCC_NOTAKE_B);
	return CYC;
}

static int op_bcs_8(void)
{
	enum { CYC = 10 };
	if(COND_CS())
	{
		m68ki_trace_t0();
		m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
		return CYC;
	}
	USE_CYCLES(CYC_BCC_NOTAKE_B);
	return CYC;
}

static int op_bne_8(void)
{
	enum { CYC = 10 };
	if(COND_NE())
	{
		m68ki_trace_t0();
		m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
		return CYC;
	}
	USE_CYCLES(CYC_BCC_NOTAKE_B);
	return CYC;
}

static int op_beq_8(void)
{
	enum { CYC = 10 };
	if(COND_EQ())
	{
		m68ki_trace_t0();
		m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
		return CYC;
	}
	USE_CYCLES(CYC_BCC_NOTAKE_B);
	return CYC;
}

static int op_bvc_8(void)
{
	enum { CYC = 10 };
	if(COND_VC())
	{
		m68ki_trace_t0();
		m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
		return CYC;
	}
	USE_CYCLES(CYC_BCC_NOTAKE_B);
	return CYC;
}

static int op_bvs_8(void)
{
	enum { CYC = 10 };
	if(COND_VS())
	{
		m68ki_trace_t0();
		m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
		return CYC;
	}
	USE_CYCLES(CYC_BCC_NOTAKE_B);
	return CYC;
}

static int op_bpl_8(void)
{
	enum { CYC = 10 };
	if(COND_PL())
	{
		m68ki_trace_t0();
		m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
		return CYC;
	}
	USE_CYCLES(CYC_BCC_NOTAKE_B);
	return CYC;
}

static int op_bmi_8(void)
{
	enum { CYC = 10 };
	if(COND_MI())
	{
		m68ki_trace_t0();
		m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
		return CYC;
	}
	USE_CYCLES(CYC_BCC_NOTAKE_B);
	return CYC;
}

static int op_bge_8(void)
{
	enum { CYC = 10 };
	if(COND_GE())
	{
		m68ki_trace_t0();
		m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
		return CYC;
	}
	USE_CYCLES(CYC_BCC_NOTAKE_B);
	return CYC;
}

static int op_blt_8(void)
{
	enum { CYC = 10 };
	if(COND_LT())
	{
		m68ki_trace_t0();
		m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
		return CYC;
	}
	USE_CYCLES(CYC_BCC_NOTAKE_B);
	return CYC;
}

static int op_bgt_8(void)
{
	enum { CYC = 10 };
	if(COND_GT())
	{
		m68ki_trace_t0();
		m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
		return CYC;
	}
	USE_CYCLES(CYC_BCC_NOTAKE_B);
	return CYC;
}

static int op_ble_8(void)
{
	enum { CYC = 10 };
	if(COND_LE())
	{
		m68ki_trace_t0();
		m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
		return CYC;
	}
	USE_CYCLES(CYC_BCC_NOTAKE_B);
	return CYC;
}

static int op_bhi_16(void)
{
	enum { CYC = 10 };
	if(COND_HI())
	{
		uint offset = OPER_I_16();
		REG_PC -= 2;
		m68ki_trace_t0();
		m68ki_branch_16(offset);
		return CYC;
	}
	REG_PC += 2;
	USE_CYCLES(CYC_BCC_NOTAKE_W);
	return CYC;
}

static int op_bls_16(void)
{
	enum { CYC = 10 };
	if(COND_LS())
	{
		uint offset = OPER_I_16();
		REG_PC -= 2;
		m68ki_trace_t0();
		m68ki_branch_16(offset);
		return CYC;
	}
	REG_PC += 2;
	USE_CYCLES(CYC_BCC_NOTAKE_W);
	return CYC;
}

static int op_bcc_16(void)
{
	enum { CYC = 10 };
	if(COND_CC())
	{
		uint offset = OPER_I_16();
		REG_PC -= 2;
		m68ki_trace_t0();
		m68ki_branch_16(offset);
		return CYC;
	}
	REG_PC += 2;
	USE_CYCLES(CYC_BCC_NOTAKE_W);
	return CYC;
}

static int op_bcs_16(void)
{
	enum { CYC = 10 };
	if(COND_CS())
	{
		uint offset = OPER_I_16();
		REG_PC -= 2;
		m68ki_trace_t0();
		m68ki_branch_16(offset);
		return CYC;
	}
	REG_PC += 2;
	USE_CYCLES(CYC_BCC_NOTAKE_W);
	return CYC;
}

static int op_bne_16(void)
{
	enum { CYC = 10 };
	if(COND_NE())
	{
		uint offset = OPER_I_16();
		REG_PC -= 2;
		m68ki_trace_t0();
		m68ki_branch_16(offset);
		return CYC;
	}
	REG_PC += 2;
	USE_CYCLES(CYC_BCC_NOTAKE_W);
	return CYC;
}

static int op_beq_16(void)
{
	enum { CYC = 10 };
	if(COND_EQ())
	{
		uint offset = OPER_I_16();
		REG_PC -= 2;
		m68ki_trace_t0();
		m68ki_branch_16(offset);
		return CYC;
	}
	REG_PC += 2;
	USE_CYCLES(CYC_BCC_NOTAKE_W);
	return CYC;
}

static int op_bvc_16(void)
{
	enum { CYC = 10 };
	if(COND_VC())
	{
		uint offset = OPER_I_16();
		REG_PC -= 2;
		m68ki_trace_t0();
		m68ki_branch_16(offset);
		return CYC;
	}
	REG_PC += 2;
	USE_CYCLES(CYC_BCC_NOTAKE_W);
	return CYC;
}

static int op_bvs_16(void)
{
	enum { CYC = 10 };
	if(COND_VS())
	{
		uint offset = OPER_I_16();
		REG_PC -= 2;
		m68ki_trace_t0();
		m68ki_branch_16(offset);
		return CYC;
	}
	REG_PC += 2;
	USE_CYCLES(CYC_BCC_NOTAKE_W);
	return CYC;
}

static int op_bpl_16(void)
{
	enum { CYC = 10 };
	if(COND_PL())
	{
		uint offset = OPER_I_16();
		REG_PC -= 2;
		m68ki_trace_t0();
		m68ki_branch_16(offset);
		return CYC;
	}
	REG_PC += 2;
	USE_CYCLES(CYC_BCC_NOTAKE_W);
	return CYC;
}

static int op_bmi_16(void)
{
	enum { CYC = 10 };
	if(COND_MI())
	{
		uint offset = OPER_I_16();
		REG_PC -= 2;
		m68ki_trace_t0();
		m68ki_branch_16(offset);
		return CYC;
	}
	REG_PC += 2;
	USE_CYCLES(CYC_BCC_NOTAKE_W);
	return CYC;
}

static int op_bge_16(void)
{
	enum { CYC = 10 };
	if(COND_GE())
	{
		uint offset = OPER_I_16();
		REG_PC -= 2;
		m68ki_trace_t0();
		m68ki_branch_16(offset);
		return CYC;
	}
	REG_PC += 2;
	USE_CYCLES(CYC_BCC_NOTAKE_W);
	return CYC;
}

static int op_blt_16(void)
{
	enum { CYC = 10 };
	if(COND_LT())
	{
		uint offset = OPER_I_16();
		REG_PC -= 2;
		m68ki_trace_t0();
		m68ki_branch_16(offset);
		return CYC;
	}
	REG_PC += 2;
	USE_CYCLES(CYC_BCC_NOTAKE_W);
	return CYC;
}

static int op_bgt_16(void)
{
	enum { CYC = 10 };
	if(COND_GT())
	{
		uint offset = OPER_I_16();
		REG_PC -= 2;
		m68ki_trace_t0();
		m68ki_branch_16(offset);
		return CYC;
	}
	REG_PC += 2;
	USE_CYCLES(CYC_BCC_NOTAKE_W);
	return CYC;
}

static int op_ble_16(void)
{
	enum { CYC = 10 };
	if(COND_LE())
	{
		uint offset = OPER_I_16();
		REG_PC -= 2;
		m68ki_trace_t0();
		m68ki_branch_16(offset);
		return CYC;
	}
	REG_PC += 2;
	USE_CYCLES(CYC_BCC_NOTAKE_W);
	return CYC;
}

static int op_bhi_32(void)
{
	enum { CYC = 10 };
	if(CPU_TYPE_IS_EC020_PLUS(CPU_TYPE))
	{
		if(COND_HI())
		{
			uint offset = OPER_I_32();
			REG_PC -= 4;
			m68ki_trace_t0();
			m68ki_branch_32(offset);
			return CYC;
		}
		REG_PC += 4;
		return CYC;
	}
	else
	{
		if(COND_HI())
		{
			m68ki_trace_t0();
			m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
			return CYC;
		}
		USE_CYCLES(CYC_BCC_NOTAKE_B);
	}
	return CYC;
}

static int op_bls_32(void)
{
	enum { CYC = 10 };
	if(CPU_TYPE_IS_EC020_PLUS(CPU_TYPE))
	{
		if(COND_LS())
		{
			uint offset = OPER_I_32();
			REG_PC -= 4;
			m68ki_trace_t0();
			m68ki_branch_32(offset);
			return CYC;
		}
		REG_PC += 4;
		return CYC;
	}
	else
	{
		if(COND_LS())
		{
			m68ki_trace_t0();
			m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
			return CYC;
		}
		USE_CYCLES(CYC_BCC_NOTAKE_B);
	}
	return CYC;
}

static int op_bcc_32(void)
{
	enum { CYC = 10 };
	if(CPU_TYPE_IS_EC020_PLUS(CPU_TYPE))
	{
		if(COND_CC())
		{
			uint offset = OPER_I_32();
			REG_PC -= 4;
			m68ki_trace_t0();
			m68ki_branch_32(offset);
			return CYC;
		}
		REG_PC += 4;
		return CYC;
	}
	else
	{
		if(COND_CC())
		{
			m68ki_trace_t0();
			m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
			return CYC;
		}
		USE_CYCLES(CYC_BCC_NOTAKE_B);
	}
	return CYC;
}

static int op_bcs_32(void)
{
	enum { CYC = 10 };
	if(CPU_TYPE_IS_EC020_PLUS(CPU_TYPE))
	{
		if(COND_CS())
		{
			uint offset = OPER_I_32();
			REG_PC -= 4;
			m68ki_trace_t0();
			m68ki_branch_32(offset);
			return CYC;
		}
		REG_PC += 4;
		return CYC;
	}
	else
	{
		if(COND_CS())
		{
			m68ki_trace_t0();
			m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
			return CYC;
		}
		USE_CYCLES(CYC_BCC_NOTAKE_B);
	}
	return CYC;
}

static int op_bne_32(void)
{
	enum { CYC = 10 };
	if(CPU_TYPE_IS_EC020_PLUS(CPU_TYPE))
	{
		if(COND_NE())
		{
			uint offset = OPER_I_32();
			REG_PC -= 4;
			m68ki_trace_t0();
			m68ki_branch_32(offset);
			return CYC;
		}
		REG_PC += 4;
		return CYC;
	}
	else
	{
		if(COND_NE())
		{
			m68ki_trace_t0();
			m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
			return CYC;
		}
		USE_CYCLES(CYC_BCC_NOTAKE_B);
	}
	return CYC;
}

static int op_beq_32(void)
{
	enum { CYC = 10 };
	if(CPU_TYPE_IS_EC020_PLUS(CPU_TYPE))
	{
		if(COND_EQ())
		{
			uint offset = OPER_I_32();
			REG_PC -= 4;
			m68ki_trace_t0();
			m68ki_branch_32(offset);
			return CYC;
		}
		REG_PC += 4;
		return CYC;
	}
	else
	{
		if(COND_EQ())
		{
			m68ki_trace_t0();
			m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
			return CYC;
		}
		USE_CYCLES(CYC_BCC_NOTAKE_B);
	}
	return CYC;
}

static int op_bvc_32(void)
{
	enum { CYC = 10 };
	if(CPU_TYPE_IS_EC020_PLUS(CPU_TYPE))
	{
		if(COND_VC())
		{
			uint offset = OPER_I_32();
			REG_PC -= 4;
			m68ki_trace_t0();
			m68ki_branch_32(offset);
			return CYC;
		}
		REG_PC += 4;
		return CYC;
	}
	else
	{
		if(COND_VC())
		{
			m68ki_trace_t0();
			m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
			return CYC;
		}
		USE_CYCLES(CYC_BCC_NOTAKE_B);
	}
	return CYC;
}

static int op_bvs_32(void)
{
	enum { CYC = 10 };
	if(CPU_TYPE_IS_EC020_PLUS(CPU_TYPE))
	{
		if(COND_VS())
		{
			uint offset = OPER_I_32();
			REG_PC -= 4;
			m68ki_trace_t0();
			m68ki_branch_32(offset);
			return CYC;
		}
		REG_PC += 4;
		return CYC;
	}
	else
	{
		if(COND_VS())
		{
			m68ki_trace_t0();
			m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
			return CYC;
		}
		USE_CYCLES(CYC_BCC_NOTAKE_B);
	}
	return CYC;
}

static int op_bpl_32(void)
{
	enum { CYC = 10 };
	if(CPU_TYPE_IS_EC020_PLUS(CPU_TYPE))
	{
		if(COND_PL())
		{
			uint offset = OPER_I_32();
			REG_PC -= 4;
			m68ki_trace_t0();
			m68ki_branch_32(offset);
			return CYC;
		}
		REG_PC += 4;
		return CYC;
	}
	else
	{
		if(COND_PL())
		{
			m68ki_trace_t0();
			m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
			return CYC;
		}
		USE_CYCLES(CYC_BCC_NOTAKE_B);
	}
	return CYC;
}

static int op_bmi_32(void)
{
	enum { CYC = 10 };
	if(CPU_TYPE_IS_EC020_PLUS(CPU_TYPE))
	{
		if(COND_MI())
		{
			uint offset = OPER_I_32();
			REG_PC -= 4;
			m68ki_trace_t0();
			m68ki_branch_32(offset);
			return CYC;
		}
		REG_PC += 4;
		return CYC;
	}
	else
	{
		if(COND_MI())
		{
			m68ki_trace_t0();
			m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
			return CYC;
		}
		USE_CYCLES(CYC_BCC_NOTAKE_B);
	}
	return CYC;
}

static int op_bge_32(void)
{
	enum { CYC = 10 };
	if(CPU_TYPE_IS_EC020_PLUS(CPU_TYPE))
	{
		if(COND_GE())
		{
			uint offset = OPER_I_32();
			REG_PC -= 4;
			m68ki_trace_t0();
			m68ki_branch_32(offset);
			return CYC;
		}
		REG_PC += 4;
		return CYC;
	}
	else
	{
		if(COND_GE())
		{
			m68ki_trace_t0();
			m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
			return CYC;
		}
		USE_CYCLES(CYC_BCC_NOTAKE_B);
	}
	return CYC;
}

static int op_blt_32(void)
{
	enum { CYC = 10 };
	if(CPU_TYPE_IS_EC020_PLUS(CPU_TYPE))
	{
		if(COND_LT())
		{
			uint offset = OPER_I_32();
			REG_PC -= 4;
			m68ki_trace_t0();
			m68ki_branch_32(offset);
			return CYC;
		}
		REG_PC += 4;
		return CYC;
	}
	else
	{
		if(COND_LT())
		{
			m68ki_trace_t0();
			m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
			return CYC;
		}
		USE_CYCLES(CYC_BCC_NOTAKE_B);
	}
	return CYC;
}

static int op_bgt_32(void)
{
	enum { CYC = 10 };
	if(CPU_TYPE_IS_EC020_PLUS(CPU_TYPE))
	{
		if(COND_GT())
		{
			uint offset = OPER_I_32();
			REG_PC -= 4;
			m68ki_trace_t0();
			m68ki_branch_32(offset);
			return CYC;
		}
		REG_PC += 4;
		return CYC;
	}
	else
	{
		if(COND_GT())
		{
			m68ki_trace_t0();
			m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
			return CYC;
		}
		USE_CYCLES(CYC_BCC_NOTAKE_B);
	}
	return CYC;
}

static int op_ble_32(void)
{
	enum { CYC = 10 };
	if(CPU_TYPE_IS_EC020_PLUS(CPU_TYPE))
	{
		if(COND_LE())
		{
			uint offset = OPER_I_32();
			REG_PC -= 4;
			m68ki_trace_t0();
			m68ki_branch_32(offset);
			return CYC;
		}
		REG_PC += 4;
		return CYC;
	}
	else
	{
		if(COND_LE())
		{
			m68ki_trace_t0();
			m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
			return CYC;
		}
		USE_CYCLES(CYC_BCC_NOTAKE_B);
	}
	return CYC;
}

static int op_bchg_8_r_ai(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_AI_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src ^ mask);
	return CYC;
}

static int op_bchg_8_r_pi(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_PI_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src ^ mask);
	return CYC;
}

static int op_bchg_8_r_pi7(void)
{
	enum { CYC = 12 };
	uint ea = EA_A7_PI_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src ^ mask);
	return CYC;
}

static int op_bchg_8_r_pd(void)
{
	enum { CYC = 14 };
	uint ea = EA_AY_PD_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src ^ mask);
	return CYC;
}

static int op_bchg_8_r_pd7(void)
{
	enum { CYC = 14 };
	uint ea = EA_A7_PD_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src ^ mask);
	return CYC;
}

static int op_bchg_8_r_di(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_DI_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src ^ mask);
	return CYC;
}

static int op_bchg_8_r_ix(void)
{
	enum { CYC = 18 };
	uint ea = EA_AY_IX_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src ^ mask);
	return CYC;
}

static int op_bchg_8_r_aw(void)
{
	enum { CYC = 16 };
	uint ea = EA_AW_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src ^ mask);
	return CYC;
}

static int op_bchg_8_r_al(void)
{
	enum { CYC = 20 };
	uint ea = EA_AL_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src ^ mask);
	return CYC;
}

static int op_bchg_32_r_d(void)
{
	enum { CYC = 6 };
	uint bit = DX & 0x1f;
	uint* r_dst = &DY;

	FLAG_Z = *r_dst & (1u << bit);
	*r_dst ^= (1u << bit);
	if(bit > 15)
		USE_CYCLES(2);
	return CYC;
}

static int op_bchg_8_s_ai(void)
{
	enum { CYC = 16 };
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AY_AI_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src ^ mask);
	return CYC;
}

static int op_bchg_8_s_pi(void)
{
	enum { CYC = 16 };
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AY_PI_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src ^ mask);
	return CYC;
}

static int op_bchg_8_s_pi7(void)
{
	enum { CYC = 16 };
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_A7_PI_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src ^ mask);
	return CYC;
}

static int op_bchg_8_s_pd(void)
{
	enum { CYC = 18 };
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AY_PD_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src ^ mask);
	return CYC;
}

static int op_bchg_8_s_pd7(void)
{
	enum { CYC = 18 };
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_A7_PD_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src ^ mask);
	return CYC;
}

static int op_bchg_8_s_di(void)
{
	enum { CYC = 20 };
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AY_DI_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src ^ mask);
	return CYC;
}

static int op_bchg_8_s_ix(void)
{
	enum { CYC = 22 };
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AY_IX_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src ^ mask);
	return CYC;
}

static int op_bchg_8_s_aw(void)
{
	enum { CYC = 20 };
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AW_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src ^ mask);
	return CYC;
}

static int op_bchg_8_s_al(void)
{
	enum { CYC = 24 };
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AL_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src ^ mask);
	return CYC;
}

static int op_bchg_32_s_d(void)
{
	enum { CYC = 10 };
	uint bit = OPER_I_8() & 0x1f;
	uint* r_dst = &DY;

	FLAG_Z = *r_dst & (1u << bit);
	*r_dst ^= (1u << bit);
	if(bit > 15)
		USE_CYCLES(2);
	return CYC;
}

static int op_bclr_8_r_ai(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_AI_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src & ~mask);
	return CYC;
}

static int op_bclr_8_r_pi(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_PI_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src & ~mask);
	return CYC;
}

static int op_bclr_8_r_pi7(void)
{
	enum { CYC = 12 };
	uint ea = EA_A7_PI_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src & ~mask);
	return CYC;
}

static int op_bclr_8_r_pd(void)
{
	enum { CYC = 14 };
	uint ea = EA_AY_PD_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src & ~mask);
	return CYC;
}

static int op_bclr_8_r_pd7(void)
{
	enum { CYC = 14 };
	uint ea = EA_A7_PD_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src & ~mask);
	return CYC;
}

static int op_bclr_8_r_di(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_DI_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src & ~mask);
	return CYC;
}

static int op_bclr_8_r_ix(void)
{
	enum { CYC = 18 };
	uint ea = EA_AY_IX_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src & ~mask);
	return CYC;
}

static int op_bclr_8_r_aw(void)
{
	enum { CYC = 16 };
	uint ea = EA_AW_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src & ~mask);
	return CYC;
}

static int op_bclr_8_r_al(void)
{
	enum { CYC = 20 };
	uint ea = EA_AL_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src & ~mask);
	return CYC;
}

static int op_bclr_32_r_d(void)
{
	enum { CYC = 8 };
	uint bit = DX & 0x1f;
	uint* r_dst = &DY;

	FLAG_Z = *r_dst & (1u << bit);
	*r_dst &= ~(1u << bit);
	if(bit > 15)
		USE_CYCLES(2);
	return CYC;
}

static int op_bclr_8_s_ai(void)
{
	enum { CYC = 16 };
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AY_AI_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src & ~mask);
	return CYC;
}

static int op_bclr_8_s_pi(void)
{
	enum { CYC = 16 };
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AY_PI_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src & ~mask);
	return CYC;
}

static int op_bclr_8_s_pi7(void)
{
	enum { CYC = 16 };
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_A7_PI_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src & ~mask);
	return CYC;
}

static int op_bclr_8_s_pd(void)
{
	enum { CYC = 18 };
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AY_PD_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src & ~mask);
	return CYC;
}

static int op_bclr_8_s_pd7(void)
{
	enum { CYC = 18 };
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_A7_PD_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src & ~mask);
	return CYC;
}

static int op_bclr_8_s_di(void)
{
	enum { CYC = 20 };
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AY_DI_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src & ~mask);
	return CYC;
}

static int op_bclr_8_s_ix(void)
{
	enum { CYC = 22 };
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AY_IX_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src & ~mask);
	return CYC;
}

static int op_bclr_8_s_aw(void)
{
	enum { CYC = 20 };
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AW_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src & ~mask);
	return CYC;
}

static int op_bclr_8_s_al(void)
{
	enum { CYC = 24 };
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AL_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src & ~mask);
	return CYC;
}

static int op_bclr_32_s_d(void)
{
	enum { CYC = 12 };
	uint bit = OPER_I_8() & 0x1f;
	uint* r_dst = &DY;

	FLAG_Z = *r_dst & (1u << bit);
	*r_dst &= ~(1u << bit);
	if(bit > 15)
		USE_CYCLES(2);
	return CYC;
}

static int op_bra_8(void)
{
	enum { CYC = 10 };
	m68ki_trace_t0();
	m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
	if(REG_PC == REG_PPC)
		USE_ALL_CYCLES();
	return CYC;
}

static int op_bra_16(void)
{
	enum { CYC = 10 };
	uint offset = OPER_I_16();
	REG_PC -= 2;
	m68ki_trace_t0();
	m68ki_branch_16(offset);
	if(REG_PC == REG_PPC)
		USE_ALL_CYCLES();
	return CYC;
}

static int op_bra_32(void)
{
	enum { CYC = 10 };
	if(CPU_TYPE_IS_EC020_PLUS(CPU_TYPE))
	{
		uint offset = OPER_I_32();
		REG_PC -= 4;
		m68ki_trace_t0();
		m68ki_branch_32(offset);
		if(REG_PC == REG_PPC)
			USE_ALL_CYCLES();
		return CYC;
	}
	else
	{
		m68ki_trace_t0();
		m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
		if(REG_PC == REG_PPC)
			USE_ALL_CYCLES();
	}
	return CYC;
}

static int op_bset_32_r_d(void)
{
	enum { CYC = 6 };
	uint bit = DX & 0x1f;
	uint* r_dst = &DY;

	FLAG_Z = *r_dst & (1u << bit);
	*r_dst |= (1u << bit);
	if(bit > 15)
		USE_CYCLES(2);
	return CYC;
}

static int op_bset_8_r_ai(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_AI_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src | mask);
	return CYC;
}

static int op_bset_8_r_pi(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_PI_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src | mask);
	return CYC;
}

static int op_bset_8_r_pi7(void)
{
	enum { CYC = 12 };
	uint ea = EA_A7_PI_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src | mask);
	return CYC;
}

static int op_bset_8_r_pd(void)
{
	enum { CYC = 14 };
	uint ea = EA_AY_PD_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src | mask);
	return CYC;
}

static int op_bset_8_r_pd7(void)
{
	enum { CYC = 14 };
	uint ea = EA_A7_PD_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src | mask);
	return CYC;
}

static int op_bset_8_r_di(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_DI_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src | mask);
	return CYC;
}

static int op_bset_8_r_ix(void)
{
	enum { CYC = 18 };
	uint ea = EA_AY_IX_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src | mask);
	return CYC;
}

static int op_bset_8_r_aw(void)
{
	enum { CYC = 16 };
	uint ea = EA_AW_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src | mask);
	return CYC;
}

static int op_bset_8_r_al(void)
{
	enum { CYC = 20 };
	uint ea = EA_AL_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src | mask);
	return CYC;
}

static int op_bset_8_s_ai(void)
{
	enum { CYC = 16 };
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AY_AI_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src | mask);
	return CYC;
}

static int op_bset_8_s_pi(void)
{
	enum { CYC = 16 };
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AY_PI_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src | mask);
	return CYC;
}

static int op_bset_8_s_pi7(void)
{
	enum { CYC = 16 };
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_A7_PI_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src | mask);
	return CYC;
}

static int op_bset_8_s_pd(void)
{
	enum { CYC = 18 };
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AY_PD_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src | mask);
	return CYC;
}

static int op_bset_8_s_pd7(void)
{
	enum { CYC = 18 };
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_A7_PD_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src | mask);
	return CYC;
}

static int op_bset_8_s_di(void)
{
	enum { CYC = 20 };
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AY_DI_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src | mask);
	return CYC;
}

static int op_bset_8_s_ix(void)
{
	enum { CYC = 22 };
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AY_IX_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src | mask);
	return CYC;
}

static int op_bset_8_s_aw(void)
{
	enum { CYC = 20 };
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AW_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src | mask);
	return CYC;
}

static int op_bset_8_s_al(void)
{
	enum { CYC = 24 };
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AL_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src | mask);
	return CYC;
}

static int op_bset_32_s_d(void)
{
	enum { CYC = 10 };
	uint bit = OPER_I_8() & 0x1f;
	uint* r_dst = &DY;

	FLAG_Z = *r_dst & (1u << bit);
	*r_dst |= (1u << bit);
	if(bit > 15)
		USE_CYCLES(2);
	return CYC;
}

static int op_bsr_8(void)
{
	enum { CYC = 18 };
	m68ki_trace_t0();
	m68ki_push_32(REG_PC);
	m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
	return CYC;
}

static int op_bsr_16(void)
{
	enum { CYC = 18 };
	uint offset = OPER_I_16();
	m68ki_trace_t0();
	m68ki_push_32(REG_PC);
	REG_PC -= 2;
	m68ki_branch_16(offset);
	return CYC;
}

static int op_bsr_32(void)
{
	enum { CYC = 18 };
	if(CPU_TYPE_IS_EC020_PLUS(CPU_TYPE))
	{
		uint offset = OPER_I_32();
		m68ki_trace_t0();
		m68ki_push_32(REG_PC);
		REG_PC -= 4;
		m68ki_branch_32(offset);
		return CYC;
	}
	else
	{
		m68ki_trace_t0();
		m68ki_push_32(REG_PC);
		m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
	}
	return CYC;
}

static int op_btst_8_r_ai(void)
{
	enum { CYC = 8 };
	FLAG_Z = OPER_AY_AI_8() & (1 << (DX & 7));
	return CYC;
}

static int op_btst_8_r_pi(void)
{
	enum { CYC = 8 };
	FLAG_Z = OPER_AY_PI_8() & (1 << (DX & 7));
	return CYC;
}

static int op_btst_8_r_pi7(void)
{
	enum { CYC = 8 };
	FLAG_Z = OPER_A7_PI_8() & (1 << (DX & 7));
	return CYC;
}

static int op_btst_8_r_pd(void)
{
	enum { CYC = 10 };
	FLAG_Z = OPER_AY_PD_8() & (1 << (DX & 7));
	return CYC;
}

static int op_btst_8_r_pd7(void)
{
	enum { CYC = 10 };
	FLAG_Z = OPER_A7_PD_8() & (1 << (DX & 7));
	return CYC;
}

static int op_btst_8_r_di(void)
{
	enum { CYC = 12 };
	FLAG_Z = OPER_AY_DI_8() & (1 << (DX & 7));
	return CYC;
}

static int op_btst_8_r_ix(void)
{
	enum { CYC = 14 };
	FLAG_Z = OPER_AY_IX_8() & (1 << (DX & 7));
	return CYC;
}

static int op_btst_8_r_aw(void)
{
	enum { CYC = 12 };
	FLAG_Z = OPER_AW_8() & (1 << (DX & 7));
	return CYC;
}

static int op_btst_8_r_al(void)
{
	enum { CYC = 16 };
	FLAG_Z = OPER_AL_8() & (1 << (DX & 7));
	return CYC;
}

static int op_btst_8_r_pcdi(void)
{
	enum { CYC = 12 };
	FLAG_Z = OPER_PCDI_8() & (1 << (DX & 7));
	return CYC;
}

static int op_btst_8_r_pcix(void)
{
	enum { CYC = 14 };
	FLAG_Z = OPER_PCIX_8() & (1 << (DX & 7));
	return CYC;
}

static int op_btst_8_r_i(void)
{
	enum { CYC = 10 };
	FLAG_Z = OPER_I_8() & (1 << (DX & 7));
	return CYC;
}

static int op_btst_32_r_d(void)
{
	enum { CYC = 6 };
	FLAG_Z = DY & (1 << (DX & 0x1f));
	return CYC;
}

static int op_btst_8_s_ai(void)
{
	enum { CYC = 12 };
	uint bit = OPER_I_8() & 7;

	FLAG_Z = OPER_AY_AI_8() & (1 << bit);
	return CYC;
}

static int op_btst_8_s_pi(void)
{
	enum { CYC = 12 };
	uint bit = OPER_I_8() & 7;

	FLAG_Z = OPER_AY_PI_8() & (1 << bit);
	return CYC;
}

static int op_btst_8_s_pi7(void)
{
	enum { CYC = 12 };
	uint bit = OPER_I_8() & 7;

	FLAG_Z = OPER_A7_PI_8() & (1 << bit);
	return CYC;
}

static int op_btst_8_s_pd(void)
{
	enum { CYC = 14 };
	uint bit = OPER_I_8() & 7;

	FLAG_Z = OPER_AY_PD_8() & (1 << bit);
	return CYC;
}

static int op_btst_8_s_pd7(void)
{
	enum { CYC = 14 };
	uint bit = OPER_I_8() & 7;

	FLAG_Z = OPER_A7_PD_8() & (1 << bit);
	return CYC;
}

static int op_btst_8_s_di(void)
{
	enum { CYC = 16 };
	uint bit = OPER_I_8() & 7;

	FLAG_Z = OPER_AY_DI_8() & (1 << bit);
	return CYC;
}

static int op_btst_8_s_ix(void)
{
	enum { CYC = 18 };
	uint bit = OPER_I_8() & 7;

	FLAG_Z = OPER_AY_IX_8() & (1 << bit);
	return CYC;
}

static int op_btst_8_s_aw(void)
{
	enum { CYC = 16 };
	uint bit = OPER_I_8() & 7;

	FLAG_Z = OPER_AW_8() & (1 << bit);
	return CYC;
}

static int op_btst_8_s_al(void)
{
	enum { CYC = 20 };
	uint bit = OPER_I_8() & 7;

	FLAG_Z = OPER_AL_8() & (1 << bit);
	return CYC;
}

static int op_btst_8_s_pcdi(void)
{
	enum { CYC = 16 };
	uint bit = OPER_I_8() & 7;

	FLAG_Z = OPER_PCDI_8() & (1 << bit);
	return CYC;
}

static int op_btst_8_s_pcix(void)
{
	enum { CYC = 18 };
	uint bit = OPER_I_8() & 7;

	FLAG_Z = OPER_PCIX_8() & (1 << bit);
	return CYC;
}

static int op_btst_32_s_d(void)
{
	enum { CYC = 10 };
	FLAG_Z = DY & (1 << (OPER_I_8() & 0x1f));
	return CYC;
}

static int op_chk_16_d(void)
{
	enum { CYC = 0 };
	m68ki_chk(DX, DY);
	return CYC;
}

static int op_chk_16_ai(void)
{
	enum { CYC = 4 };
	m68ki_chk(DX, OPER_AY_AI_16());
	return CYC;
}

static int op_chk_16_pi(void)
{
	enum { CYC = 4 };
	m68ki_chk(DX, OPER_AY_PI_16());
	return CYC;
}

static int op_chk_16_pd(void)
{
	enum { CYC = 6 };
	m68ki_chk(DX, OPER_AY_PD_16());
	return CYC;
}

static int op_chk_16_di(void)
{
	enum { CYC = 8 };
	m68ki_chk(DX, OPER_AY_DI_16());
	return CYC;
}

static int op_chk_16_ix(void)
{
	enum { CYC = 10 };
	m68ki_chk(DX, OPER_AY_IX_16());
	return CYC;
}

static int op_chk_16_aw(void)
{
	enum { CYC = 8 };
	m68ki_chk(DX, OPER_AW_16());
	return CYC;
}

static int op_chk_16_al(void)
{
	enum { CYC = 12 };
	m68ki_chk(DX, OPER_AL_16());
	return CYC;
}

static int op_chk_16_pcdi(void)
{
	enum { CYC = 8 };
	m68ki_chk(DX, OPER_PCDI_16());
	return CYC;
}

static int op_chk_16_pcix(void)
{
	enum { CYC = 10 };
	m68ki_chk(DX, OPER_PCIX_16());
	return CYC;
}

static int op_chk_16_i(void)
{
	enum { CYC = 4 };
	m68ki_chk(DX, OPER_I_16());
	return CYC;
}

static int op_clr_8_d(void)
{
	enum { CYC = 4 };
	DY &= 0xffffff00;

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
	return CYC;
}

static int op_clr_8_ai(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_AI_8(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
	return CYC;
}

static int op_clr_8_pi(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_PI_8(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
	return CYC;
}

static int op_clr_8_pi7(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_A7_PI_8(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
	return CYC;
}

static int op_clr_8_pd(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_AY_PD_8(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
	return CYC;
}

static int op_clr_8_pd7(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_A7_PD_8(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
	return CYC;
}

static int op_clr_8_di(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AY_DI_8(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
	return CYC;
}

static int op_clr_8_ix(void)
{
	enum { CYC = 18 };
	m68ki_write_8(EA_AY_IX_8(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
	return CYC;
}

static int op_clr_8_aw(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AW_8(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
	return CYC;
}

static int op_clr_8_al(void)
{
	enum { CYC = 20 };
	m68ki_write_8(EA_AL_8(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
	return CYC;
}

static int op_clr_16_d(void)
{
	enum { CYC = 4 };
	DY &= 0xffff0000;

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
	return CYC;
}

static int op_clr_16_ai(void)
{
	enum { CYC = 12 };
	m68ki_write_16(EA_AY_AI_16(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
	return CYC;
}

static int op_clr_16_pi(void)
{
	enum { CYC = 12 };
	m68ki_write_16(EA_AY_PI_16(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
	return CYC;
}

static int op_clr_16_pd(void)
{
	enum { CYC = 14 };
	m68ki_write_16(EA_AY_PD_16(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
	return CYC;
}

static int op_clr_16_di(void)
{
	enum { CYC = 16 };
	m68ki_write_16(EA_AY_DI_16(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
	return CYC;
}

static int op_clr_16_ix(void)
{
	enum { CYC = 18 };
	m68ki_write_16(EA_AY_IX_16(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
	return CYC;
}

static int op_clr_16_aw(void)
{
	enum { CYC = 16 };
	m68ki_write_16(EA_AW_16(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
	return CYC;
}

static int op_clr_16_al(void)
{
	enum { CYC = 20 };
	m68ki_write_16(EA_AL_16(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
	return CYC;
}

static int op_clr_32_d(void)
{
	enum { CYC = 6 };
	DY = 0;

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
	return CYC;
}

static int op_clr_32_ai(void)
{
	enum { CYC = 20 };
	m68ki_write_32(EA_AY_AI_32(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
	return CYC;
}

static int op_clr_32_pi(void)
{
	enum { CYC = 20 };
	m68ki_write_32(EA_AY_PI_32(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
	return CYC;
}

static int op_clr_32_pd(void)
{
	enum { CYC = 22 };
	m68ki_write_32(EA_AY_PD_32(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
	return CYC;
}

static int op_clr_32_di(void)
{
	enum { CYC = 24 };
	m68ki_write_32(EA_AY_DI_32(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
	return CYC;
}

static int op_clr_32_ix(void)
{
	enum { CYC = 26 };
	m68ki_write_32(EA_AY_IX_32(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
	return CYC;
}

static int op_clr_32_aw(void)
{
	enum { CYC = 24 };
	m68ki_write_32(EA_AW_32(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
	return CYC;
}

static int op_clr_32_al(void)
{
	enum { CYC = 28 };
	m68ki_write_32(EA_AL_32(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
	return CYC;
}

static int op_cmp_8_d(void)
{
	enum { CYC = 4 };
	uint src = MASK_OUT_ABOVE_8(DY);
	uint dst = MASK_OUT_ABOVE_8(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
	return CYC;
}

static int op_cmp_8_ai(void)
{
	enum { CYC = 8 };
	uint src = OPER_AY_AI_8();
	uint dst = MASK_OUT_ABOVE_8(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
	return CYC;
}

static int op_cmp_8_pi(void)
{
	enum { CYC = 8 };
	uint src = OPER_AY_PI_8();
	uint dst = MASK_OUT_ABOVE_8(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
	return CYC;
}

static int op_cmp_8_pi7(void)
{
	enum { CYC = 8 };
	uint src = OPER_A7_PI_8();
	uint dst = MASK_OUT_ABOVE_8(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
	return CYC;
}

static int op_cmp_8_pd(void)
{
	enum { CYC = 10 };
	uint src = OPER_AY_PD_8();
	uint dst = MASK_OUT_ABOVE_8(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
	return CYC;
}

static int op_cmp_8_pd7(void)
{
	enum { CYC = 10 };
	uint src = OPER_A7_PD_8();
	uint dst = MASK_OUT_ABOVE_8(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
	return CYC;
}

static int op_cmp_8_di(void)
{
	enum { CYC = 12 };
	uint src = OPER_AY_DI_8();
	uint dst = MASK_OUT_ABOVE_8(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
	return CYC;
}

static int op_cmp_8_ix(void)
{
	enum { CYC = 14 };
	uint src = OPER_AY_IX_8();
	uint dst = MASK_OUT_ABOVE_8(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
	return CYC;
}

static int op_cmp_8_aw(void)
{
	enum { CYC = 12 };
	uint src = OPER_AW_8();
	uint dst = MASK_OUT_ABOVE_8(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
	return CYC;
}

static int op_cmp_8_al(void)
{
	enum { CYC = 16 };
	uint src = OPER_AL_8();
	uint dst = MASK_OUT_ABOVE_8(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
	return CYC;
}

static int op_cmp_8_pcdi(void)
{
	enum { CYC = 12 };
	uint src = OPER_PCDI_8();
	uint dst = MASK_OUT_ABOVE_8(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
	return CYC;
}

static int op_cmp_8_pcix(void)
{
	enum { CYC = 14 };
	uint src = OPER_PCIX_8();
	uint dst = MASK_OUT_ABOVE_8(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
	return CYC;
}

static int op_cmp_8_i(void)
{
	enum { CYC = 8 };
	uint src = OPER_I_8();
	uint dst = MASK_OUT_ABOVE_8(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
	return CYC;
}

static int op_cmp_16_d(void)
{
	enum { CYC = 4 };
	uint src = MASK_OUT_ABOVE_16(DY);
	uint dst = MASK_OUT_ABOVE_16(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
	return CYC;
}

static int op_cmp_16_a(void)
{
	enum { CYC = 4 };
	uint src = MASK_OUT_ABOVE_16(AY);
	uint dst = MASK_OUT_ABOVE_16(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
	return CYC;
}

static int op_cmp_16_ai(void)
{
	enum { CYC = 8 };
	uint src = OPER_AY_AI_16();
	uint dst = MASK_OUT_ABOVE_16(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
	return CYC;
}

static int op_cmp_16_pi(void)
{
	enum { CYC = 8 };
	uint src = OPER_AY_PI_16();
	uint dst = MASK_OUT_ABOVE_16(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
	return CYC;
}

static int op_cmp_16_pd(void)
{
	enum { CYC = 10 };
	uint src = OPER_AY_PD_16();
	uint dst = MASK_OUT_ABOVE_16(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
	return CYC;
}

static int op_cmp_16_di(void)
{
	enum { CYC = 12 };
	uint src = OPER_AY_DI_16();
	uint dst = MASK_OUT_ABOVE_16(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
	return CYC;
}

static int op_cmp_16_ix(void)
{
	enum { CYC = 14 };
	uint src = OPER_AY_IX_16();
	uint dst = MASK_OUT_ABOVE_16(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
	return CYC;
}

static int op_cmp_16_aw(void)
{
	enum { CYC = 12 };
	uint src = OPER_AW_16();
	uint dst = MASK_OUT_ABOVE_16(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
	return CYC;
}

static int op_cmp_16_al(void)
{
	enum { CYC = 16 };
	uint src = OPER_AL_16();
	uint dst = MASK_OUT_ABOVE_16(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
	return CYC;
}

static int op_cmp_16_pcdi(void)
{
	enum { CYC = 12 };
	uint src = OPER_PCDI_16();
	uint dst = MASK_OUT_ABOVE_16(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
	return CYC;
}

static int op_cmp_16_pcix(void)
{
	enum { CYC = 14 };
	uint src = OPER_PCIX_16();
	uint dst = MASK_OUT_ABOVE_16(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
	return CYC;
}

static int op_cmp_16_i(void)
{
	enum { CYC = 8 };
	uint src = OPER_I_16();
	uint dst = MASK_OUT_ABOVE_16(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
	return CYC;
}

static int op_cmp_32_d(void)
{
	enum { CYC = 6 };
	uint src = DY;
	uint dst = DX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmp_32_a(void)
{
	enum { CYC = 6 };
	uint src = AY;
	uint dst = DX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmp_32_ai(void)
{
	enum { CYC = 14 };
	uint src = OPER_AY_AI_32();
	uint dst = DX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmp_32_pi(void)
{
	enum { CYC = 14 };
	uint src = OPER_AY_PI_32();
	uint dst = DX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmp_32_pd(void)
{
	enum { CYC = 16 };
	uint src = OPER_AY_PD_32();
	uint dst = DX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmp_32_di(void)
{
	enum { CYC = 18 };
	uint src = OPER_AY_DI_32();
	uint dst = DX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmp_32_ix(void)
{
	enum { CYC = 20 };
	uint src = OPER_AY_IX_32();
	uint dst = DX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmp_32_aw(void)
{
	enum { CYC = 18 };
	uint src = OPER_AW_32();
	uint dst = DX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmp_32_al(void)
{
	enum { CYC = 22 };
	uint src = OPER_AL_32();
	uint dst = DX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmp_32_pcdi(void)
{
	enum { CYC = 18 };
	uint src = OPER_PCDI_32();
	uint dst = DX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmp_32_pcix(void)
{
	enum { CYC = 20 };
	uint src = OPER_PCIX_32();
	uint dst = DX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmp_32_i(void)
{
	enum { CYC = 14 };
	uint src = OPER_I_32();
	uint dst = DX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpa_16_d(void)
{
	enum { CYC = 6 };
	uint src = MAKE_INT_16(DY);
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpa_16_a(void)
{
	enum { CYC = 6 };
	uint src = MAKE_INT_16(AY);
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpa_16_ai(void)
{
	enum { CYC = 10 };
	uint src = MAKE_INT_16(OPER_AY_AI_16());
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpa_16_pi(void)
{
	enum { CYC = 10 };
	uint src = MAKE_INT_16(OPER_AY_PI_16());
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpa_16_pd(void)
{
	enum { CYC = 12 };
	uint src = MAKE_INT_16(OPER_AY_PD_16());
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpa_16_di(void)
{
	enum { CYC = 14 };
	uint src = MAKE_INT_16(OPER_AY_DI_16());
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpa_16_ix(void)
{
	enum { CYC = 16 };
	uint src = MAKE_INT_16(OPER_AY_IX_16());
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpa_16_aw(void)
{
	enum { CYC = 14 };
	uint src = MAKE_INT_16(OPER_AW_16());
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpa_16_al(void)
{
	enum { CYC = 18 };
	uint src = MAKE_INT_16(OPER_AL_16());
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpa_16_pcdi(void)
{
	enum { CYC = 14 };
	uint src = MAKE_INT_16(OPER_PCDI_16());
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpa_16_pcix(void)
{
	enum { CYC = 16 };
	uint src = MAKE_INT_16(OPER_PCIX_16());
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpa_16_i(void)
{
	enum { CYC = 10 };
	uint src = MAKE_INT_16(OPER_I_16());
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpa_32_d(void)
{
	enum { CYC = 6 };
	uint src = DY;
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpa_32_a(void)
{
	enum { CYC = 6 };
	uint src = AY;
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpa_32_ai(void)
{
	enum { CYC = 14 };
	uint src = OPER_AY_AI_32();
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpa_32_pi(void)
{
	enum { CYC = 14 };
	uint src = OPER_AY_PI_32();
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpa_32_pd(void)
{
	enum { CYC = 16 };
	uint src = OPER_AY_PD_32();
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpa_32_di(void)
{
	enum { CYC = 18 };
	uint src = OPER_AY_DI_32();
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpa_32_ix(void)
{
	enum { CYC = 20 };
	uint src = OPER_AY_IX_32();
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpa_32_aw(void)
{
	enum { CYC = 18 };
	uint src = OPER_AW_32();
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpa_32_al(void)
{
	enum { CYC = 22 };
	uint src = OPER_AL_32();
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpa_32_pcdi(void)
{
	enum { CYC = 18 };
	uint src = OPER_PCDI_32();
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpa_32_pcix(void)
{
	enum { CYC = 20 };
	uint src = OPER_PCIX_32();
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpa_32_i(void)
{
	enum { CYC = 14 };
	uint src = OPER_I_32();
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpi_8_d(void)
{
	enum { CYC = 8 };
	uint src = OPER_I_8();
	uint dst = MASK_OUT_ABOVE_8(DY);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
	return CYC;
}

static int op_cmpi_8_ai(void)
{
	enum { CYC = 12 };
	uint src = OPER_I_8();
	uint dst = OPER_AY_AI_8();
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
	return CYC;
}

static int op_cmpi_8_pi(void)
{
	enum { CYC = 12 };
	uint src = OPER_I_8();
	uint dst = OPER_AY_PI_8();
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
	return CYC;
}

static int op_cmpi_8_pi7(void)
{
	enum { CYC = 12 };
	uint src = OPER_I_8();
	uint dst = OPER_A7_PI_8();
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
	return CYC;
}

static int op_cmpi_8_pd(void)
{
	enum { CYC = 14 };
	uint src = OPER_I_8();
	uint dst = OPER_AY_PD_8();
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
	return CYC;
}

static int op_cmpi_8_pd7(void)
{
	enum { CYC = 14 };
	uint src = OPER_I_8();
	uint dst = OPER_A7_PD_8();
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
	return CYC;
}

static int op_cmpi_8_di(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_8();
	uint dst = OPER_AY_DI_8();
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
	return CYC;
}

static int op_cmpi_8_ix(void)
{
	enum { CYC = 18 };
	uint src = OPER_I_8();
	uint dst = OPER_AY_IX_8();
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
	return CYC;
}

static int op_cmpi_8_aw(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_8();
	uint dst = OPER_AW_8();
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
	return CYC;
}

static int op_cmpi_8_al(void)
{
	enum { CYC = 20 };
	uint src = OPER_I_8();
	uint dst = OPER_AL_8();
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
	return CYC;
}

static int op_cmpi_16_d(void)
{
	enum { CYC = 8 };
	uint src = OPER_I_16();
	uint dst = MASK_OUT_ABOVE_16(DY);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
	return CYC;
}

static int op_cmpi_16_ai(void)
{
	enum { CYC = 12 };
	uint src = OPER_I_16();
	uint dst = OPER_AY_AI_16();
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
	return CYC;
}

static int op_cmpi_16_pi(void)
{
	enum { CYC = 12 };
	uint src = OPER_I_16();
	uint dst = OPER_AY_PI_16();
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
	return CYC;
}

static int op_cmpi_16_pd(void)
{
	enum { CYC = 14 };
	uint src = OPER_I_16();
	uint dst = OPER_AY_PD_16();
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
	return CYC;
}

static int op_cmpi_16_di(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_16();
	uint dst = OPER_AY_DI_16();
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
	return CYC;
}

static int op_cmpi_16_ix(void)
{
	enum { CYC = 18 };
	uint src = OPER_I_16();
	uint dst = OPER_AY_IX_16();
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
	return CYC;
}

static int op_cmpi_16_aw(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_16();
	uint dst = OPER_AW_16();
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
	return CYC;
}

static int op_cmpi_16_al(void)
{
	enum { CYC = 20 };
	uint src = OPER_I_16();
	uint dst = OPER_AL_16();
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
	return CYC;
}

static int op_cmpi_32_d(void)
{
	enum { CYC = 14 };
	uint src = OPER_I_32();
	uint dst = DY;
	uint res = dst - src;

	m68ki_cmpild_callback(src, REG_IR & 7);
	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpi_32_ai(void)
{
	enum { CYC = 20 };
	uint src = OPER_I_32();
	uint dst = OPER_AY_AI_32();
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpi_32_pi(void)
{
	enum { CYC = 20 };
	uint src = OPER_I_32();
	uint dst = OPER_AY_PI_32();
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpi_32_pd(void)
{
	enum { CYC = 22 };
	uint src = OPER_I_32();
	uint dst = OPER_AY_PD_32();
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpi_32_di(void)
{
	enum { CYC = 24 };
	uint src = OPER_I_32();
	uint dst = OPER_AY_DI_32();
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpi_32_ix(void)
{
	enum { CYC = 26 };
	uint src = OPER_I_32();
	uint dst = OPER_AY_IX_32();
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpi_32_aw(void)
{
	enum { CYC = 24 };
	uint src = OPER_I_32();
	uint dst = OPER_AW_32();
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpi_32_al(void)
{
	enum { CYC = 28 };
	uint src = OPER_I_32();
	uint dst = OPER_AL_32();
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_cmpm_8_ax7(void)
{
	enum { CYC = 12 };
	uint src = OPER_AY_PI_8();
	uint dst = OPER_A7_PI_8();
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
	return CYC;
}

static int op_cmpm_8_ay7(void)
{
	enum { CYC = 12 };
	uint src = OPER_A7_PI_8();
	uint dst = OPER_AX_PI_8();
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
	return CYC;
}

static int op_cmpm_8_axy7(void)
{
	enum { CYC = 12 };
	uint src = OPER_A7_PI_8();
	uint dst = OPER_A7_PI_8();
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
	return CYC;
}

static int op_cmpm_8(void)
{
	enum { CYC = 12 };
	uint src = OPER_AY_PI_8();
	uint dst = OPER_AX_PI_8();
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
	return CYC;
}

static int op_cmpm_16(void)
{
	enum { CYC = 12 };
	uint src = OPER_AY_PI_16();
	uint dst = OPER_AX_PI_16();
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
	return CYC;
}

static int op_cmpm_32(void)
{
	enum { CYC = 20 };
	uint src = OPER_AY_PI_32();
	uint dst = OPER_AX_PI_32();
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
	return CYC;
}

static int op_dbt_16(void)
{
	enum { CYC = 12 };
	REG_PC += 2;
	return CYC;
}

static int op_dbf_16(void)
{
	enum { CYC = 12 };
	uint* r_dst = &DY;
	uint res = MASK_OUT_ABOVE_16(*r_dst - 1);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
	if(res != 0xffff)
	{
		uint offset = OPER_I_16();
		REG_PC -= 2;
		m68ki_trace_t0();
		m68ki_branch_16(offset);
		USE_CYCLES(CYC_DBCC_F_NOEXP);
		return CYC;
	}
	REG_PC += 2;
	USE_CYCLES(CYC_DBCC_F_EXP);
	return CYC;
}

static int op_dbhi_16(void)
{
	enum { CYC = 12 };
	if(COND_NOT_HI())
	{
		uint* r_dst = &DY;
		uint res = MASK_OUT_ABOVE_16(*r_dst - 1);

		*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
		if(res != 0xffff)
		{
			uint offset = OPER_I_16();
			REG_PC -= 2;
			m68ki_trace_t0();
			m68ki_branch_16(offset);
			USE_CYCLES(CYC_DBCC_F_NOEXP);
			return CYC;
		}
		REG_PC += 2;
		USE_CYCLES(CYC_DBCC_F_EXP);
		return CYC;
	}
	REG_PC += 2;
	return CYC;
}

static int op_dbls_16(void)
{
	enum { CYC = 12 };
	if(COND_NOT_LS())
	{
		uint* r_dst = &DY;
		uint res = MASK_OUT_ABOVE_16(*r_dst - 1);

		*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
		if(res != 0xffff)
		{
			uint offset = OPER_I_16();
			REG_PC -= 2;
			m68ki_trace_t0();
			m68ki_branch_16(offset);
			USE_CYCLES(CYC_DBCC_F_NOEXP);
			return CYC;
		}
		REG_PC += 2;
		USE_CYCLES(CYC_DBCC_F_EXP);
		return CYC;
	}
	REG_PC += 2;
	return CYC;
}

static int op_dbcc_16(void)
{
	enum { CYC = 12 };
	if(COND_NOT_CC())
	{
		uint* r_dst = &DY;
		uint res = MASK_OUT_ABOVE_16(*r_dst - 1);

		*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
		if(res != 0xffff)
		{
			uint offset = OPER_I_16();
			REG_PC -= 2;
			m68ki_trace_t0();
			m68ki_branch_16(offset);
			USE_CYCLES(CYC_DBCC_F_NOEXP);
			return CYC;
		}
		REG_PC += 2;
		USE_CYCLES(CYC_DBCC_F_EXP);
		return CYC;
	}
	REG_PC += 2;
	return CYC;
}

static int op_dbcs_16(void)
{
	enum { CYC = 12 };
	if(COND_NOT_CS())
	{
		uint* r_dst = &DY;
		uint res = MASK_OUT_ABOVE_16(*r_dst - 1);

		*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
		if(res != 0xffff)
		{
			uint offset = OPER_I_16();
			REG_PC -= 2;
			m68ki_trace_t0();
			m68ki_branch_16(offset);
			USE_CYCLES(CYC_DBCC_F_NOEXP);
			return CYC;
		}
		REG_PC += 2;
		USE_CYCLES(CYC_DBCC_F_EXP);
		return CYC;
	}
	REG_PC += 2;
	return CYC;
}

static int op_dbne_16(void)
{
	enum { CYC = 12 };
	if(COND_NOT_NE())
	{
		uint* r_dst = &DY;
		uint res = MASK_OUT_ABOVE_16(*r_dst - 1);

		*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
		if(res != 0xffff)
		{
			uint offset = OPER_I_16();
			REG_PC -= 2;
			m68ki_trace_t0();
			m68ki_branch_16(offset);
			USE_CYCLES(CYC_DBCC_F_NOEXP);
			return CYC;
		}
		REG_PC += 2;
		USE_CYCLES(CYC_DBCC_F_EXP);
		return CYC;
	}
	REG_PC += 2;
	return CYC;
}

static int op_dbeq_16(void)
{
	enum { CYC = 12 };
	if(COND_NOT_EQ())
	{
		uint* r_dst = &DY;
		uint res = MASK_OUT_ABOVE_16(*r_dst - 1);

		*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
		if(res != 0xffff)
		{
			uint offset = OPER_I_16();
			REG_PC -= 2;
			m68ki_trace_t0();
			m68ki_branch_16(offset);
			USE_CYCLES(CYC_DBCC_F_NOEXP);
			return CYC;
		}
		REG_PC += 2;
		USE_CYCLES(CYC_DBCC_F_EXP);
		return CYC;
	}
	REG_PC += 2;
	return CYC;
}

static int op_dbvc_16(void)
{
	enum { CYC = 12 };
	if(COND_NOT_VC())
	{
		uint* r_dst = &DY;
		uint res = MASK_OUT_ABOVE_16(*r_dst - 1);

		*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
		if(res != 0xffff)
		{
			uint offset = OPER_I_16();
			REG_PC -= 2;
			m68ki_trace_t0();
			m68ki_branch_16(offset);
			USE_CYCLES(CYC_DBCC_F_NOEXP);
			return CYC;
		}
		REG_PC += 2;
		USE_CYCLES(CYC_DBCC_F_EXP);
		return CYC;
	}
	REG_PC += 2;
	return CYC;
}

static int op_dbvs_16(void)
{
	enum { CYC = 12 };
	if(COND_NOT_VS())
	{
		uint* r_dst = &DY;
		uint res = MASK_OUT_ABOVE_16(*r_dst - 1);

		*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
		if(res != 0xffff)
		{
			uint offset = OPER_I_16();
			REG_PC -= 2;
			m68ki_trace_t0();
			m68ki_branch_16(offset);
			USE_CYCLES(CYC_DBCC_F_NOEXP);
			return CYC;
		}
		REG_PC += 2;
		USE_CYCLES(CYC_DBCC_F_EXP);
		return CYC;
	}
	REG_PC += 2;
	return CYC;
}

static int op_dbpl_16(void)
{
	enum { CYC = 12 };
	if(COND_NOT_PL())
	{
		uint* r_dst = &DY;
		uint res = MASK_OUT_ABOVE_16(*r_dst - 1);

		*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
		if(res != 0xffff)
		{
			uint offset = OPER_I_16();
			REG_PC -= 2;
			m68ki_trace_t0();
			m68ki_branch_16(offset);
			USE_CYCLES(CYC_DBCC_F_NOEXP);
			return CYC;
		}
		REG_PC += 2;
		USE_CYCLES(CYC_DBCC_F_EXP);
		return CYC;
	}
	REG_PC += 2;
	return CYC;
}

static int op_dbmi_16(void)
{
	enum { CYC = 12 };
	if(COND_NOT_MI())
	{
		uint* r_dst = &DY;
		uint res = MASK_OUT_ABOVE_16(*r_dst - 1);

		*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
		if(res != 0xffff)
		{
			uint offset = OPER_I_16();
			REG_PC -= 2;
			m68ki_trace_t0();
			m68ki_branch_16(offset);
			USE_CYCLES(CYC_DBCC_F_NOEXP);
			return CYC;
		}
		REG_PC += 2;
		USE_CYCLES(CYC_DBCC_F_EXP);
		return CYC;
	}
	REG_PC += 2;
	return CYC;
}

static int op_dbge_16(void)
{
	enum { CYC = 12 };
	if(COND_NOT_GE())
	{
		uint* r_dst = &DY;
		uint res = MASK_OUT_ABOVE_16(*r_dst - 1);

		*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
		if(res != 0xffff)
		{
			uint offset = OPER_I_16();
			REG_PC -= 2;
			m68ki_trace_t0();
			m68ki_branch_16(offset);
			USE_CYCLES(CYC_DBCC_F_NOEXP);
			return CYC;
		}
		REG_PC += 2;
		USE_CYCLES(CYC_DBCC_F_EXP);
		return CYC;
	}
	REG_PC += 2;
	return CYC;
}

static int op_dblt_16(void)
{
	enum { CYC = 12 };
	if(COND_NOT_LT())
	{
		uint* r_dst = &DY;
		uint res = MASK_OUT_ABOVE_16(*r_dst - 1);

		*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
		if(res != 0xffff)
		{
			uint offset = OPER_I_16();
			REG_PC -= 2;
			m68ki_trace_t0();
			m68ki_branch_16(offset);
			USE_CYCLES(CYC_DBCC_F_NOEXP);
			return CYC;
		}
		REG_PC += 2;
		USE_CYCLES(CYC_DBCC_F_EXP);
		return CYC;
	}
	REG_PC += 2;
	return CYC;
}

static int op_dbgt_16(void)
{
	enum { CYC = 12 };
	if(COND_NOT_GT())
	{
		uint* r_dst = &DY;
		uint res = MASK_OUT_ABOVE_16(*r_dst - 1);

		*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
		if(res != 0xffff)
		{
			uint offset = OPER_I_16();
			REG_PC -= 2;
			m68ki_trace_t0();
			m68ki_branch_16(offset);
			USE_CYCLES(CYC_DBCC_F_NOEXP);
			return CYC;
		}
		REG_PC += 2;
		USE_CYCLES(CYC_DBCC_F_EXP);
		return CYC;
	}
	REG_PC += 2;
	return CYC;
}

static int op_dble_16(void)
{
	enum { CYC = 12 };
	if(COND_NOT_LE())
	{
		uint* r_dst = &DY;
		uint res = MASK_OUT_ABOVE_16(*r_dst - 1);

		*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
		if(res != 0xffff)
		{
			uint offset = OPER_I_16();
			REG_PC -= 2;
			m68ki_trace_t0();
			m68ki_branch_16(offset);
			USE_CYCLES(CYC_DBCC_F_NOEXP);
			return CYC;
		}
		REG_PC += 2;
		USE_CYCLES(CYC_DBCC_F_EXP);
		return CYC;
	}
	REG_PC += 2;
	return CYC;
}

static int op_divs_16_d(void)
{
	enum { CYC = 0 };
	USE_CYCLES(m68ki_divs(DX, MAKE_INT_16(DY)));
	return CYC;
}

static int op_divs_16_ai(void)
{
	enum { CYC = 4 };
	USE_CYCLES(m68ki_divs(DX, MAKE_INT_16(OPER_AY_AI_16())));
	return CYC;
}

static int op_divs_16_pi(void)
{
	enum { CYC = 4 };
	USE_CYCLES(m68ki_divs(DX, MAKE_INT_16(OPER_AY_PI_16())));
	return CYC;
}

static int op_divs_16_pd(void)
{
	enum { CYC = 6 };
	USE_CYCLES(m68ki_divs(DX, MAKE_INT_16(OPER_AY_PD_16())));
	return CYC;
}

static int op_divs_16_di(void)
{
	enum { CYC = 8 };
	USE_CYCLES(m68ki_divs(DX, MAKE_INT_16(OPER_AY_DI_16())));
	return CYC;
}

static int op_divs_16_ix(void)
{
	enum { CYC = 10 };
	USE_CYCLES(m68ki_divs(DX, MAKE_INT_16(OPER_AY_IX_16())));
	return CYC;
}

static int op_divs_16_aw(void)
{
	enum { CYC = 8 };
	USE_CYCLES(m68ki_divs(DX, MAKE_INT_16(OPER_AW_16())));
	return CYC;
}

static int op_divs_16_al(void)
{
	enum { CYC = 12 };
	USE_CYCLES(m68ki_divs(DX, MAKE_INT_16(OPER_AL_16())));
	return CYC;
}

static int op_divs_16_pcdi(void)
{
	enum { CYC = 8 };
	USE_CYCLES(m68ki_divs(DX, MAKE_INT_16(OPER_PCDI_16())));
	return CYC;
}

static int op_divs_16_pcix(void)
{
	enum { CYC = 10 };
	USE_CYCLES(m68ki_divs(DX, MAKE_INT_16(OPER_PCIX_16())));
	return CYC;
}

static int op_divs_16_i(void)
{
	enum { CYC = 4 };
	USE_CYCLES(m68ki_divs(DX, MAKE_INT_16(OPER_I_16())));
	return CYC;
}

static int op_divu_16_d(void)
{
	enum { CYC = 0 };
	USE_CYCLES(m68ki_divu(DX, MASK_OUT_ABOVE_16(DY)));
	return CYC;
}

static int op_divu_16_ai(void)
{
	enum { CYC = 4 };
	USE_CYCLES(m68ki_divu(DX, OPER_AY_AI_16()));
	return CYC;
}

static int op_divu_16_pi(void)
{
	enum { CYC = 4 };
	USE_CYCLES(m68ki_divu(DX, OPER_AY_PI_16()));
	return CYC;
}

static int op_divu_16_pd(void)
{
	enum { CYC = 6 };
	USE_CYCLES(m68ki_divu(DX, OPER_AY_PD_16()));
	return CYC;
}

static int op_divu_16_di(void)
{
	enum { CYC = 8 };
	USE_CYCLES(m68ki_divu(DX, OPER_AY_DI_16()));
	return CYC;
}

static int op_divu_16_ix(void)
{
	enum { CYC = 10 };
	USE_CYCLES(m68ki_divu(DX, OPER_AY_IX_16()));
	return CYC;
}

static int op_divu_16_aw(void)
{
	enum { CYC = 8 };
	USE_CYCLES(m68ki_divu(DX, OPER_AW_16()));
	return CYC;
}

static int op_divu_16_al(void)
{
	enum { CYC = 12 };
	USE_CYCLES(m68ki_divu(DX, OPER_AL_16()));
	return CYC;
}

static int op_divu_16_pcdi(void)
{
	enum { CYC = 8 };
	USE_CYCLES(m68ki_divu(DX, OPER_PCDI_16()));
	return CYC;
}

static int op_divu_16_pcix(void)
{
	enum { CYC = 10 };
	USE_CYCLES(m68ki_divu(DX, OPER_PCIX_16()));
	return CYC;
}

static int op_divu_16_i(void)
{
	enum { CYC = 4 };
	USE_CYCLES(m68ki_divu(DX, OPER_I_16()));
	return CYC;
}

static int op_eor_8_d(void)
{
	enum { CYC = 4 };
	uint res = MASK_OUT_ABOVE_8(DY ^= MASK_OUT_ABOVE_8(DX));

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eor_8_ai(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_AI_8();
	uint res = MASK_OUT_ABOVE_8(DX ^ m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eor_8_pi(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_PI_8();
	uint res = MASK_OUT_ABOVE_8(DX ^ m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eor_8_pi7(void)
{
	enum { CYC = 12 };
	uint ea = EA_A7_PI_8();
	uint res = MASK_OUT_ABOVE_8(DX ^ m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eor_8_pd(void)
{
	enum { CYC = 14 };
	uint ea = EA_AY_PD_8();
	uint res = MASK_OUT_ABOVE_8(DX ^ m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eor_8_pd7(void)
{
	enum { CYC = 14 };
	uint ea = EA_A7_PD_8();
	uint res = MASK_OUT_ABOVE_8(DX ^ m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eor_8_di(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_DI_8();
	uint res = MASK_OUT_ABOVE_8(DX ^ m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eor_8_ix(void)
{
	enum { CYC = 18 };
	uint ea = EA_AY_IX_8();
	uint res = MASK_OUT_ABOVE_8(DX ^ m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eor_8_aw(void)
{
	enum { CYC = 16 };
	uint ea = EA_AW_8();
	uint res = MASK_OUT_ABOVE_8(DX ^ m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eor_8_al(void)
{
	enum { CYC = 20 };
	uint ea = EA_AL_8();
	uint res = MASK_OUT_ABOVE_8(DX ^ m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eor_16_d(void)
{
	enum { CYC = 4 };
	uint res = MASK_OUT_ABOVE_16(DY ^= MASK_OUT_ABOVE_16(DX));

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eor_16_ai(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_AI_16();
	uint res = MASK_OUT_ABOVE_16(DX ^ m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eor_16_pi(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_PI_16();
	uint res = MASK_OUT_ABOVE_16(DX ^ m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eor_16_pd(void)
{
	enum { CYC = 14 };
	uint ea = EA_AY_PD_16();
	uint res = MASK_OUT_ABOVE_16(DX ^ m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eor_16_di(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_DI_16();
	uint res = MASK_OUT_ABOVE_16(DX ^ m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eor_16_ix(void)
{
	enum { CYC = 18 };
	uint ea = EA_AY_IX_16();
	uint res = MASK_OUT_ABOVE_16(DX ^ m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eor_16_aw(void)
{
	enum { CYC = 16 };
	uint ea = EA_AW_16();
	uint res = MASK_OUT_ABOVE_16(DX ^ m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eor_16_al(void)
{
	enum { CYC = 20 };
	uint ea = EA_AL_16();
	uint res = MASK_OUT_ABOVE_16(DX ^ m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eor_32_d(void)
{
	enum { CYC = 8 };
	uint res = DY ^= DX;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eor_32_ai(void)
{
	enum { CYC = 20 };
	uint ea = EA_AY_AI_32();
	uint res = DX ^ m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eor_32_pi(void)
{
	enum { CYC = 20 };
	uint ea = EA_AY_PI_32();
	uint res = DX ^ m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eor_32_pd(void)
{
	enum { CYC = 22 };
	uint ea = EA_AY_PD_32();
	uint res = DX ^ m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eor_32_di(void)
{
	enum { CYC = 24 };
	uint ea = EA_AY_DI_32();
	uint res = DX ^ m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eor_32_ix(void)
{
	enum { CYC = 26 };
	uint ea = EA_AY_IX_32();
	uint res = DX ^ m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eor_32_aw(void)
{
	enum { CYC = 24 };
	uint ea = EA_AW_32();
	uint res = DX ^ m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eor_32_al(void)
{
	enum { CYC = 28 };
	uint ea = EA_AL_32();
	uint res = DX ^ m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eori_16_toc(void)
{
	enum { CYC = 20 };
	m68ki_set_ccr(m68ki_get_ccr() ^ OPER_I_8());
	return CYC;
}

static int op_eori_16_tos(void)
{
	enum { CYC = 20 };
	if(FLAG_S)
	{
		uint src = OPER_I_16();
		m68ki_trace_t0();
		m68ki_set_sr(m68ki_get_sr() ^ src);
		return CYC;
	}
	m68ki_exception_privilege_violation();
	return CYC;
}

static int op_eori_8_d(void)
{
	enum { CYC = 8 };
	uint res = MASK_OUT_ABOVE_8(DY ^= OPER_I_8());

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eori_8_ai(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_8();
	uint ea = EA_AY_AI_8();
	uint res = src ^ m68ki_read_8(ea);

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eori_8_pi(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_8();
	uint ea = EA_AY_PI_8();
	uint res = src ^ m68ki_read_8(ea);

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eori_8_pi7(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_8();
	uint ea = EA_A7_PI_8();
	uint res = src ^ m68ki_read_8(ea);

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eori_8_pd(void)
{
	enum { CYC = 18 };
	uint src = OPER_I_8();
	uint ea = EA_AY_PD_8();
	uint res = src ^ m68ki_read_8(ea);

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eori_8_pd7(void)
{
	enum { CYC = 18 };
	uint src = OPER_I_8();
	uint ea = EA_A7_PD_8();
	uint res = src ^ m68ki_read_8(ea);

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eori_8_di(void)
{
	enum { CYC = 20 };
	uint src = OPER_I_8();
	uint ea = EA_AY_DI_8();
	uint res = src ^ m68ki_read_8(ea);

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eori_8_ix(void)
{
	enum { CYC = 22 };
	uint src = OPER_I_8();
	uint ea = EA_AY_IX_8();
	uint res = src ^ m68ki_read_8(ea);

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eori_8_aw(void)
{
	enum { CYC = 20 };
	uint src = OPER_I_8();
	uint ea = EA_AW_8();
	uint res = src ^ m68ki_read_8(ea);

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eori_8_al(void)
{
	enum { CYC = 24 };
	uint src = OPER_I_8();
	uint ea = EA_AL_8();
	uint res = src ^ m68ki_read_8(ea);

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eori_16_d(void)
{
	enum { CYC = 8 };
	uint res = MASK_OUT_ABOVE_16(DY ^= OPER_I_16());

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eori_16_ai(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_16();
	uint ea = EA_AY_AI_16();
	uint res = src ^ m68ki_read_16(ea);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eori_16_pi(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_16();
	uint ea = EA_AY_PI_16();
	uint res = src ^ m68ki_read_16(ea);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eori_16_pd(void)
{
	enum { CYC = 18 };
	uint src = OPER_I_16();
	uint ea = EA_AY_PD_16();
	uint res = src ^ m68ki_read_16(ea);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eori_16_di(void)
{
	enum { CYC = 20 };
	uint src = OPER_I_16();
	uint ea = EA_AY_DI_16();
	uint res = src ^ m68ki_read_16(ea);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eori_16_ix(void)
{
	enum { CYC = 22 };
	uint src = OPER_I_16();
	uint ea = EA_AY_IX_16();
	uint res = src ^ m68ki_read_16(ea);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eori_16_aw(void)
{
	enum { CYC = 20 };
	uint src = OPER_I_16();
	uint ea = EA_AW_16();
	uint res = src ^ m68ki_read_16(ea);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eori_16_al(void)
{
	enum { CYC = 24 };
	uint src = OPER_I_16();
	uint ea = EA_AL_16();
	uint res = src ^ m68ki_read_16(ea);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eori_32_d(void)
{
	enum { CYC = 16 };
	uint res = DY ^= OPER_I_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eori_32_ai(void)
{
	enum { CYC = 28 };
	uint src = OPER_I_32();
	uint ea = EA_AY_AI_32();
	uint res = src ^ m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eori_32_pi(void)
{
	enum { CYC = 28 };
	uint src = OPER_I_32();
	uint ea = EA_AY_PI_32();
	uint res = src ^ m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eori_32_pd(void)
{
	enum { CYC = 30 };
	uint src = OPER_I_32();
	uint ea = EA_AY_PD_32();
	uint res = src ^ m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eori_32_di(void)
{
	enum { CYC = 32 };
	uint src = OPER_I_32();
	uint ea = EA_AY_DI_32();
	uint res = src ^ m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eori_32_ix(void)
{
	enum { CYC = 34 };
	uint src = OPER_I_32();
	uint ea = EA_AY_IX_32();
	uint res = src ^ m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eori_32_aw(void)
{
	enum { CYC = 32 };
	uint src = OPER_I_32();
	uint ea = EA_AW_32();
	uint res = src ^ m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_eori_32_al(void)
{
	enum { CYC = 36 };
	uint src = OPER_I_32();
	uint ea = EA_AL_32();
	uint res = src ^ m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_exg_32_dd(void)
{
	enum { CYC = 6 };
	uint* reg_a = &DX;
	uint* reg_b = &DY;
	uint tmp = *reg_a;
	*reg_a = *reg_b;
	*reg_b = tmp;
	return CYC;
}

static int op_exg_32_aa(void)
{
	enum { CYC = 6 };
	uint* reg_a = &AX;
	uint* reg_b = &AY;
	uint tmp = *reg_a;
	*reg_a = *reg_b;
	*reg_b = tmp;
	return CYC;
}

static int op_exg_32_da(void)
{
	enum { CYC = 6 };
	uint* reg_a = &DX;
	uint* reg_b = &AY;
	uint tmp = *reg_a;
	*reg_a = *reg_b;
	*reg_b = tmp;
	return CYC;
}

static int op_ext_16(void)
{
	enum { CYC = 4 };
	uint* r_dst = &DY;

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | MASK_OUT_ABOVE_8(*r_dst) | (GET_MSB_8(*r_dst) ? 0xff00 : 0);

	FLAG_N = NFLAG_16(*r_dst);
	FLAG_Z = MASK_OUT_ABOVE_16(*r_dst);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_ext_32(void)
{
	enum { CYC = 4 };
	uint* r_dst = &DY;

	*r_dst = MASK_OUT_ABOVE_16(*r_dst) | (GET_MSB_16(*r_dst) ? 0xffff0000 : 0);

	FLAG_N = NFLAG_32(*r_dst);
	FLAG_Z = *r_dst;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_illegal(void)
{
	enum { CYC = 4 };
	m68ki_exception_illegal();
	return CYC;
}

static int op_jmp_32_ai(void)
{
	enum { CYC = 8 };
	m68ki_jump(EA_AY_AI_32());
	m68ki_trace_t0();
	if(REG_PC == REG_PPC)
		USE_ALL_CYCLES();
	return CYC;
}

static int op_jmp_32_di(void)
{
	enum { CYC = 10 };
	m68ki_jump(EA_AY_DI_32());
	m68ki_trace_t0();
	if(REG_PC == REG_PPC)
		USE_ALL_CYCLES();
	return CYC;
}

static int op_jmp_32_ix(void)
{
	enum { CYC = 14 };
	m68ki_jump(EA_AY_IX_32());
	m68ki_trace_t0();
	if(REG_PC == REG_PPC)
		USE_ALL_CYCLES();
	return CYC;
}

static int op_jmp_32_aw(void)
{
	enum { CYC = 10 };
	m68ki_jump(EA_AW_32());
	m68ki_trace_t0();
	if(REG_PC == REG_PPC)
		USE_ALL_CYCLES();
	return CYC;
}

static int op_jmp_32_al(void)
{
	enum { CYC = 12 };
	m68ki_jump(EA_AL_32());
	m68ki_trace_t0();
	if(REG_PC == REG_PPC)
		USE_ALL_CYCLES();
	return CYC;
}

static int op_jmp_32_pcdi(void)
{
	enum { CYC = 10 };
	m68ki_jump(EA_PCDI_32());
	m68ki_trace_t0();
	if(REG_PC == REG_PPC)
		USE_ALL_CYCLES();
	return CYC;
}

static int op_jmp_32_pcix(void)
{
	enum { CYC = 14 };
	m68ki_jump(EA_PCIX_32());
	m68ki_trace_t0();
	if(REG_PC == REG_PPC)
		USE_ALL_CYCLES();
	return CYC;
}

static int op_jsr_32_ai(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_AI_32();
	m68ki_trace_t0();
	m68ki_push_32(REG_PC);
	m68ki_jump(ea);
	return CYC;
}

static int op_jsr_32_di(void)
{
	enum { CYC = 18 };
	uint ea = EA_AY_DI_32();
	m68ki_trace_t0();
	m68ki_push_32(REG_PC);
	m68ki_jump(ea);
	return CYC;
}

static int op_jsr_32_ix(void)
{
	enum { CYC = 22 };
	uint ea = EA_AY_IX_32();
	m68ki_trace_t0();
	m68ki_push_32(REG_PC);
	m68ki_jump(ea);
	return CYC;
}

static int op_jsr_32_aw(void)
{
	enum { CYC = 18 };
	uint ea = EA_AW_32();
	m68ki_trace_t0();
	m68ki_push_32(REG_PC);
	m68ki_jump(ea);
	return CYC;
}

static int op_jsr_32_al(void)
{
	enum { CYC = 20 };
	uint ea = EA_AL_32();
	m68ki_trace_t0();
	m68ki_push_32(REG_PC);
	m68ki_jump(ea);
	return CYC;
}

static int op_jsr_32_pcdi(void)
{
	enum { CYC = 18 };
	uint ea = EA_PCDI_32();
	m68ki_trace_t0();
	m68ki_push_32(REG_PC);
	m68ki_jump(ea);
	return CYC;
}

static int op_jsr_32_pcix(void)
{
	enum { CYC = 22 };
	uint ea = EA_PCIX_32();
	m68ki_trace_t0();
	m68ki_push_32(REG_PC);
	m68ki_jump(ea);
	return CYC;
}

static int op_lea_32_ai(void)
{
	enum { CYC = 4 };
	AX = EA_AY_AI_32();
	return CYC;
}

static int op_lea_32_di(void)
{
	enum { CYC = 8 };
	AX = EA_AY_DI_32();
	return CYC;
}

static int op_lea_32_ix(void)
{
	enum { CYC = 12 };
	AX = EA_AY_IX_32();
	return CYC;
}

static int op_lea_32_aw(void)
{
	enum { CYC = 8 };
	AX = EA_AW_32();
	return CYC;
}

static int op_lea_32_al(void)
{
	enum { CYC = 12 };
	AX = EA_AL_32();
	return CYC;
}

static int op_lea_32_pcdi(void)
{
	enum { CYC = 8 };
	AX = EA_PCDI_32();
	return CYC;
}

static int op_lea_32_pcix(void)
{
	enum { CYC = 12 };
	AX = EA_PCIX_32();
	return CYC;
}

static int op_link_16_a7(void)
{
	enum { CYC = 16 };
	REG_A[7] -= 4;
	m68ki_write_32(REG_A[7], REG_A[7]);
	REG_A[7] = MASK_OUT_ABOVE_32(REG_A[7] + MAKE_INT_16(OPER_I_16()));
	return CYC;
}

static int op_link_16(void)
{
	enum { CYC = 16 };
	uint* r_dst = &AY;

	m68ki_push_32(*r_dst);
	*r_dst = REG_A[7];
	REG_A[7] = MASK_OUT_ABOVE_32(REG_A[7] + MAKE_INT_16(OPER_I_16()));
	return CYC;
}

static int op_lsr_8_s(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src >> shift;

	if(shift != 0 && CPU_TYPE_IS_010_LESS(CPU_TYPE))
		USE_CYCLES(shift<<CYC_SHIFT);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_CLEAR;
	FLAG_Z = res;
	FLAG_X = FLAG_C = src << (9-shift);
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_lsr_16_s(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src >> shift;

	if(shift != 0 && CPU_TYPE_IS_010_LESS(CPU_TYPE))
		USE_CYCLES(shift<<CYC_SHIFT);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_CLEAR;
	FLAG_Z = res;
	FLAG_X = FLAG_C = src << (9-shift);
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_lsr_32_s(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = *r_dst;
	uint res = src >> shift;

	if(shift != 0 && CPU_TYPE_IS_010_LESS(CPU_TYPE))
		USE_CYCLES(shift<<CYC_SHIFT);

	*r_dst = res;

	FLAG_N = NFLAG_CLEAR;
	FLAG_Z = res;
	FLAG_X = FLAG_C = src << (9-shift);
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_lsr_8_r(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint shift = DX & 0x3f;
	uint src = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src >> shift;

	if(shift != 0)
	{
		if (CPU_TYPE_IS_010_LESS(CPU_TYPE))
			USE_CYCLES(shift<<CYC_SHIFT);

		if(shift <= 8)
		{
			*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;
			FLAG_X = FLAG_C = src << (9-shift);
			FLAG_N = NFLAG_CLEAR;
			FLAG_Z = res;
			FLAG_V = VFLAG_CLEAR;
			return CYC;
		}

		*r_dst &= 0xffffff00;
		FLAG_X = XFLAG_CLEAR;
		FLAG_C = CFLAG_CLEAR;
		FLAG_N = NFLAG_CLEAR;
		FLAG_Z = ZFLAG_SET;
		FLAG_V = VFLAG_CLEAR;
		return CYC;
	}

	FLAG_C = CFLAG_CLEAR;
	FLAG_N = NFLAG_8(src);
	FLAG_Z = src;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_lsr_16_r(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint shift = DX & 0x3f;
	uint src = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src >> shift;

	if(shift != 0)
	{
		if (CPU_TYPE_IS_010_LESS(CPU_TYPE))
			USE_CYCLES(shift<<CYC_SHIFT);

		if(shift <= 16)
		{
			*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
			FLAG_C = FLAG_X = (src >> (shift - 1))<<8;
			FLAG_N = NFLAG_CLEAR;
			FLAG_Z = res;
			FLAG_V = VFLAG_CLEAR;
			return CYC;
		}

		*r_dst &= 0xffff0000;
		FLAG_X = XFLAG_CLEAR;
		FLAG_C = CFLAG_CLEAR;
		FLAG_N = NFLAG_CLEAR;
		FLAG_Z = ZFLAG_SET;
		FLAG_V = VFLAG_CLEAR;
		return CYC;
	}

	FLAG_C = CFLAG_CLEAR;
	FLAG_N = NFLAG_16(src);
	FLAG_Z = src;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_lsr_32_r(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DY;
	uint shift = DX & 0x3f;
	uint src = *r_dst;
	uint res = src >> shift;

	if(shift != 0)
	{
		if (CPU_TYPE_IS_010_LESS(CPU_TYPE))
			USE_CYCLES(shift<<CYC_SHIFT);

		if(shift < 32)
		{
			*r_dst = res;
			FLAG_C = FLAG_X = (src >> (shift - 1))<<8;
			FLAG_N = NFLAG_CLEAR;
			FLAG_Z = res;
			FLAG_V = VFLAG_CLEAR;
			return CYC;
		}

		*r_dst = 0;
		FLAG_X = FLAG_C = (shift == 32 ? GET_MSB_32(src)>>23 : 0);
		FLAG_N = NFLAG_CLEAR;
		FLAG_Z = ZFLAG_SET;
		FLAG_V = VFLAG_CLEAR;
		return CYC;
	}

	FLAG_C = CFLAG_CLEAR;
	FLAG_N = NFLAG_32(src);
	FLAG_Z = src;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_lsr_16_ai(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_AI_16();
	uint src = m68ki_read_16(ea);
	uint res = src >> 1;

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_CLEAR;
	FLAG_Z = res;
	FLAG_C = FLAG_X = src << 8;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_lsr_16_pi(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_PI_16();
	uint src = m68ki_read_16(ea);
	uint res = src >> 1;

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_CLEAR;
	FLAG_Z = res;
	FLAG_C = FLAG_X = src << 8;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_lsr_16_pd(void)
{
	enum { CYC = 14 };
	uint ea = EA_AY_PD_16();
	uint src = m68ki_read_16(ea);
	uint res = src >> 1;

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_CLEAR;
	FLAG_Z = res;
	FLAG_C = FLAG_X = src << 8;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_lsr_16_di(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_DI_16();
	uint src = m68ki_read_16(ea);
	uint res = src >> 1;

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_CLEAR;
	FLAG_Z = res;
	FLAG_C = FLAG_X = src << 8;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_lsr_16_ix(void)
{
	enum { CYC = 18 };
	uint ea = EA_AY_IX_16();
	uint src = m68ki_read_16(ea);
	uint res = src >> 1;

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_CLEAR;
	FLAG_Z = res;
	FLAG_C = FLAG_X = src << 8;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_lsr_16_aw(void)
{
	enum { CYC = 16 };
	uint ea = EA_AW_16();
	uint src = m68ki_read_16(ea);
	uint res = src >> 1;

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_CLEAR;
	FLAG_Z = res;
	FLAG_C = FLAG_X = src << 8;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_lsr_16_al(void)
{
	enum { CYC = 20 };
	uint ea = EA_AL_16();
	uint src = m68ki_read_16(ea);
	uint res = src >> 1;

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_CLEAR;
	FLAG_Z = res;
	FLAG_C = FLAG_X = src << 8;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_lsl_8_s(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = MASK_OUT_ABOVE_8(*r_dst);
	uint res = MASK_OUT_ABOVE_8(src << shift);

	if(shift != 0 && CPU_TYPE_IS_010_LESS(CPU_TYPE))
		USE_CYCLES(shift<<CYC_SHIFT);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_X = FLAG_C = src << shift;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_lsl_16_s(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = MASK_OUT_ABOVE_16(*r_dst);
	uint res = MASK_OUT_ABOVE_16(src << shift);

	if(shift != 0 && CPU_TYPE_IS_010_LESS(CPU_TYPE))
		USE_CYCLES(shift<<CYC_SHIFT);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_X = FLAG_C = src >> (8-shift);
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_lsl_32_s(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = *r_dst;
	uint res = MASK_OUT_ABOVE_32(src << shift);

	if(shift != 0 && CPU_TYPE_IS_010_LESS(CPU_TYPE))
		USE_CYCLES(shift<<CYC_SHIFT);

	*r_dst = res;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_X = FLAG_C = src >> (24-shift);
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_lsl_8_r(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint shift = DX & 0x3f;
	uint src = MASK_OUT_ABOVE_8(*r_dst);
	uint res = MASK_OUT_ABOVE_8(src << shift);

	if(shift != 0)
	{
		if (CPU_TYPE_IS_010_LESS(CPU_TYPE))
			USE_CYCLES(shift<<CYC_SHIFT);

		if(shift <= 8)
		{
			*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;
			FLAG_X = FLAG_C = src << shift;
			FLAG_N = NFLAG_8(res);
			FLAG_Z = res;
			FLAG_V = VFLAG_CLEAR;
			return CYC;
		}

		*r_dst &= 0xffffff00;
		FLAG_X = XFLAG_CLEAR;
		FLAG_C = CFLAG_CLEAR;
		FLAG_N = NFLAG_CLEAR;
		FLAG_Z = ZFLAG_SET;
		FLAG_V = VFLAG_CLEAR;
		return CYC;
	}

	FLAG_C = CFLAG_CLEAR;
	FLAG_N = NFLAG_8(src);
	FLAG_Z = src;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_lsl_16_r(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint shift = DX & 0x3f;
	uint src = MASK_OUT_ABOVE_16(*r_dst);
	uint res = MASK_OUT_ABOVE_16(src << shift);

	if(shift != 0)
	{
		if (CPU_TYPE_IS_010_LESS(CPU_TYPE))
			USE_CYCLES(shift<<CYC_SHIFT);

		if(shift <= 16)
		{
			*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
			FLAG_X = FLAG_C = (src << shift) >> 8;
			FLAG_N = NFLAG_16(res);
			FLAG_Z = res;
			FLAG_V = VFLAG_CLEAR;
			return CYC;
		}

		*r_dst &= 0xffff0000;
		FLAG_X = XFLAG_CLEAR;
		FLAG_C = CFLAG_CLEAR;
		FLAG_N = NFLAG_CLEAR;
		FLAG_Z = ZFLAG_SET;
		FLAG_V = VFLAG_CLEAR;
		return CYC;
	}

	FLAG_C = CFLAG_CLEAR;
	FLAG_N = NFLAG_16(src);
	FLAG_Z = src;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_lsl_32_r(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DY;
	uint shift = DX & 0x3f;
	uint src = *r_dst;
	uint res = MASK_OUT_ABOVE_32(src << shift);

	if(shift != 0)
	{
		if (CPU_TYPE_IS_010_LESS(CPU_TYPE))
				USE_CYCLES(shift<<CYC_SHIFT);

		if(shift < 32)
		{
			*r_dst = res;
			FLAG_X = FLAG_C = (src >> (32 - shift)) << 8;
			FLAG_N = NFLAG_32(res);
			FLAG_Z = res;
			FLAG_V = VFLAG_CLEAR;
			return CYC;
		}

		*r_dst = 0;
		FLAG_X = FLAG_C = ((shift == 32 ? src & 1 : 0))<<8;
		FLAG_N = NFLAG_CLEAR;
		FLAG_Z = ZFLAG_SET;
		FLAG_V = VFLAG_CLEAR;
		return CYC;
	}

	FLAG_C = CFLAG_CLEAR;
	FLAG_N = NFLAG_32(src);
	FLAG_Z = src;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_lsl_16_ai(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_AI_16();
	uint src = m68ki_read_16(ea);
	uint res = MASK_OUT_ABOVE_16(src << 1);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_X = FLAG_C = src >> 7;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_lsl_16_pi(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_PI_16();
	uint src = m68ki_read_16(ea);
	uint res = MASK_OUT_ABOVE_16(src << 1);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_X = FLAG_C = src >> 7;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_lsl_16_pd(void)
{
	enum { CYC = 14 };
	uint ea = EA_AY_PD_16();
	uint src = m68ki_read_16(ea);
	uint res = MASK_OUT_ABOVE_16(src << 1);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_X = FLAG_C = src >> 7;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_lsl_16_di(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_DI_16();
	uint src = m68ki_read_16(ea);
	uint res = MASK_OUT_ABOVE_16(src << 1);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_X = FLAG_C = src >> 7;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_lsl_16_ix(void)
{
	enum { CYC = 18 };
	uint ea = EA_AY_IX_16();
	uint src = m68ki_read_16(ea);
	uint res = MASK_OUT_ABOVE_16(src << 1);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_X = FLAG_C = src >> 7;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_lsl_16_aw(void)
{
	enum { CYC = 16 };
	uint ea = EA_AW_16();
	uint src = m68ki_read_16(ea);
	uint res = MASK_OUT_ABOVE_16(src << 1);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_X = FLAG_C = src >> 7;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_lsl_16_al(void)
{
	enum { CYC = 20 };
	uint ea = EA_AL_16();
	uint src = m68ki_read_16(ea);
	uint res = MASK_OUT_ABOVE_16(src << 1);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_X = FLAG_C = src >> 7;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_move_8_d_d(void)
{
	enum { CYC = 4 };
	uint res = MASK_OUT_ABOVE_8(DY);
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_d_ai(void)
{
	enum { CYC = 8 };
	uint res = OPER_AY_AI_8();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_d_pi(void)
{
	enum { CYC = 8 };
	uint res = OPER_AY_PI_8();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_d_pi7(void)
{
	enum { CYC = 8 };
	uint res = OPER_A7_PI_8();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_d_pd(void)
{
	enum { CYC = 10 };
	uint res = OPER_AY_PD_8();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_d_pd7(void)
{
	enum { CYC = 10 };
	uint res = OPER_A7_PD_8();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_d_di(void)
{
	enum { CYC = 12 };
	uint res = OPER_AY_DI_8();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_d_ix(void)
{
	enum { CYC = 14 };
	uint res = OPER_AY_IX_8();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_d_aw(void)
{
	enum { CYC = 12 };
	uint res = OPER_AW_8();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_d_al(void)
{
	enum { CYC = 16 };
	uint res = OPER_AL_8();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_d_pcdi(void)
{
	enum { CYC = 12 };
	uint res = OPER_PCDI_8();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_d_pcix(void)
{
	enum { CYC = 14 };
	uint res = OPER_PCIX_8();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_d_i(void)
{
	enum { CYC = 8 };
	uint res = OPER_I_8();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_ai_d(void)
{
	enum { CYC = 8 };
	uint res = MASK_OUT_ABOVE_8(DY);
	uint ea = EA_AX_AI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_ai_ai(void)
{
	enum { CYC = 12 };
	uint res = OPER_AY_AI_8();
	uint ea = EA_AX_AI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_ai_pi(void)
{
	enum { CYC = 12 };
	uint res = OPER_AY_PI_8();
	uint ea = EA_AX_AI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_ai_pi7(void)
{
	enum { CYC = 12 };
	uint res = OPER_A7_PI_8();
	uint ea = EA_AX_AI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_ai_pd(void)
{
	enum { CYC = 14 };
	uint res = OPER_AY_PD_8();
	uint ea = EA_AX_AI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_ai_pd7(void)
{
	enum { CYC = 14 };
	uint res = OPER_A7_PD_8();
	uint ea = EA_AX_AI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_ai_di(void)
{
	enum { CYC = 16 };
	uint res = OPER_AY_DI_8();
	uint ea = EA_AX_AI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_ai_ix(void)
{
	enum { CYC = 18 };
	uint res = OPER_AY_IX_8();
	uint ea = EA_AX_AI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_ai_aw(void)
{
	enum { CYC = 16 };
	uint res = OPER_AW_8();
	uint ea = EA_AX_AI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_ai_al(void)
{
	enum { CYC = 20 };
	uint res = OPER_AL_8();
	uint ea = EA_AX_AI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_ai_pcdi(void)
{
	enum { CYC = 16 };
	uint res = OPER_PCDI_8();
	uint ea = EA_AX_AI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_ai_pcix(void)
{
	enum { CYC = 18 };
	uint res = OPER_PCIX_8();
	uint ea = EA_AX_AI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_ai_i(void)
{
	enum { CYC = 12 };
	uint res = OPER_I_8();
	uint ea = EA_AX_AI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pi_d(void)
{
	enum { CYC = 8 };
	uint res = MASK_OUT_ABOVE_8(DY);
	uint ea = EA_AX_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pi_ai(void)
{
	enum { CYC = 12 };
	uint res = OPER_AY_AI_8();
	uint ea = EA_AX_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pi_pi(void)
{
	enum { CYC = 12 };
	uint res = OPER_AY_PI_8();
	uint ea = EA_AX_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pi_pi7(void)
{
	enum { CYC = 12 };
	uint res = OPER_A7_PI_8();
	uint ea = EA_AX_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pi_pd(void)
{
	enum { CYC = 14 };
	uint res = OPER_AY_PD_8();
	uint ea = EA_AX_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pi_pd7(void)
{
	enum { CYC = 14 };
	uint res = OPER_A7_PD_8();
	uint ea = EA_AX_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pi_di(void)
{
	enum { CYC = 16 };
	uint res = OPER_AY_DI_8();
	uint ea = EA_AX_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pi_ix(void)
{
	enum { CYC = 18 };
	uint res = OPER_AY_IX_8();
	uint ea = EA_AX_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pi_aw(void)
{
	enum { CYC = 16 };
	uint res = OPER_AW_8();
	uint ea = EA_AX_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pi_al(void)
{
	enum { CYC = 20 };
	uint res = OPER_AL_8();
	uint ea = EA_AX_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pi_pcdi(void)
{
	enum { CYC = 16 };
	uint res = OPER_PCDI_8();
	uint ea = EA_AX_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pi_pcix(void)
{
	enum { CYC = 18 };
	uint res = OPER_PCIX_8();
	uint ea = EA_AX_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pi_i(void)
{
	enum { CYC = 12 };
	uint res = OPER_I_8();
	uint ea = EA_AX_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pi7_d(void)
{
	enum { CYC = 8 };
	uint res = MASK_OUT_ABOVE_8(DY);
	uint ea = EA_A7_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pi7_ai(void)
{
	enum { CYC = 12 };
	uint res = OPER_AY_AI_8();
	uint ea = EA_A7_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pi7_pi(void)
{
	enum { CYC = 12 };
	uint res = OPER_AY_PI_8();
	uint ea = EA_A7_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pi7_pi7(void)
{
	enum { CYC = 12 };
	uint res = OPER_A7_PI_8();
	uint ea = EA_A7_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pi7_pd(void)
{
	enum { CYC = 14 };
	uint res = OPER_AY_PD_8();
	uint ea = EA_A7_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pi7_pd7(void)
{
	enum { CYC = 14 };
	uint res = OPER_A7_PD_8();
	uint ea = EA_A7_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pi7_di(void)
{
	enum { CYC = 16 };
	uint res = OPER_AY_DI_8();
	uint ea = EA_A7_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pi7_ix(void)
{
	enum { CYC = 18 };
	uint res = OPER_AY_IX_8();
	uint ea = EA_A7_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pi7_aw(void)
{
	enum { CYC = 16 };
	uint res = OPER_AW_8();
	uint ea = EA_A7_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pi7_al(void)
{
	enum { CYC = 20 };
	uint res = OPER_AL_8();
	uint ea = EA_A7_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pi7_pcdi(void)
{
	enum { CYC = 16 };
	uint res = OPER_PCDI_8();
	uint ea = EA_A7_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pi7_pcix(void)
{
	enum { CYC = 18 };
	uint res = OPER_PCIX_8();
	uint ea = EA_A7_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pi7_i(void)
{
	enum { CYC = 12 };
	uint res = OPER_I_8();
	uint ea = EA_A7_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pd_d(void)
{
	enum { CYC = 8 };
	uint res = MASK_OUT_ABOVE_8(DY);
	uint ea = EA_AX_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pd_ai(void)
{
	enum { CYC = 12 };
	uint res = OPER_AY_AI_8();
	uint ea = EA_AX_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pd_pi(void)
{
	enum { CYC = 12 };
	uint res = OPER_AY_PI_8();
	uint ea = EA_AX_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pd_pi7(void)
{
	enum { CYC = 12 };
	uint res = OPER_A7_PI_8();
	uint ea = EA_AX_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pd_pd(void)
{
	enum { CYC = 14 };
	uint res = OPER_AY_PD_8();
	uint ea = EA_AX_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pd_pd7(void)
{
	enum { CYC = 14 };
	uint res = OPER_A7_PD_8();
	uint ea = EA_AX_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pd_di(void)
{
	enum { CYC = 16 };
	uint res = OPER_AY_DI_8();
	uint ea = EA_AX_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pd_ix(void)
{
	enum { CYC = 18 };
	uint res = OPER_AY_IX_8();
	uint ea = EA_AX_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pd_aw(void)
{
	enum { CYC = 16 };
	uint res = OPER_AW_8();
	uint ea = EA_AX_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pd_al(void)
{
	enum { CYC = 20 };
	uint res = OPER_AL_8();
	uint ea = EA_AX_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pd_pcdi(void)
{
	enum { CYC = 16 };
	uint res = OPER_PCDI_8();
	uint ea = EA_AX_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pd_pcix(void)
{
	enum { CYC = 18 };
	uint res = OPER_PCIX_8();
	uint ea = EA_AX_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pd_i(void)
{
	enum { CYC = 12 };
	uint res = OPER_I_8();
	uint ea = EA_AX_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pd7_d(void)
{
	enum { CYC = 8 };
	uint res = MASK_OUT_ABOVE_8(DY);
	uint ea = EA_A7_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pd7_ai(void)
{
	enum { CYC = 12 };
	uint res = OPER_AY_AI_8();
	uint ea = EA_A7_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pd7_pi(void)
{
	enum { CYC = 12 };
	uint res = OPER_AY_PI_8();
	uint ea = EA_A7_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pd7_pi7(void)
{
	enum { CYC = 12 };
	uint res = OPER_A7_PI_8();
	uint ea = EA_A7_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pd7_pd(void)
{
	enum { CYC = 14 };
	uint res = OPER_AY_PD_8();
	uint ea = EA_A7_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pd7_pd7(void)
{
	enum { CYC = 14 };
	uint res = OPER_A7_PD_8();
	uint ea = EA_A7_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pd7_di(void)
{
	enum { CYC = 16 };
	uint res = OPER_AY_DI_8();
	uint ea = EA_A7_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pd7_ix(void)
{
	enum { CYC = 18 };
	uint res = OPER_AY_IX_8();
	uint ea = EA_A7_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pd7_aw(void)
{
	enum { CYC = 16 };
	uint res = OPER_AW_8();
	uint ea = EA_A7_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pd7_al(void)
{
	enum { CYC = 20 };
	uint res = OPER_AL_8();
	uint ea = EA_A7_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pd7_pcdi(void)
{
	enum { CYC = 16 };
	uint res = OPER_PCDI_8();
	uint ea = EA_A7_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pd7_pcix(void)
{
	enum { CYC = 18 };
	uint res = OPER_PCIX_8();
	uint ea = EA_A7_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_pd7_i(void)
{
	enum { CYC = 12 };
	uint res = OPER_I_8();
	uint ea = EA_A7_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_di_d(void)
{
	enum { CYC = 12 };
	uint res = MASK_OUT_ABOVE_8(DY);
	uint ea = EA_AX_DI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_di_ai(void)
{
	enum { CYC = 16 };
	uint res = OPER_AY_AI_8();
	uint ea = EA_AX_DI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_di_pi(void)
{
	enum { CYC = 16 };
	uint res = OPER_AY_PI_8();
	uint ea = EA_AX_DI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_di_pi7(void)
{
	enum { CYC = 16 };
	uint res = OPER_A7_PI_8();
	uint ea = EA_AX_DI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_di_pd(void)
{
	enum { CYC = 18 };
	uint res = OPER_AY_PD_8();
	uint ea = EA_AX_DI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_di_pd7(void)
{
	enum { CYC = 18 };
	uint res = OPER_A7_PD_8();
	uint ea = EA_AX_DI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_di_di(void)
{
	enum { CYC = 20 };
	uint res = OPER_AY_DI_8();
	uint ea = EA_AX_DI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_di_ix(void)
{
	enum { CYC = 22 };
	uint res = OPER_AY_IX_8();
	uint ea = EA_AX_DI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_di_aw(void)
{
	enum { CYC = 20 };
	uint res = OPER_AW_8();
	uint ea = EA_AX_DI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_di_al(void)
{
	enum { CYC = 24 };
	uint res = OPER_AL_8();
	uint ea = EA_AX_DI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_di_pcdi(void)
{
	enum { CYC = 20 };
	uint res = OPER_PCDI_8();
	uint ea = EA_AX_DI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_di_pcix(void)
{
	enum { CYC = 22 };
	uint res = OPER_PCIX_8();
	uint ea = EA_AX_DI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_di_i(void)
{
	enum { CYC = 16 };
	uint res = OPER_I_8();
	uint ea = EA_AX_DI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_ix_d(void)
{
	enum { CYC = 14 };
	uint res = MASK_OUT_ABOVE_8(DY);
	uint ea = EA_AX_IX_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_ix_ai(void)
{
	enum { CYC = 18 };
	uint res = OPER_AY_AI_8();
	uint ea = EA_AX_IX_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_ix_pi(void)
{
	enum { CYC = 18 };
	uint res = OPER_AY_PI_8();
	uint ea = EA_AX_IX_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_ix_pi7(void)
{
	enum { CYC = 18 };
	uint res = OPER_A7_PI_8();
	uint ea = EA_AX_IX_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_ix_pd(void)
{
	enum { CYC = 20 };
	uint res = OPER_AY_PD_8();
	uint ea = EA_AX_IX_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_ix_pd7(void)
{
	enum { CYC = 20 };
	uint res = OPER_A7_PD_8();
	uint ea = EA_AX_IX_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_ix_di(void)
{
	enum { CYC = 22 };
	uint res = OPER_AY_DI_8();
	uint ea = EA_AX_IX_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_ix_ix(void)
{
	enum { CYC = 24 };
	uint res = OPER_AY_IX_8();
	uint ea = EA_AX_IX_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_ix_aw(void)
{
	enum { CYC = 22 };
	uint res = OPER_AW_8();
	uint ea = EA_AX_IX_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_ix_al(void)
{
	enum { CYC = 26 };
	uint res = OPER_AL_8();
	uint ea = EA_AX_IX_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_ix_pcdi(void)
{
	enum { CYC = 22 };
	uint res = OPER_PCDI_8();
	uint ea = EA_AX_IX_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_ix_pcix(void)
{
	enum { CYC = 24 };
	uint res = OPER_PCIX_8();
	uint ea = EA_AX_IX_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_ix_i(void)
{
	enum { CYC = 18 };
	uint res = OPER_I_8();
	uint ea = EA_AX_IX_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_aw_d(void)
{
	enum { CYC = 12 };
	uint res = MASK_OUT_ABOVE_8(DY);
	uint ea = EA_AW_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_aw_ai(void)
{
	enum { CYC = 16 };
	uint res = OPER_AY_AI_8();
	uint ea = EA_AW_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_aw_pi(void)
{
	enum { CYC = 16 };
	uint res = OPER_AY_PI_8();
	uint ea = EA_AW_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_aw_pi7(void)
{
	enum { CYC = 16 };
	uint res = OPER_A7_PI_8();
	uint ea = EA_AW_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_aw_pd(void)
{
	enum { CYC = 18 };
	uint res = OPER_AY_PD_8();
	uint ea = EA_AW_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_aw_pd7(void)
{
	enum { CYC = 18 };
	uint res = OPER_A7_PD_8();
	uint ea = EA_AW_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_aw_di(void)
{
	enum { CYC = 20 };
	uint res = OPER_AY_DI_8();
	uint ea = EA_AW_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_aw_ix(void)
{
	enum { CYC = 22 };
	uint res = OPER_AY_IX_8();
	uint ea = EA_AW_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_aw_aw(void)
{
	enum { CYC = 20 };
	uint res = OPER_AW_8();
	uint ea = EA_AW_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_aw_al(void)
{
	enum { CYC = 24 };
	uint res = OPER_AL_8();
	uint ea = EA_AW_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_aw_pcdi(void)
{
	enum { CYC = 20 };
	uint res = OPER_PCDI_8();
	uint ea = EA_AW_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_aw_pcix(void)
{
	enum { CYC = 22 };
	uint res = OPER_PCIX_8();
	uint ea = EA_AW_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_aw_i(void)
{
	enum { CYC = 16 };
	uint res = OPER_I_8();
	uint ea = EA_AW_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_al_d(void)
{
	enum { CYC = 16 };
	uint res = MASK_OUT_ABOVE_8(DY);
	uint ea = EA_AL_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_al_ai(void)
{
	enum { CYC = 20 };
	uint res = OPER_AY_AI_8();
	uint ea = EA_AL_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_al_pi(void)
{
	enum { CYC = 20 };
	uint res = OPER_AY_PI_8();
	uint ea = EA_AL_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_al_pi7(void)
{
	enum { CYC = 20 };
	uint res = OPER_A7_PI_8();
	uint ea = EA_AL_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_al_pd(void)
{
	enum { CYC = 22 };
	uint res = OPER_AY_PD_8();
	uint ea = EA_AL_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_al_pd7(void)
{
	enum { CYC = 22 };
	uint res = OPER_A7_PD_8();
	uint ea = EA_AL_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_al_di(void)
{
	enum { CYC = 24 };
	uint res = OPER_AY_DI_8();
	uint ea = EA_AL_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_al_ix(void)
{
	enum { CYC = 26 };
	uint res = OPER_AY_IX_8();
	uint ea = EA_AL_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_al_aw(void)
{
	enum { CYC = 24 };
	uint res = OPER_AW_8();
	uint ea = EA_AL_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_al_al(void)
{
	enum { CYC = 28 };
	uint res = OPER_AL_8();
	uint ea = EA_AL_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_al_pcdi(void)
{
	enum { CYC = 24 };
	uint res = OPER_PCDI_8();
	uint ea = EA_AL_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_al_pcix(void)
{
	enum { CYC = 26 };
	uint res = OPER_PCIX_8();
	uint ea = EA_AL_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_8_al_i(void)
{
	enum { CYC = 20 };
	uint res = OPER_I_8();
	uint ea = EA_AL_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_d_d(void)
{
	enum { CYC = 4 };
	uint res = MASK_OUT_ABOVE_16(DY);
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_d_a(void)
{
	enum { CYC = 4 };
	uint res = MASK_OUT_ABOVE_16(AY);
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_d_ai(void)
{
	enum { CYC = 8 };
	uint res = OPER_AY_AI_16();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_d_pi(void)
{
	enum { CYC = 8 };
	uint res = OPER_AY_PI_16();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_d_pd(void)
{
	enum { CYC = 10 };
	uint res = OPER_AY_PD_16();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_d_di(void)
{
	enum { CYC = 12 };
	uint res = OPER_AY_DI_16();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_d_ix(void)
{
	enum { CYC = 14 };
	uint res = OPER_AY_IX_16();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_d_aw(void)
{
	enum { CYC = 12 };
	uint res = OPER_AW_16();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_d_al(void)
{
	enum { CYC = 16 };
	uint res = OPER_AL_16();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_d_pcdi(void)
{
	enum { CYC = 12 };
	uint res = OPER_PCDI_16();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_d_pcix(void)
{
	enum { CYC = 14 };
	uint res = OPER_PCIX_16();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_d_i(void)
{
	enum { CYC = 8 };
	uint res = OPER_I_16();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_ai_d(void)
{
	enum { CYC = 8 };
	uint res = MASK_OUT_ABOVE_16(DY);
	uint ea = EA_AX_AI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_ai_a(void)
{
	enum { CYC = 8 };
	uint res = MASK_OUT_ABOVE_16(AY);
	uint ea = EA_AX_AI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_ai_ai(void)
{
	enum { CYC = 12 };
	uint res = OPER_AY_AI_16();
	uint ea = EA_AX_AI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_ai_pi(void)
{
	enum { CYC = 12 };
	uint res = OPER_AY_PI_16();
	uint ea = EA_AX_AI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_ai_pd(void)
{
	enum { CYC = 14 };
	uint res = OPER_AY_PD_16();
	uint ea = EA_AX_AI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_ai_di(void)
{
	enum { CYC = 16 };
	uint res = OPER_AY_DI_16();
	uint ea = EA_AX_AI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_ai_ix(void)
{
	enum { CYC = 18 };
	uint res = OPER_AY_IX_16();
	uint ea = EA_AX_AI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_ai_aw(void)
{
	enum { CYC = 16 };
	uint res = OPER_AW_16();
	uint ea = EA_AX_AI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_ai_al(void)
{
	enum { CYC = 20 };
	uint res = OPER_AL_16();
	uint ea = EA_AX_AI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_ai_pcdi(void)
{
	enum { CYC = 16 };
	uint res = OPER_PCDI_16();
	uint ea = EA_AX_AI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_ai_pcix(void)
{
	enum { CYC = 18 };
	uint res = OPER_PCIX_16();
	uint ea = EA_AX_AI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_ai_i(void)
{
	enum { CYC = 12 };
	uint res = OPER_I_16();
	uint ea = EA_AX_AI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_pi_d(void)
{
	enum { CYC = 8 };
	uint res = MASK_OUT_ABOVE_16(DY);
	uint ea = EA_AX_PI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_pi_a(void)
{
	enum { CYC = 8 };
	uint res = MASK_OUT_ABOVE_16(AY);
	uint ea = EA_AX_PI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_pi_ai(void)
{
	enum { CYC = 12 };
	uint res = OPER_AY_AI_16();
	uint ea = EA_AX_PI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_pi_pi(void)
{
	enum { CYC = 12 };
	uint res = OPER_AY_PI_16();
	uint ea = EA_AX_PI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_pi_pd(void)
{
	enum { CYC = 14 };
	uint res = OPER_AY_PD_16();
	uint ea = EA_AX_PI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_pi_di(void)
{
	enum { CYC = 16 };
	uint res = OPER_AY_DI_16();
	uint ea = EA_AX_PI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_pi_ix(void)
{
	enum { CYC = 18 };
	uint res = OPER_AY_IX_16();
	uint ea = EA_AX_PI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_pi_aw(void)
{
	enum { CYC = 16 };
	uint res = OPER_AW_16();
	uint ea = EA_AX_PI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_pi_al(void)
{
	enum { CYC = 20 };
	uint res = OPER_AL_16();
	uint ea = EA_AX_PI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_pi_pcdi(void)
{
	enum { CYC = 16 };
	uint res = OPER_PCDI_16();
	uint ea = EA_AX_PI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_pi_pcix(void)
{
	enum { CYC = 18 };
	uint res = OPER_PCIX_16();
	uint ea = EA_AX_PI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_pi_i(void)
{
	enum { CYC = 12 };
	uint res = OPER_I_16();
	uint ea = EA_AX_PI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_pd_d(void)
{
	enum { CYC = 8 };
	uint res = MASK_OUT_ABOVE_16(DY);
	uint ea = EA_AX_PD_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_pd_a(void)
{
	enum { CYC = 8 };
	uint res = MASK_OUT_ABOVE_16(AY);
	uint ea = EA_AX_PD_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_pd_ai(void)
{
	enum { CYC = 12 };
	uint res = OPER_AY_AI_16();
	uint ea = EA_AX_PD_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_pd_pi(void)
{
	enum { CYC = 12 };
	uint res = OPER_AY_PI_16();
	uint ea = EA_AX_PD_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_pd_pd(void)
{
	enum { CYC = 14 };
	uint res = OPER_AY_PD_16();
	uint ea = EA_AX_PD_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_pd_di(void)
{
	enum { CYC = 16 };
	uint res = OPER_AY_DI_16();
	uint ea = EA_AX_PD_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_pd_ix(void)
{
	enum { CYC = 18 };
	uint res = OPER_AY_IX_16();
	uint ea = EA_AX_PD_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_pd_aw(void)
{
	enum { CYC = 16 };
	uint res = OPER_AW_16();
	uint ea = EA_AX_PD_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_pd_al(void)
{
	enum { CYC = 20 };
	uint res = OPER_AL_16();
	uint ea = EA_AX_PD_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_pd_pcdi(void)
{
	enum { CYC = 16 };
	uint res = OPER_PCDI_16();
	uint ea = EA_AX_PD_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_pd_pcix(void)
{
	enum { CYC = 18 };
	uint res = OPER_PCIX_16();
	uint ea = EA_AX_PD_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_pd_i(void)
{
	enum { CYC = 12 };
	uint res = OPER_I_16();
	uint ea = EA_AX_PD_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_di_d(void)
{
	enum { CYC = 12 };
	uint res = MASK_OUT_ABOVE_16(DY);
	uint ea = EA_AX_DI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_di_a(void)
{
	enum { CYC = 12 };
	uint res = MASK_OUT_ABOVE_16(AY);
	uint ea = EA_AX_DI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_di_ai(void)
{
	enum { CYC = 16 };
	uint res = OPER_AY_AI_16();
	uint ea = EA_AX_DI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_di_pi(void)
{
	enum { CYC = 16 };
	uint res = OPER_AY_PI_16();
	uint ea = EA_AX_DI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_di_pd(void)
{
	enum { CYC = 18 };
	uint res = OPER_AY_PD_16();
	uint ea = EA_AX_DI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_di_di(void)
{
	enum { CYC = 20 };
	uint res = OPER_AY_DI_16();
	uint ea = EA_AX_DI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_di_ix(void)
{
	enum { CYC = 22 };
	uint res = OPER_AY_IX_16();
	uint ea = EA_AX_DI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_di_aw(void)
{
	enum { CYC = 20 };
	uint res = OPER_AW_16();
	uint ea = EA_AX_DI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_di_al(void)
{
	enum { CYC = 24 };
	uint res = OPER_AL_16();
	uint ea = EA_AX_DI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_di_pcdi(void)
{
	enum { CYC = 20 };
	uint res = OPER_PCDI_16();
	uint ea = EA_AX_DI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_di_pcix(void)
{
	enum { CYC = 22 };
	uint res = OPER_PCIX_16();
	uint ea = EA_AX_DI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_di_i(void)
{
	enum { CYC = 16 };
	uint res = OPER_I_16();
	uint ea = EA_AX_DI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_ix_d(void)
{
	enum { CYC = 14 };
	uint res = MASK_OUT_ABOVE_16(DY);
	uint ea = EA_AX_IX_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_ix_a(void)
{
	enum { CYC = 14 };
	uint res = MASK_OUT_ABOVE_16(AY);
	uint ea = EA_AX_IX_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_ix_ai(void)
{
	enum { CYC = 18 };
	uint res = OPER_AY_AI_16();
	uint ea = EA_AX_IX_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_ix_pi(void)
{
	enum { CYC = 18 };
	uint res = OPER_AY_PI_16();
	uint ea = EA_AX_IX_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_ix_pd(void)
{
	enum { CYC = 20 };
	uint res = OPER_AY_PD_16();
	uint ea = EA_AX_IX_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_ix_di(void)
{
	enum { CYC = 22 };
	uint res = OPER_AY_DI_16();
	uint ea = EA_AX_IX_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_ix_ix(void)
{
	enum { CYC = 24 };
	uint res = OPER_AY_IX_16();
	uint ea = EA_AX_IX_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_ix_aw(void)
{
	enum { CYC = 22 };
	uint res = OPER_AW_16();
	uint ea = EA_AX_IX_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_ix_al(void)
{
	enum { CYC = 26 };
	uint res = OPER_AL_16();
	uint ea = EA_AX_IX_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_ix_pcdi(void)
{
	enum { CYC = 22 };
	uint res = OPER_PCDI_16();
	uint ea = EA_AX_IX_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_ix_pcix(void)
{
	enum { CYC = 24 };
	uint res = OPER_PCIX_16();
	uint ea = EA_AX_IX_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_ix_i(void)
{
	enum { CYC = 18 };
	uint res = OPER_I_16();
	uint ea = EA_AX_IX_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_aw_d(void)
{
	enum { CYC = 12 };
	uint res = MASK_OUT_ABOVE_16(DY);
	uint ea = EA_AW_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_aw_a(void)
{
	enum { CYC = 12 };
	uint res = MASK_OUT_ABOVE_16(AY);
	uint ea = EA_AW_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_aw_ai(void)
{
	enum { CYC = 16 };
	uint res = OPER_AY_AI_16();
	uint ea = EA_AW_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_aw_pi(void)
{
	enum { CYC = 16 };
	uint res = OPER_AY_PI_16();
	uint ea = EA_AW_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_aw_pd(void)
{
	enum { CYC = 18 };
	uint res = OPER_AY_PD_16();
	uint ea = EA_AW_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_aw_di(void)
{
	enum { CYC = 20 };
	uint res = OPER_AY_DI_16();
	uint ea = EA_AW_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_aw_ix(void)
{
	enum { CYC = 22 };
	uint res = OPER_AY_IX_16();
	uint ea = EA_AW_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_aw_aw(void)
{
	enum { CYC = 20 };
	uint res = OPER_AW_16();
	uint ea = EA_AW_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_aw_al(void)
{
	enum { CYC = 24 };
	uint res = OPER_AL_16();
	uint ea = EA_AW_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_aw_pcdi(void)
{
	enum { CYC = 20 };
	uint res = OPER_PCDI_16();
	uint ea = EA_AW_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_aw_pcix(void)
{
	enum { CYC = 22 };
	uint res = OPER_PCIX_16();
	uint ea = EA_AW_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_aw_i(void)
{
	enum { CYC = 16 };
	uint res = OPER_I_16();
	uint ea = EA_AW_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_al_d(void)
{
	enum { CYC = 16 };
	uint res = MASK_OUT_ABOVE_16(DY);
	uint ea = EA_AL_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_al_a(void)
{
	enum { CYC = 16 };
	uint res = MASK_OUT_ABOVE_16(AY);
	uint ea = EA_AL_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_al_ai(void)
{
	enum { CYC = 20 };
	uint res = OPER_AY_AI_16();
	uint ea = EA_AL_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_al_pi(void)
{
	enum { CYC = 20 };
	uint res = OPER_AY_PI_16();
	uint ea = EA_AL_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_al_pd(void)
{
	enum { CYC = 22 };
	uint res = OPER_AY_PD_16();
	uint ea = EA_AL_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_al_di(void)
{
	enum { CYC = 24 };
	uint res = OPER_AY_DI_16();
	uint ea = EA_AL_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_al_ix(void)
{
	enum { CYC = 26 };
	uint res = OPER_AY_IX_16();
	uint ea = EA_AL_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_al_aw(void)
{
	enum { CYC = 24 };
	uint res = OPER_AW_16();
	uint ea = EA_AL_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_al_al(void)
{
	enum { CYC = 28 };
	uint res = OPER_AL_16();
	uint ea = EA_AL_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_al_pcdi(void)
{
	enum { CYC = 24 };
	uint res = OPER_PCDI_16();
	uint ea = EA_AL_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_al_pcix(void)
{
	enum { CYC = 26 };
	uint res = OPER_PCIX_16();
	uint ea = EA_AL_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_16_al_i(void)
{
	enum { CYC = 20 };
	uint res = OPER_I_16();
	uint ea = EA_AL_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_d_d(void)
{
	enum { CYC = 4 };
	uint res = DY;
	uint* r_dst = &DX;

	*r_dst = res;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_d_a(void)
{
	enum { CYC = 4 };
	uint res = AY;
	uint* r_dst = &DX;

	*r_dst = res;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_d_ai(void)
{
	enum { CYC = 12 };
	uint res = OPER_AY_AI_32();
	uint* r_dst = &DX;

	*r_dst = res;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_d_pi(void)
{
	enum { CYC = 12 };
	uint res = OPER_AY_PI_32();
	uint* r_dst = &DX;

	*r_dst = res;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_d_pd(void)
{
	enum { CYC = 14 };
	uint res = OPER_AY_PD_32();
	uint* r_dst = &DX;

	*r_dst = res;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_d_di(void)
{
	enum { CYC = 16 };
	uint res = OPER_AY_DI_32();
	uint* r_dst = &DX;

	*r_dst = res;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_d_ix(void)
{
	enum { CYC = 18 };
	uint res = OPER_AY_IX_32();
	uint* r_dst = &DX;

	*r_dst = res;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_d_aw(void)
{
	enum { CYC = 16 };
	uint res = OPER_AW_32();
	uint* r_dst = &DX;

	*r_dst = res;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_d_al(void)
{
	enum { CYC = 20 };
	uint res = OPER_AL_32();
	uint* r_dst = &DX;

	*r_dst = res;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_d_pcdi(void)
{
	enum { CYC = 16 };
	uint res = OPER_PCDI_32();
	uint* r_dst = &DX;

	*r_dst = res;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_d_pcix(void)
{
	enum { CYC = 18 };
	uint res = OPER_PCIX_32();
	uint* r_dst = &DX;

	*r_dst = res;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_d_i(void)
{
	enum { CYC = 12 };
	uint res = OPER_I_32();
	uint* r_dst = &DX;

	*r_dst = res;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_ai_d(void)
{
	enum { CYC = 12 };
	uint res = DY;
	uint ea = EA_AX_AI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_ai_a(void)
{
	enum { CYC = 12 };
	uint res = AY;
	uint ea = EA_AX_AI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_ai_ai(void)
{
	enum { CYC = 20 };
	uint res = OPER_AY_AI_32();
	uint ea = EA_AX_AI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_ai_pi(void)
{
	enum { CYC = 20 };
	uint res = OPER_AY_PI_32();
	uint ea = EA_AX_AI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_ai_pd(void)
{
	enum { CYC = 22 };
	uint res = OPER_AY_PD_32();
	uint ea = EA_AX_AI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_ai_di(void)
{
	enum { CYC = 24 };
	uint res = OPER_AY_DI_32();
	uint ea = EA_AX_AI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_ai_ix(void)
{
	enum { CYC = 26 };
	uint res = OPER_AY_IX_32();
	uint ea = EA_AX_AI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_ai_aw(void)
{
	enum { CYC = 24 };
	uint res = OPER_AW_32();
	uint ea = EA_AX_AI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_ai_al(void)
{
	enum { CYC = 28 };
	uint res = OPER_AL_32();
	uint ea = EA_AX_AI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_ai_pcdi(void)
{
	enum { CYC = 24 };
	uint res = OPER_PCDI_32();
	uint ea = EA_AX_AI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_ai_pcix(void)
{
	enum { CYC = 26 };
	uint res = OPER_PCIX_32();
	uint ea = EA_AX_AI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_ai_i(void)
{
	enum { CYC = 20 };
	uint res = OPER_I_32();
	uint ea = EA_AX_AI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_pi_d(void)
{
	enum { CYC = 12 };
	uint res = DY;
	uint ea = EA_AX_PI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_pi_a(void)
{
	enum { CYC = 12 };
	uint res = AY;
	uint ea = EA_AX_PI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_pi_ai(void)
{
	enum { CYC = 20 };
	uint res = OPER_AY_AI_32();
	uint ea = EA_AX_PI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_pi_pi(void)
{
	enum { CYC = 20 };
	uint res = OPER_AY_PI_32();
	uint ea = EA_AX_PI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_pi_pd(void)
{
	enum { CYC = 22 };
	uint res = OPER_AY_PD_32();
	uint ea = EA_AX_PI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_pi_di(void)
{
	enum { CYC = 24 };
	uint res = OPER_AY_DI_32();
	uint ea = EA_AX_PI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_pi_ix(void)
{
	enum { CYC = 26 };
	uint res = OPER_AY_IX_32();
	uint ea = EA_AX_PI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_pi_aw(void)
{
	enum { CYC = 24 };
	uint res = OPER_AW_32();
	uint ea = EA_AX_PI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_pi_al(void)
{
	enum { CYC = 28 };
	uint res = OPER_AL_32();
	uint ea = EA_AX_PI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_pi_pcdi(void)
{
	enum { CYC = 24 };
	uint res = OPER_PCDI_32();
	uint ea = EA_AX_PI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_pi_pcix(void)
{
	enum { CYC = 26 };
	uint res = OPER_PCIX_32();
	uint ea = EA_AX_PI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_pi_i(void)
{
	enum { CYC = 20 };
	uint res = OPER_I_32();
	uint ea = EA_AX_PI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_pd_d(void)
{
	enum { CYC = 12 };
	uint res = DY;

	m68ki_write_32_pd(EA_AX_PD_32(), res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_pd_a(void)
{
	enum { CYC = 12 };
	uint res = AY;

	m68ki_write_32_pd(EA_AX_PD_32(), res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_pd_ai(void)
{
	enum { CYC = 20 };
	uint res = OPER_AY_AI_32();

	m68ki_write_32_pd(EA_AX_PD_32(), res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_pd_pi(void)
{
	enum { CYC = 20 };
	uint res = OPER_AY_PI_32();

	m68ki_write_32_pd(EA_AX_PD_32(), res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_pd_pd(void)
{
	enum { CYC = 22 };
	uint res = OPER_AY_PD_32();

	m68ki_write_32_pd(EA_AX_PD_32(), res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_pd_di(void)
{
	enum { CYC = 24 };
	uint res = OPER_AY_DI_32();

	m68ki_write_32_pd(EA_AX_PD_32(), res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_pd_ix(void)
{
	enum { CYC = 26 };
	uint res = OPER_AY_IX_32();

	m68ki_write_32_pd(EA_AX_PD_32(), res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_pd_aw(void)
{
	enum { CYC = 24 };
	uint res = OPER_AW_32();

	m68ki_write_32_pd(EA_AX_PD_32(), res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_pd_al(void)
{
	enum { CYC = 28 };
	uint res = OPER_AL_32();

	m68ki_write_32_pd(EA_AX_PD_32(), res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_pd_pcdi(void)
{
	enum { CYC = 24 };
	uint res = OPER_PCDI_32();

	m68ki_write_32_pd(EA_AX_PD_32(), res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_pd_pcix(void)
{
	enum { CYC = 26 };
	uint res = OPER_PCIX_32();

	m68ki_write_32_pd(EA_AX_PD_32(), res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_pd_i(void)
{
	enum { CYC = 20 };
	uint res = OPER_I_32();

	m68ki_write_32_pd(EA_AX_PD_32(), res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_di_d(void)
{
	enum { CYC = 16 };
	uint res = DY;
	uint ea = EA_AX_DI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_di_a(void)
{
	enum { CYC = 16 };
	uint res = AY;
	uint ea = EA_AX_DI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_di_ai(void)
{
	enum { CYC = 24 };
	uint res = OPER_AY_AI_32();
	uint ea = EA_AX_DI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_di_pi(void)
{
	enum { CYC = 24 };
	uint res = OPER_AY_PI_32();
	uint ea = EA_AX_DI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_di_pd(void)
{
	enum { CYC = 26 };
	uint res = OPER_AY_PD_32();
	uint ea = EA_AX_DI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_di_di(void)
{
	enum { CYC = 28 };
	uint res = OPER_AY_DI_32();
	uint ea = EA_AX_DI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_di_ix(void)
{
	enum { CYC = 30 };
	uint res = OPER_AY_IX_32();
	uint ea = EA_AX_DI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_di_aw(void)
{
	enum { CYC = 28 };
	uint res = OPER_AW_32();
	uint ea = EA_AX_DI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_di_al(void)
{
	enum { CYC = 32 };
	uint res = OPER_AL_32();
	uint ea = EA_AX_DI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_di_pcdi(void)
{
	enum { CYC = 28 };
	uint res = OPER_PCDI_32();
	uint ea = EA_AX_DI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_di_pcix(void)
{
	enum { CYC = 30 };
	uint res = OPER_PCIX_32();
	uint ea = EA_AX_DI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_di_i(void)
{
	enum { CYC = 24 };
	uint res = OPER_I_32();
	uint ea = EA_AX_DI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_ix_d(void)
{
	enum { CYC = 18 };
	uint res = DY;
	uint ea = EA_AX_IX_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_ix_a(void)
{
	enum { CYC = 18 };
	uint res = AY;
	uint ea = EA_AX_IX_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_ix_ai(void)
{
	enum { CYC = 26 };
	uint res = OPER_AY_AI_32();
	uint ea = EA_AX_IX_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_ix_pi(void)
{
	enum { CYC = 26 };
	uint res = OPER_AY_PI_32();
	uint ea = EA_AX_IX_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_ix_pd(void)
{
	enum { CYC = 28 };
	uint res = OPER_AY_PD_32();
	uint ea = EA_AX_IX_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_ix_di(void)
{
	enum { CYC = 30 };
	uint res = OPER_AY_DI_32();
	uint ea = EA_AX_IX_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_ix_ix(void)
{
	enum { CYC = 32 };
	uint res = OPER_AY_IX_32();
	uint ea = EA_AX_IX_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_ix_aw(void)
{
	enum { CYC = 30 };
	uint res = OPER_AW_32();
	uint ea = EA_AX_IX_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_ix_al(void)
{
	enum { CYC = 34 };
	uint res = OPER_AL_32();
	uint ea = EA_AX_IX_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_ix_pcdi(void)
{
	enum { CYC = 30 };
	uint res = OPER_PCDI_32();
	uint ea = EA_AX_IX_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_ix_pcix(void)
{
	enum { CYC = 32 };
	uint res = OPER_PCIX_32();
	uint ea = EA_AX_IX_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_ix_i(void)
{
	enum { CYC = 26 };
	uint res = OPER_I_32();
	uint ea = EA_AX_IX_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_aw_d(void)
{
	enum { CYC = 16 };
	uint res = DY;
	uint ea = EA_AW_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_aw_a(void)
{
	enum { CYC = 16 };
	uint res = AY;
	uint ea = EA_AW_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_aw_ai(void)
{
	enum { CYC = 24 };
	uint res = OPER_AY_AI_32();
	uint ea = EA_AW_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_aw_pi(void)
{
	enum { CYC = 24 };
	uint res = OPER_AY_PI_32();
	uint ea = EA_AW_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_aw_pd(void)
{
	enum { CYC = 26 };
	uint res = OPER_AY_PD_32();
	uint ea = EA_AW_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_aw_di(void)
{
	enum { CYC = 28 };
	uint res = OPER_AY_DI_32();
	uint ea = EA_AW_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_aw_ix(void)
{
	enum { CYC = 30 };
	uint res = OPER_AY_IX_32();
	uint ea = EA_AW_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_aw_aw(void)
{
	enum { CYC = 28 };
	uint res = OPER_AW_32();
	uint ea = EA_AW_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_aw_al(void)
{
	enum { CYC = 32 };
	uint res = OPER_AL_32();
	uint ea = EA_AW_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_aw_pcdi(void)
{
	enum { CYC = 28 };
	uint res = OPER_PCDI_32();
	uint ea = EA_AW_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_aw_pcix(void)
{
	enum { CYC = 30 };
	uint res = OPER_PCIX_32();
	uint ea = EA_AW_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_aw_i(void)
{
	enum { CYC = 24 };
	uint res = OPER_I_32();
	uint ea = EA_AW_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_al_d(void)
{
	enum { CYC = 20 };
	uint res = DY;
	uint ea = EA_AL_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_al_a(void)
{
	enum { CYC = 20 };
	uint res = AY;
	uint ea = EA_AL_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_al_ai(void)
{
	enum { CYC = 28 };
	uint res = OPER_AY_AI_32();
	uint ea = EA_AL_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_al_pi(void)
{
	enum { CYC = 28 };
	uint res = OPER_AY_PI_32();
	uint ea = EA_AL_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_al_pd(void)
{
	enum { CYC = 30 };
	uint res = OPER_AY_PD_32();
	uint ea = EA_AL_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_al_di(void)
{
	enum { CYC = 32 };
	uint res = OPER_AY_DI_32();
	uint ea = EA_AL_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_al_ix(void)
{
	enum { CYC = 34 };
	uint res = OPER_AY_IX_32();
	uint ea = EA_AL_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_al_aw(void)
{
	enum { CYC = 32 };
	uint res = OPER_AW_32();
	uint ea = EA_AL_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_al_al(void)
{
	enum { CYC = 36 };
	uint res = OPER_AL_32();
	uint ea = EA_AL_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_al_pcdi(void)
{
	enum { CYC = 32 };
	uint res = OPER_PCDI_32();
	uint ea = EA_AL_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_al_pcix(void)
{
	enum { CYC = 34 };
	uint res = OPER_PCIX_32();
	uint ea = EA_AL_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_move_32_al_i(void)
{
	enum { CYC = 28 };
	uint res = OPER_I_32();
	uint ea = EA_AL_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_movea_16_d(void)
{
	enum { CYC = 4 };
	AX = MAKE_INT_16(DY);
	return CYC;
}

static int op_movea_16_a(void)
{
	enum { CYC = 4 };
	AX = MAKE_INT_16(AY);
	return CYC;
}

static int op_movea_16_ai(void)
{
	enum { CYC = 8 };
	AX = MAKE_INT_16(OPER_AY_AI_16());
	return CYC;
}

static int op_movea_16_pi(void)
{
	enum { CYC = 8 };
	AX = MAKE_INT_16(OPER_AY_PI_16());
	return CYC;
}

static int op_movea_16_pd(void)
{
	enum { CYC = 10 };
	AX = MAKE_INT_16(OPER_AY_PD_16());
	return CYC;
}

static int op_movea_16_di(void)
{
	enum { CYC = 12 };
	AX = MAKE_INT_16(OPER_AY_DI_16());
	return CYC;
}

static int op_movea_16_ix(void)
{
	enum { CYC = 14 };
	AX = MAKE_INT_16(OPER_AY_IX_16());
	return CYC;
}

static int op_movea_16_aw(void)
{
	enum { CYC = 12 };
	AX = MAKE_INT_16(OPER_AW_16());
	return CYC;
}

static int op_movea_16_al(void)
{
	enum { CYC = 16 };
	AX = MAKE_INT_16(OPER_AL_16());
	return CYC;
}

static int op_movea_16_pcdi(void)
{
	enum { CYC = 12 };
	AX = MAKE_INT_16(OPER_PCDI_16());
	return CYC;
}

static int op_movea_16_pcix(void)
{
	enum { CYC = 14 };
	AX = MAKE_INT_16(OPER_PCIX_16());
	return CYC;
}

static int op_movea_16_i(void)
{
	enum { CYC = 8 };
	AX = MAKE_INT_16(OPER_I_16());
	return CYC;
}

static int op_movea_32_d(void)
{
	enum { CYC = 4 };
	AX = DY;
	return CYC;
}

static int op_movea_32_a(void)
{
	enum { CYC = 4 };
	AX = AY;
	return CYC;
}

static int op_movea_32_ai(void)
{
	enum { CYC = 12 };
	AX = OPER_AY_AI_32();
	return CYC;
}

static int op_movea_32_pi(void)
{
	enum { CYC = 12 };
	AX = OPER_AY_PI_32();
	return CYC;
}

static int op_movea_32_pd(void)
{
	enum { CYC = 14 };
	AX = OPER_AY_PD_32();
	return CYC;
}

static int op_movea_32_di(void)
{
	enum { CYC = 16 };
	AX = OPER_AY_DI_32();
	return CYC;
}

static int op_movea_32_ix(void)
{
	enum { CYC = 18 };
	AX = OPER_AY_IX_32();
	return CYC;
}

static int op_movea_32_aw(void)
{
	enum { CYC = 16 };
	AX = OPER_AW_32();
	return CYC;
}

static int op_movea_32_al(void)
{
	enum { CYC = 20 };
	AX = OPER_AL_32();
	return CYC;
}

static int op_movea_32_pcdi(void)
{
	enum { CYC = 16 };
	AX = OPER_PCDI_32();
	return CYC;
}

static int op_movea_32_pcix(void)
{
	enum { CYC = 18 };
	AX = OPER_PCIX_32();
	return CYC;
}

static int op_movea_32_i(void)
{
	enum { CYC = 12 };
	AX = OPER_I_32();
	return CYC;
}

static int op_move_16_toc_d(void)
{
	enum { CYC = 12 };
	m68ki_set_ccr(DY);
	return CYC;
}

static int op_move_16_toc_ai(void)
{
	enum { CYC = 16 };
	m68ki_set_ccr(OPER_AY_AI_16());
	return CYC;
}

static int op_move_16_toc_pi(void)
{
	enum { CYC = 16 };
	m68ki_set_ccr(OPER_AY_PI_16());
	return CYC;
}

static int op_move_16_toc_pd(void)
{
	enum { CYC = 18 };
	m68ki_set_ccr(OPER_AY_PD_16());
	return CYC;
}

static int op_move_16_toc_di(void)
{
	enum { CYC = 20 };
	m68ki_set_ccr(OPER_AY_DI_16());
	return CYC;
}

static int op_move_16_toc_ix(void)
{
	enum { CYC = 22 };
	m68ki_set_ccr(OPER_AY_IX_16());
	return CYC;
}

static int op_move_16_toc_aw(void)
{
	enum { CYC = 20 };
	m68ki_set_ccr(OPER_AW_16());
	return CYC;
}

static int op_move_16_toc_al(void)
{
	enum { CYC = 24 };
	m68ki_set_ccr(OPER_AL_16());
	return CYC;
}

static int op_move_16_toc_pcdi(void)
{
	enum { CYC = 20 };
	m68ki_set_ccr(OPER_PCDI_16());
	return CYC;
}

static int op_move_16_toc_pcix(void)
{
	enum { CYC = 22 };
	m68ki_set_ccr(OPER_PCIX_16());
	return CYC;
}

static int op_move_16_toc_i(void)
{
	enum { CYC = 16 };
	m68ki_set_ccr(OPER_I_16());
	return CYC;
}

static int op_move_16_frs_d(void)
{
	enum { CYC = 6 };
	if(CPU_TYPE_IS_000(CPU_TYPE) || FLAG_S)	/* NS990408 */
	{
		DY = MASK_OUT_BELOW_16(DY) | m68ki_get_sr();
		return CYC;
	}
	m68ki_exception_privilege_violation();
	return CYC;
}

static int op_move_16_frs_ai(void)
{
	enum { CYC = 12 };
	if(CPU_TYPE_IS_000(CPU_TYPE) || FLAG_S)	/* NS990408 */
	{
		uint ea = EA_AY_AI_16();
		m68ki_write_16(ea, m68ki_get_sr());
		return CYC;
	}
	m68ki_exception_privilege_violation();
	return CYC;
}

static int op_move_16_frs_pi(void)
{
	enum { CYC = 12 };
	if(CPU_TYPE_IS_000(CPU_TYPE) || FLAG_S)	/* NS990408 */
	{
		uint ea = EA_AY_PI_16();
		m68ki_write_16(ea, m68ki_get_sr());
		return CYC;
	}
	m68ki_exception_privilege_violation();
	return CYC;
}

static int op_move_16_frs_pd(void)
{
	enum { CYC = 14 };
	if(CPU_TYPE_IS_000(CPU_TYPE) || FLAG_S)	/* NS990408 */
	{
		uint ea = EA_AY_PD_16();
		m68ki_write_16(ea, m68ki_get_sr());
		return CYC;
	}
	m68ki_exception_privilege_violation();
	return CYC;
}

static int op_move_16_frs_di(void)
{
	enum { CYC = 16 };
	if(CPU_TYPE_IS_000(CPU_TYPE) || FLAG_S)	/* NS990408 */
	{
		uint ea = EA_AY_DI_16();
		m68ki_write_16(ea, m68ki_get_sr());
		return CYC;
	}
	m68ki_exception_privilege_violation();
	return CYC;
}

static int op_move_16_frs_ix(void)
{
	enum { CYC = 18 };
	if(CPU_TYPE_IS_000(CPU_TYPE) || FLAG_S)	/* NS990408 */
	{
		uint ea = EA_AY_IX_16();
		m68ki_write_16(ea, m68ki_get_sr());
		return CYC;
	}
	m68ki_exception_privilege_violation();
	return CYC;
}

static int op_move_16_frs_aw(void)
{
	enum { CYC = 16 };
	if(CPU_TYPE_IS_000(CPU_TYPE) || FLAG_S)	/* NS990408 */
	{
		uint ea = EA_AW_16();
		m68ki_write_16(ea, m68ki_get_sr());
		return CYC;
	}
	m68ki_exception_privilege_violation();
	return CYC;
}

static int op_move_16_frs_al(void)
{
	enum { CYC = 20 };
	if(CPU_TYPE_IS_000(CPU_TYPE) || FLAG_S)	/* NS990408 */
	{
		uint ea = EA_AL_16();
		m68ki_write_16(ea, m68ki_get_sr());
		return CYC;
	}
	m68ki_exception_privilege_violation();
	return CYC;
}

static int op_move_16_tos_d(void)
{
	enum { CYC = 12 };
	if(FLAG_S)
	{
		m68ki_set_sr(DY);
		return CYC;
	}
	m68ki_exception_privilege_violation();
	return CYC;
}

static int op_move_16_tos_ai(void)
{
	enum { CYC = 16 };
	if(FLAG_S)
	{
		uint new_sr = OPER_AY_AI_16();
		m68ki_trace_t0();
		m68ki_set_sr(new_sr);
		return CYC;
	}
	m68ki_exception_privilege_violation();
	return CYC;
}

static int op_move_16_tos_pi(void)
{
	enum { CYC = 16 };
	if(FLAG_S)
	{
		uint new_sr = OPER_AY_PI_16();
		m68ki_trace_t0();
		m68ki_set_sr(new_sr);
		return CYC;
	}
	m68ki_exception_privilege_violation();
	return CYC;
}

static int op_move_16_tos_pd(void)
{
	enum { CYC = 18 };
	if(FLAG_S)
	{
		uint new_sr = OPER_AY_PD_16();
		m68ki_trace_t0();
		m68ki_set_sr(new_sr);
		return CYC;
	}
	m68ki_exception_privilege_violation();
	return CYC;
}

static int op_move_16_tos_di(void)
{
	enum { CYC = 20 };
	if(FLAG_S)
	{
		uint new_sr = OPER_AY_DI_16();
		m68ki_trace_t0();
		m68ki_set_sr(new_sr);
		return CYC;
	}
	m68ki_exception_privilege_violation();
	return CYC;
}

static int op_move_16_tos_ix(void)
{
	enum { CYC = 22 };
	if(FLAG_S)
	{
		uint new_sr = OPER_AY_IX_16();
		m68ki_trace_t0();
		m68ki_set_sr(new_sr);
		return CYC;
	}
	m68ki_exception_privilege_violation();
	return CYC;
}

static int op_move_16_tos_aw(void)
{
	enum { CYC = 20 };
	if(FLAG_S)
	{
		uint new_sr = OPER_AW_16();
		m68ki_trace_t0();
		m68ki_set_sr(new_sr);
		return CYC;
	}
	m68ki_exception_privilege_violation();
	return CYC;
}

static int op_move_16_tos_al(void)
{
	enum { CYC = 24 };
	if(FLAG_S)
	{
		uint new_sr = OPER_AL_16();
		m68ki_trace_t0();
		m68ki_set_sr(new_sr);
		return CYC;
	}
	m68ki_exception_privilege_violation();
	return CYC;
}

static int op_move_16_tos_pcdi(void)
{
	enum { CYC = 20 };
	if(FLAG_S)
	{
		uint new_sr = OPER_PCDI_16();
		m68ki_trace_t0();
		m68ki_set_sr(new_sr);
		return CYC;
	}
	m68ki_exception_privilege_violation();
	return CYC;
}

static int op_move_16_tos_pcix(void)
{
	enum { CYC = 22 };
	if(FLAG_S)
	{
		uint new_sr = OPER_PCIX_16();
		m68ki_trace_t0();
		m68ki_set_sr(new_sr);
		return CYC;
	}
	m68ki_exception_privilege_violation();
	return CYC;
}

static int op_move_16_tos_i(void)
{
	enum { CYC = 16 };
	if(FLAG_S)
	{
		uint new_sr = OPER_I_16();
		m68ki_trace_t0();
		m68ki_set_sr(new_sr);
		return CYC;
	}
	m68ki_exception_privilege_violation();
	return CYC;
}

static int op_move_32_fru(void)
{
	enum { CYC = 4 };
	if(FLAG_S)
	{
		AY = REG_USP;
		return CYC;
	}
	m68ki_exception_privilege_violation();
	return CYC;
}

static int op_move_32_tou(void)
{
	enum { CYC = 4 };
	if(FLAG_S)
	{
		m68ki_trace_t0();
		REG_USP = AY;
		return CYC;
	}
	m68ki_exception_privilege_violation();
	return CYC;
}

static int op_movem_16_re_pd(void)
{
	enum { CYC = 8 };
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = AY;
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			ea -= 2;
			m68ki_write_16(ea, MASK_OUT_ABOVE_16(REG_DA[15-i]));
			count++;
		}
	AY = ea;

	USE_CYCLES(count<<CYC_MOVEM_W);
	return CYC;
}

static int op_movem_16_re_ai(void)
{
	enum { CYC = 8 };
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AY_AI_16();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			m68ki_write_16(ea, MASK_OUT_ABOVE_16(REG_DA[i]));
			ea += 2;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_W);
	return CYC;
}

static int op_movem_16_re_di(void)
{
	enum { CYC = 12 };
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AY_DI_16();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			m68ki_write_16(ea, MASK_OUT_ABOVE_16(REG_DA[i]));
			ea += 2;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_W);
	return CYC;
}

static int op_movem_16_re_ix(void)
{
	enum { CYC = 14 };
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AY_IX_16();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			m68ki_write_16(ea, MASK_OUT_ABOVE_16(REG_DA[i]));
			ea += 2;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_W);
	return CYC;
}

static int op_movem_16_re_aw(void)
{
	enum { CYC = 12 };
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AW_16();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			m68ki_write_16(ea, MASK_OUT_ABOVE_16(REG_DA[i]));
			ea += 2;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_W);
	return CYC;
}

static int op_movem_16_re_al(void)
{
	enum { CYC = 16 };
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AL_16();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			m68ki_write_16(ea, MASK_OUT_ABOVE_16(REG_DA[i]));
			ea += 2;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_W);
	return CYC;
}

static int op_movem_32_re_pd(void)
{
	enum { CYC = 8 };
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
	return CYC;
}

static int op_movem_32_re_ai(void)
{
	enum { CYC = 8 };
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AY_AI_32();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			m68ki_write_32(ea, REG_DA[i]);
			ea += 4;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_L);
	return CYC;
}

static int op_movem_32_re_di(void)
{
	enum { CYC = 12 };
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AY_DI_32();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			m68ki_write_32(ea, REG_DA[i]);
			ea += 4;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_L);
	return CYC;
}

static int op_movem_32_re_ix(void)
{
	enum { CYC = 14 };
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AY_IX_32();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			m68ki_write_32(ea, REG_DA[i]);
			ea += 4;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_L);
	return CYC;
}

static int op_movem_32_re_aw(void)
{
	enum { CYC = 12 };
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AW_32();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			m68ki_write_32(ea, REG_DA[i]);
			ea += 4;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_L);
	return CYC;
}

static int op_movem_32_re_al(void)
{
	enum { CYC = 16 };
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AL_32();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			m68ki_write_32(ea, REG_DA[i]);
			ea += 4;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_L);
	return CYC;
}

static int op_movem_16_er_pi(void)
{
	enum { CYC = 12 };
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = AY;
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			REG_DA[i] = MAKE_INT_16(MASK_OUT_ABOVE_16(m68ki_read_16(ea)));
			ea += 2;
			count++;
		}
	AY = ea;

	USE_CYCLES(count<<CYC_MOVEM_W);
	return CYC;
}

static int op_movem_16_er_pcdi(void)
{
	enum { CYC = 16 };
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_PCDI_16();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			REG_DA[i] = MAKE_INT_16(MASK_OUT_ABOVE_16(m68ki_read_pcrel_16(ea)));
			ea += 2;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_W);
	return CYC;
}

static int op_movem_16_er_pcix(void)
{
	enum { CYC = 18 };
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_PCIX_16();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			REG_DA[i] = MAKE_INT_16(MASK_OUT_ABOVE_16(m68ki_read_pcrel_16(ea)));
			ea += 2;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_W);
	return CYC;
}

static int op_movem_16_er_ai(void)
{
	enum { CYC = 12 };
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AY_AI_16();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			REG_DA[i] = MAKE_INT_16(MASK_OUT_ABOVE_16(m68ki_read_16(ea)));
			ea += 2;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_W);
	return CYC;
}

static int op_movem_16_er_di(void)
{
	enum { CYC = 16 };
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AY_DI_16();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			REG_DA[i] = MAKE_INT_16(MASK_OUT_ABOVE_16(m68ki_read_16(ea)));
			ea += 2;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_W);
	return CYC;
}

static int op_movem_16_er_ix(void)
{
	enum { CYC = 18 };
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AY_IX_16();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			REG_DA[i] = MAKE_INT_16(MASK_OUT_ABOVE_16(m68ki_read_16(ea)));
			ea += 2;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_W);
	return CYC;
}

static int op_movem_16_er_aw(void)
{
	enum { CYC = 16 };
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AW_16();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			REG_DA[i] = MAKE_INT_16(MASK_OUT_ABOVE_16(m68ki_read_16(ea)));
			ea += 2;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_W);
	return CYC;
}

static int op_movem_16_er_al(void)
{
	enum { CYC = 20 };
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AL_16();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			REG_DA[i] = MAKE_INT_16(MASK_OUT_ABOVE_16(m68ki_read_16(ea)));
			ea += 2;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_W);
	return CYC;
}

static int op_movem_32_er_pi(void)
{
	enum { CYC = 12 };
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = AY;
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			REG_DA[i] = m68ki_read_32(ea);
			ea += 4;
			count++;
		}
	AY = ea;

	USE_CYCLES(count<<CYC_MOVEM_L);
	return CYC;
}

static int op_movem_32_er_pcdi(void)
{
	enum { CYC = 16 };
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_PCDI_32();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			REG_DA[i] = m68ki_read_pcrel_32(ea);
			ea += 4;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_L);
	return CYC;
}

static int op_movem_32_er_pcix(void)
{
	enum { CYC = 18 };
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_PCIX_32();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			REG_DA[i] = m68ki_read_pcrel_32(ea);
			ea += 4;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_L);
	return CYC;
}

static int op_movem_32_er_ai(void)
{
	enum { CYC = 12 };
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AY_AI_32();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			REG_DA[i] = m68ki_read_32(ea);
			ea += 4;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_L);
	return CYC;
}

static int op_movem_32_er_di(void)
{
	enum { CYC = 16 };
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AY_DI_32();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			REG_DA[i] = m68ki_read_32(ea);
			ea += 4;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_L);
	return CYC;
}

static int op_movem_32_er_ix(void)
{
	enum { CYC = 18 };
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AY_IX_32();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			REG_DA[i] = m68ki_read_32(ea);
			ea += 4;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_L);
	return CYC;
}

static int op_movem_32_er_aw(void)
{
	enum { CYC = 16 };
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AW_32();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			REG_DA[i] = m68ki_read_32(ea);
			ea += 4;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_L);
	return CYC;
}

static int op_movem_32_er_al(void)
{
	enum { CYC = 20 };
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AL_32();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			REG_DA[i] = m68ki_read_32(ea);
			ea += 4;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_L);
	return CYC;
}

static int op_movep_16_er(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_DI_16();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | ((m68ki_read_8(ea) << 8) + m68ki_read_8(ea + 2));
	return CYC;
}

static int op_movep_32_er(void)
{
	enum { CYC = 24 };
	uint ea = EA_AY_DI_32();

	DX = (m68ki_read_8(ea) << 24) + (m68ki_read_8(ea + 2) << 16)
		+ (m68ki_read_8(ea + 4) << 8) + m68ki_read_8(ea + 6);
	return CYC;
}

static int op_movep_16_re(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_DI_16();
	uint src = DX;

	m68ki_write_8(ea, MASK_OUT_ABOVE_8(src >> 8));
	m68ki_write_8(ea += 2, MASK_OUT_ABOVE_8(src));
	return CYC;
}

static int op_movep_32_re(void)
{
	enum { CYC = 24 };
	uint ea = EA_AY_DI_32();
	uint src = DX;

	m68ki_write_8(ea, MASK_OUT_ABOVE_8(src >> 24));
	m68ki_write_8(ea += 2, MASK_OUT_ABOVE_8(src >> 16));
	m68ki_write_8(ea += 2, MASK_OUT_ABOVE_8(src >> 8));
	m68ki_write_8(ea += 2, MASK_OUT_ABOVE_8(src));
	return CYC;
}

static int op_moveq_32(void)
{
	enum { CYC = 4 };
	uint res = DX = MAKE_INT_8(MASK_OUT_ABOVE_8(REG_IR));

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_muls_16_d(void)
{
	enum { CYC = 38 };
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
	return CYC;
}

static int op_muls_16_ai(void)
{
	enum { CYC = 42 };
	uint* r_dst = &DX;
	uint x = OPER_AY_AI_16();
	uint res = MAKE_INT_16(x) * MAKE_INT_16(*r_dst);

	/* 2 cycles for every place where the bits of the operand change */
	USE_CYCLES(2 * m68ki_count_bits((x ^ (x << 1)) & 0xffff));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_muls_16_pi(void)
{
	enum { CYC = 42 };
	uint* r_dst = &DX;
	uint x = OPER_AY_PI_16();
	uint res = MAKE_INT_16(x) * MAKE_INT_16(*r_dst);

	/* 2 cycles for every place where the bits of the operand change */
	USE_CYCLES(2 * m68ki_count_bits((x ^ (x << 1)) & 0xffff));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_muls_16_pd(void)
{
	enum { CYC = 44 };
	uint* r_dst = &DX;
	uint x = OPER_AY_PD_16();
	uint res = MAKE_INT_16(x) * MAKE_INT_16(*r_dst);

	/* 2 cycles for every place where the bits of the operand change */
	USE_CYCLES(2 * m68ki_count_bits((x ^ (x << 1)) & 0xffff));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_muls_16_di(void)
{
	enum { CYC = 46 };
	uint* r_dst = &DX;
	uint x = OPER_AY_DI_16();
	uint res = MAKE_INT_16(x) * MAKE_INT_16(*r_dst);

	/* 2 cycles for every place where the bits of the operand change */
	USE_CYCLES(2 * m68ki_count_bits((x ^ (x << 1)) & 0xffff));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_muls_16_ix(void)
{
	enum { CYC = 48 };
	uint* r_dst = &DX;
	uint x = OPER_AY_IX_16();
	uint res = MAKE_INT_16(x) * MAKE_INT_16(*r_dst);

	/* 2 cycles for every place where the bits of the operand change */
	USE_CYCLES(2 * m68ki_count_bits((x ^ (x << 1)) & 0xffff));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_muls_16_aw(void)
{
	enum { CYC = 46 };
	uint* r_dst = &DX;
	uint x = OPER_AW_16();
	uint res = MAKE_INT_16(x) * MAKE_INT_16(*r_dst);

	/* 2 cycles for every place where the bits of the operand change */
	USE_CYCLES(2 * m68ki_count_bits((x ^ (x << 1)) & 0xffff));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_muls_16_al(void)
{
	enum { CYC = 50 };
	uint* r_dst = &DX;
	uint x = OPER_AL_16();
	uint res = MAKE_INT_16(x) * MAKE_INT_16(*r_dst);

	/* 2 cycles for every place where the bits of the operand change */
	USE_CYCLES(2 * m68ki_count_bits((x ^ (x << 1)) & 0xffff));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_muls_16_pcdi(void)
{
	enum { CYC = 46 };
	uint* r_dst = &DX;
	uint x = OPER_PCDI_16();
	uint res = MAKE_INT_16(x) * MAKE_INT_16(*r_dst);

	/* 2 cycles for every place where the bits of the operand change */
	USE_CYCLES(2 * m68ki_count_bits((x ^ (x << 1)) & 0xffff));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_muls_16_pcix(void)
{
	enum { CYC = 48 };
	uint* r_dst = &DX;
	uint x = OPER_PCIX_16();
	uint res = MAKE_INT_16(x) * MAKE_INT_16(*r_dst);

	/* 2 cycles for every place where the bits of the operand change */
	USE_CYCLES(2 * m68ki_count_bits((x ^ (x << 1)) & 0xffff));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_muls_16_i(void)
{
	enum { CYC = 42 };
	uint* r_dst = &DX;
	uint x = OPER_I_16();
	uint res = MAKE_INT_16(x) * MAKE_INT_16(*r_dst);

	/* 2 cycles for every place where the bits of the operand change */
	USE_CYCLES(2 * m68ki_count_bits((x ^ (x << 1)) & 0xffff));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_mulu_16_d(void)
{
	enum { CYC = 38 };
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
	return CYC;
}

static int op_mulu_16_ai(void)
{
	enum { CYC = 42 };
	uint* r_dst = &DX;
	uint x = OPER_AY_AI_16();
	uint res = MASK_OUT_ABOVE_16(x) * MASK_OUT_ABOVE_16(*r_dst);

	/* 2 cycles for every bit of the operand that is set */
	USE_CYCLES(2 * m68ki_count_bits(MASK_OUT_ABOVE_16(x)));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_mulu_16_pi(void)
{
	enum { CYC = 42 };
	uint* r_dst = &DX;
	uint x = OPER_AY_PI_16();
	uint res = MASK_OUT_ABOVE_16(x) * MASK_OUT_ABOVE_16(*r_dst);

	/* 2 cycles for every bit of the operand that is set */
	USE_CYCLES(2 * m68ki_count_bits(MASK_OUT_ABOVE_16(x)));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_mulu_16_pd(void)
{
	enum { CYC = 44 };
	uint* r_dst = &DX;
	uint x = OPER_AY_PD_16();
	uint res = MASK_OUT_ABOVE_16(x) * MASK_OUT_ABOVE_16(*r_dst);

	/* 2 cycles for every bit of the operand that is set */
	USE_CYCLES(2 * m68ki_count_bits(MASK_OUT_ABOVE_16(x)));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_mulu_16_di(void)
{
	enum { CYC = 46 };
	uint* r_dst = &DX;
	uint x = OPER_AY_DI_16();
	uint res = MASK_OUT_ABOVE_16(x) * MASK_OUT_ABOVE_16(*r_dst);

	/* 2 cycles for every bit of the operand that is set */
	USE_CYCLES(2 * m68ki_count_bits(MASK_OUT_ABOVE_16(x)));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_mulu_16_ix(void)
{
	enum { CYC = 48 };
	uint* r_dst = &DX;
	uint x = OPER_AY_IX_16();
	uint res = MASK_OUT_ABOVE_16(x) * MASK_OUT_ABOVE_16(*r_dst);

	/* 2 cycles for every bit of the operand that is set */
	USE_CYCLES(2 * m68ki_count_bits(MASK_OUT_ABOVE_16(x)));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_mulu_16_aw(void)
{
	enum { CYC = 46 };
	uint* r_dst = &DX;
	uint x = OPER_AW_16();
	uint res = MASK_OUT_ABOVE_16(x) * MASK_OUT_ABOVE_16(*r_dst);

	/* 2 cycles for every bit of the operand that is set */
	USE_CYCLES(2 * m68ki_count_bits(MASK_OUT_ABOVE_16(x)));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_mulu_16_al(void)
{
	enum { CYC = 50 };
	uint* r_dst = &DX;
	uint x = OPER_AL_16();
	uint res = MASK_OUT_ABOVE_16(x) * MASK_OUT_ABOVE_16(*r_dst);

	/* 2 cycles for every bit of the operand that is set */
	USE_CYCLES(2 * m68ki_count_bits(MASK_OUT_ABOVE_16(x)));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_mulu_16_pcdi(void)
{
	enum { CYC = 46 };
	uint* r_dst = &DX;
	uint x = OPER_PCDI_16();
	uint res = MASK_OUT_ABOVE_16(x) * MASK_OUT_ABOVE_16(*r_dst);

	/* 2 cycles for every bit of the operand that is set */
	USE_CYCLES(2 * m68ki_count_bits(MASK_OUT_ABOVE_16(x)));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_mulu_16_pcix(void)
{
	enum { CYC = 48 };
	uint* r_dst = &DX;
	uint x = OPER_PCIX_16();
	uint res = MASK_OUT_ABOVE_16(x) * MASK_OUT_ABOVE_16(*r_dst);

	/* 2 cycles for every bit of the operand that is set */
	USE_CYCLES(2 * m68ki_count_bits(MASK_OUT_ABOVE_16(x)));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_mulu_16_i(void)
{
	enum { CYC = 42 };
	uint* r_dst = &DX;
	uint x = OPER_I_16();
	uint res = MASK_OUT_ABOVE_16(x) * MASK_OUT_ABOVE_16(*r_dst);

	/* 2 cycles for every bit of the operand that is set */
	USE_CYCLES(2 * m68ki_count_bits(MASK_OUT_ABOVE_16(x)));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_nbcd_8_d(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	*r_dst = MASK_OUT_BELOW_8(*r_dst) | m68ki_sbcd(0, *r_dst);
	return CYC;
}

static int op_nbcd_8_ai(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_AI_8();
	m68ki_write_8(ea, m68ki_sbcd(0, m68ki_read_8(ea)));
	return CYC;
}

static int op_nbcd_8_pi(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_PI_8();
	m68ki_write_8(ea, m68ki_sbcd(0, m68ki_read_8(ea)));
	return CYC;
}

static int op_nbcd_8_pi7(void)
{
	enum { CYC = 12 };
	uint ea = EA_A7_PI_8();
	m68ki_write_8(ea, m68ki_sbcd(0, m68ki_read_8(ea)));
	return CYC;
}

static int op_nbcd_8_pd(void)
{
	enum { CYC = 14 };
	uint ea = EA_AY_PD_8();
	m68ki_write_8(ea, m68ki_sbcd(0, m68ki_read_8(ea)));
	return CYC;
}

static int op_nbcd_8_pd7(void)
{
	enum { CYC = 14 };
	uint ea = EA_A7_PD_8();
	m68ki_write_8(ea, m68ki_sbcd(0, m68ki_read_8(ea)));
	return CYC;
}

static int op_nbcd_8_di(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_DI_8();
	m68ki_write_8(ea, m68ki_sbcd(0, m68ki_read_8(ea)));
	return CYC;
}

static int op_nbcd_8_ix(void)
{
	enum { CYC = 18 };
	uint ea = EA_AY_IX_8();
	m68ki_write_8(ea, m68ki_sbcd(0, m68ki_read_8(ea)));
	return CYC;
}

static int op_nbcd_8_aw(void)
{
	enum { CYC = 16 };
	uint ea = EA_AW_8();
	m68ki_write_8(ea, m68ki_sbcd(0, m68ki_read_8(ea)));
	return CYC;
}

static int op_nbcd_8_al(void)
{
	enum { CYC = 20 };
	uint ea = EA_AL_8();
	m68ki_write_8(ea, m68ki_sbcd(0, m68ki_read_8(ea)));
	return CYC;
}

static int op_neg_8_d(void)
{
	enum { CYC = 4 };
	uint* r_dst = &DY;
	uint res = 0 - MASK_OUT_ABOVE_8(*r_dst);

	FLAG_N = NFLAG_8(res);
	FLAG_C = FLAG_X = CFLAG_8(res);
	FLAG_V = *r_dst & res;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_neg_8_ai(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_AI_8();
	uint src = m68ki_read_8(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_8(res);
	FLAG_C = FLAG_X = CFLAG_8(res);
	FLAG_V = src & res;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_neg_8_pi(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_PI_8();
	uint src = m68ki_read_8(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_8(res);
	FLAG_C = FLAG_X = CFLAG_8(res);
	FLAG_V = src & res;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_neg_8_pi7(void)
{
	enum { CYC = 12 };
	uint ea = EA_A7_PI_8();
	uint src = m68ki_read_8(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_8(res);
	FLAG_C = FLAG_X = CFLAG_8(res);
	FLAG_V = src & res;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_neg_8_pd(void)
{
	enum { CYC = 14 };
	uint ea = EA_AY_PD_8();
	uint src = m68ki_read_8(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_8(res);
	FLAG_C = FLAG_X = CFLAG_8(res);
	FLAG_V = src & res;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_neg_8_pd7(void)
{
	enum { CYC = 14 };
	uint ea = EA_A7_PD_8();
	uint src = m68ki_read_8(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_8(res);
	FLAG_C = FLAG_X = CFLAG_8(res);
	FLAG_V = src & res;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_neg_8_di(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_DI_8();
	uint src = m68ki_read_8(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_8(res);
	FLAG_C = FLAG_X = CFLAG_8(res);
	FLAG_V = src & res;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_neg_8_ix(void)
{
	enum { CYC = 18 };
	uint ea = EA_AY_IX_8();
	uint src = m68ki_read_8(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_8(res);
	FLAG_C = FLAG_X = CFLAG_8(res);
	FLAG_V = src & res;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_neg_8_aw(void)
{
	enum { CYC = 16 };
	uint ea = EA_AW_8();
	uint src = m68ki_read_8(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_8(res);
	FLAG_C = FLAG_X = CFLAG_8(res);
	FLAG_V = src & res;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_neg_8_al(void)
{
	enum { CYC = 20 };
	uint ea = EA_AL_8();
	uint src = m68ki_read_8(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_8(res);
	FLAG_C = FLAG_X = CFLAG_8(res);
	FLAG_V = src & res;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_neg_16_d(void)
{
	enum { CYC = 4 };
	uint* r_dst = &DY;
	uint res = 0 - MASK_OUT_ABOVE_16(*r_dst);

	FLAG_N = NFLAG_16(res);
	FLAG_C = FLAG_X = CFLAG_16(res);
	FLAG_V = (*r_dst & res)>>8;
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_neg_16_ai(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_AI_16();
	uint src = m68ki_read_16(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_16(res);
	FLAG_C = FLAG_X = CFLAG_16(res);
	FLAG_V = (src & res)>>8;
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_neg_16_pi(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_PI_16();
	uint src = m68ki_read_16(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_16(res);
	FLAG_C = FLAG_X = CFLAG_16(res);
	FLAG_V = (src & res)>>8;
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_neg_16_pd(void)
{
	enum { CYC = 14 };
	uint ea = EA_AY_PD_16();
	uint src = m68ki_read_16(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_16(res);
	FLAG_C = FLAG_X = CFLAG_16(res);
	FLAG_V = (src & res)>>8;
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_neg_16_di(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_DI_16();
	uint src = m68ki_read_16(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_16(res);
	FLAG_C = FLAG_X = CFLAG_16(res);
	FLAG_V = (src & res)>>8;
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_neg_16_ix(void)
{
	enum { CYC = 18 };
	uint ea = EA_AY_IX_16();
	uint src = m68ki_read_16(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_16(res);
	FLAG_C = FLAG_X = CFLAG_16(res);
	FLAG_V = (src & res)>>8;
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_neg_16_aw(void)
{
	enum { CYC = 16 };
	uint ea = EA_AW_16();
	uint src = m68ki_read_16(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_16(res);
	FLAG_C = FLAG_X = CFLAG_16(res);
	FLAG_V = (src & res)>>8;
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_neg_16_al(void)
{
	enum { CYC = 20 };
	uint ea = EA_AL_16();
	uint src = m68ki_read_16(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_16(res);
	FLAG_C = FLAG_X = CFLAG_16(res);
	FLAG_V = (src & res)>>8;
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_neg_32_d(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint res = 0 - *r_dst;

	FLAG_N = NFLAG_32(res);
	FLAG_C = FLAG_X = CFLAG_SUB_32(*r_dst, 0, res);
	FLAG_V = (*r_dst & res)>>24;
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
	return CYC;
}

static int op_neg_32_ai(void)
{
	enum { CYC = 20 };
	uint ea = EA_AY_AI_32();
	uint src = m68ki_read_32(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_32(res);
	FLAG_C = FLAG_X = CFLAG_SUB_32(src, 0, res);
	FLAG_V = (src & res)>>24;
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_neg_32_pi(void)
{
	enum { CYC = 20 };
	uint ea = EA_AY_PI_32();
	uint src = m68ki_read_32(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_32(res);
	FLAG_C = FLAG_X = CFLAG_SUB_32(src, 0, res);
	FLAG_V = (src & res)>>24;
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_neg_32_pd(void)
{
	enum { CYC = 22 };
	uint ea = EA_AY_PD_32();
	uint src = m68ki_read_32(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_32(res);
	FLAG_C = FLAG_X = CFLAG_SUB_32(src, 0, res);
	FLAG_V = (src & res)>>24;
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_neg_32_di(void)
{
	enum { CYC = 24 };
	uint ea = EA_AY_DI_32();
	uint src = m68ki_read_32(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_32(res);
	FLAG_C = FLAG_X = CFLAG_SUB_32(src, 0, res);
	FLAG_V = (src & res)>>24;
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_neg_32_ix(void)
{
	enum { CYC = 26 };
	uint ea = EA_AY_IX_32();
	uint src = m68ki_read_32(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_32(res);
	FLAG_C = FLAG_X = CFLAG_SUB_32(src, 0, res);
	FLAG_V = (src & res)>>24;
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_neg_32_aw(void)
{
	enum { CYC = 24 };
	uint ea = EA_AW_32();
	uint src = m68ki_read_32(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_32(res);
	FLAG_C = FLAG_X = CFLAG_SUB_32(src, 0, res);
	FLAG_V = (src & res)>>24;
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_neg_32_al(void)
{
	enum { CYC = 28 };
	uint ea = EA_AL_32();
	uint src = m68ki_read_32(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_32(res);
	FLAG_C = FLAG_X = CFLAG_SUB_32(src, 0, res);
	FLAG_V = (src & res)>>24;
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_negx_8_d(void)
{
	enum { CYC = 4 };
	uint* r_dst = &DY;
	uint res = 0 - MASK_OUT_ABOVE_8(*r_dst) - XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = *r_dst & res;

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;
	return CYC;
}

static int op_negx_8_ai(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_AI_8();
	uint src = m68ki_read_8(ea);
	uint res = 0 - src - XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = src & res;

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	m68ki_write_8(ea, res);
	return CYC;
}

static int op_negx_8_pi(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_PI_8();
	uint src = m68ki_read_8(ea);
	uint res = 0 - src - XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = src & res;

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	m68ki_write_8(ea, res);
	return CYC;
}

static int op_negx_8_pi7(void)
{
	enum { CYC = 12 };
	uint ea = EA_A7_PI_8();
	uint src = m68ki_read_8(ea);
	uint res = 0 - src - XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = src & res;

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	m68ki_write_8(ea, res);
	return CYC;
}

static int op_negx_8_pd(void)
{
	enum { CYC = 14 };
	uint ea = EA_AY_PD_8();
	uint src = m68ki_read_8(ea);
	uint res = 0 - src - XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = src & res;

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	m68ki_write_8(ea, res);
	return CYC;
}

static int op_negx_8_pd7(void)
{
	enum { CYC = 14 };
	uint ea = EA_A7_PD_8();
	uint src = m68ki_read_8(ea);
	uint res = 0 - src - XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = src & res;

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	m68ki_write_8(ea, res);
	return CYC;
}

static int op_negx_8_di(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_DI_8();
	uint src = m68ki_read_8(ea);
	uint res = 0 - src - XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = src & res;

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	m68ki_write_8(ea, res);
	return CYC;
}

static int op_negx_8_ix(void)
{
	enum { CYC = 18 };
	uint ea = EA_AY_IX_8();
	uint src = m68ki_read_8(ea);
	uint res = 0 - src - XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = src & res;

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	m68ki_write_8(ea, res);
	return CYC;
}

static int op_negx_8_aw(void)
{
	enum { CYC = 16 };
	uint ea = EA_AW_8();
	uint src = m68ki_read_8(ea);
	uint res = 0 - src - XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = src & res;

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	m68ki_write_8(ea, res);
	return CYC;
}

static int op_negx_8_al(void)
{
	enum { CYC = 20 };
	uint ea = EA_AL_8();
	uint src = m68ki_read_8(ea);
	uint res = 0 - src - XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = src & res;

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	m68ki_write_8(ea, res);
	return CYC;
}

static int op_negx_16_d(void)
{
	enum { CYC = 4 };
	uint* r_dst = &DY;
	uint res = 0 - MASK_OUT_ABOVE_16(*r_dst) - XFLAG_AS_1();

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = (*r_dst & res)>>8;

	res = MASK_OUT_ABOVE_16(res);
	FLAG_Z |= res;

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
	return CYC;
}

static int op_negx_16_ai(void)
{
	enum { CYC = 12 };
	uint ea  = EA_AY_AI_16();
	uint src = m68ki_read_16(ea);
	uint res = 0 - MASK_OUT_ABOVE_16(src) - XFLAG_AS_1();

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = (src & res)>>8;

	res = MASK_OUT_ABOVE_16(res);
	FLAG_Z |= res;

	m68ki_write_16(ea, res);
	return CYC;
}

static int op_negx_16_pi(void)
{
	enum { CYC = 12 };
	uint ea  = EA_AY_PI_16();
	uint src = m68ki_read_16(ea);
	uint res = 0 - MASK_OUT_ABOVE_16(src) - XFLAG_AS_1();

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = (src & res)>>8;

	res = MASK_OUT_ABOVE_16(res);
	FLAG_Z |= res;

	m68ki_write_16(ea, res);
	return CYC;
}

static int op_negx_16_pd(void)
{
	enum { CYC = 14 };
	uint ea  = EA_AY_PD_16();
	uint src = m68ki_read_16(ea);
	uint res = 0 - MASK_OUT_ABOVE_16(src) - XFLAG_AS_1();

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = (src & res)>>8;

	res = MASK_OUT_ABOVE_16(res);
	FLAG_Z |= res;

	m68ki_write_16(ea, res);
	return CYC;
}

static int op_negx_16_di(void)
{
	enum { CYC = 16 };
	uint ea  = EA_AY_DI_16();
	uint src = m68ki_read_16(ea);
	uint res = 0 - MASK_OUT_ABOVE_16(src) - XFLAG_AS_1();

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = (src & res)>>8;

	res = MASK_OUT_ABOVE_16(res);
	FLAG_Z |= res;

	m68ki_write_16(ea, res);
	return CYC;
}

static int op_negx_16_ix(void)
{
	enum { CYC = 18 };
	uint ea  = EA_AY_IX_16();
	uint src = m68ki_read_16(ea);
	uint res = 0 - MASK_OUT_ABOVE_16(src) - XFLAG_AS_1();

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = (src & res)>>8;

	res = MASK_OUT_ABOVE_16(res);
	FLAG_Z |= res;

	m68ki_write_16(ea, res);
	return CYC;
}

static int op_negx_16_aw(void)
{
	enum { CYC = 16 };
	uint ea  = EA_AW_16();
	uint src = m68ki_read_16(ea);
	uint res = 0 - MASK_OUT_ABOVE_16(src) - XFLAG_AS_1();

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = (src & res)>>8;

	res = MASK_OUT_ABOVE_16(res);
	FLAG_Z |= res;

	m68ki_write_16(ea, res);
	return CYC;
}

static int op_negx_16_al(void)
{
	enum { CYC = 20 };
	uint ea  = EA_AL_16();
	uint src = m68ki_read_16(ea);
	uint res = 0 - MASK_OUT_ABOVE_16(src) - XFLAG_AS_1();

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = (src & res)>>8;

	res = MASK_OUT_ABOVE_16(res);
	FLAG_Z |= res;

	m68ki_write_16(ea, res);
	return CYC;
}

static int op_negx_32_d(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint res = 0 - MASK_OUT_ABOVE_32(*r_dst) - XFLAG_AS_1();

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(*r_dst, 0, res);
	FLAG_V = (*r_dst & res)>>24;

	res = MASK_OUT_ABOVE_32(res);
	FLAG_Z |= res;

	*r_dst = res;
	return CYC;
}

static int op_negx_32_ai(void)
{
	enum { CYC = 20 };
	uint ea  = EA_AY_AI_32();
	uint src = m68ki_read_32(ea);
	uint res = 0 - MASK_OUT_ABOVE_32(src) - XFLAG_AS_1();

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, 0, res);
	FLAG_V = (src & res)>>24;

	res = MASK_OUT_ABOVE_32(res);
	FLAG_Z |= res;

	m68ki_write_32(ea, res);
	return CYC;
}

static int op_negx_32_pi(void)
{
	enum { CYC = 20 };
	uint ea  = EA_AY_PI_32();
	uint src = m68ki_read_32(ea);
	uint res = 0 - MASK_OUT_ABOVE_32(src) - XFLAG_AS_1();

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, 0, res);
	FLAG_V = (src & res)>>24;

	res = MASK_OUT_ABOVE_32(res);
	FLAG_Z |= res;

	m68ki_write_32(ea, res);
	return CYC;
}

static int op_negx_32_pd(void)
{
	enum { CYC = 22 };
	uint ea  = EA_AY_PD_32();
	uint src = m68ki_read_32(ea);
	uint res = 0 - MASK_OUT_ABOVE_32(src) - XFLAG_AS_1();

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, 0, res);
	FLAG_V = (src & res)>>24;

	res = MASK_OUT_ABOVE_32(res);
	FLAG_Z |= res;

	m68ki_write_32(ea, res);
	return CYC;
}

static int op_negx_32_di(void)
{
	enum { CYC = 24 };
	uint ea  = EA_AY_DI_32();
	uint src = m68ki_read_32(ea);
	uint res = 0 - MASK_OUT_ABOVE_32(src) - XFLAG_AS_1();

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, 0, res);
	FLAG_V = (src & res)>>24;

	res = MASK_OUT_ABOVE_32(res);
	FLAG_Z |= res;

	m68ki_write_32(ea, res);
	return CYC;
}

static int op_negx_32_ix(void)
{
	enum { CYC = 26 };
	uint ea  = EA_AY_IX_32();
	uint src = m68ki_read_32(ea);
	uint res = 0 - MASK_OUT_ABOVE_32(src) - XFLAG_AS_1();

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, 0, res);
	FLAG_V = (src & res)>>24;

	res = MASK_OUT_ABOVE_32(res);
	FLAG_Z |= res;

	m68ki_write_32(ea, res);
	return CYC;
}

static int op_negx_32_aw(void)
{
	enum { CYC = 24 };
	uint ea  = EA_AW_32();
	uint src = m68ki_read_32(ea);
	uint res = 0 - MASK_OUT_ABOVE_32(src) - XFLAG_AS_1();

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, 0, res);
	FLAG_V = (src & res)>>24;

	res = MASK_OUT_ABOVE_32(res);
	FLAG_Z |= res;

	m68ki_write_32(ea, res);
	return CYC;
}

static int op_negx_32_al(void)
{
	enum { CYC = 28 };
	uint ea  = EA_AL_32();
	uint src = m68ki_read_32(ea);
	uint res = 0 - MASK_OUT_ABOVE_32(src) - XFLAG_AS_1();

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, 0, res);
	FLAG_V = (src & res)>>24;

	res = MASK_OUT_ABOVE_32(res);
	FLAG_Z |= res;

	m68ki_write_32(ea, res);
	return CYC;
}

static int op_nop(void)
{
	enum { CYC = 4 };
	m68ki_trace_t0();
	return CYC;
}

static int op_not_8_d(void)
{
	enum { CYC = 4 };
	uint* r_dst = &DY;
	uint res = MASK_OUT_ABOVE_8(~*r_dst);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_not_8_ai(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_AI_8();
	uint res = MASK_OUT_ABOVE_8(~m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_not_8_pi(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_PI_8();
	uint res = MASK_OUT_ABOVE_8(~m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_not_8_pi7(void)
{
	enum { CYC = 12 };
	uint ea = EA_A7_PI_8();
	uint res = MASK_OUT_ABOVE_8(~m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_not_8_pd(void)
{
	enum { CYC = 14 };
	uint ea = EA_AY_PD_8();
	uint res = MASK_OUT_ABOVE_8(~m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_not_8_pd7(void)
{
	enum { CYC = 14 };
	uint ea = EA_A7_PD_8();
	uint res = MASK_OUT_ABOVE_8(~m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_not_8_di(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_DI_8();
	uint res = MASK_OUT_ABOVE_8(~m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_not_8_ix(void)
{
	enum { CYC = 18 };
	uint ea = EA_AY_IX_8();
	uint res = MASK_OUT_ABOVE_8(~m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_not_8_aw(void)
{
	enum { CYC = 16 };
	uint ea = EA_AW_8();
	uint res = MASK_OUT_ABOVE_8(~m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_not_8_al(void)
{
	enum { CYC = 20 };
	uint ea = EA_AL_8();
	uint res = MASK_OUT_ABOVE_8(~m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_not_16_d(void)
{
	enum { CYC = 4 };
	uint* r_dst = &DY;
	uint res = MASK_OUT_ABOVE_16(~*r_dst);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_not_16_ai(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_AI_16();
	uint res = MASK_OUT_ABOVE_16(~m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_not_16_pi(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_PI_16();
	uint res = MASK_OUT_ABOVE_16(~m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_not_16_pd(void)
{
	enum { CYC = 14 };
	uint ea = EA_AY_PD_16();
	uint res = MASK_OUT_ABOVE_16(~m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_not_16_di(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_DI_16();
	uint res = MASK_OUT_ABOVE_16(~m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_not_16_ix(void)
{
	enum { CYC = 18 };
	uint ea = EA_AY_IX_16();
	uint res = MASK_OUT_ABOVE_16(~m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_not_16_aw(void)
{
	enum { CYC = 16 };
	uint ea = EA_AW_16();
	uint res = MASK_OUT_ABOVE_16(~m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_not_16_al(void)
{
	enum { CYC = 20 };
	uint ea = EA_AL_16();
	uint res = MASK_OUT_ABOVE_16(~m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_not_32_d(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint res = *r_dst = MASK_OUT_ABOVE_32(~*r_dst);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_not_32_ai(void)
{
	enum { CYC = 20 };
	uint ea = EA_AY_AI_32();
	uint res = MASK_OUT_ABOVE_32(~m68ki_read_32(ea));

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_not_32_pi(void)
{
	enum { CYC = 20 };
	uint ea = EA_AY_PI_32();
	uint res = MASK_OUT_ABOVE_32(~m68ki_read_32(ea));

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_not_32_pd(void)
{
	enum { CYC = 22 };
	uint ea = EA_AY_PD_32();
	uint res = MASK_OUT_ABOVE_32(~m68ki_read_32(ea));

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_not_32_di(void)
{
	enum { CYC = 24 };
	uint ea = EA_AY_DI_32();
	uint res = MASK_OUT_ABOVE_32(~m68ki_read_32(ea));

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_not_32_ix(void)
{
	enum { CYC = 26 };
	uint ea = EA_AY_IX_32();
	uint res = MASK_OUT_ABOVE_32(~m68ki_read_32(ea));

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_not_32_aw(void)
{
	enum { CYC = 24 };
	uint ea = EA_AW_32();
	uint res = MASK_OUT_ABOVE_32(~m68ki_read_32(ea));

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_not_32_al(void)
{
	enum { CYC = 28 };
	uint ea = EA_AL_32();
	uint res = MASK_OUT_ABOVE_32(~m68ki_read_32(ea));

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_8_er_d(void)
{
	enum { CYC = 4 };
	uint res = MASK_OUT_ABOVE_8((DX |= MASK_OUT_ABOVE_8(DY)));

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_8_er_ai(void)
{
	enum { CYC = 8 };
	uint res = MASK_OUT_ABOVE_8((DX |= OPER_AY_AI_8()));

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_8_er_pi(void)
{
	enum { CYC = 8 };
	uint res = MASK_OUT_ABOVE_8((DX |= OPER_AY_PI_8()));

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_8_er_pi7(void)
{
	enum { CYC = 8 };
	uint res = MASK_OUT_ABOVE_8((DX |= OPER_A7_PI_8()));

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_8_er_pd(void)
{
	enum { CYC = 10 };
	uint res = MASK_OUT_ABOVE_8((DX |= OPER_AY_PD_8()));

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_8_er_pd7(void)
{
	enum { CYC = 10 };
	uint res = MASK_OUT_ABOVE_8((DX |= OPER_A7_PD_8()));

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_8_er_di(void)
{
	enum { CYC = 12 };
	uint res = MASK_OUT_ABOVE_8((DX |= OPER_AY_DI_8()));

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_8_er_ix(void)
{
	enum { CYC = 14 };
	uint res = MASK_OUT_ABOVE_8((DX |= OPER_AY_IX_8()));

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_8_er_aw(void)
{
	enum { CYC = 12 };
	uint res = MASK_OUT_ABOVE_8((DX |= OPER_AW_8()));

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_8_er_al(void)
{
	enum { CYC = 16 };
	uint res = MASK_OUT_ABOVE_8((DX |= OPER_AL_8()));

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_8_er_pcdi(void)
{
	enum { CYC = 12 };
	uint res = MASK_OUT_ABOVE_8((DX |= OPER_PCDI_8()));

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_8_er_pcix(void)
{
	enum { CYC = 14 };
	uint res = MASK_OUT_ABOVE_8((DX |= OPER_PCIX_8()));

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_8_er_i(void)
{
	enum { CYC = 8 };
	uint res = MASK_OUT_ABOVE_8((DX |= OPER_I_8()));

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_16_er_d(void)
{
	enum { CYC = 4 };
	uint res = MASK_OUT_ABOVE_16((DX |= MASK_OUT_ABOVE_16(DY)));

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_16_er_ai(void)
{
	enum { CYC = 8 };
	uint res = MASK_OUT_ABOVE_16((DX |= OPER_AY_AI_16()));

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_16_er_pi(void)
{
	enum { CYC = 8 };
	uint res = MASK_OUT_ABOVE_16((DX |= OPER_AY_PI_16()));

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_16_er_pd(void)
{
	enum { CYC = 10 };
	uint res = MASK_OUT_ABOVE_16((DX |= OPER_AY_PD_16()));

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_16_er_di(void)
{
	enum { CYC = 12 };
	uint res = MASK_OUT_ABOVE_16((DX |= OPER_AY_DI_16()));

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_16_er_ix(void)
{
	enum { CYC = 14 };
	uint res = MASK_OUT_ABOVE_16((DX |= OPER_AY_IX_16()));

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_16_er_aw(void)
{
	enum { CYC = 12 };
	uint res = MASK_OUT_ABOVE_16((DX |= OPER_AW_16()));

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_16_er_al(void)
{
	enum { CYC = 16 };
	uint res = MASK_OUT_ABOVE_16((DX |= OPER_AL_16()));

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_16_er_pcdi(void)
{
	enum { CYC = 12 };
	uint res = MASK_OUT_ABOVE_16((DX |= OPER_PCDI_16()));

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_16_er_pcix(void)
{
	enum { CYC = 14 };
	uint res = MASK_OUT_ABOVE_16((DX |= OPER_PCIX_16()));

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_16_er_i(void)
{
	enum { CYC = 8 };
	uint res = MASK_OUT_ABOVE_16((DX |= OPER_I_16()));

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_32_er_d(void)
{
	enum { CYC = 8 };
	uint res = DX |= DY;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_32_er_ai(void)
{
	enum { CYC = 14 };
	uint res = DX |= OPER_AY_AI_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_32_er_pi(void)
{
	enum { CYC = 14 };
	uint res = DX |= OPER_AY_PI_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_32_er_pd(void)
{
	enum { CYC = 16 };
	uint res = DX |= OPER_AY_PD_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_32_er_di(void)
{
	enum { CYC = 18 };
	uint res = DX |= OPER_AY_DI_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_32_er_ix(void)
{
	enum { CYC = 20 };
	uint res = DX |= OPER_AY_IX_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_32_er_aw(void)
{
	enum { CYC = 18 };
	uint res = DX |= OPER_AW_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_32_er_al(void)
{
	enum { CYC = 22 };
	uint res = DX |= OPER_AL_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_32_er_pcdi(void)
{
	enum { CYC = 18 };
	uint res = DX |= OPER_PCDI_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_32_er_pcix(void)
{
	enum { CYC = 20 };
	uint res = DX |= OPER_PCIX_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_32_er_i(void)
{
	enum { CYC = 16 };
	uint res = DX |= OPER_I_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_8_re_ai(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_AI_8();
	uint res = MASK_OUT_ABOVE_8(DX | m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_8_re_pi(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_PI_8();
	uint res = MASK_OUT_ABOVE_8(DX | m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_8_re_pi7(void)
{
	enum { CYC = 12 };
	uint ea = EA_A7_PI_8();
	uint res = MASK_OUT_ABOVE_8(DX | m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_8_re_pd(void)
{
	enum { CYC = 14 };
	uint ea = EA_AY_PD_8();
	uint res = MASK_OUT_ABOVE_8(DX | m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_8_re_pd7(void)
{
	enum { CYC = 14 };
	uint ea = EA_A7_PD_8();
	uint res = MASK_OUT_ABOVE_8(DX | m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_8_re_di(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_DI_8();
	uint res = MASK_OUT_ABOVE_8(DX | m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_8_re_ix(void)
{
	enum { CYC = 18 };
	uint ea = EA_AY_IX_8();
	uint res = MASK_OUT_ABOVE_8(DX | m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_8_re_aw(void)
{
	enum { CYC = 16 };
	uint ea = EA_AW_8();
	uint res = MASK_OUT_ABOVE_8(DX | m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_8_re_al(void)
{
	enum { CYC = 20 };
	uint ea = EA_AL_8();
	uint res = MASK_OUT_ABOVE_8(DX | m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_16_re_ai(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_AI_16();
	uint res = MASK_OUT_ABOVE_16(DX | m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_16_re_pi(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_PI_16();
	uint res = MASK_OUT_ABOVE_16(DX | m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_16_re_pd(void)
{
	enum { CYC = 14 };
	uint ea = EA_AY_PD_16();
	uint res = MASK_OUT_ABOVE_16(DX | m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_16_re_di(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_DI_16();
	uint res = MASK_OUT_ABOVE_16(DX | m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_16_re_ix(void)
{
	enum { CYC = 18 };
	uint ea = EA_AY_IX_16();
	uint res = MASK_OUT_ABOVE_16(DX | m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_16_re_aw(void)
{
	enum { CYC = 16 };
	uint ea = EA_AW_16();
	uint res = MASK_OUT_ABOVE_16(DX | m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_16_re_al(void)
{
	enum { CYC = 20 };
	uint ea = EA_AL_16();
	uint res = MASK_OUT_ABOVE_16(DX | m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_32_re_ai(void)
{
	enum { CYC = 20 };
	uint ea = EA_AY_AI_32();
	uint res = DX | m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_32_re_pi(void)
{
	enum { CYC = 20 };
	uint ea = EA_AY_PI_32();
	uint res = DX | m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_32_re_pd(void)
{
	enum { CYC = 22 };
	uint ea = EA_AY_PD_32();
	uint res = DX | m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_32_re_di(void)
{
	enum { CYC = 24 };
	uint ea = EA_AY_DI_32();
	uint res = DX | m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_32_re_ix(void)
{
	enum { CYC = 26 };
	uint ea = EA_AY_IX_32();
	uint res = DX | m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_32_re_aw(void)
{
	enum { CYC = 24 };
	uint ea = EA_AW_32();
	uint res = DX | m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_or_32_re_al(void)
{
	enum { CYC = 28 };
	uint ea = EA_AL_32();
	uint res = DX | m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ori_16_toc(void)
{
	enum { CYC = 20 };
	m68ki_set_ccr(m68ki_get_ccr() | OPER_I_8());
	return CYC;
}

static int op_ori_16_tos(void)
{
	enum { CYC = 20 };
	if(FLAG_S)
	{
		uint src = OPER_I_16();
		m68ki_trace_t0();
		m68ki_set_sr(m68ki_get_sr() | src);
		return CYC;
	}
	m68ki_exception_privilege_violation();
	return CYC;
}

static int op_ori_8_d(void)
{
	enum { CYC = 8 };
	uint res = MASK_OUT_ABOVE_8((DY |= OPER_I_8()));

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ori_8_ai(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_8();
	uint ea = EA_AY_AI_8();
	uint res = MASK_OUT_ABOVE_8(src | m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ori_8_pi(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_8();
	uint ea = EA_AY_PI_8();
	uint res = MASK_OUT_ABOVE_8(src | m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ori_8_pi7(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_8();
	uint ea = EA_A7_PI_8();
	uint res = MASK_OUT_ABOVE_8(src | m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ori_8_pd(void)
{
	enum { CYC = 18 };
	uint src = OPER_I_8();
	uint ea = EA_AY_PD_8();
	uint res = MASK_OUT_ABOVE_8(src | m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ori_8_pd7(void)
{
	enum { CYC = 18 };
	uint src = OPER_I_8();
	uint ea = EA_A7_PD_8();
	uint res = MASK_OUT_ABOVE_8(src | m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ori_8_di(void)
{
	enum { CYC = 20 };
	uint src = OPER_I_8();
	uint ea = EA_AY_DI_8();
	uint res = MASK_OUT_ABOVE_8(src | m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ori_8_ix(void)
{
	enum { CYC = 22 };
	uint src = OPER_I_8();
	uint ea = EA_AY_IX_8();
	uint res = MASK_OUT_ABOVE_8(src | m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ori_8_aw(void)
{
	enum { CYC = 20 };
	uint src = OPER_I_8();
	uint ea = EA_AW_8();
	uint res = MASK_OUT_ABOVE_8(src | m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ori_8_al(void)
{
	enum { CYC = 24 };
	uint src = OPER_I_8();
	uint ea = EA_AL_8();
	uint res = MASK_OUT_ABOVE_8(src | m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ori_16_d(void)
{
	enum { CYC = 8 };
	uint res = MASK_OUT_ABOVE_16(DY |= OPER_I_16());

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ori_16_ai(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_16();
	uint ea = EA_AY_AI_16();
	uint res = MASK_OUT_ABOVE_16(src | m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ori_16_pi(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_16();
	uint ea = EA_AY_PI_16();
	uint res = MASK_OUT_ABOVE_16(src | m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ori_16_pd(void)
{
	enum { CYC = 18 };
	uint src = OPER_I_16();
	uint ea = EA_AY_PD_16();
	uint res = MASK_OUT_ABOVE_16(src | m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ori_16_di(void)
{
	enum { CYC = 20 };
	uint src = OPER_I_16();
	uint ea = EA_AY_DI_16();
	uint res = MASK_OUT_ABOVE_16(src | m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ori_16_ix(void)
{
	enum { CYC = 22 };
	uint src = OPER_I_16();
	uint ea = EA_AY_IX_16();
	uint res = MASK_OUT_ABOVE_16(src | m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ori_16_aw(void)
{
	enum { CYC = 20 };
	uint src = OPER_I_16();
	uint ea = EA_AW_16();
	uint res = MASK_OUT_ABOVE_16(src | m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ori_16_al(void)
{
	enum { CYC = 24 };
	uint src = OPER_I_16();
	uint ea = EA_AL_16();
	uint res = MASK_OUT_ABOVE_16(src | m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ori_32_d(void)
{
	enum { CYC = 16 };
	uint res = DY |= OPER_I_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ori_32_ai(void)
{
	enum { CYC = 28 };
	uint src = OPER_I_32();
	uint ea = EA_AY_AI_32();
	uint res = src | m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ori_32_pi(void)
{
	enum { CYC = 28 };
	uint src = OPER_I_32();
	uint ea = EA_AY_PI_32();
	uint res = src | m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ori_32_pd(void)
{
	enum { CYC = 30 };
	uint src = OPER_I_32();
	uint ea = EA_AY_PD_32();
	uint res = src | m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ori_32_di(void)
{
	enum { CYC = 32 };
	uint src = OPER_I_32();
	uint ea = EA_AY_DI_32();
	uint res = src | m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ori_32_ix(void)
{
	enum { CYC = 34 };
	uint src = OPER_I_32();
	uint ea = EA_AY_IX_32();
	uint res = src | m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ori_32_aw(void)
{
	enum { CYC = 32 };
	uint src = OPER_I_32();
	uint ea = EA_AW_32();
	uint res = src | m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ori_32_al(void)
{
	enum { CYC = 36 };
	uint src = OPER_I_32();
	uint ea = EA_AL_32();
	uint res = src | m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_pea_32_ai(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_AI_32();

	m68ki_push_32(ea);
	return CYC;
}

static int op_pea_32_di(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_DI_32();

	m68ki_push_32(ea);
	return CYC;
}

static int op_pea_32_ix(void)
{
	enum { CYC = 20 };
	uint ea = EA_AY_IX_32();

	m68ki_push_32(ea);
	return CYC;
}

static int op_pea_32_aw(void)
{
	enum { CYC = 16 };
	uint ea = EA_AW_32();

	m68ki_push_32(ea);
	return CYC;
}

static int op_pea_32_al(void)
{
	enum { CYC = 20 };
	uint ea = EA_AL_32();

	m68ki_push_32(ea);
	return CYC;
}

static int op_pea_32_pcdi(void)
{
	enum { CYC = 16 };
	uint ea = EA_PCDI_32();

	m68ki_push_32(ea);
	return CYC;
}

static int op_pea_32_pcix(void)
{
	enum { CYC = 20 };
	uint ea = EA_PCIX_32();

	m68ki_push_32(ea);
	return CYC;
}

static int op_reset(void)
{
	enum { CYC = 0 };
	if(FLAG_S)
	{
		m68ki_output_reset();
		USE_CYCLES(CYC_RESET);
		return CYC;
	}
	m68ki_exception_privilege_violation();
	return CYC;
}

static int op_ror_8_s(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint orig_shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint shift = orig_shift & 7;
	uint src = MASK_OUT_ABOVE_8(*r_dst);
	uint res = ROR_8(src, shift);

	if(orig_shift != 0)
		USE_CYCLES(orig_shift<<CYC_SHIFT);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = src << (9-orig_shift);
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ror_16_s(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = MASK_OUT_ABOVE_16(*r_dst);
	uint res = ROR_16(src, shift);

	if(shift != 0)
		USE_CYCLES(shift<<CYC_SHIFT);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = src << (9-shift);
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ror_32_s(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint64 src = *r_dst;
	uint res = ROR_32(src, shift);

	if(shift != 0)
		USE_CYCLES(shift<<CYC_SHIFT);

	*r_dst = res;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = src << (9-shift);
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ror_8_r(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint orig_shift = DX & 0x3f;
	uint shift = orig_shift & 7;
	uint src = MASK_OUT_ABOVE_8(*r_dst);
	uint res = ROR_8(src, shift);

	if(orig_shift != 0)
	{
		USE_CYCLES(orig_shift<<CYC_SHIFT);

		*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;
		FLAG_C = src << (8-((shift-1)&7));
		FLAG_N = NFLAG_8(res);
		FLAG_Z = res;
		FLAG_V = VFLAG_CLEAR;
		return CYC;
	}

	FLAG_C = CFLAG_CLEAR;
	FLAG_N = NFLAG_8(src);
	FLAG_Z = src;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ror_16_r(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint orig_shift = DX & 0x3f;
	uint shift = orig_shift & 15;
	uint src = MASK_OUT_ABOVE_16(*r_dst);
	uint res = ROR_16(src, shift);

	if(orig_shift != 0)
	{
		USE_CYCLES(orig_shift<<CYC_SHIFT);

		*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
		FLAG_C = (src >> ((shift - 1) & 15)) << 8;
		FLAG_N = NFLAG_16(res);
		FLAG_Z = res;
		FLAG_V = VFLAG_CLEAR;
		return CYC;
	}

	FLAG_C = CFLAG_CLEAR;
	FLAG_N = NFLAG_16(src);
	FLAG_Z = src;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ror_32_r(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DY;
	uint orig_shift = DX & 0x3f;
	uint shift = orig_shift & 31;
	uint64 src = *r_dst;
	uint res = ROR_32(src, shift);

	if(orig_shift != 0)
	{
		USE_CYCLES(orig_shift<<CYC_SHIFT);

		*r_dst = res;
		FLAG_C = (src >> ((shift - 1) & 31)) << 8;
		FLAG_N = NFLAG_32(res);
		FLAG_Z = res;
		FLAG_V = VFLAG_CLEAR;
		return CYC;
	}

	FLAG_C = CFLAG_CLEAR;
	FLAG_N = NFLAG_32(src);
	FLAG_Z = src;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ror_16_ai(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_AI_16();
	uint src = m68ki_read_16(ea);
	uint res = ROR_16(src, 1);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = src << 8;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ror_16_pi(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_PI_16();
	uint src = m68ki_read_16(ea);
	uint res = ROR_16(src, 1);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = src << 8;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ror_16_pd(void)
{
	enum { CYC = 14 };
	uint ea = EA_AY_PD_16();
	uint src = m68ki_read_16(ea);
	uint res = ROR_16(src, 1);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = src << 8;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ror_16_di(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_DI_16();
	uint src = m68ki_read_16(ea);
	uint res = ROR_16(src, 1);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = src << 8;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ror_16_ix(void)
{
	enum { CYC = 18 };
	uint ea = EA_AY_IX_16();
	uint src = m68ki_read_16(ea);
	uint res = ROR_16(src, 1);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = src << 8;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ror_16_aw(void)
{
	enum { CYC = 16 };
	uint ea = EA_AW_16();
	uint src = m68ki_read_16(ea);
	uint res = ROR_16(src, 1);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = src << 8;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_ror_16_al(void)
{
	enum { CYC = 20 };
	uint ea = EA_AL_16();
	uint src = m68ki_read_16(ea);
	uint res = ROR_16(src, 1);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = src << 8;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_rol_8_s(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint orig_shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint shift = orig_shift & 7;
	uint src = MASK_OUT_ABOVE_8(*r_dst);
	uint res = ROL_8(src, shift);

	if(orig_shift != 0)
		USE_CYCLES(orig_shift<<CYC_SHIFT);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = src << orig_shift;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_rol_16_s(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = MASK_OUT_ABOVE_16(*r_dst);
	uint res = ROL_16(src, shift);

	if(shift != 0)
		USE_CYCLES(shift<<CYC_SHIFT);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = src >> (8-shift);
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_rol_32_s(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint64 src = *r_dst;
	uint res = ROL_32(src, shift);

	if(shift != 0)
		USE_CYCLES(shift<<CYC_SHIFT);

	*r_dst = res;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = src >> (24-shift);
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_rol_8_r(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint orig_shift = DX & 0x3f;
	uint shift = orig_shift & 7;
	uint src = MASK_OUT_ABOVE_8(*r_dst);
	uint res = ROL_8(src, shift);

	if(orig_shift != 0)
	{
		USE_CYCLES(orig_shift<<CYC_SHIFT);

		if(shift != 0)
		{
			*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;
			FLAG_C = src << shift;
			FLAG_N = NFLAG_8(res);
			FLAG_Z = res;
			FLAG_V = VFLAG_CLEAR;
			return CYC;
		}
		FLAG_C = (src & 1)<<8;
		FLAG_N = NFLAG_8(src);
		FLAG_Z = src;
		FLAG_V = VFLAG_CLEAR;
		return CYC;
	}

	FLAG_C = CFLAG_CLEAR;
	FLAG_N = NFLAG_8(src);
	FLAG_Z = src;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_rol_16_r(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint orig_shift = DX & 0x3f;
	uint shift = orig_shift & 15;
	uint src = MASK_OUT_ABOVE_16(*r_dst);
	uint res = MASK_OUT_ABOVE_16(ROL_16(src, shift));

	if(orig_shift != 0)
	{
		USE_CYCLES(orig_shift<<CYC_SHIFT);

		if(shift != 0)
		{
			*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
			FLAG_C = (src << shift) >> 8;
			FLAG_N = NFLAG_16(res);
			FLAG_Z = res;
			FLAG_V = VFLAG_CLEAR;
			return CYC;
		}
		FLAG_C = (src & 1)<<8;
		FLAG_N = NFLAG_16(src);
		FLAG_Z = src;
		FLAG_V = VFLAG_CLEAR;
		return CYC;
	}

	FLAG_C = CFLAG_CLEAR;
	FLAG_N = NFLAG_16(src);
	FLAG_Z = src;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_rol_32_r(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DY;
	uint orig_shift = DX & 0x3f;
	uint shift = orig_shift & 31;
	uint64 src = *r_dst;
	uint res = ROL_32(src, shift);

	if(orig_shift != 0)
	{
		USE_CYCLES(orig_shift<<CYC_SHIFT);

		*r_dst = res;

		FLAG_C = (src >> ((32 - shift) & 0x1f)) << 8;
		FLAG_N = NFLAG_32(res);
		FLAG_Z = res;
		FLAG_V = VFLAG_CLEAR;
		return CYC;
	}

	FLAG_C = CFLAG_CLEAR;
	FLAG_N = NFLAG_32(src);
	FLAG_Z = src;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_rol_16_ai(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_AI_16();
	uint src = m68ki_read_16(ea);
	uint res = MASK_OUT_ABOVE_16(ROL_16(src, 1));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = src >> 7;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_rol_16_pi(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_PI_16();
	uint src = m68ki_read_16(ea);
	uint res = MASK_OUT_ABOVE_16(ROL_16(src, 1));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = src >> 7;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_rol_16_pd(void)
{
	enum { CYC = 14 };
	uint ea = EA_AY_PD_16();
	uint src = m68ki_read_16(ea);
	uint res = MASK_OUT_ABOVE_16(ROL_16(src, 1));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = src >> 7;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_rol_16_di(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_DI_16();
	uint src = m68ki_read_16(ea);
	uint res = MASK_OUT_ABOVE_16(ROL_16(src, 1));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = src >> 7;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_rol_16_ix(void)
{
	enum { CYC = 18 };
	uint ea = EA_AY_IX_16();
	uint src = m68ki_read_16(ea);
	uint res = MASK_OUT_ABOVE_16(ROL_16(src, 1));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = src >> 7;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_rol_16_aw(void)
{
	enum { CYC = 16 };
	uint ea = EA_AW_16();
	uint src = m68ki_read_16(ea);
	uint res = MASK_OUT_ABOVE_16(ROL_16(src, 1));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = src >> 7;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_rol_16_al(void)
{
	enum { CYC = 20 };
	uint ea = EA_AL_16();
	uint src = m68ki_read_16(ea);
	uint res = MASK_OUT_ABOVE_16(ROL_16(src, 1));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = src >> 7;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_roxr_8_s(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = MASK_OUT_ABOVE_8(*r_dst);
	uint res = ROR_9(src | (XFLAG_AS_1() << 8), shift);

	if(shift != 0)
		USE_CYCLES(shift<<CYC_SHIFT);

	FLAG_C = FLAG_X = res;
	res = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_roxr_16_s(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = MASK_OUT_ABOVE_16(*r_dst);
	uint res = ROR_17(src | (XFLAG_AS_1() << 16), shift);

	if(shift != 0)
		USE_CYCLES(shift<<CYC_SHIFT);

	FLAG_C = FLAG_X = res >> 8;
	res = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_roxr_32_s(void)
{
	enum { CYC = 8 };
#if M68K_USE_64_BIT

	uint*  r_dst = &DY;
	uint   shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint64 src   = *r_dst;
	uint64 res   = src | (((uint64)XFLAG_AS_1()) << 32);

	if(shift != 0)
		USE_CYCLES(shift<<CYC_SHIFT);

	res = ROR_33_64(res, shift);

	FLAG_C = FLAG_X = res >> 24;
	res = MASK_OUT_ABOVE_32(res);

	*r_dst =  res;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;

#else

	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = *r_dst;
	uint res = MASK_OUT_ABOVE_32((ROR_33(src, shift) & ~(1 << (32 - shift))) | (XFLAG_AS_1() << (32 - shift)));
	uint new_x_flag = src & (1 << (shift - 1));

	if(shift != 0)
		USE_CYCLES(shift<<CYC_SHIFT);

	*r_dst = res;

	FLAG_C = FLAG_X = (new_x_flag != 0)<<8;
	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;

#endif
	return CYC;
}

static int op_roxr_8_r(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint orig_shift = DX & 0x3f;

	if(orig_shift != 0)
	{
		uint shift = orig_shift % 9;
		uint src   = MASK_OUT_ABOVE_8(*r_dst);
		uint res   = ROR_9(src | (XFLAG_AS_1() << 8), shift);

		USE_CYCLES(orig_shift<<CYC_SHIFT);

		FLAG_C = FLAG_X = res;
		res = MASK_OUT_ABOVE_8(res);

		*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;
		FLAG_N = NFLAG_8(res);
		FLAG_Z = res;
		FLAG_V = VFLAG_CLEAR;
		return CYC;
	}

	FLAG_C = FLAG_X;
	FLAG_N = NFLAG_8(*r_dst);
	FLAG_Z = MASK_OUT_ABOVE_8(*r_dst);
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_roxr_16_r(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint orig_shift = DX & 0x3f;

	if(orig_shift != 0)
	{
		uint shift = orig_shift % 17;
		uint src   = MASK_OUT_ABOVE_16(*r_dst);
		uint res   = ROR_17(src | (XFLAG_AS_1() << 16), shift);

		USE_CYCLES(orig_shift<<CYC_SHIFT);

		FLAG_C = FLAG_X = res >> 8;
		res = MASK_OUT_ABOVE_16(res);

		*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
		FLAG_N = NFLAG_16(res);
		FLAG_Z = res;
		FLAG_V = VFLAG_CLEAR;
		return CYC;
	}

	FLAG_C = FLAG_X;
	FLAG_N = NFLAG_16(*r_dst);
	FLAG_Z = MASK_OUT_ABOVE_16(*r_dst);
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_roxr_32_r(void)
{
	enum { CYC = 8 };
#if M68K_USE_64_BIT

	uint*  r_dst = &DY;
	uint   orig_shift = DX & 0x3f;

	if(orig_shift != 0)
	{
		uint   shift = orig_shift % 33;
		uint64 src   = *r_dst;
		uint64 res   = src | (((uint64)XFLAG_AS_1()) << 32);

		res = ROR_33_64(res, shift);

		USE_CYCLES(orig_shift<<CYC_SHIFT);

		FLAG_C = FLAG_X = res >> 24;
		res = MASK_OUT_ABOVE_32(res);

		*r_dst = res;
		FLAG_N = NFLAG_32(res);
		FLAG_Z = res;
		FLAG_V = VFLAG_CLEAR;
		return CYC;
	}

	FLAG_C = FLAG_X;
	FLAG_N = NFLAG_32(*r_dst);
	FLAG_Z = *r_dst;
	FLAG_V = VFLAG_CLEAR;

#else

	uint* r_dst = &DY;
	uint orig_shift = DX & 0x3f;
	uint shift = orig_shift % 33;
	uint src = *r_dst;
	uint res = MASK_OUT_ABOVE_32((ROR_33(src, shift) & ~(1 << (32 - shift))) | (XFLAG_AS_1() << (32 - shift)));
	uint new_x_flag = src & (1 << (shift - 1));

	if(orig_shift != 0)
		USE_CYCLES(orig_shift<<CYC_SHIFT);

	if(shift != 0)
	{
		*r_dst = res;
		FLAG_X = (new_x_flag != 0)<<8;
	}
	else
		res = src;
	FLAG_C = FLAG_X;
	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;

#endif
	return CYC;
}

static int op_roxr_16_ai(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_AI_16();
	uint src = m68ki_read_16(ea);
	uint res = ROR_17(src | (XFLAG_AS_1() << 16), 1);

	FLAG_C = FLAG_X = res >> 8;
	res = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_roxr_16_pi(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_PI_16();
	uint src = m68ki_read_16(ea);
	uint res = ROR_17(src | (XFLAG_AS_1() << 16), 1);

	FLAG_C = FLAG_X = res >> 8;
	res = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_roxr_16_pd(void)
{
	enum { CYC = 14 };
	uint ea = EA_AY_PD_16();
	uint src = m68ki_read_16(ea);
	uint res = ROR_17(src | (XFLAG_AS_1() << 16), 1);

	FLAG_C = FLAG_X = res >> 8;
	res = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_roxr_16_di(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_DI_16();
	uint src = m68ki_read_16(ea);
	uint res = ROR_17(src | (XFLAG_AS_1() << 16), 1);

	FLAG_C = FLAG_X = res >> 8;
	res = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_roxr_16_ix(void)
{
	enum { CYC = 18 };
	uint ea = EA_AY_IX_16();
	uint src = m68ki_read_16(ea);
	uint res = ROR_17(src | (XFLAG_AS_1() << 16), 1);

	FLAG_C = FLAG_X = res >> 8;
	res = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_roxr_16_aw(void)
{
	enum { CYC = 16 };
	uint ea = EA_AW_16();
	uint src = m68ki_read_16(ea);
	uint res = ROR_17(src | (XFLAG_AS_1() << 16), 1);

	FLAG_C = FLAG_X = res >> 8;
	res = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_roxr_16_al(void)
{
	enum { CYC = 20 };
	uint ea = EA_AL_16();
	uint src = m68ki_read_16(ea);
	uint res = ROR_17(src | (XFLAG_AS_1() << 16), 1);

	FLAG_C = FLAG_X = res >> 8;
	res = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_roxl_8_s(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = MASK_OUT_ABOVE_8(*r_dst);
	uint res = ROL_9(src | (XFLAG_AS_1() << 8), shift);

	if(shift != 0)
		USE_CYCLES(shift<<CYC_SHIFT);

	FLAG_C = FLAG_X = res;
	res = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_roxl_16_s(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = MASK_OUT_ABOVE_16(*r_dst);
	uint res = ROL_17(src | (XFLAG_AS_1() << 16), shift);

	if(shift != 0)
		USE_CYCLES(shift<<CYC_SHIFT);

	FLAG_C = FLAG_X = res >> 8;
	res = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_roxl_32_s(void)
{
	enum { CYC = 8 };
#if M68K_USE_64_BIT

	uint*  r_dst = &DY;
	uint   shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint64 src   = *r_dst;
	uint64 res   = src | (((uint64)XFLAG_AS_1()) << 32);

	if(shift != 0)
		USE_CYCLES(shift<<CYC_SHIFT);

	res = ROL_33_64(res, shift);

	FLAG_C = FLAG_X = res >> 24;
	res = MASK_OUT_ABOVE_32(res);

	*r_dst = res;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;

#else

	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = *r_dst;
	uint res = MASK_OUT_ABOVE_32((ROL_33(src, shift) & ~(1 << (shift - 1))) | (XFLAG_AS_1() << (shift - 1)));
	uint new_x_flag = src & (1 << (32 - shift));

	if(shift != 0)
		USE_CYCLES(shift<<CYC_SHIFT);

	*r_dst = res;

	FLAG_C = FLAG_X = (new_x_flag != 0)<<8;
	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;

#endif
	return CYC;
}

static int op_roxl_8_r(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint orig_shift = DX & 0x3f;


	if(orig_shift != 0)
	{
		uint shift = orig_shift % 9;
		uint src   = MASK_OUT_ABOVE_8(*r_dst);
		uint res   = ROL_9(src | (XFLAG_AS_1() << 8), shift);

		USE_CYCLES(orig_shift<<CYC_SHIFT);

		FLAG_C = FLAG_X = res;
		res = MASK_OUT_ABOVE_8(res);

		*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;
		FLAG_N = NFLAG_8(res);
		FLAG_Z = res;
		FLAG_V = VFLAG_CLEAR;
		return CYC;
	}

	FLAG_C = FLAG_X;
	FLAG_N = NFLAG_8(*r_dst);
	FLAG_Z = MASK_OUT_ABOVE_8(*r_dst);
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_roxl_16_r(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DY;
	uint orig_shift = DX & 0x3f;

	if(orig_shift != 0)
	{
		uint shift = orig_shift % 17;
		uint src   = MASK_OUT_ABOVE_16(*r_dst);
		uint res   = ROL_17(src | (XFLAG_AS_1() << 16), shift);

		USE_CYCLES(orig_shift<<CYC_SHIFT);

		FLAG_C = FLAG_X = res >> 8;
		res = MASK_OUT_ABOVE_16(res);

		*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
		FLAG_N = NFLAG_16(res);
		FLAG_Z = res;
		FLAG_V = VFLAG_CLEAR;
		return CYC;
	}

	FLAG_C = FLAG_X;
	FLAG_N = NFLAG_16(*r_dst);
	FLAG_Z = MASK_OUT_ABOVE_16(*r_dst);
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_roxl_32_r(void)
{
	enum { CYC = 8 };
#if M68K_USE_64_BIT

	uint*  r_dst = &DY;
	uint   orig_shift = DX & 0x3f;

	if(orig_shift != 0)
	{
		uint   shift = orig_shift % 33;
		uint64 src   = *r_dst;
		uint64 res   = src | (((uint64)XFLAG_AS_1()) << 32);

		res = ROL_33_64(res, shift);

		USE_CYCLES(orig_shift<<CYC_SHIFT);

		FLAG_C = FLAG_X = res >> 24;
		res = MASK_OUT_ABOVE_32(res);

		*r_dst = res;
		FLAG_N = NFLAG_32(res);
		FLAG_Z = res;
		FLAG_V = VFLAG_CLEAR;
		return CYC;
	}

	FLAG_C = FLAG_X;
	FLAG_N = NFLAG_32(*r_dst);
	FLAG_Z = *r_dst;
	FLAG_V = VFLAG_CLEAR;

#else

	uint* r_dst = &DY;
	uint orig_shift = DX & 0x3f;
	uint shift = orig_shift % 33;
	uint src = *r_dst;
	uint res = MASK_OUT_ABOVE_32((ROL_33(src, shift) & ~(1 << (shift - 1))) | (XFLAG_AS_1() << (shift - 1)));
	uint new_x_flag = src & (1 << (32 - shift));

	if(orig_shift != 0)
		USE_CYCLES(orig_shift<<CYC_SHIFT);

	if(shift != 0)
	{
		*r_dst = res;
		FLAG_X = (new_x_flag != 0)<<8;
	}
	else
		res = src;
	FLAG_C = FLAG_X;
	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;

#endif
	return CYC;
}

static int op_roxl_16_ai(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_AI_16();
	uint src = m68ki_read_16(ea);
	uint res = ROL_17(src | (XFLAG_AS_1() << 16), 1);

	FLAG_C = FLAG_X = res >> 8;
	res = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_roxl_16_pi(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_PI_16();
	uint src = m68ki_read_16(ea);
	uint res = ROL_17(src | (XFLAG_AS_1() << 16), 1);

	FLAG_C = FLAG_X = res >> 8;
	res = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_roxl_16_pd(void)
{
	enum { CYC = 14 };
	uint ea = EA_AY_PD_16();
	uint src = m68ki_read_16(ea);
	uint res = ROL_17(src | (XFLAG_AS_1() << 16), 1);

	FLAG_C = FLAG_X = res >> 8;
	res = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_roxl_16_di(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_DI_16();
	uint src = m68ki_read_16(ea);
	uint res = ROL_17(src | (XFLAG_AS_1() << 16), 1);

	FLAG_C = FLAG_X = res >> 8;
	res = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_roxl_16_ix(void)
{
	enum { CYC = 18 };
	uint ea = EA_AY_IX_16();
	uint src = m68ki_read_16(ea);
	uint res = ROL_17(src | (XFLAG_AS_1() << 16), 1);

	FLAG_C = FLAG_X = res >> 8;
	res = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_roxl_16_aw(void)
{
	enum { CYC = 16 };
	uint ea = EA_AW_16();
	uint src = m68ki_read_16(ea);
	uint res = ROL_17(src | (XFLAG_AS_1() << 16), 1);

	FLAG_C = FLAG_X = res >> 8;
	res = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_roxl_16_al(void)
{
	enum { CYC = 20 };
	uint ea = EA_AL_16();
	uint src = m68ki_read_16(ea);
	uint res = ROL_17(src | (XFLAG_AS_1() << 16), 1);

	FLAG_C = FLAG_X = res >> 8;
	res = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_rte_32(void)
{
	enum { CYC = 20 };
	if(!FLAG_S)
	{
		m68ki_exception_privilege_violation();
		return CYC;
	}
	uint new_sr = m68ki_pull_16();
	m68ki_jump(m68ki_pull_32());
	m68ki_set_sr(new_sr);
	return CYC;
}

static int op_rtr_32(void)
{
	enum { CYC = 20 };
	m68ki_trace_t0();
	m68ki_set_ccr(m68ki_pull_16());
	m68ki_jump(m68ki_pull_32());
	return CYC;
}

static int op_rts_32(void)
{
	enum { CYC = 16 };
	m68ki_trace_t0();
	m68ki_jump(m68ki_pull_32());
	return CYC;
}

static int op_sbcd_8_rr(void)
{
	enum { CYC = 6 };
	uint* r_dst = &DX;
	*r_dst = MASK_OUT_BELOW_8(*r_dst) | m68ki_sbcd(*r_dst, DY);
	return CYC;
}

static int op_sbcd_8_mm_ax7(void)
{
	enum { CYC = 18 };
	uint src = OPER_AY_PD_8();
	uint ea  = EA_A7_PD_8();
	m68ki_write_8(ea, m68ki_sbcd(m68ki_read_8(ea), src));
	return CYC;
}

static int op_sbcd_8_mm_ay7(void)
{
	enum { CYC = 18 };
	uint src = OPER_A7_PD_8();
	uint ea  = EA_AX_PD_8();
	m68ki_write_8(ea, m68ki_sbcd(m68ki_read_8(ea), src));
	return CYC;
}

static int op_sbcd_8_mm_axy7(void)
{
	enum { CYC = 18 };
	uint src = OPER_A7_PD_8();
	uint ea  = EA_A7_PD_8();
	m68ki_write_8(ea, m68ki_sbcd(m68ki_read_8(ea), src));
	return CYC;
}

static int op_sbcd_8_mm(void)
{
	enum { CYC = 18 };
	uint src = OPER_AY_PD_8();
	uint ea  = EA_AX_PD_8();
	m68ki_write_8(ea, m68ki_sbcd(m68ki_read_8(ea), src));
	return CYC;
}

static int op_st_8_d(void)
{
	enum { CYC = 6 };
	DY |= 0xff;
	return CYC;
}

static int op_st_8_ai(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_AI_8(), 0xff);
	return CYC;
}

static int op_st_8_pi(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_PI_8(), 0xff);
	return CYC;
}

static int op_st_8_pi7(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_A7_PI_8(), 0xff);
	return CYC;
}

static int op_st_8_pd(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_AY_PD_8(), 0xff);
	return CYC;
}

static int op_st_8_pd7(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_A7_PD_8(), 0xff);
	return CYC;
}

static int op_st_8_di(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AY_DI_8(), 0xff);
	return CYC;
}

static int op_st_8_ix(void)
{
	enum { CYC = 18 };
	m68ki_write_8(EA_AY_IX_8(), 0xff);
	return CYC;
}

static int op_st_8_aw(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AW_8(), 0xff);
	return CYC;
}

static int op_st_8_al(void)
{
	enum { CYC = 20 };
	m68ki_write_8(EA_AL_8(), 0xff);
	return CYC;
}

static int op_sf_8_d(void)
{
	enum { CYC = 4 };
	DY &= 0xffffff00;
	return CYC;
}

static int op_sf_8_ai(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_AI_8(), 0);
	return CYC;
}

static int op_sf_8_pi(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_PI_8(), 0);
	return CYC;
}

static int op_sf_8_pi7(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_A7_PI_8(), 0);
	return CYC;
}

static int op_sf_8_pd(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_AY_PD_8(), 0);
	return CYC;
}

static int op_sf_8_pd7(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_A7_PD_8(), 0);
	return CYC;
}

static int op_sf_8_di(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AY_DI_8(), 0);
	return CYC;
}

static int op_sf_8_ix(void)
{
	enum { CYC = 18 };
	m68ki_write_8(EA_AY_IX_8(), 0);
	return CYC;
}

static int op_sf_8_aw(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AW_8(), 0);
	return CYC;
}

static int op_sf_8_al(void)
{
	enum { CYC = 20 };
	m68ki_write_8(EA_AL_8(), 0);
	return CYC;
}

static int op_shi_8_d(void)
{
	enum { CYC = 4 };
	if(COND_HI())
	{
		DY |= 0xff;
		USE_CYCLES(CYC_SCC_R_TRUE);
		return CYC;
	}
	DY &= 0xffffff00;
	return CYC;
}

static int op_sls_8_d(void)
{
	enum { CYC = 4 };
	if(COND_LS())
	{
		DY |= 0xff;
		USE_CYCLES(CYC_SCC_R_TRUE);
		return CYC;
	}
	DY &= 0xffffff00;
	return CYC;
}

static int op_scc_8_d(void)
{
	enum { CYC = 4 };
	if(COND_CC())
	{
		DY |= 0xff;
		USE_CYCLES(CYC_SCC_R_TRUE);
		return CYC;
	}
	DY &= 0xffffff00;
	return CYC;
}

static int op_scs_8_d(void)
{
	enum { CYC = 4 };
	if(COND_CS())
	{
		DY |= 0xff;
		USE_CYCLES(CYC_SCC_R_TRUE);
		return CYC;
	}
	DY &= 0xffffff00;
	return CYC;
}

static int op_sne_8_d(void)
{
	enum { CYC = 4 };
	if(COND_NE())
	{
		DY |= 0xff;
		USE_CYCLES(CYC_SCC_R_TRUE);
		return CYC;
	}
	DY &= 0xffffff00;
	return CYC;
}

static int op_seq_8_d(void)
{
	enum { CYC = 4 };
	if(COND_EQ())
	{
		DY |= 0xff;
		USE_CYCLES(CYC_SCC_R_TRUE);
		return CYC;
	}
	DY &= 0xffffff00;
	return CYC;
}

static int op_svc_8_d(void)
{
	enum { CYC = 4 };
	if(COND_VC())
	{
		DY |= 0xff;
		USE_CYCLES(CYC_SCC_R_TRUE);
		return CYC;
	}
	DY &= 0xffffff00;
	return CYC;
}

static int op_svs_8_d(void)
{
	enum { CYC = 4 };
	if(COND_VS())
	{
		DY |= 0xff;
		USE_CYCLES(CYC_SCC_R_TRUE);
		return CYC;
	}
	DY &= 0xffffff00;
	return CYC;
}

static int op_spl_8_d(void)
{
	enum { CYC = 4 };
	if(COND_PL())
	{
		DY |= 0xff;
		USE_CYCLES(CYC_SCC_R_TRUE);
		return CYC;
	}
	DY &= 0xffffff00;
	return CYC;
}

static int op_smi_8_d(void)
{
	enum { CYC = 4 };
	if(COND_MI())
	{
		DY |= 0xff;
		USE_CYCLES(CYC_SCC_R_TRUE);
		return CYC;
	}
	DY &= 0xffffff00;
	return CYC;
}

static int op_sge_8_d(void)
{
	enum { CYC = 4 };
	if(COND_GE())
	{
		DY |= 0xff;
		USE_CYCLES(CYC_SCC_R_TRUE);
		return CYC;
	}
	DY &= 0xffffff00;
	return CYC;
}

static int op_slt_8_d(void)
{
	enum { CYC = 4 };
	if(COND_LT())
	{
		DY |= 0xff;
		USE_CYCLES(CYC_SCC_R_TRUE);
		return CYC;
	}
	DY &= 0xffffff00;
	return CYC;
}

static int op_sgt_8_d(void)
{
	enum { CYC = 4 };
	if(COND_GT())
	{
		DY |= 0xff;
		USE_CYCLES(CYC_SCC_R_TRUE);
		return CYC;
	}
	DY &= 0xffffff00;
	return CYC;
}

static int op_sle_8_d(void)
{
	enum { CYC = 4 };
	if(COND_LE())
	{
		DY |= 0xff;
		USE_CYCLES(CYC_SCC_R_TRUE);
		return CYC;
	}
	DY &= 0xffffff00;
	return CYC;
}

static int op_shi_8_ai(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_AI_8(), COND_HI() ? 0xff : 0);
	return CYC;
}

static int op_shi_8_pi(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_PI_8(), COND_HI() ? 0xff : 0);
	return CYC;
}

static int op_shi_8_pi7(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_A7_PI_8(), COND_HI() ? 0xff : 0);
	return CYC;
}

static int op_shi_8_pd(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_AY_PD_8(), COND_HI() ? 0xff : 0);
	return CYC;
}

static int op_shi_8_pd7(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_A7_PD_8(), COND_HI() ? 0xff : 0);
	return CYC;
}

static int op_shi_8_di(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AY_DI_8(), COND_HI() ? 0xff : 0);
	return CYC;
}

static int op_shi_8_ix(void)
{
	enum { CYC = 18 };
	m68ki_write_8(EA_AY_IX_8(), COND_HI() ? 0xff : 0);
	return CYC;
}

static int op_shi_8_aw(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AW_8(), COND_HI() ? 0xff : 0);
	return CYC;
}

static int op_shi_8_al(void)
{
	enum { CYC = 20 };
	m68ki_write_8(EA_AL_8(), COND_HI() ? 0xff : 0);
	return CYC;
}

static int op_sls_8_ai(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_AI_8(), COND_LS() ? 0xff : 0);
	return CYC;
}

static int op_sls_8_pi(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_PI_8(), COND_LS() ? 0xff : 0);
	return CYC;
}

static int op_sls_8_pi7(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_A7_PI_8(), COND_LS() ? 0xff : 0);
	return CYC;
}

static int op_sls_8_pd(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_AY_PD_8(), COND_LS() ? 0xff : 0);
	return CYC;
}

static int op_sls_8_pd7(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_A7_PD_8(), COND_LS() ? 0xff : 0);
	return CYC;
}

static int op_sls_8_di(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AY_DI_8(), COND_LS() ? 0xff : 0);
	return CYC;
}

static int op_sls_8_ix(void)
{
	enum { CYC = 18 };
	m68ki_write_8(EA_AY_IX_8(), COND_LS() ? 0xff : 0);
	return CYC;
}

static int op_sls_8_aw(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AW_8(), COND_LS() ? 0xff : 0);
	return CYC;
}

static int op_sls_8_al(void)
{
	enum { CYC = 20 };
	m68ki_write_8(EA_AL_8(), COND_LS() ? 0xff : 0);
	return CYC;
}

static int op_scc_8_ai(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_AI_8(), COND_CC() ? 0xff : 0);
	return CYC;
}

static int op_scc_8_pi(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_PI_8(), COND_CC() ? 0xff : 0);
	return CYC;
}

static int op_scc_8_pi7(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_A7_PI_8(), COND_CC() ? 0xff : 0);
	return CYC;
}

static int op_scc_8_pd(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_AY_PD_8(), COND_CC() ? 0xff : 0);
	return CYC;
}

static int op_scc_8_pd7(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_A7_PD_8(), COND_CC() ? 0xff : 0);
	return CYC;
}

static int op_scc_8_di(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AY_DI_8(), COND_CC() ? 0xff : 0);
	return CYC;
}

static int op_scc_8_ix(void)
{
	enum { CYC = 18 };
	m68ki_write_8(EA_AY_IX_8(), COND_CC() ? 0xff : 0);
	return CYC;
}

static int op_scc_8_aw(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AW_8(), COND_CC() ? 0xff : 0);
	return CYC;
}

static int op_scc_8_al(void)
{
	enum { CYC = 20 };
	m68ki_write_8(EA_AL_8(), COND_CC() ? 0xff : 0);
	return CYC;
}

static int op_scs_8_ai(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_AI_8(), COND_CS() ? 0xff : 0);
	return CYC;
}

static int op_scs_8_pi(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_PI_8(), COND_CS() ? 0xff : 0);
	return CYC;
}

static int op_scs_8_pi7(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_A7_PI_8(), COND_CS() ? 0xff : 0);
	return CYC;
}

static int op_scs_8_pd(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_AY_PD_8(), COND_CS() ? 0xff : 0);
	return CYC;
}

static int op_scs_8_pd7(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_A7_PD_8(), COND_CS() ? 0xff : 0);
	return CYC;
}

static int op_scs_8_di(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AY_DI_8(), COND_CS() ? 0xff : 0);
	return CYC;
}

static int op_scs_8_ix(void)
{
	enum { CYC = 18 };
	m68ki_write_8(EA_AY_IX_8(), COND_CS() ? 0xff : 0);
	return CYC;
}

static int op_scs_8_aw(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AW_8(), COND_CS() ? 0xff : 0);
	return CYC;
}

static int op_scs_8_al(void)
{
	enum { CYC = 20 };
	m68ki_write_8(EA_AL_8(), COND_CS() ? 0xff : 0);
	return CYC;
}

static int op_sne_8_ai(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_AI_8(), COND_NE() ? 0xff : 0);
	return CYC;
}

static int op_sne_8_pi(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_PI_8(), COND_NE() ? 0xff : 0);
	return CYC;
}

static int op_sne_8_pi7(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_A7_PI_8(), COND_NE() ? 0xff : 0);
	return CYC;
}

static int op_sne_8_pd(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_AY_PD_8(), COND_NE() ? 0xff : 0);
	return CYC;
}

static int op_sne_8_pd7(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_A7_PD_8(), COND_NE() ? 0xff : 0);
	return CYC;
}

static int op_sne_8_di(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AY_DI_8(), COND_NE() ? 0xff : 0);
	return CYC;
}

static int op_sne_8_ix(void)
{
	enum { CYC = 18 };
	m68ki_write_8(EA_AY_IX_8(), COND_NE() ? 0xff : 0);
	return CYC;
}

static int op_sne_8_aw(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AW_8(), COND_NE() ? 0xff : 0);
	return CYC;
}

static int op_sne_8_al(void)
{
	enum { CYC = 20 };
	m68ki_write_8(EA_AL_8(), COND_NE() ? 0xff : 0);
	return CYC;
}

static int op_seq_8_ai(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_AI_8(), COND_EQ() ? 0xff : 0);
	return CYC;
}

static int op_seq_8_pi(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_PI_8(), COND_EQ() ? 0xff : 0);
	return CYC;
}

static int op_seq_8_pi7(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_A7_PI_8(), COND_EQ() ? 0xff : 0);
	return CYC;
}

static int op_seq_8_pd(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_AY_PD_8(), COND_EQ() ? 0xff : 0);
	return CYC;
}

static int op_seq_8_pd7(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_A7_PD_8(), COND_EQ() ? 0xff : 0);
	return CYC;
}

static int op_seq_8_di(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AY_DI_8(), COND_EQ() ? 0xff : 0);
	return CYC;
}

static int op_seq_8_ix(void)
{
	enum { CYC = 18 };
	m68ki_write_8(EA_AY_IX_8(), COND_EQ() ? 0xff : 0);
	return CYC;
}

static int op_seq_8_aw(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AW_8(), COND_EQ() ? 0xff : 0);
	return CYC;
}

static int op_seq_8_al(void)
{
	enum { CYC = 20 };
	m68ki_write_8(EA_AL_8(), COND_EQ() ? 0xff : 0);
	return CYC;
}

static int op_svc_8_ai(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_AI_8(), COND_VC() ? 0xff : 0);
	return CYC;
}

static int op_svc_8_pi(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_PI_8(), COND_VC() ? 0xff : 0);
	return CYC;
}

static int op_svc_8_pi7(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_A7_PI_8(), COND_VC() ? 0xff : 0);
	return CYC;
}

static int op_svc_8_pd(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_AY_PD_8(), COND_VC() ? 0xff : 0);
	return CYC;
}

static int op_svc_8_pd7(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_A7_PD_8(), COND_VC() ? 0xff : 0);
	return CYC;
}

static int op_svc_8_di(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AY_DI_8(), COND_VC() ? 0xff : 0);
	return CYC;
}

static int op_svc_8_ix(void)
{
	enum { CYC = 18 };
	m68ki_write_8(EA_AY_IX_8(), COND_VC() ? 0xff : 0);
	return CYC;
}

static int op_svc_8_aw(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AW_8(), COND_VC() ? 0xff : 0);
	return CYC;
}

static int op_svc_8_al(void)
{
	enum { CYC = 20 };
	m68ki_write_8(EA_AL_8(), COND_VC() ? 0xff : 0);
	return CYC;
}

static int op_svs_8_ai(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_AI_8(), COND_VS() ? 0xff : 0);
	return CYC;
}

static int op_svs_8_pi(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_PI_8(), COND_VS() ? 0xff : 0);
	return CYC;
}

static int op_svs_8_pi7(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_A7_PI_8(), COND_VS() ? 0xff : 0);
	return CYC;
}

static int op_svs_8_pd(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_AY_PD_8(), COND_VS() ? 0xff : 0);
	return CYC;
}

static int op_svs_8_pd7(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_A7_PD_8(), COND_VS() ? 0xff : 0);
	return CYC;
}

static int op_svs_8_di(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AY_DI_8(), COND_VS() ? 0xff : 0);
	return CYC;
}

static int op_svs_8_ix(void)
{
	enum { CYC = 18 };
	m68ki_write_8(EA_AY_IX_8(), COND_VS() ? 0xff : 0);
	return CYC;
}

static int op_svs_8_aw(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AW_8(), COND_VS() ? 0xff : 0);
	return CYC;
}

static int op_svs_8_al(void)
{
	enum { CYC = 20 };
	m68ki_write_8(EA_AL_8(), COND_VS() ? 0xff : 0);
	return CYC;
}

static int op_spl_8_ai(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_AI_8(), COND_PL() ? 0xff : 0);
	return CYC;
}

static int op_spl_8_pi(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_PI_8(), COND_PL() ? 0xff : 0);
	return CYC;
}

static int op_spl_8_pi7(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_A7_PI_8(), COND_PL() ? 0xff : 0);
	return CYC;
}

static int op_spl_8_pd(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_AY_PD_8(), COND_PL() ? 0xff : 0);
	return CYC;
}

static int op_spl_8_pd7(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_A7_PD_8(), COND_PL() ? 0xff : 0);
	return CYC;
}

static int op_spl_8_di(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AY_DI_8(), COND_PL() ? 0xff : 0);
	return CYC;
}

static int op_spl_8_ix(void)
{
	enum { CYC = 18 };
	m68ki_write_8(EA_AY_IX_8(), COND_PL() ? 0xff : 0);
	return CYC;
}

static int op_spl_8_aw(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AW_8(), COND_PL() ? 0xff : 0);
	return CYC;
}

static int op_spl_8_al(void)
{
	enum { CYC = 20 };
	m68ki_write_8(EA_AL_8(), COND_PL() ? 0xff : 0);
	return CYC;
}

static int op_smi_8_ai(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_AI_8(), COND_MI() ? 0xff : 0);
	return CYC;
}

static int op_smi_8_pi(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_PI_8(), COND_MI() ? 0xff : 0);
	return CYC;
}

static int op_smi_8_pi7(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_A7_PI_8(), COND_MI() ? 0xff : 0);
	return CYC;
}

static int op_smi_8_pd(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_AY_PD_8(), COND_MI() ? 0xff : 0);
	return CYC;
}

static int op_smi_8_pd7(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_A7_PD_8(), COND_MI() ? 0xff : 0);
	return CYC;
}

static int op_smi_8_di(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AY_DI_8(), COND_MI() ? 0xff : 0);
	return CYC;
}

static int op_smi_8_ix(void)
{
	enum { CYC = 18 };
	m68ki_write_8(EA_AY_IX_8(), COND_MI() ? 0xff : 0);
	return CYC;
}

static int op_smi_8_aw(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AW_8(), COND_MI() ? 0xff : 0);
	return CYC;
}

static int op_smi_8_al(void)
{
	enum { CYC = 20 };
	m68ki_write_8(EA_AL_8(), COND_MI() ? 0xff : 0);
	return CYC;
}

static int op_sge_8_ai(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_AI_8(), COND_GE() ? 0xff : 0);
	return CYC;
}

static int op_sge_8_pi(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_PI_8(), COND_GE() ? 0xff : 0);
	return CYC;
}

static int op_sge_8_pi7(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_A7_PI_8(), COND_GE() ? 0xff : 0);
	return CYC;
}

static int op_sge_8_pd(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_AY_PD_8(), COND_GE() ? 0xff : 0);
	return CYC;
}

static int op_sge_8_pd7(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_A7_PD_8(), COND_GE() ? 0xff : 0);
	return CYC;
}

static int op_sge_8_di(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AY_DI_8(), COND_GE() ? 0xff : 0);
	return CYC;
}

static int op_sge_8_ix(void)
{
	enum { CYC = 18 };
	m68ki_write_8(EA_AY_IX_8(), COND_GE() ? 0xff : 0);
	return CYC;
}

static int op_sge_8_aw(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AW_8(), COND_GE() ? 0xff : 0);
	return CYC;
}

static int op_sge_8_al(void)
{
	enum { CYC = 20 };
	m68ki_write_8(EA_AL_8(), COND_GE() ? 0xff : 0);
	return CYC;
}

static int op_slt_8_ai(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_AI_8(), COND_LT() ? 0xff : 0);
	return CYC;
}

static int op_slt_8_pi(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_PI_8(), COND_LT() ? 0xff : 0);
	return CYC;
}

static int op_slt_8_pi7(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_A7_PI_8(), COND_LT() ? 0xff : 0);
	return CYC;
}

static int op_slt_8_pd(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_AY_PD_8(), COND_LT() ? 0xff : 0);
	return CYC;
}

static int op_slt_8_pd7(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_A7_PD_8(), COND_LT() ? 0xff : 0);
	return CYC;
}

static int op_slt_8_di(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AY_DI_8(), COND_LT() ? 0xff : 0);
	return CYC;
}

static int op_slt_8_ix(void)
{
	enum { CYC = 18 };
	m68ki_write_8(EA_AY_IX_8(), COND_LT() ? 0xff : 0);
	return CYC;
}

static int op_slt_8_aw(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AW_8(), COND_LT() ? 0xff : 0);
	return CYC;
}

static int op_slt_8_al(void)
{
	enum { CYC = 20 };
	m68ki_write_8(EA_AL_8(), COND_LT() ? 0xff : 0);
	return CYC;
}

static int op_sgt_8_ai(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_AI_8(), COND_GT() ? 0xff : 0);
	return CYC;
}

static int op_sgt_8_pi(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_PI_8(), COND_GT() ? 0xff : 0);
	return CYC;
}

static int op_sgt_8_pi7(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_A7_PI_8(), COND_GT() ? 0xff : 0);
	return CYC;
}

static int op_sgt_8_pd(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_AY_PD_8(), COND_GT() ? 0xff : 0);
	return CYC;
}

static int op_sgt_8_pd7(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_A7_PD_8(), COND_GT() ? 0xff : 0);
	return CYC;
}

static int op_sgt_8_di(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AY_DI_8(), COND_GT() ? 0xff : 0);
	return CYC;
}

static int op_sgt_8_ix(void)
{
	enum { CYC = 18 };
	m68ki_write_8(EA_AY_IX_8(), COND_GT() ? 0xff : 0);
	return CYC;
}

static int op_sgt_8_aw(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AW_8(), COND_GT() ? 0xff : 0);
	return CYC;
}

static int op_sgt_8_al(void)
{
	enum { CYC = 20 };
	m68ki_write_8(EA_AL_8(), COND_GT() ? 0xff : 0);
	return CYC;
}

static int op_sle_8_ai(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_AI_8(), COND_LE() ? 0xff : 0);
	return CYC;
}

static int op_sle_8_pi(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_AY_PI_8(), COND_LE() ? 0xff : 0);
	return CYC;
}

static int op_sle_8_pi7(void)
{
	enum { CYC = 12 };
	m68ki_write_8(EA_A7_PI_8(), COND_LE() ? 0xff : 0);
	return CYC;
}

static int op_sle_8_pd(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_AY_PD_8(), COND_LE() ? 0xff : 0);
	return CYC;
}

static int op_sle_8_pd7(void)
{
	enum { CYC = 14 };
	m68ki_write_8(EA_A7_PD_8(), COND_LE() ? 0xff : 0);
	return CYC;
}

static int op_sle_8_di(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AY_DI_8(), COND_LE() ? 0xff : 0);
	return CYC;
}

static int op_sle_8_ix(void)
{
	enum { CYC = 18 };
	m68ki_write_8(EA_AY_IX_8(), COND_LE() ? 0xff : 0);
	return CYC;
}

static int op_sle_8_aw(void)
{
	enum { CYC = 16 };
	m68ki_write_8(EA_AW_8(), COND_LE() ? 0xff : 0);
	return CYC;
}

static int op_sle_8_al(void)
{
	enum { CYC = 20 };
	m68ki_write_8(EA_AL_8(), COND_LE() ? 0xff : 0);
	return CYC;
}

static int op_stop(void)
{
	enum { CYC = 4 };
	if(!FLAG_S)
	{
		m68ki_exception_privilege_violation();
		return CYC;
	}
	uint new_sr = OPER_I_16();
	CPU_STOPPED = STOP_LEVEL_STOP;
	m68ki_set_sr(new_sr);
	/* Unless an interrupt came in at once, the rest of the time goes by */
	if(CPU_STOPPED)
		m68k.cycles = m68k.cycle_end - CYC * CLOCKS_PER_CYCLE;
	return CYC;
}

static int op_sub_8_er_d(void)
{
	enum { CYC = 4 };
	uint* r_dst = &DX;
	uint src = MASK_OUT_ABOVE_8(DY);
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_sub_8_er_ai(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DX;
	uint src = OPER_AY_AI_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_sub_8_er_pi(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DX;
	uint src = OPER_AY_PI_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_sub_8_er_pi7(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DX;
	uint src = OPER_A7_PI_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_sub_8_er_pd(void)
{
	enum { CYC = 10 };
	uint* r_dst = &DX;
	uint src = OPER_AY_PD_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_sub_8_er_pd7(void)
{
	enum { CYC = 10 };
	uint* r_dst = &DX;
	uint src = OPER_A7_PD_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_sub_8_er_di(void)
{
	enum { CYC = 12 };
	uint* r_dst = &DX;
	uint src = OPER_AY_DI_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_sub_8_er_ix(void)
{
	enum { CYC = 14 };
	uint* r_dst = &DX;
	uint src = OPER_AY_IX_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_sub_8_er_aw(void)
{
	enum { CYC = 12 };
	uint* r_dst = &DX;
	uint src = OPER_AW_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_sub_8_er_al(void)
{
	enum { CYC = 16 };
	uint* r_dst = &DX;
	uint src = OPER_AL_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_sub_8_er_pcdi(void)
{
	enum { CYC = 12 };
	uint* r_dst = &DX;
	uint src = OPER_PCDI_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_sub_8_er_pcix(void)
{
	enum { CYC = 14 };
	uint* r_dst = &DX;
	uint src = OPER_PCIX_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_sub_8_er_i(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DX;
	uint src = OPER_I_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_sub_16_er_d(void)
{
	enum { CYC = 4 };
	uint* r_dst = &DX;
	uint src = MASK_OUT_ABOVE_16(DY);
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_sub_16_er_a(void)
{
	enum { CYC = 4 };
	uint* r_dst = &DX;
	uint src = MASK_OUT_ABOVE_16(AY);
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_sub_16_er_ai(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DX;
	uint src = OPER_AY_AI_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_sub_16_er_pi(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DX;
	uint src = OPER_AY_PI_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_sub_16_er_pd(void)
{
	enum { CYC = 10 };
	uint* r_dst = &DX;
	uint src = OPER_AY_PD_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_sub_16_er_di(void)
{
	enum { CYC = 12 };
	uint* r_dst = &DX;
	uint src = OPER_AY_DI_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_sub_16_er_ix(void)
{
	enum { CYC = 14 };
	uint* r_dst = &DX;
	uint src = OPER_AY_IX_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_sub_16_er_aw(void)
{
	enum { CYC = 12 };
	uint* r_dst = &DX;
	uint src = OPER_AW_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_sub_16_er_al(void)
{
	enum { CYC = 16 };
	uint* r_dst = &DX;
	uint src = OPER_AL_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_sub_16_er_pcdi(void)
{
	enum { CYC = 12 };
	uint* r_dst = &DX;
	uint src = OPER_PCDI_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_sub_16_er_pcix(void)
{
	enum { CYC = 14 };
	uint* r_dst = &DX;
	uint src = OPER_PCIX_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_sub_16_er_i(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DX;
	uint src = OPER_I_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_sub_32_er_d(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DX;
	uint src = DY;
	uint dst = *r_dst;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
	return CYC;
}

static int op_sub_32_er_a(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DX;
	uint src = AY;
	uint dst = *r_dst;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
	return CYC;
}

static int op_sub_32_er_ai(void)
{
	enum { CYC = 14 };
	uint* r_dst = &DX;
	uint src = OPER_AY_AI_32();
	uint dst = *r_dst;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
	return CYC;
}

static int op_sub_32_er_pi(void)
{
	enum { CYC = 14 };
	uint* r_dst = &DX;
	uint src = OPER_AY_PI_32();
	uint dst = *r_dst;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
	return CYC;
}

static int op_sub_32_er_pd(void)
{
	enum { CYC = 16 };
	uint* r_dst = &DX;
	uint src = OPER_AY_PD_32();
	uint dst = *r_dst;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
	return CYC;
}

static int op_sub_32_er_di(void)
{
	enum { CYC = 18 };
	uint* r_dst = &DX;
	uint src = OPER_AY_DI_32();
	uint dst = *r_dst;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
	return CYC;
}

static int op_sub_32_er_ix(void)
{
	enum { CYC = 20 };
	uint* r_dst = &DX;
	uint src = OPER_AY_IX_32();
	uint dst = *r_dst;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
	return CYC;
}

static int op_sub_32_er_aw(void)
{
	enum { CYC = 18 };
	uint* r_dst = &DX;
	uint src = OPER_AW_32();
	uint dst = *r_dst;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
	return CYC;
}

static int op_sub_32_er_al(void)
{
	enum { CYC = 22 };
	uint* r_dst = &DX;
	uint src = OPER_AL_32();
	uint dst = *r_dst;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
	return CYC;
}

static int op_sub_32_er_pcdi(void)
{
	enum { CYC = 18 };
	uint* r_dst = &DX;
	uint src = OPER_PCDI_32();
	uint dst = *r_dst;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
	return CYC;
}

static int op_sub_32_er_pcix(void)
{
	enum { CYC = 20 };
	uint* r_dst = &DX;
	uint src = OPER_PCIX_32();
	uint dst = *r_dst;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
	return CYC;
}

static int op_sub_32_er_i(void)
{
	enum { CYC = 16 };
	uint* r_dst = &DX;
	uint src = OPER_I_32();
	uint dst = *r_dst;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
	return CYC;
}

static int op_sub_8_re_ai(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_AI_8();
	uint src = MASK_OUT_ABOVE_8(DX);
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_sub_8_re_pi(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_PI_8();
	uint src = MASK_OUT_ABOVE_8(DX);
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_sub_8_re_pi7(void)
{
	enum { CYC = 12 };
	uint ea = EA_A7_PI_8();
	uint src = MASK_OUT_ABOVE_8(DX);
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_sub_8_re_pd(void)
{
	enum { CYC = 14 };
	uint ea = EA_AY_PD_8();
	uint src = MASK_OUT_ABOVE_8(DX);
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_sub_8_re_pd7(void)
{
	enum { CYC = 14 };
	uint ea = EA_A7_PD_8();
	uint src = MASK_OUT_ABOVE_8(DX);
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_sub_8_re_di(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_DI_8();
	uint src = MASK_OUT_ABOVE_8(DX);
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_sub_8_re_ix(void)
{
	enum { CYC = 18 };
	uint ea = EA_AY_IX_8();
	uint src = MASK_OUT_ABOVE_8(DX);
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_sub_8_re_aw(void)
{
	enum { CYC = 16 };
	uint ea = EA_AW_8();
	uint src = MASK_OUT_ABOVE_8(DX);
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_sub_8_re_al(void)
{
	enum { CYC = 20 };
	uint ea = EA_AL_8();
	uint src = MASK_OUT_ABOVE_8(DX);
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_sub_16_re_ai(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_AI_16();
	uint src = MASK_OUT_ABOVE_16(DX);
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_sub_16_re_pi(void)
{
	enum { CYC = 12 };
	uint ea = EA_AY_PI_16();
	uint src = MASK_OUT_ABOVE_16(DX);
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_sub_16_re_pd(void)
{
	enum { CYC = 14 };
	uint ea = EA_AY_PD_16();
	uint src = MASK_OUT_ABOVE_16(DX);
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_sub_16_re_di(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_DI_16();
	uint src = MASK_OUT_ABOVE_16(DX);
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_sub_16_re_ix(void)
{
	enum { CYC = 18 };
	uint ea = EA_AY_IX_16();
	uint src = MASK_OUT_ABOVE_16(DX);
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_sub_16_re_aw(void)
{
	enum { CYC = 16 };
	uint ea = EA_AW_16();
	uint src = MASK_OUT_ABOVE_16(DX);
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_sub_16_re_al(void)
{
	enum { CYC = 20 };
	uint ea = EA_AL_16();
	uint src = MASK_OUT_ABOVE_16(DX);
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_sub_32_re_ai(void)
{
	enum { CYC = 20 };
	uint ea = EA_AY_AI_32();
	uint src = DX;
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_sub_32_re_pi(void)
{
	enum { CYC = 20 };
	uint ea = EA_AY_PI_32();
	uint src = DX;
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_sub_32_re_pd(void)
{
	enum { CYC = 22 };
	uint ea = EA_AY_PD_32();
	uint src = DX;
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_sub_32_re_di(void)
{
	enum { CYC = 24 };
	uint ea = EA_AY_DI_32();
	uint src = DX;
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_sub_32_re_ix(void)
{
	enum { CYC = 26 };
	uint ea = EA_AY_IX_32();
	uint src = DX;
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_sub_32_re_aw(void)
{
	enum { CYC = 24 };
	uint ea = EA_AW_32();
	uint src = DX;
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_sub_32_re_al(void)
{
	enum { CYC = 28 };
	uint ea = EA_AL_32();
	uint src = DX;
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_suba_16_d(void)
{
	enum { CYC = 8 };
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - MAKE_INT_16(DY));
	return CYC;
}

static int op_suba_16_a(void)
{
	enum { CYC = 8 };
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - MAKE_INT_16(AY));
	return CYC;
}

static int op_suba_16_ai(void)
{
	enum { CYC = 12 };
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_AY_AI_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
	return CYC;
}

static int op_suba_16_pi(void)
{
	enum { CYC = 12 };
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_AY_PI_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
	return CYC;
}

static int op_suba_16_pd(void)
{
	enum { CYC = 14 };
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_AY_PD_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
	return CYC;
}

static int op_suba_16_di(void)
{
	enum { CYC = 16 };
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_AY_DI_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
	return CYC;
}

static int op_suba_16_ix(void)
{
	enum { CYC = 18 };
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_AY_IX_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
	return CYC;
}

static int op_suba_16_aw(void)
{
	enum { CYC = 16 };
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_AW_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
	return CYC;
}

static int op_suba_16_al(void)
{
	enum { CYC = 20 };
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_AL_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
	return CYC;
}

static int op_suba_16_pcdi(void)
{
	enum { CYC = 16 };
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_PCDI_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
	return CYC;
}

static int op_suba_16_pcix(void)
{
	enum { CYC = 18 };
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_PCIX_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
	return CYC;
}

static int op_suba_16_i(void)
{
	enum { CYC = 12 };
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_I_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
	return CYC;
}

static int op_suba_32_d(void)
{
	enum { CYC = 8 };
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - DY);
	return CYC;
}

static int op_suba_32_a(void)
{
	enum { CYC = 8 };
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - AY);
	return CYC;
}

static int op_suba_32_ai(void)
{
	enum { CYC = 14 };
	uint src = OPER_AY_AI_32();
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
	return CYC;
}

static int op_suba_32_pi(void)
{
	enum { CYC = 14 };
	uint src = OPER_AY_PI_32();
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
	return CYC;
}

static int op_suba_32_pd(void)
{
	enum { CYC = 16 };
	uint src = OPER_AY_PD_32();
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
	return CYC;
}

static int op_suba_32_di(void)
{
	enum { CYC = 18 };
	uint src = OPER_AY_DI_32();
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
	return CYC;
}

static int op_suba_32_ix(void)
{
	enum { CYC = 20 };
	uint src = OPER_AY_IX_32();
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
	return CYC;
}

static int op_suba_32_aw(void)
{
	enum { CYC = 18 };
	uint src = OPER_AW_32();
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
	return CYC;
}

static int op_suba_32_al(void)
{
	enum { CYC = 22 };
	uint src = OPER_AL_32();
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
	return CYC;
}

static int op_suba_32_pcdi(void)
{
	enum { CYC = 18 };
	uint src = OPER_PCDI_32();
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
	return CYC;
}

static int op_suba_32_pcix(void)
{
	enum { CYC = 20 };
	uint src = OPER_PCIX_32();
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
	return CYC;
}

static int op_suba_32_i(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_32();
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
	return CYC;
}

static int op_subi_8_d(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DY;
	uint src = OPER_I_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_subi_8_ai(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_8();
	uint ea = EA_AY_AI_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_subi_8_pi(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_8();
	uint ea = EA_AY_PI_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_subi_8_pi7(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_8();
	uint ea = EA_A7_PI_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_subi_8_pd(void)
{
	enum { CYC = 18 };
	uint src = OPER_I_8();
	uint ea = EA_AY_PD_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_subi_8_pd7(void)
{
	enum { CYC = 18 };
	uint src = OPER_I_8();
	uint ea = EA_A7_PD_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_subi_8_di(void)
{
	enum { CYC = 20 };
	uint src = OPER_I_8();
	uint ea = EA_AY_DI_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_subi_8_ix(void)
{
	enum { CYC = 22 };
	uint src = OPER_I_8();
	uint ea = EA_AY_IX_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_subi_8_aw(void)
{
	enum { CYC = 20 };
	uint src = OPER_I_8();
	uint ea = EA_AW_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_subi_8_al(void)
{
	enum { CYC = 24 };
	uint src = OPER_I_8();
	uint ea = EA_AL_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_subi_16_d(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DY;
	uint src = OPER_I_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_subi_16_ai(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_16();
	uint ea = EA_AY_AI_16();
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_subi_16_pi(void)
{
	enum { CYC = 16 };
	uint src = OPER_I_16();
	uint ea = EA_AY_PI_16();
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_subi_16_pd(void)
{
	enum { CYC = 18 };
	uint src = OPER_I_16();
	uint ea = EA_AY_PD_16();
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_subi_16_di(void)
{
	enum { CYC = 20 };
	uint src = OPER_I_16();
	uint ea = EA_AY_DI_16();
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_subi_16_ix(void)
{
	enum { CYC = 22 };
	uint src = OPER_I_16();
	uint ea = EA_AY_IX_16();
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_subi_16_aw(void)
{
	enum { CYC = 20 };
	uint src = OPER_I_16();
	uint ea = EA_AW_16();
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_subi_16_al(void)
{
	enum { CYC = 24 };
	uint src = OPER_I_16();
	uint ea = EA_AL_16();
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_subi_32_d(void)
{
	enum { CYC = 16 };
	uint* r_dst = &DY;
	uint src = OPER_I_32();
	uint dst = *r_dst;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	*r_dst = FLAG_Z;
	return CYC;
}

static int op_subi_32_ai(void)
{
	enum { CYC = 28 };
	uint src = OPER_I_32();
	uint ea = EA_AY_AI_32();
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_subi_32_pi(void)
{
	enum { CYC = 28 };
	uint src = OPER_I_32();
	uint ea = EA_AY_PI_32();
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_subi_32_pd(void)
{
	enum { CYC = 30 };
	uint src = OPER_I_32();
	uint ea = EA_AY_PD_32();
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_subi_32_di(void)
{
	enum { CYC = 32 };
	uint src = OPER_I_32();
	uint ea = EA_AY_DI_32();
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_subi_32_ix(void)
{
	enum { CYC = 34 };
	uint src = OPER_I_32();
	uint ea = EA_AY_IX_32();
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_subi_32_aw(void)
{
	enum { CYC = 32 };
	uint src = OPER_I_32();
	uint ea = EA_AW_32();
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_subi_32_al(void)
{
	enum { CYC = 36 };
	uint src = OPER_I_32();
	uint ea = EA_AL_32();
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_subq_8_d(void)
{
	enum { CYC = 4 };
	uint* r_dst = &DY;
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_subq_8_ai(void)
{
	enum { CYC = 12 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_AI_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_subq_8_pi(void)
{
	enum { CYC = 12 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_PI_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_subq_8_pi7(void)
{
	enum { CYC = 12 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_A7_PI_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_subq_8_pd(void)
{
	enum { CYC = 14 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_PD_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_subq_8_pd7(void)
{
	enum { CYC = 14 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_A7_PD_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_subq_8_di(void)
{
	enum { CYC = 16 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_DI_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_subq_8_ix(void)
{
	enum { CYC = 18 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_IX_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_subq_8_aw(void)
{
	enum { CYC = 16 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AW_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_subq_8_al(void)
{
	enum { CYC = 20 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AL_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
	return CYC;
}

static int op_subq_16_d(void)
{
	enum { CYC = 4 };
	uint* r_dst = &DY;
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
	return CYC;
}

static int op_subq_16_a(void)
{
	enum { CYC = 8 };
	uint* r_dst = &AY;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - ((((REG_IR >> 9) - 1) & 7) + 1));
	return CYC;
}

static int op_subq_16_ai(void)
{
	enum { CYC = 12 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_AI_16();
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_subq_16_pi(void)
{
	enum { CYC = 12 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_PI_16();
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_subq_16_pd(void)
{
	enum { CYC = 14 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_PD_16();
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_subq_16_di(void)
{
	enum { CYC = 16 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_DI_16();
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_subq_16_ix(void)
{
	enum { CYC = 18 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_IX_16();
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_subq_16_aw(void)
{
	enum { CYC = 16 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AW_16();
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_subq_16_al(void)
{
	enum { CYC = 20 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AL_16();
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
	return CYC;
}

static int op_subq_32_d(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DY;
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint dst = *r_dst;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	*r_dst = FLAG_Z;
	return CYC;
}

static int op_subq_32_a(void)
{
	enum { CYC = 8 };
	uint* r_dst = &AY;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - ((((REG_IR >> 9) - 1) & 7) + 1));
	return CYC;
}

static int op_subq_32_ai(void)
{
	enum { CYC = 20 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_AI_32();
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_subq_32_pi(void)
{
	enum { CYC = 20 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_PI_32();
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_subq_32_pd(void)
{
	enum { CYC = 22 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_PD_32();
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_subq_32_di(void)
{
	enum { CYC = 24 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_DI_32();
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_subq_32_ix(void)
{
	enum { CYC = 26 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_IX_32();
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_subq_32_aw(void)
{
	enum { CYC = 24 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AW_32();
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_subq_32_al(void)
{
	enum { CYC = 28 };
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AL_32();
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
	return CYC;
}

static int op_subx_8_rr(void)
{
	enum { CYC = 4 };
	uint* r_dst = &DX;
	uint src = MASK_OUT_ABOVE_8(DY);
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = dst - src - XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;
	return CYC;
}

static int op_subx_16_rr(void)
{
	enum { CYC = 4 };
	uint* r_dst = &DX;
	uint src = MASK_OUT_ABOVE_16(DY);
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = dst - src - XFLAG_AS_1();

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	res = MASK_OUT_ABOVE_16(res);
	FLAG_Z |= res;

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
	return CYC;
}

static int op_subx_32_rr(void)
{
	enum { CYC = 8 };
	uint* r_dst = &DX;
	uint src = DY;
	uint dst = *r_dst;
	uint res = dst - src - XFLAG_AS_1();

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	res = MASK_OUT_ABOVE_32(res);
	FLAG_Z |= res;

	*r_dst = res;
	return CYC;
}

static int op_subx_8_mm_ax7(void)
{
	enum { CYC = 18 };
	uint src = OPER_AY_PD_8();
	uint ea  = EA_A7_PD_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src - XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	m68ki_write_8(ea, res);
	return CYC;
}

static int op_subx_8_mm_ay7(void)
{
	enum { CYC = 18 };
	uint src = OPER_A7_PD_8();
	uint ea  = EA_AX_PD_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src - XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	m68ki_write_8(ea, res);
	return CYC;
}

static int op_subx_8_mm_axy7(void)
{
	enum { CYC = 18 };
	uint src = OPER_A7_PD_8();
	uint ea  = EA_A7_PD_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src - XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	m68ki_write_8(ea, res);
	return CYC;
}

static int op_subx_8_mm(void)
{
	enum { CYC = 18 };
	uint src = OPER_AY_PD_8();
	uint ea  = EA_AX_PD_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src - XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	m68ki_write_8(ea, res);
	return CYC;
}

static int op_subx_16_mm(void)
{
	enum { CYC = 18 };
	uint src = OPER_AY_PD_16();
	uint ea  = EA_AX_PD_16();
	uint dst = m68ki_read_16(ea);
	uint res = dst - src - XFLAG_AS_1();

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	res = MASK_OUT_ABOVE_16(res);
	FLAG_Z |= res;

	m68ki_write_16(ea, res);
	return CYC;
}

static int op_subx_32_mm(void)
{
	enum { CYC = 30 };
	uint src = OPER_AY_PD_32();
	uint ea  = EA_AX_PD_32();
	uint dst = m68ki_read_32(ea);
	uint res = dst - src - XFLAG_AS_1();

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	res = MASK_OUT_ABOVE_32(res);
	FLAG_Z |= res;

	m68ki_write_32(ea, res);
	return CYC;
}

static int op_swap_32(void)
{
	enum { CYC = 4 };
	uint* r_dst = &DY;

	FLAG_Z = MASK_OUT_ABOVE_32(*r_dst<<16);
	*r_dst = (*r_dst>>16) | FLAG_Z;

	FLAG_Z = *r_dst;
	FLAG_N = NFLAG_32(*r_dst);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	return CYC;
}

static int op_tas_8_d(void)
{
	enum { CYC = 4 };
	uint* r_dst = &DY;

	FLAG_Z = MASK_OUT_ABOVE_8(*r_dst);
	FLAG_N = NFLAG_8(*r_dst);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	*r_dst |= 0x80;
	return CYC;
}

static int op_tas_8_ai(void)
{
	enum { CYC = 14 };
	uint ea = EA_AY_AI_8();
	uint dst = m68ki_read_8(ea);
	uint allow_writeback;

	FLAG_Z = dst;
	FLAG_N = NFLAG_8(dst);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;

	/* The Genesis/Megadrive games Gargoyles and Ex-Mutants need the TAS writeback
       disabled in order to function properly.  Some Amiga software may also rely
       on this, but only when accessing specific addresses so additional functionality
       will be needed. */
	allow_writeback = m68ki_tas_callback();

	if (allow_writeback==1) m68ki_write_8(ea, dst | 0x80);
	return CYC;
}

static int op_tas_8_pi(void)
{
	enum { CYC = 14 };
	uint ea = EA_AY_PI_8();
	uint dst = m68ki_read_8(ea);
	uint allow_writeback;

	FLAG_Z = dst;
	FLAG_N = NFLAG_8(dst);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;

	/* The Genesis/Megadrive games Gargoyles and Ex-Mutants need the TAS writeback
       disabled in order to function properly.  Some Amiga software may also rely
       on this, but only when accessing specific addresses so additional functionality
       will be needed. */
	allow_writeback = m68ki_tas_callback();

	if (allow_writeback==1) m68ki_write_8(ea, dst | 0x80);
	return CYC;
}

static int op_tas_8_pi7(void)
{
	enum { CYC = 14 };
	uint ea = EA_A7_PI_8();
	uint dst = m68ki_read_8(ea);
	uint allow_writeback;

	FLAG_Z = dst;
	FLAG_N = NFLAG_8(dst);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;

	/* The Genesis/Megadrive games Gargoyles and Ex-Mutants need the TAS writeback
       disabled in order to function properly.  Some Amiga software may also rely
       on this, but only when accessing specific addresses so additional functionality
       will be needed. */
	allow_writeback = m68ki_tas_callback();

	if (allow_writeback==1) m68ki_write_8(ea, dst | 0x80);
	return CYC;
}

static int op_tas_8_pd(void)
{
	enum { CYC = 16 };
	uint ea = EA_AY_PD_8();
	uint dst = m68ki_read_8(ea);
	uint allow_writeback;

	FLAG_Z = dst;
	FLAG_N = NFLAG_8(dst);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;

	/* The Genesis/Megadrive games Gargoyles and Ex-Mutants need the TAS writeback
       disabled in order to function properly.  Some Amiga software may also rely
       on this, but only when accessing specific addresses so additional functionality
       will be needed. */
	allow_writeback = m68ki_tas_callback();

	if (allow_writeback==1) m68ki_write_8(ea, dst | 0x80);
	return CYC;
}

static int op_tas_8_pd7(void)
{
	enum { CYC = 16 };
	uint ea = EA_A7_PD_8();
	uint dst = m68ki_read_8(ea);
	uint allow_writeback;

	FLAG_Z = dst;
	FLAG_N = NFLAG_8(dst);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;

	/* The Genesis/Megadrive games Gargoyles and Ex-Mutants need the TAS writeback
       disabled in order to function properly.  Some Amiga software may also rely
       on this, but only when accessing specific addresses so additional functionality
       will be needed. */
	allow_writeback = m68ki_tas_callback();

	if (allow_writeback==1) m68ki_write_8(ea, dst | 0x80);
	return CYC;
}

static int op_tas_8_di(void)
{
	enum { CYC = 18 };
	uint ea = EA_AY_DI_8();
	uint dst = m68ki_read_8(ea);
	uint allow_writeback;

	FLAG_Z = dst;
	FLAG_N = NFLAG_8(dst);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;

	/* The Genesis/Megadrive games Gargoyles and Ex-Mutants need the TAS writeback
       disabled in order to function properly.  Some Amiga software may also rely
       on this, but only when accessing specific addresses so additional functionality
       will be needed. */
	allow_writeback = m68ki_tas_callback();

	if (allow_writeback==1) m68ki_write_8(ea, dst | 0x80);
	return CYC;
}

static int op_tas_8_ix(void)
{
	enum { CYC = 20 };
	uint ea = EA_AY_IX_8();
	uint dst = m68ki_read_8(ea);
	uint allow_writeback;

	FLAG_Z = dst;
	FLAG_N = NFLAG_8(dst);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;

	/* The Genesis/Megadrive games Gargoyles and Ex-Mutants need the TAS writeback
       disabled in order to function properly.  Some Amiga software may also rely
       on this, but only when accessing specific addresses so additional functionality
       will be needed. */
	allow_writeback = m68ki_tas_callback();

	if (allow_writeback==1) m68ki_write_8(ea, dst | 0x80);
	return CYC;
}

static int op_tas_8_aw(void)
{
	enum { CYC = 18 };
	uint ea = EA_AW_8();
	uint dst = m68ki_read_8(ea);
	uint allow_writeback;

	FLAG_Z = dst;
	FLAG_N = NFLAG_8(dst);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;

	/* The Genesis/Megadrive games Gargoyles and Ex-Mutants need the TAS writeback
       disabled in order to function properly.  Some Amiga software may also rely
       on this, but only when accessing specific addresses so additional functionality
       will be needed. */
	allow_writeback = m68ki_tas_callback();

	if (allow_writeback==1) m68ki_write_8(ea, dst | 0x80);
	return CYC;
}

static int op_tas_8_al(void)
{
	enum { CYC = 22 };
	uint ea = EA_AL_8();
	uint dst = m68ki_read_8(ea);
	uint allow_writeback;

	FLAG_Z = dst;
	FLAG_N = NFLAG_8(dst);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;

	/* The Genesis/Megadrive games Gargoyles and Ex-Mutants need the TAS writeback
       disabled in order to function properly.  Some Amiga software may also rely
       on this, but only when accessing specific addresses so additional functionality
       will be needed. */
	allow_writeback = m68ki_tas_callback();

	if (allow_writeback==1) m68ki_write_8(ea, dst | 0x80);
	return CYC;
}

static int op_trap(void)
{
	enum { CYC = 4 };
	/* Trap#n stacks exception frame type 0 */
	m68ki_exception_trapN(EXCEPTION_TRAP_BASE + (REG_IR & 0xf));	/* HJB 990403 */
	return CYC;
}

static int op_trapv(void)
{
	enum { CYC = 4 };
	if(COND_VC())
	{
		return CYC;
	}
	m68ki_exception_trap(EXCEPTION_TRAPV);  /* HJB 990403 */
	return CYC;
}

static int op_tst_8_d(void)
{
	enum { CYC = 4 };
	uint res = MASK_OUT_ABOVE_8(DY);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_tst_8_ai(void)
{
	enum { CYC = 8 };
	uint res = OPER_AY_AI_8();

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_tst_8_pi(void)
{
	enum { CYC = 8 };
	uint res = OPER_AY_PI_8();

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_tst_8_pi7(void)
{
	enum { CYC = 8 };
	uint res = OPER_A7_PI_8();

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_tst_8_pd(void)
{
	enum { CYC = 10 };
	uint res = OPER_AY_PD_8();

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_tst_8_pd7(void)
{
	enum { CYC = 10 };
	uint res = OPER_A7_PD_8();

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_tst_8_di(void)
{
	enum { CYC = 12 };
	uint res = OPER_AY_DI_8();

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_tst_8_ix(void)
{
	enum { CYC = 14 };
	uint res = OPER_AY_IX_8();

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_tst_8_aw(void)
{
	enum { CYC = 12 };
	uint res = OPER_AW_8();

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_tst_8_al(void)
{
	enum { CYC = 16 };
	uint res = OPER_AL_8();

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_tst_16_d(void)
{
	enum { CYC = 4 };
	uint res = MASK_OUT_ABOVE_16(DY);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_tst_16_ai(void)
{
	enum { CYC = 8 };
	uint res = OPER_AY_AI_16();

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_tst_16_pi(void)
{
	enum { CYC = 8 };
	uint res = OPER_AY_PI_16();

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_tst_16_pd(void)
{
	enum { CYC = 10 };
	uint res = OPER_AY_PD_16();

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_tst_16_di(void)
{
	enum { CYC = 12 };
	uint res = OPER_AY_DI_16();

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_tst_16_ix(void)
{
	enum { CYC = 14 };
	uint res = OPER_AY_IX_16();

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_tst_16_aw(void)
{
	enum { CYC = 12 };
	uint res = OPER_AW_16();

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_tst_16_al(void)
{
	enum { CYC = 16 };
	uint res = OPER_AL_16();

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_tst_32_d(void)
{
	enum { CYC = 4 };
	uint res = DY;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_tst_32_ai(void)
{
	enum { CYC = 12 };
	uint res = OPER_AY_AI_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_tst_32_pi(void)
{
	enum { CYC = 12 };
	uint res = OPER_AY_PI_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_tst_32_pd(void)
{
	enum { CYC = 14 };
	uint res = OPER_AY_PD_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_tst_32_di(void)
{
	enum { CYC = 16 };
	uint res = OPER_AY_DI_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_tst_32_ix(void)
{
	enum { CYC = 18 };
	uint res = OPER_AY_IX_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_tst_32_aw(void)
{
	enum { CYC = 16 };
	uint res = OPER_AW_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_tst_32_al(void)
{
	enum { CYC = 20 };
	uint res = OPER_AL_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	return CYC;
}

static int op_unlk_32_a7(void)
{
	enum { CYC = 12 };
	REG_A[7] = m68ki_read_32(REG_A[7]);
	return CYC;
}

static int op_unlk_32(void)
{
	enum { CYC = 12 };
	uint* r_dst = &AY;

	REG_A[7] = *r_dst;
	*r_dst = m68ki_pull_32();
	return CYC;
}

#define X8(f) f, f, f, f, f, f, f, f
#define X7(f) f, f, f, f, f, f, f
#define X64(f) X8(f), X8(f), X8(f), X8(f), X8(f), X8(f), X8(f), X8(f)
#define X256(f) X64(f), X64(f), X64(f), X64(f)

static int (* const m68ki_jump_table[0x10000])(void) =
{
	/* 0000 */ X8(op_ori_8_d),
	/* 0008 */ X8(op_illegal),
	/* 0010 */ X8(op_ori_8_ai),
	/* 0018 */ X7(op_ori_8_pi),
	/* 001F */ op_ori_8_pi7,
	/* 0020 */ X7(op_ori_8_pd),
	/* 0027 */ op_ori_8_pd7,
	/* 0028 */ X8(op_ori_8_di),
	/* 0030 */ X8(op_ori_8_ix),
	/* 0038 */ op_ori_8_aw,
	/* 0039 */ op_ori_8_al,
	/* 003A */ op_illegal, op_illegal,
	/* 003C */ op_ori_16_toc,
	/* 003D */ op_illegal, op_illegal, op_illegal,
	/* 0040 */ X8(op_ori_16_d),
	/* 0048 */ X8(op_illegal),
	/* 0050 */ X8(op_ori_16_ai),
	/* 0058 */ X8(op_ori_16_pi),
	/* 0060 */ X8(op_ori_16_pd),
	/* 0068 */ X8(op_ori_16_di),
	/* 0070 */ X8(op_ori_16_ix),
	/* 0078 */ op_ori_16_aw,
	/* 0079 */ op_ori_16_al,
	/* 007A */ op_illegal, op_illegal,
	/* 007C */ op_ori_16_tos,
	/* 007D */ op_illegal, op_illegal, op_illegal,
	/* 0080 */ X8(op_ori_32_d),
	/* 0088 */ X8(op_illegal),
	/* 0090 */ X8(op_ori_32_ai),
	/* 0098 */ X8(op_ori_32_pi),
	/* 00A0 */ X8(op_ori_32_pd),
	/* 00A8 */ X8(op_ori_32_di),
	/* 00B0 */ X8(op_ori_32_ix),
	/* 00B8 */ op_ori_32_aw,
	/* 00B9 */ op_ori_32_al,
	/* 00BA */ X64(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0100 */ X8(op_btst_32_r_d),
	/* 0108 */ X8(op_movep_16_er),
	/* 0110 */ X8(op_btst_8_r_ai),
	/* 0118 */ X7(op_btst_8_r_pi),
	/* 011F */ op_btst_8_r_pi7,
	/* 0120 */ X7(op_btst_8_r_pd),
	/* 0127 */ op_btst_8_r_pd7,
	/* 0128 */ X8(op_btst_8_r_di),
	/* 0130 */ X8(op_btst_8_r_ix),
	/* 0138 */ op_btst_8_r_aw,
	/* 0139 */ op_btst_8_r_al,
	/* 013A */ op_btst_8_r_pcdi,
	/* 013B */ op_btst_8_r_pcix,
	/* 013C */ op_btst_8_r_i,
	/* 013D */ op_illegal, op_illegal, op_illegal,
	/* 0140 */ X8(op_bchg_32_r_d),
	/* 0148 */ X8(op_movep_32_er),
	/* 0150 */ X8(op_bchg_8_r_ai),
	/* 0158 */ X7(op_bchg_8_r_pi),
	/* 015F */ op_bchg_8_r_pi7,
	/* 0160 */ X7(op_bchg_8_r_pd),
	/* 0167 */ op_bchg_8_r_pd7,
	/* 0168 */ X8(op_bchg_8_r_di),
	/* 0170 */ X8(op_bchg_8_r_ix),
	/* 0178 */ op_bchg_8_r_aw,
	/* 0179 */ op_bchg_8_r_al,
	/* 017A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0180 */ X8(op_bclr_32_r_d),
	/* 0188 */ X8(op_movep_16_re),
	/* 0190 */ X8(op_bclr_8_r_ai),
	/* 0198 */ X7(op_bclr_8_r_pi),
	/* 019F */ op_bclr_8_r_pi7,
	/* 01A0 */ X7(op_bclr_8_r_pd),
	/* 01A7 */ op_bclr_8_r_pd7,
	/* 01A8 */ X8(op_bclr_8_r_di),
	/* 01B0 */ X8(op_bclr_8_r_ix),
	/* 01B8 */ op_bclr_8_r_aw,
	/* 01B9 */ op_bclr_8_r_al,
	/* 01BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 01C0 */ X8(op_bset_32_r_d),
	/* 01C8 */ X8(op_movep_32_re),
	/* 01D0 */ X8(op_bset_8_r_ai),
	/* 01D8 */ X7(op_bset_8_r_pi),
	/* 01DF */ op_bset_8_r_pi7,
	/* 01E0 */ X7(op_bset_8_r_pd),
	/* 01E7 */ op_bset_8_r_pd7,
	/* 01E8 */ X8(op_bset_8_r_di),
	/* 01F0 */ X8(op_bset_8_r_ix),
	/* 01F8 */ op_bset_8_r_aw,
	/* 01F9 */ op_bset_8_r_al,
	/* 01FA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0200 */ X8(op_andi_8_d),
	/* 0208 */ X8(op_illegal),
	/* 0210 */ X8(op_andi_8_ai),
	/* 0218 */ X7(op_andi_8_pi),
	/* 021F */ op_andi_8_pi7,
	/* 0220 */ X7(op_andi_8_pd),
	/* 0227 */ op_andi_8_pd7,
	/* 0228 */ X8(op_andi_8_di),
	/* 0230 */ X8(op_andi_8_ix),
	/* 0238 */ op_andi_8_aw,
	/* 0239 */ op_andi_8_al,
	/* 023A */ op_illegal, op_illegal,
	/* 023C */ op_andi_16_toc,
	/* 023D */ op_illegal, op_illegal, op_illegal,
	/* 0240 */ X8(op_andi_16_d),
	/* 0248 */ X8(op_illegal),
	/* 0250 */ X8(op_andi_16_ai),
	/* 0258 */ X8(op_andi_16_pi),
	/* 0260 */ X8(op_andi_16_pd),
	/* 0268 */ X8(op_andi_16_di),
	/* 0270 */ X8(op_andi_16_ix),
	/* 0278 */ op_andi_16_aw,
	/* 0279 */ op_andi_16_al,
	/* 027A */ op_illegal, op_illegal,
	/* 027C */ op_andi_16_tos,
	/* 027D */ op_illegal, op_illegal, op_illegal,
	/* 0280 */ X8(op_andi_32_d),
	/* 0288 */ X8(op_illegal),
	/* 0290 */ X8(op_andi_32_ai),
	/* 0298 */ X8(op_andi_32_pi),
	/* 02A0 */ X8(op_andi_32_pd),
	/* 02A8 */ X8(op_andi_32_di),
	/* 02B0 */ X8(op_andi_32_ix),
	/* 02B8 */ op_andi_32_aw,
	/* 02B9 */ op_andi_32_al,
	/* 02BA */ X64(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0300 */ X8(op_btst_32_r_d),
	/* 0308 */ X8(op_movep_16_er),
	/* 0310 */ X8(op_btst_8_r_ai),
	/* 0318 */ X7(op_btst_8_r_pi),
	/* 031F */ op_btst_8_r_pi7,
	/* 0320 */ X7(op_btst_8_r_pd),
	/* 0327 */ op_btst_8_r_pd7,
	/* 0328 */ X8(op_btst_8_r_di),
	/* 0330 */ X8(op_btst_8_r_ix),
	/* 0338 */ op_btst_8_r_aw,
	/* 0339 */ op_btst_8_r_al,
	/* 033A */ op_btst_8_r_pcdi,
	/* 033B */ op_btst_8_r_pcix,
	/* 033C */ op_btst_8_r_i,
	/* 033D */ op_illegal, op_illegal, op_illegal,
	/* 0340 */ X8(op_bchg_32_r_d),
	/* 0348 */ X8(op_movep_32_er),
	/* 0350 */ X8(op_bchg_8_r_ai),
	/* 0358 */ X7(op_bchg_8_r_pi),
	/* 035F */ op_bchg_8_r_pi7,
	/* 0360 */ X7(op_bchg_8_r_pd),
	/* 0367 */ op_bchg_8_r_pd7,
	/* 0368 */ X8(op_bchg_8_r_di),
	/* 0370 */ X8(op_bchg_8_r_ix),
	/* 0378 */ op_bchg_8_r_aw,
	/* 0379 */ op_bchg_8_r_al,
	/* 037A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0380 */ X8(op_bclr_32_r_d),
	/* 0388 */ X8(op_movep_16_re),
	/* 0390 */ X8(op_bclr_8_r_ai),
	/* 0398 */ X7(op_bclr_8_r_pi),
	/* 039F */ op_bclr_8_r_pi7,
	/* 03A0 */ X7(op_bclr_8_r_pd),
	/* 03A7 */ op_bclr_8_r_pd7,
	/* 03A8 */ X8(op_bclr_8_r_di),
	/* 03B0 */ X8(op_bclr_8_r_ix),
	/* 03B8 */ op_bclr_8_r_aw,
	/* 03B9 */ op_bclr_8_r_al,
	/* 03BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 03C0 */ X8(op_bset_32_r_d),
	/* 03C8 */ X8(op_movep_32_re),
	/* 03D0 */ X8(op_bset_8_r_ai),
	/* 03D8 */ X7(op_bset_8_r_pi),
	/* 03DF */ op_bset_8_r_pi7,
	/* 03E0 */ X7(op_bset_8_r_pd),
	/* 03E7 */ op_bset_8_r_pd7,
	/* 03E8 */ X8(op_bset_8_r_di),
	/* 03F0 */ X8(op_bset_8_r_ix),
	/* 03F8 */ op_bset_8_r_aw,
	/* 03F9 */ op_bset_8_r_al,
	/* 03FA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0400 */ X8(op_subi_8_d),
	/* 0408 */ X8(op_illegal),
	/* 0410 */ X8(op_subi_8_ai),
	/* 0418 */ X7(op_subi_8_pi),
	/* 041F */ op_subi_8_pi7,
	/* 0420 */ X7(op_subi_8_pd),
	/* 0427 */ op_subi_8_pd7,
	/* 0428 */ X8(op_subi_8_di),
	/* 0430 */ X8(op_subi_8_ix),
	/* 0438 */ op_subi_8_aw,
	/* 0439 */ op_subi_8_al,
	/* 043A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0440 */ X8(op_subi_16_d),
	/* 0448 */ X8(op_illegal),
	/* 0450 */ X8(op_subi_16_ai),
	/* 0458 */ X8(op_subi_16_pi),
	/* 0460 */ X8(op_subi_16_pd),
	/* 0468 */ X8(op_subi_16_di),
	/* 0470 */ X8(op_subi_16_ix),
	/* 0478 */ op_subi_16_aw,
	/* 0479 */ op_subi_16_al,
	/* 047A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0480 */ X8(op_subi_32_d),
	/* 0488 */ X8(op_illegal),
	/* 0490 */ X8(op_subi_32_ai),
	/* 0498 */ X8(op_subi_32_pi),
	/* 04A0 */ X8(op_subi_32_pd),
	/* 04A8 */ X8(op_subi_32_di),
	/* 04B0 */ X8(op_subi_32_ix),
	/* 04B8 */ op_subi_32_aw,
	/* 04B9 */ op_subi_32_al,
	/* 04BA */ X64(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0500 */ X8(op_btst_32_r_d),
	/* 0508 */ X8(op_movep_16_er),
	/* 0510 */ X8(op_btst_8_r_ai),
	/* 0518 */ X7(op_btst_8_r_pi),
	/* 051F */ op_btst_8_r_pi7,
	/* 0520 */ X7(op_btst_8_r_pd),
	/* 0527 */ op_btst_8_r_pd7,
	/* 0528 */ X8(op_btst_8_r_di),
	/* 0530 */ X8(op_btst_8_r_ix),
	/* 0538 */ op_btst_8_r_aw,
	/* 0539 */ op_btst_8_r_al,
	/* 053A */ op_btst_8_r_pcdi,
	/* 053B */ op_btst_8_r_pcix,
	/* 053C */ op_btst_8_r_i,
	/* 053D */ op_illegal, op_illegal, op_illegal,
	/* 0540 */ X8(op_bchg_32_r_d),
	/* 0548 */ X8(op_movep_32_er),
	/* 0550 */ X8(op_bchg_8_r_ai),
	/* 0558 */ X7(op_bchg_8_r_pi),
	/* 055F */ op_bchg_8_r_pi7,
	/* 0560 */ X7(op_bchg_8_r_pd),
	/* 0567 */ op_bchg_8_r_pd7,
	/* 0568 */ X8(op_bchg_8_r_di),
	/* 0570 */ X8(op_bchg_8_r_ix),
	/* 0578 */ op_bchg_8_r_aw,
	/* 0579 */ op_bchg_8_r_al,
	/* 057A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0580 */ X8(op_bclr_32_r_d),
	/* 0588 */ X8(op_movep_16_re),
	/* 0590 */ X8(op_bclr_8_r_ai),
	/* 0598 */ X7(op_bclr_8_r_pi),
	/* 059F */ op_bclr_8_r_pi7,
	/* 05A0 */ X7(op_bclr_8_r_pd),
	/* 05A7 */ op_bclr_8_r_pd7,
	/* 05A8 */ X8(op_bclr_8_r_di),
	/* 05B0 */ X8(op_bclr_8_r_ix),
	/* 05B8 */ op_bclr_8_r_aw,
	/* 05B9 */ op_bclr_8_r_al,
	/* 05BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 05C0 */ X8(op_bset_32_r_d),
	/* 05C8 */ X8(op_movep_32_re),
	/* 05D0 */ X8(op_bset_8_r_ai),
	/* 05D8 */ X7(op_bset_8_r_pi),
	/* 05DF */ op_bset_8_r_pi7,
	/* 05E0 */ X7(op_bset_8_r_pd),
	/* 05E7 */ op_bset_8_r_pd7,
	/* 05E8 */ X8(op_bset_8_r_di),
	/* 05F0 */ X8(op_bset_8_r_ix),
	/* 05F8 */ op_bset_8_r_aw,
	/* 05F9 */ op_bset_8_r_al,
	/* 05FA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0600 */ X8(op_addi_8_d),
	/* 0608 */ X8(op_illegal),
	/* 0610 */ X8(op_addi_8_ai),
	/* 0618 */ X7(op_addi_8_pi),
	/* 061F */ op_addi_8_pi7,
	/* 0620 */ X7(op_addi_8_pd),
	/* 0627 */ op_addi_8_pd7,
	/* 0628 */ X8(op_addi_8_di),
	/* 0630 */ X8(op_addi_8_ix),
	/* 0638 */ op_addi_8_aw,
	/* 0639 */ op_addi_8_al,
	/* 063A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0640 */ X8(op_addi_16_d),
	/* 0648 */ X8(op_illegal),
	/* 0650 */ X8(op_addi_16_ai),
	/* 0658 */ X8(op_addi_16_pi),
	/* 0660 */ X8(op_addi_16_pd),
	/* 0668 */ X8(op_addi_16_di),
	/* 0670 */ X8(op_addi_16_ix),
	/* 0678 */ op_addi_16_aw,
	/* 0679 */ op_addi_16_al,
	/* 067A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0680 */ X8(op_addi_32_d),
	/* 0688 */ X8(op_illegal),
	/* 0690 */ X8(op_addi_32_ai),
	/* 0698 */ X8(op_addi_32_pi),
	/* 06A0 */ X8(op_addi_32_pd),
	/* 06A8 */ X8(op_addi_32_di),
	/* 06B0 */ X8(op_addi_32_ix),
	/* 06B8 */ op_addi_32_aw,
	/* 06B9 */ op_addi_32_al,
	/* 06BA */ X64(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0700 */ X8(op_btst_32_r_d),
	/* 0708 */ X8(op_movep_16_er),
	/* 0710 */ X8(op_btst_8_r_ai),
	/* 0718 */ X7(op_btst_8_r_pi),
	/* 071F */ op_btst_8_r_pi7,
	/* 0720 */ X7(op_btst_8_r_pd),
	/* 0727 */ op_btst_8_r_pd7,
	/* 0728 */ X8(op_btst_8_r_di),
	/* 0730 */ X8(op_btst_8_r_ix),
	/* 0738 */ op_btst_8_r_aw,
	/* 0739 */ op_btst_8_r_al,
	/* 073A */ op_btst_8_r_pcdi,
	/* 073B */ op_btst_8_r_pcix,
	/* 073C */ op_btst_8_r_i,
	/* 073D */ op_illegal, op_illegal, op_illegal,
	/* 0740 */ X8(op_bchg_32_r_d),
	/* 0748 */ X8(op_movep_32_er),
	/* 0750 */ X8(op_bchg_8_r_ai),
	/* 0758 */ X7(op_bchg_8_r_pi),
	/* 075F */ op_bchg_8_r_pi7,
	/* 0760 */ X7(op_bchg_8_r_pd),
	/* 0767 */ op_bchg_8_r_pd7,
	/* 0768 */ X8(op_bchg_8_r_di),
	/* 0770 */ X8(op_bchg_8_r_ix),
	/* 0778 */ op_bchg_8_r_aw,
	/* 0779 */ op_bchg_8_r_al,
	/* 077A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0780 */ X8(op_bclr_32_r_d),
	/* 0788 */ X8(op_movep_16_re),
	/* 0790 */ X8(op_bclr_8_r_ai),
	/* 0798 */ X7(op_bclr_8_r_pi),
	/* 079F */ op_bclr_8_r_pi7,
	/* 07A0 */ X7(op_bclr_8_r_pd),
	/* 07A7 */ op_bclr_8_r_pd7,
	/* 07A8 */ X8(op_bclr_8_r_di),
	/* 07B0 */ X8(op_bclr_8_r_ix),
	/* 07B8 */ op_bclr_8_r_aw,
	/* 07B9 */ op_bclr_8_r_al,
	/* 07BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 07C0 */ X8(op_bset_32_r_d),
	/* 07C8 */ X8(op_movep_32_re),
	/* 07D0 */ X8(op_bset_8_r_ai),
	/* 07D8 */ X7(op_bset_8_r_pi),
	/* 07DF */ op_bset_8_r_pi7,
	/* 07E0 */ X7(op_bset_8_r_pd),
	/* 07E7 */ op_bset_8_r_pd7,
	/* 07E8 */ X8(op_bset_8_r_di),
	/* 07F0 */ X8(op_bset_8_r_ix),
	/* 07F8 */ op_bset_8_r_aw,
	/* 07F9 */ op_bset_8_r_al,
	/* 07FA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0800 */ X8(op_btst_32_s_d),
	/* 0808 */ X8(op_illegal),
	/* 0810 */ X8(op_btst_8_s_ai),
	/* 0818 */ X7(op_btst_8_s_pi),
	/* 081F */ op_btst_8_s_pi7,
	/* 0820 */ X7(op_btst_8_s_pd),
	/* 0827 */ op_btst_8_s_pd7,
	/* 0828 */ X8(op_btst_8_s_di),
	/* 0830 */ X8(op_btst_8_s_ix),
	/* 0838 */ op_btst_8_s_aw,
	/* 0839 */ op_btst_8_s_al,
	/* 083A */ op_btst_8_s_pcdi,
	/* 083B */ op_btst_8_s_pcix,
	/* 083C */ op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0840 */ X8(op_bchg_32_s_d),
	/* 0848 */ X8(op_illegal),
	/* 0850 */ X8(op_bchg_8_s_ai),
	/* 0858 */ X7(op_bchg_8_s_pi),
	/* 085F */ op_bchg_8_s_pi7,
	/* 0860 */ X7(op_bchg_8_s_pd),
	/* 0867 */ op_bchg_8_s_pd7,
	/* 0868 */ X8(op_bchg_8_s_di),
	/* 0870 */ X8(op_bchg_8_s_ix),
	/* 0878 */ op_bchg_8_s_aw,
	/* 0879 */ op_bchg_8_s_al,
	/* 087A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0880 */ X8(op_bclr_32_s_d),
	/* 0888 */ X8(op_illegal),
	/* 0890 */ X8(op_bclr_8_s_ai),
	/* 0898 */ X7(op_bclr_8_s_pi),
	/* 089F */ op_bclr_8_s_pi7,
	/* 08A0 */ X7(op_bclr_8_s_pd),
	/* 08A7 */ op_bclr_8_s_pd7,
	/* 08A8 */ X8(op_bclr_8_s_di),
	/* 08B0 */ X8(op_bclr_8_s_ix),
	/* 08B8 */ op_bclr_8_s_aw,
	/* 08B9 */ op_bclr_8_s_al,
	/* 08BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 08C0 */ X8(op_bset_32_s_d),
	/* 08C8 */ X8(op_illegal),
	/* 08D0 */ X8(op_bset_8_s_ai),
	/* 08D8 */ X7(op_bset_8_s_pi),
	/* 08DF */ op_bset_8_s_pi7,
	/* 08E0 */ X7(op_bset_8_s_pd),
	/* 08E7 */ op_bset_8_s_pd7,
	/* 08E8 */ X8(op_bset_8_s_di),
	/* 08F0 */ X8(op_bset_8_s_ix),
	/* 08F8 */ op_bset_8_s_aw,
	/* 08F9 */ op_bset_8_s_al,
	/* 08FA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0900 */ X8(op_btst_32_r_d),
	/* 0908 */ X8(op_movep_16_er),
	/* 0910 */ X8(op_btst_8_r_ai),
	/* 0918 */ X7(op_btst_8_r_pi),
	/* 091F */ op_btst_8_r_pi7,
	/* 0920 */ X7(op_btst_8_r_pd),
	/* 0927 */ op_btst_8_r_pd7,
	/* 0928 */ X8(op_btst_8_r_di),
	/* 0930 */ X8(op_btst_8_r_ix),
	/* 0938 */ op_btst_8_r_aw,
	/* 0939 */ op_btst_8_r_al,
	/* 093A */ op_btst_8_r_pcdi,
	/* 093B */ op_btst_8_r_pcix,
	/* 093C */ op_btst_8_r_i,
	/* 093D */ op_illegal, op_illegal, op_illegal,
	/* 0940 */ X8(op_bchg_32_r_d),
	/* 0948 */ X8(op_movep_32_er),
	/* 0950 */ X8(op_bchg_8_r_ai),
	/* 0958 */ X7(op_bchg_8_r_pi),
	/* 095F */ op_bchg_8_r_pi7,
	/* 0960 */ X7(op_bchg_8_r_pd),
	/* 0967 */ op_bchg_8_r_pd7,
	/* 0968 */ X8(op_bchg_8_r_di),
	/* 0970 */ X8(op_bchg_8_r_ix),
	/* 0978 */ op_bchg_8_r_aw,
	/* 0979 */ op_bchg_8_r_al,
	/* 097A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0980 */ X8(op_bclr_32_r_d),
	/* 0988 */ X8(op_movep_16_re),
	/* 0990 */ X8(op_bclr_8_r_ai),
	/* 0998 */ X7(op_bclr_8_r_pi),
	/* 099F */ op_bclr_8_r_pi7,
	/* 09A0 */ X7(op_bclr_8_r_pd),
	/* 09A7 */ op_bclr_8_r_pd7,
	/* 09A8 */ X8(op_bclr_8_r_di),
	/* 09B0 */ X8(op_bclr_8_r_ix),
	/* 09B8 */ op_bclr_8_r_aw,
	/* 09B9 */ op_bclr_8_r_al,
	/* 09BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 09C0 */ X8(op_bset_32_r_d),
	/* 09C8 */ X8(op_movep_32_re),
	/* 09D0 */ X8(op_bset_8_r_ai),
	/* 09D8 */ X7(op_bset_8_r_pi),
	/* 09DF */ op_bset_8_r_pi7,
	/* 09E0 */ X7(op_bset_8_r_pd),
	/* 09E7 */ op_bset_8_r_pd7,
	/* 09E8 */ X8(op_bset_8_r_di),
	/* 09F0 */ X8(op_bset_8_r_ix),
	/* 09F8 */ op_bset_8_r_aw,
	/* 09F9 */ op_bset_8_r_al,
	/* 09FA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0A00 */ X8(op_eori_8_d),
	/* 0A08 */ X8(op_illegal),
	/* 0A10 */ X8(op_eori_8_ai),
	/* 0A18 */ X7(op_eori_8_pi),
	/* 0A1F */ op_eori_8_pi7,
	/* 0A20 */ X7(op_eori_8_pd),
	/* 0A27 */ op_eori_8_pd7,
	/* 0A28 */ X8(op_eori_8_di),
	/* 0A30 */ X8(op_eori_8_ix),
	/* 0A38 */ op_eori_8_aw,
	/* 0A39 */ op_eori_8_al,
	/* 0A3A */ op_illegal, op_illegal,
	/* 0A3C */ op_eori_16_toc,
	/* 0A3D */ op_illegal, op_illegal, op_illegal,
	/* 0A40 */ X8(op_eori_16_d),
	/* 0A48 */ X8(op_illegal),
	/* 0A50 */ X8(op_eori_16_ai),
	/* 0A58 */ X8(op_eori_16_pi),
	/* 0A60 */ X8(op_eori_16_pd),
	/* 0A68 */ X8(op_eori_16_di),
	/* 0A70 */ X8(op_eori_16_ix),
	/* 0A78 */ op_eori_16_aw,
	/* 0A79 */ op_eori_16_al,
	/* 0A7A */ op_illegal, op_illegal,
	/* 0A7C */ op_eori_16_tos,
	/* 0A7D */ op_illegal, op_illegal, op_illegal,
	/* 0A80 */ X8(op_eori_32_d),
	/* 0A88 */ X8(op_illegal),
	/* 0A90 */ X8(op_eori_32_ai),
	/* 0A98 */ X8(op_eori_32_pi),
	/* 0AA0 */ X8(op_eori_32_pd),
	/* 0AA8 */ X8(op_eori_32_di),
	/* 0AB0 */ X8(op_eori_32_ix),
	/* 0AB8 */ op_eori_32_aw,
	/* 0AB9 */ op_eori_32_al,
	/* 0ABA */ X64(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0B00 */ X8(op_btst_32_r_d),
	/* 0B08 */ X8(op_movep_16_er),
	/* 0B10 */ X8(op_btst_8_r_ai),
	/* 0B18 */ X7(op_btst_8_r_pi),
	/* 0B1F */ op_btst_8_r_pi7,
	/* 0B20 */ X7(op_btst_8_r_pd),
	/* 0B27 */ op_btst_8_r_pd7,
	/* 0B28 */ X8(op_btst_8_r_di),
	/* 0B30 */ X8(op_btst_8_r_ix),
	/* 0B38 */ op_btst_8_r_aw,
	/* 0B39 */ op_btst_8_r_al,
	/* 0B3A */ op_btst_8_r_pcdi,
	/* 0B3B */ op_btst_8_r_pcix,
	/* 0B3C */ op_btst_8_r_i,
	/* 0B3D */ op_illegal, op_illegal, op_illegal,
	/* 0B40 */ X8(op_bchg_32_r_d),
	/* 0B48 */ X8(op_movep_32_er),
	/* 0B50 */ X8(op_bchg_8_r_ai),
	/* 0B58 */ X7(op_bchg_8_r_pi),
	/* 0B5F */ op_bchg_8_r_pi7,
	/* 0B60 */ X7(op_bchg_8_r_pd),
	/* 0B67 */ op_bchg_8_r_pd7,
	/* 0B68 */ X8(op_bchg_8_r_di),
	/* 0B70 */ X8(op_bchg_8_r_ix),
	/* 0B78 */ op_bchg_8_r_aw,
	/* 0B79 */ op_bchg_8_r_al,
	/* 0B7A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0B80 */ X8(op_bclr_32_r_d),
	/* 0B88 */ X8(op_movep_16_re),
	/* 0B90 */ X8(op_bclr_8_r_ai),
	/* 0B98 */ X7(op_bclr_8_r_pi),
	/* 0B9F */ op_bclr_8_r_pi7,
	/* 0BA0 */ X7(op_bclr_8_r_pd),
	/* 0BA7 */ op_bclr_8_r_pd7,
	/* 0BA8 */ X8(op_bclr_8_r_di),
	/* 0BB0 */ X8(op_bclr_8_r_ix),
	/* 0BB8 */ op_bclr_8_r_aw,
	/* 0BB9 */ op_bclr_8_r_al,
	/* 0BBA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0BC0 */ X8(op_bset_32_r_d),
	/* 0BC8 */ X8(op_movep_32_re),
	/* 0BD0 */ X8(op_bset_8_r_ai),
	/* 0BD8 */ X7(op_bset_8_r_pi),
	/* 0BDF */ op_bset_8_r_pi7,
	/* 0BE0 */ X7(op_bset_8_r_pd),
	/* 0BE7 */ op_bset_8_r_pd7,
	/* 0BE8 */ X8(op_bset_8_r_di),
	/* 0BF0 */ X8(op_bset_8_r_ix),
	/* 0BF8 */ op_bset_8_r_aw,
	/* 0BF9 */ op_bset_8_r_al,
	/* 0BFA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0C00 */ X8(op_cmpi_8_d),
	/* 0C08 */ X8(op_illegal),
	/* 0C10 */ X8(op_cmpi_8_ai),
	/* 0C18 */ X7(op_cmpi_8_pi),
	/* 0C1F */ op_cmpi_8_pi7,
	/* 0C20 */ X7(op_cmpi_8_pd),
	/* 0C27 */ op_cmpi_8_pd7,
	/* 0C28 */ X8(op_cmpi_8_di),
	/* 0C30 */ X8(op_cmpi_8_ix),
	/* 0C38 */ op_cmpi_8_aw,
	/* 0C39 */ op_cmpi_8_al,
	/* 0C3A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0C40 */ X8(op_cmpi_16_d),
	/* 0C48 */ X8(op_illegal),
	/* 0C50 */ X8(op_cmpi_16_ai),
	/* 0C58 */ X8(op_cmpi_16_pi),
	/* 0C60 */ X8(op_cmpi_16_pd),
	/* 0C68 */ X8(op_cmpi_16_di),
	/* 0C70 */ X8(op_cmpi_16_ix),
	/* 0C78 */ op_cmpi_16_aw,
	/* 0C79 */ op_cmpi_16_al,
	/* 0C7A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0C80 */ X8(op_cmpi_32_d),
	/* 0C88 */ X8(op_illegal),
	/* 0C90 */ X8(op_cmpi_32_ai),
	/* 0C98 */ X8(op_cmpi_32_pi),
	/* 0CA0 */ X8(op_cmpi_32_pd),
	/* 0CA8 */ X8(op_cmpi_32_di),
	/* 0CB0 */ X8(op_cmpi_32_ix),
	/* 0CB8 */ op_cmpi_32_aw,
	/* 0CB9 */ op_cmpi_32_al,
	/* 0CBA */ X64(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0D00 */ X8(op_btst_32_r_d),
	/* 0D08 */ X8(op_movep_16_er),
	/* 0D10 */ X8(op_btst_8_r_ai),
	/* 0D18 */ X7(op_btst_8_r_pi),
	/* 0D1F */ op_btst_8_r_pi7,
	/* 0D20 */ X7(op_btst_8_r_pd),
	/* 0D27 */ op_btst_8_r_pd7,
	/* 0D28 */ X8(op_btst_8_r_di),
	/* 0D30 */ X8(op_btst_8_r_ix),
	/* 0D38 */ op_btst_8_r_aw,
	/* 0D39 */ op_btst_8_r_al,
	/* 0D3A */ op_btst_8_r_pcdi,
	/* 0D3B */ op_btst_8_r_pcix,
	/* 0D3C */ op_btst_8_r_i,
	/* 0D3D */ op_illegal, op_illegal, op_illegal,
	/* 0D40 */ X8(op_bchg_32_r_d),
	/* 0D48 */ X8(op_movep_32_er),
	/* 0D50 */ X8(op_bchg_8_r_ai),
	/* 0D58 */ X7(op_bchg_8_r_pi),
	/* 0D5F */ op_bchg_8_r_pi7,
	/* 0D60 */ X7(op_bchg_8_r_pd),
	/* 0D67 */ op_bchg_8_r_pd7,
	/* 0D68 */ X8(op_bchg_8_r_di),
	/* 0D70 */ X8(op_bchg_8_r_ix),
	/* 0D78 */ op_bchg_8_r_aw,
	/* 0D79 */ op_bchg_8_r_al,
	/* 0D7A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0D80 */ X8(op_bclr_32_r_d),
	/* 0D88 */ X8(op_movep_16_re),
	/* 0D90 */ X8(op_bclr_8_r_ai),
	/* 0D98 */ X7(op_bclr_8_r_pi),
	/* 0D9F */ op_bclr_8_r_pi7,
	/* 0DA0 */ X7(op_bclr_8_r_pd),
	/* 0DA7 */ op_bclr_8_r_pd7,
	/* 0DA8 */ X8(op_bclr_8_r_di),
	/* 0DB0 */ X8(op_bclr_8_r_ix),
	/* 0DB8 */ op_bclr_8_r_aw,
	/* 0DB9 */ op_bclr_8_r_al,
	/* 0DBA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0DC0 */ X8(op_bset_32_r_d),
	/* 0DC8 */ X8(op_movep_32_re),
	/* 0DD0 */ X8(op_bset_8_r_ai),
	/* 0DD8 */ X7(op_bset_8_r_pi),
	/* 0DDF */ op_bset_8_r_pi7,
	/* 0DE0 */ X7(op_bset_8_r_pd),
	/* 0DE7 */ op_bset_8_r_pd7,
	/* 0DE8 */ X8(op_bset_8_r_di),
	/* 0DF0 */ X8(op_bset_8_r_ix),
	/* 0DF8 */ op_bset_8_r_aw,
	/* 0DF9 */ op_bset_8_r_al,
	/* 0DFA */ X256(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0F00 */ X8(op_btst_32_r_d),
	/* 0F08 */ X8(op_movep_16_er),
	/* 0F10 */ X8(op_btst_8_r_ai),
	/* 0F18 */ X7(op_btst_8_r_pi),
	/* 0F1F */ op_btst_8_r_pi7,
	/* 0F20 */ X7(op_btst_8_r_pd),
	/* 0F27 */ op_btst_8_r_pd7,
	/* 0F28 */ X8(op_btst_8_r_di),
	/* 0F30 */ X8(op_btst_8_r_ix),
	/* 0F38 */ op_btst_8_r_aw,
	/* 0F39 */ op_btst_8_r_al,
	/* 0F3A */ op_btst_8_r_pcdi,
	/* 0F3B */ op_btst_8_r_pcix,
	/* 0F3C */ op_btst_8_r_i,
	/* 0F3D */ op_illegal, op_illegal, op_illegal,
	/* 0F40 */ X8(op_bchg_32_r_d),
	/* 0F48 */ X8(op_movep_32_er),
	/* 0F50 */ X8(op_bchg_8_r_ai),
	/* 0F58 */ X7(op_bchg_8_r_pi),
	/* 0F5F */ op_bchg_8_r_pi7,
	/* 0F60 */ X7(op_bchg_8_r_pd),
	/* 0F67 */ op_bchg_8_r_pd7,
	/* 0F68 */ X8(op_bchg_8_r_di),
	/* 0F70 */ X8(op_bchg_8_r_ix),
	/* 0F78 */ op_bchg_8_r_aw,
	/* 0F79 */ op_bchg_8_r_al,
	/* 0F7A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0F80 */ X8(op_bclr_32_r_d),
	/* 0F88 */ X8(op_movep_16_re),
	/* 0F90 */ X8(op_bclr_8_r_ai),
	/* 0F98 */ X7(op_bclr_8_r_pi),
	/* 0F9F */ op_bclr_8_r_pi7,
	/* 0FA0 */ X7(op_bclr_8_r_pd),
	/* 0FA7 */ op_bclr_8_r_pd7,
	/* 0FA8 */ X8(op_bclr_8_r_di),
	/* 0FB0 */ X8(op_bclr_8_r_ix),
	/* 0FB8 */ op_bclr_8_r_aw,
	/* 0FB9 */ op_bclr_8_r_al,
	/* 0FBA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 0FC0 */ X8(op_bset_32_r_d),
	/* 0FC8 */ X8(op_movep_32_re),
	/* 0FD0 */ X8(op_bset_8_r_ai),
	/* 0FD8 */ X7(op_bset_8_r_pi),
	/* 0FDF */ op_bset_8_r_pi7,
	/* 0FE0 */ X7(op_bset_8_r_pd),
	/* 0FE7 */ op_bset_8_r_pd7,
	/* 0FE8 */ X8(op_bset_8_r_di),
	/* 0FF0 */ X8(op_bset_8_r_ix),
	/* 0FF8 */ op_bset_8_r_aw,
	/* 0FF9 */ op_bset_8_r_al,
	/* 0FFA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 1000 */ X8(op_move_8_d_d),
	/* 1008 */ X8(op_illegal),
	/* 1010 */ X8(op_move_8_d_ai),
	/* 1018 */ X7(op_move_8_d_pi),
	/* 101F */ op_move_8_d_pi7,
	/* 1020 */ X7(op_move_8_d_pd),
	/* 1027 */ op_move_8_d_pd7,
	/* 1028 */ X8(op_move_8_d_di),
	/* 1030 */ X8(op_move_8_d_ix),
	/* 1038 */ op_move_8_d_aw,
	/* 1039 */ op_move_8_d_al,
	/* 103A */ op_move_8_d_pcdi,
	/* 103B */ op_move_8_d_pcix,
	/* 103C */ op_move_8_d_i,
	/* 103D */ X64(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 1080 */ X8(op_move_8_ai_d),
	/* 1088 */ X8(op_illegal),
	/* 1090 */ X8(op_move_8_ai_ai),
	/* 1098 */ X7(op_move_8_ai_pi),
	/* 109F */ op_move_8_ai_pi7,
	/* 10A0 */ X7(op_move_8_ai_pd),
	/* 10A7 */ op_move_8_ai_pd7,
	/* 10A8 */ X8(op_move_8_ai_di),
	/* 10B0 */ X8(op_move_8_ai_ix),
	/* 10B8 */ op_move_8_ai_aw,
	/* 10B9 */ op_move_8_ai_al,
	/* 10BA */ op_move_8_ai_pcdi,
	/* 10BB */ op_move_8_ai_pcix,
	/* 10BC */ op_move_8_ai_i,
	/* 10BD */ op_illegal, op_illegal, op_illegal,
	/* 10C0 */ X8(op_move_8_pi_d),
	/* 10C8 */ X8(op_illegal),
	/* 10D0 */ X8(op_move_8_pi_ai),
	/* 10D8 */ X7(op_move_8_pi_pi),
	/* 10DF */ op_move_8_pi_pi7,
	/* 10E0 */ X7(op_move_8_pi_pd),
	/* 10E7 */ op_move_8_pi_pd7,
	/* 10E8 */ X8(op_move_8_pi_di),
	/* 10F0 */ X8(op_move_8_pi_ix),
	/* 10F8 */ op_move_8_pi_aw,
	/* 10F9 */ op_move_8_pi_al,
	/* 10FA */ op_move_8_pi_pcdi,
	/* 10FB */ op_move_8_pi_pcix,
	/* 10FC */ op_move_8_pi_i,
	/* 10FD */ op_illegal, op_illegal, op_illegal,
	/* 1100 */ X8(op_move_8_pd_d),
	/* 1108 */ X8(op_illegal),
	/* 1110 */ X8(op_move_8_pd_ai),
	/* 1118 */ X7(op_move_8_pd_pi),
	/* 111F */ op_move_8_pd_pi7,
	/* 1120 */ X7(op_move_8_pd_pd),
	/* 1127 */ op_move_8_pd_pd7,
	/* 1128 */ X8(op_move_8_pd_di),
	/* 1130 */ X8(op_move_8_pd_ix),
	/* 1138 */ op_move_8_pd_aw,
	/* 1139 */ op_move_8_pd_al,
	/* 113A */ op_move_8_pd_pcdi,
	/* 113B */ op_move_8_pd_pcix,
	/* 113C */ op_move_8_pd_i,
	/* 113D */ op_illegal, op_illegal, op_illegal,
	/* 1140 */ X8(op_move_8_di_d),
	/* 1148 */ X8(op_illegal),
	/* 1150 */ X8(op_move_8_di_ai),
	/* 1158 */ X7(op_move_8_di_pi),
	/* 115F */ op_move_8_di_pi7,
	/* 1160 */ X7(op_move_8_di_pd),
	/* 1167 */ op_move_8_di_pd7,
	/* 1168 */ X8(op_move_8_di_di),
	/* 1170 */ X8(op_move_8_di_ix),
	/* 1178 */ op_move_8_di_aw,
	/* 1179 */ op_move_8_di_al,
	/* 117A */ op_move_8_di_pcdi,
	/* 117B */ op_move_8_di_pcix,
	/* 117C */ op_move_8_di_i,
	/* 117D */ op_illegal, op_illegal, op_illegal,
	/* 1180 */ X8(op_move_8_ix_d),
	/* 1188 */ X8(op_illegal),
	/* 1190 */ X8(op_move_8_ix_ai),
	/* 1198 */ X7(op_move_8_ix_pi),
	/* 119F */ op_move_8_ix_pi7,
	/* 11A0 */ X7(op_move_8_ix_pd),
	/* 11A7 */ op_move_8_ix_pd7,
	/* 11A8 */ X8(op_move_8_ix_di),
	/* 11B0 */ X8(op_move_8_ix_ix),
	/* 11B8 */ op_move_8_ix_aw,
	/* 11B9 */ op_move_8_ix_al,
	/* 11BA */ op_move_8_ix_pcdi,
	/* 11BB */ op_move_8_ix_pcix,
	/* 11BC */ op_move_8_ix_i,
	/* 11BD */ op_illegal, op_illegal, op_illegal,
	/* 11C0 */ X8(op_move_8_aw_d),
	/* 11C8 */ X8(op_illegal),
	/* 11D0 */ X8(op_move_8_aw_ai),
	/* 11D8 */ X7(op_move_8_aw_pi),
	/* 11DF */ op_move_8_aw_pi7,
	/* 11E0 */ X7(op_move_8_aw_pd),
	/* 11E7 */ op_move_8_aw_pd7,
	/* 11E8 */ X8(op_move_8_aw_di),
	/* 11F0 */ X8(op_move_8_aw_ix),
	/* 11F8 */ op_move_8_aw_aw,
	/* 11F9 */ op_move_8_aw_al,
	/* 11FA */ op_move_8_aw_pcdi,
	/* 11FB */ op_move_8_aw_pcix,
	/* 11FC */ op_move_8_aw_i,
	/* 11FD */ op_illegal, op_illegal, op_illegal,
	/* 1200 */ X8(op_move_8_d_d),
	/* 1208 */ X8(op_illegal),
	/* 1210 */ X8(op_move_8_d_ai),
	/* 1218 */ X7(op_move_8_d_pi),
	/* 121F */ op_move_8_d_pi7,
	/* 1220 */ X7(op_move_8_d_pd),
	/* 1227 */ op_move_8_d_pd7,
	/* 1228 */ X8(op_move_8_d_di),
	/* 1230 */ X8(op_move_8_d_ix),
	/* 1238 */ op_move_8_d_aw,
	/* 1239 */ op_move_8_d_al,
	/* 123A */ op_move_8_d_pcdi,
	/* 123B */ op_move_8_d_pcix,
	/* 123C */ op_move_8_d_i,
	/* 123D */ X64(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 1280 */ X8(op_move_8_ai_d),
	/* 1288 */ X8(op_illegal),
	/* 1290 */ X8(op_move_8_ai_ai),
	/* 1298 */ X7(op_move_8_ai_pi),
	/* 129F */ op_move_8_ai_pi7,
	/* 12A0 */ X7(op_move_8_ai_pd),
	/* 12A7 */ op_move_8_ai_pd7,
	/* 12A8 */ X8(op_move_8_ai_di),
	/* 12B0 */ X8(op_move_8_ai_ix),
	/* 12B8 */ op_move_8_ai_aw,
	/* 12B9 */ op_move_8_ai_al,
	/* 12BA */ op_move_8_ai_pcdi,
	/* 12BB */ op_move_8_ai_pcix,
	/* 12BC */ op_move_8_ai_i,
	/* 12BD */ op_illegal, op_illegal, op_illegal,
	/* 12C0 */ X8(op_move_8_pi_d),
	/* 12C8 */ X8(op_illegal),
	/* 12D0 */ X8(op_move_8_pi_ai),
	/* 12D8 */ X7(op_move_8_pi_pi),
	/* 12DF */ op_move_8_pi_pi7,
	/* 12E0 */ X7(op_move_8_pi_pd),
	/* 12E7 */ op_move_8_pi_pd7,
	/* 12E8 */ X8(op_move_8_pi_di),
	/* 12F0 */ X8(op_move_8_pi_ix),
	/* 12F8 */ op_move_8_pi_aw,
	/* 12F9 */ op_move_8_pi_al,
	/* 12FA */ op_move_8_pi_pcdi,
	/* 12FB */ op_move_8_pi_pcix,
	/* 12FC */ op_move_8_pi_i,
	/* 12FD */ op_illegal, op_illegal, op_illegal,
	/* 1300 */ X8(op_move_8_pd_d),
	/* 1308 */ X8(op_illegal),
	/* 1310 */ X8(op_move_8_pd_ai),
	/* 1318 */ X7(op_move_8_pd_pi),
	/* 131F */ op_move_8_pd_pi7,
	/* 1320 */ X7(op_move_8_pd_pd),
	/* 1327 */ op_move_8_pd_pd7,
	/* 1328 */ X8(op_move_8_pd_di),
	/* 1330 */ X8(op_move_8_pd_ix),
	/* 1338 */ op_move_8_pd_aw,
	/* 1339 */ op_move_8_pd_al,
	/* 133A */ op_move_8_pd_pcdi,
	/* 133B */ op_move_8_pd_pcix,
	/* 133C */ op_move_8_pd_i,
	/* 133D */ op_illegal, op_illegal, op_illegal,
	/* 1340 */ X8(op_move_8_di_d),
	/* 1348 */ X8(op_illegal),
	/* 1350 */ X8(op_move_8_di_ai),
	/* 1358 */ X7(op_move_8_di_pi),
	/* 135F */ op_move_8_di_pi7,
	/* 1360 */ X7(op_move_8_di_pd),
	/* 1367 */ op_move_8_di_pd7,
	/* 1368 */ X8(op_move_8_di_di),
	/* 1370 */ X8(op_move_8_di_ix),
	/* 1378 */ op_move_8_di_aw,
	/* 1379 */ op_move_8_di_al,
	/* 137A */ op_move_8_di_pcdi,
	/* 137B */ op_move_8_di_pcix,
	/* 137C */ op_move_8_di_i,
	/* 137D */ op_illegal, op_illegal, op_illegal,
	/* 1380 */ X8(op_move_8_ix_d),
	/* 1388 */ X8(op_illegal),
	/* 1390 */ X8(op_move_8_ix_ai),
	/* 1398 */ X7(op_move_8_ix_pi),
	/* 139F */ op_move_8_ix_pi7,
	/* 13A0 */ X7(op_move_8_ix_pd),
	/* 13A7 */ op_move_8_ix_pd7,
	/* 13A8 */ X8(op_move_8_ix_di),
	/* 13B0 */ X8(op_move_8_ix_ix),
	/* 13B8 */ op_move_8_ix_aw,
	/* 13B9 */ op_move_8_ix_al,
	/* 13BA */ op_move_8_ix_pcdi,
	/* 13BB */ op_move_8_ix_pcix,
	/* 13BC */ op_move_8_ix_i,
	/* 13BD */ op_illegal, op_illegal, op_illegal,
	/* 13C0 */ X8(op_move_8_al_d),
	/* 13C8 */ X8(op_illegal),
	/* 13D0 */ X8(op_move_8_al_ai),
	/* 13D8 */ X7(op_move_8_al_pi),
	/* 13DF */ op_move_8_al_pi7,
	/* 13E0 */ X7(op_move_8_al_pd),
	/* 13E7 */ op_move_8_al_pd7,
	/* 13E8 */ X8(op_move_8_al_di),
	/* 13F0 */ X8(op_move_8_al_ix),
	/* 13F8 */ op_move_8_al_aw,
	/* 13F9 */ op_move_8_al_al,
	/* 13FA */ op_move_8_al_pcdi,
	/* 13FB */ op_move_8_al_pcix,
	/* 13FC */ op_move_8_al_i,
	/* 13FD */ op_illegal, op_illegal, op_illegal,
	/* 1400 */ X8(op_move_8_d_d),
	/* 1408 */ X8(op_illegal),
	/* 1410 */ X8(op_move_8_d_ai),
	/* 1418 */ X7(op_move_8_d_pi),
	/* 141F */ op_move_8_d_pi7,
	/* 1420 */ X7(op_move_8_d_pd),
	/* 1427 */ op_move_8_d_pd7,
	/* 1428 */ X8(op_move_8_d_di),
	/* 1430 */ X8(op_move_8_d_ix),
	/* 1438 */ op_move_8_d_aw,
	/* 1439 */ op_move_8_d_al,
	/* 143A */ op_move_8_d_pcdi,
	/* 143B */ op_move_8_d_pcix,
	/* 143C */ op_move_8_d_i,
	/* 143D */ X64(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 1480 */ X8(op_move_8_ai_d),
	/* 1488 */ X8(op_illegal),
	/* 1490 */ X8(op_move_8_ai_ai),
	/* 1498 */ X7(op_move_8_ai_pi),
	/* 149F */ op_move_8_ai_pi7,
	/* 14A0 */ X7(op_move_8_ai_pd),
	/* 14A7 */ op_move_8_ai_pd7,
	/* 14A8 */ X8(op_move_8_ai_di),
	/* 14B0 */ X8(op_move_8_ai_ix),
	/* 14B8 */ op_move_8_ai_aw,
	/* 14B9 */ op_move_8_ai_al,
	/* 14BA */ op_move_8_ai_pcdi,
	/* 14BB */ op_move_8_ai_pcix,
	/* 14BC */ op_move_8_ai_i,
	/* 14BD */ op_illegal, op_illegal, op_illegal,
	/* 14C0 */ X8(op_move_8_pi_d),
	/* 14C8 */ X8(op_illegal),
	/* 14D0 */ X8(op_move_8_pi_ai),
	/* 14D8 */ X7(op_move_8_pi_pi),
	/* 14DF */ op_move_8_pi_pi7,
	/* 14E0 */ X7(op_move_8_pi_pd),
	/* 14E7 */ op_move_8_pi_pd7,
	/* 14E8 */ X8(op_move_8_pi_di),
	/* 14F0 */ X8(op_move_8_pi_ix),
	/* 14F8 */ op_move_8_pi_aw,
	/* 14F9 */ op_move_8_pi_al,
	/* 14FA */ op_move_8_pi_pcdi,
	/* 14FB */ op_move_8_pi_pcix,
	/* 14FC */ op_move_8_pi_i,
	/* 14FD */ op_illegal, op_illegal, op_illegal,
	/* 1500 */ X8(op_move_8_pd_d),
	/* 1508 */ X8(op_illegal),
	/* 1510 */ X8(op_move_8_pd_ai),
	/* 1518 */ X7(op_move_8_pd_pi),
	/* 151F */ op_move_8_pd_pi7,
	/* 1520 */ X7(op_move_8_pd_pd),
	/* 1527 */ op_move_8_pd_pd7,
	/* 1528 */ X8(op_move_8_pd_di),
	/* 1530 */ X8(op_move_8_pd_ix),
	/* 1538 */ op_move_8_pd_aw,
	/* 1539 */ op_move_8_pd_al,
	/* 153A */ op_move_8_pd_pcdi,
	/* 153B */ op_move_8_pd_pcix,
	/* 153C */ op_move_8_pd_i,
	/* 153D */ op_illegal, op_illegal, op_illegal,
	/* 1540 */ X8(op_move_8_di_d),
	/* 1548 */ X8(op_illegal),
	/* 1550 */ X8(op_move_8_di_ai),
	/* 1558 */ X7(op_move_8_di_pi),
	/* 155F */ op_move_8_di_pi7,
	/* 1560 */ X7(op_move_8_di_pd),
	/* 1567 */ op_move_8_di_pd7,
	/* 1568 */ X8(op_move_8_di_di),
	/* 1570 */ X8(op_move_8_di_ix),
	/* 1578 */ op_move_8_di_aw,
	/* 1579 */ op_move_8_di_al,
	/* 157A */ op_move_8_di_pcdi,
	/* 157B */ op_move_8_di_pcix,
	/* 157C */ op_move_8_di_i,
	/* 157D */ op_illegal, op_illegal, op_illegal,
	/* 1580 */ X8(op_move_8_ix_d),
	/* 1588 */ X8(op_illegal),
	/* 1590 */ X8(op_move_8_ix_ai),
	/* 1598 */ X7(op_move_8_ix_pi),
	/* 159F */ op_move_8_ix_pi7,
	/* 15A0 */ X7(op_move_8_ix_pd),
	/* 15A7 */ op_move_8_ix_pd7,
	/* 15A8 */ X8(op_move_8_ix_di),
	/* 15B0 */ X8(op_move_8_ix_ix),
	/* 15B8 */ op_move_8_ix_aw,
	/* 15B9 */ op_move_8_ix_al,
	/* 15BA */ op_move_8_ix_pcdi,
	/* 15BB */ op_move_8_ix_pcix,
	/* 15BC */ op_move_8_ix_i,
	/* 15BD */ X64(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 1600 */ X8(op_move_8_d_d),
	/* 1608 */ X8(op_illegal),
	/* 1610 */ X8(op_move_8_d_ai),
	/* 1618 */ X7(op_move_8_d_pi),
	/* 161F */ op_move_8_d_pi7,
	/* 1620 */ X7(op_move_8_d_pd),
	/* 1627 */ op_move_8_d_pd7,
	/* 1628 */ X8(op_move_8_d_di),
	/* 1630 */ X8(op_move_8_d_ix),
	/* 1638 */ op_move_8_d_aw,
	/* 1639 */ op_move_8_d_al,
	/* 163A */ op_move_8_d_pcdi,
	/* 163B */ op_move_8_d_pcix,
	/* 163C */ op_move_8_d_i,
	/* 163D */ X64(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 1680 */ X8(op_move_8_ai_d),
	/* 1688 */ X8(op_illegal),
	/* 1690 */ X8(op_move_8_ai_ai),
	/* 1698 */ X7(op_move_8_ai_pi),
	/* 169F */ op_move_8_ai_pi7,
	/* 16A0 */ X7(op_move_8_ai_pd),
	/* 16A7 */ op_move_8_ai_pd7,
	/* 16A8 */ X8(op_move_8_ai_di),
	/* 16B0 */ X8(op_move_8_ai_ix),
	/* 16B8 */ op_move_8_ai_aw,
	/* 16B9 */ op_move_8_ai_al,
	/* 16BA */ op_move_8_ai_pcdi,
	/* 16BB */ op_move_8_ai_pcix,
	/* 16BC */ op_move_8_ai_i,
	/* 16BD */ op_illegal, op_illegal, op_illegal,
	/* 16C0 */ X8(op_move_8_pi_d),
	/* 16C8 */ X8(op_illegal),
	/* 16D0 */ X8(op_move_8_pi_ai),
	/* 16D8 */ X7(op_move_8_pi_pi),
	/* 16DF */ op_move_8_pi_pi7,
	/* 16E0 */ X7(op_move_8_pi_pd),
	/* 16E7 */ op_move_8_pi_pd7,
	/* 16E8 */ X8(op_move_8_pi_di),
	/* 16F0 */ X8(op_move_8_pi_ix),
	/* 16F8 */ op_move_8_pi_aw,
	/* 16F9 */ op_move_8_pi_al,
	/* 16FA */ op_move_8_pi_pcdi,
	/* 16FB */ op_move_8_pi_pcix,
	/* 16FC */ op_move_8_pi_i,
	/* 16FD */ op_illegal, op_illegal, op_illegal,
	/* 1700 */ X8(op_move_8_pd_d),
	/* 1708 */ X8(op_illegal),
	/* 1710 */ X8(op_move_8_pd_ai),
	/* 1718 */ X7(op_move_8_pd_pi),
	/* 171F */ op_move_8_pd_pi7,
	/* 1720 */ X7(op_move_8_pd_pd),
	/* 1727 */ op_move_8_pd_pd7,
	/* 1728 */ X8(op_move_8_pd_di),
	/* 1730 */ X8(op_move_8_pd_ix),
	/* 1738 */ op_move_8_pd_aw,
	/* 1739 */ op_move_8_pd_al,
	/* 173A */ op_move_8_pd_pcdi,
	/* 173B */ op_move_8_pd_pcix,
	/* 173C */ op_move_8_pd_i,
	/* 173D */ op_illegal, op_illegal, op_illegal,
	/* 1740 */ X8(op_move_8_di_d),
	/* 1748 */ X8(op_illegal),
	/* 1750 */ X8(op_move_8_di_ai),
	/* 1758 */ X7(op_move_8_di_pi),
	/* 175F */ op_move_8_di_pi7,
	/* 1760 */ X7(op_move_8_di_pd),
	/* 1767 */ op_move_8_di_pd7,
	/* 1768 */ X8(op_move_8_di_di),
	/* 1770 */ X8(op_move_8_di_ix),
	/* 1778 */ op_move_8_di_aw,
	/* 1779 */ op_move_8_di_al,
	/* 177A */ op_move_8_di_pcdi,
	/* 177B */ op_move_8_di_pcix,
	/* 177C */ op_move_8_di_i,
	/* 177D */ op_illegal, op_illegal, op_illegal,
	/* 1780 */ X8(op_move_8_ix_d),
	/* 1788 */ X8(op_illegal),
	/* 1790 */ X8(op_move_8_ix_ai),
	/* 1798 */ X7(op_move_8_ix_pi),
	/* 179F */ op_move_8_ix_pi7,
	/* 17A0 */ X7(op_move_8_ix_pd),
	/* 17A7 */ op_move_8_ix_pd7,
	/* 17A8 */ X8(op_move_8_ix_di),
	/* 17B0 */ X8(op_move_8_ix_ix),
	/* 17B8 */ op_move_8_ix_aw,
	/* 17B9 */ op_move_8_ix_al,
	/* 17BA */ op_move_8_ix_pcdi,
	/* 17BB */ op_move_8_ix_pcix,
	/* 17BC */ op_move_8_ix_i,
	/* 17BD */ X64(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 1800 */ X8(op_move_8_d_d),
	/* 1808 */ X8(op_illegal),
	/* 1810 */ X8(op_move_8_d_ai),
	/* 1818 */ X7(op_move_8_d_pi),
	/* 181F */ op_move_8_d_pi7,
	/* 1820 */ X7(op_move_8_d_pd),
	/* 1827 */ op_move_8_d_pd7,
	/* 1828 */ X8(op_move_8_d_di),
	/* 1830 */ X8(op_move_8_d_ix),
	/* 1838 */ op_move_8_d_aw,
	/* 1839 */ op_move_8_d_al,
	/* 183A */ op_move_8_d_pcdi,
	/* 183B */ op_move_8_d_pcix,
	/* 183C */ op_move_8_d_i,
	/* 183D */ X64(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 1880 */ X8(op_move_8_ai_d),
	/* 1888 */ X8(op_illegal),
	/* 1890 */ X8(op_move_8_ai_ai),
	/* 1898 */ X7(op_move_8_ai_pi),
	/* 189F */ op_move_8_ai_pi7,
	/* 18A0 */ X7(op_move_8_ai_pd),
	/* 18A7 */ op_move_8_ai_pd7,
	/* 18A8 */ X8(op_move_8_ai_di),
	/* 18B0 */ X8(op_move_8_ai_ix),
	/* 18B8 */ op_move_8_ai_aw,
	/* 18B9 */ op_move_8_ai_al,
	/* 18BA */ op_move_8_ai_pcdi,
	/* 18BB */ op_move_8_ai_pcix,
	/* 18BC */ op_move_8_ai_i,
	/* 18BD */ op_illegal, op_illegal, op_illegal,
	/* 18C0 */ X8(op_move_8_pi_d),
	/* 18C8 */ X8(op_illegal),
	/* 18D0 */ X8(op_move_8_pi_ai),
	/* 18D8 */ X7(op_move_8_pi_pi),
	/* 18DF */ op_move_8_pi_pi7,
	/* 18E0 */ X7(op_move_8_pi_pd),
	/* 18E7 */ op_move_8_pi_pd7,
	/* 18E8 */ X8(op_move_8_pi_di),
	/* 18F0 */ X8(op_move_8_pi_ix),
	/* 18F8 */ op_move_8_pi_aw,
	/* 18F9 */ op_move_8_pi_al,
	/* 18FA */ op_move_8_pi_pcdi,
	/* 18FB */ op_move_8_pi_pcix,
	/* 18FC */ op_move_8_pi_i,
	/* 18FD */ op_illegal, op_illegal, op_illegal,
	/* 1900 */ X8(op_move_8_pd_d),
	/* 1908 */ X8(op_illegal),
	/* 1910 */ X8(op_move_8_pd_ai),
	/* 1918 */ X7(op_move_8_pd_pi),
	/* 191F */ op_move_8_pd_pi7,
	/* 1920 */ X7(op_move_8_pd_pd),
	/* 1927 */ op_move_8_pd_pd7,
	/* 1928 */ X8(op_move_8_pd_di),
	/* 1930 */ X8(op_move_8_pd_ix),
	/* 1938 */ op_move_8_pd_aw,
	/* 1939 */ op_move_8_pd_al,
	/* 193A */ op_move_8_pd_pcdi,
	/* 193B */ op_move_8_pd_pcix,
	/* 193C */ op_move_8_pd_i,
	/* 193D */ op_illegal, op_illegal, op_illegal,
	/* 1940 */ X8(op_move_8_di_d),
	/* 1948 */ X8(op_illegal),
	/* 1950 */ X8(op_move_8_di_ai),
	/* 1958 */ X7(op_move_8_di_pi),
	/* 195F */ op_move_8_di_pi7,
	/* 1960 */ X7(op_move_8_di_pd),
	/* 1967 */ op_move_8_di_pd7,
	/* 1968 */ X8(op_move_8_di_di),
	/* 1970 */ X8(op_move_8_di_ix),
	/* 1978 */ op_move_8_di_aw,
	/* 1979 */ op_move_8_di_al,
	/* 197A */ op_move_8_di_pcdi,
	/* 197B */ op_move_8_di_pcix,
	/* 197C */ op_move_8_di_i,
	/* 197D */ op_illegal, op_illegal, op_illegal,
	/* 1980 */ X8(op_move_8_ix_d),
	/* 1988 */ X8(op_illegal),
	/* 1990 */ X8(op_move_8_ix_ai),
	/* 1998 */ X7(op_move_8_ix_pi),
	/* 199F */ op_move_8_ix_pi7,
	/* 19A0 */ X7(op_move_8_ix_pd),
	/* 19A7 */ op_move_8_ix_pd7,
	/* 19A8 */ X8(op_move_8_ix_di),
	/* 19B0 */ X8(op_move_8_ix_ix),
	/* 19B8 */ op_move_8_ix_aw,
	/* 19B9 */ op_move_8_ix_al,
	/* 19BA */ op_move_8_ix_pcdi,
	/* 19BB */ op_move_8_ix_pcix,
	/* 19BC */ op_move_8_ix_i,
	/* 19BD */ X64(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 1A00 */ X8(op_move_8_d_d),
	/* 1A08 */ X8(op_illegal),
	/* 1A10 */ X8(op_move_8_d_ai),
	/* 1A18 */ X7(op_move_8_d_pi),
	/* 1A1F */ op_move_8_d_pi7,
	/* 1A20 */ X7(op_move_8_d_pd),
	/* 1A27 */ op_move_8_d_pd7,
	/* 1A28 */ X8(op_move_8_d_di),
	/* 1A30 */ X8(op_move_8_d_ix),
	/* 1A38 */ op_move_8_d_aw,
	/* 1A39 */ op_move_8_d_al,
	/* 1A3A */ op_move_8_d_pcdi,
	/* 1A3B */ op_move_8_d_pcix,
	/* 1A3C */ op_move_8_d_i,
	/* 1A3D */ X64(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 1A80 */ X8(op_move_8_ai_d),
	/* 1A88 */ X8(op_illegal),
	/* 1A90 */ X8(op_move_8_ai_ai),
	/* 1A98 */ X7(op_move_8_ai_pi),
	/* 1A9F */ op_move_8_ai_pi7,
	/* 1AA0 */ X7(op_move_8_ai_pd),
	/* 1AA7 */ op_move_8_ai_pd7,
	/* 1AA8 */ X8(op_move_8_ai_di),
	/* 1AB0 */ X8(op_move_8_ai_ix),
	/* 1AB8 */ op_move_8_ai_aw,
	/* 1AB9 */ op_move_8_ai_al,
	/* 1ABA */ op_move_8_ai_pcdi,
	/* 1ABB */ op_move_8_ai_pcix,
	/* 1ABC */ op_move_8_ai_i,
	/* 1ABD */ op_illegal, op_illegal, op_illegal,
	/* 1AC0 */ X8(op_move_8_pi_d),
	/* 1AC8 */ X8(op_illegal),
	/* 1AD0 */ X8(op_move_8_pi_ai),
	/* 1AD8 */ X7(op_move_8_pi_pi),
	/* 1ADF */ op_move_8_pi_pi7,
	/* 1AE0 */ X7(op_move_8_pi_pd),
	/* 1AE7 */ op_move_8_pi_pd7,
	/* 1AE8 */ X8(op_move_8_pi_di),
	/* 1AF0 */ X8(op_move_8_pi_ix),
	/* 1AF8 */ op_move_8_pi_aw,
	/* 1AF9 */ op_move_8_pi_al,
	/* 1AFA */ op_move_8_pi_pcdi,
	/* 1AFB */ op_move_8_pi_pcix,
	/* 1AFC */ op_move_8_pi_i,
	/* 1AFD */ op_illegal, op_illegal, op_illegal,
	/* 1B00 */ X8(op_move_8_pd_d),
	/* 1B08 */ X8(op_illegal),
	/* 1B10 */ X8(op_move_8_pd_ai),
	/* 1B18 */ X7(op_move_8_pd_pi),
	/* 1B1F */ op_move_8_pd_pi7,
	/* 1B20 */ X7(op_move_8_pd_pd),
	/* 1B27 */ op_move_8_pd_pd7,
	/* 1B28 */ X8(op_move_8_pd_di),
	/* 1B30 */ X8(op_move_8_pd_ix),
	/* 1B38 */ op_move_8_pd_aw,
	/* 1B39 */ op_move_8_pd_al,
	/* 1B3A */ op_move_8_pd_pcdi,
	/* 1B3B */ op_move_8_pd_pcix,
	/* 1B3C */ op_move_8_pd_i,
	/* 1B3D */ op_illegal, op_illegal, op_illegal,
	/* 1B40 */ X8(op_move_8_di_d),
	/* 1B48 */ X8(op_illegal),
	/* 1B50 */ X8(op_move_8_di_ai),
	/* 1B58 */ X7(op_move_8_di_pi),
	/* 1B5F */ op_move_8_di_pi7,
	/* 1B60 */ X7(op_move_8_di_pd),
	/* 1B67 */ op_move_8_di_pd7,
	/* 1B68 */ X8(op_move_8_di_di),
	/* 1B70 */ X8(op_move_8_di_ix),
	/* 1B78 */ op_move_8_di_aw,
	/* 1B79 */ op_move_8_di_al,
	/* 1B7A */ op_move_8_di_pcdi,
	/* 1B7B */ op_move_8_di_pcix,
	/* 1B7C */ op_move_8_di_i,
	/* 1B7D */ op_illegal, op_illegal, op_illegal,
	/* 1B80 */ X8(op_move_8_ix_d),
	/* 1B88 */ X8(op_illegal),
	/* 1B90 */ X8(op_move_8_ix_ai),
	/* 1B98 */ X7(op_move_8_ix_pi),
	/* 1B9F */ op_move_8_ix_pi7,
	/* 1BA0 */ X7(op_move_8_ix_pd),
	/* 1BA7 */ op_move_8_ix_pd7,
	/* 1BA8 */ X8(op_move_8_ix_di),
	/* 1BB0 */ X8(op_move_8_ix_ix),
	/* 1BB8 */ op_move_8_ix_aw,
	/* 1BB9 */ op_move_8_ix_al,
	/* 1BBA */ op_move_8_ix_pcdi,
	/* 1BBB */ op_move_8_ix_pcix,
	/* 1BBC */ op_move_8_ix_i,
	/* 1BBD */ X64(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 1C00 */ X8(op_move_8_d_d),
	/* 1C08 */ X8(op_illegal),
	/* 1C10 */ X8(op_move_8_d_ai),
	/* 1C18 */ X7(op_move_8_d_pi),
	/* 1C1F */ op_move_8_d_pi7,
	/* 1C20 */ X7(op_move_8_d_pd),
	/* 1C27 */ op_move_8_d_pd7,
	/* 1C28 */ X8(op_move_8_d_di),
	/* 1C30 */ X8(op_move_8_d_ix),
	/* 1C38 */ op_move_8_d_aw,
	/* 1C39 */ op_move_8_d_al,
	/* 1C3A */ op_move_8_d_pcdi,
	/* 1C3B */ op_move_8_d_pcix,
	/* 1C3C */ op_move_8_d_i,
	/* 1C3D */ X64(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 1C80 */ X8(op_move_8_ai_d),
	/* 1C88 */ X8(op_illegal),
	/* 1C90 */ X8(op_move_8_ai_ai),
	/* 1C98 */ X7(op_move_8_ai_pi),
	/* 1C9F */ op_move_8_ai_pi7,
	/* 1CA0 */ X7(op_move_8_ai_pd),
	/* 1CA7 */ op_move_8_ai_pd7,
	/* 1CA8 */ X8(op_move_8_ai_di),
	/* 1CB0 */ X8(op_move_8_ai_ix),
	/* 1CB8 */ op_move_8_ai_aw,
	/* 1CB9 */ op_move_8_ai_al,
	/* 1CBA */ op_move_8_ai_pcdi,
	/* 1CBB */ op_move_8_ai_pcix,
	/* 1CBC */ op_move_8_ai_i,
	/* 1CBD */ op_illegal, op_illegal, op_illegal,
	/* 1CC0 */ X8(op_move_8_pi_d),
	/* 1CC8 */ X8(op_illegal),
	/* 1CD0 */ X8(op_move_8_pi_ai),
	/* 1CD8 */ X7(op_move_8_pi_pi),
	/* 1CDF */ op_move_8_pi_pi7,
	/* 1CE0 */ X7(op_move_8_pi_pd),
	/* 1CE7 */ op_move_8_pi_pd7,
	/* 1CE8 */ X8(op_move_8_pi_di),
	/* 1CF0 */ X8(op_move_8_pi_ix),
	/* 1CF8 */ op_move_8_pi_aw,
	/* 1CF9 */ op_move_8_pi_al,
	/* 1CFA */ op_move_8_pi_pcdi,
	/* 1CFB */ op_move_8_pi_pcix,
	/* 1CFC */ op_move_8_pi_i,
	/* 1CFD */ op_illegal, op_illegal, op_illegal,
	/* 1D00 */ X8(op_move_8_pd_d),
	/* 1D08 */ X8(op_illegal),
	/* 1D10 */ X8(op_move_8_pd_ai),
	/* 1D18 */ X7(op_move_8_pd_pi),
	/* 1D1F */ op_move_8_pd_pi7,
	/* 1D20 */ X7(op_move_8_pd_pd),
	/* 1D27 */ op_move_8_pd_pd7,
	/* 1D28 */ X8(op_move_8_pd_di),
	/* 1D30 */ X8(op_move_8_pd_ix),
	/* 1D38 */ op_move_8_pd_aw,
	/* 1D39 */ op_move_8_pd_al,
	/* 1D3A */ op_move_8_pd_pcdi,
	/* 1D3B */ op_move_8_pd_pcix,
	/* 1D3C */ op_move_8_pd_i,
	/* 1D3D */ op_illegal, op_illegal, op_illegal,
	/* 1D40 */ X8(op_move_8_di_d),
	/* 1D48 */ X8(op_illegal),
	/* 1D50 */ X8(op_move_8_di_ai),
	/* 1D58 */ X7(op_move_8_di_pi),
	/* 1D5F */ op_move_8_di_pi7,
	/* 1D60 */ X7(op_move_8_di_pd),
	/* 1D67 */ op_move_8_di_pd7,
	/* 1D68 */ X8(op_move_8_di_di),
	/* 1D70 */ X8(op_move_8_di_ix),
	/* 1D78 */ op_move_8_di_aw,
	/* 1D79 */ op_move_8_di_al,
	/* 1D7A */ op_move_8_di_pcdi,
	/* 1D7B */ op_move_8_di_pcix,
	/* 1D7C */ op_move_8_di_i,
	/* 1D7D */ op_illegal, op_illegal, op_illegal,
	/* 1D80 */ X8(op_move_8_ix_d),
	/* 1D88 */ X8(op_illegal),
	/* 1D90 */ X8(op_move_8_ix_ai),
	/* 1D98 */ X7(op_move_8_ix_pi),
	/* 1D9F */ op_move_8_ix_pi7,
	/* 1DA0 */ X7(op_move_8_ix_pd),
	/* 1DA7 */ op_move_8_ix_pd7,
	/* 1DA8 */ X8(op_move_8_ix_di),
	/* 1DB0 */ X8(op_move_8_ix_ix),
	/* 1DB8 */ op_move_8_ix_aw,
	/* 1DB9 */ op_move_8_ix_al,
	/* 1DBA */ op_move_8_ix_pcdi,
	/* 1DBB */ op_move_8_ix_pcix,
	/* 1DBC */ op_move_8_ix_i,
	/* 1DBD */ X64(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 1E00 */ X8(op_move_8_d_d),
	/* 1E08 */ X8(op_illegal),
	/* 1E10 */ X8(op_move_8_d_ai),
	/* 1E18 */ X7(op_move_8_d_pi),
	/* 1E1F */ op_move_8_d_pi7,
	/* 1E20 */ X7(op_move_8_d_pd),
	/* 1E27 */ op_move_8_d_pd7,
	/* 1E28 */ X8(op_move_8_d_di),
	/* 1E30 */ X8(op_move_8_d_ix),
	/* 1E38 */ op_move_8_d_aw,
	/* 1E39 */ op_move_8_d_al,
	/* 1E3A */ op_move_8_d_pcdi,
	/* 1E3B */ op_move_8_d_pcix,
	/* 1E3C */ op_move_8_d_i,
	/* 1E3D */ X64(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 1E80 */ X8(op_move_8_ai_d),
	/* 1E88 */ X8(op_illegal),
	/* 1E90 */ X8(op_move_8_ai_ai),
	/* 1E98 */ X7(op_move_8_ai_pi),
	/* 1E9F */ op_move_8_ai_pi7,
	/* 1EA0 */ X7(op_move_8_ai_pd),
	/* 1EA7 */ op_move_8_ai_pd7,
	/* 1EA8 */ X8(op_move_8_ai_di),
	/* 1EB0 */ X8(op_move_8_ai_ix),
	/* 1EB8 */ op_move_8_ai_aw,
	/* 1EB9 */ op_move_8_ai_al,
	/* 1EBA */ op_move_8_ai_pcdi,
	/* 1EBB */ op_move_8_ai_pcix,
	/* 1EBC */ op_move_8_ai_i,
	/* 1EBD */ op_illegal, op_illegal, op_illegal,
	/* 1EC0 */ X8(op_move_8_pi7_d),
	/* 1EC8 */ X8(op_illegal),
	/* 1ED0 */ X8(op_move_8_pi7_ai),
	/* 1ED8 */ X7(op_move_8_pi7_pi),
	/* 1EDF */ op_move_8_pi7_pi7,
	/* 1EE0 */ X7(op_move_8_pi7_pd),
	/* 1EE7 */ op_move_8_pi7_pd7,
	/* 1EE8 */ X8(op_move_8_pi7_di),
	/* 1EF0 */ X8(op_move_8_pi7_ix),
	/* 1EF8 */ op_move_8_pi7_aw,
	/* 1EF9 */ op_move_8_pi7_al,
	/* 1EFA */ op_move_8_pi7_pcdi,
	/* 1EFB */ op_move_8_pi7_pcix,
	/* 1EFC */ op_move_8_pi7_i,
	/* 1EFD */ op_illegal, op_illegal, op_illegal,
	/* 1F00 */ X8(op_move_8_pd7_d),
	/* 1F08 */ X8(op_illegal),
	/* 1F10 */ X8(op_move_8_pd7_ai),
	/* 1F18 */ X7(op_move_8_pd7_pi),
	/* 1F1F */ op_move_8_pd7_pi7,
	/* 1F20 */ X7(op_move_8_pd7_pd),
	/* 1F27 */ op_move_8_pd7_pd7,
	/* 1F28 */ X8(op_move_8_pd7_di),
	/* 1F30 */ X8(op_move_8_pd7_ix),
	/* 1F38 */ op_move_8_pd7_aw,
	/* 1F39 */ op_move_8_pd7_al,
	/* 1F3A */ op_move_8_pd7_pcdi,
	/* 1F3B */ op_move_8_pd7_pcix,
	/* 1F3C */ op_move_8_pd7_i,
	/* 1F3D */ op_illegal, op_illegal, op_illegal,
	/* 1F40 */ X8(op_move_8_di_d),
	/* 1F48 */ X8(op_illegal),
	/* 1F50 */ X8(op_move_8_di_ai),
	/* 1F58 */ X7(op_move_8_di_pi),
	/* 1F5F */ op_move_8_di_pi7,
	/* 1F60 */ X7(op_move_8_di_pd),
	/* 1F67 */ op_move_8_di_pd7,
	/* 1F68 */ X8(op_move_8_di_di),
	/* 1F70 */ X8(op_move_8_di_ix),
	/* 1F78 */ op_move_8_di_aw,
	/* 1F79 */ op_move_8_di_al,
	/* 1F7A */ op_move_8_di_pcdi,
	/* 1F7B */ op_move_8_di_pcix,
	/* 1F7C */ op_move_8_di_i,
	/* 1F7D */ op_illegal, op_illegal, op_illegal,
	/* 1F80 */ X8(op_move_8_ix_d),
	/* 1F88 */ X8(op_illegal),
	/* 1F90 */ X8(op_move_8_ix_ai),
	/* 1F98 */ X7(op_move_8_ix_pi),
	/* 1F9F */ op_move_8_ix_pi7,
	/* 1FA0 */ X7(op_move_8_ix_pd),
	/* 1FA7 */ op_move_8_ix_pd7,
	/* 1FA8 */ X8(op_move_8_ix_di),
	/* 1FB0 */ X8(op_move_8_ix_ix),
	/* 1FB8 */ op_move_8_ix_aw,
	/* 1FB9 */ op_move_8_ix_al,
	/* 1FBA */ op_move_8_ix_pcdi,
	/* 1FBB */ op_move_8_ix_pcix,
	/* 1FBC */ op_move_8_ix_i,
	/* 1FBD */ X64(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 2000 */ X8(op_move_32_d_d),
	/* 2008 */ X8(op_move_32_d_a),
	/* 2010 */ X8(op_move_32_d_ai),
	/* 2018 */ X8(op_move_32_d_pi),
	/* 2020 */ X8(op_move_32_d_pd),
	/* 2028 */ X8(op_move_32_d_di),
	/* 2030 */ X8(op_move_32_d_ix),
	/* 2038 */ op_move_32_d_aw,
	/* 2039 */ op_move_32_d_al,
	/* 203A */ op_move_32_d_pcdi,
	/* 203B */ op_move_32_d_pcix,
	/* 203C */ op_move_32_d_i,
	/* 203D */ op_illegal, op_illegal, op_illegal,
	/* 2040 */ X8(op_movea_32_d),
	/* 2048 */ X8(op_movea_32_a),
	/* 2050 */ X8(op_movea_32_ai),
	/* 2058 */ X8(op_movea_32_pi),
	/* 2060 */ X8(op_movea_32_pd),
	/* 2068 */ X8(op_movea_32_di),
	/* 2070 */ X8(op_movea_32_ix),
	/* 2078 */ op_movea_32_aw,
	/* 2079 */ op_movea_32_al,
	/* 207A */ op_movea_32_pcdi,
	/* 207B */ op_movea_32_pcix,
	/* 207C */ op_movea_32_i,
	/* 207D */ op_illegal, op_illegal, op_illegal,
	/* 2080 */ X8(op_move_32_ai_d),
	/* 2088 */ X8(op_move_32_ai_a),
	/* 2090 */ X8(op_move_32_ai_ai),
	/* 2098 */ X8(op_move_32_ai_pi),
	/* 20A0 */ X8(op_move_32_ai_pd),
	/* 20A8 */ X8(op_move_32_ai_di),
	/* 20B0 */ X8(op_move_32_ai_ix),
	/* 20B8 */ op_move_32_ai_aw,
	/* 20B9 */ op_move_32_ai_al,
	/* 20BA */ op_move_32_ai_pcdi,
	/* 20BB */ op_move_32_ai_pcix,
	/* 20BC */ op_move_32_ai_i,
	/* 20BD */ op_illegal, op_illegal, op_illegal,
	/* 20C0 */ X8(op_move_32_pi_d),
	/* 20C8 */ X8(op_move_32_pi_a),
	/* 20D0 */ X8(op_move_32_pi_ai),
	/* 20D8 */ X8(op_move_32_pi_pi),
	/* 20E0 */ X8(op_move_32_pi_pd),
	/* 20E8 */ X8(op_move_32_pi_di),
	/* 20F0 */ X8(op_move_32_pi_ix),
	/* 20F8 */ op_move_32_pi_aw,
	/* 20F9 */ op_move_32_pi_al,
	/* 20FA */ op_move_32_pi_pcdi,
	/* 20FB */ op_move_32_pi_pcix,
	/* 20FC */ op_move_32_pi_i,
	/* 20FD */ op_illegal, op_illegal, op_illegal,
	/* 2100 */ X8(op_move_32_pd_d),
	/* 2108 */ X8(op_move_32_pd_a),
	/* 2110 */ X8(op_move_32_pd_ai),
	/* 2118 */ X8(op_move_32_pd_pi),
	/* 2120 */ X8(op_move_32_pd_pd),
	/* 2128 */ X8(op_move_32_pd_di),
	/* 2130 */ X8(op_move_32_pd_ix),
	/* 2138 */ op_move_32_pd_aw,
	/* 2139 */ op_move_32_pd_al,
	/* 213A */ op_move_32_pd_pcdi,
	/* 213B */ op_move_32_pd_pcix,
	/* 213C */ op_move_32_pd_i,
	/* 213D */ op_illegal, op_illegal, op_illegal,
	/* 2140 */ X8(op_move_32_di_d),
	/* 2148 */ X8(op_move_32_di_a),
	/* 2150 */ X8(op_move_32_di_ai),
	/* 2158 */ X8(op_move_32_di_pi),
	/* 2160 */ X8(op_move_32_di_pd),
	/* 2168 */ X8(op_move_32_di_di),
	/* 2170 */ X8(op_move_32_di_ix),
	/* 2178 */ op_move_32_di_aw,
	/* 2179 */ op_move_32_di_al,
	/* 217A */ op_move_32_di_pcdi,
	/* 217B */ op_move_32_di_pcix,
	/* 217C */ op_move_32_di_i,
	/* 217D */ op_illegal, op_illegal, op_illegal,
	/* 2180 */ X8(op_move_32_ix_d),
	/* 2188 */ X8(op_move_32_ix_a),
	/* 2190 */ X8(op_move_32_ix_ai),
	/* 2198 */ X8(op_move_32_ix_pi),
	/* 21A0 */ X8(op_move_32_ix_pd),
	/* 21A8 */ X8(op_move_32_ix_di),
	/* 21B0 */ X8(op_move_32_ix_ix),
	/* 21B8 */ op_move_32_ix_aw,
	/* 21B9 */ op_move_32_ix_al,
	/* 21BA */ op_move_32_ix_pcdi,
	/* 21BB */ op_move_32_ix_pcix,
	/* 21BC */ op_move_32_ix_i,
	/* 21BD */ op_illegal, op_illegal, op_illegal,
	/* 21C0 */ X8(op_move_32_aw_d),
	/* 21C8 */ X8(op_move_32_aw_a),
	/* 21D0 */ X8(op_move_32_aw_ai),
	/* 21D8 */ X8(op_move_32_aw_pi),
	/* 21E0 */ X8(op_move_32_aw_pd),
	/* 21E8 */ X8(op_move_32_aw_di),
	/* 21F0 */ X8(op_move_32_aw_ix),
	/* 21F8 */ op_move_32_aw_aw,
	/* 21F9 */ op_move_32_aw_al,
	/* 21FA */ op_move_32_aw_pcdi,
	/* 21FB */ op_move_32_aw_pcix,
	/* 21FC */ op_move_32_aw_i,
	/* 21FD */ op_illegal, op_illegal, op_illegal,
	/* 2200 */ X8(op_move_32_d_d),
	/* 2208 */ X8(op_move_32_d_a),
	/* 2210 */ X8(op_move_32_d_ai),
	/* 2218 */ X8(op_move_32_d_pi),
	/* 2220 */ X8(op_move_32_d_pd),
	/* 2228 */ X8(op_move_32_d_di),
	/* 2230 */ X8(op_move_32_d_ix),
	/* 2238 */ op_move_32_d_aw,
	/* 2239 */ op_move_32_d_al,
	/* 223A */ op_move_32_d_pcdi,
	/* 223B */ op_move_32_d_pcix,
	/* 223C */ op_move_32_d_i,
	/* 223D */ op_illegal, op_illegal, op_illegal,
	/* 2240 */ X8(op_movea_32_d),
	/* 2248 */ X8(op_movea_32_a),
	/* 2250 */ X8(op_movea_32_ai),
	/* 2258 */ X8(op_movea_32_pi),
	/* 2260 */ X8(op_movea_32_pd),
	/* 2268 */ X8(op_movea_32_di),
	/* 2270 */ X8(op_movea_32_ix),
	/* 2278 */ op_movea_32_aw,
	/* 2279 */ op_movea_32_al,
	/* 227A */ op_movea_32_pcdi,
	/* 227B */ op_movea_32_pcix,
	/* 227C */ op_movea_32_i,
	/* 227D */ op_illegal, op_illegal, op_illegal,
	/* 2280 */ X8(op_move_32_ai_d),
	/* 2288 */ X8(op_move_32_ai_a),
	/* 2290 */ X8(op_move_32_ai_ai),
	/* 2298 */ X8(op_move_32_ai_pi),
	/* 22A0 */ X8(op_move_32_ai_pd),
	/* 22A8 */ X8(op_move_32_ai_di),
	/* 22B0 */ X8(op_move_32_ai_ix),
	/* 22B8 */ op_move_32_ai_aw,
	/* 22B9 */ op_move_32_ai_al,
	/* 22BA */ op_move_32_ai_pcdi,
	/* 22BB */ op_move_32_ai_pcix,
	/* 22BC */ op_move_32_ai_i,
	/* 22BD */ op_illegal, op_illegal, op_illegal,
	/* 22C0 */ X8(op_move_32_pi_d),
	/* 22C8 */ X8(op_move_32_pi_a),
	/* 22D0 */ X8(op_move_32_pi_ai),
	/* 22D8 */ X8(op_move_32_pi_pi),
	/* 22E0 */ X8(op_move_32_pi_pd),
	/* 22E8 */ X8(op_move_32_pi_di),
	/* 22F0 */ X8(op_move_32_pi_ix),
	/* 22F8 */ op_move_32_pi_aw,
	/* 22F9 */ op_move_32_pi_al,
	/* 22FA */ op_move_32_pi_pcdi,
	/* 22FB */ op_move_32_pi_pcix,
	/* 22FC */ op_move_32_pi_i,
	/* 22FD */ op_illegal, op_illegal, op_illegal,
	/* 2300 */ X8(op_move_32_pd_d),
	/* 2308 */ X8(op_move_32_pd_a),
	/* 2310 */ X8(op_move_32_pd_ai),
	/* 2318 */ X8(op_move_32_pd_pi),
	/* 2320 */ X8(op_move_32_pd_pd),
	/* 2328 */ X8(op_move_32_pd_di),
	/* 2330 */ X8(op_move_32_pd_ix),
	/* 2338 */ op_move_32_pd_aw,
	/* 2339 */ op_move_32_pd_al,
	/* 233A */ op_move_32_pd_pcdi,
	/* 233B */ op_move_32_pd_pcix,
	/* 233C */ op_move_32_pd_i,
	/* 233D */ op_illegal, op_illegal, op_illegal,
	/* 2340 */ X8(op_move_32_di_d),
	/* 2348 */ X8(op_move_32_di_a),
	/* 2350 */ X8(op_move_32_di_ai),
	/* 2358 */ X8(op_move_32_di_pi),
	/* 2360 */ X8(op_move_32_di_pd),
	/* 2368 */ X8(op_move_32_di_di),
	/* 2370 */ X8(op_move_32_di_ix),
	/* 2378 */ op_move_32_di_aw,
	/* 2379 */ op_move_32_di_al,
	/* 237A */ op_move_32_di_pcdi,
	/* 237B */ op_move_32_di_pcix,
	/* 237C */ op_move_32_di_i,
	/* 237D */ op_illegal, op_illegal, op_illegal,
	/* 2380 */ X8(op_move_32_ix_d),
	/* 2388 */ X8(op_move_32_ix_a),
	/* 2390 */ X8(op_move_32_ix_ai),
	/* 2398 */ X8(op_move_32_ix_pi),
	/* 23A0 */ X8(op_move_32_ix_pd),
	/* 23A8 */ X8(op_move_32_ix_di),
	/* 23B0 */ X8(op_move_32_ix_ix),
	/* 23B8 */ op_move_32_ix_aw,
	/* 23B9 */ op_move_32_ix_al,
	/* 23BA */ op_move_32_ix_pcdi,
	/* 23BB */ op_move_32_ix_pcix,
	/* 23BC */ op_move_32_ix_i,
	/* 23BD */ op_illegal, op_illegal, op_illegal,
	/* 23C0 */ X8(op_move_32_al_d),
	/* 23C8 */ X8(op_move_32_al_a),
	/* 23D0 */ X8(op_move_32_al_ai),
	/* 23D8 */ X8(op_move_32_al_pi),
	/* 23E0 */ X8(op_move_32_al_pd),
	/* 23E8 */ X8(op_move_32_al_di),
	/* 23F0 */ X8(op_move_32_al_ix),
	/* 23F8 */ op_move_32_al_aw,
	/* 23F9 */ op_move_32_al_al,
	/* 23FA */ op_move_32_al_pcdi,
	/* 23FB */ op_move_32_al_pcix,
	/* 23FC */ op_move_32_al_i,
	/* 23FD */ op_illegal, op_illegal, op_illegal,
	/* 2400 */ X8(op_move_32_d_d),
	/* 2408 */ X8(op_move_32_d_a),
	/* 2410 */ X8(op_move_32_d_ai),
	/* 2418 */ X8(op_move_32_d_pi),
	/* 2420 */ X8(op_move_32_d_pd),
	/* 2428 */ X8(op_move_32_d_di),
	/* 2430 */ X8(op_move_32_d_ix),
	/* 2438 */ op_move_32_d_aw,
	/* 2439 */ op_move_32_d_al,
	/* 243A */ op_move_32_d_pcdi,
	/* 243B */ op_move_32_d_pcix,
	/* 243C */ op_move_32_d_i,
	/* 243D */ op_illegal, op_illegal, op_illegal,
	/* 2440 */ X8(op_movea_32_d),
	/* 2448 */ X8(op_movea_32_a),
	/* 2450 */ X8(op_movea_32_ai),
	/* 2458 */ X8(op_movea_32_pi),
	/* 2460 */ X8(op_movea_32_pd),
	/* 2468 */ X8(op_movea_32_di),
	/* 2470 */ X8(op_movea_32_ix),
	/* 2478 */ op_movea_32_aw,
	/* 2479 */ op_movea_32_al,
	/* 247A */ op_movea_32_pcdi,
	/* 247B */ op_movea_32_pcix,
	/* 247C */ op_movea_32_i,
	/* 247D */ op_illegal, op_illegal, op_illegal,
	/* 2480 */ X8(op_move_32_ai_d),
	/* 2488 */ X8(op_move_32_ai_a),
	/* 2490 */ X8(op_move_32_ai_ai),
	/* 2498 */ X8(op_move_32_ai_pi),
	/* 24A0 */ X8(op_move_32_ai_pd),
	/* 24A8 */ X8(op_move_32_ai_di),
	/* 24B0 */ X8(op_move_32_ai_ix),
	/* 24B8 */ op_move_32_ai_aw,
	/* 24B9 */ op_move_32_ai_al,
	/* 24BA */ op_move_32_ai_pcdi,
	/* 24BB */ op_move_32_ai_pcix,
	/* 24BC */ op_move_32_ai_i,
	/* 24BD */ op_illegal, op_illegal, op_illegal,
	/* 24C0 */ X8(op_move_32_pi_d),
	/* 24C8 */ X8(op_move_32_pi_a),
	/* 24D0 */ X8(op_move_32_pi_ai),
	/* 24D8 */ X8(op_move_32_pi_pi),
	/* 24E0 */ X8(op_move_32_pi_pd),
	/* 24E8 */ X8(op_move_32_pi_di),
	/* 24F0 */ X8(op_move_32_pi_ix),
	/* 24F8 */ op_move_32_pi_aw,
	/* 24F9 */ op_move_32_pi_al,
	/* 24FA */ op_move_32_pi_pcdi,
	/* 24FB */ op_move_32_pi_pcix,
	/* 24FC */ op_move_32_pi_i,
	/* 24FD */ op_illegal, op_illegal, op_illegal,
	/* 2500 */ X8(op_move_32_pd_d),
	/* 2508 */ X8(op_move_32_pd_a),
	/* 2510 */ X8(op_move_32_pd_ai),
	/* 2518 */ X8(op_move_32_pd_pi),
	/* 2520 */ X8(op_move_32_pd_pd),
	/* 2528 */ X8(op_move_32_pd_di),
	/* 2530 */ X8(op_move_32_pd_ix),
	/* 2538 */ op_move_32_pd_aw,
	/* 2539 */ op_move_32_pd_al,
	/* 253A */ op_move_32_pd_pcdi,
	/* 253B */ op_move_32_pd_pcix,
	/* 253C */ op_move_32_pd_i,
	/* 253D */ op_illegal, op_illegal, op_illegal,
	/* 2540 */ X8(op_move_32_di_d),
	/* 2548 */ X8(op_move_32_di_a),
	/* 2550 */ X8(op_move_32_di_ai),
	/* 2558 */ X8(op_move_32_di_pi),
	/* 2560 */ X8(op_move_32_di_pd),
	/* 2568 */ X8(op_move_32_di_di),
	/* 2570 */ X8(op_move_32_di_ix),
	/* 2578 */ op_move_32_di_aw,
	/* 2579 */ op_move_32_di_al,
	/* 257A */ op_move_32_di_pcdi,
	/* 257B */ op_move_32_di_pcix,
	/* 257C */ op_move_32_di_i,
	/* 257D */ op_illegal, op_illegal, op_illegal,
	/* 2580 */ X8(op_move_32_ix_d),
	/* 2588 */ X8(op_move_32_ix_a),
	/* 2590 */ X8(op_move_32_ix_ai),
	/* 2598 */ X8(op_move_32_ix_pi),
	/* 25A0 */ X8(op_move_32_ix_pd),
	/* 25A8 */ X8(op_move_32_ix_di),
	/* 25B0 */ X8(op_move_32_ix_ix),
	/* 25B8 */ op_move_32_ix_aw,
	/* 25B9 */ op_move_32_ix_al,
	/* 25BA */ op_move_32_ix_pcdi,
	/* 25BB */ op_move_32_ix_pcix,
	/* 25BC */ op_move_32_ix_i,
	/* 25BD */ X64(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 2600 */ X8(op_move_32_d_d),
	/* 2608 */ X8(op_move_32_d_a),
	/* 2610 */ X8(op_move_32_d_ai),
	/* 2618 */ X8(op_move_32_d_pi),
	/* 2620 */ X8(op_move_32_d_pd),
	/* 2628 */ X8(op_move_32_d_di),
	/* 2630 */ X8(op_move_32_d_ix),
	/* 2638 */ op_move_32_d_aw,
	/* 2639 */ op_move_32_d_al,
	/* 263A */ op_move_32_d_pcdi,
	/* 263B */ op_move_32_d_pcix,
	/* 263C */ op_move_32_d_i,
	/* 263D */ op_illegal, op_illegal, op_illegal,
	/* 2640 */ X8(op_movea_32_d),
	/* 2648 */ X8(op_movea_32_a),
	/* 2650 */ X8(op_movea_32_ai),
	/* 2658 */ X8(op_movea_32_pi),
	/* 2660 */ X8(op_movea_32_pd),
	/* 2668 */ X8(op_movea_32_di),
	/* 2670 */ X8(op_movea_32_ix),
	/* 2678 */ op_movea_32_aw,
	/* 2679 */ op_movea_32_al,
	/* 267A */ op_movea_32_pcdi,
	/* 267B */ op_movea_32_pcix,
	/* 267C */ op_movea_32_i,
	/* 267D */ op_illegal, op_illegal, op_illegal,
	/* 2680 */ X8(op_move_32_ai_d),
	/* 2688 */ X8(op_move_32_ai_a),
	/* 2690 */ X8(op_move_32_ai_ai),
	/* 2698 */ X8(op_move_32_ai_pi),
	/* 26A0 */ X8(op_move_32_ai_pd),
	/* 26A8 */ X8(op_move_32_ai_di),
	/* 26B0 */ X8(op_move_32_ai_ix),
	/* 26B8 */ op_move_32_ai_aw,
	/* 26B9 */ op_move_32_ai_al,
	/* 26BA */ op_move_32_ai_pcdi,
	/* 26BB */ op_move_32_ai_pcix,
	/* 26BC */ op_move_32_ai_i,
	/* 26BD */ op_illegal, op_illegal, op_illegal,
	/* 26C0 */ X8(op_move_32_pi_d),
	/* 26C8 */ X8(op_move_32_pi_a),
	/* 26D0 */ X8(op_move_32_pi_ai),
	/* 26D8 */ X8(op_move_32_pi_pi),
	/* 26E0 */ X8(op_move_32_pi_pd),
	/* 26E8 */ X8(op_move_32_pi_di),
	/* 26F0 */ X8(op_move_32_pi_ix),
	/* 26F8 */ op_move_32_pi_aw,
	/* 26F9 */ op_move_32_pi_al,
	/* 26FA */ op_move_32_pi_pcdi,
	/* 26FB */ op_move_32_pi_pcix,
	/* 26FC */ op_move_32_pi_i,
	/* 26FD */ op_illegal, op_illegal, op_illegal,
	/* 2700 */ X8(op_move_32_pd_d),
	/* 2708 */ X8(op_move_32_pd_a),
	/* 2710 */ X8(op_move_32_pd_ai),
	/* 2718 */ X8(op_move_32_pd_pi),
	/* 2720 */ X8(op_move_32_pd_pd),
	/* 2728 */ X8(op_move_32_pd_di),
	/* 2730 */ X8(op_move_32_pd_ix),
	/* 2738 */ op_move_32_pd_aw,
	/* 2739 */ op_move_32_pd_al,
	/* 273A */ op_move_32_pd_pcdi,
	/* 273B */ op_move_32_pd_pcix,
	/* 273C */ op_move_32_pd_i,
	/* 273D */ op_illegal, op_illegal, op_illegal,
	/* 2740 */ X8(op_move_32_di_d),
	/* 2748 */ X8(op_move_32_di_a),
	/* 2750 */ X8(op_move_32_di_ai),
	/* 2758 */ X8(op_move_32_di_pi),
	/* 2760 */ X8(op_move_32_di_pd),
	/* 2768 */ X8(op_move_32_di_di),
	/* 2770 */ X8(op_move_32_di_ix),
	/* 2778 */ op_move_32_di_aw,
	/* 2779 */ op_move_32_di_al,
	/* 277A */ op_move_32_di_pcdi,
	/* 277B */ op_move_32_di_pcix,
	/* 277C */ op_move_32_di_i,
	/* 277D */ op_illegal, op_illegal, op_illegal,
	/* 2780 */ X8(op_move_32_ix_d),
	/* 2788 */ X8(op_move_32_ix_a),
	/* 2790 */ X8(op_move_32_ix_ai),
	/* 2798 */ X8(op_move_32_ix_pi),
	/* 27A0 */ X8(op_move_32_ix_pd),
	/* 27A8 */ X8(op_move_32_ix_di),
	/* 27B0 */ X8(op_move_32_ix_ix),
	/* 27B8 */ op_move_32_ix_aw,
	/* 27B9 */ op_move_32_ix_al,
	/* 27BA */ op_move_32_ix_pcdi,
	/* 27BB */ op_move_32_ix_pcix,
	/* 27BC */ op_move_32_ix_i,
	/* 27BD */ X64(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 2800 */ X8(op_move_32_d_d),
	/* 2808 */ X8(op_move_32_d_a),
	/* 2810 */ X8(op_move_32_d_ai),
	/* 2818 */ X8(op_move_32_d_pi),
	/* 2820 */ X8(op_move_32_d_pd),
	/* 2828 */ X8(op_move_32_d_di),
	/* 2830 */ X8(op_move_32_d_ix),
	/* 2838 */ op_move_32_d_aw,
	/* 2839 */ op_move_32_d_al,
	/* 283A */ op_move_32_d_pcdi,
	/* 283B */ op_move_32_d_pcix,
	/* 283C */ op_move_32_d_i,
	/* 283D */ op_illegal, op_illegal, op_illegal,
	/* 2840 */ X8(op_movea_32_d),
	/* 2848 */ X8(op_movea_32_a),
	/* 2850 */ X8(op_movea_32_ai),
	/* 2858 */ X8(op_movea_32_pi),
	/* 2860 */ X8(op_movea_32_pd),
	/* 2868 */ X8(op_movea_32_di),
	/* 2870 */ X8(op_movea_32_ix),
	/* 2878 */ op_movea_32_aw,
	/* 2879 */ op_movea_32_al,
	/* 287A */ op_movea_32_pcdi,
	/* 287B */ op_movea_32_pcix,
	/* 287C */ op_movea_32_i,
	/* 287D */ op_illegal, op_illegal, op_illegal,
	/* 2880 */ X8(op_move_32_ai_d),
	/* 2888 */ X8(op_move_32_ai_a),
	/* 2890 */ X8(op_move_32_ai_ai),
	/* 2898 */ X8(op_move_32_ai_pi),
	/* 28A0 */ X8(op_move_32_ai_pd),
	/* 28A8 */ X8(op_move_32_ai_di),
	/* 28B0 */ X8(op_move_32_ai_ix),
	/* 28B8 */ op_move_32_ai_aw,
	/* 28B9 */ op_move_32_ai_al,
	/* 28BA */ op_move_32_ai_pcdi,
	/* 28BB */ op_move_32_ai_pcix,
	/* 28BC */ op_move_32_ai_i,
	/* 28BD */ op_illegal, op_illegal, op_illegal,
	/* 28C0 */ X8(op_move_32_pi_d),
	/* 28C8 */ X8(op_move_32_pi_a),
	/* 28D0 */ X8(op_move_32_pi_ai),
	/* 28D8 */ X8(op_move_32_pi_pi),
	/* 28E0 */ X8(op_move_32_pi_pd),
	/* 28E8 */ X8(op_move_32_pi_di),
	/* 28F0 */ X8(op_move_32_pi_ix),
	/* 28F8 */ op_move_32_pi_aw,
	/* 28F9 */ op_move_32_pi_al,
	/* 28FA */ op_move_32_pi_pcdi,
	/* 28FB */ op_move_32_pi_pcix,
	/* 28FC */ op_move_32_pi_i,
	/* 28FD */ op_illegal, op_illegal, op_illegal,
	/* 2900 */ X8(op_move_32_pd_d),
	/* 2908 */ X8(op_move_32_pd_a),
	/* 2910 */ X8(op_move_32_pd_ai),
	/* 2918 */ X8(op_move_32_pd_pi),
	/* 2920 */ X8(op_move_32_pd_pd),
	/* 2928 */ X8(op_move_32_pd_di),
	/* 2930 */ X8(op_move_32_pd_ix),
	/* 2938 */ op_move_32_pd_aw,
	/* 2939 */ op_move_32_pd_al,
	/* 293A */ op_move_32_pd_pcdi,
	/* 293B */ op_move_32_pd_pcix,
	/* 293C */ op_move_32_pd_i,
	/* 293D */ op_illegal, op_illegal, op_illegal,
	/* 2940 */ X8(op_move_32_di_d),
	/* 2948 */ X8(op_move_32_di_a),
	/* 2950 */ X8(op_move_32_di_ai),
	/* 2958 */ X8(op_move_32_di_pi),
	/* 2960 */ X8(op_move_32_di_pd),
	/* 2968 */ X8(op_move_32_di_di),
	/* 2970 */ X8(op_move_32_di_ix),
	/* 2978 */ op_move_32_di_aw,
	/* 2979 */ op_move_32_di_al,
	/* 297A */ op_move_32_di_pcdi,
	/* 297B */ op_move_32_di_pcix,
	/* 297C */ op_move_32_di_i,
	/* 297D */ op_illegal, op_illegal, op_illegal,
	/* 2980 */ X8(op_move_32_ix_d),
	/* 2988 */ X8(op_move_32_ix_a),
	/* 2990 */ X8(op_move_32_ix_ai),
	/* 2998 */ X8(op_move_32_ix_pi),
	/* 29A0 */ X8(op_move_32_ix_pd),
	/* 29A8 */ X8(op_move_32_ix_di),
	/* 29B0 */ X8(op_move_32_ix_ix),
	/* 29B8 */ op_move_32_ix_aw,
	/* 29B9 */ op_move_32_ix_al,
	/* 29BA */ op_move_32_ix_pcdi,
	/* 29BB */ op_move_32_ix_pcix,
	/* 29BC */ op_move_32_ix_i,
	/* 29BD */ X64(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 2A00 */ X8(op_move_32_d_d),
	/* 2A08 */ X8(op_move_32_d_a),
	/* 2A10 */ X8(op_move_32_d_ai),
	/* 2A18 */ X8(op_move_32_d_pi),
	/* 2A20 */ X8(op_move_32_d_pd),
	/* 2A28 */ X8(op_move_32_d_di),
	/* 2A30 */ X8(op_move_32_d_ix),
	/* 2A38 */ op_move_32_d_aw,
	/* 2A39 */ op_move_32_d_al,
	/* 2A3A */ op_move_32_d_pcdi,
	/* 2A3B */ op_move_32_d_pcix,
	/* 2A3C */ op_move_32_d_i,
	/* 2A3D */ op_illegal, op_illegal, op_illegal,
	/* 2A40 */ X8(op_movea_32_d),
	/* 2A48 */ X8(op_movea_32_a),
	/* 2A50 */ X8(op_movea_32_ai),
	/* 2A58 */ X8(op_movea_32_pi),
	/* 2A60 */ X8(op_movea_32_pd),
	/* 2A68 */ X8(op_movea_32_di),
	/* 2A70 */ X8(op_movea_32_ix),
	/* 2A78 */ op_movea_32_aw,
	/* 2A79 */ op_movea_32_al,
	/* 2A7A */ op_movea_32_pcdi,
	/* 2A7B */ op_movea_32_pcix,
	/* 2A7C */ op_movea_32_i,
	/* 2A7D */ op_illegal, op_illegal, op_illegal,
	/* 2A80 */ X8(op_move_32_ai_d),
	/* 2A88 */ X8(op_move_32_ai_a),
	/* 2A90 */ X8(op_move_32_ai_ai),
	/* 2A98 */ X8(op_move_32_ai_pi),
	/* 2AA0 */ X8(op_move_32_ai_pd),
	/* 2AA8 */ X8(op_move_32_ai_di),
	/* 2AB0 */ X8(op_move_32_ai_ix),
	/* 2AB8 */ op_move_32_ai_aw,
	/* 2AB9 */ op_move_32_ai_al,
	/* 2ABA */ op_move_32_ai_pcdi,
	/* 2ABB */ op_move_32_ai_pcix,
	/* 2ABC */ op_move_32_ai_i,
	/* 2ABD */ op_illegal, op_illegal, op_illegal,
	/* 2AC0 */ X8(op_move_32_pi_d),
	/* 2AC8 */ X8(op_move_32_pi_a),
	/* 2AD0 */ X8(op_move_32_pi_ai),
	/* 2AD8 */ X8(op_move_32_pi_pi),
	/* 2AE0 */ X8(op_move_32_pi_pd),
	/* 2AE8 */ X8(op_move_32_pi_di),
	/* 2AF0 */ X8(op_move_32_pi_ix),
	/* 2AF8 */ op_move_32_pi_aw,
	/* 2AF9 */ op_move_32_pi_al,
	/* 2AFA */ op_move_32_pi_pcdi,
	/* 2AFB */ op_move_32_pi_pcix,
	/* 2AFC */ op_move_32_pi_i,
	/* 2AFD */ op_illegal, op_illegal, op_illegal,
	/* 2B00 */ X8(op_move_32_pd_d),
	/* 2B08 */ X8(op_move_32_pd_a),
	/* 2B10 */ X8(op_move_32_pd_ai),
	/* 2B18 */ X8(op_move_32_pd_pi),
	/* 2B20 */ X8(op_move_32_pd_pd),
	/* 2B28 */ X8(op_move_32_pd_di),
	/* 2B30 */ X8(op_move_32_pd_ix),
	/* 2B38 */ op_move_32_pd_aw,
	/* 2B39 */ op_move_32_pd_al,
	/* 2B3A */ op_move_32_pd_pcdi,
	/* 2B3B */ op_move_32_pd_pcix,
	/* 2B3C */ op_move_32_pd_i,
	/* 2B3D */ op_illegal, op_illegal, op_illegal,
	/* 2B40 */ X8(op_move_32_di_d),
	/* 2B48 */ X8(op_move_32_di_a),
	/* 2B50 */ X8(op_move_32_di_ai),
	/* 2B58 */ X8(op_move_32_di_pi),
	/* 2B60 */ X8(op_move_32_di_pd),
	/* 2B68 */ X8(op_move_32_di_di),
	/* 2B70 */ X8(op_move_32_di_ix),
	/* 2B78 */ op_move_32_di_aw,
	/* 2B79 */ op_move_32_di_al,
	/* 2B7A */ op_move_32_di_pcdi,
	/* 2B7B */ op_move_32_di_pcix,
	/* 2B7C */ op_move_32_di_i,
	/* 2B7D */ op_illegal, op_illegal, op_illegal,
	/* 2B80 */ X8(op_move_32_ix_d),
	/* 2B88 */ X8(op_move_32_ix_a),
	/* 2B90 */ X8(op_move_32_ix_ai),
	/* 2B98 */ X8(op_move_32_ix_pi),
	/* 2BA0 */ X8(op_move_32_ix_pd),
	/* 2BA8 */ X8(op_move_32_ix_di),
	/* 2BB0 */ X8(op_move_32_ix_ix),
	/* 2BB8 */ op_move_32_ix_aw,
	/* 2BB9 */ op_move_32_ix_al,
	/* 2BBA */ op_move_32_ix_pcdi,
	/* 2BBB */ op_move_32_ix_pcix,
	/* 2BBC */ op_move_32_ix_i,
	/* 2BBD */ X64(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 2C00 */ X8(op_move_32_d_d),
	/* 2C08 */ X8(op_move_32_d_a),
	/* 2C10 */ X8(op_move_32_d_ai),
	/* 2C18 */ X8(op_move_32_d_pi),
	/* 2C20 */ X8(op_move_32_d_pd),
	/* 2C28 */ X8(op_move_32_d_di),
	/* 2C30 */ X8(op_move_32_d_ix),
	/* 2C38 */ op_move_32_d_aw,
	/* 2C39 */ op_move_32_d_al,
	/* 2C3A */ op_move_32_d_pcdi,
	/* 2C3B */ op_move_32_d_pcix,
	/* 2C3C */ op_move_32_d_i,
	/* 2C3D */ op_illegal, op_illegal, op_illegal,
	/* 2C40 */ X8(op_movea_32_d),
	/* 2C48 */ X8(op_movea_32_a),
	/* 2C50 */ X8(op_movea_32_ai),
	/* 2C58 */ X8(op_movea_32_pi),
	/* 2C60 */ X8(op_movea_32_pd),
	/* 2C68 */ X8(op_movea_32_di),
	/* 2C70 */ X8(op_movea_32_ix),
	/* 2C78 */ op_movea_32_aw,
	/* 2C79 */ op_movea_32_al,
	/* 2C7A */ op_movea_32_pcdi,
	/* 2C7B */ op_movea_32_pcix,
	/* 2C7C */ op_movea_32_i,
	/* 2C7D */ op_illegal, op_illegal, op_illegal,
	/* 2C80 */ X8(op_move_32_ai_d),
	/* 2C88 */ X8(op_move_32_ai_a),
	/* 2C90 */ X8(op_move_32_ai_ai),
	/* 2C98 */ X8(op_move_32_ai_pi),
	/* 2CA0 */ X8(op_move_32_ai_pd),
	/* 2CA8 */ X8(op_move_32_ai_di),
	/* 2CB0 */ X8(op_move_32_ai_ix),
	/* 2CB8 */ op_move_32_ai_aw,
	/* 2CB9 */ op_move_32_ai_al,
	/* 2CBA */ op_move_32_ai_pcdi,
	/* 2CBB */ op_move_32_ai_pcix,
	/* 2CBC */ op_move_32_ai_i,
	/* 2CBD */ op_illegal, op_illegal, op_illegal,
	/* 2CC0 */ X8(op_move_32_pi_d),
	/* 2CC8 */ X8(op_move_32_pi_a),
	/* 2CD0 */ X8(op_move_32_pi_ai),
	/* 2CD8 */ X8(op_move_32_pi_pi),
	/* 2CE0 */ X8(op_move_32_pi_pd),
	/* 2CE8 */ X8(op_move_32_pi_di),
	/* 2CF0 */ X8(op_move_32_pi_ix),
	/* 2CF8 */ op_move_32_pi_aw,
	/* 2CF9 */ op_move_32_pi_al,
	/* 2CFA */ op_move_32_pi_pcdi,
	/* 2CFB */ op_move_32_pi_pcix,
	/* 2CFC */ op_move_32_pi_i,
	/* 2CFD */ op_illegal, op_illegal, op_illegal,
	/* 2D00 */ X8(op_move_32_pd_d),
	/* 2D08 */ X8(op_move_32_pd_a),
	/* 2D10 */ X8(op_move_32_pd_ai),
	/* 2D18 */ X8(op_move_32_pd_pi),
	/* 2D20 */ X8(op_move_32_pd_pd),
	/* 2D28 */ X8(op_move_32_pd_di),
	/* 2D30 */ X8(op_move_32_pd_ix),
	/* 2D38 */ op_move_32_pd_aw,
	/* 2D39 */ op_move_32_pd_al,
	/* 2D3A */ op_move_32_pd_pcdi,
	/* 2D3B */ op_move_32_pd_pcix,
	/* 2D3C */ op_move_32_pd_i,
	/* 2D3D */ op_illegal, op_illegal, op_illegal,
	/* 2D40 */ X8(op_move_32_di_d),
	/* 2D48 */ X8(op_move_32_di_a),
	/* 2D50 */ X8(op_move_32_di_ai),
	/* 2D58 */ X8(op_move_32_di_pi),
	/* 2D60 */ X8(op_move_32_di_pd),
	/* 2D68 */ X8(op_move_32_di_di),
	/* 2D70 */ X8(op_move_32_di_ix),
	/* 2D78 */ op_move_32_di_aw,
	/* 2D79 */ op_move_32_di_al,
	/* 2D7A */ op_move_32_di_pcdi,
	/* 2D7B */ op_move_32_di_pcix,
	/* 2D7C */ op_move_32_di_i,
	/* 2D7D */ op_illegal, op_illegal, op_illegal,
	/* 2D80 */ X8(op_move_32_ix_d),
	/* 2D88 */ X8(op_move_32_ix_a),
	/* 2D90 */ X8(op_move_32_ix_ai),
	/* 2D98 */ X8(op_move_32_ix_pi),
	/* 2DA0 */ X8(op_move_32_ix_pd),
	/* 2DA8 */ X8(op_move_32_ix_di),
	/* 2DB0 */ X8(op_move_32_ix_ix),
	/* 2DB8 */ op_move_32_ix_aw,
	/* 2DB9 */ op_move_32_ix_al,
	/* 2DBA */ op_move_32_ix_pcdi,
	/* 2DBB */ op_move_32_ix_pcix,
	/* 2DBC */ op_move_32_ix_i,
	/* 2DBD */ X64(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 2E00 */ X8(op_move_32_d_d),
	/* 2E08 */ X8(op_move_32_d_a),
	/* 2E10 */ X8(op_move_32_d_ai),
	/* 2E18 */ X8(op_move_32_d_pi),
	/* 2E20 */ X8(op_move_32_d_pd),
	/* 2E28 */ X8(op_move_32_d_di),
	/* 2E30 */ X8(op_move_32_d_ix),
	/* 2E38 */ op_move_32_d_aw,
	/* 2E39 */ op_move_32_d_al,
	/* 2E3A */ op_move_32_d_pcdi,
	/* 2E3B */ op_move_32_d_pcix,
	/* 2E3C */ op_move_32_d_i,
	/* 2E3D */ op_illegal, op_illegal, op_illegal,
	/* 2E40 */ X8(op_movea_32_d),
	/* 2E48 */ X8(op_movea_32_a),
	/* 2E50 */ X8(op_movea_32_ai),
	/* 2E58 */ X8(op_movea_32_pi),
	/* 2E60 */ X8(op_movea_32_pd),
	/* 2E68 */ X8(op_movea_32_di),
	/* 2E70 */ X8(op_movea_32_ix),
	/* 2E78 */ op_movea_32_aw,
	/* 2E79 */ op_movea_32_al,
	/* 2E7A */ op_movea_32_pcdi,
	/* 2E7B */ op_movea_32_pcix,
	/* 2E7C */ op_movea_32_i,
	/* 2E7D */ op_illegal, op_illegal, op_illegal,
	/* 2E80 */ X8(op_move_32_ai_d),
	/* 2E88 */ X8(op_move_32_ai_a),
	/* 2E90 */ X8(op_move_32_ai_ai),
	/* 2E98 */ X8(op_move_32_ai_pi),
	/* 2EA0 */ X8(op_move_32_ai_pd),
	/* 2EA8 */ X8(op_move_32_ai_di),
	/* 2EB0 */ X8(op_move_32_ai_ix),
	/* 2EB8 */ op_move_32_ai_aw,
	/* 2EB9 */ op_move_32_ai_al,
	/* 2EBA */ op_move_32_ai_pcdi,
	/* 2EBB */ op_move_32_ai_pcix,
	/* 2EBC */ op_move_32_ai_i,
	/* 2EBD */ op_illegal, op_illegal, op_illegal,
	/* 2EC0 */ X8(op_move_32_pi_d),
	/* 2EC8 */ X8(op_move_32_pi_a),
	/* 2ED0 */ X8(op_move_32_pi_ai),
	/* 2ED8 */ X8(op_move_32_pi_pi),
	/* 2EE0 */ X8(op_move_32_pi_pd),
	/* 2EE8 */ X8(op_move_32_pi_di),
	/* 2EF0 */ X8(op_move_32_pi_ix),
	/* 2EF8 */ op_move_32_pi_aw,
	/* 2EF9 */ op_move_32_pi_al,
	/* 2EFA */ op_move_32_pi_pcdi,
	/* 2EFB */ op_move_32_pi_pcix,
	/* 2EFC */ op_move_32_pi_i,
	/* 2EFD */ op_illegal, op_illegal, op_illegal,
	/* 2F00 */ X8(op_move_32_pd_d),
	/* 2F08 */ X8(op_move_32_pd_a),
	/* 2F10 */ X8(op_move_32_pd_ai),
	/* 2F18 */ X8(op_move_32_pd_pi),
	/* 2F20 */ X8(op_move_32_pd_pd),
	/* 2F28 */ X8(op_move_32_pd_di),
	/* 2F30 */ X8(op_move_32_pd_ix),
	/* 2F38 */ op_move_32_pd_aw,
	/* 2F39 */ op_move_32_pd_al,
	/* 2F3A */ op_move_32_pd_pcdi,
	/* 2F3B */ op_move_32_pd_pcix,
	/* 2F3C */ op_move_32_pd_i,
	/* 2F3D */ op_illegal, op_illegal, op_illegal,
	/* 2F40 */ X8(op_move_32_di_d),
	/* 2F48 */ X8(op_move_32_di_a),
	/* 2F50 */ X8(op_move_32_di_ai),
	/* 2F58 */ X8(op_move_32_di_pi),
	/* 2F60 */ X8(op_move_32_di_pd),
	/* 2F68 */ X8(op_move_32_di_di),
	/* 2F70 */ X8(op_move_32_di_ix),
	/* 2F78 */ op_move_32_di_aw,
	/* 2F79 */ op_move_32_di_al,
	/* 2F7A */ op_move_32_di_pcdi,
	/* 2F7B */ op_move_32_di_pcix,
	/* 2F7C */ op_move_32_di_i,
	/* 2F7D */ op_illegal, op_illegal, op_illegal,
	/* 2F80 */ X8(op_move_32_ix_d),
	/* 2F88 */ X8(op_move_32_ix_a),
	/* 2F90 */ X8(op_move_32_ix_ai),
	/* 2F98 */ X8(op_move_32_ix_pi),
	/* 2FA0 */ X8(op_move_32_ix_pd),
	/* 2FA8 */ X8(op_move_32_ix_di),
	/* 2FB0 */ X8(op_move_32_ix_ix),
	/* 2FB8 */ op_move_32_ix_aw,
	/* 2FB9 */ op_move_32_ix_al,
	/* 2FBA */ op_move_32_ix_pcdi,
	/* 2FBB */ op_move_32_ix_pcix,
	/* 2FBC */ op_move_32_ix_i,
	/* 2FBD */ X64(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 3000 */ X8(op_move_16_d_d),
	/* 3008 */ X8(op_move_16_d_a),
	/* 3010 */ X8(op_move_16_d_ai),
	/* 3018 */ X8(op_move_16_d_pi),
	/* 3020 */ X8(op_move_16_d_pd),
	/* 3028 */ X8(op_move_16_d_di),
	/* 3030 */ X8(op_move_16_d_ix),
	/* 3038 */ op_move_16_d_aw,
	/* 3039 */ op_move_16_d_al,
	/* 303A */ op_move_16_d_pcdi,
	/* 303B */ op_move_16_d_pcix,
	/* 303C */ op_move_16_d_i,
	/* 303D */ op_illegal, op_illegal, op_illegal,
	/* 3040 */ X8(op_movea_16_d),
	/* 3048 */ X8(op_movea_16_a),
	/* 3050 */ X8(op_movea_16_ai),
	/* 3058 */ X8(op_movea_16_pi),
	/* 3060 */ X8(op_movea_16_pd),
	/* 3068 */ X8(op_movea_16_di),
	/* 3070 */ X8(op_movea_16_ix),
	/* 3078 */ op_movea_16_aw,
	/* 3079 */ op_movea_16_al,
	/* 307A */ op_movea_16_pcdi,
	/* 307B */ op_movea_16_pcix,
	/* 307C */ op_movea_16_i,
	/* 307D */ op_illegal, op_illegal, op_illegal,
	/* 3080 */ X8(op_move_16_ai_d),
	/* 3088 */ X8(op_move_16_ai_a),
	/* 3090 */ X8(op_move_16_ai_ai),
	/* 3098 */ X8(op_move_16_ai_pi),
	/* 30A0 */ X8(op_move_16_ai_pd),
	/* 30A8 */ X8(op_move_16_ai_di),
	/* 30B0 */ X8(op_move_16_ai_ix),
	/* 30B8 */ op_move_16_ai_aw,
	/* 30B9 */ op_move_16_ai_al,
	/* 30BA */ op_move_16_ai_pcdi,
	/* 30BB */ op_move_16_ai_pcix,
	/* 30BC */ op_move_16_ai_i,
	/* 30BD */ op_illegal, op_illegal, op_illegal,
	/* 30C0 */ X8(op_move_16_pi_d),
	/* 30C8 */ X8(op_move_16_pi_a),
	/* 30D0 */ X8(op_move_16_pi_ai),
	/* 30D8 */ X8(op_move_16_pi_pi),
	/* 30E0 */ X8(op_move_16_pi_pd),
	/* 30E8 */ X8(op_move_16_pi_di),
	/* 30F0 */ X8(op_move_16_pi_ix),
	/* 30F8 */ op_move_16_pi_aw,
	/* 30F9 */ op_move_16_pi_al,
	/* 30FA */ op_move_16_pi_pcdi,
	/* 30FB */ op_move_16_pi_pcix,
	/* 30FC */ op_move_16_pi_i,
	/* 30FD */ op_illegal, op_illegal, op_illegal,
	/* 3100 */ X8(op_move_16_pd_d),
	/* 3108 */ X8(op_move_16_pd_a),
	/* 3110 */ X8(op_move_16_pd_ai),
	/* 3118 */ X8(op_move_16_pd_pi),
	/* 3120 */ X8(op_move_16_pd_pd),
	/* 3128 */ X8(op_move_16_pd_di),
	/* 3130 */ X8(op_move_16_pd_ix),
	/* 3138 */ op_move_16_pd_aw,
	/* 3139 */ op_move_16_pd_al,
	/* 313A */ op_move_16_pd_pcdi,
	/* 313B */ op_move_16_pd_pcix,
	/* 313C */ op_move_16_pd_i,
	/* 313D */ op_illegal, op_illegal, op_illegal,
	/* 3140 */ X8(op_move_16_di_d),
	/* 3148 */ X8(op_move_16_di_a),
	/* 3150 */ X8(op_move_16_di_ai),
	/* 3158 */ X8(op_move_16_di_pi),
	/* 3160 */ X8(op_move_16_di_pd),
	/* 3168 */ X8(op_move_16_di_di),
	/* 3170 */ X8(op_move_16_di_ix),
	/* 3178 */ op_move_16_di_aw,
	/* 3179 */ op_move_16_di_al,
	/* 317A */ op_move_16_di_pcdi,
	/* 317B */ op_move_16_di_pcix,
	/* 317C */ op_move_16_di_i,
	/* 317D */ op_illegal, op_illegal, op_illegal,
	/* 3180 */ X8(op_move_16_ix_d),
	/* 3188 */ X8(op_move_16_ix_a),
	/* 3190 */ X8(op_move_16_ix_ai),
	/* 3198 */ X8(op_move_16_ix_pi),
	/* 31A0 */ X8(op_move_16_ix_pd),
	/* 31A8 */ X8(op_move_16_ix_di),
	/* 31B0 */ X8(op_move_16_ix_ix),
	/* 31B8 */ op_move_16_ix_aw,
	/* 31B9 */ op_move_16_ix_al,
	/* 31BA */ op_move_16_ix_pcdi,
	/* 31BB */ op_move_16_ix_pcix,
	/* 31BC */ op_move_16_ix_i,
	/* 31BD */ op_illegal, op_illegal, op_illegal,
	/* 31C0 */ X8(op_move_16_aw_d),
	/* 31C8 */ X8(op_move_16_aw_a),
	/* 31D0 */ X8(op_move_16_aw_ai),
	/* 31D8 */ X8(op_move_16_aw_pi),
	/* 31E0 */ X8(op_move_16_aw_pd),
	/* 31E8 */ X8(op_move_16_aw_di),
	/* 31F0 */ X8(op_move_16_aw_ix),
	/* 31F8 */ op_move_16_aw_aw,
	/* 31F9 */ op_move_16_aw_al,
	/* 31FA */ op_move_16_aw_pcdi,
	/* 31FB */ op_move_16_aw_pcix,
	/* 31FC */ op_move_16_aw_i,
	/* 31FD */ op_illegal, op_illegal, op_illegal,
	/* 3200 */ X8(op_move_16_d_d),
	/* 3208 */ X8(op_move_16_d_a),
	/* 3210 */ X8(op_move_16_d_ai),
	/* 3218 */ X8(op_move_16_d_pi),
	/* 3220 */ X8(op_move_16_d_pd),
	/* 3228 */ X8(op_move_16_d_di),
	/* 3230 */ X8(op_move_16_d_ix),
	/* 3238 */ op_move_16_d_aw,
	/* 3239 */ op_move_16_d_al,
	/* 323A */ op_move_16_d_pcdi,
	/* 323B */ op_move_16_d_pcix,
	/* 323C */ op_move_16_d_i,
	/* 323D */ op_illegal, op_illegal, op_illegal,
	/* 3240 */ X8(op_movea_16_d),
	/* 3248 */ X8(op_movea_16_a),
	/* 3250 */ X8(op_movea_16_ai),
	/* 3258 */ X8(op_movea_16_pi),
	/* 3260 */ X8(op_movea_16_pd),
	/* 3268 */ X8(op_movea_16_di),
	/* 3270 */ X8(op_movea_16_ix),
	/* 3278 */ op_movea_16_aw,
	/* 3279 */ op_movea_16_al,
	/* 327A */ op_movea_16_pcdi,
	/* 327B */ op_movea_16_pcix,
	/* 327C */ op_movea_16_i,
	/* 327D */ op_illegal, op_illegal, op_illegal,
	/* 3280 */ X8(op_move_16_ai_d),
	/* 3288 */ X8(op_move_16_ai_a),
	/* 3290 */ X8(op_move_16_ai_ai),
	/* 3298 */ X8(op_move_16_ai_pi),
	/* 32A0 */ X8(op_move_16_ai_pd),
	/* 32A8 */ X8(op_move_16_ai_di),
	/* 32B0 */ X8(op_move_16_ai_ix),
	/* 32B8 */ op_move_16_ai_aw,
	/* 32B9 */ op_move_16_ai_al,
	/* 32BA */ op_move_16_ai_pcdi,
	/* 32BB */ op_move_16_ai_pcix,
	/* 32BC */ op_move_16_ai_i,
	/* 32BD */ op_illegal, op_illegal, op_illegal,
	/* 32C0 */ X8(op_move_16_pi_d),
	/* 32C8 */ X8(op_move_16_pi_a),
	/* 32D0 */ X8(op_move_16_pi_ai),
	/* 32D8 */ X8(op_move_16_pi_pi),
	/* 32E0 */ X8(op_move_16_pi_pd),
	/* 32E8 */ X8(op_move_16_pi_di),
	/* 32F0 */ X8(op_move_16_pi_ix),
	/* 32F8 */ op_move_16_pi_aw,
	/* 32F9 */ op_move_16_pi_al,
	/* 32FA */ op_move_16_pi_pcdi,
	/* 32FB */ op_move_16_pi_pcix,
	/* 32FC */ op_move_16_pi_i,
	/* 32FD */ op_illegal, op_illegal, op_illegal,
	/* 3300 */ X8(op_move_16_pd_d),
	/* 3308 */ X8(op_move_16_pd_a),
	/* 3310 */ X8(op_move_16_pd_ai),
	/* 3318 */ X8(op_move_16_pd_pi),
	/* 3320 */ X8(op_move_16_pd_pd),
	/* 3328 */ X8(op_move_16_pd_di),
	/* 3330 */ X8(op_move_16_pd_ix),
	/* 3338 */ op_move_16_pd_aw,
	/* 3339 */ op_move_16_pd_al,
	/* 333A */ op_move_16_pd_pcdi,
	/* 333B */ op_move_16_pd_pcix,
	/* 333C */ op_move_16_pd_i,
	/* 333D */ op_illegal, op_illegal, op_illegal,
	/* 3340 */ X8(op_move_16_di_d),
	/* 3348 */ X8(op_move_16_di_a),
	/* 3350 */ X8(op_move_16_di_ai),
	/* 3358 */ X8(op_move_16_di_pi),
	/* 3360 */ X8(op_move_16_di_pd),
	/* 3368 */ X8(op_move_16_di_di),
	/* 3370 */ X8(op_move_16_di_ix),
	/* 3378 */ op_move_16_di_aw,
	/* 3379 */ op_move_16_di_al,
	/* 337A */ op_move_16_di_pcdi,
	/* 337B */ op_move_16_di_pcix,
	/* 337C */ op_move_16_di_i,
	/* 337D */ op_illegal, op_illegal, op_illegal,
	/* 3380 */ X8(op_move_16_ix_d),
	/* 3388 */ X8(op_move_16_ix_a),
	/* 3390 */ X8(op_move_16_ix_ai),
	/* 3398 */ X8(op_move_16_ix_pi),
	/* 33A0 */ X8(op_move_16_ix_pd),
	/* 33A8 */ X8(op_move_16_ix_di),
	/* 33B0 */ X8(op_move_16_ix_ix),
	/* 33B8 */ op_move_16_ix_aw,
	/* 33B9 */ op_move_16_ix_al,
	/* 33BA */ op_move_16_ix_pcdi,
	/* 33BB */ op_move_16_ix_pcix,
	/* 33BC */ op_move_16_ix_i,
	/* 33BD */ op_illegal, op_illegal, op_illegal,
	/* 33C0 */ X8(op_move_16_al_d),
	/* 33C8 */ X8(op_move_16_al_a),
	/* 33D0 */ X8(op_move_16_al_ai),
	/* 33D8 */ X8(op_move_16_al_pi),
	/* 33E0 */ X8(op_move_16_al_pd),
	/* 33E8 */ X8(op_move_16_al_di),
	/* 33F0 */ X8(op_move_16_al_ix),
	/* 33F8 */ op_move_16_al_aw,
	/* 33F9 */ op_move_16_al_al,
	/* 33FA */ op_move_16_al_pcdi,
	/* 33FB */ op_move_16_al_pcix,
	/* 33FC */ op_move_16_al_i,
	/* 33FD */ op_illegal, op_illegal, op_illegal,
	/* 3400 */ X8(op_move_16_d_d),
	/* 3408 */ X8(op_move_16_d_a),
	/* 3410 */ X8(op_move_16_d_ai),
	/* 3418 */ X8(op_move_16_d_pi),
	/* 3420 */ X8(op_move_16_d_pd),
	/* 3428 */ X8(op_move_16_d_di),
	/* 3430 */ X8(op_move_16_d_ix),
	/* 3438 */ op_move_16_d_aw,
	/* 3439 */ op_move_16_d_al,
	/* 343A */ op_move_16_d_pcdi,
	/* 343B */ op_move_16_d_pcix,
	/* 343C */ op_move_16_d_i,
	/* 343D */ op_illegal, op_illegal, op_illegal,
	/* 3440 */ X8(op_movea_16_d),
	/* 3448 */ X8(op_movea_16_a),
	/* 3450 */ X8(op_movea_16_ai),
	/* 3458 */ X8(op_movea_16_pi),
	/* 3460 */ X8(op_movea_16_pd),
	/* 3468 */ X8(op_movea_16_di),
	/* 3470 */ X8(op_movea_16_ix),
	/* 3478 */ op_movea_16_aw,
	/* 3479 */ op_movea_16_al,
	/* 347A */ op_movea_16_pcdi,
	/* 347B */ op_movea_16_pcix,
	/* 347C */ op_movea_16_i,
	/* 347D */ op_illegal, op_illegal, op_illegal,
	/* 3480 */ X8(op_move_16_ai_d),
	/* 3488 */ X8(op_move_16_ai_a),
	/* 3490 */ X8(op_move_16_ai_ai),
	/* 3498 */ X8(op_move_16_ai_pi),
	/* 34A0 */ X8(op_move_16_ai_pd),
	/* 34A8 */ X8(op_move_16_ai_di),
	/* 34B0 */ X8(op_move_16_ai_ix),
	/* 34B8 */ op_move_16_ai_aw,
	/* 34B9 */ op_move_16_ai_al,
	/* 34BA */ op_move_16_ai_pcdi,
	/* 34BB */ op_move_16_ai_pcix,
	/* 34BC */ op_move_16_ai_i,
	/* 34BD */ op_illegal, op_illegal, op_illegal,
	/* 34C0 */ X8(op_move_16_pi_d),
	/* 34C8 */ X8(op_move_16_pi_a),
	/* 34D0 */ X8(op_move_16_pi_ai),
	/* 34D8 */ X8(op_move_16_pi_pi),
	/* 34E0 */ X8(op_move_16_pi_pd),
	/* 34E8 */ X8(op_move_16_pi_di),
	/* 34F0 */ X8(op_move_16_pi_ix),
	/* 34F8 */ op_move_16_pi_aw,
	/* 34F9 */ op_move_16_pi_al,
	/* 34FA */ op_move_16_pi_pcdi,
	/* 34FB */ op_move_16_pi_pcix,
	/* 34FC */ op_move_16_pi_i,
	/* 34FD */ op_illegal, op_illegal, op_illegal,
	/* 3500 */ X8(op_move_16_pd_d),
	/* 3508 */ X8(op_move_16_pd_a),
	/* 3510 */ X8(op_move_16_pd_ai),
	/* 3518 */ X8(op_move_16_pd_pi),
	/* 3520 */ X8(op_move_16_pd_pd),
	/* 3528 */ X8(op_move_16_pd_di),
	/* 3530 */ X8(op_move_16_pd_ix),
	/* 3538 */ op_move_16_pd_aw,
	/* 3539 */ op_move_16_pd_al,
	/* 353A */ op_move_16_pd_pcdi,
	/* 353B */ op_move_16_pd_pcix,
	/* 353C */ op_move_16_pd_i,
	/* 353D */ op_illegal, op_illegal, op_illegal,
	/* 3540 */ X8(op_move_16_di_d),
	/* 3548 */ X8(op_move_16_di_a),
	/* 3550 */ X8(op_move_16_di_ai),
	/* 3558 */ X8(op_move_16_di_pi),
	/* 3560 */ X8(op_move_16_di_pd),
	/* 3568 */ X8(op_move_16_di_di),
	/* 3570 */ X8(op_move_16_di_ix),
	/* 3578 */ op_move_16_di_aw,
	/* 3579 */ op_move_16_di_al,
	/* 357A */ op_move_16_di_pcdi,
	/* 357B */ op_move_16_di_pcix,
	/* 357C */ op_move_16_di_i,
	/* 357D */ op_illegal, op_illegal, op_illegal,
	/* 3580 */ X8(op_move_16_ix_d),
	/* 3588 */ X8(op_move_16_ix_a),
	/* 3590 */ X8(op_move_16_ix_ai),
	/* 3598 */ X8(op_move_16_ix_pi),
	/* 35A0 */ X8(op_move_16_ix_pd),
	/* 35A8 */ X8(op_move_16_ix_di),
	/* 35B0 */ X8(op_move_16_ix_ix),
	/* 35B8 */ op_move_16_ix_aw,
	/* 35B9 */ op_move_16_ix_al,
	/* 35BA */ op_move_16_ix_pcdi,
	/* 35BB */ op_move_16_ix_pcix,
	/* 35BC */ op_move_16_ix_i,
	/* 35BD */ X64(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 3600 */ X8(op_move_16_d_d),
	/* 3608 */ X8(op_move_16_d_a),
	/* 3610 */ X8(op_move_16_d_ai),
	/* 3618 */ X8(op_move_16_d_pi),
	/* 3620 */ X8(op_move_16_d_pd),
	/* 3628 */ X8(op_move_16_d_di),
	/* 3630 */ X8(op_move_16_d_ix),
	/* 3638 */ op_move_16_d_aw,
	/* 3639 */ op_move_16_d_al,
	/* 363A */ op_move_16_d_pcdi,
	/* 363B */ op_move_16_d_pcix,
	/* 363C */ op_move_16_d_i,
	/* 363D */ op_illegal, op_illegal, op_illegal,
	/* 3640 */ X8(op_movea_16_d),
	/* 3648 */ X8(op_movea_16_a),
	/* 3650 */ X8(op_movea_16_ai),
	/* 3658 */ X8(op_movea_16_pi),
	/* 3660 */ X8(op_movea_16_pd),
	/* 3668 */ X8(op_movea_16_di),
	/* 3670 */ X8(op_movea_16_ix),
	/* 3678 */ op_movea_16_aw,
	/* 3679 */ op_movea_16_al,
	/* 367A */ op_movea_16_pcdi,
	/* 367B */ op_movea_16_pcix,
	/* 367C */ op_movea_16_i,
	/* 367D */ op_illegal, op_illegal, op_illegal,
	/* 3680 */ X8(op_move_16_ai_d),
	/* 3688 */ X8(op_move_16_ai_a),
	/* 3690 */ X8(op_move_16_ai_ai),
	/* 3698 */ X8(op_move_16_ai_pi),
	/* 36A0 */ X8(op_move_16_ai_pd),
	/* 36A8 */ X8(op_move_16_ai_di),
	/* 36B0 */ X8(op_move_16_ai_ix),
	/* 36B8 */ op_move_16_ai_aw,
	/* 36B9 */ op_move_16_ai_al,
	/* 36BA */ op_move_16_ai_pcdi,
	/* 36BB */ op_move_16_ai_pcix,
	/* 36BC */ op_move_16_ai_i,
	/* 36BD */ op_illegal, op_illegal, op_illegal,
	/* 36C0 */ X8(op_move_16_pi_d),
	/* 36C8 */ X8(op_move_16_pi_a),
	/* 36D0 */ X8(op_move_16_pi_ai),
	/* 36D8 */ X8(op_move_16_pi_pi),
	/* 36E0 */ X8(op_move_16_pi_pd),
	/* 36E8 */ X8(op_move_16_pi_di),
	/* 36F0 */ X8(op_move_16_pi_ix),
	/* 36F8 */ op_move_16_pi_aw,
	/* 36F9 */ op_move_16_pi_al,
	/* 36FA */ op_move_16_pi_pcdi,
	/* 36FB */ op_move_16_pi_pcix,
	/* 36FC */ op_move_16_pi_i,
	/* 36FD */ op_illegal, op_illegal, op_illegal,
	/* 3700 */ X8(op_move_16_pd_d),
	/* 3708 */ X8(op_move_16_pd_a),
	/* 3710 */ X8(op_move_16_pd_ai),
	/* 3718 */ X8(op_move_16_pd_pi),
	/* 3720 */ X8(op_move_16_pd_pd),
	/* 3728 */ X8(op_move_16_pd_di),
	/* 3730 */ X8(op_move_16_pd_ix),
	/* 3738 */ op_move_16_pd_aw,
	/* 3739 */ op_move_16_pd_al,
	/* 373A */ op_move_16_pd_pcdi,
	/* 373B */ op_move_16_pd_pcix,
	/* 373C */ op_move_16_pd_i,
	/* 373D */ op_illegal, op_illegal, op_illegal,
	/* 3740 */ X8(op_move_16_di_d),
	/* 3748 */ X8(op_move_16_di_a),
	/* 3750 */ X8(op_move_16_di_ai),
	/* 3758 */ X8(op_move_16_di_pi),
	/* 3760 */ X8(op_move_16_di_pd),
	/* 3768 */ X8(op_move_16_di_di),
	/* 3770 */ X8(op_move_16_di_ix),
	/* 3778 */ op_move_16_di_aw,
	/* 3779 */ op_move_16_di_al,
	/* 377A */ op_move_16_di_pcdi,
	/* 377B */ op_move_16_di_pcix,
	/* 377C */ op_move_16_di_i,
	/* 377D */ op_illegal, op_illegal, op_illegal,
	/* 3780 */ X8(op_move_16_ix_d),
	/* 3788 */ X8(op_move_16_ix_a),
	/* 3790 */ X8(op_move_16_ix_ai),
	/* 3798 */ X8(op_move_16_ix_pi),
	/* 37A0 */ X8(op_move_16_ix_pd),
	/* 37A8 */ X8(op_move_16_ix_di),
	/* 37B0 */ X8(op_move_16_ix_ix),
	/* 37B8 */ op_move_16_ix_aw,
	/* 37B9 */ op_move_16_ix_al,
	/* 37BA */ op_move_16_ix_pcdi,
	/* 37BB */ op_move_16_ix_pcix,
	/* 37BC */ op_move_16_ix_i,
	/* 37BD */ X64(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 3800 */ X8(op_move_16_d_d),
	/* 3808 */ X8(op_move_16_d_a),
	/* 3810 */ X8(op_move_16_d_ai),
	/* 3818 */ X8(op_move_16_d_pi),
	/* 3820 */ X8(op_move_16_d_pd),
	/* 3828 */ X8(op_move_16_d_di),
	/* 3830 */ X8(op_move_16_d_ix),
	/* 3838 */ op_move_16_d_aw,
	/* 3839 */ op_move_16_d_al,
	/* 383A */ op_move_16_d_pcdi,
	/* 383B */ op_move_16_d_pcix,
	/* 383C */ op_move_16_d_i,
	/* 383D */ op_illegal, op_illegal, op_illegal,
	/* 3840 */ X8(op_movea_16_d),
	/* 3848 */ X8(op_movea_16_a),
	/* 3850 */ X8(op_movea_16_ai),
	/* 3858 */ X8(op_movea_16_pi),
	/* 3860 */ X8(op_movea_16_pd),
	/* 3868 */ X8(op_movea_16_di),
	/* 3870 */ X8(op_movea_16_ix),
	/* 3878 */ op_movea_16_aw,
	/* 3879 */ op_movea_16_al,
	/* 387A */ op_movea_16_pcdi,
	/* 387B */ op_movea_16_pcix,
	/* 387C */ op_movea_16_i,
	/* 387D */ op_illegal, op_illegal, op_illegal,
	/* 3880 */ X8(op_move_16_ai_d),
	/* 3888 */ X8(op_move_16_ai_a),
	/* 3890 */ X8(op_move_16_ai_ai),
	/* 3898 */ X8(op_move_16_ai_pi),
	/* 38A0 */ X8(op_move_16_ai_pd),
	/* 38A8 */ X8(op_move_16_ai_di),
	/* 38B0 */ X8(op_move_16_ai_ix),
	/* 38B8 */ op_move_16_ai_aw,
	/* 38B9 */ op_move_16_ai_al,
	/* 38BA */ op_move_16_ai_pcdi,
	/* 38BB */ op_move_16_ai_pcix,
	/* 38BC */ op_move_16_ai_i,
	/* 38BD */ op_illegal, op_illegal, op_illegal,
	/* 38C0 */ X8(op_move_16_pi_d),
	/* 38C8 */ X8(op_move_16_pi_a),
	/* 38D0 */ X8(op_move_16_pi_ai),
	/* 38D8 */ X8(op_move_16_pi_pi),
	/* 38E0 */ X8(op_move_16_pi_pd),
	/* 38E8 */ X8(op_move_16_pi_di),
	/* 38F0 */ X8(op_move_16_pi_ix),
	/* 38F8 */ op_move_16_pi_aw,
	/* 38F9 */ op_move_16_pi_al,
	/* 38FA */ op_move_16_pi_pcdi,
	/* 38FB */ op_move_16_pi_pcix,
	/* 38FC */ op_move_16_pi_i,
	/* 38FD */ op_illegal, op_illegal, op_illegal,
	/* 3900 */ X8(op_move_16_pd_d),
	/* 3908 */ X8(op_move_16_pd_a),
	/* 3910 */ X8(op_move_16_pd_ai),
	/* 3918 */ X8(op_move_16_pd_pi),
	/* 3920 */ X8(op_move_16_pd_pd),
	/* 3928 */ X8(op_move_16_pd_di),
	/* 3930 */ X8(op_move_16_pd_ix),
	/* 3938 */ op_move_16_pd_aw,
	/* 3939 */ op_move_16_pd_al,
	/* 393A */ op_move_16_pd_pcdi,
	/* 393B */ op_move_16_pd_pcix,
	/* 393C */ op_move_16_pd_i,
	/* 393D */ op_illegal, op_illegal, op_illegal,
	/* 3940 */ X8(op_move_16_di_d),
	/* 3948 */ X8(op_move_16_di_a),
	/* 3950 */ X8(op_move_16_di_ai),
	/* 3958 */ X8(op_move_16_di_pi),
	/* 3960 */ X8(op_move_16_di_pd),
	/* 3968 */ X8(op_move_16_di_di),
	/* 3970 */ X8(op_move_16_di_ix),
	/* 3978 */ op_move_16_di_aw,
	/* 3979 */ op_move_16_di_al,
	/* 397A */ op_move_16_di_pcdi,
	/* 397B */ op_move_16_di_pcix,
	/* 397C */ op_move_16_di_i,
	/* 397D */ op_illegal, op_illegal, op_illegal,
	/* 3980 */ X8(op_move_16_ix_d),
	/* 3988 */ X8(op_move_16_ix_a),
	/* 3990 */ X8(op_move_16_ix_ai),
	/* 3998 */ X8(op_move_16_ix_pi),
	/* 39A0 */ X8(op_move_16_ix_pd),
	/* 39A8 */ X8(op_move_16_ix_di),
	/* 39B0 */ X8(op_move_16_ix_ix),
	/* 39B8 */ op_move_16_ix_aw,
	/* 39B9 */ op_move_16_ix_al,
	/* 39BA */ op_move_16_ix_pcdi,
	/* 39BB */ op_move_16_ix_pcix,
	/* 39BC */ op_move_16_ix_i,
	/* 39BD */ X64(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 3A00 */ X8(op_move_16_d_d),
	/* 3A08 */ X8(op_move_16_d_a),
	/* 3A10 */ X8(op_move_16_d_ai),
	/* 3A18 */ X8(op_move_16_d_pi),
	/* 3A20 */ X8(op_move_16_d_pd),
	/* 3A28 */ X8(op_move_16_d_di),
	/* 3A30 */ X8(op_move_16_d_ix),
	/* 3A38 */ op_move_16_d_aw,
	/* 3A39 */ op_move_16_d_al,
	/* 3A3A */ op_move_16_d_pcdi,
	/* 3A3B */ op_move_16_d_pcix,
	/* 3A3C */ op_move_16_d_i,
	/* 3A3D */ op_illegal, op_illegal, op_illegal,
	/* 3A40 */ X8(op_movea_16_d),
	/* 3A48 */ X8(op_movea_16_a),
	/* 3A50 */ X8(op_movea_16_ai),
	/* 3A58 */ X8(op_movea_16_pi),
	/* 3A60 */ X8(op_movea_16_pd),
	/* 3A68 */ X8(op_movea_16_di),
	/* 3A70 */ X8(op_movea_16_ix),
	/* 3A78 */ op_movea_16_aw,
	/* 3A79 */ op_movea_16_al,
	/* 3A7A */ op_movea_16_pcdi,
	/* 3A7B */ op_movea_16_pcix,
	/* 3A7C */ op_movea_16_i,
	/* 3A7D */ op_illegal, op_illegal, op_illegal,
	/* 3A80 */ X8(op_move_16_ai_d),
	/* 3A88 */ X8(op_move_16_ai_a),
	/* 3A90 */ X8(op_move_16_ai_ai),
	/* 3A98 */ X8(op_move_16_ai_pi),
	/* 3AA0 */ X8(op_move_16_ai_pd),
	/* 3AA8 */ X8(op_move_16_ai_di),
	/* 3AB0 */ X8(op_move_16_ai_ix),
	/* 3AB8 */ op_move_16_ai_aw,
	/* 3AB9 */ op_move_16_ai_al,
	/* 3ABA */ op_move_16_ai_pcdi,
	/* 3ABB */ op_move_16_ai_pcix,
	/* 3ABC */ op_move_16_ai_i,
	/* 3ABD */ op_illegal, op_illegal, op_illegal,
	/* 3AC0 */ X8(op_move_16_pi_d),
	/* 3AC8 */ X8(op_move_16_pi_a),
	/* 3AD0 */ X8(op_move_16_pi_ai),
	/* 3AD8 */ X8(op_move_16_pi_pi),
	/* 3AE0 */ X8(op_move_16_pi_pd),
	/* 3AE8 */ X8(op_move_16_pi_di),
	/* 3AF0 */ X8(op_move_16_pi_ix),
	/* 3AF8 */ op_move_16_pi_aw,
	/* 3AF9 */ op_move_16_pi_al,
	/* 3AFA */ op_move_16_pi_pcdi,
	/* 3AFB */ op_move_16_pi_pcix,
	/* 3AFC */ op_move_16_pi_i,
	/* 3AFD */ op_illegal, op_illegal, op_illegal,
	/* 3B00 */ X8(op_move_16_pd_d),
	/* 3B08 */ X8(op_move_16_pd_a),
	/* 3B10 */ X8(op_move_16_pd_ai),
	/* 3B18 */ X8(op_move_16_pd_pi),
	/* 3B20 */ X8(op_move_16_pd_pd),
	/* 3B28 */ X8(op_move_16_pd_di),
	/* 3B30 */ X8(op_move_16_pd_ix),
	/* 3B38 */ op_move_16_pd_aw,
	/* 3B39 */ op_move_16_pd_al,
	/* 3B3A */ op_move_16_pd_pcdi,
	/* 3B3B */ op_move_16_pd_pcix,
	/* 3B3C */ op_move_16_pd_i,
	/* 3B3D */ op_illegal, op_illegal, op_illegal,
	/* 3B40 */ X8(op_move_16_di_d),
	/* 3B48 */ X8(op_move_16_di_a),
	/* 3B50 */ X8(op_move_16_di_ai),
	/* 3B58 */ X8(op_move_16_di_pi),
	/* 3B60 */ X8(op_move_16_di_pd),
	/* 3B68 */ X8(op_move_16_di_di),
	/* 3B70 */ X8(op_move_16_di_ix),
	/* 3B78 */ op_move_16_di_aw,
	/* 3B79 */ op_move_16_di_al,
	/* 3B7A */ op_move_16_di_pcdi,
	/* 3B7B */ op_move_16_di_pcix,
	/* 3B7C */ op_move_16_di_i,
	/* 3B7D */ op_illegal, op_illegal, op_illegal,
	/* 3B80 */ X8(op_move_16_ix_d),
	/* 3B88 */ X8(op_move_16_ix_a),
	/* 3B90 */ X8(op_move_16_ix_ai),
	/* 3B98 */ X8(op_move_16_ix_pi),
	/* 3BA0 */ X8(op_move_16_ix_pd),
	/* 3BA8 */ X8(op_move_16_ix_di),
	/* 3BB0 */ X8(op_move_16_ix_ix),
	/* 3BB8 */ op_move_16_ix_aw,
	/* 3BB9 */ op_move_16_ix_al,
	/* 3BBA */ op_move_16_ix_pcdi,
	/* 3BBB */ op_move_16_ix_pcix,
	/* 3BBC */ op_move_16_ix_i,
	/* 3BBD */ X64(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 3C00 */ X8(op_move_16_d_d),
	/* 3C08 */ X8(op_move_16_d_a),
	/* 3C10 */ X8(op_move_16_d_ai),
	/* 3C18 */ X8(op_move_16_d_pi),
	/* 3C20 */ X8(op_move_16_d_pd),
	/* 3C28 */ X8(op_move_16_d_di),
	/* 3C30 */ X8(op_move_16_d_ix),
	/* 3C38 */ op_move_16_d_aw,
	/* 3C39 */ op_move_16_d_al,
	/* 3C3A */ op_move_16_d_pcdi,
	/* 3C3B */ op_move_16_d_pcix,
	/* 3C3C */ op_move_16_d_i,
	/* 3C3D */ op_illegal, op_illegal, op_illegal,
	/* 3C40 */ X8(op_movea_16_d),
	/* 3C48 */ X8(op_movea_16_a),
	/* 3C50 */ X8(op_movea_16_ai),
	/* 3C58 */ X8(op_movea_16_pi),
	/* 3C60 */ X8(op_movea_16_pd),
	/* 3C68 */ X8(op_movea_16_di),
	/* 3C70 */ X8(op_movea_16_ix),
	/* 3C78 */ op_movea_16_aw,
	/* 3C79 */ op_movea_16_al,
	/* 3C7A */ op_movea_16_pcdi,
	/* 3C7B */ op_movea_16_pcix,
	/* 3C7C */ op_movea_16_i,
	/* 3C7D */ op_illegal, op_illegal, op_illegal,
	/* 3C80 */ X8(op_move_16_ai_d),
	/* 3C88 */ X8(op_move_16_ai_a),
	/* 3C90 */ X8(op_move_16_ai_ai),
	/* 3C98 */ X8(op_move_16_ai_pi),
	/* 3CA0 */ X8(op_move_16_ai_pd),
	/* 3CA8 */ X8(op_move_16_ai_di),
	/* 3CB0 */ X8(op_move_16_ai_ix),
	/* 3CB8 */ op_move_16_ai_aw,
	/* 3CB9 */ op_move_16_ai_al,
	/* 3CBA */ op_move_16_ai_pcdi,
	/* 3CBB */ op_move_16_ai_pcix,
	/* 3CBC */ op_move_16_ai_i,
	/* 3CBD */ op_illegal, op_illegal, op_illegal,
	/* 3CC0 */ X8(op_move_16_pi_d),
	/* 3CC8 */ X8(op_move_16_pi_a),
	/* 3CD0 */ X8(op_move_16_pi_ai),
	/* 3CD8 */ X8(op_move_16_pi_pi),
	/* 3CE0 */ X8(op_move_16_pi_pd),
	/* 3CE8 */ X8(op_move_16_pi_di),
	/* 3CF0 */ X8(op_move_16_pi_ix),
	/* 3CF8 */ op_move_16_pi_aw,
	/* 3CF9 */ op_move_16_pi_al,
	/* 3CFA */ op_move_16_pi_pcdi,
	/* 3CFB */ op_move_16_pi_pcix,
	/* 3CFC */ op_move_16_pi_i,
	/* 3CFD */ op_illegal, op_illegal, op_illegal,
	/* 3D00 */ X8(op_move_16_pd_d),
	/* 3D08 */ X8(op_move_16_pd_a),
	/* 3D10 */ X8(op_move_16_pd_ai),
	/* 3D18 */ X8(op_move_16_pd_pi),
	/* 3D20 */ X8(op_move_16_pd_pd),
	/* 3D28 */ X8(op_move_16_pd_di),
	/* 3D30 */ X8(op_move_16_pd_ix),
	/* 3D38 */ op_move_16_pd_aw,
	/* 3D39 */ op_move_16_pd_al,
	/* 3D3A */ op_move_16_pd_pcdi,
	/* 3D3B */ op_move_16_pd_pcix,
	/* 3D3C */ op_move_16_pd_i,
	/* 3D3D */ op_illegal, op_illegal, op_illegal,
	/* 3D40 */ X8(op_move_16_di_d),
	/* 3D48 */ X8(op_move_16_di_a),
	/* 3D50 */ X8(op_move_16_di_ai),
	/* 3D58 */ X8(op_move_16_di_pi),
	/* 3D60 */ X8(op_move_16_di_pd),
	/* 3D68 */ X8(op_move_16_di_di),
	/* 3D70 */ X8(op_move_16_di_ix),
	/* 3D78 */ op_move_16_di_aw,
	/* 3D79 */ op_move_16_di_al,
	/* 3D7A */ op_move_16_di_pcdi,
	/* 3D7B */ op_move_16_di_pcix,
	/* 3D7C */ op_move_16_di_i,
	/* 3D7D */ op_illegal, op_illegal, op_illegal,
	/* 3D80 */ X8(op_move_16_ix_d),
	/* 3D88 */ X8(op_move_16_ix_a),
	/* 3D90 */ X8(op_move_16_ix_ai),
	/* 3D98 */ X8(op_move_16_ix_pi),
	/* 3DA0 */ X8(op_move_16_ix_pd),
	/* 3DA8 */ X8(op_move_16_ix_di),
	/* 3DB0 */ X8(op_move_16_ix_ix),
	/* 3DB8 */ op_move_16_ix_aw,
	/* 3DB9 */ op_move_16_ix_al,
	/* 3DBA */ op_move_16_ix_pcdi,
	/* 3DBB */ op_move_16_ix_pcix,
	/* 3DBC */ op_move_16_ix_i,
	/* 3DBD */ X64(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 3E00 */ X8(op_move_16_d_d),
	/* 3E08 */ X8(op_move_16_d_a),
	/* 3E10 */ X8(op_move_16_d_ai),
	/* 3E18 */ X8(op_move_16_d_pi),
	/* 3E20 */ X8(op_move_16_d_pd),
	/* 3E28 */ X8(op_move_16_d_di),
	/* 3E30 */ X8(op_move_16_d_ix),
	/* 3E38 */ op_move_16_d_aw,
	/* 3E39 */ op_move_16_d_al,
	/* 3E3A */ op_move_16_d_pcdi,
	/* 3E3B */ op_move_16_d_pcix,
	/* 3E3C */ op_move_16_d_i,
	/* 3E3D */ op_illegal, op_illegal, op_illegal,
	/* 3E40 */ X8(op_movea_16_d),
	/* 3E48 */ X8(op_movea_16_a),
	/* 3E50 */ X8(op_movea_16_ai),
	/* 3E58 */ X8(op_movea_16_pi),
	/* 3E60 */ X8(op_movea_16_pd),
	/* 3E68 */ X8(op_movea_16_di),
	/* 3E70 */ X8(op_movea_16_ix),
	/* 3E78 */ op_movea_16_aw,
	/* 3E79 */ op_movea_16_al,
	/* 3E7A */ op_movea_16_pcdi,
	/* 3E7B */ op_movea_16_pcix,
	/* 3E7C */ op_movea_16_i,
	/* 3E7D */ op_illegal, op_illegal, op_illegal,
	/* 3E80 */ X8(op_move_16_ai_d),
	/* 3E88 */ X8(op_move_16_ai_a),
	/* 3E90 */ X8(op_move_16_ai_ai),
	/* 3E98 */ X8(op_move_16_ai_pi),
	/* 3EA0 */ X8(op_move_16_ai_pd),
	/* 3EA8 */ X8(op_move_16_ai_di),
	/* 3EB0 */ X8(op_move_16_ai_ix),
	/* 3EB8 */ op_move_16_ai_aw,
	/* 3EB9 */ op_move_16_ai_al,
	/* 3EBA */ op_move_16_ai_pcdi,
	/* 3EBB */ op_move_16_ai_pcix,
	/* 3EBC */ op_move_16_ai_i,
	/* 3EBD */ op_illegal, op_illegal, op_illegal,
	/* 3EC0 */ X8(op_move_16_pi_d),
	/* 3EC8 */ X8(op_move_16_pi_a),
	/* 3ED0 */ X8(op_move_16_pi_ai),
	/* 3ED8 */ X8(op_move_16_pi_pi),
	/* 3EE0 */ X8(op_move_16_pi_pd),
	/* 3EE8 */ X8(op_move_16_pi_di),
	/* 3EF0 */ X8(op_move_16_pi_ix),
	/* 3EF8 */ op_move_16_pi_aw,
	/* 3EF9 */ op_move_16_pi_al,
	/* 3EFA */ op_move_16_pi_pcdi,
	/* 3EFB */ op_move_16_pi_pcix,
	/* 3EFC */ op_move_16_pi_i,
	/* 3EFD */ op_illegal, op_illegal, op_illegal,
	/* 3F00 */ X8(op_move_16_pd_d),
	/* 3F08 */ X8(op_move_16_pd_a),
	/* 3F10 */ X8(op_move_16_pd_ai),
	/* 3F18 */ X8(op_move_16_pd_pi),
	/* 3F20 */ X8(op_move_16_pd_pd),
	/* 3F28 */ X8(op_move_16_pd_di),
	/* 3F30 */ X8(op_move_16_pd_ix),
	/* 3F38 */ op_move_16_pd_aw,
	/* 3F39 */ op_move_16_pd_al,
	/* 3F3A */ op_move_16_pd_pcdi,
	/* 3F3B */ op_move_16_pd_pcix,
	/* 3F3C */ op_move_16_pd_i,
	/* 3F3D */ op_illegal, op_illegal, op_illegal,
	/* 3F40 */ X8(op_move_16_di_d),
	/* 3F48 */ X8(op_move_16_di_a),
	/* 3F50 */ X8(op_move_16_di_ai),
	/* 3F58 */ X8(op_move_16_di_pi),
	/* 3F60 */ X8(op_move_16_di_pd),
	/* 3F68 */ X8(op_move_16_di_di),
	/* 3F70 */ X8(op_move_16_di_ix),
	/* 3F78 */ op_move_16_di_aw,
	/* 3F79 */ op_move_16_di_al,
	/* 3F7A */ op_move_16_di_pcdi,
	/* 3F7B */ op_move_16_di_pcix,
	/* 3F7C */ op_move_16_di_i,
	/* 3F7D */ op_illegal, op_illegal, op_illegal,
	/* 3F80 */ X8(op_move_16_ix_d),
	/* 3F88 */ X8(op_move_16_ix_a),
	/* 3F90 */ X8(op_move_16_ix_ai),
	/* 3F98 */ X8(op_move_16_ix_pi),
	/* 3FA0 */ X8(op_move_16_ix_pd),
	/* 3FA8 */ X8(op_move_16_ix_di),
	/* 3FB0 */ X8(op_move_16_ix_ix),
	/* 3FB8 */ op_move_16_ix_aw,
	/* 3FB9 */ op_move_16_ix_al,
	/* 3FBA */ op_move_16_ix_pcdi,
	/* 3FBB */ op_move_16_ix_pcix,
	/* 3FBC */ op_move_16_ix_i,
	/* 3FBD */ X64(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 4000 */ X8(op_negx_8_d),
	/* 4008 */ X8(op_illegal),
	/* 4010 */ X8(op_negx_8_ai),
	/* 4018 */ X7(op_negx_8_pi),
	/* 401F */ op_negx_8_pi7,
	/* 4020 */ X7(op_negx_8_pd),
	/* 4027 */ op_negx_8_pd7,
	/* 4028 */ X8(op_negx_8_di),
	/* 4030 */ X8(op_negx_8_ix),
	/* 4038 */ op_negx_8_aw,
	/* 4039 */ op_negx_8_al,
	/* 403A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 4040 */ X8(op_negx_16_d),
	/* 4048 */ X8(op_illegal),
	/* 4050 */ X8(op_negx_16_ai),
	/* 4058 */ X8(op_negx_16_pi),
	/* 4060 */ X8(op_negx_16_pd),
	/* 4068 */ X8(op_negx_16_di),
	/* 4070 */ X8(op_negx_16_ix),
	/* 4078 */ op_negx_16_aw,
	/* 4079 */ op_negx_16_al,
	/* 407A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 4080 */ X8(op_negx_32_d),
	/* 4088 */ X8(op_illegal),
	/* 4090 */ X8(op_negx_32_ai),
	/* 4098 */ X8(op_negx_32_pi),
	/* 40A0 */ X8(op_negx_32_pd),
	/* 40A8 */ X8(op_negx_32_di),
	/* 40B0 */ X8(op_negx_32_ix),
	/* 40B8 */ op_negx_32_aw,
	/* 40B9 */ op_negx_32_al,
	/* 40BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 40C0 */ X8(op_move_16_frs_d),
	/* 40C8 */ X8(op_illegal),
	/* 40D0 */ X8(op_move_16_frs_ai),
	/* 40D8 */ X8(op_move_16_frs_pi),
	/* 40E0 */ X8(op_move_16_frs_pd),
	/* 40E8 */ X8(op_move_16_frs_di),
	/* 40F0 */ X8(op_move_16_frs_ix),
	/* 40F8 */ op_move_16_frs_aw,
	/* 40F9 */ op_move_16_frs_al,
	/* 40FA */ X64(op_illegal), X64(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 4180 */ X8(op_chk_16_d),
	/* 4188 */ X8(op_illegal),
	/* 4190 */ X8(op_chk_16_ai),
	/* 4198 */ X8(op_chk_16_pi),
	/* 41A0 */ X8(op_chk_16_pd),
	/* 41A8 */ X8(op_chk_16_di),
	/* 41B0 */ X8(op_chk_16_ix),
	/* 41B8 */ op_chk_16_aw,
	/* 41B9 */ op_chk_16_al,
	/* 41BA */ op_chk_16_pcdi,
	/* 41BB */ op_chk_16_pcix,
	/* 41BC */ op_chk_16_i,
	/* 41BD */ X8(op_illegal), X8(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 41D0 */ X8(op_lea_32_ai),
	/* 41D8 */ X8(op_illegal), X8(op_illegal),
	/* 41E8 */ X8(op_lea_32_di),
	/* 41F0 */ X8(op_lea_32_ix),
	/* 41F8 */ op_lea_32_aw,
	/* 41F9 */ op_lea_32_al,
	/* 41FA */ op_lea_32_pcdi,
	/* 41FB */ op_lea_32_pcix,
	/* 41FC */ op_illegal, op_illegal, op_illegal, op_illegal,
	/* 4200 */ X8(op_clr_8_d),
	/* 4208 */ X8(op_illegal),
	/* 4210 */ X8(op_clr_8_ai),
	/* 4218 */ X7(op_clr_8_pi),
	/* 421F */ op_clr_8_pi7,
	/* 4220 */ X7(op_clr_8_pd),
	/* 4227 */ op_clr_8_pd7,
	/* 4228 */ X8(op_clr_8_di),
	/* 4230 */ X8(op_clr_8_ix),
	/* 4238 */ op_clr_8_aw,
	/* 4239 */ op_clr_8_al,
	/* 423A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 4240 */ X8(op_clr_16_d),
	/* 4248 */ X8(op_illegal),
	/* 4250 */ X8(op_clr_16_ai),
	/* 4258 */ X8(op_clr_16_pi),
	/* 4260 */ X8(op_clr_16_pd),
	/* 4268 */ X8(op_clr_16_di),
	/* 4270 */ X8(op_clr_16_ix),
	/* 4278 */ op_clr_16_aw,
	/* 4279 */ op_clr_16_al,
	/* 427A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 4280 */ X8(op_clr_32_d),
	/* 4288 */ X8(op_illegal),
	/* 4290 */ X8(op_clr_32_ai),
	/* 4298 */ X8(op_clr_32_pi),
	/* 42A0 */ X8(op_clr_32_pd),
	/* 42A8 */ X8(op_clr_32_di),
	/* 42B0 */ X8(op_clr_32_ix),
	/* 42B8 */ op_clr_32_aw,
	/* 42B9 */ op_clr_32_al,
	/* 42BA */ X64(op_illegal), X64(op_illegal), X64(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 4380 */ X8(op_chk_16_d),
	/* 4388 */ X8(op_illegal),
	/* 4390 */ X8(op_chk_16_ai),
	/* 4398 */ X8(op_chk_16_pi),
	/* 43A0 */ X8(op_chk_16_pd),
	/* 43A8 */ X8(op_chk_16_di),
	/* 43B0 */ X8(op_chk_16_ix),
	/* 43B8 */ op_chk_16_aw,
	/* 43B9 */ op_chk_16_al,
	/* 43BA */ op_chk_16_pcdi,
	/* 43BB */ op_chk_16_pcix,
	/* 43BC */ op_chk_16_i,
	/* 43BD */ X8(op_illegal), X8(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 43D0 */ X8(op_lea_32_ai),
	/* 43D8 */ X8(op_illegal), X8(op_illegal),
	/* 43E8 */ X8(op_lea_32_di),
	/* 43F0 */ X8(op_lea_32_ix),
	/* 43F8 */ op_lea_32_aw,
	/* 43F9 */ op_lea_32_al,
	/* 43FA */ op_lea_32_pcdi,
	/* 43FB */ op_lea_32_pcix,
	/* 43FC */ op_illegal, op_illegal, op_illegal, op_illegal,
	/* 4400 */ X8(op_neg_8_d),
	/* 4408 */ X8(op_illegal),
	/* 4410 */ X8(op_neg_8_ai),
	/* 4418 */ X7(op_neg_8_pi),
	/* 441F */ op_neg_8_pi7,
	/* 4420 */ X7(op_neg_8_pd),
	/* 4427 */ op_neg_8_pd7,
	/* 4428 */ X8(op_neg_8_di),
	/* 4430 */ X8(op_neg_8_ix),
	/* 4438 */ op_neg_8_aw,
	/* 4439 */ op_neg_8_al,
	/* 443A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 4440 */ X8(op_neg_16_d),
	/* 4448 */ X8(op_illegal),
	/* 4450 */ X8(op_neg_16_ai),
	/* 4458 */ X8(op_neg_16_pi),
	/* 4460 */ X8(op_neg_16_pd),
	/* 4468 */ X8(op_neg_16_di),
	/* 4470 */ X8(op_neg_16_ix),
	/* 4478 */ op_neg_16_aw,
	/* 4479 */ op_neg_16_al,
	/* 447A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 4480 */ X8(op_neg_32_d),
	/* 4488 */ X8(op_illegal),
	/* 4490 */ X8(op_neg_32_ai),
	/* 4498 */ X8(op_neg_32_pi),
	/* 44A0 */ X8(op_neg_32_pd),
	/* 44A8 */ X8(op_neg_32_di),
	/* 44B0 */ X8(op_neg_32_ix),
	/* 44B8 */ op_neg_32_aw,
	/* 44B9 */ op_neg_32_al,
	/* 44BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 44C0 */ X8(op_move_16_toc_d),
	/* 44C8 */ X8(op_illegal),
	/* 44D0 */ X8(op_move_16_toc_ai),
	/* 44D8 */ X8(op_move_16_toc_pi),
	/* 44E0 */ X8(op_move_16_toc_pd),
	/* 44E8 */ X8(op_move_16_toc_di),
	/* 44F0 */ X8(op_move_16_toc_ix),
	/* 44F8 */ op_move_16_toc_aw,
	/* 44F9 */ op_move_16_toc_al,
	/* 44FA */ op_move_16_toc_pcdi,
	/* 44FB */ op_move_16_toc_pcix,
	/* 44FC */ op_move_16_toc_i,
	/* 44FD */ X64(op_illegal), X64(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 4580 */ X8(op_chk_16_d),
	/* 4588 */ X8(op_illegal),
	/* 4590 */ X8(op_chk_16_ai),
	/* 4598 */ X8(op_chk_16_pi),
	/* 45A0 */ X8(op_chk_16_pd),
	/* 45A8 */ X8(op_chk_16_di),
	/* 45B0 */ X8(op_chk_16_ix),
	/* 45B8 */ op_chk_16_aw,
	/* 45B9 */ op_chk_16_al,
	/* 45BA */ op_chk_16_pcdi,
	/* 45BB */ op_chk_16_pcix,
	/* 45BC */ op_chk_16_i,
	/* 45BD */ X8(op_illegal), X8(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 45D0 */ X8(op_lea_32_ai),
	/* 45D8 */ X8(op_illegal), X8(op_illegal),
	/* 45E8 */ X8(op_lea_32_di),
	/* 45F0 */ X8(op_lea_32_ix),
	/* 45F8 */ op_lea_32_aw,
	/* 45F9 */ op_lea_32_al,
	/* 45FA */ op_lea_32_pcdi,
	/* 45FB */ op_lea_32_pcix,
	/* 45FC */ op_illegal, op_illegal, op_illegal, op_illegal,
	/* 4600 */ X8(op_not_8_d),
	/* 4608 */ X8(op_illegal),
	/* 4610 */ X8(op_not_8_ai),
	/* 4618 */ X7(op_not_8_pi),
	/* 461F */ op_not_8_pi7,
	/* 4620 */ X7(op_not_8_pd),
	/* 4627 */ op_not_8_pd7,
	/* 4628 */ X8(op_not_8_di),
	/* 4630 */ X8(op_not_8_ix),
	/* 4638 */ op_not_8_aw,
	/* 4639 */ op_not_8_al,
	/* 463A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 4640 */ X8(op_not_16_d),
	/* 4648 */ X8(op_illegal),
	/* 4650 */ X8(op_not_16_ai),
	/* 4658 */ X8(op_not_16_pi),
	/* 4660 */ X8(op_not_16_pd),
	/* 4668 */ X8(op_not_16_di),
	/* 4670 */ X8(op_not_16_ix),
	/* 4678 */ op_not_16_aw,
	/* 4679 */ op_not_16_al,
	/* 467A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 4680 */ X8(op_not_32_d),
	/* 4688 */ X8(op_illegal),
	/* 4690 */ X8(op_not_32_ai),
	/* 4698 */ X8(op_not_32_pi),
	/* 46A0 */ X8(op_not_32_pd),
	/* 46A8 */ X8(op_not_32_di),
	/* 46B0 */ X8(op_not_32_ix),
	/* 46B8 */ op_not_32_aw,
	/* 46B9 */ op_not_32_al,
	/* 46BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 46C0 */ X8(op_move_16_tos_d),
	/* 46C8 */ X8(op_illegal),
	/* 46D0 */ X8(op_move_16_tos_ai),
	/* 46D8 */ X8(op_move_16_tos_pi),
	/* 46E0 */ X8(op_move_16_tos_pd),
	/* 46E8 */ X8(op_move_16_tos_di),
	/* 46F0 */ X8(op_move_16_tos_ix),
	/* 46F8 */ op_move_16_tos_aw,
	/* 46F9 */ op_move_16_tos_al,
	/* 46FA */ op_move_16_tos_pcdi,
	/* 46FB */ op_move_16_tos_pcix,
	/* 46FC */ op_move_16_tos_i,
	/* 46FD */ X64(op_illegal), X64(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 4780 */ X8(op_chk_16_d),
	/* 4788 */ X8(op_illegal),
	/* 4790 */ X8(op_chk_16_ai),
	/* 4798 */ X8(op_chk_16_pi),
	/* 47A0 */ X8(op_chk_16_pd),
	/* 47A8 */ X8(op_chk_16_di),
	/* 47B0 */ X8(op_chk_16_ix),
	/* 47B8 */ op_chk_16_aw,
	/* 47B9 */ op_chk_16_al,
	/* 47BA */ op_chk_16_pcdi,
	/* 47BB */ op_chk_16_pcix,
	/* 47BC */ op_chk_16_i,
	/* 47BD */ X8(op_illegal), X8(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 47D0 */ X8(op_lea_32_ai),
	/* 47D8 */ X8(op_illegal), X8(op_illegal),
	/* 47E8 */ X8(op_lea_32_di),
	/* 47F0 */ X8(op_lea_32_ix),
	/* 47F8 */ op_lea_32_aw,
	/* 47F9 */ op_lea_32_al,
	/* 47FA */ op_lea_32_pcdi,
	/* 47FB */ op_lea_32_pcix,
	/* 47FC */ op_illegal, op_illegal, op_illegal, op_illegal,
	/* 4800 */ X8(op_nbcd_8_d),
	/* 4808 */ X8(op_illegal),
	/* 4810 */ X8(op_nbcd_8_ai),
	/* 4818 */ X7(op_nbcd_8_pi),
	/* 481F */ op_nbcd_8_pi7,
	/* 4820 */ X7(op_nbcd_8_pd),
	/* 4827 */ op_nbcd_8_pd7,
	/* 4828 */ X8(op_nbcd_8_di),
	/* 4830 */ X8(op_nbcd_8_ix),
	/* 4838 */ op_nbcd_8_aw,
	/* 4839 */ op_nbcd_8_al,
	/* 483A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 4840 */ X8(op_swap_32),
	/* 4848 */ X8(op_illegal),
	/* 4850 */ X8(op_pea_32_ai),
	/* 4858 */ X8(op_illegal), X8(op_illegal),
	/* 4868 */ X8(op_pea_32_di),
	/* 4870 */ X8(op_pea_32_ix),
	/* 4878 */ op_pea_32_aw,
	/* 4879 */ op_pea_32_al,
	/* 487A */ op_pea_32_pcdi,
	/* 487B */ op_pea_32_pcix,
	/* 487C */ op_illegal, op_illegal, op_illegal, op_illegal,
	/* 4880 */ X8(op_ext_16),
	/* 4888 */ X8(op_illegal),
	/* 4890 */ X8(op_movem_16_re_ai),
	/* 4898 */ X8(op_illegal),
	/* 48A0 */ X8(op_movem_16_re_pd),
	/* 48A8 */ X8(op_movem_16_re_di),
	/* 48B0 */ X8(op_movem_16_re_ix),
	/* 48B8 */ op_movem_16_re_aw,
	/* 48B9 */ op_movem_16_re_al,
	/* 48BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 48C0 */ X8(op_ext_32),
	/* 48C8 */ X8(op_illegal),
	/* 48D0 */ X8(op_movem_32_re_ai),
	/* 48D8 */ X8(op_illegal),
	/* 48E0 */ X8(op_movem_32_re_pd),
	/* 48E8 */ X8(op_movem_32_re_di),
	/* 48F0 */ X8(op_movem_32_re_ix),
	/* 48F8 */ op_movem_32_re_aw,
	/* 48F9 */ op_movem_32_re_al,
	/* 48FA */ X64(op_illegal), X64(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 4980 */ X8(op_chk_16_d),
	/* 4988 */ X8(op_illegal),
	/* 4990 */ X8(op_chk_16_ai),
	/* 4998 */ X8(op_chk_16_pi),
	/* 49A0 */ X8(op_chk_16_pd),
	/* 49A8 */ X8(op_chk_16_di),
	/* 49B0 */ X8(op_chk_16_ix),
	/* 49B8 */ op_chk_16_aw,
	/* 49B9 */ op_chk_16_al,
	/* 49BA */ op_chk_16_pcdi,
	/* 49BB */ op_chk_16_pcix,
	/* 49BC */ op_chk_16_i,
	/* 49BD */ X8(op_illegal), X8(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 49D0 */ X8(op_lea_32_ai),
	/* 49D8 */ X8(op_illegal), X8(op_illegal),
	/* 49E8 */ X8(op_lea_32_di),
	/* 49F0 */ X8(op_lea_32_ix),
	/* 49F8 */ op_lea_32_aw,
	/* 49F9 */ op_lea_32_al,
	/* 49FA */ op_lea_32_pcdi,
	/* 49FB */ op_lea_32_pcix,
	/* 49FC */ op_illegal, op_illegal, op_illegal, op_illegal,
	/* 4A00 */ X8(op_tst_8_d),
	/* 4A08 */ X8(op_illegal),
	/* 4A10 */ X8(op_tst_8_ai),
	/* 4A18 */ X7(op_tst_8_pi),
	/* 4A1F */ op_tst_8_pi7,
	/* 4A20 */ X7(op_tst_8_pd),
	/* 4A27 */ op_tst_8_pd7,
	/* 4A28 */ X8(op_tst_8_di),
	/* 4A30 */ X8(op_tst_8_ix),
	/* 4A38 */ op_tst_8_aw,
	/* 4A39 */ op_tst_8_al,
	/* 4A3A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 4A40 */ X8(op_tst_16_d),
	/* 4A48 */ X8(op_illegal),
	/* 4A50 */ X8(op_tst_16_ai),
	/* 4A58 */ X8(op_tst_16_pi),
	/* 4A60 */ X8(op_tst_16_pd),
	/* 4A68 */ X8(op_tst_16_di),
	/* 4A70 */ X8(op_tst_16_ix),
	/* 4A78 */ op_tst_16_aw,
	/* 4A79 */ op_tst_16_al,
	/* 4A7A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 4A80 */ X8(op_tst_32_d),
	/* 4A88 */ X8(op_illegal),
	/* 4A90 */ X8(op_tst_32_ai),
	/* 4A98 */ X8(op_tst_32_pi),
	/* 4AA0 */ X8(op_tst_32_pd),
	/* 4AA8 */ X8(op_tst_32_di),
	/* 4AB0 */ X8(op_tst_32_ix),
	/* 4AB8 */ op_tst_32_aw,
	/* 4AB9 */ op_tst_32_al,
	/* 4ABA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 4AC0 */ X8(op_tas_8_d),
	/* 4AC8 */ X8(op_illegal),
	/* 4AD0 */ X8(op_tas_8_ai),
	/* 4AD8 */ X7(op_tas_8_pi),
	/* 4ADF */ op_tas_8_pi7,
	/* 4AE0 */ X7(op_tas_8_pd),
	/* 4AE7 */ op_tas_8_pd7,
	/* 4AE8 */ X8(op_tas_8_di),
	/* 4AF0 */ X8(op_tas_8_ix),
	/* 4AF8 */ op_tas_8_aw,
	/* 4AF9 */ op_tas_8_al,
	/* 4AFA */ X64(op_illegal), X64(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 4B80 */ X8(op_chk_16_d),
	/* 4B88 */ X8(op_illegal),
	/* 4B90 */ X8(op_chk_16_ai),
	/* 4B98 */ X8(op_chk_16_pi),
	/* 4BA0 */ X8(op_chk_16_pd),
	/* 4BA8 */ X8(op_chk_16_di),
	/* 4BB0 */ X8(op_chk_16_ix),
	/* 4BB8 */ op_chk_16_aw,
	/* 4BB9 */ op_chk_16_al,
	/* 4BBA */ op_chk_16_pcdi,
	/* 4BBB */ op_chk_16_pcix,
	/* 4BBC */ op_chk_16_i,
	/* 4BBD */ X8(op_illegal), X8(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 4BD0 */ X8(op_lea_32_ai),
	/* 4BD8 */ X8(op_illegal), X8(op_illegal),
	/* 4BE8 */ X8(op_lea_32_di),
	/* 4BF0 */ X8(op_lea_32_ix),
	/* 4BF8 */ op_lea_32_aw,
	/* 4BF9 */ op_lea_32_al,
	/* 4BFA */ op_lea_32_pcdi,
	/* 4BFB */ op_lea_32_pcix,
	/* 4BFC */ X64(op_illegal), X64(op_illegal), X8(op_illegal), X8(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal,
	/* 4C90 */ X8(op_movem_16_er_ai),
	/* 4C98 */ X8(op_movem_16_er_pi),
	/* 4CA0 */ X8(op_illegal),
	/* 4CA8 */ X8(op_movem_16_er_di),
	/* 4CB0 */ X8(op_movem_16_er_ix),
	/* 4CB8 */ op_movem_16_er_aw,
	/* 4CB9 */ op_movem_16_er_al,
	/* 4CBA */ op_movem_16_er_pcdi,
	/* 4CBB */ op_movem_16_er_pcix,
	/* 4CBC */ X8(op_illegal), X8(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal,
	/* 4CD0 */ X8(op_movem_32_er_ai),
	/* 4CD8 */ X8(op_movem_32_er_pi),
	/* 4CE0 */ X8(op_illegal),
	/* 4CE8 */ X8(op_movem_32_er_di),
	/* 4CF0 */ X8(op_movem_32_er_ix),
	/* 4CF8 */ op_movem_32_er_aw,
	/* 4CF9 */ op_movem_32_er_al,
	/* 4CFA */ op_movem_32_er_pcdi,
	/* 4CFB */ op_movem_32_er_pcix,
	/* 4CFC */ X64(op_illegal), X64(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal,
	/* 4D80 */ X8(op_chk_16_d),
	/* 4D88 */ X8(op_illegal),
	/* 4D90 */ X8(op_chk_16_ai),
	/* 4D98 */ X8(op_chk_16_pi),
	/* 4DA0 */ X8(op_chk_16_pd),
	/* 4DA8 */ X8(op_chk_16_di),
	/* 4DB0 */ X8(op_chk_16_ix),
	/* 4DB8 */ op_chk_16_aw,
	/* 4DB9 */ op_chk_16_al,
	/* 4DBA */ op_chk_16_pcdi,
	/* 4DBB */ op_chk_16_pcix,
	/* 4DBC */ op_chk_16_i,
	/* 4DBD */ X8(op_illegal), X8(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 4DD0 */ X8(op_lea_32_ai),
	/* 4DD8 */ X8(op_illegal), X8(op_illegal),
	/* 4DE8 */ X8(op_lea_32_di),
	/* 4DF0 */ X8(op_lea_32_ix),
	/* 4DF8 */ op_lea_32_aw,
	/* 4DF9 */ op_lea_32_al,
	/* 4DFA */ op_lea_32_pcdi,
	/* 4DFB */ op_lea_32_pcix,
	/* 4DFC */ X64(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal,
	/* 4E40 */ X8(op_trap), X8(op_trap),
	/* 4E50 */ X7(op_link_16),
	/* 4E57 */ op_link_16_a7,
	/* 4E58 */ X7(op_unlk_32),
	/* 4E5F */ op_unlk_32_a7,
	/* 4E60 */ X8(op_move_32_tou),
	/* 4E68 */ X8(op_move_32_fru),
	/* 4E70 */ op_reset,
	/* 4E71 */ op_nop,
	/* 4E72 */ op_stop,
	/* 4E73 */ op_rte_32,
	/* 4E74 */ op_illegal,
	/* 4E75 */ op_rts_32,
	/* 4E76 */ op_trapv,
	/* 4E77 */ op_rtr_32,
	/* 4E78 */ X8(op_illegal), X8(op_illegal), X8(op_illegal),
	/* 4E90 */ X8(op_jsr_32_ai),
	/* 4E98 */ X8(op_illegal), X8(op_illegal),
	/* 4EA8 */ X8(op_jsr_32_di),
	/* 4EB0 */ X8(op_jsr_32_ix),
	/* 4EB8 */ op_jsr_32_aw,
	/* 4EB9 */ op_jsr_32_al,
	/* 4EBA */ op_jsr_32_pcdi,
	/* 4EBB */ op_jsr_32_pcix,
	/* 4EBC */ X8(op_illegal), X8(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal,
	/* 4ED0 */ X8(op_jmp_32_ai),
	/* 4ED8 */ X8(op_illegal), X8(op_illegal),
	/* 4EE8 */ X8(op_jmp_32_di),
	/* 4EF0 */ X8(op_jmp_32_ix),
	/* 4EF8 */ op_jmp_32_aw,
	/* 4EF9 */ op_jmp_32_al,
	/* 4EFA */ op_jmp_32_pcdi,
	/* 4EFB */ op_jmp_32_pcix,
	/* 4EFC */ X64(op_illegal), X64(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal,
	/* 4F80 */ X8(op_chk_16_d),
	/* 4F88 */ X8(op_illegal),
	/* 4F90 */ X8(op_chk_16_ai),
	/* 4F98 */ X8(op_chk_16_pi),
	/* 4FA0 */ X8(op_chk_16_pd),
	/* 4FA8 */ X8(op_chk_16_di),
	/* 4FB0 */ X8(op_chk_16_ix),
	/* 4FB8 */ op_chk_16_aw,
	/* 4FB9 */ op_chk_16_al,
	/* 4FBA */ op_chk_16_pcdi,
	/* 4FBB */ op_chk_16_pcix,
	/* 4FBC */ op_chk_16_i,
	/* 4FBD */ X8(op_illegal), X8(op_illegal), op_illegal, op_illegal, op_illegal,
	/* 4FD0 */ X8(op_lea_32_ai),
	/* 4FD8 */ X8(op_illegal), X8(op_illegal),
	/* 4FE8 */ X8(op_lea_32_di),
	/* 4FF0 */ X8(op_lea_32_ix),
	/* 4FF8 */ op_lea_32_aw,
	/* 4FF9 */ op_lea_32_al,
	/* 4FFA */ op_lea_32_pcdi,
	/* 4FFB */ op_lea_32_pcix,
	/* 4FFC */ op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5000 */ X8(op_addq_8_d),
	/* 5008 */ X8(op_illegal),
	/* 5010 */ X8(op_addq_8_ai),
	/* 5018 */ X7(op_addq_8_pi),
	/* 501F */ op_addq_8_pi7,
	/* 5020 */ X7(op_addq_8_pd),
	/* 5027 */ op_addq_8_pd7,
	/* 5028 */ X8(op_addq_8_di),
	/* 5030 */ X8(op_addq_8_ix),
	/* 5038 */ op_addq_8_aw,
	/* 5039 */ op_addq_8_al,
	/* 503A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5040 */ X8(op_addq_16_d),
	/* 5048 */ X8(op_addq_16_a),
	/* 5050 */ X8(op_addq_16_ai),
	/* 5058 */ X8(op_addq_16_pi),
	/* 5060 */ X8(op_addq_16_pd),
	/* 5068 */ X8(op_addq_16_di),
	/* 5070 */ X8(op_addq_16_ix),
	/* 5078 */ op_addq_16_aw,
	/* 5079 */ op_addq_16_al,
	/* 507A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5080 */ X8(op_addq_32_d),
	/* 5088 */ X8(op_addq_32_a),
	/* 5090 */ X8(op_addq_32_ai),
	/* 5098 */ X8(op_addq_32_pi),
	/* 50A0 */ X8(op_addq_32_pd),
	/* 50A8 */ X8(op_addq_32_di),
	/* 50B0 */ X8(op_addq_32_ix),
	/* 50B8 */ op_addq_32_aw,
	/* 50B9 */ op_addq_32_al,
	/* 50BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 50C0 */ X8(op_st_8_d),
	/* 50C8 */ X8(op_dbt_16),
	/* 50D0 */ X8(op_st_8_ai),
	/* 50D8 */ X7(op_st_8_pi),
	/* 50DF */ op_st_8_pi7,
	/* 50E0 */ X7(op_st_8_pd),
	/* 50E7 */ op_st_8_pd7,
	/* 50E8 */ X8(op_st_8_di),
	/* 50F0 */ X8(op_st_8_ix),
	/* 50F8 */ op_st_8_aw,
	/* 50F9 */ op_st_8_al,
	/* 50FA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5100 */ X8(op_subq_8_d),
	/* 5108 */ X8(op_illegal),
	/* 5110 */ X8(op_subq_8_ai),
	/* 5118 */ X7(op_subq_8_pi),
	/* 511F */ op_subq_8_pi7,
	/* 5120 */ X7(op_subq_8_pd),
	/* 5127 */ op_subq_8_pd7,
	/* 5128 */ X8(op_subq_8_di),
	/* 5130 */ X8(op_subq_8_ix),
	/* 5138 */ op_subq_8_aw,
	/* 5139 */ op_subq_8_al,
	/* 513A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5140 */ X8(op_subq_16_d),
	/* 5148 */ X8(op_subq_16_a),
	/* 5150 */ X8(op_subq_16_ai),
	/* 5158 */ X8(op_subq_16_pi),
	/* 5160 */ X8(op_subq_16_pd),
	/* 5168 */ X8(op_subq_16_di),
	/* 5170 */ X8(op_subq_16_ix),
	/* 5178 */ op_subq_16_aw,
	/* 5179 */ op_subq_16_al,
	/* 517A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5180 */ X8(op_subq_32_d),
	/* 5188 */ X8(op_subq_32_a),
	/* 5190 */ X8(op_subq_32_ai),
	/* 5198 */ X8(op_subq_32_pi),
	/* 51A0 */ X8(op_subq_32_pd),
	/* 51A8 */ X8(op_subq_32_di),
	/* 51B0 */ X8(op_subq_32_ix),
	/* 51B8 */ op_subq_32_aw,
	/* 51B9 */ op_subq_32_al,
	/* 51BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 51C0 */ X8(op_sf_8_d),
	/* 51C8 */ X8(op_dbf_16),
	/* 51D0 */ X8(op_sf_8_ai),
	/* 51D8 */ X7(op_sf_8_pi),
	/* 51DF */ op_sf_8_pi7,
	/* 51E0 */ X7(op_sf_8_pd),
	/* 51E7 */ op_sf_8_pd7,
	/* 51E8 */ X8(op_sf_8_di),
	/* 51F0 */ X8(op_sf_8_ix),
	/* 51F8 */ op_sf_8_aw,
	/* 51F9 */ op_sf_8_al,
	/* 51FA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5200 */ X8(op_addq_8_d),
	/* 5208 */ X8(op_illegal),
	/* 5210 */ X8(op_addq_8_ai),
	/* 5218 */ X7(op_addq_8_pi),
	/* 521F */ op_addq_8_pi7,
	/* 5220 */ X7(op_addq_8_pd),
	/* 5227 */ op_addq_8_pd7,
	/* 5228 */ X8(op_addq_8_di),
	/* 5230 */ X8(op_addq_8_ix),
	/* 5238 */ op_addq_8_aw,
	/* 5239 */ op_addq_8_al,
	/* 523A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5240 */ X8(op_addq_16_d),
	/* 5248 */ X8(op_addq_16_a),
	/* 5250 */ X8(op_addq_16_ai),
	/* 5258 */ X8(op_addq_16_pi),
	/* 5260 */ X8(op_addq_16_pd),
	/* 5268 */ X8(op_addq_16_di),
	/* 5270 */ X8(op_addq_16_ix),
	/* 5278 */ op_addq_16_aw,
	/* 5279 */ op_addq_16_al,
	/* 527A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5280 */ X8(op_addq_32_d),
	/* 5288 */ X8(op_addq_32_a),
	/* 5290 */ X8(op_addq_32_ai),
	/* 5298 */ X8(op_addq_32_pi),
	/* 52A0 */ X8(op_addq_32_pd),
	/* 52A8 */ X8(op_addq_32_di),
	/* 52B0 */ X8(op_addq_32_ix),
	/* 52B8 */ op_addq_32_aw,
	/* 52B9 */ op_addq_32_al,
	/* 52BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 52C0 */ X8(op_shi_8_d),
	/* 52C8 */ X8(op_dbhi_16),
	/* 52D0 */ X8(op_shi_8_ai),
	/* 52D8 */ X7(op_shi_8_pi),
	/* 52DF */ op_shi_8_pi7,
	/* 52E0 */ X7(op_shi_8_pd),
	/* 52E7 */ op_shi_8_pd7,
	/* 52E8 */ X8(op_shi_8_di),
	/* 52F0 */ X8(op_shi_8_ix),
	/* 52F8 */ op_shi_8_aw,
	/* 52F9 */ op_shi_8_al,
	/* 52FA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5300 */ X8(op_subq_8_d),
	/* 5308 */ X8(op_illegal),
	/* 5310 */ X8(op_subq_8_ai),
	/* 5318 */ X7(op_subq_8_pi),
	/* 531F */ op_subq_8_pi7,
	/* 5320 */ X7(op_subq_8_pd),
	/* 5327 */ op_subq_8_pd7,
	/* 5328 */ X8(op_subq_8_di),
	/* 5330 */ X8(op_subq_8_ix),
	/* 5338 */ op_subq_8_aw,
	/* 5339 */ op_subq_8_al,
	/* 533A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5340 */ X8(op_subq_16_d),
	/* 5348 */ X8(op_subq_16_a),
	/* 5350 */ X8(op_subq_16_ai),
	/* 5358 */ X8(op_subq_16_pi),
	/* 5360 */ X8(op_subq_16_pd),
	/* 5368 */ X8(op_subq_16_di),
	/* 5370 */ X8(op_subq_16_ix),
	/* 5378 */ op_subq_16_aw,
	/* 5379 */ op_subq_16_al,
	/* 537A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5380 */ X8(op_subq_32_d),
	/* 5388 */ X8(op_subq_32_a),
	/* 5390 */ X8(op_subq_32_ai),
	/* 5398 */ X8(op_subq_32_pi),
	/* 53A0 */ X8(op_subq_32_pd),
	/* 53A8 */ X8(op_subq_32_di),
	/* 53B0 */ X8(op_subq_32_ix),
	/* 53B8 */ op_subq_32_aw,
	/* 53B9 */ op_subq_32_al,
	/* 53BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 53C0 */ X8(op_sls_8_d),
	/* 53C8 */ X8(op_dbls_16),
	/* 53D0 */ X8(op_sls_8_ai),
	/* 53D8 */ X7(op_sls_8_pi),
	/* 53DF */ op_sls_8_pi7,
	/* 53E0 */ X7(op_sls_8_pd),
	/* 53E7 */ op_sls_8_pd7,
	/* 53E8 */ X8(op_sls_8_di),
	/* 53F0 */ X8(op_sls_8_ix),
	/* 53F8 */ op_sls_8_aw,
	/* 53F9 */ op_sls_8_al,
	/* 53FA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5400 */ X8(op_addq_8_d),
	/* 5408 */ X8(op_illegal),
	/* 5410 */ X8(op_addq_8_ai),
	/* 5418 */ X7(op_addq_8_pi),
	/* 541F */ op_addq_8_pi7,
	/* 5420 */ X7(op_addq_8_pd),
	/* 5427 */ op_addq_8_pd7,
	/* 5428 */ X8(op_addq_8_di),
	/* 5430 */ X8(op_addq_8_ix),
	/* 5438 */ op_addq_8_aw,
	/* 5439 */ op_addq_8_al,
	/* 543A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5440 */ X8(op_addq_16_d),
	/* 5448 */ X8(op_addq_16_a),
	/* 5450 */ X8(op_addq_16_ai),
	/* 5458 */ X8(op_addq_16_pi),
	/* 5460 */ X8(op_addq_16_pd),
	/* 5468 */ X8(op_addq_16_di),
	/* 5470 */ X8(op_addq_16_ix),
	/* 5478 */ op_addq_16_aw,
	/* 5479 */ op_addq_16_al,
	/* 547A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5480 */ X8(op_addq_32_d),
	/* 5488 */ X8(op_addq_32_a),
	/* 5490 */ X8(op_addq_32_ai),
	/* 5498 */ X8(op_addq_32_pi),
	/* 54A0 */ X8(op_addq_32_pd),
	/* 54A8 */ X8(op_addq_32_di),
	/* 54B0 */ X8(op_addq_32_ix),
	/* 54B8 */ op_addq_32_aw,
	/* 54B9 */ op_addq_32_al,
	/* 54BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 54C0 */ X8(op_scc_8_d),
	/* 54C8 */ X8(op_dbcc_16),
	/* 54D0 */ X8(op_scc_8_ai),
	/* 54D8 */ X7(op_scc_8_pi),
	/* 54DF */ op_scc_8_pi7,
	/* 54E0 */ X7(op_scc_8_pd),
	/* 54E7 */ op_scc_8_pd7,
	/* 54E8 */ X8(op_scc_8_di),
	/* 54F0 */ X8(op_scc_8_ix),
	/* 54F8 */ op_scc_8_aw,
	/* 54F9 */ op_scc_8_al,
	/* 54FA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5500 */ X8(op_subq_8_d),
	/* 5508 */ X8(op_illegal),
	/* 5510 */ X8(op_subq_8_ai),
	/* 5518 */ X7(op_subq_8_pi),
	/* 551F */ op_subq_8_pi7,
	/* 5520 */ X7(op_subq_8_pd),
	/* 5527 */ op_subq_8_pd7,
	/* 5528 */ X8(op_subq_8_di),
	/* 5530 */ X8(op_subq_8_ix),
	/* 5538 */ op_subq_8_aw,
	/* 5539 */ op_subq_8_al,
	/* 553A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5540 */ X8(op_subq_16_d),
	/* 5548 */ X8(op_subq_16_a),
	/* 5550 */ X8(op_subq_16_ai),
	/* 5558 */ X8(op_subq_16_pi),
	/* 5560 */ X8(op_subq_16_pd),
	/* 5568 */ X8(op_subq_16_di),
	/* 5570 */ X8(op_subq_16_ix),
	/* 5578 */ op_subq_16_aw,
	/* 5579 */ op_subq_16_al,
	/* 557A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5580 */ X8(op_subq_32_d),
	/* 5588 */ X8(op_subq_32_a),
	/* 5590 */ X8(op_subq_32_ai),
	/* 5598 */ X8(op_subq_32_pi),
	/* 55A0 */ X8(op_subq_32_pd),
	/* 55A8 */ X8(op_subq_32_di),
	/* 55B0 */ X8(op_subq_32_ix),
	/* 55B8 */ op_subq_32_aw,
	/* 55B9 */ op_subq_32_al,
	/* 55BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 55C0 */ X8(op_scs_8_d),
	/* 55C8 */ X8(op_dbcs_16),
	/* 55D0 */ X8(op_scs_8_ai),
	/* 55D8 */ X7(op_scs_8_pi),
	/* 55DF */ op_scs_8_pi7,
	/* 55E0 */ X7(op_scs_8_pd),
	/* 55E7 */ op_scs_8_pd7,
	/* 55E8 */ X8(op_scs_8_di),
	/* 55F0 */ X8(op_scs_8_ix),
	/* 55F8 */ op_scs_8_aw,
	/* 55F9 */ op_scs_8_al,
	/* 55FA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5600 */ X8(op_addq_8_d),
	/* 5608 */ X8(op_illegal),
	/* 5610 */ X8(op_addq_8_ai),
	/* 5618 */ X7(op_addq_8_pi),
	/* 561F */ op_addq_8_pi7,
	/* 5620 */ X7(op_addq_8_pd),
	/* 5627 */ op_addq_8_pd7,
	/* 5628 */ X8(op_addq_8_di),
	/* 5630 */ X8(op_addq_8_ix),
	/* 5638 */ op_addq_8_aw,
	/* 5639 */ op_addq_8_al,
	/* 563A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5640 */ X8(op_addq_16_d),
	/* 5648 */ X8(op_addq_16_a),
	/* 5650 */ X8(op_addq_16_ai),
	/* 5658 */ X8(op_addq_16_pi),
	/* 5660 */ X8(op_addq_16_pd),
	/* 5668 */ X8(op_addq_16_di),
	/* 5670 */ X8(op_addq_16_ix),
	/* 5678 */ op_addq_16_aw,
	/* 5679 */ op_addq_16_al,
	/* 567A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5680 */ X8(op_addq_32_d),
	/* 5688 */ X8(op_addq_32_a),
	/* 5690 */ X8(op_addq_32_ai),
	/* 5698 */ X8(op_addq_32_pi),
	/* 56A0 */ X8(op_addq_32_pd),
	/* 56A8 */ X8(op_addq_32_di),
	/* 56B0 */ X8(op_addq_32_ix),
	/* 56B8 */ op_addq_32_aw,
	/* 56B9 */ op_addq_32_al,
	/* 56BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 56C0 */ X8(op_sne_8_d),
	/* 56C8 */ X8(op_dbne_16),
	/* 56D0 */ X8(op_sne_8_ai),
	/* 56D8 */ X7(op_sne_8_pi),
	/* 56DF */ op_sne_8_pi7,
	/* 56E0 */ X7(op_sne_8_pd),
	/* 56E7 */ op_sne_8_pd7,
	/* 56E8 */ X8(op_sne_8_di),
	/* 56F0 */ X8(op_sne_8_ix),
	/* 56F8 */ op_sne_8_aw,
	/* 56F9 */ op_sne_8_al,
	/* 56FA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5700 */ X8(op_subq_8_d),
	/* 5708 */ X8(op_illegal),
	/* 5710 */ X8(op_subq_8_ai),
	/* 5718 */ X7(op_subq_8_pi),
	/* 571F */ op_subq_8_pi7,
	/* 5720 */ X7(op_subq_8_pd),
	/* 5727 */ op_subq_8_pd7,
	/* 5728 */ X8(op_subq_8_di),
	/* 5730 */ X8(op_subq_8_ix),
	/* 5738 */ op_subq_8_aw,
	/* 5739 */ op_subq_8_al,
	/* 573A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5740 */ X8(op_subq_16_d),
	/* 5748 */ X8(op_subq_16_a),
	/* 5750 */ X8(op_subq_16_ai),
	/* 5758 */ X8(op_subq_16_pi),
	/* 5760 */ X8(op_subq_16_pd),
	/* 5768 */ X8(op_subq_16_di),
	/* 5770 */ X8(op_subq_16_ix),
	/* 5778 */ op_subq_16_aw,
	/* 5779 */ op_subq_16_al,
	/* 577A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5780 */ X8(op_subq_32_d),
	/* 5788 */ X8(op_subq_32_a),
	/* 5790 */ X8(op_subq_32_ai),
	/* 5798 */ X8(op_subq_32_pi),
	/* 57A0 */ X8(op_subq_32_pd),
	/* 57A8 */ X8(op_subq_32_di),
	/* 57B0 */ X8(op_subq_32_ix),
	/* 57B8 */ op_subq_32_aw,
	/* 57B9 */ op_subq_32_al,
	/* 57BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 57C0 */ X8(op_seq_8_d),
	/* 57C8 */ X8(op_dbeq_16),
	/* 57D0 */ X8(op_seq_8_ai),
	/* 57D8 */ X7(op_seq_8_pi),
	/* 57DF */ op_seq_8_pi7,
	/* 57E0 */ X7(op_seq_8_pd),
	/* 57E7 */ op_seq_8_pd7,
	/* 57E8 */ X8(op_seq_8_di),
	/* 57F0 */ X8(op_seq_8_ix),
	/* 57F8 */ op_seq_8_aw,
	/* 57F9 */ op_seq_8_al,
	/* 57FA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5800 */ X8(op_addq_8_d),
	/* 5808 */ X8(op_illegal),
	/* 5810 */ X8(op_addq_8_ai),
	/* 5818 */ X7(op_addq_8_pi),
	/* 581F */ op_addq_8_pi7,
	/* 5820 */ X7(op_addq_8_pd),
	/* 5827 */ op_addq_8_pd7,
	/* 5828 */ X8(op_addq_8_di),
	/* 5830 */ X8(op_addq_8_ix),
	/* 5838 */ op_addq_8_aw,
	/* 5839 */ op_addq_8_al,
	/* 583A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5840 */ X8(op_addq_16_d),
	/* 5848 */ X8(op_addq_16_a),
	/* 5850 */ X8(op_addq_16_ai),
	/* 5858 */ X8(op_addq_16_pi),
	/* 5860 */ X8(op_addq_16_pd),
	/* 5868 */ X8(op_addq_16_di),
	/* 5870 */ X8(op_addq_16_ix),
	/* 5878 */ op_addq_16_aw,
	/* 5879 */ op_addq_16_al,
	/* 587A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5880 */ X8(op_addq_32_d),
	/* 5888 */ X8(op_addq_32_a),
	/* 5890 */ X8(op_addq_32_ai),
	/* 5898 */ X8(op_addq_32_pi),
	/* 58A0 */ X8(op_addq_32_pd),
	/* 58A8 */ X8(op_addq_32_di),
	/* 58B0 */ X8(op_addq_32_ix),
	/* 58B8 */ op_addq_32_aw,
	/* 58B9 */ op_addq_32_al,
	/* 58BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 58C0 */ X8(op_svc_8_d),
	/* 58C8 */ X8(op_dbvc_16),
	/* 58D0 */ X8(op_svc_8_ai),
	/* 58D8 */ X7(op_svc_8_pi),
	/* 58DF */ op_svc_8_pi7,
	/* 58E0 */ X7(op_svc_8_pd),
	/* 58E7 */ op_svc_8_pd7,
	/* 58E8 */ X8(op_svc_8_di),
	/* 58F0 */ X8(op_svc_8_ix),
	/* 58F8 */ op_svc_8_aw,
	/* 58F9 */ op_svc_8_al,
	/* 58FA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5900 */ X8(op_subq_8_d),
	/* 5908 */ X8(op_illegal),
	/* 5910 */ X8(op_subq_8_ai),
	/* 5918 */ X7(op_subq_8_pi),
	/* 591F */ op_subq_8_pi7,
	/* 5920 */ X7(op_subq_8_pd),
	/* 5927 */ op_subq_8_pd7,
	/* 5928 */ X8(op_subq_8_di),
	/* 5930 */ X8(op_subq_8_ix),
	/* 5938 */ op_subq_8_aw,
	/* 5939 */ op_subq_8_al,
	/* 593A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5940 */ X8(op_subq_16_d),
	/* 5948 */ X8(op_subq_16_a),
	/* 5950 */ X8(op_subq_16_ai),
	/* 5958 */ X8(op_subq_16_pi),
	/* 5960 */ X8(op_subq_16_pd),
	/* 5968 */ X8(op_subq_16_di),
	/* 5970 */ X8(op_subq_16_ix),
	/* 5978 */ op_subq_16_aw,
	/* 5979 */ op_subq_16_al,
	/* 597A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5980 */ X8(op_subq_32_d),
	/* 5988 */ X8(op_subq_32_a),
	/* 5990 */ X8(op_subq_32_ai),
	/* 5998 */ X8(op_subq_32_pi),
	/* 59A0 */ X8(op_subq_32_pd),
	/* 59A8 */ X8(op_subq_32_di),
	/* 59B0 */ X8(op_subq_32_ix),
	/* 59B8 */ op_subq_32_aw,
	/* 59B9 */ op_subq_32_al,
	/* 59BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 59C0 */ X8(op_svs_8_d),
	/* 59C8 */ X8(op_dbvs_16),
	/* 59D0 */ X8(op_svs_8_ai),
	/* 59D8 */ X7(op_svs_8_pi),
	/* 59DF */ op_svs_8_pi7,
	/* 59E0 */ X7(op_svs_8_pd),
	/* 59E7 */ op_svs_8_pd7,
	/* 59E8 */ X8(op_svs_8_di),
	/* 59F0 */ X8(op_svs_8_ix),
	/* 59F8 */ op_svs_8_aw,
	/* 59F9 */ op_svs_8_al,
	/* 59FA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5A00 */ X8(op_addq_8_d),
	/* 5A08 */ X8(op_illegal),
	/* 5A10 */ X8(op_addq_8_ai),
	/* 5A18 */ X7(op_addq_8_pi),
	/* 5A1F */ op_addq_8_pi7,
	/* 5A20 */ X7(op_addq_8_pd),
	/* 5A27 */ op_addq_8_pd7,
	/* 5A28 */ X8(op_addq_8_di),
	/* 5A30 */ X8(op_addq_8_ix),
	/* 5A38 */ op_addq_8_aw,
	/* 5A39 */ op_addq_8_al,
	/* 5A3A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5A40 */ X8(op_addq_16_d),
	/* 5A48 */ X8(op_addq_16_a),
	/* 5A50 */ X8(op_addq_16_ai),
	/* 5A58 */ X8(op_addq_16_pi),
	/* 5A60 */ X8(op_addq_16_pd),
	/* 5A68 */ X8(op_addq_16_di),
	/* 5A70 */ X8(op_addq_16_ix),
	/* 5A78 */ op_addq_16_aw,
	/* 5A79 */ op_addq_16_al,
	/* 5A7A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5A80 */ X8(op_addq_32_d),
	/* 5A88 */ X8(op_addq_32_a),
	/* 5A90 */ X8(op_addq_32_ai),
	/* 5A98 */ X8(op_addq_32_pi),
	/* 5AA0 */ X8(op_addq_32_pd),
	/* 5AA8 */ X8(op_addq_32_di),
	/* 5AB0 */ X8(op_addq_32_ix),
	/* 5AB8 */ op_addq_32_aw,
	/* 5AB9 */ op_addq_32_al,
	/* 5ABA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5AC0 */ X8(op_spl_8_d),
	/* 5AC8 */ X8(op_dbpl_16),
	/* 5AD0 */ X8(op_spl_8_ai),
	/* 5AD8 */ X7(op_spl_8_pi),
	/* 5ADF */ op_spl_8_pi7,
	/* 5AE0 */ X7(op_spl_8_pd),
	/* 5AE7 */ op_spl_8_pd7,
	/* 5AE8 */ X8(op_spl_8_di),
	/* 5AF0 */ X8(op_spl_8_ix),
	/* 5AF8 */ op_spl_8_aw,
	/* 5AF9 */ op_spl_8_al,
	/* 5AFA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5B00 */ X8(op_subq_8_d),
	/* 5B08 */ X8(op_illegal),
	/* 5B10 */ X8(op_subq_8_ai),
	/* 5B18 */ X7(op_subq_8_pi),
	/* 5B1F */ op_subq_8_pi7,
	/* 5B20 */ X7(op_subq_8_pd),
	/* 5B27 */ op_subq_8_pd7,
	/* 5B28 */ X8(op_subq_8_di),
	/* 5B30 */ X8(op_subq_8_ix),
	/* 5B38 */ op_subq_8_aw,
	/* 5B39 */ op_subq_8_al,
	/* 5B3A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5B40 */ X8(op_subq_16_d),
	/* 5B48 */ X8(op_subq_16_a),
	/* 5B50 */ X8(op_subq_16_ai),
	/* 5B58 */ X8(op_subq_16_pi),
	/* 5B60 */ X8(op_subq_16_pd),
	/* 5B68 */ X8(op_subq_16_di),
	/* 5B70 */ X8(op_subq_16_ix),
	/* 5B78 */ op_subq_16_aw,
	/* 5B79 */ op_subq_16_al,
	/* 5B7A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5B80 */ X8(op_subq_32_d),
	/* 5B88 */ X8(op_subq_32_a),
	/* 5B90 */ X8(op_subq_32_ai),
	/* 5B98 */ X8(op_subq_32_pi),
	/* 5BA0 */ X8(op_subq_32_pd),
	/* 5BA8 */ X8(op_subq_32_di),
	/* 5BB0 */ X8(op_subq_32_ix),
	/* 5BB8 */ op_subq_32_aw,
	/* 5BB9 */ op_subq_32_al,
	/* 5BBA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5BC0 */ X8(op_smi_8_d),
	/* 5BC8 */ X8(op_dbmi_16),
	/* 5BD0 */ X8(op_smi_8_ai),
	/* 5BD8 */ X7(op_smi_8_pi),
	/* 5BDF */ op_smi_8_pi7,
	/* 5BE0 */ X7(op_smi_8_pd),
	/* 5BE7 */ op_smi_8_pd7,
	/* 5BE8 */ X8(op_smi_8_di),
	/* 5BF0 */ X8(op_smi_8_ix),
	/* 5BF8 */ op_smi_8_aw,
	/* 5BF9 */ op_smi_8_al,
	/* 5BFA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5C00 */ X8(op_addq_8_d),
	/* 5C08 */ X8(op_illegal),
	/* 5C10 */ X8(op_addq_8_ai),
	/* 5C18 */ X7(op_addq_8_pi),
	/* 5C1F */ op_addq_8_pi7,
	/* 5C20 */ X7(op_addq_8_pd),
	/* 5C27 */ op_addq_8_pd7,
	/* 5C28 */ X8(op_addq_8_di),
	/* 5C30 */ X8(op_addq_8_ix),
	/* 5C38 */ op_addq_8_aw,
	/* 5C39 */ op_addq_8_al,
	/* 5C3A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5C40 */ X8(op_addq_16_d),
	/* 5C48 */ X8(op_addq_16_a),
	/* 5C50 */ X8(op_addq_16_ai),
	/* 5C58 */ X8(op_addq_16_pi),
	/* 5C60 */ X8(op_addq_16_pd),
	/* 5C68 */ X8(op_addq_16_di),
	/* 5C70 */ X8(op_addq_16_ix),
	/* 5C78 */ op_addq_16_aw,
	/* 5C79 */ op_addq_16_al,
	/* 5C7A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5C80 */ X8(op_addq_32_d),
	/* 5C88 */ X8(op_addq_32_a),
	/* 5C90 */ X8(op_addq_32_ai),
	/* 5C98 */ X8(op_addq_32_pi),
	/* 5CA0 */ X8(op_addq_32_pd),
	/* 5CA8 */ X8(op_addq_32_di),
	/* 5CB0 */ X8(op_addq_32_ix),
	/* 5CB8 */ op_addq_32_aw,
	/* 5CB9 */ op_addq_32_al,
	/* 5CBA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5CC0 */ X8(op_sge_8_d),
	/* 5CC8 */ X8(op_dbge_16),
	/* 5CD0 */ X8(op_sge_8_ai),
	/* 5CD8 */ X7(op_sge_8_pi),
	/* 5CDF */ op_sge_8_pi7,
	/* 5CE0 */ X7(op_sge_8_pd),
	/* 5CE7 */ op_sge_8_pd7,
	/* 5CE8 */ X8(op_sge_8_di),
	/* 5CF0 */ X8(op_sge_8_ix),
	/* 5CF8 */ op_sge_8_aw,
	/* 5CF9 */ op_sge_8_al,
	/* 5CFA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5D00 */ X8(op_subq_8_d),
	/* 5D08 */ X8(op_illegal),
	/* 5D10 */ X8(op_subq_8_ai),
	/* 5D18 */ X7(op_subq_8_pi),
	/* 5D1F */ op_subq_8_pi7,
	/* 5D20 */ X7(op_subq_8_pd),
	/* 5D27 */ op_subq_8_pd7,
	/* 5D28 */ X8(op_subq_8_di),
	/* 5D30 */ X8(op_subq_8_ix),
	/* 5D38 */ op_subq_8_aw,
	/* 5D39 */ op_subq_8_al,
	/* 5D3A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5D40 */ X8(op_subq_16_d),
	/* 5D48 */ X8(op_subq_16_a),
	/* 5D50 */ X8(op_subq_16_ai),
	/* 5D58 */ X8(op_subq_16_pi),
	/* 5D60 */ X8(op_subq_16_pd),
	/* 5D68 */ X8(op_subq_16_di),
	/* 5D70 */ X8(op_subq_16_ix),
	/* 5D78 */ op_subq_16_aw,
	/* 5D79 */ op_subq_16_al,
	/* 5D7A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5D80 */ X8(op_subq_32_d),
	/* 5D88 */ X8(op_subq_32_a),
	/* 5D90 */ X8(op_subq_32_ai),
	/* 5D98 */ X8(op_subq_32_pi),
	/* 5DA0 */ X8(op_subq_32_pd),
	/* 5DA8 */ X8(op_subq_32_di),
	/* 5DB0 */ X8(op_subq_32_ix),
	/* 5DB8 */ op_subq_32_aw,
	/* 5DB9 */ op_subq_32_al,
	/* 5DBA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5DC0 */ X8(op_slt_8_d),
	/* 5DC8 */ X8(op_dblt_16),
	/* 5DD0 */ X8(op_slt_8_ai),
	/* 5DD8 */ X7(op_slt_8_pi),
	/* 5DDF */ op_slt_8_pi7,
	/* 5DE0 */ X7(op_slt_8_pd),
	/* 5DE7 */ op_slt_8_pd7,
	/* 5DE8 */ X8(op_slt_8_di),
	/* 5DF0 */ X8(op_slt_8_ix),
	/* 5DF8 */ op_slt_8_aw,
	/* 5DF9 */ op_slt_8_al,
	/* 5DFA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5E00 */ X8(op_addq_8_d),
	/* 5E08 */ X8(op_illegal),
	/* 5E10 */ X8(op_addq_8_ai),
	/* 5E18 */ X7(op_addq_8_pi),
	/* 5E1F */ op_addq_8_pi7,
	/* 5E20 */ X7(op_addq_8_pd),
	/* 5E27 */ op_addq_8_pd7,
	/* 5E28 */ X8(op_addq_8_di),
	/* 5E30 */ X8(op_addq_8_ix),
	/* 5E38 */ op_addq_8_aw,
	/* 5E39 */ op_addq_8_al,
	/* 5E3A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5E40 */ X8(op_addq_16_d),
	/* 5E48 */ X8(op_addq_16_a),
	/* 5E50 */ X8(op_addq_16_ai),
	/* 5E58 */ X8(op_addq_16_pi),
	/* 5E60 */ X8(op_addq_16_pd),
	/* 5E68 */ X8(op_addq_16_di),
	/* 5E70 */ X8(op_addq_16_ix),
	/* 5E78 */ op_addq_16_aw,
	/* 5E79 */ op_addq_16_al,
	/* 5E7A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5E80 */ X8(op_addq_32_d),
	/* 5E88 */ X8(op_addq_32_a),
	/* 5E90 */ X8(op_addq_32_ai),
	/* 5E98 */ X8(op_addq_32_pi),
	/* 5EA0 */ X8(op_addq_32_pd),
	/* 5EA8 */ X8(op_addq_32_di),
	/* 5EB0 */ X8(op_addq_32_ix),
	/* 5EB8 */ op_addq_32_aw,
	/* 5EB9 */ op_addq_32_al,
	/* 5EBA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5EC0 */ X8(op_sgt_8_d),
	/* 5EC8 */ X8(op_dbgt_16),
	/* 5ED0 */ X8(op_sgt_8_ai),
	/* 5ED8 */ X7(op_sgt_8_pi),
	/* 5EDF */ op_sgt_8_pi7,
	/* 5EE0 */ X7(op_sgt_8_pd),
	/* 5EE7 */ op_sgt_8_pd7,
	/* 5EE8 */ X8(op_sgt_8_di),
	/* 5EF0 */ X8(op_sgt_8_ix),
	/* 5EF8 */ op_sgt_8_aw,
	/* 5EF9 */ op_sgt_8_al,
	/* 5EFA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5F00 */ X8(op_subq_8_d),
	/* 5F08 */ X8(op_illegal),
	/* 5F10 */ X8(op_subq_8_ai),
	/* 5F18 */ X7(op_subq_8_pi),
	/* 5F1F */ op_subq_8_pi7,
	/* 5F20 */ X7(op_subq_8_pd),
	/* 5F27 */ op_subq_8_pd7,
	/* 5F28 */ X8(op_subq_8_di),
	/* 5F30 */ X8(op_subq_8_ix),
	/* 5F38 */ op_subq_8_aw,
	/* 5F39 */ op_subq_8_al,
	/* 5F3A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5F40 */ X8(op_subq_16_d),
	/* 5F48 */ X8(op_subq_16_a),
	/* 5F50 */ X8(op_subq_16_ai),
	/* 5F58 */ X8(op_subq_16_pi),
	/* 5F60 */ X8(op_subq_16_pd),
	/* 5F68 */ X8(op_subq_16_di),
	/* 5F70 */ X8(op_subq_16_ix),
	/* 5F78 */ op_subq_16_aw,
	/* 5F79 */ op_subq_16_al,
	/* 5F7A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5F80 */ X8(op_subq_32_d),
	/* 5F88 */ X8(op_subq_32_a),
	/* 5F90 */ X8(op_subq_32_ai),
	/* 5F98 */ X8(op_subq_32_pi),
	/* 5FA0 */ X8(op_subq_32_pd),
	/* 5FA8 */ X8(op_subq_32_di),
	/* 5FB0 */ X8(op_subq_32_ix),
	/* 5FB8 */ op_subq_32_aw,
	/* 5FB9 */ op_subq_32_al,
	/* 5FBA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 5FC0 */ X8(op_sle_8_d),
	/* 5FC8 */ X8(op_dble_16),
	/* 5FD0 */ X8(op_sle_8_ai),
	/* 5FD8 */ X7(op_sle_8_pi),
	/* 5FDF */ op_sle_8_pi7,
	/* 5FE0 */ X7(op_sle_8_pd),
	/* 5FE7 */ op_sle_8_pd7,
	/* 5FE8 */ X8(op_sle_8_di),
	/* 5FF0 */ X8(op_sle_8_ix),
	/* 5FF8 */ op_sle_8_aw,
	/* 5FF9 */ op_sle_8_al,
	/* 5FFA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 6000 */ op_bra_16,
	/* 6001 */ X64(op_bra_8), X64(op_bra_8), X64(op_bra_8), X8(op_bra_8), X8(op_bra_8), X8(op_bra_8), X8(op_bra_8), X8(op_bra_8), X8(op_bra_8), X8(op_bra_8), op_bra_8, op_bra_8, op_bra_8, op_bra_8, op_bra_8, op_bra_8,
	/* 60FF */ op_bra_32,
	/* 6100 */ op_bsr_16,
	/* 6101 */ X64(op_bsr_8), X64(op_bsr_8), X64(op_bsr_8), X8(op_bsr_8), X8(op_bsr_8), X8(op_bsr_8), X8(op_bsr_8), X8(op_bsr_8), X8(op_bsr_8), X8(op_bsr_8), op_bsr_8, op_bsr_8, op_bsr_8, op_bsr_8, op_bsr_8, op_bsr_8,
	/* 61FF */ op_bsr_32,
	/* 6200 */ op_bhi_16,
	/* 6201 */ X64(op_bhi_8), X64(op_bhi_8), X64(op_bhi_8), X8(op_bhi_8), X8(op_bhi_8), X8(op_bhi_8), X8(op_bhi_8), X8(op_bhi_8), X8(op_bhi_8), X8(op_bhi_8), op_bhi_8, op_bhi_8, op_bhi_8, op_bhi_8, op_bhi_8, op_bhi_8,
	/* 62FF */ op_bhi_32,
	/* 6300 */ op_bls_16,
	/* 6301 */ X64(op_bls_8), X64(op_bls_8), X64(op_bls_8), X8(op_bls_8), X8(op_bls_8), X8(op_bls_8), X8(op_bls_8), X8(op_bls_8), X8(op_bls_8), X8(op_bls_8), op_bls_8, op_bls_8, op_bls_8, op_bls_8, op_bls_8, op_bls_8,
	/* 63FF */ op_bls_32,
	/* 6400 */ op_bcc_16,
	/* 6401 */ X64(op_bcc_8), X64(op_bcc_8), X64(op_bcc_8), X8(op_bcc_8), X8(op_bcc_8), X8(op_bcc_8), X8(op_bcc_8), X8(op_bcc_8), X8(op_bcc_8), X8(op_bcc_8), op_bcc_8, op_bcc_8, op_bcc_8, op_bcc_8, op_bcc_8, op_bcc_8,
	/* 64FF */ op_bcc_32,
	/* 6500 */ op_bcs_16,
	/* 6501 */ X64(op_bcs_8), X64(op_bcs_8), X64(op_bcs_8), X8(op_bcs_8), X8(op_bcs_8), X8(op_bcs_8), X8(op_bcs_8), X8(op_bcs_8), X8(op_bcs_8), X8(op_bcs_8), op_bcs_8, op_bcs_8, op_bcs_8, op_bcs_8, op_bcs_8, op_bcs_8,
	/* 65FF */ op_bcs_32,
	/* 6600 */ op_bne_16,
	/* 6601 */ X64(op_bne_8), X64(op_bne_8), X64(op_bne_8), X8(op_bne_8), X8(op_bne_8), X8(op_bne_8), X8(op_bne_8), X8(op_bne_8), X8(op_bne_8), X8(op_bne_8), op_bne_8, op_bne_8, op_bne_8, op_bne_8, op_bne_8, op_bne_8,
	/* 66FF */ op_bne_32,
	/* 6700 */ op_beq_16,
	/* 6701 */ X64(op_beq_8), X64(op_beq_8), X64(op_beq_8), X8(op_beq_8), X8(op_beq_8), X8(op_beq_8), X8(op_beq_8), X8(op_beq_8), X8(op_beq_8), X8(op_beq_8), op_beq_8, op_beq_8, op_beq_8, op_beq_8, op_beq_8, op_beq_8,
	/* 67FF */ op_beq_32,
	/* 6800 */ op_bvc_16,
	/* 6801 */ X64(op_bvc_8), X64(op_bvc_8), X64(op_bvc_8), X8(op_bvc_8), X8(op_bvc_8), X8(op_bvc_8), X8(op_bvc_8), X8(op_bvc_8), X8(op_bvc_8), X8(op_bvc_8), op_bvc_8, op_bvc_8, op_bvc_8, op_bvc_8, op_bvc_8, op_bvc_8,
	/* 68FF */ op_bvc_32,
	/* 6900 */ op_bvs_16,
	/* 6901 */ X64(op_bvs_8), X64(op_bvs_8), X64(op_bvs_8), X8(op_bvs_8), X8(op_bvs_8), X8(op_bvs_8), X8(op_bvs_8), X8(op_bvs_8), X8(op_bvs_8), X8(op_bvs_8), op_bvs_8, op_bvs_8, op_bvs_8, op_bvs_8, op_bvs_8, op_bvs_8,
	/* 69FF */ op_bvs_32,
	/* 6A00 */ op_bpl_16,
	/* 6A01 */ X64(op_bpl_8), X64(op_bpl_8), X64(op_bpl_8), X8(op_bpl_8), X8(op_bpl_8), X8(op_bpl_8), X8(op_bpl_8), X8(op_bpl_8), X8(op_bpl_8), X8(op_bpl_8), op_bpl_8, op_bpl_8, op_bpl_8, op_bpl_8, op_bpl_8, op_bpl_8,
	/* 6AFF */ op_bpl_32,
	/* 6B00 */ op_bmi_16,
	/* 6B01 */ X64(op_bmi_8), X64(op_bmi_8), X64(op_bmi_8), X8(op_bmi_8), X8(op_bmi_8), X8(op_bmi_8), X8(op_bmi_8), X8(op_bmi_8), X8(op_bmi_8), X8(op_bmi_8), op_bmi_8, op_bmi_8, op_bmi_8, op_bmi_8, op_bmi_8, op_bmi_8,
	/* 6BFF */ op_bmi_32,
	/* 6C00 */ op_bge_16,
	/* 6C01 */ X64(op_bge_8), X64(op_bge_8), X64(op_bge_8), X8(op_bge_8), X8(op_bge_8), X8(op_bge_8), X8(op_bge_8), X8(op_bge_8), X8(op_bge_8), X8(op_bge_8), op_bge_8, op_bge_8, op_bge_8, op_bge_8, op_bge_8, op_bge_8,
	/* 6CFF */ op_bge_32,
	/* 6D00 */ op_blt_16,
	/* 6D01 */ X64(op_blt_8), X64(op_blt_8), X64(op_blt_8), X8(op_blt_8), X8(op_blt_8), X8(op_blt_8), X8(op_blt_8), X8(op_blt_8), X8(op_blt_8), X8(op_blt_8), op_blt_8, op_blt_8, op_blt_8, op_blt_8, op_blt_8, op_blt_8,
	/* 6DFF */ op_blt_32,
	/* 6E00 */ op_bgt_16,
	/* 6E01 */ X64(op_bgt_8), X64(op_bgt_8), X64(op_bgt_8), X8(op_bgt_8), X8(op_bgt_8), X8(op_bgt_8), X8(op_bgt_8), X8(op_bgt_8), X8(op_bgt_8), X8(op_bgt_8), op_bgt_8, op_bgt_8, op_bgt_8, op_bgt_8, op_bgt_8, op_bgt_8,
	/* 6EFF */ op_bgt_32,
	/* 6F00 */ op_ble_16,
	/* 6F01 */ X64(op_ble_8), X64(op_ble_8), X64(op_ble_8), X8(op_ble_8), X8(op_ble_8), X8(op_ble_8), X8(op_ble_8), X8(op_ble_8), X8(op_ble_8), X8(op_ble_8), op_ble_8, op_ble_8, op_ble_8, op_ble_8, op_ble_8, op_ble_8,
	/* 6FFF */ op_ble_32,
	/* 7000 */ X256(op_moveq_32),
	/* 7100 */ X256(op_illegal),
	/* 7200 */ X256(op_moveq_32),
	/* 7300 */ X256(op_illegal),
	/* 7400 */ X256(op_moveq_32),
	/* 7500 */ X256(op_illegal),
	/* 7600 */ X256(op_moveq_32),
	/* 7700 */ X256(op_illegal),
	/* 7800 */ X256(op_moveq_32),
	/* 7900 */ X256(op_illegal),
	/* 7A00 */ X256(op_moveq_32),
	/* 7B00 */ X256(op_illegal),
	/* 7C00 */ X256(op_moveq_32),
	/* 7D00 */ X256(op_illegal),
	/* 7E00 */ X256(op_moveq_32),
	/* 7F00 */ X256(op_illegal),
	/* 8000 */ X8(op_or_8_er_d),
	/* 8008 */ X8(op_illegal),
	/* 8010 */ X8(op_or_8_er_ai),
	/* 8018 */ X7(op_or_8_er_pi),
	/* 801F */ op_or_8_er_pi7,
	/* 8020 */ X7(op_or_8_er_pd),
	/* 8027 */ op_or_8_er_pd7,
	/* 8028 */ X8(op_or_8_er_di),
	/* 8030 */ X8(op_or_8_er_ix),
	/* 8038 */ op_or_8_er_aw,
	/* 8039 */ op_or_8_er_al,
	/* 803A */ op_or_8_er_pcdi,
	/* 803B */ op_or_8_er_pcix,
	/* 803C */ op_or_8_er_i,
	/* 803D */ op_illegal, op_illegal, op_illegal,
	/* 8040 */ X8(op_or_16_er_d),
	/* 8048 */ X8(op_illegal),
	/* 8050 */ X8(op_or_16_er_ai),
	/* 8058 */ X8(op_or_16_er_pi),
	/* 8060 */ X8(op_or_16_er_pd),
	/* 8068 */ X8(op_or_16_er_di),
	/* 8070 */ X8(op_or_16_er_ix),
	/* 8078 */ op_or_16_er_aw,
	/* 8079 */ op_or_16_er_al,
	/* 807A */ op_or_16_er_pcdi,
	/* 807B */ op_or_16_er_pcix,
	/* 807C */ op_or_16_er_i,
	/* 807D */ op_illegal, op_illegal, op_illegal,
	/* 8080 */ X8(op_or_32_er_d),
	/* 8088 */ X8(op_illegal),
	/* 8090 */ X8(op_or_32_er_ai),
	/* 8098 */ X8(op_or_32_er_pi),
	/* 80A0 */ X8(op_or_32_er_pd),
	/* 80A8 */ X8(op_or_32_er_di),
	/* 80B0 */ X8(op_or_32_er_ix),
	/* 80B8 */ op_or_32_er_aw,
	/* 80B9 */ op_or_32_er_al,
	/* 80BA */ op_or_32_er_pcdi,
	/* 80BB */ op_or_32_er_pcix,
	/* 80BC */ op_or_32_er_i,
	/* 80BD */ op_illegal, op_illegal, op_illegal,
	/* 80C0 */ X8(op_divu_16_d),
	/* 80C8 */ X8(op_illegal),
	/* 80D0 */ X8(op_divu_16_ai),
	/* 80D8 */ X8(op_divu_16_pi),
	/* 80E0 */ X8(op_divu_16_pd),
	/* 80E8 */ X8(op_divu_16_di),
	/* 80F0 */ X8(op_divu_16_ix),
	/* 80F8 */ op_divu_16_aw,
	/* 80F9 */ op_divu_16_al,
	/* 80FA */ op_divu_16_pcdi,
	/* 80FB */ op_divu_16_pcix,
	/* 80FC */ op_divu_16_i,
	/* 80FD */ op_illegal, op_illegal, op_illegal,
	/* 8100 */ X8(op_sbcd_8_rr),
	/* 8108 */ X7(op_sbcd_8_mm),
	/* 810F */ op_sbcd_8_mm_ay7,
	/* 8110 */ X8(op_or_8_re_ai),
	/* 8118 */ X7(op_or_8_re_pi),
	/* 811F */ op_or_8_re_pi7,
	/* 8120 */ X7(op_or_8_re_pd),
	/* 8127 */ op_or_8_re_pd7,
	/* 8128 */ X8(op_or_8_re_di),
	/* 8130 */ X8(op_or_8_re_ix),
	/* 8138 */ op_or_8_re_aw,
	/* 8139 */ op_or_8_re_al,
	/* 813A */ X8(op_illegal), X8(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 8150 */ X8(op_or_16_re_ai),
	/* 8158 */ X8(op_or_16_re_pi),
	/* 8160 */ X8(op_or_16_re_pd),
	/* 8168 */ X8(op_or_16_re_di),
	/* 8170 */ X8(op_or_16_re_ix),
	/* 8178 */ op_or_16_re_aw,
	/* 8179 */ op_or_16_re_al,
	/* 817A */ X8(op_illegal), X8(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 8190 */ X8(op_or_32_re_ai),
	/* 8198 */ X8(op_or_32_re_pi),
	/* 81A0 */ X8(op_or_32_re_pd),
	/* 81A8 */ X8(op_or_32_re_di),
	/* 81B0 */ X8(op_or_32_re_ix),
	/* 81B8 */ op_or_32_re_aw,
	/* 81B9 */ op_or_32_re_al,
	/* 81BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 81C0 */ X8(op_divs_16_d),
	/* 81C8 */ X8(op_illegal),
	/* 81D0 */ X8(op_divs_16_ai),
	/* 81D8 */ X8(op_divs_16_pi),
	/* 81E0 */ X8(op_divs_16_pd),
	/* 81E8 */ X8(op_divs_16_di),
	/* 81F0 */ X8(op_divs_16_ix),
	/* 81F8 */ op_divs_16_aw,
	/* 81F9 */ op_divs_16_al,
	/* 81FA */ op_divs_16_pcdi,
	/* 81FB */ op_divs_16_pcix,
	/* 81FC */ op_divs_16_i,
	/* 81FD */ op_illegal, op_illegal, op_illegal,
	/* 8200 */ X8(op_or_8_er_d),
	/* 8208 */ X8(op_illegal),
	/* 8210 */ X8(op_or_8_er_ai),
	/* 8218 */ X7(op_or_8_er_pi),
	/* 821F */ op_or_8_er_pi7,
	/* 8220 */ X7(op_or_8_er_pd),
	/* 8227 */ op_or_8_er_pd7,
	/* 8228 */ X8(op_or_8_er_di),
	/* 8230 */ X8(op_or_8_er_ix),
	/* 8238 */ op_or_8_er_aw,
	/* 8239 */ op_or_8_er_al,
	/* 823A */ op_or_8_er_pcdi,
	/* 823B */ op_or_8_er_pcix,
	/* 823C */ op_or_8_er_i,
	/* 823D */ op_illegal, op_illegal, op_illegal,
	/* 8240 */ X8(op_or_16_er_d),
	/* 8248 */ X8(op_illegal),
	/* 8250 */ X8(op_or_16_er_ai),
	/* 8258 */ X8(op_or_16_er_pi),
	/* 8260 */ X8(op_or_16_er_pd),
	/* 8268 */ X8(op_or_16_er_di),
	/* 8270 */ X8(op_or_16_er_ix),
	/* 8278 */ op_or_16_er_aw,
	/* 8279 */ op_or_16_er_al,
	/* 827A */ op_or_16_er_pcdi,
	/* 827B */ op_or_16_er_pcix,
	/* 827C */ op_or_16_er_i,
	/* 827D */ op_illegal, op_illegal, op_illegal,
	/* 8280 */ X8(op_or_32_er_d),
	/* 8288 */ X8(op_illegal),
	/* 8290 */ X8(op_or_32_er_ai),
	/* 8298 */ X8(op_or_32_er_pi),
	/* 82A0 */ X8(op_or_32_er_pd),
	/* 82A8 */ X8(op_or_32_er_di),
	/* 82B0 */ X8(op_or_32_er_ix),
	/* 82B8 */ op_or_32_er_aw,
	/* 82B9 */ op_or_32_er_al,
	/* 82BA */ op_or_32_er_pcdi,
	/* 82BB */ op_or_32_er_pcix,
	/* 82BC */ op_or_32_er_i,
	/* 82BD */ op_illegal, op_illegal, op_illegal,
	/* 82C0 */ X8(op_divu_16_d),
	/* 82C8 */ X8(op_illegal),
	/* 82D0 */ X8(op_divu_16_ai),
	/* 82D8 */ X8(op_divu_16_pi),
	/* 82E0 */ X8(op_divu_16_pd),
	/* 82E8 */ X8(op_divu_16_di),
	/* 82F0 */ X8(op_divu_16_ix),
	/* 82F8 */ op_divu_16_aw,
	/* 82F9 */ op_divu_16_al,
	/* 82FA */ op_divu_16_pcdi,
	/* 82FB */ op_divu_16_pcix,
	/* 82FC */ op_divu_16_i,
	/* 82FD */ op_illegal, op_illegal, op_illegal,
	/* 8300 */ X8(op_sbcd_8_rr),
	/* 8308 */ X7(op_sbcd_8_mm),
	/* 830F */ op_sbcd_8_mm_ay7,
	/* 8310 */ X8(op_or_8_re_ai),
	/* 8318 */ X7(op_or_8_re_pi),
	/* 831F */ op_or_8_re_pi7,
	/* 8320 */ X7(op_or_8_re_pd),
	/* 8327 */ op_or_8_re_pd7,
	/* 8328 */ X8(op_or_8_re_di),
	/* 8330 */ X8(op_or_8_re_ix),
	/* 8338 */ op_or_8_re_aw,
	/* 8339 */ op_or_8_re_al,
	/* 833A */ X8(op_illegal), X8(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 8350 */ X8(op_or_16_re_ai),
	/* 8358 */ X8(op_or_16_re_pi),
	/* 8360 */ X8(op_or_16_re_pd),
	/* 8368 */ X8(op_or_16_re_di),
	/* 8370 */ X8(op_or_16_re_ix),
	/* 8378 */ op_or_16_re_aw,
	/* 8379 */ op_or_16_re_al,
	/* 837A */ X8(op_illegal), X8(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 8390 */ X8(op_or_32_re_ai),
	/* 8398 */ X8(op_or_32_re_pi),
	/* 83A0 */ X8(op_or_32_re_pd),
	/* 83A8 */ X8(op_or_32_re_di),
	/* 83B0 */ X8(op_or_32_re_ix),
	/* 83B8 */ op_or_32_re_aw,
	/* 83B9 */ op_or_32_re_al,
	/* 83BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 83C0 */ X8(op_divs_16_d),
	/* 83C8 */ X8(op_illegal),
	/* 83D0 */ X8(op_divs_16_ai),
	/* 83D8 */ X8(op_divs_16_pi),
	/* 83E0 */ X8(op_divs_16_pd),
	/* 83E8 */ X8(op_divs_16_di),
	/* 83F0 */ X8(op_divs_16_ix),
	/* 83F8 */ op_divs_16_aw,
	/* 83F9 */ op_divs_16_al,
	/* 83FA */ op_divs_16_pcdi,
	/* 83FB */ op_divs_16_pcix,
	/* 83FC */ op_divs_16_i,
	/* 83FD */ op_illegal, op_illegal, op_illegal,
	/* 8400 */ X8(op_or_8_er_d),
	/* 8408 */ X8(op_illegal),
	/* 8410 */ X8(op_or_8_er_ai),
	/* 8418 */ X7(op_or_8_er_pi),
	/* 841F */ op_or_8_er_pi7,
	/* 8420 */ X7(op_or_8_er_pd),
	/* 8427 */ op_or_8_er_pd7,
	/* 8428 */ X8(op_or_8_er_di),
	/* 8430 */ X8(op_or_8_er_ix),
	/* 8438 */ op_or_8_er_aw,
	/* 8439 */ op_or_8_er_al,
	/* 843A */ op_or_8_er_pcdi,
	/* 843B */ op_or_8_er_pcix,
	/* 843C */ op_or_8_er_i,
	/* 843D */ op_illegal, op_illegal, op_illegal,
	/* 8440 */ X8(op_or_16_er_d),
	/* 8448 */ X8(op_illegal),
	/* 8450 */ X8(op_or_16_er_ai),
	/* 8458 */ X8(op_or_16_er_pi),
	/* 8460 */ X8(op_or_16_er_pd),
	/* 8468 */ X8(op_or_16_er_di),
	/* 8470 */ X8(op_or_16_er_ix),
	/* 8478 */ op_or_16_er_aw,
	/* 8479 */ op_or_16_er_al,
	/* 847A */ op_or_16_er_pcdi,
	/* 847B */ op_or_16_er_pcix,
	/* 847C */ op_or_16_er_i,
	/* 847D */ op_illegal, op_illegal, op_illegal,
	/* 8480 */ X8(op_or_32_er_d),
	/* 8488 */ X8(op_illegal),
	/* 8490 */ X8(op_or_32_er_ai),
	/* 8498 */ X8(op_or_32_er_pi),
	/* 84A0 */ X8(op_or_32_er_pd),
	/* 84A8 */ X8(op_or_32_er_di),
	/* 84B0 */ X8(op_or_32_er_ix),
	/* 84B8 */ op_or_32_er_aw,
	/* 84B9 */ op_or_32_er_al,
	/* 84BA */ op_or_32_er_pcdi,
	/* 84BB */ op_or_32_er_pcix,
	/* 84BC */ op_or_32_er_i,
	/* 84BD */ op_illegal, op_illegal, op_illegal,
	/* 84C0 */ X8(op_divu_16_d),
	/* 84C8 */ X8(op_illegal),
	/* 84D0 */ X8(op_divu_16_ai),
	/* 84D8 */ X8(op_divu_16_pi),
	/* 84E0 */ X8(op_divu_16_pd),
	/* 84E8 */ X8(op_divu_16_di),
	/* 84F0 */ X8(op_divu_16_ix),
	/* 84F8 */ op_divu_16_aw,
	/* 84F9 */ op_divu_16_al,
	/* 84FA */ op_divu_16_pcdi,
	/* 84FB */ op_divu_16_pcix,
	/* 84FC */ op_divu_16_i,
	/* 84FD */ op_illegal, op_illegal, op_illegal,
	/* 8500 */ X8(op_sbcd_8_rr),
	/* 8508 */ X7(op_sbcd_8_mm),
	/* 850F */ op_sbcd_8_mm_ay7,
	/* 8510 */ X8(op_or_8_re_ai),
	/* 8518 */ X7(op_or_8_re_pi),
	/* 851F */ op_or_8_re_pi7,
	/* 8520 */ X7(op_or_8_re_pd),
	/* 8527 */ op_or_8_re_pd7,
	/* 8528 */ X8(op_or_8_re_di),
	/* 8530 */ X8(op_or_8_re_ix),
	/* 8538 */ op_or_8_re_aw,
	/* 8539 */ op_or_8_re_al,
	/* 853A */ X8(op_illegal), X8(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 8550 */ X8(op_or_16_re_ai),
	/* 8558 */ X8(op_or_16_re_pi),
	/* 8560 */ X8(op_or_16_re_pd),
	/* 8568 */ X8(op_or_16_re_di),
	/* 8570 */ X8(op_or_16_re_ix),
	/* 8578 */ op_or_16_re_aw,
	/* 8579 */ op_or_16_re_al,
	/* 857A */ X8(op_illegal), X8(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 8590 */ X8(op_or_32_re_ai),
	/* 8598 */ X8(op_or_32_re_pi),
	/* 85A0 */ X8(op_or_32_re_pd),
	/* 85A8 */ X8(op_or_32_re_di),
	/* 85B0 */ X8(op_or_32_re_ix),
	/* 85B8 */ op_or_32_re_aw,
	/* 85B9 */ op_or_32_re_al,
	/* 85BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 85C0 */ X8(op_divs_16_d),
	/* 85C8 */ X8(op_illegal),
	/* 85D0 */ X8(op_divs_16_ai),
	/* 85D8 */ X8(op_divs_16_pi),
	/* 85E0 */ X8(op_divs_16_pd),
	/* 85E8 */ X8(op_divs_16_di),
	/* 85F0 */ X8(op_divs_16_ix),
	/* 85F8 */ op_divs_16_aw,
	/* 85F9 */ op_divs_16_al,
	/* 85FA */ op_divs_16_pcdi,
	/* 85FB */ op_divs_16_pcix,
	/* 85FC */ op_divs_16_i,
	/* 85FD */ op_illegal, op_illegal, op_illegal,
	/* 8600 */ X8(op_or_8_er_d),
	/* 8608 */ X8(op_illegal),
	/* 8610 */ X8(op_or_8_er_ai),
	/* 8618 */ X7(op_or_8_er_pi),
	/* 861F */ op_or_8_er_pi7,
	/* 8620 */ X7(op_or_8_er_pd),
	/* 8627 */ op_or_8_er_pd7,
	/* 8628 */ X8(op_or_8_er_di),
	/* 8630 */ X8(op_or_8_er_ix),
	/* 8638 */ op_or_8_er_aw,
	/* 8639 */ op_or_8_er_al,
	/* 863A */ op_or_8_er_pcdi,
	/* 863B */ op_or_8_er_pcix,
	/* 863C */ op_or_8_er_i,
	/* 863D */ op_illegal, op_illegal, op_illegal,
	/* 8640 */ X8(op_or_16_er_d),
	/* 8648 */ X8(op_illegal),
	/* 8650 */ X8(op_or_16_er_ai),
	/* 8658 */ X8(op_or_16_er_pi),
	/* 8660 */ X8(op_or_16_er_pd),
	/* 8668 */ X8(op_or_16_er_di),
	/* 8670 */ X8(op_or_16_er_ix),
	/* 8678 */ op_or_16_er_aw,
	/* 8679 */ op_or_16_er_al,
	/* 867A */ op_or_16_er_pcdi,
	/* 867B */ op_or_16_er_pcix,
	/* 867C */ op_or_16_er_i,
	/* 867D */ op_illegal, op_illegal, op_illegal,
	/* 8680 */ X8(op_or_32_er_d),
	/* 8688 */ X8(op_illegal),
	/* 8690 */ X8(op_or_32_er_ai),
	/* 8698 */ X8(op_or_32_er_pi),
	/* 86A0 */ X8(op_or_32_er_pd),
	/* 86A8 */ X8(op_or_32_er_di),
	/* 86B0 */ X8(op_or_32_er_ix),
	/* 86B8 */ op_or_32_er_aw,
	/* 86B9 */ op_or_32_er_al,
	/* 86BA */ op_or_32_er_pcdi,
	/* 86BB */ op_or_32_er_pcix,
	/* 86BC */ op_or_32_er_i,
	/* 86BD */ op_illegal, op_illegal, op_illegal,
	/* 86C0 */ X8(op_divu_16_d),
	/* 86C8 */ X8(op_illegal),
	/* 86D0 */ X8(op_divu_16_ai),
	/* 86D8 */ X8(op_divu_16_pi),
	/* 86E0 */ X8(op_divu_16_pd),
	/* 86E8 */ X8(op_divu_16_di),
	/* 86F0 */ X8(op_divu_16_ix),
	/* 86F8 */ op_divu_16_aw,
	/* 86F9 */ op_divu_16_al,
	/* 86FA */ op_divu_16_pcdi,
	/* 86FB */ op_divu_16_pcix,
	/* 86FC */ op_divu_16_i,
	/* 86FD */ op_illegal, op_illegal, op_illegal,
	/* 8700 */ X8(op_sbcd_8_rr),
	/* 8708 */ X7(op_sbcd_8_mm),
	/* 870F */ op_sbcd_8_mm_ay7,
	/* 8710 */ X8(op_or_8_re_ai),
	/* 8718 */ X7(op_or_8_re_pi),
	/* 871F */ op_or_8_re_pi7,
	/* 8720 */ X7(op_or_8_re_pd),
	/* 8727 */ op_or_8_re_pd7,
	/* 8728 */ X8(op_or_8_re_di),
	/* 8730 */ X8(op_or_8_re_ix),
	/* 8738 */ op_or_8_re_aw,
	/* 8739 */ op_or_8_re_al,
	/* 873A */ X8(op_illegal), X8(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 8750 */ X8(op_or_16_re_ai),
	/* 8758 */ X8(op_or_16_re_pi),
	/* 8760 */ X8(op_or_16_re_pd),
	/* 8768 */ X8(op_or_16_re_di),
	/* 8770 */ X8(op_or_16_re_ix),
	/* 8778 */ op_or_16_re_aw,
	/* 8779 */ op_or_16_re_al,
	/* 877A */ X8(op_illegal), X8(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 8790 */ X8(op_or_32_re_ai),
	/* 8798 */ X8(op_or_32_re_pi),
	/* 87A0 */ X8(op_or_32_re_pd),
	/* 87A8 */ X8(op_or_32_re_di),
	/* 87B0 */ X8(op_or_32_re_ix),
	/* 87B8 */ op_or_32_re_aw,
	/* 87B9 */ op_or_32_re_al,
	/* 87BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 87C0 */ X8(op_divs_16_d),
	/* 87C8 */ X8(op_illegal),
	/* 87D0 */ X8(op_divs_16_ai),
	/* 87D8 */ X8(op_divs_16_pi),
	/* 87E0 */ X8(op_divs_16_pd),
	/* 87E8 */ X8(op_divs_16_di),
	/* 87F0 */ X8(op_divs_16_ix),
	/* 87F8 */ op_divs_16_aw,
	/* 87F9 */ op_divs_16_al,
	/* 87FA */ op_divs_16_pcdi,
	/* 87FB */ op_divs_16_pcix,
	/* 87FC */ op_divs_16_i,
	/* 87FD */ op_illegal, op_illegal, op_illegal,
	/* 8800 */ X8(op_or_8_er_d),
	/* 8808 */ X8(op_illegal),
	/* 8810 */ X8(op_or_8_er_ai),
	/* 8818 */ X7(op_or_8_er_pi),
	/* 881F */ op_or_8_er_pi7,
	/* 8820 */ X7(op_or_8_er_pd),
	/* 8827 */ op_or_8_er_pd7,
	/* 8828 */ X8(op_or_8_er_di),
	/* 8830 */ X8(op_or_8_er_ix),
	/* 8838 */ op_or_8_er_aw,
	/* 8839 */ op_or_8_er_al,
	/* 883A */ op_or_8_er_pcdi,
	/* 883B */ op_or_8_er_pcix,
	/* 883C */ op_or_8_er_i,
	/* 883D */ op_illegal, op_illegal, op_illegal,
	/* 8840 */ X8(op_or_16_er_d),
	/* 8848 */ X8(op_illegal),
	/* 8850 */ X8(op_or_16_er_ai),
	/* 8858 */ X8(op_or_16_er_pi),
	/* 8860 */ X8(op_or_16_er_pd),
	/* 8868 */ X8(op_or_16_er_di),
	/* 8870 */ X8(op_or_16_er_ix),
	/* 8878 */ op_or_16_er_aw,
	/* 8879 */ op_or_16_er_al,
	/* 887A */ op_or_16_er_pcdi,
	/* 887B */ op_or_16_er_pcix,
	/* 887C */ op_or_16_er_i,
	/* 887D */ op_illegal, op_illegal, op_illegal,
	/* 8880 */ X8(op_or_32_er_d),
	/* 8888 */ X8(op_illegal),
	/* 8890 */ X8(op_or_32_er_ai),
	/* 8898 */ X8(op_or_32_er_pi),
	/* 88A0 */ X8(op_or_32_er_pd),
	/* 88A8 */ X8(op_or_32_er_di),
	/* 88B0 */ X8(op_or_32_er_ix),
	/* 88B8 */ op_or_32_er_aw,
	/* 88B9 */ op_or_32_er_al,
	/* 88BA */ op_or_32_er_pcdi,
	/* 88BB */ op_or_32_er_pcix,
	/* 88BC */ op_or_32_er_i,
	/* 88BD */ op_illegal, op_illegal, op_illegal,
	/* 88C0 */ X8(op_divu_16_d),
	/* 88C8 */ X8(op_illegal),
	/* 88D0 */ X8(op_divu_16_ai),
	/* 88D8 */ X8(op_divu_16_pi),
	/* 88E0 */ X8(op_divu_16_pd),
	/* 88E8 */ X8(op_divu_16_di),
	/* 88F0 */ X8(op_divu_16_ix),
	/* 88F8 */ op_divu_16_aw,
	/* 88F9 */ op_divu_16_al,
	/* 88FA */ op_divu_16_pcdi,
	/* 88FB */ op_divu_16_pcix,
	/* 88FC */ op_divu_16_i,
	/* 88FD */ op_illegal, op_illegal, op_illegal,
	/* 8900 */ X8(op_sbcd_8_rr),
	/* 8908 */ X7(op_sbcd_8_mm),
	/* 890F */ op_sbcd_8_mm_ay7,
	/* 8910 */ X8(op_or_8_re_ai),
	/* 8918 */ X7(op_or_8_re_pi),
	/* 891F */ op_or_8_re_pi7,
	/* 8920 */ X7(op_or_8_re_pd),
	/* 8927 */ op_or_8_re_pd7,
	/* 8928 */ X8(op_or_8_re_di),
	/* 8930 */ X8(op_or_8_re_ix),
	/* 8938 */ op_or_8_re_aw,
	/* 8939 */ op_or_8_re_al,
	/* 893A */ X8(op_illegal), X8(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 8950 */ X8(op_or_16_re_ai),
	/* 8958 */ X8(op_or_16_re_pi),
	/* 8960 */ X8(op_or_16_re_pd),
	/* 8968 */ X8(op_or_16_re_di),
	/* 8970 */ X8(op_or_16_re_ix),
	/* 8978 */ op_or_16_re_aw,
	/* 8979 */ op_or_16_re_al,
	/* 897A */ X8(op_illegal), X8(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 8990 */ X8(op_or_32_re_ai),
	/* 8998 */ X8(op_or_32_re_pi),
	/* 89A0 */ X8(op_or_32_re_pd),
	/* 89A8 */ X8(op_or_32_re_di),
	/* 89B0 */ X8(op_or_32_re_ix),
	/* 89B8 */ op_or_32_re_aw,
	/* 89B9 */ op_or_32_re_al,
	/* 89BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 89C0 */ X8(op_divs_16_d),
	/* 89C8 */ X8(op_illegal),
	/* 89D0 */ X8(op_divs_16_ai),
	/* 89D8 */ X8(op_divs_16_pi),
	/* 89E0 */ X8(op_divs_16_pd),
	/* 89E8 */ X8(op_divs_16_di),
	/* 89F0 */ X8(op_divs_16_ix),
	/* 89F8 */ op_divs_16_aw,
	/* 89F9 */ op_divs_16_al,
	/* 89FA */ op_divs_16_pcdi,
	/* 89FB */ op_divs_16_pcix,
	/* 89FC */ op_divs_16_i,
	/* 89FD */ op_illegal, op_illegal, op_illegal,
	/* 8A00 */ X8(op_or_8_er_d),
	/* 8A08 */ X8(op_illegal),
	/* 8A10 */ X8(op_or_8_er_ai),
	/* 8A18 */ X7(op_or_8_er_pi),
	/* 8A1F */ op_or_8_er_pi7,
	/* 8A20 */ X7(op_or_8_er_pd),
	/* 8A27 */ op_or_8_er_pd7,
	/* 8A28 */ X8(op_or_8_er_di),
	/* 8A30 */ X8(op_or_8_er_ix),
	/* 8A38 */ op_or_8_er_aw,
	/* 8A39 */ op_or_8_er_al,
	/* 8A3A */ op_or_8_er_pcdi,
	/* 8A3B */ op_or_8_er_pcix,
	/* 8A3C */ op_or_8_er_i,
	/* 8A3D */ op_illegal, op_illegal, op_illegal,
	/* 8A40 */ X8(op_or_16_er_d),
	/* 8A48 */ X8(op_illegal),
	/* 8A50 */ X8(op_or_16_er_ai),
	/* 8A58 */ X8(op_or_16_er_pi),
	/* 8A60 */ X8(op_or_16_er_pd),
	/* 8A68 */ X8(op_or_16_er_di),
	/* 8A70 */ X8(op_or_16_er_ix),
	/* 8A78 */ op_or_16_er_aw,
	/* 8A79 */ op_or_16_er_al,
	/* 8A7A */ op_or_16_er_pcdi,
	/* 8A7B */ op_or_16_er_pcix,
	/* 8A7C */ op_or_16_er_i,
	/* 8A7D */ op_illegal, op_illegal, op_illegal,
	/* 8A80 */ X8(op_or_32_er_d),
	/* 8A88 */ X8(op_illegal),
	/* 8A90 */ X8(op_or_32_er_ai),
	/* 8A98 */ X8(op_or_32_er_pi),
	/* 8AA0 */ X8(op_or_32_er_pd),
	/* 8AA8 */ X8(op_or_32_er_di),
	/* 8AB0 */ X8(op_or_32_er_ix),
	/* 8AB8 */ op_or_32_er_aw,
	/* 8AB9 */ op_or_32_er_al,
	/* 8ABA */ op_or_32_er_pcdi,
	/* 8ABB */ op_or_32_er_pcix,
	/* 8ABC */ op_or_32_er_i,
	/* 8ABD */ op_illegal, op_illegal, op_illegal,
	/* 8AC0 */ X8(op_divu_16_d),
	/* 8AC8 */ X8(op_illegal),
	/* 8AD0 */ X8(op_divu_16_ai),
	/* 8AD8 */ X8(op_divu_16_pi),
	/* 8AE0 */ X8(op_divu_16_pd),
	/* 8AE8 */ X8(op_divu_16_di),
	/* 8AF0 */ X8(op_divu_16_ix),
	/* 8AF8 */ op_divu_16_aw,
	/* 8AF9 */ op_divu_16_al,
	/* 8AFA */ op_divu_16_pcdi,
	/* 8AFB */ op_divu_16_pcix,
	/* 8AFC */ op_divu_16_i,
	/* 8AFD */ op_illegal, op_illegal, op_illegal,
	/* 8B00 */ X8(op_sbcd_8_rr),
	/* 8B08 */ X7(op_sbcd_8_mm),
	/* 8B0F */ op_sbcd_8_mm_ay7,
	/* 8B10 */ X8(op_or_8_re_ai),
	/* 8B18 */ X7(op_or_8_re_pi),
	/* 8B1F */ op_or_8_re_pi7,
	/* 8B20 */ X7(op_or_8_re_pd),
	/* 8B27 */ op_or_8_re_pd7,
	/* 8B28 */ X8(op_or_8_re_di),
	/* 8B30 */ X8(op_or_8_re_ix),
	/* 8B38 */ op_or_8_re_aw,
	/* 8B39 */ op_or_8_re_al,
	/* 8B3A */ X8(op_illegal), X8(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 8B50 */ X8(op_or_16_re_ai),
	/* 8B58 */ X8(op_or_16_re_pi),
	/* 8B60 */ X8(op_or_16_re_pd),
	/* 8B68 */ X8(op_or_16_re_di),
	/* 8B70 */ X8(op_or_16_re_ix),
	/* 8B78 */ op_or_16_re_aw,
	/* 8B79 */ op_or_16_re_al,
	/* 8B7A */ X8(op_illegal), X8(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 8B90 */ X8(op_or_32_re_ai),
	/* 8B98 */ X8(op_or_32_re_pi),
	/* 8BA0 */ X8(op_or_32_re_pd),
	/* 8BA8 */ X8(op_or_32_re_di),
	/* 8BB0 */ X8(op_or_32_re_ix),
	/* 8BB8 */ op_or_32_re_aw,
	/* 8BB9 */ op_or_32_re_al,
	/* 8BBA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 8BC0 */ X8(op_divs_16_d),
	/* 8BC8 */ X8(op_illegal),
	/* 8BD0 */ X8(op_divs_16_ai),
	/* 8BD8 */ X8(op_divs_16_pi),
	/* 8BE0 */ X8(op_divs_16_pd),
	/* 8BE8 */ X8(op_divs_16_di),
	/* 8BF0 */ X8(op_divs_16_ix),
	/* 8BF8 */ op_divs_16_aw,
	/* 8BF9 */ op_divs_16_al,
	/* 8BFA */ op_divs_16_pcdi,
	/* 8BFB */ op_divs_16_pcix,
	/* 8BFC */ op_divs_16_i,
	/* 8BFD */ op_illegal, op_illegal, op_illegal,
	/* 8C00 */ X8(op_or_8_er_d),
	/* 8C08 */ X8(op_illegal),
	/* 8C10 */ X8(op_or_8_er_ai),
	/* 8C18 */ X7(op_or_8_er_pi),
	/* 8C1F */ op_or_8_er_pi7,
	/* 8C20 */ X7(op_or_8_er_pd),
	/* 8C27 */ op_or_8_er_pd7,
	/* 8C28 */ X8(op_or_8_er_di),
	/* 8C30 */ X8(op_or_8_er_ix),
	/* 8C38 */ op_or_8_er_aw,
	/* 8C39 */ op_or_8_er_al,
	/* 8C3A */ op_or_8_er_pcdi,
	/* 8C3B */ op_or_8_er_pcix,
	/* 8C3C */ op_or_8_er_i,
	/* 8C3D */ op_illegal, op_illegal, op_illegal,
	/* 8C40 */ X8(op_or_16_er_d),
	/* 8C48 */ X8(op_illegal),
	/* 8C50 */ X8(op_or_16_er_ai),
	/* 8C58 */ X8(op_or_16_er_pi),
	/* 8C60 */ X8(op_or_16_er_pd),
	/* 8C68 */ X8(op_or_16_er_di),
	/* 8C70 */ X8(op_or_16_er_ix),
	/* 8C78 */ op_or_16_er_aw,
	/* 8C79 */ op_or_16_er_al,
	/* 8C7A */ op_or_16_er_pcdi,
	/* 8C7B */ op_or_16_er_pcix,
	/* 8C7C */ op_or_16_er_i,
	/* 8C7D */ op_illegal, op_illegal, op_illegal,
	/* 8C80 */ X8(op_or_32_er_d),
	/* 8C88 */ X8(op_illegal),
	/* 8C90 */ X8(op_or_32_er_ai),
	/* 8C98 */ X8(op_or_32_er_pi),
	/* 8CA0 */ X8(op_or_32_er_pd),
	/* 8CA8 */ X8(op_or_32_er_di),
	/* 8CB0 */ X8(op_or_32_er_ix),
	/* 8CB8 */ op_or_32_er_aw,
	/* 8CB9 */ op_or_32_er_al,
	/* 8CBA */ op_or_32_er_pcdi,
	/* 8CBB */ op_or_32_er_pcix,
	/* 8CBC */ op_or_32_er_i,
	/* 8CBD */ op_illegal, op_illegal, op_illegal,
	/* 8CC0 */ X8(op_divu_16_d),
	/* 8CC8 */ X8(op_illegal),
	/* 8CD0 */ X8(op_divu_16_ai),
	/* 8CD8 */ X8(op_divu_16_pi),
	/* 8CE0 */ X8(op_divu_16_pd),
	/* 8CE8 */ X8(op_divu_16_di),
	/* 8CF0 */ X8(op_divu_16_ix),
	/* 8CF8 */ op_divu_16_aw,
	/* 8CF9 */ op_divu_16_al,
	/* 8CFA */ op_divu_16_pcdi,
	/* 8CFB */ op_divu_16_pcix,
	/* 8CFC */ op_divu_16_i,
	/* 8CFD */ op_illegal, op_illegal, op_illegal,
	/* 8D00 */ X8(op_sbcd_8_rr),
	/* 8D08 */ X7(op_sbcd_8_mm),
	/* 8D0F */ op_sbcd_8_mm_ay7,
	/* 8D10 */ X8(op_or_8_re_ai),
	/* 8D18 */ X7(op_or_8_re_pi),
	/* 8D1F */ op_or_8_re_pi7,
	/* 8D20 */ X7(op_or_8_re_pd),
	/* 8D27 */ op_or_8_re_pd7,
	/* 8D28 */ X8(op_or_8_re_di),
	/* 8D30 */ X8(op_or_8_re_ix),
	/* 8D38 */ op_or_8_re_aw,
	/* 8D39 */ op_or_8_re_al,
	/* 8D3A */ X8(op_illegal), X8(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 8D50 */ X8(op_or_16_re_ai),
	/* 8D58 */ X8(op_or_16_re_pi),
	/* 8D60 */ X8(op_or_16_re_pd),
	/* 8D68 */ X8(op_or_16_re_di),
	/* 8D70 */ X8(op_or_16_re_ix),
	/* 8D78 */ op_or_16_re_aw,
	/* 8D79 */ op_or_16_re_al,
	/* 8D7A */ X8(op_illegal), X8(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 8D90 */ X8(op_or_32_re_ai),
	/* 8D98 */ X8(op_or_32_re_pi),
	/* 8DA0 */ X8(op_or_32_re_pd),
	/* 8DA8 */ X8(op_or_32_re_di),
	/* 8DB0 */ X8(op_or_32_re_ix),
	/* 8DB8 */ op_or_32_re_aw,
	/* 8DB9 */ op_or_32_re_al,
	/* 8DBA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 8DC0 */ X8(op_divs_16_d),
	/* 8DC8 */ X8(op_illegal),
	/* 8DD0 */ X8(op_divs_16_ai),
	/* 8DD8 */ X8(op_divs_16_pi),
	/* 8DE0 */ X8(op_divs_16_pd),
	/* 8DE8 */ X8(op_divs_16_di),
	/* 8DF0 */ X8(op_divs_16_ix),
	/* 8DF8 */ op_divs_16_aw,
	/* 8DF9 */ op_divs_16_al,
	/* 8DFA */ op_divs_16_pcdi,
	/* 8DFB */ op_divs_16_pcix,
	/* 8DFC */ op_divs_16_i,
	/* 8DFD */ op_illegal, op_illegal, op_illegal,
	/* 8E00 */ X8(op_or_8_er_d),
	/* 8E08 */ X8(op_illegal),
	/* 8E10 */ X8(op_or_8_er_ai),
	/* 8E18 */ X7(op_or_8_er_pi),
	/* 8E1F */ op_or_8_er_pi7,
	/* 8E20 */ X7(op_or_8_er_pd),
	/* 8E27 */ op_or_8_er_pd7,
	/* 8E28 */ X8(op_or_8_er_di),
	/* 8E30 */ X8(op_or_8_er_ix),
	/* 8E38 */ op_or_8_er_aw,
	/* 8E39 */ op_or_8_er_al,
	/* 8E3A */ op_or_8_er_pcdi,
	/* 8E3B */ op_or_8_er_pcix,
	/* 8E3C */ op_or_8_er_i,
	/* 8E3D */ op_illegal, op_illegal, op_illegal,
	/* 8E40 */ X8(op_or_16_er_d),
	/* 8E48 */ X8(op_illegal),
	/* 8E50 */ X8(op_or_16_er_ai),
	/* 8E58 */ X8(op_or_16_er_pi),
	/* 8E60 */ X8(op_or_16_er_pd),
	/* 8E68 */ X8(op_or_16_er_di),
	/* 8E70 */ X8(op_or_16_er_ix),
	/* 8E78 */ op_or_16_er_aw,
	/* 8E79 */ op_or_16_er_al,
	/* 8E7A */ op_or_16_er_pcdi,
	/* 8E7B */ op_or_16_er_pcix,
	/* 8E7C */ op_or_16_er_i,
	/* 8E7D */ op_illegal, op_illegal, op_illegal,
	/* 8E80 */ X8(op_or_32_er_d),
	/* 8E88 */ X8(op_illegal),
	/* 8E90 */ X8(op_or_32_er_ai),
	/* 8E98 */ X8(op_or_32_er_pi),
	/* 8EA0 */ X8(op_or_32_er_pd),
	/* 8EA8 */ X8(op_or_32_er_di),
	/* 8EB0 */ X8(op_or_32_er_ix),
	/* 8EB8 */ op_or_32_er_aw,
	/* 8EB9 */ op_or_32_er_al,
	/* 8EBA */ op_or_32_er_pcdi,
	/* 8EBB */ op_or_32_er_pcix,
	/* 8EBC */ op_or_32_er_i,
	/* 8EBD */ op_illegal, op_illegal, op_illegal,
	/* 8EC0 */ X8(op_divu_16_d),
	/* 8EC8 */ X8(op_illegal),
	/* 8ED0 */ X8(op_divu_16_ai),
	/* 8ED8 */ X8(op_divu_16_pi),
	/* 8EE0 */ X8(op_divu_16_pd),
	/* 8EE8 */ X8(op_divu_16_di),
	/* 8EF0 */ X8(op_divu_16_ix),
	/* 8EF8 */ op_divu_16_aw,
	/* 8EF9 */ op_divu_16_al,
	/* 8EFA */ op_divu_16_pcdi,
	/* 8EFB */ op_divu_16_pcix,
	/* 8EFC */ op_divu_16_i,
	/* 8EFD */ op_illegal, op_illegal, op_illegal,
	/* 8F00 */ X8(op_sbcd_8_rr),
	/* 8F08 */ X7(op_sbcd_8_mm_ax7),
	/* 8F0F */ op_sbcd_8_mm_axy7,
	/* 8F10 */ X8(op_or_8_re_ai),
	/* 8F18 */ X7(op_or_8_re_pi),
	/* 8F1F */ op_or_8_re_pi7,
	/* 8F20 */ X7(op_or_8_re_pd),
	/* 8F27 */ op_or_8_re_pd7,
	/* 8F28 */ X8(op_or_8_re_di),
	/* 8F30 */ X8(op_or_8_re_ix),
	/* 8F38 */ op_or_8_re_aw,
	/* 8F39 */ op_or_8_re_al,
	/* 8F3A */ X8(op_illegal), X8(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 8F50 */ X8(op_or_16_re_ai),
	/* 8F58 */ X8(op_or_16_re_pi),
	/* 8F60 */ X8(op_or_16_re_pd),
	/* 8F68 */ X8(op_or_16_re_di),
	/* 8F70 */ X8(op_or_16_re_ix),
	/* 8F78 */ op_or_16_re_aw,
	/* 8F79 */ op_or_16_re_al,
	/* 8F7A */ X8(op_illegal), X8(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 8F90 */ X8(op_or_32_re_ai),
	/* 8F98 */ X8(op_or_32_re_pi),
	/* 8FA0 */ X8(op_or_32_re_pd),
	/* 8FA8 */ X8(op_or_32_re_di),
	/* 8FB0 */ X8(op_or_32_re_ix),
	/* 8FB8 */ op_or_32_re_aw,
	/* 8FB9 */ op_or_32_re_al,
	/* 8FBA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 8FC0 */ X8(op_divs_16_d),
	/* 8FC8 */ X8(op_illegal),
	/* 8FD0 */ X8(op_divs_16_ai),
	/* 8FD8 */ X8(op_divs_16_pi),
	/* 8FE0 */ X8(op_divs_16_pd),
	/* 8FE8 */ X8(op_divs_16_di),
	/* 8FF0 */ X8(op_divs_16_ix),
	/* 8FF8 */ op_divs_16_aw,
	/* 8FF9 */ op_divs_16_al,
	/* 8FFA */ op_divs_16_pcdi,
	/* 8FFB */ op_divs_16_pcix,
	/* 8FFC */ op_divs_16_i,
	/* 8FFD */ op_illegal, op_illegal, op_illegal,
	/* 9000 */ X8(op_sub_8_er_d),
	/* 9008 */ X8(op_illegal),
	/* 9010 */ X8(op_sub_8_er_ai),
	/* 9018 */ X7(op_sub_8_er_pi),
	/* 901F */ op_sub_8_er_pi7,
	/* 9020 */ X7(op_sub_8_er_pd),
	/* 9027 */ op_sub_8_er_pd7,
	/* 9028 */ X8(op_sub_8_er_di),
	/* 9030 */ X8(op_sub_8_er_ix),
	/* 9038 */ op_sub_8_er_aw,
	/* 9039 */ op_sub_8_er_al,
	/* 903A */ op_sub_8_er_pcdi,
	/* 903B */ op_sub_8_er_pcix,
	/* 903C */ op_sub_8_er_i,
	/* 903D */ op_illegal, op_illegal, op_illegal,
	/* 9040 */ X8(op_sub_16_er_d),
	/* 9048 */ X8(op_sub_16_er_a),
	/* 9050 */ X8(op_sub_16_er_ai),
	/* 9058 */ X8(op_sub_16_er_pi),
	/* 9060 */ X8(op_sub_16_er_pd),
	/* 9068 */ X8(op_sub_16_er_di),
	/* 9070 */ X8(op_sub_16_er_ix),
	/* 9078 */ op_sub_16_er_aw,
	/* 9079 */ op_sub_16_er_al,
	/* 907A */ op_sub_16_er_pcdi,
	/* 907B */ op_sub_16_er_pcix,
	/* 907C */ op_sub_16_er_i,
	/* 907D */ op_illegal, op_illegal, op_illegal,
	/* 9080 */ X8(op_sub_32_er_d),
	/* 9088 */ X8(op_sub_32_er_a),
	/* 9090 */ X8(op_sub_32_er_ai),
	/* 9098 */ X8(op_sub_32_er_pi),
	/* 90A0 */ X8(op_sub_32_er_pd),
	/* 90A8 */ X8(op_sub_32_er_di),
	/* 90B0 */ X8(op_sub_32_er_ix),
	/* 90B8 */ op_sub_32_er_aw,
	/* 90B9 */ op_sub_32_er_al,
	/* 90BA */ op_sub_32_er_pcdi,
	/* 90BB */ op_sub_32_er_pcix,
	/* 90BC */ op_sub_32_er_i,
	/* 90BD */ op_illegal, op_illegal, op_illegal,
	/* 90C0 */ X8(op_suba_16_d),
	/* 90C8 */ X8(op_suba_16_a),
	/* 90D0 */ X8(op_suba_16_ai),
	/* 90D8 */ X8(op_suba_16_pi),
	/* 90E0 */ X8(op_suba_16_pd),
	/* 90E8 */ X8(op_suba_16_di),
	/* 90F0 */ X8(op_suba_16_ix),
	/* 90F8 */ op_suba_16_aw,
	/* 90F9 */ op_suba_16_al,
	/* 90FA */ op_suba_16_pcdi,
	/* 90FB */ op_suba_16_pcix,
	/* 90FC */ op_suba_16_i,
	/* 90FD */ op_illegal, op_illegal, op_illegal,
	/* 9100 */ X8(op_subx_8_rr),
	/* 9108 */ X7(op_subx_8_mm),
	/* 910F */ op_subx_8_mm_ay7,
	/* 9110 */ X8(op_sub_8_re_ai),
	/* 9118 */ X7(op_sub_8_re_pi),
	/* 911F */ op_sub_8_re_pi7,
	/* 9120 */ X7(op_sub_8_re_pd),
	/* 9127 */ op_sub_8_re_pd7,
	/* 9128 */ X8(op_sub_8_re_di),
	/* 9130 */ X8(op_sub_8_re_ix),
	/* 9138 */ op_sub_8_re_aw,
	/* 9139 */ op_sub_8_re_al,
	/* 913A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 9140 */ X8(op_subx_16_rr),
	/* 9148 */ X8(op_subx_16_mm),
	/* 9150 */ X8(op_sub_16_re_ai),
	/* 9158 */ X8(op_sub_16_re_pi),
	/* 9160 */ X8(op_sub_16_re_pd),
	/* 9168 */ X8(op_sub_16_re_di),
	/* 9170 */ X8(op_sub_16_re_ix),
	/* 9178 */ op_sub_16_re_aw,
	/* 9179 */ op_sub_16_re_al,
	/* 917A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 9180 */ X8(op_subx_32_rr),
	/* 9188 */ X8(op_subx_32_mm),
	/* 9190 */ X8(op_sub_32_re_ai),
	/* 9198 */ X8(op_sub_32_re_pi),
	/* 91A0 */ X8(op_sub_32_re_pd),
	/* 91A8 */ X8(op_sub_32_re_di),
	/* 91B0 */ X8(op_sub_32_re_ix),
	/* 91B8 */ op_sub_32_re_aw,
	/* 91B9 */ op_sub_32_re_al,
	/* 91BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 91C0 */ X8(op_suba_32_d),
	/* 91C8 */ X8(op_suba_32_a),
	/* 91D0 */ X8(op_suba_32_ai),
	/* 91D8 */ X8(op_suba_32_pi),
	/* 91E0 */ X8(op_suba_32_pd),
	/* 91E8 */ X8(op_suba_32_di),
	/* 91F0 */ X8(op_suba_32_ix),
	/* 91F8 */ op_suba_32_aw,
	/* 91F9 */ op_suba_32_al,
	/* 91FA */ op_suba_32_pcdi,
	/* 91FB */ op_suba_32_pcix,
	/* 91FC */ op_suba_32_i,
	/* 91FD */ op_illegal, op_illegal, op_illegal,
	/* 9200 */ X8(op_sub_8_er_d),
	/* 9208 */ X8(op_illegal),
	/* 9210 */ X8(op_sub_8_er_ai),
	/* 9218 */ X7(op_sub_8_er_pi),
	/* 921F */ op_sub_8_er_pi7,
	/* 9220 */ X7(op_sub_8_er_pd),
	/* 9227 */ op_sub_8_er_pd7,
	/* 9228 */ X8(op_sub_8_er_di),
	/* 9230 */ X8(op_sub_8_er_ix),
	/* 9238 */ op_sub_8_er_aw,
	/* 9239 */ op_sub_8_er_al,
	/* 923A */ op_sub_8_er_pcdi,
	/* 923B */ op_sub_8_er_pcix,
	/* 923C */ op_sub_8_er_i,
	/* 923D */ op_illegal, op_illegal, op_illegal,
	/* 9240 */ X8(op_sub_16_er_d),
	/* 9248 */ X8(op_sub_16_er_a),
	/* 9250 */ X8(op_sub_16_er_ai),
	/* 9258 */ X8(op_sub_16_er_pi),
	/* 9260 */ X8(op_sub_16_er_pd),
	/* 9268 */ X8(op_sub_16_er_di),
	/* 9270 */ X8(op_sub_16_er_ix),
	/* 9278 */ op_sub_16_er_aw,
	/* 9279 */ op_sub_16_er_al,
	/* 927A */ op_sub_16_er_pcdi,
	/* 927B */ op_sub_16_er_pcix,
	/* 927C */ op_sub_16_er_i,
	/* 927D */ op_illegal, op_illegal, op_illegal,
	/* 9280 */ X8(op_sub_32_er_d),
	/* 9288 */ X8(op_sub_32_er_a),
	/* 9290 */ X8(op_sub_32_er_ai),
	/* 9298 */ X8(op_sub_32_er_pi),
	/* 92A0 */ X8(op_sub_32_er_pd),
	/* 92A8 */ X8(op_sub_32_er_di),
	/* 92B0 */ X8(op_sub_32_er_ix),
	/* 92B8 */ op_sub_32_er_aw,
	/* 92B9 */ op_sub_32_er_al,
	/* 92BA */ op_sub_32_er_pcdi,
	/* 92BB */ op_sub_32_er_pcix,
	/* 92BC */ op_sub_32_er_i,
	/* 92BD */ op_illegal, op_illegal, op_illegal,
	/* 92C0 */ X8(op_suba_16_d),
	/* 92C8 */ X8(op_suba_16_a),
	/* 92D0 */ X8(op_suba_16_ai),
	/* 92D8 */ X8(op_suba_16_pi),
	/* 92E0 */ X8(op_suba_16_pd),
	/* 92E8 */ X8(op_suba_16_di),
	/* 92F0 */ X8(op_suba_16_ix),
	/* 92F8 */ op_suba_16_aw,
	/* 92F9 */ op_suba_16_al,
	/* 92FA */ op_suba_16_pcdi,
	/* 92FB */ op_suba_16_pcix,
	/* 92FC */ op_suba_16_i,
	/* 92FD */ op_illegal, op_illegal, op_illegal,
	/* 9300 */ X8(op_subx_8_rr),
	/* 9308 */ X7(op_subx_8_mm),
	/* 930F */ op_subx_8_mm_ay7,
	/* 9310 */ X8(op_sub_8_re_ai),
	/* 9318 */ X7(op_sub_8_re_pi),
	/* 931F */ op_sub_8_re_pi7,
	/* 9320 */ X7(op_sub_8_re_pd),
	/* 9327 */ op_sub_8_re_pd7,
	/* 9328 */ X8(op_sub_8_re_di),
	/* 9330 */ X8(op_sub_8_re_ix),
	/* 9338 */ op_sub_8_re_aw,
	/* 9339 */ op_sub_8_re_al,
	/* 933A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 9340 */ X8(op_subx_16_rr),
	/* 9348 */ X8(op_subx_16_mm),
	/* 9350 */ X8(op_sub_16_re_ai),
	/* 9358 */ X8(op_sub_16_re_pi),
	/* 9360 */ X8(op_sub_16_re_pd),
	/* 9368 */ X8(op_sub_16_re_di),
	/* 9370 */ X8(op_sub_16_re_ix),
	/* 9378 */ op_sub_16_re_aw,
	/* 9379 */ op_sub_16_re_al,
	/* 937A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 9380 */ X8(op_subx_32_rr),
	/* 9388 */ X8(op_subx_32_mm),
	/* 9390 */ X8(op_sub_32_re_ai),
	/* 9398 */ X8(op_sub_32_re_pi),
	/* 93A0 */ X8(op_sub_32_re_pd),
	/* 93A8 */ X8(op_sub_32_re_di),
	/* 93B0 */ X8(op_sub_32_re_ix),
	/* 93B8 */ op_sub_32_re_aw,
	/* 93B9 */ op_sub_32_re_al,
	/* 93BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 93C0 */ X8(op_suba_32_d),
	/* 93C8 */ X8(op_suba_32_a),
	/* 93D0 */ X8(op_suba_32_ai),
	/* 93D8 */ X8(op_suba_32_pi),
	/* 93E0 */ X8(op_suba_32_pd),
	/* 93E8 */ X8(op_suba_32_di),
	/* 93F0 */ X8(op_suba_32_ix),
	/* 93F8 */ op_suba_32_aw,
	/* 93F9 */ op_suba_32_al,
	/* 93FA */ op_suba_32_pcdi,
	/* 93FB */ op_suba_32_pcix,
	/* 93FC */ op_suba_32_i,
	/* 93FD */ op_illegal, op_illegal, op_illegal,
	/* 9400 */ X8(op_sub_8_er_d),
	/* 9408 */ X8(op_illegal),
	/* 9410 */ X8(op_sub_8_er_ai),
	/* 9418 */ X7(op_sub_8_er_pi),
	/* 941F */ op_sub_8_er_pi7,
	/* 9420 */ X7(op_sub_8_er_pd),
	/* 9427 */ op_sub_8_er_pd7,
	/* 9428 */ X8(op_sub_8_er_di),
	/* 9430 */ X8(op_sub_8_er_ix),
	/* 9438 */ op_sub_8_er_aw,
	/* 9439 */ op_sub_8_er_al,
	/* 943A */ op_sub_8_er_pcdi,
	/* 943B */ op_sub_8_er_pcix,
	/* 943C */ op_sub_8_er_i,
	/* 943D */ op_illegal, op_illegal, op_illegal,
	/* 9440 */ X8(op_sub_16_er_d),
	/* 9448 */ X8(op_sub_16_er_a),
	/* 9450 */ X8(op_sub_16_er_ai),
	/* 9458 */ X8(op_sub_16_er_pi),
	/* 9460 */ X8(op_sub_16_er_pd),
	/* 9468 */ X8(op_sub_16_er_di),
	/* 9470 */ X8(op_sub_16_er_ix),
	/* 9478 */ op_sub_16_er_aw,
	/* 9479 */ op_sub_16_er_al,
	/* 947A */ op_sub_16_er_pcdi,
	/* 947B */ op_sub_16_er_pcix,
	/* 947C */ op_sub_16_er_i,
	/* 947D */ op_illegal, op_illegal, op_illegal,
	/* 9480 */ X8(op_sub_32_er_d),
	/* 9488 */ X8(op_sub_32_er_a),
	/* 9490 */ X8(op_sub_32_er_ai),
	/* 9498 */ X8(op_sub_32_er_pi),
	/* 94A0 */ X8(op_sub_32_er_pd),
	/* 94A8 */ X8(op_sub_32_er_di),
	/* 94B0 */ X8(op_sub_32_er_ix),
	/* 94B8 */ op_sub_32_er_aw,
	/* 94B9 */ op_sub_32_er_al,
	/* 94BA */ op_sub_32_er_pcdi,
	/* 94BB */ op_sub_32_er_pcix,
	/* 94BC */ op_sub_32_er_i,
	/* 94BD */ op_illegal, op_illegal, op_illegal,
	/* 94C0 */ X8(op_suba_16_d),
	/* 94C8 */ X8(op_suba_16_a),
	/* 94D0 */ X8(op_suba_16_ai),
	/* 94D8 */ X8(op_suba_16_pi),
	/* 94E0 */ X8(op_suba_16_pd),
	/* 94E8 */ X8(op_suba_16_di),
	/* 94F0 */ X8(op_suba_16_ix),
	/* 94F8 */ op_suba_16_aw,
	/* 94F9 */ op_suba_16_al,
	/* 94FA */ op_suba_16_pcdi,
	/* 94FB */ op_suba_16_pcix,
	/* 94FC */ op_suba_16_i,
	/* 94FD */ op_illegal, op_illegal, op_illegal,
	/* 9500 */ X8(op_subx_8_rr),
	/* 9508 */ X7(op_subx_8_mm),
	/* 950F */ op_subx_8_mm_ay7,
	/* 9510 */ X8(op_sub_8_re_ai),
	/* 9518 */ X7(op_sub_8_re_pi),
	/* 951F */ op_sub_8_re_pi7,
	/* 9520 */ X7(op_sub_8_re_pd),
	/* 9527 */ op_sub_8_re_pd7,
	/* 9528 */ X8(op_sub_8_re_di),
	/* 9530 */ X8(op_sub_8_re_ix),
	/* 9538 */ op_sub_8_re_aw,
	/* 9539 */ op_sub_8_re_al,
	/* 953A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 9540 */ X8(op_subx_16_rr),
	/* 9548 */ X8(op_subx_16_mm),
	/* 9550 */ X8(op_sub_16_re_ai),
	/* 9558 */ X8(op_sub_16_re_pi),
	/* 9560 */ X8(op_sub_16_re_pd),
	/* 9568 */ X8(op_sub_16_re_di),
	/* 9570 */ X8(op_sub_16_re_ix),
	/* 9578 */ op_sub_16_re_aw,
	/* 9579 */ op_sub_16_re_al,
	/* 957A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 9580 */ X8(op_subx_32_rr),
	/* 9588 */ X8(op_subx_32_mm),
	/* 9590 */ X8(op_sub_32_re_ai),
	/* 9598 */ X8(op_sub_32_re_pi),
	/* 95A0 */ X8(op_sub_32_re_pd),
	/* 95A8 */ X8(op_sub_32_re_di),
	/* 95B0 */ X8(op_sub_32_re_ix),
	/* 95B8 */ op_sub_32_re_aw,
	/* 95B9 */ op_sub_32_re_al,
	/* 95BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 95C0 */ X8(op_suba_32_d),
	/* 95C8 */ X8(op_suba_32_a),
	/* 95D0 */ X8(op_suba_32_ai),
	/* 95D8 */ X8(op_suba_32_pi),
	/* 95E0 */ X8(op_suba_32_pd),
	/* 95E8 */ X8(op_suba_32_di),
	/* 95F0 */ X8(op_suba_32_ix),
	/* 95F8 */ op_suba_32_aw,
	/* 95F9 */ op_suba_32_al,
	/* 95FA */ op_suba_32_pcdi,
	/* 95FB */ op_suba_32_pcix,
	/* 95FC */ op_suba_32_i,
	/* 95FD */ op_illegal, op_illegal, op_illegal,
	/* 9600 */ X8(op_sub_8_er_d),
	/* 9608 */ X8(op_illegal),
	/* 9610 */ X8(op_sub_8_er_ai),
	/* 9618 */ X7(op_sub_8_er_pi),
	/* 961F */ op_sub_8_er_pi7,
	/* 9620 */ X7(op_sub_8_er_pd),
	/* 9627 */ op_sub_8_er_pd7,
	/* 9628 */ X8(op_sub_8_er_di),
	/* 9630 */ X8(op_sub_8_er_ix),
	/* 9638 */ op_sub_8_er_aw,
	/* 9639 */ op_sub_8_er_al,
	/* 963A */ op_sub_8_er_pcdi,
	/* 963B */ op_sub_8_er_pcix,
	/* 963C */ op_sub_8_er_i,
	/* 963D */ op_illegal, op_illegal, op_illegal,
	/* 9640 */ X8(op_sub_16_er_d),
	/* 9648 */ X8(op_sub_16_er_a),
	/* 9650 */ X8(op_sub_16_er_ai),
	/* 9658 */ X8(op_sub_16_er_pi),
	/* 9660 */ X8(op_sub_16_er_pd),
	/* 9668 */ X8(op_sub_16_er_di),
	/* 9670 */ X8(op_sub_16_er_ix),
	/* 9678 */ op_sub_16_er_aw,
	/* 9679 */ op_sub_16_er_al,
	/* 967A */ op_sub_16_er_pcdi,
	/* 967B */ op_sub_16_er_pcix,
	/* 967C */ op_sub_16_er_i,
	/* 967D */ op_illegal, op_illegal, op_illegal,
	/* 9680 */ X8(op_sub_32_er_d),
	/* 9688 */ X8(op_sub_32_er_a),
	/* 9690 */ X8(op_sub_32_er_ai),
	/* 9698 */ X8(op_sub_32_er_pi),
	/* 96A0 */ X8(op_sub_32_er_pd),
	/* 96A8 */ X8(op_sub_32_er_di),
	/* 96B0 */ X8(op_sub_32_er_ix),
	/* 96B8 */ op_sub_32_er_aw,
	/* 96B9 */ op_sub_32_er_al,
	/* 96BA */ op_sub_32_er_pcdi,
	/* 96BB */ op_sub_32_er_pcix,
	/* 96BC */ op_sub_32_er_i,
	/* 96BD */ op_illegal, op_illegal, op_illegal,
	/* 96C0 */ X8(op_suba_16_d),
	/* 96C8 */ X8(op_suba_16_a),
	/* 96D0 */ X8(op_suba_16_ai),
	/* 96D8 */ X8(op_suba_16_pi),
	/* 96E0 */ X8(op_suba_16_pd),
	/* 96E8 */ X8(op_suba_16_di),
	/* 96F0 */ X8(op_suba_16_ix),
	/* 96F8 */ op_suba_16_aw,
	/* 96F9 */ op_suba_16_al,
	/* 96FA */ op_suba_16_pcdi,
	/* 96FB */ op_suba_16_pcix,
	/* 96FC */ op_suba_16_i,
	/* 96FD */ op_illegal, op_illegal, op_illegal,
	/* 9700 */ X8(op_subx_8_rr),
	/* 9708 */ X7(op_subx_8_mm),
	/* 970F */ op_subx_8_mm_ay7,
	/* 9710 */ X8(op_sub_8_re_ai),
	/* 9718 */ X7(op_sub_8_re_pi),
	/* 971F */ op_sub_8_re_pi7,
	/* 9720 */ X7(op_sub_8_re_pd),
	/* 9727 */ op_sub_8_re_pd7,
	/* 9728 */ X8(op_sub_8_re_di),
	/* 9730 */ X8(op_sub_8_re_ix),
	/* 9738 */ op_sub_8_re_aw,
	/* 9739 */ op_sub_8_re_al,
	/* 973A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 9740 */ X8(op_subx_16_rr),
	/* 9748 */ X8(op_subx_16_mm),
	/* 9750 */ X8(op_sub_16_re_ai),
	/* 9758 */ X8(op_sub_16_re_pi),
	/* 9760 */ X8(op_sub_16_re_pd),
	/* 9768 */ X8(op_sub_16_re_di),
	/* 9770 */ X8(op_sub_16_re_ix),
	/* 9778 */ op_sub_16_re_aw,
	/* 9779 */ op_sub_16_re_al,
	/* 977A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 9780 */ X8(op_subx_32_rr),
	/* 9788 */ X8(op_subx_32_mm),
	/* 9790 */ X8(op_sub_32_re_ai),
	/* 9798 */ X8(op_sub_32_re_pi),
	/* 97A0 */ X8(op_sub_32_re_pd),
	/* 97A8 */ X8(op_sub_32_re_di),
	/* 97B0 */ X8(op_sub_32_re_ix),
	/* 97B8 */ op_sub_32_re_aw,
	/* 97B9 */ op_sub_32_re_al,
	/* 97BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 97C0 */ X8(op_suba_32_d),
	/* 97C8 */ X8(op_suba_32_a),
	/* 97D0 */ X8(op_suba_32_ai),
	/* 97D8 */ X8(op_suba_32_pi),
	/* 97E0 */ X8(op_suba_32_pd),
	/* 97E8 */ X8(op_suba_32_di),
	/* 97F0 */ X8(op_suba_32_ix),
	/* 97F8 */ op_suba_32_aw,
	/* 97F9 */ op_suba_32_al,
	/* 97FA */ op_suba_32_pcdi,
	/* 97FB */ op_suba_32_pcix,
	/* 97FC */ op_suba_32_i,
	/* 97FD */ op_illegal, op_illegal, op_illegal,
	/* 9800 */ X8(op_sub_8_er_d),
	/* 9808 */ X8(op_illegal),
	/* 9810 */ X8(op_sub_8_er_ai),
	/* 9818 */ X7(op_sub_8_er_pi),
	/* 981F */ op_sub_8_er_pi7,
	/* 9820 */ X7(op_sub_8_er_pd),
	/* 9827 */ op_sub_8_er_pd7,
	/* 9828 */ X8(op_sub_8_er_di),
	/* 9830 */ X8(op_sub_8_er_ix),
	/* 9838 */ op_sub_8_er_aw,
	/* 9839 */ op_sub_8_er_al,
	/* 983A */ op_sub_8_er_pcdi,
	/* 983B */ op_sub_8_er_pcix,
	/* 983C */ op_sub_8_er_i,
	/* 983D */ op_illegal, op_illegal, op_illegal,
	/* 9840 */ X8(op_sub_16_er_d),
	/* 9848 */ X8(op_sub_16_er_a),
	/* 9850 */ X8(op_sub_16_er_ai),
	/* 9858 */ X8(op_sub_16_er_pi),
	/* 9860 */ X8(op_sub_16_er_pd),
	/* 9868 */ X8(op_sub_16_er_di),
	/* 9870 */ X8(op_sub_16_er_ix),
	/* 9878 */ op_sub_16_er_aw,
	/* 9879 */ op_sub_16_er_al,
	/* 987A */ op_sub_16_er_pcdi,
	/* 987B */ op_sub_16_er_pcix,
	/* 987C */ op_sub_16_er_i,
	/* 987D */ op_illegal, op_illegal, op_illegal,
	/* 9880 */ X8(op_sub_32_er_d),
	/* 9888 */ X8(op_sub_32_er_a),
	/* 9890 */ X8(op_sub_32_er_ai),
	/* 9898 */ X8(op_sub_32_er_pi),
	/* 98A0 */ X8(op_sub_32_er_pd),
	/* 98A8 */ X8(op_sub_32_er_di),
	/* 98B0 */ X8(op_sub_32_er_ix),
	/* 98B8 */ op_sub_32_er_aw,
	/* 98B9 */ op_sub_32_er_al,
	/* 98BA */ op_sub_32_er_pcdi,
	/* 98BB */ op_sub_32_er_pcix,
	/* 98BC */ op_sub_32_er_i,
	/* 98BD */ op_illegal, op_illegal, op_illegal,
	/* 98C0 */ X8(op_suba_16_d),
	/* 98C8 */ X8(op_suba_16_a),
	/* 98D0 */ X8(op_suba_16_ai),
	/* 98D8 */ X8(op_suba_16_pi),
	/* 98E0 */ X8(op_suba_16_pd),
	/* 98E8 */ X8(op_suba_16_di),
	/* 98F0 */ X8(op_suba_16_ix),
	/* 98F8 */ op_suba_16_aw,
	/* 98F9 */ op_suba_16_al,
	/* 98FA */ op_suba_16_pcdi,
	/* 98FB */ op_suba_16_pcix,
	/* 98FC */ op_suba_16_i,
	/* 98FD */ op_illegal, op_illegal, op_illegal,
	/* 9900 */ X8(op_subx_8_rr),
	/* 9908 */ X7(op_subx_8_mm),
	/* 990F */ op_subx_8_mm_ay7,
	/* 9910 */ X8(op_sub_8_re_ai),
	/* 9918 */ X7(op_sub_8_re_pi),
	/* 991F */ op_sub_8_re_pi7,
	/* 9920 */ X7(op_sub_8_re_pd),
	/* 9927 */ op_sub_8_re_pd7,
	/* 9928 */ X8(op_sub_8_re_di),
	/* 9930 */ X8(op_sub_8_re_ix),
	/* 9938 */ op_sub_8_re_aw,
	/* 9939 */ op_sub_8_re_al,
	/* 993A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 9940 */ X8(op_subx_16_rr),
	/* 9948 */ X8(op_subx_16_mm),
	/* 9950 */ X8(op_sub_16_re_ai),
	/* 9958 */ X8(op_sub_16_re_pi),
	/* 9960 */ X8(op_sub_16_re_pd),
	/* 9968 */ X8(op_sub_16_re_di),
	/* 9970 */ X8(op_sub_16_re_ix),
	/* 9978 */ op_sub_16_re_aw,
	/* 9979 */ op_sub_16_re_al,
	/* 997A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 9980 */ X8(op_subx_32_rr),
	/* 9988 */ X8(op_subx_32_mm),
	/* 9990 */ X8(op_sub_32_re_ai),
	/* 9998 */ X8(op_sub_32_re_pi),
	/* 99A0 */ X8(op_sub_32_re_pd),
	/* 99A8 */ X8(op_sub_32_re_di),
	/* 99B0 */ X8(op_sub_32_re_ix),
	/* 99B8 */ op_sub_32_re_aw,
	/* 99B9 */ op_sub_32_re_al,
	/* 99BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 99C0 */ X8(op_suba_32_d),
	/* 99C8 */ X8(op_suba_32_a),
	/* 99D0 */ X8(op_suba_32_ai),
	/* 99D8 */ X8(op_suba_32_pi),
	/* 99E0 */ X8(op_suba_32_pd),
	/* 99E8 */ X8(op_suba_32_di),
	/* 99F0 */ X8(op_suba_32_ix),
	/* 99F8 */ op_suba_32_aw,
	/* 99F9 */ op_suba_32_al,
	/* 99FA */ op_suba_32_pcdi,
	/* 99FB */ op_suba_32_pcix,
	/* 99FC */ op_suba_32_i,
	/* 99FD */ op_illegal, op_illegal, op_illegal,
	/* 9A00 */ X8(op_sub_8_er_d),
	/* 9A08 */ X8(op_illegal),
	/* 9A10 */ X8(op_sub_8_er_ai),
	/* 9A18 */ X7(op_sub_8_er_pi),
	/* 9A1F */ op_sub_8_er_pi7,
	/* 9A20 */ X7(op_sub_8_er_pd),
	/* 9A27 */ op_sub_8_er_pd7,
	/* 9A28 */ X8(op_sub_8_er_di),
	/* 9A30 */ X8(op_sub_8_er_ix),
	/* 9A38 */ op_sub_8_er_aw,
	/* 9A39 */ op_sub_8_er_al,
	/* 9A3A */ op_sub_8_er_pcdi,
	/* 9A3B */ op_sub_8_er_pcix,
	/* 9A3C */ op_sub_8_er_i,
	/* 9A3D */ op_illegal, op_illegal, op_illegal,
	/* 9A40 */ X8(op_sub_16_er_d),
	/* 9A48 */ X8(op_sub_16_er_a),
	/* 9A50 */ X8(op_sub_16_er_ai),
	/* 9A58 */ X8(op_sub_16_er_pi),
	/* 9A60 */ X8(op_sub_16_er_pd),
	/* 9A68 */ X8(op_sub_16_er_di),
	/* 9A70 */ X8(op_sub_16_er_ix),
	/* 9A78 */ op_sub_16_er_aw,
	/* 9A79 */ op_sub_16_er_al,
	/* 9A7A */ op_sub_16_er_pcdi,
	/* 9A7B */ op_sub_16_er_pcix,
	/* 9A7C */ op_sub_16_er_i,
	/* 9A7D */ op_illegal, op_illegal, op_illegal,
	/* 9A80 */ X8(op_sub_32_er_d),
	/* 9A88 */ X8(op_sub_32_er_a),
	/* 9A90 */ X8(op_sub_32_er_ai),
	/* 9A98 */ X8(op_sub_32_er_pi),
	/* 9AA0 */ X8(op_sub_32_er_pd),
	/* 9AA8 */ X8(op_sub_32_er_di),
	/* 9AB0 */ X8(op_sub_32_er_ix),
	/* 9AB8 */ op_sub_32_er_aw,
	/* 9AB9 */ op_sub_32_er_al,
	/* 9ABA */ op_sub_32_er_pcdi,
	/* 9ABB */ op_sub_32_er_pcix,
	/* 9ABC */ op_sub_32_er_i,
	/* 9ABD */ op_illegal, op_illegal, op_illegal,
	/* 9AC0 */ X8(op_suba_16_d),
	/* 9AC8 */ X8(op_suba_16_a),
	/* 9AD0 */ X8(op_suba_16_ai),
	/* 9AD8 */ X8(op_suba_16_pi),
	/* 9AE0 */ X8(op_suba_16_pd),
	/* 9AE8 */ X8(op_suba_16_di),
	/* 9AF0 */ X8(op_suba_16_ix),
	/* 9AF8 */ op_suba_16_aw,
	/* 9AF9 */ op_suba_16_al,
	/* 9AFA */ op_suba_16_pcdi,
	/* 9AFB */ op_suba_16_pcix,
	/* 9AFC */ op_suba_16_i,
	/* 9AFD */ op_illegal, op_illegal, op_illegal,
	/* 9B00 */ X8(op_subx_8_rr),
	/* 9B08 */ X7(op_subx_8_mm),
	/* 9B0F */ op_subx_8_mm_ay7,
	/* 9B10 */ X8(op_sub_8_re_ai),
	/* 9B18 */ X7(op_sub_8_re_pi),
	/* 9B1F */ op_sub_8_re_pi7,
	/* 9B20 */ X7(op_sub_8_re_pd),
	/* 9B27 */ op_sub_8_re_pd7,
	/* 9B28 */ X8(op_sub_8_re_di),
	/* 9B30 */ X8(op_sub_8_re_ix),
	/* 9B38 */ op_sub_8_re_aw,
	/* 9B39 */ op_sub_8_re_al,
	/* 9B3A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 9B40 */ X8(op_subx_16_rr),
	/* 9B48 */ X8(op_subx_16_mm),
	/* 9B50 */ X8(op_sub_16_re_ai),
	/* 9B58 */ X8(op_sub_16_re_pi),
	/* 9B60 */ X8(op_sub_16_re_pd),
	/* 9B68 */ X8(op_sub_16_re_di),
	/* 9B70 */ X8(op_sub_16_re_ix),
	/* 9B78 */ op_sub_16_re_aw,
	/* 9B79 */ op_sub_16_re_al,
	/* 9B7A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 9B80 */ X8(op_subx_32_rr),
	/* 9B88 */ X8(op_subx_32_mm),
	/* 9B90 */ X8(op_sub_32_re_ai),
	/* 9B98 */ X8(op_sub_32_re_pi),
	/* 9BA0 */ X8(op_sub_32_re_pd),
	/* 9BA8 */ X8(op_sub_32_re_di),
	/* 9BB0 */ X8(op_sub_32_re_ix),
	/* 9BB8 */ op_sub_32_re_aw,
	/* 9BB9 */ op_sub_32_re_al,
	/* 9BBA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 9BC0 */ X8(op_suba_32_d),
	/* 9BC8 */ X8(op_suba_32_a),
	/* 9BD0 */ X8(op_suba_32_ai),
	/* 9BD8 */ X8(op_suba_32_pi),
	/* 9BE0 */ X8(op_suba_32_pd),
	/* 9BE8 */ X8(op_suba_32_di),
	/* 9BF0 */ X8(op_suba_32_ix),
	/* 9BF8 */ op_suba_32_aw,
	/* 9BF9 */ op_suba_32_al,
	/* 9BFA */ op_suba_32_pcdi,
	/* 9BFB */ op_suba_32_pcix,
	/* 9BFC */ op_suba_32_i,
	/* 9BFD */ op_illegal, op_illegal, op_illegal,
	/* 9C00 */ X8(op_sub_8_er_d),
	/* 9C08 */ X8(op_illegal),
	/* 9C10 */ X8(op_sub_8_er_ai),
	/* 9C18 */ X7(op_sub_8_er_pi),
	/* 9C1F */ op_sub_8_er_pi7,
	/* 9C20 */ X7(op_sub_8_er_pd),
	/* 9C27 */ op_sub_8_er_pd7,
	/* 9C28 */ X8(op_sub_8_er_di),
	/* 9C30 */ X8(op_sub_8_er_ix),
	/* 9C38 */ op_sub_8_er_aw,
	/* 9C39 */ op_sub_8_er_al,
	/* 9C3A */ op_sub_8_er_pcdi,
	/* 9C3B */ op_sub_8_er_pcix,
	/* 9C3C */ op_sub_8_er_i,
	/* 9C3D */ op_illegal, op_illegal, op_illegal,
	/* 9C40 */ X8(op_sub_16_er_d),
	/* 9C48 */ X8(op_sub_16_er_a),
	/* 9C50 */ X8(op_sub_16_er_ai),
	/* 9C58 */ X8(op_sub_16_er_pi),
	/* 9C60 */ X8(op_sub_16_er_pd),
	/* 9C68 */ X8(op_sub_16_er_di),
	/* 9C70 */ X8(op_sub_16_er_ix),
	/* 9C78 */ op_sub_16_er_aw,
	/* 9C79 */ op_sub_16_er_al,
	/* 9C7A */ op_sub_16_er_pcdi,
	/* 9C7B */ op_sub_16_er_pcix,
	/* 9C7C */ op_sub_16_er_i,
	/* 9C7D */ op_illegal, op_illegal, op_illegal,
	/* 9C80 */ X8(op_sub_32_er_d),
	/* 9C88 */ X8(op_sub_32_er_a),
	/* 9C90 */ X8(op_sub_32_er_ai),
	/* 9C98 */ X8(op_sub_32_er_pi),
	/* 9CA0 */ X8(op_sub_32_er_pd),
	/* 9CA8 */ X8(op_sub_32_er_di),
	/* 9CB0 */ X8(op_sub_32_er_ix),
	/* 9CB8 */ op_sub_32_er_aw,
	/* 9CB9 */ op_sub_32_er_al,
	/* 9CBA */ op_sub_32_er_pcdi,
	/* 9CBB */ op_sub_32_er_pcix,
	/* 9CBC */ op_sub_32_er_i,
	/* 9CBD */ op_illegal, op_illegal, op_illegal,
	/* 9CC0 */ X8(op_suba_16_d),
	/* 9CC8 */ X8(op_suba_16_a),
	/* 9CD0 */ X8(op_suba_16_ai),
	/* 9CD8 */ X8(op_suba_16_pi),
	/* 9CE0 */ X8(op_suba_16_pd),
	/* 9CE8 */ X8(op_suba_16_di),
	/* 9CF0 */ X8(op_suba_16_ix),
	/* 9CF8 */ op_suba_16_aw,
	/* 9CF9 */ op_suba_16_al,
	/* 9CFA */ op_suba_16_pcdi,
	/* 9CFB */ op_suba_16_pcix,
	/* 9CFC */ op_suba_16_i,
	/* 9CFD */ op_illegal, op_illegal, op_illegal,
	/* 9D00 */ X8(op_subx_8_rr),
	/* 9D08 */ X7(op_subx_8_mm),
	/* 9D0F */ op_subx_8_mm_ay7,
	/* 9D10 */ X8(op_sub_8_re_ai),
	/* 9D18 */ X7(op_sub_8_re_pi),
	/* 9D1F */ op_sub_8_re_pi7,
	/* 9D20 */ X7(op_sub_8_re_pd),
	/* 9D27 */ op_sub_8_re_pd7,
	/* 9D28 */ X8(op_sub_8_re_di),
	/* 9D30 */ X8(op_sub_8_re_ix),
	/* 9D38 */ op_sub_8_re_aw,
	/* 9D39 */ op_sub_8_re_al,
	/* 9D3A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 9D40 */ X8(op_subx_16_rr),
	/* 9D48 */ X8(op_subx_16_mm),
	/* 9D50 */ X8(op_sub_16_re_ai),
	/* 9D58 */ X8(op_sub_16_re_pi),
	/* 9D60 */ X8(op_sub_16_re_pd),
	/* 9D68 */ X8(op_sub_16_re_di),
	/* 9D70 */ X8(op_sub_16_re_ix),
	/* 9D78 */ op_sub_16_re_aw,
	/* 9D79 */ op_sub_16_re_al,
	/* 9D7A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 9D80 */ X8(op_subx_32_rr),
	/* 9D88 */ X8(op_subx_32_mm),
	/* 9D90 */ X8(op_sub_32_re_ai),
	/* 9D98 */ X8(op_sub_32_re_pi),
	/* 9DA0 */ X8(op_sub_32_re_pd),
	/* 9DA8 */ X8(op_sub_32_re_di),
	/* 9DB0 */ X8(op_sub_32_re_ix),
	/* 9DB8 */ op_sub_32_re_aw,
	/* 9DB9 */ op_sub_32_re_al,
	/* 9DBA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 9DC0 */ X8(op_suba_32_d),
	/* 9DC8 */ X8(op_suba_32_a),
	/* 9DD0 */ X8(op_suba_32_ai),
	/* 9DD8 */ X8(op_suba_32_pi),
	/* 9DE0 */ X8(op_suba_32_pd),
	/* 9DE8 */ X8(op_suba_32_di),
	/* 9DF0 */ X8(op_suba_32_ix),
	/* 9DF8 */ op_suba_32_aw,
	/* 9DF9 */ op_suba_32_al,
	/* 9DFA */ op_suba_32_pcdi,
	/* 9DFB */ op_suba_32_pcix,
	/* 9DFC */ op_suba_32_i,
	/* 9DFD */ op_illegal, op_illegal, op_illegal,
	/* 9E00 */ X8(op_sub_8_er_d),
	/* 9E08 */ X8(op_illegal),
	/* 9E10 */ X8(op_sub_8_er_ai),
	/* 9E18 */ X7(op_sub_8_er_pi),
	/* 9E1F */ op_sub_8_er_pi7,
	/* 9E20 */ X7(op_sub_8_er_pd),
	/* 9E27 */ op_sub_8_er_pd7,
	/* 9E28 */ X8(op_sub_8_er_di),
	/* 9E30 */ X8(op_sub_8_er_ix),
	/* 9E38 */ op_sub_8_er_aw,
	/* 9E39 */ op_sub_8_er_al,
	/* 9E3A */ op_sub_8_er_pcdi,
	/* 9E3B */ op_sub_8_er_pcix,
	/* 9E3C */ op_sub_8_er_i,
	/* 9E3D */ op_illegal, op_illegal, op_illegal,
	/* 9E40 */ X8(op_sub_16_er_d),
	/* 9E48 */ X8(op_sub_16_er_a),
	/* 9E50 */ X8(op_sub_16_er_ai),
	/* 9E58 */ X8(op_sub_16_er_pi),
	/* 9E60 */ X8(op_sub_16_er_pd),
	/* 9E68 */ X8(op_sub_16_er_di),
	/* 9E70 */ X8(op_sub_16_er_ix),
	/* 9E78 */ op_sub_16_er_aw,
	/* 9E79 */ op_sub_16_er_al,
	/* 9E7A */ op_sub_16_er_pcdi,
	/* 9E7B */ op_sub_16_er_pcix,
	/* 9E7C */ op_sub_16_er_i,
	/* 9E7D */ op_illegal, op_illegal, op_illegal,
	/* 9E80 */ X8(op_sub_32_er_d),
	/* 9E88 */ X8(op_sub_32_er_a),
	/* 9E90 */ X8(op_sub_32_er_ai),
	/* 9E98 */ X8(op_sub_32_er_pi),
	/* 9EA0 */ X8(op_sub_32_er_pd),
	/* 9EA8 */ X8(op_sub_32_er_di),
	/* 9EB0 */ X8(op_sub_32_er_ix),
	/* 9EB8 */ op_sub_32_er_aw,
	/* 9EB9 */ op_sub_32_er_al,
	/* 9EBA */ op_sub_32_er_pcdi,
	/* 9EBB */ op_sub_32_er_pcix,
	/* 9EBC */ op_sub_32_er_i,
	/* 9EBD */ op_illegal, op_illegal, op_illegal,
	/* 9EC0 */ X8(op_suba_16_d),
	/* 9EC8 */ X8(op_suba_16_a),
	/* 9ED0 */ X8(op_suba_16_ai),
	/* 9ED8 */ X8(op_suba_16_pi),
	/* 9EE0 */ X8(op_suba_16_pd),
	/* 9EE8 */ X8(op_suba_16_di),
	/* 9EF0 */ X8(op_suba_16_ix),
	/* 9EF8 */ op_suba_16_aw,
	/* 9EF9 */ op_suba_16_al,
	/* 9EFA */ op_suba_16_pcdi,
	/* 9EFB */ op_suba_16_pcix,
	/* 9EFC */ op_suba_16_i,
	/* 9EFD */ op_illegal, op_illegal, op_illegal,
	/* 9F00 */ X8(op_subx_8_rr),
	/* 9F08 */ X7(op_subx_8_mm_ax7),
	/* 9F0F */ op_subx_8_mm_axy7,
	/* 9F10 */ X8(op_sub_8_re_ai),
	/* 9F18 */ X7(op_sub_8_re_pi),
	/* 9F1F */ op_sub_8_re_pi7,
	/* 9F20 */ X7(op_sub_8_re_pd),
	/* 9F27 */ op_sub_8_re_pd7,
	/* 9F28 */ X8(op_sub_8_re_di),
	/* 9F30 */ X8(op_sub_8_re_ix),
	/* 9F38 */ op_sub_8_re_aw,
	/* 9F39 */ op_sub_8_re_al,
	/* 9F3A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 9F40 */ X8(op_subx_16_rr),
	/* 9F48 */ X8(op_subx_16_mm),
	/* 9F50 */ X8(op_sub_16_re_ai),
	/* 9F58 */ X8(op_sub_16_re_pi),
	/* 9F60 */ X8(op_sub_16_re_pd),
	/* 9F68 */ X8(op_sub_16_re_di),
	/* 9F70 */ X8(op_sub_16_re_ix),
	/* 9F78 */ op_sub_16_re_aw,
	/* 9F79 */ op_sub_16_re_al,
	/* 9F7A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 9F80 */ X8(op_subx_32_rr),
	/* 9F88 */ X8(op_subx_32_mm),
	/* 9F90 */ X8(op_sub_32_re_ai),
	/* 9F98 */ X8(op_sub_32_re_pi),
	/* 9FA0 */ X8(op_sub_32_re_pd),
	/* 9FA8 */ X8(op_sub_32_re_di),
	/* 9FB0 */ X8(op_sub_32_re_ix),
	/* 9FB8 */ op_sub_32_re_aw,
	/* 9FB9 */ op_sub_32_re_al,
	/* 9FBA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* 9FC0 */ X8(op_suba_32_d),
	/* 9FC8 */ X8(op_suba_32_a),
	/* 9FD0 */ X8(op_suba_32_ai),
	/* 9FD8 */ X8(op_suba_32_pi),
	/* 9FE0 */ X8(op_suba_32_pd),
	/* 9FE8 */ X8(op_suba_32_di),
	/* 9FF0 */ X8(op_suba_32_ix),
	/* 9FF8 */ op_suba_32_aw,
	/* 9FF9 */ op_suba_32_al,
	/* 9FFA */ op_suba_32_pcdi,
	/* 9FFB */ op_suba_32_pcix,
	/* 9FFC */ op_suba_32_i,
	/* 9FFD */ op_illegal, op_illegal, op_illegal,
	/* A000 */ X256(op_1010), X256(op_1010), X256(op_1010), X256(op_1010), X256(op_1010), X256(op_1010), X256(op_1010), X256(op_1010), X256(op_1010), X256(op_1010), X256(op_1010), X256(op_1010), X256(op_1010), X256(op_1010), X256(op_1010), X256(op_1010),
	/* B000 */ X8(op_cmp_8_d),
	/* B008 */ X8(op_illegal),
	/* B010 */ X8(op_cmp_8_ai),
	/* B018 */ X7(op_cmp_8_pi),
	/* B01F */ op_cmp_8_pi7,
	/* B020 */ X7(op_cmp_8_pd),
	/* B027 */ op_cmp_8_pd7,
	/* B028 */ X8(op_cmp_8_di),
	/* B030 */ X8(op_cmp_8_ix),
	/* B038 */ op_cmp_8_aw,
	/* B039 */ op_cmp_8_al,
	/* B03A */ op_cmp_8_pcdi,
	/* B03B */ op_cmp_8_pcix,
	/* B03C */ op_cmp_8_i,
	/* B03D */ op_illegal, op_illegal, op_illegal,
	/* B040 */ X8(op_cmp_16_d),
	/* B048 */ X8(op_cmp_16_a),
	/* B050 */ X8(op_cmp_16_ai),
	/* B058 */ X8(op_cmp_16_pi),
	/* B060 */ X8(op_cmp_16_pd),
	/* B068 */ X8(op_cmp_16_di),
	/* B070 */ X8(op_cmp_16_ix),
	/* B078 */ op_cmp_16_aw,
	/* B079 */ op_cmp_16_al,
	/* B07A */ op_cmp_16_pcdi,
	/* B07B */ op_cmp_16_pcix,
	/* B07C */ op_cmp_16_i,
	/* B07D */ op_illegal, op_illegal, op_illegal,
	/* B080 */ X8(op_cmp_32_d),
	/* B088 */ X8(op_cmp_32_a),
	/* B090 */ X8(op_cmp_32_ai),
	/* B098 */ X8(op_cmp_32_pi),
	/* B0A0 */ X8(op_cmp_32_pd),
	/* B0A8 */ X8(op_cmp_32_di),
	/* B0B0 */ X8(op_cmp_32_ix),
	/* B0B8 */ op_cmp_32_aw,
	/* B0B9 */ op_cmp_32_al,
	/* B0BA */ op_cmp_32_pcdi,
	/* B0BB */ op_cmp_32_pcix,
	/* B0BC */ op_cmp_32_i,
	/* B0BD */ op_illegal, op_illegal, op_illegal,
	/* B0C0 */ X8(op_cmpa_16_d),
	/* B0C8 */ X8(op_cmpa_16_a),
	/* B0D0 */ X8(op_cmpa_16_ai),
	/* B0D8 */ X8(op_cmpa_16_pi),
	/* B0E0 */ X8(op_cmpa_16_pd),
	/* B0E8 */ X8(op_cmpa_16_di),
	/* B0F0 */ X8(op_cmpa_16_ix),
	/* B0F8 */ op_cmpa_16_aw,
	/* B0F9 */ op_cmpa_16_al,
	/* B0FA */ op_cmpa_16_pcdi,
	/* B0FB */ op_cmpa_16_pcix,
	/* B0FC */ op_cmpa_16_i,
	/* B0FD */ op_illegal, op_illegal, op_illegal,
	/* B100 */ X8(op_eor_8_d),
	/* B108 */ X7(op_cmpm_8),
	/* B10F */ op_cmpm_8_ay7,
	/* B110 */ X8(op_eor_8_ai),
	/* B118 */ X7(op_eor_8_pi),
	/* B11F */ op_eor_8_pi7,
	/* B120 */ X7(op_eor_8_pd),
	/* B127 */ op_eor_8_pd7,
	/* B128 */ X8(op_eor_8_di),
	/* B130 */ X8(op_eor_8_ix),
	/* B138 */ op_eor_8_aw,
	/* B139 */ op_eor_8_al,
	/* B13A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* B140 */ X8(op_eor_16_d),
	/* B148 */ X8(op_cmpm_16),
	/* B150 */ X8(op_eor_16_ai),
	/* B158 */ X8(op_eor_16_pi),
	/* B160 */ X8(op_eor_16_pd),
	/* B168 */ X8(op_eor_16_di),
	/* B170 */ X8(op_eor_16_ix),
	/* B178 */ op_eor_16_aw,
	/* B179 */ op_eor_16_al,
	/* B17A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* B180 */ X8(op_eor_32_d),
	/* B188 */ X8(op_cmpm_32),
	/* B190 */ X8(op_eor_32_ai),
	/* B198 */ X8(op_eor_32_pi),
	/* B1A0 */ X8(op_eor_32_pd),
	/* B1A8 */ X8(op_eor_32_di),
	/* B1B0 */ X8(op_eor_32_ix),
	/* B1B8 */ op_eor_32_aw,
	/* B1B9 */ op_eor_32_al,
	/* B1BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* B1C0 */ X8(op_cmpa_32_d),
	/* B1C8 */ X8(op_cmpa_32_a),
	/* B1D0 */ X8(op_cmpa_32_ai),
	/* B1D8 */ X8(op_cmpa_32_pi),
	/* B1E0 */ X8(op_cmpa_32_pd),
	/* B1E8 */ X8(op_cmpa_32_di),
	/* B1F0 */ X8(op_cmpa_32_ix),
	/* B1F8 */ op_cmpa_32_aw,
	/* B1F9 */ op_cmpa_32_al,
	/* B1FA */ op_cmpa_32_pcdi,
	/* B1FB */ op_cmpa_32_pcix,
	/* B1FC */ op_cmpa_32_i,
	/* B1FD */ op_illegal, op_illegal, op_illegal,
	/* B200 */ X8(op_cmp_8_d),
	/* B208 */ X8(op_illegal),
	/* B210 */ X8(op_cmp_8_ai),
	/* B218 */ X7(op_cmp_8_pi),
	/* B21F */ op_cmp_8_pi7,
	/* B220 */ X7(op_cmp_8_pd),
	/* B227 */ op_cmp_8_pd7,
	/* B228 */ X8(op_cmp_8_di),
	/* B230 */ X8(op_cmp_8_ix),
	/* B238 */ op_cmp_8_aw,
	/* B239 */ op_cmp_8_al,
	/* B23A */ op_cmp_8_pcdi,
	/* B23B */ op_cmp_8_pcix,
	/* B23C */ op_cmp_8_i,
	/* B23D */ op_illegal, op_illegal, op_illegal,
	/* B240 */ X8(op_cmp_16_d),
	/* B248 */ X8(op_cmp_16_a),
	/* B250 */ X8(op_cmp_16_ai),
	/* B258 */ X8(op_cmp_16_pi),
	/* B260 */ X8(op_cmp_16_pd),
	/* B268 */ X8(op_cmp_16_di),
	/* B270 */ X8(op_cmp_16_ix),
	/* B278 */ op_cmp_16_aw,
	/* B279 */ op_cmp_16_al,
	/* B27A */ op_cmp_16_pcdi,
	/* B27B */ op_cmp_16_pcix,
	/* B27C */ op_cmp_16_i,
	/* B27D */ op_illegal, op_illegal, op_illegal,
	/* B280 */ X8(op_cmp_32_d),
	/* B288 */ X8(op_cmp_32_a),
	/* B290 */ X8(op_cmp_32_ai),
	/* B298 */ X8(op_cmp_32_pi),
	/* B2A0 */ X8(op_cmp_32_pd),
	/* B2A8 */ X8(op_cmp_32_di),
	/* B2B0 */ X8(op_cmp_32_ix),
	/* B2B8 */ op_cmp_32_aw,
	/* B2B9 */ op_cmp_32_al,
	/* B2BA */ op_cmp_32_pcdi,
	/* B2BB */ op_cmp_32_pcix,
	/* B2BC */ op_cmp_32_i,
	/* B2BD */ op_illegal, op_illegal, op_illegal,
	/* B2C0 */ X8(op_cmpa_16_d),
	/* B2C8 */ X8(op_cmpa_16_a),
	/* B2D0 */ X8(op_cmpa_16_ai),
	/* B2D8 */ X8(op_cmpa_16_pi),
	/* B2E0 */ X8(op_cmpa_16_pd),
	/* B2E8 */ X8(op_cmpa_16_di),
	/* B2F0 */ X8(op_cmpa_16_ix),
	/* B2F8 */ op_cmpa_16_aw,
	/* B2F9 */ op_cmpa_16_al,
	/* B2FA */ op_cmpa_16_pcdi,
	/* B2FB */ op_cmpa_16_pcix,
	/* B2FC */ op_cmpa_16_i,
	/* B2FD */ op_illegal, op_illegal, op_illegal,
	/* B300 */ X8(op_eor_8_d),
	/* B308 */ X7(op_cmpm_8),
	/* B30F */ op_cmpm_8_ay7,
	/* B310 */ X8(op_eor_8_ai),
	/* B318 */ X7(op_eor_8_pi),
	/* B31F */ op_eor_8_pi7,
	/* B320 */ X7(op_eor_8_pd),
	/* B327 */ op_eor_8_pd7,
	/* B328 */ X8(op_eor_8_di),
	/* B330 */ X8(op_eor_8_ix),
	/* B338 */ op_eor_8_aw,
	/* B339 */ op_eor_8_al,
	/* B33A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* B340 */ X8(op_eor_16_d),
	/* B348 */ X8(op_cmpm_16),
	/* B350 */ X8(op_eor_16_ai),
	/* B358 */ X8(op_eor_16_pi),
	/* B360 */ X8(op_eor_16_pd),
	/* B368 */ X8(op_eor_16_di),
	/* B370 */ X8(op_eor_16_ix),
	/* B378 */ op_eor_16_aw,
	/* B379 */ op_eor_16_al,
	/* B37A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* B380 */ X8(op_eor_32_d),
	/* B388 */ X8(op_cmpm_32),
	/* B390 */ X8(op_eor_32_ai),
	/* B398 */ X8(op_eor_32_pi),
	/* B3A0 */ X8(op_eor_32_pd),
	/* B3A8 */ X8(op_eor_32_di),
	/* B3B0 */ X8(op_eor_32_ix),
	/* B3B8 */ op_eor_32_aw,
	/* B3B9 */ op_eor_32_al,
	/* B3BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* B3C0 */ X8(op_cmpa_32_d),
	/* B3C8 */ X8(op_cmpa_32_a),
	/* B3D0 */ X8(op_cmpa_32_ai),
	/* B3D8 */ X8(op_cmpa_32_pi),
	/* B3E0 */ X8(op_cmpa_32_pd),
	/* B3E8 */ X8(op_cmpa_32_di),
	/* B3F0 */ X8(op_cmpa_32_ix),
	/* B3F8 */ op_cmpa_32_aw,
	/* B3F9 */ op_cmpa_32_al,
	/* B3FA */ op_cmpa_32_pcdi,
	/* B3FB */ op_cmpa_32_pcix,
	/* B3FC */ op_cmpa_32_i,
	/* B3FD */ op_illegal, op_illegal, op_illegal,
	/* B400 */ X8(op_cmp_8_d),
	/* B408 */ X8(op_illegal),
	/* B410 */ X8(op_cmp_8_ai),
	/* B418 */ X7(op_cmp_8_pi),
	/* B41F */ op_cmp_8_pi7,
	/* B420 */ X7(op_cmp_8_pd),
	/* B427 */ op_cmp_8_pd7,
	/* B428 */ X8(op_cmp_8_di),
	/* B430 */ X8(op_cmp_8_ix),
	/* B438 */ op_cmp_8_aw,
	/* B439 */ op_cmp_8_al,
	/* B43A */ op_cmp_8_pcdi,
	/* B43B */ op_cmp_8_pcix,
	/* B43C */ op_cmp_8_i,
	/* B43D */ op_illegal, op_illegal, op_illegal,
	/* B440 */ X8(op_cmp_16_d),
	/* B448 */ X8(op_cmp_16_a),
	/* B450 */ X8(op_cmp_16_ai),
	/* B458 */ X8(op_cmp_16_pi),
	/* B460 */ X8(op_cmp_16_pd),
	/* B468 */ X8(op_cmp_16_di),
	/* B470 */ X8(op_cmp_16_ix),
	/* B478 */ op_cmp_16_aw,
	/* B479 */ op_cmp_16_al,
	/* B47A */ op_cmp_16_pcdi,
	/* B47B */ op_cmp_16_pcix,
	/* B47C */ op_cmp_16_i,
	/* B47D */ op_illegal, op_illegal, op_illegal,
	/* B480 */ X8(op_cmp_32_d),
	/* B488 */ X8(op_cmp_32_a),
	/* B490 */ X8(op_cmp_32_ai),
	/* B498 */ X8(op_cmp_32_pi),
	/* B4A0 */ X8(op_cmp_32_pd),
	/* B4A8 */ X8(op_cmp_32_di),
	/* B4B0 */ X8(op_cmp_32_ix),
	/* B4B8 */ op_cmp_32_aw,
	/* B4B9 */ op_cmp_32_al,
	/* B4BA */ op_cmp_32_pcdi,
	/* B4BB */ op_cmp_32_pcix,
	/* B4BC */ op_cmp_32_i,
	/* B4BD */ op_illegal, op_illegal, op_illegal,
	/* B4C0 */ X8(op_cmpa_16_d),
	/* B4C8 */ X8(op_cmpa_16_a),
	/* B4D0 */ X8(op_cmpa_16_ai),
	/* B4D8 */ X8(op_cmpa_16_pi),
	/* B4E0 */ X8(op_cmpa_16_pd),
	/* B4E8 */ X8(op_cmpa_16_di),
	/* B4F0 */ X8(op_cmpa_16_ix),
	/* B4F8 */ op_cmpa_16_aw,
	/* B4F9 */ op_cmpa_16_al,
	/* B4FA */ op_cmpa_16_pcdi,
	/* B4FB */ op_cmpa_16_pcix,
	/* B4FC */ op_cmpa_16_i,
	/* B4FD */ op_illegal, op_illegal, op_illegal,
	/* B500 */ X8(op_eor_8_d),
	/* B508 */ X7(op_cmpm_8),
	/* B50F */ op_cmpm_8_ay7,
	/* B510 */ X8(op_eor_8_ai),
	/* B518 */ X7(op_eor_8_pi),
	/* B51F */ op_eor_8_pi7,
	/* B520 */ X7(op_eor_8_pd),
	/* B527 */ op_eor_8_pd7,
	/* B528 */ X8(op_eor_8_di),
	/* B530 */ X8(op_eor_8_ix),
	/* B538 */ op_eor_8_aw,
	/* B539 */ op_eor_8_al,
	/* B53A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* B540 */ X8(op_eor_16_d),
	/* B548 */ X8(op_cmpm_16),
	/* B550 */ X8(op_eor_16_ai),
	/* B558 */ X8(op_eor_16_pi),
	/* B560 */ X8(op_eor_16_pd),
	/* B568 */ X8(op_eor_16_di),
	/* B570 */ X8(op_eor_16_ix),
	/* B578 */ op_eor_16_aw,
	/* B579 */ op_eor_16_al,
	/* B57A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* B580 */ X8(op_eor_32_d),
	/* B588 */ X8(op_cmpm_32),
	/* B590 */ X8(op_eor_32_ai),
	/* B598 */ X8(op_eor_32_pi),
	/* B5A0 */ X8(op_eor_32_pd),
	/* B5A8 */ X8(op_eor_32_di),
	/* B5B0 */ X8(op_eor_32_ix),
	/* B5B8 */ op_eor_32_aw,
	/* B5B9 */ op_eor_32_al,
	/* B5BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* B5C0 */ X8(op_cmpa_32_d),
	/* B5C8 */ X8(op_cmpa_32_a),
	/* B5D0 */ X8(op_cmpa_32_ai),
	/* B5D8 */ X8(op_cmpa_32_pi),
	/* B5E0 */ X8(op_cmpa_32_pd),
	/* B5E8 */ X8(op_cmpa_32_di),
	/* B5F0 */ X8(op_cmpa_32_ix),
	/* B5F8 */ op_cmpa_32_aw,
	/* B5F9 */ op_cmpa_32_al,
	/* B5FA */ op_cmpa_32_pcdi,
	/* B5FB */ op_cmpa_32_pcix,
	/* B5FC */ op_cmpa_32_i,
	/* B5FD */ op_illegal, op_illegal, op_illegal,
	/* B600 */ X8(op_cmp_8_d),
	/* B608 */ X8(op_illegal),
	/* B610 */ X8(op_cmp_8_ai),
	/* B618 */ X7(op_cmp_8_pi),
	/* B61F */ op_cmp_8_pi7,
	/* B620 */ X7(op_cmp_8_pd),
	/* B627 */ op_cmp_8_pd7,
	/* B628 */ X8(op_cmp_8_di),
	/* B630 */ X8(op_cmp_8_ix),
	/* B638 */ op_cmp_8_aw,
	/* B639 */ op_cmp_8_al,
	/* B63A */ op_cmp_8_pcdi,
	/* B63B */ op_cmp_8_pcix,
	/* B63C */ op_cmp_8_i,
	/* B63D */ op_illegal, op_illegal, op_illegal,
	/* B640 */ X8(op_cmp_16_d),
	/* B648 */ X8(op_cmp_16_a),
	/* B650 */ X8(op_cmp_16_ai),
	/* B658 */ X8(op_cmp_16_pi),
	/* B660 */ X8(op_cmp_16_pd),
	/* B668 */ X8(op_cmp_16_di),
	/* B670 */ X8(op_cmp_16_ix),
	/* B678 */ op_cmp_16_aw,
	/* B679 */ op_cmp_16_al,
	/* B67A */ op_cmp_16_pcdi,
	/* B67B */ op_cmp_16_pcix,
	/* B67C */ op_cmp_16_i,
	/* B67D */ op_illegal, op_illegal, op_illegal,
	/* B680 */ X8(op_cmp_32_d),
	/* B688 */ X8(op_cmp_32_a),
	/* B690 */ X8(op_cmp_32_ai),
	/* B698 */ X8(op_cmp_32_pi),
	/* B6A0 */ X8(op_cmp_32_pd),
	/* B6A8 */ X8(op_cmp_32_di),
	/* B6B0 */ X8(op_cmp_32_ix),
	/* B6B8 */ op_cmp_32_aw,
	/* B6B9 */ op_cmp_32_al,
	/* B6BA */ op_cmp_32_pcdi,
	/* B6BB */ op_cmp_32_pcix,
	/* B6BC */ op_cmp_32_i,
	/* B6BD */ op_illegal, op_illegal, op_illegal,
	/* B6C0 */ X8(op_cmpa_16_d),
	/* B6C8 */ X8(op_cmpa_16_a),
	/* B6D0 */ X8(op_cmpa_16_ai),
	/* B6D8 */ X8(op_cmpa_16_pi),
	/* B6E0 */ X8(op_cmpa_16_pd),
	/* B6E8 */ X8(op_cmpa_16_di),
	/* B6F0 */ X8(op_cmpa_16_ix),
	/* B6F8 */ op_cmpa_16_aw,
	/* B6F9 */ op_cmpa_16_al,
	/* B6FA */ op_cmpa_16_pcdi,
	/* B6FB */ op_cmpa_16_pcix,
	/* B6FC */ op_cmpa_16_i,
	/* B6FD */ op_illegal, op_illegal, op_illegal,
	/* B700 */ X8(op_eor_8_d),
	/* B708 */ X7(op_cmpm_8),
	/* B70F */ op_cmpm_8_ay7,
	/* B710 */ X8(op_eor_8_ai),
	/* B718 */ X7(op_eor_8_pi),
	/* B71F */ op_eor_8_pi7,
	/* B720 */ X7(op_eor_8_pd),
	/* B727 */ op_eor_8_pd7,
	/* B728 */ X8(op_eor_8_di),
	/* B730 */ X8(op_eor_8_ix),
	/* B738 */ op_eor_8_aw,
	/* B739 */ op_eor_8_al,
	/* B73A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* B740 */ X8(op_eor_16_d),
	/* B748 */ X8(op_cmpm_16),
	/* B750 */ X8(op_eor_16_ai),
	/* B758 */ X8(op_eor_16_pi),
	/* B760 */ X8(op_eor_16_pd),
	/* B768 */ X8(op_eor_16_di),
	/* B770 */ X8(op_eor_16_ix),
	/* B778 */ op_eor_16_aw,
	/* B779 */ op_eor_16_al,
	/* B77A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* B780 */ X8(op_eor_32_d),
	/* B788 */ X8(op_cmpm_32),
	/* B790 */ X8(op_eor_32_ai),
	/* B798 */ X8(op_eor_32_pi),
	/* B7A0 */ X8(op_eor_32_pd),
	/* B7A8 */ X8(op_eor_32_di),
	/* B7B0 */ X8(op_eor_32_ix),
	/* B7B8 */ op_eor_32_aw,
	/* B7B9 */ op_eor_32_al,
	/* B7BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* B7C0 */ X8(op_cmpa_32_d),
	/* B7C8 */ X8(op_cmpa_32_a),
	/* B7D0 */ X8(op_cmpa_32_ai),
	/* B7D8 */ X8(op_cmpa_32_pi),
	/* B7E0 */ X8(op_cmpa_32_pd),
	/* B7E8 */ X8(op_cmpa_32_di),
	/* B7F0 */ X8(op_cmpa_32_ix),
	/* B7F8 */ op_cmpa_32_aw,
	/* B7F9 */ op_cmpa_32_al,
	/* B7FA */ op_cmpa_32_pcdi,
	/* B7FB */ op_cmpa_32_pcix,
	/* B7FC */ op_cmpa_32_i,
	/* B7FD */ op_illegal, op_illegal, op_illegal,
	/* B800 */ X8(op_cmp_8_d),
	/* B808 */ X8(op_illegal),
	/* B810 */ X8(op_cmp_8_ai),
	/* B818 */ X7(op_cmp_8_pi),
	/* B81F */ op_cmp_8_pi7,
	/* B820 */ X7(op_cmp_8_pd),
	/* B827 */ op_cmp_8_pd7,
	/* B828 */ X8(op_cmp_8_di),
	/* B830 */ X8(op_cmp_8_ix),
	/* B838 */ op_cmp_8_aw,
	/* B839 */ op_cmp_8_al,
	/* B83A */ op_cmp_8_pcdi,
	/* B83B */ op_cmp_8_pcix,
	/* B83C */ op_cmp_8_i,
	/* B83D */ op_illegal, op_illegal, op_illegal,
	/* B840 */ X8(op_cmp_16_d),
	/* B848 */ X8(op_cmp_16_a),
	/* B850 */ X8(op_cmp_16_ai),
	/* B858 */ X8(op_cmp_16_pi),
	/* B860 */ X8(op_cmp_16_pd),
	/* B868 */ X8(op_cmp_16_di),
	/* B870 */ X8(op_cmp_16_ix),
	/* B878 */ op_cmp_16_aw,
	/* B879 */ op_cmp_16_al,
	/* B87A */ op_cmp_16_pcdi,
	/* B87B */ op_cmp_16_pcix,
	/* B87C */ op_cmp_16_i,
	/* B87D */ op_illegal, op_illegal, op_illegal,
	/* B880 */ X8(op_cmp_32_d),
	/* B888 */ X8(op_cmp_32_a),
	/* B890 */ X8(op_cmp_32_ai),
	/* B898 */ X8(op_cmp_32_pi),
	/* B8A0 */ X8(op_cmp_32_pd),
	/* B8A8 */ X8(op_cmp_32_di),
	/* B8B0 */ X8(op_cmp_32_ix),
	/* B8B8 */ op_cmp_32_aw,
	/* B8B9 */ op_cmp_32_al,
	/* B8BA */ op_cmp_32_pcdi,
	/* B8BB */ op_cmp_32_pcix,
	/* B8BC */ op_cmp_32_i,
	/* B8BD */ op_illegal, op_illegal, op_illegal,
	/* B8C0 */ X8(op_cmpa_16_d),
	/* B8C8 */ X8(op_cmpa_16_a),
	/* B8D0 */ X8(op_cmpa_16_ai),
	/* B8D8 */ X8(op_cmpa_16_pi),
	/* B8E0 */ X8(op_cmpa_16_pd),
	/* B8E8 */ X8(op_cmpa_16_di),
	/* B8F0 */ X8(op_cmpa_16_ix),
	/* B8F8 */ op_cmpa_16_aw,
	/* B8F9 */ op_cmpa_16_al,
	/* B8FA */ op_cmpa_16_pcdi,
	/* B8FB */ op_cmpa_16_pcix,
	/* B8FC */ op_cmpa_16_i,
	/* B8FD */ op_illegal, op_illegal, op_illegal,
	/* B900 */ X8(op_eor_8_d),
	/* B908 */ X7(op_cmpm_8),
	/* B90F */ op_cmpm_8_ay7,
	/* B910 */ X8(op_eor_8_ai),
	/* B918 */ X7(op_eor_8_pi),
	/* B91F */ op_eor_8_pi7,
	/* B920 */ X7(op_eor_8_pd),
	/* B927 */ op_eor_8_pd7,
	/* B928 */ X8(op_eor_8_di),
	/* B930 */ X8(op_eor_8_ix),
	/* B938 */ op_eor_8_aw,
	/* B939 */ op_eor_8_al,
	/* B93A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* B940 */ X8(op_eor_16_d),
	/* B948 */ X8(op_cmpm_16),
	/* B950 */ X8(op_eor_16_ai),
	/* B958 */ X8(op_eor_16_pi),
	/* B960 */ X8(op_eor_16_pd),
	/* B968 */ X8(op_eor_16_di),
	/* B970 */ X8(op_eor_16_ix),
	/* B978 */ op_eor_16_aw,
	/* B979 */ op_eor_16_al,
	/* B97A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* B980 */ X8(op_eor_32_d),
	/* B988 */ X8(op_cmpm_32),
	/* B990 */ X8(op_eor_32_ai),
	/* B998 */ X8(op_eor_32_pi),
	/* B9A0 */ X8(op_eor_32_pd),
	/* B9A8 */ X8(op_eor_32_di),
	/* B9B0 */ X8(op_eor_32_ix),
	/* B9B8 */ op_eor_32_aw,
	/* B9B9 */ op_eor_32_al,
	/* B9BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* B9C0 */ X8(op_cmpa_32_d),
	/* B9C8 */ X8(op_cmpa_32_a),
	/* B9D0 */ X8(op_cmpa_32_ai),
	/* B9D8 */ X8(op_cmpa_32_pi),
	/* B9E0 */ X8(op_cmpa_32_pd),
	/* B9E8 */ X8(op_cmpa_32_di),
	/* B9F0 */ X8(op_cmpa_32_ix),
	/* B9F8 */ op_cmpa_32_aw,
	/* B9F9 */ op_cmpa_32_al,
	/* B9FA */ op_cmpa_32_pcdi,
	/* B9FB */ op_cmpa_32_pcix,
	/* B9FC */ op_cmpa_32_i,
	/* B9FD */ op_illegal, op_illegal, op_illegal,
	/* BA00 */ X8(op_cmp_8_d),
	/* BA08 */ X8(op_illegal),
	/* BA10 */ X8(op_cmp_8_ai),
	/* BA18 */ X7(op_cmp_8_pi),
	/* BA1F */ op_cmp_8_pi7,
	/* BA20 */ X7(op_cmp_8_pd),
	/* BA27 */ op_cmp_8_pd7,
	/* BA28 */ X8(op_cmp_8_di),
	/* BA30 */ X8(op_cmp_8_ix),
	/* BA38 */ op_cmp_8_aw,
	/* BA39 */ op_cmp_8_al,
	/* BA3A */ op_cmp_8_pcdi,
	/* BA3B */ op_cmp_8_pcix,
	/* BA3C */ op_cmp_8_i,
	/* BA3D */ op_illegal, op_illegal, op_illegal,
	/* BA40 */ X8(op_cmp_16_d),
	/* BA48 */ X8(op_cmp_16_a),
	/* BA50 */ X8(op_cmp_16_ai),
	/* BA58 */ X8(op_cmp_16_pi),
	/* BA60 */ X8(op_cmp_16_pd),
	/* BA68 */ X8(op_cmp_16_di),
	/* BA70 */ X8(op_cmp_16_ix),
	/* BA78 */ op_cmp_16_aw,
	/* BA79 */ op_cmp_16_al,
	/* BA7A */ op_cmp_16_pcdi,
	/* BA7B */ op_cmp_16_pcix,
	/* BA7C */ op_cmp_16_i,
	/* BA7D */ op_illegal, op_illegal, op_illegal,
	/* BA80 */ X8(op_cmp_32_d),
	/* BA88 */ X8(op_cmp_32_a),
	/* BA90 */ X8(op_cmp_32_ai),
	/* BA98 */ X8(op_cmp_32_pi),
	/* BAA0 */ X8(op_cmp_32_pd),
	/* BAA8 */ X8(op_cmp_32_di),
	/* BAB0 */ X8(op_cmp_32_ix),
	/* BAB8 */ op_cmp_32_aw,
	/* BAB9 */ op_cmp_32_al,
	/* BABA */ op_cmp_32_pcdi,
	/* BABB */ op_cmp_32_pcix,
	/* BABC */ op_cmp_32_i,
	/* BABD */ op_illegal, op_illegal, op_illegal,
	/* BAC0 */ X8(op_cmpa_16_d),
	/* BAC8 */ X8(op_cmpa_16_a),
	/* BAD0 */ X8(op_cmpa_16_ai),
	/* BAD8 */ X8(op_cmpa_16_pi),
	/* BAE0 */ X8(op_cmpa_16_pd),
	/* BAE8 */ X8(op_cmpa_16_di),
	/* BAF0 */ X8(op_cmpa_16_ix),
	/* BAF8 */ op_cmpa_16_aw,
	/* BAF9 */ op_cmpa_16_al,
	/* BAFA */ op_cmpa_16_pcdi,
	/* BAFB */ op_cmpa_16_pcix,
	/* BAFC */ op_cmpa_16_i,
	/* BAFD */ op_illegal, op_illegal, op_illegal,
	/* BB00 */ X8(op_eor_8_d),
	/* BB08 */ X7(op_cmpm_8),
	/* BB0F */ op_cmpm_8_ay7,
	/* BB10 */ X8(op_eor_8_ai),
	/* BB18 */ X7(op_eor_8_pi),
	/* BB1F */ op_eor_8_pi7,
	/* BB20 */ X7(op_eor_8_pd),
	/* BB27 */ op_eor_8_pd7,
	/* BB28 */ X8(op_eor_8_di),
	/* BB30 */ X8(op_eor_8_ix),
	/* BB38 */ op_eor_8_aw,
	/* BB39 */ op_eor_8_al,
	/* BB3A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* BB40 */ X8(op_eor_16_d),
	/* BB48 */ X8(op_cmpm_16),
	/* BB50 */ X8(op_eor_16_ai),
	/* BB58 */ X8(op_eor_16_pi),
	/* BB60 */ X8(op_eor_16_pd),
	/* BB68 */ X8(op_eor_16_di),
	/* BB70 */ X8(op_eor_16_ix),
	/* BB78 */ op_eor_16_aw,
	/* BB79 */ op_eor_16_al,
	/* BB7A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* BB80 */ X8(op_eor_32_d),
	/* BB88 */ X8(op_cmpm_32),
	/* BB90 */ X8(op_eor_32_ai),
	/* BB98 */ X8(op_eor_32_pi),
	/* BBA0 */ X8(op_eor_32_pd),
	/* BBA8 */ X8(op_eor_32_di),
	/* BBB0 */ X8(op_eor_32_ix),
	/* BBB8 */ op_eor_32_aw,
	/* BBB9 */ op_eor_32_al,
	/* BBBA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* BBC0 */ X8(op_cmpa_32_d),
	/* BBC8 */ X8(op_cmpa_32_a),
	/* BBD0 */ X8(op_cmpa_32_ai),
	/* BBD8 */ X8(op_cmpa_32_pi),
	/* BBE0 */ X8(op_cmpa_32_pd),
	/* BBE8 */ X8(op_cmpa_32_di),
	/* BBF0 */ X8(op_cmpa_32_ix),
	/* BBF8 */ op_cmpa_32_aw,
	/* BBF9 */ op_cmpa_32_al,
	/* BBFA */ op_cmpa_32_pcdi,
	/* BBFB */ op_cmpa_32_pcix,
	/* BBFC */ op_cmpa_32_i,
	/* BBFD */ op_illegal, op_illegal, op_illegal,
	/* BC00 */ X8(op_cmp_8_d),
	/* BC08 */ X8(op_illegal),
	/* BC10 */ X8(op_cmp_8_ai),
	/* BC18 */ X7(op_cmp_8_pi),
	/* BC1F */ op_cmp_8_pi7,
	/* BC20 */ X7(op_cmp_8_pd),
	/* BC27 */ op_cmp_8_pd7,
	/* BC28 */ X8(op_cmp_8_di),
	/* BC30 */ X8(op_cmp_8_ix),
	/* BC38 */ op_cmp_8_aw,
	/* BC39 */ op_cmp_8_al,
	/* BC3A */ op_cmp_8_pcdi,
	/* BC3B */ op_cmp_8_pcix,
	/* BC3C */ op_cmp_8_i,
	/* BC3D */ op_illegal, op_illegal, op_illegal,
	/* BC40 */ X8(op_cmp_16_d),
	/* BC48 */ X8(op_cmp_16_a),
	/* BC50 */ X8(op_cmp_16_ai),
	/* BC58 */ X8(op_cmp_16_pi),
	/* BC60 */ X8(op_cmp_16_pd),
	/* BC68 */ X8(op_cmp_16_di),
	/* BC70 */ X8(op_cmp_16_ix),
	/* BC78 */ op_cmp_16_aw,
	/* BC79 */ op_cmp_16_al,
	/* BC7A */ op_cmp_16_pcdi,
	/* BC7B */ op_cmp_16_pcix,
	/* BC7C */ op_cmp_16_i,
	/* BC7D */ op_illegal, op_illegal, op_illegal,
	/* BC80 */ X8(op_cmp_32_d),
	/* BC88 */ X8(op_cmp_32_a),
	/* BC90 */ X8(op_cmp_32_ai),
	/* BC98 */ X8(op_cmp_32_pi),
	/* BCA0 */ X8(op_cmp_32_pd),
	/* BCA8 */ X8(op_cmp_32_di),
	/* BCB0 */ X8(op_cmp_32_ix),
	/* BCB8 */ op_cmp_32_aw,
	/* BCB9 */ op_cmp_32_al,
	/* BCBA */ op_cmp_32_pcdi,
	/* BCBB */ op_cmp_32_pcix,
	/* BCBC */ op_cmp_32_i,
	/* BCBD */ op_illegal, op_illegal, op_illegal,
	/* BCC0 */ X8(op_cmpa_16_d),
	/* BCC8 */ X8(op_cmpa_16_a),
	/* BCD0 */ X8(op_cmpa_16_ai),
	/* BCD8 */ X8(op_cmpa_16_pi),
	/* BCE0 */ X8(op_cmpa_16_pd),
	/* BCE8 */ X8(op_cmpa_16_di),
	/* BCF0 */ X8(op_cmpa_16_ix),
	/* BCF8 */ op_cmpa_16_aw,
	/* BCF9 */ op_cmpa_16_al,
	/* BCFA */ op_cmpa_16_pcdi,
	/* BCFB */ op_cmpa_16_pcix,
	/* BCFC */ op_cmpa_16_i,
	/* BCFD */ op_illegal, op_illegal, op_illegal,
	/* BD00 */ X8(op_eor_8_d),
	/* BD08 */ X7(op_cmpm_8),
	/* BD0F */ op_cmpm_8_ay7,
	/* BD10 */ X8(op_eor_8_ai),
	/* BD18 */ X7(op_eor_8_pi),
	/* BD1F */ op_eor_8_pi7,
	/* BD20 */ X7(op_eor_8_pd),
	/* BD27 */ op_eor_8_pd7,
	/* BD28 */ X8(op_eor_8_di),
	/* BD30 */ X8(op_eor_8_ix),
	/* BD38 */ op_eor_8_aw,
	/* BD39 */ op_eor_8_al,
	/* BD3A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* BD40 */ X8(op_eor_16_d),
	/* BD48 */ X8(op_cmpm_16),
	/* BD50 */ X8(op_eor_16_ai),
	/* BD58 */ X8(op_eor_16_pi),
	/* BD60 */ X8(op_eor_16_pd),
	/* BD68 */ X8(op_eor_16_di),
	/* BD70 */ X8(op_eor_16_ix),
	/* BD78 */ op_eor_16_aw,
	/* BD79 */ op_eor_16_al,
	/* BD7A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* BD80 */ X8(op_eor_32_d),
	/* BD88 */ X8(op_cmpm_32),
	/* BD90 */ X8(op_eor_32_ai),
	/* BD98 */ X8(op_eor_32_pi),
	/* BDA0 */ X8(op_eor_32_pd),
	/* BDA8 */ X8(op_eor_32_di),
	/* BDB0 */ X8(op_eor_32_ix),
	/* BDB8 */ op_eor_32_aw,
	/* BDB9 */ op_eor_32_al,
	/* BDBA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* BDC0 */ X8(op_cmpa_32_d),
	/* BDC8 */ X8(op_cmpa_32_a),
	/* BDD0 */ X8(op_cmpa_32_ai),
	/* BDD8 */ X8(op_cmpa_32_pi),
	/* BDE0 */ X8(op_cmpa_32_pd),
	/* BDE8 */ X8(op_cmpa_32_di),
	/* BDF0 */ X8(op_cmpa_32_ix),
	/* BDF8 */ op_cmpa_32_aw,
	/* BDF9 */ op_cmpa_32_al,
	/* BDFA */ op_cmpa_32_pcdi,
	/* BDFB */ op_cmpa_32_pcix,
	/* BDFC */ op_cmpa_32_i,
	/* BDFD */ op_illegal, op_illegal, op_illegal,
	/* BE00 */ X8(op_cmp_8_d),
	/* BE08 */ X8(op_illegal),
	/* BE10 */ X8(op_cmp_8_ai),
	/* BE18 */ X7(op_cmp_8_pi),
	/* BE1F */ op_cmp_8_pi7,
	/* BE20 */ X7(op_cmp_8_pd),
	/* BE27 */ op_cmp_8_pd7,
	/* BE28 */ X8(op_cmp_8_di),
	/* BE30 */ X8(op_cmp_8_ix),
	/* BE38 */ op_cmp_8_aw,
	/* BE39 */ op_cmp_8_al,
	/* BE3A */ op_cmp_8_pcdi,
	/* BE3B */ op_cmp_8_pcix,
	/* BE3C */ op_cmp_8_i,
	/* BE3D */ op_illegal, op_illegal, op_illegal,
	/* BE40 */ X8(op_cmp_16_d),
	/* BE48 */ X8(op_cmp_16_a),
	/* BE50 */ X8(op_cmp_16_ai),
	/* BE58 */ X8(op_cmp_16_pi),
	/* BE60 */ X8(op_cmp_16_pd),
	/* BE68 */ X8(op_cmp_16_di),
	/* BE70 */ X8(op_cmp_16_ix),
	/* BE78 */ op_cmp_16_aw,
	/* BE79 */ op_cmp_16_al,
	/* BE7A */ op_cmp_16_pcdi,
	/* BE7B */ op_cmp_16_pcix,
	/* BE7C */ op_cmp_16_i,
	/* BE7D */ op_illegal, op_illegal, op_illegal,
	/* BE80 */ X8(op_cmp_32_d),
	/* BE88 */ X8(op_cmp_32_a),
	/* BE90 */ X8(op_cmp_32_ai),
	/* BE98 */ X8(op_cmp_32_pi),
	/* BEA0 */ X8(op_cmp_32_pd),
	/* BEA8 */ X8(op_cmp_32_di),
	/* BEB0 */ X8(op_cmp_32_ix),
	/* BEB8 */ op_cmp_32_aw,
	/* BEB9 */ op_cmp_32_al,
	/* BEBA */ op_cmp_32_pcdi,
	/* BEBB */ op_cmp_32_pcix,
	/* BEBC */ op_cmp_32_i,
	/* BEBD */ op_illegal, op_illegal, op_illegal,
	/* BEC0 */ X8(op_cmpa_16_d),
	/* BEC8 */ X8(op_cmpa_16_a),
	/* BED0 */ X8(op_cmpa_16_ai),
	/* BED8 */ X8(op_cmpa_16_pi),
	/* BEE0 */ X8(op_cmpa_16_pd),
	/* BEE8 */ X8(op_cmpa_16_di),
	/* BEF0 */ X8(op_cmpa_16_ix),
	/* BEF8 */ op_cmpa_16_aw,
	/* BEF9 */ op_cmpa_16_al,
	/* BEFA */ op_cmpa_16_pcdi,
	/* BEFB */ op_cmpa_16_pcix,
	/* BEFC */ op_cmpa_16_i,
	/* BEFD */ op_illegal, op_illegal, op_illegal,
	/* BF00 */ X8(op_eor_8_d),
	/* BF08 */ X7(op_cmpm_8_ax7),
	/* BF0F */ op_cmpm_8_axy7,
	/* BF10 */ X8(op_eor_8_ai),
	/* BF18 */ X7(op_eor_8_pi),
	/* BF1F */ op_eor_8_pi7,
	/* BF20 */ X7(op_eor_8_pd),
	/* BF27 */ op_eor_8_pd7,
	/* BF28 */ X8(op_eor_8_di),
	/* BF30 */ X8(op_eor_8_ix),
	/* BF38 */ op_eor_8_aw,
	/* BF39 */ op_eor_8_al,
	/* BF3A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* BF40 */ X8(op_eor_16_d),
	/* BF48 */ X8(op_cmpm_16),
	/* BF50 */ X8(op_eor_16_ai),
	/* BF58 */ X8(op_eor_16_pi),
	/* BF60 */ X8(op_eor_16_pd),
	/* BF68 */ X8(op_eor_16_di),
	/* BF70 */ X8(op_eor_16_ix),
	/* BF78 */ op_eor_16_aw,
	/* BF79 */ op_eor_16_al,
	/* BF7A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* BF80 */ X8(op_eor_32_d),
	/* BF88 */ X8(op_cmpm_32),
	/* BF90 */ X8(op_eor_32_ai),
	/* BF98 */ X8(op_eor_32_pi),
	/* BFA0 */ X8(op_eor_32_pd),
	/* BFA8 */ X8(op_eor_32_di),
	/* BFB0 */ X8(op_eor_32_ix),
	/* BFB8 */ op_eor_32_aw,
	/* BFB9 */ op_eor_32_al,
	/* BFBA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* BFC0 */ X8(op_cmpa_32_d),
	/* BFC8 */ X8(op_cmpa_32_a),
	/* BFD0 */ X8(op_cmpa_32_ai),
	/* BFD8 */ X8(op_cmpa_32_pi),
	/* BFE0 */ X8(op_cmpa_32_pd),
	/* BFE8 */ X8(op_cmpa_32_di),
	/* BFF0 */ X8(op_cmpa_32_ix),
	/* BFF8 */ op_cmpa_32_aw,
	/* BFF9 */ op_cmpa_32_al,
	/* BFFA */ op_cmpa_32_pcdi,
	/* BFFB */ op_cmpa_32_pcix,
	/* BFFC */ op_cmpa_32_i,
	/* BFFD */ op_illegal, op_illegal, op_illegal,
	/* C000 */ X8(op_and_8_er_d),
	/* C008 */ X8(op_illegal),
	/* C010 */ X8(op_and_8_er_ai),
	/* C018 */ X7(op_and_8_er_pi),
	/* C01F */ op_and_8_er_pi7,
	/* C020 */ X7(op_and_8_er_pd),
	/* C027 */ op_and_8_er_pd7,
	/* C028 */ X8(op_and_8_er_di),
	/* C030 */ X8(op_and_8_er_ix),
	/* C038 */ op_and_8_er_aw,
	/* C039 */ op_and_8_er_al,
	/* C03A */ op_and_8_er_pcdi,
	/* C03B */ op_and_8_er_pcix,
	/* C03C */ op_and_8_er_i,
	/* C03D */ op_illegal, op_illegal, op_illegal,
	/* C040 */ X8(op_and_16_er_d),
	/* C048 */ X8(op_illegal),
	/* C050 */ X8(op_and_16_er_ai),
	/* C058 */ X8(op_and_16_er_pi),
	/* C060 */ X8(op_and_16_er_pd),
	/* C068 */ X8(op_and_16_er_di),
	/* C070 */ X8(op_and_16_er_ix),
	/* C078 */ op_and_16_er_aw,
	/* C079 */ op_and_16_er_al,
	/* C07A */ op_and_16_er_pcdi,
	/* C07B */ op_and_16_er_pcix,
	/* C07C */ op_and_16_er_i,
	/* C07D */ op_illegal, op_illegal, op_illegal,
	/* C080 */ X8(op_and_32_er_d),
	/* C088 */ X8(op_illegal),
	/* C090 */ X8(op_and_32_er_ai),
	/* C098 */ X8(op_and_32_er_pi),
	/* C0A0 */ X8(op_and_32_er_pd),
	/* C0A8 */ X8(op_and_32_er_di),
	/* C0B0 */ X8(op_and_32_er_ix),
	/* C0B8 */ op_and_32_er_aw,
	/* C0B9 */ op_and_32_er_al,
	/* C0BA */ op_and_32_er_pcdi,
	/* C0BB */ op_and_32_er_pcix,
	/* C0BC */ op_and_32_er_i,
	/* C0BD */ op_illegal, op_illegal, op_illegal,
	/* C0C0 */ X8(op_mulu_16_d),
	/* C0C8 */ X8(op_illegal),
	/* C0D0 */ X8(op_mulu_16_ai),
	/* C0D8 */ X8(op_mulu_16_pi),
	/* C0E0 */ X8(op_mulu_16_pd),
	/* C0E8 */ X8(op_mulu_16_di),
	/* C0F0 */ X8(op_mulu_16_ix),
	/* C0F8 */ op_mulu_16_aw,
	/* C0F9 */ op_mulu_16_al,
	/* C0FA */ op_mulu_16_pcdi,
	/* C0FB */ op_mulu_16_pcix,
	/* C0FC */ op_mulu_16_i,
	/* C0FD */ op_illegal, op_illegal, op_illegal,
	/* C100 */ X8(op_abcd_8_rr),
	/* C108 */ X7(op_abcd_8_mm),
	/* C10F */ op_abcd_8_mm_ay7,
	/* C110 */ X8(op_and_8_re_ai),
	/* C118 */ X7(op_and_8_re_pi),
	/* C11F */ op_and_8_re_pi7,
	/* C120 */ X7(op_and_8_re_pd),
	/* C127 */ op_and_8_re_pd7,
	/* C128 */ X8(op_and_8_re_di),
	/* C130 */ X8(op_and_8_re_ix),
	/* C138 */ op_and_8_re_aw,
	/* C139 */ op_and_8_re_al,
	/* C13A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* C140 */ X8(op_exg_32_dd),
	/* C148 */ X8(op_exg_32_aa),
	/* C150 */ X8(op_and_16_re_ai),
	/* C158 */ X8(op_and_16_re_pi),
	/* C160 */ X8(op_and_16_re_pd),
	/* C168 */ X8(op_and_16_re_di),
	/* C170 */ X8(op_and_16_re_ix),
	/* C178 */ op_and_16_re_aw,
	/* C179 */ op_and_16_re_al,
	/* C17A */ X8(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* C188 */ X8(op_exg_32_da),
	/* C190 */ X8(op_and_32_re_ai),
	/* C198 */ X8(op_and_32_re_pi),
	/* C1A0 */ X8(op_and_32_re_pd),
	/* C1A8 */ X8(op_and_32_re_di),
	/* C1B0 */ X8(op_and_32_re_ix),
	/* C1B8 */ op_and_32_re_aw,
	/* C1B9 */ op_and_32_re_al,
	/* C1BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* C1C0 */ X8(op_muls_16_d),
	/* C1C8 */ X8(op_illegal),
	/* C1D0 */ X8(op_muls_16_ai),
	/* C1D8 */ X8(op_muls_16_pi),
	/* C1E0 */ X8(op_muls_16_pd),
	/* C1E8 */ X8(op_muls_16_di),
	/* C1F0 */ X8(op_muls_16_ix),
	/* C1F8 */ op_muls_16_aw,
	/* C1F9 */ op_muls_16_al,
	/* C1FA */ op_muls_16_pcdi,
	/* C1FB */ op_muls_16_pcix,
	/* C1FC */ op_muls_16_i,
	/* C1FD */ op_illegal, op_illegal, op_illegal,
	/* C200 */ X8(op_and_8_er_d),
	/* C208 */ X8(op_illegal),
	/* C210 */ X8(op_and_8_er_ai),
	/* C218 */ X7(op_and_8_er_pi),
	/* C21F */ op_and_8_er_pi7,
	/* C220 */ X7(op_and_8_er_pd),
	/* C227 */ op_and_8_er_pd7,
	/* C228 */ X8(op_and_8_er_di),
	/* C230 */ X8(op_and_8_er_ix),
	/* C238 */ op_and_8_er_aw,
	/* C239 */ op_and_8_er_al,
	/* C23A */ op_and_8_er_pcdi,
	/* C23B */ op_and_8_er_pcix,
	/* C23C */ op_and_8_er_i,
	/* C23D */ op_illegal, op_illegal, op_illegal,
	/* C240 */ X8(op_and_16_er_d),
	/* C248 */ X8(op_illegal),
	/* C250 */ X8(op_and_16_er_ai),
	/* C258 */ X8(op_and_16_er_pi),
	/* C260 */ X8(op_and_16_er_pd),
	/* C268 */ X8(op_and_16_er_di),
	/* C270 */ X8(op_and_16_er_ix),
	/* C278 */ op_and_16_er_aw,
	/* C279 */ op_and_16_er_al,
	/* C27A */ op_and_16_er_pcdi,
	/* C27B */ op_and_16_er_pcix,
	/* C27C */ op_and_16_er_i,
	/* C27D */ op_illegal, op_illegal, op_illegal,
	/* C280 */ X8(op_and_32_er_d),
	/* C288 */ X8(op_illegal),
	/* C290 */ X8(op_and_32_er_ai),
	/* C298 */ X8(op_and_32_er_pi),
	/* C2A0 */ X8(op_and_32_er_pd),
	/* C2A8 */ X8(op_and_32_er_di),
	/* C2B0 */ X8(op_and_32_er_ix),
	/* C2B8 */ op_and_32_er_aw,
	/* C2B9 */ op_and_32_er_al,
	/* C2BA */ op_and_32_er_pcdi,
	/* C2BB */ op_and_32_er_pcix,
	/* C2BC */ op_and_32_er_i,
	/* C2BD */ op_illegal, op_illegal, op_illegal,
	/* C2C0 */ X8(op_mulu_16_d),
	/* C2C8 */ X8(op_illegal),
	/* C2D0 */ X8(op_mulu_16_ai),
	/* C2D8 */ X8(op_mulu_16_pi),
	/* C2E0 */ X8(op_mulu_16_pd),
	/* C2E8 */ X8(op_mulu_16_di),
	/* C2F0 */ X8(op_mulu_16_ix),
	/* C2F8 */ op_mulu_16_aw,
	/* C2F9 */ op_mulu_16_al,
	/* C2FA */ op_mulu_16_pcdi,
	/* C2FB */ op_mulu_16_pcix,
	/* C2FC */ op_mulu_16_i,
	/* C2FD */ op_illegal, op_illegal, op_illegal,
	/* C300 */ X8(op_abcd_8_rr),
	/* C308 */ X7(op_abcd_8_mm),
	/* C30F */ op_abcd_8_mm_ay7,
	/* C310 */ X8(op_and_8_re_ai),
	/* C318 */ X7(op_and_8_re_pi),
	/* C31F */ op_and_8_re_pi7,
	/* C320 */ X7(op_and_8_re_pd),
	/* C327 */ op_and_8_re_pd7,
	/* C328 */ X8(op_and_8_re_di),
	/* C330 */ X8(op_and_8_re_ix),
	/* C338 */ op_and_8_re_aw,
	/* C339 */ op_and_8_re_al,
	/* C33A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* C340 */ X8(op_exg_32_dd),
	/* C348 */ X8(op_exg_32_aa),
	/* C350 */ X8(op_and_16_re_ai),
	/* C358 */ X8(op_and_16_re_pi),
	/* C360 */ X8(op_and_16_re_pd),
	/* C368 */ X8(op_and_16_re_di),
	/* C370 */ X8(op_and_16_re_ix),
	/* C378 */ op_and_16_re_aw,
	/* C379 */ op_and_16_re_al,
	/* C37A */ X8(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* C388 */ X8(op_exg_32_da),
	/* C390 */ X8(op_and_32_re_ai),
	/* C398 */ X8(op_and_32_re_pi),
	/* C3A0 */ X8(op_and_32_re_pd),
	/* C3A8 */ X8(op_and_32_re_di),
	/* C3B0 */ X8(op_and_32_re_ix),
	/* C3B8 */ op_and_32_re_aw,
	/* C3B9 */ op_and_32_re_al,
	/* C3BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* C3C0 */ X8(op_muls_16_d),
	/* C3C8 */ X8(op_illegal),
	/* C3D0 */ X8(op_muls_16_ai),
	/* C3D8 */ X8(op_muls_16_pi),
	/* C3E0 */ X8(op_muls_16_pd),
	/* C3E8 */ X8(op_muls_16_di),
	/* C3F0 */ X8(op_muls_16_ix),
	/* C3F8 */ op_muls_16_aw,
	/* C3F9 */ op_muls_16_al,
	/* C3FA */ op_muls_16_pcdi,
	/* C3FB */ op_muls_16_pcix,
	/* C3FC */ op_muls_16_i,
	/* C3FD */ op_illegal, op_illegal, op_illegal,
	/* C400 */ X8(op_and_8_er_d),
	/* C408 */ X8(op_illegal),
	/* C410 */ X8(op_and_8_er_ai),
	/* C418 */ X7(op_and_8_er_pi),
	/* C41F */ op_and_8_er_pi7,
	/* C420 */ X7(op_and_8_er_pd),
	/* C427 */ op_and_8_er_pd7,
	/* C428 */ X8(op_and_8_er_di),
	/* C430 */ X8(op_and_8_er_ix),
	/* C438 */ op_and_8_er_aw,
	/* C439 */ op_and_8_er_al,
	/* C43A */ op_and_8_er_pcdi,
	/* C43B */ op_and_8_er_pcix,
	/* C43C */ op_and_8_er_i,
	/* C43D */ op_illegal, op_illegal, op_illegal,
	/* C440 */ X8(op_and_16_er_d),
	/* C448 */ X8(op_illegal),
	/* C450 */ X8(op_and_16_er_ai),
	/* C458 */ X8(op_and_16_er_pi),
	/* C460 */ X8(op_and_16_er_pd),
	/* C468 */ X8(op_and_16_er_di),
	/* C470 */ X8(op_and_16_er_ix),
	/* C478 */ op_and_16_er_aw,
	/* C479 */ op_and_16_er_al,
	/* C47A */ op_and_16_er_pcdi,
	/* C47B */ op_and_16_er_pcix,
	/* C47C */ op_and_16_er_i,
	/* C47D */ op_illegal, op_illegal, op_illegal,
	/* C480 */ X8(op_and_32_er_d),
	/* C488 */ X8(op_illegal),
	/* C490 */ X8(op_and_32_er_ai),
	/* C498 */ X8(op_and_32_er_pi),
	/* C4A0 */ X8(op_and_32_er_pd),
	/* C4A8 */ X8(op_and_32_er_di),
	/* C4B0 */ X8(op_and_32_er_ix),
	/* C4B8 */ op_and_32_er_aw,
	/* C4B9 */ op_and_32_er_al,
	/* C4BA */ op_and_32_er_pcdi,
	/* C4BB */ op_and_32_er_pcix,
	/* C4BC */ op_and_32_er_i,
	/* C4BD */ op_illegal, op_illegal, op_illegal,
	/* C4C0 */ X8(op_mulu_16_d),
	/* C4C8 */ X8(op_illegal),
	/* C4D0 */ X8(op_mulu_16_ai),
	/* C4D8 */ X8(op_mulu_16_pi),
	/* C4E0 */ X8(op_mulu_16_pd),
	/* C4E8 */ X8(op_mulu_16_di),
	/* C4F0 */ X8(op_mulu_16_ix),
	/* C4F8 */ op_mulu_16_aw,
	/* C4F9 */ op_mulu_16_al,
	/* C4FA */ op_mulu_16_pcdi,
	/* C4FB */ op_mulu_16_pcix,
	/* C4FC */ op_mulu_16_i,
	/* C4FD */ op_illegal, op_illegal, op_illegal,
	/* C500 */ X8(op_abcd_8_rr),
	/* C508 */ X7(op_abcd_8_mm),
	/* C50F */ op_abcd_8_mm_ay7,
	/* C510 */ X8(op_and_8_re_ai),
	/* C518 */ X7(op_and_8_re_pi),
	/* C51F */ op_and_8_re_pi7,
	/* C520 */ X7(op_and_8_re_pd),
	/* C527 */ op_and_8_re_pd7,
	/* C528 */ X8(op_and_8_re_di),
	/* C530 */ X8(op_and_8_re_ix),
	/* C538 */ op_and_8_re_aw,
	/* C539 */ op_and_8_re_al,
	/* C53A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* C540 */ X8(op_exg_32_dd),
	/* C548 */ X8(op_exg_32_aa),
	/* C550 */ X8(op_and_16_re_ai),
	/* C558 */ X8(op_and_16_re_pi),
	/* C560 */ X8(op_and_16_re_pd),
	/* C568 */ X8(op_and_16_re_di),
	/* C570 */ X8(op_and_16_re_ix),
	/* C578 */ op_and_16_re_aw,
	/* C579 */ op_and_16_re_al,
	/* C57A */ X8(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* C588 */ X8(op_exg_32_da),
	/* C590 */ X8(op_and_32_re_ai),
	/* C598 */ X8(op_and_32_re_pi),
	/* C5A0 */ X8(op_and_32_re_pd),
	/* C5A8 */ X8(op_and_32_re_di),
	/* C5B0 */ X8(op_and_32_re_ix),
	/* C5B8 */ op_and_32_re_aw,
	/* C5B9 */ op_and_32_re_al,
	/* C5BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* C5C0 */ X8(op_muls_16_d),
	/* C5C8 */ X8(op_illegal),
	/* C5D0 */ X8(op_muls_16_ai),
	/* C5D8 */ X8(op_muls_16_pi),
	/* C5E0 */ X8(op_muls_16_pd),
	/* C5E8 */ X8(op_muls_16_di),
	/* C5F0 */ X8(op_muls_16_ix),
	/* C5F8 */ op_muls_16_aw,
	/* C5F9 */ op_muls_16_al,
	/* C5FA */ op_muls_16_pcdi,
	/* C5FB */ op_muls_16_pcix,
	/* C5FC */ op_muls_16_i,
	/* C5FD */ op_illegal, op_illegal, op_illegal,
	/* C600 */ X8(op_and_8_er_d),
	/* C608 */ X8(op_illegal),
	/* C610 */ X8(op_and_8_er_ai),
	/* C618 */ X7(op_and_8_er_pi),
	/* C61F */ op_and_8_er_pi7,
	/* C620 */ X7(op_and_8_er_pd),
	/* C627 */ op_and_8_er_pd7,
	/* C628 */ X8(op_and_8_er_di),
	/* C630 */ X8(op_and_8_er_ix),
	/* C638 */ op_and_8_er_aw,
	/* C639 */ op_and_8_er_al,
	/* C63A */ op_and_8_er_pcdi,
	/* C63B */ op_and_8_er_pcix,
	/* C63C */ op_and_8_er_i,
	/* C63D */ op_illegal, op_illegal, op_illegal,
	/* C640 */ X8(op_and_16_er_d),
	/* C648 */ X8(op_illegal),
	/* C650 */ X8(op_and_16_er_ai),
	/* C658 */ X8(op_and_16_er_pi),
	/* C660 */ X8(op_and_16_er_pd),
	/* C668 */ X8(op_and_16_er_di),
	/* C670 */ X8(op_and_16_er_ix),
	/* C678 */ op_and_16_er_aw,
	/* C679 */ op_and_16_er_al,
	/* C67A */ op_and_16_er_pcdi,
	/* C67B */ op_and_16_er_pcix,
	/* C67C */ op_and_16_er_i,
	/* C67D */ op_illegal, op_illegal, op_illegal,
	/* C680 */ X8(op_and_32_er_d),
	/* C688 */ X8(op_illegal),
	/* C690 */ X8(op_and_32_er_ai),
	/* C698 */ X8(op_and_32_er_pi),
	/* C6A0 */ X8(op_and_32_er_pd),
	/* C6A8 */ X8(op_and_32_er_di),
	/* C6B0 */ X8(op_and_32_er_ix),
	/* C6B8 */ op_and_32_er_aw,
	/* C6B9 */ op_and_32_er_al,
	/* C6BA */ op_and_32_er_pcdi,
	/* C6BB */ op_and_32_er_pcix,
	/* C6BC */ op_and_32_er_i,
	/* C6BD */ op_illegal, op_illegal, op_illegal,
	/* C6C0 */ X8(op_mulu_16_d),
	/* C6C8 */ X8(op_illegal),
	/* C6D0 */ X8(op_mulu_16_ai),
	/* C6D8 */ X8(op_mulu_16_pi),
	/* C6E0 */ X8(op_mulu_16_pd),
	/* C6E8 */ X8(op_mulu_16_di),
	/* C6F0 */ X8(op_mulu_16_ix),
	/* C6F8 */ op_mulu_16_aw,
	/* C6F9 */ op_mulu_16_al,
	/* C6FA */ op_mulu_16_pcdi,
	/* C6FB */ op_mulu_16_pcix,
	/* C6FC */ op_mulu_16_i,
	/* C6FD */ op_illegal, op_illegal, op_illegal,
	/* C700 */ X8(op_abcd_8_rr),
	/* C708 */ X7(op_abcd_8_mm),
	/* C70F */ op_abcd_8_mm_ay7,
	/* C710 */ X8(op_and_8_re_ai),
	/* C718 */ X7(op_and_8_re_pi),
	/* C71F */ op_and_8_re_pi7,
	/* C720 */ X7(op_and_8_re_pd),
	/* C727 */ op_and_8_re_pd7,
	/* C728 */ X8(op_and_8_re_di),
	/* C730 */ X8(op_and_8_re_ix),
	/* C738 */ op_and_8_re_aw,
	/* C739 */ op_and_8_re_al,
	/* C73A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* C740 */ X8(op_exg_32_dd),
	/* C748 */ X8(op_exg_32_aa),
	/* C750 */ X8(op_and_16_re_ai),
	/* C758 */ X8(op_and_16_re_pi),
	/* C760 */ X8(op_and_16_re_pd),
	/* C768 */ X8(op_and_16_re_di),
	/* C770 */ X8(op_and_16_re_ix),
	/* C778 */ op_and_16_re_aw,
	/* C779 */ op_and_16_re_al,
	/* C77A */ X8(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* C788 */ X8(op_exg_32_da),
	/* C790 */ X8(op_and_32_re_ai),
	/* C798 */ X8(op_and_32_re_pi),
	/* C7A0 */ X8(op_and_32_re_pd),
	/* C7A8 */ X8(op_and_32_re_di),
	/* C7B0 */ X8(op_and_32_re_ix),
	/* C7B8 */ op_and_32_re_aw,
	/* C7B9 */ op_and_32_re_al,
	/* C7BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* C7C0 */ X8(op_muls_16_d),
	/* C7C8 */ X8(op_illegal),
	/* C7D0 */ X8(op_muls_16_ai),
	/* C7D8 */ X8(op_muls_16_pi),
	/* C7E0 */ X8(op_muls_16_pd),
	/* C7E8 */ X8(op_muls_16_di),
	/* C7F0 */ X8(op_muls_16_ix),
	/* C7F8 */ op_muls_16_aw,
	/* C7F9 */ op_muls_16_al,
	/* C7FA */ op_muls_16_pcdi,
	/* C7FB */ op_muls_16_pcix,
	/* C7FC */ op_muls_16_i,
	/* C7FD */ op_illegal, op_illegal, op_illegal,
	/* C800 */ X8(op_and_8_er_d),
	/* C808 */ X8(op_illegal),
	/* C810 */ X8(op_and_8_er_ai),
	/* C818 */ X7(op_and_8_er_pi),
	/* C81F */ op_and_8_er_pi7,
	/* C820 */ X7(op_and_8_er_pd),
	/* C827 */ op_and_8_er_pd7,
	/* C828 */ X8(op_and_8_er_di),
	/* C830 */ X8(op_and_8_er_ix),
	/* C838 */ op_and_8_er_aw,
	/* C839 */ op_and_8_er_al,
	/* C83A */ op_and_8_er_pcdi,
	/* C83B */ op_and_8_er_pcix,
	/* C83C */ op_and_8_er_i,
	/* C83D */ op_illegal, op_illegal, op_illegal,
	/* C840 */ X8(op_and_16_er_d),
	/* C848 */ X8(op_illegal),
	/* C850 */ X8(op_and_16_er_ai),
	/* C858 */ X8(op_and_16_er_pi),
	/* C860 */ X8(op_and_16_er_pd),
	/* C868 */ X8(op_and_16_er_di),
	/* C870 */ X8(op_and_16_er_ix),
	/* C878 */ op_and_16_er_aw,
	/* C879 */ op_and_16_er_al,
	/* C87A */ op_and_16_er_pcdi,
	/* C87B */ op_and_16_er_pcix,
	/* C87C */ op_and_16_er_i,
	/* C87D */ op_illegal, op_illegal, op_illegal,
	/* C880 */ X8(op_and_32_er_d),
	/* C888 */ X8(op_illegal),
	/* C890 */ X8(op_and_32_er_ai),
	/* C898 */ X8(op_and_32_er_pi),
	/* C8A0 */ X8(op_and_32_er_pd),
	/* C8A8 */ X8(op_and_32_er_di),
	/* C8B0 */ X8(op_and_32_er_ix),
	/* C8B8 */ op_and_32_er_aw,
	/* C8B9 */ op_and_32_er_al,
	/* C8BA */ op_and_32_er_pcdi,
	/* C8BB */ op_and_32_er_pcix,
	/* C8BC */ op_and_32_er_i,
	/* C8BD */ op_illegal, op_illegal, op_illegal,
	/* C8C0 */ X8(op_mulu_16_d),
	/* C8C8 */ X8(op_illegal),
	/* C8D0 */ X8(op_mulu_16_ai),
	/* C8D8 */ X8(op_mulu_16_pi),
	/* C8E0 */ X8(op_mulu_16_pd),
	/* C8E8 */ X8(op_mulu_16_di),
	/* C8F0 */ X8(op_mulu_16_ix),
	/* C8F8 */ op_mulu_16_aw,
	/* C8F9 */ op_mulu_16_al,
	/* C8FA */ op_mulu_16_pcdi,
	/* C8FB */ op_mulu_16_pcix,
	/* C8FC */ op_mulu_16_i,
	/* C8FD */ op_illegal, op_illegal, op_illegal,
	/* C900 */ X8(op_abcd_8_rr),
	/* C908 */ X7(op_abcd_8_mm),
	/* C90F */ op_abcd_8_mm_ay7,
	/* C910 */ X8(op_and_8_re_ai),
	/* C918 */ X7(op_and_8_re_pi),
	/* C91F */ op_and_8_re_pi7,
	/* C920 */ X7(op_and_8_re_pd),
	/* C927 */ op_and_8_re_pd7,
	/* C928 */ X8(op_and_8_re_di),
	/* C930 */ X8(op_and_8_re_ix),
	/* C938 */ op_and_8_re_aw,
	/* C939 */ op_and_8_re_al,
	/* C93A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* C940 */ X8(op_exg_32_dd),
	/* C948 */ X8(op_exg_32_aa),
	/* C950 */ X8(op_and_16_re_ai),
	/* C958 */ X8(op_and_16_re_pi),
	/* C960 */ X8(op_and_16_re_pd),
	/* C968 */ X8(op_and_16_re_di),
	/* C970 */ X8(op_and_16_re_ix),
	/* C978 */ op_and_16_re_aw,
	/* C979 */ op_and_16_re_al,
	/* C97A */ X8(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* C988 */ X8(op_exg_32_da),
	/* C990 */ X8(op_and_32_re_ai),
	/* C998 */ X8(op_and_32_re_pi),
	/* C9A0 */ X8(op_and_32_re_pd),
	/* C9A8 */ X8(op_and_32_re_di),
	/* C9B0 */ X8(op_and_32_re_ix),
	/* C9B8 */ op_and_32_re_aw,
	/* C9B9 */ op_and_32_re_al,
	/* C9BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* C9C0 */ X8(op_muls_16_d),
	/* C9C8 */ X8(op_illegal),
	/* C9D0 */ X8(op_muls_16_ai),
	/* C9D8 */ X8(op_muls_16_pi),
	/* C9E0 */ X8(op_muls_16_pd),
	/* C9E8 */ X8(op_muls_16_di),
	/* C9F0 */ X8(op_muls_16_ix),
	/* C9F8 */ op_muls_16_aw,
	/* C9F9 */ op_muls_16_al,
	/* C9FA */ op_muls_16_pcdi,
	/* C9FB */ op_muls_16_pcix,
	/* C9FC */ op_muls_16_i,
	/* C9FD */ op_illegal, op_illegal, op_illegal,
	/* CA00 */ X8(op_and_8_er_d),
	/* CA08 */ X8(op_illegal),
	/* CA10 */ X8(op_and_8_er_ai),
	/* CA18 */ X7(op_and_8_er_pi),
	/* CA1F */ op_and_8_er_pi7,
	/* CA20 */ X7(op_and_8_er_pd),
	/* CA27 */ op_and_8_er_pd7,
	/* CA28 */ X8(op_and_8_er_di),
	/* CA30 */ X8(op_and_8_er_ix),
	/* CA38 */ op_and_8_er_aw,
	/* CA39 */ op_and_8_er_al,
	/* CA3A */ op_and_8_er_pcdi,
	/* CA3B */ op_and_8_er_pcix,
	/* CA3C */ op_and_8_er_i,
	/* CA3D */ op_illegal, op_illegal, op_illegal,
	/* CA40 */ X8(op_and_16_er_d),
	/* CA48 */ X8(op_illegal),
	/* CA50 */ X8(op_and_16_er_ai),
	/* CA58 */ X8(op_and_16_er_pi),
	/* CA60 */ X8(op_and_16_er_pd),
	/* CA68 */ X8(op_and_16_er_di),
	/* CA70 */ X8(op_and_16_er_ix),
	/* CA78 */ op_and_16_er_aw,
	/* CA79 */ op_and_16_er_al,
	/* CA7A */ op_and_16_er_pcdi,
	/* CA7B */ op_and_16_er_pcix,
	/* CA7C */ op_and_16_er_i,
	/* CA7D */ op_illegal, op_illegal, op_illegal,
	/* CA80 */ X8(op_and_32_er_d),
	/* CA88 */ X8(op_illegal),
	/* CA90 */ X8(op_and_32_er_ai),
	/* CA98 */ X8(op_and_32_er_pi),
	/* CAA0 */ X8(op_and_32_er_pd),
	/* CAA8 */ X8(op_and_32_er_di),
	/* CAB0 */ X8(op_and_32_er_ix),
	/* CAB8 */ op_and_32_er_aw,
	/* CAB9 */ op_and_32_er_al,
	/* CABA */ op_and_32_er_pcdi,
	/* CABB */ op_and_32_er_pcix,
	/* CABC */ op_and_32_er_i,
	/* CABD */ op_illegal, op_illegal, op_illegal,
	/* CAC0 */ X8(op_mulu_16_d),
	/* CAC8 */ X8(op_illegal),
	/* CAD0 */ X8(op_mulu_16_ai),
	/* CAD8 */ X8(op_mulu_16_pi),
	/* CAE0 */ X8(op_mulu_16_pd),
	/* CAE8 */ X8(op_mulu_16_di),
	/* CAF0 */ X8(op_mulu_16_ix),
	/* CAF8 */ op_mulu_16_aw,
	/* CAF9 */ op_mulu_16_al,
	/* CAFA */ op_mulu_16_pcdi,
	/* CAFB */ op_mulu_16_pcix,
	/* CAFC */ op_mulu_16_i,
	/* CAFD */ op_illegal, op_illegal, op_illegal,
	/* CB00 */ X8(op_abcd_8_rr),
	/* CB08 */ X7(op_abcd_8_mm),
	/* CB0F */ op_abcd_8_mm_ay7,
	/* CB10 */ X8(op_and_8_re_ai),
	/* CB18 */ X7(op_and_8_re_pi),
	/* CB1F */ op_and_8_re_pi7,
	/* CB20 */ X7(op_and_8_re_pd),
	/* CB27 */ op_and_8_re_pd7,
	/* CB28 */ X8(op_and_8_re_di),
	/* CB30 */ X8(op_and_8_re_ix),
	/* CB38 */ op_and_8_re_aw,
	/* CB39 */ op_and_8_re_al,
	/* CB3A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* CB40 */ X8(op_exg_32_dd),
	/* CB48 */ X8(op_exg_32_aa),
	/* CB50 */ X8(op_and_16_re_ai),
	/* CB58 */ X8(op_and_16_re_pi),
	/* CB60 */ X8(op_and_16_re_pd),
	/* CB68 */ X8(op_and_16_re_di),
	/* CB70 */ X8(op_and_16_re_ix),
	/* CB78 */ op_and_16_re_aw,
	/* CB79 */ op_and_16_re_al,
	/* CB7A */ X8(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* CB88 */ X8(op_exg_32_da),
	/* CB90 */ X8(op_and_32_re_ai),
	/* CB98 */ X8(op_and_32_re_pi),
	/* CBA0 */ X8(op_and_32_re_pd),
	/* CBA8 */ X8(op_and_32_re_di),
	/* CBB0 */ X8(op_and_32_re_ix),
	/* CBB8 */ op_and_32_re_aw,
	/* CBB9 */ op_and_32_re_al,
	/* CBBA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* CBC0 */ X8(op_muls_16_d),
	/* CBC8 */ X8(op_illegal),
	/* CBD0 */ X8(op_muls_16_ai),
	/* CBD8 */ X8(op_muls_16_pi),
	/* CBE0 */ X8(op_muls_16_pd),
	/* CBE8 */ X8(op_muls_16_di),
	/* CBF0 */ X8(op_muls_16_ix),
	/* CBF8 */ op_muls_16_aw,
	/* CBF9 */ op_muls_16_al,
	/* CBFA */ op_muls_16_pcdi,
	/* CBFB */ op_muls_16_pcix,
	/* CBFC */ op_muls_16_i,
	/* CBFD */ op_illegal, op_illegal, op_illegal,
	/* CC00 */ X8(op_and_8_er_d),
	/* CC08 */ X8(op_illegal),
	/* CC10 */ X8(op_and_8_er_ai),
	/* CC18 */ X7(op_and_8_er_pi),
	/* CC1F */ op_and_8_er_pi7,
	/* CC20 */ X7(op_and_8_er_pd),
	/* CC27 */ op_and_8_er_pd7,
	/* CC28 */ X8(op_and_8_er_di),
	/* CC30 */ X8(op_and_8_er_ix),
	/* CC38 */ op_and_8_er_aw,
	/* CC39 */ op_and_8_er_al,
	/* CC3A */ op_and_8_er_pcdi,
	/* CC3B */ op_and_8_er_pcix,
	/* CC3C */ op_and_8_er_i,
	/* CC3D */ op_illegal, op_illegal, op_illegal,
	/* CC40 */ X8(op_and_16_er_d),
	/* CC48 */ X8(op_illegal),
	/* CC50 */ X8(op_and_16_er_ai),
	/* CC58 */ X8(op_and_16_er_pi),
	/* CC60 */ X8(op_and_16_er_pd),
	/* CC68 */ X8(op_and_16_er_di),
	/* CC70 */ X8(op_and_16_er_ix),
	/* CC78 */ op_and_16_er_aw,
	/* CC79 */ op_and_16_er_al,
	/* CC7A */ op_and_16_er_pcdi,
	/* CC7B */ op_and_16_er_pcix,
	/* CC7C */ op_and_16_er_i,
	/* CC7D */ op_illegal, op_illegal, op_illegal,
	/* CC80 */ X8(op_and_32_er_d),
	/* CC88 */ X8(op_illegal),
	/* CC90 */ X8(op_and_32_er_ai),
	/* CC98 */ X8(op_and_32_er_pi),
	/* CCA0 */ X8(op_and_32_er_pd),
	/* CCA8 */ X8(op_and_32_er_di),
	/* CCB0 */ X8(op_and_32_er_ix),
	/* CCB8 */ op_and_32_er_aw,
	/* CCB9 */ op_and_32_er_al,
	/* CCBA */ op_and_32_er_pcdi,
	/* CCBB */ op_and_32_er_pcix,
	/* CCBC */ op_and_32_er_i,
	/* CCBD */ op_illegal, op_illegal, op_illegal,
	/* CCC0 */ X8(op_mulu_16_d),
	/* CCC8 */ X8(op_illegal),
	/* CCD0 */ X8(op_mulu_16_ai),
	/* CCD8 */ X8(op_mulu_16_pi),
	/* CCE0 */ X8(op_mulu_16_pd),
	/* CCE8 */ X8(op_mulu_16_di),
	/* CCF0 */ X8(op_mulu_16_ix),
	/* CCF8 */ op_mulu_16_aw,
	/* CCF9 */ op_mulu_16_al,
	/* CCFA */ op_mulu_16_pcdi,
	/* CCFB */ op_mulu_16_pcix,
	/* CCFC */ op_mulu_16_i,
	/* CCFD */ op_illegal, op_illegal, op_illegal,
	/* CD00 */ X8(op_abcd_8_rr),
	/* CD08 */ X7(op_abcd_8_mm),
	/* CD0F */ op_abcd_8_mm_ay7,
	/* CD10 */ X8(op_and_8_re_ai),
	/* CD18 */ X7(op_and_8_re_pi),
	/* CD1F */ op_and_8_re_pi7,
	/* CD20 */ X7(op_and_8_re_pd),
	/* CD27 */ op_and_8_re_pd7,
	/* CD28 */ X8(op_and_8_re_di),
	/* CD30 */ X8(op_and_8_re_ix),
	/* CD38 */ op_and_8_re_aw,
	/* CD39 */ op_and_8_re_al,
	/* CD3A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* CD40 */ X8(op_exg_32_dd),
	/* CD48 */ X8(op_exg_32_aa),
	/* CD50 */ X8(op_and_16_re_ai),
	/* CD58 */ X8(op_and_16_re_pi),
	/* CD60 */ X8(op_and_16_re_pd),
	/* CD68 */ X8(op_and_16_re_di),
	/* CD70 */ X8(op_and_16_re_ix),
	/* CD78 */ op_and_16_re_aw,
	/* CD79 */ op_and_16_re_al,
	/* CD7A */ X8(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* CD88 */ X8(op_exg_32_da),
	/* CD90 */ X8(op_and_32_re_ai),
	/* CD98 */ X8(op_and_32_re_pi),
	/* CDA0 */ X8(op_and_32_re_pd),
	/* CDA8 */ X8(op_and_32_re_di),
	/* CDB0 */ X8(op_and_32_re_ix),
	/* CDB8 */ op_and_32_re_aw,
	/* CDB9 */ op_and_32_re_al,
	/* CDBA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* CDC0 */ X8(op_muls_16_d),
	/* CDC8 */ X8(op_illegal),
	/* CDD0 */ X8(op_muls_16_ai),
	/* CDD8 */ X8(op_muls_16_pi),
	/* CDE0 */ X8(op_muls_16_pd),
	/* CDE8 */ X8(op_muls_16_di),
	/* CDF0 */ X8(op_muls_16_ix),
	/* CDF8 */ op_muls_16_aw,
	/* CDF9 */ op_muls_16_al,
	/* CDFA */ op_muls_16_pcdi,
	/* CDFB */ op_muls_16_pcix,
	/* CDFC */ op_muls_16_i,
	/* CDFD */ op_illegal, op_illegal, op_illegal,
	/* CE00 */ X8(op_and_8_er_d),
	/* CE08 */ X8(op_illegal),
	/* CE10 */ X8(op_and_8_er_ai),
	/* CE18 */ X7(op_and_8_er_pi),
	/* CE1F */ op_and_8_er_pi7,
	/* CE20 */ X7(op_and_8_er_pd),
	/* CE27 */ op_and_8_er_pd7,
	/* CE28 */ X8(op_and_8_er_di),
	/* CE30 */ X8(op_and_8_er_ix),
	/* CE38 */ op_and_8_er_aw,
	/* CE39 */ op_and_8_er_al,
	/* CE3A */ op_and_8_er_pcdi,
	/* CE3B */ op_and_8_er_pcix,
	/* CE3C */ op_and_8_er_i,
	/* CE3D */ op_illegal, op_illegal, op_illegal,
	/* CE40 */ X8(op_and_16_er_d),
	/* CE48 */ X8(op_illegal),
	/* CE50 */ X8(op_and_16_er_ai),
	/* CE58 */ X8(op_and_16_er_pi),
	/* CE60 */ X8(op_and_16_er_pd),
	/* CE68 */ X8(op_and_16_er_di),
	/* CE70 */ X8(op_and_16_er_ix),
	/* CE78 */ op_and_16_er_aw,
	/* CE79 */ op_and_16_er_al,
	/* CE7A */ op_and_16_er_pcdi,
	/* CE7B */ op_and_16_er_pcix,
	/* CE7C */ op_and_16_er_i,
	/* CE7D */ op_illegal, op_illegal, op_illegal,
	/* CE80 */ X8(op_and_32_er_d),
	/* CE88 */ X8(op_illegal),
	/* CE90 */ X8(op_and_32_er_ai),
	/* CE98 */ X8(op_and_32_er_pi),
	/* CEA0 */ X8(op_and_32_er_pd),
	/* CEA8 */ X8(op_and_32_er_di),
	/* CEB0 */ X8(op_and_32_er_ix),
	/* CEB8 */ op_and_32_er_aw,
	/* CEB9 */ op_and_32_er_al,
	/* CEBA */ op_and_32_er_pcdi,
	/* CEBB */ op_and_32_er_pcix,
	/* CEBC */ op_and_32_er_i,
	/* CEBD */ op_illegal, op_illegal, op_illegal,
	/* CEC0 */ X8(op_mulu_16_d),
	/* CEC8 */ X8(op_illegal),
	/* CED0 */ X8(op_mulu_16_ai),
	/* CED8 */ X8(op_mulu_16_pi),
	/* CEE0 */ X8(op_mulu_16_pd),
	/* CEE8 */ X8(op_mulu_16_di),
	/* CEF0 */ X8(op_mulu_16_ix),
	/* CEF8 */ op_mulu_16_aw,
	/* CEF9 */ op_mulu_16_al,
	/* CEFA */ op_mulu_16_pcdi,
	/* CEFB */ op_mulu_16_pcix,
	/* CEFC */ op_mulu_16_i,
	/* CEFD */ op_illegal, op_illegal, op_illegal,
	/* CF00 */ X8(op_abcd_8_rr),
	/* CF08 */ X7(op_abcd_8_mm_ax7),
	/* CF0F */ op_abcd_8_mm_axy7,
	/* CF10 */ X8(op_and_8_re_ai),
	/* CF18 */ X7(op_and_8_re_pi),
	/* CF1F */ op_and_8_re_pi7,
	/* CF20 */ X7(op_and_8_re_pd),
	/* CF27 */ op_and_8_re_pd7,
	/* CF28 */ X8(op_and_8_re_di),
	/* CF30 */ X8(op_and_8_re_ix),
	/* CF38 */ op_and_8_re_aw,
	/* CF39 */ op_and_8_re_al,
	/* CF3A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* CF40 */ X8(op_exg_32_dd),
	/* CF48 */ X8(op_exg_32_aa),
	/* CF50 */ X8(op_and_16_re_ai),
	/* CF58 */ X8(op_and_16_re_pi),
	/* CF60 */ X8(op_and_16_re_pd),
	/* CF68 */ X8(op_and_16_re_di),
	/* CF70 */ X8(op_and_16_re_ix),
	/* CF78 */ op_and_16_re_aw,
	/* CF79 */ op_and_16_re_al,
	/* CF7A */ X8(op_illegal), op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* CF88 */ X8(op_exg_32_da),
	/* CF90 */ X8(op_and_32_re_ai),
	/* CF98 */ X8(op_and_32_re_pi),
	/* CFA0 */ X8(op_and_32_re_pd),
	/* CFA8 */ X8(op_and_32_re_di),
	/* CFB0 */ X8(op_and_32_re_ix),
	/* CFB8 */ op_and_32_re_aw,
	/* CFB9 */ op_and_32_re_al,
	/* CFBA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* CFC0 */ X8(op_muls_16_d),
	/* CFC8 */ X8(op_illegal),
	/* CFD0 */ X8(op_muls_16_ai),
	/* CFD8 */ X8(op_muls_16_pi),
	/* CFE0 */ X8(op_muls_16_pd),
	/* CFE8 */ X8(op_muls_16_di),
	/* CFF0 */ X8(op_muls_16_ix),
	/* CFF8 */ op_muls_16_aw,
	/* CFF9 */ op_muls_16_al,
	/* CFFA */ op_muls_16_pcdi,
	/* CFFB */ op_muls_16_pcix,
	/* CFFC */ op_muls_16_i,
	/* CFFD */ op_illegal, op_illegal, op_illegal,
	/* D000 */ X8(op_add_8_er_d),
	/* D008 */ X8(op_illegal),
	/* D010 */ X8(op_add_8_er_ai),
	/* D018 */ X7(op_add_8_er_pi),
	/* D01F */ op_add_8_er_pi7,
	/* D020 */ X7(op_add_8_er_pd),
	/* D027 */ op_add_8_er_pd7,
	/* D028 */ X8(op_add_8_er_di),
	/* D030 */ X8(op_add_8_er_ix),
	/* D038 */ op_add_8_er_aw,
	/* D039 */ op_add_8_er_al,
	/* D03A */ op_add_8_er_pcdi,
	/* D03B */ op_add_8_er_pcix,
	/* D03C */ op_add_8_er_i,
	/* D03D */ op_illegal, op_illegal, op_illegal,
	/* D040 */ X8(op_add_16_er_d),
	/* D048 */ X8(op_add_16_er_a),
	/* D050 */ X8(op_add_16_er_ai),
	/* D058 */ X8(op_add_16_er_pi),
	/* D060 */ X8(op_add_16_er_pd),
	/* D068 */ X8(op_add_16_er_di),
	/* D070 */ X8(op_add_16_er_ix),
	/* D078 */ op_add_16_er_aw,
	/* D079 */ op_add_16_er_al,
	/* D07A */ op_add_16_er_pcdi,
	/* D07B */ op_add_16_er_pcix,
	/* D07C */ op_add_16_er_i,
	/* D07D */ op_illegal, op_illegal, op_illegal,
	/* D080 */ X8(op_add_32_er_d),
	/* D088 */ X8(op_add_32_er_a),
	/* D090 */ X8(op_add_32_er_ai),
	/* D098 */ X8(op_add_32_er_pi),
	/* D0A0 */ X8(op_add_32_er_pd),
	/* D0A8 */ X8(op_add_32_er_di),
	/* D0B0 */ X8(op_add_32_er_ix),
	/* D0B8 */ op_add_32_er_aw,
	/* D0B9 */ op_add_32_er_al,
	/* D0BA */ op_add_32_er_pcdi,
	/* D0BB */ op_add_32_er_pcix,
	/* D0BC */ op_add_32_er_i,
	/* D0BD */ op_illegal, op_illegal, op_illegal,
	/* D0C0 */ X8(op_adda_16_d),
	/* D0C8 */ X8(op_adda_16_a),
	/* D0D0 */ X8(op_adda_16_ai),
	/* D0D8 */ X8(op_adda_16_pi),
	/* D0E0 */ X8(op_adda_16_pd),
	/* D0E8 */ X8(op_adda_16_di),
	/* D0F0 */ X8(op_adda_16_ix),
	/* D0F8 */ op_adda_16_aw,
	/* D0F9 */ op_adda_16_al,
	/* D0FA */ op_adda_16_pcdi,
	/* D0FB */ op_adda_16_pcix,
	/* D0FC */ op_adda_16_i,
	/* D0FD */ op_illegal, op_illegal, op_illegal,
	/* D100 */ X8(op_addx_8_rr),
	/* D108 */ X7(op_addx_8_mm),
	/* D10F */ op_addx_8_mm_ay7,
	/* D110 */ X8(op_add_8_re_ai),
	/* D118 */ X7(op_add_8_re_pi),
	/* D11F */ op_add_8_re_pi7,
	/* D120 */ X7(op_add_8_re_pd),
	/* D127 */ op_add_8_re_pd7,
	/* D128 */ X8(op_add_8_re_di),
	/* D130 */ X8(op_add_8_re_ix),
	/* D138 */ op_add_8_re_aw,
	/* D139 */ op_add_8_re_al,
	/* D13A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* D140 */ X8(op_addx_16_rr),
	/* D148 */ X8(op_addx_16_mm),
	/* D150 */ X8(op_add_16_re_ai),
	/* D158 */ X8(op_add_16_re_pi),
	/* D160 */ X8(op_add_16_re_pd),
	/* D168 */ X8(op_add_16_re_di),
	/* D170 */ X8(op_add_16_re_ix),
	/* D178 */ op_add_16_re_aw,
	/* D179 */ op_add_16_re_al,
	/* D17A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* D180 */ X8(op_addx_32_rr),
	/* D188 */ X8(op_addx_32_mm),
	/* D190 */ X8(op_add_32_re_ai),
	/* D198 */ X8(op_add_32_re_pi),
	/* D1A0 */ X8(op_add_32_re_pd),
	/* D1A8 */ X8(op_add_32_re_di),
	/* D1B0 */ X8(op_add_32_re_ix),
	/* D1B8 */ op_add_32_re_aw,
	/* D1B9 */ op_add_32_re_al,
	/* D1BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* D1C0 */ X8(op_adda_32_d),
	/* D1C8 */ X8(op_adda_32_a),
	/* D1D0 */ X8(op_adda_32_ai),
	/* D1D8 */ X8(op_adda_32_pi),
	/* D1E0 */ X8(op_adda_32_pd),
	/* D1E8 */ X8(op_adda_32_di),
	/* D1F0 */ X8(op_adda_32_ix),
	/* D1F8 */ op_adda_32_aw,
	/* D1F9 */ op_adda_32_al,
	/* D1FA */ op_adda_32_pcdi,
	/* D1FB */ op_adda_32_pcix,
	/* D1FC */ op_adda_32_i,
	/* D1FD */ op_illegal, op_illegal, op_illegal,
	/* D200 */ X8(op_add_8_er_d),
	/* D208 */ X8(op_illegal),
	/* D210 */ X8(op_add_8_er_ai),
	/* D218 */ X7(op_add_8_er_pi),
	/* D21F */ op_add_8_er_pi7,
	/* D220 */ X7(op_add_8_er_pd),
	/* D227 */ op_add_8_er_pd7,
	/* D228 */ X8(op_add_8_er_di),
	/* D230 */ X8(op_add_8_er_ix),
	/* D238 */ op_add_8_er_aw,
	/* D239 */ op_add_8_er_al,
	/* D23A */ op_add_8_er_pcdi,
	/* D23B */ op_add_8_er_pcix,
	/* D23C */ op_add_8_er_i,
	/* D23D */ op_illegal, op_illegal, op_illegal,
	/* D240 */ X8(op_add_16_er_d),
	/* D248 */ X8(op_add_16_er_a),
	/* D250 */ X8(op_add_16_er_ai),
	/* D258 */ X8(op_add_16_er_pi),
	/* D260 */ X8(op_add_16_er_pd),
	/* D268 */ X8(op_add_16_er_di),
	/* D270 */ X8(op_add_16_er_ix),
	/* D278 */ op_add_16_er_aw,
	/* D279 */ op_add_16_er_al,
	/* D27A */ op_add_16_er_pcdi,
	/* D27B */ op_add_16_er_pcix,
	/* D27C */ op_add_16_er_i,
	/* D27D */ op_illegal, op_illegal, op_illegal,
	/* D280 */ X8(op_add_32_er_d),
	/* D288 */ X8(op_add_32_er_a),
	/* D290 */ X8(op_add_32_er_ai),
	/* D298 */ X8(op_add_32_er_pi),
	/* D2A0 */ X8(op_add_32_er_pd),
	/* D2A8 */ X8(op_add_32_er_di),
	/* D2B0 */ X8(op_add_32_er_ix),
	/* D2B8 */ op_add_32_er_aw,
	/* D2B9 */ op_add_32_er_al,
	/* D2BA */ op_add_32_er_pcdi,
	/* D2BB */ op_add_32_er_pcix,
	/* D2BC */ op_add_32_er_i,
	/* D2BD */ op_illegal, op_illegal, op_illegal,
	/* D2C0 */ X8(op_adda_16_d),
	/* D2C8 */ X8(op_adda_16_a),
	/* D2D0 */ X8(op_adda_16_ai),
	/* D2D8 */ X8(op_adda_16_pi),
	/* D2E0 */ X8(op_adda_16_pd),
	/* D2E8 */ X8(op_adda_16_di),
	/* D2F0 */ X8(op_adda_16_ix),
	/* D2F8 */ op_adda_16_aw,
	/* D2F9 */ op_adda_16_al,
	/* D2FA */ op_adda_16_pcdi,
	/* D2FB */ op_adda_16_pcix,
	/* D2FC */ op_adda_16_i,
	/* D2FD */ op_illegal, op_illegal, op_illegal,
	/* D300 */ X8(op_addx_8_rr),
	/* D308 */ X7(op_addx_8_mm),
	/* D30F */ op_addx_8_mm_ay7,
	/* D310 */ X8(op_add_8_re_ai),
	/* D318 */ X7(op_add_8_re_pi),
	/* D31F */ op_add_8_re_pi7,
	/* D320 */ X7(op_add_8_re_pd),
	/* D327 */ op_add_8_re_pd7,
	/* D328 */ X8(op_add_8_re_di),
	/* D330 */ X8(op_add_8_re_ix),
	/* D338 */ op_add_8_re_aw,
	/* D339 */ op_add_8_re_al,
	/* D33A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* D340 */ X8(op_addx_16_rr),
	/* D348 */ X8(op_addx_16_mm),
	/* D350 */ X8(op_add_16_re_ai),
	/* D358 */ X8(op_add_16_re_pi),
	/* D360 */ X8(op_add_16_re_pd),
	/* D368 */ X8(op_add_16_re_di),
	/* D370 */ X8(op_add_16_re_ix),
	/* D378 */ op_add_16_re_aw,
	/* D379 */ op_add_16_re_al,
	/* D37A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* D380 */ X8(op_addx_32_rr),
	/* D388 */ X8(op_addx_32_mm),
	/* D390 */ X8(op_add_32_re_ai),
	/* D398 */ X8(op_add_32_re_pi),
	/* D3A0 */ X8(op_add_32_re_pd),
	/* D3A8 */ X8(op_add_32_re_di),
	/* D3B0 */ X8(op_add_32_re_ix),
	/* D3B8 */ op_add_32_re_aw,
	/* D3B9 */ op_add_32_re_al,
	/* D3BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* D3C0 */ X8(op_adda_32_d),
	/* D3C8 */ X8(op_adda_32_a),
	/* D3D0 */ X8(op_adda_32_ai),
	/* D3D8 */ X8(op_adda_32_pi),
	/* D3E0 */ X8(op_adda_32_pd),
	/* D3E8 */ X8(op_adda_32_di),
	/* D3F0 */ X8(op_adda_32_ix),
	/* D3F8 */ op_adda_32_aw,
	/* D3F9 */ op_adda_32_al,
	/* D3FA */ op_adda_32_pcdi,
	/* D3FB */ op_adda_32_pcix,
	/* D3FC */ op_adda_32_i,
	/* D3FD */ op_illegal, op_illegal, op_illegal,
	/* D400 */ X8(op_add_8_er_d),
	/* D408 */ X8(op_illegal),
	/* D410 */ X8(op_add_8_er_ai),
	/* D418 */ X7(op_add_8_er_pi),
	/* D41F */ op_add_8_er_pi7,
	/* D420 */ X7(op_add_8_er_pd),
	/* D427 */ op_add_8_er_pd7,
	/* D428 */ X8(op_add_8_er_di),
	/* D430 */ X8(op_add_8_er_ix),
	/* D438 */ op_add_8_er_aw,
	/* D439 */ op_add_8_er_al,
	/* D43A */ op_add_8_er_pcdi,
	/* D43B */ op_add_8_er_pcix,
	/* D43C */ op_add_8_er_i,
	/* D43D */ op_illegal, op_illegal, op_illegal,
	/* D440 */ X8(op_add_16_er_d),
	/* D448 */ X8(op_add_16_er_a),
	/* D450 */ X8(op_add_16_er_ai),
	/* D458 */ X8(op_add_16_er_pi),
	/* D460 */ X8(op_add_16_er_pd),
	/* D468 */ X8(op_add_16_er_di),
	/* D470 */ X8(op_add_16_er_ix),
	/* D478 */ op_add_16_er_aw,
	/* D479 */ op_add_16_er_al,
	/* D47A */ op_add_16_er_pcdi,
	/* D47B */ op_add_16_er_pcix,
	/* D47C */ op_add_16_er_i,
	/* D47D */ op_illegal, op_illegal, op_illegal,
	/* D480 */ X8(op_add_32_er_d),
	/* D488 */ X8(op_add_32_er_a),
	/* D490 */ X8(op_add_32_er_ai),
	/* D498 */ X8(op_add_32_er_pi),
	/* D4A0 */ X8(op_add_32_er_pd),
	/* D4A8 */ X8(op_add_32_er_di),
	/* D4B0 */ X8(op_add_32_er_ix),
	/* D4B8 */ op_add_32_er_aw,
	/* D4B9 */ op_add_32_er_al,
	/* D4BA */ op_add_32_er_pcdi,
	/* D4BB */ op_add_32_er_pcix,
	/* D4BC */ op_add_32_er_i,
	/* D4BD */ op_illegal, op_illegal, op_illegal,
	/* D4C0 */ X8(op_adda_16_d),
	/* D4C8 */ X8(op_adda_16_a),
	/* D4D0 */ X8(op_adda_16_ai),
	/* D4D8 */ X8(op_adda_16_pi),
	/* D4E0 */ X8(op_adda_16_pd),
	/* D4E8 */ X8(op_adda_16_di),
	/* D4F0 */ X8(op_adda_16_ix),
	/* D4F8 */ op_adda_16_aw,
	/* D4F9 */ op_adda_16_al,
	/* D4FA */ op_adda_16_pcdi,
	/* D4FB */ op_adda_16_pcix,
	/* D4FC */ op_adda_16_i,
	/* D4FD */ op_illegal, op_illegal, op_illegal,
	/* D500 */ X8(op_addx_8_rr),
	/* D508 */ X7(op_addx_8_mm),
	/* D50F */ op_addx_8_mm_ay7,
	/* D510 */ X8(op_add_8_re_ai),
	/* D518 */ X7(op_add_8_re_pi),
	/* D51F */ op_add_8_re_pi7,
	/* D520 */ X7(op_add_8_re_pd),
	/* D527 */ op_add_8_re_pd7,
	/* D528 */ X8(op_add_8_re_di),
	/* D530 */ X8(op_add_8_re_ix),
	/* D538 */ op_add_8_re_aw,
	/* D539 */ op_add_8_re_al,
	/* D53A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* D540 */ X8(op_addx_16_rr),
	/* D548 */ X8(op_addx_16_mm),
	/* D550 */ X8(op_add_16_re_ai),
	/* D558 */ X8(op_add_16_re_pi),
	/* D560 */ X8(op_add_16_re_pd),
	/* D568 */ X8(op_add_16_re_di),
	/* D570 */ X8(op_add_16_re_ix),
	/* D578 */ op_add_16_re_aw,
	/* D579 */ op_add_16_re_al,
	/* D57A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* D580 */ X8(op_addx_32_rr),
	/* D588 */ X8(op_addx_32_mm),
	/* D590 */ X8(op_add_32_re_ai),
	/* D598 */ X8(op_add_32_re_pi),
	/* D5A0 */ X8(op_add_32_re_pd),
	/* D5A8 */ X8(op_add_32_re_di),
	/* D5B0 */ X8(op_add_32_re_ix),
	/* D5B8 */ op_add_32_re_aw,
	/* D5B9 */ op_add_32_re_al,
	/* D5BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* D5C0 */ X8(op_adda_32_d),
	/* D5C8 */ X8(op_adda_32_a),
	/* D5D0 */ X8(op_adda_32_ai),
	/* D5D8 */ X8(op_adda_32_pi),
	/* D5E0 */ X8(op_adda_32_pd),
	/* D5E8 */ X8(op_adda_32_di),
	/* D5F0 */ X8(op_adda_32_ix),
	/* D5F8 */ op_adda_32_aw,
	/* D5F9 */ op_adda_32_al,
	/* D5FA */ op_adda_32_pcdi,
	/* D5FB */ op_adda_32_pcix,
	/* D5FC */ op_adda_32_i,
	/* D5FD */ op_illegal, op_illegal, op_illegal,
	/* D600 */ X8(op_add_8_er_d),
	/* D608 */ X8(op_illegal),
	/* D610 */ X8(op_add_8_er_ai),
	/* D618 */ X7(op_add_8_er_pi),
	/* D61F */ op_add_8_er_pi7,
	/* D620 */ X7(op_add_8_er_pd),
	/* D627 */ op_add_8_er_pd7,
	/* D628 */ X8(op_add_8_er_di),
	/* D630 */ X8(op_add_8_er_ix),
	/* D638 */ op_add_8_er_aw,
	/* D639 */ op_add_8_er_al,
	/* D63A */ op_add_8_er_pcdi,
	/* D63B */ op_add_8_er_pcix,
	/* D63C */ op_add_8_er_i,
	/* D63D */ op_illegal, op_illegal, op_illegal,
	/* D640 */ X8(op_add_16_er_d),
	/* D648 */ X8(op_add_16_er_a),
	/* D650 */ X8(op_add_16_er_ai),
	/* D658 */ X8(op_add_16_er_pi),
	/* D660 */ X8(op_add_16_er_pd),
	/* D668 */ X8(op_add_16_er_di),
	/* D670 */ X8(op_add_16_er_ix),
	/* D678 */ op_add_16_er_aw,
	/* D679 */ op_add_16_er_al,
	/* D67A */ op_add_16_er_pcdi,
	/* D67B */ op_add_16_er_pcix,
	/* D67C */ op_add_16_er_i,
	/* D67D */ op_illegal, op_illegal, op_illegal,
	/* D680 */ X8(op_add_32_er_d),
	/* D688 */ X8(op_add_32_er_a),
	/* D690 */ X8(op_add_32_er_ai),
	/* D698 */ X8(op_add_32_er_pi),
	/* D6A0 */ X8(op_add_32_er_pd),
	/* D6A8 */ X8(op_add_32_er_di),
	/* D6B0 */ X8(op_add_32_er_ix),
	/* D6B8 */ op_add_32_er_aw,
	/* D6B9 */ op_add_32_er_al,
	/* D6BA */ op_add_32_er_pcdi,
	/* D6BB */ op_add_32_er_pcix,
	/* D6BC */ op_add_32_er_i,
	/* D6BD */ op_illegal, op_illegal, op_illegal,
	/* D6C0 */ X8(op_adda_16_d),
	/* D6C8 */ X8(op_adda_16_a),
	/* D6D0 */ X8(op_adda_16_ai),
	/* D6D8 */ X8(op_adda_16_pi),
	/* D6E0 */ X8(op_adda_16_pd),
	/* D6E8 */ X8(op_adda_16_di),
	/* D6F0 */ X8(op_adda_16_ix),
	/* D6F8 */ op_adda_16_aw,
	/* D6F9 */ op_adda_16_al,
	/* D6FA */ op_adda_16_pcdi,
	/* D6FB */ op_adda_16_pcix,
	/* D6FC */ op_adda_16_i,
	/* D6FD */ op_illegal, op_illegal, op_illegal,
	/* D700 */ X8(op_addx_8_rr),
	/* D708 */ X7(op_addx_8_mm),
	/* D70F */ op_addx_8_mm_ay7,
	/* D710 */ X8(op_add_8_re_ai),
	/* D718 */ X7(op_add_8_re_pi),
	/* D71F */ op_add_8_re_pi7,
	/* D720 */ X7(op_add_8_re_pd),
	/* D727 */ op_add_8_re_pd7,
	/* D728 */ X8(op_add_8_re_di),
	/* D730 */ X8(op_add_8_re_ix),
	/* D738 */ op_add_8_re_aw,
	/* D739 */ op_add_8_re_al,
	/* D73A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* D740 */ X8(op_addx_16_rr),
	/* D748 */ X8(op_addx_16_mm),
	/* D750 */ X8(op_add_16_re_ai),
	/* D758 */ X8(op_add_16_re_pi),
	/* D760 */ X8(op_add_16_re_pd),
	/* D768 */ X8(op_add_16_re_di),
	/* D770 */ X8(op_add_16_re_ix),
	/* D778 */ op_add_16_re_aw,
	/* D779 */ op_add_16_re_al,
	/* D77A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* D780 */ X8(op_addx_32_rr),
	/* D788 */ X8(op_addx_32_mm),
	/* D790 */ X8(op_add_32_re_ai),
	/* D798 */ X8(op_add_32_re_pi),
	/* D7A0 */ X8(op_add_32_re_pd),
	/* D7A8 */ X8(op_add_32_re_di),
	/* D7B0 */ X8(op_add_32_re_ix),
	/* D7B8 */ op_add_32_re_aw,
	/* D7B9 */ op_add_32_re_al,
	/* D7BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* D7C0 */ X8(op_adda_32_d),
	/* D7C8 */ X8(op_adda_32_a),
	/* D7D0 */ X8(op_adda_32_ai),
	/* D7D8 */ X8(op_adda_32_pi),
	/* D7E0 */ X8(op_adda_32_pd),
	/* D7E8 */ X8(op_adda_32_di),
	/* D7F0 */ X8(op_adda_32_ix),
	/* D7F8 */ op_adda_32_aw,
	/* D7F9 */ op_adda_32_al,
	/* D7FA */ op_adda_32_pcdi,
	/* D7FB */ op_adda_32_pcix,
	/* D7FC */ op_adda_32_i,
	/* D7FD */ op_illegal, op_illegal, op_illegal,
	/* D800 */ X8(op_add_8_er_d),
	/* D808 */ X8(op_illegal),
	/* D810 */ X8(op_add_8_er_ai),
	/* D818 */ X7(op_add_8_er_pi),
	/* D81F */ op_add_8_er_pi7,
	/* D820 */ X7(op_add_8_er_pd),
	/* D827 */ op_add_8_er_pd7,
	/* D828 */ X8(op_add_8_er_di),
	/* D830 */ X8(op_add_8_er_ix),
	/* D838 */ op_add_8_er_aw,
	/* D839 */ op_add_8_er_al,
	/* D83A */ op_add_8_er_pcdi,
	/* D83B */ op_add_8_er_pcix,
	/* D83C */ op_add_8_er_i,
	/* D83D */ op_illegal, op_illegal, op_illegal,
	/* D840 */ X8(op_add_16_er_d),
	/* D848 */ X8(op_add_16_er_a),
	/* D850 */ X8(op_add_16_er_ai),
	/* D858 */ X8(op_add_16_er_pi),
	/* D860 */ X8(op_add_16_er_pd),
	/* D868 */ X8(op_add_16_er_di),
	/* D870 */ X8(op_add_16_er_ix),
	/* D878 */ op_add_16_er_aw,
	/* D879 */ op_add_16_er_al,
	/* D87A */ op_add_16_er_pcdi,
	/* D87B */ op_add_16_er_pcix,
	/* D87C */ op_add_16_er_i,
	/* D87D */ op_illegal, op_illegal, op_illegal,
	/* D880 */ X8(op_add_32_er_d),
	/* D888 */ X8(op_add_32_er_a),
	/* D890 */ X8(op_add_32_er_ai),
	/* D898 */ X8(op_add_32_er_pi),
	/* D8A0 */ X8(op_add_32_er_pd),
	/* D8A8 */ X8(op_add_32_er_di),
	/* D8B0 */ X8(op_add_32_er_ix),
	/* D8B8 */ op_add_32_er_aw,
	/* D8B9 */ op_add_32_er_al,
	/* D8BA */ op_add_32_er_pcdi,
	/* D8BB */ op_add_32_er_pcix,
	/* D8BC */ op_add_32_er_i,
	/* D8BD */ op_illegal, op_illegal, op_illegal,
	/* D8C0 */ X8(op_adda_16_d),
	/* D8C8 */ X8(op_adda_16_a),
	/* D8D0 */ X8(op_adda_16_ai),
	/* D8D8 */ X8(op_adda_16_pi),
	/* D8E0 */ X8(op_adda_16_pd),
	/* D8E8 */ X8(op_adda_16_di),
	/* D8F0 */ X8(op_adda_16_ix),
	/* D8F8 */ op_adda_16_aw,
	/* D8F9 */ op_adda_16_al,
	/* D8FA */ op_adda_16_pcdi,
	/* D8FB */ op_adda_16_pcix,
	/* D8FC */ op_adda_16_i,
	/* D8FD */ op_illegal, op_illegal, op_illegal,
	/* D900 */ X8(op_addx_8_rr),
	/* D908 */ X7(op_addx_8_mm),
	/* D90F */ op_addx_8_mm_ay7,
	/* D910 */ X8(op_add_8_re_ai),
	/* D918 */ X7(op_add_8_re_pi),
	/* D91F */ op_add_8_re_pi7,
	/* D920 */ X7(op_add_8_re_pd),
	/* D927 */ op_add_8_re_pd7,
	/* D928 */ X8(op_add_8_re_di),
	/* D930 */ X8(op_add_8_re_ix),
	/* D938 */ op_add_8_re_aw,
	/* D939 */ op_add_8_re_al,
	/* D93A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* D940 */ X8(op_addx_16_rr),
	/* D948 */ X8(op_addx_16_mm),
	/* D950 */ X8(op_add_16_re_ai),
	/* D958 */ X8(op_add_16_re_pi),
	/* D960 */ X8(op_add_16_re_pd),
	/* D968 */ X8(op_add_16_re_di),
	/* D970 */ X8(op_add_16_re_ix),
	/* D978 */ op_add_16_re_aw,
	/* D979 */ op_add_16_re_al,
	/* D97A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* D980 */ X8(op_addx_32_rr),
	/* D988 */ X8(op_addx_32_mm),
	/* D990 */ X8(op_add_32_re_ai),
	/* D998 */ X8(op_add_32_re_pi),
	/* D9A0 */ X8(op_add_32_re_pd),
	/* D9A8 */ X8(op_add_32_re_di),
	/* D9B0 */ X8(op_add_32_re_ix),
	/* D9B8 */ op_add_32_re_aw,
	/* D9B9 */ op_add_32_re_al,
	/* D9BA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* D9C0 */ X8(op_adda_32_d),
	/* D9C8 */ X8(op_adda_32_a),
	/* D9D0 */ X8(op_adda_32_ai),
	/* D9D8 */ X8(op_adda_32_pi),
	/* D9E0 */ X8(op_adda_32_pd),
	/* D9E8 */ X8(op_adda_32_di),
	/* D9F0 */ X8(op_adda_32_ix),
	/* D9F8 */ op_adda_32_aw,
	/* D9F9 */ op_adda_32_al,
	/* D9FA */ op_adda_32_pcdi,
	/* D9FB */ op_adda_32_pcix,
	/* D9FC */ op_adda_32_i,
	/* D9FD */ op_illegal, op_illegal, op_illegal,
	/* DA00 */ X8(op_add_8_er_d),
	/* DA08 */ X8(op_illegal),
	/* DA10 */ X8(op_add_8_er_ai),
	/* DA18 */ X7(op_add_8_er_pi),
	/* DA1F */ op_add_8_er_pi7,
	/* DA20 */ X7(op_add_8_er_pd),
	/* DA27 */ op_add_8_er_pd7,
	/* DA28 */ X8(op_add_8_er_di),
	/* DA30 */ X8(op_add_8_er_ix),
	/* DA38 */ op_add_8_er_aw,
	/* DA39 */ op_add_8_er_al,
	/* DA3A */ op_add_8_er_pcdi,
	/* DA3B */ op_add_8_er_pcix,
	/* DA3C */ op_add_8_er_i,
	/* DA3D */ op_illegal, op_illegal, op_illegal,
	/* DA40 */ X8(op_add_16_er_d),
	/* DA48 */ X8(op_add_16_er_a),
	/* DA50 */ X8(op_add_16_er_ai),
	/* DA58 */ X8(op_add_16_er_pi),
	/* DA60 */ X8(op_add_16_er_pd),
	/* DA68 */ X8(op_add_16_er_di),
	/* DA70 */ X8(op_add_16_er_ix),
	/* DA78 */ op_add_16_er_aw,
	/* DA79 */ op_add_16_er_al,
	/* DA7A */ op_add_16_er_pcdi,
	/* DA7B */ op_add_16_er_pcix,
	/* DA7C */ op_add_16_er_i,
	/* DA7D */ op_illegal, op_illegal, op_illegal,
	/* DA80 */ X8(op_add_32_er_d),
	/* DA88 */ X8(op_add_32_er_a),
	/* DA90 */ X8(op_add_32_er_ai),
	/* DA98 */ X8(op_add_32_er_pi),
	/* DAA0 */ X8(op_add_32_er_pd),
	/* DAA8 */ X8(op_add_32_er_di),
	/* DAB0 */ X8(op_add_32_er_ix),
	/* DAB8 */ op_add_32_er_aw,
	/* DAB9 */ op_add_32_er_al,
	/* DABA */ op_add_32_er_pcdi,
	/* DABB */ op_add_32_er_pcix,
	/* DABC */ op_add_32_er_i,
	/* DABD */ op_illegal, op_illegal, op_illegal,
	/* DAC0 */ X8(op_adda_16_d),
	/* DAC8 */ X8(op_adda_16_a),
	/* DAD0 */ X8(op_adda_16_ai),
	/* DAD8 */ X8(op_adda_16_pi),
	/* DAE0 */ X8(op_adda_16_pd),
	/* DAE8 */ X8(op_adda_16_di),
	/* DAF0 */ X8(op_adda_16_ix),
	/* DAF8 */ op_adda_16_aw,
	/* DAF9 */ op_adda_16_al,
	/* DAFA */ op_adda_16_pcdi,
	/* DAFB */ op_adda_16_pcix,
	/* DAFC */ op_adda_16_i,
	/* DAFD */ op_illegal, op_illegal, op_illegal,
	/* DB00 */ X8(op_addx_8_rr),
	/* DB08 */ X7(op_addx_8_mm),
	/* DB0F */ op_addx_8_mm_ay7,
	/* DB10 */ X8(op_add_8_re_ai),
	/* DB18 */ X7(op_add_8_re_pi),
	/* DB1F */ op_add_8_re_pi7,
	/* DB20 */ X7(op_add_8_re_pd),
	/* DB27 */ op_add_8_re_pd7,
	/* DB28 */ X8(op_add_8_re_di),
	/* DB30 */ X8(op_add_8_re_ix),
	/* DB38 */ op_add_8_re_aw,
	/* DB39 */ op_add_8_re_al,
	/* DB3A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* DB40 */ X8(op_addx_16_rr),
	/* DB48 */ X8(op_addx_16_mm),
	/* DB50 */ X8(op_add_16_re_ai),
	/* DB58 */ X8(op_add_16_re_pi),
	/* DB60 */ X8(op_add_16_re_pd),
	/* DB68 */ X8(op_add_16_re_di),
	/* DB70 */ X8(op_add_16_re_ix),
	/* DB78 */ op_add_16_re_aw,
	/* DB79 */ op_add_16_re_al,
	/* DB7A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* DB80 */ X8(op_addx_32_rr),
	/* DB88 */ X8(op_addx_32_mm),
	/* DB90 */ X8(op_add_32_re_ai),
	/* DB98 */ X8(op_add_32_re_pi),
	/* DBA0 */ X8(op_add_32_re_pd),
	/* DBA8 */ X8(op_add_32_re_di),
	/* DBB0 */ X8(op_add_32_re_ix),
	/* DBB8 */ op_add_32_re_aw,
	/* DBB9 */ op_add_32_re_al,
	/* DBBA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* DBC0 */ X8(op_adda_32_d),
	/* DBC8 */ X8(op_adda_32_a),
	/* DBD0 */ X8(op_adda_32_ai),
	/* DBD8 */ X8(op_adda_32_pi),
	/* DBE0 */ X8(op_adda_32_pd),
	/* DBE8 */ X8(op_adda_32_di),
	/* DBF0 */ X8(op_adda_32_ix),
	/* DBF8 */ op_adda_32_aw,
	/* DBF9 */ op_adda_32_al,
	/* DBFA */ op_adda_32_pcdi,
	/* DBFB */ op_adda_32_pcix,
	/* DBFC */ op_adda_32_i,
	/* DBFD */ op_illegal, op_illegal, op_illegal,
	/* DC00 */ X8(op_add_8_er_d),
	/* DC08 */ X8(op_illegal),
	/* DC10 */ X8(op_add_8_er_ai),
	/* DC18 */ X7(op_add_8_er_pi),
	/* DC1F */ op_add_8_er_pi7,
	/* DC20 */ X7(op_add_8_er_pd),
	/* DC27 */ op_add_8_er_pd7,
	/* DC28 */ X8(op_add_8_er_di),
	/* DC30 */ X8(op_add_8_er_ix),
	/* DC38 */ op_add_8_er_aw,
	/* DC39 */ op_add_8_er_al,
	/* DC3A */ op_add_8_er_pcdi,
	/* DC3B */ op_add_8_er_pcix,
	/* DC3C */ op_add_8_er_i,
	/* DC3D */ op_illegal, op_illegal, op_illegal,
	/* DC40 */ X8(op_add_16_er_d),
	/* DC48 */ X8(op_add_16_er_a),
	/* DC50 */ X8(op_add_16_er_ai),
	/* DC58 */ X8(op_add_16_er_pi),
	/* DC60 */ X8(op_add_16_er_pd),
	/* DC68 */ X8(op_add_16_er_di),
	/* DC70 */ X8(op_add_16_er_ix),
	/* DC78 */ op_add_16_er_aw,
	/* DC79 */ op_add_16_er_al,
	/* DC7A */ op_add_16_er_pcdi,
	/* DC7B */ op_add_16_er_pcix,
	/* DC7C */ op_add_16_er_i,
	/* DC7D */ op_illegal, op_illegal, op_illegal,
	/* DC80 */ X8(op_add_32_er_d),
	/* DC88 */ X8(op_add_32_er_a),
	/* DC90 */ X8(op_add_32_er_ai),
	/* DC98 */ X8(op_add_32_er_pi),
	/* DCA0 */ X8(op_add_32_er_pd),
	/* DCA8 */ X8(op_add_32_er_di),
	/* DCB0 */ X8(op_add_32_er_ix),
	/* DCB8 */ op_add_32_er_aw,
	/* DCB9 */ op_add_32_er_al,
	/* DCBA */ op_add_32_er_pcdi,
	/* DCBB */ op_add_32_er_pcix,
	/* DCBC */ op_add_32_er_i,
	/* DCBD */ op_illegal, op_illegal, op_illegal,
	/* DCC0 */ X8(op_adda_16_d),
	/* DCC8 */ X8(op_adda_16_a),
	/* DCD0 */ X8(op_adda_16_ai),
	/* DCD8 */ X8(op_adda_16_pi),
	/* DCE0 */ X8(op_adda_16_pd),
	/* DCE8 */ X8(op_adda_16_di),
	/* DCF0 */ X8(op_adda_16_ix),
	/* DCF8 */ op_adda_16_aw,
	/* DCF9 */ op_adda_16_al,
	/* DCFA */ op_adda_16_pcdi,
	/* DCFB */ op_adda_16_pcix,
	/* DCFC */ op_adda_16_i,
	/* DCFD */ op_illegal, op_illegal, op_illegal,
	/* DD00 */ X8(op_addx_8_rr),
	/* DD08 */ X7(op_addx_8_mm),
	/* DD0F */ op_addx_8_mm_ay7,
	/* DD10 */ X8(op_add_8_re_ai),
	/* DD18 */ X7(op_add_8_re_pi),
	/* DD1F */ op_add_8_re_pi7,
	/* DD20 */ X7(op_add_8_re_pd),
	/* DD27 */ op_add_8_re_pd7,
	/* DD28 */ X8(op_add_8_re_di),
	/* DD30 */ X8(op_add_8_re_ix),
	/* DD38 */ op_add_8_re_aw,
	/* DD39 */ op_add_8_re_al,
	/* DD3A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* DD40 */ X8(op_addx_16_rr),
	/* DD48 */ X8(op_addx_16_mm),
	/* DD50 */ X8(op_add_16_re_ai),
	/* DD58 */ X8(op_add_16_re_pi),
	/* DD60 */ X8(op_add_16_re_pd),
	/* DD68 */ X8(op_add_16_re_di),
	/* DD70 */ X8(op_add_16_re_ix),
	/* DD78 */ op_add_16_re_aw,
	/* DD79 */ op_add_16_re_al,
	/* DD7A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* DD80 */ X8(op_addx_32_rr),
	/* DD88 */ X8(op_addx_32_mm),
	/* DD90 */ X8(op_add_32_re_ai),
	/* DD98 */ X8(op_add_32_re_pi),
	/* DDA0 */ X8(op_add_32_re_pd),
	/* DDA8 */ X8(op_add_32_re_di),
	/* DDB0 */ X8(op_add_32_re_ix),
	/* DDB8 */ op_add_32_re_aw,
	/* DDB9 */ op_add_32_re_al,
	/* DDBA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* DDC0 */ X8(op_adda_32_d),
	/* DDC8 */ X8(op_adda_32_a),
	/* DDD0 */ X8(op_adda_32_ai),
	/* DDD8 */ X8(op_adda_32_pi),
	/* DDE0 */ X8(op_adda_32_pd),
	/* DDE8 */ X8(op_adda_32_di),
	/* DDF0 */ X8(op_adda_32_ix),
	/* DDF8 */ op_adda_32_aw,
	/* DDF9 */ op_adda_32_al,
	/* DDFA */ op_adda_32_pcdi,
	/* DDFB */ op_adda_32_pcix,
	/* DDFC */ op_adda_32_i,
	/* DDFD */ op_illegal, op_illegal, op_illegal,
	/* DE00 */ X8(op_add_8_er_d),
	/* DE08 */ X8(op_illegal),
	/* DE10 */ X8(op_add_8_er_ai),
	/* DE18 */ X7(op_add_8_er_pi),
	/* DE1F */ op_add_8_er_pi7,
	/* DE20 */ X7(op_add_8_er_pd),
	/* DE27 */ op_add_8_er_pd7,
	/* DE28 */ X8(op_add_8_er_di),
	/* DE30 */ X8(op_add_8_er_ix),
	/* DE38 */ op_add_8_er_aw,
	/* DE39 */ op_add_8_er_al,
	/* DE3A */ op_add_8_er_pcdi,
	/* DE3B */ op_add_8_er_pcix,
	/* DE3C */ op_add_8_er_i,
	/* DE3D */ op_illegal, op_illegal, op_illegal,
	/* DE40 */ X8(op_add_16_er_d),
	/* DE48 */ X8(op_add_16_er_a),
	/* DE50 */ X8(op_add_16_er_ai),
	/* DE58 */ X8(op_add_16_er_pi),
	/* DE60 */ X8(op_add_16_er_pd),
	/* DE68 */ X8(op_add_16_er_di),
	/* DE70 */ X8(op_add_16_er_ix),
	/* DE78 */ op_add_16_er_aw,
	/* DE79 */ op_add_16_er_al,
	/* DE7A */ op_add_16_er_pcdi,
	/* DE7B */ op_add_16_er_pcix,
	/* DE7C */ op_add_16_er_i,
	/* DE7D */ op_illegal, op_illegal, op_illegal,
	/* DE80 */ X8(op_add_32_er_d),
	/* DE88 */ X8(op_add_32_er_a),
	/* DE90 */ X8(op_add_32_er_ai),
	/* DE98 */ X8(op_add_32_er_pi),
	/* DEA0 */ X8(op_add_32_er_pd),
	/* DEA8 */ X8(op_add_32_er_di),
	/* DEB0 */ X8(op_add_32_er_ix),
	/* DEB8 */ op_add_32_er_aw,
	/* DEB9 */ op_add_32_er_al,
	/* DEBA */ op_add_32_er_pcdi,
	/* DEBB */ op_add_32_er_pcix,
	/* DEBC */ op_add_32_er_i,
	/* DEBD */ op_illegal, op_illegal, op_illegal,
	/* DEC0 */ X8(op_adda_16_d),
	/* DEC8 */ X8(op_adda_16_a),
	/* DED0 */ X8(op_adda_16_ai),
	/* DED8 */ X8(op_adda_16_pi),
	/* DEE0 */ X8(op_adda_16_pd),
	/* DEE8 */ X8(op_adda_16_di),
	/* DEF0 */ X8(op_adda_16_ix),
	/* DEF8 */ op_adda_16_aw,
	/* DEF9 */ op_adda_16_al,
	/* DEFA */ op_adda_16_pcdi,
	/* DEFB */ op_adda_16_pcix,
	/* DEFC */ op_adda_16_i,
	/* DEFD */ op_illegal, op_illegal, op_illegal,
	/* DF00 */ X8(op_addx_8_rr),
	/* DF08 */ X7(op_addx_8_mm_ax7),
	/* DF0F */ op_addx_8_mm_axy7,
	/* DF10 */ X8(op_add_8_re_ai),
	/* DF18 */ X7(op_add_8_re_pi),
	/* DF1F */ op_add_8_re_pi7,
	/* DF20 */ X7(op_add_8_re_pd),
	/* DF27 */ op_add_8_re_pd7,
	/* DF28 */ X8(op_add_8_re_di),
	/* DF30 */ X8(op_add_8_re_ix),
	/* DF38 */ op_add_8_re_aw,
	/* DF39 */ op_add_8_re_al,
	/* DF3A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* DF40 */ X8(op_addx_16_rr),
	/* DF48 */ X8(op_addx_16_mm),
	/* DF50 */ X8(op_add_16_re_ai),
	/* DF58 */ X8(op_add_16_re_pi),
	/* DF60 */ X8(op_add_16_re_pd),
	/* DF68 */ X8(op_add_16_re_di),
	/* DF70 */ X8(op_add_16_re_ix),
	/* DF78 */ op_add_16_re_aw,
	/* DF79 */ op_add_16_re_al,
	/* DF7A */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* DF80 */ X8(op_addx_32_rr),
	/* DF88 */ X8(op_addx_32_mm),
	/* DF90 */ X8(op_add_32_re_ai),
	/* DF98 */ X8(op_add_32_re_pi),
	/* DFA0 */ X8(op_add_32_re_pd),
	/* DFA8 */ X8(op_add_32_re_di),
	/* DFB0 */ X8(op_add_32_re_ix),
	/* DFB8 */ op_add_32_re_aw,
	/* DFB9 */ op_add_32_re_al,
	/* DFBA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* DFC0 */ X8(op_adda_32_d),
	/* DFC8 */ X8(op_adda_32_a),
	/* DFD0 */ X8(op_adda_32_ai),
	/* DFD8 */ X8(op_adda_32_pi),
	/* DFE0 */ X8(op_adda_32_pd),
	/* DFE8 */ X8(op_adda_32_di),
	/* DFF0 */ X8(op_adda_32_ix),
	/* DFF8 */ op_adda_32_aw,
	/* DFF9 */ op_adda_32_al,
	/* DFFA */ op_adda_32_pcdi,
	/* DFFB */ op_adda_32_pcix,
	/* DFFC */ op_adda_32_i,
	/* DFFD */ op_illegal, op_illegal, op_illegal,
	/* E000 */ X8(op_asr_8_s),
	/* E008 */ X8(op_lsr_8_s),
	/* E010 */ X8(op_roxr_8_s),
	/* E018 */ X8(op_ror_8_s),
	/* E020 */ X8(op_asr_8_r),
	/* E028 */ X8(op_lsr_8_r),
	/* E030 */ X8(op_roxr_8_r),
	/* E038 */ X8(op_ror_8_r),
	/* E040 */ X8(op_asr_16_s),
	/* E048 */ X8(op_lsr_16_s),
	/* E050 */ X8(op_roxr_16_s),
	/* E058 */ X8(op_ror_16_s),
	/* E060 */ X8(op_asr_16_r),
	/* E068 */ X8(op_lsr_16_r),
	/* E070 */ X8(op_roxr_16_r),
	/* E078 */ X8(op_ror_16_r),
	/* E080 */ X8(op_asr_32_s),
	/* E088 */ X8(op_lsr_32_s),
	/* E090 */ X8(op_roxr_32_s),
	/* E098 */ X8(op_ror_32_s),
	/* E0A0 */ X8(op_asr_32_r),
	/* E0A8 */ X8(op_lsr_32_r),
	/* E0B0 */ X8(op_roxr_32_r),
	/* E0B8 */ X8(op_ror_32_r),
	/* E0C0 */ X8(op_illegal), X8(op_illegal),
	/* E0D0 */ X8(op_asr_16_ai),
	/* E0D8 */ X8(op_asr_16_pi),
	/* E0E0 */ X8(op_asr_16_pd),
	/* E0E8 */ X8(op_asr_16_di),
	/* E0F0 */ X8(op_asr_16_ix),
	/* E0F8 */ op_asr_16_aw,
	/* E0F9 */ op_asr_16_al,
	/* E0FA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* E100 */ X8(op_asl_8_s),
	/* E108 */ X8(op_lsl_8_s),
	/* E110 */ X8(op_roxl_8_s),
	/* E118 */ X8(op_rol_8_s),
	/* E120 */ X8(op_asl_8_r),
	/* E128 */ X8(op_lsl_8_r),
	/* E130 */ X8(op_roxl_8_r),
	/* E138 */ X8(op_rol_8_r),
	/* E140 */ X8(op_asl_16_s),
	/* E148 */ X8(op_lsl_16_s),
	/* E150 */ X8(op_roxl_16_s),
	/* E158 */ X8(op_rol_16_s),
	/* E160 */ X8(op_asl_16_r),
	/* E168 */ X8(op_lsl_16_r),
	/* E170 */ X8(op_roxl_16_r),
	/* E178 */ X8(op_rol_16_r),
	/* E180 */ X8(op_asl_32_s),
	/* E188 */ X8(op_lsl_32_s),
	/* E190 */ X8(op_roxl_32_s),
	/* E198 */ X8(op_rol_32_s),
	/* E1A0 */ X8(op_asl_32_r),
	/* E1A8 */ X8(op_lsl_32_r),
	/* E1B0 */ X8(op_roxl_32_r),
	/* E1B8 */ X8(op_rol_32_r),
	/* E1C0 */ X8(op_illegal), X8(op_illegal),
	/* E1D0 */ X8(op_asl_16_ai),
	/* E1D8 */ X8(op_asl_16_pi),
	/* E1E0 */ X8(op_asl_16_pd),
	/* E1E8 */ X8(op_asl_16_di),
	/* E1F0 */ X8(op_asl_16_ix),
	/* E1F8 */ op_asl_16_aw,
	/* E1F9 */ op_asl_16_al,
	/* E1FA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* E200 */ X8(op_asr_8_s),
	/* E208 */ X8(op_lsr_8_s),
	/* E210 */ X8(op_roxr_8_s),
	/* E218 */ X8(op_ror_8_s),
	/* E220 */ X8(op_asr_8_r),
	/* E228 */ X8(op_lsr_8_r),
	/* E230 */ X8(op_roxr_8_r),
	/* E238 */ X8(op_ror_8_r),
	/* E240 */ X8(op_asr_16_s),
	/* E248 */ X8(op_lsr_16_s),
	/* E250 */ X8(op_roxr_16_s),
	/* E258 */ X8(op_ror_16_s),
	/* E260 */ X8(op_asr_16_r),
	/* E268 */ X8(op_lsr_16_r),
	/* E270 */ X8(op_roxr_16_r),
	/* E278 */ X8(op_ror_16_r),
	/* E280 */ X8(op_asr_32_s),
	/* E288 */ X8(op_lsr_32_s),
	/* E290 */ X8(op_roxr_32_s),
	/* E298 */ X8(op_ror_32_s),
	/* E2A0 */ X8(op_asr_32_r),
	/* E2A8 */ X8(op_lsr_32_r),
	/* E2B0 */ X8(op_roxr_32_r),
	/* E2B8 */ X8(op_ror_32_r),
	/* E2C0 */ X8(op_illegal), X8(op_illegal),
	/* E2D0 */ X8(op_lsr_16_ai),
	/* E2D8 */ X8(op_lsr_16_pi),
	/* E2E0 */ X8(op_lsr_16_pd),
	/* E2E8 */ X8(op_lsr_16_di),
	/* E2F0 */ X8(op_lsr_16_ix),
	/* E2F8 */ op_lsr_16_aw,
	/* E2F9 */ op_lsr_16_al,
	/* E2FA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* E300 */ X8(op_asl_8_s),
	/* E308 */ X8(op_lsl_8_s),
	/* E310 */ X8(op_roxl_8_s),
	/* E318 */ X8(op_rol_8_s),
	/* E320 */ X8(op_asl_8_r),
	/* E328 */ X8(op_lsl_8_r),
	/* E330 */ X8(op_roxl_8_r),
	/* E338 */ X8(op_rol_8_r),
	/* E340 */ X8(op_asl_16_s),
	/* E348 */ X8(op_lsl_16_s),
	/* E350 */ X8(op_roxl_16_s),
	/* E358 */ X8(op_rol_16_s),
	/* E360 */ X8(op_asl_16_r),
	/* E368 */ X8(op_lsl_16_r),
	/* E370 */ X8(op_roxl_16_r),
	/* E378 */ X8(op_rol_16_r),
	/* E380 */ X8(op_asl_32_s),
	/* E388 */ X8(op_lsl_32_s),
	/* E390 */ X8(op_roxl_32_s),
	/* E398 */ X8(op_rol_32_s),
	/* E3A0 */ X8(op_asl_32_r),
	/* E3A8 */ X8(op_lsl_32_r),
	/* E3B0 */ X8(op_roxl_32_r),
	/* E3B8 */ X8(op_rol_32_r),
	/* E3C0 */ X8(op_illegal), X8(op_illegal),
	/* E3D0 */ X8(op_lsl_16_ai),
	/* E3D8 */ X8(op_lsl_16_pi),
	/* E3E0 */ X8(op_lsl_16_pd),
	/* E3E8 */ X8(op_lsl_16_di),
	/* E3F0 */ X8(op_lsl_16_ix),
	/* E3F8 */ op_lsl_16_aw,
	/* E3F9 */ op_lsl_16_al,
	/* E3FA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* E400 */ X8(op_asr_8_s),
	/* E408 */ X8(op_lsr_8_s),
	/* E410 */ X8(op_roxr_8_s),
	/* E418 */ X8(op_ror_8_s),
	/* E420 */ X8(op_asr_8_r),
	/* E428 */ X8(op_lsr_8_r),
	/* E430 */ X8(op_roxr_8_r),
	/* E438 */ X8(op_ror_8_r),
	/* E440 */ X8(op_asr_16_s),
	/* E448 */ X8(op_lsr_16_s),
	/* E450 */ X8(op_roxr_16_s),
	/* E458 */ X8(op_ror_16_s),
	/* E460 */ X8(op_asr_16_r),
	/* E468 */ X8(op_lsr_16_r),
	/* E470 */ X8(op_roxr_16_r),
	/* E478 */ X8(op_ror_16_r),
	/* E480 */ X8(op_asr_32_s),
	/* E488 */ X8(op_lsr_32_s),
	/* E490 */ X8(op_roxr_32_s),
	/* E498 */ X8(op_ror_32_s),
	/* E4A0 */ X8(op_asr_32_r),
	/* E4A8 */ X8(op_lsr_32_r),
	/* E4B0 */ X8(op_roxr_32_r),
	/* E4B8 */ X8(op_ror_32_r),
	/* E4C0 */ X8(op_illegal), X8(op_illegal),
	/* E4D0 */ X8(op_roxr_16_ai),
	/* E4D8 */ X8(op_roxr_16_pi),
	/* E4E0 */ X8(op_roxr_16_pd),
	/* E4E8 */ X8(op_roxr_16_di),
	/* E4F0 */ X8(op_roxr_16_ix),
	/* E4F8 */ op_roxr_16_aw,
	/* E4F9 */ op_roxr_16_al,
	/* E4FA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* E500 */ X8(op_asl_8_s),
	/* E508 */ X8(op_lsl_8_s),
	/* E510 */ X8(op_roxl_8_s),
	/* E518 */ X8(op_rol_8_s),
	/* E520 */ X8(op_asl_8_r),
	/* E528 */ X8(op_lsl_8_r),
	/* E530 */ X8(op_roxl_8_r),
	/* E538 */ X8(op_rol_8_r),
	/* E540 */ X8(op_asl_16_s),
	/* E548 */ X8(op_lsl_16_s),
	/* E550 */ X8(op_roxl_16_s),
	/* E558 */ X8(op_rol_16_s),
	/* E560 */ X8(op_asl_16_r),
	/* E568 */ X8(op_lsl_16_r),
	/* E570 */ X8(op_roxl_16_r),
	/* E578 */ X8(op_rol_16_r),
	/* E580 */ X8(op_asl_32_s),
	/* E588 */ X8(op_lsl_32_s),
	/* E590 */ X8(op_roxl_32_s),
	/* E598 */ X8(op_rol_32_s),
	/* E5A0 */ X8(op_asl_32_r),
	/* E5A8 */ X8(op_lsl_32_r),
	/* E5B0 */ X8(op_roxl_32_r),
	/* E5B8 */ X8(op_rol_32_r),
	/* E5C0 */ X8(op_illegal), X8(op_illegal),
	/* E5D0 */ X8(op_roxl_16_ai),
	/* E5D8 */ X8(op_roxl_16_pi),
	/* E5E0 */ X8(op_roxl_16_pd),
	/* E5E8 */ X8(op_roxl_16_di),
	/* E5F0 */ X8(op_roxl_16_ix),
	/* E5F8 */ op_roxl_16_aw,
	/* E5F9 */ op_roxl_16_al,
	/* E5FA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* E600 */ X8(op_asr_8_s),
	/* E608 */ X8(op_lsr_8_s),
	/* E610 */ X8(op_roxr_8_s),
	/* E618 */ X8(op_ror_8_s),
	/* E620 */ X8(op_asr_8_r),
	/* E628 */ X8(op_lsr_8_r),
	/* E630 */ X8(op_roxr_8_r),
	/* E638 */ X8(op_ror_8_r),
	/* E640 */ X8(op_asr_16_s),
	/* E648 */ X8(op_lsr_16_s),
	/* E650 */ X8(op_roxr_16_s),
	/* E658 */ X8(op_ror_16_s),
	/* E660 */ X8(op_asr_16_r),
	/* E668 */ X8(op_lsr_16_r),
	/* E670 */ X8(op_roxr_16_r),
	/* E678 */ X8(op_ror_16_r),
	/* E680 */ X8(op_asr_32_s),
	/* E688 */ X8(op_lsr_32_s),
	/* E690 */ X8(op_roxr_32_s),
	/* E698 */ X8(op_ror_32_s),
	/* E6A0 */ X8(op_asr_32_r),
	/* E6A8 */ X8(op_lsr_32_r),
	/* E6B0 */ X8(op_roxr_32_r),
	/* E6B8 */ X8(op_ror_32_r),
	/* E6C0 */ X8(op_illegal), X8(op_illegal),
	/* E6D0 */ X8(op_ror_16_ai),
	/* E6D8 */ X8(op_ror_16_pi),
	/* E6E0 */ X8(op_ror_16_pd),
	/* E6E8 */ X8(op_ror_16_di),
	/* E6F0 */ X8(op_ror_16_ix),
	/* E6F8 */ op_ror_16_aw,
	/* E6F9 */ op_ror_16_al,
	/* E6FA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* E700 */ X8(op_asl_8_s),
	/* E708 */ X8(op_lsl_8_s),
	/* E710 */ X8(op_roxl_8_s),
	/* E718 */ X8(op_rol_8_s),
	/* E720 */ X8(op_asl_8_r),
	/* E728 */ X8(op_lsl_8_r),
	/* E730 */ X8(op_roxl_8_r),
	/* E738 */ X8(op_rol_8_r),
	/* E740 */ X8(op_asl_16_s),
	/* E748 */ X8(op_lsl_16_s),
	/* E750 */ X8(op_roxl_16_s),
	/* E758 */ X8(op_rol_16_s),
	/* E760 */ X8(op_asl_16_r),
	/* E768 */ X8(op_lsl_16_r),
	/* E770 */ X8(op_roxl_16_r),
	/* E778 */ X8(op_rol_16_r),
	/* E780 */ X8(op_asl_32_s),
	/* E788 */ X8(op_lsl_32_s),
	/* E790 */ X8(op_roxl_32_s),
	/* E798 */ X8(op_rol_32_s),
	/* E7A0 */ X8(op_asl_32_r),
	/* E7A8 */ X8(op_lsl_32_r),
	/* E7B0 */ X8(op_roxl_32_r),
	/* E7B8 */ X8(op_rol_32_r),
	/* E7C0 */ X8(op_illegal), X8(op_illegal),
	/* E7D0 */ X8(op_rol_16_ai),
	/* E7D8 */ X8(op_rol_16_pi),
	/* E7E0 */ X8(op_rol_16_pd),
	/* E7E8 */ X8(op_rol_16_di),
	/* E7F0 */ X8(op_rol_16_ix),
	/* E7F8 */ op_rol_16_aw,
	/* E7F9 */ op_rol_16_al,
	/* E7FA */ op_illegal, op_illegal, op_illegal, op_illegal, op_illegal, op_illegal,
	/* E800 */ X8(op_asr_8_s),
	/* E808 */ X8(op_lsr_8_s),
	/* E810 */ X8(op_roxr_8_s),
	/* E818 */ X8(op_ror_8_s),
	/* E820 */ X8(op_asr_8_r),
	/* E828 */ X8(op_lsr_8_r),
	/* E830 */ X8(op_roxr_8_r),
	/* E838 */ X8(op_ror_8_r),
	/* E840 */ X8(op_asr_16_s),
	/* E848 */ X8(op_lsr_16_s),
	/* E850 */ X8(op_roxr_16_s),
	/* E858 */ X8(op_ror_16_s),
	/* E860 */ X8(op_asr_16_r),
	/* E868 */ X8(op_lsr_16_r),
	/* E870 */ X8(op_roxr_16_r),
	/* E878 */ X8(op_ror_16_r),
	/* E880 */ X8(op_asr_32_s),
	/* E888 */ X8(op_lsr_32_s),
	/* E890 */ X8(op_roxr_32_s),
	/* E898 */ X8(op_ror_32_s),
	/* E8A0 */ X8(op_asr_32_r),
	/* E8A8 */ X8(op_lsr_32_r),
	/* E8B0 */ X8(op_roxr_32_r),
	/* E8B8 */ X8(op_ror_32_r),
	/* E8C0 */ X64(op_illegal),
	/* E900 */ X8(op_asl_8_s),
	/* E908 */ X8(op_lsl_8_s),
	/* E910 */ X8(op_roxl_8_s),
	/* E918 */ X8(op_rol_8_s),
	/* E920 */ X8(op_asl_8_r),
	/* E928 */ X8(op_lsl_8_r),
	/* E930 */ X8(op_roxl_8_r),
	/* E938 */ X8(op_rol_8_r),
	/* E940 */ X8(op_asl_16_s),
	/* E948 */ X8(op_lsl_16_s),
	/* E950 */ X8(op_roxl_16_s),
	/* E958 */ X8(op_rol_16_s),
	/* E960 */ X8(op_asl_16_r),
	/* E968 */ X8(op_lsl_16_r),
	/* E970 */ X8(op_roxl_16_r),
	/* E978 */ X8(op_rol_16_r),
	/* E980 */ X8(op_asl_32_s),
	/* E988 */ X8(op_lsl_32_s),
	/* E990 */ X8(op_roxl_32_s),
	/* E998 */ X8(op_rol_32_s),
	/* E9A0 */ X8(op_asl_32_r),
	/* E9A8 */ X8(op_lsl_32_r),
	/* E9B0 */ X8(op_roxl_32_r),
	/* E9B8 */ X8(op_rol_32_r),
	/* E9C0 */ X64(op_illegal),
	/* EA00 */ X8(op_asr_8_s),
	/* EA08 */ X8(op_lsr_8_s),
	/* EA10 */ X8(op_roxr_8_s),
	/* EA18 */ X8(op_ror_8_s),
	/* EA20 */ X8(op_asr_8_r),
	/* EA28 */ X8(op_lsr_8_r),
	/* EA30 */ X8(op_roxr_8_r),
	/* EA38 */ X8(op_ror_8_r),
	/* EA40 */ X8(op_asr_16_s),
	/* EA48 */ X8(op_lsr_16_s),
	/* EA50 */ X8(op_roxr_16_s),
	/* EA58 */ X8(op_ror_16_s),
	/* EA60 */ X8(op_asr_16_r),
	/* EA68 */ X8(op_lsr_16_r),
	/* EA70 */ X8(op_roxr_16_r),
	/* EA78 */ X8(op_ror_16_r),
	/* EA80 */ X8(op_asr_32_s),
	/* EA88 */ X8(op_lsr_32_s),
	/* EA90 */ X8(op_roxr_32_s),
	/* EA98 */ X8(op_ror_32_s),
	/* EAA0 */ X8(op_asr_32_r),
	/* EAA8 */ X8(op_lsr_32_r),
	/* EAB0 */ X8(op_roxr_32_r),
	/* EAB8 */ X8(op_ror_32_r),
	/* EAC0 */ X64(op_illegal),
	/* EB00 */ X8(op_asl_8_s),
	/* EB08 */ X8(op_lsl_8_s),
	/* EB10 */ X8(op_roxl_8_s),
	/* EB18 */ X8(op_rol_8_s),
	/* EB20 */ X8(op_asl_8_r),
	/* EB28 */ X8(op_lsl_8_r),
	/* EB30 */ X8(op_roxl_8_r),
	/* EB38 */ X8(op_rol_8_r),
	/* EB40 */ X8(op_asl_16_s),
	/* EB48 */ X8(op_lsl_16_s),
	/* EB50 */ X8(op_roxl_16_s),
	/* EB58 */ X8(op_rol_16_s),
	/* EB60 */ X8(op_asl_16_r),
	/* EB68 */ X8(op_lsl_16_r),
	/* EB70 */ X8(op_roxl_16_r),
	/* EB78 */ X8(op_rol_16_r),
	/* EB80 */ X8(op_asl_32_s),
	/* EB88 */ X8(op_lsl_32_s),
	/* EB90 */ X8(op_roxl_32_s),
	/* EB98 */ X8(op_rol_32_s),
	/* EBA0 */ X8(op_asl_32_r),
	/* EBA8 */ X8(op_lsl_32_r),
	/* EBB0 */ X8(op_roxl_32_r),
	/* EBB8 */ X8(op_rol_32_r),
	/* EBC0 */ X64(op_illegal),
	/* EC00 */ X8(op_asr_8_s),
	/* EC08 */ X8(op_lsr_8_s),
	/* EC10 */ X8(op_roxr_8_s),
	/* EC18 */ X8(op_ror_8_s),
	/* EC20 */ X8(op_asr_8_r),
	/* EC28 */ X8(op_lsr_8_r),
	/* EC30 */ X8(op_roxr_8_r),
	/* EC38 */ X8(op_ror_8_r),
	/* EC40 */ X8(op_asr_16_s),
	/* EC48 */ X8(op_lsr_16_s),
	/* EC50 */ X8(op_roxr_16_s),
	/* EC58 */ X8(op_ror_16_s),
	/* EC60 */ X8(op_asr_16_r),
	/* EC68 */ X8(op_lsr_16_r),
	/* EC70 */ X8(op_roxr_16_r),
	/* EC78 */ X8(op_ror_16_r),
	/* EC80 */ X8(op_asr_32_s),
	/* EC88 */ X8(op_lsr_32_s),
	/* EC90 */ X8(op_roxr_32_s),
	/* EC98 */ X8(op_ror_32_s),
	/* ECA0 */ X8(op_asr_32_r),
	/* ECA8 */ X8(op_lsr_32_r),
	/* ECB0 */ X8(op_roxr_32_r),
	/* ECB8 */ X8(op_ror_32_r),
	/* ECC0 */ X64(op_illegal),
	/* ED00 */ X8(op_asl_8_s),
	/* ED08 */ X8(op_lsl_8_s),
	/* ED10 */ X8(op_roxl_8_s),
	/* ED18 */ X8(op_rol_8_s),
	/* ED20 */ X8(op_asl_8_r),
	/* ED28 */ X8(op_lsl_8_r),
	/* ED30 */ X8(op_roxl_8_r),
	/* ED38 */ X8(op_rol_8_r),
	/* ED40 */ X8(op_asl_16_s),
	/* ED48 */ X8(op_lsl_16_s),
	/* ED50 */ X8(op_roxl_16_s),
	/* ED58 */ X8(op_rol_16_s),
	/* ED60 */ X8(op_asl_16_r),
	/* ED68 */ X8(op_lsl_16_r),
	/* ED70 */ X8(op_roxl_16_r),
	/* ED78 */ X8(op_rol_16_r),
	/* ED80 */ X8(op_asl_32_s),
	/* ED88 */ X8(op_lsl_32_s),
	/* ED90 */ X8(op_roxl_32_s),
	/* ED98 */ X8(op_rol_32_s),
	/* EDA0 */ X8(op_asl_32_r),
	/* EDA8 */ X8(op_lsl_32_r),
	/* EDB0 */ X8(op_roxl_32_r),
	/* EDB8 */ X8(op_rol_32_r),
	/* EDC0 */ X64(op_illegal),
	/* EE00 */ X8(op_asr_8_s),
	/* EE08 */ X8(op_lsr_8_s),
	/* EE10 */ X8(op_roxr_8_s),
	/* EE18 */ X8(op_ror_8_s),
	/* EE20 */ X8(op_asr_8_r),
	/* EE28 */ X8(op_lsr_8_r),
	/* EE30 */ X8(op_roxr_8_r),
	/* EE38 */ X8(op_ror_8_r),
	/* EE40 */ X8(op_asr_16_s),
	/* EE48 */ X8(op_lsr_16_s),
	/* EE50 */ X8(op_roxr_16_s),
	/* EE58 */ X8(op_ror_16_s),
	/* EE60 */ X8(op_asr_16_r),
	/* EE68 */ X8(op_lsr_16_r),
	/* EE70 */ X8(op_roxr_16_r),
	/* EE78 */ X8(op_ror_16_r),
	/* EE80 */ X8(op_asr_32_s),
	/* EE88 */ X8(op_lsr_32_s),
	/* EE90 */ X8(op_roxr_32_s),
	/* EE98 */ X8(op_ror_32_s),
	/* EEA0 */ X8(op_asr_32_r),
	/* EEA8 */ X8(op_lsr_32_r),
	/* EEB0 */ X8(op_roxr_32_r),
	/* EEB8 */ X8(op_ror_32_r),
	/* EEC0 */ X64(op_illegal),
	/* EF00 */ X8(op_asl_8_s),
	/* EF08 */ X8(op_lsl_8_s),
	/* EF10 */ X8(op_roxl_8_s),
	/* EF18 */ X8(op_rol_8_s),
	/* EF20 */ X8(op_asl_8_r),
	/* EF28 */ X8(op_lsl_8_r),
	/* EF30 */ X8(op_roxl_8_r),
	/* EF38 */ X8(op_rol_8_r),
	/* EF40 */ X8(op_asl_16_s),
	/* EF48 */ X8(op_lsl_16_s),
	/* EF50 */ X8(op_roxl_16_s),
	/* EF58 */ X8(op_rol_16_s),
	/* EF60 */ X8(op_asl_16_r),
	/* EF68 */ X8(op_lsl_16_r),
	/* EF70 */ X8(op_roxl_16_r),
	/* EF78 */ X8(op_rol_16_r),
	/* EF80 */ X8(op_asl_32_s),
	/* EF88 */ X8(op_lsl_32_s),
	/* EF90 */ X8(op_roxl_32_s),
	/* EF98 */ X8(op_rol_32_s),
	/* EFA0 */ X8(op_asl_32_r),
	/* EFA8 */ X8(op_lsl_32_r),
	/* EFB0 */ X8(op_roxl_32_r),
	/* EFB8 */ X8(op_rol_32_r),
	/* EFC0 */ X64(op_illegal),
	/* F000 */ X256(op_1111), X256(op_1111), X256(op_1111), X256(op_1111), X256(op_1111), X256(op_1111), X256(op_1111), X256(op_1111), X256(op_1111), X256(op_1111), X256(op_1111), X256(op_1111), X256(op_1111), X256(op_1111), X256(op_1111), X256(op_1111),
};
