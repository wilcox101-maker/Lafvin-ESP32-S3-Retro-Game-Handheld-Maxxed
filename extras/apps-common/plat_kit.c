// The kit under the extra apps. MIT licence, see extras/LICENCE.txt.
#include "ui.h"

#include <driver/ledc.h>
#include <esp_heap_caps.h>
#include <esp_timer.h>
#include <esp_vfs_fat.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <sys/time.h>

#define PIN_LIGHT 6 // extras/kit/kit_pins.h; extras/kit only switches it on, dimming needs pulses
#define RATE 32000

int64_t plat_ms(void)
{
    return esp_timer_get_time() / 1000;
}

time_t plat_time(void)
{
    return time(NULL); // the chip keeps counting through the restart from the launcher into the app
}

int64_t plat_time_ms(void)
{
    struct timeval now;
    gettimeofday(&now, NULL);
    return now.tv_sec * 1000LL + now.tv_usec / 1000;
}

void plat_set_time(time_t now)
{
    settimeofday(&(struct timeval){now, 0}, NULL);
}

void plat_delay(int ms)
{
    vTaskDelay(pdMS_TO_TICKS(ms) ?: 1);
}

uint32_t plat_buttons(void)
{
    return kit_buttons();
}

void plat_show(const uint16_t *screen)
{
    kit_show(screen, KIT_WIDTH, 0, 0, KIT_WIDTH, KIT_HEIGHT);
}

void plat_show_part(const uint16_t *screen, int x, int y, int width, int height)
{
    kit_show(screen + y * KIT_WIDTH + x, KIT_WIDTH, x, y, width, height);
}

void plat_light(int percent)
{
    static bool ready;
    if (!ready)
    {
        const ledc_timer_config_t timer = {
            .speed_mode = LEDC_LOW_SPEED_MODE, .duty_resolution = LEDC_TIMER_13_BIT, .timer_num = LEDC_TIMER_0, .freq_hz = 5000,
            .clk_cfg = LEDC_AUTO_CLK,
        };
        const ledc_channel_config_t channel = {
            .gpio_num = PIN_LIGHT, .speed_mode = LEDC_LOW_SPEED_MODE, .channel = LEDC_CHANNEL_0, .timer_sel = LEDC_TIMER_0,
        };
        ready = ledc_timer_config(&timer) == ESP_OK && ledc_channel_config(&channel) == ESP_OK;
    }
    if (ready && ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0x1FFF * percent / 100) == ESP_OK)
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}

void plat_sound(const int16_t *samples, size_t frames, int volume)
{
    if (kit_sound_start(RATE))
        kit_sound(samples, frames, volume);
    else
        plat_delay(frames * 1000 / RATE);
}

bool plat_card_space(uint64_t *total, uint64_t *free)
{
    return esp_vfs_fat_info(CARD, total, free) == ESP_OK;
}

void *plat_alloc(size_t size)
{
    return heap_caps_calloc_prefer(1, size, 2, MALLOC_CAP_SPIRAM, MALLOC_CAP_DEFAULT);
}

void plat_restart(void)
{
    kit_exit();
}
