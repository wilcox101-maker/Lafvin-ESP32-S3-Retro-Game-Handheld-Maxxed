#include "rg_system.h"
#include "rg_btpad.h"
#include "rg_hidpad.h"

#include <stdio.h>
#include <string.h>

#define SETTING_BTPAD_ENABLE "BtPad"
#define SETTING_BTPAD_ADDR   "BtPadAddr"
#define SETTING_BTPAD_NAME   "BtPadName"
#define SETTING_BTPAD_MAP    "BtPadMap"

// The first six are what the handheld has itself. L and R are extra keys a pad can bring; the GBA
// app uses them as the shoulder buttons. (X and Y would go the same way once a core reads them.)
const char *const rg_btpad_key_names[RG_BTPAD_NUM_KEYS] = {"A", "B", "SELECT", "START", "MENU", "OPTION", "L", "R"};
static const uint32_t key_masks[RG_BTPAD_NUM_KEYS] = {RG_KEY_A, RG_KEY_B, RG_KEY_SELECT, RG_KEY_START, RG_KEY_MENU, RG_KEY_OPTION,
                                                      RG_KEY_L, RG_KEY_R};
static uint8_t button_map[RG_BTPAD_NUM_KEYS] = {1, 2, 0, 0, 0, 0, 0, 0};
static volatile uint32_t pad_dirs, pad_buttons;
static volatile rg_btpad_state_t state = RG_BTPAD_OFF;
static char status[64] = "Off";

#ifdef RG_BTPAD_AVAILABLE
// Sources followed here:
// - Bluetooth SIG, HID over GATT Profile 1.0 (HOGP): HID service 0x1812, Report Map 0x2A4B,
//   Report 0x2A4D with its Report Reference descriptor 0x2908 {report id, type (1 = input)},
//   notifications switched on through the Client Characteristic Configuration descriptor 0x2902.
// - ESP-IDF v5.3.2 examples/bluetooth/nimble/blecent (connect, security, discovery order) and
//   components/esp_hid/src/nimble_hidh.c. esp_hid is not used: its NimBLE host never starts
//   encryption, which HOGP 1.0 section 5 makes the host's job for controllers that need it.
#include <nvs_flash.h>
#include <nimble/nimble_port.h>
#include <nimble/nimble_port_freertos.h>
#include <host/ble_hs.h>
#include <host/util/util.h>

void ble_store_config_init(void);

#define NO_CONN 0xFFFF
#define MAX_REPORT_CHRS 8
#define MAX_MAP_SIZE 512
#define MAX_FOUND 8

static struct
{
    uint16_t val_handle, end_handle, cccd_handle, ref_handle;
    uint8_t report_id;
    bool has_ref, is_input;
} report_chrs[MAX_REPORT_CHRS];
static int num_report_chrs, setup_index;
static uint16_t conn_handle = NO_CONN, hid_start, hid_end, map_handle, last_def_chr = 0;
static uint8_t map_data[MAX_MAP_SIZE];
static size_t map_len;
static rg_hidpad_map_t pad_map;
static uint8_t own_addr_type;
static bool stack_started, synced, user_busy, retried_security, setup_started, have_saved;
static ble_addr_t saved_addr;
static char saved_name[32];
static struct
{
    ble_addr_t addr;
    char name[32];
    int8_t rssi;
    bool is_hid;
} found[MAX_FOUND];
static volatile int num_found;

static int gap_event(struct ble_gap_event *event, void *arg);
static void setup_next_report(void);

static void set_status(const char *format, const char *arg)
{
    snprintf(status, sizeof(status), format, arg);
    RG_LOGI("%s\n", status);
}

static void wait_for_saved_pad(void)
{
    if (!synced || !have_saved || user_busy || conn_handle != NO_CONN || state == RG_BTPAD_OFF)
        return;
    // Light scanning (30 ms in every 200 ms) so Wi-Fi keeps most of the radio; a fast link
    // once connected (7.5 to 15 ms), which the controller may renegotiate.
    const struct ble_gap_conn_params params = {
        .scan_itvl = 0x0140, .scan_window = 0x0030, .itvl_min = 6, .itvl_max = 12,
        .latency = 0, .supervision_timeout = 0x0100, .min_ce_len = 0, .max_ce_len = 0};
    int rc = ble_gap_connect(own_addr_type, &saved_addr, BLE_HS_FOREVER, &params, gap_event, NULL);
    if (rc == 0 || rc == BLE_HS_EALREADY)
    {
        state = RG_BTPAD_WAITING;
        set_status("Waiting for %s", saved_name[0] ? saved_name : "the pad");
    }
    else
        RG_LOGE("ble_gap_connect failed: %d\n", rc);
}

