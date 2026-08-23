#include <Arduino.h>
#include <GxEPD2_3C.h>
#include <Fonts/FreeMonoBold9pt7b.h>

#include "GxEPD2_display_selection.h"
#include "calendar_math.h"
#include "config.h"
#include "models.h"
#include "time_service.h"
#include "ui_renderer.h"
#include "weather_service.h"
#include "wifi_manager.h"

WifiManager wifiManager;
TimeService timeService;
WeatherService weatherService;
UiRenderer uiRenderer;

uint64_t lastRenderedMinuteKey = UINT64_MAX;
uint32_t lastRenderedDayKey = UINT32_MAX;
uint32_t lastRenderedWeatherMillis = 0;
uint32_t lastFullRefreshMillis = 0;
bool hasRenderedFrame = false;
bool lastTimeSynced = false;
bool lastWifiConnected = false;

uint32_t dayKey(const TimeSnapshot& snapshot) {
    if (!snapshot.valid) return UINT32_MAX;
    return static_cast<uint32_t>(snapshot.year * 10000L +
                                 snapshot.month * 100L + snapshot.day);
}

UiModel buildUiModel() {
    UiModel model;
    model.wifiConnected = wifiManager.isConnected();
    model.timeSynced = timeService.getSnapshot(model.now);
    if (model.timeSynced) {
        model.calendar = CalendarMath::buildMonth(model.now.year,
                                                  model.now.month);
    }
    model.weather = weatherService.data();
    return model;
}

void renderFrame(const UiModel& model) {
    const uint32_t updateStartMs = millis();
    display.setFullWindow();
    display.firstPage();
    do {
        display.fillScreen(GxEPD_WHITE);
        uiRenderer.draw(display, model);
    } while (display.nextPage());

    if (model.now.valid) {
        lastRenderedMinuteKey = minuteKey(model.now);
        lastRenderedDayKey = dayKey(model.now);
    }
    lastRenderedWeatherMillis = model.weather.lastSuccessMillis;
    lastFullRefreshMillis = millis();
    hasRenderedFrame = true;
    Serial.printf("[ui] rendered minute=%02d:%02d update_ms=%lu heap=%u\n",
                  model.now.valid ? model.now.hour : 0,
                  model.now.valid ? model.now.minute : 0,
                  static_cast<unsigned long>(millis() - updateStartMs),
                  ESP.getFreeHeap());
}

void renderRightPanelBW(const UiModel& model) {
    const uint32_t updateStartMs = millis();
    // x must be byte-aligned. This covers the complete right panel while
    // leaving the separator and red calendar area untouched.
    display.setPartialWindow(296, 0, 104, 300);
    display.firstPage();
    do {
        display.fillScreen(GxEPD_WHITE);
        uiRenderer.drawRightPanel(display, model);
    } while (display.nextPageBW());
    display.setFullWindow();

    if (model.now.valid) {
        lastRenderedMinuteKey = minuteKey(model.now);
    }
    lastRenderedWeatherMillis = model.weather.lastSuccessMillis;
    Serial.printf("[ui] partial right update_ms=%lu heap=%u\n",
                  static_cast<unsigned long>(millis() - updateStartMs),
                  ESP.getFreeHeap());
}

void renderStartupStatus(const char* line1, const char* line2) {
    display.setFullWindow();
    display.firstPage();
    do {
        display.fillScreen(GxEPD_WHITE);
        display.setFont(&FreeMonoBold9pt7b);
        display.setTextColor(GxEPD_BLACK);

        int16_t tbx, tby;
        uint16_t tbw, tbh;
        display.getTextBounds(line1, 0, 0, &tbx, &tby, &tbw, &tbh);
        display.setCursor((display.width() - tbw) / 2 - tbx,
                          130 - tby);
        display.print(line1);

        display.getTextBounds(line2, 0, 0, &tbx, &tby, &tbw, &tbh);
        display.setCursor((display.width() - tbw) / 2 - tbx,
                          165 - tby);
        display.print(line2);
    } while (display.nextPage());
}

void setup() {
    Serial.begin(115200);
    delay(20);

    display.init(115200, true, 2, false);
    display.setRotation(0);
    display.epd2.selectFastFullUpdate(Config::DISPLAY_USE_FAST_FULL_UPDATE);
    Serial.printf("[boot] display=%d x %d\n", display.width(), display.height());
    Serial.printf("[boot] display fast full update=%s busy_gpio=5\n",
                  Config::DISPLAY_USE_FAST_FULL_UPDATE ? "on" : "off");

    renderStartupStatus("Calendar", "Booting");
    wifiManager.begin();

    if (wifiManager.isConnected()) {
        renderStartupStatus("Calendar", "Syncing time");
        timeService.begin();
        const uint32_t waitStart = millis();
        while (!timeService.isSynced() &&
               static_cast<uint32_t>(millis() - waitStart) <
                   Config::NTP_INITIAL_WAIT_MS) {
            timeService.tick(true);
            delay(50);
            yield();
        }
    }

    weatherService.begin();
    if (wifiManager.isConnected()) {
        weatherService.fetchNow();
    }

    const UiModel initialModel = buildUiModel();
    renderFrame(initialModel);
    lastTimeSynced = initialModel.timeSynced;
    lastWifiConnected = initialModel.wifiConnected;
}

void loop() {
    wifiManager.tick();
    const bool wifiConnected = wifiManager.isConnected();
    if (wifiConnected && !lastWifiConnected) {
        if (!timeService.isSynced()) {
            timeService.begin();
        }
        weatherService.fetchNow();
    }
    timeService.tick(wifiConnected);
    weatherService.tick(wifiConnected);

    const UiModel model = buildUiModel();
    const bool becameSynced = model.timeSynced && !lastTimeSynced;
    const bool minuteChanged = model.now.valid &&
                               minuteKey(model.now) != lastRenderedMinuteKey;
    const bool weatherChanged =
        model.weather.lastSuccessMillis != lastRenderedWeatherMillis;
    const bool dayChanged = model.now.valid &&
                            dayKey(model.now) != lastRenderedDayKey;
    const bool periodicFullRefresh =
        hasRenderedFrame &&
        static_cast<uint32_t>(millis() - lastFullRefreshMillis) >=
            Config::FULL_REFRESH_INTERVAL_MS;
    const bool wifiChanged = model.wifiConnected != lastWifiConnected;
    const bool syncStateChanged = model.timeSynced != lastTimeSynced;

    if (!hasRenderedFrame ||
        becameSynced || dayChanged || periodicFullRefresh || wifiChanged ||
        syncStateChanged || minuteChanged || weatherChanged) {
        const bool fullRefresh =
            !hasRenderedFrame || becameSynced || dayChanged ||
            periodicFullRefresh || wifiChanged || syncStateChanged ||
            !Config::USE_BW_PARTIAL_UPDATES;
        if (fullRefresh) {
            renderFrame(model);
        } else {
            renderRightPanelBW(model);
        }
    }

    lastTimeSynced = model.timeSynced;
    lastWifiConnected = wifiConnected;
    delay(20);
    yield();
}
