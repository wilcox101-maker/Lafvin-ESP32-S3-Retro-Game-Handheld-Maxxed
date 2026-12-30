// STORETEST=1 at build time: an extra app is downloaded, installed and started without a button, one step per start of
// the launcher, and the results go to the serial port. For tools/lafvin/store_qemu.sh, never in a build for a kit.
#ifdef STORE_SELFTEST
#include <rg_system.h>
#include <esp_eth.h>
#include <esp_event.h>
#include <esp_heap_caps.h>
#include <esp_netif.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <rg_signature.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "store.h"

#define STEP_PATH RG_BASE_PATH "/apps/step.txt"
#define SOURCE_PATH RG_BASE_PATH "/apps/source.txt"
#define APP_PATH  RG_BASE_PATH "/apps/kit-test.bin"
#define SERVER    "https://10.0.2.2:"

static void flip_byte(void)
{
    FILE *fp = fopen(APP_PATH, "r+b");
    fseek(fp, 200000, SEEK_SET);
    const int byte = fgetc(fp);
    fseek(fp, 200000, SEEK_SET);
    fputc(byte ^ 1, fp);
    fclose(fp);
}

// Written when a step is through, so that a step in which QEMU itself crashed is done again
static void step_done(int step)
{
    FILE *fp = fopen(STEP_PATH, "w");
    fprintf(fp, "%d", step + 1);
    fclose(fp);
}

static void got_ip(void *up, esp_event_base_t base, int32_t id, void *data)
{
    xSemaphoreGive((SemaphoreHandle_t)up);
}

// QEMU has no Wi-Fi, but a network card
static void connect_cable(void)
{
    SemaphoreHandle_t up = xSemaphoreCreateBinary();
    esp_netif_init();
    esp_event_loop_create_default();
    const esp_netif_config_t netif_config = ESP_NETIF_DEFAULT_ETH();
    const eth_mac_config_t mac_config = ETH_MAC_DEFAULT_CONFIG();
    eth_phy_config_t phy_config = ETH_PHY_DEFAULT_CONFIG();
    phy_config.autonego_timeout_ms = 100;
    const esp_eth_config_t config = ETH_DEFAULT_CONFIG(esp_eth_mac_new_openeth(&mac_config), esp_eth_phy_new_dp83848(&phy_config));
    esp_eth_handle_t handle;
    ESP_ERROR_CHECK(esp_eth_driver_install(&config, &handle));
    esp_netif_attach(esp_netif_new(&netif_config), esp_eth_new_netif_glue(handle));
    esp_event_handler_register(IP_EVENT, IP_EVENT_ETH_GOT_IP, got_ip, up);
    esp_eth_start(handle);
    if (!xSemaphoreTake(up, pdMS_TO_TICKS(20000)))
        printf("STORETEST no network\n");
}

static void print_memory(const char *when)
{
    printf("STORETEST fast memory %s: %d KB free, largest piece %d KB, never below %d KB\n", when,
           (int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA) / 1024,
           (int)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA) / 1024,
           (int)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA) / 1024);
}

