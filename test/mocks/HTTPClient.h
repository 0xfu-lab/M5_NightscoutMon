// Host stand-in for HTTPClient: the answer is g_http_code / g_http_response, the last POST body is kept.
#pragma once
#include "Arduino.h"
#define HTTP_CODE_OK 200
extern String g_http_response;
extern int g_http_code;
extern String g_last_body;
class HTTPClient {
 public:
  void setConnectTimeout(int) {}
  void setTimeout(int) {}
  bool begin(const char *u) { printf("[http] begin %s\n", u); return true; }
  void addHeader(const char *k, const String &v) { printf("[http] header %s: %s\n", k, k[0] == 'A' ? "Bearer ***" : v.c_str()); }
  int GET() { return g_http_code; }
  int POST(const String &b) { g_last_body = b; return g_http_code; }
  String getString() { return g_http_response; }
  void end() {}
};
