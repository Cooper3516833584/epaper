#pragma once

#include <Arduino.h>
#include <time.h>

enum class WeatherIconType : uint8_t {
    Unknown,
    Clear,
    PartlyCloudy,
    Cloudy,
    Fog,
    Rain,
    Snow,
    Thunderstorm
};

struct TimeSnapshot {
    bool valid = false;
    int year = 0;
    int month = 0;
    int day = 0;
    int hour = 0;
    int minute = 0;
    int weekday = 0;
    time_t epoch = 0;
};

struct WeatherData {
    bool valid = false;
    float temperatureC = 0.0f;
    int weatherCode = -1;
    bool isDay = true;
    WeatherIconType icon = WeatherIconType::Unknown;
    uint32_t lastSuccessMillis = 0;
};

struct CalendarMonth {
    int year = 0;
    int month = 0;
    int firstWeekday = 0;
    int days = 0;
};

struct UiModel {
    TimeSnapshot now;
    CalendarMonth calendar;
    WeatherData weather;
    bool wifiConnected = false;
    bool timeSynced = false;
};