static void setup_failed(const char *reason)
{
    set_status("%s", reason);
    if (conn_handle != NO_CONN)
        ble_gap_terminate(conn_handle, BLE_ERR_REM_USER_CONN_TERM);
}

static int cccd_written_cb(uint16_t conn, const struct ble_gatt_error *error, struct ble_gatt_attr *attr, void *arg)
{
    if (error->status != 0)
        RG_LOGW("Could not switch on report %d: %d\n", setup_index, error->status);
    setup_index++;
    setup_next_report();
    return 0;
}

static void subscribe_report(void)
{
    static const uint8_t notify_on[2] = {1, 0};
    if (!report_chrs[setup_index].is_input || !report_chrs[setup_index].cccd_handle ||
        ble_gattc_write_flat(conn_handle, report_chrs[setup_index].cccd_handle, notify_on, 2, cccd_written_cb, NULL) != 0)
    {
        setup_index++;
        setup_next_report();
    }
}

static int ref_read_cb(uint16_t conn, const struct ble_gatt_error *error, struct ble_gatt_attr *attr, void *arg)
{
    uint8_t ref[2] = {0, 1};
    if (error->status == 0 && attr && OS_MBUF_PKTLEN(attr->om) >= 2)
    {
        os_mbuf_copydata(attr->om, 0, 2, ref);
        report_chrs[setup_index].has_ref = true;
    }
    report_chrs[setup_index].report_id = ref[0];
    report_chrs[setup_index].is_input = ref[1] == 1;
    subscribe_report();
    return 0;
}

static int dsc_cb(uint16_t conn, const struct ble_gatt_error *error, uint16_t chr_val_handle, const struct ble_gatt_dsc *dsc, void *arg)
{
    if (error->status == 0 && dsc)
    {
        uint16_t uuid = ble_uuid_u16(&dsc->uuid.u);
        if (uuid == 0x2902)
            report_chrs[setup_index].cccd_handle = dsc->handle;
        else if (uuid == 0x2908)
            report_chrs[setup_index].ref_handle = dsc->handle;
        return 0;
    }
    // End of the list, or an error: carry on with what was found
    report_chrs[setup_index].is_input = true;
    if (!report_chrs[setup_index].ref_handle ||
        ble_gattc_read(conn_handle, report_chrs[setup_index].ref_handle, ref_read_cb, NULL) != 0)
        subscribe_report();
    return 0;
}

static void setup_next_report(void)
{
    while (setup_index < num_report_chrs)
    {
        uint16_t first = report_chrs[setup_index].val_handle + 1, last = report_chrs[setup_index].end_handle;
        if (first <= last && ble_gattc_disc_all_dscs(conn_handle, report_chrs[setup_index].val_handle, last, dsc_cb, NULL) == 0)
            return;
        setup_index++;
    }
    pad_dirs = pad_buttons = 0;
    state = RG_BTPAD_READY;
    set_status("Connected: %s", saved_name[0] ? saved_name : "pad");
}

static int map_read_cb(uint16_t conn, const struct ble_gatt_error *error, struct ble_gatt_attr *attr, void *arg)
{
    if (error->status == 0 && attr)
    {
        size_t chunk = OS_MBUF_PKTLEN(attr->om);
        if (map_len + chunk > MAX_MAP_SIZE)
            chunk = MAX_MAP_SIZE - map_len;
        os_mbuf_copydata(attr->om, 0, chunk, map_data + map_len);
        map_len += chunk;
        return 0;
    }
    if (error->status != BLE_HS_EDONE)
        setup_failed("The pad refused to describe itself");
    else if (rg_hidpad_parse(map_data, map_len, &pad_map) == 0)
        setup_failed("Not a game controller");
    else
    {
        setup_index = 0;
        setup_next_report();
    }
    return 0;
}

