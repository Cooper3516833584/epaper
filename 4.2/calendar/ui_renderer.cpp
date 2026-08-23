#include "ui_renderer.h"

#include <GxEPD2_3C.h>
#include <Fonts/FreeMonoBold9pt7b.h>
#include <Fonts/FreeMonoBold12pt7b.h>
#include <Fonts/FreeMonoBold18pt7b.h>
#include <Fonts/FreeMono18pt7b.h>
#include <math.h>

#include "calendar_math.h"
#include "weather_icons.h"

namespace {
constexpr int16_t SCREEN_W = 400;
constexpr int16_t SCREEN_H = 300;
constexpr int16_t SPLIT_X = 294;
constexpr int16_t LEFT_X = 10;
constexpr int16_t LEFT_RIGHT = 283;
constexpr int16_t RIGHT_X = 302;
constexpr int16_t RIGHT_RIGHT = 394;
constexpr int16_t HEADER_DATE_BASELINE_Y = 35;
constexpr int16_t WEEK_HEADER_BASELINE_Y = 67;
constexpr int16_t GRID_TOP = 78;
constexpr int16_t GRID_BOTTOM = 294;
constexpr int16_t GRID_COL_W = 39;
constexpr int16_t GRID_ROW_H = 36;

const char* const WEEKDAY_NAMES[] = {
    "Sunday", "Monday", "Tuesday", "Wednesday",
    "Thursday", "Friday", "Saturday"
};
const char* const WEEKDAY_HEADERS[] = {
    "Su", "Mo", "Tu", "We", "Th", "Fr", "Sa"
};

} // namespace

void UiRenderer::draw(Adafruit_GFX& gfx, const UiModel& model) {
    gfx.setTextWrap(false);
    gfx.setTextColor(GxEPD_BLACK);
    drawHeader(gfx, model);
    drawCalendar(gfx, model);
    drawRightPanel(gfx, model);
}

void UiRenderer::drawCenteredText(Adafruit_GFX& gfx, const char* text,
                                  int16_t boxX, int16_t boxY, int16_t boxW,
                                  int16_t boxH, const GFXfont* font,
                                  uint16_t color) {
    gfx.setFont(font);
    gfx.setTextColor(color);
    int16_t tbx, tby;
    uint16_t tbw, tbh;
    gfx.getTextBounds(text, 0, 0, &tbx, &tby, &tbw, &tbh);
    const int16_t x = boxX + (boxW - static_cast<int16_t>(tbw)) / 2 - tbx;
    const int16_t y = boxY + (boxH - static_cast<int16_t>(tbh)) / 2 - tby;
    gfx.setCursor(x, y);
    gfx.print(text);
}

void UiRenderer::drawTopLeftText(Adafruit_GFX& gfx, const char* text,
                                 int16_t x, int16_t topY,
                                 const GFXfont* font, uint16_t color) {
    gfx.setFont(font);
    gfx.setTextColor(color);
    int16_t tbx, tby;
    uint16_t tbw, tbh;
    gfx.getTextBounds(text, 0, 0, &tbx, &tby, &tbw, &tbh);
    gfx.setCursor(x - tbx, topY - tby);
    gfx.print(text);
}

void UiRenderer::drawHeader(Adafruit_GFX& gfx, const UiModel& model) {
    char dateText[16];
    if (model.now.valid) {
        snprintf(dateText, sizeof(dateText), "%04d.%02d.%02d",
                 model.now.year, model.now.month, model.now.day);
    } else {
        strncpy(dateText, "--.--.--", sizeof(dateText));
        dateText[sizeof(dateText) - 1] = '\0';
    }

    drawTopLeftText(gfx, dateText, LEFT_X, HEADER_DATE_BASELINE_Y - 24,
                    &FreeMonoBold18pt7b, GxEPD_BLACK);
    for (int col = 0; col < 7; ++col) {
        drawCenteredText(gfx, WEEKDAY_HEADERS[col],
                         LEFT_X + col * GRID_COL_W, 44,
                         GRID_COL_W, 34, &FreeMonoBold9pt7b,
                         GxEPD_BLACK);
    }
}

