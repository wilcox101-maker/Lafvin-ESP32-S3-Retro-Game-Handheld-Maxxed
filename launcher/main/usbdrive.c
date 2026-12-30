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

#if defined(ESP_PLATFORM) && defined(RG_STORAGE_USB_MSC) && defined(CONFIG_TINYUSB_MSC_ENABLED) && CONFIG_TINYUSB_HID_COUNT > 0

#include <tinyusb.h>
#include <tusb_msc_storage.h>
#include <class/hid/hid_device.h>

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

// With HID enabled, esp_tinyusb has no default configuration descriptor, so each mode brings
// its own. The IDs are Espressif's (0x303A) and its TinyUSB example PIDs: 0x4002 is "MSC only",
// 0x4004 is "HID only" (esp_tinyusb usb_descriptors.c, USB_TUSB_PID).
static const char *const drive_strings[] = {
    (const char[]){0x09, 0x04}, RG_PROJECT_NAME, "LAFVIN kit TF card", "000001", "TF card",
};
static const tusb_desc_device_t drive_device = {
    .bLength = sizeof(tusb_desc_device_t),
    .bDescriptorType = TUSB_DESC_DEVICE,
    .bcdUSB = 0x0200,
    .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor = 0x303A,
    .idProduct = 0x4002,
    .bcdDevice = 0x0100,
    .iManufacturer = 1,
    .iProduct = 2,
    .iSerialNumber = 3,
    .bNumConfigurations = 1,
};
static const uint8_t drive_config[] = {
    TUD_CONFIG_DESCRIPTOR(1, 1, 0, TUD_CONFIG_DESC_LEN + TUD_MSC_DESC_LEN, 0, 100),
    TUD_MSC_DESCRIPTOR(0, 4, 0x01, 0x81, 64),
};

static const char *const pad_strings[] = {
    (const char[]){0x09, 0x04}, RG_PROJECT_NAME, "LAFVIN kit gamepad", "000001", "Gamepad",
};
static const tusb_desc_device_t pad_device = {
    .bLength = sizeof(tusb_desc_device_t),
    .bDescriptorType = TUSB_DESC_DEVICE,
    .bcdUSB = 0x0200,
    .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor = 0x303A,
    .idProduct = 0x4004,
    .bcdDevice = 0x0100,
    .iManufacturer = 1,
    .iProduct = 2,
    .iSerialNumber = 3,
    .bNumConfigurations = 1,
};
// TinyUSB's stock gamepad report: six 8-bit axes, a hat and 32 buttons (hid_gamepad_report_t)
static const uint8_t pad_report_desc[] = {TUD_HID_REPORT_DESC_GAMEPAD()};
static const uint8_t pad_config[] = {
    TUD_CONFIG_DESCRIPTOR(1, 1, 0, TUD_CONFIG_DESC_LEN + TUD_HID_DESC_LEN, 0, 100),
    TUD_HID_DESCRIPTOR(0, 4, HID_ITF_PROTOCOL_NONE, sizeof(pad_report_desc), 0x81, 16, 4),
};

// Callbacks TinyUSB requires from any HID device
uint8_t const *tud_hid_descriptor_report_cb(uint8_t instance)
{
    return pad_report_desc;
}

uint16_t tud_hid_get_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t report_type, uint8_t *buffer, uint16_t reqlen)
{
    return 0;
}

void tud_hid_set_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t report_type, uint8_t const *buffer, uint16_t bufsize)
{
}

