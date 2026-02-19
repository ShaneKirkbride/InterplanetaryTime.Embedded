#include "Display.h"
#include "Models.h"
#include "UiLayout.h"
#include "Widgets.h"

static HeaderWidget gHeader;
static TimeWidget   gTime;
static FooterWidget gFooter;

void displayInit(Adafruit_ST7789& tft)
{
  pinMode(TFT_BACKLITE, OUTPUT);
  digitalWrite(TFT_BACKLITE, HIGH);

  pinMode(TFT_I2C_POWER, OUTPUT);
  digitalWrite(TFT_I2C_POWER, HIGH);

  tft.init(135, 240);
  tft.setRotation(3);
  tft.setTextWrap(false);

  // Clear once
  tft.fillScreen(COLOR_BG);

  // Draw gray lines ONCE. We will not clear over them later.
  DrawStaticLines(tft);

  gHeader.Init(tft);
  gTime.Init(tft);
  gFooter.Init(tft);
}

void drawScreen(Adafruit_ST7789& tft, const AppState& state, Planet* planets, int planetCount)
{
  if (!planets || planetCount <= 0) return;

  const Planet& p = planets[state.selectedPlanet];

  // Compute displayed time by ticking from last snapshot
  RenderContext ctx{ state, p };

  if (p.present && state.lastSnapshotMs != 0) {
    uint32_t elapsedSec = (millis() - state.lastSnapshotMs) / 1000;
    ctx.secondsSinceMidnight = (p.baseSeconds + (int)elapsedSec) % 86400;
    ctx.hasTime = true;
  }

  // Render only what is dirty. None of these will redraw the gray lines,
  // because their clears avoid line rows by design.
  gHeader.RenderIfDirty(tft, ctx, state.selectedPlanet);
  gTime.RenderIfDirty(tft, ctx);
  gFooter.RenderIfDirty(tft, ctx);
}
