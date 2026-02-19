#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include "ColorMaps.h"

class GradientTimeRenderer
{
public:
  // phase is time-varying (flame motion) and is scaled by time-of-day.
  float ComputePhase(int secondsSinceMidnight, uint32_t msNow) const;

  // Convenience overload (uses millis()) for call sites that only pass seconds.
  float ComputePhase(int secondsSinceMidnight) const;

  void ComputeTonguesRow(int width, float phase, float* outTongues, int outCount) const;

  // Maps a normalized pixel position + phase into RGB565 using the requested palette.
  uint16_t MapPixel565(float xNorm, float yNorm, float phase, ColorMapKind palette) const;

  void Draw(Adafruit_ST7789& tft,
            const GFXfont* font,
            int startX,
            int baselineY,
            const char* text,
            int secondsSinceMidnight,
            ColorMapKind palette) const;
private:
  // In your class (mutable so ComputePhase can stay const if you want)
  mutable uint32_t _lastMs = 0;
  mutable float _phase = 0.0f;
};