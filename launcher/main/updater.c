#include <rg_system.h>
#include <rg_btpad.h>
#include <malloc.h>
#include <string.h>
#include <cJSON.h>
#ifdef ESP_PLATFORM
#include <esp_heap_caps.h>
#endif

#include "gui.h"
#include "updater.h"
#include "webui.h"

#if defined(RG_UPDATER_APPLICATION) && defined(RG_UPDATER_TARGET) && defined(RG_UPDATER_DOWNLOAD_LOCATION)
#include <rg_recovery.h>
#include <rg_update.h>

static void install_progress(const char *label, int percent)
{
    static int last = -1;
    rg_input_reset_last_activity(); // no auto sleep half way
    if (percent / 5 == last / 5)
        return;
    last = percent;
    rg_gui_draw_message("%s: %d%%", label, percent);
    rg_system_tick(0);
}

bool updater_can_install(void)
{
    return rg_storage_ready() && rg_system_have_app(RG_UPDATER_APPLICATION);
}

// Checks the image, refreshes the installer app from it, then boots the installer.
// Returns only if nothing was installed.
void updater_install_image(const char *path, bool downloaded)
{
    rg_update_info_t info = {0};
#ifdef RG_ENABLE_NETWORKING
    webui_stop(); // the file server must not use the card or the screen meanwhile
#endif
    const char *error = rg_update_check_image(path, RG_UPDATER_TARGET, &info, &install_progress);
    if (!error && downloaded && info.signature == RG_UPDATE_NOT_SIGNED)
        error = "The file has no signature, so the\nkit can't tell who made it.\nIt was deleted.";
    gui_redraw();
    if (error)
    {
        if (downloaded)
            remove(path);
        rg_gui_alert(_("Update"), error);
        return;
    }
    if (info.signature == RG_UPDATE_NOT_SIGNED && !rg_recovery_allow_unsigned())
        return;

    char message[260];
    snprintf(message, sizeof(message), "Installed: %s\nIn the file: %s%s\n\nInstall it? Keep the power on\nuntil it says it is done.",
             rg_system_get_app()->version, info.version,
             info.timestamp < RG_BUILD_TIME ? "\nIt is older than the installed one." : "");
    if (!rg_gui_confirm(_("Update"), message, false))
        return;

    error = rg_update_write_apps(path, RG_UPDATER_APPLICATION, NULL, &install_progress);
    if (error)
    {
        gui_redraw();
        rg_gui_alert("The installer could not be prepared", error);
        return;
    }
    rg_system_switch_app(RG_UPDATER_APPLICATION, NULL, path, info.signature == RG_UPDATE_NOT_SIGNED ? RG_BOOT_UNSIGNED : 0);
}

static bool image_validator(const char *path)
{
    return rg_extension_match(path, "img");
}

void updater_pick_image(void)
{
    rg_storage_mkdir(RG_UPDATER_DOWNLOAD_LOCATION);
    char *path = rg_gui_file_picker("Install which file?", RG_UPDATER_DOWNLOAD_LOCATION, image_validator, false, false);
    if (path && path[0])
        updater_install_image(path, false);
    else if (!path)
        rg_gui_alert(_("Update"), "Put a firmware .img file in\n" RG_UPDATER_DOWNLOAD_LOCATION "\n(USB drive mode can do that).");
    free(path);
}
#else
bool updater_can_install(void)
{
    return false;
}

void updater_install_image(const char *path, bool downloaded)
{
}

void updater_pick_image(void)
{
}
#endif

#if defined(RG_ENABLE_NETWORKING) && RG_UPDATER_ENABLE
typedef struct
{
    char name[64];
    char url[256];
} asset_t;

typedef struct
{
    char name[64];
    char date[32];
    char url[256];
    asset_t *assets;
    size_t assets_count;
} release_t;

// Why the server's answer can't be used, NULL if it can. GitHub answers 403 or 429 to an address that
// asked too often (60 requests an hour without a login).
static const char *http_error(const rg_http_req_t *req)
{
    if (req->status_code == 200)
        return NULL;
    RG_LOGW("The server answered %d", req->status_code);
    if (req->status_code == 403 || req->status_code == 429)
        return "GitHub is refusing requests for now.\nTry again in an hour.";
    if (req->status_code == 404)
        return "Not found on the server.";
    return "The server answered with an error.";
}

// The Bluetooth pad takes 37 KB of the fast memory a secure connection wants, and gives it back at the next start only
static const char *connection_error(void)
{
    return rg_btpad_get_enabled() ? "Connection failed!\nTurn the Bluetooth pad off, restart\nand try again." : _("Connection failed!");
}

