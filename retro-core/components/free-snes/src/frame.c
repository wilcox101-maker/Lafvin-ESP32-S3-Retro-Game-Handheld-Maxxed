#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include "snes.h"
#include "sa1.h"
#include "gsu.h"
#include "spin_skip.h"
#include "idle_skip.h"
#include "snes_perf.h"
bool g_fail;
int CpuOpcodeHook(uint32_t addr) { return 0; }
bool HookedFunctionRts(int level) { return false; }
static Snes *g_the_snes;
void RtlApuWrite(uint32_t adr, uint8_t val) { snes_catchupApu(g_the_snes); g_the_snes->apu->inPorts[adr & 3] = val; }
void wdog_refresh(void) {}
uint16_t gsu_sfr_peek(void) { return 0; } /* no Super FX chip here, see README.md */
/* ---- event loop (verbatim from main_snes.c of snes-retro-go-sd) ------------ */
#define SNES_ITCM_SCHED
#define SNES_ITCM_IDLE

/* Keep the scheduler in ITCM with cpu_runOpcode. At -O3 gcc already inlines
 * these into app_main_snes (also ITCM); the section is the safety net if a
 * call is not inlined. -ffunction-sections drops a section attribute that is
 * only on the definition, so it is on the prototype too. */
static int dots_to_next_event(Snes *s) SNES_ITCM_SCHED;
static void apply_irq_match(Snes *s) SNES_ITCM_SCHED;
static int run_one_opcode(Snes *s) SNES_ITCM_SCHED;
static void cpu_tick(Snes *s) SNES_ITCM_SCHED;
static void run_dots(Snes *s, int dots) SNES_ITCM_SCHED;
static void run_frame_events(Snes *s) SNES_ITCM_SCHED;


static int SNES_ITCM_SCHED dots_to_next_event(Snes *s) {
  int h = s->hPos;
  if (h == 0 || h == 512 || h == 1024) return 0;
  if (s->hIrqEnabled && h == s->hTimer * 4) return 0;
  int next = 1362;
  if (h < 512)       next = 512;
  else if (h < 1024) next = 1024;
  if (s->hIrqEnabled) {
    int t = s->hTimer * 4;
    if (t > h && t < next) next = t;
  }
  return next - h;
}

static void SNES_ITCM_SCHED apply_irq_match(Snes *s) {
  if (!(s->hIrqEnabled || s->vIrqEnabled)) return;
  if (s->vIrqEnabled && s->vPos != s->vTimer) return;
  if (s->hIrqEnabled) {
    if (s->hPos != s->hTimer * 4) return;
  } else {
    /* V-IRQ only is an edge at the start of vTimer (snes_handle_pos_stuff
     * at hPos==0). Re-asserting every opcode holds TIMEUP after the handler
     * reads $4211, so RTI immediately re-enters IRQ. TMZ's message box uses
     * that pair (F80E then F89A on $4209) and collapsed to one scanline. */
    return;
  }
  s->inIrq = true;
  s->cpu->irqWanted = true;
}

/* One real interpreter call, with the spin learner watching (harness-identical:
 * tools/snes_spin compiles the same spin_skip.c and gates skip-off vs skip-on to
 * bit-identical state+audio hashes). */
static int SNES_ITCM_SCHED run_one_opcode(Snes *s) {
  Cpu *cpu = s->cpu;
  s->cpuMemOps = 0;
  int cycles = CPU_RUN_OPCODE(cpu);
  /* 6*cycles + 2*memOps -- identical to the old 8-per-access charge plus
   * (cycles - memOps)*6, but paid once instead of on every bus access. */
  s->cpuCyclesLeft += cycles * 6 + s->cpuMemOps * 2;
  return cycles;
}

static void SNES_ITCM_SCHED cpu_tick(Snes *s) {
  if (dma_cycle(s->dma)) return;
  if (s->cpuCyclesLeft == 0) {
    run_one_opcode(s);
  }
  s->cpuCyclesLeft -= 2;
}

/* The engine's batch entry (snes_thumb2.S): run_dots' per-opcode loop for as
 * long as consecutive opcodes end inside the span. Off in PERF_CPU builds,
 * whose per-opcode probes it would bypass. */
/* run_one_opcode for run_dots: the same opcode and charge, returned instead
 * of added to s->cpuCyclesLeft, which run_dots keeps in a register. */
static inline uint32_t SNES_ITCM_SCHED run_one_opcode_charge(Snes *s) {
  Cpu *cpu = s->cpu;
  s->cpuMemOps = 0;
  int cycles = CPU_RUN_OPCODE(cpu);
  return (uint32_t)cycles * 6 + (uint32_t)s->cpuMemOps * 2;
}

/* SNES_IDLE_WAI: the WAI fast-forward below run_dots' engine fallback, for a
 * CPU that really halts (WAI with no interrupt pending). None of the eight
 * host A/B runs reached it -- Donkey Kong Country's WAI always has a masked
 * IRQ pending and is skipped as an idle loop instead -- so its first check is
 * PROF/idle's wai_dots on the device. =0 builds without it. */
#define SNES_IDLE_WAI 1
/* The idle-loop span runner (see snes/idle_skip.h), called once per span when
 * the pc is inside the armed loop. It never executes the loop's opcodes on the
 * fast path; it only decides whether the rest of the span is a whole number of
 * proven laps, advances those, and hands the span back to run_dots, whose
 * engine runs whatever is left (the partial lap) at full speed.
 *
 * The proof is a lap observed once: from an instruction boundary in the loop,
 * the CPU came back to the same boundary with the same registers, flags,
 * pending-interrupt state and polled WRAM. The machine state recurred, the loop
 * writes nothing (by decode) and nothing else can write inside a span (no DMA,
 * no interrupt: both bail here), so from that state every lap is that lap
 * again, charge included. The state at EVERY boundary of the observed lap is
 * kept, so a span that starts anywhere in the loop is checked at once.
 *
 * Proving costs one interpreted lap, so it is tried at most twice a frame (the
 * budget is refilled at the NMI) and only when the stored proof does not match;
 * a waiting game's idle state is the same frame after frame, so in practice it
 * is proven once per site.
 *
 * Exactness: k laps of L dots are one add of k*L to hPos and apuDotsAccum,
 * which are plain sums until the next opcode reads them, and no opcode runs in
 * the skipped laps. The span then continues from the same boundary in the same
 * state, exactly where the opcode-by-opcode path would be after those laps. */
/* Can apply_irq_match() raise the H-IRQ anywhere in the next `dots` from
 * hPos? It matches only when hPos lands exactly on hTimer*4 (on the V-IRQ line
 * if V-IRQ is on too), and dots_to_next_event ends every span at that
 * position, so this is normally false -- but it is asked, not assumed. */
static inline bool idle_hirq_in(const Snes *s, uint16_t hpos, int dots) {
  if (!s->hIrqEnabled) return false;
  if (s->vIrqEnabled && s->vPos != s->vTimer) return false;
  return (unsigned)(s->hTimer * 4 - hpos) <= (unsigned)dots;
}

/* the CPU state that has to recur, at one boundary: see IdleState */
static inline void idle_state(const Snes *s, IdleState *st) {
  st->pc = s->cpu->pc;
  memcpy(st->img, &s->cpu->a, IDLE_IMG_LEN);
}
/* Plain aligned loads, no memcpy: gcc turns a 4-byte memcpy from a pointer it
 * cannot prove aligned into a CALL, and twelve of those (through a veneer out
 * of ITCM) were ~600 of the 620 cycles this took per span on the device. Both
 * images keep a..db halfword-aligned and the flags (from c) word-aligned --
 * asserted in idle_skip.c. */
typedef uint16_t __attribute__((may_alias)) idle_u16;
typedef uint32_t __attribute__((may_alias)) idle_u32;
/* mx, my: the site's img_mx / img_my, the X and Y it depends on */
static inline bool idle_img_eq(const uint8_t *p, const uint8_t *q, uint32_t mx, uint32_t my) {
  const idle_u16 *ph = (const idle_u16 *)p, *qh = (const idle_u16 *)q;
  const idle_u32 *pw = (const idle_u32 *)(p + 14), *qw = (const idle_u32 *)(q + 14);
  uint32_t d = (uint32_t)(ph[0] ^ qh[0]) | ((ph[1] ^ qh[1]) & mx) | ((ph[2] ^ qh[2]) & my) |
               (uint32_t)(ph[3] ^ qh[3]) | (uint32_t)(ph[4] ^ qh[4]) | (uint32_t)(ph[5] ^ qh[5]) |
               (uint32_t)(ph[6] ^ qh[6]);
  d |= (pw[0] ^ qw[0]) | (pw[1] ^ qw[1]) | (pw[2] ^ qw[2]) | (uint32_t)(p[26] ^ q[26]);
  return d == 0;
}
/* Put a stored boundary image back into the CPU (the inverse of idle_state),
 * with the same aligned halfword/word accesses as idle_img_eq. An X or Y the
 * lap never touches (the site's img_mx / img_my 0) stays the CPU's. */
