// Sources: Bluetooth Core 5.0 Vol 6 Part B 4.5.1 (connection interval, 7.5 ms at the least);
// ESP-IDF v5.3.2 host/ble_gap.h and host/ble_gatt.h, examples/bluetooth/nimble/blecent and bleprph.
#include "rg_linkble.h"

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <esp_heap_caps.h>
#include <esp_log.h>
#include <esp_timer.h>
#include <host/ble_hs.h>
#include <host/util/util.h>
#include <nimble/nimble_port.h>
#include <nimble/nimble_port_freertos.h>
#include <string.h>

#define NO_CONN 0xFFFF
#define QUEUE_LENGTH 12
#define SERVICE BLE_UUID128_INIT(0x4c, 0x52, 0x6b, 0x1d, 0x90, 0x3e, 0x47, 0xa5, 0x8c, 0x11, 0x5e, 0x02, 0x01, 0x00, 0x7a, 0x61)
#define PIPE BLE_UUID128_INIT(0x4c, 0x52, 0x6b, 0x1d, 0x90, 0x3e, 0x47, 0xa5, 0x8c, 0x11, 0x5e, 0x02, 0x02, 0x00, 0x7a, 0x61)

typedef struct { uint8_t len, data[LINK_MAX_PACKET]; } packet_t;

static const char *TAG = "linkble";
static const ble_uuid128_t service_uuid = SERVICE, pipe_uuid = PIPE;
static uint16_t pipe_handle;          // ours, when the other side connected to us
static volatile uint16_t peer_handle; // theirs, when we connected; 0 = not found yet
static volatile uint16_t conn = NO_CONN;
static volatile bool ready;
static bool central;
static uint32_t my_nonce;
static uint8_t own_addr_type;
static QueueHandle_t queue;
static link_t *attached;
static link_ble_info_t info;

static int on_gap(struct ble_gap_event *event, void *arg);

static void received(struct os_mbuf *om)
{
    packet_t p;
    uint16_t len = 0;
    if (ble_hs_mbuf_to_flat(om, p.data, sizeof(p.data), &len) != 0)
        return;
    p.len = len;
    if (xQueueSend(queue, &p, 0) != pdTRUE)
        info.queue_full++;
}

static int on_pipe(uint16_t c, uint16_t handle, struct ble_gatt_access_ctxt *ctxt, void *arg)
{
    if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR)
        received(ctxt->om);
    return 0;
}

static const struct ble_gatt_svc_def services[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = &service_uuid.u,
        .characteristics = (struct ble_gatt_chr_def[]){
            {
                .uuid = &pipe_uuid.u,
                .access_cb = on_pipe,
                .val_handle = &pipe_handle,
                .flags = BLE_GATT_CHR_F_WRITE_NO_RSP | BLE_GATT_CHR_F_NOTIFY,
            },
            {0},
        },
    },
    {0},
};

// Call out with our nonce and listen for the other kit's at the same time
static void search(void)
{
    uint8_t tag[8] = {0xFF, 0xFF, 'R', 'L', my_nonce, my_nonce >> 8, my_nonce >> 16, my_nonce >> 24};
    struct ble_hs_adv_fields fields = {
        .flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP,
        .mfg_data = tag, // FFFF is the company number for tests
        .mfg_data_len = sizeof(tag),
    };
    struct ble_gap_adv_params adv = {
        .conn_mode = BLE_GAP_CONN_MODE_UND,
        .disc_mode = BLE_GAP_DISC_MODE_GEN,
        .itvl_min = BLE_GAP_ADV_ITVL_MS(50),
        .itvl_max = BLE_GAP_ADV_ITVL_MS(80),
    };
    struct ble_gap_disc_params scan = {.passive = 1, .itvl = 80, .window = 40}; // half the time

    int err = ble_gap_adv_set_fields(&fields);
    if (err == 0)
        err = ble_gap_adv_start(own_addr_type, NULL, BLE_HS_FOREVER, &adv, on_gap, NULL);
    if (err == 0 || err == BLE_HS_EALREADY)
        err = ble_gap_disc(own_addr_type, BLE_HS_FOREVER, &scan, on_gap, NULL);
    if (err != 0 && err != BLE_HS_EALREADY)
        ESP_LOGE(TAG, "search: %d", err);
}

static int on_characteristic(uint16_t c, const struct ble_gatt_error *error, const struct ble_gatt_chr *chr, void *arg)
{
    if (error->status == 0 && chr)
        peer_handle = chr->val_handle;
    else if (error->status == BLE_HS_EDONE && peer_handle)
        ready = true;
    else
        ble_gap_terminate(c, BLE_ERR_REM_USER_CONN_TERM);
    return 0;
}

static int on_mtu(uint16_t c, const struct ble_gatt_error *error, uint16_t mtu, void *arg)
{
    if (error->status != 0 || mtu < LINK_MAX_PACKET + 3
        || ble_gattc_disc_chrs_by_uuid(c, 1, 0xFFFF, &pipe_uuid.u, on_characteristic, NULL) != 0)
        ble_gap_terminate(c, BLE_ERR_REM_USER_CONN_TERM);
    return 0;
}