void UiRenderer::drawCalendar(Adafruit_GFX& gfx, const UiModel& model) {
    gfx.setTextColor(GxEPD_BLACK);
    gfx.drawLine(SPLIT_X, 0, SPLIT_X, SCREEN_H - 1, GxEPD_BLACK);

    for (int col = 0; col <= 7; ++col) {
        const int16_t x = LEFT_X + col * GRID_COL_W;
        gfx.drawLine(x, GRID_TOP, x, GRID_BOTTOM, GxEPD_BLACK);
    }
    for (int row = 0; row <= 6; ++row) {
        const int16_t y = GRID_TOP + row * GRID_ROW_H;
        gfx.drawLine(LEFT_X, y, LEFT_RIGHT, y, GxEPD_BLACK);
    }

    const CalendarMonth& month = model.calendar;
    for (int cell = 0; cell < 42; ++cell) {
        const int day = CalendarMath::dayAtCell(month, cell);
        if (day == 0) continue;

        const int row = cell / 7;
        const int col = cell % 7;
        const int16_t cellX = LEFT_X + col * GRID_COL_W;
        const int16_t cellY = GRID_TOP + row * GRID_ROW_H;
        const bool isToday = model.now.valid &&
                             month.year == model.now.year &&
                             month.month == model.now.month &&
                             day == model.now.day;

        char dayText[4];
        snprintf(dayText, sizeof(dayText), "%d", day);
        drawCenteredText(gfx, dayText, cellX, cellY, GRID_COL_W,
                         GRID_ROW_H - 2, &FreeMonoBold12pt7b,
                         isToday ? GxEPD_RED : GxEPD_BLACK);
    }
}

void UiRenderer::drawRightPanel(Adafruit_GFX& gfx, const UiModel& model) {
    char timeText[8];
    if (model.now.valid) {
        snprintf(timeText, sizeof(timeText), "%02d:%02d",
                 model.now.hour, model.now.minute);
    } else {
        strncpy(timeText, "--:--", sizeof(timeText));
        timeText[sizeof(timeText) - 1] = '\0';
    }
    drawCenteredText(gfx, timeText, RIGHT_X, 7, RIGHT_RIGHT - RIGHT_X,
                     38, &FreeMonoBold12pt7b, GxEPD_BLACK);

    const int weekdayIndex = model.now.valid
                                 ? CalendarMath::weekdayOfDate(
                                       model.now.year, model.now.month,
                                       model.now.day)
                                 : -1;
    const char* weekday = weekdayIndex >= 0 && weekdayIndex < 7
                              ? WEEKDAY_NAMES[weekdayIndex]
                              : "------";
    drawCenteredText(gfx, weekday, RIGHT_X, 48, RIGHT_RIGHT - RIGHT_X,
                     37, &FreeMonoBold9pt7b, GxEPD_BLACK);

    if (model.weather.valid) {
        WeatherIcons::draw(gfx, model.weather.icon, 348, 126, 48,
                           GxEPD_BLACK);
    } else {
        WeatherIcons::draw(gfx, WeatherIconType::Unknown, 348, 126, 48,
                           GxEPD_BLACK);
    }
    drawTemperature(gfx, model);

    const char* status = nullptr;
    if (!model.timeSynced) {
        status = "SYNC";
    } else if (!model.wifiConnected) {
        status = "OFFLINE";
    }
    if (status != nullptr) {
        drawCenteredText(gfx, status, RIGHT_X, 266,
                         RIGHT_RIGHT - RIGHT_X, 29,
                         &FreeMonoBold9pt7b, GxEPD_BLACK);
    }
}

void UiRenderer::drawTemperature(Adafruit_GFX& gfx, const UiModel& model) {
    char tempText[12];
    if (model.weather.valid) {
        snprintf(tempText, sizeof(tempText), "%dC",
                 static_cast<int>(lroundf(model.weather.temperatureC)));
    } else {
        strncpy(tempText, "--C", sizeof(tempText));
        tempText[sizeof(tempText) - 1] = '\0';
    }

    gfx.setFont(&FreeMono18pt7b);
    gfx.setTextColor(GxEPD_BLACK);
    int16_t tbx, tby;
    uint16_t tbw, tbh;
    gfx.getTextBounds(tempText, 0, 0, &tbx, &tby, &tbw, &tbh);
    const int16_t boxX = RIGHT_X;
    const int16_t boxY = 168;
    const int16_t boxW = RIGHT_RIGHT - RIGHT_X;
    const int16_t boxH = 48;
    const int16_t x = boxX + (boxW - static_cast<int16_t>(tbw)) / 2 - tbx;
    const int16_t y = boxY + (boxH - static_cast<int16_t>(tbh)) / 2 - tby;
    gfx.setCursor(x, y);
    gfx.print(tempText);

    int16_t prefixX, prefixY;
    uint16_t prefixW, prefixH;
    char prefix[8];
    strncpy(prefix, tempText, sizeof(prefix));
    prefix[sizeof(prefix) - 1] = '\0';
    const size_t cPos = strlen(prefix) > 0 ? strlen(prefix) - 1 : 0;
    prefix[cPos] = '\0';
    gfx.getTextBounds(prefix, 0, 0, &prefixX, &prefixY, &prefixW, &prefixH);
    gfx.drawCircle(x + prefixX + prefixW + 2, y + tby + 4, 2, GxEPD_BLACK);
}