static inline void idle_img_put(Cpu *cpu, const IdleState *st, uint32_t mx, uint32_t my) {
  idle_u16 *dh = (idle_u16 *)&cpu->a;
  const idle_u16 *sh = (const idle_u16 *)st->img;
  idle_u32 *dw = (idle_u32 *)((uint8_t *)&cpu->a + 14);
  const idle_u32 *sw = (const idle_u32 *)(st->img + 14);
  dh[0] = sh[0];
  dh[1] = (uint16_t)((sh[1] & mx) | (dh[1] & ~mx));
  dh[2] = (uint16_t)((sh[2] & my) | (dh[2] & ~my));
  dh[3] = sh[3]; dh[4] = sh[4]; dh[5] = sh[5]; dh[6] = sh[6];
  dw[0] = sw[0]; dw[1] = sw[1]; dw[2] = sw[2];
  ((uint8_t *)&cpu->a)[26] = st->img[26];
}
static inline bool idle_state_eq(const IdleState *p, const IdleState *q) {
  return p->pc == q->pc && idle_img_eq(p->img, q->img, 0xffff, 0xffff);
}
/* a byte of the loop's read set: WRAM, or memory the SA-1 shares (IDLE_MEM_SA1) */
static inline uint8_t idle_peek(const Snes *s, uint32_t off) {
  if (off & IDLE_MEM_SA1) {
    /* I-RAM and the 65816's BW-RAM window straight from their pointers, as
     * sa1_peek reads them (the window only from an 8 KB BW-RAM up, where
     * g_sa1_bwwin is the same block): a call into the SA-1 overlay per byte
     * was ~1,000 a frame in Kirby Super Star */
    const uint16_t a = (uint16_t)off;
    if (!(off & 0x400000)) {                           /* banks $00-$3F, $80-$BF */
      if ((a & 0xf800) == 0x3000) return g_sa1_iram[a & 0x7ff];
      if ((a & 0xe000) == 0x6000 && g_sa1_bwmask >= 0x1fff) return g_sa1_bwwin[a & 0x1fff];
    }
    return sa1_peek(s->cart->sa1, (uint8_t)(off >> 16), a);
  }
  return s->ram[off];
}
static inline bool idle_mem_eq(const Snes *s, const uint8_t *m) {
  for (int i = 0; i < g_idle.npmem; i++) if (idle_peek(s, g_idle.pmem_off[i]) != m[i]) return false;
  return true;
}
/* On an SA-1 cart the CPU runs beside the SA-1, which may write what a loop
 * reads or raise its IRQ at any moment. Laps are skipped only while it sleeps
 * in a proven wait loop (sa1.c): then it changes nothing until the 65816 does
 * something, which an idle loop never does inside a span. */
static inline bool idle_sa1_quiet(const Snes *s) {
  return !s->cart->sa1 || (*g_sa1_hold && !*g_sa1_cc1);   /* sa1_asleep, without the call */
}
/* the SA-1 up to this dot before an opcode, as run_dots does */
static inline void idle_sa1_sync(Snes *s) {
  (void)s;
}

/* A $4210 read is constant only while the NMI flag is clear AND not on the
 * line before vblank, where a read late in its instruction sees the flag
 * (snes_readReg models that). */
static inline bool idle_rdnmi_live(const Snes *s) {
  return s->inNmi || s->vPos + 1 == ((s->ppu && s->ppu->overscan) ? 240 : 225);
}

/* A boundary where the idle state can hold: nothing pending that the CPU would
 * take, no real WAI halt (that is the scheduler's own skip), the decode
 * environment unchanged, the pc in the loop. */
static inline bool idle_boundary_ok(const Snes *s) {
  const Cpu *cpu = s->cpu;
  const IdleSkip *g = &g_idle;
  if (cpu->nmiWanted || (cpu->irqWanted && !cpu->i) || cpu->stopped) return false;
  if (cpu->waiting && !cpu->irqWanted) return false;
  if (s->vIrqEnabled && s->vPos == s->vTimer) return false;
  if (cpu->k != g->bank && cpu->k != g->bank_alt) return false;
  if ((uint16_t)(cpu->pc - g->head) > g->len) return false;
  if (!idle_env_ok(cpu, g)) return false;
  if (g->rdnmi && idle_rdnmi_live(s)) return false;   /* $4210 not constant here */
  return true;
}

/* A boundary check for the accumulator measuring/align lap only: keeps the
 * interrupt / halt / vIRQ guards, but drops the pc-in-loop-range test, because
 * an accumulator body may call a subroutine (TMNT's per-lap JSL) that leaves
 * the [head,head+len] window and returns. The lap is still bounded by `cap`
 * and only counts once it returns to head, and the WRAM precondition proves the
 * call is on its idle (no-write, no-I/O) path, so roaming out of range is safe. */
static inline bool idle_accum_lap_ok(const Snes *s) {
  const Cpu *cpu = s->cpu;
  if (cpu->nmiWanted || (cpu->irqWanted && !cpu->i) || cpu->stopped) return false;
  if (cpu->waiting && !cpu->irqWanted) return false;
  if (s->vIrqEnabled && s->vPos == s->vTimer) return false;
  return true;
}

/* run_dots' consume step, on the Snes fields */
static inline void idle_consume(Snes *s, int *dots) {
  int step;
  if (s->cpuCyclesLeft >= 2) {
    step = s->cpuCyclesLeft;
    if (step > *dots) step = *dots;
    s->cpuCyclesLeft = (uint8_t)(s->cpuCyclesLeft - step);
  } else {
    step = 2;
    s->cpuCyclesLeft = (uint8_t)(s->cpuCyclesLeft - 2);
  }
  s->apuDotsAccum += step;
  s->hPos += step; *dots -= step;
}

/* One opcode for real, as run_dots' ordinary path runs it, consumed. False
 * when that leaves the CPU off an opcode boundary inside the span: a DMA
 * started (run_dots' started_dma step taken; the burst is run_dots' to run),
 * or the span ran out. charge: the opcode's. */
__attribute__((noinline))
static bool idle_step(Snes *s, int *dots, uint32_t *charge) {
  idle_sa1_sync(s);
  apply_irq_match(s);
  const uint32_t c = run_one_opcode_charge(s);
  *charge = c;
  s->cpuCyclesLeft = (uint8_t)(s->cpuCyclesLeft + c);
  if (s->dma->dmaBusy || s->dma->hdmaTimer > 0) {
    s->cpuCyclesLeft = (uint8_t)(s->cpuCyclesLeft - 2);
    s->apuDotsAccum += 2; s->hPos += 2; *dots -= 2;
    return false;
  }
  while (s->cpuCyclesLeft && *dots > 0) idle_consume(s, dots);
  return !s->cpuCyclesLeft && *dots > 0;
}

/* Observe one lap from the current boundary, opcode by opcode exactly as
 * run_dots' ordinary path would run it. Returns true if it came back to the
 * starting boundary in the starting state, filling the proof. On any other
 * outcome the opcodes it ran are simply the span's own, already accounted. */
