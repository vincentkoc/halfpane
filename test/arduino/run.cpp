#include SKETCH

#include <Wire.h>
#include <stdio.h>
#include <stdlib.h>

TwoWire Wire;

static uint32_t now_ms = 1000;
static int held = -1;
static uint16_t want[320][320];

uint32_t millis() { return now_ms; }
void delay(uint32_t ms) { now_ms += ms; }
void pinMode(int, int) {}
int digitalRead(int pin) { return pin == held ? LOW : HIGH; }

static void draw_plain(void *, const hp_rect *r, const uint8_t *px, size_t, int plane) {
  if (plane != HP_PLANE_NEW) return;
  for (int y = 0; y < r->h; y++)
    for (int x = 0; x < r->w; x++) {
      int v;
      if (panel.format == HP_FMT_1V)
        v = px[y / 8 * r->w + x] >> (y & 7) & 1;
      else if (panel.format == HP_FMT_1H)
        v = px[y * ((r->w + 7) / 8) + x / 8] >> (7 - (x & 7)) & 1;
      else
        v = px[(y * r->w + x) * 2] << 8 | px[(y * r->w + x) * 2 + 1];
      want[r->y + y][r->x + x] = (uint16_t)v;
    }
}

void run(uint32_t ms) {
  for (uint32_t end = now_ms + ms; now_ms < end;) loop();
}

void press(int pin, uint32_t ms) {
  held = pin;
  run(ms);
  held = -1;
  run(100);
}

static void check(bool ok, const char *what) {
  if (ok) return;
  fprintf(stderr, "%s: %s\n", SKETCH, what);
  exit(1);
}

#include DRIVE

int main() {
  setup();
  run(500);
  drive();
  void (*real)(void *, const hp_rect *, const uint8_t *, size_t, int) = panel.flush;
  panel.flush = draw_plain;
  hp_invalidate(&ui);
  loop();
  panel.flush = real;
  int marks = 0;
  for (int y = 0; y < panel.h; y++)
    for (int x = 0; x < panel.w; x++) {
      check(DISPLAY.seen(x, y) == want[y][x], "the panel shows something else than Halfpane drew");
      marks += want[y][x] != want[0][0];
    }
  check(marks > 200, "the screen is empty");
  printf("ok %s\n", SKETCH);
}
