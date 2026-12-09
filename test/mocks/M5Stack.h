// Host stand-in for the M5Stack display: draw calls are written to a log file (see mock.cpp).
#pragma once
#include "Arduino.h"
#define TFT_BLACK 0x0000
#define TFT_WHITE 0xFFFF
#define TFT_LIGHTGREY 0xD69A
#define TFT_DARKGREY 0x7BEF
#define TFT_GREEN 0x07E0
#define TFT_YELLOW 0xFFE0
#define TFT_RED 0xF800
#define TFT_BLUE 0x001F
#define TFT_CYAN 0x07FF
#define RED 0xF800
#define GREEN 0x07E0
#define YELLOW 0xFFE0
#define BLUE 0x001F
#define BLACK 0x0000
#define WHITE 0xFFFF
#define TL_DATUM 0
#define TC_DATUM 1
#define TR_DATUM 2
#define ML_DATUM 3
#define MC_DATUM 4
#define MR_DATUM 5
#define BL_DATUM 6
#define BC_DATUM 7
#define BR_DATUM 8
struct GFXfont { const char *name; int pt; bool bold; };
extern GFXfont FreeMonoBold9pt7b, FreeSans9pt7b, FreeSans12pt7b, FreeSansBold12pt7b, FreeSansBold18pt7b, FreeSansBold24pt7b;
struct LcdMock {
  const GFXfont *font = nullptr; int size = 1; int datum = 0;
  void fillRect(int x, int y, int w, int h, int c);
  void drawRect(int x, int y, int w, int h, int c);
  void drawRoundRect(int x, int y, int w, int h, int r, int c);
  void fillRoundRect(int x, int y, int w, int h, int r, int c);
  void drawLine(int x0, int y0, int x1, int y1, int c);
  void fillTriangle(int x0, int y0, int x1, int y1, int x2, int y2, int c);
  void drawCircle(int x, int y, int r, int c);
  void fillCircle(int x, int y, int r, int c);
  void drawPixel(int x, int y, int c);
  void setFreeFont(const GFXfont *f) { font = f; }
  void setTextSize(int s) { size = s; }
  void setTextDatum(int d) { datum = d; }
  void setTextColor(int fg, int bg = 0);
  int textWidth(const char *s);
  int drawString(const char *s, int x, int y, int f);
  void fillScreen(int) {}
  void setBrightness(int) {}
  void setCursor(int, int) {}
  void println() {}
  void println(const char *) {}
  void println(const String &) {}
  void println(int) {}
  void print(const char *) {}
  void print(int) {}
  void drawNumber(int, int, int, int) {}
  void setRotation(int) {}
  void invertDisplay(int) {}
  template <class T> void drawJpgFile(T &, const char *, int = 0, int = 0) {}
};
struct M5Mock { LcdMock Lcd; void update() {} };
extern M5Mock M5;
