#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../src/bistable.c"
#include "../src/bistable_art.c"
#include "../src/bistable_icons.c"
#include "../src/bistable_smooth.c"
#include "../examples/pocket.h"

enum { W = 48, H = 64, ACROSS = 10, ZOOM = 3, MARGIN = 4, GAP = 7, CELL_W = W + 2 * MARGIN + GAP, CELL_H = H + 2 * MARGIN + GAP };

static uint8_t screen[H][W], sheet[CELL_H * 4 + GAP][CELL_W * ACROSS + GAP];

static void flush(void *user, const hp_rect *r, const uint8_t *px, size_t len, int plane) {
  (void)user, (void)len, (void)plane;
  for (int y = 0; y < r->h; y++)
    for (int x = 0; x < r->w; x++) screen[r->y + y][r->x + x] = px[y * ((r->w + 7) / 8) + x / 8] >> (7 - x % 8) & 1;
}

int main(void) {
  static const uint8_t shades[3][3] = {{227, 227, 225}, {247, 247, 246}, {17, 18, 23}};
  static uint32_t memory[2048];
  static uint8_t strip[6 * H];
  pocket_state p;
  pocket_init(&p);
  for (int i = 0; i < POCKET_COUNT; i++) {
    hp_ui ui;
    hp_panel panel = make_panel(W, H, HP_FMT_1H, 0);
    panel.flush = flush;
    if (!hp_init(&ui, &panel, memory, sizeof memory, strip, sizeof strip) ||
        !hp_font(&ui, hp_smooth, HP_SMOOTH_SIZE) || !hp_font(&ui, hp_icons, HP_ICONS_SIZE))
      return 1;
    hp_begin(&ui, 0);
    pocket_draw(&ui, &p, i);
    int result = hp_end(&ui);
    if (result != HP_DREW) return fprintf(stderr, "card %d gave %d\n", i, result), 1;
    int left = GAP + i % ACROSS * CELL_W, top_y = GAP + i / ACROSS * CELL_H;
    for (int y = 0; y < H + 2 * MARGIN; y++)
      for (int x = 0; x < W + 2 * MARGIN; x++) sheet[top_y + y][left + x] = 1;
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) sheet[top_y + MARGIN + y][left + MARGIN + x] = (uint8_t)(1 + screen[y][x]);
  }
  printf("P6 %d %d 255\n", (int)sizeof sheet[0] * ZOOM, (int)(sizeof sheet / sizeof sheet[0]) * ZOOM);
  for (size_t y = 0; y < sizeof sheet / sizeof sheet[0] * ZOOM; y++)
    for (size_t x = 0; x < sizeof sheet[0] * ZOOM; x++) fwrite(shades[sheet[y / ZOOM][x / ZOOM]], 1, 3, stdout);
  return 0;
}
