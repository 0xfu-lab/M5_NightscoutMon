#pragma once
#include "Arduino.h"
class Adafruit_NeoPixel {
 public:
  void show() {}
  void clear() {}
  void setPin(int) {}
  void updateLength(int) {}
  void begin() {}
  void setBrightness(int) {}
  void setPixelColor(int, int) {}
  void setPixelColor(int, int, int, int) {}
};
