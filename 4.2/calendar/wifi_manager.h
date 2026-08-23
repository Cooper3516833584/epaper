#pragma once

#include <Arduino.h>

class WifiManager {
public:
    void begin();
    void tick();
    bool isConnected() const;
    int32_t rssi() const;

private:
    void startConnection();

    uint32_t lastReconnectAttemptMs_ = 0;
};