__attribute__((noinline))
static bool idle_prove(Snes *s, int *dots) {
  IdleSkip *g = &g_idle;
  IdleState start, cur;
  uint8_t mem[IDLE_MAX_MEM + IDLE_MAX_IDX * 2];
  if (!idle_code_ok(s, g) || !idle_prepare_reads(s, g)) return false;
  idle_state(s, &start);
  for (int i = 0; i < g->npmem; i++) mem[i] = idle_peek(s, g->pmem_off[i]);
  uint16_t sfr0 = g->gsu_poll ? gsu_sfr_peek() : 0;
  IdleState seen[IDLE_MAX_STATES];
  uint8_t seen_ch[IDLE_MAX_STATES];
  int nseen = 0;
  uint32_t lap = 0;
  bool again = true;
  for (;;) {
    if (nseen == IDLE_MAX_STATES) return false;
    idle_state(s, &seen[nseen++]);
    uint32_t c;
    const bool on = idle_step(s, dots, &c);
    lap += c;
    seen_ch[nseen - 1] = (uint8_t)c;
    if (!on) return false;
    if (!idle_boundary_ok(s) || lap > 4000) return false;
    idle_state(s, &cur);
    if (cur.pc == start.pc) {
      if (!idle_mem_eq(s, mem)) return false;
      if (!idle_state_eq(&cur, &start)) {
        /* a flag the first lap set again from what it read (BIT $4212's V,
         * set in another part of the line): one more lap, from here */
        if (!again) return false;
        again = false;
        start = cur; nseen = 0; lap = 0;
        if (g->gsu_poll) sfr0 = gsu_sfr_peek();
        continue;
      }
      if (g->gsu_poll) {
        /* The bits of the GSU status the polling instruction can observe:
         * BIT sets only N/V (bits 15/14, or 7/6 of the byte read) and Z from
         * A & value, with A as it was at that instruction; any other read
         * loads or compares the whole value. A lap only recurs if they held. */
        int j;
        for (j = 0; j < nseen; j++) if (seen[j].pc == g->gsu_pc) break;
        if (j == nseen) return false;
        const uint16_t a = (uint16_t)(seen[j].img[0] | seen[j].img[1] << 8);
        uint16_t m = g->gsu_bit ? (uint16_t)(g->gsu_w == 2 ? 0xC000 | a : 0xC0 | (a & 0xff))
                                : (uint16_t)(g->gsu_w == 2 ? 0xFFFF : 0x00FF);
        if (g->gsu_w == 1 && g->gsu_base == 0x3031) m = (uint16_t)(m << 8);
        if ((gsu_sfr_peek() & m) != (sfr0 & m)) return false;
        g->gsu_mask = m;
        g->gsu_snap = (uint16_t)(sfr0 & m);
        g->gsu_hmask = g->gsu_and ? (uint16_t)(m & g->gsu_and) : m;
        g->gsu_hsnap = (uint16_t)(sfr0 & g->gsu_hmask);
      }
      for (int i = 0; i < nseen; i++) { g->st[i] = seen[i]; g->ch[i] = seen_ch[i]; }
      g->nst = (uint8_t)nseen;
      if (g->hvbjoy) g->hvb_val = snes_hvbjoy_at(s, s->hPos);   /* what the lap read (constant in the span) */
      for (int i = 0; i < g->npmem; i++) g->smem[i] = mem[i];
      g->lap = lap;
      g->snap_ok = true;
      g->sched_i = 0;
      return true;
    }
  }
}

/* The cold half: prove a lap from here (one interpreted lap) and, if it
 * proves, take the rest of the span in whole laps. In RAM: it runs at most
 * twice a frame. */
static int idle_skip_laps(Snes *s, int dots);
__attribute__((noinline))
static int idle_prove_span(Snes *s, int dots) {
  uint8_t *budget = g_idle.gsu_poll ? &g_idle_gsu_budget : &g_idle_budget;
  if (*budget == 0 || !idle_boundary_ok(s)) return dots;
  (*budget)--;
  if (!idle_prove(s, &dots)) return dots;
  return idle_skip_laps(s, dots);
}

/* Run opcodes for real, as run_dots' ordinary path does, until the CPU is at
 * the armed loop's head (at most the rest of one lap; any DMA, the loop being
 * left, or the span running out stops it). Out of the ITCM skip, with the
 * interpreter that runs the opcodes: it only runs for a GSU poll whose status
 * moved in bits the loop drops (idle_skip_laps). */
__attribute__((noinline))
static int idle_align_head(Snes *s, int dots) {
  Cpu *cpu = s->cpu;
  const IdleSkip *g = &g_idle;
  for (int cap = IDLE_MAX_STATES; cpu->pc != g->head; ) {
    if (--cap < 0 || (uint16_t)(cpu->pc - g->head) > g->len) return dots;
    uint32_t c;
    if (!idle_step(s, &dots, &c)) return dots;
  }
  return dots;
}

/* The hot half, once per span while the pc is in the armed loop, so it lives
 * in ITCM. In RAM it measured 418 cycles a call on the device
 * (251K a frame of Zelda gameplay, more than the laps it skipped): ~60
 * instructions, the rest fetch stalls, because the engine and the PPU evict it
 * from the I-cache between spans. A stored boundary image was taken where the
 * idle state held, so an equal image (bank, flags, M/X/E, DB, DP and the
 * interrupt state included) is that state again: no separate boundary test. */
/* Returns the dots left after the skipped laps, or -1-dots when no stored lap
 * matches here (the caller may then try to prove one). */
static int SNES_ITCM_IDLE idle_skip_laps(Snes *s, int dots) {
  IdleSkip *g = &g_idle;
  if (!g->snap_ok) return dots;
  if (g->rdnmi && idle_rdnmi_live(s)) return dots; /* the loop is about to see the flag */
  /* the GSU status the loop watches moved (GO cleared, IRQ set): the loop is
   * about to leave, so no lap to skip and none worth a proof. Only bits the
   * loop drops before its head moved (the GSU's flags, while it runs): the
   * laps are the same, but the stored mid-lap states hold the old status, so
   * only whole laps from the head (below). */
  bool exact = true;
  if (g->gsu_poll) {
    const uint16_t v = gsu_sfr_peek();
    if ((v & g->gsu_hmask) != g->gsu_hsnap) return dots;
    exact = (v & g->gsu_mask) == g->gsu_snap;
  }
  if (g->code_ram && !idle_code_ok(s, g)) {        /* its code was overwritten: drop it */
    g->snap_ok = false; g->head = 0xffff; g->len = 0;
    return dots;
  }
  for (int i = 0; i < g->npmem; i++) if (idle_peek(s, g->pmem_off[i]) != g->smem[i]) return -1 - dots;
  Cpu *cpu = s->cpu;
  uint16_t pc = cpu->pc;
  if (!exact && pc != g->head) {
    /* mid-lap: run the rest of this lap for real, then skip from the head */
    dots = idle_align_head(s, dots);
    if (dots <= 0 || cpu->pc != g->head || s->cpuCyclesLeft) return dots;
    pc = g->head;
  }
  for (int i = 0; i < g->nst; i++) {
    if (g->st[i].pc != pc) continue;
    if (!idle_img_eq((const uint8_t *)&cpu->a, g->st[i].img, g->img_mx, g->img_my)) return exact ? -1 - dots : dots;
    const int L = (int)g->lap;
    const int k = dots / L;
    uint32_t adv = (uint32_t)(k * L);
    dots -= k * L;
    g_idle_stats.laps += (uint32_t)k;
    g_idle_stats.ff_dots += adv;
    if (!exact) {
      /* whole laps only: the CPU stays at the head in the head's state, and
       * the interpreter runs what is left of the span */
      s->hPos = (uint16_t)(s->hPos + adv);
      s->apuDotsAccum += adv;
      return dots;
    }
    /* The partial lap that is left: step it boundary by boundary from the
     * stored lap instead of handing it to the engine. An opcode takes effect
     * when it starts and is then consumed, so starting the one at boundary i
     * means the CPU becomes boundary i+1's state, charged ch[i], consumed as
     * run_dots would (step = what is left of it, capped by the span). The
     * loop reads no I/O and no H-IRQ can match in this span, so nothing
     * observes the order. Ends with cpuCyclesLeft holding any part of the
     * last opcode the span did not reach, exactly as the engine leaves it. */
    uint32_t left = 0;
    while (dots > 0) {
      const int j = i + 1 == g->nst ? 0 : i + 1;
      idle_img_put(cpu, &g->st[j], g->img_mx, g->img_my);
      cpu->pc = g->st[j].pc;
      left = g->ch[i];
      uint32_t step = left < (uint32_t)dots ? left : (uint32_t)dots;
      left -= step;
      adv += step;
      dots -= (int)step;
      i = j;
    }
    s->hPos = (uint16_t)(s->hPos + adv);
    s->apuDotsAccum += adv;
    s->cpuCyclesLeft = (uint8_t)left;
    return dots;
  }
  return -1 - dots;
}

/* A decoded accumulator (acc_n, idle_skip.h) in a span: all of it native. Its
 * instructions are known (idle_skip.c accum_decode) and so is each one's
 * charge (ch[], idle_accum_measure), so the span is stepped from wherever in
 * the lap it starts, the way idle_skip_laps steps a stored lap: an opcode
 * takes effect when it starts and is then consumed, the last one the span
 * does not reach left in cpuCyclesLeft. Whole laps from the head are only the
 * add (x += y + carry, cpu_adc's 16-bit binary path). Inside the span nothing
 * else runs that could see the order: no interrupt, H-IRQ or DMA (checked
 * here and in idle_run_span), the SA-1 runs at none of the loop's reads (it
 * reads WRAM only), and while [f] == 0 the BNE is not taken. */
static inline uint16_t idle_wram16(const Snes *s, uint16_t a) {
  return (uint16_t)(s->ram[a] | s->ram[a + 1] << 8);
}

