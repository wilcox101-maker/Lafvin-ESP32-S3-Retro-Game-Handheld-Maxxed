// The Apps tab: lists extra apps, installs them over Wi-Fi, starts and removes them. The rules are in extras.c.
//
// On the card, in retro-go/apps:  list.json     the store list as it was last read, so the tab works without Wi-Fi
//                                 <id>.bin      an installed app
//                                 <id>.json     its entry in the list when it was installed
//                                 number.txt    the highest number a signed list had so far, so that an older one is refused
//                                 launch.txt    what the started app should open
//                                 source.txt    optional: one https address, used for the list in place of the built-in ones
#include <rg_system.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef ESP_PLATFORM
#include <esp_heap_caps.h>
#include <esp_ota_ops.h>
#include <esp_partition.h>
#endif

#include "gui.h"
#include "store.h"
#include <rg_signature.h>

#define APPS_PATH   RG_BASE_PATH "/apps"
#define LIST_PATH   APPS_PATH "/list.json"
#define SOURCE_PATH APPS_PATH "/source.txt"
#define NUMBER_PATH APPS_PATH "/number.txt"
#define SIGNATURE_FILE_MAX 128 // one line of Base64
#define LAUNCH_PATH APPS_PATH "/launch.txt"

#if defined(RG_EXTRAS_LIST_URL) && defined(RG_ENABLE_NETWORKING)
#define HAVE_STORE 1
#endif

typedef struct
{
    extra_t listed[EXTRAS_MAX], installed[EXTRAS_MAX];
    int listed_count, installed_count;
    // The rows of the tab: installed apps first, then the rest of the list
    struct {const extra_t *listed, *installed;} rows[EXTRAS_MAX * 2];
    int rows_count;
} store_t;

static store_t *store;

static uint32_t slot_size(void)
{
#ifdef ESP_PLATFORM
    const esp_partition_t *slot = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_ANY, EXTRAS_PARTITION);
    return slot ? slot->size : 0;
#else
    return 1920 * 1024;
#endif
}

static void app_path(char *out, const char *id, const char *extension)
{
    snprintf(out, RG_PATH_MAX, APPS_PATH "/%s.%s", id, extension);
}

static void show_progress(const char *what, int percent)
{
    static int last = -1;
    rg_input_reset_last_activity(); // no auto sleep half way
    if (percent / 5 == last / 5)
        return;
    last = percent;
    rg_gui_draw_message("%s: %d%%", what, percent);
    rg_system_tick(0);
}

#ifdef HAVE_STORE
static uint32_t highest_number(void)
{
    char text[16] = "";
    FILE *fp = fopen(NUMBER_PATH, "r");
    if (fp)
    {
        if (!fgets(text, sizeof(text), fp))
            text[0] = 0;
        fclose(fp);
    }
    return strtoul(text, NULL, 10);
}

// Before anything in the list is looked at. NULL when it is the owner's and not an old one.
static const char *check_signature(const char *list, size_t size, const char *signature_path)
{
    char text[SIGNATURE_FILE_MAX];
    uint8_t der[RG_SIGNATURE_MAX];
    FILE *fp = fopen(signature_path, "rb");
    const size_t text_size = fp ? fread(text, 1, sizeof(text), fp) : 0;
    if (fp)
        fclose(fp);
    rg_signature_t *check = rg_signature_begin(RG_SIGNATURE_LIST);
    if (!check)
        return "Out of memory.";
    rg_signature_add(check, list, size);
    if (!rg_signature_end(check, der, rg_signature_decode(der, sizeof(der), text, text_size)))
        return "The signature doesn't fit the list,\nso it was not used.\nTry again in some minutes.";

    const uint32_t number = extras_list_number(list), highest = highest_number();
    if (number == 0 || number < highest)
        return "The server has an older list than\nthis kit, so it was not used.\nTry again later.";
    if (number > highest)
    {
        snprintf(text, sizeof(text), "%u\n", (unsigned)number);
        if (!rg_storage_write_file(NUMBER_PATH, text, strlen(text), 0))
            return "The card can't be written.\nIs it full?";
    }
    return NULL;
}
#endif

