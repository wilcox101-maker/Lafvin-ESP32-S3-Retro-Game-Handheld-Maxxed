#pragma once
// Bluetooth LE carrier for rg_linkcore: finds the other kit, connects, and moves packets.
// The NimBLE host must not be in use for a controller at the same time.
#include "rg_linkcore.h"

bool link_ble_start(uint32_t nonce); // the kit with the lower nonce makes the connection
bool link_ble_connected(void);
link_io_t link_ble_io(void);        // for link_init()
void link_ble_deliver(link_t *l);   // hands waiting packets to link_receive(); call before link_poll()
void link_ble_attach(link_t *l);    // lets wait() deliver them too

typedef struct
{
    uint32_t no_buffer, queue_full; // packets dropped here, sending and receiving
    uint16_t interval;              // in 1.25 ms, 0 until connected
    int8_t rssi;
} link_ble_info_t;
link_ble_info_t link_ble_info(void);
