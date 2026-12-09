// Home Assistant reader (errors, history, the entity list of a real installation) and the
// Minimed style page. The pages are written as scene_*.log for render_preview.py.
#include "Arduino.h"
#include "M5Stack.h"
#include "HTTPClient.h"
#include "externs.h"
#include "HAClient.h"
#include "UIMinimed.h"
#include <assert.h>
#define CHECK(c) do { if (!(c)) { printf("FAILED line %d: %s\n", __LINE__, #c); return 1; } } while (0)

tConfig cfg; struct NSinfo ns; WiFiMulti WiFiMultiple;
int icon_xpos[3] = {144, 162, 180}, icon_ypos[3] = {0, 0, 0};
extern const unsigned char wifi2_icon16x16[32]; const unsigned char wifi2_icon16x16[32] = {0};
static int errs = 0;
void addErrorLog(int code) { errs++; printf("addErrorLog(%d)\n", code); }
void drawIcon(int16_t, int16_t, const uint8_t *, uint16_t) {}
extern long g_now; void mock_flush();

static const char *HA_OK =
 "{\"s\":[[\"sensor.carelink_mm780g_last_update\",1762250000],"
 "[\"sensor.carelink_mm780g_last_glucose_update\",1762250000],"
 "[\"sensor.carelink_mm780g_timezone\",\"Romance Standard Time\"],"
 "[\"sensor.carelink_mm780g_last_glucose_level_mg_dl\",\"123\"],"
 "[\"sensor.carelink_mm780g_last_glucose_trend\",\"UP\"],"
 "[\"sensor.carelink_mm780g_last_glucose_delta\",\"-6.0\"],"
 "[\"sensor.carelink_mm780g_average_glucose_level_mg_dl\",\"140\"],"
 "[\"sensor.carelink_mm780g_pump_battery_level\",\"75\"],"
 "[\"sensor.carelink_mm780g_reservoir_remaining_units\",\"180.0\"],"
 "[\"sensor.carelink_mm780g_sensor_duration_hours\",\"120\"],"
 "[\"sensor.carelink_mm780g_sensor_time_to_next_calibration_hours\",\"255\"],"
 "[\"sensor.carelink_mm780g_active_insulin\",\"2.35\"],"
 "[\"sensor.carelink_mm780g_time_in_range\",\"81\"],"
 "[\"sensor.carelink_mm780g_above_hyper_limit\",\"15\"],"
 "[\"sensor.carelink_mm780g_below_hypo_limit\",\"unknown\"],"
 "[\"binary_sensor.carelink_mm780g_conduit_pump_in_range\",\"on\"],"
 "[\"binary_sensor.carelink_mm780g_conduit_sensor_in_range\",\"on\"],"
 "[\"sensor.carelink_mm780g_last_alarm\",1762249000]]}";

// the entity list of a real installation: ids without a prefix, integer time stamps, null and 0 states (values made up)
static const char *HA_REAL = R"({"s":[["sensor.last_glucose_level_mmol","7.28"],["sensor.last_glucose_level_mg_dl","131"],
    ["sensor.last_glucose_update",1793825280],["sensor.last_update",1793825581],["sensor.last_glucose_trend","NONE"],
    ["sensor.last_glucose_delta","-1.0"],["sensor.pump_battery_level","75"],["sensor.conduit_battery_level","80"],
    ["sensor.sensor_duration_hours","52"],["sensor.sensor_time_to_next_calibration_hours","255"],["sensor.sensor_duration_minutes","3134"],
    ["sensor.reservoir_level","51"],["sensor.reservoir_remaining_units","153.6"],["sensor.reservoir_amount","300"],
    ["sensor.active_insulin","0.52"],["sensor.last_alarm",1793796504],["sensor.active_basal_pattern","AUTO_BASAL"],
    ["sensor.average_glucose_level_mmol","7.6"],["sensor.average_glucose_level_mg_dl","137"],["sensor.below_hypo_limit","3"],
    ["sensor.above_hyper_limit","17"],["sensor.time_in_range","80"],["sensor.max_auto_basal_rate","0.6747"],
    ["sensor.glucose_below_limit","50"],["sensor.last_meal_marker",1793812695],["sensor.active_notification",0],
    ["sensor.timezone","Central European Standard Time"],["sensor.system_id","redacted"],
    ["binary_sensor.pump_communitation_state","on"],["binary_sensor.sensor_communitation_state","on"],
    ["binary_sensor.conduit_in_range","off"],["binary_sensor.conduit_pump_in_range","on"],["binary_sensor.conduit_sensor_in_range","on"]],
    "t":1793825614,"z":"+0100"})";

static void scene(const char *name) { char f[64]; sprintf(f, "scene_%s.log", name); mock_flush(); rename("draw.log", f); }