static void found(const struct ble_gap_disc_desc *disc)
{
    struct ble_hs_adv_fields f;
    if (conn != NO_CONN || ble_hs_adv_parse_fields(&f, disc->data, disc->length_data) != 0 || f.mfg_data_len != 8
        || memcmp(f.mfg_data, "\xFF\xFFRL", 4) != 0)
        return;
    uint32_t nonce = f.mfg_data[4] | f.mfg_data[5] << 8 | f.mfg_data[6] << 16 | (uint32_t)f.mfg_data[7] << 24;
    if (my_nonce >= nonce)
        return; // the other one connects to us; keep calling out
    struct ble_gap_conn_params params = {
        .scan_itvl = 16, .scan_window = 16,
        .itvl_min = 6, .itvl_max = 6, // 7.5 ms
        .supervision_timeout = 200,   // 2 s
    };
    ble_addr_t addr = disc->addr;
    ble_gap_disc_cancel();
    ble_gap_adv_stop();
    int err = ble_gap_connect(own_addr_type, &addr, 3000, &params, on_gap, NULL);
    if (err != 0)
    {
        ESP_LOGE(TAG, "connect: %d", err);
        search();
    }
}

static void read_interval(uint16_t c)
{
    struct ble_gap_conn_desc desc;
    if (ble_gap_conn_find(c, &desc) == 0)
        info.interval = desc.conn_itvl;
}

static int on_gap(struct ble_gap_event *event, void *arg)
{
    switch (event->type)
    {
    case BLE_GAP_EVENT_DISC:
        found(&event->disc);
        break;
    case BLE_GAP_EVENT_CONNECT:
        if (event->connect.status != 0)
        {
            search();
            break;
        }
        struct ble_gap_conn_desc desc;
        conn = event->connect.conn_handle;
        read_interval(conn);
        central = ble_gap_conn_find(conn, &desc) == 0 && desc.role == BLE_GAP_ROLE_MASTER;
        ble_gap_disc_cancel();
        ble_gap_adv_stop();
        ble_gap_set_data_len(conn, 251, 2120); // whole packets in one go; harmless if refused
        ble_gap_set_prefered_le_phy(conn, BLE_GAP_LE_PHY_2M_MASK, BLE_GAP_LE_PHY_2M_MASK, 0);
        if (central)
        {
            if (ble_gattc_exchange_mtu(conn, on_mtu, NULL) != 0)
                ble_gap_terminate(conn, BLE_ERR_REM_USER_CONN_TERM);
        }
        break;
    case BLE_GAP_EVENT_MTU:
        if (!central && event->mtu.value >= LINK_MAX_PACKET + 3)
            ready = true;
        break;
    case BLE_GAP_EVENT_CONN_UPDATE:
        read_interval(event->conn_update.conn_handle);
        break;
    case BLE_GAP_EVENT_NOTIFY_RX:
        received(event->notify_rx.om);
        break;
    case BLE_GAP_EVENT_DISCONNECT:
        ESP_LOGW(TAG, "disconnected: %d", event->disconnect.reason);
        ready = false;
        conn = NO_CONN;
        peer_handle = 0;
        info.interval = 0;
        search();
        break;
    }
    return 0;
}

static void on_sync(void)
{
    if (ble_hs_util_ensure_addr(0) == 0 && ble_hs_id_infer_auto(0, &own_addr_type) == 0)
        search();
    else
        ESP_LOGE(TAG, "no address");
}

static void on_reset(int reason)
{
    ESP_LOGE(TAG, "stack reset: %d", reason);
    ready = false;
    conn = NO_CONN;
}

static void host_task(void *arg)
{
    nimble_port_run();
    nimble_port_freertos_deinit();
}

bool link_ble_start(uint32_t nonce)
{
    static StaticQueue_t queue_state;
    uint8_t *storage = heap_caps_malloc(QUEUE_LENGTH * sizeof(packet_t), MALLOC_CAP_SPIRAM);
    if (!storage || nimble_port_init() != ESP_OK)
    {
        free(storage);
        return false;
    }
    my_nonce = nonce;
    queue = xQueueCreateStatic(QUEUE_LENGTH, sizeof(packet_t), storage, &queue_state);
    ble_hs_cfg.sync_cb = on_sync;
    ble_hs_cfg.reset_cb = on_reset;
    ble_att_set_preferred_mtu(LINK_MAX_PACKET + 3);
    if (ble_gatts_count_cfg(services) != 0 || ble_gatts_add_svcs(services) != 0)
        return false;
    nimble_port_freertos_init(host_task);
    return true;
}

bool link_ble_connected(void) { return ready; }

link_ble_info_t link_ble_info(void)
{
    if (conn != NO_CONN)
        ble_gap_conn_rssi(conn, &info.rssi);
    return info;
}

static void ble_send(void *ctx, const void *data, int len)
{
    int err = BLE_HS_ENOTCONN;
    if (ready && central)
        err = ble_gattc_write_no_rsp_flat(conn, peer_handle, data, len);
    else if (ready)
    {
        struct os_mbuf *om = ble_hs_mbuf_from_flat(data, len);
        err = om ? ble_gatts_notify_custom(conn, pipe_handle, om) : BLE_HS_ENOMEM;
    }
    if (err != 0)
        info.no_buffer++; // rg_linkcore sends again what matters
}

static uint32_t ble_now(void *ctx) { return (uint32_t)esp_timer_get_time(); }

void link_ble_deliver(link_t *l)
{
    packet_t p;
    while (xQueueReceive(queue, &p, 0) == pdTRUE)
        link_receive(l, p.data, p.len);
}

static void ble_wait(void *ctx, uint32_t us)
{
    // One tick is 10 ms on the kit; a packet ends the wait at once
    TickType_t ticks = pdMS_TO_TICKS(us / 1000);
    packet_t p;
    if (attached && xQueueReceive(queue, &p, ticks ? ticks : 1) == pdTRUE)
    {
        link_receive(attached, p.data, p.len);
        link_ble_deliver(attached);
    }
}

void link_ble_attach(link_t *l) { attached = l; }

link_io_t link_ble_io(void)
{
    return (link_io_t){.send = ble_send, .now_us = ble_now, .wait = ble_wait};
}
