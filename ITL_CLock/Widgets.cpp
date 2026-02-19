#include "Widgets.h"
#include "ColorMaps.h"
#include "TimeUtils.h"
#include <string.h>
#include <Fonts/FreeMonoBold24pt7b.h>

// ---------- small helpers ----------
static inline void clearRect(Adafruit_ST7789& tft, int x, int y, int w, int h)
{
  tft.fillRect(x, y, w, h, COLOR_BG);
}

static inline int textWidthPx(const char* s, uint8_t size)
{
  return (int)strlen(s) * 6 * (int)size;
}

// Pick a colormap per planet.
// Keep it static in Widgets.cpp so it doesn't leak into other modules.
static ColorMapKind paletteForPlanet(const Planet& p)
{
  // Prefer stable ids if you have them (e.g., p.idLower). If not, use displayName.
  String n = p.displayName;
  n.toLowerCase();

  if (n == "mercury") return ColorMapKind::Copper;
  if (n == "venus")   return ColorMapKind::Pink;
  if (n == "earth")   return ColorMapKind::Jet;
  if (n == "mars")    return ColorMapKind::Hot;     // fiery works well
  if (n == "jupiter") return ColorMapKind::Winter;
  if (n == "saturn")  return ColorMapKind::Summer;
  if (n == "uranus")  return ColorMapKind::Cool;
  if (n == "neptune") return ColorMapKind::Gray;

  return ColorMapKind::Jet;
}

// ================= HeaderWidget =================
void HeaderWidget::Init(Adafruit_ST7789&) {}

uint16_t HeaderWidget::batteryColor(float pct) const
{
  if (pct < 0) return COLOR_MUTED;
  if (pct < 20) return COLOR_BAD;
  if (pct < 50) return COLOR_WARN;
  return COLOR_OK;
}

void HeaderWidget::drawBattery(Adafruit_ST7789& tft, int rightX, int y, const BatteryStatus& b) const
{
  const int iconW = 18;
  const int iconH = 9;
  const int nubW  = 2;
  const int nubH  = 5;

  float pct = b.ok ? b.percent : -1.0f;
  if (pct > 100) pct = 100;
  if (pct < 0 && b.ok) pct = 0;

  char pctText[6];
  if (b.ok) {
    int pr = (int)(pct + 0.5f);
    snprintf(pctText, sizeof(pctText), "%d%%", pr);
  } else {
    strcpy(pctText, "--%");
  }

  uint16_t c = batteryColor(pct);

  int textW = (int)strlen(pctText) * 6;
  int totalW = iconW + 4 + textW;
  int x = rightX - totalW;

  // Outline
  tft.drawRect(x, y, iconW, iconH, c);
  tft.fillRect(x + iconW, y + (iconH - nubH) / 2, nubW, nubH, c);

  // Fill
  int innerW = iconW - 2;
  int innerH = iconH - 2;
  int fillW = 0;

  if (b.ok) {
    fillW = (int)((pct / 100.0f) * innerW + 0.5f);
    if (fillW < 0) fillW = 0;
    if (fillW > innerW) fillW = innerW;
  }

  tft.fillRect(x + 1, y + 1, innerW, innerH, COLOR_BG);
  if (b.ok && fillW > 0) {
    tft.fillRect(x + 1, y + 1, fillW, innerH, c);
  }

  // Percent text
  tft.setFont();
  tft.setTextSize(1);
  tft.setTextColor(COLOR_TEXT);
  tft.setCursor(x + iconW + 4, y + 1);
  tft.print(pctText);
}

void HeaderWidget::RenderIfDirty(Adafruit_ST7789& tft, const RenderContext& ctx, int selectedPlanetIndex)
{
  int pctRounded = ctx.state.battery.ok ? (int)(ctx.state.battery.percent + 0.5f) : -1;

  const bool planetChanged = (selectedPlanetIndex != _lastPlanetIndex);
  const bool batteryChanged = (pctRounded != _lastBatteryPctRounded);

  if (!planetChanged && !batteryChanged) return;

  // Clear header area but DO NOT clear the separator line row.
  clearRect(tft, 0, HEADER_Y, SCREEN_W, HEADER_CLEAR_H);

  // Planet name (left)
  const int nameBaseline = HEADER_Y + 20;
  tft.setFont(&FreeMonoBold12pt7b);
  tft.setTextColor(COLOR_TEXT);
  tft.setCursor(PAD_X, nameBaseline);
  tft.print(ctx.planet.displayName);
  tft.setFont();

  // Battery (upper right like phone)
  drawBattery(tft, SCREEN_W - PAD_X, HEADER_Y + 8, ctx.state.battery);

  _lastPlanetIndex = selectedPlanetIndex;
  _lastBatteryPctRounded = pctRounded;
}

