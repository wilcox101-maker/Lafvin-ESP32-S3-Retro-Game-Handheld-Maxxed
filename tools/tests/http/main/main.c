// Runs the HTTP code of rg_network.c in QEMU against server.py: long redirects, error answers, a server
// with the wrong certificate, and the certificates GitHub used in December 2026 (ye.pem, yr.pem: Let's Encrypt).
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <esp_eth.h>
#include <esp_netif.h>
#include <esp_event.h>
#include <esp_timer.h>
#include <esp_heap_caps.h>
#include <nvs_flash.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#define MBEDTLS_ALLOW_PRIVATE_ACCESS
#include <mbedtls/ssl.h>
#define RG_ENABLE_NETWORKING
#define RG_LOGE(f, ...) printf("E " f "\n", ##__VA_ARGS__)
#define RG_ASSERT_ARG(x) do { if (!(x)) abort(); } while (0)
#include "http_code.h" // cut out of rg_network.[ch] by run.sh
static SemaphoreHandle_t up;
static void got_ip(void *a, esp_event_base_t b, int32_t i, void *d) { xSemaphoreGive(up); }
static void fetch(const char *url)
{
    const int before = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    heap_caps_monitor_local_minimum_free_size_start();
    int64_t t = esp_timer_get_time();
    rg_http_cfg_t cfg = RG_HTTP_DEFAULT_CONFIG();
    cfg.timeout_ms = 5000;
    rg_http_req_t *r = rg_network_http_open(url, &cfg);
    int total = 0, n = 0, st = r ? r->status_code : -1, cl = r ? r->content_length : -1;
    char *buf = heap_caps_malloc(16384, MALLOC_CAP_SPIRAM);
    if (r) { while ((n = rg_network_http_read(r, buf, 16384)) > 0) total += n; rg_network_http_close(r); }
    free(buf);
    printf("RESULT %-34s open=%d status=%d length=%d got=%d %lldms\n", url, r != NULL, st, cl, total, (esp_timer_get_time() - t) / 1000);
    printf("       took at most %d bytes of internal memory\n", before - (int)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL));
    heap_caps_monitor_local_minimum_free_size_stop();
}
#ifdef HTTP_VERIFY_SERVER
extern const unsigned char ye[] asm("_binary_ye_pem_start"), yee[] asm("_binary_ye_pem_end"), yr[] asm("_binary_yr_pem_start"), yre[] asm("_binary_yr_pem_end");
static void chain(const char *name, const unsigned char *p, size_t len, int keep)
{
    mbedtls_ssl_config conf; mbedtls_ssl_config_init(&conf);
    esp_crt_bundle_attach(&conf);
    mbedtls_x509_crt c; mbedtls_x509_crt_init(&c);
    int e = mbedtls_x509_crt_parse(&c, p, len);
    mbedtls_x509_crt *q = &c; int n = 1;
    while (q->next && n < keep) q = q->next, n++;
    if (n == keep) q->next = NULL;
    uint32_t flags = 0;
    int v = mbedtls_x509_crt_verify(&c, conf.ca_chain, NULL, NULL, &flags, conf.f_vrfy, NULL);
    printf("RESULT GitHub chain %s, %d certificates: parse=%d verify=%d flags=%x\n", name, n, e, v, (unsigned)flags);
}
#endif
static void all(void)
{
    char u[80]; static const int lens[] = {700, 940, 980, 1000, 1010, 1020, 1040, 1500};
    for (int i = 0; i < 8; i++) { snprintf(u, 80, "https://10.0.2.2:8443/dl/%d", lens[i]); fetch(u); }
    fetch("https://10.0.2.2:8443/see/940"); fetch("https://10.0.2.2:8443/big"); fetch("https://10.0.2.2:8443/drop");
    fetch("https://10.0.2.2:8443/list/403"); fetch("https://10.0.2.2:8443/list/404");
    fetch("https://10.0.2.2:8444/dl/700");
}
void app_main(void)
{
    nvs_flash_init(); esp_netif_init(); esp_event_loop_create_default(); up = xSemaphoreCreateBinary();
    esp_netif_config_t nc = ESP_NETIF_DEFAULT_ETH(); esp_netif_t *nif = esp_netif_new(&nc);
    eth_mac_config_t mc = ETH_MAC_DEFAULT_CONFIG(); eth_phy_config_t pc = ETH_PHY_DEFAULT_CONFIG(); pc.autonego_timeout_ms = 100;
    esp_eth_config_t ec = ETH_DEFAULT_CONFIG(esp_eth_mac_new_openeth(&mc), esp_eth_phy_new_dp83848(&pc)); esp_eth_handle_t h;
    ESP_ERROR_CHECK(esp_eth_driver_install(&ec, &h)); esp_netif_attach(nif, esp_eth_new_netif_glue(h));
    esp_event_handler_register(IP_EVENT, IP_EVENT_ETH_GOT_IP, got_ip, NULL); esp_eth_start(h);
    if (!xSemaphoreTake(up, pdMS_TO_TICKS(20000))) printf("RESULT no network\n");
#if defined(HTTP_VERIFY_SERVER)
    chain("ECDSA", ye, yee - ye, 3); chain("ECDSA", ye, yee - ye, 2); chain("RSA", yr, yre - yr, 2);
#endif
    all();
    while (heap_caps_get_free_size(MALLOC_CAP_INTERNAL) > 34 * 1024 && heap_caps_malloc(1024, MALLOC_CAP_INTERNAL)) {}
    printf("RESULT now with %d bytes of internal memory free, %d in one piece\n", (int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL), (int)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL));
    all();
    printf("RESULT done, stack used at most %d of 16384\n", 16384 - (int)uxTaskGetStackHighWaterMark(NULL));
}
