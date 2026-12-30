// The ST7789 screen, through ESP-IDF's own driver. MIT licence, see extras/LICENCE.txt.
#include "kit.h"
#include "kit_font.h"
#include "kit_internal.h"
#include "kit_pins.h"

#include <driver/gpio.h>
#include <driver/spi_master.h>
#include <esp_heap_caps.h>
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_panel_vendor.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#define STRIP_LINES 16

static esp_lcd_panel_handle_t panel;
static uint16_t *strips[2];
static SemaphoreHandle_t strips_free;

static bool strip_sent(esp_lcd_panel_io_handle_t io, esp_lcd_panel_io_event_data_t *data, void *arg)
{
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR(strips_free, &woken);
    return woken == pdTRUE;
}

void kit_screen_init(void)
{
#ifndef KIT_QEMU
    // Panel voltages and colour curves: ESP-IDF's spi_master/lcd example (public domain / CC0), for this controller
    static const struct {uint8_t command, length, data[14];} settings[] = {
        {0xB2, 5, {0x0C, 0x0C, 0x00, 0x33, 0x33}}, {0xB7, 1, {0x45}}, {0xBB, 1, {0x2B}}, {0xC0, 1, {0x2C}},
        {0xC2, 2, {0x01, 0xFF}}, {0xC3, 1, {0x11}}, {0xC4, 1, {0x20}}, {0xC6, 1, {0x0F}}, {0xD0, 2, {0xA4, 0xA1}},
        {0xE0, 14, {0xD0, 0x00, 0x05, 0x0E, 0x15, 0x0D, 0x37, 0x43, 0x47, 0x09, 0x15, 0x12, 0x16, 0x19}},
        {0xE1, 14, {0xD0, 0x00, 0x05, 0x0D, 0x0C, 0x06, 0x2D, 0x44, 0x40, 0x0E, 0x1C, 0x18, 0x16, 0x19}},
    };
    const spi_bus_config_t bus = {
        .mosi_io_num = PIN_LCD_DATA, .miso_io_num = -1, .sclk_io_num = PIN_LCD_CLOCK, .quadwp_io_num = -1,
        .quadhd_io_num = -1, .max_transfer_sz = KIT_WIDTH * STRIP_LINES * 2,
    };
    const esp_lcd_panel_io_spi_config_t io_config = {
        .cs_gpio_num = PIN_LCD_CS, .dc_gpio_num = PIN_LCD_DC, .pclk_hz = 40 * 1000 * 1000, .trans_queue_depth = 4,
        .on_color_trans_done = strip_sent, .lcd_cmd_bits = 8, .lcd_param_bits = 8,
    };
    const esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = PIN_LCD_RESET, .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB, .bits_per_pixel = 16,
    };
    esp_lcd_panel_io_handle_t io;

    strips_free = xSemaphoreCreateCounting(2, 2);
    for (int i = 0; i < 2; i++)
        strips[i] = heap_caps_malloc(KIT_WIDTH * STRIP_LINES * 2, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    ESP_ERROR_CHECK(strips_free && strips[0] && strips[1] ? ESP_OK : ESP_ERR_NO_MEM);
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO));
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST, &io_config, &io));
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io, &panel_config, &panel));
    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel));
    for (size_t i = 0; i < sizeof(settings) / sizeof(settings[0]); i++)
        ESP_ERROR_CHECK(esp_lcd_panel_io_tx_param(io, settings[i].command, settings[i].data, settings[i].length));
    ESP_ERROR_CHECK(esp_lcd_panel_swap_xy(panel, true)); // lying down, as the kit holds it
    ESP_ERROR_CHECK(esp_lcd_panel_mirror(panel, true, false));

    static const uint16_t black[KIT_WIDTH];
    for (int y = 0; y < KIT_HEIGHT; y++)
        kit_show(black, KIT_WIDTH, 0, y, KIT_WIDTH, 1);
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel, true));
    gpio_reset_pin(PIN_LCD_LIGHT);
    gpio_set_direction(PIN_LCD_LIGHT, GPIO_MODE_OUTPUT);
    gpio_set_level(PIN_LCD_LIGHT, 1);
#endif
}

void kit_show(const uint16_t *pixels, int stride, int x, int y, int width, int height)
{
    static int next;
    if (!panel || width < 1 || x < 0 || y < 0 || x + width > KIT_WIDTH || y + height > KIT_HEIGHT)
        return;
    for (int done = 0; done < height;)
    {
        const int lines = height - done < STRIP_LINES ? height - done : STRIP_LINES;
        xSemaphoreTake(strips_free, portMAX_DELAY);
        uint16_t *out = strips[next];
        next ^= 1;
        for (int line = 0; line < lines; line++)
        {
            const uint16_t *in = pixels + (done + line) * stride;
            for (int i = 0; i < width; i++)
                *out++ = in[i] << 8 | in[i] >> 8; // the screen wants the high byte first
        }
        esp_lcd_panel_draw_bitmap(panel, x, y + done, x + width, y + done + lines, strips[next ^ 1]);
        done += lines;
    }
}

void kit_fill(uint16_t *screen, int x, int y, int width, int height, uint16_t color)
{
    for (int row = y < 0 ? 0 : y; row < y + height && row < KIT_HEIGHT; row++)
        for (int col = x < 0 ? 0 : x; col < x + width && col < KIT_WIDTH; col++)
            screen[row * KIT_WIDTH + col] = color;
}

int kit_text(uint16_t *screen, int x, int y, int scale, uint16_t color, const char *text)
{
    for (; *text; text++, x += 6 * scale)
    {
        const uint8_t *rows = kit_font[*text >= 32 && *text < 127 ? *text - 32 : '?' - 32];
        for (int row = 0; row < 7; row++)
            for (int col = 0; col < 5; col++)
                if (rows[row] >> (4 - col) & 1)
                    kit_fill(screen, x + col * scale, y + row * scale, scale, scale, color);
    }
    return x;
}
