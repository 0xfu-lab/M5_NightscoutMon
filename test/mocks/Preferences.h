// Host stand-in for the flash settings: values live in the map g_flash.
#pragma once
#include "Arduino.h"
#include <map>
extern std::map<std::string, std::string> g_flash;
class Preferences {
 public:
  bool begin(const char *, bool) { return true; }
  void end() {}
  void clear() { g_flash.clear(); }
  size_t getString(const char *k, char *out, size_t n) {
    auto it = g_flash.find(k);
    if (it == g_flash.end()) { if (n) out[0] = 0; return 0; }
    strlcpy(out, it->second.c_str(), n);
    return it->second.size();
  }
  String getString(const char *k) { auto it = g_flash.find(k); return String(it == g_flash.end() ? "" : it->second); }
  int getInt(const char *k, int d) { auto it = g_flash.find(k); return it == g_flash.end() ? d : atoi(it->second.c_str()); }
  long getLong64(const char *k, long d) { return getInt(k, (int)d); }
  bool getBool(const char *k, bool d) { return getInt(k, d) != 0; }
  float getFloat(const char *k, float d) { auto it = g_flash.find(k); return it == g_flash.end() ? d : (float)atof(it->second.c_str()); }
  size_t putString(const char *k, const char *v) { g_flash[k] = v; return strlen(v); }
  size_t putInt(const char *k, int v) { g_flash[k] = std::to_string(v); return 4; }
  size_t putFloat(const char *k, float v) { g_flash[k] = std::to_string(v); return 4; }
  size_t putBool(const char *k, bool v) { return putInt(k, v); }
  size_t putLong64(const char *k, long v) { return putInt(k, (int)v); }
};
