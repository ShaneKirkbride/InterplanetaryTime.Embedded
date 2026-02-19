#pragma once
#include <Arduino.h>
#include <Adafruit_ST7789.h>
#include <WiFi.h>
#include <Adafruit_GFX.h>

#include "Models.h"
#include "UiLayout.h"
#include "GradientTimeRenderer.h"
#include "ColorMaps.h"

#include <Fonts/FreeMonoBold24pt7b.h>
#include <Fonts/FreeMonoBold12pt7b.h>

enum class GlyphState : uint8_t { Ok, Fail, Busy };

class GFXcanvas1;

struct RenderContext
{
  const AppState& state;
  const Planet& planet;

  bool hasTime = false;
  int secondsSinceMidnight = 0;
};

class HeaderWidget
{
public:
  void Init(Adafruit_ST7789& tft);
  void RenderIfDirty(Adafruit_ST7789& tft, const RenderContext& ctx, int selectedPlanetIndex);

private:
  // cache
  int _lastPlanetIndex = -1;
  int _lastBatteryPctRounded = -999;

  void drawBattery(Adafruit_ST7789& tft, int rightX, int y, const BatteryStatus& b) const;
  uint16_t batteryColor(float pct) const;
};

class TimeWidget
{
public:
  void Init(Adafruit_ST7789& tft);
  void RenderIfDirty(Adafruit_ST7789& tft, const RenderContext& ctx);

private:
  GradientTimeRenderer _renderer;

  bool _lastHasTime = false;
  char _lastText[16] = {0};

  uint32_t _lastAnimFrameMs = 0;
  static constexpr uint32_t FRAME_MS = 33; // ~30fps

    // Previous drawn bounds for minimal clearing
  int16_t _prevX1 = 0;
  int16_t _prevY1 = 0;
  uint16_t _prevW = 0;
  uint16_t _prevH = 0;
  bool _hasPrevBounds = false;
  GFXcanvas1* _maskCur  = nullptr;
  GFXcanvas1* _maskPrev = nullptr;
  float* _tongues = nullptr;

  int _maskW = 0;
  int _maskH = 0;
  int _dstX = 0;
  int _dstY = 0;
  int _cursorX = 0;
  int _cursorY = 0;

  const Planet* _lastPlanetPtr = nullptr;
  bool _lastFlameEnabled = true;


  void drawCenteredMessage(Adafruit_ST7789& tft, int y, uint16_t color, uint8_t size, const char* msg) const;
};

class FooterWidget
{
public:
  void Init(Adafruit_ST7789& tft);
  void RenderIfDirty(Adafruit_ST7789& tft, const RenderContext& ctx);

private:
  GlyphState _lastWifi = (GlyphState)99;
  GlyphState _lastItl  = (GlyphState)99;
  GlyphState _lastLoc  = (GlyphState)99;

  uint16_t glyphColor(GlyphState s) const;
  int drawStatusGlyph(Adafruit_ST7789& tft, int x, int y, GlyphState s) const;
  int drawStatusItem(Adafruit_ST7789& tft, int x, int y, const char* label, GlyphState s) const;
};
