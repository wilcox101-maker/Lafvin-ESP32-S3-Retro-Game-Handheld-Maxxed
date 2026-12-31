// Runs on a PC: waiting for Wi-Fi with a pretend network and clock. Started by test_dialogs.sh, needs SDL2. MIT licence.
#define RG_ENABLE_NETWORKING 1
#include "rg_system.h"
#include "rg_network.h"
#include <stdio.h>
#include <string.h>

static int64_t now;
static int joins_at, reason, keys_from, state = RG_NETWORK_CONNECTING; // times in ms, 0 = never
static bool ap_mode, enabled = true, configured = true;

static int64_t fake_timer(void) { return now; }
static void fake_delay(int ms) { now += ms * 1000; }
static void fake_tick(int busy) {}
static uint32_t fake_keys(void) { return keys_from && now >= keys_from * 1000LL ? RG_KEY_B : 0; }
static bool fake_wait(rg_key_t mask, bool pressed, int timeout) { return true; }
static bool fake_boolean(const char *section, const char *key, bool value) { return enabled; }
static bool fake_config(int slot, rg_wifi_config_t *out) { return configured; }
static rg_network_t fake_info(void)
{
    rg_network_t info = {.name = "Home", .state = state, .ap_mode = ap_mode, .reason = reason};
    if (joins_at && now >= joins_at * 1000LL)
        info.state = RG_NETWORK_CONNECTED;
    return info;
}
#define rg_system_timer fake_timer
#define rg_task_delay fake_delay
#define rg_system_tick fake_tick
#define rg_input_read_gamepad fake_keys
#define rg_input_wait_for_key fake_wait
#define rg_settings_get_boolean fake_boolean
#define rg_network_wifi_read_config fake_config
#define rg_network_get_info fake_info
#include "../../components/retro-go/rg_gui.c"

static int failed;
static void check(const char *what, const char *expected, int at)
{
    now = 0;
    const char *got = rg_gui_wait_for_network();
    const int ms = now / 1000;
    const bool ok = (expected ? got && strstr(got, expected) : !got) && ms >= at && ms <= at + 100;
    printf("%s  %s: %s after %d ms\n", ok ? "ok  " : "FAIL", what, got ? got : "connected", ms);
    failed += !ok;
}

int main(void)
{
    static uint16_t pixels[320 * 240];
    gui.screen_width = 320, gui.screen_height = 240, gui.screen_buffer = pixels;
    rg_gui_use_font(0);
    state = RG_NETWORK_CONNECTED;
    check("already connected", NULL, 0);
    ap_mode = true;
    check("access point", "access point", 0);
    ap_mode = false, state = RG_NETWORK_CONNECTING, joins_at = 4000, reason = 201;
    check("joins after three failures", NULL, 4000);
    joins_at = 0;
    check("no such network", "not found", 20000);
    reason = 15;
    check("wrong password", "password", 20000);
    reason = 2;
    check("anything else", "did not answer", 20000);
    keys_from = 3000;
    check("B", "Stopped", 3000);
    keys_from = 0, state = RG_NETWORK_DISCONNECTED;
    check("started, but nothing happens", "did not start", 0);
    configured = false;
    check("no network set up", "No Wi-Fi network", 0);
    enabled = false;
    check("switched off", "switched off", 0);
    exit(failed ? 1 : 0);
}