static int SNES_ITCM_IDLE idle_accum_native(Snes *s, int dots) {
  Cpu *cpu = s->cpu;
  IdleSkip *g = &g_idle;
  if (cpu->e || cpu->mf || cpu->d || cpu->nmiWanted || (cpu->irqWanted && !cpu->i) || cpu->stopped ||
      cpu->waiting || (cpu->k != g->bank && cpu->k != g->bank_alt))
    return dots;
  if (g->acc_pre_w && idle_wram16(s, (uint16_t)g->acc_pre_off)) return dots;   /* the BNE is taken */
  unsigned i = g->acc_at[(uint16_t)(cpu->pc - g->head)];
  if (i >= g->acc_n) return dots;                    /* not an instruction's start */
  /* the operands are DP's at the decode: after the in-loop TCD it is 0 */
  if (cpu->dp != g->dp && !(g->acc_op[0] == IDLE_ACC_LDA0 && i <= 1)) return dots;
  /* GCC: the CPU in locals, stored once at the end, where writing cpu->a and
   * the flags at each opcode would be the plain way. A store through ram[]
   * (uint8_t) may alias anything to the compiler, so that way every field was
   * stored and s->ram and the fields reloaded after each opcode. For the same
   * reason of register pressure, adv (the dots taken, = dots0 - dots) and
   * left (set only where the span ends) are not kept per opcode, and N/Z are
   * one value (nzv, 0x10000 = untouched). This is about the code GCC makes,
   * not about the result: check the step loop's disassembly before
   * simplifying, and again with another GCC. */
  uint8_t *const ram = s->ram;
  const unsigned n = g->acc_n;
  const uint32_t x = g->acc_dest, y = g->acc_add, f = (uint16_t)g->acc_pre_off;
  uint32_t a = cpu->a, c = cpu->c, v = cpu->v, dp = cpu->dp;
  uint32_t nzv = 0x10000;                            /* the value N and Z are of; 0x10000: as they were */
  uint32_t left = 0, laps = 0;
  const int dots0 = dots;
#define IDLE_RD16(p) ((uint32_t)ram[p] | (uint32_t)ram[(p) + 1] << 8)
  for (int whole = 0;; whole = 1) {
    /* opcode by opcode: to the head first, then what is left after the laps */
    while (whole || i != 0) {
      switch (g->acc_op[i]) {
        case IDLE_ACC_LDA0: a = 0; nzv = 0; break;
        case IDLE_ACC_TCD:  dp = a; nzv = a; break;
        case IDLE_ACC_LDAF: a = IDLE_RD16(f); nzv = a; break;
        case IDLE_ACC_LDAX: a = IDLE_RD16(x); nzv = a; break;
        case IDLE_ACC_ADC: {                         /* cpu_adc, 16-bit binary */
          const uint32_t m = IDLE_RD16(y), r = a + m + c;
          v = (~(a ^ m) & (m ^ r) & 0x8000u) != 0;
          c = r >> 16;
          a = r & 0xffffu;
          nzv = a;
          break;
        }
        case IDLE_ACC_STA:  ram[x] = (uint8_t)a; ram[x + 1] = (uint8_t)(a >> 8); break;
        default: break;                              /* BNE not taken, BRA */
      }
      const int ch = g->ch[i];
      i = i + 1 == n ? 0 : i + 1;
      if (ch >= dots) {                              /* the span ends in this opcode */
        left = (uint32_t)(ch - dots);
        dots = 0;
        break;
      }
      dots -= ch;
    }
    if (whole || dots == 0) break;
    const int L = (int)g->lap;
    if (dots >= L) {                                 /* at the head, nothing left over */
      const int k = dots / L;
      const uint32_t m = IDLE_RD16(y);
      uint32_t r = IDLE_RD16(x);                     /* each lap: LDA x / ADC y / STA x */
      for (int j = 0; j < k; j++) {
        const uint32_t t = r + m + c;
        v = (~(r ^ m) & (m ^ t) & 0x8000u) != 0;
        c = t >> 16;
        r = t & 0xffffu;
      }
      ram[x] = (uint8_t)r;
      ram[x + 1] = (uint8_t)(r >> 8);
      a = r; nzv = r;
      dots -= k * L;
      laps = (uint32_t)k;
      if (dots == 0) break;
    }
  }
#undef IDLE_RD16
  const uint32_t adv = (uint32_t)(dots0 - dots);   /* the span's dots: left is the next span's */
  cpu->a = (uint16_t)a;
  cpu->c = c != 0;
  cpu->v = v != 0;
  cpu->dp = (uint16_t)dp;
  if (nzv <= 0xffffu) { cpu->z = nzv == 0; cpu->n = (nzv & 0x8000u) != 0; }
  cpu->pc = (uint16_t)(g->head + g->acc_off[i]);
  s->hPos = (uint16_t)(s->hPos + adv);
  s->apuDotsAccum += adv;
  s->cpuCyclesLeft = (uint8_t)left;
  g_idle_stats.laps += laps;
  g_idle_stats.ff_dots += adv;
  return dots;
}

/* A decoded accumulator's first span: its lap run for real from the head,
 * each opcode's charge kept (ch[]), then the rest of the span native. Once
 * per site, so not in ITCM. GCC: cold only to have it optimised for size:
 * at the core's -O3 its loop was unrolled, and the RAM_EMU pool has to hold
 * Star Fox's GSU block record behind the code (snes_core.ld ASSERT). Not about
 * speed: with room in the pool it could be plain. */
__attribute__((noinline, cold))
static int idle_accum_measure(Snes *s, int dots) {
  Cpu *cpu = s->cpu;
  IdleSkip *g = &g_idle;
  if (g->acc_pre_w && idle_wram16(s, (uint16_t)g->acc_pre_off)) return dots;
  uint32_t L = 0;
  int j = -1;                                        /* -1: on the way to the head */
  for (int cap = 2 * 8; cap > 0; cap--) {
    if (cpu->e || cpu->mf || cpu->d || !idle_boundary_ok(s)) return dots;
    if (cpu->pc == g->head) {
      if (j == (int)g->acc_n) break;                 /* the lap is done */
      if (j > 0) return dots;
      j = 0;
    }
    if (j >= 0 && cpu->pc != (uint16_t)(g->head + g->acc_off[j])) return dots;
    uint32_t c;
    if (!idle_step(s, &dots, &c)) return dots;
    if (j >= 0) { g->ch[j++] = (uint8_t)c; L += c; }
  }
  if (j != (int)g->acc_n) return dots;
  g->lap = L;
  g->snap_ok = true;
  return idle_accum_native(s, dots);
}

/* The accumulator skip (idle_skip.h, kind == IDLE_KIND_ACCUM). The loop is
 *   LDA #0 / TCD / LDA x / ADC y / STA x / BRA
 * spinning x += y (16-bit WRAM) until the NMI; the recurrence path rejects it
 * because x changes every lap. Here: run opcodes for real up to and through
 * one full lap from the head, which both aligns to a boundary and measures the
 * lap's exact charge L (lap 1 is therefore the interpreter's own, bit-exact);
 * then apply the remaining whole laps that fit the span natively, reproducing
 * the 16-bit binary ADC and its N/Z/C/V (cpu_adc in cpu.c), and charging k*L
 * with the same hPos/apuDotsAccum accounting idle_skip_laps uses. Any boundary
 * not modelled (DMA, a pending interrupt, running out of span, decimal mode)
 * returns the remaining dots and run_dots runs the span as usual. */
