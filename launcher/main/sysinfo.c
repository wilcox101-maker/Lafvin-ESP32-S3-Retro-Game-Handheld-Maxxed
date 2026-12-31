// The System page (launcher MENU > System). It shows only what this hardware can measure, and neither the
// network's name nor its address, so that a photo of the screen gives nothing away.
#include <rg_system.h>
#include <stdlib.h>
#include <string.h>

#ifdef ESP_PLATFORM
#include <esp_idf_version.h>
#include <esp_partition.h>
#if CONFIG_IDF_TARGET_ESP32S3 && ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
#include <driver/temperature_sensor.h>
#include <freertos/FreeRTOS.h>
#include <rom/ets_sys.h>
#include <soc/sens_struct.h>
#define HAVE_CHIP_TEMPERATURE 1
#endif
#endif
#ifdef RG_BLE_GAMEPAD
#include "rg_btpad.h"
#endif

#include "gui.h"
#include "sysinfo.h"

#define PAGES 2

typedef struct
{
    gui_figures_t figures;
    int page;
    volatile enum {CARD_READING, CARD_KNOWN, CARD_FAILED} card_state;
    int64_t card_total, card_free;
#ifdef HAVE_CHIP_TEMPERATURE
    temperature_sensor_handle_t sensor;
#endif
} sysinfo_t;

static sysinfo_t *info;

static void read_card_space(void *arg)
{
    info->card_state = rg_storage_get_space(&info->card_total, &info->card_free) ? CARD_KNOWN : CARD_FAILED;
}

static gui_meter_t *add_meter(const char *label, int64_t used, int64_t total)
{
    gui_figures_t *f = &info->figures;
    if (f->meters_count >= (int)RG_COUNT(f->meters))
        return NULL;
    gui_meter_t *m = &f->meters[f->meters_count++];
    snprintf(m->label, sizeof(m->label), "%s", label);
    m->value[0] = 0;
    m->percent = total > 0 ? (int)(used * 100 / total) : -1;
    return m;
}

#define ADD_FACT(name, ...)                                                                          \
    do {                                                                                             \
        gui_figures_t *f_ = &info->figures;                                                          \
        if (f_->facts_count < (int)RG_COUNT(f_->facts))                                              \
        {                                                                                            \
            snprintf(f_->facts[f_->facts_count].label, sizeof(f_->facts[0].label), "%s", name);      \
            snprintf(f_->facts[f_->facts_count++].value, sizeof(f_->facts[0].value), __VA_ARGS__);   \
        }                                                                                            \
    } while (0)

#ifdef HAVE_CHIP_TEMPERATURE
extern portMUX_TYPE rtc_spinlock; // ESP-IDF's own lock for this sensor, which Wi-Fi reads too

// Does the sensor finish a measurement? ESP-IDF's driver waits for that without a time limit and with interrupts off
// (hal/esp32s3/include/hal/temperature_sensor_ll.h), so a sensor that never answers would stop the launcher.
static bool sensor_answers(void)
{
    for (int attempt = 0; attempt < 5; attempt++)
    {
        bool ready = false;
        portENTER_CRITICAL(&rtc_spinlock);
        SENS.sar_tctrl.tsens_dump_out = 1;
        for (int us = 0; us < 300 && !(ready = SENS.sar_tctrl.tsens_ready); us += 5)
            ets_delay_us(5);
        SENS.sar_tctrl.tsens_dump_out = 0;
        portEXIT_CRITICAL(&rtc_spinlock);
        if (ready)
            return true;
        rg_task_delay(10);
    }
    return false;
}

static void sensor_close(void)
{
    if (!info->sensor)
        return;
    temperature_sensor_disable(info->sensor);
    temperature_sensor_uninstall(info->sensor);
    info->sensor = NULL;
}
#endif

