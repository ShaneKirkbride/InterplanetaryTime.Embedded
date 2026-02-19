#pragma once
#include <Arduino.h>
#include "PowerMonitor.h" // or forward declare BatteryStatus and include in .cpps

#pragma once
#include <Arduino.h>

struct Site {
  double lat = 0.0;
  double lon = 0.0;
  String tz = "UTC";
  bool valid = false;
};

struct Planet {
  const char* idLower = "";
  const char* displayName = "";
  int baseSeconds = 0;
  bool present = false;
  double ppb = 0.0;
};

struct AppState {
  Site site;

  bool itlOk = false;
  bool locOk = false;
  bool shiftApplied = false;
  bool wifiOk = false;

  // UI behavior
  bool flameEnabled = true;      // D0 short-press toggles this
  uint32_t lastUiFrameMs = 0;    // used for ~30fps animation cadence


  int selectedPlanet = 2;

  uint32_t lastSnapshotMs = 0;
  uint32_t lastPollMs = 0;
  uint32_t lastTickMs = 0;

  BatteryStatus battery;
};

