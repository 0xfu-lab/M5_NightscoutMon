// Absurd values: nothing may overflow a buffer, divide wrongly or be cast to int when it does not fit.
// Run under AddressSanitizer and UBSan (the Makefile does).
#include "Arduino.h"
#include "M5Stack.h"
#include "HTTPClient.h"
#include "externs.h"
#include "HAClient.h"
#include "UIMinimed.h"
#include <string>
#define CHECK(c) do { if (!(c)) { printf("FAILED line %d: %s\n", __LINE__, #c); return 1; } } while (0)

tConfig cfg; struct NSinfo ns; WiFiMulti WiFiMultiple;
int icon_xpos[3] = {144, 162, 180}, icon_ypos[3] = {0, 0, 0};
extern const unsigned char wifi2_icon16x16[32]; const unsigned char wifi2_icon16x16[32] = {0};
void addErrorLog(int) {}
void drawIcon(int16_t, int16_t, const uint8_t *, uint16_t) {}
extern long g_now;

static std::string response(const char *sg, const char *delta, const char *iob, const char *hours, const char *ts = "1762250000") {
  return "{\"s\":[[\"sensor.c_last_glucose_update\"," + std::string(ts) + "],[\"sensor.c_last_glucose_level_mg_dl\",\"" + sg + "\"],"
    "[\"sensor.c_last_glucose_delta\",\"" + delta + "\"],[\"sensor.c_active_insulin\",\"" + iob + "\"],"
    "[\"sensor.c_sensor_duration_hours\",\"" + hours + "\"],[\"sensor.c_pump_battery_level\",\"" + hours + "\"],"
    "[\"sensor.c_time_in_range\",\"" + hours + "\"],[\"sensor.c_reservoir_remaining_units\",\"" + hours + "\"]]}";
}

int main() {
  setenv("TZ", "UTC", 1); tzset();
  cfg.yellow_low = 4.5; cfg.yellow_high = 9; cfg.red_low = 3.9; cfg.red_high = 11;
  strcpy(cfg.ha_host, "h"); strcpy(cfg.ha_token, "t"); cfg.data_source = 1; cfg.ui_style = 1; cfg.show_mgdl = 1;

  // 1. drawing with absurd values in the data structure must not overflow any buffer
  g_now = 1762250100;
  ns.sensSgvMgDl = 1e38; ns.sensSgv = 1e38 / 18; ns.sensTime = 1762250000; ns.iob = 1e30; strcpy(ns.iob_display, "123456789012345");
  strcpy(ns.cob_display, "123456789012345"); strcpy(ns.delta_display, "+1234567890123"); ns.tir = 2147483647; ns.sensor_hours = 2147483647;
  drawPageMinimed(&ns);
  cfg.show_mgdl = 0; drawPageMinimed(&ns);
  cfg.data_source = 0; cfg.show_COB_IOB = 1; drawPageMinimed(&ns);
  cfg.data_source = 1; cfg.show_mgdl = 1;
  printf("1 drawing with extreme values OK\n");

  // 2. the reader rejects glucose outside 20..600 mg/dL and non-finite numbers
  const char *bad[] = {"1e38", "nan", "inf", "-inf", "19", "601", "0", "-5", "1e308"};
  for (const char *v : bad) {
    memset((void *)&ns, 0, sizeof ns);
    g_http_response = String(response(v, "0", "1", "5").c_str());
    CHECK(readHomeAssistant(&ns) == 1002);
  }
  // 3. other values: absurd numbers become "unknown", they never reach an int cast or a buffer
  memset((void *)&ns, 0, sizeof ns);
  g_http_response = String(response("120", "1e38", "1e38", "1e38").c_str());
  CHECK(readHomeAssistant(&ns) == 0);
  CHECK(ns.sensSgvMgDl == 120);
  CHECK(strcmp(ns.delta_display, "--") == 0);
  CHECK(strcmp(ns.iob_display, "N/A") == 0);
  CHECK(ns.pump_battery == -1 && ns.sensor_hours == -1 && ns.tir == -1 && ns.reservoir_units == -1);
  g_http_response = String(response("120", "nan", "inf", "-inf").c_str());
  CHECK(readHomeAssistant(&ns) == 0 && strcmp(ns.delta_display, "--") == 0 && strcmp(ns.iob_display, "N/A") == 0);
  // time stamps: ancient, far future or absurd values are not data
  memset((void *)&ns, 0, sizeof ns);
  for (const char *t : {"5", "1e38", "9999999999"}) {
    g_http_response = String(response("120", "0", "1", "5", t).c_str());
    CHECK(readHomeAssistant(&ns) == 1002);
  }
  // sane values still work, also at the limits
  for (const char *v : {"20", "40", "600"}) {
    g_http_response = String(response(v, "-12", "3.5", "100").c_str());
    CHECK(readHomeAssistant(&ns) == 0);
  }
  CHECK(ns.delta_mgdl == -12 && ns.pump_battery == 100 && ns.sensor_hours == 100);
  drawPageMinimed(&ns);
  printf("2/3 reader hardening OK\n");
  puts("HARDENING TESTS PASSED");
  return 0;
}
