#pragma once

#include <Adafruit_GFX.h>

#include "models.h"

namespace WeatherIcons {

void draw(Adafruit_GFX& gfx,
          WeatherIconType type,
          int16_t centerX,
          int16_t centerY,
          int16_t size,
          uint16_t color);

} // namespace WeatherIcons