// ================= TimeWidget =================
void TimeWidget::Init(Adafruit_ST7789& tft)
{
  _lastHasTime = false;
  _lastText[0] = '\0';
  _lastAnimFrameMs = 0;
  _lastPlanetPtr = nullptr;
  _lastFlameEnabled = true;

  // Stable bbox for fixed-width HH:MM:SS
  const char* ref = "88:88:88";
  tft.setFont(&FreeMonoBold24pt7b);
  int16_t x1, y1;
  uint16_t w, h;
  tft.getTextBounds(ref, 0, 0, &x1, &y1, &w, &h);
  tft.setFont();

  const int pad = 2;
  _maskW = (int)w + pad * 2;
  _maskH = (int)h + pad * 2;

  // Cursor inside the canvas so text lands with padding
  _cursorX = pad - (int)x1;
  _cursorY = pad - (int)y1;

  // Center in main band
  _dstX = (SCREEN_W - _maskW) / 2;
  _dstY = MAIN_Y + (MAIN_CLEAR_H - _maskH) / 2;

  _maskCur = new GFXcanvas1(_maskW, _maskH);
  _maskPrev = new GFXcanvas1(_maskW, _maskH);
  if (_maskCur)  _maskCur->fillScreen(0);
  if (_maskPrev) _maskPrev->fillScreen(0);

  _tongues = new float[_maskW];
}

static inline bool maskBit(const uint8_t* buf, int strideBytes, int x, int y)
{
  const uint8_t b = buf[(x >> 3) + y * strideBytes];
  return (b & (0x80 >> (x & 7))) != 0;
}

void TimeWidget::drawCenteredMessage(Adafruit_ST7789& tft, int y, uint16_t color, uint8_t size, const char* msg) const
{
  int w = textWidthPx(msg, size);
  int x = (SCREEN_W - w) / 2;
  if (x < PAD_X) x = PAD_X;

  tft.setFont();
  tft.setTextSize(size);
  tft.setTextColor(color);
  tft.setCursor(x, y);
  tft.print(msg);
}

void TimeWidget::RenderIfDirty(Adafruit_ST7789& tft, const RenderContext& ctx)
{
  char hms[16] = {0};
  if (ctx.hasTime) {
    String s = formatHms(ctx.secondsSinceMidnight);
    s.toCharArray(hms, sizeof(hms));
  }

  const bool planetChanged = (_lastPlanetPtr != &ctx.planet);
  const bool flameChanged  = (_lastFlameEnabled != ctx.state.flameEnabled);
  const bool textChanged   =
      (ctx.hasTime != _lastHasTime) ||
      (strcmp(hms, _lastText) != 0) ||
      planetChanged || flameChanged;

  const uint32_t now = millis();
  const bool animDue =
      ctx.hasTime && ctx.state.flameEnabled && (now - _lastAnimFrameMs >= FRAME_MS);

  if (!textChanged && !animDue) return;
  if (animDue) _lastAnimFrameMs = now;

  if (!ctx.hasTime) {
    clearRect(tft, 0, MAIN_Y, SCREEN_W, MAIN_CLEAR_H);
    drawCenteredMessage(tft, MAIN_Y + 18, COLOR_BAD, 3, "No data");
    drawCenteredMessage(tft, MAIN_Y + 52, COLOR_MUTED, 1, "Waiting...");

    _lastHasTime = false;
    _lastText[0] = '\0';
    if (_maskCur)  _maskCur->fillScreen(0);
    if (_maskPrev) _maskPrev->fillScreen(0);
    return;
  }

  // Fallback if allocation failed
  if (!_maskCur || !_maskPrev || !_tongues) {
    clearRect(tft, 0, MAIN_Y, SCREEN_W, MAIN_CLEAR_H);

    tft.setFont(&FreeMonoBold24pt7b);
    int16_t x1, y1;
    uint16_t w, h;
    tft.getTextBounds(hms, 0, 0, &x1, &y1, &w, &h);
    tft.setFont();

    const int startX = (SCREEN_W - (int)w) / 2;
    const int baselineY = MAIN_Y + (MAIN_H / 2) + (h / 2) - 4;

    const ColorMapKind pal = paletteForPlanet(ctx.planet);
    _renderer.Draw(tft, &FreeMonoBold24pt7b, startX, baselineY, hms, ctx.secondsSinceMidnight, pal);
  }
  else {
    // Mask-based diff render
    _maskCur->fillScreen(0);
    _maskCur->setFont(&FreeMonoBold24pt7b);
    _maskCur->setTextWrap(false);
    _maskCur->setTextColor(1);
    _maskCur->setCursor(_cursorX, _cursorY);
    _maskCur->print(hms);
    _maskCur->setFont();

    const int stride = (_maskW + 7) / 8;
    const int bytes = stride * _maskH;
    const uint8_t* curBuf  = _maskCur->getBuffer();
    const uint8_t* prevBuf = _maskPrev->getBuffer();
    const bool maskChanged = (memcmp(curBuf, prevBuf, (size_t)bytes) != 0);

    const ColorMapKind pal = paletteForPlanet(ctx.planet);
    const bool flameOn = ctx.state.flameEnabled;

    if (flameOn) {
      const float phase = _renderer.ComputePhase(ctx.secondsSinceMidnight, now);
      _renderer.ComputeTonguesRow(_maskW, phase, _tongues, _maskW);
    }

    const float invH = (_maskH > 1) ? (1.0f / (float)(_maskH - 1)) : 0.0f;

    tft.startWrite();
    for (int y = 0; y < _maskH; ++y) {
      const float yNorm = invH * (float)y;
      const float heat  = flameOn ? (0.10f + 0.90f * yNorm) : yNorm;

      for (int x = 0; x < _maskW; ++x) {
        const bool curOn  = maskBit(curBuf,  stride, x, y);
        const bool prevOn = maskBit(prevBuf, stride, x, y);

        if (prevOn && !curOn) {
          tft.writePixel(_dstX + x, _dstY + y, COLOR_BG);
        } else if (curOn) {
          if (animDue || !prevOn || planetChanged || flameChanged || maskChanged) {
            float v = flameOn ? (_tongues[x] * heat) : heat;
            if (v < 0.0f) v = 0.0f;
            if (v > 1.0f) v = 1.0f;
            const uint16_t c = BuiltInColorMaps::Map565(pal, v);
            tft.writePixel(_dstX + x, _dstY + y, c);
          }
        }
      }
    }
    tft.endWrite();

    // swap buffers
    GFXcanvas1* tmp = _maskPrev;
    _maskPrev = _maskCur;
    _maskCur = tmp;
  }

  _lastHasTime = true;
  strncpy(_lastText, hms, sizeof(_lastText) - 1);
  _lastText[sizeof(_lastText) - 1] = '\0';
  _lastPlanetPtr = &ctx.planet;
  _lastFlameEnabled = ctx.state.flameEnabled;
}

