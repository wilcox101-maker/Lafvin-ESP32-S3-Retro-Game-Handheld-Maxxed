#include "rg_system.h"
#include "rg_backup.h"
#include "rg_recovery.h"
#include "rg_signature.h"
#include "rg_update.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define BACKUP_FILE RG_BASE_PATH "/settings-backup.bin" // made by hand
#define UNDO_FILE   RG_BASE_PATH "/settings-undo.bin"   // made before every reset and restore

#if defined(RG_UPDATER_APPLICATION) && defined(RG_UPDATER_TARGET) && defined(RG_UPDATER_DOWNLOAD_LOCATION)
#define HAVE_INSTALLER 1
#endif

// A menu whose entries explain themselves: under the list there are lines for everybody, then one with the details
typedef struct
{
    const char *label;
    char hint[120]; // two lines
    char detail[70];
    bool disabled;
} entry_t;

static const entry_t *shown;
static char hint_text[130], detail_text[70];

static int text_width(const char *text)
{
    return rg_gui_draw_text(0, 0, 0, text, 0, 0, RG_TEXT_DUMMY_DRAW | RG_TEXT_MULTILINE).width;
}

// What fits in every dialog on one line (rg_gui_draw_dialog)
static int line_width(void)
{
    return rg_display_get_width() * 67 / 100;
}

static rg_gui_event_t entry_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event == RG_DIALOG_FOCUS_GAINED)
    {
        const entry_t *entry = &shown[option->arg];
        // Always two lines, so that the box keeps its size
        snprintf(hint_text, sizeof(hint_text), "%s", entry->hint);
        for (char *end = hint_text + strlen(hint_text); end > hint_text && !strchr(entry->hint, '\n') && text_width(hint_text) > line_width();)
        {
            char *space = end;
            while (space > hint_text && *space != ' ')
                space--;
            if (space == hint_text)
                break;
            strcpy(hint_text, entry->hint);
            *space = '\n';
            end = space - 1;
        }
        if (!strchr(hint_text, '\n'))
            strcat(hint_text, "\n ");
        snprintf(detail_text, sizeof(detail_text), "%s", entry->detail[0] ? entry->detail : " ");
        for (size_t len = strlen(detail_text); len > 3 && text_width(detail_text) > line_width(); --len)
            strcpy(detail_text + len - 3, "..");
    }
    return event == RG_DIALOG_ENTER ? RG_DIALOG_SELECT : RG_DIALOG_VOID;
}

// Returns the entry's number, or -1
static int menu(const char *title, const entry_t *entries, int count, int selected)
{
    rg_gui_option_t options[count + 5];
    // An empty line as wide as the texts can be, so that the box keeps its size
    char blank[100] = " ";
    for (size_t len = 1; len < sizeof(blank) - 1 && text_width(blank) < line_width(); ++len)
        strcpy(blank + len, " ");
    rg_gui_option_t *option = options;
    for (int i = 0; i < count; ++i)
        *option++ = (rg_gui_option_t){i, entries[i].label, NULL, entries[i].disabled ? RG_DIALOG_FLAG_DISABLED : RG_DIALOG_FLAG_NORMAL, &entry_cb};
    *option++ = (rg_gui_option_t){0, blank, NULL, RG_DIALOG_FLAG_MESSAGE, NULL};
    *option++ = (rg_gui_option_t){0, hint_text, NULL, RG_DIALOG_FLAG_MESSAGE, NULL};
    *option++ = (rg_gui_option_t){0, detail_text, NULL, RG_DIALOG_FLAG_SKIP, NULL};
    *option++ = (rg_gui_option_t)RG_DIALOG_END;
    shown = entries;
    strcpy(hint_text, " \n ");
    strcpy(detail_text, " ");
    intptr_t choice = rg_gui_dialog(title, options, selected);
    return choice == RG_DIALOG_CANCELLED ? -1 : (int)choice;
}