int main() {
  setenv("TZ", "UTC", 1); tzset();
  cfg.yellow_low = 4.5; cfg.yellow_high = 9; cfg.red_low = 3.9; cfg.red_high = 11;
  strcpy(cfg.userName, "Name");

  // 1. error paths
  cfg.data_source = 1;
  CHECK(readHomeAssistant(&ns) == 1002 && errs == 1);                       // not configured
  strcpy(cfg.ha_host, "homeassistant.local"); strcpy(cfg.ha_token, "tok");
  g_http_code = 401; CHECK(readHomeAssistant(&ns) == 401);
  g_http_code = 200; g_http_response = "not json"; CHECK(readHomeAssistant(&ns) == 1001);
  g_http_response = "{\"s\":[]}"; CHECK(readHomeAssistant(&ns) == 1002);
  g_http_response = "{\"s\":[[\"sensor.carelink_x_last_glucose_level_mg_dl\",\"unavailable\"]]}"; CHECK(readHomeAssistant(&ns) == 1002);

  // 2. normal read
  g_http_response = HA_OK;
  CHECK(readHomeAssistant(&ns) == 0);
  printf("body: %s\n", g_last_body.c_str());
  CHECK(ns.sensSgvMgDl == 123 && fabs(ns.sensSgv - 123 / 18.0) < 1e-4);
  CHECK(ns.sensTime == 1762250000 && strcmp(ns.sensDir, "SingleUp") == 0 && ns.arrowAngle == -75);
  CHECK(ns.delta_mgdl == -6 && strcmp(ns.delta_display, "-0.3") == 0);
  CHECK(fabs(ns.iob - 2.35) < 1e-6 && (strcmp(ns.iob_displayLine, "IOB: 2.4U") == 0 || strcmp(ns.iob_displayLine, "IOB: 2.3U") == 0));
  CHECK(ns.pump_battery == 75 && ns.reservoir_units == 180 && ns.sensor_hours == 120 && ns.calib_hours == -1);
  CHECK(ns.conduit_ok == 1 && ns.sensor_conn_ok == 1 && ns.tir == 81 && ns.tir_above == 15 && ns.tir_below == -1 && ns.avg_mgdl == 140);
  CHECK(ns.last10sgv[0] > 0 && ns.last10sgv[1] == 0);
  // the same reading again must not shift the history, a new reading must
  readHomeAssistant(&ns); CHECK(ns.last10sgv[1] == 0);
  { std::string t = HA_OK; for (int k = 0; k < 2; k++) t.replace(t.find("1762250000"), 10, "1762250300"); t.replace(t.find("\"123\""), 5, "\"110\"");
    g_http_response = String(t.c_str()); }
  readHomeAssistant(&ns); CHECK(ns.last10sgv[1] > 6.8 && ns.last10sgv[0] < 6.2);
  g_http_response = HA_OK; readHomeAssistant(&ns);                          // back to the first reading for the drawing below
  printf("HA reader OK\n");

  // 2b. the entity list of a real installation
  memset((void *)&ns, 0, sizeof ns);
  g_http_response = HA_REAL;
  CHECK(readHomeAssistant(&ns) == 0);
  CHECK(ns.sensSgvMgDl == 131 && ns.sensTime == 1793825280);                // last_glucose_update, not last_update
  CHECK(ns.delta_mgdl == -1 && ns.arrowAngle == 180);                        // trend NONE: no arrow
  CHECK(ns.pump_battery == 75 && ns.reservoir_units > 153.5 && ns.reservoir_units < 153.7 && ns.sensor_hours == 52 && ns.calib_hours == -1);
  CHECK(ns.tir == 80 && ns.tir_above == 17 && ns.tir_below == 3 && ns.avg_mgdl == 137);   // not the mmol sensors
  CHECK(ns.conduit_ok == 1 && ns.sensor_conn_ok == 1);                       // conduit_pump_in_range is on, conduit_in_range is off
  CHECK(fabs(ns.iob - 0.52) < 1e-6 && strcmp(ns.iob_displayLine, "IOB: 0.5U") == 0);
  { // the same list in the other order: last_update first must not win over last_glucose_update
    std::string t = HA_REAL; std::string a = "[\"sensor.last_glucose_update\",1793825280],", b = "[\"sensor.last_update\",1793825581],";
    t.erase(t.find(a), a.size()); size_t at = t.find(b); t.insert(at + b.size(), a);
    memset((void *)&ns, 0, sizeof ns); g_http_response = String(t.c_str()); CHECK(readHomeAssistant(&ns) == 0 && ns.sensTime == 1793825280); }
  { // and with a prefix in the entity ids
    std::string t = HA_REAL;
    for (size_t at = 0; (at = t.find("sensor.", at)) != std::string::npos; at += 7) {
      if (at >= 7 && t.compare(at - 7, 7, "binary_") == 0) continue;
      t.insert(at + 7, "carelink_mm780g_"); at += 16; }
    memset((void *)&ns, 0, sizeof ns); g_http_response = String(t.c_str()); CHECK(readHomeAssistant(&ns) == 0 && ns.sensSgvMgDl == 131 && ns.pump_battery == 75); }
  printf("2b real entity ids OK\n");

  // 3. drawing scenes
  g_http_response = HA_OK; memset((void *)&ns, 0, sizeof ns); CHECK(readHomeAssistant(&ns) == 0);
  g_now = 1762250100;
  cfg.ui_style = 1; cfg.show_mgdl = 1;
  drawPageMinimed(&ns); scene("ha_mgdl");
  cfg.show_mgdl = 0;
  drawPageMinimed(&ns); scene("ha_mmol");
  ns.sensSgvMgDl = 62; ns.sensSgv = 62 / 18.0; ns.arrowAngle = 90; strcpy(ns.delta_display, "-4"); cfg.show_mgdl = 1;
  g_now = 1762250100 + 20 * 60;
  drawPageMinimed(&ns); scene("low_old");
  ns.sensSgvMgDl = 245; ns.sensSgv = 245 / 18.0; ns.arrowAngle = -90; strcpy(ns.delta_display, "+9"); g_now = 1762250100 + 60;
  drawPageMinimed(&ns); scene("high");
  cfg.data_source = 0; cfg.show_COB_IOB = 1; ns.arrowAngle = 0; strcpy(ns.cob_display, "12"); strcpy(ns.iob_display, "1.2"); ns.sensSgvMgDl = 105; ns.sensSgv = 105 / 18.0;
  drawPageMinimed(&ns); scene("nightscout");
  puts("ALL OK");
  return 0;
}
