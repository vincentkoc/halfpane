#include "../examples/demo.h"
#include "../examples/demo_ja.h"
#include "../examples/demo_ko.h"
#include "../examples/demo_zh.h"
#include "../examples/pocket.h"
#include "bistable_smooth.h"

enum { MIRRORED = 99, SCREENS = 192, MEMORY = 9216, STRIP = 65536 };

typedef struct {
  bi_ui ui;
  bi_panel panel;
  demo_state demo;
  pocket_state cards;
  uint32_t memory[MEMORY / 4];
  char said[96];
} screen;

static screen screens[SCREENS];
static uint8_t strip[STRIP];
static uint32_t colors[STRIP / 2];

enum { PHOTO_W = 240, PHOTO_H = 180, PREPARED = 6 };
static uint8_t photo_px[PHOTO_W * PHOTO_H * 2];
static bi_picture photo_shown;
static struct {
  int id, w, h, format;
  uint16_t stamp;
  bi_picture picture;
  uint8_t px[BI_DITHER_BYTES(PHOTO_W, PHOTO_H)];
} prepared[PREPARED];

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

static void on_tell(void *user, const bi_about *about) {
  static const char changing[] = ", changing";
  screen *s = user;
  if (!about->selected) return;
  size_t n = bi_say(about, s->said, sizeof s->said - sizeof changing);
  for (size_t i = 0; about->editing && i < sizeof changing; i++) s->said[n + i] = changing[i];
}

EXPORT(open) int open_screen(int id, int w, int h, int format, int flags, int zoom, int live_ms, int keep, int look) {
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
  s->panel.tell = on_tell;
  s->panel.user = s;
  s->panel.palette = look == 1 ? bi_theme_light : look == 2 ? bi_theme_amber : bi_theme_dark;
  if (format == BI_FMT_2I) s->panel.palette = bi_colors_bwry;
  if (format == BI_FMT_4I) s->panel.palette = bi_colors_e6;
  if (!keep) {
    demo_init(&s->demo);
    pocket_init(&s->cards);
  }
  return bi_init(&s->ui, &s->panel, s->memory, sizeof s->memory, strip, sizeof strip) &&
         bi_font(&s->ui, bi_icons, BI_ICONS_SIZE) && bi_font(&s->ui, bi_smooth, BI_SMOOTH_SIZE) && bi_font(&s->ui, demo_zh, sizeof demo_zh) &&
         bi_font(&s->ui, demo_ja, sizeof demo_ja) && bi_font(&s->ui, demo_ko, sizeof demo_ko);
}

EXPORT(expand) const uint32_t *expand(const uint8_t *px, int n) {
  for (int i = 0; i < n; i++) {
    uint32_t c = (uint32_t)px[2 * i] << 8 | px[2 * i + 1], r = c >> 11, g = c >> 5 & 63, b = c & 31;
    colors[i] = 0xFF000000u | (b * 527 + 23) >> 6 << 16 | (g * 259 + 33) >> 6 << 8 | (r * 527 + 23) >> 6;
  }
  return colors;
}

EXPORT(step) void step(int id) {
  demo_step(&screens[id].demo);
  pocket_step(&screens[id].cards, 1);
}

enum {
  ONE = 100,
  ONE_VALUE = ONE,
  ONE_METER,
  ONE_SCALE,
  ONE_SPARK,
  ONE_LAMP,
  ONE_SCOPE,
  ONE_TIMELINE,
  ONE_LABEL,
  ONE_TITLE,
  ONE_ICON,
  ONE_STATUS,
  ONE_PRESS,
  ONE_SWITCH,
  ONE_STEPS,
  ONE_SELECT,
  ONE_FADER,
  ONE_KNOB,
  ONE_STEPPER,
  ONE_XY,
  ONE_GAUGE,
  ONE_BARS,
  ONE_TIME,
  ONE_CHANGE,
  ONE_COUNT,
  ONE_TABLE,
  ONE_LOG,
  ONE_NOTICE,
  ONE_KEYS,
  ONE_LIST,
  ONE_PADS,
  ONE_RANGE,
  ONE_IMAGE,
  ONE_HORIZON,
  ONE_TAPE,
  ONE_COMPASS,
  ONE_PREPARED,
  ONE_WATERFALL,
  ONE_TRAIL,
  ONE_CALLOUT,
  ONE_INPUT,
  ONE_PLATE,
  ONE_LEVELS,
  ONE_CURVE,
  ONE_VU,
  ONE_WAVE,
  ONE_HINTS,
  ONE_ART,
  ONE_QR,
  ONE_BALANCE,
  ONE_RULER,
  ONE_MARK,
  ONE_END,
  POCKET = 200
};

