// STORETEST=1 at build time: extra apps start themselves, one step per start of the launcher, and the results go to
// the serial port. For tools/lafvin/store_qemu.sh, never in a build for a kit.
#ifdef STORE_SELFTEST
#include <rg_system.h>
#include <stdio.h>

#include "store.h"

#define STEP_PATH RG_BASE_PATH "/apps/step.txt"
#define APP_PATH  RG_BASE_PATH "/apps/kit-test.bin"

static void flip_byte(void)
{
    FILE *fp = fopen(APP_PATH, "r+b");
    fseek(fp, 200000, SEEK_SET);
    const int byte = fgetc(fp);
    fseek(fp, 200000, SEEK_SET);
    fputc(byte ^ 1, fp);
    fclose(fp);
}

// Written when a step is through, so that a step in which QEMU itself crashed is done again
static void step_done(int step)
{
    FILE *fp = fopen(STEP_PATH, "w");
    fprintf(fp, "%d", step + 1);
    fclose(fp);
}

void store_selftest(void)
{
    static const char *const games[] = {"/sd/roms/test/Spiel \xC3\xA4.bin", "", "crash"};
    int step = 0;
    FILE *fp = fopen(STEP_PATH, "r");
    if (fp)
    {
        fscanf(fp, "%d", &step);
        fclose(fp);
    }
    printf("STORETEST step %d, installed: %s\n", step, store_get_installed(0) ? store_get_installed(0)->id : "none");
    if (step == 3)
    {
        const char *error = store_prepare_app("nothing", "");
        printf("STORETEST unknown app: %s\n", error ?: "STARTED");
        flip_byte();
        error = store_prepare_app("kit-test", "");
        printf("STORETEST damaged app: %s\n", error ?: "STARTED");
        flip_byte();
        step_done(step);
        rg_system_restart();
    }
    if (step >= 4)
    {
        const char *error = store_prepare_app("kit-test", "");
        printf("STORETEST repaired app: %s\nSTORETEST done\n", error ?: "started");
        return;
    }
    const int64_t start = rg_system_timer();
    const char *error = store_prepare_app("kit-test", games[step]);
    printf("STORETEST ready after %d ms: %s\n", (int)((rg_system_timer() - start) / 1000), error ?: "ok");
    step_done(step);
    if (!error)
        rg_system_switch_app(EXTRAS_PARTITION, NULL, NULL, 0);
}
#endif
