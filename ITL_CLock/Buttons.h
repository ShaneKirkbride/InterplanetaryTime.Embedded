#pragma once
#include <Arduino.h>

struct DebouncedButton {
  int pin = -1;
  bool lastRead = false;
  bool lastStable = false;
  uint32_t lastChangeMs = 0;

  void begin(int p) { pin = p; pinMode(pin, INPUT); }

  bool pressedEdge() {
    bool readNow = (digitalRead(pin) == HIGH);
    if (readNow != lastRead) { lastRead = readNow; lastChangeMs = millis(); }
    if ((millis() - lastChangeMs) < 40) return false;
    bool stableNow = lastRead;
    bool edge = (stableNow && !lastStable);
    lastStable = stableNow;
    return edge;
  }
};
