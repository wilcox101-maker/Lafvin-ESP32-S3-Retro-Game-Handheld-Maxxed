// The LAFVIN kit's chip and memory inside Espressif's QEMU, for tests on a PC. There is no screen,
// sound, card or button: the "card" is a FAT partition in flash and apps report over the serial port.
// See docs/lafvin/gba.md for how the GBA app is run this way.

#define RG_TARGET_NAME             "LAFVIN-QEMU"

#define RG_STORAGE_ROOT             "/sd"
#define RG_STORAGE_FLASH_PARTITION  "vfs"

#define RG_AUDIO_USE_INT_DAC        0
#define RG_AUDIO_USE_EXT_DAC        0

#define RG_SCREEN_DRIVER            100 // none
#define RG_SCREEN_BACKLIGHT         0
#define RG_SCREEN_WIDTH             320
#define RG_SCREEN_HEIGHT            240
#define RG_SCREEN_ROTATE            0
#define RG_SCREEN_MARGIN_TOP        0
#define RG_SCREEN_MARGIN_BOTTOM     0
#define RG_SCREEN_MARGIN_LEFT       0
#define RG_SCREEN_MARGIN_RIGHT      0

#define RG_BATTERY_CALC_PERCENT(raw) (100)
#define RG_BATTERY_CALC_VOLTAGE(raw) (0)

// Built in for its memory use only, as on the kit; never switched on, QEMU has no radio
#define RG_BLE_GAMEPAD              1

// The stand-in for GitHub in tools/lafvin/store_qemu.sh; 10.0.2.2 is the PC as QEMU shows it
#define RG_EXTRAS_LIST_URL          "https://10.0.2.2:8445/apps.json" // nobody answers there
#define RG_EXTRAS_LIST_URL_2        "https://10.0.2.2:8443/apps.json"
#define RG_STATIONS_LIST_URL        "https://10.0.2.2:8445/stations.m3u" // nobody answers there
#define RG_STATIONS_LIST_URL_2      "https://10.0.2.2:8443/stations.m3u"
