// Starts Tyrian the way the kit's launcher does, on a PC. See build_pc.sh.
#include <rg_system.h>
#include "tyrian.h"

int main(void)
{
    rg_app_t *app = rg_system_init(22050, NULL, NULL);
    app->romPath = RG_BASE_PATH_ROMS "/tyrian/tyrian.hdt";
    app->configNs = "tyrian";
    tyrian_main();
}
