#include "weather_service.h"

#include <ESP8266HTTPClient.h>
#include <ESP8266WiFi.h>
#include <WiFiClientSecureBearSSL.h>
#include <ArduinoJson.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "gzip_decoder.h"

void WeatherService::begin() {
    data_ = {};
    attempted_ = false;
    lastAttemptMs_ = 0;
}

void WeatherService::tick(bool wifiConnected) {
    if (!wifiConnected) return;

    if (!attempted_ ||
        static_cast<uint32_t>(millis() - lastAttemptMs_) >=
            Config::WEATHER_REFRESH_INTERVAL_MS) {
        fetchNow();
    }
}

bool WeatherService::fetchNow() {
    attempted_ = true;
    lastAttemptMs_ = millis();

    if (WiFi.status() != WL_CONNECTED) {
        Serial.println(F("[weather] skipped: wifi offline"));
        return false;
    }

    const bool success = fetchAndParse();
    if (!success) Serial.println(F("[weather] request failed; keeping old value"));
    return success;
}

const WeatherData& WeatherService::data() const {
    return data_;
}

bool WeatherService::fetchAndParse() {
    IPAddress resolved;
    if (WiFi.hostByName(Config::QWEATHER_API_HOST, resolved) != 1) {
        Serial.printf("[weather] DNS failed host=%s\n", Config::QWEATHER_API_HOST);
        return false;
    }
    Serial.printf("[weather] DNS %s=%s\n",
                  Config::QWEATHER_API_HOST,
                  resolved.toString().c_str());

    char url[384];
    const int written = snprintf(
        url,
        sizeof(url),
        "https://%s/v7/weather/now?location=%s&lang=zh",
        Config::QWEATHER_API_HOST,
        Config::QWEATHER_LOCATION);

    if (written < 0 || written >= static_cast<int>(sizeof(url))) {
        Serial.println(F("[weather] URL too long"));
        return false;
    }

    BearSSL::WiFiClientSecure client;
    // Keep the TLS record buffers small enough for the ESP8266 heap.
    client.setBufferSizes(1024, 512);
    // Engineering trade-off: this public, non-sensitive GET skips CA validation.
    // Product builds should replace this with certificate validation.
    client.setInsecure();

    HTTPClient http;
    http.setTimeout(Config::WEATHER_HTTP_TIMEOUT_MS);
    if (!http.begin(client, url)) {
        Serial.println(F("[weather] begin failed"));
        return false;
    }

    http.addHeader("X-QW-Api-Key", Config::QWEATHER_API_KEY);
    // Avoid a gzip response because this small client does not decompress it.
    http.addHeader("Accept-Encoding", "identity");

    const int httpCode = http.GET();
    if (httpCode != HTTP_CODE_OK) {
        char sslError[96] = {0};
        const int sslCode = client.getLastSSLError(sslError, sizeof(sslError));
        Serial.printf("[weather] HTTP code=%d ssl=%d %s heap=%u\n",
                      httpCode,
                      sslCode,
                      sslError[0] == '\0' ? "none" : sslError,
                      ESP.getFreeHeap());
        http.end();
        return false;
    }

    // getStream() exposes the raw socket and may include HTTP chunk framing.
    // getString() lets ESP8266HTTPClient remove that framing first.
    const String& compressedPayload = http.getString();
    String payload;
    if (!decodeGzipPayload(compressedPayload, payload)) {
        Serial.printf("[weather] gzip decode failed bytes=%u\n",
                      static_cast<unsigned>(compressedPayload.length()));
        http.end();
        return false;
    }
    DynamicJsonDocument doc(1536);
    const DeserializationError error = deserializeJson(doc, payload);
    if (error) {
        Serial.printf("[weather] JSON parse failed: %s bytes=%u\n",
                      error.c_str(),
                      static_cast<unsigned>(payload.length()));
        http.end();
        return false;
    }

    const char* apiCode = doc["code"] | "";
    if (strcmp(apiCode, "200") != 0) {
        Serial.printf("[weather] QWeather code=%s\n", apiCode);
        http.end();
        return false;
    }

    JsonObject current = doc["now"];
    const char* temperatureText = current["temp"] | "";
    const char* iconText = current["icon"] | "";
    if (temperatureText[0] == '\0' || iconText[0] == '\0') {
        Serial.println(F("[weather] missing QWeather fields"));
        http.end();
        return false;
    }

    const float temperature = static_cast<float>(atof(temperatureText));
    const int weatherCode = atoi(iconText);
    if (isnan(temperature) || weatherCode < 0) {
        Serial.println(F("[weather] invalid QWeather fields"));
        http.end();
        return false;
    }

    WeatherData next;
    next.valid = true;
    next.temperatureC = temperature;
    next.weatherCode = weatherCode;
    next.isDay = weatherCode >= 100 && weatherCode < 200;
    next.icon = mapWeatherCode(weatherCode);
    next.lastSuccessMillis = millis();
    data_ = next;

    Serial.printf("[weather] QWeather 200 temp=%.1f icon=%d\n",
                  data_.temperatureC, data_.weatherCode);
    http.end();
    return true;
}

WeatherIconType WeatherService::mapWeatherCode(int code) const {
    switch (code) {
        case 100:
        case 150:
            return WeatherIconType::Clear;
        case 101:
        case 102:
        case 151:
        case 152:
            return WeatherIconType::PartlyCloudy;
        case 103:
        case 104:
        case 153:
        case 154:
            return WeatherIconType::Cloudy;
        case 500:
        case 501:
        case 509:
        case 510:
        case 514:
        case 515:
            return WeatherIconType::Fog;
        case 300:
        case 301:
        case 305:
        case 306:
        case 307:
        case 308:
        case 309:
        case 310:
        case 311:
        case 312:
        case 313:
        case 314:
        case 315:
        case 316:
        case 317:
        case 318:
        case 350:
        case 351:
        case 399:
            return WeatherIconType::Rain;
        case 400:
        case 401:
        case 402:
        case 403:
        case 404:
        case 405:
        case 406:
        case 407:
        case 408:
        case 409:
        case 410:
        case 456:
        case 457:
        case 499:
            return WeatherIconType::Snow;
        case 302:
        case 303:
        case 304:
            return WeatherIconType::Thunderstorm;
        default:
            if (code >= 500 && code <= 513) return WeatherIconType::Fog;
            if (code >= 300 && code <= 399) return WeatherIconType::Rain;
            if (code >= 400 && code <= 499) return WeatherIconType::Snow;
            return WeatherIconType::Unknown;
    }
}
