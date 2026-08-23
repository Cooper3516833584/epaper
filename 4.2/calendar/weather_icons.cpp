#include "weather_icons.h"

#include <Fonts/FreeMonoBold9pt7b.h>

namespace {

void drawSun(Adafruit_GFX& gfx, int16_t cx, int16_t cy, int16_t radius,
             uint16_t color) {
    gfx.drawCircle(cx, cy, radius, color);

    const int16_t inner = radius + 5;
    const int16_t outer = radius + 10;
    gfx.drawLine(cx - outer, cy, cx - inner, cy, color);
    gfx.drawLine(cx + inner, cy, cx + outer, cy, color);
    gfx.drawLine(cx, cy - outer, cx, cy - inner, color);
    gfx.drawLine(cx, cy + inner, cx, cy + outer, color);
    gfx.drawLine(cx - outer + 2, cy - outer + 2,
                 cx - inner + 2, cy - inner + 2, color);
    gfx.drawLine(cx + inner - 2, cy - inner + 2,
                 cx + outer - 2, cy - outer + 2, color);
    gfx.drawLine(cx - outer + 2, cy + outer - 2,
                 cx - inner + 2, cy + inner - 2, color);
    gfx.drawLine(cx + inner - 2, cy + inner - 2,
                 cx + outer - 2, cy + outer - 2, color);
}

// A solid, low-resolution cloud reads better than several disconnected arcs
// on a 400x300 three-colour e-paper panel.
void drawCloud(Adafruit_GFX& gfx, int16_t cx, int16_t cy, int16_t width,
               uint16_t color) {
    const int16_t left = cx - width / 2;
    const int16_t baseY = cy + 5;
    const int16_t smallRadius = width / 5;
    const int16_t largeRadius = width / 4;

    gfx.fillCircle(cx - width / 4, baseY, smallRadius, color);
    gfx.fillCircle(cx, baseY - largeRadius / 2, largeRadius, color);
    gfx.fillCircle(cx + width / 4, baseY + 1, smallRadius, color);
    gfx.fillRoundRect(left, baseY, width, 12, 5, color);
}

void drawRaindrop(Adafruit_GFX& gfx, int16_t cx, int16_t cy,
                  uint16_t color) {
    gfx.fillCircle(cx, cy + 3, 3, color);
    gfx.fillTriangle(cx - 3, cy + 3, cx + 3, cy + 3, cx, cy - 5, color);
}

void drawRain(Adafruit_GFX& gfx, int16_t cx, int16_t cy, int16_t width,
              uint16_t color) {
    drawCloud(gfx, cx, cy - 6, width, color);
    drawRaindrop(gfx, cx - 11, cy + 15, color);
    drawRaindrop(gfx, cx, cy + 18, color);
    drawRaindrop(gfx, cx + 11, cy + 15, color);
}

void drawSnowflake(Adafruit_GFX& gfx, int16_t cx, int16_t cy,
                   uint16_t color) {
    gfx.drawLine(cx - 5, cy, cx + 5, cy, color);
    gfx.drawLine(cx, cy - 5, cx, cy + 5, color);
    gfx.drawLine(cx - 4, cy - 4, cx + 4, cy + 4, color);
    gfx.drawLine(cx - 4, cy + 4, cx + 4, cy - 4, color);
}

void drawSnow(Adafruit_GFX& gfx, int16_t cx, int16_t cy, int16_t width,
              uint16_t color) {
    drawCloud(gfx, cx, cy - 6, width, color);
    drawSnowflake(gfx, cx - 11, cy + 17, color);
    drawSnowflake(gfx, cx, cy + 20, color);
    drawSnowflake(gfx, cx + 11, cy + 17, color);
}

void drawFog(Adafruit_GFX& gfx, int16_t cx, int16_t cy, int16_t width,
             uint16_t color) {
    drawCloud(gfx, cx, cy - 12, width - 4, color);
    const int16_t left = cx - width / 2;
    const int16_t right = cx + width / 2;
    for (int i = 0; i < 3; ++i) {
        const int16_t y = cy + 8 + i * 7;
        gfx.drawLine(left, y, right, y, color);
        gfx.drawLine(left + 2, y + 1, right - 2, y + 1, color);
    }
}

void drawThunder(Adafruit_GFX& gfx, int16_t cx, int16_t cy, int16_t width,
                 uint16_t color) {
    drawCloud(gfx, cx, cy - 7, width, color);

    // Two joined triangles create a solid, immediately recognizable bolt.
    gfx.fillTriangle(cx + 3, cy + 5, cx - 7, cy + 19,
                     cx + 1, cy + 17, color);
    gfx.fillTriangle(cx + 1, cy + 15, cx + 9, cy + 15,
                     cx - 3, cy + 29, color);
}

void drawUnknown(Adafruit_GFX& gfx, int16_t cx, int16_t cy, uint16_t color) {
    gfx.setFont(&FreeMonoBold9pt7b);
    gfx.setTextColor(color);
    gfx.setCursor(cx - 4, cy + 6);
    gfx.print('?');
    gfx.fillCircle(cx, cy + 14, 1, color);
}

} // namespace

namespace WeatherIcons {

void draw(Adafruit_GFX& gfx, WeatherIconType type, int16_t centerX,
          int16_t centerY, int16_t size, uint16_t color) {
    const int16_t cloudWidth = size * 3 / 4;
    switch (type) {
        case WeatherIconType::Clear:
            drawSun(gfx, centerX, centerY, size / 5, color);
            break;
        case WeatherIconType::PartlyCloudy:
            drawSun(gfx, centerX - size / 5, centerY - size / 5,
                    size / 6, color);
            drawCloud(gfx, centerX + size / 8, centerY + size / 8,
                      cloudWidth, color);
            break;
        case WeatherIconType::Cloudy:
            drawCloud(gfx, centerX, centerY - 2, cloudWidth, color);
            break;
        case WeatherIconType::Fog:
            drawFog(gfx, centerX, centerY, cloudWidth, color);
            break;
        case WeatherIconType::Rain:
            drawRain(gfx, centerX, centerY, cloudWidth, color);
            break;
        case WeatherIconType::Snow:
            drawSnow(gfx, centerX, centerY, cloudWidth, color);
            break;
        case WeatherIconType::Thunderstorm:
            drawThunder(gfx, centerX, centerY, cloudWidth, color);
            break;
        default:
            drawUnknown(gfx, centerX, centerY, color);
            break;
    }
}

} // namespace WeatherIcons
