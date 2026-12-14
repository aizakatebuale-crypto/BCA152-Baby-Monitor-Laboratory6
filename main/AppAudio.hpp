#pragma once

#include <cstring>
#include <functional>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2s_std.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "edge-impulse-sdk/classifier/ei_run_classifier.h"

#define I2S_WS_IO       GPIO_NUM_25
#define I2S_SCK_IO      GPIO_NUM_26
#define I2S_SD_IO       GPIO_NUM_33

namespace app
{
    using CryCallback = std::function<void(bool)>;

    class AppAudio
    {
    private:
        static constexpr const char *TAG{"app_audio"};
        static constexpr int SAMPLE_RATE{16000};
        static constexpr int AUDIO_BUFFER_LEN{16000}; // 1 second @ 16 kHz

        CryCallback m_cry_callback;
        int16_t *m_audio_buffer{nullptr};
        size_t m_audio_buffer_pos{0};
        i2s_chan_handle_t m_rx_handle{nullptr};

        void initI2S()
        {
            i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
            ESP_ERROR_CHECK(i2s_new_channel(&chan_cfg, nullptr, &m_rx_handle));

            i2s_std_config_t std_cfg = {
                .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(SAMPLE_RATE),
                .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO),
                .gpio_cfg = {
                    .mclk = I2S_GPIO_UNUSED,
                    .bclk = I2S_SCK_IO,
                    .ws = I2S_WS_IO,
                    .dout = I2S_GPIO_UNUSED,
                    .din = I2S_SD_IO,
                    .invert_flags = {
                        .mclk_inv = false,
                        .bclk_inv = false,
                        .ws_inv = false,
                    },
                },
            };
            std_cfg.slot_cfg.slot_mask = I2S_STD_SLOT_LEFT;

            ESP_ERROR_CHECK(i2s_channel_init_std_mode(m_rx_handle, &std_cfg));
            ESP_ERROR_CHECK(i2s_channel_enable(m_rx_handle));
        }

        static void audioTask(void *arg)
        {
            AppAudio *obj = static_cast<AppAudio *>(arg);
            constexpr size_t CHUNK_SAMPLES = 512;
            int32_t raw_i2s[CHUNK_SAMPLES];
            size_t bytes_read = 0;

            signal_t signal;
            signal.total_length = AUDIO_BUFFER_LEN;
            signal.get_data = [obj](size_t offset, size_t length, float *out_ptr) -> int {
                return numpy::int16_to_float(obj->m_audio_buffer + offset, out_ptr, length);
            };

            ei_impulse_result_t result = {0};

            while (true)
            {
                if (i2s_channel_read(obj->m_rx_handle, raw_i2s, sizeof(raw_i2s), &bytes_read, portMAX_DELAY) == ESP_OK)
                {
                    size_t samples_read = bytes_read / sizeof(int32_t);
                    for (size_t i = 0; i < samples_read; i++)
                    {
                        // Convert 24-bit left-aligned INMP441 sample to signed 16-bit PCM
                        obj->m_audio_buffer[obj->m_audio_buffer_pos++] = static_cast<int16_t>(raw_i2s[i] >> 16);

                        if (obj->m_audio_buffer_pos >= AUDIO_BUFFER_LEN)
                        {
                            obj->m_audio_buffer_pos = 0;
                            EI_IMPULSE_ERROR res = run_classifier(&signal, &result, false);
                            if (res == EI_IMPULSE_OK)
                            {
                                bool crying = false;
                                for (size_t ix = 0; ix < EI_CLASSIFIER_LABEL_COUNT; ix++)
                                {
                                    if (strcmp(result.classification[ix].label, "crying") == 0 &&
                                        result.classification[ix].value > 0.75f)
                                    {
                                        crying = true;
                                    }
                                }
                                if (obj->m_cry_callback)
                                {
                                    obj->m_cry_callback(crying);
                                }
                            }
                        }
                    }
                }
            }
        }

    public:
        void init(CryCallback cb)
        {
            m_cry_callback = cb;
            m_audio_buffer = static_cast<int16_t *>(heap_caps_malloc(AUDIO_BUFFER_LEN * sizeof(int16_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
            configASSERT(m_audio_buffer != nullptr);

            initI2S();
            xTaskCreatePinnedToCore(audioTask, "audio_task", 6144, this, 5, nullptr, 1);
            ESP_LOGI(TAG, "INMP441 I2S audio & Edge Impulse classifier started");
        }
    };
}