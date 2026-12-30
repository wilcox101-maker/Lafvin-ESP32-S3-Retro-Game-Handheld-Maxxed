#include "usbcard.h"

volatile usbcard_stats_t usbcard_stats;

// When a card turns down a block in the middle of a write, ESP-IDF 5.3's sdspi_host.c (start_command_write_blocks)
// returns without the stop token, and the card can go on refusing whatever comes next. So a plain second try
// isn't enough: first end the transfer, and if that doesn't help, start the card anew.
bool usbcard_move(const usbcard_ops_t *ops, bool write, uint32_t sector, void *data, size_t count)
{
    const int64_t start = ops->now_ms();
    for (int i = 0; i < USBCARD_TRIES; ++i)
    {
        const int error = ops->move(write, sector, data, count);
        if (error == 0)
            return true;
        usbcard_stats.repeated++;
        usbcard_stats.last_error = error;
        if (i == USBCARD_TRIES - 1 || ops->now_ms() - start > USBCARD_GIVE_UP_MS)
            break;
        ops->stop();
        ops->wait(10 << i);
        if (i > 0)
        {
            usbcard_stats.restarts++;
            ops->restart(); // if it fails, the next try fails too
        }
    }
    usbcard_stats.lost++;
    return false;
}
