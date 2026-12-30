// Start and end of an extra app, and what the launcher and an app have agreed on. MIT licence, see extras/LICENCE.txt.
#include "kit.h"
#include "kit_pins.h"
#include "kit_internal.h"

#include <driver/sdspi_host.h>
#include <esp_log.h>
#include <esp_ota_ops.h>
#include <esp_partition.h>
#include <esp_private/startup_internal.h>
#include <esp_system.h>
#include <esp_vfs_fat.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <sdmmc_cmd.h>
#include <stdio.h>
#include <string.h>

// The launcher installs only apps that carry this (launcher/main/extras.c). ESP-IDF's linker script puts the section
// right behind esp_app_desc_t, at byte 288 of the file: see "Application Description" in its App Image Format guide.
// kit_main() can only be reached through app_main() below, so an app with this mark does give the start back.
typedef struct
{
    char magic[8];
    uint32_t version;
    char kit[24];
    char id[16];
} kit_desc_t;
const __attribute__((section(".rodata_custom_desc"), used)) kit_desc_t kit_desc = {
    {'L', 'A', 'F', 'V', 'I', 'N', 'A', 'P'}, 1, "lafvin-retro-game", KIT_APP_ID,
};

static const char *TAG = "kit";
static char file[300];
static bool card_ready;
static sdmmc_card_t *card;

// ESP-IDF's boot loader starts what the "otadata" partition names, every time. So name the launcher right away: then
// a crash, a hang and RESET all end in the launcher. Espressif describes the same for a factory app:
// https://developer.espressif.com/blog/2024/07/switch-between-firmware-binaries/
// app_main() would be too late: constructors run before it, and an app that crashes in one would start for ever. This
// is a start-up step of ESP-IDF's own (system_init_fn.txt), the first one after the flash can be used.
static esp_err_t give_back_start(void)
{
    const esp_partition_t *launcher = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_ANY, "launcher");
    const esp_err_t err = launcher ? esp_ota_set_boot_partition(launcher) : ESP_ERR_NOT_FOUND;
    if (err != ESP_OK)
        ESP_EARLY_LOGE(TAG, "the launcher can't be made the next app");
    return ESP_OK; // anything else would stop the start here
}
ESP_SYSTEM_INIT_FN(kit_give_back_start, CORE, BIT(0), 171)
{
    return give_back_start();
}

static bool mount_card(void)
{
    const esp_vfs_fat_mount_config_t mount = {.max_files = 4, .allocation_unit_size = 16 * 1024};
#ifdef KIT_QEMU // no card there: a partition in flash takes its place
    static wl_handle_t handle;
    return esp_vfs_fat_spiflash_mount_rw_wl("/sd", "vfs", &mount, &handle) == ESP_OK;
#else
    const spi_bus_config_t bus = {
        .mosi_io_num = PIN_CARD_MOSI, .miso_io_num = PIN_CARD_MISO, .sclk_io_num = PIN_CARD_CLOCK,
        .quadwp_io_num = -1, .quadhd_io_num = -1,
    };
    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    sdspi_device_config_t device = SDSPI_DEVICE_CONFIG_DEFAULT();
    host.slot = SPI3_HOST;
    // ESP-IDF first asks whether the card is an SDIO one (CMD52 and CMD5); a memory card's "not supported" is the right answer
    esp_log_level_set("sdspi_transaction", ESP_LOG_WARN);
    device.host_id = SPI3_HOST;
    device.gpio_cs = PIN_CARD_CS;
    return spi_bus_initialize(SPI3_HOST, &bus, SPI_DMA_CH_AUTO) == ESP_OK &&
           esp_vfs_fat_sdspi_mount("/sd", &host, &device, &mount, &card) == ESP_OK;
#endif
}

// launch.txt has two lines: "app=<id>" and "file=<path>", the path may be empty
static void read_launch_file(void)
{
    char line[sizeof(file) + 8];
    bool ours = false;
    FILE *fp = fopen("/sd/retro-go/apps/launch.txt", "r");
    while (fp && fgets(line, sizeof(line), fp))
    {
        line[strcspn(line, "\r\n")] = 0;
        if (strncmp(line, "app=", 4) == 0)
            ours = strcmp(line + 4, KIT_APP_ID) == 0;
        else if (ours && strncmp(line, "file=", 5) == 0)
            strlcpy(file, line + 5, sizeof(file));
    }
    if (fp)
        fclose(fp);
}

const char *kit_file(void)
{
    return file;
}

bool kit_card_ready(void)
{
    return card_ready;
}

void *kit_card(void)
{
    return card_ready ? card : NULL;
}

void kit_exit(void)
{
    // Firmware up to 1.46-lafvin.19.1 takes a button that is held at its start for the way into "Recovery mode"
    for (int i = 0; i < 300 && kit_buttons(); i++)
        vTaskDelay(pdMS_TO_TICKS(10));
    ESP_LOGI(TAG, "back to the launcher");
    esp_restart();
}

void app_main(void)
{
    const esp_partition_t *next = esp_ota_get_boot_partition();
    if (!next || strcmp(next->label, "launcher") != 0)
        give_back_start(); // once more
    ESP_LOGI(TAG, "%s, next start: %s", KIT_APP_ID, next ? next->label : "?");
    kit_buttons_init();
    kit_screen_init();
    if ((card_ready = mount_card()))
        read_launch_file();
    kit_main();
    kit_exit();
}
