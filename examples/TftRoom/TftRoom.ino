#include <Adafruit_ILI9341.h>
#include <SPI.h>
#include <bistable.h>

const int CS = 10, DC = 9, NEXT = 2, OK = 3;

Adafruit_ILI9341 tft(CS, DC);
bi_ui ui;
bi_panel panel;
uint32_t memory[512];
uint8_t strip[320 * 2 * 8];

int32_t target = 220, mode = 1;
bool fan = false;
const char *const modes[] = {"OFF", "HEAT", "COOL", "AUTO"};

void flush(void *, const bi_rect *r, const uint8_t *px, size_t len, int) {
  tft.startWrite();
  tft.setAddrWindow(r->x, r->y, r->w, r->h);
  for (size_t i = 0; i < len; i += 2) tft.SPI_WRITE16((uint16_t)(px[i] << 8 | px[i + 1]));
  tft.endWrite();
}

int32_t readTemperature() { return 215; }
void save(int32_t) {}

void key(int pin, int which, bool &was) {
  bool down = digitalRead(pin) == LOW;
  if (down && !was) bi_key(&ui, which);
  was = down;
}

void setup() {
  pinMode(NEXT, INPUT_PULLUP);
  pinMode(OK, INPUT_PULLUP);
  tft.begin();
  tft.setRotation(1);
  panel = bi_panel_tft_320x240();
  panel.flush = flush;
  bi_init(&ui, &panel, memory, sizeof memory, strip, sizeof strip);
}

void loop() {
  static bool next_was = false, ok_was = false;
  key(NEXT, BI_KEY_NEXT, next_was);
  key(OK, BI_KEY_OK, ok_was);
  bi_opt degrees = {};
  degrees.unit = "\xC2\xB0" "C";
  degrees.decimals = 1;
  degrees.step = 5;
  bi_begin(&ui, millis());
  bi_rows(&ui, 2, NULL);
  bi_value(&ui, "LIVING ROOM", readTemperature(), &degrees);
  bi_auto(&ui, 3, 90, 20);
  if (bi_fader(&ui, "TARGET", &target, 100, 300, &degrees) == BI_COMMITTED) save(target);
  bi_select(&ui, "MODE", modes, 4, &mode, NULL);
  bi_switch(&ui, "FAN", &fan, NULL);
  bi_done(&ui);
  bi_done(&ui);
  bi_end(&ui);
  delay(15);
}
