
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include "snes_perf.h"
#include <stddef.h>


#include "apu.h"
#include "snes.h"
#include "spc.h"
#include "dsp.h"

#include "gw_malloc.h"

static const uint8_t bootRom[0x40] = {
  0xcd, 0xef, 0xbd, 0xe8, 0x00, 0xc6, 0x1d, 0xd0, 0xfc, 0x8f, 0xaa, 0xf4, 0x8f, 0xbb, 0xf5, 0x78,
  0xcc, 0xf4, 0xd0, 0xfb, 0x2f, 0x19, 0xeb, 0xf4, 0xd0, 0xfc, 0x7e, 0xf4, 0xd0, 0x0b, 0xe4, 0xf5,
  0xcb, 0xf4, 0xd7, 0x00, 0xfc, 0xd0, 0xf3, 0xab, 0x01, 0x10, 0xef, 0x7e, 0xf4, 0x10, 0xeb, 0xba,
  0xf6, 0xda, 0x00, 0xba, 0xf4, 0xc4, 0xf4, 0xdd, 0x5d, 0xd0, 0xdb, 0x1f, 0x00, 0x00, 0xc0, 0xff
};

Apu* apu_init(void) {
  /* jshsakura put Apu (~66 KB, mostly ARAM) on uncached AHB so SPC traffic
   * did not thrash the 16 KiB D-cache against WRAM/VRAM. This firmware's AHB
   * heap is only ~56 KiB, so DTCM is the replacement: zero-wait, not cached.
   * ABI ALLOC already zeroes (dtc_calloc). */
  Apu* apu = dtc_malloc(sizeof(Apu));
  if (!apu || (uintptr_t)apu == (uintptr_t)-1)
    return NULL;
  apu->spc = spc_init(apu);
  apu->dsp = dsp_init(apu->ram);
  return apu;
}

void apu_free(Apu* apu) {
  /* Apu + Spc/Dsp live on the DTCM bump — no free. */
  (void)apu;
}

/* LAZY SPC TIMERS. The three timers are a pure function of elapsed SPC
 * cycles; the sound program only observes them through $FD-$FF (counter
 * read, which also clears it) and changes them through $F1 (enable) and
 * $FA-$FC (target). So instead of advancing them after every opcode,
 * apu_timers_sync() advances them by the cycles elapsed since the last sync,
 * just before each of those accesses, the idle skip's Timer 0 test and a
 * savestate. A register access inside an opcode sees the state as of the
 * opcode's start in both versions (apu->cycles moves after the opcode), so
 * the result is the per-step update's, exactly.
 *
 * One closed form covers every case of a tick: the counter steps after
 * s0 = ((target - divider - 1) & 0xff) + 1 ticks (divider climbs, wrapping at
 * 256, until it equals target), then every `target` ticks (256 for target 0).
 * For divider < target that is the old total/target, total%target.
 *
 * The sync point is a static, not an Apu field: the struct layout (savestate,
 * the Thumb-2 engine's offsets) stays as it is. */
static uint32_t apu_timer_sync;

static void apu_timer_advance(Timer* t, int R, uint32_t n)
{
  uint32_t C = t->cycles;
  uint32_t ticks = (C < n) ? ((n - 1 - C) / (uint32_t)R + 1) : 0;
  if (!ticks) { t->cycles = (uint8_t)(C - n); return; }
  if (t->enabled) {
    uint32_t s0 = (((uint32_t)t->target - t->divider - 1) & 0xffu) + 1;
    if (ticks < s0) {
      t->divider = (uint8_t)(t->divider + ticks);
    } else {
      uint32_t period = t->target ? t->target : 256u;
      uint32_t rest = ticks - s0;
      t->counter = (uint8_t)((t->counter + 1 + rest / period) & 0xf);
      t->divider = (uint8_t)(rest % period);
    }
  }
  uint32_t lastK = C + (ticks - 1) * (uint32_t)R;
  t->cycles = (uint8_t)((uint32_t)R + lastK - n);   /* value after the last reload */
}

static inline void apu_timers_sync(Apu* apu)
{
  uint32_t n = apu->cycles - apu_timer_sync;
  if (!n) return;
  apu_timer_sync = apu->cycles;
  apu_timer_advance(&apu->timer[0], 128, n);
  apu_timer_advance(&apu->timer[1], 128, n);
  apu_timer_advance(&apu->timer[2], 16, n);
}

void apu_reset(Apu* apu) {
  apu->romReadable = true; // before resetting spc, because it reads reset vector from it
  spc_reset(apu->spc);
  dsp_reset(apu->dsp);
  memset(apu->ram, 0, sizeof(apu->ram));
  apu->dspAdr = 0;
  apu->cycles = 0;
  memset(apu->inPorts, 0, sizeof(apu->inPorts));
  memset(apu->outPorts, 0, sizeof(apu->outPorts));
  for(int i = 0; i < 3; i++) {
    apu->timer[i].cycles = 0;
    apu->timer[i].divider = 0;
    apu->timer[i].target = 0;
    apu->timer[i].counter = 0;
    apu->timer[i].enabled = false;
  }
  apu->cpuCyclesLeft = 7;
  apu->opcodeCycles = 0;
  apu->hist.count = 0;
  apu_timer_sync = apu->cycles;
  apu_epoch++;
}

