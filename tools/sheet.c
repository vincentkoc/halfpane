#include <stdio.h>

#include "../src/bistable.c"
#include "../src/bistable_icons.c"
#include "../test/cjk.h"

enum { W = 640, H = 480 };

static uint8_t image[W * H], strip[W * H];
static uint32_t memory[8192];

static void flush(void *user, const bi_rect *r, const uint8_t *px, size_t len, int plane) {
  (void)user, (void)len, (void)plane;
  for (int y = 0; y < r->h; y++)
    for (int x = 0; x < r->w; x++) image[(r->y + y) * W + r->x + x] = px[y * r->w + x];
}

int main(void) {
  static const int16_t split_at[] = {3, 1};
  static char names[64][4];
  bi_ui ui;
  bi_panel p = bi_panel_web(W, H, 1);
  p.flush = flush;
  if (!bi_init(&ui, &p, memory, sizeof memory, strip, sizeof strip)) return 1;
  if (!bi_font(&ui, bi_icons, sizeof bi_icons) || !bi_font(&ui, test_cjk, sizeof test_cjk)) return 1;
  bi_begin(&ui, 0);
  bi_rows(&ui, 2, split_at);
  bi_auto(&ui, 64, 40, 34);
  for (int i = 0; i < 64; i++) {
    names[i][0] = (char)0xEE;
    names[i][1] = (char)0x80;
    names[i][2] = (char)(0x80 + i);
    bi_icon(&ui, names[i], NULL, NULL);
  }
  bi_done(&ui);
  bi_opt degrees = {0};
  degrees.unit = "\xC2\xB0" "C";
  degrees.decimals = 1;
  bi_cols(&ui, 3, NULL);
  bi_title(&ui, "客厅温度", NULL);
  bi_value(&ui, BI_ICON_TEMPERATURE "温度", 215, &degrees);
  bi_label(&ui, "今天多云转晴。湿度 48%，风扇 ON，目标温度制热模式", NULL);
  bi_done(&ui);
  bi_done(&ui);
  if (bi_end(&ui) != BI_DREW) return 1;
  printf("P6 %d %d 255\n", W, H);
  for (int i = 0; i < W * H; i++) {
    unsigned c = bi_theme_dark[image[i]];
    uint8_t rgb[3] = {(uint8_t)(c >> 11 << 3), (uint8_t)((c >> 5 & 63) << 2), (uint8_t)((c & 31) << 3)};
    fwrite(rgb, 1, 3, stdout);
  }
  return 0;
}
