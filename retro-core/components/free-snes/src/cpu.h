
#ifndef CPU_H
#define CPU_H

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include "saveload.h"

typedef struct Cpu Cpu;

struct Cpu {
  // reference to memory handler, for reading//writing
  void* mem;
  uint8_t memType; // used to define which type mem is
  // registers
  uint16_t a;
  uint16_t x;
  uint16_t y;
  uint16_t sp;
  uint16_t pc;
  uint16_t dp; // direct page (D)
  uint8_t k; // program bank (PB)
  uint8_t db; // data bank (B)
  // flags
  bool c;
  bool z;
  bool v;
  bool n;
  bool i;
  bool d;
  bool xf;
  bool mf;
  bool e;
  uint8_t align[3];
  // Anything here not 0: look before the next opcode. Tested as one word (cpu_attention)
  bool irqWanted;
  bool nmiWanted;
  // power state (WAI/STP)
  bool waiting;
  bool stopped;
  /* An instruction that runs before any interrupt, 1 << 24 | its address, or 0.
   * The CPU looks for interrupts before the last cycle of an instruction, so what
   * a write to $4200 or $420B lets through is taken one instruction later: Super
   * Ninja Boy clears its DMA flag there, WWF WrestleMania saves its $4200. */
  uint32_t uninterrupted;
  // internal use
  uint8_t cyclesUsed; // indicates how many cycles an opcode used
  uint8_t memOps; // bus accesses of the opcode: 2 dots each
  uint16_t spBreakpoint;
  bool in_emu;
};

_Static_assert(offsetof(Cpu, irqWanted) % 4 == 0 && offsetof(Cpu, stopped) == offsetof(Cpu, irqWanted) + 3,
               "cpu_attention reads irqWanted to stopped as one word");
typedef uint32_t __attribute__((may_alias)) CpuWord;
static inline bool cpu_attention(const Cpu* cpu) { return *(const CpuWord*) &cpu->irqWanted != 0; }

extern struct Cpu *g_cpu;
bool HookedFunctionRts(int is_long);

Cpu* cpu_init(void* mem, int memType);
void cpu_free(Cpu* cpu);
void cpu_reset(Cpu* cpu);
int cpu_runOpcode(Cpu* cpu);
int cpu_runSpan(Cpu* cpu, int dots);
#define CPU_RUN_OPCODE(cpu) cpu_runOpcode(cpu)
uint8_t cpu_getFlags(Cpu *cpu);
void cpu_setFlags(Cpu *cpu, uint8_t val);
void cpu_saveload(Cpu *cpu, SaveLoadFunc *func, void *ctx);
#endif