void apu_saveload(Apu *apu, SaveLoadFunc *func, void *ctx) {
  apu_timers_sync(apu);                 /* a save writes the timers as of now */
  dsp_flush(apu->dsp);                  /* before the RAM: the echo is in it */
  SAVED_BYTES(offsetof(Apu, pad) + sizeof(apu->pad) - offsetof(Apu, ram), 65576);
  func(ctx, apu->ram, offsetof(Apu, pad) + sizeof(apu->pad) - offsetof(Apu, ram));
  apu_epoch++;
  apu_timer_sync = apu->cycles;         /* a load: the loaded timers are as of its cycles */
  dsp_saveload(apu->dsp, func, ctx);
  spc_saveload(apu->spc, func, ctx);
}


/* LAFVIN kit: WAITING LOOPS. A sound program spends most of its time asking a timer's
 * counter or a port whether it has changed. Each program does it in its own way, so the
 * loops are found while they run: after a jump back (a lap), if the registers are what
 * they were one lap ago and nothing has happened in between (apu_epoch), every further
 * lap is the same as this one, until a counter that was read steps or the main processor
 * writes a port. The second can only be between two calls of apu_run. So the laps that
 * fit before that are charged at once.
 *
 * apu_epoch counts what makes laps differ: a byte of the sound RAM or a port that got
 * another value, any other register written, a sound chip register read, a counter that
 * was not 0 (the read clears it), and a read where the echo writes. */
#ifndef APU_IDLE_SKIP
#define APU_IDLE_SKIP 1       /* 0: every lap runs, for tools/tests/snes/spc.c */
#endif
uint32_t apu_epoch;
static uint32_t apu_polled_epoch;
static uint8_t apu_polled;     /* the counters read since apu_polled_epoch began, all 0 */
typedef struct {
  uint32_t regs[4];            /* a x y sp pc and the flags, see spc.h */
  uint32_t epoch, cycles;
  uint8_t left;
} ApuLap;
static ApuLap apu_laps[8];
_Static_assert(offsetof(Spc, a) % 4 == 0 && offsetof(Spc, cyclesUsed) == offsetof(Spc, a) + 15, "ApuLap.regs");

/* After a jump back: how many cycles, at most n, can pass in whole laps */
static int apu_idleCycles(Apu* apu, int n) {
  Spc* spc = apu->spc;
  uint32_t regs[4];
  memcpy(regs, &spc->a, sizeof(regs));
  ApuLap* lap = &apu_laps[spc->pc & 7];
  if (apu_polled_epoch != apu_epoch) {
    apu_polled_epoch = apu_epoch;
    apu_polled = 0;
  }
  uint32_t length = apu->cycles - lap->cycles;
  bool same = lap->epoch == apu_epoch && lap->left == apu->cpuCyclesLeft && regs[1] == lap->regs[1] &&
              regs[0] == lap->regs[0] && regs[2] == lap->regs[2] && regs[3] == lap->regs[3];
  lap->cycles = apu->cycles;
  if (!same) {
    memcpy(lap->regs, regs, sizeof(regs));
    lap->epoch = apu_epoch;
    lap->left = apu->cpuCyclesLeft;
    return 0;
  }
  if (length == 0 || length > (uint32_t)n)
    return 0;
  if (apu_polled) {
    apu_timers_sync(apu);
    for (int i = 0; i < 3; i++) {
      const Timer* t = &apu->timer[i];
      if (!(apu_polled & 1 << i))
        continue;
      if (t->counter)
        return 0;
      if (t->enabled) {
        /* the counter steps one cycle after this many: see apu_timer_advance */
        int until = t->cycles + (((uint32_t)t->target - t->divider - 1) & 0xffu) * (i == 2 ? 16 : 128);
        if (n > until)
          n = until;
      }
    }
    if (length > (uint32_t)n)
      return 0;
  }
  n = n / length * length;
  lap->cycles += n;
  return n;
}

/* Time passes: the sound chip makes a sample at every multiple of 32 in [cycles, cycles + n).
 * The timers follow at their registers, apu_timers_sync. */
static inline void apu_pass(Apu* apu, int n) {
  uint32_t start = apu->cycles, end = start + (uint32_t)n;
  int samples = ((end + 31u) >> 5) - ((start + 31u) >> 5);
  if (samples)
    dsp_cycles(apu->dsp, samples);
  apu->cycles = end;
}

/* Advance the APU by `cyclesToRun` SPC cycles, opcode by opcode.
 * An opcode takes effect when its time is over, not when it begins: a port
 * access comes in its last cycles, and handshakes without a pause between
 * two values depend on that (Rendering Ranger R2). A taken branch then
 * leaves its extra cycles. */
