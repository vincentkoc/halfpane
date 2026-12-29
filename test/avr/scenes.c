#include "bistable.h"
#include "bistable_smooth.h"

static uint8_t photo_px[64 * 48 * 2];
static const hp_picture demo_lake = {photo_px, 64, 48, HP_PIC_565, false, 0};
#define DEMO_PHOTO_READY
#include "../../examples/demo.h"
#include "../../examples/pocket.h"

#ifdef __AVR__
#include <avr/io.h>
static void put(char c) { GPIOR0 = (uint8_t)c; }
static int shard(void) { return GPIOR1; }
#else
#include <stdio.h>
#include <stdlib.h>
static int chosen;
static void put(char c) { putchar(c); }
static int shard(void) { return chosen; }
#endif

typedef struct {
  int16_t w, h;
  uint8_t format, zoom, smooth, flags;
} shape;

static const shape shapes[] = {
    {128, 64, HP_FMT_1V, 1, 0, 0},
    {296, 128, HP_FMT_1H, 1, 0, HP_BISTABLE | HP_OLD_PLANE | HP_PAPER_IS_1},
    {800, 480, HP_FMT_1H, 1, 0, HP_BISTABLE},
    {240, 240, HP_FMT_565, 2, 1, 0},
    {320, 240, HP_FMT_565, 1, 0, 0},
    {600, 448, HP_FMT_4I, 1, 0, HP_BISTABLE | HP_FULL_ONLY},
    {48, 64, HP_FMT_1H, 1, 0, 0},
    {296, 128, HP_FMT_1H, 1, 0, HP_BISTABLE | HP_OLD_PLANE | HP_PAPER_IS_1},
};
enum { CARDS_FROM = 6 };

static uint32_t memory[2304], hash;
static uint8_t strip[5120];
static demo_state state;
static pocket_state cards;
static hp_ui ui;

static void flush(void *user, const hp_rect *r, const uint8_t *px, size_t len, int plane) {
  (void)user;
  (void)plane;
  hash = (hash ^ (uint16_t)r->x ^ (uint32_t)(uint16_t)r->y << 16) * 16777619u;
  for (size_t i = 0; i < len; i++) hash = (hash ^ px[i]) * 16777619u;
}

static void refresh(void *user, const hp_rect *r, int mode) {
  (void)user;
  hash = (hash ^ (uint16_t)r->w ^ (uint32_t)(uint16_t)r->h << 16 ^ (uint32_t)mode << 8) * 16777619u;
}

static bool busy(void *user) {
  (void)user;
  return false;
}

static void number(uint32_t v, int digits) {
  while (digits--) put("0123456789abcdef"[v >> (digits * 4) & 15]);
  put(' ');
}

static void draw(int at, int scene) {
  hp_panel p = {0};
  p.w = shapes[at].w;
  p.h = shapes[at].h;
  p.format = shapes[at].format;
  p.zoom = shapes[at].zoom;
  p.flags = shapes[at].flags;
  p.align = p.flags & HP_BISTABLE ? 8 : 1;
  p.settle_ms = 400;
  p.partial_limit = 3;
  p.live_every_ms = 30000;
  p.flush = flush;
  p.refresh = refresh;
  p.busy = busy;
  demo_init(&state);
  pocket_init(&cards);
  hash = 2166136261u;
  if (!hp_init(&ui, &p, memory, sizeof memory, strip, sizeof strip)) return;
  hp_font(&ui, hp_icons, HP_ICONS_SIZE);
  if (shapes[at].smooth) hp_font(&ui, hp_smooth, HP_SMOOTH_SIZE);
  int result = 0;
  for (int i = 0; i < 4; i++) {
    if (i) hp_touch(&ui, p.w - p.w / 5, p.h - p.h / 4, i < 3);
    hp_begin(&ui, (uint32_t)i * 40000);
    if (at >= CARDS_FROM)
      pocket_draw(&ui, &cards, scene);
    else
      demo_draw(&ui, &state, scene);
    result = hp_end(&ui);
    demo_step(&state);
    pocket_step(&cards, 1);
  }
  number((uint32_t)at, 1);
  number((uint32_t)scene, 2);
  number((uint32_t)result, 2);
  number(hash, 8);
  put('\n');
}

#ifdef __AVR__
int main(void) {
#else
int main(int argc, char **argv) {
  chosen = argc > 1 ? atoi(argv[1]) : 0;
#endif
  for (uint16_t i = 0; i < sizeof photo_px; i++) photo_px[i] = (uint8_t)(i * 7u ^ i >> 6);
  for (int scene = shard() >> 4; scene < ((shard() & 15) < CARDS_FROM ? (int)DEMO_COUNT : (int)POCKET_COUNT); scene += 4) draw(shard() & 15, scene);
#ifdef __AVR__
  __asm__ volatile("break");
#endif
  return 0;
}
