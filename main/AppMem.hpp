#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"
#include "esp_log.h"

namespace app
{
    class AppMem
    {
    private:
        static constexpr const char *TAG{"app_mem"};

        static void monitorTask(void *arg)
        {
            while (true)
            {
                ESP_LOGI(TAG, "Internal Free Heap: %u bytes | Min Free: %u bytes",
                         heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
                         heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL));
                vTaskDelay(pdMS_TO_TICKS(5000));
            }
        }

    public:
        void init()
        {
            xTaskCreate(monitorTask, "mem_task", 2048, nullptr, 1, nullptr);
        }
    };
}