// signature_path: NULL for a file that needs none
static int read_list(const char *path, const char *signature_path, extra_t *out, int max, const char **error)
{
    void *data = NULL;
    size_t size = 0;
    const rg_stat_t info = rg_storage_stat(path);
    *error = NULL;
    if (!info.exists)
        return 0;
    *error = "The list can't be read.";
    if (info.size > EXTRAS_LIST_MAX || !rg_storage_read_file(path, &data, &size, 0))
        return -1;
    char *text = realloc(data, size + 1);
    if (!text)
    {
        free(data);
        return -1;
    }
    text[size] = 0;
    int count = -1;
#ifdef HAVE_STORE
    *error = signature_path ? check_signature(text, size, signature_path) : NULL;
    if (!*error)
#endif
        count = extras_parse_list(text, out, max, slot_size(), error);
    free(text);
    return count;
}

static int scan_installed_cb(const rg_scandir_t *item, void *arg)
{
    char path[RG_PATH_MAX + 1];
    const char *error;
    if (!item->is_file || !rg_extension_match(item->basename, "json") || strcmp(item->basename, "list.json") == 0)
        return RG_SCANDIR_CONTINUE;
    if (store->installed_count >= EXTRAS_MAX)
        return RG_SCANDIR_STOP;
    extra_t *app = &store->installed[store->installed_count];
    if (read_list(item->path, NULL, app, 1, &error) != 1)
        return RG_SCANDIR_CONTINUE;
    app_path(path, app->id, "bin");
    if (rg_storage_stat(path).size == app->size) // the full check is made when it is copied to the slot
        store->installed_count++;
    return RG_SCANDIR_CONTINUE;
}

static void find_installed(void)
{
    store->installed_count = 0;
    if (rg_storage_exists(APPS_PATH))
        rg_storage_scandir(APPS_PATH, scan_installed_cb, NULL, 0);
}

static const extra_t *find(const extra_t *apps, int count, const char *id)
{
    for (int i = 0; i < count; i++)
        if (strcmp(apps[i].id, id) == 0)
            return &apps[i];
    return NULL;
}

static bool has_update(const extra_t *listed, const extra_t *installed)
{
    return listed && installed && extras_version_compare(listed->version, installed->version) > 0;
}

#ifdef HAVE_STORE
// The owner of the kit can name a list of their own, which is not signed. False when there is none.
static bool own_source(char *out, size_t size)
{
    out[0] = 0;
    FILE *fp = fopen(SOURCE_PATH, "r");
    if (fp)
    {
        if (!fgets(out, size, fp))
            out[0] = 0;
        out[strcspn(out, " \r\n")] = 0;
        fclose(fp);
    }
    return out[0] != 0;
}
#endif

static void fill_tab(tab_t *tab)
{
    store->rows_count = 0;
    for (int i = 0; i < store->installed_count; i++)
    {
        store->rows[store->rows_count].installed = &store->installed[i];
        store->rows[store->rows_count++].listed = find(store->listed, store->listed_count, store->installed[i].id);
    }
    for (int i = 0; i < store->listed_count; i++)
    {
        if (find(store->installed, store->installed_count, store->listed[i].id))
            continue;
        store->rows[store->rows_count].installed = NULL;
        store->rows[store->rows_count++].listed = &store->listed[i];
    }

    int extra_rows = 0;
#ifdef HAVE_STORE
    extra_rows = 1;
#endif
    tab->listbox.sort_mode = SORT_NONE;
    gui_resize_list(tab, store->rows_count + extra_rows + (store->rows_count == 0));
    for (int i = 0; i < tab->listbox.length; i++)
    {
        listbox_item_t *item = &tab->listbox.items[i];
        memset(item, 0, sizeof(*item)); // no arg: that would be taken for a game
        if (i < store->rows_count)
        {
            const extra_t *installed = store->rows[i].installed, *listed = store->rows[i].listed;
            snprintf(item->text, sizeof(item->text), "%s%s", (installed ?: listed)->name,
                     has_update(listed, installed) ? " (update)" : installed ? "" : " (get)");
        }
        else if (i == store->rows_count && store->rows_count == 0)
            strcpy(item->text, "No extra apps yet");
#ifdef HAVE_STORE
        else
        {
            char own[256];
            strcpy(item->text, own_source(own, sizeof(own)) ? "[Refresh your own, unsigned list]" : "[Refresh the list]");
        }
#endif
    }
    gui_scroll_list(tab, SCROLL_SET, RG_MIN(tab->listbox.cursor, tab->listbox.length - 1));
}

#ifdef HAVE_STORE
const char *store_download(const char *url, const char *path, uint32_t max, const char *what, const char *missing)
{
    const char *error = NULL;
    uint8_t *buffer = NULL;
    size_t buffer_size = 16 * 1024;
    FILE *fp = NULL;
    uint32_t received = 0;
    int len = 0;

#ifndef STORE_SELFTEST // there it is a cable
    if (rg_network_get_info().state != RG_NETWORK_CONNECTED)
        return "Wi-Fi is not connected.\nSwitch it on under Options > Wi-Fi.";
#endif
#ifdef ESP_PLATFORM
    // 4 KB at a time if 16 would leave the network and the card too little fast memory (as in updater.c)
    if (heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) < buffer_size + 16 * 1024)
        buffer_size = 4 * 1024;
