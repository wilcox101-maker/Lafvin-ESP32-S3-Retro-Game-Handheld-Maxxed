// SNESSPEED=1 at build time, for a real console: play any game, and the serial port tells where the time goes.
// Copyright (C) 2026 wilcox101-maker. Licence: GPL-2.0 (see COPYING in the repository root).
//
// In the first minute the emulator's code changes place every second between the flash and the PSRAM (fast_code.h), so
// that both are measured in the same scenes; after that it stays in the PSRAM. Every ten seconds a line per place:
//   SNESSPEED <place> frames <n> drawn <us> hidden <us> worst <us> late <n> wait <us> sound <us> lines <us> screen <us> sa1 <us> for <us> took <us> helper <us> pictures <n> code <n> flash <n> psram <n>
// drawn and hidden are the work of a frame, late counts frames that ended with the sound run dry. wait is the main core
// standing still for the second one's sound, sound its own share of the sound processor, lines the making of the picture
// (on either core, with the time other tasks took from it) and screen the handing over to the screen's task, sa1 the
// second processor some games have, for the main core standing still for the drawing, took its own share of that, helper
// the second core's share of the sound, all per frame. pictures is how many of the frames had one. The last three
// are what the caches had to fetch per frame, for both cores: instructions, data from the flash, data from the PSRAM.
// Then where the main core's clocks go inside snes_core_frame, in thousands per frame, by the chip's own counters
// (ESP-IDF's perfmon, xt_perf_consts.h; one of them after another, four frames each, interrupts left out):
//   SNESCORE <drawn|hidden> insn <n> data <n> code <n> regs <n> jumps <n> bubbles <n> replays <n> windows <n> taken <n>
// insn is instructions; data and code are waits for memory, regs for the result of the instruction before, jumps the
// gaps after one, bubbles the rest of the gaps. replays, windows and taken (branches) are counts, not clocks.
#pragma once

#ifdef CONFIG_IDF_TARGET_ESP32S3
#include <soc/extmem_reg.h>
#include <eri.h>
#include <xtensa-debug-module.h>
#include <xtensa/xt_perf_consts.h>
#ifndef ERI_PERFMON_PM1 // ESP-IDF 5.3.2 has no name for the second counter
#define ERI_PERFMON_PM1 (ERI_PERFMON_PM0 + 4)
#endif
#define SPEED_COUNTER(name) REG_READ(EXTMEM_##name##_CNT_REG)
#else
#define SPEED_COUNTER(name) 0
#endif

extern unsigned snes_speed_clocks[8]; // wait, sound, lines, screen, sa1, for, took, helper (free-snes/src/snes.c)

#ifdef CONFIG_IDF_TARGET_ESP32S3
static const struct { const char *name; uint16_t select, mask; } core_events[] = {
    {"data", XTPERF_CNT_D_STALL, XTPERF_MASK_D_STALL_ALL},
    {"code", XTPERF_CNT_I_STALL, XTPERF_MASK_I_STALL_ALL},
    {"regs", XTPERF_CNT_BUBBLES, XTPERF_MASK_BUBBLES_R_HOLD_REG_DEP},
    {"jumps", XTPERF_CNT_BUBBLES, XTPERF_MASK_BUBBLES_CTI},
    {"bubbles", XTPERF_CNT_BUBBLES, XTPERF_MASK_BUBBLES_ALL & ~(XTPERF_MASK_BUBBLES_R_HOLD_REG_DEP | XTPERF_MASK_BUBBLES_CTI)},
    {"replays", XTPERF_CNT_EXR, XTPERF_MASK_EXR_REPLAYS},
    {"windows", XTPERF_CNT_EXR, XTPERF_MASK_EXR_WINDOW},
    {"taken", XTPERF_CNT_INSN, XTPERF_MASK_INSN_BRANCH_TAKEN},
};
#define CORE_EVENTS (sizeof(core_events) / sizeof(core_events[0]))

