#pragma once
#include "gpsp_log.h"
/* RG_LOGD is an empty macro in release builds, so these lines go to the log directly; the log level
   set in the menu still decides at run time whether they are printed. */
#ifndef GP_LOGD
#define GP_LOGD(x, ...) rg_system_log(RG_LOG_DEBUG, RG_LOG_TAG, x, ## __VA_ARGS__)
#endif
#ifndef GP_PERF_WORKERS
#define GP_PERF_WORKERS() ((void)0)
#endif

/* Compiled into release builds too: the lines appear when the log level is set to debug
   (game menu, About, Debug), so a frame-time split can be read off any kit over serial. */
#if 1
#ifndef XTENSA_ARCH /* interpreter-only test build (GBAJIT=0): the ROM is not paged, nothing to count */
static uint32_t gamepak_page_us, gamepak_page_loads, gamepak_page_kept;
#endif
extern volatile uint32_t gbsp_stat_render_cyc, gbsp_stat_sync_cyc, gbsp_stat_syncs;
extern volatile uint32_t gbsp_stat_sync_by[4], gbsp_stat_sync_by_cyc[4];
typedef struct {
    int64_t since, mark;
    uint32_t frames, drawn;
    uint64_t exec, wait, display, audio, mix;
    uint32_t pages0, kept0;
    uint64_t drawn_exec, skipped_exec;
    uint32_t frame_exec, max_exec;
    int policy, cap;
} gbsp_perf_t;
static gbsp_perf_t gp_perf;

