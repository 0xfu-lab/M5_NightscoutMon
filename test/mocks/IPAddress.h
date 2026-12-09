#pragma once
#include "Arduino.h"
class IPAddress {
  uint8_t b[4] = {0, 0, 0, 0};
 public:
  IPAddress() {}
  IPAddress(int, int, int, int) {}
  uint8_t &operator[](int i) { return b[i]; }
};
