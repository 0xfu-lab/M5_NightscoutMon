// Configuration and web pages: INI parsing, saving and reloading, the pages and forms, HTML escaping,
// secrets (never in a form; empty keeps, a checkbox removes) and the request values that come from outside.
// Run under AddressSanitizer and UBSan (the Makefile does).
#include "Arduino.h"
#include "M5Stack.h"
#include "SD.h"
#include "WiFi.h"
#include "HTTPClient.h"
#include "WebServer.h"
#include "Preferences.h"
#include "externs.h"
#include "M5NSWebConfig.h"
#include "IniFile.h"
#include <unistd.h>
#include <sys/stat.h>
#include <string>
#include <vector>

// ---- things the firmware normally defines in M5_NightscoutMon.ino ----
tConfig cfg; struct NSinfo ns; WiFiMulti WiFiMultiple; WebServer w3srv;
boolean mDNSactive = false; int dispPage = 0, maxPage = 3; uint8_t lcdBrightness = 50; int rcnt = 0;
String M5NSversion("test"); Adafruit_NeoPixel pixels; MicroDot MD;
int8_t getBatteryLevel() { return 100; } void draw_page() {} void setPageIconPos(int) {}
MicroDot::MicroDot(uint8_t) {} void MicroDot::begin() {} void MicroDot::clear() {} void MicroDot::writeString(const char *) {}
void MicroDot::setBrightness(uint8_t) {}
void lcdSetBrightness(uint8_t) {}
extern void readConfiguration(const char *, tConfig *); extern void saveConfigToFlash(tConfig *); extern void readConfigFromFlash(tConfig *);
extern std::string g_sd_root;

static std::string slurp(const std::string &p) { FILE *f = fopen(p.c_str(), "rb"); std::string s; if (!f) return s; char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) s.append(b, n); fclose(f); return s; }
static void args(std::initializer_list<std::pair<const char *, const char *>> l) { w3srv.clear(); for (auto &p : l) w3srv.a.push_back({p.first, p.second}); }
static size_t count(const std::string &text, const std::string &what) { size_t n = 0, at = 0; while ((at = text.find(what, at)) != std::string::npos) { n++; at += what.size(); } return n; }
#define CHECK(c) do { if (!(c)) { printf("FAILED line %d: %s\n", __LINE__, #c); return 1; } } while (0)

