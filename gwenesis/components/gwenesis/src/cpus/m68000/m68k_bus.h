/*
 * How the 68000 of the Mega Drive app reaches memory: the cartridge and the work RAM directly, the rest through
 * gwenesis_bus.c. Both hold the 68000's 16-bit words in the byte order of the ESP32, so a byte is at the address
 * with its lowest bit turned round, and a long word has its two halves swapped.
 *
 * Addresses come in with 24 bits. Part of Gwenesis for the LAFVIN kit, GPL-3.0-or-later like Gwenesis.
 */
#pragma once

extern unsigned char *ROM_DATA;
extern unsigned char M68K_RAM[];

unsigned int m68k_read_memory_8(unsigned int address);
unsigned int m68k_read_memory_16(unsigned int address);
unsigned int m68k_read_memory_32(unsigned int address);
void m68k_write_memory_8(unsigned int address, unsigned int value);
void m68k_write_memory_16(unsigned int address, unsigned int value);
void m68k_write_memory_32(unsigned int address, unsigned int value);

#define M68K_BUS_ROM(A) ((A) < 0x800000)
#define M68K_BUS_RAM(A) ((A) >= 0xff0000)

static inline unsigned int m68k_bus_swap(unsigned int value) { return (value << 16) | (value >> 16); }

static inline unsigned int m68k_bus_read_8(unsigned int a)
{
	if (M68K_BUS_ROM(a)) return ROM_DATA[a ^ 1];
	if (M68K_BUS_RAM(a)) return M68K_RAM[(a & 0xffff) ^ 1];
	return m68k_read_memory_8(a);
}

static inline unsigned int m68k_bus_read_16(unsigned int a)
{
	if (M68K_BUS_ROM(a)) return *(unsigned short *)&ROM_DATA[a];
	if (M68K_BUS_RAM(a)) return *(unsigned short *)&M68K_RAM[a & 0xffff];
	return m68k_read_memory_16(a);
}

static inline unsigned int m68k_bus_read_32(unsigned int a)
{
	if (M68K_BUS_ROM(a)) return m68k_bus_swap(*(unsigned int *)&ROM_DATA[a]);
	if (M68K_BUS_RAM(a)) return m68k_bus_swap(*(unsigned int *)&M68K_RAM[a & 0xffff]);
	return m68k_read_memory_32(a);
}

/* Instructions run from the cartridge or, anywhere in the upper half, from the work RAM */
static inline unsigned int m68k_bus_fetch_16(unsigned int a)
{
	return *(unsigned short *)(a & 0x800000 ? &M68K_RAM[a & 0xffff] : &ROM_DATA[a]);
}

static inline unsigned int m68k_bus_fetch_32(unsigned int a)
{
	return m68k_bus_swap(*(unsigned int *)(a & 0x800000 ? &M68K_RAM[a & 0xffff] : &ROM_DATA[a]));
}

static inline void m68k_bus_write_8(unsigned int a, unsigned int v)
{
	if (M68K_BUS_RAM(a)) M68K_RAM[(a & 0xffff) ^ 1] = v;
	else m68k_write_memory_8(a, v);
}

static inline void m68k_bus_write_16(unsigned int a, unsigned int v)
{
	if (M68K_BUS_RAM(a)) *(unsigned short *)&M68K_RAM[a & 0xffff] = v;
	else m68k_write_memory_16(a, v);
}

static inline void m68k_bus_write_32(unsigned int a, unsigned int v)
{
	if (M68K_BUS_RAM(a)) *(unsigned int *)&M68K_RAM[a & 0xffff] = m68k_bus_swap(v);
	else m68k_write_memory_32(a, v);
}

/* The names that the rest of Gwenesis uses */
#define FETCH8ROM(A)     (ROM_DATA[(A) ^ 1])
#define FETCH16ROM(A)    (*(unsigned short *)&ROM_DATA[A])
#define FETCH8RAM(A)     (M68K_RAM[((A) ^ 1) & 0xffff])
#define FETCH16RAM(A)    (*(unsigned short *)&M68K_RAM[(A) & 0xffff])
#define WRITE8RAM(A, V)  (M68K_RAM[((A) ^ 1) & 0xffff] = (V))
#define WRITE16RAM(A, V) (*(unsigned short *)&M68K_RAM[(A) & 0xffff] = (V))
