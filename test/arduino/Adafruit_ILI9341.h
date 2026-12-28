#pragma once
#include <Arduino.h>

class Adafruit_ILI9341 {
 public:
  Adafruit_ILI9341(int8_t, int8_t) {}
  void begin() {}
  void setRotation(uint8_t) {}
  void startWrite() { open = true; }
  void endWrite() { open = false; }
  void setAddrWindow(uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
    left = x, top = y, wide = w, high = h, at = 0;
  }
  void SPI_WRITE16(uint16_t color) {
    int x = left + at % wide, y = top + at / wide;
    if (open && at < wide * high && x < 320 && y < 240) shown[y][x] = color;
    at++;
  }
  int seen(int x, int y) const { return shown[y][x]; }

 private:
  uint16_t shown[240][320] = {};
  int left = 0, top = 0, wide = 1, high = 1, at = 0;
  bool open = false;
};
