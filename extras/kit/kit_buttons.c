// Ten buttons to ground. MIT licence, see extras/LICENCE.txt.
#include "kit.h"
#include "kit_internal.h"
#include "kit_pins.h"

#include <driver/gpio.h>

static const struct {uint8_t pin; uint16_t button;} pins[] = {
    {PIN_UP, KIT_UP}, {PIN_DOWN, KIT_DOWN}, {PIN_LEFT, KIT_LEFT}, {PIN_RIGHT, KIT_RIGHT}, {PIN_A, KIT_A}, {PIN_B, KIT_B},
    {PIN_START, KIT_START}, {PIN_SELECT, KIT_SELECT}, {PIN_MENU, KIT_MENU}, {PIN_OPTION, KIT_OPTION},
};
#define PINS (sizeof(pins) / sizeof(pins[0]))

void kit_buttons_init(void)
{
    gpio_config_t config = {.mode = GPIO_MODE_INPUT, .pull_up_en = GPIO_PULLUP_ENABLE};
    for (size_t i = 0; i < PINS; i++)
        config.pin_bit_mask |= 1ULL << pins[i].pin;
    ESP_ERROR_CHECK(gpio_config(&config));
}

uint32_t kit_buttons(void)
{
    uint32_t held = 0;
#ifndef KIT_QEMU // nothing holds the pins up there
    for (size_t i = 0; i < PINS; i++)
        if (gpio_get_level(pins[i].pin) == 0)
            held |= pins[i].button;
#endif
    return held;
}
