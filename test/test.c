#include "../src/halfpane.c"
#include "../src/halfpane_icons.c"
#include "../src/halfpane_smooth.c"
#include "../src/halfpane_art.c"
#include "cjk.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(ok, ...)                              \
  do {                                              \
    if (!(ok)) {                                    \
      fprintf(stderr, "%s:%d: ", __func__, __LINE__); \
      fprintf(stderr, __VA_ARGS__);                 \
      fputc('\n', stderr);                          \
      exit(1);                                      \
    }                                               \
  } while (0)

enum { MAX_W = 320, MAX_H = 320, MEM = 32768 };

typedef struct {
  hp_panel panel;
  uint8_t next[MAX_H][MAX_W], prior[MAX_H][MAX_W], red[MAX_H][MAX_W], screen[MAX_H][MAX_W];
  int flushes, partials, fulls, busy;
  bool thin;
  int32_t flushed;
  hp_rect late;
  const uint8_t *late_px;
  size_t late_len;
  int late_plane;
} device;

typedef struct {
  hp_ui ui;
  device dev;
  uint32_t mem[MEM / 4];
  uint8_t strip[MAX_W * MAX_H * 2];
} rig;

static uint32_t rng_state;
static uint32_t rnd(void) {
  rng_state ^= rng_state << 13;
  rng_state ^= rng_state >> 17;
  rng_state ^= rng_state << 5;
  return rng_state;
}
static int pick(int lo, int hi) { return lo + (int)(rnd() % (uint32_t)(hi - lo + 1)); }

static void receive(device *d, const hp_rect *r, const uint8_t *px, size_t len, int plane) {
  int f = d->panel.format, stride = row_bytes(f, r->w);
  d->flushes++;
  d->flushed += (int32_t)r->w * r->h;
  CHECK(r->x >= 0 && r->y >= 0 && r->x + r->w <= d->panel.w && r->y + r->h <= d->panel.h, "flush off panel");
  CHECK(d->panel.align < 8 || r->y % 8 == 0 || d->thin, "flush at row %d", r->y);
  CHECK(len == (size_t)stride * (size_t)(f == HP_FMT_1V ? (r->h + 7) / 8 : r->h), "flush length");
  for (int y = 0; y < r->h; y++)
    for (int x = 0; x < r->w; x++) {
      int v;
      switch (f) {
        case HP_FMT_1V: v = px[y / 8 * stride + x] >> (y & 7) & 1; break;
        case HP_FMT_1H:
        case HP_FMT_BWR: v = px[y * stride + x / 8] >> (7 - (x & 7)) & 1; break;
        case HP_FMT_4I: v = px[y * stride + x / 2] >> (4 - 4 * (x & 1)) & 15; break;
        case HP_FMT_2I:
        case HP_FMT_2H: v = px[y * stride + x / 4] >> (6 - 2 * (x & 3)) & 3; break;
        case HP_FMT_565: v = px[y * stride + 2 * x] ^ px[y * stride + 2 * x + 1]; break;
        default: v = px[y * stride + x]; break;
      }
      uint8_t(*to)[MAX_W] = plane == HP_PLANE_OLD ? d->prior : plane == HP_PLANE_RED ? d->red : d->next;
      to[r->y + y][r->x + x] = (uint8_t)v;
      if (!(d->panel.flags & HP_BISTABLE)) d->screen[r->y + y][r->x + x] = (uint8_t)v;
    }
}

static void settle(device *d) {
  if (d->late_px) receive(d, &d->late, d->late_px, d->late_len, d->late_plane);
  d->late_px = NULL;
}

static void dev_flush(void *user, const hp_rect *r, const uint8_t *px, size_t len, int plane) {
  device *d = user;
  settle(d);
  if (!(d->panel.flags & HP_TWO_STRIPS)) {
    receive(d, r, px, len, plane);
    return;
  }
  d->late = *r;
  d->late_px = px;
  d->late_len = len;
  d->late_plane = plane;
}

static void dev_refresh(void *user, const hp_rect *r, int mode) {
  device *d = user;
  settle(d);
  if (mode == HP_REFRESH_FULL)
    d->fulls++;
  else
    d->partials++;
  for (int y = r->y; y < r->y + r->h; y++)
    for (int x = r->x; x < r->x + r->w; x++) {
      bool drive = mode == HP_REFRESH_FULL || !(d->panel.flags & HP_OLD_PLANE) || d->next[y][x] != d->prior[y][x];
      if (drive) d->screen[y][x] = (uint8_t)(d->next[y][x] | d->red[y][x] << 1);
    }
  d->busy = 2;
}

static bool dev_busy(void *user) {
  device *d = user;
  return d->busy > 0 && d->busy-- > 0;
}

static rig *make(hp_panel p, size_t strip) {
  rig *r = calloc(1, sizeof *r);
  r->dev.panel = p;
  r->dev.panel.flush = dev_flush;
  r->dev.panel.refresh = dev_refresh;
  r->dev.panel.busy = dev_busy;
  r->dev.panel.user = &r->dev;
  r->dev.thin = strip != 0;
  CHECK(hp_init(&r->ui, &r->dev.panel, r->mem, sizeof r->mem, r->strip, strip ? strip : sizeof r->strip), "init");
  CHECK(hp_font(&r->ui, hp_smooth, sizeof hp_smooth) && hp_font(&r->ui, hp_icons, sizeof hp_icons) && hp_font(&r->ui, test_cjk, sizeof test_cjk), "font");
  return r;
}

typedef struct {
  uint32_t shape;
  int32_t v[8];
  bool on;
  uint32_t bits;
  int32_t hist[40];
  hp_blip blips[4], path[12];
  hp_event events[5];
  char name[12];
} model;

static const char *const names3[] = {"A", "B", "C"};
static const char *const modes[] = {"AUTO", "HEAT", "COOL", "OFF"};
static const char *const lanes[] = {"KCK", "SNR", "HAT"};

enum { WIDGETS = 50, CONTROLS_FROM = 9, CONTROLS_TO = 17, CJK = 128 };

static const char *const cjk_names[] = {"客厅温度", "风扇", HP_ICON_FAN "湿度"};
static const char *const badges[] = {"09:41", HP_ICON_WIFI_3, HP_ICON_BATTERY_2 "52"};

enum { PIC_W = 37, PIC_H = 29 };
static uint8_t picture_px[PIC_W * PIC_H * 2];

static hp_picture picture_of(int format, bool fill) {
  hp_picture p = {picture_px, PIC_W, PIC_H, (uint8_t)format, fill, 0};
  if (!picture_px[0])
    for (int i = 0; i < (int)sizeof picture_px; i++) picture_px[i] = (uint8_t)(i * 37 + i / 5 + 1);
  return p;
}

