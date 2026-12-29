#include <stdio.h>
#include <string.h>

#include "demo.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

enum { WIDTH = 296, HEIGHT = 128, ROWS = 16 };
enum { PIN_CLOCK = 36, PIN_DATA = 35, PIN_CS = 8, PIN_DC = 7, PIN_RESET = 6, PIN_BUSY = 5 };
enum { PIN_A = 15, PIN_B = 14, PIN_C = 12, PIN_D = 11, KEYS = 4 };
enum {
  POWER_SETTING = 0x01,
  POWER_OFF = 0x02,
  POWER_ON = 0x04,
  BOOSTER = 0x06,
  OLD_PICTURE = 0x10,
  SHOW = 0x12,
  NEW_PICTURE = 0x13,
  WAVE_COMMON = 0x20,
  WAVE_KEEP_WHITE = 0x21,
  WAVE_TO_WHITE = 0x22,
  WAVE_TO_BLACK = 0x23,
  WAVE_KEEP_BLACK = 0x24,
  CLOCK_SPEED = 0x30,
  BORDER = 0x50,
  RESOLUTION = 0x61,
  COMMON_VOLTAGE = 0x82,
  PANEL = 0x00,
  WINDOW = 0x90,
  WINDOW_ON = 0x91,
  WINDOW_OFF = 0x92
};
enum { PANEL_FULL = 0x9F, PANEL_PARTIAL = 0xBF };
enum { DRIVE_NONE = 0x00, DRIVE_BLACK = 0x40, DRIVE_WHITE = 0x80, PARTIAL_FRAMES = 25 };

typedef enum { ASLEEP, SHOWING, STOPPING } stage;

typedef struct {
  spi_device_handle_t spi;
  stage stage;
  uint32_t hash, shown_at;
} screen;

static const int scenes[] = {DEMO_ROOM, DEMO_WEATHER, DEMO_POWER, DEMO_HEALTH, DEMO_TRIP, DEMO_PLAYER, DEMO_SETUP, DEMO_ICONS};
enum { SCENES = sizeof scenes / sizeof *scenes };

static uint32_t memory[3072];
static DMA_ATTR uint8_t strip[WIDTH * ROWS / 8];

static uint32_t now_ms(void) { return (uint32_t)(esp_timer_get_time() / 1000); }

static void send(screen *s, bool is_data, const void *bytes, size_t len) {
  spi_transaction_t t = {.length = len * 8, .tx_buffer = bytes};
  gpio_set_level(PIN_DC, is_data);
  ESP_ERROR_CHECK(spi_device_polling_transmit(s->spi, &t));
}

static void command(screen *s, uint8_t code, const uint8_t *data, size_t len) {
  WORD_ALIGNED_ATTR uint8_t copy[44] = {code};
  send(s, false, copy, 1);
  if (!len) return;
  memcpy(copy, data, len);
  send(s, true, copy, len);
}

#define COMMAND(s, code, ...) \
  command(s, code, (const uint8_t[]){__VA_ARGS__}, sizeof((const uint8_t[]){__VA_ARGS__}))

static bool working(void) { return !gpio_get_level(PIN_BUSY); }

static void wait_for_panel(void) {
  while (working()) vTaskDelay(1);
}

static void window(screen *s, const hp_rect *r) {
  int left = r->y, top = WIDTH - r->x - r->w, bottom = WIDTH - r->x - 1;
  COMMAND(s, WINDOW, left, left + r->h - 1, top >> 8, top & 255, bottom >> 8, bottom & 255, 1);
}

static uint8_t mirror(uint8_t b) {
  b = (uint8_t)(b >> 4 | b << 4);
  b = (uint8_t)((b & 0xCC) >> 2 | (b & 0x33) << 2);
  return (uint8_t)((b & 0xAA) >> 1 | (b & 0x55) << 1);
}

static void flush(void *user, const hp_rect *r, const uint8_t *px, size_t len, int plane) {
  static DMA_ATTR uint8_t turned[WIDTH];
  screen *s = user;
  command(s, WINDOW_ON, NULL, 0);
  for (int y = 0; y < r->h; y += 8, px += r->w) {
    hp_rect column = {r->x, r->y + y, r->w, 8};
    window(s, &column);
    command(s, plane == HP_PLANE_OLD ? OLD_PICTURE : NEW_PICTURE, NULL, 0);
    for (int i = 0; i < r->w; i++) {
      turned[r->w - 1 - i] = mirror(px[i]);
      if (plane == HP_PLANE_NEW) s->hash = (s->hash ^ px[i]) * 16777619u;
    }
    send(s, true, turned, r->w);
  }
  command(s, WINDOW_OFF, NULL, 0);
}

static void wave(screen *s, uint8_t code, uint8_t drive, size_t len) {
  uint8_t steps[44] = {drive, PARTIAL_FRAMES, 1, 0, 0, 1};
  command(s, code, steps, len);
}

