// USB drive mode: the storage card appears on a PC as a removable drive, through the
// ESP32-S3's native USB port, so games can be copied without taking the card out.
//
// Method: ESP-IDF's own mass storage example (examples/peripherals/usb/device/tusb_msc),
// which hands an initialised sdmmc_card_t to esp_tinyusb. The same calls work for a card
// on SPI, because sdmmc_read_sectors/sdmmc_write_sectors go through the card's host.
//
// The card must never be used by the firmware and the PC at once, so the firmware lets go
// of its FAT mount first and restarts when the mode ends.
#include <rg_system.h>
#include "usbdrive.h"
#include "webui.h"

#if defined(ESP_PLATFORM) && defined(RG_STORAGE_USB_MSC) && defined(CONFIG_TINYUSB_MSC_ENABLED)

#include <tinyusb.h>
#include <tusb_msc_storage.h>

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

// When the PC ejects the drive, or the cable is pulled, esp_tinyusb 1.7 tries to mount the card
// for the firmware again, and if it finds no FAT filesystem it FORMATS the card
// (tusb_msc_storage.c, _mount()). A card the PC made exFAT would be wiped that way. This
// callback runs just before that mount and never returns: it parks the USB task, so the mount
// and the format cannot happen, and the main loop restarts the console.
static volatile bool given_back;

static void premount_cb(tinyusb_msc_event_t *event)
{
    given_back = true;
    while (true)
        vTaskSuspend(NULL);
}

bool usbdrive_available(void)
{
    return rg_storage_ready();
}

void usbdrive_run(void)
{
    if (!rg_gui_confirm(_("USB drive mode"),
            "The card will show up on your PC as a drive.\n"
            "Use the port marked USB, not COM.\n"
            "The console restarts when you leave.\n\nStart?", true))
        return;

#ifdef RG_ENABLE_NETWORKING
    // Nothing else may touch the card from now on
    webui_stop();
    rg_network_wifi_stop();
#endif
    rg_settings_commit();

    sdmmc_card_t *card = rg_storage_release_sdcard();
    if (!card)
    {
        rg_gui_alert(_("USB drive mode"), "No SD card to share.");
        rg_system_restart();
    }

    const tinyusb_msc_sdmmc_config_t msc_config = {
        .card = card,
        .mount_config.max_files = 4,
    };
    const tinyusb_config_t usb_config = {0}; // descriptors from sdkconfig, internal PHY, bus powered
    given_back = false;

    if (tinyusb_msc_storage_init_sdmmc(&msc_config) != ESP_OK ||
        tinyusb_msc_register_callback(TINYUSB_MSC_EVENT_PREMOUNT_CHANGED, premount_cb) != ESP_OK ||
        tinyusb_driver_install(&usb_config) != ESP_OK)
    {
        rg_gui_alert(_("USB drive mode"), "USB could not be started.");
        rg_system_restart();
    }

    int shown = -1;
    while (!given_back)
    {
        int connected = tud_mounted() && !tud_suspended(); // a pulled cable shows up as a suspended bus
        if (connected != shown)
        {
            rg_display_clear(C_BLACK);
            if (connected)
                rg_gui_draw_message("USB drive mode\n\nConnected. Copy your files, then\neject the drive on the PC.\n\nB: leave without ejecting");
            else
                rg_gui_draw_message("USB drive mode\n\nWaiting for a PC on the USB port...\n\nB: leave");
            shown = connected;
        }
        if (rg_input_key_is_pressed(RG_KEY_B))
        {
            rg_input_wait_for_key(RG_KEY_ANY, false, 2000);
            if (!(tud_mounted() && !tud_suspended()) || rg_gui_confirm(_("USB drive mode"),
                    "The PC has not ejected the drive.\nLeaving now can lose files\nthat are still being written.\n\nLeave anyway?", false))
                break;
            shown = -1;
        }
        rg_system_tick(0);
        rg_task_delay(50);
    }

    rg_display_clear(C_BLACK);
    rg_gui_draw_message(given_back ? "Drive ejected.\nRestarting..." : "Restarting...");
    rg_task_delay(1500);
    rg_system_restart();
}

#else

bool usbdrive_available(void)
{
    return false;
}

void usbdrive_run(void)
{
}

#endif
