#include "rg_linkserial.h"

#include <driver/uart.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>

// On the wire: A5, length, the packet, sum of the packet's bytes. A bad sum drops the packet.
#define PORT UART_NUM_1

static link_t *attached;
static uint8_t frame[LINK_MAX_PACKET + 1];
static int have = -2, want; // -2 looking for A5, -1 length next, then bytes in frame

bool link_serial_start(uint32_t nonce)
{
    const uart_config_t config = {.baud_rate = 921600, .data_bits = UART_DATA_8_BITS, .stop_bits = UART_STOP_BITS_1};
    return uart_driver_install(PORT, 4096, 4096, 0, NULL, 0) == ESP_OK && uart_param_config(PORT, &config) == ESP_OK;
}

bool link_serial_connected(void) { return true; }

static bool take(link_t *l, uint8_t b)
{
    if (have == -2)
        have = b == 0xA5 ? -1 : -2;
    else if (have == -1)
        want = b, have = b >= 1 && b <= LINK_MAX_PACKET ? 0 : -2;
    else
    {
        frame[have++] = b;
        if (have == want + 1)
        {
            uint8_t sum = 0;
            for (int i = 0; i < want; i++)
                sum += frame[i];
            have = -2;
            if (sum == b)
            {
                link_receive(l, frame, want);
                return true;
            }
        }
    }
    return false;
}

void link_serial_deliver(link_t *l)
{
    uint8_t b[64];
    int n;
    while ((n = uart_read_bytes(PORT, b, sizeof(b), 0)) > 0)
        for (int i = 0; i < n; i++)
            take(l, b[i]);
}

static void serial_send(void *ctx, const void *data, int len)
{
    uint8_t b[LINK_MAX_PACKET + 3] = {0xA5, len};
    for (int i = 0; i < len; i++)
        b[2 + i] = ((const uint8_t *)data)[i], b[2 + len] += b[2 + i];
    uart_write_bytes(PORT, b, len + 3);
}

static uint32_t serial_now(void *ctx) { return (uint32_t)esp_timer_get_time(); }

static void serial_wait(void *ctx, uint32_t us)
{
    TickType_t ticks = pdMS_TO_TICKS(us / 1000);
    uint8_t b;
    while (attached && uart_read_bytes(PORT, &b, 1, ticks ? ticks : 1) == 1)
        if (take(attached, b))
            break;
}

void link_serial_attach(link_t *l) { attached = l; }

link_io_t link_serial_io(void)
{
    return (link_io_t){.send = serial_send, .now_us = serial_now, .wait = serial_wait};
}
