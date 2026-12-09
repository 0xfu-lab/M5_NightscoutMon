#pragma once
#include "WiFi.h"
#include "HTTPClient.h"
enum t_httpUpdate_return { HTTP_UPDATE_FAILED, HTTP_UPDATE_NO_UPDATES, HTTP_UPDATE_OK };
struct HttpUpdateMock {
  t_httpUpdate_return update(WiFiClient &, const char *) { return HTTP_UPDATE_NO_UPDATES; }
  t_httpUpdate_return update(WiFiClient &, String) { return HTTP_UPDATE_NO_UPDATES; }
  void rebootOnUpdate(bool) {}
  String getLastErrorString() { return String(); }
  int getLastError() { return 0; }
};
extern HttpUpdateMock httpUpdate;
