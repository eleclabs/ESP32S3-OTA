#include "wifi_manager.h"
#include "wifi_config.h"

#include <cstring>

#include "esp_log.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "nvs_flash.h"

static const char *TAG = "WiFiManager";

int WiFiManager::retryCount = 0;
bool WiFiManager::connected = false;

void WiFiManager::begin()
{
    ESP_LOGI(TAG, "Initializing WiFi...");
    esp_err_t ret = nvs_flash_init();

    if (ret == ESP_ERR_NVS_NO_FREE_PAGES ||
        ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }

    ESP_ERROR_CHECK(ret);
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(
        esp_event_handler_register(
            WIFI_EVENT,
            ESP_EVENT_ANY_ID,
            &WiFiManager::eventHandler,
            nullptr));

    ESP_ERROR_CHECK(
        esp_event_handler_register(
            IP_EVENT,
            IP_EVENT_STA_GOT_IP,
            &WiFiManager::eventHandler,
            nullptr));

    wifi_config_t wifi_config{};

    strncpy(
        reinterpret_cast<char *>(wifi_config.sta.ssid),
        WIFI_SSID,
        sizeof(wifi_config.sta.ssid));

    strncpy(
        reinterpret_cast<char *>(wifi_config.sta.password),
        WIFI_PASSWORD,
        sizeof(wifi_config.sta.password));

    wifi_config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;

    ESP_ERROR_CHECK(
        esp_wifi_set_mode(WIFI_MODE_STA));

    ESP_ERROR_CHECK(
        esp_wifi_set_config(
            WIFI_IF_STA,
            &wifi_config));

    ESP_ERROR_CHECK(
        esp_wifi_start());

    ESP_LOGI(TAG, "WiFi started");
}

void WiFiManager::eventHandler(
    void *arg,
    esp_event_base_t event_base,
    int32_t event_id,
    void *event_data)
{
    if (event_base == WIFI_EVENT)
    {
        switch (event_id)
        {
        case WIFI_EVENT_STA_START:

            ESP_LOGI(
                TAG,
                "WiFi STA started");

            esp_wifi_connect();
            break;

        case WIFI_EVENT_STA_DISCONNECTED:

            connected = false;

            retryCount++;

            ESP_LOGW(
                TAG,
                "WiFi disconnected. Retry %d/%d",
                retryCount,
                WIFI_MAX_RETRY);

            if (retryCount <= WIFI_MAX_RETRY)
            {
                esp_wifi_connect();
            }
            else
            {
                ESP_LOGE(
                    TAG,
                    "Maximum WiFi retry reached");

                retryCount = 0;
            }
            break;

        default:
            break;
        }
    }

    if (event_base == IP_EVENT &&
        event_id == IP_EVENT_STA_GOT_IP)
    {
        auto *event =
            static_cast<ip_event_got_ip_t *>(event_data);

        connected = true;
        retryCount = 0;

        ESP_LOGI(
            TAG,
            "WiFi connected");

        ESP_LOGI(
            TAG,
            "IP Address: " IPSTR,
            IP2STR(&event->ip_info.ip));

        ESP_LOGI(
            TAG,
            "Gateway: " IPSTR,
            IP2STR(&event->ip_info.gw));

        ESP_LOGI(
            TAG,
            "Netmask: " IPSTR,
            IP2STR(&event->ip_info.netmask));
    }
}

bool WiFiManager::isConnected()
{
    return connected;
}

std::string WiFiManager::getIPAddress()
{
    esp_netif_t *netif =
        esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");

    if (netif == nullptr)
    {
        return "0.0.0.0";
    }

    esp_netif_ip_info_t ip_info;

    if (esp_netif_get_ip_info(netif, &ip_info) != ESP_OK)
    {
        return "0.0.0.0";
    }

    char ip[16];

    snprintf(
        ip,
        sizeof(ip),
        IPSTR,
        IP2STR(&ip_info.ip));

    return std::string(ip);
}

int WiFiManager::getRSSI()
{
    if (!connected)
    {
        return 0;
    }

    wifi_ap_record_t ap_info{};

    if (esp_wifi_sta_get_ap_info(&ap_info) != ESP_OK)
    {
        return 0;
    }

    return ap_info.rssi;
}

void WiFiManager::reconnect()
{
    if (!connected)
    {
        ESP_LOGI(
            TAG,
            "Manual WiFi reconnect");

        retryCount = 0;

        esp_wifi_connect();
    }
}
