// Starts the PICO-8 player the way the kit's launcher does, on a PC. See build_pc.sh.
#include <rg_system.h>
#include <stdlib.h>
#include <string.h>
#include "p8_emu.h"
#include "pico8_app.h"

int main(int argc, char **argv)
{
    rg_app_t *app = rg_system_init(22050, NULL, NULL);
    app->romPath = argc > 1 ? argv[1] : RG_BASE_PATH_ROMS "/pico8/game.p8";
    app->configNs = "pico8";
    // As femto8's -x: a cart without _update or _draw ends when its last line has run
    p8_set_skip_main_loop_if_no_callbacks(getenv("P8_NO_WAIT") != NULL);
    pico8_main();
    return 0;
}
