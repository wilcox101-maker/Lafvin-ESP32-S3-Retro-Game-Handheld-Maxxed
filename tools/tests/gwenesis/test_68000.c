/*
 * Runs the Mega Drive's 68000 against the 68000 test data of https://github.com/SingleStepTests/m68000 (MIT licence):
 * one instruction per test, with the registers, memory and time that a microcoded 68000 ends with.
 *
 *     test_68000 v1/ADD.b.json.bin ...
 *
 * Prints one line per file, and fails when a file has more differences than EXPECTED says.
 * Left out: tests that end in an address error, which this processor does not do.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "m68k.h"

unsigned char flat[0x1000000];

typedef struct { unsigned int reg[19], prefetch[2], rams; const unsigned char *ram; } state_t;

/* Differences that are known */
static const struct { const char *file; int tests; } EXPECTED[] = {
	{"TAS", 1078},   /* TAS does not write to memory on a Mega Drive */
	{"STOP", 1230},  /* the data leaves the program counter 4 lower while the processor is stopped */
	{"LINK", 326},   /* LINK A7: the data stacks A7 as it was, Musashi as it is after making room. Not settled; unused */
	{NULL, 0},
};

static unsigned int get32(const unsigned char **p)
{
	unsigned int v = (*p)[0] | (*p)[1] << 8 | (*p)[2] << 16 | (unsigned)(*p)[3] << 24;
	*p += 4;
	return v;
}

static void need(int ok, const char *what)
{
	if (!ok) { printf("broken test data: %s\n", what); exit(2); }
}

static state_t get_state(const unsigned char **p)
{
	state_t s;
	get32(p);
	need(get32(p) == 0x01234567, "state");
	for (int i = 0; i < 19; i++) s.reg[i] = get32(p);
	for (int i = 0; i < 2; i++) s.prefetch[i] = get32(p);
	s.rams = get32(p);
	s.ram = *p;
	*p += s.rams * 6;
	return s;
}

static void put_ram(const state_t *s, int clear)
{
	const unsigned char *p = s->ram;
	for (unsigned int i = 0; i < s->rams; i++) {
		unsigned int a = get32(&p) & 0xfffffe;
		flat[a] = clear ? 0 : p[1];
		flat[a + 1] = clear ? 0 : p[0];
		p += 2;
	}
}

static const char *const NAMES[19] = {"d0", "d1", "d2", "d3", "d4", "d5", "d6", "d7", "a0", "a1", "a2", "a3", "a4",
                                      "a5", "a6", "usp", "ssp", "sr", "pc"};
static const m68k_register_t REGS[19] = {
	M68K_REG_D0, M68K_REG_D1, M68K_REG_D2, M68K_REG_D3, M68K_REG_D4, M68K_REG_D5, M68K_REG_D6, M68K_REG_D7,
	M68K_REG_A0, M68K_REG_A1, M68K_REG_A2, M68K_REG_A3, M68K_REG_A4, M68K_REG_A5, M68K_REG_A6, M68K_REG_USP,
	M68K_REG_ISP, M68K_REG_SR, M68K_REG_PC};

static int run_file(const char *path)
{
	FILE *f = fopen(path, "rb");
	need(f != NULL, path);
	fseek(f, 0, SEEK_END);
	long size = ftell(f);
	rewind(f);
	unsigned char *data = malloc(size);
	need(fread(data, 1, size, f) == (size_t)size, path);
	fclose(f);

	const char *base = strrchr(path, '/') ? strrchr(path, '/') + 1 : path;
	const unsigned char *p = data;
	need(get32(&p) == 0x1A3F5D71, "file");
	unsigned int count = get32(&p);
	int run = 0, bad = 0, bad_time = 0, bad_flags = 0, bad_rest = 0, show = getenv("SHOW") ? atoi(getenv("SHOW")) : 0;

	for (unsigned int t = 0; t < count; t++) {
		get32(&p);
		need(get32(&p) == 0xABC12367, "test");
		get32(&p);
		need(get32(&p) == 0x89ABCDEF, "name");
		unsigned int len = get32(&p);
		const char *name = (const char *)p;
		p += len;
		state_t a = get_state(&p), b = get_state(&p);
		get32(&p);
		need(get32(&p) == 0x456789AB, "transactions");
		unsigned int cycles = get32(&p), transactions = get32(&p);
		int address_error = 0;
		for (unsigned int i = 0; i < transactions; i++) {
			int kind = *p++;
			get32(&p);
			if (kind) p += 20;
			address_error |= kind == 4 || kind == 5;
		}
		if (address_error || !cycles) continue;

		m68k_init();
		m68k.stopped = 0;
		m68k_set_irq(0);
		m68k_set_reg(M68K_REG_SR, a.reg[17]);
		for (int i = 0; i < 17; i++) m68k_set_reg(REGS[i], a.reg[i]);
		/* The program counter in the data is that of the next fetch; two words are already in the processor */
		m68k_set_reg(M68K_REG_PC, a.reg[18] - 4);
		put_ram(&a, 0);
		for (int i = 0; i < 2; i++) {
			flat[(a.reg[18] - 4 + 2 * i) & 0xffffff] = a.prefetch[i] >> 8;
			flat[(a.reg[18] - 3 + 2 * i) & 0xffffff] = a.prefetch[i];
		}
		m68k.cycles = 0;
		m68k_run(1);

		char why[300] = "";
		int time = 0, flags = 0, rest = 0;
		/* STOP gives up the rest of its slice, which is one clock here */
		if (m68k.cycles != cycles * 7 && !m68k.stopped)
			time = sprintf(why, " time %g, not %u;", m68k.cycles / 7.0, cycles);
		for (int i = 0; i < 19; i++) {
			unsigned int v = m68k_get_reg(REGS[i]), want = i == 18 ? b.reg[i] - 4 : b.reg[i];
			if (v == want) continue;
			if (i == 17) flags = 1; else rest = 1;
			if (strlen(why) < 200) sprintf(why + strlen(why), " %s %X, not %X;", NAMES[i], v, want);
		}
		const unsigned char *r = b.ram;
		for (unsigned int i = 0; i < b.rams; i++) {
			unsigned int at = get32(&r) & 0xfffffe, want = r[0] | r[1] << 8, v = flat[at] << 8 | flat[at + 1];
			r += 2;
			if (v == want) continue;
			rest = 1;
			if (strlen(why) < 200) sprintf(why + strlen(why), " (%X) %X, not %X;", at, v, want);
		}
		put_ram(&a, 1);
		put_ram(&b, 1);
		run++;
		bad_time += !!time;
		bad_flags += flags;
		bad_rest += rest;
		if (why[0]) {
			bad++;
			if (show-- > 0) printf("  %.*s sr %X:%s\n", (int)len, name, a.reg[17], why);
		}
	}
	free(data);
	int expected = 0;
	for (int i = 0; EXPECTED[i].file; i++)
		if (!strncmp(base, EXPECTED[i].file, strlen(EXPECTED[i].file)) && base[strlen(EXPECTED[i].file)] == '.')
			expected = EXPECTED[i].tests;
	printf("%-28s %5d run, %5d differ (time %d, flags %d, other %d)%s\n", base, run, bad, bad_time, bad_flags, bad_rest,
	       bad == expected ? "" : " NOT EXPECTED");
	return bad != expected;
}

int main(int argc, char **argv)
{
	int failed = 0;
	for (int i = 1; i < argc; i++) failed += run_file(argv[i]);
	printf("%s: %d of %d files\n", failed ? "FAILED" : "passed", argc - 1 - failed, argc - 1);
	return failed != 0;
}