#endif
    rg_gui_draw_message("Connecting...");
    rg_http_cfg_t config = RG_HTTP_DEFAULT_CONFIG();
    config.https_only = true;
    rg_http_req_t *req = rg_network_http_open(url, &config);
    if (!req)
        return "The server could not be reached.";

    if (req->status_code == 404)
        error = missing;
    else if (req->status_code != 200)
        error = "The server answered with an error.\nTry again later.";
    else if (req->content_length > (int)max)
        error = "The file is larger than it should be.";
    else if (!(buffer = malloc(buffer_size)))
        error = "Out of memory.";
    else if (!(fp = fopen(path, "wb")))
        error = "The card can't be written.";

    while (!error && (len = rg_network_http_read(req, buffer, buffer_size)) > 0)
    {
        received += len;
        if (received > max)
            error = "The file is larger than it should be.";
        else if (fwrite(buffer, 1, len, fp) != (size_t)len)
            error = "The card can't be written.\nIs it full?";
        show_progress(what, (int)(received * 100LL / (req->content_length > 0 ? req->content_length : max)));
    }
    if (!error && (len < 0 || received == 0 || (req->content_length > 0 && received != (uint32_t)req->content_length)))
        error = "The connection was lost.";
    rg_network_http_close(req);
    free(buffer);
    if (fp && fclose(fp) != 0 && !error)
        error = "The card can't be written.\nIs it full?";
    if (error)
        remove(path);
    return error;
}

static const char *fetch_list(const char *url, bool is_signed, int *count)
{
    static const char *const temp = APPS_PATH "/list.tmp", *const temp_signature = APPS_PATH "/list.sig";
    extra_t *fresh = calloc(EXTRAS_MAX, sizeof(extra_t));
    const char *error;

    if (!fresh)
        return "Out of memory.";
    rg_storage_mkdir(APPS_PATH);
    error = store_download(url, temp, EXTRAS_LIST_MAX, "Reading the list", "There is no store list yet.");
    if (!error && is_signed)
    {
        char address[300];
        snprintf(address, sizeof(address), "%s.sig", url);
        error = store_download(address, temp_signature, SIGNATURE_FILE_MAX, "Reading the signature",
                               "The list on the server is not signed,\nso it was not used.");
    }
    if (!error)
        *count = read_list(temp, is_signed ? temp_signature : NULL, fresh, EXTRAS_MAX, &error);
    if (is_signed)
        remove(temp_signature);
    if (!error)
    {
        // Only a list that can be read replaces the old one
        remove(LIST_PATH);
        rename(temp, LIST_PATH);
        memcpy(store->listed, fresh, EXTRAS_MAX * sizeof(extra_t));
        store->listed_count = *count;
    }
    else
        remove(temp);
    free(fresh);
    return error;
}

const char *store_fetch_list(const char *url, int *count)
{
    static const char *const built_in[] = {
        RG_EXTRAS_LIST_URL,
#ifdef RG_EXTRAS_LIST_URL_2
        RG_EXTRAS_LIST_URL_2, // when the first can't be read
#endif
    };
    char own[256];
    if (url)
        return fetch_list(url, rg_signature_have_keys(), count);
    if (own_source(own, sizeof(own)))
        return strncmp(own, "https://", 8) == 0 ? fetch_list(own, false, count) : "The address in apps/source.txt\nmust begin with https://";
    const char *error = NULL;
    for (size_t i = 0; i < RG_COUNT(built_in); i++)
        if (!(error = fetch_list(built_in[i], rg_signature_have_keys(), count)))
            break;
    return error;
}

const char *store_fetch_app(const char *id)
{
    char temp[RG_PATH_MAX + 1], path[RG_PATH_MAX + 1], note[RG_PATH_MAX + 1];
    const extra_t *app = find(store->listed, store->listed_count, id);
    if (!app)
        return "The app is not in the list.";
    app_path(temp, app->id, "tmp");
    app_path(path, app->id, "bin");
    app_path(note, app->id, "json");
    const char *error = store_download(app->download, temp, app->size, "Downloading", "Not found on the server.");
    if (!error)
        error = extras_check_file(temp, app, slot_size(), show_progress);
    if (!error)
    {
        // The note goes first and comes back last: an app without a note is not installed
        char *text = extras_make_list(app);
        remove(note);
        remove(path);
        if (!text || rename(temp, path) != 0 || !rg_storage_write_file(note, text, strlen(text), 0))
            error = "The card can't be written.\nIs it full?";
        free(text);
    }
    if (error)
        remove(temp);
    find_installed();
    return error;
}

