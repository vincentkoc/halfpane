#include <stdio.h>
#include <string.h>

#include "demo.h"
#include "demo_ja.h"
#include "demo_ko.h"
#include "demo_zh.h"
#include "halfpane_smooth.h"
#include "pocket.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "driver/temperature_sensor.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_heap_caps.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

enum { SIZE = 240, ROWS = 24 };
enum { PIN_POWER = 2, PIN_CHARGING = 9, PIN_LIGHT = 20 };
enum { PIN_OK = 0, PIN_UP = 10, PIN_DOWN = 39 };
enum { PIN_DATA = 41, PIN_CLOCK = 42, PIN_RESET = 45, PIN_DC = 40, PIN_CS = 21 };
enum { BOARD = -1, CARD = 100, WALL = 200, HOLD_MS = 700, TOUR_MS = 4000 };

typedef struct {
  int scene, zoom;
  const uint16_t *palette;
} page;

typedef struct {
  esp_lcd_panel_handle_t lcd;
  SemaphoreHandle_t sent;
  bool sending, checking;
  uint32_t bytes, hash;
} screen;

typedef struct {
  bool down;
  uint32_t since;
} key;

static const page pages[] = {
    {BOARD, 2, hp_theme_dark},        {DEMO_FLIGHT, 2, hp_theme_dark},   {DEMO_PHOTO, 2, hp_theme_dark},
    {DEMO_HEALTH, 2, hp_theme_dark},  {DEMO_MONEY, 2, hp_theme_light},   {DEMO_TRIP, 2, hp_theme_dark},
    {DEMO_WEATHER, 2, hp_theme_dark},  {DEMO_GROOVE, 2, hp_theme_dark},
    {DEMO_LANGUAGE, 2, hp_theme_dark}, {DEMO_ROOM, 2, hp_theme_light},   {DEMO_RADAR, 2, hp_theme_amber},
    {DEMO_POWER, 2, hp_theme_dark},   {DEMO_ICONS, 2, hp_theme_light},   {DEMO_CONSOLE, 1, hp_theme_dark},
    {DEMO_PLAYER, 2, hp_theme_dark},  {DEMO_SERVER, 2, hp_theme_dark},   {DEMO_WATCH, 2, hp_theme_dark},
    {DEMO_KEYS, 2, hp_theme_dark},    {DEMO_RADIO, 2, hp_theme_dark},    {DEMO_TRACK, 2, hp_theme_light},
    {DEMO_SETUP, 2, hp_theme_dark},   {DEMO_MARKS, 2, hp_theme_light},   {WALL + 6, 1, hp_theme_dark},      {WALL + 18, 1, hp_theme_light},
    {CARD + 2, 3, hp_theme_dark},     {CARD + 9, 3, hp_theme_dark},      {CARD + 12, 3, hp_theme_dark},
    {CARD + 25, 3, hp_theme_amber},   {CARD + 33, 3, hp_theme_dark},
};
enum { PAGES = sizeof pages / sizeof *pages };

static uint32_t memory[2304];

static uint32_t now_ms(void) { return (uint32_t)(esp_timer_get_time() / 1000); }

static bool sent(esp_lcd_panel_io_handle_t io, esp_lcd_panel_io_event_data_t *event, void *user) {
  BaseType_t woke = pdFALSE;
  xSemaphoreGiveFromISR(((screen *)user)->sent, &woke);
  portYIELD_FROM_ISR(woke);
  return false;
}

static void finish(screen *s) {
  if (s->sending) xSemaphoreTake(s->sent, portMAX_DELAY);
  s->sending = false;
}

static void flush(void *user, const hp_rect *r, const uint8_t *px, size_t len, int plane) {
  screen *s = user;
  finish(s);
  ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(s->lcd, r->x, r->y, r->x + r->w, r->y + r->h, px));
  s->sending = true;
  s->bytes += len;
  for (size_t i = 0; s->checking && i < len; i++) s->hash = (s->hash ^ px[i]) * 16777619u;
}

