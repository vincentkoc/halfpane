#include "../examples/demo.h"

enum { SCREENS = 12, MEMORY = 6144, STRIP = 12800 };

typedef struct {
  bi_ui ui;
  bi_panel panel;
  demo_state demo;
  uint32_t memory[MEMORY / 4];
} screen;

static screen screens[SCREENS];
static uint8_t strip[STRIP];

__attribute__((import_module("env"), import_name("flush"))) void js_flush(int id, int x, int y, int w, int h,
                                                                       const uint8_t *px, int len, int plane);
__attribute__((import_module("env"), import_name("refresh"))) void js_refresh(int id, int x, int y, int w, int h,
                                                                         int mode);
__attribute__((import_module("env"), import_name("busy"))) int js_busy(int id);

#define EXPORT(name) __attribute__((export_name(#name)))

static void on_flush(void *user, const bi_rect *r, const uint8_t *px, size_t len, int plane) {
  js_flush((int)((screen *)user - screens), r->x, r->y, r->w, r->h, px, (int)len, plane);
}
static void on_refresh(void *user, const bi_rect *r, int mode) {
  js_refresh((int)((screen *)user - screens), r->x, r->y, r->w, r->h, mode);
}
static bool on_busy(void *user) { return js_busy((int)((screen *)user - screens)) != 0; }

EXPORT(open) int open_screen(int id, int w, int h, int format, int flags, int zoom, int live_ms, int keep) {
  screen *s = &screens[id];
  s->panel = bi_panel_web(w, h, zoom);
  s->panel.format = (uint8_t)format;
  s->panel.flags = (uint8_t)flags;
  s->panel.align = flags & BI_BISTABLE ? 8 : 1;
  s->panel.partial_limit = 8;
  s->panel.settle_ms = 350;
  s->panel.live_every_ms = (uint32_t)live_ms;
  s->panel.flush = on_flush;
  s->panel.refresh = on_refresh;
  s->panel.busy = on_busy;
  s->panel.user = s;
  if (!keep) demo_init(&s->demo);
  return bi_init(&s->ui, &s->panel, s->memory, sizeof s->memory, strip, sizeof strip);
}

EXPORT(step) void step(int id) { demo_step(&screens[id].demo); }

static void one(bi_ui *ui, demo_state *d, int which) {
  bi_opt o = {0};
  o.unit = which == 5 ? "\xC2\xB0" "C" : "%";
  o.history = d->history;
  o.history_len = 48;
  if (which == 4) bi_meter(ui, "BATTERY", d->battery, 0, 100, &o);
  if (which == 5) bi_knob(ui, "TARGET", &d->cutoff, 0, 127, NULL);
  if (which == 6) bi_select(ui, "WAVE", demo_waves, 4, &d->wave, NULL);
}

EXPORT(frame) int frame(int id, int which, uint32_t now) {
  screen *s = &screens[id];
  bi_begin(&s->ui, now);
  if (which < DEMO_COUNT)
    demo_draw(&s->ui, &s->demo, which);
  else
    one(&s->ui, &s->demo, which);
  return bi_end(&s->ui);
}

EXPORT(wake) uint32_t wake(int id) { return bi_wake_ms(&screens[id].ui); }
EXPORT(parts) int parts(int id) { return bi_parts(&screens[id].ui); }
EXPORT(used) int used(int id) { return (int)bi_used(&screens[id].ui); }
EXPORT(key) void key(int id, int k) { bi_key(&screens[id].ui, k); }
EXPORT(button) void button(int id, int down, uint32_t now) { bi_button(&screens[id].ui, down != 0, now); }
EXPORT(touch) void touch(int id, int x, int y, int down) { bi_touch(&screens[id].ui, x, y, down != 0); }

EXPORT(parity) int parity(int id) {
  static const char *const names[] = {"A", "B", "C"};
  bi_ui *ui = &screens[id].ui;
  bi_opt temp = {0};
  int32_t pan = 25, mode = 1, level = 40;
  bool fan = true;
  temp.decimals = 1;
  temp.unit = "\xC2\xB0" "C";
  bi_begin(ui, 0);
  bi_rows(ui, 2, NULL);
  bi_cols(ui, 3, NULL);
  bi_meter(ui, "GAIN", 70, 0, 100, NULL);
  bi_knob(ui, "PAN", &pan, 0, 100, NULL);
  bi_value(ui, "TEMP", 215, &temp);
  bi_done(ui);
  bi_auto(ui, 4, 60, 20);
  bi_switch(ui, "FAN", &fan, NULL);
  bi_select(ui, "MODE", names, 3, &mode, NULL);
  bi_fader(ui, "MIX", &level, 0, 100, NULL);
  bi_lamp(ui, "LINK", true, NULL);
  bi_done(ui);
  bi_done(ui);
  return bi_end(ui);
}