static int chr_cb(uint16_t conn, const struct ble_gatt_error *error, const struct ble_gatt_chr *chr, void *arg)
{
    if (error->status == 0 && chr)
    {
        // A characteristic's descriptors run up to the next characteristic's declaration
        if (last_def_chr && num_report_chrs > 0 && report_chrs[num_report_chrs - 1].end_handle == 0)
            report_chrs[num_report_chrs - 1].end_handle = chr->def_handle - 1;
        last_def_chr = chr->def_handle;
        uint16_t uuid = ble_uuid_u16(&chr->uuid.u);
        if (uuid == 0x2A4B)
            map_handle = chr->val_handle;
        else if (uuid == 0x2A4D && (chr->properties & BLE_GATT_CHR_PROP_NOTIFY) && num_report_chrs < MAX_REPORT_CHRS)
        {
            memset(&report_chrs[num_report_chrs], 0, sizeof(report_chrs[0]));
            report_chrs[num_report_chrs++].val_handle = chr->val_handle;
        }
        return 0;
    }
    if (num_report_chrs > 0 && report_chrs[num_report_chrs - 1].end_handle == 0)
        report_chrs[num_report_chrs - 1].end_handle = hid_end;
    map_len = 0;
    if (!map_handle || num_report_chrs == 0)
        setup_failed("The pad has no input reports");
    else if (ble_gattc_read_long(conn_handle, map_handle, 0, map_read_cb, NULL) != 0)
        setup_failed("The pad refused to describe itself");
    return 0;
}

static int svc_cb(uint16_t conn, const struct ble_gatt_error *error, const struct ble_gatt_svc *svc, void *arg)
{
    if (error->status == 0 && svc)
    {
        hid_start = svc->start_handle;
        hid_end = svc->end_handle;
        return 0;
    }
    if (!hid_start)
        setup_failed("Not a game controller");
    else if (ble_gattc_disc_all_chrs(conn_handle, hid_start, hid_end, chr_cb, NULL) != 0)
        setup_failed("The pad refused to describe itself");
    return 0;
}

static void start_setup(void)
{
    static const ble_uuid16_t hid_service = BLE_UUID16_INIT(0x1812);
    if (setup_started)
        return;
    setup_started = true;
    hid_start = hid_end = map_handle = last_def_chr = 0;
    num_report_chrs = 0;
    if (ble_gattc_disc_svc_by_uuid(conn_handle, &hid_service.u, svc_cb, NULL) != 0)
        setup_failed("The pad refused to describe itself");
}

static void handle_report(uint16_t attr_handle, struct os_mbuf *om)
{
    uint8_t data[64];
    size_t len = OS_MBUF_PKTLEN(om);
    if (len > sizeof(data))
        len = sizeof(data);
    os_mbuf_copydata(om, 0, len, data);
    for (int i = 0; i < num_report_chrs; i++)
    {
        if (report_chrs[i].val_handle != attr_handle)
            continue;
        // Without a Report Reference there is only one report it can be
        uint8_t id = report_chrs[i].has_ref || pad_map.count != 1 ? report_chrs[i].report_id : pad_map.reports[0].id;
        rg_hidpad_state_t pad;
        if (rg_hidpad_decode(&pad_map, id, data, len, &pad))
        {
            pad_dirs = pad.dirs;
            pad_buttons = pad.buttons;
        }
        return;
    }
}

static void handle_advert(const struct ble_gap_disc_desc *disc)
{
    struct ble_hs_adv_fields fields;
    if (ble_hs_adv_parse_fields(&fields, disc->data, disc->length_data) != 0)
        return;
    int slot = -1;
    for (int i = 0; i < num_found; i++)
        if (ble_addr_cmp(&found[i].addr, &disc->addr) == 0)
            slot = i;
    bool is_hid = fields.appearance_is_present && (fields.appearance & 0xFFC0) == 0x03C0; // HID category
    for (int i = 0; i < fields.num_uuids16; i++)
        is_hid |= ble_uuid_u16(&fields.uuids16[i].u) == 0x1812;
    if (slot < 0)
    {
        if (num_found >= MAX_FOUND)
            return;
        slot = num_found;
        memset(&found[slot], 0, sizeof(found[0]));
        found[slot].addr = disc->addr;
        num_found = slot + 1;
    }
    found[slot].rssi = disc->rssi;
    found[slot].is_hid |= is_hid;
    if (fields.name && fields.name_len > 0)
        snprintf(found[slot].name, sizeof(found[slot].name), "%.*s", (int)fields.name_len, (const char *)fields.name);
}

