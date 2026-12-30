// LAFVIN Retro Game Kit: ESP32-S3-WROOM-1 N16R8 dev board on the "LAFVIN Retro Game Hub",
// 2.4" ST7789 320x240 SPI screen, SPI TF card module, MAX98357 amplifier module, ten buttons.
//
// Pin sources:
//  [S] LAFVIN's own firmware source, targets/esp32-s3-devkit/config.h, commit ca031cf
//      https://github.com/lafvintech/LAFVIN-Retro-Game-Kit/tree/dev
//  [G] LAFVIN's assembly guide pin tables
//      https://lafvin-retro-game-kit.readthedocs.io/en/latest/assembly.html
// The two agree on every pin except the amplifier's DIN: [S] says GPIO3, [G] says GPIO8.
// [S] is what LAFVIN ships, so GPIO3 is used here. See docs/README.md.

#define RG_TARGET_NAME             "LAFVIN-RETRO-GAME"

#define RG_PROJECT_NAME_SUFFIX     "ReMaxxed"
#define RG_PROJECT_NAME            "Retro-Go " RG_PROJECT_NAME_SUFFIX
#define RG_PROJECT_CREDITS         "Based on Retro-Go 1.46\nby ducalex.\n\nReMaxxed for LAFVIN kits\nby wilcox101-maker.\n\nNot connected with other\nproducts of a similar\nname."
#define RG_PROJECT_CREDITS_ITEM    1   // show them in the About menu

// Updates come from this fork's own releases, never upstream's (those are not built for this kit).
// The launcher downloads a .img to the card, or takes one already there, and the "updater" app
// installs it (rg_update.c). mkfw.py stamps the target's folder name into the image footer.
#define RG_UPDATER_ENABLE           1
#define RG_UPDATER_GITHUB_RELEASES  "https://api.github.com/repos/wilcox101-maker/Lafvin-ESP32-S3-Retro-Game-Handheld-Maxxed/releases?per_page=10"
#define RG_UPDATER_APPLICATION      "updater"
#define RG_UPDATER_DOWNLOAD_LOCATION RG_STORAGE_ROOT "/retro-go/firmware"
// Kits in use only accept this target name, and look for releases at the address above: never change either.
#define RG_UPDATER_TARGET           "lafvin-retro-game"
// Extra apps that are not part of this firmware (docs/lafvin/apps.md)
#define RG_EXTRAS_LIST_URL          "https://benchtested.dev/lafvin/apps.json"
#define RG_EXTRAS_LIST_URL_2        "https://raw.githubusercontent.com/wilcox101-maker/Lafvin-ESP32-S3-Retro-Game-Handheld-Maxxed/main/store/apps.json" // when the first can't be read
// Radio stations by genre for the Radio tab (docs/lafvin/radio.md)
#define RG_STATIONS_LIST_URL        "https://benchtested.dev/lafvin/stations.m3u"
#define RG_STATIONS_LIST_URL_2      "https://raw.githubusercontent.com/wilcox101-maker/Lafvin-ESP32-S3-Retro-Game-Handheld-Maxxed/main/store/stations.m3u" // when the first can't be read
#define RG_PROJECT_WEBSITE          "github.com/wilcox101-maker"

// Storage [S][G]
#define RG_STORAGE_ROOT             "/sd"
#define RG_STORAGE_SDSPI_HOST       SPI3_HOST
#define RG_STORAGE_SDSPI_SPEED      SDMMC_FREQ_DEFAULT
// The second USB-C port (ESP32-S3 native USB, GPIO19/20) can present the TF card to a PC
#define RG_STORAGE_USB_MSC          1
#define RG_STORAGE_SDMMC_TRIAL       1   // bench option: SD 1-bit mode on the same wires (launcher MENU > Bench)

// Audio [S]: MAX98357, its SD (shutdown) pin is tied to VCC on the hub, so there is no mute pin [G]
#define RG_AUDIO_USE_INT_DAC        0   // 0 = Disable, 1 = GPIO25, 2 = GPIO26, 3 = Both
#define RG_AUDIO_USE_EXT_DAC        1   // 0 = Disable, 1 = Enable
#define RG_AUDIO_MONO_SPEAKER       1   // with SD high the MAX98357A plays the left side only (its datasheet, table 5)

// Video [S]
#define RG_SCREEN_DRIVER            0   // 0 = ILI9341 (the same driver runs the ST7789)
#define RG_SCREEN_HOST              SPI2_HOST
#define RG_SCREEN_SPEED             SPI_MASTER_FREQ_40M
#define RG_SCREEN_SPEED_SELECTABLE   1   // bench option: try 80 MHz (launcher MENU > Bench)
#define RG_SCREEN_BACKLIGHT         1
#define RG_SCREEN_WIDTH             320
#define RG_SCREEN_HEIGHT            240
#define RG_SCREEN_ROTATE            0
#define RG_SCREEN_MARGIN_TOP        0
#define RG_SCREEN_MARGIN_BOTTOM     0
#define RG_SCREEN_MARGIN_LEFT       0
#define RG_SCREEN_MARGIN_RIGHT      0