static void format_date(char *out, size_t size, uint32_t when)
{
    time_t t = when;
    strftime(out, size, "%Y-%m-%d %H:%M", localtime(&t));
}

static uint32_t now(void)
{
    return (uint32_t)time(NULL);
}

static const char *version(void)
{
    return rg_system_get_app()->version;
}

static bool describe(const char *path, entry_t *entry)
{
    rg_backup_info_t info;
    char date[24];
    if (rg_backup_check(path, &info) != NULL)
        return false;
    format_date(date, sizeof(date), info.time);
    snprintf(entry->detail, sizeof(entry->detail), "%s, %.24s", date, info.version);
    return true;
}

bool rg_recovery_have_backup(void)
{
    return rg_storage_exists(BACKUP_FILE) || rg_storage_exists(BACKUP_FILE ".new") || rg_storage_exists(UNDO_FILE) ||
           rg_storage_exists(UNDO_FILE ".new");
}

void rg_recovery_backup_settings(void)
{
    if (!rg_gui_confirm("Back up settings", "Keeps your settings, favourites\nand Wi-Fi password in one file\non the card. An older backup\nis replaced.", true))
        return;
    rg_settings_commit();
    const char *error = rg_backup_make(BACKUP_FILE, RG_BASE_PATH_CONFIG, version(), now());
    rg_storage_commit();
    rg_gui_alert("Back up settings", error ?: "Done.\n\nretro-go/settings-backup.bin");
}

void rg_recovery_restore_settings(void)
{
    entry_t entries[2] = {0};
    const char *files[2];
    int count = 0;

    entries[count] = (entry_t){.label = "Your backup", .hint = "The settings as they were when\nyou made the backup."};
    if (describe(BACKUP_FILE, &entries[count]))
        files[count++] = BACKUP_FILE;
    entries[count] = (entry_t){.label = "Undo the last change", .hint = "The settings from before the\nlast reset or restore."};
    if (count < 2 && describe(UNDO_FILE, &entries[count]))
        files[count++] = UNDO_FILE;
    if (count == 0)
    {
        rg_gui_alert("Restore settings", rg_recovery_have_backup() ? "The backup is damaged.\nYour settings stay as they are."
                                                                   : "There is no backup yet.");
        return;
    }
    int choice = menu("Restore settings", entries, count, 0);
    if (choice < 0)
        return;
    if (!rg_gui_confirm("Restore settings", "Bring these settings back?\nGames and saves are not touched.\nThe kit then starts again.", false))
        return;

    rg_settings_commit(); // so that the undo copy has them
    const char *error = rg_backup_restore(files[choice], RG_BASE_PATH_CONFIG, UNDO_FILE, version(), now());
    rg_storage_commit();
    if (error)
        rg_gui_alert("Restore settings", error);
    rg_settings_init(true, false); // what is in memory must not be written over them
    rg_system_exit();
}

void rg_recovery_reset_settings(void)
{
    if (!rg_gui_confirm("Reset all settings", "Back to how the kit was at first.\nFavourites and Wi-Fi go too.\nGames and saves stay.\n\nA backup is made, Restore\nsettings can undo this.", false))
        return;
    rg_settings_commit();
    if (rg_storage_exists(RG_BASE_PATH_CONFIG))
    {
        const char *error = rg_backup_make(UNDO_FILE, RG_BASE_PATH_CONFIG, version(), now());
        char message[160];
        snprintf(message, sizeof(message), "%s\n\nReset without a backup?", error ?: "");
        if (error && !rg_gui_confirm("No backup was made", message, false))
            return;
    }
    rg_storage_delete(RG_BASE_PATH_CACHE);
    rg_settings_reset();
    rg_settings_init(true, false);
    rg_system_exit();
}

bool rg_recovery_allow_unsigned(void)
{
    return rg_gui_confirm("Not signed", "This file has no signature, so the\nkit can't tell who made it.\nInstall it only if you made it\nor trust where it comes from.\n\nGo on with it?", false);
}

