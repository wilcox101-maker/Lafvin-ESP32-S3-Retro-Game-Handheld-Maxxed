#include "shared.h"
#include "link_play.h"

#ifdef RG_LINK
#include <esp_random.h>

#if RG_LINK == 1
#include <rg_linkble.h>
#define CARRIER(name) link_ble_##name
#else
#include <rg_linkserial.h>
#define CARRIER(name) link_serial_##name
#endif

#define BUTTON_DELAY 2       // frames, see link.md
#define SAY_WAITING 1000000  // us without the other kit's buttons before the screen says so

static link_t link;

#if RG_LINK == 2
// Two chip emulators have nobody to press buttons: both kits play at random, and the serial port tells
// what the runner (tools/tests/link/qemu_pair.py) compares. "LinkTest" in global.json picks a scene.
static int test_frame, test_scene = -1;

static uint32_t test_save_file(void)
{
    char *path = rg_emu_get_path(RG_PATH_SAVE_STATE, rg_system_get_app()->romPath);
    uint8_t *data = NULL;
    size_t size = 0;
    uint32_t hash = 0;
    if (rg_storage_read_file(path, (void **)&data, &size, 0))
        hash = rg_crc32(0, data, size);
    free(data);
    free(path);
    return hash;
}

static uint16_t test_buttons(void)
{
    static uint32_t seed, pad;
    if (seed == 0)
        seed = link.nonce;
    if (test_frame % 7 == 0)
        seed = seed * 1103515245 + 12345, pad = seed >> 16 & 0xFF;
    return pad;
}
#endif

void link_play_restart(void)
{
    const rg_app_t *app = rg_system_get_app();
    if (!rg_gui_confirm("Two players", "Both kits need this same game.\nThe game starts again from the beginning;\n"
                                       "what you have not saved is lost.\n\nStart?", false))
        return;
    rg_system_switch_app(app->name, app->configNs, app->romPath, RG_BOOT_ONCE | RG_BOOT_NETPLAY);
}

bool link_play_wanted(void)
{
    return rg_system_get_app()->bootFlags & RG_BOOT_NETPLAY;
}

static void __attribute__((noreturn)) leave(const char *why)
{
#if RG_LINK == 2
    printf("LINKTEST over frame %d reason %s save %08X\n", test_frame, why ?: "left", (unsigned)test_save_file());
#endif
    link_close(&link);
    rg_task_delay(100); // the goodbye has to get out before the restart
    rg_audio_set_mute(true);
    RG_LOGI("Link over: %s", why ?: "left by the player");
#if RG_LINK == 2
    while (true) // the launcher is not in the test image
        rg_task_delay(1000);
#endif
    if (why)
        rg_gui_alert("Two players", why);
    rg_system_exit();
}

// One step of waiting: keeps the link alive, and tells the system that we are.
static void idle(void)
{
    link.io.wait(link.io.ctx, 10000);
    CARRIER(deliver)(&link);
    link_poll(&link);
    rg_system_tick(0);
}

void link_play_connect(uint32_t game)
{
    uint32_t nonce = esp_random() | 1;
    link_io_t io = CARRIER(io)();
    link_state_t said = LINK_LOST;

    if (!CARRIER(start)(nonce))
    {
        rg_gui_alert("Two players", "The radio could not start.");
        rg_system_exit();
    }
    link_init(&link, &io, LINK_KIND_PADS, game, nonce, BUTTON_DELAY);
    CARRIER(attach)(&link);

    while (link.state != LINK_CONNECTED)
    {
        if (link.state != said)
        {
            said = link.state;
            rg_gui_draw_message(said == LINK_WRONG_GAME
                                    ? "The other kit has a different game\nor firmware version.\n\nB: back"
                                    : "Looking for the other kit...\n\nStart the same game there\nwith Two players.\n\nB: back");
        }
        idle();
        if (rg_input_read_gamepad() & RG_KEY_B)
            leave(NULL);
    }
    RG_LOGI("Linked as player %d, buttons %d frames ahead", link.player + 1, link.delay);
    rg_display_clear(C_BLACK);
}

void link_play_pads(uint16_t own, uint16_t both[2])
{
    CARRIER(deliver)(&link);
    link_poll(&link);
#if RG_LINK == 2
    own = test_buttons();
#endif
    link_pads_push(&link, own);
    for (bool said = false; !link_pads_pull(&link, both, SAY_WAITING); said = true)
    {
        if (link.state != LINK_CONNECTED)
            leave("The other kit is gone.");
        if (!said)
            rg_gui_draw_message("Waiting for the other kit...\n\nMENU: leave");
        rg_system_tick(0);
        if (rg_input_read_gamepad() & RG_KEY_MENU)
            leave(NULL);
    }
}

void link_play_check(uint32_t hash)
{
    link_pads_hash(&link, hash);
#if RG_LINK == 2
    if (test_scene < 0)
    {
        test_scene = rg_settings_get_number(NS_GLOBAL, "LinkTest", 0);
        printf("LINKTEST player %d delay %d save %08X\n", link.player + 1, link.delay, (unsigned)test_save_file());
    }
    test_frame++;
    if (test_frame % 60 == 0)
        printf("LINKTEST frame %d hash %08X ms %d stalls %d stall_ms %d worst_ms %d resent %d\n", test_frame, (unsigned)hash,
               (int)(rg_system_timer() / 1000), (int)link.stats.stalls, (int)(link.stats.stall_us / 1000),
               (int)(link.stats.worst_stall_us / 1000), (int)link.stats.resent);
    if (test_frame == 300)
        printf("LINKTEST saving gave %d\n", rg_emu_save_state(0));
    if (test_scene == 1 && link.player == 1 && test_frame == 600) // the menu is open for 6 seconds
        for (int64_t end = rg_system_timer() + 6000000; rg_system_timer() < end;)
            idle();
    if (test_scene == 2 && link.player == 1 && test_frame == 600)
        leave(NULL);
#endif
    if (link.desync)
        leave("The two games no longer match.\nPlease start again.");
}

void link_play_menu(void)
{
    rg_audio_set_mute(true);
    rg_gui_draw_message("Two-player game, you are player %d\n\nA: leave the game\nB: play on", link.player + 1);
    rg_input_wait_for_key(RG_KEY_ANY, false, 1000);
    while (link.state == LINK_CONNECTED)
    {
        uint32_t keys = rg_input_read_gamepad();
        if (keys & RG_KEY_A)
            leave(NULL);
        if (keys & RG_KEY_B)
            break;
        idle();
    }
    rg_input_wait_for_key(RG_KEY_ANY, false, 1000);
    rg_audio_set_mute(false);
}
#endif