static int idle_accum_measure(Snes *s, int dots);
static int SNES_ITCM_IDLE idle_accum_span(Snes *s, int dots) {
  Cpu *cpu = s->cpu;
  IdleSkip *g = &g_idle;
  if (g->acc_n) return g->snap_ok ? idle_accum_native(s, dots) : idle_accum_measure(s, dots);
  if (cpu->e || cpu->mf || cpu->d) return dots;      /* native laps assume 16-bit binary */
  if (!idle_code_ok(s, g)) { g->head = 0xffff; g->len = 0; g->snap_ok = false; return dots; }
  if (!idle_boundary_ok(s)) return dots;
  /* WRAM precondition: when the loop body calls a per-lap subroutine that is
   * idle only in one state, skip natively only while that state holds (it is
   * constant across a span: no NMI, and the idle path writes nothing). When it
   * does not hold, the lap is doing real work -- do not skip, run it normally. */
  if (g->acc_pre_w) {
    const uint32_t m = 0x1ffffu;
    uint32_t v = s->ram[g->acc_pre_off & m];
    if (g->acc_pre_w >= 2) v |= (uint32_t)s->ram[(g->acc_pre_off + 1) & m] << 8;
    if (v != g->acc_pre_val) return dots;
  }
  /* L (the lap's exact charge) is measured once by running a full real lap from
   * the head, then cached in g->lap so later spans only align to the head and
   * skip natively -- the same amortisation the recurrence path gets from its
   * stored proof. The measuring lap is itself the interpreter's, so it is exact. */
  uint32_t L = g->snap_ok ? g->lap : 0;
  int phase = L ? 2 : (cpu->pc == g->head ? 1 : 0);  /* 0 align+measure, 1 measure, 2 align only */
  int cap = 32;
  while (phase != 2 || cpu->pc != g->head) {
    if (--cap < 0) return dots;
    idle_sa1_sync(s);
    apply_irq_match(s);
    const uint32_t c = run_one_opcode_charge(s);
    s->cpuCyclesLeft = (uint8_t)(s->cpuCyclesLeft + c);
    if (phase == 1) L += c;
    if (s->dma->dmaBusy || s->dma->hdmaTimer > 0) {
      s->cpuCyclesLeft = (uint8_t)(s->cpuCyclesLeft - 2);
      s->apuDotsAccum += 2; s->hPos += 2; dots -= 2;
      return dots;
    }
    while (s->cpuCyclesLeft && dots > 0) idle_consume(s, &dots);
    if (s->cpuCyclesLeft || dots <= 0) return dots;
    if (!idle_accum_lap_ok(s)) return dots;
    if (cpu->pc == g->head) {
      if (phase == 0) { phase = 1; continue; }        /* now measure one lap */
      if (phase == 1) { g->lap = L; g->snap_ok = true; break; }
      break;                                           /* phase 2: aligned */
    }
  }
  if (L == 0) return dots;
  const int k = dots / (int)L;
  if (k <= 0) return dots;
  const uint32_t m = 0x1ffffu;
  uint32_t R = (uint32_t)s->ram[g->acc_dest & m] | (uint32_t)s->ram[(g->acc_dest + 1) & m] << 8;
  uint32_t M = (uint32_t)s->ram[g->acc_add  & m] | (uint32_t)s->ram[(g->acc_add  + 1) & m] << 8;
  uint32_t C = cpu->c ? 1u : 0u;
  bool v = cpu->v;
  for (int j = 0; j < k; j++) {
    uint32_t res = R + M + C;                          /* cpu_adc 16-bit binary path */
    v = ((R & 0x8000u) == (M & 0x8000u)) && ((M & 0x8000u) != (res & 0x8000u));
    C = res > 0xffffu ? 1u : 0u;
    R = res & 0xffffu;
  }
  s->ram[g->acc_dest & m]       = (uint8_t)R;
  s->ram[(g->acc_dest + 1) & m] = (uint8_t)(R >> 8);
  cpu->a = (uint16_t)R;
  cpu->c = C != 0; cpu->v = v;
  cpu->z = R == 0; cpu->n = (R & 0x8000u) != 0;        /* cpu_setZN, 16-bit */
  const uint32_t adv = (uint32_t)k * L;
  s->hPos = (uint16_t)(s->hPos + adv);
  s->apuDotsAccum += adv;
  dots -= (int)adv;
  g_idle_stats.laps += (uint32_t)k;
  g_idle_stats.ff_dots += adv;
  return dots;
}

/* The SA-1 at work while the 65816 polls what they share (Kirby Super Star
 * waits for the SA-1's message in $2300 this way, ~2,200 laps a frame in its
 * busy scenes, each running the SA-1 a few instructions). A lap is still the
 * same lap if the one instruction reading SA-1 memory reads the same bytes,
 * and it reads them as the SA-1 has them at that instruction's dot (the
 * contact in snes_cpuRead). So per lap the SA-1 is brought to that dot here
 * and the bytes compared; equal, the lap is advanced without running it. The
 * SA-1 runs to the same dots it would have, seeing nothing new (the loop
 * writes nothing). Not equal, the CPU is left at the lap's start and runs it,
 * its read finding the SA-1 already there. If catching up raised the 65816's
 * IRQ or NMI, the 65816 must not see it before that read: the lap runs here
 * up to and through the read with the lines as they were. */
/* The CPU from boundary i to boundary j of the stored lap, as idle_skip_laps
 * steps it (whole opcodes: the read at j is not reached). Returns the dots. */
__attribute__((section(".sa1ovl.text")))
static uint32_t idle_step_to(Snes *s, const IdleSkip *g, int i, int j) {
  uint32_t adv = 0;
  for (int ii = i; ii != j; ) {
    const int n = ii + 1 == g->nst ? 0 : ii + 1;
    idle_img_put(s->cpu, &g->st[n], g->img_mx, g->img_my);
    s->cpu->pc = g->st[n].pc;
    adv += g->ch[ii];
    ii = n;
  }
  s->hPos = (uint16_t)(s->hPos + adv);
  s->apuDotsAccum += adv;
  return adv;
}

/* Bringing the SA-1 to read j's dot raised the 65816's IRQ or NMI: up to the
 * read the lap is the stored one, then the read runs with the lines as they
 * were (the 65816 sees them only after it), then they are back. */
__attribute__((section(".sa1ovl.text")))
static int idle_sa1_read_held(Snes *s, const IdleSkip *g, int i, int j, int dots, bool irq0, bool nmi0) {
  Cpu *cpu = s->cpu;
  const bool irq1 = cpu->irqWanted, nmi1 = cpu->nmiWanted;
  dots -= (int)idle_step_to(s, g, i, j);
  cpu->irqWanted = irq0; cpu->nmiWanted = nmi0;
  apply_irq_match(s);
  const uint32_t c = run_one_opcode_charge(s);
  s->cpuCyclesLeft = (uint8_t)(s->cpuCyclesLeft + c);
  while (s->cpuCyclesLeft && dots > 0) idle_consume(s, &dots);
  cpu->irqWanted = irq1; cpu->nmiWanted = nmi1;
  return dots;
}

/* idle_sa1_awake_span's read schedule from boundary i and its run-ahead's
 * watch list (IdleSkip.sched_*): once per proof and boundary. GCC: out of
 * line, cold (for size) and outside the SA-1 overlay's span-runner slot,
 * which it did not fit in with the runner; in the overlay behind the SA-1
 * engine (.sa1ovl.cold, snes_core.ld), not in the core, whose every byte is
 * Star Fox's pool margin -- only an SA-1 cart runs it. */
__attribute__((section(".sa1ovl.cold")))
static __attribute__((noinline, cold)) void idle_sa1_sched(IdleSkip *g, int i) {
  /* the lap's SA-1 reads from this boundary, in order: their boundaries and
   * their dots (a read the stable lap branches around reads nothing) */
  int nrd = 0;
  for (int j = i, n = 0, off = 0; n < g->nst; n++) {
    for (int r = 0; r < g->sa1_rd; r++)
      if (g->st[j].pc == g->sa1_pc[r]) { g->sched_rj[nrd] = (uint8_t)j; g->sched_roff[nrd++] = (uint16_t)off; break; }
    off += g->ch[j];
    j = j + 1 == g->nst ? 0 : j + 1;
  }
  g->sched_nrd = (uint8_t)nrd;
  /* polling only the SA-1's messages ($2300/$2301, which only its register
   * writes change) and I-RAM (which the SA-1 engine watches for a run-ahead) */
  int nw = 0;
  bool wok = true;
  for (int j = 0; wok && j < g->npmem; j++) {
    const uint32_t o = g->pmem_off[j];
    if (!(o & IDLE_MEM_SA1)) continue;
    const uint16_t a = (uint16_t)o;
    const uint8_t b = (uint8_t)(o >> 16);
    if (a == 0x2300 || a == 0x2301 || a == 0x230e) continue;
    if ((b < 0x40 || (b >= 0x80 && b < 0xc0)) && a >= 0x3000 && a < 0x3800 && nw < SA1_WATCH_MAX)
      g->sched_wiram[nw++] = (uint16_t)(a - 0x3000);
    else
      wok = false;
  }
  g->sched_nw = (uint8_t)nw;
  g->sched_wok = wok;
  g->sched_i = (uint8_t)(i + 1);
}

static bool idle_mem_eq_sa1(const Snes *s, const uint8_t *m);   /* see after the runner */
_Static_assert(SA1_WATCH_MAX == sizeof ((IdleSkip *)0)->sched_wiram / sizeof (uint16_t),
               "IdleSkip.sched_wiram holds SA1_WATCH_MAX bytes' offsets");