static void start_screen(screen *s) {
  spi_bus_config_t bus = {.mosi_io_num = PIN_DATA,
                          .miso_io_num = -1,
                          .sclk_io_num = PIN_CLOCK,
                          .quadwp_io_num = -1,
                          .quadhd_io_num = -1,
                          .max_transfer_sz = SIZE * ROWS * 2};
  esp_lcd_panel_io_spi_config_t link = {.cs_gpio_num = PIN_CS,
                                        .dc_gpio_num = PIN_DC,
                                        .spi_mode = 3,
                                        .pclk_hz = 80 * 1000 * 1000,
                                        .trans_queue_depth = 4,
                                        .lcd_cmd_bits = 8,
                                        .lcd_param_bits = 8,
                                        .on_color_trans_done = sent,
                                        .user_ctx = s};
  esp_lcd_panel_dev_config_t chip = {
      .reset_gpio_num = PIN_RESET, .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB, .bits_per_pixel = 16};
  esp_lcd_panel_io_handle_t io;
  s->sent = xSemaphoreCreateBinary();
  ESP_ERROR_CHECK(spi_bus_initialize(SPI3_HOST, &bus, SPI_DMA_CH_AUTO));
  ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(SPI3_HOST, &link, &io));
  ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io, &chip, &s->lcd));
  ESP_ERROR_CHECK(esp_lcd_panel_reset(s->lcd));
  ESP_ERROR_CHECK(esp_lcd_panel_init(s->lcd));
  ESP_ERROR_CHECK(esp_lcd_panel_invert_color(s->lcd, true));
  ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(s->lcd, true));
}

static void output(int pin, int level) {
  gpio_reset_pin(pin);
  gpio_set_level(pin, level);
  gpio_set_direction(pin, GPIO_MODE_OUTPUT);
}

static void input(int pin, bool pull) {
  gpio_config_t c = {.pin_bit_mask = 1ULL << pin,
                     .mode = GPIO_MODE_INPUT,
                     .pull_up_en = pull ? GPIO_PULLUP_ENABLE : GPIO_PULLUP_DISABLE};
  ESP_ERROR_CHECK(gpio_config(&c));
}

static int battery_percent(int raw) {
  static const int levels[6] = {2030, 2134, 2252, 2370, 2488, 2606};
  raw += 80;
  if (raw <= levels[0]) return 0;
  for (int i = 1; i < 6; i++)
    if (raw < levels[i]) return 20 * (i - 1) + 20 * (raw - levels[i - 1]) / (levels[i] - levels[i - 1]);
  return 100;
}

static void board_scene(hp_ui *ui, int battery, bool charging, int chip, const int32_t *history) {
  static const int16_t split[2] = {-10, 1};
  char clock[12];
  uint32_t s = now_ms() / 1000;
  snprintf(clock, sizeof clock, "%02u:%02u", (unsigned)(s / 60 % 100), (unsigned)(s % 60));
  const char *badges[] = {clock, hp_icon_battery(battery, charging)};
  hp_opt percent = {.unit = "%", .ink = HP_B};
  hp_opt degrees = {.unit = "\xC2\xB0" "C", .decimals = 1, .history = history, .history_len = 48};
  hp_opt kb = {.unit = "KB", .ink = HP_A};
  hp_rows(ui, 2, split);
  hp_status(ui, "BISTABLE", badges, 2, NULL);
  hp_auto(ui, 4, 50, 30);
  hp_meter(ui, "BATTERY", battery, 0, 100, &percent);
  hp_value(ui, "CHIP", chip, &degrees);
  hp_value(ui, "FREE", (int32_t)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024), &kb);
  hp_lamp(ui, charging ? HP_ICON_PLUG " CHARGE" : HP_ICON_PLUG " IDLE", charging, NULL);
  hp_done(ui);
  hp_done(ui);
}

static int draw_page(hp_ui *ui, uint32_t now, int scene, demo_state *demo, pocket_state *cards, int battery, int chip,
                     const int32_t *warmth) {
  hp_begin(ui, now);
  if (scene == BOARD)
    board_scene(ui, battery, gpio_get_level(PIN_CHARGING), chip, warmth);
  else if (scene >= WALL)
    pocket_wall(ui, cards, scene - WALL, 4, 3);
  else if (scene >= CARD)
    pocket_draw(ui, cards, scene - CARD);
  else
    demo_draw(ui, demo, scene);
  return hp_end(ui);
}

static int pressed(key *k, int pin, uint32_t now) {
  bool down = gpio_get_level(pin) == 0;
  uint32_t held = now - k->since;
  if (down == k->down || held < 25) return 0;
  k->down = down;
  k->since = now;
  return down ? 0 : held >= HOLD_MS ? 2 : 1;
}

