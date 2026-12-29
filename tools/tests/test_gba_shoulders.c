// Host test for gbsp/main/gbsp_shoulders.h: OPTION and MENU standing in for the GBA's L and R.
//   cc -Wall -Wno-unused-function tools/tests/test_gba_shoulders.c -o /tmp/test_gba_shoulders && /tmp/test_gba_shoulders
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { RG_KEY_A = 1 << 4, RG_KEY_MENU = 1 << 6, RG_KEY_OPTION = 1 << 7, RG_KEY_L = 1 << 10, RG_KEY_R = 1 << 11 };
enum { RG_DIALOG_FLAG_NORMAL, RG_DIALOG_PREV, RG_DIALOG_NEXT, RG_DIALOG_VOID };
typedef int rg_gui_event_t;
typedef struct rg_gui_option_s { intptr_t arg; const char *label; char *value; int flags; void *cb; } rg_gui_option_t;
#define RG_DIALOG_END {0, NULL, NULL, 0, NULL}
#define NS_APP 0
#define _(x) x
static int stored = -1, has_lr;
static bool rg_input_key_is_present(int key) { return has_lr; }
static int rg_settings_get_number(int ns, const char *key, int def) { return stored < 0 ? def : stored; }
static void rg_settings_set_number(int ns, const char *key, int value) { stored = value; }
static int mutes, muted;
static void rg_audio_set_mute(bool m) { mutes++; muted = m; }
static int dialog_muted = -1;
static intptr_t rg_gui_dialog(const char *title, const rg_gui_option_t *options, int sel) { dialog_muted = muted; return RG_KEY_MENU; }

#define GBSP_SHOULDERS_TEST
#include "../../gbsp/main/gbsp_shoulders.h"

static int failures;
#define CHECK(cond, name) do { bool ok_ = (cond); printf("%s  %s\n", ok_ ? "ok  " : "FAIL", name); if (!ok_) failures++; } while (0)

int main(void)
{
    bool chord;
    CHECK(gbsp_shoulders_enabled(), "on by default on a board with no L or R key");
    CHECK(gbsp_shoulders_map(RG_KEY_OPTION | RG_KEY_A, &chord) == (RG_KEY_L | RG_KEY_A) && !chord, "OPTION is L, other keys pass");
    CHECK(gbsp_shoulders_map(RG_KEY_MENU, &chord) == RG_KEY_R && !chord, "MENU is R and opens no menu");

    const uint32_t both = RG_KEY_MENU | RG_KEY_OPTION;
    bool early = false, lr = true;
    for (int i = 0; i < GBSP_SHOULDER_HOLD_FRAMES - 1; i++)
    {
        lr &= gbsp_shoulders_map(both, &chord) == (RG_KEY_L | RG_KEY_R);
        early |= chord;
    }
    CHECK(lr && !early, "both held under the limit: the game gets L+R, no menu");
    CHECK(gbsp_shoulders_map(both, &chord) == 0 && chord, "both held to the limit: menu chooser, keys withheld");
    CHECK(gbsp_shoulders_map(both, &chord) == 0 && !chord, "still held afterwards: nothing until released");
    CHECK(gbsp_shoulders_map(RG_KEY_MENU, &chord) == 0, "one still held afterwards: nothing");
    CHECK(gbsp_shoulders_map(0, &chord) == 0 && gbsp_shoulders_map(RG_KEY_MENU, &chord) == RG_KEY_R, "after release MENU is R again");

    for (int i = 0; i < GBSP_SHOULDER_HOLD_FRAMES - 1; i++) gbsp_shoulders_map(both, &chord);
    gbsp_shoulders_map(RG_KEY_MENU, &chord);
    for (int i = 0; i < GBSP_SHOULDER_HOLD_FRAMES - 1; i++) gbsp_shoulders_map(both, &chord);
    CHECK(!chord, "a break in the hold starts the count again");
    CHECK(gbsp_shoulders_chooser() == RG_KEY_MENU, "chooser hands back the picked menu key");
    CHECK(dialog_muted == 1 && muted == 0 && mutes == 2, "sound is muted while the chooser is up and back on after");

    gbsp_shoulders_on = 0;
    CHECK(gbsp_shoulders_map(both, &chord) == both && !chord, "switched off: MENU and OPTION pass untouched");
    gbsp_shoulders_on = -1; stored = -1; has_lr = 1;
    CHECK(!gbsp_shoulders_enabled(), "off by default on a board that has L and R");

    printf(failures ? "%d FAILED\n" : "all passed\n", failures);
    return failures != 0;
}