// ST7789 start-up sequence, byte for byte from [S]
#define RG_SCREEN_INIT()                                                                                           \
    ILI9341_CMD(0x20);                       /* INVOFF: display inversion off */                                   \
    ILI9341_CMD(0x36, 0x60);                 /* MADCTL: landscape, RGB order */                                    \
    ILI9341_CMD(0xB2, 0x0C, 0x0C, 0x00, 0x33, 0x33); /* Porch setting */                                           \
    ILI9341_CMD(0xB7, 0x35);                 /* Gate control */                                                    \
    ILI9341_CMD(0xBB, 0x19);                 /* VCOM setting */                                                    \
    ILI9341_CMD(0xC0, 0x2C);                 /* LCM control */                                                     \
    ILI9341_CMD(0xC2, 0x01);                 /* VDV and VRH command enable */                                      \
    ILI9341_CMD(0xC3, 0x12);                 /* VRH set */                                                         \
    ILI9341_CMD(0xC4, 0x20);                 /* VDV set */                                                         \
    ILI9341_CMD(0xC6, 0x0F);                 /* Frame rate control in normal mode */                               \
    ILI9341_CMD(0xD0, 0xA4, 0xA1);           /* Power control 1 */                                                 \
    ILI9341_CMD(0xE0, 0xD0, 0x04, 0x0D, 0x11, 0x13, 0x2B, 0x3F, 0x54, 0x4C, 0x18, 0x0D, 0x0B, 0x1F, 0x23);         \
    ILI9341_CMD(0xE1, 0xD0, 0x04, 0x0C, 0x11, 0x13, 0x2C, 0x3F, 0x44, 0x51, 0x2F, 0x1F, 0x1F, 0x20, 0x23);

// Input [S][G]: ten buttons to ground, internal pull-ups
#define RG_GAMEPAD_GPIO_MAP { \
    {RG_KEY_UP,     .num = GPIO_NUM_11, .pullup = 1, .level = 0}, \
    {RG_KEY_DOWN,   .num = GPIO_NUM_12, .pullup = 1, .level = 0}, \
    {RG_KEY_LEFT,   .num = GPIO_NUM_13, .pullup = 1, .level = 0}, \
    {RG_KEY_RIGHT,  .num = GPIO_NUM_14, .pullup = 1, .level = 0}, \
    {RG_KEY_SELECT, .num = GPIO_NUM_40, .pullup = 1, .level = 0}, \
    {RG_KEY_START,  .num = GPIO_NUM_39, .pullup = 1, .level = 0}, \
    {RG_KEY_MENU,   .num = GPIO_NUM_5,  .pullup = 1, .level = 0}, \
    {RG_KEY_OPTION, .num = GPIO_NUM_4,  .pullup = 1, .level = 0}, \
    {RG_KEY_A,      .num = GPIO_NUM_21, .pullup = 1, .level = 0}, \
    {RG_KEY_B,      .num = GPIO_NUM_47, .pullup = 1, .level = 0}, \
}

// Status light: the dev board's own WS2812 "RGB" LED. Espressif's DevKitC-1 has it on GPIO48 (v1.0)
// or GPIO38 (v1.1) and clones copy either. The kit uses neither pin, so both are driven.
#define RG_GPIO_LED_WS2812          {GPIO_NUM_48, GPIO_NUM_38}

// Sleep (launcher menu): deep sleep, MENU wakes it. GPIO5 is an RTC pin (ESP32-S3: GPIO0-21 are).
// The backlight pin (GPIO6, also an RTC pin) is latched low while asleep.
#define RG_SLEEP_WAKE_GPIO          GPIO_NUM_5
#define RG_SLEEP_HOLD_BACKLIGHT_OFF 1

// Battery gauge: OFF by default, the kit has no battery. To use one, uncomment the
// next line and add the divider described in docs/README.md.
// #define RG_LAFVIN_BATTERY 1
// GPIO8 is ADC1 channel 7 (ESP32-S3 datasheet, table 2-1) and is free only if the
// amplifier's DIN really is on GPIO3: check that with a meter first.
#ifdef RG_LAFVIN_BATTERY
#define RG_BATTERY_DRIVER           1
#define RG_BATTERY_ADC_UNIT         ADC_UNIT_1
#define RG_BATTERY_ADC_CHANNEL      ADC_CHANNEL_7
// 100k/100k divider: the pin sees half the cell voltage. Raw is in millivolts.
#define RG_BATTERY_CALC_PERCENT(raw) (((raw) * 2.f - 3300.f) / (4200.f - 3300.f) * 100.f)
#define RG_BATTERY_CALC_VOLTAGE(raw) ((raw) * 2.f * 0.001f)
#endif

// SPI display [S][G]
#define RG_GPIO_LCD_MISO            GPIO_NUM_NC
#define RG_GPIO_LCD_MOSI            GPIO_NUM_17
#define RG_GPIO_LCD_CLK             GPIO_NUM_18
#define RG_GPIO_LCD_CS              GPIO_NUM_7
#define RG_GPIO_LCD_DC              GPIO_NUM_15
#define RG_GPIO_LCD_BCKL            GPIO_NUM_6
#define RG_GPIO_LCD_RST             GPIO_NUM_16

// SPI TF card [S][G]
#define RG_GPIO_SDSPI_MISO          GPIO_NUM_41
#define RG_GPIO_SDSPI_MOSI          GPIO_NUM_42
#define RG_GPIO_SDSPI_CLK           GPIO_NUM_2
#define RG_GPIO_SDSPI_CS            GPIO_NUM_1

// MAX98357 I2S amplifier: BCLK and LRCLK [S][G], DIN [S] (the guide says 8)
#define RG_GPIO_SND_I2S_BCK         9
#define RG_GPIO_SND_I2S_WS          10
#define RG_GPIO_SND_I2S_DATA        3

// Bluetooth LE game controllers (HID over GATT). Off until switched on in Options.
// The ESP32-S3 radio has no Bluetooth Classic (Espressif ESP32-S3 datasheet, section 1.1).
#define RG_BLE_GAMEPAD              1
