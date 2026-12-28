#include <Adafruit_SSD1306.h>
#include <Wire.h>
#include <bistable.h>

const int BUTTON = 4;

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
bi_ui ui;
bi_panel panel;
uint32_t memory[512];
uint8_t strip[1024];

int32_t cutoff = 64, mix = 76, wave = 2;
bool running = true;
const char *const waves[] = {"SIN", "TRI", "SAW", "SQR"};

void flush(void *, const bi_rect *r, const uint8_t *px, size_t, int) {
  uint8_t *screen = oled.getBuffer();
  for (int page = 0; page < r->h / 8; page++)
    memcpy(screen + (r->y / 8 + page) * 128 + r->x, px + page * r->w, r->w);
}

void setup() {
  pinMode(BUTTON, INPUT_PULLUP);
  oled.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  panel = bi_panel_oled_128x64();
  panel.flush = flush;
  bi_init(&ui, &panel, memory, sizeof memory, strip, sizeof strip);
}

void loop() {
  static bool was_down = false;
  bool down = digitalRead(BUTTON) == LOW;
  if (down != was_down) {
    bi_button(&ui, down, millis());
    was_down = down;
  }
  bi_begin(&ui, millis());
  bi_auto(&ui, 4, 58, 20);
  bi_knob(&ui, "CUTOFF", &cutoff, 0, 127, NULL);
  bi_fader(&ui, "MIX", &mix, 0, 100, NULL);
  bi_select(&ui, "WAVE", waves, 4, &wave, NULL);
  bi_switch(&ui, "RUN", &running, NULL);
  bi_done(&ui);
  if (bi_end(&ui) == BI_DREW) oled.display();
  delay(15);
}
