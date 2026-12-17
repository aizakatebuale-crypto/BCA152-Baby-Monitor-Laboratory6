#pragma once
#include <cstdint>
#include "driver/i2s_std.h"
#include "esp_err.h"

#define AUDIO_HAL_16K_SAMPLES 16000

// Standard ESP32 I2S Mic pins (ilisi kung lahi ang imong wiring)
#define I2S_MIC_BCK_PIN  GPIO_NUM_26
#define I2S_MIC_WS_PIN   GPIO_NUM_25
#define I2S_MIC_DATA_PIN GPIO_NUM_33

inline i2s_chan_handle_t rx_chan = nullptr;

inline esp_err_t esp_board_init(uint32_t sample_rate, int channel_format, int bits_per_sample)
{
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    ESP_ERROR_CHECK(i2s_new_channel(&chan_cfg, nullptr, &rx_chan));

    i2s_std_config_t std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(sample_rate),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = I2S_MIC_BCK_PIN,
            .ws   = I2S_MIC_WS_PIN,
            .dout = I2S_GPIO_UNUSED,
            .din  = I2S_MIC_DATA_PIN,
            .invert_flags = {
                .mclk_inv = false,
                .bclk_inv = false,
                .ws_inv   = false,
            },
        },
    };
    ESP_ERROR_CHECK(i2s_channel_init_std_mode(rx_chan, &std_cfg));
    ESP_ERROR_CHECK(i2s_channel_enable(rx_chan));
    return ESP_OK;
}

inline int esp_get_feed_channel(void)
{
    return 1;
}

inline esp_err_t esp_get_feed_data(bool is_get_raw_channel, int16_t *buffer, int buffer_len)
{
    size_t bytes_read = 0;
    return i2s_channel_read(rx_chan, buffer, buffer_len, &bytes_read, portMAX_DELAY);
}