int main() {
  char dir[] = "/tmp/m5nsXXXXXX"; if (!mkdtemp(dir)) return 2; g_sd_root = dir;
  std::string token(183, 'a'); for (int i = 0; i < 183; i += 7) token[i] = '.'; token[10] = 'Z';
  // INI with a long token line in the middle, keys after it must still be read
  std::string ini = "[config]\r\nnightscout = site.herokuapp.com\r\nname = Test\r\ndata_source = homeassistant\r\nha_host = ha.local\r\nha_port = 8124\r\nha_token = " + token +
                    "\r\nui_style = 1\r\nshow_mgdl = 1\r\ndefault_page = 2\r\nyellow_low = 70\r\n";
  { FILE *f = fopen((g_sd_root + "/M5NS.INI").c_str(), "wb"); fwrite(ini.data(), 1, ini.size(), f); fclose(f); }

  // 1. INI parsing
  readConfiguration("/M5NS.INI", &cfg);
  CHECK(cfg.data_source == 1); CHECK(strcmp(cfg.ha_host, "ha.local") == 0); CHECK(cfg.ha_port == 8124);
  CHECK(token == cfg.ha_token); CHECK(cfg.ui_style == 1);
  CHECK(cfg.show_mgdl == 1); CHECK(cfg.default_page == 2);                   // keys after the long token line
  CHECK(strcmp(cfg.url, "site.herokuapp.com") == 0);
  printf("1 INI parsing (long token) OK\n");

  // 2. defaults when the keys are missing
  { std::string i2 = "[config]\r\nnightscout = x.y\r\nname = N\r\n"; FILE *f = fopen((g_sd_root + "/M5NS2.INI").c_str(), "wb"); fwrite(i2.data(), 1, i2.size(), f); fclose(f);
    tConfig c2; memset((void *)&c2, 0, sizeof c2); readConfiguration("/M5NS2.INI", &c2);
    CHECK(c2.data_source == 0 && c2.ui_style == 0 && c2.ha_port == 8123 && c2.ha_host[0] == 0 && c2.ha_token[0] == 0); }
  printf("2 defaults OK\n");

  // 3. root page: shows the settings, never the token
  w3srv.clear(); handleRoot();
  CHECK(w3srv.last.find("Data source: <b>Home Assistant (Carelink)") != std::string::npos);
  CHECK(w3srv.last.find("ha.local:8124, token set") != std::string::npos);
  CHECK(w3srv.last.find("First page style: <b>Minimed Monitor") != std::string::npos);
  CHECK(w3srv.last.find(token) == std::string::npos);
  printf("3 root page OK\n");

  // 4. switches
  ns.sensTime = 12345; ns.last10sgv[0] = 5.5; rcnt = 0;
  args({{"param", "data_source"}}); handleSwitchConfig();
  CHECK(cfg.data_source == 0 && ns.sensTime == 0 && ns.last10sgv[0] == 0 && rcnt == 4);
  args({{"param", "data_source"}}); handleSwitchConfig(); CHECK(cfg.data_source == 1);
  args({{"param", "ui_style"}}); handleSwitchConfig(); CHECK(cfg.ui_style == 0);
  args({{"param", "ui_style"}}); handleSwitchConfig(); CHECK(cfg.ui_style == 1);
  printf("4 switches OK\n");

  // 5. edit form: the token field is a password field and empty
  args({{"param", "HA"}}); handleEditConfigItem();
  CHECK(w3srv.last.find("name=\"ha_host\" value=\"ha.local\"") != std::string::npos);
  CHECK(w3srv.last.find("name=\"ha_port\" value=\"8124\"") != std::string::npos);
  CHECK(w3srv.last.find("type=\"password\" name=\"ha_token\" value=\"\"") != std::string::npos);
  CHECK(w3srv.last.find("leave empty to keep") != std::string::npos);
  CHECK(w3srv.last.find(token) == std::string::npos);
  printf("5 edit form OK\n");

  // 6. submit: host trimmed, empty token keeps the old one, bad port falls back
  args({{"ha_host", "  newhost.local "}, {"ha_port", "99999"}, {"ha_token", ""}, {"Submit", "OK"}}); handleGetEditConfigItem();
  CHECK(strcmp(cfg.ha_host, "newhost.local") == 0); CHECK(cfg.ha_port == 8123); CHECK(token == cfg.ha_token);
  args({{"ha_host", "h2"}, {"ha_port", "8300"}, {"ha_token", "  newtoken "}}); handleGetEditConfigItem();
  CHECK(cfg.ha_port == 8300 && strcmp(cfg.ha_token, "newtoken") == 0 && strcmp(cfg.ha_host, "h2") == 0);
  std::string big(300, 'x'); args({{"ha_token", big.c_str()}}); handleGetEditConfigItem();     // a token of the maximum length is stored without overflow
  CHECK(strlen(cfg.ha_token) == 255);
  printf("6 submit OK\n");

  // 7. save to INI (+ flash) and read everything back
  strcpy(cfg.ha_token, token.c_str()); strcpy(cfg.ha_host, "ha.local"); cfg.ha_port = 8124; cfg.data_source = 1; cfg.ui_style = 1; cfg.show_mgdl = 1;
  w3srv.clear(); handleSaveConfig();
  std::string saved = slurp(g_sd_root + "/M5NS.INI");
  CHECK(saved.find("data_source = homeassistant\r\n") != std::string::npos);
  CHECK(saved.find("ui_style = 1\r\n") != std::string::npos);
  CHECK(saved.find("ha_host = ha.local\r\n") != std::string::npos && saved.find("ha_port = 8124\r\n") != std::string::npos);
  CHECK(saved.find("ha_token = " + token + "\r\n") != std::string::npos);
  tConfig c3; memset((void *)&c3, 0, sizeof c3); readConfiguration("/M5NS.INI", &c3);
  CHECK(c3.data_source == 1 && c3.ui_style == 1 && strcmp(c3.ha_host, "ha.local") == 0 && c3.ha_port == 8124 && token == c3.ha_token && c3.show_mgdl == 1);
  tConfig c4; memset((void *)&c4, 0, sizeof c4); readConfigFromFlash(&c4);                     // flash copy written by the same save
  CHECK(c4.data_source == 1 && c4.ui_style == 1 && strcmp(c4.ha_host, "ha.local") == 0 && c4.ha_port == 8124 && token == c4.ha_token);
  printf("7 save + reload (INI and flash) OK\n");

  // 8. Nightscout mode without Home Assistant settings must not write empty Home Assistant lines
  cfg.data_source = 0; cfg.ha_host[0] = 0; cfg.ha_token[0] = 0; cfg.ui_style = 0;
  handleSaveConfig(); saved = slurp(g_sd_root + "/M5NS.INI");
  CHECK(saved.find("data_source = nightscout") != std::string::npos && saved.find("ha_host") == std::string::npos && saved.find("ha_token") == std::string::npos);
  printf("8 nightscout save OK\n");

  // 9. a host name with HTML in it must not break out of the page or its attribute
  strcpy(cfg.ha_host, "\"><script>alert(1)</script>'x&y");
  w3srv.clear(); handleRoot();
  CHECK(w3srv.last.find("<script>") == std::string::npos);
  CHECK(w3srv.last.find("&quot;&gt;&lt;script&gt;alert(1)&lt;/script&gt;&#39;x&amp;y") != std::string::npos);
  args({{"param", "HA"}}); handleEditConfigItem();
  CHECK(w3srv.last.find("<script>") == std::string::npos);
  CHECK(w3srv.last.find("value=\"&quot;&gt;&lt;script&gt;") != std::string::npos);
  printf("9 HTML escaping OK\n");

  // 10. every value that ends up in a page is escaped: configuration values, SSIDs seen in the air
  //     and the text of the update server (plain HTTP, so anybody on the way can change it)
  for (const char *evil : {"\"><script>alert(1)</script>'&", "\" onmouseover=\"alert(1)"}) {
    bool script = strstr(evil, "<script>") != nullptr;
    strlcpy(cfg.userName, evil, sizeof(cfg.userName)); strlcpy(cfg.url, evil, sizeof(cfg.url)); strlcpy(cfg.token, evil, sizeof(cfg.token));
    strlcpy(cfg.deviceName, evil, sizeof(cfg.deviceName)); strlcpy(cfg.restart_at_time, evil, sizeof(cfg.restart_at_time));
    strlcpy(cfg.ha_host, evil, sizeof(cfg.ha_host)); strlcpy(cfg.bootPic, evil, sizeof(cfg.bootPic));
    for (int i = 0; i < 3; i++) { strlcpy(cfg.wlanssid[i], evil, 64); strlcpy(cfg.wlanpass[i], evil, 64); }
    strlcpy(ns.sensDir, evil, sizeof(ns.sensDir));
    g_evil_ssid = evil;
    g_http_code = 200; g_http_response = String(evil);                                           // update.inf and whatsnew.txt
    std::vector<std::string> pages;
    w3srv.clear(); handleRoot(); pages.push_back(w3srv.last);
    const char *params[] = {"userName", "NSurl", "deviceName", "restartAt", "wlans", "HA", "timeZoneDST"};
    for (const char *param : params) { args({{"param", param}}); handleEditConfigItem(); pages.push_back(w3srv.last); }
    g_http_response = String((std::string("z") + evil).c_str()); w3srv.clear(); handleUpdate(); pages.push_back(w3srv.last);   // newer version
    g_http_response = String(evil); w3srv.clear(); handleUpdate(); pages.push_back(w3srv.last);                                // not newer
    w3srv.clear(); handleSaveConfig(); pages.push_back(w3srv.last);
    args({{"param", "show_mgdl"}}); handleSwitchConfig(); pages.push_back(w3srv.last);
    args({{"userName", evil}}); handleGetEditConfigItem(); pages.push_back(w3srv.last);
    for (size_t i = 0; i < pages.size(); i++) {
      if (script) CHECK(pages[i].find("<script") == std::string::npos);
      else CHECK(pages[i].find("\" onmouseover=") == std::string::npos);        // would end the attribute and add an event handler
    }
    CHECK(pages[0].find("<b>") != std::string::npos);                          // the real markup is still there
    if (script) {
      CHECK(pages[0].find("&quot;&gt;&lt;script&gt;alert(1)&lt;/script&gt;&#39;&amp;") != std::string::npos);   // shown, but as text
      CHECK(pages[1].find("value=\"&quot;&gt;&lt;script&gt;") != std::string::npos);
    }
    g_http_code = 404; g_http_response = String();
  }
  printf("10 all fields escaped OK\n");

  // 11. secrets are never in a form; an empty field keeps the old value, a checkbox removes it
  memset((void *)&cfg.wlanssid, 0, sizeof cfg.wlanssid); memset((void *)&cfg.wlanpass, 0, sizeof cfg.wlanpass);
  strcpy(cfg.userName, "Name"); strcpy(cfg.url, "site.example"); strcpy(cfg.ha_host, "ha.local");
  strcpy(cfg.token, "nstoken123"); strcpy(cfg.ha_token, "hatoken456");
  strcpy(cfg.wlanssid[1], "net1"); strcpy(cfg.wlanpass[1], "pw1secret");
  strcpy(cfg.wlanssid[2], "net2");                                             // open network
  g_evil_ssid = "scanned";
  args({{"param", "NSurl"}}); handleEditConfigItem(); std::string form = w3srv.last;
  CHECK(form.find("nstoken123") == std::string::npos);
  CHECK(form.find("type=\"password\" name=\"token\" value=\"\"") != std::string::npos);
  CHECK(form.find("name=\"token_clear\"") != std::string::npos);
  args({{"param", "HA"}}); handleEditConfigItem(); form = w3srv.last;
  CHECK(form.find("hatoken456") == std::string::npos && form.find("name=\"ha_token_clear\"") != std::string::npos);
  args({{"param", "wlans"}}); handleEditConfigItem(); form = w3srv.last;
  CHECK(form.find("pw1secret") == std::string::npos);
  CHECK(form.find("name=\"wlanpass1\" value=\"\"") != std::string::npos);
  CHECK(form.find("name=\"wlannopass1\"") != std::string::npos);                // row 1 has a password to remove
  CHECK(form.find("name=\"wlannopass2\"") == std::string::npos);                // row 2 has none
  CHECK(form.find("(open network)") != std::string::npos);
  w3srv.clear(); handleRoot(); CHECK(w3srv.last.find("pw1secret") == std::string::npos);

  // tokens: empty keeps, typed replaces, the checkbox removes, a typed value wins over the checkbox
  args({{"url", "site.example"}, {"token", ""}}); handleGetEditConfigItem(); CHECK(strcmp(cfg.token, "nstoken123") == 0);
  args({{"token", "  newtoken "}}); handleGetEditConfigItem(); CHECK(strcmp(cfg.token, "newtoken") == 0);
  args({{"token", ""}, {"token_clear", "1"}}); handleGetEditConfigItem(); CHECK(cfg.token[0] == 0);
  strcpy(cfg.token, "keepme"); args({{"token_clear", "1"}, {"token", "typed"}}); handleGetEditConfigItem(); CHECK(strcmp(cfg.token, "typed") == 0);
  args({{"ha_token", ""}, {"ha_token_clear", "1"}}); handleGetEditConfigItem(); CHECK(cfg.ha_token[0] == 0);
  strcpy(cfg.ha_token, "hatoken456");
  args({{"ha_token", ""}}); handleGetEditConfigItem(); CHECK(strcmp(cfg.ha_token, "hatoken456") == 0);

  // WiFi rows: the same SSID with an empty password keeps the password
  args({{"wlanssid1", "net1"}, {"wlanpass1", ""}}); handleGetEditConfigItem();
  CHECK(strcmp(cfg.wlanssid[1], "net1") == 0 && strcmp(cfg.wlanpass[1], "pw1secret") == 0);
  CHECK(w3srv.last.find("WLAN PASS [1] unchanged") != std::string::npos);
  args({{"wlanpass1", "newpw"}, {"wlanssid1", "net1"}}); handleGetEditConfigItem();           // the order of the fields does not matter
  CHECK(strcmp(cfg.wlanpass[1], "newpw") == 0);
  CHECK(w3srv.last.find("newpw") == std::string::npos && w3srv.last.find("*****") != std::string::npos);
  args({{"wlanssid1", "net1"}, {"wlanpass1", ""}, {"wlannopass1", "1"}}); handleGetEditConfigItem();
  CHECK(cfg.wlanpass[1][0] == 0 && strcmp(cfg.wlanssid[1], "net1") == 0);
  strcpy(cfg.wlanpass[1], "pw1secret");
  args({{"wlanssid1", "othernet"}, {"wlanpass1", ""}}); handleGetEditConfigItem();             // another network: no old password
  CHECK(strcmp(cfg.wlanssid[1], "othernet") == 0 && cfg.wlanpass[1][0] == 0);
  strcpy(cfg.wlanssid[1], "net1"); strcpy(cfg.wlanpass[1], "pw1secret");
  args({{"wlanssid1", "net1"}, {"wlanpass1", ""}, {"wlanssid2", "net2"}, {"wlanpass2", "p2"}}); handleGetEditConfigItem();
  CHECK(strcmp(cfg.wlanpass[1], "pw1secret") == 0 && strcmp(cfg.wlanpass[2], "p2") == 0);
  std::string longpw(100, 'p'); args({{"wlanssid3", "n3"}, {"wlanpass3", longpw.c_str()}}); handleGetEditConfigItem();
  CHECK(strlen(cfg.wlanpass[3]) == 63 && strcmp(cfg.wlanssid[3], "n3") == 0);

  // row numbers come from the request: nothing outside 0..9, no number at all, or text must be written
  tConfig before = cfg;
  args({{"wlanssid99", "x"}, {"wlanpass99", "x"}, {"wlannopass99", "1"}, {"wlanssid-1", "x"}, {"wlanpass-3", "x"},
        {"wlanssid10", "x"}, {"wlanssid", "x"}, {"wlanpass", "x"}, {"wlannopass", "1"}, {"wlanssidabc", "x"}}); handleGetEditConfigItem();
  CHECK(memcmp(&before.wlanssid, &cfg.wlanssid, sizeof cfg.wlanssid) == 0 && memcmp(&before.wlanpass, &cfg.wlanpass, sizeof cfg.wlanpass) == 0);
  // a scanned SSID with HTML is shown as text on the confirmation page
  args({{"wlanssid4", "<b>x</b>"}}); handleGetEditConfigItem(); CHECK(w3srv.last.find("<b>x</b>") == std::string::npos && w3srv.last.find("&lt;b&gt;x&lt;/b&gt;") != std::string::npos);
  printf("11 secrets stay out of the forms OK\n");

  // 12. the Nightscout link: the shown text has no token, the link target keeps working
  strcpy(cfg.url, "site.example"); strcpy(cfg.token, "SECRET123");
  g_http_code = 404; g_http_response = String();
  w3srv.clear(); handleRoot(); std::string root = w3srv.last;
  CHECK(root.find("<a href=\"https://site.example?token=SECRET123\"><b>https://site.example</b></a>") != std::string::npos);
  CHECK(root.find("<b>https://site.example</b>") != std::string::npos);
  CHECK(count(root, "SECRET123") == 1);                                         // the token appears only in the link target, not as text anywhere
  strcpy(cfg.url, "http://site.example/path?x=1");
  w3srv.clear(); handleRoot();
  CHECK(w3srv.last.find("href=\"http://site.example/path?x=1&amp;token=SECRET123\"><b>http://site.example/path?x=1</b>") != std::string::npos);
  strlcpy(cfg.url, std::string(127, 'u').c_str(), sizeof cfg.url); strlcpy(cfg.token, std::string(63, 't').c_str(), sizeof cfg.token);
  w3srv.clear(); handleRoot(); CHECK(w3srv.last.find(std::string(63, 't')) != std::string::npos);   // the longest url and token fit (the sanitizer would stop the test otherwise)
  cfg.token[0] = 0; strcpy(cfg.url, "site.example"); w3srv.clear(); handleRoot();                    // no token configured: a plain link
  CHECK(w3srv.last.find("<a href=\"https://site.example\"><b>https://site.example</b></a>") != std::string::npos);
  g_http_code = 200; g_http_response = String("line1\r\nline <i>2</i>"); w3srv.clear(); handleRoot();    // the news text keeps its line breaks, its own markup is shown as text
  CHECK(w3srv.last.find("line1<br />\r\nline &lt;i&gt;2&lt;/i&gt;") != std::string::npos);
  CHECK(w3srv.last.find("&lt;br") == std::string::npos);
  g_http_code = 404; g_http_response = String();
  printf("12 Nightscout link OK\n");

  puts("ALL WEB/CONFIG TESTS PASSED");
  return 0;
}