__attribute__((section(".sa1ovl.text")))   /* only an SA-1 cart runs it: in its overlay */
__attribute__((noinline))
static int idle_sa1_awake_span(Snes *s, int dots) {
  IdleSkip *g = &g_idle;
  Cpu *cpu = s->cpu;
  if (g->gsu_poll) return dots;
  if (g->rdnmi && idle_rdnmi_live(s)) return dots;
  if (g->code_ram && !idle_code_ok(s, g)) return dots;
  int i = 0;
  if (g->snap_ok)
    for (i = 0; i < g->nst; i++) if (g->st[i].pc == cpu->pc) break;
  if (!g->snap_ok || i == g->nst || !idle_img_eq((const uint8_t *)&cpu->a, g->st[i].img, g->img_mx, g->img_my)) {
    /* no lap proven from this state (the loop is entered with other
     * registers at each of the SA-1's requests): prove one, a lap run here */
    if (g_idle_sa1_budget == 0 || !idle_boundary_ok(s)) return dots;
    g_idle_sa1_budget--;
    if (!idle_prove(s, &dots)) return dots;
    i = 0;                                /* back at the proof's first boundary */
  }
  if (g->sa1_rd < 1 || g->sa1_rd > IDLE_SA1_READS) return dots;
  if (g->sched_i != i + 1) idle_sa1_sched(g, i);

  const int nrd = g->sched_nrd;
  const uint8_t *const rj = g->sched_rj;
  const uint16_t *const roff = g->sched_roff;
  if (nrd == 0) return dots;
  Sa1 *sa1 = s->cart->sa1;
  const int L = (int)g->lap;
  /* Polling only the SA-1's messages and I-RAM (sched_wok): the SA-1 runs
   * ahead over all the span's laps in one go, stopping at the write the 65816
   * would see (sa1_ahead) */
  bool regs = dots >= 2 * L && g->sched_wok;
  const uint16_t *const wiram = g->sched_wiram;
  const int nw = g->sched_nw;
  /* and reading what the proof read, still: the run-ahead stops at a change
   * from what they hold now */
  if (regs) regs = idle_mem_eq_sa1(s, g->smem);
  while (dots >= L) {
    int k = -1;
    if (regs) {
      regs = false;
      const bool irq0 = cpu->irqWanted, nmi0 = cpu->nmiWanted;
      const int n = dots / L;                                  /* whole laps */
      int nr = n * nrd;                                        /* reads: the last, partial lap's too */
      for (int r = 0; r < nrd; r++) nr += (int)roff[r] < dots - n * L;
      const int j = sa1_ahead(sa1, s->vPos, s->hPos, (uint16_t)L, nr, roff, nrd, wiram, nw);
      k = j < 0 ? -1 : j == nr ? nr : j / nrd;                 /* laps whose reads all read the same */
      const int whole = k > n ? n : k;
      if (whole > 0) {
        const uint32_t adv = (uint32_t)whole * (uint32_t)L;
        s->hPos = (uint16_t)(s->hPos + adv);
        s->apuDotsAccum += adv;
        dots -= (int)adv;
        g_idle_stats.laps += (uint32_t)whole;
        g_idle_stats.sa1_laps += (uint32_t)whole;
        g_idle_stats.ff_dots += adv;
      }
      if (j == nr) {
        /* every read the same: the partial lap is the stored lap's first
         * boundaries, stepped as idle_skip_laps does (an opcode takes effect
         * when it starts, then is consumed), and the span is done */
        uint32_t left = 0, adv = 0;
        for (int ii = i; dots > 0; ) {
          const int j = ii + 1 == g->nst ? 0 : ii + 1;
          idle_img_put(cpu, &g->st[j], g->img_mx, g->img_my);
          cpu->pc = g->st[j].pc;
          left = g->ch[ii];
          const uint32_t step = left < (uint32_t)dots ? left : (uint32_t)dots;
          left -= step;
          adv += step;
          dots -= (int)step;
          ii = j;
        }
        s->hPos = (uint16_t)(s->hPos + adv);
        s->apuDotsAccum += adv;
        s->cpuCyclesLeft = (uint8_t)left;
        return dots;
      }
      if (j >= 0) {
        /* read j % nrd of lap k reads the change, the SA-1 already at it:
         * the CPU to that read (the reads before it read the same) */
        const int r = j % nrd;
        if (cpu->irqWanted != irq0 || cpu->nmiWanted != nmi0)
          return idle_sa1_read_held(s, g, i, rj[r], dots, irq0, nmi0);
        return r == 0 ? dots : dots - (int)idle_step_to(s, g, i, rj[r]);
      }
    }
    /* lap by lap: the SA-1 to each read's dot in turn, the bytes compared */
    for (int r = 0; r < nrd; r++) {
      const bool irq0 = cpu->irqWanted, nmi0 = cpu->nmiWanted;
      sa1_sync(sa1, s->vPos, (uint16_t)(s->hPos + roff[r]));
      if (cpu->irqWanted != irq0 || cpu->nmiWanted != nmi0)
        return idle_sa1_read_held(s, g, i, rj[r], dots, irq0, nmi0);
      if (!idle_mem_eq_sa1(s, g->smem)) {
        /* read r sees a change: up to it the lap is the stored one (the reads
         * before it saw the stored bytes, checked above), then the CPU runs
         * from read r, the SA-1 already at its dot */
        return dots - idle_step_to(s, g, i, rj[r]);
      }
    }
    if (*g_sa1_hold && !*g_sa1_cc1) {     /* asleep now (sa1_asleep): the ordinary skip */
      const int r = idle_skip_laps(s, dots);
      return r >= 0 ? r : -1 - r;
    }
    s->hPos = (uint16_t)(s->hPos + L);
    s->apuDotsAccum += (uint32_t)L;
    dots -= L;
    g_idle_stats.laps++;
    g_idle_stats.sa1_laps++;
    g_idle_stats.ff_dots += (uint32_t)L;
  }
  return dots;
}

/* idle_mem_eq for idle_sa1_awake_span, which compares the lap's reads twice.
 * GCC: one out-of-line copy in the overlay's span-runner slot instead of two
 * inlined (each with idle_peek's I-RAM / BW-RAM paths), which did not fit
 * the slot; a call a compare is still less than the call per byte to
 * sa1_peek it replaced. In a section of its own, which snes_core.ld puts
 * behind the runner: in .sa1ovl.text GCC placed it first, and every
 * function behind it moved in the I-cache. */
__attribute__((section(".sa1ovl.text.tail")))
static __attribute__((noinline)) bool idle_mem_eq_sa1(const Snes *s, const uint8_t *m) { return idle_mem_eq(s, m); }

/* A $4212 loop's span that starts where no stored state matches, its other
 * reads still holding what the proof read: the flags the last read of $4212
 * set in another part of the line (BIT's V from h-blank), which the next lap
 * sets again. So the loop runs for real, as run_dots would, for at most one
 * lap, and from the first boundary that is a stored state the laps are
 * skipped. Only if it comes to none is a lap proven from there (the proof's
 * budget). A loop reading only memory that holds has no such flags: its
 * state differs because it was entered with other registers, and is proven
 * at once. In RAM, with the interpreter that runs the lap. */
__attribute__((noinline))
static int idle_resume_span(Snes *s, int dots) {
  Cpu *cpu = s->cpu;
  const IdleSkip *g = &g_idle;
  if (!g->hvbjoy || g->gsu_poll || g->kind != IDLE_KIND_RECUR || !idle_mem_eq(s, g->smem))
    return idle_prove_span(s, dots);
  for (int n = 0; n < g->nst; n++) {
    uint32_t c;
    if ((uint16_t)(cpu->pc - g->head) > g->len || !idle_step(s, &dots, &c)) return dots;
    for (int i = 0; i < g->nst; i++) {
      if (g->st[i].pc != cpu->pc || !idle_img_eq((const uint8_t *)&cpu->a, g->st[i].img, g->img_mx, g->img_my)) continue;
      const int r = idle_skip_laps(s, dots);
      return r >= 0 ? r : idle_prove_span(s, -1 - r);
    }
  }
  return idle_prove_span(s, dots);
}

/* A loop reading $4212 sees its h-blank bit move twice a line, and BIT copies
 * that bit into V: a lap in the other part of the line is another lap, which
 * the stored proof is not (Mario RPG's vblank wait BIT $4212 / BEQ, refused a
 * third of its spans). So one site at a time keeps a second proof, for the
 * other value: a span reading that value swaps the two. A proof only says
 * what the loop does from its states with its reads holding their bytes, all
 * compared again before any lap is skipped, so the one swapped in is as good
 * as a new one. A failed proof leaves both as they were. The second proof
 * is g_idle_alt (idle_skip.h). */

/* The proof between a site and an IdleProof, in ITCM with the span runner
 * that swaps them (a few hundred times a frame): copied word by word here,
 * not unrolled and not by a call to memcpy in RAM. An IdleState is 8 words. */
