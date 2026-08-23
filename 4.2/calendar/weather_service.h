#pragma once

#include "models.h"

class WeatherService {
public:
    void begin();
    void tick(bool wifiConnected);
    bool fetchNow();
    const WeatherData& data() const;

private:
    bool fetchAndParse();
    WeatherIconType mapWeatherCode(int code) const;

    WeatherData data_;
    uint32_t lastAttemptMs_ = 0;
    bool attempted_ = false;
};