void app_main(void) {
  static hp_ui ui;
  static screen lcd;
  static demo_state demo;
  static pocket_state cards;
  static int32_t warmth[48];
  output(PIN_POWER, 1);
  output(PIN_LIGHT, 0);
  input(PIN_CHARGING, false);
  input(PIN_OK, true);
  input(PIN_UP, true);
  input(PIN_DOWN, true);
  start_screen(&lcd);

  adc_oneshot_unit_handle_t adc;
  adc_oneshot_unit_init_cfg_t unit = {.unit_id = ADC_UNIT_1};
  adc_oneshot_chan_cfg_t channel = {.atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_12};
  ESP_ERROR_CHECK(adc_oneshot_new_unit(&unit, &adc));
  ESP_ERROR_CHECK(adc_oneshot_config_channel(adc, ADC_CHANNEL_7, &channel));
  temperature_sensor_handle_t sensor;
  temperature_sensor_config_t range = TEMPERATURE_SENSOR_CONFIG_DEFAULT(10, 80);
  ESP_ERROR_CHECK(temperature_sensor_install(&range, &sensor));
  ESP_ERROR_CHECK(temperature_sensor_enable(sensor));

  uint8_t *strip = heap_caps_malloc(SIZE * ROWS * 2, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
  hp_panel panel = {.w = SIZE, .h = SIZE, .format = HP_FMT_565, .zoom = 2, .align = 1, .flags = HP_TWO_STRIPS, .flush = flush, .user = &lcd};
  if (!strip || !hp_init(&ui, &panel, memory, sizeof memory, strip, SIZE * ROWS * 2)) return;
  hp_font(&ui, hp_icons, HP_ICONS_SIZE);
  hp_font(&ui, hp_smooth, HP_SMOOTH_SIZE);
  hp_font(&ui, demo_zh, sizeof demo_zh);
  hp_font(&ui, demo_ja, sizeof demo_ja);
  hp_font(&ui, demo_ko, sizeof demo_ko);
  demo_init(&demo);
  pocket_init(&cards);

  key ok = {0}, up = {0}, down = {0};
  int at = 0, shown = -1, battery = 0, chip = 0, raw = 0;
  uint32_t turned = now_ms(), stepped = turned, measured = 0;
  bool touring = true;
  for (;;) {
    uint32_t now = now_ms();
    int hit_ok = pressed(&ok, PIN_OK, now), hit_up = pressed(&up, PIN_UP, now), hit_down = pressed(&down, PIN_DOWN, now);
    if (hit_ok || hit_up || hit_down) {
      touring = false;
      printf("button ok=%d up=%d down=%d\n", hit_ok, hit_up, hit_down);
    }
    if (hit_ok == 2 || (touring && now - turned >= TOUR_MS)) {
      at = (at + 1) % PAGES;
      turned = now;
    } else if (hit_ok) {
      hp_key(&ui, HP_KEY_OK);
    }
    if (hit_up) hp_key(&ui, hit_up == 2 ? HP_KEY_BACK : HP_KEY_PREV);
    if (hit_down) hp_key(&ui, HP_KEY_NEXT);

    if (!measured || now - measured >= 1000) {
      float celsius = 0;
      measured = now;
      if (adc_oneshot_read(adc, ADC_CHANNEL_7, &raw) == ESP_OK) battery = battery_percent(raw);
      if (temperature_sensor_get_celsius(sensor, &celsius) == ESP_OK) chip = (int)(celsius * 10);
      memmove(warmth, warmth + 1, sizeof warmth - sizeof *warmth);
      warmth[47] = chip;
    }
    bool turning = shown != at;
    if (turning) {
      panel.zoom = (uint8_t)pages[at].zoom;
      panel.palette = pages[at].palette;
      demo_init(&demo);
      pocket_init(&cards);
      hp_invalidate(&ui);
      stepped = now;
    }
    if (now - stepped >= 120) {
      demo_step(&demo);
      pocket_step(&cards, 1);
      stepped = now;
    }
    lcd.bytes = 0;
    int64_t start = esp_timer_get_time();
    int result = draw_page(&ui, now, pages[at].scene, &demo, &cards, battery, chip, warmth);
    finish(&lcd);
    int took = (int)(esp_timer_get_time() - start);
    if (turning) {
      shown = at;
      gpio_set_level(PIN_LIGHT, 1);
      lcd.bytes = 0;
      lcd.hash = 2166136261u;
      lcd.checking = true;
      hp_invalidate(&ui);
      draw_page(&ui, now, pages[at].scene, &demo, &cards, battery, chip, warmth);
      lcd.checking = false;
      printf("page %d scene %d zoom %d result %d hash %08lx bytes %lu time %d us memory %u battery %d%% raw %d chip %d.%d\n", at,
             pages[at].scene, pages[at].zoom, result, (unsigned long)lcd.hash, (unsigned long)lcd.bytes, took,
             (unsigned)hp_used(&ui), battery, raw, chip / 10, chip % 10);
    } else if (result >= HP_ERR_MEMORY || (lcd.bytes && now / 1000 != (now - 40) / 1000)) {
      printf("update result %d bytes %lu time %d us\n", result, (unsigned long)lcd.bytes, took);
    }
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}
