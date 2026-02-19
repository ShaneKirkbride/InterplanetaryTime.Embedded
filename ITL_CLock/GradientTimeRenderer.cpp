#include "GradientTimeRenderer.h"
#include "UiLayout.h"
#include "ColorMaps.h"
#include <math.h>



static float sin01(float x) {
  // x is in "turns" (1.0 == 2π), map to radians and sin.
  return sinf(6.2831853f * x);
}

static float daySpeed(float secondsSinceMidnight)
{
  float frac = secondsSinceMidnight / 86400.0f;
  if (frac < 0.0f) frac = 0.0f;
  if (frac > 1.0f) frac = 1.0f;
  return 0.10f + 1.90f * frac;
}

static float flameField(float xNorm, float yNorm, float phase)
{
  float w1 = sin01(xNorm * 1.2f + phase * 0.22f);
  float w2 = sin01(xNorm * 2.6f - phase * 0.35f);
  float w3 = sin01(xNorm * 5.0f + phase * 0.11f);
  float n  = 0.5f + 0.22f * w1 + 0.18f * w2 + 0.10f * w3;

  if (n < 0.0f) n = 0.0f;
  if (n > 1.0f) n = 1.0f;

  float tongues = 0.65f * n + 0.35f * (n * n);
  float heat    = 0.10f + 0.90f * yNorm; // top->bottom
  float v = tongues * heat;

  if (v < 0.0f) v = 0.0f;
  if (v > 1.0f) v = 1.0f;
  return v;
}

float GradientTimeRenderer::ComputePhase(int secondsSinceMidnight) const
{
  return ComputePhase(secondsSinceMidnight, millis());
}

// Phase tuning
// - Wrapping phase at 1.0 causes a visible "jump" because flameField() uses
//   phase*0.22 / phase*0.35 / phase*0.11 (not integer at wrap).
// - Wrapping at 100.0 is seamless for these exact decimals:
//   0.22*100=22, 0.35*100=35, 0.11*100=11 (all integers).
static constexpr float kPhaseWrapTurns = 100.0f;

// Slow motion: ensure the fastest wave (phase*0.35) doesn't cycle faster than ~30s
// even when daySpeed() is at its max (~2.0).
static constexpr float kFastWaveCoeff = 0.35f;
static constexpr float kMinFastWavePeriodSec = 1.0f;
static constexpr float kMaxDaySpeed = 2.0f;
static constexpr float kMaxPhaseRateTurnsPerSec =
    (1.0f / kFastWaveCoeff) / kMinFastWavePeriodSec;
static constexpr float kPhaseRateScale = kMaxPhaseRateTurnsPerSec / kMaxDaySpeed;

float GradientTimeRenderer::ComputePhase(int secondsSinceMidnight, uint32_t msNow) const
{
  if (_lastMs == 0) {
    _lastMs = msNow;
    _phase = 0.0f;
    return _phase;
  }

  const uint32_t dtMs = msNow - _lastMs;
  _lastMs = msNow;

  float dt = (float)dtMs * 0.001f;
  // Avoid huge jumps if the loop stalls
  if (dt > 0.25f) dt = 0.25f;

  const float frac = constrain(secondsSinceMidnight / 86400.0f, 0.0f, 1.0f);
  const float s0 = 0.10f;
  const float s1 = 2.00f;

  // Scale down to slow the animation dramatically.
  const float speed = (s0 + (s1 - s0) * frac) * kPhaseRateScale; // turns/sec

  _phase += dt * speed;

  // Seamless wrap (prevents long-uptime precision loss without visible resets)
  _phase = fmodf(_phase, kPhaseWrapTurns);
  if (_phase < 0.0f) _phase += kPhaseWrapTurns;

  return _phase;
}

void GradientTimeRenderer::ComputeTonguesRow(int width, float phase, float* outTongues, int outCount) const
{
  if (!outTongues || outCount <= 0) return;

  const int n = (outCount < width) ? outCount : width;
  const float invW = (width > 1) ? (1.0f / (float)(width - 1)) : 0.0f;

  for (int x = 0; x < n; ++x) {
    const float xNorm = invW * (float)x;

    float w1 = sinf(6.28318f * (xNorm * 1.2f + phase * 0.22f));
    float w2 = sinf(6.28318f * (xNorm * 2.6f - phase * 0.35f));
    float w3 = sinf(6.28318f * (xNorm * 5.0f + phase * 0.11f));
    float nrm  = 0.5f + 0.22f * w1 + 0.18f * w2 + 0.10f * w3;

    if (nrm < 0.0f) nrm = 0.0f;
    if (nrm > 1.0f) nrm = 1.0f;

    outTongues[x] = 0.65f * nrm + 0.35f * (nrm * nrm);
  }
}

uint16_t GradientTimeRenderer::MapPixel565(float xNorm, float yNorm, float phase, ColorMapKind palette) const
{
  const float v = flameField(xNorm, yNorm, phase);
  return BuiltInColorMaps::Map565(palette, v);
}

void GradientTimeRenderer::Draw(Adafruit_ST7789& tft,
                                const GFXfont* font,
                                int startX,
                                int baselineY,
                                const char* text,
                                int secondsSinceMidnight,
                                ColorMapKind palette) const
{
  if (!font || !text) return;

  // Measure bounds for xNorm scaling
  tft.setFont(font);
  int16_t bx, by;
  uint16_t bw, bh;
  tft.getTextBounds(text, 0, baselineY, &bx, &by, &bw, &bh);
  tft.setFont();

  float phase = ComputePhase(secondsSinceMidnight);

  const uint8_t* bitmap  = font->bitmap;
  const GFXglyph* glyphs = font->glyph;

  int16_t cursorX = (int16_t)startX;
  int16_t cursorY = (int16_t)baselineY;

  tft.startWrite();

  for (const char* p = text; *p; ++p) {
    char c = *p;
    if (c == ' ') { cursorX += 6; continue; }
    if (c < font->first || c > font->last) continue;

    const GFXglyph& g = glyphs[c - font->first];

    uint16_t bo = g.bitmapOffset;
    uint8_t gw  = g.width;
    uint8_t gh  = g.height;
    int8_t  xo  = g.xOffset;
    int8_t  yo  = g.yOffset;
    uint8_t xa  = g.xAdvance;

    int16_t x0 = cursorX + xo;
    int16_t y0 = cursorY + yo;

    uint16_t bitIdx = 0;
    for (uint8_t yy = 0; yy < gh; ++yy) {
      for (uint8_t xx = 0; xx < gw; ++xx) {
        uint16_t byteIndex = bo + (bitIdx >> 3);
        uint8_t  bitMask   = 0x80 >> (bitIdx & 7);
        uint8_t  b         = pgm_read_byte(bitmap + byteIndex);

        if (b & bitMask) {
          int16_t px = x0 + xx;
          int16_t py = y0 + yy;

          if (px >= 0 && px < SCREEN_W && py >= 0 && py < SCREEN_H) {
            float xNorm = (bw > 1) ? ((float)(px - startX) / (float)(bw - 1)) : 0.0f;
            float yNorm = (gh > 1) ? ((float)yy / (float)(gh - 1)) : 1.0f;

            uint16_t col = MapPixel565(xNorm, yNorm, phase, palette);
            tft.writePixel(px, py, col);
          }
        }

        bitIdx++;
      }
    }

    cursorX += xa;
  }

  tft.endWrite();
}