void apu_run(Apu* apu, int cyclesToRun) {
  while (cyclesToRun > 0) {
    if (apu->cpuCyclesLeft == 0)
      apu->cpuCyclesLeft = apu->opcodeCycles = spc_nextCycles(apu->spc);
    int step = apu->cpuCyclesLeft < cyclesToRun ? apu->cpuCyclesLeft : cyclesToRun;
    apu_pass(apu, step);
    cyclesToRun -= step;
    apu->cpuCyclesLeft -= (uint8_t)step;
    if (apu->cpuCyclesLeft == 0 && apu->opcodeCycles) {
      int base = apu->opcodeCycles;
      uint16_t pc = apu->spc->pc;
      apu->opcodeCycles = 0;
      apu->cpuCyclesLeft = spc_runOpcode(apu->spc) - base;
      if (APU_IDLE_SKIP && apu->spc->pc < pc && cyclesToRun > 0) {
        int idle = apu_idleCycles(apu, cyclesToRun);
        if (idle) {
          apu_pass(apu, idle);
          cyclesToRun -= idle;
        }
      }
    }
  }
}

uint8_t apu_cpuRead(Apu* apu, uint16_t adr) {
  switch(adr) {
    case 0xf0:
    case 0xf1:
    case 0xfa:
    case 0xfb:
    case 0xfc: {
      return 0;
    }
    case 0xf2: {
      return apu->dspAdr;
    }
    case 0xf3: {
      apu_epoch++;
      return dsp_read(apu->dsp, apu->dspAdr & 0x7f);
    }
    case 0xf4:
    case 0xf5:
    case 0xf6:
    case 0xf7:
    case 0xf8:
    case 0xf9: {
      return apu->inPorts[adr - 0xf4];
    }
    case 0xfd:
    case 0xfe:
    case 0xff: {
      apu_timers_sync(apu);
      uint8_t ret = apu->timer[adr - 0xfd].counter;
      apu->timer[adr - 0xfd].counter = 0;
      if (ret) apu_epoch++;
      else apu_polled |= 1 << (adr - 0xfd);
      return ret;
    }
  }
  if(apu->romReadable && adr >= 0xffc0) {
    return bootRom[adr - 0xffc0];
  }
  if (apu->dsp->watch[adr >> 8] & DSP_WATCH_ECHO_AREA) {
    dsp_touch(apu->dsp, adr, DSP_WATCH_ECHO_WRITE);
    apu_epoch++;
  }
  return apu->ram[adr];
}

void apu_cpuWrite(Apu* apu, uint16_t adr, uint8_t val) {
  if (adr >= 0xf0 && adr < 0x100 && !(adr >= 0xf4 && adr < 0xf8 && apu->outPorts[adr - 0xf4] == val))
    apu_epoch++;
  switch(adr) {
    case 0xf0: {
      break; // test register
    }
    case 0xf1: {
      apu_timers_sync(apu);
      for(int i = 0; i < 3; i++) {
        if(!apu->timer[i].enabled && (val & (1 << i))) {
          apu->timer[i].divider = 0;
          apu->timer[i].counter = 0;
        }
        apu->timer[i].enabled = val & (1 << i);
      }
      if(val & 0x10) {
        apu->inPorts[0] = 0;
        apu->inPorts[1] = 0;
      }
      if(val & 0x20) {
        apu->inPorts[2] = 0;
        apu->inPorts[3] = 0;
      }
      apu->romReadable = val & 0x80;
      break;
    }
    case 0xf2: {
      apu->dspAdr = val;
      break;
    }
    case 0xf3: {
      int i = apu->hist.count;
      if (i != 256) {
        apu->hist.count = i + 1;
        apu->hist.addr[i] = (uint8_t)apu->dspAdr;
        apu->hist.val[i] = val;
      }
      if(apu->dspAdr < 0x80) dsp_write(apu->dsp, apu->dspAdr, val);
      break;
    }
    case 0xf4:
    case 0xf5:
    case 0xf6:
    case 0xf7: {
      apu->outPorts[adr - 0xf4] = val;
      break;
    }
    case 0xf8:
    case 0xf9: {
      apu->inPorts[adr - 0xf4] = val;
      break;
    }
    case 0xfa:
    case 0xfb:
    case 0xfc: {
      apu_timers_sync(apu);
      apu->timer[adr - 0xfa].target = val;
      break;
    }
  }
  if (apu->dsp->watch[adr >> 8] & DSP_WATCH_ECHO_AREA)
    dsp_touch(apu->dsp, adr, DSP_WATCH_ECHO_WRITE);
  if (apu->ram[adr] == val)
    return;
  if (apu->dsp->watch[adr >> 8])
    dsp_touch(apu->dsp, adr, 0xff);
  apu->ram[adr] = val;
  apu_epoch++;
}