static void prepare(bi_ui *ui, int id) {
  static int16_t work[BI_DITHER_WORK(PHOTO_W)];
  bi_picture from = photo_shown.px ? photo_shown : demo_lake;
  const bi_panel *p = &screens[id].panel;
  bi_rect r = bi_peek(ui);
  int w = r.w, h = r.h, at = 0;
  from.fill = true;
  while (at < PREPARED - 1 && prepared[at].w && prepared[at].id != id) at++;
  if (p->format == BI_FMT_565 || w > PHOTO_W || h > PHOTO_H) {
    bi_image(ui, NULL, &from, NULL);
    return;
  }
  if (prepared[at].id != id || prepared[at].w != w || prepared[at].h != h || prepared[at].format != p->format ||
      prepared[at].stamp != from.stamp) {
    prepared[at].id = id;
    prepared[at].w = w;
    prepared[at].h = h;
    prepared[at].format = p->format;
    prepared[at].stamp = from.stamp;
    bi_dither(p, &from, w, h, prepared[at].px, work, &prepared[at].picture);
  }
  bi_image(ui, NULL, &prepared[at].picture, NULL);
}

EXPORT(photo) uint8_t *photo(void) {
  photo_shown.px = photo_px;
  photo_shown.w = PHOTO_W;
  photo_shown.h = PHOTO_H;
  photo_shown.format = BI_PIC_565;
  photo_shown.stamp++;
  return photo_px;
}