static int gap_event(struct ble_gap_event *event, void *arg)
{
    struct ble_gap_conn_desc desc;

    switch (event->type)
    {
    case BLE_GAP_EVENT_DISC:
        handle_advert(&event->disc);
        return 0;

    case BLE_GAP_EVENT_CONNECT:
        if (event->connect.status != 0)
        {
            // Also arrives when a wait was cancelled to make room for a search
            conn_handle = NO_CONN;
            state = RG_BTPAD_IDLE;
            if (!user_busy)
                wait_for_saved_pad();
            return 0;
        }
        conn_handle = event->connect.conn_handle;
        state = RG_BTPAD_CONNECTING;
        setup_started = retried_security = false;
        set_status("%s", "Connecting...");
        // HOGP 1.0 section 5.1: the host starts bonding. Controllers that need none answer
        // without it, so carry on if it cannot even be started.
        if (ble_gap_security_initiate(conn_handle) != 0)
            start_setup();
        return 0;

    case BLE_GAP_EVENT_ENC_CHANGE:
        if (event->enc_change.status == 0)
            start_setup();
        else if (!retried_security && ble_gap_conn_find(event->enc_change.conn_handle, &desc) == 0)
        {
            // Most likely the controller was reset and no longer has our key: bond afresh, once
            retried_security = true;
            ble_store_util_delete_peer(&desc.peer_id_addr);
            if (ble_gap_security_initiate(event->enc_change.conn_handle) != 0)
                setup_failed("Pairing failed");
        }
        else
            setup_failed("Pairing failed");
        return 0;

    case BLE_GAP_EVENT_REPEAT_PAIRING:
        // The controller wants a new bond although we hold an old one: replace it
        if (ble_gap_conn_find(event->repeat_pairing.conn_handle, &desc) == 0)
            ble_store_util_delete_peer(&desc.peer_id_addr);
        return BLE_GAP_REPEAT_PAIRING_RETRY;

    case BLE_GAP_EVENT_NOTIFY_RX:
        if (state == RG_BTPAD_READY)
            handle_report(event->notify_rx.attr_handle, event->notify_rx.om);
        return 0;

    case BLE_GAP_EVENT_DISCONNECT:
        conn_handle = NO_CONN;
        pad_dirs = pad_buttons = 0;
        if (state == RG_BTPAD_READY)
            set_status("%s", "Pad disconnected");
        state = RG_BTPAD_IDLE;
        if (!user_busy)
            wait_for_saved_pad();
        return 0;
    }
    return 0;
}

static void on_sync(void)
{
    if (ble_hs_util_ensure_addr(0) != 0 || ble_hs_id_infer_auto(0, &own_addr_type) != 0)
    {
        set_status("%s", "Bluetooth has no address");
        return;
    }
    synced = true;
    state = RG_BTPAD_IDLE;
    set_status("%s", have_saved ? "Starting..." : "No pad paired");
    wait_for_saved_pad();
}

static void on_reset(int reason)
{
    RG_LOGE("Bluetooth stack reset, reason %d\n", reason);
    synced = false;
    conn_handle = NO_CONN;
    pad_dirs = pad_buttons = 0;
}

static void host_task(void *arg)
{
    nimble_port_run();
    nimble_port_freertos_deinit();
}

static bool parse_addr(const char *text, ble_addr_t *addr)
{
    unsigned type, b[6];
    if (!text || sscanf(text, "%u:%02x%02x%02x%02x%02x%02x", &type, &b[5], &b[4], &b[3], &b[2], &b[1], &b[0]) != 7)
        return false;
    addr->type = type;
    for (int i = 0; i < 6; i++)
        addr->val[i] = b[i];
    return true;
}

static void format_addr(const ble_addr_t *addr, char *out, size_t size)
{
    snprintf(out, size, "%u:%02x%02x%02x%02x%02x%02x", addr->type & 3u, addr->val[5], addr->val[4], addr->val[3],
             addr->val[2], addr->val[1], addr->val[0]);
}

static void start_stack(void)
{
    if (stack_started)
    {
        if (state == RG_BTPAD_OFF && synced)
        {
            state = RG_BTPAD_IDLE;
            wait_for_saved_pad();
        }
        return;
    }
    // Bonding keys are kept in NVS (flash), the same store Wi-Fi uses
    if (nvs_flash_init() != ESP_OK && nvs_flash_erase() == ESP_OK)
        nvs_flash_init();
    if (nimble_port_init() != ESP_OK)
    {
        set_status("%s", "Bluetooth could not start");
        return;
    }
    ble_hs_cfg.sync_cb = on_sync;
    ble_hs_cfg.reset_cb = on_reset;
    ble_hs_cfg.store_status_cb = ble_store_util_status_rr;
    // "Just works" bonding: this device has no way to show or type a passkey
    ble_hs_cfg.sm_io_cap = BLE_HS_IO_NO_INPUT_OUTPUT;
    ble_hs_cfg.sm_bonding = 1;
    ble_hs_cfg.sm_mitm = 0;
    ble_hs_cfg.sm_sc = 1;
    ble_hs_cfg.sm_our_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
    ble_hs_cfg.sm_their_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
    ble_store_config_init();
    state = RG_BTPAD_IDLE; // lets on_sync begin waiting
    set_status("%s", "Starting...");
    nimble_port_freertos_init(host_task);
    stack_started = true;
}