static void refresh(void *user, const hp_rect *r, int mode) {
  screen *s = user;
  if (mode == HP_REFRESH_FULL) {
    COMMAND(s, PANEL, PANEL_FULL);
  } else {
    COMMAND(s, PANEL, PANEL_PARTIAL);
    wave(s, WAVE_COMMON, DRIVE_NONE, 44);
    wave(s, WAVE_KEEP_WHITE, DRIVE_NONE, 42);
    wave(s, WAVE_TO_WHITE, DRIVE_WHITE, 42);
    wave(s, WAVE_TO_BLACK, DRIVE_BLACK, 42);
    wave(s, WAVE_KEEP_BLACK, DRIVE_NONE, 42);
  }
  command(s, POWER_ON, NULL, 0);
  vTaskDelay(pdMS_TO_TICKS(20));
  wait_for_panel();
  if (mode != HP_REFRESH_FULL) {
    command(s, WINDOW_ON, NULL, 0);
    window(s, r);
  }
  command(s, SHOW, NULL, 0);
  vTaskDelay(pdMS_TO_TICKS(20));
  s->stage = SHOWING;
  s->shown_at = now_ms();
}

static bool busy(void *user) {
  screen *s = user;
  if (working()) return true;
  if (s->stage == SHOWING) {
    printf("refresh took %lu ms\n", (unsigned long)(now_ms() - s->shown_at + 20));
    command(s, WINDOW_OFF, NULL, 0);
    command(s, POWER_OFF, NULL, 0);
    s->stage = STOPPING;
    return true;
  }
  s->stage = ASLEEP;
  return false;
}

static void start_screen(screen *s) {
  spi_bus_config_t bus = {.mosi_io_num = PIN_DATA,
                          .miso_io_num = -1,
                          .sclk_io_num = PIN_CLOCK,
                          .quadwp_io_num = -1,
                          .quadhd_io_num = -1,
                          .max_transfer_sz = sizeof strip};
  spi_device_interface_config_t link = {.clock_speed_hz = 4 * 1000 * 1000, .spics_io_num = PIN_CS, .queue_size = 1};
  gpio_config_t out = {.pin_bit_mask = 1ULL << PIN_DC | 1ULL << PIN_RESET, .mode = GPIO_MODE_OUTPUT};
  gpio_config_t in = {.pin_bit_mask = 1ULL << PIN_BUSY, .mode = GPIO_MODE_INPUT};
  ESP_ERROR_CHECK(gpio_config(&out));
  ESP_ERROR_CHECK(gpio_config(&in));
  ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO));
  ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &link, &s->spi));
  gpio_set_level(PIN_RESET, 0);
  vTaskDelay(pdMS_TO_TICKS(20));
  gpio_set_level(PIN_RESET, 1);
  vTaskDelay(pdMS_TO_TICKS(20));
  COMMAND(s, POWER_SETTING, 0x03, 0x00, 0x2B, 0x2B, 0x13);
  COMMAND(s, BOOSTER, 0x17, 0x17, 0x17);
  COMMAND(s, PANEL, PANEL_FULL);
  COMMAND(s, CLOCK_SPEED, 0x3C);
  COMMAND(s, BORDER, 0x97);
  COMMAND(s, RESOLUTION, HEIGHT, WIDTH >> 8, WIDTH & 255);
  COMMAND(s, COMMON_VOLTAGE, 0x12);
}

static int pressed(void) {
  static const int pins[KEYS] = {PIN_A, PIN_B, PIN_C, PIN_D};
  static uint8_t held[KEYS];
  int hit = -1;
  for (int i = 0; i < KEYS; i++) {
    held[i] = (uint8_t)(held[i] << 1 | !gpio_get_level(pins[i]));
    if ((held[i] & 7) == 3) hit = i;
  }
  return hit;
}

void app_main(void) {
  static screen epd;
  static hp_ui ui;
  static demo_state demo;
  gpio_config_t keys = {.pin_bit_mask = 1ULL << PIN_A | 1ULL << PIN_B | 1ULL << PIN_C | 1ULL << PIN_D,
                        .mode = GPIO_MODE_INPUT,
                        .pull_up_en = GPIO_PULLUP_ENABLE};
  ESP_ERROR_CHECK(gpio_config(&keys));
  start_screen(&epd);

  hp_panel panel = hp_panel_epd_296x128();
  panel.format = HP_FMT_1V;
  panel.flush = flush;
  panel.refresh = refresh;
  panel.busy = busy;
  panel.user = &epd;
  if (!hp_init(&ui, &panel, memory, sizeof memory, strip, sizeof strip)) return;
  hp_font(&ui, hp_icons, HP_ICONS_SIZE);
  demo_init(&demo);

  for (int at = 0;;) {
    int key = pressed();
    if (key == 0) hp_key(&ui, HP_KEY_PREV);
    if (key == 1) hp_key(&ui, HP_KEY_NEXT);
    if (key == 2) hp_key(&ui, HP_KEY_OK);
    if (key == 3) {
      at = (at + 1) % SCENES;
      hp_invalidate(&ui);
    }
    epd.hash = 2166136261u;
    hp_begin(&ui, now_ms());
    demo_draw(&ui, &demo, scenes[at]);
    int result = hp_end(&ui);
    if (result == HP_DREW || result >= HP_ERR_MEMORY)
      printf("scene %d result %d hash %08lx memory %u\n", scenes[at], result, (unsigned long)epd.hash, (unsigned)hp_used(&ui));
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}