#ifdef HAVE_INSTALLER
#define PER_PAGE 6
#define MAX_IMAGES 60

typedef struct
{
    char *path;
    const char *error;
    size_t size;
    rg_update_info_t info;
    char label[48];
} image_t;

typedef struct
{
    image_t *images;
    int count;
} images_t;

static int image_cb(const rg_scandir_t *entry, void *arg)
{
    images_t *list = arg;
    if (!rg_extension_match(entry->path, "img") || entry->basename[0] == '.')
        return RG_SCANDIR_SKIP;
    if (list->count >= MAX_IMAGES)
        return RG_SCANDIR_STOP;
    image_t *image = &list->images[list->count++];
    image->path = strdup(entry->path);
    image->size = entry->size;
    image->error = rg_update_read_info(entry->path, RG_UPDATER_TARGET, &image->info);
    return RG_SCANDIR_CONTINUE;
}

static int newest_first(const void *a, const void *b)
{
    const uint32_t x = ((const image_t *)a)->info.timestamp, y = ((const image_t *)b)->info.timestamp;
    return x < y ? 1 : x > y ? -1 : 0;
}

static void install_progress(const char *label, int percent)
{
    static int last = -1;
    if (percent / 5 != last / 5)
        rg_gui_draw_message("%s: %d%%", label, percent);
    last = percent;
    rg_system_tick(0);
}

static void install(const image_t *image)
{
    rg_update_info_t info = {0};
    const char *error = rg_update_check_image(image->path, RG_UPDATER_TARGET, &info, &install_progress);
    rg_display_clear(C_BLACK);
    if (error)
    {
        rg_gui_alert("Restore firmware", error);
        return;
    }
    if (info.signature == RG_UPDATE_NOT_SIGNED && !rg_recovery_allow_unsigned())
        return;
    char message[220];
    snprintf(message, sizeof(message), "Install %s?\nThe file is complete%s.\n%sGames, saves and settings stay.\n\nKeep the power on until it\nsays it is done.",
             info.version, info.signature == RG_UPDATE_SIGNED ? " and genuine" : "",
             info.timestamp < RG_BUILD_TIME ? "It is older than the installed one.\n" : "");
    if (!rg_gui_confirm("Restore firmware", message, false))
        return;
    // First the installer itself, then it does the rest. When this page runs in it, it is not written. Nor when this app
    // could not check the signature: the installer that is there will.
    if (strcmp(RG_PROJECT_APP, RG_UPDATER_APPLICATION) != 0 && !(info.signature == RG_UPDATE_NOT_CHECKED && rg_signature_have_keys()))
        error = rg_update_write_apps(image->path, RG_UPDATER_APPLICATION, NULL, &install_progress);
    rg_display_clear(C_BLACK);
    if (error)
        rg_gui_alert("The installer could not be prepared", error);
    else
        rg_system_switch_app(RG_UPDATER_APPLICATION, NULL, image->path, RG_BOOT_SAFE | (info.signature == RG_UPDATE_NOT_SIGNED ? RG_BOOT_UNSIGNED : 0));
}