void rg_btpad_init(void)
{
    char *text = rg_settings_get_string(NS_GLOBAL, SETTING_BTPAD_MAP, NULL);
    unsigned m[RG_BTPAD_NUM_KEYS] = {0};
    // A setting saved before L and R were added holds six numbers: those two stay unset
    if (text && sscanf(text, "%u,%u,%u,%u,%u,%u,%u,%u", &m[0], &m[1], &m[2], &m[3], &m[4], &m[5], &m[6], &m[7]) >= 6)
        for (int i = 0; i < RG_BTPAD_NUM_KEYS; i++)
            button_map[i] = m[i] <= RG_HIDPAD_MAX_BUTTONS ? m[i] : 0;
    free(text);
    text = rg_settings_get_string(NS_GLOBAL, SETTING_BTPAD_ADDR, NULL);
    have_saved = parse_addr(text, &saved_addr);
    free(text);
    text = rg_settings_get_string(NS_GLOBAL, SETTING_BTPAD_NAME, NULL);
    snprintf(saved_name, sizeof(saved_name), "%s", text ? text : "");
    free(text);
    if (rg_btpad_get_enabled())
        start_stack();
}

bool rg_btpad_get_enabled(void)
{
    return rg_settings_get_boolean(NS_GLOBAL, SETTING_BTPAD_ENABLE, false);
}

void rg_btpad_set_enabled(bool enabled)
{
    rg_settings_set_boolean(NS_GLOBAL, SETTING_BTPAD_ENABLE, enabled);
    if (enabled)
        start_stack();
    else if (stack_started)
    {
        // The radio keeps running until the next start; it just stops looking for the pad
        state = RG_BTPAD_OFF;
        pad_dirs = pad_buttons = 0;
        ble_gap_conn_cancel();
        if (conn_handle != NO_CONN)
            ble_gap_terminate(conn_handle, BLE_ERR_REM_USER_CONN_TERM);
        set_status("%s", "Off");
    }
}

int rg_btpad_scan(rg_btpad_device_t *out, int max, int seconds)
{
    if (!synced || state == RG_BTPAD_OFF)
        return -1;
    user_busy = true;
    ble_gap_conn_cancel();
    if (conn_handle != NO_CONN)
        ble_gap_terminate(conn_handle, BLE_ERR_REM_USER_CONN_TERM);
    rg_task_delay(300);
    num_found = 0;
    // Active scan, so that names sent in the scan response are seen too
    const struct ble_gap_disc_params params = {.itvl = 0x0050, .window = 0x0030, .passive = 0, .filter_duplicates = 0};
    int rc = ble_gap_disc(own_addr_type, seconds * 1000, &params, gap_event, NULL);
    if (rc != 0)
    {
        RG_LOGE("ble_gap_disc failed: %d\n", rc);
        user_busy = false;
        wait_for_saved_pad();
        return -1;
    }
    for (int i = 0; i < seconds * 10 + 5 && ble_gap_disc_active(); i++)
    {
        rg_task_delay(100);
        rg_system_tick(0);
    }
    ble_gap_disc_cancel();
    int count = 0;
    for (int i = 0; i < num_found && count < max; i++)
    {
        if (!found[i].is_hid)
            continue;
        snprintf(out[count].name, sizeof(out[count].name), "%s", found[i].name[0] ? found[i].name : "(no name)");
        format_addr(&found[i].addr, out[count].addr, sizeof(out[count].addr));
        out[count].rssi = found[i].rssi;
        count++;
    }
    user_busy = false;
    if (count == 0)
        wait_for_saved_pad();
    return count;
}