static int widget_at(hp_ui *ui, int kind, model *m, int flavor) {
  hp_opt o;
  memset(&o, 0, sizeof o);
  if (flavor & 1) o.unit = "\xC2\xB0""C";
  if (flavor & 2) {
    o.history = m->hist;
    o.history_len = 40;
  }
  if (flavor & 4) o.decimals = 1;
  if (flavor & 8) {
    o.has_peak = true;
    o.peak = m->v[1];
  }
  o.ink = (uint8_t)(flavor >> 4 & 7);
  if (flavor & CJK) switch (kind) {
      case 0: hp_label(ui, "今天多云转晴，湿度 48%。风扇 ON\n目标温度", &o); return 0;
      case 1: hp_title(ui, "客厅 A", &o); return 0;
      case 2: hp_value(ui, "温度", m->v[0], &o); return 0;
      case 3: hp_meter(ui, HP_ICON_WATER "湿度", m->v[1], 0, 1000, &o); return 0;
      case 9: return hp_press(ui, "制热模式", &o);
      case 10: return hp_switch(ui, "风扇", &m->on, &o);
      case 11: return hp_select(ui, "模式", cjk_names, 3, &m->v[3], &o);
      case 13: return hp_fader(ui, "目标", &m->v[5], 0, 1000, &o);
      case 14: return hp_knob(ui, "温度", &m->v[6], -500, 500, &o);
      case 15: return hp_stepper(ui, "目标", &m->v[7], 0, 1000, &o);
      case 17: return hp_steps(ui, "电池", &m->bits, 16, (int)(m->v[2] & 15), &o);
      case 18: hp_icon(ui, HP_ICON_SUN, "今天", &o); return 0;
      case 19: hp_status(ui, "客厅", badges, 3, &o); return 0;
      default: break;
    }
  switch (kind) {
    case 0: hp_label(ui, "The quick brown fox jumps over it", &o); return 0;
    case 1: hp_title(ui, "Halfpane", &o); return 0;
    case 2: hp_value(ui, "TEMP", m->v[0], &o); return 0;
    case 3: hp_meter(ui, "GAIN", m->v[1], 0, 1000, &o); return 0;
    case 4: hp_scale(ui, "TUNE", m->v[1], 0, 1000, &o); return 0;
    case 5: hp_spark(ui, "LOAD", m->hist, 40, &o); return 0;
    case 6: hp_lamp(ui, "PUMP", m->on, &o); return 0;
    case 7: hp_scope(ui, "RADAR", m->blips, 4, (int)(m->v[2] & 255), &o); return 0;
    case 8: hp_timeline(ui, lanes, 3, m->events, 5, 0, 1000, m->v[1], &o); return 0;
    case 9: return hp_press(ui, "SEND", &o);
    case 10: return hp_switch(ui, "FAN", &m->on, &o);
    case 11: return hp_select(ui, "BANK", names3, 3, &m->v[3], &o);
    case 12: return hp_select(ui, "MODE", modes, 4, &m->v[4], &o);
    case 13: return hp_fader(ui, "MIX", &m->v[5], 0, 1000, &o);
    case 14: return hp_knob(ui, "PAN", &m->v[6], -500, 500, &o);
    case 15: return hp_stepper(ui, "STEP", &m->v[7], 0, 1000, &o);
    case 17: return hp_steps(ui, "KCK", &m->bits, 16, (int)(m->v[2] & 15), &o);
    case 18: hp_icon(ui, HP_ICON_SUN, "SUNNY", &o); return 0;
    case 19: hp_status(ui, "KITCHEN", badges, 3, &o); return 0;
    case 20: hp_gauge(ui, "GAIN", m->v[1], 0, 1000, &o); return 0;
    case 21: hp_bars(ui, "BANDS", m->hist, 40, -300, 300, &o); return 0;
    case 22: hp_time(ui, "LEFT", m->v[0], &o); return 0;
    case 23: hp_change(ui, "TEMP", m->v[1], m->v[2], &o); return 0;
    case 24: hp_count(ui, "STEPS", m->v[1], 1000, &o); return 0;
    case 25: hp_table(ui, names3, modes, 3, &o); return 0;
    case 26: hp_log(ui, modes, 4, &o); return 0;
    case 27: hp_notice(ui, HP_ICON_ALERT, "Door open for too long", &o); return 0;
    case 28: hp_keys(ui, "KEYS", (int)(m->bits & 15), 24, m->bits, &o); return 0;
    case 29: return hp_list(ui, "MODE", modes, 4, &m->v[4], &o);
    case 30: return hp_pads(ui, "PADS", modes, 4, 2, &o) >= 0 ? HP_COMMITTED : HP_NONE;
    case 32: {
      hp_picture p = picture_of(flavor & 3, (flavor & 4) != 0);
      hp_image(ui, "PHOTO", &p, &o);
      return 0;
    }
    case 33: hp_horizon(ui, "LEVEL", (int)m->v[2] % 60, (int)m->v[1] % 360, &o); return 0;
    case 34: hp_tape(ui, "ALT", m->v[1], 0, 1000, &o); return 0;
    case 35: hp_compass(ui, "HDG", (int)m->v[1], 90, &o); return 0;
    case 36: hp_waterfall(ui, "BAND", picture_of(0, false).px, PIC_W, PIC_H, (int)m->v[1] % PIC_H, &o); return 0;
    case 37: hp_trail(ui, "TRACK", m->path, 12, &o); return 0;
    case 38: hp_scope(ui, "RADAR", m->blips, 4, -1, NULL); hp_callout(ui, m->blips[0].x, m->blips[0].y, names3, modes, 3, &o); return 0;
    case 39: return hp_input(ui, "NAME", m->name, sizeof m->name, &o);
    case 40: hp_plate(ui, "TR", names3[m->v[3]], HP_ICON_STEREO, &o); return 0;
    case 41: {
      int32_t levels[3] = {m->v[1], m->v[2], m->v[5]};
      hp_levels(ui, "OUT", names3, levels, 3, 0, 1000, m->v[3], &o);
      return 0;
    }
    case 42: return hp_balance(ui, "PAN", "L", "R", &m->v[6], -500, 500, &o);
    case 43: return hp_ruler(ui, "SEND", &m->v[5], 0, 1000, &o);
    case 44: hp_curve(ui, "EQ", m->hist, 40, -300, 300, &o); return 0;
    case 45: hp_vu(ui, "COMP", m->v[1], 0, 1000, &o); return 0;
    case 46: hp_wave(ui, "TRIM", m->hist, 40, 8, 30, &o); return 0;
    case 47: {
      int32_t knobs[3] = {m->v[1] / 10, m->v[2] / 10, m->v[5] / 10};
      hp_hints(ui, modes, flavor & 1 ? NULL : knobs, 3, &o);
      return 0;
    }
    case 48: hp_art(ui, "BEAT", &hp_art_metronome, (int)m->v[2], &o); return 0;
    case 49: hp_qr(ui, "WI-FI", modes[m->v[4]], &o); return 0;
    case 31: return hp_range(ui, "LOOP", &m->v[5], &m->v[7], 0, 1000, &o);
    default: return hp_xy(ui, "PAD", &m->v[5], &m->v[7], 0, 1000, &o);
  }
}

static uint32_t mix(uint32_t *h) {
  *h = (*h ^ *h >> 15) * 2654435761u + 12345u;
  return *h >> 8;
}

static void scene(hp_ui *ui, model *m, uint32_t *h, int depth) {
  uint32_t k = mix(h) % (depth ? 8u : 3u);
  if (depth >= 4) k = 7;
  if (k == 2 && ui->pager_n >= HP_MAX_PAGERS) k = 0;
  int n = 1 + (int)(mix(h) % 5u);
  int16_t w[5];
  switch (k) {
    case 0: hp_rows(ui, n, NULL); break;
    case 1:
      for (int i = 0; i < n; i++) w[i] = (int16_t)(mix(h) % 3 ? 1 + mix(h) % 4 : 0 - mix(h) % 40);
      hp_cols(ui, n, w);
      break;
    case 2: hp_auto(ui, n + 2, 20 + (int)(mix(h) % 60), 10 + (int)(mix(h) % 40)); n += 2; break;
    case 3:
      hp_group(ui, "GROUP");
      n = 1;
      break;
    default: widget_at(ui, (int)(mix(h) % WIDGETS), m, (int)(mix(h) & 255)); return;
  }
  for (int i = 0; i < n; i++) scene(ui, m, h, depth + 1);
  hp_done(ui);
}

static void draw(hp_ui *ui, model *m) {
  uint32_t h = m->shape;
  scene(ui, m, &h, 0);
}

static void randomize(model *m) {
  m->shape = rnd();
  for (int i = 0; i < 8; i++) m->v[i] = pick(0, 1000);
  m->v[0] = pick(-99999, 99999);
  m->v[3] = pick(0, 2);
  m->v[4] = pick(0, 3);
  m->v[6] = pick(-500, 500);
  m->on = rnd() & 1;
  m->bits = rnd();
  for (int i = 0; i < 40; i++) m->hist[i] = pick(-300, 300);
  for (int i = 0; i < 4; i++) {
    m->blips[i].x = (int8_t)pick(-100, 100);
    m->blips[i].y = (int8_t)pick(-100, 100);
    m->blips[i].mark = (uint8_t)i;
    m->blips[i].ink = (uint8_t)(i + 1);
  }
  for (int i = 0; i < 5; i++) {
    m->events[i].at = pick(0, 1000);
    m->events[i].lane = (uint8_t)pick(0, 2);
    m->events[i].mark = (uint8_t)i;
    m->events[i].ink = (uint8_t)i;
  }
  int len = pick(0, 11);
  for (int i = 0; i < 12; i++) m->name[i] = i < len ? (char)pick(32, 126) : 0;
  for (int i = 0; i < 12; i++) m->path[i] = (hp_blip){(int8_t)pick(-127, 127), (int8_t)pick(-127, 127), (uint8_t)(i % 5), (uint8_t)(i % 7)};
}

static hp_panel random_panel(void) {
  static const uint8_t formats[] = {HP_FMT_1H, HP_FMT_1V, HP_FMT_2H, HP_FMT_BWR, HP_FMT_565, HP_FMT_IDX8, HP_FMT_2I, HP_FMT_4I};
  hp_panel p = make_panel(pick(16, MAX_W), pick(16, MAX_H), formats[pick(0, 7)], pick(0, 1));
  p.zoom = (uint8_t)pick(1, 3);
  p.align = pick(0, 1) ? 8 : 1;
  p.palette = p.format == HP_FMT_2I ? hp_colors_bwry : p.format == HP_FMT_4I ? hp_colors_e6 : NULL;
  if (p.format == HP_FMT_1V) p.h = (int16_t)(p.h / 8 * 8);
  return p;
}

static void same_screen(const rig *a, const rig *b, const char *what, int round) {
  int w = a->dev.panel.w, h = a->dev.panel.h;
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++)
      CHECK(a->dev.screen[y][x] == b->dev.screen[y][x], "%s differs at %d,%d in round %d", what, x, y, round);
}

static void check_text(const hp_ui *ui) {
  const hp_cmd *c = (const hp_cmd *)(const void *)ui->arena;
  for (int i = 0; i < ui->item_n; i++) {
    int last = i + 1 < ui->item_n ? ui->items[i + 1].cmd : ui->cmd_n;
    hp_rect r = ui->items[i].r;
    for (int k = ui->items[i].cmd; k < last; k++) {
      if (c[k].op != OP_TEXT) continue;
      int size = imax(c[k].a, 1), high = c[k].a ? TH * c[k].a : 5, wide = -size;
      for (int n = 0; n < c[k].len; n++) {
        bool two = ui->arena[c[k].data + n] & 0x80;
        n += two;
        CHECK(n < c[k].len, "half a character was stored");
        wide += c[k].a ? (two ? WIDE : TW) * size : 4;
      }
      CHECK(c[k].x >= r.x && c[k].y >= r.y && c[k].x + wide <= r.x + r.w && c[k].y + high <= r.y + r.h,
            "text outside its cell %d,%d %dx%d: text %d,%d size %d wide %d", r.x, r.y, r.w, r.h, c[k].x, c[k].y,
            c[k].a, wide);
    }
  }
}

static int frame_of(rig *r, model *m, uint32_t now) {
  hp_begin(&r->ui, now);
  draw(&r->ui, m);
  return hp_end(&r->ui);
}

