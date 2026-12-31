#include <Adafruit_ILI9341.h>
#include <SPI.h>
#include <Halfpane.h>

const int CS = 10, DC = 9, NEXT = 2, OK = 3;

Adafruit_ILI9341 tft(CS, DC);
hp_ui ui;
hp_panel panel;
uint32_t memory[512];
uint8_t strip[320 * 2 * 8];

int32_t target = 220, mode = 1;
bool fan = false;
const char *const modes[] = {"OFF", "HEAT", "COOL", "AUTO"};

void flush(void *, const hp_rect *r, const uint8_t *px, size_t len, int) {
  tft.startWrite();
  tft.setAddrWindow(r->x, r->y, r->w, r->h);
  for (size_t i = 0; i < len; i += 2) tft.SPI_WRITE16((uint16_t)(px[i] << 8 | px[i + 1]));
  tft.endWrite();
}

int32_t readTemperature() { return 215; }
void save(int32_t) {}

void key(int pin, int which, bool &was) {
  bool down = digitalRead(pin) == LOW;
  if (down && !was) hp_key(&ui, which);
  was = down;
}

void setup() {
  pinMode(NEXT, INPUT_PULLUP);
  pinMode(OK, INPUT_PULLUP);
  tft.begin();
  tft.setRotation(1);
  panel = hp_panel_tft_320x240();
  panel.flush = flush;
  hp_init(&ui, &panel, memory, sizeof memory, strip, sizeof strip);
}

void loop() {
  static bool next_was = false, ok_was = false;
  key(NEXT, HP_KEY_NEXT, next_was);
  key(OK, HP_KEY_OK, ok_was);
  hp_opt degrees = {};
  degrees.unit = "\xC2\xB0" "C";
  degrees.decimals = 1;
  degrees.step = 5;
  hp_begin(&ui, millis());
  hp_rows(&ui, 2, NULL);
  hp_value(&ui, "LIVING ROOM", readTemperature(), &degrees);
  hp_auto(&ui, 3, 90, 20);
  if (hp_fader(&ui, "TARGET", &target, 100, 300, &degrees) == HP_COMMITTED) save(target);
  hp_select(&ui, "MODE", modes, 4, &mode, NULL);
  hp_switch(&ui, "FAN", &fan, NULL);
  hp_done(&ui);
  hp_done(&ui);
  hp_end(&ui);
  delay(15);
}
