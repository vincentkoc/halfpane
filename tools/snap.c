#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../src/bistable.c"
#include "../src/bistable_art.c"
#include "../src/bistable_icons.c"
#include "../src/bistable_smooth.c"
#include "../examples/demo.h"
#include "../examples/demo_ja.h"
#include "../examples/demo_ko.h"
#include "../examples/demo_zh.h"
#include "../examples/pocket.h"

enum { CARD = 100, WALL = 200 };

typedef struct {
  uint8_t *image;
  int w;
  uint32_t hash;
} shot;

static void flush(void *user, const hp_rect *r, const uint8_t *px, size_t len, int plane) {
  shot *s = user;
  (void)plane;
  for (size_t i = 0; i < len; i++) s->hash = (s->hash ^ px[i]) * 16777619u;
  for (int y = 0; y < r->h; y++)
    memcpy(s->image + ((r->y + y) * s->w + r->x) * 2, px + y * r->w * 2, (size_t)r->w * 2);
}

int main(int argc, char **argv) {
  static const uint16_t *const themes[] = {hp_theme_dark, hp_theme_light, hp_theme_amber};
  static uint32_t memory[8192];
  if (argc < 7) return fprintf(stderr, "usage: snap SCENE WIDTH HEIGHT ZOOM THEME OUT.ppm [rtl]\n"), 2;
  int w = atoi(argv[2]), h = atoi(argv[3]);
  shot s = {calloc((size_t)w * (size_t)h, 2), w, 2166136261u};
  size_t strip_len = (size_t)w * 24 * 2;
  uint8_t *strip = malloc(strip_len);
  hp_panel p = make_panel(w, h, HP_FMT_565, 0);
  p.zoom = (uint8_t)atoi(argv[4]);
  p.palette = themes[atoi(argv[5])];
  p.flush = flush;
  p.user = &s;
  hp_ui ui;
  demo_state d;
  demo_init(&d);
  pocket_state cards;
  pocket_init(&cards);
  if (!s.image || !strip || !hp_init(&ui, &p, memory, sizeof memory, strip, strip_len)) return 1;
  hp_font(&ui, hp_icons, HP_ICONS_SIZE);
  hp_font(&ui, hp_smooth, HP_SMOOTH_SIZE);
  hp_font(&ui, demo_zh, sizeof demo_zh);
  hp_font(&ui, demo_ja, sizeof demo_ja);
  hp_font(&ui, demo_ko, sizeof demo_ko);
  hp_rtl(&ui, argc > 7);
  hp_begin(&ui, 0);
  int scene = atoi(argv[1]);
  if (scene >= WALL)
    pocket_wall(&ui, &cards, scene - WALL, 4, 3);
  else if (scene >= CARD)
    pocket_draw(&ui, &cards, scene - CARD);
  else
    demo_draw(&ui, &d, scene);
  int result = hp_end(&ui);
  FILE *f = fopen(argv[6], "wb");
  if (!f) return 1;
  fprintf(f, "P6 %d %d 255\n", w, h);
  for (int i = 0; i < w * h; i++) {
    unsigned c = (unsigned)s.image[2 * i] << 8 | s.image[2 * i + 1];
    fputc((int)(c >> 11 << 3), f);
    fputc((int)((c >> 5 & 63) << 2), f);
    fputc((int)((c & 31) << 3), f);
  }
  fclose(f);
  printf("scene %s zoom %s hash %08x memory %zu result %d\n", argv[1], argv[4], s.hash, hp_used(&ui), result);
  return result == HP_DREW ? 0 : 1;
}