#define IDLE_PROOF_MOVE(d, p) do {                                           \
    (d)->hvb_val = (p)->hvb_val; (d)->nst = (p)->nst;                        \
    (d)->npmem = (p)->npmem; (d)->lap = (p)->lap;                            \
    uint32_t *d_ = (uint32_t *)(d)->st; const uint32_t *p_ = (const uint32_t *)(p)->st; \
    _Pragma("GCC unroll 1")                                                  \
    for (int i_ = 0; i_ < (p)->nst * 8; i_++) d_[i_] = p_[i_];               \
    _Pragma("GCC unroll 1")                                                  \
    for (int i_ = 0; i_ < (p)->nst; i_++) (d)->ch[i_] = (p)->ch[i_];         \
    _Pragma("GCC unroll 1")                                                  \
    for (int i_ = 0; i_ < (p)->npmem; i_++) {                                \
      (d)->pmem_off[i_] = (p)->pmem_off[i_]; (d)->smem[i_] = (p)->smem[i_]; \
    }                                                                        \
  } while (0)
_Static_assert(sizeof(IdleState) == 32, "IDLE_PROOF_MOVE copies an IdleState as 8 words");
#define IDLE_NO_MEMCPY __attribute__((noinline, optimize("no-tree-loop-distribute-patterns", "no-tree-vectorize")))
static IDLE_NO_MEMCPY void SNES_ITCM_IDLE idle_proof_save(const IdleSkip *g, IdleProof *p) { IDLE_PROOF_MOVE(p, g); }
static IDLE_NO_MEMCPY void SNES_ITCM_IDLE idle_proof_load(IdleSkip *g, const IdleProof *p) {
  IDLE_PROOF_MOVE(g, p);
  g->sched_i = 0;                                  /* another lap: its read schedule is built again */
}
static IDLE_NO_MEMCPY void SNES_ITCM_IDLE idle_proof_copy(IdleProof *d, const IdleProof *p) { IDLE_PROOF_MOVE(d, p); }

/* No second proof for v yet: prove one, from the proof's budget, the stored
 * lap set aside meanwhile (the cold half, in RAM: a few a frame). */
__attribute__((noinline))
static int idle_hvb_prove(Snes *s, IdleSkip *g, int dots, bool sa1_busy) {
  uint8_t *budget = sa1_busy ? &g_idle_sa1_budget : &g_idle_hvb_budget;
  if (*budget == 0 || !idle_boundary_ok(s)) return dots;
  (*budget)--;
  IdleProof keep;
  idle_proof_save(g, &keep);
  g->snap_ok = false;
  if (!idle_prove(s, &dots)) {            /* the stored lap back */
    idle_proof_load(g, &keep);
    g->snap_ok = true;
    return dots;
  }
  if (!(g->alt && g_idle_alt->owner == g)) {
    if (g_idle_alt->owner) g_idle_alt->owner->alt = false;
    g_idle_alt->owner = g; g->alt = true;
  }
  idle_proof_copy(g_idle_alt, &keep);
  return -1 - dots;
}

/* The span reads v from $4212, the active site's proof another value.
 * Returns the dots to end the span with, or -1-dots to go on with a proof
 * for v (swapped in, or made from the proof's budget). */
__attribute__((noinline))
static int SNES_ITCM_IDLE idle_hvb_proof(Snes *s, IdleSkip *g, uint8_t v, int dots, bool sa1_busy) {
  if (g->gsu_poll || g->kind != IDLE_KIND_RECUR) return dots;
  if (g->alt && g_idle_alt->owner == g && g_idle_alt->hvb_val == v) {
    IdleProof keep;
    idle_proof_save(g, &keep);
    idle_proof_load(g, g_idle_alt);
    idle_proof_copy(g_idle_alt, &keep);
    return -1 - dots;
  }
  return idle_hvb_prove(s, g, dots, sa1_busy);
}

__attribute__((noinline))
static int SNES_ITCM_IDLE idle_run_span(Snes *s, int dots) {
  if (s->dma->dmaBusy || s->dma->hdmaTimer > 0) return dots;
  /* While the SA-1 works, a loop that reads memory it shares runs lap by lap
   * (idle_sa1_awake_span). One that reads none of it is skipped as usual:
   * the SA-1 cannot reach WRAM or the 65816's registers, and it runs only at
   * the contacts, which such a loop makes none of, and at the events that
   * bound a span -- so inside the span it runs nothing either way. */
  /* the site's field first: sa1_asleep is a call through a veneer into the
   * SA-1 overlay, made on every span before, though most sites read no SA-1
   * memory and need no answer */
  const bool sa1_busy = g_idle.sa1_rd != 0 && !idle_sa1_quiet(s);
  if (sa1_busy && (uint8_t)(g_idle.sa1_rd - 1) >= IDLE_SA1_READS) return dots;
  if (idle_hirq_in(s, s->hPos, dots)) return dots;
  /* the opcode in flight finishes first: pure arithmetic, as run_dots does */
  while (s->cpuCyclesLeft && dots > 0) idle_consume(s, &dots);
  if (dots <= 0) return dots;
  if (s->vIrqEnabled && s->vPos == s->vTimer) return dots;
  if (g_idle.hvbjoy) {
    /* $4212 must hold over the span, and be what the proof read */
    const uint8_t v = snes_hvbjoy_at(s, s->hPos);
    if (v != snes_hvbjoy_at(s, (uint16_t)(s->hPos + dots - 1))) return dots;
    if (g_idle.snap_ok && v != g_idle.hvb_val) {
      const int r = idle_hvb_proof(s, &g_idle, v, dots, sa1_busy);
      if (r >= 0) return r;
      dots = -1 - r;
    }
  }
  if (sa1_busy) return g_idle.kind == IDLE_KIND_RECUR ? idle_sa1_awake_span(s, dots) : dots;
  if (g_idle.kind == IDLE_KIND_ACCUM) return idle_accum_span(s, dots);
  if (!g_idle.snap_ok) return idle_prove_span(s, dots);
  const int r = idle_skip_laps(s, dots);
  if (r >= 0) return r;
  return idle_resume_span(s, -1 - r);     /* a stored lap exists but not here */
}

/* A span outside the active site: idle_line_select's look through the known
 * sites, then, if the pc is in none, idle_span_search's first test
 * (idle_skip.h). Here, in ITCM, with each site's range checked first (its
 * first 6 bytes, in DTCM): up to ~800 spans a frame find no site, and as two
 * calls into RAM code that cost ~290 cycles a span. The active site is not
 * looked at: the caller runs this only when the pc is outside its range. */
static void SNES_ITCM_IDLE __attribute__((noinline)) idle_span_line(Snes *s) {
  const Cpu *cpu = s->cpu;
  const uint8_t bank = cpu->k;
  const uint16_t pc = cpu->pc;
  IdleSpan *sp = g_idle_span;
  const uint32_t pc24 = ((uint32_t)bank << 16) | pc;
  /* Kirby Super Star's 65816 starts ~370 spans a frame in no site at all: the
   * block's bit (idle_sites_note) saves the look through the 12 */
  const uint32_t bit = idle_site_bit(pc24);
  if (sp->sites[bit >> 5] >> (bit & 31) & 1) {
    IdleSkip *g = g_idle_sites;
    for (int i = 0; i < IDLE_SITES; i++, g++) {
      if ((uint16_t)(pc - g->head) > g->len || (bank != g->bank && bank != g->bank_alt)) continue;
      if (g->len == 0 && g->head == 0xffff) continue;   /* an empty slot */
      if (idle_env_ok(cpu, g) && idle_code_ok(s, g)) { g_idlep = g; return; }
    }
  }
  uint32_t *h = sp->pc;
  const uint32_t prev = h[0];
  /* a wait loop of a few instructions starts spans at the same pcs again:
   * this pc is one of the 3 before the last span's, and near the last's (the
   * same pc as the last is no sign: a DMA stall, an MVN) */
  const bool again = pc24 == h[1] || pc24 == h[2] || pc24 == h[3];
  h[3] = h[2]; h[2] = h[1]; h[1] = prev; h[0] = pc24;
  if (sp->budget != 0 && again && pc24 != prev && pc24 - prev + IDLE_MAX_LEN <= 2 * IDLE_MAX_LEN)
    idle_span_search(s, pc24);
}

/* The dot loop with the scheduler's state in registers. Per opcode it used to
 * load and store cpuCyclesLeft up to three times, load and store hPos and
 * apuDotsAccum, and reach the DMA flags through s->dma. Now:
 *  - cpuCyclesLeft is private to the scheduler (the engine never reads it,
 *    nothing on the bus does): a register for the whole span, stored once;
 *  - hPos and apuDotsAccum ARE visible to an opcode (the $2137 counter latch,
 *    $4212's H-blank bit, the APU catch-up on the ports), so they are STORED
 *    before every opcode and every DMA step -- never loaded -- and
 *    apuDotsAccum is reloaded after an opcode, whose catch-up may zero it;
 *  - the Dma pointer lives in a register.
 * Every update happens in the same order as before, so the emulation is the
 * same; the opcode and DMA calls see exactly the state they saw. */
