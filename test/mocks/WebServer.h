// Host stand-in for the web server: tests set the request arguments and read the page that was sent.
#pragma once
#include "Arduino.h"
#include <vector>
#include <utility>
#define HTTP_GET 1
#define HTTP_POST 3
class WebServer {
 public:
  std::vector<std::pair<std::string, std::string>> a;
  std::string last;
  String uri() { return String("/"); }
  int method() { return HTTP_GET; }
  int args() { return (int)a.size(); }
  String argName(int i) { return String(a[i].first); }
  String arg(int i) { return String(a[i].second); }
  void send(int, const char *, const String &b) { last = b.s; }
  void clear() { a.clear(); last.clear(); }
};
