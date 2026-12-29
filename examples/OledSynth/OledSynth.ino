#include <Adafruit_SSD1306.h>
#include <Wire.h>
#include <bistable.h>

const int BUTTON = 4;

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
hp_ui ui;
hp_panel panel;
uint32_t memory[512];
uint8_t strip[1024];

int32_t cutoff = 64, mix = 76, wave = 2;
bool running = true;
const char *const waves[] = {"SIN", "TRI", "SAW", "SQR"};

void flush(void *, const hp_rect *r, const uint8_t *px, size_t, int) {
  uint8_t *screen = oled.getBuffer();
  for (int page = 0; page < r->h / 8; page++)
    memcpy(screen + (r->y / 8 + page) * 128 + r->x, px + page * r->w, r->w);
}

void setup() {
  pinMode(BUTTON, INPUT_PULLUP);
  oled.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  panel = hp_panel_oled_128x64();
  panel.flush = flush;
  hp_init(&ui, &panel, memory, sizeof memory, strip, sizeof strip);
}

void loop() {
  static bool was_down = false;
  bool down = digitalRead(BUTTON) == LOW;
  if (down != was_down) {
    hp_button(&ui, down, millis());
    was_down = down;
  }
  hp_begin(&ui, millis());
  hp_auto(&ui, 4, 58, 20);
  hp_knob(&ui, "CUTOFF", &cutoff, 0, 127, NULL);
  hp_fader(&ui, "MIX", &mix, 0, 100, NULL);
  hp_select(&ui, "WAVE", waves, 4, &wave, NULL);
  hp_switch(&ui, "RUN", &running, NULL);
  hp_done(&ui);
  if (hp_end(&ui) == HP_DREW) oled.display();
  delay(15);
}
