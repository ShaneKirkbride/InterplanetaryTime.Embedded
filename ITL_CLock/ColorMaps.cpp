#include "ColorMaps.h"

static inline uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b)
{
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

static inline float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }

// A small set of built-ins (you can extend easily).
// These are “Matlab-ish” style, not exact clones, but visually close on RGB565.

static uint16_t jet565(float v) {
  v = clamp01(v);
  float r=0,g=0,b=0;
  if (v < 0.35f) { float t=v/0.35f; r=0; g=t; b=1; }
  else if (v < 0.66f) { float t=(v-0.35f)/(0.66f-0.35f); r=t; g=1; b=1-t; }
  else if (v < 0.90f) { float t=(v-0.66f)/(0.90f-0.66f); r=1; g=1-0.6f*t; b=0; }
  else { r=1; g=0.4f; b=0; }
  return rgb565((uint8_t)(r*255),(uint8_t)(g*255),(uint8_t)(b*255));
}

static uint16_t hot565(float v)
{
  v = clamp01(v);

  // Palette stops (RGB888):
  // 0.00 -> white
  // 0.33 -> yellow
  // 0.66 -> orange
  // 1.00 -> red
  const float t1 = 0.33f;
  const float t2 = 0.66f;

  float r, g, b;

  if (v <= t1) {
    // white (255,255,255) -> yellow (255,255,0)
    float t = v / t1;
    r = 1.0f;
    g = 1.0f;
    b = 1.0f - t;     // 1 -> 0
  }
  else if (v <= t2) {
    // yellow (255,255,0) -> orange (255,165,0)
    float t = (v - t1) / (t2 - t1);
    r = 1.0f;
    g = 1.0f - t * (1.0f - (165.0f / 255.0f));  // 255 -> 165
    b = 0.0f;
  }
  else {
    // orange (255,165,0) -> red (255,0,0)
    float t = (v - t2) / (1.0f - t2);
    r = 1.0f;
    g = (165.0f / 255.0f) * (1.0f - t);         // 165 -> 0
    b = 0.0f;
  }

  return rgb565((uint8_t)(r * 255.0f),
                (uint8_t)(g * 255.0f),
                (uint8_t)(b * 255.0f));
}


static uint16_t cool565(float v) {
  v = clamp01(v);
  // cyan -> magenta
  float r = v;
  float g = 1.0f - v;
  float b = 1.0f;
  return rgb565((uint8_t)(r*255),(uint8_t)(g*255),(uint8_t)(b*255));
}

static uint16_t spring565(float v) {
  v = clamp01(v);
  // magenta -> yellow
  float r=1.0f;
  float g=v;
  float b=1.0f - v;
  return rgb565((uint8_t)(r*255),(uint8_t)(g*255),(uint8_t)(b*255));
}

static uint16_t summer565(float v) {
  v = clamp01(v);
  float r = v;
  float g = 0.5f + 0.5f*v;
  float b = 0.4f;
  return rgb565((uint8_t)(r*255),(uint8_t)(g*255),(uint8_t)(b*255));
}

static uint16_t autumn565(float v) {
  v = clamp01(v);
  float r = 1.0f;
  float g = v;
  float b = 0.0f;
  return rgb565((uint8_t)(r*255),(uint8_t)(g*255),(uint8_t)(b*255));
}

static uint16_t winter565(float v) {
  v = clamp01(v);
  float r = 0.0f;
  float g = v;
  float b = 0.5f + 0.5f*(1.0f - v);
  return rgb565((uint8_t)(r*255),(uint8_t)(g*255),(uint8_t)(b*255));
}

static uint16_t gray565(float v)
{
  v = clamp01(v);
  uint8_t x = (uint8_t)(v * 255.0f + 0.5f);
  return rgb565(x, x, x);
}

