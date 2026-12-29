// The kit's ten buttons (and L, R, X, Y of a Bluetooth pad) as Quake keys, and the way into
// Retro-Go's menus. Replaces esp_input.c of recrof/Quake-ESP32S3. GPL-2.0-or-later
#include <rg_system.h>
#include "quakedef.h"
#include "keyboard.h"
#include "quake_port.h"
#undef printf

#define OPTION_TAP_US 300000    // shorter than this, with nothing else pressed: options menu

static const struct
{
    uint32_t button;
    uint8_t game, menu;
} keymap[] = {
    // in the game these are the keys Quake's own default bindings know
    {RG_KEY_UP,     K_UPARROW,    K_UPARROW},
    {RG_KEY_DOWN,   K_DOWNARROW,  K_DOWNARROW},
    {RG_KEY_LEFT,   K_LEFTARROW,  K_LEFTARROW},
    {RG_KEY_RIGHT,  K_RIGHTARROW, K_RIGHTARROW},
    {RG_KEY_A,      K_CTRL,       K_ENTER},     // fire
    {RG_KEY_B,      K_SPACE,      K_ESCAPE},    // jump, swim up
    {RG_KEY_SELECT, '/',          0},           // next weapon
    {RG_KEY_START,  K_ESCAPE,     K_ESCAPE},    // Quake's menu
    {RG_KEY_OPTION, K_ALT,        0},           // held: left and right step sideways
    {RG_KEY_L,      ',',          0},           // sidestep
    {RG_KEY_R,      '.',          0},
    {RG_KEY_X,      K_SHIFT,      0},           // run
    {RG_KEY_Y,      K_TAB,        0},           // scores
};
static uint8_t sentKey[RG_COUNT(keymap)];
static uint32_t oldButtons;
static int64_t optionTime;
static bool optionAlone;

qboolean qk_yes_no(void);        // menu.c
extern qboolean scr_modal;       // a question is waiting for its answer
void qk_frame_start(void);       // qk_system.c

#ifdef QK_SELFTEST
uint32_t qk_selftest_buttons(void);
#define READ_BUTTONS() qk_selftest_buttons()
#else
#define READ_BUTTONS() rg_input_read_gamepad()
#endif

static void release_all(void)
{
    for (int i = 0; i < RG_COUNT(keymap); i++)
    {
        if (sentKey[i])
            Key_Event(sentKey[i], false);
        sentKey[i] = 0;
    }
}

static void kit_menu(bool options)
{
    release_all();
    qk_video_wait();
    if (options)
    {
        rg_audio_set_mute(true);
        rg_gui_options_menu();
        rg_audio_set_mute(false);
    }
    else
        rg_gui_game_menu();
    qk_video_redraw();
    scr_fullupdate = 0;                                 // the status bar too
    oldButtons = RG_KEY_ALL;                            // what is still held does nothing until let go
    optionAlone = false;
}

void Sys_SendKeyEvents(void)
{
    if (!scr_modal)
        qk_frame_start();
    uint32_t buttons = READ_BUTTONS();
    // buttons held through a menu count again once they have been released
    static uint32_t blocked;
    if (oldButtons == RG_KEY_ALL)
    {
        blocked = buttons;
        oldButtons = 0;
    }
    blocked &= buttons;
    buttons &= ~blocked;
    uint32_t pressed = buttons & ~oldButtons;

    if ((pressed & RG_KEY_MENU) && !scr_modal)
    {
        kit_menu(false);
        return;
    }
    if ((pressed & RG_KEY_OPTION) && !scr_modal)
    {
        optionTime = rg_system_timer();
        optionAlone = true;
    }
    if (buttons & ~RG_KEY_OPTION)
        optionAlone = false;
    if ((oldButtons & RG_KEY_OPTION) && !(buttons & RG_KEY_OPTION) && optionAlone
        && rg_system_timer() - optionTime < OPTION_TAP_US)
    {
        kit_menu(true);
        return;
    }

    bool inMenu = key_dest != key_game;
    uint32_t changed = buttons ^ oldButtons;
    oldButtons = buttons;
    for (int i = 0; i < RG_COUNT(keymap); i++)
    {
        if (!(changed & keymap[i].button))
            continue;
        if (buttons & keymap[i].button)
        {
            uint8_t key = inMenu ? keymap[i].menu : keymap[i].game;
            // yes/no questions (quit, new game while one is running): A is yes, B is no
            if (keymap[i].button == RG_KEY_A && qk_yes_no())
                key = 'y';
            else if (keymap[i].button == RG_KEY_B && qk_yes_no())
                key = 'n';
            sentKey[i] = key;
            if (key)
                Key_Event(key, true);
        }
        else if (sentKey[i])
        {
            Key_Event(sentKey[i], false);
            sentKey[i] = 0;
        }
    }
}

void IN_Init(void) {}
void IN_Shutdown(void) {}
void IN_Commands(void) {}
void IN_Move(usercmd_t *cmd) {}
