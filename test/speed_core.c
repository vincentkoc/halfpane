#include "bistable.c"
#include "bistable_art.c"
#include "bistable_icons.c"
#include "bistable_smooth.c"
#include "../examples/demo.h"
#include "../examples/demo_ja.h"
#include "../examples/demo_ko.h"
#include "../examples/demo_zh.h"
#include "../examples/pocket.h"
#include "speed.h"

static bi_ui ui;
static bi_panel panel;
static uint32_t memory[4096];
static demo_state demo;
static pocket_state cards;
static speed_flush send;
static int scene;

static void flush(void *user, const bi_rect *r, const uint8_t *px, size_t len, int plane) {
  (void)user;
  send(r->x, r->y, r->w, r->h, px, len, plane);
}

static void refresh(void *user, const bi_rect *r, int mode) {
  (void)user;
  (void)r;
  (void)mode;
}

static bool open_page(const speed_page *page, uint8_t *strip, size_t len, speed_flush to) {
  static const uint16_t *const looks[] = {bi_theme_dark, bi_theme_light, bi_theme_amber, bi_colors_bwry, bi_colors_e6};
  bi_panel p = {0};
  p.w = (int16_t)page->w;
  p.h = (int16_t)page->h;
  p.format = (uint8_t)page->format;
  p.zoom = (uint8_t)page->zoom;
  p.flags = (uint8_t)page->flags;
  p.align = page->flags & BI_BISTABLE ? 8 : 1;
  p.partial_limit = 3;
  p.palette = looks[page->look];
  p.flush = flush;
  p.refresh = refresh;
  panel = p;
  send = to;
  scene = page->scene;
  demo_init(&demo);
  pocket_init(&cards);
  return bi_init(&ui, &panel, memory, sizeof memory, strip, len) && bi_font(&ui, bi_icons, BI_ICONS_SIZE) &&
         bi_font(&ui, bi_smooth, BI_SMOOTH_SIZE) && bi_font(&ui, demo_zh, sizeof demo_zh) &&
         bi_font(&ui, demo_ja, sizeof demo_ja) && bi_font(&ui, demo_ko, sizeof demo_ko);
}

static int draw_page(uint32_t now) {
  bi_begin(&ui, now);
  if (scene >= CARD)
    pocket_draw(&ui, &cards, scene - CARD);
  else
    demo_draw(&ui, &demo, scene);
  return bi_end(&ui);
}

static void again(void) { bi_invalidate(&ui); }

static void step(void) {
  demo_step(&demo);
  pocket_step(&cards, 1);
}

const speed_core CORE = {open_page, draw_page, again, step};