static void refresh_list(tab_t *tab)
{
    int count = 0;
    const char *error = store_fetch_list(NULL, &count);
    fill_tab(tab);
    gui_redraw();
    if (error || count == 0)
        rg_gui_alert("Apps", error ?: "The list is empty for now.");
}

static void install(tab_t *tab, const extra_t *listed)
{
    char message[400];
    const extra_t app = *listed; // the rows are made anew below
    snprintf(message, sizeof(message), "%s %s\n\nNot part of this firmware, with a licence of its own:\n%s\n\nDownload %d KB and install it?",
             app.name, app.version, app.licence, (int)(app.size / 1024));
    if (!rg_gui_confirm("Install", message, true))
        return;

    const char *error = store_fetch_app(app.id);
    fill_tab(tab);
    gui_redraw();
    if (error)
    {
        rg_gui_alert("Not installed", error);
        return;
    }
    if (app.folder[0])
    {
        char folder[RG_PATH_MAX + 1];
        snprintf(folder, sizeof(folder), RG_BASE_PATH_ROMS "/%s", app.folder);
        rg_storage_mkdir(folder);
        snprintf(message, sizeof(message), "%s is installed.\nPut your own games in roms/%s.\nThe launcher starts again now.", app.name, app.folder);
        rg_gui_alert("Installed", message);
        gui_save_config();
        rg_system_restart(); // tabs are only made at the start
    }
    snprintf(message, sizeof(message), "%s is installed.\nOpen it now?", app.name);
    if (rg_gui_confirm("Installed", message, true))
        store_start_app(app.id, NULL);
}
#endif

static void uninstall(tab_t *tab, const extra_t *app)
{
    char path[RG_PATH_MAX + 1], message[160];
    const bool games = app->folder[0];
    snprintf(message, sizeof(message), "Remove %s from the card?\nGames and saves stay.", app->name);
    if (!rg_gui_confirm("Remove", message, false))
        return;
    app_path(path, app->id, "json");
    remove(path);
    app_path(path, app->id, "bin");
    remove(path);
    if (games)
    {
        gui_save_config();
        rg_system_restart();
    }
    find_installed();
    fill_tab(tab);
}

// The dialog breaks long lines anywhere, so break them between words first
static void wrap(char *out, size_t size, const char *text)
{
    char *line = out, *space = NULL;
    snprintf(out, size, "%s", text);
    for (char *c = out; *line; c++)
    {
        const char end = *c;
        if (end != ' ' && end != 0)
            continue;
        *c = 0;
        const int width = rg_gui_draw_text(0, 0, 0, line, 0, 0, RG_TEXT_DUMMY_DRAW).width;
        *c = end;
        if (width > gui.width * 68 / 100 && space)
        {
            *space = '\n';
            line = space + 1;
            space = NULL;
            c = line - 1;
            continue;
        }
        if (end == 0)
            break;
        space = c;
    }
}

