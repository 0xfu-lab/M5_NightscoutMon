// Definitions for the stand-ins in mocks/. The display calls are written to draw.log in the
// working directory, one line per call; render_preview.py draws them as PNG files.
#include "Arduino.h"
#include "M5Stack.h"
#include "HTTPClient.h"
#include "HTTPUpdate.h"
#include "SD.h"
#include "WiFi.h"
#include "Preferences.h"
#include <map>

SerialMock Serial;
EspMock ESP;
M5Mock M5;
SDMock SD;
WiFiMockT WiFi;
HttpUpdateMock httpUpdate;
std::map<std::string, std::string> g_flash;
std::string g_sd_root;
std::string g_evil_ssid;
String g_http_response;
int g_http_code = 200;
String g_last_body;

GFXfont FreeMonoBold9pt7b{"FreeMonoBold", 9, true}, FreeSans9pt7b{"FreeSans", 9, false}, FreeSans12pt7b{"FreeSans", 12, false},
    FreeSansBold12pt7b{"FreeSansBold", 12, true}, FreeSansBold18pt7b{"FreeSansBold", 18, true}, FreeSansBold24pt7b{"FreeSansBold", 24, true};

unsigned long millis() { return 0; }
long g_now = 1762250100;                      // the clock of the tests, set by the test programs
bool getLocalTime(struct tm *t) { time_t n = g_now; localtime_r(&n, t); return true; }

static FILE *L = nullptr;
static FILE *lg() { if (!L) L = fopen("draw.log", "w"); return L; }
static int fg_ = 0xFFFF, bg_ = 0;
void LcdMock::fillRect(int x, int y, int w, int h, int c) { fprintf(lg(), "frect %d %d %d %d %d\n", x, y, w, h, c); }
void LcdMock::drawRect(int x, int y, int w, int h, int c) { fprintf(lg(), "rect %d %d %d %d %d\n", x, y, w, h, c); }
void LcdMock::drawRoundRect(int x, int y, int w, int h, int, int c) { fprintf(lg(), "rrect %d %d %d %d %d\n", x, y, w, h, c); }
void LcdMock::fillRoundRect(int x, int y, int w, int h, int, int c) { fprintf(lg(), "frrect %d %d %d %d %d\n", x, y, w, h, c); }
void LcdMock::drawLine(int a, int b, int c, int d, int col) { fprintf(lg(), "line %d %d %d %d %d\n", a, b, c, d, col); }
void LcdMock::fillTriangle(int a, int b, int c, int d, int e, int f, int col) { fprintf(lg(), "tri %d %d %d %d %d %d %d\n", a, b, c, d, e, f, col); }
void LcdMock::drawCircle(int x, int y, int r, int c) { fprintf(lg(), "circle %d %d %d %d\n", x, y, r, c); }
void LcdMock::fillCircle(int x, int y, int r, int c) { fprintf(lg(), "fcircle %d %d %d %d\n", x, y, r, c); }
void LcdMock::drawPixel(int x, int y, int c) { fprintf(lg(), "rect %d %d 1 1 %d\n", x, y, c); }
void LcdMock::setTextColor(int fg, int bg) { fg_ = fg; bg_ = bg; }

// width of a text in the built-in free fonts, roughly: 1 pt is about 2.02 pixels, digits are 0.556 em wide
static double em(const GFXfont *f, int size) { return (f ? f->pt : 9) * 2.02 * size; }
int LcdMock::textWidth(const char *s) {
  double w = 0;
  for (const char *p = s; *p; p++) {
    double a = 0.611;
    if (*p >= '0' && *p <= '9') a = 0.556;
    else if (*p == '.' || *p == ' ' || *p == ',') a = 0.278;
    else if (*p == ':') a = 0.333;
    else if (*p == 'm' || *p == 'M' || *p == '%') a = 0.889;
    else if (*p == '+' || *p == '-') a = 0.584;
    else if (*p == 'i' || *p == 'l') a = 0.278;
    w += a;
  }
  return (int)(w * em(font, size));
}
int LcdMock::drawString(const char *s, int x, int y, int) {
  fprintf(lg(), "str %d %d %d %d %d %d %d %d|%s\n", x, y, datum, font ? font->pt : 0, font ? font->bold : 0, size, fg_, bg_, s);
  return textWidth(s);
}
void mock_flush() { if (L) { fclose(L); L = nullptr; } }