static void test_two_strips(void) {
  for (int round = 0; round < 600; round++) {
    model m;
    randomize(&m);
    hp_panel p = random_panel();
    rig *whole = make(p, 0);
    p.flags |= HP_TWO_STRIPS;
    rig *pair = make(p, ((size_t)row_bytes(p.format, p.w) + 3) / 4 * 8 * (size_t)pick(1, 5));
    for (uint32_t now = 0; now < 90000; now += 30000) {
      frame_of(whole, &m, now);
      frame_of(pair, &m, now);
      randomize(&m);
    }
    settle(&pair->dev);
    same_screen(whole, pair, "two strips", round);
    free(whole);
    free(pair);
  }
}

static void test_strips(void) {
  for (int round = 0; round < 1500; round++) {
    model m;
    randomize(&m);
    hp_panel p = random_panel();
    rig *whole = make(p, 0), *thin = make(p, (size_t)row_bytes(p.format, p.w) * (size_t)pick(1, 9));
    int a = frame_of(whole, &m, 0), b = frame_of(thin, &m, 0);
    CHECK(a == HP_DREW && b == HP_DREW, "draw %d %d", a, b);
    check_text(&whole->ui);
    same_screen(whole, thin, "strip", round);
    free(whole);
    free(thin);
  }
}

static void poke(hp_ui *ui, int w, int h, uint32_t now) {
  switch (pick(0, 7)) {
    case 0: hp_key(ui, pick(0, 3)); break;
    case 1: hp_turn(ui, pick(-3, 3)); break;
    case 2: hp_touch(ui, pick(0, w - 1), pick(0, h - 1), true); break;
    case 3: hp_touch(ui, pick(0, w - 1), pick(0, h - 1), false); break;
    case 4: hp_button(ui, true, now); break;
    case 5: hp_button(ui, false, now); break;
    case 6: hp_type(ui, "aZ 9\b\r\x7f"[pick(0, 6)]); break;
    default: break;
  }
}

static void test_updates(bool bistable) {
  for (int round = 0; round < 500; round++) {
    model m;
    randomize(&m);
    hp_panel p = random_panel();
    if (bistable) {
      p.format = HP_FMT_1H;
      p.flags = HP_PAPER_IS_1 | HP_BISTABLE | HP_OLD_PLANE;
      p.partial_limit = 5;
      p.settle_ms = 300;
      p.live_every_ms = 1000;
      p.full_every_ms = 9000;
    }
    rig *r = make(p, 0), *fresh = make(p, 0);
    uint32_t now = 0;
    int drawn = 0;
    for (int step = 0; step < 40; step++) {
      if (pick(0, 3) == 0) m.v[pick(0, 2)] = pick(0, 900);
      if (pick(0, 9) == 0) randomize(&m);
      poke(&r->ui, p.w, p.h, now);
      int result = frame_of(r, &m, now);
      CHECK(result < HP_ERR_MEMORY, "error %d", result);
      if (result == HP_DREW) {
        drawn++;
        fresh->ui = r->ui;
        fresh->ui.panel = &fresh->dev.panel;
        fresh->ui.strip = fresh->strip;
        fresh->dev.busy = 0;
        paint(&fresh->ui, rect(0, 0, p.w, p.h), HP_PLANE_NEW);
        if (p.format == HP_FMT_BWR) paint(&fresh->ui, rect(0, 0, p.w, p.h), HP_PLANE_RED);
        if (bistable) dev_refresh(&fresh->dev, &(hp_rect){0, 0, p.w, p.h}, HP_REFRESH_FULL);
        same_screen(r, fresh, bistable ? "e-paper update" : "update", round);
      }
      now += (uint32_t)pick(5, 400);
    }
    CHECK(drawn > 0, "nothing drawn");
    free(r);
    free(fresh);
  }
}

static int parts_at(rig *r, int kind, model *m, int w, int h, int flavor) {
  int16_t row[2] = {(int16_t)-h, 1}, col[2] = {(int16_t)-w, 1};
  hp_begin(&r->ui, 0);
  hp_rows(&r->ui, 2, row);
  hp_cols(&r->ui, 2, col);
  widget_at(&r->ui, kind, m, flavor);
  int parts = hp_parts(&r->ui);
  hp_skip(&r->ui);
  hp_done(&r->ui);
  hp_skip(&r->ui);
  hp_done(&r->ui);
  int result = hp_end(&r->ui);
  CHECK(result < HP_ERR_MEMORY, "error %d", result);
  check_text(&r->ui);
  return parts;
}

static void test_detail(void) {
  enum { W = 190, H = 110 };
  static uint8_t seen[W + 1][H + 1];
  rig *r = make(make_panel(320, 320, HP_FMT_IDX8, 0), 0);
  r->dev.panel.flush = NULL;
  for (int kind = 0; kind < WIDGETS; kind++)
    for (int flavor = 0; flavor < 8 + 2; flavor++) {
      int look = flavor < 8 ? flavor : CJK | (flavor & 1);
      model m;
      rng_state = 77;
      randomize(&m);
      m.v[0] = 215;
      int most = 0;
      for (int w = 1; w <= W; w++)
        for (int h = 1; h <= H; h++) {
          int now = parts_at(r, kind, &m, w, h, look);
          seen[w][h] = (uint8_t)now;
          most |= now;
          if (w > 1)
            CHECK((seen[w - 1][h] & ~now) == 0, "widget %d/%d lost %d going wider to %dx%d", kind, flavor,
                  seen[w - 1][h] & ~now, w, h);
          if (h > 1)
            CHECK((seen[w][h - 1] & ~now) == 0, "widget %d/%d lost %d going taller to %dx%d", kind, flavor,
                  seen[w][h - 1] & ~now, w, h);
        }
      CHECK(most && seen[W][H] == most, "widget %d/%d never reaches full detail", kind, flavor);
    }
  free(r);
}

static int single(rig *r, int kind, model *m, uint32_t now) {
  hp_begin(&r->ui, now);
  int event = widget_at(&r->ui, kind, m, 0);
  CHECK(hp_end(&r->ui) < HP_ERR_MEMORY, "error");
  return event;
}

static int tap_button(rig *r, int kind, model *m, uint32_t *now, uint32_t hold) {
  int event;
  hp_button(&r->ui, true, *now);
  event = single(r, kind, m, *now);
  *now += hold;
  int more = single(r, kind, m, *now);
  if (more > event) event = more;
  hp_button(&r->ui, false, *now);
  more = single(r, kind, m, *now += 10);
  return more > event ? more : event;
}

static void test_one_button(void) {
  for (int kind = CONTROLS_FROM; kind <= 43; kind = kind == CONTROLS_TO ? 29 : kind == 31 ? 42 : kind + 1) {
    rig *r = make(hp_panel_epd_250x122(), 0);
    r->dev.panel.busy = NULL;
    model m;
    memset(&m, 0, sizeof m);
    uint32_t now = 1000;
    single(r, kind, &m, now);
    model before = m;
    int best = tap_button(r, kind, &m, &now, 50);
    int longest = tap_button(r, kind, &m, &now, 600);
    if (longest > best) best = longest;
    for (int i = 0; i < 2; i++) {
      tap_button(r, kind, &m, &now, 50);
      int e = tap_button(r, kind, &m, &now, 600);
      if (e > best) best = e;
    }
    CHECK(best == HP_COMMITTED, "widget %d cannot be operated with one button", kind);
    if (kind != 9 && kind != 30) CHECK(memcmp(&before, &m, sizeof m) != 0 || kind == 10, "widget %d did not change", kind);
    free(r);
  }
}

static void test_wrap_and_revert(void) {
  rig *r = make(hp_panel_oled_128x64(), 0);
  model m;
  memset(&m, 0, sizeof m);
  m.v[5] = 400;
  single(r, 13, &m, 0);
  hp_key(&r->ui, HP_KEY_NEXT);
  single(r, 13, &m, 0);
  hp_key(&r->ui, HP_KEY_OK);
  single(r, 13, &m, 0);
  hp_turn(&r->ui, 7);
  CHECK(single(r, 13, &m, 0) == HP_CHANGED && m.v[5] == 407, "turn gave %d", (int)m.v[5]);
  hp_key(&r->ui, HP_KEY_BACK);
  CHECK(single(r, 13, &m, 0) == HP_CHANGED && m.v[5] == 400, "back gave %d", (int)m.v[5]);
  hp_key(&r->ui, HP_KEY_OK);
  single(r, 13, &m, 0);
  hp_turn(&r->ui, 900);
  single(r, 13, &m, 0);
  hp_key(&r->ui, HP_KEY_OK);
  CHECK(single(r, 13, &m, 0) == HP_COMMITTED && m.v[5] == 1000, "commit gave %d", (int)m.v[5]);
  free(r);
}

static void test_touch(void) {
  rig *r = make(hp_panel_tft_320x240(), 0);
  model m;
  memset(&m, 0, sizeof m);
  single(r, 13, &m, 0);
  hp_touch(&r->ui, 309, 100, true);
  CHECK(single(r, 13, &m, 0) == HP_CHANGED && m.v[5] == 1000, "drag gave %d", (int)m.v[5]);
  hp_touch(&r->ui, 0, 100, true);
  CHECK(single(r, 13, &m, 0) == HP_CHANGED && m.v[5] == 0, "drag back gave %d", (int)m.v[5]);
  hp_touch(&r->ui, 160, 100, true);
  hp_touch(&r->ui, 160, 100, false);
  CHECK(single(r, 13, &m, 0) == HP_COMMITTED && m.v[5] > 400 && m.v[5] < 600, "release gave %d", (int)m.v[5]);
  hp_touch(&r->ui, 10, 10, true);
  hp_touch(&r->ui, 10, 10, false);
  CHECK(single(r, 9, &m, 0) == HP_COMMITTED, "a tap between frames was lost");
  free(r);
}