void rg_recovery_restore_firmware(void)
{
    images_t list = {.images = calloc(MAX_IMAGES, sizeof(image_t))};
    if (!list.images)
        return;
    rg_storage_mkdir(RG_UPDATER_DOWNLOAD_LOCATION);
    rg_storage_scandir(RG_UPDATER_DOWNLOAD_LOCATION, &image_cb, &list, RG_SCANDIR_STAT);
    qsort(list.images, list.count, sizeof(image_t), &newest_first);

    if (list.count == 0)
        rg_gui_alert("Restore firmware", "There is no firmware on the card.\nPut a firmware file (.img) in its\nfolder retro-go/firmware.");
    for (int first = 0; first < list.count;)
    {
        entry_t entries[PER_PAGE + 1] = {0};
        int count = 0;
        for (; count < PER_PAGE && first + count < list.count; ++count)
        {
            image_t *image = &list.images[first + count];
            entry_t *entry = &entries[count];
            char date[24];
            format_date(date, sizeof(date), image->info.timestamp);
            date[10] = 0; // the day is enough
            snprintf(image->label, sizeof(image->label), "%.40s", image->error ? rg_basename(image->path) : image->info.version);
            entry->label = image->label;
            entry->disabled = image->error != NULL;
            snprintf(entry->hint, sizeof(entry->hint), "%s%s%s", image->error ?: "Made on ", image->error ? "" : date,
                     !image->error && strcmp(image->info.version, version()) == 0 ? "\nThis version is installed now." : "");
            snprintf(entry->detail, sizeof(entry->detail), "%.40s, %d MB", rg_basename(image->path), (int)(image->size >> 20));
        }
        const int files = count;
        if (first + files < list.count)
            entries[count++] = (entry_t){.label = "Older ones...", .hint = "More firmware files on this card."};
        rg_display_clear(C_BLACK);
        int choice = menu("Restore firmware", entries, count, 0);
        if (choice < 0 && first == 0)
            break;
        else if (choice < 0)
            first -= PER_PAGE;
        else if (choice == files)
            first += PER_PAGE;
        else
            install(&list.images[first + choice]);
    }
    for (int i = 0; i < list.count; ++i)
        free(list.images[i].path);
    free(list.images);
}
#else
void rg_recovery_restore_firmware(void)
{
}
#endif

void rg_recovery_run(bool launcher_broken)
{
    const char *factory = RG_APP_FACTORY; // most devices have none
    enum { FIRMWARE, RESTORE, RESET, FACTORY, LAUNCHER };
    RG_LOGW("Entering recovery mode...\n");
    rg_system_load_time();
    if (launcher_broken)
    {
        rg_display_clear(C_BLACK);
        rg_gui_alert("The launcher keeps crashing", "It crashed 3 times in a row, so the\nkit opened its recovery page.\nGames and saves are still there.\n\nTry a reset of the settings first,\nthen Restore firmware.");
    }

    while (true)
    {
        entry_t entries[5];
        int actions[5], count = 0;
    #ifdef HAVE_INSTALLER
        if (rg_storage_ready() && rg_system_have_app(RG_UPDATER_APPLICATION))
        {
            actions[count] = FIRMWARE;
            entries[count++] = (entry_t){"Restore firmware", "Installs a firmware file from\nthe card. Games and saves stay.", "From retro-go/firmware/*.img", false};
        }
    #endif
        if (rg_recovery_have_backup())
        {
            actions[count] = RESTORE;
            entries[count++] = (entry_t){"Restore settings", "Brings back your last backup.\nGames and saves are not touched.", "From retro-go/settings-*.bin", false};
        }
        actions[count] = RESET;
        entries[count++] = (entry_t){"Reset all settings", "Back to how the kit was at first.\nA backup is made before.", "Empties retro-go/config and cache", false};
        if (factory)
        {
            actions[count] = FACTORY;
            entries[count++] = (entry_t){"Reboot to factory", "Starts the firmware the device\ncame with.", "", false};
        }
        actions[count] = LAUNCHER;
        entries[count++] = (entry_t){launcher_broken ? "Try the launcher again" : "Start the launcher", "Leaves this page.\nNothing is changed.", "", false};

        rg_display_clear(C_BLACK);
        int choice = menu("Recovery mode", entries, count, count - 1);
        rg_display_clear(C_BLACK);
        switch (choice < 0 ? LAUNCHER : actions[choice])
        {
    #ifdef HAVE_INSTALLER
        case FIRMWARE:
            rg_recovery_restore_firmware();
            break;
    #endif
        case RESTORE:
            rg_recovery_restore_settings();
            break;
        case RESET:
            rg_recovery_reset_settings();
            break;
        case FACTORY:
            rg_system_switch_app(factory, 0, 0, 0);
            break;
        default:
            rg_system_exit();
        }
    }
}
