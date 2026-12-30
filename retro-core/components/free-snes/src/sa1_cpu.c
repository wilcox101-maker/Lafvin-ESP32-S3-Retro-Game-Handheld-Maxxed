/* The SA-1's 65816: cpu.c compiled a second time, on the SA-1's bus (sa1.c).
 * One interpreter, two instances -- every opcode fix lands in both. The main
 * CPU's machinery stays out of this copy: the Thumb-2 engine and its bridges,
 * the ITCM sections, the spin skip, the recompiler, the census. */
#undef SNES_THUMB2_CPU
#undef SNES_BUS_IN_ITCM
#undef SNES_SPIN_SKIP
#undef SNES_PC_HISTOGRAM
#undef SNES_CPU_DEBUG
#undef SNES_OP_CENSUS
#define SNES_OP_CENSUS 0
#define CPU_SA1 1
#define CPU_PCH_ENV "SA1_PCHIST"

#undef cpu_init
#define cpu_init sa1cpu_init
#undef cpu_free
#define cpu_free sa1cpu_free
#undef cpu_reset
#define cpu_reset sa1cpu_reset
#undef cpu_saveload
#define cpu_saveload sa1cpu_saveload
#undef cpu_runOpcode
#define cpu_runOpcode sa1cpu_runOpcode
#undef cpu_getFlags
#define cpu_getFlags sa1cpu_getFlags
#undef cpu_setFlags
#define cpu_setFlags sa1cpu_setFlags
#define snes_fs_cpu sa1_fs_cpu
#undef pc_hist
#define pc_hist sa1cpu_pc_hist
#undef pc_hist_ctr
#define pc_hist_ctr sa1cpu_pc_hist_ctr
#undef pc_bp
#define pc_bp sa1cpu_pc_bp
#undef DumpCpuHistory
#define DumpCpuHistory sa1cpu_DumpCpuHistory
#undef cpu_thumb2_fallback
#define cpu_thumb2_fallback sa1cpu_thumb2_fallback

#include "sa1.h"
#include "cpu.c"