// ================= FooterWidget =================
void FooterWidget::Init(Adafruit_ST7789&) {}

uint16_t FooterWidget::glyphColor(GlyphState s) const
{
  switch (s) {
    case GlyphState::Ok:   return ST77XX_GREEN;
    case GlyphState::Busy: return ST77XX_YELLOW;
    default:               return ST77XX_RED;
  }
}

int FooterWidget::drawStatusGlyph(Adafruit_ST7789& tft, int x, int y, GlyphState s) const
{
  const int cx = x + 4;
  const int cy = y + 4;
  const uint16_t c = glyphColor(s);

  if (s == GlyphState::Ok) {
    tft.fillCircle(cx, cy, 3, c);
  } else if (s == GlyphState::Fail) {
    tft.drawCircle(cx, cy, 3, c);
    tft.drawLine(cx - 2, cy - 2, cx + 2, cy + 2, c);
    tft.drawLine(cx + 2, cy - 2, cx - 2, cy + 2, c);
  } else {
    tft.drawCircle(cx, cy, 3, c);
    tft.drawLine(cx, cy - 3, cx + 2, cy - 1, c);
  }
  return 10;
}

int FooterWidget::drawStatusItem(Adafruit_ST7789& tft, int x, int y, const char* label, GlyphState s) const
{
  x += drawStatusGlyph(tft, x, y, s);

  tft.setFont();
  tft.setTextSize(1);
  tft.setTextColor(0xBDF7);
  tft.setCursor(x, y + 1);
  tft.print(label);

  x += (int)strlen(label) * 6 + 8;
  return x;
}

void FooterWidget::RenderIfDirty(Adafruit_ST7789& tft, const RenderContext& ctx)
{
  GlyphState wifiS = (WiFi.status() == WL_CONNECTED) ? GlyphState::Ok : GlyphState::Fail;
  GlyphState itlS  = ctx.state.itlOk ? GlyphState::Ok : GlyphState::Fail;
  GlyphState locS  = ctx.state.locOk ? GlyphState::Ok : GlyphState::Fail;

  if (wifiS == _lastWifi && itlS == _lastItl && locS == _lastLoc) return;

  // Clear footer band WITHOUT touching the bottom gray line.
  clearRect(tft, 0, FOOTER_Y, SCREEN_W, FOOTER_CLEAR_H);

  int y = FOOTER_Y + 8;
  int x = PAD_X;

  x = drawStatusItem(tft, x, y, "WiFi", wifiS);
  x = drawStatusItem(tft, x, y, "ITL",  itlS);
  x = drawStatusItem(tft, x, y, "Loc",  locS);

  _lastWifi = wifiS;
  _lastItl  = itlS;
  _lastLoc  = locS;
}