static bool download_file(const char *url, const char *filename)
{
    RG_ASSERT_ARG(url && filename);

    rg_http_req_t *req = NULL;
    FILE *fp = NULL;
    void *buffer = NULL;
    int received = 0;
    int written = 0;
    int len;

    RG_LOGI("Downloading: '%s' to '%s'", url, filename);
    rg_gui_draw_message("Connecting...");

    rg_http_cfg_t config = RG_HTTP_DEFAULT_CONFIG();
    config.https_only = true;
    if (!(req = rg_network_http_open(url, &config)))
    {
        rg_gui_alert("Download failed!", connection_error());
        return false;
    }

    const char *error = http_error(req);
    if (error)
    {
        rg_network_http_close(req);
        rg_gui_alert("Download failed!", error);
        return false;
    }

    // 4 KB at a time if 16 would leave the network and the card too little fast memory
    size_t buffer_size = 16 * 1024;
#ifdef ESP_PLATFORM
    if (heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) < buffer_size + 16 * 1024)
        buffer_size = 4 * 1024;
#endif
    if (!(buffer = malloc(buffer_size)))
    {
        rg_network_http_close(req);
        rg_gui_alert("Download failed!", "Out of memory!");
        return false;
    }

    if (!(fp = fopen(filename, "wb")))
    {
        rg_network_http_close(req);
        free(buffer);
        rg_gui_alert("Download failed!", "File open failed!");
        return false;
    }

    rg_gui_draw_message("Receiving file...");
    int content_length = req->content_length;

    while ((len = rg_network_http_read(req, buffer, buffer_size)) > 0)
    {
        received += len;
        written += fwrite(buffer, 1, len, fp);
        rg_gui_draw_message("Received %d / %d", received, content_length);
        // Nobody presses a key meanwhile: that is neither a frozen app nor a reason to sleep
        rg_input_reset_last_activity();
        rg_system_tick(0);
        if (received != written)
            break; // No point in continuing
    }

    rg_network_http_close(req);
    free(buffer);
    fclose(fp);

    if (received != written || (received != content_length && content_length != -1))
    {
        rg_storage_delete(filename);
        rg_gui_alert("Download failed!", "Read/write error!");
        return false;
    }

    gui_redraw();
    return true;
}

static cJSON *fetch_json(const char *url, const char **error)
{
    RG_ASSERT_ARG(url);

    RG_LOGI("Fetching: '%s'", url);
    rg_gui_draw_hourglass();

    rg_http_req_t *req = NULL;
    char *buffer = NULL;
    cJSON *json = NULL;

    rg_http_cfg_t config = RG_HTTP_DEFAULT_CONFIG();
    config.https_only = true;
    if (!(req = rg_network_http_open(url, &config)))
    {
        RG_LOGW("Could not open releases URL '%s', aborting update check.", url);
        goto cleanup;
    }

    // An error answer is JSON too, but holds no releases
    if ((*error = http_error(req)))
        goto cleanup;

    size_t buffer_length = RG_MAX(256 * 1024, req->content_length);

    if (!(buffer = calloc(1, buffer_length + 1)))
    {
        RG_LOGE("Out of memory, aborting update check!");
        goto cleanup;
    }

    // With nothing published the whole answer is "[]"
    int received = rg_network_http_read(req, buffer, buffer_length);
    RG_LOGI("The server answered with %d bytes", received);
    if (received < 2)
    {
        RG_LOGW("Read from releases URL '%s' returned no bytes, aborting update check.", url);
        goto cleanup;
    }

    if (!(json = cJSON_Parse(buffer)))
        RG_LOGW("Could not parse JSON received from releases URL '%s'.", url);

cleanup:
    rg_network_http_close(req);
    free(buffer);
    gui_redraw();
    return json;
}