static void test_refresh_plan(void) {
  hp_panel p = hp_panel_epd_296x128();
  p.partial_limit = 3;
  p.live_every_ms = 1000;
  p.settle_ms = 300;
  rig *r = make(p, 0);
  model m;
  memset(&m, 0, sizeof m);
  CHECK(single(r, 2, &m, 0) == 0 && r->dev.fulls == 1, "first frame is a full refresh");
  single(r, 2, &m, 10);
  CHECK(r->ui.refreshing && hp_wake_ms(&r->ui) == 0, "still busy");
  for (uint32_t t = 20; t < 60; t += 10) single(r, 2, &m, t);
  CHECK(hp_wake_ms(&r->ui) == RENEW_MS - 50, "idle wake %u", hp_wake_ms(&r->ui));
  uint32_t t = 100;
  for (int i = 0; i < 4; i++) {
    m.v[0]++;
    for (int k = 0; k < 5; k++) single(r, 2, &m, t += 10);
  }
  CHECK(r->dev.partials == 3 && r->dev.fulls == 2, "cleaning refresh: %d partial %d full", r->dev.partials, r->dev.fulls);
  free(r);

  r = make(p, 0);
  for (uint32_t k = 0; k < 5; k++) single(r, 3, &m, k);
  m.v[1] = 500;
  single(r, 3, &m, 400);
  CHECK(r->dev.partials == 0 && hp_wake_ms(&r->ui) == 600, "live waits, wake %u", hp_wake_ms(&r->ui));
  single(r, 3, &m, 1000);
  CHECK(r->dev.partials == 1, "live is due");
  free(r);
}

static int show_title(rig *r, const char *text, uint32_t now) {
  hp_begin(&r->ui, now);
  hp_title(&r->ui, text, NULL);
  return hp_end(&r->ui);
}

static void test_care(void) {
  hp_panel slow[] = {hp_panel_epd_bwr_296x128(), hp_panel_epd_bwry_250x122(), hp_panel_epd_e6_800x480()};
  slow[2].w = 320;
  slow[2].h = 160;
  for (int i = 0; i < 3; i++) {
    rig *r = make(slow[i], 0);
    r->dev.panel.busy = NULL;
    uint32_t from = i ? 0xFFFFF000u : 5;
    CHECK(show_title(r, "ONE", from) == HP_DREW, "the first picture shows at once");
    CHECK(show_title(r, "TWO", from + 1000) == HP_WAITING, "the panel must rest");
    CHECK(hp_wake_ms(&r->ui) == REST_MS - 1000, "wake %u", hp_wake_ms(&r->ui));
    hp_invalidate(&r->ui);
    CHECK(show_title(r, "TWO", from + REST_MS - 1) == HP_WAITING && hp_wake_ms(&r->ui) == 1, "invalidate must rest too");
    CHECK(show_title(r, "TWO", from + REST_MS) == HP_DREW, "the rest is over");
    CHECK(show_title(r, "TWO", from + REST_MS + 1) == HP_IDLE, "nothing is left to show");
    CHECK(r->dev.fulls == 2 && r->dev.partials == 0, "%d full, %d partial", r->dev.fulls, r->dev.partials);
    r->dev.panel.rest_ms = 0;
    CHECK(show_title(r, "THREE", from + REST_MS + 2) == HP_DREW, "the rest can be turned off");
    free(r);
  }

  rig *r = make(hp_panel_epd_296x128(), 0);
  r->dev.panel.busy = NULL;
  show_title(r, "STILL", 0);
  CHECK(show_title(r, "STILL", 10) == HP_IDLE && hp_wake_ms(&r->ui) == RENEW_MS - 10, "wake %u", hp_wake_ms(&r->ui));
  CHECK(show_title(r, "STILL", RENEW_MS - 1) == HP_IDLE && hp_wake_ms(&r->ui) == 1, "too soon to renew");
  CHECK(show_title(r, "STILL", RENEW_MS) == HP_DREW && r->dev.fulls == 2, "a still picture is renewed each day");
  CHECK(hp_wake_ms(&r->ui) == RENEW_MS, "wake after renewing %u", hp_wake_ms(&r->ui));
  r->dev.panel.renew_ms = 0;
  CHECK(show_title(r, "STILL", RENEW_MS * 3) == HP_IDLE && hp_wake_ms(&r->ui) == HP_NEVER, "renewing can be turned off");
  free(r);

  hp_panel safe[] = {hp_panel_epd_212x104(), hp_panel_epd_250x122(), hp_panel_epd_296x128(), hp_panel_epd_400x300(),
                     hp_panel_epd_800x480(), slow[0], slow[1], slow[2], hp_panel_oled_128x64(), hp_panel_tft_320x240(),
                     hp_panel_web(100, 100, 1)};
  for (size_t i = 0; i < sizeof safe / sizeof *safe; i++) CHECK(!hp_risks(&safe[i]), "preset %d has risks", (int)i);
  hp_panel p = slow[0];
  p.rest_ms = REST_MS - 1;
  CHECK(hp_risks(&p) == HP_RISK_REST, "short rest");
  p = slow[0];
  p.flags &= (uint8_t)~HP_FULL_ONLY;
  CHECK(hp_risks(&p) == HP_RISK_PARTIAL, "part refreshes on three colors");
  p = safe[2];
  p.renew_ms = RENEW_MS + 1;
  CHECK(hp_risks(&p) == HP_RISK_RENEW, "a day without a refresh");
  p = safe[2];
  p.partial_limit = 0;
  CHECK(!hp_risks(&p), "a full refresh each hour is enough");
  p.full_every_ms = 0;
  CHECK(hp_risks(&p) == HP_RISK_PARTIAL, "ghosts are never cleared");
}

static double light_of(uint16_t color) {
  double part[3] = {(color >> 11) / 31.0, (color >> 5 & 63) / 63.0, (color & 31) / 31.0};
  for (int i = 0; i < 3; i++) {
    double v = part[i], base = (v + 0.055) / 1.055, root = 1;
    for (int k = 0; k < 40; k++) root = (4 * root + base / (root * root * root * root)) / 5;
    part[i] = v <= 0.04045 ? v / 12.92 : base * base * root * root;
  }
  return 0.2126 * part[0] + 0.7152 * part[1] + 0.0722 * part[2];
}

static double contrast(uint16_t a, uint16_t b) {
  double x = light_of(a) + 0.05, y = light_of(b) + 0.05;
  return x > y ? x / y : y / x;
}

static void test_contrast(void) {
  CHECK(contrast(0, 0xFFFF) > 20.99 && contrast(0, 0xFFFF) < 21.01, "black on white is 21");
  CHECK(contrast(HP_RGB(128, 128, 128), 0xFFFF) > 3.7 && contrast(HP_RGB(128, 128, 128), 0xFFFF) < 4, "gray on white is 3.9");
  const uint16_t *themes[] = {hp_theme_dark, hp_theme_light, hp_theme_amber};
  for (int t = 0; t < 3; t++)
    for (int ink = HP_INK; ink < HP_INKS; ink++)
      for (int on = 0; on < 2 && ink != HP_GROUND; on++) {
        double c = contrast(themes[t][ink], themes[t][on ? HP_GROUND : HP_PAPER]);
        CHECK(c >= 4.5, "theme %d ink %d on %s is %.2f", t, ink, on ? "ground" : "paper", c);
      }
}

static void test_limits(void) {
  hp_panel p = make_panel(200, 200, HP_FMT_1H, 0);
  hp_ui ui;
  uint32_t mem[100];
  uint8_t strip[25];
  CHECK(!hp_init(&ui, &p, mem, 100, strip, sizeof strip), "too little memory accepted");
  CHECK(!hp_init(&ui, &p, mem, sizeof mem, strip, 24), "too short a strip accepted");
  CHECK(hp_init(&ui, &p, mem, sizeof mem, strip, sizeof strip), "init");
  hp_begin(&ui, 0);
  hp_rows(&ui, 20, NULL);
  for (int i = 0; i < 20; i++) hp_label(&ui, "HELLO", NULL);
  hp_done(&ui);
  CHECK(hp_end(&ui) == HP_ERR_MEMORY, "memory error hidden");
  hp_begin(&ui, 0);
  hp_label(&ui, "A", NULL);
  hp_label(&ui, "B", NULL);
  CHECK(hp_end(&ui) == HP_ERR_LAYOUT, "layout error hidden");
  hp_begin(&ui, 0);
  hp_label(&ui, "A", NULL);
  CHECK(hp_end(&ui) == HP_IDLE || ui.redraw == false, "recovers");

  char s[16];
  format_number(s, INT32_MIN, 0);
  CHECK(!strcmp(s, "-2147483648"), "%s", s);
  format_number(s, -5, 1);
  CHECK(!strcmp(s, "-0.5"), "%s", s);
  format_number(s, INT32_MIN, 9);
  CHECK(!strcmp(s, "-2.147483648"), "%s", s);
  format_number(s, 1205, 2);
  CHECK(!strcmp(s, "12.05"), "%s", s);
  CHECK(scale_to(INT32_MAX, INT32_MIN, INT32_MAX, 100) == 100, "wide range");
  CHECK(scale_from(100, 100, INT32_MIN, INT32_MAX, 1) == INT32_MAX, "wide range back");
}

