#pragma once
#include <Adafruit_ST7789.h>

// ---------- Screen ----------
inline constexpr int SCREEN_W = 240;
inline constexpr int SCREEN_H = 135;

// ---------- Layout ----------
inline constexpr int PAD_X = 10;

inline constexpr int HEADER_Y = 0;
inline constexpr int HEADER_H = 28;

inline constexpr int MAIN_Y   = HEADER_Y + HEADER_H; // 28
inline constexpr int MAIN_H   = 78;

inline constexpr int FOOTER_Y = MAIN_Y + MAIN_H;     // 106
inline constexpr int FOOTER_H = SCREEN_H - FOOTER_Y; // 29

// ---------- Separator lines (draw once; never clear over them) ----------
inline constexpr int HEADER_LINE_Y = HEADER_Y + HEADER_H - 1;
inline constexpr int FOOTER_LINE_Y = FOOTER_Y - 1;
inline constexpr int BOTTOM_LINE_Y = SCREEN_H - 1;

// Clear heights that avoid touching separator lines
inline constexpr int HEADER_CLEAR_H = HEADER_H - 1;  // avoid HEADER_LINE_Y
inline constexpr int MAIN_CLEAR_H   = MAIN_H - 1;    // avoid FOOTER_LINE_Y
inline constexpr int FOOTER_CLEAR_H = FOOTER_H - 1;  // avoid BOTTOM_LINE_Y

// ---------- Colors ----------
inline constexpr uint16_t COLOR_BG    = ST77XX_BLACK;
inline constexpr uint16_t COLOR_TEXT  = ST77XX_WHITE;
inline constexpr uint16_t COLOR_MUTED = 0x8410;      // gray RGB565
inline constexpr uint16_t COLOR_OK    = ST77XX_GREEN;
inline constexpr uint16_t COLOR_WARN  = 0xFD20;
inline constexpr uint16_t COLOR_BAD   = ST77XX_RED;

// Draw lines ONCE. Never redraw; never clear over these rows.
inline void DrawStaticLines(Adafruit_ST7789& tft)
{
  tft.drawFastHLine(0, HEADER_LINE_Y, SCREEN_W, COLOR_MUTED);
  tft.drawFastHLine(0, FOOTER_LINE_Y, SCREEN_W, COLOR_MUTED);
  tft.drawFastHLine(0, BOTTOM_LINE_Y, SCREEN_W, COLOR_MUTED);
}
