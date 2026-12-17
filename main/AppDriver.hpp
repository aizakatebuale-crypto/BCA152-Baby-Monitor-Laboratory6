#pragma once
#include <cstdint>
#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "esp_wifi.h"
#include <network_provisioning/manager.h>
#include <network_provisioning/scheme_softap.h>
#include <esp_rmaker_user_mapping.h>

namespace app
{
    class AppDriver
    {
    private:
        static constexpr const char *TAG{"app-driver"};
        static inline bool s_provisioning{false};

        static void event_handler(void *arg, esp_event_base_t event_base,
                                  int32_t event_id, void *event_data)
        {
            if (event_base == NETWORK_PROV_EVENT)
            {
                switch (event_id)
                {
                case NETWORK_PROV_START:
                    ESP_LOGI(TAG, "Provisioning started");
                    break;
                case NETWORK_PROV_WIFI_CRED_RECV:
                {
                    auto *wifi_sta_cfg = static_cast<wifi_sta_config_t *>(event_data);
                    ESP_LOGI(TAG, "Received Wi-Fi credentials -> SSID: %s",
                             reinterpret_cast<const char *>(wifi_sta_cfg->ssid));
                    break;
                }
                case NETWORK_PROV_WIFI_CRED_FAIL:
                {
                    auto *reason = static_cast<network_prov_wifi_sta_fail_reason_t *>(event_data);
                    ESP_LOGE(TAG, "Provisioning failed! Reason: %s",
                             (*reason == NETWORK_PROV_WIFI_STA_AUTH_ERROR)
                                 ? "Wrong Wi-Fi password"
                                 : "Wi-Fi AP not found (must be 2.4 GHz)");
                    break;
                }
                case NETWORK_PROV_WIFI_CRED_SUCCESS:
                    ESP_LOGI(TAG, "Provisioning successful! Wi-Fi connected.");
                    break;
                case NETWORK_PROV_END:
                    ESP_LOGI(TAG, "Provisioning ended, stopping SoftAP...");
                    s_provisioning = false;
                    network_prov_mgr_deinit();
                    break;
                default:
                    break;
                }
            }
            else if (event_base == WIFI_EVENT)
            {
                if (event_id == WIFI_EVENT_STA_START && !s_provisioning)
                {
                    esp_wifi_connect();
                }
                else if (event_id == WIFI_EVENT_STA_DISCONNECTED && !s_provisioning)
                {
                    ESP_LOGW(TAG, "Wi-Fi disconnected, retrying...");
                    esp_wifi_connect();
                }
            }
            else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP)
            {
                auto *event = static_cast<ip_event_got_ip_t *>(event_data);
                ESP_LOGI(TAG, "Connected! Got IP: " IPSTR, IP2STR(&event->ip_info.ip));
            }
        }

    public:
        void init()
        {
            esp_err_t err = nvs_flash_init();
            if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND)
            {
                ESP_ERROR_CHECK(nvs_flash_erase());
                err = nvs_flash_init();
            }
            ESP_ERROR_CHECK(err);
            ESP_ERROR_CHECK(esp_netif_init());
            ESP_ERROR_CHECK(esp_event_loop_create_default());

            ESP_ERROR_CHECK(esp_event_handler_register(NETWORK_PROV_EVENT, ESP_EVENT_ANY_ID, &event_handler, nullptr));
            ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &event_handler, nullptr));
            ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &event_handler, nullptr));

            esp_netif_create_default_wifi_sta();
            esp_netif_create_default_wifi_ap();
            wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
            ESP_ERROR_CHECK(esp_wifi_init(&cfg));
        }

        void start()
        {
            esp_log_level_set("protocomm_httpd", ESP_LOG_DEBUG);
            esp_log_level_set("protocomm", ESP_LOG_DEBUG);
            esp_log_level_set("network_prov_mgr", ESP_LOG_DEBUG);
            esp_log_level_set("esp_rmaker_user_mapping", ESP_LOG_DEBUG);
            esp_log_level_set("httpd_uri", ESP_LOG_DEBUG);
            esp_log_level_set("httpd_txrx", ESP_LOG_DEBUG);
            esp_log_level_set("esp_rmaker_core", ESP_LOG_DEBUG);
            esp_log_level_set("esp_rmaker_node", ESP_LOG_DEBUG);

            network_prov_mgr_config_t config = {
                .scheme = network_prov_scheme_softap,
                .scheme_event_handler = NETWORK_PROV_EVENT_HANDLER_NONE,
                .app_event_handler = NETWORK_PROV_EVENT_HANDLER_NONE,
            };
            ESP_ERROR_CHECK(network_prov_mgr_init(config));

            bool provisioned = false;
            ESP_ERROR_CHECK(network_prov_mgr_is_wifi_provisioned(&provisioned));
            if (!provisioned)
            {
                s_provisioning = true;
                ESP_LOGI(TAG, "Starting SoftAP provisioning...");
                ESP_ERROR_CHECK(esp_rmaker_user_mapping_endpoint_create());
                ESP_ERROR_CHECK(network_prov_mgr_start_provisioning(NETWORK_PROV_SECURITY_1, nullptr, "PROV_BABY", nullptr));
                ESP_ERROR_CHECK(esp_rmaker_user_mapping_endpoint_register());
                ESP_LOGI(TAG, "==========================================");
                ESP_LOGI(TAG, "Connect phone to Wi-Fi: PROV_BABY");
                ESP_LOGI(TAG, "==========================================");
            }
            else
            {
                s_provisioning = false;
                ESP_LOGI(TAG, "Already provisioned, starting Wi-Fi STA...");
                network_prov_mgr_deinit();
                ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
                ESP_ERROR_CHECK(esp_wifi_start());
            }
        }
    };
}