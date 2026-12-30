// Asks the chip, the memory, the flash and the card about themselves. It only reads. MIT licence, see extras/LICENCE.txt.
#include "facts.h"

#include <kit.h>

#include <driver/rmt_encoder.h>
#include <driver/rmt_tx.h>
#include <driver/temperature_sensor.h>
#include <esp_chip_info.h>
#include <esp_clk_tree.h>
#include <esp_event.h>
#include <esp_flash.h>
#include <esp_heap_caps.h>
#include <esp_idf_version.h>
#include <esp_ota_ops.h>
#include <esp_partition.h>
#include <esp_psram.h>
#include <esp_timer.h>
#include <esp_wifi.h>
#include <ff.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <sd_protocol_defs.h>
#include <sdmmc_cmd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LINE(...) do { if (n < LINES) snprintf(out[n++], sizeof(out[0]), __VA_ARGS__); } while (0)
#define KB(bytes) ((int)((bytes) / 1024))

static const char *card_maker(int id)
{
    switch (id) // the numbers are given out by the SD Association, which publishes no list: only well-known ones
    {
    case 0x02: return " (Toshiba/Kioxia)";
    case 0x03: return " (SanDisk)";
    case 0x1B: return " (Samsung)";
    case 0x27: return " (Phison)";
    case 0x28: return " (Lexar)";
    case 0x41: return " (Kingston)";
    case 0x74: return " (Transcend)";
    default:   return "";
    }
}

int facts_card(lines_t out)
{
    const sdmmc_card_t *card = kit_card();
    int n = 0;
    if (!kit_card_ready())
    {
        LINE("No card found, or not FAT32");
        return n;
    }
    if (card)
    {
        const uint64_t size = (uint64_t)card->csd.capacity * card->csd.sector_size;
        LINE("Type      %s", !(card->ocr & SD_OCR_SDHC_CAP) ? "SDSC" : size > 32ULL << 30 ? "SDXC" : "SDHC");
        LINE("Name      %.8s, revision %d.%d", card->cid.name, card->cid.revision >> 4 & 15, card->cid.revision & 15);
        LINE("Maker     %02X%s", card->cid.mfg_id, card_maker(card->cid.mfg_id));
        LINE("Made      %d-%02d", 2000 + (card->cid.date >> 4), card->cid.date & 15);
        LINE("Size      %d MB", (int)(size >> 20));
        LINE("Bus       SPI, 1 bit, %.1f MHz", card->real_freq_khz / 1000.0);
        LINE("Its block %d KB (erased in one go)", (int)card->ssr.alloc_unit_kb);
    }
    FATFS *fs;
    DWORD free_clusters;
    if (f_getfree("0:", &free_clusters, &fs) == FR_OK) // the only file system there is
    {
        const uint64_t cluster = (uint64_t)fs->csize * 512;
#if FF_MAX_SS != FF_MIN_SS
        const uint64_t bytes = cluster / 512 * fs->ssize;
#else
        const uint64_t bytes = cluster / 512 * FF_MAX_SS;
#endif
        LINE("Files     %s, clusters of %d KB", fs->fs_type == FS_FAT32 ? "FAT32" : fs->fs_type == FS_EXFAT ? "exFAT" : "FAT16/12", KB(bytes));
        LINE("Space     %d MB, %d MB free", (int)((fs->n_fatent - 2) * bytes >> 20), (int)(free_clusters * bytes >> 20));
    }
    return n;
}

