/*
 * L and R for kits that have no shoulder buttons (the LAFVIN kit has ten: d-pad, A, B, START, SELECT,
 * MENU, OPTION). While this is on, OPTION is the GBA's L and MENU is its R. Holding both for about
 * half a second opens a short chooser (game menu or options), so both menus stay in reach. L and R go
 * to the game during that half second, so games that want L+R together still get it.
 * Setting: per app, "Shoulders" (1 = on, the default where the board has no L or R key).
 */
#ifndef GBSP_SHOULDERS_H
#define GBSP_SHOULDERS_H

#ifndef GBSP_SHOULDERS_TEST /* tools/tests/test_gba_shoulders.c supplies its own stand-ins */
#include <rg_system.h>
#endif

#define GBSP_SHOULDER_HOLD_FRAMES 30

static int gbsp_shoulders_on = -1;
static int gbsp_shoulders_held;
static bool gbsp_shoulders_wait_release;

static inline bool gbsp_shoulders_enabled(void)
{
    if (gbsp_shoulders_on < 0)
    {
        bool native = rg_input_key_is_present(RG_KEY_L) && rg_input_key_is_present(RG_KEY_R);
        gbsp_shoulders_on = rg_settings_get_number(NS_APP, "Shoulders", native ? 0 : 1) ? 1 : 0;
    }
    return gbsp_shoulders_on;
}

/* Returns 0, RG_KEY_MENU or RG_KEY_OPTION: which menu the player picked after holding both. */
static inline uint32_t gbsp_shoulders_chooser(void)
{
    const rg_gui_option_t choices[] = {
        {0, _("Continue"), NULL, RG_DIALOG_FLAG_NORMAL, NULL},
        {RG_KEY_MENU, _("Game menu"), NULL, RG_DIALOG_FLAG_NORMAL, NULL},
        {RG_KEY_OPTION, _("Options"), NULL, RG_DIALOG_FLAG_NORMAL, NULL},
        RG_DIALOG_END,
    };
    /* silence while the game stands still, as the firmware's own menus do (rg_gui.c); without it
       the sound chip driver keeps repeating the last buffer it was given */
    rg_audio_set_mute(true);
    intptr_t sel = rg_gui_dialog(_("OPTION = L   MENU = R"), choices, 1);
    rg_audio_set_mute(false);
    return (sel == RG_KEY_MENU || sel == RG_KEY_OPTION) ? (uint32_t)sel : 0;
}

/* Turns MENU and OPTION into R and L. Sets *chord when both were held long enough. */
static inline uint32_t gbsp_shoulders_map(uint32_t keys, bool *chord)
{
    *chord = false;
    if (!gbsp_shoulders_enabled())
        return keys;
    const uint32_t both = RG_KEY_MENU | RG_KEY_OPTION;
    if (gbsp_shoulders_wait_release)
    {
        if (keys & both)
            return keys & ~both;
        gbsp_shoulders_wait_release = false;
    }
    if ((keys & both) == both)
    {
        if (++gbsp_shoulders_held >= GBSP_SHOULDER_HOLD_FRAMES)
        {
            gbsp_shoulders_held = 0;
            gbsp_shoulders_wait_release = true;
            *chord = true;
            return keys & ~both;
        }
    }
    else
        gbsp_shoulders_held = 0;
    uint32_t out = keys & ~both;
    if (keys & RG_KEY_OPTION) out |= RG_KEY_L;
    if (keys & RG_KEY_MENU) out |= RG_KEY_R;
    return out;
}

static rg_gui_event_t gbsp_shoulders_option(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event == RG_DIALOG_PREV || event == RG_DIALOG_NEXT)
    {
        gbsp_shoulders_on = !gbsp_shoulders_enabled();
        rg_settings_set_number(NS_APP, "Shoulders", gbsp_shoulders_on);
    }
    strcpy(option->value, gbsp_shoulders_enabled() ? _("OPTION / MENU") : _("Off"));
    return RG_DIALOG_VOID;
}

#endif