static void show_app(tab_t *tab, int row)
{
    const extra_t *installed = store->rows[row].installed, *listed = store->rows[row].listed;
    const extra_t *app = installed ?: listed;
    const bool update = has_update(listed, installed);
    char version[80], about[sizeof(app->about)];
#ifdef HAVE_STORE
    const int can_install = RG_DIALOG_FLAG_NORMAL;
#else
    const int can_install = RG_DIALOG_FLAG_DISABLED;
#endif

    if (update)
        snprintf(version, sizeof(version), "%s, new: %s (%d KB)", installed->version, listed->version, (int)(listed->size / 1024));
    else
        snprintf(version, sizeof(version), "%s (%d KB), %sinstalled", app->version, (int)(app->size / 1024), installed ? "" : "not ");

    wrap(about, sizeof(about), app->about);

    const rg_gui_option_t options[] = {
        {0, about, NULL, app->about[0] ? RG_DIALOG_FLAG_MESSAGE : RG_DIALOG_FLAG_HIDDEN, NULL},
        {0, "", NULL, app->about[0] ? RG_DIALOG_FLAG_MESSAGE : RG_DIALOG_FLAG_HIDDEN, NULL},
        {0, "Version", version, RG_DIALOG_FLAG_MESSAGE, NULL},
        {0, "Licence", (char *)app->licence, RG_DIALOG_FLAG_MESSAGE, NULL},
        RG_DIALOG_SEPARATOR,
        {1, "Open", NULL, installed && !app->folder[0] ? RG_DIALOG_FLAG_NORMAL : RG_DIALOG_FLAG_HIDDEN, NULL},
        {2, update ? "Update" : "Install", NULL, listed && (update || !installed) ? can_install : RG_DIALOG_FLAG_HIDDEN, NULL},
        {3, "Remove", NULL, installed ? RG_DIALOG_FLAG_NORMAL : RG_DIALOG_FLAG_HIDDEN, NULL},
        {5, "Source code", NULL, RG_DIALOG_FLAG_NORMAL, NULL}, // an address of several lines pushed the rest off the screen
        {4, _("Close"), NULL, RG_DIALOG_FLAG_NORMAL, NULL},
        RG_DIALOG_END,
    };
    const int start = installed && !app->folder[0] ? 5 : listed && (update || !installed) ? 6 : 9;
    switch (rg_gui_dialog(app->name, options, start))
    {
    case 1:
        store_start_app(app->id, NULL);
        break;
#ifdef HAVE_STORE
    case 2:
        install(tab, listed);
        break;
#endif
    case 3:
        uninstall(tab, installed);
        break;
    case 5:
        rg_gui_alert(app->name, app->source);
        break;
    }
}

static void event_handler(gui_event_t event, tab_t *tab)
{
    const int row = tab->listbox.cursor;
    if (event == TAB_INIT || event == TAB_REFRESH)
    {
        const char *error;
        store->listed_count = RG_MAX(0, read_list(LIST_PATH, NULL, store->listed, EXTRAS_MAX, &error));
        find_installed();
        fill_tab(tab);
    }
    else if (event == TAB_ENTER || event == TAB_LEAVE || event == TAB_SCROLL)
    {
        if (store->rows_count)
            sprintf(tab->status[0].left, "%d installed", store->installed_count);
        else
            strcpy(tab->status[0].left, "");
        gui_set_status(tab, "", "");
        gui_set_preview(tab, NULL);
    }
    else if (event == TAB_ACTION && row < store->rows_count)
    {
        show_app(tab, row);
    }
#ifdef HAVE_STORE
    else if (event == TAB_ACTION && row == tab->listbox.length - 1)
    {
        refresh_list(tab);
    }
#endif
}

void store_init(void)
{
    if (!rg_system_have_app(EXTRAS_PARTITION) || rg_system_get_app()->lowMemoryMode)
        return;
    if (!(store = calloc(1, sizeof(store_t))))
        return;
    find_installed(); // the game tabs need it before this tab is opened
    gui_add_tab("apps", "Apps", NULL, event_handler);
#ifdef STORE_SELFTEST
    store_selftest();
#endif
}

const extra_t *store_get_installed(int index)
{
    return store && index < store->installed_count ? &store->installed[index] : NULL;
}

const char *store_prepare_app(const char *id, const char *game)
{
    char path[RG_PATH_MAX + 1], launch[RG_PATH_MAX + 64];
    const extra_t *app = store ? find(store->installed, store->installed_count, id) : NULL;
    const char *error;

    if (!app)
        return "The app is not installed.";
    app_path(path, id, "bin");
    if ((error = extras_check_file(path, app, slot_size(), show_progress)))
        return error;
    if ((error = extras_fill_slot(path, show_progress)))
        return error;

    // The whole agreement between the launcher and an app: which one was meant, and the file to open
    snprintf(launch, sizeof(launch), "app=%s\nfile=%s\n", id, game ?: "");
    if (!rg_storage_write_file(LAUNCH_PATH, launch, strlen(launch), 0))
        return "The card can't be written.\nIs it full?";
#ifdef ESP_PLATFORM
    // Reads the slot once more and refuses an app that the boot loader would refuse
    const esp_partition_t *slot = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_ANY, EXTRAS_PARTITION);
    return esp_ota_set_boot_partition(slot) == ESP_OK ? NULL : "The chip refuses this app.";
#else
    return "There is no flash on a PC.";
#endif
}

void store_start_app(const char *id, const char *game)
{
    gui_save_config(); // so that the launcher comes back to this page, as it does after a game
    const char *error = store_prepare_app(id, game);
    gui_redraw();
    if (error)
    {
        rg_gui_alert("Not opened", error);
        return;
    }
    rg_system_switch_app(EXTRAS_PARTITION, NULL, NULL, 0);
}