int facts_card_speed(lines_t out)
{
    sdmmc_card_t *card = kit_card();
    const size_t block = 32 * 1024;
    uint8_t *buffer = heap_caps_malloc(block, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    int n = 0;
    if (!card || !buffer || card->csd.sector_size != 512 || card->csd.capacity < 16384)
        LINE("Not possible with this card");
    else
    {
        esp_err_t err = ESP_OK;
        // In a row from the middle of the card, then single blocks from all over it. Straight from the card, no files
        int64_t start = esp_timer_get_time();
        for (int i = 0; i < 64 && err == ESP_OK; i++)
            err = sdmmc_read_sectors(card, buffer, card->csd.capacity / 2 + i * (block / 512), block / 512);
        const int64_t row = esp_timer_get_time() - start;
        start = esp_timer_get_time();
        for (int i = 0; i < 64 && err == ESP_OK; i++)
            err = sdmmc_read_sectors(card, buffer, (card->csd.capacity / 64 * (i * 37 % 64)) & ~7, 8);
        const int64_t jump = esp_timer_get_time() - start;
        if (err != ESP_OK)
            LINE("Reading failed: %s", esp_err_to_name(err));
        else
        {
            LINE("Reading   %d KB/s in a row", (int)(64 * 32 * 1000000LL / row));
            LINE("          %.1f ms for 4 KB anywhere", jump / 64 / 1000.0);
        }
    }
    free(buffer);
    return n;
}

int facts_memory(lines_t out)
{
    static const struct {const char *name; uint32_t caps;} kinds[] = {
        {"Fast (in the chip)", MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT},
        {"Of that for DMA", MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA},
        {"Main (PSRAM)", MALLOC_CAP_SPIRAM},
    };
    int n = 0;
    LINE("KB                  all   free lowest  largest");
    for (int i = 0; i < 3; i++)
        LINE("%-18s %4d   %4d   %4d     %4d", kinds[i].name, KB(heap_caps_get_total_size(kinds[i].caps)), KB(heap_caps_get_free_size(kinds[i].caps)),
             KB(heap_caps_get_minimum_free_size(kinds[i].caps)), KB(heap_caps_get_largest_free_block(kinds[i].caps)));
    LINE("lowest: least free since the start");
    LINE("largest: biggest piece in one go");
    return n;
}

// MB/s of reading, 4 bytes at a time. Main memory: more than the 64 KB cache at most holds, so it is really read
static int read_speed(uint32_t caps, size_t size, int rounds)
{
    uint32_t *data = heap_caps_calloc(1, size, caps), sum = 0;
    if (!data)
        return 0;
    const int64_t start = esp_timer_get_time();
    for (int round = 0; round < rounds; round++)
        for (size_t i = 0; i < size / 4; i += 8)
            sum += data[i] + data[i + 1] + data[i + 2] + data[i + 3] + data[i + 4] + data[i + 5] + data[i + 6] + data[i + 7];
    const int64_t time = esp_timer_get_time() - start;
    *(volatile uint32_t *)data = sum; // so that the reading isn't left out
    free(data);
    return time > 0 ? (int)((int64_t)size * rounds / time) : 0;
}

int facts_memory_speed(lines_t out)
{
    int n = 0;
    LINE("Reading   fast %d MB/s, main %d MB/s", read_speed(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT, 32 * 1024, 64), read_speed(MALLOC_CAP_SPIRAM, 1024 * 1024, 4));
    return n;
}

static const char *reset_name(void)
{
    switch (esp_reset_reason())
    {
    case ESP_RST_POWERON:  return "power or RESET";
    case ESP_RST_SW:       return "the launcher";
    case ESP_RST_PANIC:    return "a crash";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:      return "a watchdog";
    case ESP_RST_BROWNOUT: return "low voltage";
    default:               return "something else";
    }
}

int facts_chip(lines_t out)
{
    esp_chip_info_t chip;
    uint32_t flash = 0, flash_id = 0, cpu = 0;
    int n = 0;
    esp_chip_info(&chip);
    esp_flash_get_physical_size(NULL, &flash);
    esp_flash_read_id(NULL, &flash_id);
    esp_clk_tree_src_get_freq_hz(SOC_MOD_CLK_CPU, ESP_CLK_TREE_SRC_FREQ_PRECISION_CACHED, &cpu);
    LINE("Chip      ESP32-S3, revision %d.%d", chip.revision / 100, chip.revision % 100);
    LINE("Cores     %d at %d MHz", chip.cores, (int)(cpu / 1000000));
    LINE("Radio     Wi-Fi 4 (2.4 GHz), Bluetooth LE 5");
    LINE("Flash     %d MB, id %06X", (int)(flash >> 20), (unsigned)flash_id);
    LINE("PSRAM     %d MB", (int)(esp_psram_get_size() >> 20));
#ifndef KIT_QEMU // has no sensor
    static temperature_sensor_handle_t sensor;
    const temperature_sensor_config_t range = TEMPERATURE_SENSOR_CONFIG_DEFAULT(-10, 80);
    float degrees;
    if (!sensor && temperature_sensor_install(&range, &sensor) == ESP_OK)
        temperature_sensor_enable(sensor);
    if (sensor && temperature_sensor_get_celsius(sensor, &degrees) == ESP_OK)
        LINE("Inside    %.0f C, %.0f F (the chip, not the room)", degrees, degrees * 9 / 5 + 32);
#endif
    LINE("Started   by %s, %d s ago", reset_name(), (int)(esp_timer_get_time() / 1000000));
    LINE("Built     ESP-IDF %s", esp_get_idf_version());
    return n;
}

int facts_flash(lines_t out)
{
    int n = 0;
    LINE("Part         from      KB   holds");
    esp_partition_iterator_t it = esp_partition_find(ESP_PARTITION_TYPE_ANY, ESP_PARTITION_SUBTYPE_ANY, NULL);
    for (; it; it = esp_partition_next(it))
    {
        const esp_partition_t *part = esp_partition_get(it);
        esp_app_desc_t app;
        const bool is_app = part->type == ESP_PARTITION_TYPE_APP;
        const bool found = is_app && esp_ota_get_partition_description(part, &app) == ESP_OK;
        LINE("%-10.10s %6X   %5d   %.20s", part->label, (unsigned)part->address, KB(part->size), found ? app.version : is_app ? "empty" : "data");
    }
    esp_partition_iterator_release(it);
    return n;
}

static const char *lock_name(wifi_auth_mode_t mode)
{
    switch (mode)
    {
    case WIFI_AUTH_OPEN:          return "open";
    case WIFI_AUTH_WEP:           return "WEP";
    case WIFI_AUTH_WPA_PSK:       return "WPA";
    case WIFI_AUTH_WPA2_PSK:
    case WIFI_AUTH_WPA_WPA2_PSK:  return "WPA2";
    case WIFI_AUTH_WPA3_PSK:
    case WIFI_AUTH_WPA2_WPA3_PSK: return "WPA3";
    default:                      return "other";
    }
}

int facts_wifi(lines_t out)
{
    int n = 0;
#ifdef KIT_QEMU
    LINE("No radio in the emulator");
#else
    wifi_init_config_t config = WIFI_INIT_CONFIG_DEFAULT();
    wifi_ap_record_t *found = calloc(LINES - 2, sizeof(*found));
    uint16_t count = LINES - 2, all = 0;
    esp_err_t err = esp_event_loop_create_default(); // there already the second time
    config.nvs_enable = 0;
    if (!found)
        err = ESP_ERR_NO_MEM;
    else if ((err = esp_wifi_init(&config)) == ESP_OK)
    {
        if ((err = esp_wifi_set_storage(WIFI_STORAGE_RAM)) == ESP_OK && (err = esp_wifi_set_mode(WIFI_MODE_STA)) == ESP_OK &&
            (err = esp_wifi_start()) == ESP_OK)
        {
            if ((err = esp_wifi_scan_start(NULL, true)) == ESP_OK && (err = esp_wifi_scan_get_ap_num(&all)) == ESP_OK)
                err = esp_wifi_scan_get_ap_records(&count, found); // strongest first
            esp_wifi_stop();
        }
        esp_wifi_deinit();
    }
    if (err != ESP_OK)
        LINE("The scan failed: %s", esp_err_to_name(err));
    else
    {
        LINE("%d found. Signal in dBm: -50 strong, -80 weak", all);
        LINE("Signal  Channel  Lock   Name");
        for (int i = 0; i < count; i++)
            LINE("%5d   %4d     %-5s  %.27s", found[i].rssi, found[i].primary, lock_name(found[i].authmode), found[i].ssid[0] ? (char *)found[i].ssid : "(hidden)");
    }
    free(found);
#endif
    return n;
}

// The dev board's own RGB LED, a WS2812 on GPIO48 or, on later boards, GPIO38. Times from its datasheet, set up as in
// ESP-IDF's led_strip example (public domain / CC0)
void led_set(int red, int green, int blue)
{
#ifndef KIT_QEMU
    static const int pins[2] = {48, 38};
    static rmt_channel_handle_t channel[2];
    static rmt_encoder_handle_t encoder[2];
    static bool ready;
    static uint8_t data[3];
    if (!ready)
    {
        const rmt_bytes_encoder_config_t bits = {
            .bit0 = {.level0 = 1, .duration0 = 3, .level1 = 0, .duration1 = 9}, // tenths of a microsecond
            .bit1 = {.level0 = 1, .duration0 = 9, .level1 = 0, .duration1 = 3},
            .flags.msb_first = 1,
        };
        ready = true;
        for (int i = 0; i < 2; i++)
        {
            const rmt_tx_channel_config_t config = {
                .gpio_num = pins[i], .clk_src = RMT_CLK_SRC_DEFAULT, .resolution_hz = 10000000, .mem_block_symbols = 48, .trans_queue_depth = 1,
            };
            if (rmt_new_tx_channel(&config, &channel[i]) != ESP_OK)
                channel[i] = NULL;
            else if (rmt_new_bytes_encoder(&bits, &encoder[i]) != ESP_OK || rmt_enable(channel[i]) != ESP_OK)
                channel[i] = NULL;
        }
    }
    const rmt_transmit_config_t once = {.loop_count = 0};
    for (int i = 0; i < 2; i++)
        if (channel[i])
            rmt_tx_wait_all_done(channel[i], 10); // data is still being sent until then
    data[0] = green, data[1] = red, data[2] = blue;
    for (int i = 0; i < 2; i++)
        if (channel[i])
            rmt_transmit(channel[i], encoder[i], data, sizeof(data), &once);
    for (int i = 0; i < 2; i++)
        if (channel[i])
            rmt_tx_wait_all_done(channel[i], 10);
#endif
}

void wait_frame(void)
{
    vTaskDelay(1);
}

static void look(void *arg)
{
    buttons_step(kit_buttons(), (uint32_t)(esp_timer_get_time() / 1000));
}

void buttons_watch(bool on)
{
    static esp_timer_handle_t timer;
    const esp_timer_create_args_t args = {.callback = look, .name = "buttons", .skip_unhandled_events = true};
    if (!timer && esp_timer_create(&args, &timer) != ESP_OK)
        return;
    if (on)
        esp_timer_start_periodic(timer, 1000);
    else
        esp_timer_stop(timer);
}
