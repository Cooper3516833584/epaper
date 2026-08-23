#pragma once

#include <Adafruit_GFX.h>

#include "models.h"

class UiRenderer {
public:
    void draw(Adafruit_GFX& gfx, const UiModel& model);
    void drawRightPanel(Adafruit_GFX& gfx, const UiModel& model);

private:
    void drawCenteredText(Adafruit_GFX& gfx,
                          const char* text,
                          int16_t boxX,
                          int16_t boxY,
                          int16_t boxW,
                          int16_t boxH,
                          const GFXfont* font,
                          uint16_t color);
    void drawTopLeftText(Adafruit_GFX& gfx,
                         const char* text,
                         int16_t x,
                         int16_t topY,
                         const GFXfont* font,
                         uint16_t color);
    void drawHeader(Adafruit_GFX& gfx, const UiModel& model);
    void drawCalendar(Adafruit_GFX& gfx, const UiModel& model);
    void drawTemperature(Adafruit_GFX& gfx, const UiModel& model);
};
