#pragma once

#include <Arduino.h>

namespace Config {

// Wi-Fi. Leave WIFI_PASSWORD empty for an open network.
constexpr char WIFI_SSID[] = "iQOO 12";
constexpr char WIFI_PASSWORD[] = "31415926";
constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 15000UL;
constexpr uint32_t WIFI_RECONNECT_INTERVAL_MS = 30000UL;

// China Standard Time (UTC+8), without daylight saving time.
constexpr char NTP_SERVER_1[] = "ntp.aliyun.com";
constexpr char NTP_SERVER_2[] = "ntp1.aliyun.com";
constexpr long UTC_OFFSET_SECONDS = 8L * 3600L;
constexpr int DST_OFFSET_SECONDS = 0;
constexpr uint32_t NTP_INITIAL_WAIT_MS = 15000UL;
constexpr uint32_t NTP_RESYNC_INTERVAL_MS = 6UL * 60UL * 60UL * 1000UL;

// Weather data: QWeather real-time weather API.
constexpr char QWEATHER_API_HOST[] = "nt4t2dmyya.re.qweatherapi.com";
constexpr char QWEATHER_API_KEY[] =
    "dd715cd340be4b9eb66ca5be1f76f4b1";
// Main campus of HUST; QWeather expects longitude,latitude and supports
// up to two decimals.
constexpr char QWEATHER_LOCATION[] = "114.41,30.51";
constexpr uint32_t WEATHER_HTTP_TIMEOUT_MS = 8000UL;
constexpr uint32_t WEATHER_REFRESH_INTERVAL_MS = 10UL * 60UL * 1000UL;

// GDEY042Z98 is a three-colour panel. Its black/white differential mode does
// not refresh the red plane reliably, so keep complete three-colour updates.
constexpr bool USE_BW_PARTIAL_UPDATES = false;
constexpr uint32_t FULL_REFRESH_INTERVAL_MS = 60UL * 60UL * 1000UL;
// Some GDEY042Z98 batches do not work with the fast waveform reliably.
constexpr bool DISPLAY_USE_FAST_FULL_UPDATE = false;

} // namespace Config
