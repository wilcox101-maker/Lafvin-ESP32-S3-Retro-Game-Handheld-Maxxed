// A card that fails on purpose, for launcher/main/usbcard.c
// gcc -Wall -Werror -Ilauncher/main tools/tests/test_usbcard.c launcher/main/usbcard.c -o /tmp/test_usbcard && /tmp/test_usbcard
#include "usbcard.h"

#include <stdio.h>
#include <string.h>

#define SECTORS 64
static uint8_t disk[SECTORS][512];
static int64_t clock_ms;
static int moves, fail_at, stuck, dead, stop_helps, restart_helps, slow_ms;

static int move(bool write, uint32_t sector, void *data, size_t count)
{
    clock_ms += slow_ms;
    if (dead || stuck)
        return 0x107; // ESP_ERR_TIMEOUT
    if (++moves == fail_at)
    {
        // The first half lands, then the card turns a block down and waits for an end that never comes
        if (write)
            memcpy(disk[sector], data, count / 2 * 512);
        stuck = 1;
        return 0x109; // ESP_ERR_INVALID_CRC
    }
    if (write)
        memcpy(disk[sector], data, count * 512);
    else
        memcpy(data, disk[sector], count * 512);
    return 0;
}
static void stop(void) { if (stop_helps) stuck = 0; }
static bool restart(void) { if (restart_helps) stuck = 0; return !dead; }
static void wait(int ms) { clock_ms += ms; }
static int64_t now(void) { return clock_ms; }
static const usbcard_ops_t ops = {move, stop, restart, wait, now};

static int failed;
#define CHECK(what, ok) do { const bool good = (ok); printf("%s %s\n", good ? "ok   " : "FAULT", what); failed += !good; } while (0)

static bool copy(void) // 64 sectors in pieces of 16, as the PC sends them
{
    static uint8_t data[SECTORS][512], back[SECTORS][512];
    bool said_ok = true;
    memset(disk, 0xEE, sizeof(disk));
    memset((void *)&usbcard_stats, 0, sizeof(usbcard_stats));
    moves = stuck = 0;
    for (int i = 0; i < SECTORS * 512; ++i)
        data[0][i] = i * 7 + i / 512;
    for (int s = 0; s < SECTORS; s += 16)
        said_ok &= usbcard_move(&ops, true, s, data[s], 16);
    if (!said_ok)
        return false;
    if (!usbcard_move(&ops, false, 0, back, SECTORS) || memcmp(data, back, sizeof(data)))
        printf("FAULT said it was written, but it wasn't\n"), failed++;
    return true;
}

int main(void)
{
    CHECK("sound card: all written, nothing repeated", copy() && usbcard_stats.repeated == 0);
    fail_at = 2, stop_helps = restart_helps = 1;
    CHECK("one refused block: written after the stop", copy() && usbcard_stats.repeated == 1 && usbcard_stats.lost == 0);
    stop_helps = 0;
    CHECK("stop is ignored: written after a restart", copy() && usbcard_stats.restarts == 1 && usbcard_stats.lost == 0);
    restart_helps = 0;
    CHECK("card never recovers: the PC is told", !copy() && usbcard_stats.lost == 3);
    fail_at = 0, dead = 1;
    CHECK("card gone: the PC is told every time", !copy() && usbcard_stats.lost == 4);
    slow_ms = 5000, clock_ms = 0;
    uint8_t one[512] = {0};
    CHECK("slow failures: given up before the PC does", !usbcard_move(&ops, true, 0, one, 1) && clock_ms < 30000);
    dead = 0, slow_ms = 0, fail_at = 1, moves = stuck = 0, stop_helps = 1;
    CHECK("a read that fails once is read again", usbcard_move(&ops, false, 0, one, 1));
    puts(failed ? "FAILED" : "ALL PASSED");
    return failed != 0;
}
