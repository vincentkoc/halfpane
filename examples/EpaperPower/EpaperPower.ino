#include <GxEPD2_BW.h>
#include <halfpane.h>

const int PIN_CS = 5, PIN_DC = 17, PIN_RST = 16, PIN_BUSY = 4;

GxEPD2_290_GDEY029T94 epd(PIN_CS, PIN_DC, PIN_RST, PIN_BUSY);
hp_ui ui;
hp_panel panel;
uint32_t memory[512];
uint8_t strip[37 * 16];
uint8_t turned[296];

int32_t history[48];

void flush(void *, const hp_rect *r, const uint8_t *px, size_t, int plane) {
  const int stride = (r->w + 7) / 8;
  for (int y = 0; y < r->h; y += 8) {
    const int rows = min(8, r->h - y);
    memset(turned, 0xFF, r->w);
    for (int x = 0; x < r->w; x++)
      for (int k = 0; k < rows; k++)
        if (!(px[(y + k) * stride + x / 8] & (0x80 >> (x & 7)))) turned[x] &= ~(0x80 >> (7 - k));
    const int left = 128 - (r->y + y) - 8;
    if (plane == HP_PLANE_OLD)
      epd.writeImageAgain(turned, left, r->x, 8, r->w);
    else
      epd.writeImage(turned, left, r->x, 8, r->w);
  }
}

void refresh(void *, const hp_rect *r, int mode) {
  if (mode == HP_REFRESH_FULL)
    epd.refresh(false);
  else
    epd.refresh(128 - r->y - r->h, r->x, r->h, r->w);
  epd.powerOff();
}

int32_t readBattery() { return 82; }
int32_t readSolar() { return 1240; }

void setup() {
  epd.init(115200);
  panel = hp_panel_epd_296x128();
  panel.flush = flush;
  panel.refresh = refresh;
  hp_init(&ui, &panel, memory, sizeof memory, strip, sizeof strip);
}

void loop() {
  static uint32_t sampled = 0;
  static int32_t battery = readBattery(), solar = readSolar();
  if (millis() - sampled >= 60000) {
    sampled = millis();
    battery = readBattery();
    solar = readSolar();
    memmove(history, history + 1, sizeof history - sizeof history[0]);
    history[47] = solar;
  }
  hp_opt percent = {}, watts = {};
  percent.unit = "%";
  watts.unit = "W";
  watts.ink = HP_B;
  watts.history = history;
  watts.history_len = 48;
  hp_begin(&ui, millis());
  hp_auto(&ui, 2, 100, 40);
  hp_meter(&ui, "BATTERY", battery, 0, 100, &percent);
  hp_meter(&ui, "SOLAR", solar, 0, 2000, &watts);
  hp_done(&ui);
  hp_end(&ui);
  delay(min(hp_wake_ms(&ui), (uint32_t)1000));
}
