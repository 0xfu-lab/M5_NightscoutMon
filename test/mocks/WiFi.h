// Host stand-in for WiFi: the SSIDs "seen in the air" are the string g_evil_ssid (tests put HTML in it).
#pragma once
#include "Arduino.h"
#include "IPAddress.h"
#include <string>
#define WL_CONNECTED 3
extern std::string g_evil_ssid;
struct WiFiMockT {
  IPAddress localIP() { return IPAddress(); }
  int status() { return 3; }
  int scanNetworks() { return 2; }
  String SSID(int) { return String(g_evil_ssid.c_str()); }
  String SSID() { return String(g_evil_ssid.c_str()); }
  void macAddress(unsigned char *m) { for (int i = 0; i < 6; i++) m[i] = i; }
  String macAddress() { return String("00:11:22:33:44:55"); }
  void softAPdisconnect(bool) {}
};
extern WiFiMockT WiFi;
class WiFiClient {};
