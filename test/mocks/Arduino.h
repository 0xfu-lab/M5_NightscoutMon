// Host stand-in for the Arduino core: just enough for the firmware sources under test.
#pragma once
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <math.h>
#include <time.h>
#include <stdarg.h>

typedef bool boolean;
typedef uint8_t byte;
class __FlashStringHelper;
#define PROGMEM
#define pgm_read_byte(a) (*(const uint8_t *)(a))
#define pgm_read_dword(a) (*(const uint32_t *)(a))
#define pgm_read_float(a) (*(const float *)(a))
#define pgm_read_ptr(a) (*(void *const *)(a))
#define memcpy_P memcpy
#define strlen_P strlen
#define strncmp_P strncmp
#define strcmp_P strcmp
#define strncpy_P strncpy
#define F(x) (reinterpret_cast<const __FlashStringHelper *>(x))
#define HEX 16
#define DEC 10
#define PI 3.14159265358979
#define HIGH 1
#define LOW 0
inline void delay(unsigned long) {}

#if !defined(__GLIBC__) || !__GLIBC_PREREQ(2, 38)
inline size_t strlcpy(char *d, const char *s, size_t n) {   // the Arduino core has it, glibc before 2.38 not
  size_t l = strlen(s);
  if (n) { size_t c = l >= n ? n - 1 : l; memcpy(d, s, c); d[c] = 0; }
  return l;
}
#endif

unsigned long millis();

class String {
 public:
  std::string s;
  String() {}
  String(const char *c) : s(c ? c : "") {}
  String(const std::string &c) : s(c) {}
  String(int v) : s(std::to_string(v)) {}
  String(unsigned v) : s(std::to_string(v)) {}
  String(long v) : s(std::to_string(v)) {}
  String(unsigned long v) : s(std::to_string(v)) {}
  String(float v, unsigned dec = 2) { char b[64]; snprintf(b, sizeof b, "%.*f", (int)dec, v); s = b; }
  String(double v, unsigned dec = 2) { char b[64]; snprintf(b, sizeof b, "%.*f", (int)dec, v); s = b; }
  String(char c) : s(1, c) {}
  String(unsigned char v, unsigned base) { char b[20]; snprintf(b, sizeof b, base == 16 ? "%x" : "%u", v); s = b; }
  int length() const { return (int)s.size(); }
  const char *c_str() const { return s.c_str(); }
  char charAt(unsigned i) const { return s[i]; }
  void setCharAt(int i, char c) { s[i] = c; }
  void trim() { size_t a = s.find_first_not_of(" \t\r\n"); size_t b = s.find_last_not_of(" \t\r\n"); s = (a == std::string::npos) ? "" : s.substr(a, b - a + 1); }
  int toInt() const { return atoi(s.c_str()); }
  float toFloat() const { return (float)atof(s.c_str()); }
  bool equals(const char *c) const { return s == c; }
  bool equals(const String &o) const { return s == o.s; }
  bool startsWith(const char *c) const { return s.rfind(c, 0) == 0; }
  bool endsWith(const char *c) const { std::string t = c; return s.size() >= t.size() && s.compare(s.size() - t.size(), t.size(), t) == 0; }
  bool operator==(const char *c) const { return s == c; }
  bool operator>(const String &o) const { return s > o.s; }
  bool operator<(const String &o) const { return s < o.s; }
  int indexOf(const char *c, int from = 0) const { size_t p = s.find(c, from); return p == std::string::npos ? -1 : (int)p; }
  int indexOf(char c, int from = 0) const { size_t p = s.find(c, from); return p == std::string::npos ? -1 : (int)p; }
  String substring(int a, int b = -1) const { return String(b < 0 ? s.substr(a) : s.substr(a, b - a)); }
  void remove(int i, int n = 1) { s.erase(i, n); }
  void replace(const char *f, const char *t) { size_t p = 0; std::string F_ = f, T = t; while ((p = s.find(F_, p)) != std::string::npos) { s.replace(p, F_.size(), T); p += T.size(); } }
  bool concat(const char *c, unsigned int n) { s.append(c, n); return true; }   // used by ArduinoJson
  bool concat(const char *c) { s.append(c); return true; }
  bool reserve(unsigned int n) { s.reserve(n); return true; }
  String &operator=(const char *c) { s = c ? c : ""; return *this; }
  String operator+(const char *c) const { return String(s + c); }
  String operator+(const String &o) const { return String(s + o.s); }
  String &operator+=(const char *c) { s += c; return *this; }
  String &operator+=(const String &o) { s += o.s; return *this; }
  String &operator+=(int v) { s += std::to_string(v); return *this; }
  String &operator+=(unsigned v) { s += std::to_string(v); return *this; }
  String &operator+=(long v) { s += std::to_string(v); return *this; }
  String &operator+=(char c) { s += c; return *this; }
  String &operator+=(float v) { s += String(v).s; return *this; }
};
inline String operator+(const String &a, int v) { return String(a.s + std::to_string(v)); }
inline String operator+(const char *a, const String &b) { return String(std::string(a) + b.s); }

struct SerialMock {
  void println() { puts(""); }
  void println(const char *c) { printf("[ser] %s\n", c); }
  void println(const String &c) { printf("[ser] %s\n", c.c_str()); }
  void println(int v) { printf("[ser] %d\n", v); }
  void println(unsigned v) { printf("[ser] %u\n", v); }
  void println(double v) { printf("[ser] %f\n", v); }
  void print(const char *c) { printf("[ser] %s", c); }
  void print(const String &c) { printf("%s", c.c_str()); }
  void print(int v) { printf("%d", v); }
  void print(double v) { printf("%f", v); }
  void printf(const char *f, ...) { va_list a; va_start(a, f); fputs("[ser] ", stdout); vprintf(f, a); va_end(a); }
};
extern SerialMock Serial;

struct EspMock {
  void restart() { puts("ESP.restart()"); }
  unsigned getFreeHeap() { return 150000; }
};
extern EspMock ESP;

bool getLocalTime(struct tm *t);