// Takes fast memory until only this much is left, as Wi-Fi and the kit's drivers do on the kit
static void fill_memory(int free_kb, int largest_kb)
{
    void *kept = heap_caps_malloc(largest_kb * 1024 - 1024, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
    void *also = heap_caps_malloc((free_kb - largest_kb) * 1024, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
    while (heap_caps_malloc(512, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA))
        ;
    heap_caps_free(kept);
    heap_caps_free(also);
}

static void write_source(const char *text)
{
    FILE *fp = fopen(SOURCE_PATH, "w");
    fputs(text, fp);
    fclose(fp);
}

// How much stack a signature check takes by itself. A made-up signature in the right form goes through all of the sums.
static void signature_task(void *done)
{
    const int before = uxTaskGetStackHighWaterMark(NULL);
    const int64_t start = rg_system_timer();
    uint8_t der[70];
    memset(der, 0x11, sizeof(der));
    memcpy(der, "\x30\x44\x02\x20", 4);
    memcpy(der + 36, "\x02\x20", 2);
    rg_signature_t *check = rg_signature_begin(RG_SIGNATURE_LIST);
    rg_signature_add(check, "test", 4);
    const bool good = rg_signature_end(check, der, sizeof(der));
    printf("STORETEST signature alone: %s, %d bytes of stack, %d ms\n", good ? "ACCEPTED" : "refused",
           before - (int)uxTaskGetStackHighWaterMark(NULL), (int)((rg_system_timer() - start) / 1000));
    xSemaphoreGive((SemaphoreHandle_t)done);
    vTaskDelete(NULL);
}

static void list(const char *what, const char *url)
{
    int count = 0;
    const char *error = store_fetch_list(url, &count);
    if (error)
        printf("STORETEST list, %s: %s\n", what, error);
    else
        printf("STORETEST list, %s: %d apps\n", what, count);
    printf("STORETEST main stack: %d bytes never used\n", (int)uxTaskGetStackHighWaterMark(NULL));
}

static void downloads(void)
{
    const char *error;
    SemaphoreHandle_t done = xSemaphoreCreateBinary();
    printf("STORETEST main stack: %d bytes never used at the start\n", (int)uxTaskGetStackHighWaterMark(NULL));
    xTaskCreate(signature_task, "signature", 12 * 1024, done, 5, NULL);
    xSemaphoreTake(done, portMAX_DELAY);
    connect_cable();
#if STORE_FREE_KB
    print_memory("at the start");
    fill_memory(STORE_FREE_KB, STORE_LARGEST_KB);
#endif
    print_memory("before");
    list("missing", SERVER "8443/none.json");
    list("no server", SERVER "8445/apps.json");
    list("wrong certificate", SERVER "8444/apps.json");
    list("cut short", SERVER "8443/short.json");
    list("sent on without https", SERVER "8443/plain.json");
    list("empty", SERVER "8443/empty.json");
    write_source("https://10.0.2.2:8443/own.json\r\n");
    list("own address", NULL);
    write_source("http://10.0.2.2/apps.json");
    list("own address without https", NULL);
    remove(SOURCE_PATH);
    list("second address", NULL);
    list("older", SERVER "8443/empty.json");
    list("without a signature", SERVER "8443/own.json");
    list("changed", SERVER "8443/changed.json");
    list("without a number", SERVER "8443/unnumbered.json");
    error = store_fetch_app("other");
    printf("STORETEST install, not the listed file: %s\n", error ?: "INSTALLED");
    for (int i = 0; i < 2; i++)
    {
        error = store_fetch_app(i ? "kit-test" : "kit-crash");
        printf("STORETEST install %d: %s\n", i, error ?: "ok");
    }
    print_memory("after");
}

void store_selftest(void)
{
    static const struct {const char *id, *game;} starts[] = {
        {"kit-test", "/sd/roms/test/Spiel \xC3\xA4.bin"}, {"kit-test", ""}, {"kit-test", "crash"}, {"kit-crash", ""},
    };
    int step = 0;
    const char *error;
    FILE *fp = fopen(STEP_PATH, "r");
    if (fp)
    {
        fscanf(fp, "%d", &step);
        fclose(fp);
    }
    printf("STORETEST step %d, the first installed: %s\n", step, store_get_installed(0) ? store_get_installed(0)->id : "none");
    if (step == 0)
    {
        downloads();
    }
    else if (step <= 4)
    {
        const int64_t start = rg_system_timer();
        error = store_prepare_app(starts[step - 1].id, starts[step - 1].game);
        printf("STORETEST ready after %d ms: %s\n", (int)((rg_system_timer() - start) / 1000), error ?: "ok");
        step_done(step);
        if (!error)
            rg_system_switch_app(EXTRAS_PARTITION, NULL, NULL, 0);
    }
    else if (step == 5)
    {
        error = store_prepare_app("nothing", "");
        printf("STORETEST unknown app: %s\n", error ?: "STARTED");
        flip_byte();
        error = store_prepare_app("kit-test", "");
        printf("STORETEST damaged app: %s\n", error ?: "STARTED");
        flip_byte();
    }
    else
    {
        error = store_prepare_app("kit-test", "");
        printf("STORETEST repaired app: %s\nSTORETEST now a game of the firmware's own\n", error ?: "started");
        rg_system_switch_app("retro-core", "nes", RG_BASE_PATH_ROMS "/nes/test.nes", 0);
    }
    step_done(step);
    rg_system_restart();
}
#endif
