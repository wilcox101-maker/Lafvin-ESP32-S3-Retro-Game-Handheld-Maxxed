#pragma once
// Bluetooth LE game controllers (HID over GATT). The ESP32-S3 has no Bluetooth Classic,
// so only controllers that speak Bluetooth LE can work.

#include <stdbool.h>
#include <stdint.h>

#if defined(ESP_PLATFORM)
#include <sdkconfig.h>
#endif
#if defined(RG_BLE_GAMEPAD) && defined(CONFIG_BT_NIMBLE_ENABLED)
#define RG_BTPAD_AVAILABLE 1
#endif

typedef enum
{
    RG_BTPAD_OFF,        // switched off, or the radio could not start
    RG_BTPAD_IDLE,       // on, no controller remembered
    RG_BTPAD_WAITING,    // waiting for the remembered controller to wake up
    RG_BTPAD_CONNECTING, // linked, reading what the controller is
    RG_BTPAD_READY,      // buttons are arriving
} rg_btpad_state_t;

typedef struct
{
    char name[32];
    char addr[20]; // "t:aabbccddeeff"
    int rssi;
} rg_btpad_device_t;

// The keys a controller button can be given to, in this order
#define RG_BTPAD_NUM_KEYS 8
extern const char *const rg_btpad_key_names[RG_BTPAD_NUM_KEYS];

void rg_btpad_init(void); // starts the radio only if the setting is on
bool rg_btpad_get_enabled(void);
void rg_btpad_set_enabled(bool enabled);
rg_btpad_state_t rg_btpad_get_state(void);
const char *rg_btpad_get_status(void); // one line for the menu
int rg_btpad_scan(rg_btpad_device_t *out, int max, int seconds); // blocks
bool rg_btpad_pair(const rg_btpad_device_t *device, int timeout_seconds); // blocks
void rg_btpad_forget(void);
uint32_t rg_btpad_read(void);         // RG_KEY_* mask
uint32_t rg_btpad_read_buttons(void); // controller's own buttons, bit n = button n + 1
int rg_btpad_get_button(int key);     // 0 = none
void rg_btpad_set_button(int key, int button);
