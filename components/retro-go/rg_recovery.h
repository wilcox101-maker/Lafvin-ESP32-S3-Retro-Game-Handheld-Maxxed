#pragma once

#include <stdbool.h>

// The pages for getting a kit going again: firmware from the card, settings from their backup.

void rg_recovery_run(bool launcher_broken); // does not return; says why it opened when the launcher keeps crashing

// Lists the firmware files on the card. Returns only when nothing was chosen. Also for the updater, when it can't go on.
void rg_recovery_restore_firmware(void);

// Asks before a firmware file without the owner's signature is installed. "No" is chosen.
bool rg_recovery_allow_unsigned(void);

// Also in the launcher (System page) and the About menu. A restart follows where settings were changed.
bool rg_recovery_have_backup(void);
void rg_recovery_backup_settings(void);
void rg_recovery_restore_settings(void);
void rg_recovery_reset_settings(void);