static void collect_status(void)
{
    const rg_app_t *app = rg_system_get_app();
    rg_stats_t stats = rg_system_get_stats();
#ifndef ESP_PLATFORM // the PC build can't measure these: figures like the kit's, for looking at the page
    stats.totalMemoryInt = 299 * 1024, stats.freeMemoryInt = 159 * 1024, stats.freeBlockInt = 96 * 1024;
    stats.totalMemoryExt = 8189 * 1024, stats.freeMemoryExt = 7201 * 1024;
#endif
    gui_meter_t *m;

    if ((m = add_meter("Fast memory", stats.totalMemoryInt - stats.freeMemoryInt, stats.totalMemoryInt)))
        snprintf(m->value, sizeof(m->value), "%d of %d KB free", stats.freeMemoryInt / 1024, stats.totalMemoryInt / 1024);
    if (stats.totalMemoryExt > 0 && (m = add_meter("Main memory", stats.totalMemoryExt - stats.freeMemoryExt, stats.totalMemoryExt)))
        snprintf(m->value, sizeof(m->value), "%.1f of %.1f MB free", stats.freeMemoryExt / 1048576.f, stats.totalMemoryExt / 1048576.f);

    const bool known = info->card_state == CARD_KNOWN;
    if ((m = add_meter("Card", known ? info->card_total - info->card_free : 0, known ? info->card_total : 0)))
    {
        if (known) // in units of 1024, like Windows
            snprintf(m->value, sizeof(m->value), "%.1f of %.1f GB free", info->card_free / 1073741824.f, info->card_total / 1073741824.f);
        else
            snprintf(m->value, sizeof(m->value), "%s", info->card_state == CARD_READING ? "reading..." : "not readable");
    }

    ADD_FACT("Largest piece", "%d KB", stats.freeBlockInt / 1024); // of the fast memory: a game's task needs one piece
#ifdef HAVE_CHIP_TEMPERATURE
    float celsius;
    if (info->sensor && !sensor_answers())
        sensor_close(); // it isn't asked again while the page is open
    if (info->sensor && temperature_sensor_get_celsius(info->sensor, &celsius) == ESP_OK)
        ADD_FACT("Chip", "%d C", (int)(celsius + 0.5f));
    else
        ADD_FACT("Chip", "%s", "n/a");
#elif !defined(ESP_PLATFORM)
    ADD_FACT("Chip", "%d C", 47);
#endif
    if (rg_system_get_cpu_speed() > 0)
        ADD_FACT("Speed", "%d MHz", rg_system_get_cpu_speed());

#ifdef RG_ENABLE_NETWORKING
    const rg_network_t net = rg_network_get_info();
    if (net.state == RG_NETWORK_CONNECTED && net.rssi < 0)
        ADD_FACT("Wi-Fi", "%s (%d dBm)", net.rssi >= -60 ? "strong" : net.rssi >= -75 ? "good" : "weak", net.rssi);
    else
        ADD_FACT("Wi-Fi", "%s", net.state == RG_NETWORK_CONNECTED ? "on" : net.state == RG_NETWORK_CONNECTING ? "connecting" : "off");
#elif !defined(ESP_PLATFORM)
    ADD_FACT("Wi-Fi", "%s (%d dBm)", "strong", -52);
#endif
#ifdef RG_BTPAD_AVAILABLE
    static const char *const pad[] = {
        [RG_BTPAD_OFF] = "off", [RG_BTPAD_IDLE] = "no pad yet", [RG_BTPAD_WAITING] = "waiting",
        [RG_BTPAD_CONNECTING] = "connecting", [RG_BTPAD_READY] = "connected",
    };
    ADD_FACT("BT pad", "%s", pad[rg_btpad_get_state()]);
#elif !defined(ESP_PLATFORM)
    ADD_FACT("BT pad", "%s", "off");
#endif

    const int minutes = (int)(rg_system_timer() / 60000000);
    if (minutes >= 60)
        ADD_FACT("On for", "%d h %d min", minutes / 60, minutes % 60);
    else
        ADD_FACT("On for", "%d min", minutes);

    const rg_battery_t battery = rg_input_read_battery();
    if (battery.present) // only a kit with the gauge of config.h has one
        ADD_FACT("Battery", "%d%%, %.2f V", (int)battery.level, battery.volts);
    ADD_FACT("Version", "%s", app->version);
}

// What each app in flash holds
static const char *app_name(const char *label)
{
    static const char *const names[][2] = {
        {"launcher", "Launcher"},      {"retro-core", "NES, GB, Arcade..."}, {"prboom-go", "DOOM, Tyrian, C64"},
        {"gwenesis", "Mega Drive, PICO-8"}, {"fmsx", "MSX, ZX, VIC-20"},       {"updater", "Updater"},
        {"gbsp", "Game Boy Advance"},  {"quake", "Quake"},                   {"extra", "Spare"},
    };
    for (size_t i = 0; i < RG_COUNT(names); i++)
        if (strcmp(names[i][0], label) == 0)
            return names[i][1];
    return label;
}

static void add_app(const char *label, int size, int slot)
{
    gui_meter_t *m = add_meter(app_name(label), size, slot);
    if (m && size > 0)
        snprintf(m->value, sizeof(m->value), "%d of %d KB", size / 1024, slot / 1024);
    else if (m)
        snprintf(m->value, sizeof(m->value), "empty, %d KB", slot / 1024);
}