void usbpad_run(void)
{
    if (!rg_gui_confirm(_("USB gamepad"),
            "The console becomes a gamepad for a PC.\n"
            "Use the port marked USB, not COM.\n"
            "Hold MENU for two seconds to leave.\n\nStart?", true))
        return;

    const tinyusb_config_t usb_config = {
        .device_descriptor = &pad_device,
        .string_descriptor = (const char **)pad_strings,
        .string_descriptor_count = RG_COUNT(pad_strings),
        .configuration_descriptor = pad_config,
    };
    if (tinyusb_driver_install(&usb_config) != ESP_OK)
    {
        rg_gui_alert(_("USB gamepad"), "USB could not be started.");
        rg_system_restart();
    }

    uint32_t sent = -1;
    int shown = -1;
    int64_t menu_since = 0;
    while (true)
    {
        int connected = tud_mounted() && !tud_suspended();
        if (connected != shown)
        {
            rg_display_clear(C_BLACK);
            rg_gui_draw_message(connected ? "USB gamepad\n\nConnected.\n\nHold MENU to leave"
                                          : "USB gamepad\n\nWaiting for a PC on the USB port...\n\nHold MENU to leave");
            shown = connected;
        }

        uint32_t keys = rg_input_read_gamepad();
        if (keys != sent && tud_hid_ready())
        {
            // The D-pad goes out as the X/Y axes, the way plain USB pads report it
            int8_t x = (keys & RG_KEY_LEFT) ? -127 : (keys & RG_KEY_RIGHT) ? 127 : 0;
            int8_t y = (keys & RG_KEY_UP) ? -127 : (keys & RG_KEY_DOWN) ? 127 : 0;
            uint32_t buttons = 0;
            if (keys & RG_KEY_A)      buttons |= 1 << 0;
            if (keys & RG_KEY_B)      buttons |= 1 << 1;
            if (keys & RG_KEY_SELECT) buttons |= 1 << 2;
            if (keys & RG_KEY_START)  buttons |= 1 << 3;
            if (keys & RG_KEY_OPTION) buttons |= 1 << 4;
            if (keys & RG_KEY_MENU)   buttons |= 1 << 5;
            if (tud_hid_gamepad_report(0, x, y, 0, 0, 0, 0, GAMEPAD_HAT_CENTERED, buttons))
                sent = keys;
        }

        if (!(keys & RG_KEY_MENU))
            menu_since = 0;
        else if (!menu_since)
            menu_since = rg_system_timer();
        else if (rg_system_timer() - menu_since > 2000000)
            break;

        rg_system_tick(0);
        rg_task_delay(4);
    }

    rg_display_clear(C_BLACK);
    rg_gui_draw_message("Restarting...");
    rg_input_wait_for_key(RG_KEY_ANY, false, 3000);
    rg_system_restart();
}

bool usbdrive_available(void)
{
    return rg_storage_ready();
}

bool usbpad_available(void)
{
    return true;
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
    const tinyusb_config_t usb_config = {
        .device_descriptor = &drive_device,
        .string_descriptor = (const char **)drive_strings,
        .string_descriptor_count = RG_COUNT(drive_strings),
        .configuration_descriptor = drive_config,
    };
    given_back = false;

    if (tinyusb_msc_storage_init_sdmmc(&msc_config) != ESP_OK ||
        tinyusb_msc_register_callback(TINYUSB_MSC_EVENT_PREMOUNT_CHANGED, premount_cb) != ESP_OK ||
        tinyusb_driver_install(&usb_config) != ESP_OK)
    {
        rg_gui_alert(_("USB drive mode"), "USB could not be started.");
        rg_system_restart();
    }

    int shown = -1;
    bool was_connected = false;
    while (!given_back)
    {
        int connected = tud_mounted() && !tud_suspended(); // a pulled cable shows up as a suspended bus
        if (connected != shown)
        {
            rg_display_clear(C_BLACK);
            if (connected)
                rg_gui_draw_message("USB drive mode\n\nConnected. Copy your files, then\neject the drive on the PC.\n\nB: leave without ejecting");
            else if (was_connected) // "Safely remove" in Windows looks just like a sleeping PC or a pulled cable
                rg_gui_draw_message("USB drive mode\n\nThe PC let go of the card.\nIf you ejected the drive,\nyou are done.\n\nB: restart the console");
            else
                rg_gui_draw_message("USB drive mode\n\nMove the cable to the\nsocket marked USB, not COM.\n\nWaiting for a PC...\n\nB: leave");
            was_connected |= connected;
            shown = connected;
        }
        if (connected)
            rg_input_reset_last_activity(); // no auto sleep while the PC has the card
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

bool usbpad_available(void)
{
    return false;
}

void usbdrive_run(void)
{
}

void usbpad_run(void)
{
}

#endif
