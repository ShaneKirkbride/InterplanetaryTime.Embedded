#include <WiFi.h>
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>

#include "Config.h"
#include "Models.h"
#include "Buttons.h"
#include "PreferencesStore.h"
#include "NetUtils.h"
#include "LocationService.h"
#include "ItlClient.h"
#include "Display.h"
#include "PowerMonitor.h"
#include "Widgets.h"

// Optional: short-press D0 toggles flame animation on/off.
// Define PIN_BTN_D0 in Config.h to enable a dedicated toggle button.
#if defined(PIN_BTN_D0)
static DebouncedButton btnD0;
#endif

Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_RST);
static Max17048PowerMonitor power; // default 5s polling

static Planet PLANETS[] = {
  {"mercury", "Mercury"},
  {"venus",   "Venus"},
  {"earth",   "Earth"},
  {"mars",    "Mars"},
  {"jupiter", "Jupiter"},
  {"saturn",  "Saturn"},
  {"uranus",  "Uranus"},
  {"neptune", "Neptune"},
};
static const int PLANET_COUNT = sizeof(PLANETS)/sizeof(PLANETS[0]);

static AppState state;
static PreferencesStore prefs;
static DebouncedButton btnNext;
static DebouncedButton btnPrev;

static void selectPlanet(int idx) {
  if (idx < 0) idx = PLANET_COUNT - 1;
  if (idx >= PLANET_COUNT) idx = 0;
  state.selectedPlanet = idx;
  prefs.setPlanetIndex(state.selectedPlanet);
  drawScreen(tft, state, PLANETS, PLANET_COUNT);
}

void setup() {
  Serial.begin(115200);
  delay(50);

  WiFi.mode(WIFI_STA);
  displayInit(tft);

  power.begin();
  state.battery = power.getStatus();   // requires Models.h change below

  btnNext.begin(PIN_BTN_NEXT);
  btnPrev.begin(PIN_BTN_PREV);

  #if defined(PIN_BTN_D0)
    btnD0.begin(PIN_BTN_D0);
  #endif

  prefs.begin();
  state.selectedPlanet = prefs.getPlanetIndex(2);
  if (state.selectedPlanet < 0 || state.selectedPlanet >= PLANET_COUNT) state.selectedPlanet = 2;

  prefs.tryGetLocation(state.site);

  wifiEnsureConnected(WIFI_SSID, WIFI_PASS);
  state.wifiOk = (WiFi.status() == WL_CONNECTED);
  // start UI timing
  state.lastUiFrameMs = millis();
  SyncTimeOnce();
  EnsureTimeSyncedUtc(15000);

  Site resolved;
  if (TryResolveLocationFromIpApi(resolved)) {
    state.site = resolved;
    prefs.setLocation(state.site);
    state.locOk = true;
  } else {
    state.locOk = state.site.valid;
  }

  if (state.site.valid) {
    state.itlOk = FetchItlSnapshot(state.site, PLANETS, PLANET_COUNT, state.shiftApplied, state.lastSnapshotMs);
  } else {
    state.itlOk = false;
  }

  state.lastPollMs = millis();
  state.lastTickMs = millis();

  drawScreen(tft, state, PLANETS, PLANET_COUNT);
}

void loop() {
  if (btnNext.pressedEdge()) selectPlanet(state.selectedPlanet + 1);
  if (btnPrev.pressedEdge()) selectPlanet(state.selectedPlanet - 1);

  #if defined(PIN_BTN_D0)
    if (btnD0.pressedEdge()) {
      state.flameEnabled = !state.flameEnabled;
      drawScreen(tft, state, PLANETS, PLANET_COUNT);
    }
  #endif

  wifiEnsureConnected(WIFI_SSID, WIFI_PASS);
  state.wifiOk = (WiFi.status() == WL_CONNECTED);

  power.poll();
  state.battery = power.getStatus();

  if (millis() - state.lastPollMs >= ITL_POLL_MS) {
    if (state.site.valid) {
      state.itlOk = FetchItlSnapshot(state.site, PLANETS, PLANET_COUNT, state.shiftApplied, state.lastSnapshotMs);
    } else {
      state.itlOk = false;
    }
    state.lastPollMs = millis();
    drawScreen(tft, state, PLANETS, PLANET_COUNT);
  }

  const uint32_t now = millis();
  if (state.flameEnabled) {
    if (now - state.lastUiFrameMs >= UI_FRAME_MS) {
      state.lastUiFrameMs = now;
      drawScreen(tft, state, PLANETS, PLANET_COUNT);
    }
  } else {
    if (now - state.lastTickMs >= UI_TICK_MS) {
      state.lastTickMs += UI_TICK_MS;
      drawScreen(tft, state, PLANETS, PLANET_COUNT);
    }
  }

}