static void one(bi_ui *ui, demo_state *d, pocket_state *p, int which) {
  static const char *const badges[] = {"09:41", BI_ICON_WIFI_3, BI_ICON_BATTERY_2};
  bi_opt percent = {0}, degrees = {0}, green = {0}, blue = {0}, bpm = {0}, feet = {0};
  percent.unit = "%";
  percent.ink = green.ink = BI_B;
  percent.has_peak = true;
  percent.peak = 90;
  degrees.unit = "\xC2\xB0" "C";
  degrees.decimals = 1;
  degrees.history = d->history;
  degrees.history_len = 48;
  blue.ink = BI_A;
  bpm.unit = "BPM";
  feet.unit = "FT";
  feet.step = 100;
  switch (which) {
    case ONE_VALUE: bi_value(ui, "TEMP", d->temp, &degrees); break;
    case ONE_METER: bi_meter(ui, "BATTERY", d->peak, 0, 100, &percent); break;
    case ONE_SCALE: bi_scale(ui, "TUNING", d->peak, 0, 100, &blue); break;
    case ONE_SPARK: bi_spark(ui, "LOAD", d->history, 48, &blue); break;
    case ONE_LAMP: bi_lamp(ui, "INVERTER", (d->beat & 4) != 0, &green); break;
    case ONE_SCOPE: bi_scope(ui, "RADAR", d->blips, 4, (int)d->sweep, &green); break;
    case ONE_TIMELINE: bi_timeline(ui, demo_lanes, 3, d->events, 14, 0, 15, d->beat, NULL); break;
    case ONE_LABEL: bi_label(ui, "Text wraps to the space it has. \xE6\xB8\xA9\xE5\xBA\xA6 too.", NULL); break;
    case ONE_TITLE: bi_title(ui, "KITCHEN", NULL); break;
    case ONE_ICON: bi_icon(ui, BI_ICON_RAIN, "RAIN", &blue); break;
    case ONE_STATUS: bi_status(ui, "KITCHEN", badges, 3, NULL); break;
    case ONE_PRESS:
      if (bi_press(ui, "ADD ONE", NULL) == BI_COMMITTED) d->temp += 10;
      break;
    case ONE_SWITCH: bi_switch(ui, "PUMP", &d->pump, NULL); break;
    case ONE_STEPS: bi_steps(ui, "KCK", &d->steps[0], 16, (int)d->beat, &blue); break;
    case ONE_SELECT: bi_select(ui, "WAVE", demo_waves, 4, &d->wave, NULL); break;
    case ONE_FADER: bi_fader(ui, "MIX", &d->mix, 0, 100, NULL); break;
    case ONE_KNOB: bi_knob(ui, "CUTOFF", &d->cutoff, 0, 127, NULL); break;
    case ONE_STEPPER: bi_stepper(ui, "TEMPO", &d->tempo, 40, 240, &bpm); break;
    case ONE_GAUGE: bi_gauge(ui, "CPU", d->peak, 0, 100, &percent); break;
    case ONE_BARS: bi_bars(ui, "BANDS", d->bands, 16, 0, 100, &blue); break;
    case ONE_TIME: bi_time(ui, "ELAPSED", 3600 + d->seconds, NULL); break;
    case ONE_CHANGE: bi_change(ui, "LOAD", d->peak, 60, NULL); break;
    case ONE_COUNT: bi_count(ui, "STEPS", d->walked, 9000, NULL); break;
    case ONE_TABLE: bi_table(ui, demo_facts, demo_values, 4, NULL); break;
    case ONE_LOG: bi_log(ui, demo_lines + d->beat / 4, 4, NULL); break;
    case ONE_NOTICE: bi_notice(ui, BI_ICON_ALERT, "The door has been open for ten minutes", NULL); break;
    case ONE_KEYS: bi_keys(ui, "CHORD", 0, 24, d->notes, &blue); break;
    case ONE_LIST: bi_list(ui, "SONGS", demo_songs, 8, &d->song, NULL); break;
    case ONE_PADS: {
      int hit = bi_pads(ui, "HITS", demo_hits, 8, 4, NULL);
      if (hit >= 0) d->steps[0] ^= 1u << hit;
      break;
    }
    case ONE_RANGE: bi_range(ui, "LOOP", &d->from, &d->to, 0, 100, NULL); break;
    case ONE_IMAGE: {
      bi_picture lake = photo_shown.px ? photo_shown : demo_lake;
      lake.fill = true;
      bi_image(ui, NULL, &lake, NULL);
      break;
    }
    case ONE_HORIZON: bi_horizon(ui, NULL, (int)d->pitch, (int)d->roll, NULL); break;
    case ONE_TAPE: bi_tape(ui, "ALTITUDE", d->height, 0, 20000, &feet); break;
    case ONE_COMPASS: bi_compass(ui, "HEADING", (int)d->heading, 90, NULL); break;
    case ONE_WATERFALL: bi_waterfall(ui, "120 MHZ", d->band[0], 48, 24, (int)d->row, &blue); break;
    case ONE_TRAIL: bi_trail(ui, "TRACK", d->path, 40, NULL); break;
    case ONE_CALLOUT: {
      static const char *const names[] = {"SHIP", "KN"}, *const values[] = {"04", "11.5"};
      bi_scope(ui, NULL, d->blips, 4, -1, NULL);
      bi_callout(ui, d->blips[0].x, d->blips[0].y, names, values, 2, &green);
      break;
    }
    case ONE_INPUT: bi_input(ui, "NAME", d->secret, sizeof d->secret, NULL); break;
    case ONE_PLATE: bi_plate(ui, "TRACK", "4", BI_ICON_STEREO " DRUMS", NULL); break;
    case ONE_LEVELS: {
      static const char *const names[] = {"1", "2", "3", "4", "5", "6"};
      bi_levels(ui, "TRACKS", names, p->tracks, 6, 0, 100, 2, NULL);
      break;
    }
    case ONE_CURVE: bi_curve(ui, "EQ", p->tone, 24, -30, 30, &blue); break;
    case ONE_VU: bi_vu(ui, "GAIN", p->level[0], 0, 100, NULL); break;
    case ONE_WAVE: bi_wave(ui, "TRIM", p->clip, 60, 14, 46, NULL); break;
    case ONE_HINTS: {
      static const char *const names[] = {"HIGH", "MID", "LOW"};
      bi_hints(ui, names, p->knobs, 3, &blue);
      break;
    }
    case ONE_ART: bi_art(ui, "120 BPM", &bi_art_metronome, (const uint8_t[]){0, 1, 2, 1}[p->tick / 4 & 3], NULL); break;
    case ONE_QR: bi_qr(ui, NULL, "WIFI:T:WPA;S:Bench;P:tea+solder;;", NULL); break;
    case ONE_BALANCE: bi_balance(ui, "PAN", "L", "R", &p->pan, -50, 50, NULL); break;
    case ONE_MARK: {
      static const bi_drawing *const marks[] = {&bi_cert_ce, &bi_cert_fcc, &bi_cert_ukca, &bi_cert_kc, &bi_cert_ccc, &bi_cert_weee};
      bi_art(ui, "SAMPLE", marks[p->tick / 24 % 6], 0, NULL);
      break;
    }
    case ONE_RULER: bi_ruler(ui, "SEND", &p->spot, 0, 100, &blue); break;
    default: bi_xy(ui, "AIM", &d->pad_x, &d->pad_y, 0, 100, NULL); break;
  }
}

