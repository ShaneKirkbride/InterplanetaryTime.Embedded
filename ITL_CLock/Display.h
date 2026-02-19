#pragma once
#include <Adafruit_ST7789.h>
#include "Models.h"

void displayInit(Adafruit_ST7789& tft);
void drawScreen(Adafruit_ST7789& tft, const AppState& state, Planet* planets, int planetCount);
