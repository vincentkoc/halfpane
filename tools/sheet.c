#include <stdio.h>

#include "../src/bistable.c"
#include "../src/bistable_icons.c"
#include "../test/cjk.h"

enum { W = 640, H = 480 };

static uint8_t image[W * H], strip[W * H];
static uint32_t memory[8192];

static void flush(void *user, const hp_rect *r, const uint8_t *px, size_t len, int plane) {
  (void)user, (void)len, (void)plane;
  for (int y = 0; y < r->h; y++)
    for (int x = 0; x < r->w; x++) image[(r->y + y) * W + r->x + x] = px[y * r->w + x];
}

int main(void) {
  static const int16_t split_at[] = {3, 1};
  static char names[64][4];
  hp_ui ui;
  hp_panel p = hp_panel_web(W, H, 1);
  p.flush = flush;
  if (!hp_init(&ui, &p, memory, sizeof memory, strip, sizeof strip)) return 1;
  if (!hp_font(&ui, hp_icons, sizeof hp_icons) || !hp_font(&ui, test_cjk, sizeof test_cjk)) return 1;
  hp_begin(&ui, 0);
  hp_rows(&ui, 2, split_at);
  hp_auto(&ui, 64, 40, 34);
  for (int i = 0; i < 64; i++) {
    names[i][0] = (char)0xEE;
    names[i][1] = (char)0x80;
    names[i][2] = (char)(0x80 + i);
    hp_icon(&ui, names[i], NULL, NULL);
  }
  hp_done(&ui);
  hp_opt degrees = {0};
  degrees.unit = "\xC2\xB0" "C";
  degrees.decimals = 1;
  hp_cols(&ui, 3, NULL);
  hp_title(&ui, "客厅温度", NULL);
  hp_value(&ui, HP_ICON_TEMPERATURE "温度", 215, &degrees);
  hp_label(&ui, "今天多云转晴。湿度 48%，风扇 ON，目标温度制热模式", NULL);
  hp_done(&ui);
  hp_done(&ui);
  if (hp_end(&ui) != HP_DREW) return 1;
  printf("P6 %d %d 255\n", W, H);
  for (int i = 0; i < W * H; i++) {
    unsigned c = hp_theme_dark[image[i]];
    uint8_t rgb[3] = {(uint8_t)(c >> 11 << 3), (uint8_t)((c >> 5 & 63) << 2), (uint8_t)((c & 31) << 3)};
    fwrite(rgb, 1, 3, stdout);
  }
  return 0;
}
