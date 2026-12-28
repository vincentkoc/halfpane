#include "../examples/demo.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t screen[480][800];

static void put(void *user, const bi_rect *r, const uint8_t *px, size_t len, int plane) {
  const bi_panel *p = user;
  (void)len;
  (void)plane;
  int stride = p->format == BI_FMT_1H ? (r->w + 7) / 8 : r->w;
  for (int y = 0; y < r->h; y++)
    for (int x = 0; x < r->w; x++)
      screen[r->y + y][r->x + x] =
          p->format == BI_FMT_1H   ? (px[y * stride + x / 8] >> (7 - (x & 7)) & 1) ^ 1
          : p->format == BI_FMT_1V ? px[y / 8 * stride + x] >> (y & 7) & 1
                                   : px[y * stride + x];
}

int main(int argc, char **argv) {
  if (argc != 4) return 2;
  static uint32_t mem[2048];
  static uint8_t strip[800 * 16];
  bi_panel panels[] = {bi_panel_oled_128x64(),  bi_panel_epd_212x104(), bi_panel_epd_250x122(),
                       bi_panel_epd_296x128(),  bi_panel_epd_400x300(), bi_panel_epd_800x480(),
                       bi_panel_web(320, 240, 1)};
  bi_panel p = panels[atoi(argv[1])];
  p.flush = put;
  p.user = &p;
  demo_state d;
  bi_ui ui;
  demo_init(&d);
  if (!bi_init(&ui, &p, mem, sizeof mem, strip, sizeof strip)) return 1;
  bi_begin(&ui, 0);
  demo_draw(&ui, &d, atoi(argv[2]));
  int result = bi_end(&ui);
  if (result >= BI_ERR_MEMORY) return result;
  FILE *f = fopen(argv[3], "wb");
  if (!f) return 1;
  fprintf(f, "P5\n%d %d\n255\n", p.w, p.h);
  for (int y = 0; y < p.h; y++)
    for (int x = 0; x < p.w; x++) {
      static const uint8_t shade[BI_INKS] = {255, 0, 150, 235, 90, 110, 130, 140};
      fputc(shade[screen[y][x]], f);
    }
  fclose(f);
  fprintf(stderr, "%dx%d demo %s: %zu bytes, %u items\n", p.w, p.h, argv[2], bi_used(&ui), ui.item_n);
  return 0;
}
