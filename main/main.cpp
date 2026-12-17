#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_event.h"
#include <esp_rmaker_common_events.h>
#include "AppAudio.hpp"
#include "AppDriver.hpp"
#include "AppRmaker.hpp"
#include "AppMem.hpp"

namespace
{
    app::AppAudio app_audio;
    app::AppDriver app_driver;
    app::AppRmaker app_rmaker;
    app::AppMem app_mem;
    volatile bool mqtt_connected = false;
}

extern "C" void app_main()
{
    app_mem.print();
    app_driver.init();
    app_rmaker.init();

    esp_event_handler_register(RMAKER_COMMON_EVENT, RMAKER_MQTT_EVENT_CONNECTED,
        [](void *, esp_event_base_t, int32_t, void *) {
            mqtt_connected = true;
        }, nullptr);

    app_mem.print();
    app_rmaker.start();
    app_driver.start();

    while (!mqtt_connected)
    {
        vTaskDelay(pdMS_TO_TICKS(500));
    }

    app_audio.init([](bool crying) { app_rmaker.update(crying); });
    app_audio.start();

    app_mem.monitor();
}