static uint32_t slow_root(uint32_t v) {
  uint32_t low = 0, high = 65535;
  while (low < high) {
    uint32_t mid = (low + high + 1) / 2;
    if (mid * mid <= v)
      low = mid;
    else
      high = mid - 1;
  }
  return low;
}

static void test_root(void) {
  uint32_t seed = 1;
  for (int i = 0; i < 400000; i++) {
    seed = seed * 1664525u + 1013904223u;
    uint32_t v = i < 5000 ? (uint32_t)i : i < 5100 ? UINT32_MAX - (uint32_t)(i - 5000) : seed >> (i & 31), right = slow_root(v);
    const uint32_t guesses[] = {1, right ? right : 1, right + 16, right * 2 + 1, 65535, (seed >> 16) + 1};
    for (int k = 0; k < 6; k++) CHECK(root(v, guesses[k]) == right, "root of %u from %u", v, guesses[k]);
  }
}

static void test_fonts(void) {
  rig *r = make(hp_panel_web(160, 60, 1), 0);
  hp_ui *ui = &r->ui;
  const char *s = "A" HP_ICON_WIFI_OFF "温\xC2\xB0" "\xF0\x9F\x98\x80" "龘";
  int first = next_glyph(ui, &s), icon = next_glyph(ui, &s), cjk = next_glyph(ui, &s);
  CHECK(first == 'A' - 32 && icon == GLYPHS && cjk >= GLYPHS + 64, "glyphs %d %d %d", first, icon, cjk);
  CHECK(next_glyph(ui, &s) == 95 && next_glyph(ui, &s) == '?' - 32 && next_glyph(ui, &s) == '?' - 32, "fallback");
  CHECK(next_glyph(ui, &s) == -1, "end");
  static const char *const broken[] = {"\xE6", "\xE6\xB8", "\xFF\xFF", "\x80", "A\xC2"};
  for (int i = 0; i < 5; i++) {
    const char *b = broken[i];
    for (int n = 0; n < 4 && next_glyph(ui, &b) >= 0; n++) {}
    CHECK(!*b, "ran past the end of broken text %d", i);
  }
  CHECK(!hp_font(ui, test_cjk, sizeof test_cjk - 1), "cut-off font accepted");
  CHECK(!hp_font(ui, (const uint8_t *)"XX\1\0\0\0", 6), "wrong header accepted");
  while (ui->font_n < HP_MAX_FONTS) CHECK(hp_font(ui, test_cjk, sizeof test_cjk), "font %d refused", ui->font_n);
  CHECK(!hp_font(ui, test_cjk, sizeof test_cjk), "too many fonts accepted");
  hp_begin(ui, 0);
  hp_label(ui, "今天多云转晴，温度今天多云转晴，温度今天多云转晴，", NULL);
  CHECK(hp_end(ui) == HP_DREW, "draw");
  const hp_cmd *c = (const hp_cmd *)(const void *)ui->arena;
  const char *comma = "，";
  int mark = next_glyph(ui, &comma), lines = 0;
  for (int i = 0; i < ui->cmd_n; i++) {
    if (c[i].op != OP_TEXT) continue;
    const uint8_t *code = ui->arena + c[i].data;
    lines++;
    CHECK(((code[0] & 0x7F) << 8 | code[1]) != mark, "a line starts with a comma");
  }
  CHECK(lines == 2, "%d lines", lines);
  static const struct {
    const char *text;
    int lengths[2];
  } broken_lines[] = {{"BY 64\nDOTS", {5, 4}}, {"A B 今天多云转晴温度今天多云转晴温度今天多云", {4 + 2 * 16, 2 * 4}}};
  for (int i = 0; i < 2; i++) {
    hp_begin(ui, 1);
    hp_label(ui, broken_lines[i].text, NULL);
    CHECK(hp_end(ui) == HP_DREW && ui->cmd_n == 2, "two lines, not %d", ui->cmd_n);
    for (int k = 0; k < 2; k++)
      CHECK(c[k].len == broken_lines[i].lengths[k], "text %d line %d has %d bytes", i, k, c[k].len);
  }
  free(r);
}

static void test_qr(void) {
  rig *r = make(hp_panel_web(60, 60, 1), 0);
  hp_ui *ui = &r->ui;
  char s[136] = {0};
  for (int n = 0; n <= 135; n++) {
    if (n) s[n - 1] = (char)('A' + n % 26);
    hp_begin(ui, 0);
    bool drawn = hp_qr(ui, NULL, s, NULL);
    CHECK(hp_end(ui) < HP_ERR_MEMORY, "draw %d", n);
    CHECK(drawn == (n > 0 && n <= 134), "%d bytes: %d", n, drawn);
  }
  free(r);
  r = make(hp_panel_web(24, 24, 1), 0);
  hp_begin(&r->ui, 0);
  CHECK(!hp_qr(&r->ui, NULL, "HI", NULL), "too small for a code");
  hp_end(&r->ui);
  free(r);
}

static void test_colors(void) {
  hp_panel panels[2] = {hp_panel_epd_bwry_250x122(), hp_panel_epd_e6_800x480()};
  panels[1].w = 320;
  panels[1].h = 160;
  for (int i = 0; i < 2; i++) {
    rig *r = make(panels[i], 0);
    r->dev.panel.busy = NULL;
    model m;
    rng_state = 5;
    randomize(&m);
    hp_opt red;
    memset(&red, 0, sizeof red);
    red.ink = HP_C;
    int counts[16] = {0};
    for (uint32_t t = 0; t < 3; t++) {
      hp_begin(&r->ui, t * REST_MS);
      hp_title(&r->ui, t ? "HOT!" : "HOT", &red);
      CHECK(hp_end(&r->ui) == HP_DREW || t == 2, "draw %u", t);
    }
    CHECK(r->dev.fulls == 2 && r->dev.partials == 0, "%d full, %d partial", r->dev.fulls, r->dev.partials);
    for (int y = 0; y < r->dev.panel.h; y++)
      for (int x = 0; x < r->dev.panel.w; x++) counts[r->dev.screen[y][x] & 15]++;
    CHECK(counts[1] > 0 && counts[3] > 0 && counts[1] + counts[3] == r->dev.panel.w * r->dev.panel.h,
          "only white and red expected");
    free(r);
  }
}

static void test_steps(void) {
  rig *r = make(hp_panel_tft_240x135(), 0);
  model m;
  memset(&m, 0, sizeof m);
  single(r, 17, &m, 0);
  hp_key(&r->ui, HP_KEY_NEXT);
  hp_key(&r->ui, HP_KEY_OK);
  single(r, 17, &m, 0);
  hp_turn(&r->ui, 3);
  single(r, 17, &m, 0);
  hp_key(&r->ui, HP_KEY_OK);
  CHECK(single(r, 17, &m, 0) == HP_COMMITTED && m.bits == 8, "steps %x", m.bits);
  hp_key(&r->ui, HP_KEY_BACK);
  single(r, 17, &m, 0);
  CHECK(!r->ui.edit && m.bits == 8, "back leaves");
  hp_touch(&r->ui, 234, 10, true);
  hp_touch(&r->ui, 234, 10, false);
  CHECK(single(r, 17, &m, 0) == HP_COMMITTED && m.bits == 0x8008, "tap gave %x", m.bits);
  free(r);
}

static void test_more(void) {
  rig *r = make(hp_panel_web(160, 80, 1), 0);
  hp_ui *ui = &r->ui;
  int32_t from = 20, to = 80, index = 0;
  int events = 0;
  for (int i = 0; i < 4; i++) {
    static const int16_t x[4] = {40, 158, 2, 158};
    hp_touch(ui, x[i], 24, i != 3);
    hp_begin(ui, (uint32_t)i);
    events |= hp_range(ui, "LOOP", &from, &to, 0, 100, NULL);
    CHECK(hp_end(ui) < HP_ERR_MEMORY, "error");
    CHECK(from <= to, "the ends of a range crossed: %d to %d", (int)from, (int)to);
    if (i == 1) CHECK(from == 80 && to == 80, "the near end should stop at the far end, got %d to %d", (int)from, (int)to);
  }
  CHECK(events & HP_COMMITTED, "range never committed");
  static const char *const many[] = {"A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L"};
  hp_touch(ui, 20, 40, true);
  int event = 0;
  for (int i = 0; i < 2; i++) {
    hp_begin(ui, 10);
    event = hp_list(ui, "LIST", many, 12, &index, NULL);
    CHECK(hp_end(ui) < HP_ERR_MEMORY, "error");
    hp_touch(ui, 20, 40, false);
  }
  CHECK(event == HP_COMMITTED && index > 0 && index < 6, "tapped row %d", (int)index);
  int hit = -1;
  hp_touch(ui, 150, 70, true);
  for (int i = 0; i < 2; i++) {
    hp_begin(ui, 20);
    hit = hp_pads(ui, NULL, many, 4, 2, NULL);
    CHECK(hp_end(ui) < HP_ERR_MEMORY && (i || hit == -1), "a pad fired before release");
    hp_touch(ui, 150, 70, false);
  }
  CHECK(hit == 3, "hit pad %d", hit);
  static const struct {
    int32_t seconds;
    const char *want;
  } times[] = {{0, "00:00"}, {75, "01:15"}, {-9, "-00:09"}, {3661, "1:01:01"}, {INT32_MIN, "-596523:14:08"}};
  for (int i = 0; i < 5; i++) {
    hp_begin(ui, 30);
    hp_time(ui, NULL, times[i].seconds, NULL);
    hp_end(ui);
    const hp_cmd *c = (const hp_cmd *)(const void *)ui->arena;
    size_t n = strlen(times[i].want);
    CHECK(c->op == OP_TEXT && c->len == n, "time %d has %d characters", i, c->len);
    for (size_t k = 0; k < n; k++)
      CHECK(ui->arena[c->data + k] + 32 == times[i].want[k], "time %d is wrong at %zu", i, k);
  }
  free(r);
}

