#pragma once
#include <Arduino.h>
#include <Wire.h>

enum { SSD1306_SWITCHCAPVCC = 2 };

class Adafruit_SSD1306 {
 public:
  Adafruit_SSD1306(uint8_t, uint8_t, TwoWire *, int8_t) {}
  bool begin(uint8_t, uint8_t) { return true; }
  uint8_t *getBuffer() { return next; }
  void display() { memcpy(shown, next, sizeof shown); }
  int seen(int x, int y) const { return shown[y / 8 * 128 + x] >> (y & 7) & 1; }

 private:
  uint8_t next[1024] = {}, shown[1024] = {};
};
