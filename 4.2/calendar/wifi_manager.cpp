#include "wifi_manager.h"

#include <ESP8266WiFi.h>

#include "config.h"

void WifiManager::begin() {
    if (Config::WIFI_SSID[0] == '\0') {
        Serial.println(F("[wifi] skipped: empty SSID"));
        return;
    }

    WiFi.mode(WIFI_STA);
    WiFi.persistent(false);
    startConnection();

    const uint32_t startedMs = millis();
    while (!isConnected() &&
           static_cast<uint32_t>(millis() - startedMs) <
               Config::WIFI_CONNECT_TIMEOUT_MS) {
        delay(50);
        yield();
    }

    if (isConnected()) {
        Serial.printf("[wifi] connected ip=%s rssi=%d\n",
                      WiFi.localIP().toString().c_str(), rssi());
    } else {
        Serial.println(F("[wifi] timeout"));
    }
}

void WifiManager::tick() {
    if (isConnected() || Config::WIFI_SSID[0] == '\0') return;

    if (static_cast<uint32_t>(millis() - lastReconnectAttemptMs_) <
        Config::WIFI_RECONNECT_INTERVAL_MS) {
        return;
    }

    startConnection();
}

bool WifiManager::isConnected() const {
    return WiFi.status() == WL_CONNECTED;
}

int32_t WifiManager::rssi() const {
    return isConnected() ? WiFi.RSSI() : 0;
}

void WifiManager::startConnection() {
    lastReconnectAttemptMs_ = millis();
    Serial.printf("[wifi] connecting to %s\n", Config::WIFI_SSID);

    if (Config::WIFI_PASSWORD[0] == '\0') {
        WiFi.begin(Config::WIFI_SSID);
    } else {
        WiFi.begin(Config::WIFI_SSID, Config::WIFI_PASSWORD);
    }
}