static void test_pictures(void) {
  static uint8_t ramp[64 * 64 * 2], px[HP_DITHER_BYTES(64, 64)];
  static int16_t work[HP_DITHER_WORK(64)];
  static const struct {
    int format, flags;
    unsigned codes;
  } kinds[] = {{HP_FMT_1H, HP_PAPER_IS_1, 0x03}, {HP_FMT_1V, 0, 0x03}, {HP_FMT_2H, HP_PAPER_IS_1, 0x93},
               {HP_FMT_BWR, HP_PAPER_IS_1, 0x0B}, {HP_FMT_2I, 0, 0x0F}, {HP_FMT_4I, 0, 0x6F}};
  for (int level = 0; level <= 255; level += 51) {
    memset(ramp, level, sizeof ramp);
    hp_picture from = {ramp, 64, 64, HP_PIC_GRAY, false, 0}, to = {NULL, 0, 0, 0, false, 0};
    for (int k = 0; k < 6; k++) {
      hp_panel p = make_panel(64, 64, kinds[k].format, kinds[k].flags);
      p.palette = p.format == HP_FMT_2I ? hp_colors_bwry : hp_colors_e6;
      CHECK(hp_dither(&p, &from, 64, 64, px, work, &to) && to.w == 64 && to.h == 64, "dither");
      int32_t sum = 0;
      for (int i = 0; i < 64 * 64; i++) {
        int code = px[i / 2] >> (i & 1 ? 0 : 4) & 15;
        CHECK(kinds[k].codes >> code & 1, "panel %d cannot show code %d", k, code);
        const int c[3] = {real[code][0], real[code][1], real[code][2]};
        sum += bright(c);
      }
      int want = even_out(level, k != 1), got = (int)(sum / (64 * 64));
      CHECK(got >= want - 6 && got <= want + 6, "gray %d on panel %d came out as %d, not %d", level, k, got, want);
      rig *r = make(p, 0);
      hp_begin(&r->ui, 0);
      hp_image(&r->ui, NULL, &to, NULL);
      CHECK(hp_end(&r->ui) == HP_DREW, "draw");
      to.stamp++;
      hp_begin(&r->ui, 1);
      hp_image(&r->ui, NULL, &to, NULL);
      CHECK(hp_end(&r->ui) == HP_DREW, "a new stamp should redraw");
      hp_begin(&r->ui, 2);
      hp_image(&r->ui, NULL, &to, NULL);
      CHECK(hp_end(&r->ui) == HP_IDLE, "the same picture should not redraw");
      free(r);
    }
  }
  hp_panel tft = hp_panel_tft_320x240();
  hp_picture from = {ramp, 64, 64, HP_PIC_565, false, 0}, to = {NULL, 0, 0, 0, false, 0};
  CHECK(!hp_dither(&tft, &from, 64, 64, px, work, &to), "RGB565 needs no dithering");
  for (int w = 21; w < 200; w += 7)
    for (int h = 21; h < 120; h += 9)
      for (int v = 0; v < 40; v++) {
        rig *t = make(hp_panel_web(w, h, 1), 0);
        hp_begin(&t->ui, 0);
        hp_rect cell = hp_peek(&t->ui);
        hp_tape(&t->ui, "T", v * 3, 0, 100, NULL);
        const hp_cmd *c = (const hp_cmd *)(const void *)t->ui.arena;
        for (int i = 0; i < t->ui.cmd_n; i++)
          CHECK(c[i].op != OP_FILL || (c[i].x >= cell.x && c[i].y >= cell.y && c[i].x + c[i].w <= cell.x + cell.w &&
                                       c[i].y + c[i].h <= cell.y + cell.h),
                "tape %dx%d at %d drew outside its cell", w, h, v * 3);
        hp_end(&t->ui);
        free(t);
      }
  static const int32_t ends[] = {INT32_MIN, -1, 0, 1, INT32_MAX};
  rig *r = make(hp_panel_web(320, 200, 1), 0);
  for (int i = 0; i < 125; i++) {
    hp_opt o;
    memset(&o, 0, sizeof o);
    o.step = ends[i / 25];
    int32_t a = ends[i % 5], b = ends[i / 5 % 5];
    hp_begin(&r->ui, (uint32_t)i);
    hp_cols(&r->ui, 3, NULL);
    hp_tape(&r->ui, "A", a, INT32_MIN, INT32_MAX, &o);
    hp_horizon(&r->ui, "B", (int)a, (int)b, &o);
    hp_compass(&r->ui, "C", (int)b, (int)a, &o);
    hp_done(&r->ui);
    CHECK(hp_end(&r->ui) < HP_ERR_MEMORY, "extreme values");
    check_text(&r->ui);
  }
  free(r);
}

static void test_cut(void) {
  rig *r = make(hp_panel_web(200, 20, 1), 0);
  static const char *const names[] = {"TUE 18", "FRI -2", HP_ICON_SUN " SOLAR TODAY", "ONE TWO THREE"};
  for (int i = 0; i < 4; i++) {
    int whole, all = fitting(&r->ui, names[i], 1, 999, &whole);
    for (int w = 0; w <= all; w++) {
      int bytes, wide = fitting(&r->ui, names[i], 1, w, &bytes), glyphs = 0, seen = 0, first = 0;
      const char *s = names[i];
      CHECK(wide <= w || !bytes, "%s is %d wide in %d", names[i], wide, w);
      for (int g; seen < bytes && (g = next_glyph(&r->ui, &s)) >= 0; glyphs++) seen += g < GLYPHS ? 1 : 2;
      const char *t = names[i];
      for (int g; (g = next_glyph(&r->ui, &t)) > 0;) first++;
      CHECK(glyphs <= first || !*s || *s == ' ', "%s was cut inside a word at %d", names[i], w);
    }
    CHECK(fitting(&r->ui, names[i], 1, all, &whole) == all, "%s does not fit its own width", names[i]);
  }
  free(r);
}

static int hold(rig *r, model *m, uint32_t *now, uint32_t ms) { return tap_button(r, 39, m, now, ms); }

static void test_input(void) {
  rig *r = make(hp_panel_oled_128x64(), 0);
  model m;
  uint32_t now = 1000;
  memset(&m, 0, sizeof m);
  hold(r, &m, &now, 50);
  hold(r, &m, &now, 600);
  CHECK(hold(r, &m, &now, 600) == HP_CHANGED && !strcmp(m.name, "q"), "one button typed '%s'", m.name);
  for (int i = 0; i < 80 && r->ui.key_at != length_of(key_set(0, true)) + KEY_DONE; i++) hold(r, &m, &now, 50);
  CHECK(hold(r, &m, &now, 600) == HP_COMMITTED && !r->ui.edit, "one button cannot finish");
  hold(r, &m, &now, 600);
  hp_key(&r->ui, HP_KEY_BACK);
  CHECK(single(r, 39, &m, now) == HP_NONE && !r->ui.typing && !strcmp(m.name, "q"), "leaving without a change");
  free(r);

  r = make(hp_panel_tft_320x240(), 0);
  memset(&m, 0, sizeof m);
  single(r, 39, &m, 0);
  hp_touch(&r->ui, 100, 12, true);
  hp_touch(&r->ui, 100, 12, false);
  single(r, 39, &m, 0);
  CHECK(r->ui.typing && r->ui.key_at == KEYS_ACROSS, "a touch opens the keyboard");
  const hp_cmd *c = (const hp_cmd *)(const void *)r->ui.arena;
  static const char wanted[] = "qp0a";
  for (int k = 0; k < 4; k++) {
    int x = -1, y = -1;
    for (int i = 0; i < r->ui.cmd_n; i++)
      if (c[i].op == OP_TEXT && c[i].len == 1 && c[i].y > 22 && r->ui.arena[c[i].data] == wanted[k] - 32) x = c[i].x + 2, y = c[i].y + 3;
    CHECK(x >= 0, "no key for %c", wanted[k]);
    hp_touch(&r->ui, x, y, true);
    single(r, 39, &m, 0);
    hp_touch(&r->ui, x, y, false);
    CHECK(single(r, 39, &m, 0) == HP_CHANGED && m.name[k] == wanted[k], "%c gave '%s'", wanted[k], m.name);
    single(r, 39, &m, 0);
  }
  hp_type(&r->ui, 8);
  hp_type(&r->ui, 'Z');
  CHECK(single(r, 39, &m, 0) == HP_CHANGED && !strcmp(m.name, "qp0Z"), "keyboard gave '%s'", m.name);
  for (int i = 0; i < 20; i++) {
    hp_type(&r->ui, 'x');
    single(r, 39, &m, 0);
  }
  CHECK(!strcmp(m.name, "qp0Zxxxxxxx"), "a full field became '%s'", m.name);
  hp_type(&r->ui, 13);
  CHECK(single(r, 39, &m, 0) == HP_COMMITTED && !r->ui.typing, "enter finishes");
  strcpy(m.name, "a温");
  hp_type(&r->ui, 8);
  CHECK(single(r, 39, &m, 0) == HP_CHANGED && !strcmp(m.name, "a"), "a wide character is deleted whole");
  free(r);

  r = make(hp_panel_tft_320x240(), 0);
  int32_t level = 5;
  char first[8] = "one", second[8] = "two";
  int a = 0, b = 0, f = 0;
  static const int16_t spots[4][2] = {{90, 90}, {90, 170}, {90, 10}, {200, 225}};
  for (int i = 0; i < 4; i++) {
    for (int down = 1; down >= 0; down--) {
      hp_touch(&r->ui, spots[i][0], spots[i][1], down);
      hp_begin(&r->ui, 0);
      hp_rows(&r->ui, 3, NULL);
      f = hp_fader(&r->ui, "LEVEL", &level, 0, 100, NULL);
      a = hp_input(&r->ui, "A", first, sizeof first, NULL);
      b = hp_input(&r->ui, "B", second, sizeof second, NULL);
      hp_done(&r->ui);
      hp_end(&r->ui);
      CHECK(a == HP_NONE && b == HP_NONE, "opening and closing is not an edit (%d %d, tap %d)", a, b, i);
    }
    CHECK((r->ui.typing != 0) == (i != 2), "tap %d leaves the wrong field open", i);
  }
  CHECK(f == HP_NONE && !strcmp(first, "one") && !strcmp(second, "two"), "text changed");
  free(r);
}