bool rg_btpad_pair(const rg_btpad_device_t *device, int timeout_seconds)
{
    ble_addr_t addr;
    if (!synced || !parse_addr(device->addr, &addr))
        return false;
    user_busy = true;
    ble_gap_conn_cancel();
    if (conn_handle != NO_CONN)
        ble_gap_terminate(conn_handle, BLE_ERR_REM_USER_CONN_TERM);
    rg_task_delay(300);
    ble_gap_unpair(&addr); // a fresh bond; fails harmlessly if there was none
    bool was_saved = have_saved;
    ble_addr_t old_addr = saved_addr;
    char old_name[sizeof(saved_name)];
    memcpy(old_name, saved_name, sizeof(old_name));
    saved_addr = addr;
    snprintf(saved_name, sizeof(saved_name), "%s", device->name);
    set_status("%s", "Connecting...");
    int rc = ble_gap_connect(own_addr_type, &addr, 10000, NULL, gap_event, NULL);
    for (int i = 0; rc == 0 && i < timeout_seconds * 10 && state != RG_BTPAD_READY; i++)
    {
        if (i > 10 && state == RG_BTPAD_IDLE) // the attempt has ended without success
            break;
        rg_task_delay(100);
        rg_system_tick(0);
    }
    bool ok = state == RG_BTPAD_READY;
    if (ok)
    {
        have_saved = true;
        rg_settings_set_string(NS_GLOBAL, SETTING_BTPAD_ADDR, device->addr);
        rg_settings_set_string(NS_GLOBAL, SETTING_BTPAD_NAME, saved_name);
        rg_settings_commit();
    }
    else
    {
        ble_gap_conn_cancel();
        if (conn_handle != NO_CONN)
            ble_gap_terminate(conn_handle, BLE_ERR_REM_USER_CONN_TERM);
        rg_task_delay(300);
        have_saved = was_saved;
        saved_addr = old_addr;
        memcpy(saved_name, old_name, sizeof(saved_name));
    }
    user_busy = false;
    if (!ok)
        wait_for_saved_pad();
    return ok;
}

void rg_btpad_forget(void)
{
    if (stack_started && synced)
    {
        user_busy = true;
        ble_gap_conn_cancel();
        if (conn_handle != NO_CONN)
            ble_gap_terminate(conn_handle, BLE_ERR_REM_USER_CONN_TERM);
        rg_task_delay(300);
        ble_store_clear();
        user_busy = false;
        set_status("%s", "No pad paired");
    }
    have_saved = false;
    saved_name[0] = 0;
    rg_settings_delete(NS_GLOBAL, SETTING_BTPAD_ADDR);
    rg_settings_delete(NS_GLOBAL, SETTING_BTPAD_NAME);
    rg_settings_commit();
}

#else // no Bluetooth in this build

void rg_btpad_init(void) {}
bool rg_btpad_get_enabled(void) { return false; }
void rg_btpad_set_enabled(bool enabled) {}
int rg_btpad_scan(rg_btpad_device_t *out, int max, int seconds) { return -1; }
bool rg_btpad_pair(const rg_btpad_device_t *device, int timeout_seconds) { return false; }
void rg_btpad_forget(void) {}

#endif

rg_btpad_state_t rg_btpad_get_state(void)
{
    return state;
}

const char *rg_btpad_get_status(void)
{
    return status;
}

uint32_t rg_btpad_read_buttons(void)
{
    return state == RG_BTPAD_READY ? pad_buttons : 0;
}

uint32_t rg_btpad_read(void)
{
    if (state != RG_BTPAD_READY)
        return 0;
    // rg_hidpad's direction bits are in the same order as RG_KEY_UP, RIGHT, DOWN, LEFT
    uint32_t keys = pad_dirs & 0xF, buttons = pad_buttons;
    for (int i = 0; i < RG_BTPAD_NUM_KEYS; i++)
        if (button_map[i] && (buttons & (1u << (button_map[i] - 1))))
            keys |= key_masks[i];
    return keys;
}

int rg_btpad_get_button(int key)
{
    return key >= 0 && key < RG_BTPAD_NUM_KEYS ? button_map[key] : 0;
}

void rg_btpad_set_button(int key, int button)
{
    if (key < 0 || key >= RG_BTPAD_NUM_KEYS || button < 0 || button > RG_HIDPAD_MAX_BUTTONS)
        return;
    button_map[key] = button;
    char text[48];
    int n = 0;
    for (int i = 0; i < RG_BTPAD_NUM_KEYS; i++)
        n += snprintf(text + n, sizeof(text) - n, i ? ",%d" : "%d", button_map[i]);
    rg_settings_set_string(NS_GLOBAL, SETTING_BTPAD_MAP, text);
}
