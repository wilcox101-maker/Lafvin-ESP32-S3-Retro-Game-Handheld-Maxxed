#pragma once
// Runs the PICO-8 cart app->romPath. Never returns.
void pico8_main(void);
// For rg_handlers_t's configLoaded: the game's stack has to be one piece of internal memory, and a
// Bluetooth pad's radio, started later in rg_system_init, leaves only small ones. So this keeps a
// piece for it, if the game is a PICO-8 cart.
void pico8_hold_memory(const char *configNs);
