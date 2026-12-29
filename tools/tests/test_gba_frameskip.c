// Host test of the GBA app's automatic frame skipping (gbsp/main/gbsp_frameskip_controller.h), with frame
// times measured on the kit (bench row 72, Butano Fighter).
// cc -I gbsp/main tools/tests/test_gba_frameskip.c -o /tmp/t && /tmp/t
#include <stdio.h>
#include "gbsp_frameskip_controller.h"

static gp_fs_t s;
static int failed, raises;

// all_drawn: cost of a drawn frame when none are skipped (the second core has less slack then)
static int play(int seconds, uint32_t all_drawn, uint32_t drawn, uint32_t skipped)
{
    raises = 0;
    for (int i = 0; i < seconds; i++)
    {
        int before = s.level;
        uint32_t left = 0;
        for (int f = 0; f < 60; f++)
        {
            gp_fs_record(&s, left ? skipped : before ? drawn : all_drawn, !left);
            left = gp_fs_next(&s, left);
        }
        gp_fs_update(&s, 16666);
        raises += s.level > before;
    }
    return s.level;
}

static void check(const char *what, bool ok)
{
    printf("%s: %s\n", ok ? "ok    " : "FAILED", what);
    failed += !ok;
}

int main(void)
{
    gp_fs_init(&s, gp_fs_profile(GP_FS_S3), -1);
    check("calm from the start draws every frame", play(20, 10000, 10000, 5900) == 0);
    check("a busy scene skips frames", play(20, 25800, 25800, 9560) == 2);
    check("calm again draws every frame within 40 s", play(40, 10000, 10000, 5900) == 0);
    play(20, 25800, 25800, 9560);
    int level = play(300, 18500, 10000, 5900);
    check("frames too slow when all are drawn: skips one", level == 1 || raises > 0);
    printf("        tries in 300 s: %d\n", raises);
    check("and tries again only now and then (3, 6, 12, 24, then every 30 s)", raises <= 12);
    gp_fs_init(&s, gp_fs_profile(GP_FS_S3), 1);
    check("a fixed setting never changes", play(60, 10000, 10000, 5900) == 1);
    puts(failed ? "FAILED" : "all passed");
    return failed != 0;
}