// A pleasant pink ramp (black->magenta-ish->soft pink->white-ish)
// Pink ramp: light pink -> hot pink -> near-white
static uint16_t pink565(float v)
{
  v = clamp01(v);

  // Avoid dark lows: remap into [0.25..1.0]
  const float vMin = 0.25f;
  v = vMin + (1.0f - vMin) * v;

  // Stops:
  // 0.25: (255, 140, 210)  light pink
  // 0.60: (255,  80, 170)  hot pink
  // 1.00: (255, 230, 245)  very light pink
  float r, g, b;

  const float tMid = 0.60f;
  if (v <= tMid) {
    float t = (v - vMin) / (tMid - vMin);
    r = 1.0f;
    g = (140.0f + t * (80.0f  - 140.0f)) / 255.0f;
    b = (210.0f + t * (170.0f - 210.0f)) / 255.0f;
  } else {
    float t = (v - tMid) / (1.0f - tMid);
    r = 1.0f;
    g = (80.0f  + t * (230.0f - 80.0f))  / 255.0f;
    b = (170.0f + t * (245.0f - 170.0f)) / 255.0f;
  }

  return rgb565((uint8_t)(r * 255.0f),
                (uint8_t)(g * 255.0f),
                (uint8_t)(b * 255.0f));
}


// Copper: dark brown -> copper -> pale copper
// Copper ramp: warm copper -> bright copper -> pale copper (no black)
static uint16_t copper565(float v)
{
  v = clamp01(v);

  // Remap into [0.20..1.0] so we never hit black
  const float vMin = 0.20f;
  v = vMin + (1.0f - vMin) * v;

  // Stops:
  // 0.20: (110, 55,  20)
  // 0.70: (200, 125, 70)
  // 1.00: (255, 200, 140)
  float r, g, b;

  const float tMid = 0.70f;
  if (v <= tMid) {
    float t = (v - vMin) / (tMid - vMin);
    r = (110.0f + t * (200.0f - 110.0f)) / 255.0f;
    g = (55.0f  + t * (125.0f - 55.0f))  / 255.0f;
    b = (20.0f  + t * (70.0f  - 20.0f))  / 255.0f;
  } else {
    float t = (v - tMid) / (1.0f - tMid);
    r = (200.0f + t * (255.0f - 200.0f)) / 255.0f;
    g = (125.0f + t * (200.0f - 125.0f)) / 255.0f;
    b = (70.0f  + t * (140.0f - 70.0f))  / 255.0f;
  }

  return rgb565((uint8_t)(r * 255.0f),
                (uint8_t)(g * 255.0f),
                (uint8_t)(b * 255.0f));
}


// Bone: black -> bluish gray -> warm off-white
// Bone ramp: bluish gray -> warm off-white (no black)
static uint16_t bone565(float v)
{
  v = clamp01(v);

  // Remap into [0.15..1.0] so it starts visible
  const float vMin = 0.15f;
  v = vMin + (1.0f - vMin) * v;

  // Stops:
  // 0.15: (120, 140, 160)
  // 1.00: (245, 240, 230)
  float t = (v - vMin) / (1.0f - vMin);

  float r = (120.0f + t * (245.0f - 120.0f)) / 255.0f;
  float g = (140.0f + t * (240.0f - 140.0f)) / 255.0f;
  float b = (160.0f + t * (230.0f - 160.0f)) / 255.0f;

  return rgb565((uint8_t)(r * 255.0f),
                (uint8_t)(g * 255.0f),
                (uint8_t)(b * 255.0f));
}

uint16_t BuiltInColorMaps::Map565(ColorMapKind kind, float v)
{
  switch (kind) {
    case ColorMapKind::Hot:    return hot565(v);
    case ColorMapKind::Cool:   return cool565(v);
    case ColorMapKind::Spring: return spring565(v);
    case ColorMapKind::Summer: return summer565(v);
    case ColorMapKind::Autumn: return autumn565(v);
    case ColorMapKind::Winter: return winter565(v);

    case ColorMapKind::Gray:   return gray565(v);
    case ColorMapKind::Bone:   return bone565(v);
    case ColorMapKind::Copper: return copper565(v);
    case ColorMapKind::Pink:   return pink565(v);

    case ColorMapKind::Jet:
    default:                   return jet565(v);
  }
}
