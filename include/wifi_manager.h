#pragma once
#include <string>

#include "esp_event.h"

class WiFiManager
{
public:
    void begin();
    bool isConnected();
    std::string getIPAddress();
    int getRSSI();
    void reconnect();

private:
    static void eventHandler(void *arg,
                             esp_event_base_t event_base,
                             int32_t event_id,
                             void *event_data);

    static int retryCount;
    static bool connected;
};

