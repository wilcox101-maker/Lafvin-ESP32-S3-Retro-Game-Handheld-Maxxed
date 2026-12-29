// Radio test for two ESP32-S3 N16R8 boards, both flashed with this same image and powered by USB.
// It uses the kit's link code and answers two questions: how much internal memory Bluetooth takes, and
// how late packets are. Results go to the serial port every 10 seconds; no screen, card or buttons.
#include <esp_heap_caps.h>
#include <esp_log.h>
#include <esp_random.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <nvs_flash.h>
#include <stdio.h>
#include <string.h>

#include "rg_linkble.h"

#define FRAME_US 16667
#define ROUND_FRAMES 600

static link_t link;

static void heap(const char *when)
{
    const uint32_t caps = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
    printf("MEM  %-16s free %6u  largest %6u  least ever %6u\n", when, (unsigned)heap_caps_get_free_size(caps),
           (unsigned)heap_caps_get_largest_free_block(caps), (unsigned)heap_caps_get_minimum_free_size(caps));
}

// Buttons at 60 frames a second as a game would send them. How late the other side's arrive is what
// decides the delay setting: "short" counts frames that had to wait.
static void round_of(int delay)
{
    uint32_t nonce = esp_random() | 1;
    link_io_t io = link_ble_io();
    link_init(&link, &io, LINK_KIND_PADS, 0x7E57, nonce, delay);
    link_ble_attach(&link);
    int64_t give_up = esp_timer_get_time() + 5000000;
    while (link_poll(&link) == LINK_SEARCHING && esp_timer_get_time() < give_up)
        link.io.wait(NULL, 10000);
    if (link.state != LINK_CONNECTED)
    {
        printf("LINK no answer from the other board\n");
        return;
    }

    // Lead: how long before its use the other side's press was already here
    static uint32_t bins[8]; // <0, 0-5, 5-10, 10-15, 15-20, 20-30, 30-50, 50+ ms
    memset(bins, 0, sizeof(bins));
    uint32_t wrong = 0, frames = 0;
    int64_t next = esp_timer_get_time(), arrived[LINK_HISTORY] = {0};
    while (frames < ROUND_FRAMES)
    {
        uint16_t out[2];
        uint32_t f = link.frame;
        // This frame's press can be predicted by the other side, so nothing may get mixed up
        link_pads_push(&link, (uint16_t)(link.local_next * 31 + link.player));
        uint32_t before = link.stats.stalls;
        if (!link_pads_pull(&link, out, 2000000))
            break;
        if (f >= link.delay && out[!link.player] != (uint16_t)(f * 31 + !link.player))
            wrong++;
        int64_t used = esp_timer_get_time();
        int lead = link.stats.stalls != before ? -1 : (int)((used - arrived[f % LINK_HISTORY]) / 1000);
        if (f >= link.delay)
            bins[lead < 0 ? 0 : lead < 5 ? 1 : lead < 10 ? 2 : lead < 15 ? 3 : lead < 20 ? 4 : lead < 30 ? 5 : lead < 50 ? 6 : 7]++;
        frames++;
        next += FRAME_US;
        if (next < used)
            next = used;
        while (esp_timer_get_time() < next)
        {
            uint32_t had = link.remote_next;
            link_ble_deliver(&link);
            for (int64_t t = esp_timer_get_time(); had != link.remote_next; had++)
                arrived[had % LINK_HISTORY] = t;
            link_poll(&link);
            if (next - esp_timer_get_time() > 11000)
                vTaskDelay(1);
            else
                taskYIELD();
        }
    }
    link_ble_info_t radio = link_ble_info();
    printf("PADS delay %d: frames %u wrong %u short %u (wait avg %u us, worst %u us) resent %u | interval %u.%02u ms, "
           "signal %d dBm, dropped %u/%u\n", link.delay, (unsigned)frames, (unsigned)wrong, (unsigned)link.stats.stalls,
           (unsigned)(link.stats.stalls ? link.stats.stall_us / link.stats.stalls : 0), (unsigned)link.stats.worst_stall_us,
           (unsigned)link.stats.resent, radio.interval * 125 / 100, radio.interval * 125 % 100, radio.rssi,
           (unsigned)radio.no_buffer, (unsigned)radio.queue_full);
    printf("LEAD waited %u | 0-5 ms %u | 5-10 %u | 10-15 %u | 15-20 %u | 20-30 %u | 30-50 %u | over %u\n", (unsigned)bins[0],
           (unsigned)bins[1], (unsigned)bins[2], (unsigned)bins[3], (unsigned)bins[4], (unsigned)bins[5], (unsigned)bins[6],
           (unsigned)bins[7]);
    link_close(&link);
}

void app_main(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND)
        nvs_flash_erase(), nvs_flash_init();
    heap("before Bluetooth");
    if (!link_ble_start(esp_random() | 1))
    {
        printf("Bluetooth could not start\n");
        return;
    }
    heap("Bluetooth on");
    for (int round = 0;; round++)
    {
        while (!link_ble_connected())
            vTaskDelay(pdMS_TO_TICKS(200));
        if (round == 0)
            heap("connected");
        round_of(1 + round % 4);
        heap("after a round");
    }
}