#ifdef ESP_PLATFORM
// The length of the app image in a slot, 0 if there is none. An image is a 24 byte header, then segments with an 8
// byte header each, then a checksum that ends on 16 bytes and a 32 byte hash (ESP-IDF, esp_app_format.h and
// esp_image_format.c). esp_image_get_metadata() isn't used: it trusts the number of segments, and an empty slot says 255.
static int image_size(const esp_partition_t *part)
{
    uint8_t header[24];
    uint32_t segment[2], pos = sizeof(header);
    if (esp_partition_read(part, 0, header, sizeof(header)) != ESP_OK || header[0] != 0xE9 || header[1] > 16)
        return 0;
    for (int i = 0; i < header[1]; i++)
    {
        if (pos + sizeof(segment) > part->size || esp_partition_read(part, pos, segment, sizeof(segment)) != ESP_OK)
            return 0;
        if (segment[1] > part->size - pos)
            return 0;
        pos += sizeof(segment) + segment[1];
    }
    return (pos + 16) / 16 * 16 + (header[23] ? 32 : 0);
}
#endif

static void collect_apps(void)
{
#ifdef ESP_PLATFORM
    esp_partition_iterator_t it = esp_partition_find(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_ANY, NULL);
    while (it)
    {
        const esp_partition_t *part = esp_partition_get(it);
        add_app(part->label, image_size(part), part->size);
        it = esp_partition_next(it);
    }
#else
    add_app("launcher", 1395 << 10, 2 << 20), add_app("retro-core", 1794 << 10, 2 << 20), add_app("prboom-go", 1207 << 10, 2 << 20);
    add_app("gwenesis", 811 << 10, 2 << 20), add_app("fmsx", 780 << 10, 2 << 20), add_app("updater", 420 << 10, 1 << 20);
    add_app("gbsp", 1102 << 10, 3 << 19), add_app("quake", 1390 << 10, 3 << 19), add_app("extra", 0, 1920 << 10);
#endif
}

static void draw_page(void)
{
    gui_figures_t *f = &info->figures;
    f->meters_count = f->facts_count = 0;
    f->page = info->page + 1;
    f->pages = PAGES;
    f->hint = "A controls  B back  LEFT/RIGHT page";
    f->title = info->page ? "Apps in flash" : "System";
    if (info->page)
        collect_apps();
    else
        collect_status();
    gui_draw_figures(f);
}

void sysinfo_run(void (*controls)(void))
{
    info = rg_alloc(sizeof(sysinfo_t), MEM_SLOW);
    memset(info, 0, sizeof(*info));

#ifdef HAVE_CHIP_TEMPERATURE
    // The range with the smallest error, under 1 C (ESP32-S3 Temperature Sensor guide)
    const temperature_sensor_config_t config = TEMPERATURE_SENSOR_CONFIG_DEFAULT(-10, 80);
    if (temperature_sensor_install(&config, &info->sensor) != ESP_OK)
        info->sensor = NULL;
    else if (temperature_sensor_enable(info->sensor) != ESP_OK)
    {
        temperature_sensor_uninstall(info->sensor);
        info->sensor = NULL;
    }
#endif
#ifdef ESP_PLATFORM
    // In a task of its own, because counting a card's free space can take seconds
    if (!rg_storage_ready())
        info->card_state = CARD_FAILED;
    else if (!rg_task_create("cardspace", &read_card_space, NULL, 4 * 1024, RG_TASK_PRIORITY_1, 0))
        read_card_space(NULL);
#else
    info->card_total = 31260704768LL, info->card_free = 18038862643LL, info->card_state = CARD_KNOWN;
#endif

    gui.page = &draw_page;
    int64_t next_draw = 0;
    int drawn_card_state = -1;
    uint32_t previous = RG_KEY_ALL;
    while (true)
    {
        const uint32_t keys = rg_input_read_gamepad(), pressed = keys & ~previous;
        previous = keys;
        if (pressed & (RG_KEY_B | RG_KEY_MENU))
            break;
        if (pressed & (RG_KEY_LEFT | RG_KEY_RIGHT | RG_KEY_SELECT | RG_KEY_START))
        {
            info->page = (info->page + 1) % PAGES;
            next_draw = 0;
        }
        if (pressed & (RG_KEY_A | RG_KEY_OPTION))
        {
            controls();
            previous = RG_KEY_ALL;
            next_draw = 0;
        }
        // The app sizes don't change, the other figures are read again every second
        if (next_draw == 0 || (info->page == 0 && (rg_system_timer() >= next_draw || drawn_card_state != (int)info->card_state)))
        {
            drawn_card_state = info->card_state;
            gui_redraw();
            next_draw = rg_system_timer() + 1000000;
        }
        rg_system_tick(0);
        rg_task_delay(20);
    }

    // The task still writes to info, and nothing else should use the card before it is done
    while (info->card_state == CARD_READING)
    {
        rg_gui_draw_message("Reading the card...");
        rg_system_tick(0);
        rg_task_delay(100);
    }
#ifdef HAVE_CHIP_TEMPERATURE
    sensor_close();
#endif
    gui.page = NULL;
    free(info);
    info = NULL;
    rg_input_wait_for_key(RG_KEY_ANY, false, 1000);
}
