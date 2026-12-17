#pragma once

#include <cstring>
#include <mutex>
#include <functional>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "sdkconfig.h"
#include "edge-impulse-sdk/classifier/ei_run_classifier.h"
#include "esp_board_init.h"

namespace app
{
    class AppAudio
    {
    private:
        static constexpr const char *TAG{"app-audio"};
        static constexpr int CRYING_IDX{0};
        static constexpr int NOISE_IDX{1};

        static constexpr int AUDIO_BUFFER_SIZE{16000};
        int16_t *m_audio_buffer{nullptr};
        int16_t *m_features{nullptr};
        int m_audio_buffer_ptr{0};
        std::mutex m_features_mutex;

        static constexpr int ACTION_TASK_BUFF_SIZE{8 * 1024};
        inline static uint8_t *m_action_task_buffer{nullptr};
        inline static StaticTask_t m_action_task_data;

        static constexpr int FEED_TASK_BUFF_SIZE{4 * 1024};
        inline static uint8_t m_feed_task_buffer[FEED_TASK_BUFF_SIZE];
        inline static StaticTask_t m_feed_task_data;

        std::function<void(bool)> m_crying_fn;
        bool m_crying;

        static void feedTask(void *arg);
        static void actionTask(void *arg);

    public:
        void init(std::function<void(bool)> f)
        {
            m_crying_fn = f;
            m_crying = false;
            m_audio_buffer = new int16_t[AUDIO_BUFFER_SIZE]();
            m_features = new int16_t[AUDIO_BUFFER_SIZE]();
            m_action_task_buffer = new uint8_t[ACTION_TASK_BUFF_SIZE];

            esp_board_init(AUDIO_HAL_16K_SAMPLES, 1, 16);
        }

        void start(void)
        {
            xTaskCreateStaticPinnedToCore(feedTask, "feed", FEED_TASK_BUFF_SIZE, this, 5, m_feed_task_buffer, &m_feed_task_data, 0);
            xTaskCreateStaticPinnedToCore(actionTask, "action", ACTION_TASK_BUFF_SIZE, this, 5, m_action_task_buffer, &m_action_task_data, 1);
        }
    };

    void AppAudio::feedTask(void *arg)
    {
        AppAudio *obj{static_cast<AppAudio *>(arg)};
        constexpr int audio_chunksize = 512;
        int feed_channel = esp_get_feed_channel();
        if (feed_channel <= 0)
        {
            feed_channel = 1;
        }
        int16_t *i2s_buff = new int16_t[audio_chunksize * feed_channel];

        while (true)
        {
            esp_err_t ret = esp_get_feed_data(false, i2s_buff, audio_chunksize * sizeof(int16_t) * feed_channel);
            if (ret != ESP_OK)
            {
                vTaskDelay(pdMS_TO_TICKS(10));
                continue;
            }

            for (int i = 0; i < audio_chunksize; ++i)
            {
                obj->m_audio_buffer_ptr %= AUDIO_BUFFER_SIZE;
                obj->m_audio_buffer[obj->m_audio_buffer_ptr++] = i2s_buff[i * feed_channel];
            }

            {
                std::lock_guard<std::mutex> guard(obj->m_features_mutex);
                for (int i = 0; i < AUDIO_BUFFER_SIZE; ++i)
                {
                    obj->m_features[i] = obj->m_audio_buffer[(obj->m_audio_buffer_ptr + i) % AUDIO_BUFFER_SIZE];
                }
            }
            vTaskDelay(pdMS_TO_TICKS(5));
        }
    }

    void AppAudio::actionTask(void *arg)
    {
        AppAudio *obj{static_cast<AppAudio *>(arg)};
        ei_impulse_result_t result = {nullptr};

        auto get_data_fn = [&obj](size_t offset, size_t length, float *out_ptr) -> int
        {
            for (size_t i = 0; i < length; ++i)
            {
                out_ptr[i] = static_cast<float>(obj->m_features[offset + i]);
            }
            return 0;
        };

        while (true)
        {
            signal_t features_signal{get_data_fn, AUDIO_BUFFER_SIZE};
            int result_idx{NOISE_IDX};

            {
                std::lock_guard<std::mutex> guard(obj->m_features_mutex);
                if (run_classifier(&features_signal, &result) == EI_IMPULSE_OK)
                {
                    for (uint16_t i = 0; i < EI_CLASSIFIER_LABEL_COUNT; ++i)
                    {
                        if (result.classification[i].value > result.classification[result_idx].value)
                        {
                            result_idx = i;
                        }
                    }
                    ESP_LOGI(TAG, "Crying: %.2f | Noise: %.2f", result.classification[CRYING_IDX].value, result.classification[NOISE_IDX].value);
                }
            }

            switch (result_idx)
            {
            case CRYING_IDX:
            {
                if (!obj->m_crying)
                {
                    obj->m_crying_fn(true);
                    obj->m_crying = true;
                }
            }
            break;
            case NOISE_IDX:
            {
                if (obj->m_crying)
                {
                    obj->m_crying_fn(false);
                    obj->m_crying = false;
                }
            }
            break;
            default:
                break;
            }

            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    }
}