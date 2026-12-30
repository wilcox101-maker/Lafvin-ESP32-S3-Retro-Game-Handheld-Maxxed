/* A flat 16 MB memory for test_68000.c, in the place of m68k_bus.h */
#pragma once

extern unsigned char flat[0x1000000];

#define FLAT8(A) flat[(A) & 0xffffff]

static inline unsigned int m68k_bus_read_8(unsigned int a) { return FLAT8(a); }
static inline unsigned int m68k_bus_read_16(unsigned int a) { return FLAT8(a) << 8 | FLAT8(a + 1); }
static inline unsigned int m68k_bus_read_32(unsigned int a) { return m68k_bus_read_16(a) << 16 | m68k_bus_read_16(a + 2); }
static inline unsigned int m68k_bus_fetch_16(unsigned int a) { return m68k_bus_read_16(a); }
static inline unsigned int m68k_bus_fetch_32(unsigned int a) { return m68k_bus_read_32(a); }
static inline void m68k_bus_write_8(unsigned int a, unsigned int v) { FLAT8(a) = v; }
static inline void m68k_bus_write_16(unsigned int a, unsigned int v) { FLAT8(a) = v >> 8; FLAT8(a + 1) = v; }
static inline void m68k_bus_write_32(unsigned int a, unsigned int v) { m68k_bus_write_16(a, v >> 16); m68k_bus_write_16(a + 2, v); }