static int callout_lines(rig *r, int w, int h, int x, bool round) {
  static const char *const values[] = {"35", "-7", "6.9 SECONDS"};
  int16_t row[2] = {(int16_t)-h, 1}, col[2] = {(int16_t)-w, 1};
  hp_begin(&r->ui, 0);
  hp_rows(&r->ui, 2, row);
  hp_cols(&r->ui, 2, col);
  if (round)
    hp_scope(&r->ui, NULL, NULL, 0, -1, NULL);
  else
    hp_trail(&r->ui, NULL, NULL, 0, NULL);
  int before = r->ui.cmd_n;
  hp_callout(&r->ui, x, 20, names3, values, 3, NULL);
  int lines = r->ui.cmd_n - before;
  hp_skip(&r->ui);
  hp_done(&r->ui);
  hp_skip(&r->ui);
  hp_done(&r->ui);
  CHECK(hp_end(&r->ui) < HP_ERR_MEMORY, "error");
  check_text(&r->ui);
  return lines;
}

static void test_callout(void) {
  rig *r = make(hp_panel_tft_320x240(), 0);
  for (int x = -100; x <= 100; x += 25) {
    int seen = 0;
    for (int w = 10; w < 200; w++) {
      int now = callout_lines(r, w, 60, x, false);
      CHECK(now >= seen, "a callout lost lines going wider to %d at %d", w, x);
      seen = now;
    }
    CHECK(seen == 3 + 6, "a callout never shows all of its lines at %d", x);
    CHECK(callout_lines(r, 200, 60, x, true) == 3 + 6, "a callout does not use the space beside a round plot at %d", x);
    seen = 0;
    for (int h = 10; h < 100; h++) {
      int now = callout_lines(r, 120, h, x, false);
      CHECK(now >= seen, "a callout lost lines going taller to %d at %d", h, x);
      seen = now;
    }
  }
  free(r);
}

typedef struct {
  hp_about at[256];
  char said[256][64];
  int n;
} listener;

static listener heard[2];
static int listening;

static void listen(void *user, const hp_about *a) {
  (void)user;
  listener *l = &heard[listening];
  CHECK(l->n < 256, "too many widgets");
  size_t len = hp_say(a, l->said[l->n], sizeof l->said[0]);
  CHECK(len == strlen(l->said[l->n]), "hp_say returned %zu for %s", len, l->said[l->n]);
  l->at[l->n++] = *a;
}

static int listen_to(rig *r, model *m, uint32_t now, int which) {
  listening = which;
  heard[which].n = 0;
  r->dev.panel.tell = listen;
  return frame_of(r, m, now);
}

static int outside(const hp_ui *ui) {
  const hp_cmd *c = (const hp_cmd *)(const void *)ui->arena;
  int total = 0;
  for (int i = 0; i < ui->item_n; i++) {
    int last = i + 1 < ui->item_n ? ui->items[i + 1].cmd : ui->cmd_n;
    hp_rect r = ui->items[i].r;
    for (int k = ui->items[i].cmd; k < last; k++)
      if (c[k].op == OP_FILL || c[k].op == OP_SPARK || c[k].op == OP_BARS || c[k].op == OP_IMAGE || c[k].op == OP_DOTS)
        total += imax(r.x - c[k].x, 0) + imax(c[k].x + c[k].w - r.x - r.w, 0);
  }
  return total;
}

static void test_right_to_left(void) {
  for (int round = 0; round < 1500; round++) {
    model m, copy;
    randomize(&m);
    copy = m;
    hp_panel p = random_panel();
    rig *left = make(p, 0), *right = make(p, 0), *thin = make(p, (size_t)row_bytes(p.format, p.w) * (size_t)pick(1, 9));
    int z = p.zoom, wide = p.w / z;
    hp_rtl(&right->ui, true);
    hp_rtl(&thin->ui, true);
    CHECK(listen_to(left, &m, 0, 0) == HP_DREW && listen_to(right, &copy, 0, 1) == HP_DREW, "draw");
    frame_of(thin, &copy, 0);
    same_screen(right, thin, "right to left strip", round);
    check_text(&right->ui);
    CHECK(outside(&left->ui) == outside(&right->ui), "%d dots outside the cells became %d", outside(&left->ui), outside(&right->ui));
    CHECK(heard[0].n == heard[1].n, "%d widgets became %d", heard[0].n, heard[1].n);
    for (int i = 0; i < heard[0].n; i++) {
      const hp_about *a = &heard[0].at[i], *b = &heard[1].at[i];
      CHECK(b->r.x == wide * z - a->r.x - a->r.w && b->r.w == a->r.w && b->r.y == a->r.y && b->r.h == a->r.h,
            "%s is not mirrored: %d+%d and %d+%d in %d", heard[0].said[i], a->r.x, a->r.w, b->r.x, b->r.w, wide * z);
      CHECK(!strcmp(heard[0].said[i], heard[1].said[i]) && a->id == b->id, "%s became %s", heard[0].said[i], heard[1].said[i]);
    }
    CHECK(hp_parts(&left->ui) == hp_parts(&right->ui), "right to left shows other parts");
    int target = heard[1].n ? pick(0, heard[1].n - 1) : 0;
    for (int i = 0; i < heard[1].n; i++, target = (target + 1) % heard[1].n) {
      const hp_about *a = &heard[1].at[target];
      if (a->kind < HP_IS_BUTTON) continue;
      uint32_t id = a->id;
      int x = a->r.x + a->r.w / 2, y = a->r.y + a->r.h / 2;
      hp_touch(&right->ui, x, y, true);
      frame_of(right, &copy, 10);
      CHECK(right->ui.focus_id == id, "%s cannot be touched", heard[1].said[target]);
      hp_touch(&right->ui, x, y, false);
      frame_of(right, &copy, 20);
      break;
    }
    hp_rtl(&right->ui, false);
    right->ui.focus_id = 0;
    copy = m;
    rig *back = make(p, 0);
    hp_rtl(&back->ui, true);
    hp_rtl(&back->ui, false);
    frame_of(back, &copy, 0);
    same_screen(left, back, "left to right again", round);
    free(left);
    free(right);
    free(thin);
    free(back);
  }
}

static void ordered(rig *r, const char *s, const char *want) {
  hp_begin(&r->ui, 0);
  hp_label(&r->ui, s, NULL);
  hp_end(&r->ui);
  const hp_cmd *c = (const hp_cmd *)(void *)r->ui.arena;
  int at = 0;
  CHECK(r->ui.cmd_n == 1 && c->op == OP_TEXT, "one line expected");
  for (int i = 0; i < c->len;) {
    int g = next_glyph(&r->ui, &want), low = r->ui.arena[c->data + i++];
    if (low & 0x80) low = (low & 0x7F) << 8 | r->ui.arena[c->data + i++];
    CHECK(g == low, "%s: glyph %d is %d, expected %d", s, at, low, g);
    at++;
  }
  CHECK(!*want, "%s is too short", s);
}

static void test_order(void) {
  static const char *const lines[][2] = {
      {"HELLO (1)", "HELLO (1)"},
      {"\u05D0\u05D1\u05D2", "\u05D2\u05D1\u05D0"},
      {"\u05D0\u05D1 21.5\u00B0C", "21.5\u00B0C \u05D1\u05D0"},
      {"\u05D0 -5", "-5 \u05D0"},
      {"\u05D0-5", "5-\u05D0"},
      {"-5 \u05D0", "\u05D0 -5"},
      {"40% \u05D0", "\u05D0 40%"},
      {"\u20AA25 \u05D0", "\u05D0 \u20AA25"},
      {"\u05D0 09:41 \u05D1", "\u05D1 09:41 \u05D0"},
      {"\u05D0 (\u05D1)", "(\u05D1) \u05D0"},
      {"\u05D0 [WI-FI 2] \u05D1", "\u05D1 [WI-FI 2] \u05D0"},
      {"\u05D0!", "!\u05D0"},
      {HP_ICON_SUN " \u05D0", "\u05D0 " HP_ICON_SUN},
  };
  rig *r = make(hp_panel_tft_320x240(), 0);
  static uint8_t letters[6 + 4 * 9] = {'B', 'F', 1, 0, 0, 4, 0x05, 0xD0, 0x05, 0xD1, 0x05, 0xD2, 0x20, 0xAA};
  CHECK(hp_font(&r->ui, letters, sizeof letters), "font");
  hp_rtl(&r->ui, true);
  for (size_t i = 0; i < sizeof lines / sizeof *lines; i++) ordered(r, lines[i][0], lines[i][1]);
  hp_rtl(&r->ui, false);
  ordered(r, "\u05D0\u05D1 5", "\u05D0\u05D1 5");
  free(r);
}