// Just before and after snes_core_frame
static void speedtest_core(bool start, bool drawn)
{
    static int64_t insn[2], sum[2][CORE_EVENTS];
    static int frames[2], counted[2][CORE_EVENTS], n;
    int event = n / 4 % CORE_EVENTS;
    if (start)
    {
        eri_write(ERI_PERFMON_PGM, 0);
        eri_write(ERI_PERFMON_PM0, 0);
        eri_write(ERI_PERFMON_PM1, 0);
        // No level: only clocks outside of interrupts
        eri_write(ERI_PERFMON_PMCTRL0, XTPERF_CNT_INSN << PMCTRL_SELECT_SHIFT | XTPERF_MASK_INSN_ALL << PMCTRL_MASK_SHIFT);
        eri_write(ERI_PERFMON_PMCTRL0 + 4, core_events[event].select << PMCTRL_SELECT_SHIFT | core_events[event].mask << PMCTRL_MASK_SHIFT);
        eri_write(ERI_PERFMON_PGM, PGM_PMEN);
        return;
    }
    eri_write(ERI_PERFMON_PGM, 0);
    insn[drawn] += (uint32_t)eri_read(ERI_PERFMON_PM0), frames[drawn]++;
    sum[drawn][event] += (uint32_t)eri_read(ERI_PERFMON_PM1), counted[drawn][event]++;
    if (++n % 600)
        return;
    for (int i = 1; i >= 0; i--)
    {
        printf("SNESCORE %s insn %d", i ? "drawn" : "hidden", (int)(insn[i] / RG_MAX(frames[i], 1) / 1000));
        for (int e = 0; e < CORE_EVENTS; e++)
            printf(" %s %d", core_events[e].name, (int)(sum[i][e] / RG_MAX(counted[i][e], 1) / 1000));
        printf("\n");
    }
    memset(insn, 0, sizeof(insn)), memset(sum, 0, sizeof(sum));
    memset(frames, 0, sizeof(frames)), memset(counted, 0, sizeof(counted));
}
#else
#define speedtest_core(start, drawn)
#endif

static void speedtest_frame(bool drawn, int work, int frameTime)
{
    static struct {
        int64_t time[2], clocks[8], code, flash, psram;
        int count[2], worst, late;
    } places[2];
    static int frame, place = 1, queued;
    static uint32_t clocks[8], code, flash, psram;

    uint32_t newCode = SPEED_COUNTER(IBUS_ACS_MISS), newFlash = SPEED_COUNTER(DBUS_ACS_FLASH_MISS);
    uint32_t newPsram = SPEED_COUNTER(DBUS_ACS_SPIRAM_MISS);
    // The two frames after a change are left out: they fill the caches again
    if (frame % 60 >= 2 && work < 500000)
    {
        places[place].time[drawn] += work;
        places[place].count[drawn]++;
        places[place].worst = RG_MAX(places[place].worst, work);
        for (int i = 0; i < 8; i++)
            places[place].clocks[i] += snes_speed_clocks[i] - clocks[i];
        places[place].code += newCode - code;
        places[place].flash += newFlash - flash;
        places[place].psram += newPsram - psram;
        queued += work - frameTime; // How far the game is behind its sound
        places[place].late += queued > frameTime;
        queued = queued > frameTime ? 0 : RG_MAX(queued, 0);
    }
    memcpy(clocks, snes_speed_clocks, sizeof(clocks));
    code = newCode, flash = newFlash, psram = newPsram;

    if (++frame % 60)
        return;
    if (frame % 600 == 0)
    {
        for (int i = 0; i < 2; i++)
        {
            int n = places[i].count[0] + places[i].count[1];
            if (!n)
                continue;
            printf("SNESSPEED %s frames %d drawn %d hidden %d worst %d late %d wait %d sound %d lines %d screen %d sa1 %d for %d took %d helper %d pictures %d code %d flash %d psram %d\n",
                   i ? "psram" : "flash", n, (int)(places[i].time[1] / RG_MAX(places[i].count[1], 1)),
                   (int)(places[i].time[0] / RG_MAX(places[i].count[0], 1)), places[i].worst, places[i].late,
                   (int)(places[i].clocks[0] / 240 / n), (int)(places[i].clocks[1] / 240 / n),
                   (int)(places[i].clocks[2] / 240 / n), (int)(places[i].clocks[3] / 240 / n),
                   (int)(places[i].clocks[4] / 240 / n), (int)(places[i].clocks[5] / 240 / n),
                   (int)(places[i].clocks[6] / 240 / n), (int)(places[i].clocks[7] / 240 / n), places[i].count[1],
                   (int)(places[i].code / n), (int)(places[i].flash / n), (int)(places[i].psram / n));
        }
        memset(places, 0, sizeof(places));
    }
    place = frame >= 3600 || !place;
    fast_code_use(place);
}
