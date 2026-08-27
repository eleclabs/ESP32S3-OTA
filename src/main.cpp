#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"

#include "wifi_manager.h"

static const char *TAG = "MAIN";

extern "C" void app_main()
{
    ESP_LOGI(TAG, "==============================");
    ESP_LOGI(TAG, "ESP32-S3 OTA Project");
    ESP_LOGI(TAG, "M2 - WiFi Manager");
    ESP_LOGI(TAG, "==============================");

    WiFiManager wifi;

    wifi.begin();

    while (true)
    {
        if (wifi.isConnected())
        {
            ESP_LOGI(
                TAG,
                "WiFi OK | IP: %s | RSSI: %d dBm",
                wifi.getIPAddress().c_str(),
                wifi.getRSSI());
        }
        else
        {
            ESP_LOGW(
                TAG,
                "WiFi not connected");
        }

        vTaskDelay(
            pdMS_TO_TICKS(5000));
    }
}