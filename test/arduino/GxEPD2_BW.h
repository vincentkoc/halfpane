#pragma once
#include <Arduino.h>

class GxEPD2_290_GDEY029T94 {
 public:
  GxEPD2_290_GDEY029T94(int16_t, int16_t, int16_t, int16_t) {
    memset(next, 0xFF, sizeof next);
    memset(before, 0xFF, sizeof before);
    memset(shown, 0, sizeof shown);
  }
  void init(uint32_t) {}
  void writeImage(const uint8_t *px, int16_t x, int16_t y, int16_t w, int16_t h) { write(next, px, x, y, w, h); }
  void writeImageAgain(const uint8_t *px, int16_t x, int16_t y, int16_t w, int16_t h) {
    write(before, px, x, y, w, h);
    write(next, px, x, y, w, h);
  }
  void refresh(bool partial) {
    if (partial)
      refresh(0, 0, 128, 296);
    else
      memcpy(shown, next, sizeof shown), fulls++, powered = false;
  }
  void refresh(int16_t x, int16_t y, int16_t w, int16_t h) {
    partials++;
    powered = true;
    for (int row = y; row < y + h; row++)
      for (int i = x / 8; i < (x + w + 7) / 8; i++) {
        uint8_t moved = next[row][i] ^ before[row][i];
        shown[row][i] = (uint8_t)((shown[row][i] & ~moved) | (next[row][i] & moved));
      }
  }
  int seen(int x, int y) const { return shown[x][(127 - y) / 8] >> (7 - (127 - y) % 8) & 1; }
  void powerOff() { powered = false; }
  int fulls = 0, partials = 0;
  bool powered = false;

 private:
  static void write(uint8_t to[296][16], const uint8_t *px, int x, int y, int w, int h) {
    for (int row = 0; row < h; row++)
      for (int i = 0; i < (w + 7) / 8; i++) to[y + row][x / 8 + i] = px[row * ((w + 7) / 8) + i];
  }
  uint8_t next[296][16], before[296][16], shown[296][16];
};
