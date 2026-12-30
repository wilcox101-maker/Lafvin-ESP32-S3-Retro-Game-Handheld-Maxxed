// Firmware installer. The launcher checks a .img file, refreshes this app's own partition from
// it, then boots this app with the file's path. This app writes every other app partition.
//
// It stays the boot app until it has finished, and the path is kept in the boot settings on
// the card, so a power cut in the middle just means it starts again and carries on: blocks
// already written are found equal and skipped (rg_update_write_apps).
#include <rg_recovery.h>
#include <rg_system.h>
#include <rg_update.h>
#include <stdio.h>
#include <string.h>

#ifndef RG_UPDATER_TARGET
#define RG_UPDATER_TARGET RG_TARGET_NAME
#endif

static void progress(const char *label, int percent)
{
    static char last_label[20] = "";
    static int last_percent = -1;
    // Redrawing is slow next to a flash block; only do it when the number moves
    if (percent / 5 == last_percent / 5 && strcmp(label, last_label) == 0)
        return;
    snprintf(last_label, sizeof(last_label), "%s", label);
    last_percent = percent;
    rg_gui_draw_message("Installing update\n\n%s: %d%%\n\nDo not switch off.", label, percent);
    rg_system_tick(0);
}

void app_main(void)
{
    rg_app_t *app = rg_system_init(32000, NULL, NULL);
    const char *path = app->bootArgs;
    rg_audio_set_mute(true);
    rg_display_clear(C_BLACK);

    while (true)
    {
        const char *error = NULL;
        rg_update_info_t info = {0};

        if (!rg_storage_ready())
            error = "The card could not be read.";
        else if (!path || !path[0]) // started without a file: nothing to do here but to offer the ways on
            rg_recovery_run(false);
        else if ((error = rg_update_check_image(path, RG_UPDATER_TARGET, &info, &progress)))
            ;
        else if (info.signature == RG_UPDATE_NOT_SIGNED && !(app->bootFlags & RG_BOOT_UNSIGNED) && !rg_recovery_allow_unsigned())
            error = "The file is not signed.\nNothing was installed from it.";
        else
            error = rg_update_write_apps(path, NULL, RG_PROJECT_APP, &progress);

        rg_display_clear(C_BLACK);
        if (!error)
        {
            char message[160];
            snprintf(message, sizeof(message), "Version %s is installed.\nThe image file is still on the card.", info.version);
            rg_gui_alert("Update complete", message);
            rg_system_exit(); // boots the launcher
        }

        const rg_gui_option_t options[] = {
            {0, error, NULL, RG_DIALOG_FLAG_MESSAGE, NULL},
            {0, "", NULL, RG_DIALOG_FLAG_MESSAGE, NULL},
            {1, "Try again", NULL, RG_DIALOG_FLAG_NORMAL, NULL},
            {3, "Choose another file", NULL, RG_DIALOG_FLAG_NORMAL, NULL},
            {2, "Start the launcher anyway", NULL, RG_DIALOG_FLAG_NORMAL, NULL},
            RG_DIALOG_END,
        };
        int choice = rg_gui_dialog("Update failed", options, 2);
        rg_display_clear(C_BLACK);
        if (choice == 1 && !rg_storage_ready())
            rg_system_restart(); // the card is only looked for at the start
        else if (choice == 3)
            rg_recovery_restore_firmware();
        else if (choice == 2 &&
            rg_gui_confirm("Start the launcher?", "If the update stopped half way,\nthe launcher may not start and the\nfirmware must be flashed over USB.", false))
            rg_system_exit();
        rg_display_clear(C_BLACK);
    }
}
