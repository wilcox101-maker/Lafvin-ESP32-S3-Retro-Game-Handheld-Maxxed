// SNESSPEED=1 at build time, for a real console: play any game, and the serial port tells where the time goes.
// Copyright (C) 2026 wilcox101-maker. Licence: GPL-2.0 (see COPYING in the repository root).
//
// In the first minute the emulator's code changes place every second between the flash and the PSRAM (fast_code.h), so
// that both are measured in the same scenes; after that it stays in the PSRAM. Every ten seconds a line per place:
//   SNESSPEED <place> frames <n> drawn <us> hidden <us> worst <us> late <n> wait <us> sound <us> lines <us> screen <us> sa1 <us> code <n> flash <n> psram <n>
// drawn and hidden are the work of a frame, late counts frames that ended with the sound run dry. wait is the main core
// standing still for the second one, sound its own share of the sound processor, lines the making of the picture and
// screen the handing over to the screen's task, sa1 the second processor some games have, all per frame. The last three
// are what the caches had to fetch per frame, for both cores: instructions, data from the flash, data from the PSRAM.
#pragma once

#ifdef CONFIG_IDF_TARGET_ESP32S3
#include <soc/extmem_reg.h>
#define SPEED_COUNTER(name) REG_READ(EXTMEM_##name##_CNT_REG)
#else
#define SPEED_COUNTER(name) 0
#endif

extern unsigned snes_speed_clocks[5]; // wait, sound, lines, screen, sa1 (free-snes/src/snes.c)

static void speedtest_frame(bool drawn, int work, int frameTime)
{
    static struct {
        int64_t time[2], clocks[5], code, flash, psram;
        int count[2], worst, late;
    } places[2];
    static int frame, place = 1, queued;
    static uint32_t clocks[5], code, flash, psram;

    uint32_t newCode = SPEED_COUNTER(IBUS_ACS_MISS), newFlash = SPEED_COUNTER(DBUS_ACS_FLASH_MISS);
    uint32_t newPsram = SPEED_COUNTER(DBUS_ACS_SPIRAM_MISS);
    // The two frames after a change are left out: they fill the caches again
    if (frame % 60 >= 2 && work < 500000)
    {
        places[place].time[drawn] += work;
        places[place].count[drawn]++;
        places[place].worst = RG_MAX(places[place].worst, work);
        for (int i = 0; i < 5; i++)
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
            printf("SNESSPEED %s frames %d drawn %d hidden %d worst %d late %d wait %d sound %d lines %d screen %d sa1 %d code %d flash %d psram %d\n",
                   i ? "psram" : "flash", n, (int)(places[i].time[1] / RG_MAX(places[i].count[1], 1)),
                   (int)(places[i].time[0] / RG_MAX(places[i].count[0], 1)), places[i].worst, places[i].late,
                   (int)(places[i].clocks[0] / 240 / n), (int)(places[i].clocks[1] / 240 / n),
                   (int)(places[i].clocks[2] / 240 / n), (int)(places[i].clocks[3] / 240 / n),
                   (int)(places[i].clocks[4] / 240 / n),
                   (int)(places[i].code / n), (int)(places[i].flash / n), (int)(places[i].psram / n));
        }
        memset(places, 0, sizeof(places));
    }
    place = frame >= 3600 || !place;
    fast_code_use(place);
}