EXPORT(frame) int frame(int id, int which, uint32_t now) {
  screen *s = &screens[id];
  s->said[0] = 0;
  bi_rtl(&s->ui, which == MIRRORED);
  bi_begin(&s->ui, now);
  if (which == MIRRORED)
    demo_draw(&s->ui, &s->demo, DEMO_ROOM);
  else if (which < DEMO_COUNT)
    demo_draw(&s->ui, &s->demo, which);
  else if (which == ONE_PREPARED)
    prepare(&s->ui, id);
  else if (which >= POCKET)
    pocket_draw(&s->ui, &s->cards, which - POCKET);
  else
    one(&s->ui, &s->demo, &s->cards, which);
  return bi_end(&s->ui);
}

EXPORT(wake) uint32_t wake(int id) { return bi_wake_ms(&screens[id].ui); }
EXPORT(parts) int parts(int id) { return bi_parts(&screens[id].ui); }
EXPORT(used) int used(int id) { return (int)bi_used(&screens[id].ui); }
EXPORT(said) const char *said(int id) { return screens[id].said; }
EXPORT(key) void key(int id, int k) { bi_key(&screens[id].ui, k); }
EXPORT(button) void button(int id, int down, uint32_t now) { bi_button(&screens[id].ui, down != 0, now); }
EXPORT(touch) void touch(int id, int x, int y, int down) { bi_touch(&screens[id].ui, x, y, down != 0); }

EXPORT(typing) int typing(int id) { return screens[id].ui.typing != 0; }
EXPORT(type) void type(int id, int character) { bi_type(&screens[id].ui, character); }

EXPORT(parity) int parity(int id) {
  static const char *const names[] = {"A", "B", "C"};
  bi_ui *ui = &screens[id].ui;
  bi_opt temp = {0};
  int32_t pan = 25, mode = 1, level = 40;
  bool fan = true;
  temp.decimals = 1;
  temp.unit = "\xC2\xB0" "C";
  ui->smooth = NULL;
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

EXPORT(theme) const uint16_t *theme(int which) {
  return which == 1 ? bi_theme_light : which == 2 ? bi_theme_amber : bi_theme_dark;
}
