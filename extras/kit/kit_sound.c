// The MAX98357A amplifier on I2S. MIT licence, see extras/LICENCE.txt.
#include "kit.h"
#include "kit_pins.h"

#include <driver/i2s_std.h>

static i2s_chan_handle_t channel;

bool kit_sound_start(int rate)
{
#ifndef KIT_QEMU
    if (channel)
        return true;
    i2s_chan_config_t config = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO, I2S_ROLE_MASTER);
    config.dma_desc_num = 4;
    config.dma_frame_num = 256;
    config.auto_clear = true; // silence instead of the last sound again when an app falls behind
    const i2s_std_config_t format = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(rate),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {.mclk = I2S_GPIO_UNUSED, .bclk = PIN_SOUND_BCLK, .ws = PIN_SOUND_WS, .dout = PIN_SOUND_DATA, .din = I2S_GPIO_UNUSED},
    };
    if (i2s_new_channel(&config, &channel, NULL) != ESP_OK)
        return false;
    if (i2s_channel_init_std_mode(channel, &format) != ESP_OK || i2s_channel_enable(channel) != ESP_OK)
    {
        i2s_del_channel(channel);
        channel = NULL;
    }
#endif
    return channel != NULL;
}

void kit_sound(const int16_t *samples, size_t frames, int volume)
{
    int16_t out[128 * 2];
    const int gain = volume * volume * 65536 / 10000; // squared, because the ear is not linear
    while (channel && frames)
    {
        const size_t now = frames < 128 ? frames : 128;
        size_t written;
        for (size_t i = 0; i < now * 2; i++)
            out[i] = (int32_t)((int64_t)samples[i] * gain >> 16);
        if (i2s_channel_write(channel, out, now * 4, &written, 100) != ESP_OK)
            return;
        samples += now * 2;
        frames -= now;
    }
}