static void heard_as(int i, const char *want) {
  CHECK(!strcmp(heard[0].said[i], want), "heard \"%s\", expected \"%s\"", heard[0].said[i], want);
}

static void test_about(void) {
  static const char *const rooms[] = {HP_ICON_SUN " KITCHEN", "HALL"};
  hp_panel p = hp_panel_tft_320x240();
  rig *r = make(p, 0);
  r->dev.panel.tell = listen;
  hp_opt temp = {0};
  temp.decimals = 1;
  temp.unit = "\u00B0""C";
  int32_t level = 40, from = 20, to = 80, room = 0;
  bool fan = true;
  uint32_t picked = 0;
  static const int stops[] = {-1, 1, 2, 2, 4, 4};
  for (int frame = 0; frame < 6; frame++) {
    listening = 0;
    heard[0].n = 0;
    if (frame == 1 || frame == 2) hp_key(&r->ui, HP_KEY_NEXT);
    if (frame == 3) hp_key(&r->ui, HP_KEY_OK);
    if (frame == 4) hp_pick(&r->ui, picked);
    hp_begin(&r->ui, (uint32_t)frame * 100);
    hp_rows(&r->ui, 7, NULL);
    hp_value(&r->ui, "TEMP", -215, &temp);
    hp_switch(&r->ui, "FAN", &fan, NULL);
    hp_fader(&r->ui, "MIX", &level, 0, 100, NULL);
    hp_range(&r->ui, "LOOP", &from, &to, 0, 100, NULL);
    hp_select(&r->ui, "ROOM", rooms, 2, &room, NULL);
    hp_count(&r->ui, "STEPS", 8000, 9000, NULL);
    hp_label(&r->ui, "HELLO", NULL);
    hp_done(&r->ui);
    CHECK(hp_end(&r->ui) < HP_ERR_MEMORY, "draw");
    CHECK(heard[0].n == 7, "%d widgets", heard[0].n);
    int selected = -1;
    for (int i = 0; i < 7; i++)
      if (heard[0].at[i].selected) {
        CHECK(selected < 0, "two widgets are selected");
        selected = i;
      }
    CHECK(selected == stops[frame], "widget %d is selected in frame %d", selected, frame);
    CHECK((heard[0].at[2].editing == 1) == (frame == 3), "editing in frame %d", frame);
    picked = heard[0].at[4].id;
  }
  heard_as(0, "TEMP, -21.5 \u00B0""C");
  heard_as(1, "FAN, ON");
  heard_as(2, "MIX, 40");
  heard_as(3, "LOOP, 20, 80");
  heard_as(4, "ROOM, KITCHEN");
  heard_as(5, "STEPS, 8000 /9000");
  heard_as(6, "HELLO");
  char small[8];
  CHECK(hp_say(&heard[0].at[1], small, sizeof small) == 7 && !strcmp(small, "FAN, ON"), "%s", small);
  CHECK(hp_say(&heard[0].at[1], small, 5) == 3 && !strcmp(small, "FAN"), "%s", small);
  CHECK(hp_say(&heard[0].at[1], small, 1) == 0 && !*small, "%s", small);
  free(r);
}

static void test_paging(void) {
  rig *r = make(hp_panel_oled_128x64(), 0);
  int visited = 0;
  hp_key(&r->ui, HP_KEY_NEXT);
  for (int turn = 0; turn < 24; turn++) {
    for (int pass = 0; pass < 2; pass++) {
      hp_begin(&r->ui, 0);
      hp_auto(&r->ui, 12, 50, 20);
      for (int i = 0; i < 12; i++) {
        char name[3] = {'N', (char)('A' + i), 0};
        bool visible = hp_peek(&r->ui).w > 0;
        hp_value(&r->ui, name, i, NULL);
        if (visible && pass && r->ui.focus_idx == i) visited |= 1 << i;
      }
      hp_done(&r->ui);
      CHECK(hp_end(&r->ui) < HP_ERR_MEMORY, "error");
    }
    hp_key(&r->ui, HP_KEY_NEXT);
  }
  CHECK(visited == 0xFFF, "paged cells reached: %x", visited);
  free(r);
}

static uint32_t screen_hash(const device *d) {
  bool layered = d->panel.format == HP_FMT_BWR;
  uint32_t h = 2166136261u;
  for (int y = 0; y < d->panel.h; y++)
    for (int x = 0; x < d->panel.w; x++) h = hash_byte(h, layered ? d->next[y][x] | d->red[y][x] << 1 : d->screen[y][x]);
  return h;
}

static void golden(FILE *f, bool write) {
  static const int16_t sizes[5][2] = {{30, 12}, {64, 32}, {40, 90}, {148, 64}, {300, 140}};
  static const uint8_t formats[4] = {HP_FMT_1H, HP_FMT_2H, HP_FMT_BWR, HP_FMT_IDX8};
  for (int kind = 0; kind < WIDGETS; kind++)
    for (int s = 0; s < 5; s++)
      for (int k = 0; k < 4; k++) {
        rng_state = 99;
        model m;
        randomize(&m);
        m.v[0] = 215;
        rig *r = make(make_panel(sizes[s][0], sizes[s][1], formats[k], 0), 0);
        single(r, kind, &m, 0);
        uint32_t now = screen_hash(&r->dev), then;
        int a, b, c;
        if (write)
          fprintf(f, "%d %d %d %08x\n", kind, s, k, now);
        else
          CHECK(fscanf(f, "%d %d %d %x", &a, &b, &c, &then) == 4 && a == kind && b == s && c == k && then == now,
                "widget %d at %dx%d format %d looks different", kind, sizes[s][0], sizes[s][1], formats[k]);
        free(r);
      }
}

static void test_golden(void) {
  FILE *f = fopen("test/golden.txt", "r");
  CHECK(f, "run from the repository root");
  golden(f, false);
  fclose(f);
}

static void parity_flush(void *user, const hp_rect *r, const uint8_t *px, size_t len, int plane) {
  uint32_t *h = user;
  (void)r;
  (void)plane;
  for (size_t i = 0; i < len; i++) *h = hash_byte(*h, px[i]);
}

static void test_parity(void) {
  hp_panel p = make_panel(296, 128, HP_FMT_1H, 0);
  uint32_t hash = 2166136261u, want = 0;
  p.flush = parity_flush;
  p.user = &hash;
  static uint32_t mem[512];
  static uint8_t strip[37 * 16];
  hp_ui ui;
  hp_opt temp;
  memset(&temp, 0, sizeof temp);
  temp.decimals = 1;
  temp.unit = "\xC2\xB0""C";
  int32_t pan = 25, mode = 1, level = 40;
  bool fan = true;
  CHECK(hp_init(&ui, &p, mem, sizeof mem, strip, sizeof strip), "init");
  hp_begin(&ui, 0);
  hp_rows(&ui, 2, NULL);
  hp_cols(&ui, 3, NULL);
  hp_meter(&ui, "GAIN", 70, 0, 100, NULL);
  hp_knob(&ui, "PAN", &pan, 0, 100, NULL);
  hp_value(&ui, "TEMP", 215, &temp);
  hp_done(&ui);
  hp_auto(&ui, 4, 60, 20);
  hp_switch(&ui, "FAN", &fan, NULL);
  hp_select(&ui, "MODE", names3, 3, &mode, NULL);
  hp_fader(&ui, "MIX", &level, 0, 100, NULL);
  hp_lamp(&ui, "LINK", true, NULL);
  hp_done(&ui);
  hp_done(&ui);
  CHECK(hp_end(&ui) == HP_DREW, "draw");
  FILE *f = fopen("test/parity.txt", "r");
  CHECK(f && fscanf(f, "%x", &want) == 1, "test/parity.txt is missing");
  fclose(f);
  CHECK(hash == want, "parity %08x, expected %08x", hash, want);
}

int main(int argc, char **argv) {
  if (argc > 1 && !strcmp(argv[1], "write-golden")) {
    FILE *f = fopen("test/golden.txt", "w");
    CHECK(f, "cannot write");
    golden(f, true);
    return fclose(f);
  }
  const char *only = argc > 1 ? argv[1] : "";
  struct {
    const char *name;
    void (*run)(void);
  } tests[] = {{"strips", test_strips}, {"pair", test_two_strips},       {"detail", test_detail},   {"button", test_one_button},
               {"edit", test_wrap_and_revert}, {"touch", test_touch},     {"refresh", test_refresh_plan},
               {"limits", test_limits},       {"care", test_care},           {"contrast", test_contrast},
                     {"paging", test_paging},
               {"root", test_root}, {"fonts", test_fonts},         {"colors", test_colors}, {"qr", test_qr}, {"steps", test_steps}, {"cut", test_cut}, {"more", test_more}, {"pictures", test_pictures}, {"input", test_input}, {"callout", test_callout},
               {"about", test_about}, {"order", test_order}, {"rtl", test_right_to_left},
               {"golden", test_golden},       {"parity", test_parity}};
  for (size_t i = 0; i < sizeof tests / sizeof *tests; i++) {
    if (*only && strcmp(only, tests[i].name)) continue;
    rng_state = 0x1234567;
    tests[i].run();
    printf("ok %s\n", tests[i].name);
  }
  if (!*only || !strcmp(only, "live")) {
    rng_state = 0x89ABCD;
    test_updates(false);
    puts("ok live");
  }
  if (!*only || !strcmp(only, "epaper")) {
    rng_state = 0xFEDCBA;
    test_updates(true);
    puts("ok epaper");
  }
  return 0;
}