static void gp_perf_begin(void)
{
    gp_perf.mark = rg_system_timer();
    gp_perf.frame_exec = 0;
    if (!gp_perf.since) gp_perf.since = gp_perf.mark;
}
static void gp_perf_stage(uint64_t *total)
{
    int64_t now = rg_system_timer();
    uint32_t elapsed = (uint32_t)(now - gp_perf.mark);
    *total += elapsed;
    if (total == &gp_perf.exec) gp_perf.frame_exec = elapsed;
    gp_perf.mark = now;
}
static void gp_perf_end(bool drawn, int skip)
{
    (void)skip; /* The policy/cap describe skip behavior; countdown is transient. */
    gp_perf.frames++;
    gp_perf.drawn += drawn;
    if (drawn) gp_perf.drawn_exec += gp_perf.frame_exec;
    else gp_perf.skipped_exec += gp_perf.frame_exec;
    if (gp_perf.frame_exec > gp_perf.max_exec) gp_perf.max_exec = gp_perf.frame_exec;
    int64_t now = rg_system_timer();
    if (now - gp_perf.since < 5000000) return;
    uint32_t n = gp_perf.frames;
    uint32_t wait = gp_perf.wait / n;
    uint32_t display = gp_perf.display / n, audio = gp_perf.audio / n;
    uint32_t skipped = n - gp_perf.drawn;
    uint32_t drawn_exec = gp_perf.drawn ? gp_perf.drawn_exec / gp_perf.drawn : 0;
    uint32_t skipped_exec = skipped ? gp_perf.skipped_exec / skipped : 0;
    uint32_t emu_rate = (uint64_t)n * 100000000u / (uint64_t)(now - gp_perf.since);
    uint32_t draw_rate = (uint64_t)gp_perf.drawn * 100000000u / (uint64_t)(now - gp_perf.since);
    /* D/S are averages for drawn/skipped frames (zero if none in the window). */
    GP_LOGD("perf: emu %u.%02u fps, draw %u.%02u fps, exec D/S/max %u.%02u/%u.%02u/%u.%02u ms, "
            "wait %u.%02u ms, disp %u.%02u ms, audio %u.%02u ms, policy %d cap %d",
            (unsigned)(emu_rate / 100), (unsigned)(emu_rate % 100),
            (unsigned)(draw_rate / 100), (unsigned)(draw_rate % 100),
            (unsigned)(drawn_exec / 1000), (unsigned)((drawn_exec % 1000) / 10),
            (unsigned)(skipped_exec / 1000), (unsigned)((skipped_exec % 1000) / 10),
            (unsigned)(gp_perf.max_exec / 1000), (unsigned)((gp_perf.max_exec % 1000) / 10),
            (unsigned)(wait / 1000), (unsigned)((wait % 1000) / 10),
            (unsigned)(display / 1000), (unsigned)((display % 1000) / 10),
            (unsigned)(audio / 1000), (unsigned)((audio % 1000) / 10),
            gp_perf.policy, gp_perf.cap);
    {   /* where an average frame's time went. "cpu" is what is left of exec: translated code, sound
           chip and I/O emulation, and the per-line snapshots handed to the picture renderer. */
        const uint32_t mhz = (uint32_t)rg_system_get_cpu_speed();
        uint32_t render = mhz ? gbsp_stat_render_cyc / mhz / n : 0, held = mhz ? gbsp_stat_sync_cyc / mhz / n : 0;
        uint32_t card = gamepak_page_us / n, exec = (uint32_t)(gp_perf.exec / n);
        uint32_t cpu = exec > held + card ? exec - held - card : 0;
        GP_LOGD("split: per frame cpu %u.%02u ms, held up by picture %u.%02u ms (%u waits), card %u.%02u ms (%u pages read, %u kept), "
                "sound out and pacing %u.%02u ms; core 1 picture %u.%02u ms per frame, %u.%02u per drawn frame",
                (unsigned)(cpu / 1000), (unsigned)((cpu % 1000) / 10), (unsigned)(held / 1000), (unsigned)((held % 1000) / 10),
                (unsigned)gbsp_stat_syncs, (unsigned)(card / 1000), (unsigned)((card % 1000) / 10),
                (unsigned)(gamepak_page_loads - gp_perf.pages0), (unsigned)(gamepak_page_kept - gp_perf.kept0),
                (unsigned)(audio / 1000), (unsigned)((audio % 1000) / 10), (unsigned)(render / 1000), (unsigned)((render % 1000) / 10),
                (unsigned)(gp_perf.drawn ? render * n / gp_perf.drawn / 1000 : 0),
                (unsigned)(gp_perf.drawn ? (render * n / gp_perf.drawn % 1000) / 10 : 0));
        /* the same waits by what the game was changing, over the whole window */
        const uint32_t per_ms = mhz ? mhz * 1000 : 1;
        GP_LOGD("waits: video memory %u (%u ms), sprites %u (%u ms), palette %u (%u ms), frame end %u (%u ms)",
                (unsigned)gbsp_stat_sync_by[1], (unsigned)(gbsp_stat_sync_by_cyc[1] / per_ms),
                (unsigned)gbsp_stat_sync_by[2], (unsigned)(gbsp_stat_sync_by_cyc[2] / per_ms),
                (unsigned)gbsp_stat_sync_by[3], (unsigned)(gbsp_stat_sync_by_cyc[3] / per_ms),
                (unsigned)gbsp_stat_sync_by[0], (unsigned)(gbsp_stat_sync_by_cyc[0] / per_ms));
        gbsp_stat_render_cyc = gbsp_stat_sync_cyc = gbsp_stat_syncs = 0;
        for (int i = 0; i < 4; i++) gbsp_stat_sync_by[i] = gbsp_stat_sync_by_cyc[i] = 0;
        gamepak_page_us = 0;
    }
    GP_PERF_WORKERS();
    gp_perf = (gbsp_perf_t){.since=now, .pages0=gamepak_page_loads, .kept0=gamepak_page_kept};
}
#define GP_PERF_BEGIN() gp_perf_begin()
#define GP_PERF_STAGE(name) gp_perf_stage(&gp_perf.name)
#define GP_PERF_END(drawn, skip) gp_perf_end(drawn, skip)
#define GP_PERF_POLICY(level, limit) do { gp_perf.policy = (level); gp_perf.cap = (limit); } while (0)
#define GP_PERF_RESET() do { gp_perf = (gbsp_perf_t){0}; } while (0)
#else
#define GP_PERF_BEGIN() ((void)0)
#define GP_PERF_STAGE(name) ((void)0)
#define GP_PERF_END(drawn, skip) ((void)0)
#define GP_PERF_POLICY(level, limit) ((void)0)
#define GP_PERF_RESET() ((void)0)
#endif