static void SNES_ITCM_SCHED run_dots(Snes *s, int dots) {
  /* An SA-1 cart's 65816 waits in more than one loop between two NMIs (for
   * the SA-1's message, for an I-RAM flag): a span outside the active site
   * looks for the pc among the known ones, else may search for a new one */
  if ((uint16_t)(s->cpu->pc - g_idle.head) > g_idle.len && g_sa1_iram)
    idle_span_line(s);
  /* One test per SPAN: is the CPU in the armed idle loop? */
  if ((uint16_t)(s->cpu->pc - g_idle.head) <= g_idle.len &&
      !(s->dma->dmaBusy || s->dma->hdmaTimer > 0))
  {
    dots = idle_run_span(s, dots);
  }
  Dma *dma = s->dma;
  uint8_t left = s->cpuCyclesLeft;       /* uint8, like the field: same wrap */
  uint16_t hpos = s->hPos;
  uint32_t apud = s->apuDotsAccum;
  bool dma_active = dma->dmaBusy || dma->hdmaTimer > 0;
  /* A span that starts in the line's HDMA stall (Kirby Super Star's waits for
   * the SA-1, ~90 spans a frame) is not offered to the idle skip above: once
   * the stall is taken, the rest of it is, as at a span's start. No HDMA
   * starts inside a span, and the loop starts no DMA. */
#define IDLE_AFTER_DMA()                                                         \
  if (!dma_active && dots > 0 && (uint16_t)(s->cpu->pc - g_idle.head) <= g_idle.len) { \
    s->hPos = hpos; s->apuDotsAccum = apud; s->cpuCyclesLeft = left;             \
    dots = idle_run_span(s, dots);                                               \
    hpos = s->hPos; apud = s->apuDotsAccum; left = s->cpuCyclesLeft;             \
    dma_active = dma->dmaBusy || dma->hdmaTimer > 0;                             \
  }
  while (dots > 0) {
    if (dma_active) {
      /* HDMA stall: after a line's HDMA transfers the CPU waits out
       * hdmaTimer, and dma_cycle() does nothing in that time but count it
       * down 2 dots a call -- ~26,500 calls a frame in Final Fantasy VI, whose
       * HDMA runs on every line, against ~2,000 bytes actually moved. Nothing
       * else happens in those dots (no transfer, no bus access, apuDotsAccum
       * and hPos are plain sums), so take the whole stall, or as much of it
       * as the span holds, in one step. Same end state as the 2-dot calls. */
      if (dma->hdmaTimer > 0 && !(dma->hdmaTimer & 1)) {
        int k = dma->hdmaTimer >> 1, kd = (dots + 1) >> 1;
        if (kd < k) k = kd;
        dma->hdmaTimer = (uint16_t)(dma->hdmaTimer - 2 * k);
        apud += (uint32_t)(2 * k);
        hpos = (uint16_t)(hpos + 2 * k); dots -= 2 * k;
        dma_active = dma->dmaBusy || dma->hdmaTimer > 0;
        SNES_PERF_CPU_INC(snes_perf_cpu_dmaloop);
        IDLE_AFTER_DMA();
        continue;
      }
      /* General-DMA stall: $420B has moved the data and left its bus time in
       * dmaTimer; with no channel active, dma_cycle() only counts it down 2 dots
       * a call (~56,000 calls for a 14 KB upload). Take it in one step like the
       * HDMA stall above, leaving the call that clears dmaBusy to the path
       * below. Same end state as the 2-dot calls. */
      if (dma->hdmaTimer == 0 && dma->dmaBusy && dma->dmaTimer >= 2 && !(dma->dmaTimer & 1)) {
        int c = 0;
        while (c < 8 && !dma->channel[c].dmaActive) c++;
        if (c == 8) {
          int k = (int)(dma->dmaTimer >> 1), kd = (dots + 1) >> 1;
          if (kd < k) k = kd;
          dma->dmaTimer -= (uint32_t)(2 * k);
          apud += (uint32_t)(2 * k);
          hpos = (uint16_t)(hpos + 2 * k); dots -= 2 * k;
          SNES_PERF_CPU_INC(snes_perf_cpu_dmaloop);
          continue;
        }
      }
      s->hPos = hpos;
      s->apuDotsAccum = apud;
      dma_cycle(dma);
      apud = s->apuDotsAccum + 2;        /* a DMA to the APU ports catches up */
      hpos += 2; dots -= 2;
      dma_active = dma->dmaBusy || dma->hdmaTimer > 0;
      SNES_PERF_CPU_INC(snes_perf_cpu_dmaloop);
      IDLE_AFTER_DMA();
      continue;
    }
    bool started_dma = false;
    if (left == 0) {
      {
        s->hPos = hpos;
        s->apuDotsAccum = apud;
        apply_irq_match(s);
        left = (uint8_t)(left + run_one_opcode_charge(s));
        apud = s->apuDotsAccum;          /* the opcode's APU catch-up may have zeroed it */
        /* WAI: until an interrupt is pending every call is the same no-op
         * charged 6 dots, and none can become pending inside the span (NMI and
         * V-IRQ are span-boundary events; an H-IRQ matches only on its exact
         * dot, which idle_hirq_in rules out of the span; DMA is excluded). Advance all but the last whole
         * call in one add -- at least one call stays for the real path, so the
         * CPU is left exactly as the calls would leave it. This branch is the
         * engine's fallback path only, so a game that never waits never
         * reaches it. */
        if (s->cpu->waiting && !s->cpu->nmiWanted && !s->cpu->irqWanted && !s->cpu->stopped &&
            !idle_hirq_in(s, hpos, dots) && !(dma->dmaBusy || dma->hdmaTimer > 0) &&
            idle_sa1_quiet(s)) {   /* an SA-1 at work may raise the IRQ that ends the WAI */
          const int rem = dots - left;
          if (rem >= 12) {
            const int k6 = (rem / 6 - 1) * 6;
            apud += (uint32_t)k6;
            hpos = (uint16_t)(hpos + k6);
            dots -= k6;
            g_idle_stats.wai_dots += (uint32_t)k6;
          }
        }
      }
      /* The H-IRQ matches only on its exact dot, and a span ends on that dot
       * only if hTimer held it when the span began. When this opcode moved it
       * ($4207/$4208, or $4200 turning it on: those set hclip, and the engine
       * batch hands back on it) and the new dot is still ahead in the span,
       * end the span there -- else every later opcode steps over the match and
       * the IRQ comes a frame late (Doom: IRQ at dot 384 sets HTIME for 992 on
       * the same line, polls TIMEUP, then toggles forced blank). */
      if (dma->hclip) {
        dma->hclip = 0;
        if (s->hIrqEnabled) {
          const int t = s->hTimer * 4 - hpos;
          if (t > 0 && t < dots) dots = t;
        }
      }
      started_dma = dma->dmaBusy || dma->hdmaTimer > 0;
    }
    int step;
    if (left >= 2 && !started_dma) {
      step = left;
      if (step > dots) step = dots;
      left = (uint8_t)(left - step);
    } else {
      step = 2;
      left = (uint8_t)(left - 2);
    }
    apud += step;
    hpos += step; dots -= step;
    dma_active = started_dma;
  }
  s->cpuCyclesLeft = left;
  s->hPos = hpos;
  s->apuDotsAccum = apud;
}

/* The one scheduler entry the main loop calls (once a frame): kept out of
 * line so it, with run_dots / run_one_opcode / cpu_tick inlined into it, is
 * all the main_snes.c code ITCM holds. app_main_snes itself -- init, menus,
 * record/replay, savestates -- is cold and lives in RAM. */
__attribute__((noinline))
static void SNES_ITCM_SCHED run_frame_events(Snes *s) {
  extern void wdog_refresh(void);
  uint16_t last_v = 0xffff;
  for (;;) {
    if (s->vPos != last_v) {
      last_v = s->vPos;
      wdog_refresh();
      if ((last_v & 7) == 0) snes_publishApu(s);
    }
    s->apuDotsAccum += 2;
    snes_handle_pos_stuff(s);
    cpu_tick(s);
    if (s->hPos == 0 && s->vPos == 0) break;
    /* contact sync: also at every event, so an IRQ the SA-1 raises reaches
     * the 65816 within a span even when it touches nothing shared (not while
     * it sits in a lap counter, which raises none: sa1_time_owed) */
    if (s->cart->sa1 && !sa1_time_owed(s)) sa1_sync(s->cart->sa1, s->vPos, s->hPos);
    run_dots(s, dots_to_next_event(s));
  }
  wdog_refresh();
  snes_catchupApu(s);
  spin_frame_tick();   /* auto-gate: park the learner on non-spinning carts */
}

void run_frame(Snes *s) { g_the_snes = s; run_frame_events(s); }
