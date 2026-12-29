#pragma once
// Test carrier for rg_linkcore: packets over the second serial port. For two chip emulators (QEMU)
// joined by a program that delays and loses packets; the kit has no such cable.
#include "rg_linkcore.h"

bool link_serial_start(uint32_t nonce);
bool link_serial_connected(void);
link_io_t link_serial_io(void);
void link_serial_deliver(link_t *l);
void link_serial_attach(link_t *l);