static rg_gui_event_t view_release_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    const release_t *release = (release_t *)option->arg;

    if (event == RG_DIALOG_ENTER)
    {
    #if defined(RG_UPDATER_APPLICATION) && defined(RG_UPDATER_DOWNLOAD_LOCATION)
        rg_gui_option_t options[release->assets_count + 4];
        rg_gui_option_t *opt = options;

        *opt++ = (rg_gui_option_t){0, _("Date"), (char *)release->date, RG_DIALOG_FLAG_MESSAGE, NULL};
        *opt++ = (rg_gui_option_t){0, _("Files:"), NULL, RG_DIALOG_FLAG_MESSAGE, NULL};

        for (int i = 0; i < release->assets_count; i++)
            *opt++ = (rg_gui_option_t){i, release->assets[i].name, NULL, RG_DIALOG_FLAG_NORMAL, NULL};
        *opt++ = (rg_gui_option_t)RG_DIALOG_END;

        int sel = rg_gui_dialog(release->name, options, 0);
        if (sel != RG_DIALOG_CANCELLED)
        {
            char dest_path[RG_PATH_MAX];
            snprintf(dest_path, RG_PATH_MAX, "%s/%s", RG_UPDATER_DOWNLOAD_LOCATION, release->assets[sel].name);
            rg_storage_mkdir(RG_UPDATER_DOWNLOAD_LOCATION);
            if (download_file(release->assets[sel].url, dest_path))
            {
            #ifdef RG_UPDATER_TARGET
                updater_install_image(dest_path, true);
            #else
                if (rg_gui_confirm(_("Download complete!"), _("Reboot to flash?"), true))
                    rg_system_switch_app(RG_UPDATER_APPLICATION, NULL, dest_path, 0);
            #endif
            }
        }
    #else
        rg_gui_alert(release->name, release->url);
    #endif
        return RG_DIALOG_REDRAW;
    }

    return RG_DIALOG_VOID;
}

void updater_show_dialog(void)
{
    const char *error = NULL;
    cJSON *releases_json = fetch_json(RG_UPDATER_GITHUB_RELEASES, &error);
    size_t releases_count = RG_MIN(cJSON_GetArraySize(releases_json), 10);
    const char *dialog_title = _("Available Releases");
    rg_gui_option_t dialog_options[releases_count + 1];

    if (!releases_json)
    {
        rg_gui_alert(dialog_title, error ?: connection_error());
        return;
    }
    if (!releases_count)
    {
        char message[100];
        snprintf(message, sizeof(message), "No updates yet.\n\nInstalled: %s", rg_system_get_app()->version);
        rg_gui_alert(dialog_title, message);
        cJSON_Delete(releases_json);
        return;
    }

    release_t *releases = calloc(releases_count, sizeof(release_t));
    rg_gui_option_t *opt = dialog_options;

    for (int i = 0; i < releases_count; ++i)
    {
        cJSON *release_json = cJSON_GetArrayItem(releases_json, i);
        cJSON *assets_json = cJSON_GetObjectItem(release_json, "assets");
        size_t assets_count = cJSON_GetArraySize(assets_json);
        char *name = cJSON_GetStringValue(cJSON_GetObjectItem(release_json, "name"));
        char *date = cJSON_GetStringValue(cJSON_GetObjectItem(release_json, "published_at"));
        char *url = cJSON_GetStringValue(cJSON_GetObjectItem(release_json, "html_url"));

        release_t *release = releases + i;
        bool prerelease = cJSON_IsTrue(cJSON_GetObjectItem(release_json, "prerelease"));
        snprintf(release->name, sizeof(release->name), "%.48s%s", name ?: "N/A", prerelease ? " (pre-release)" : "");
        snprintf(release->date, sizeof(release->date), "%s", date ?: "N/A");
        snprintf(release->url, sizeof(release->url), "%s", url ?: "N/A");
        release->assets = calloc(assets_count, sizeof(asset_t));
        release->assets_count = 0;

        for (int j = 0; j < assets_count; ++j)
        {
            cJSON *asset_json = cJSON_GetArrayItem(assets_json, j);
            char *name = cJSON_GetStringValue(cJSON_GetObjectItem(asset_json, "name"));
            char *url = cJSON_GetStringValue(cJSON_GetObjectItem(asset_json, "browser_download_url"));
            if (name && url && rg_extension_match(name, "fw img"))
            {
                asset_t *asset = &release->assets[release->assets_count++];
                snprintf(asset->name, sizeof(asset->name), "%s", name);
                snprintf(asset->url, sizeof(asset->url), "%s", url);
            }
        }
        *opt++ = (rg_gui_option_t){(intptr_t)release, release->name, NULL, RG_DIALOG_FLAG_NORMAL, &view_release_cb};
    }
    *opt++ = (rg_gui_option_t)RG_DIALOG_END;

    cJSON_Delete(releases_json);

    rg_gui_dialog(dialog_title, dialog_options, 0);

    for (int i = 0; i < releases_count; ++i)
        free(releases[i].assets);
    free(releases);
}
#endif
