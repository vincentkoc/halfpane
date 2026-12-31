#include "Halfpane.h"
#include "halfpane_art.h"
#include "halfpane_icons.h"
#include "halfpane_smooth.h"
#include "parrots.h"

#define EXPORT(name) __attribute__((export_name(#name)))

/* The page can give every demo screen its words in another language. It loads pairs of English and translated
   words, and the widget calls below look each label up. Labels without a translation stay as they are. */
enum { WORD_BYTES = 32768, WORD_SLOTS = 2048, LIST_ITEMS = 4096, SEEN_BYTES = 32768, FONT_BYTES = 16384 };
static char word_bytes[WORD_BYTES];
static struct {
  uint32_t hash;
  const char *from, *to;
} word_slots[WORD_SLOTS];
static bool words_on, seeing;
static const char *list_items[LIST_ITEMS];
static int list_used, seen_used;
static char seen[SEEN_BYTES];
static uint8_t page_font[FONT_BYTES];
static int page_font_len, page_font_slot;

static uint32_t word_hash(const char *s) {
  uint32_t h = 2166136261u;
  while (*s) h = (h ^ (uint8_t)*s++) * 16777619u;
  return h;
}
static bool same_word(const char *a, const char *b) {
  while (*a && *a == *b) a++, b++;
  return *a == *b;
}
static void note_word(const char *s) {
  for (int at = 0; at < seen_used; at++) {
    if (same_word(seen + at, s)) return;
    while (seen[at]) at++;
  }
  int n = 0;
  while (s[n]) n++;
  if (seen_used + n + 1 > SEEN_BYTES) return;
  for (int i = 0; i <= n; i++) seen[seen_used + i] = s[i];
  seen_used += n + 1;
}
static const char *word(const char *s) {
  if (!s || !*s) return s;
  if (seeing) note_word(s);
  if (!words_on) return s;
  uint32_t h = word_hash(s);
  for (unsigned i = h % WORD_SLOTS; word_slots[i].from; i = (i + 1) % WORD_SLOTS)
    if (word_slots[i].hash == h && same_word(word_slots[i].from, s)) return word_slots[i].to;
  return s;
}
/* Lists live until the frame ends, so each frame gets fresh room for them. */
static const char *const *words(const char *const *list, int n) {
  if (!list || n <= 0 || (!words_on && !seeing)) return list;
  if (list_used + n > LIST_ITEMS) return list;
  const char **out = list_items + list_used;
  list_used += n;
  for (int i = 0; i < n; i++) out[i] = word(list[i]);
  return out;
}

EXPORT(word_buffer) char *word_buffer(void) { return word_bytes; }
EXPORT(use_words) int use_words(int len) {
  int count = 0, at = 0;
  for (int i = 0; i < WORD_SLOTS; i++) word_slots[i].from = 0;
  words_on = false;
  if (len <= 0 || len > WORD_BYTES) return 0;
  while (at < len) {
    const char *from = word_bytes + at;
    while (at < len && word_bytes[at]) at++;
    if (++at >= len) break;
    const char *to = word_bytes + at;
    while (at < len && word_bytes[at]) at++;
    at++;
    if (!*from || count >= WORD_SLOTS / 2) continue;
    uint32_t h = word_hash(from);
    unsigned i = h % WORD_SLOTS;
    while (word_slots[i].from) i = (i + 1) % WORD_SLOTS;
    word_slots[i].hash = h;
    word_slots[i].from = from;
    word_slots[i].to = to;
    count++;
  }
  words_on = count > 0;
  return count;
}
EXPORT(font_buffer) uint8_t *font_buffer(void) { return page_font; }
/* The page font takes the place of one of the three demo fonts, so a screen keeps to four fonts. */
EXPORT(use_font) void use_font(int len, int slot) {
  page_font_len = len > 0 && len <= FONT_BYTES ? len : 0;
  page_font_slot = page_font_len ? slot : 0;
}
EXPORT(collect) void collect(int on) {
  seeing = on != 0;
  seen_used = 0;
}
EXPORT(collected) const char *collected(void) { return seen; }
EXPORT(collected_bytes) int collected_bytes(void) { return seen_used; }

#define hp_group(ui, t) hp_group(ui, word(t))
#define hp_label(ui, t, ...) hp_label(ui, word(t), __VA_ARGS__)
#define hp_title(ui, t, ...) hp_title(ui, word(t), __VA_ARGS__)
#define hp_icon(ui, i, t, ...) hp_icon(ui, i, word(t), __VA_ARGS__)
#define hp_notice(ui, i, t, ...) hp_notice(ui, i, word(t), __VA_ARGS__)
#define hp_status(ui, t, items, n, ...) hp_status(ui, word(t), words(items, n), n, __VA_ARGS__)
#define hp_table(ui, names, values, n, ...) hp_table(ui, words(names, n), words(values, n), n, __VA_ARGS__)
#define hp_log(ui, lines, n, ...) hp_log(ui, words(lines, n), n, __VA_ARGS__)
#define hp_hints(ui, names, values, n, ...) hp_hints(ui, words(names, n), values, n, __VA_ARGS__)
#define hp_timeline(ui, lanes, n, ...) hp_timeline(ui, words(lanes, n), n, __VA_ARGS__)
#define hp_callout(ui, x, y, names, values, n, ...) hp_callout(ui, x, y, words(names, n), words(values, n), n, __VA_ARGS__)
#define hp_levels(ui, t, names, values, n, ...) hp_levels(ui, word(t), words(names, n), values, n, __VA_ARGS__)
#define hp_select(ui, t, names, n, ...) hp_select(ui, word(t), words(names, n), n, __VA_ARGS__)
#define hp_list(ui, t, names, n, ...) hp_list(ui, word(t), words(names, n), n, __VA_ARGS__)
#define hp_pads(ui, t, names, n, ...) hp_pads(ui, word(t), words(names, n), n, __VA_ARGS__)
#define hp_plate(ui, t, big, note, ...) hp_plate(ui, word(t), word(big), word(note), __VA_ARGS__)
#define hp_balance(ui, t, low, high, ...) hp_balance(ui, word(t), word(low), word(high), __VA_ARGS__)
#define hp_value(ui, t, ...) hp_value(ui, word(t), __VA_ARGS__)
#define hp_meter(ui, t, ...) hp_meter(ui, word(t), __VA_ARGS__)
#define hp_scale(ui, t, ...) hp_scale(ui, word(t), __VA_ARGS__)
#define hp_spark(ui, t, ...) hp_spark(ui, word(t), __VA_ARGS__)
#define hp_lamp(ui, t, ...) hp_lamp(ui, word(t), __VA_ARGS__)
#define hp_gauge(ui, t, ...) hp_gauge(ui, word(t), __VA_ARGS__)
#define hp_bars(ui, t, ...) hp_bars(ui, word(t), __VA_ARGS__)
#define hp_time(ui, t, ...) hp_time(ui, word(t), __VA_ARGS__)
#define hp_change(ui, t, ...) hp_change(ui, word(t), __VA_ARGS__)
#define hp_count(ui, t, ...) hp_count(ui, word(t), __VA_ARGS__)
#define hp_compass(ui, t, ...) hp_compass(ui, word(t), __VA_ARGS__)
#define hp_curve(ui, t, ...) hp_curve(ui, word(t), __VA_ARGS__)
#define hp_vu(ui, t, ...) hp_vu(ui, word(t), __VA_ARGS__)
#define hp_wave(ui, t, ...) hp_wave(ui, word(t), __VA_ARGS__)
#define hp_art(ui, t, ...) hp_art(ui, word(t), __VA_ARGS__)
#define hp_qr(ui, t, ...) hp_qr(ui, word(t), __VA_ARGS__)
#define hp_press(ui, t, ...) hp_press(ui, word(t), __VA_ARGS__)
#define hp_switch(ui, t, ...) hp_switch(ui, word(t), __VA_ARGS__)
#define hp_steps(ui, t, ...) hp_steps(ui, word(t), __VA_ARGS__)
#define hp_range(ui, t, ...) hp_range(ui, word(t), __VA_ARGS__)
#define hp_fader(ui, t, ...) hp_fader(ui, word(t), __VA_ARGS__)
#define hp_knob(ui, t, ...) hp_knob(ui, word(t), __VA_ARGS__)
#define hp_ruler(ui, t, ...) hp_ruler(ui, word(t), __VA_ARGS__)
#define hp_stepper(ui, t, ...) hp_stepper(ui, word(t), __VA_ARGS__)
#define hp_xy(ui, t, ...) hp_xy(ui, word(t), __VA_ARGS__)
#define hp_keys(ui, t, ...) hp_keys(ui, word(t), __VA_ARGS__)
#define hp_scope(ui, t, ...) hp_scope(ui, word(t), __VA_ARGS__)
#define hp_waterfall(ui, t, ...) hp_waterfall(ui, word(t), __VA_ARGS__)
#define hp_trail(ui, t, ...) hp_trail(ui, word(t), __VA_ARGS__)
#define hp_input(ui, t, ...) hp_input(ui, word(t), __VA_ARGS__)
#define hp_image(ui, t, ...) hp_image(ui, word(t), __VA_ARGS__)
#define hp_horizon(ui, t, ...) hp_horizon(ui, word(t), __VA_ARGS__)
#define hp_tape(ui, t, ...) hp_tape(ui, word(t), __VA_ARGS__)

enum { PHOTO_W = 240, PHOTO_H = 180, PREPARED = 6 };
static uint8_t photo_px[PHOTO_W * PHOTO_H * 2];
static hp_picture photo_shown;
#define DEMO_PICTURE (photo_shown.px ? photo_shown : site_parrots)

#include "../examples/demo.h"
#include "../examples/demo_ja.h"
#include "../examples/demo_ko.h"
#include "../examples/demo_zh.h"
#include "../examples/pocket.h"
#include "halfpane_smooth.h"

enum { MIRRORED = 99, SCREENS = 192, MEMORY = 9216, STRIP = 65536 };

typedef struct {
  hp_ui ui;
  hp_panel panel;
  demo_state demo;
  pocket_state cards;
  uint32_t memory[MEMORY / 4];
  char said[96];
} screen;

static screen screens[SCREENS];
static uint8_t strip[STRIP];
static uint32_t colors[STRIP / 2];

static struct {
  int id, w, h, format;
  uint16_t stamp;
  hp_picture picture;
  uint8_t px[HP_DITHER_BYTES(PHOTO_W, PHOTO_H)];
} prepared[PREPARED];

__attribute__((import_module("env"), import_name("flush"))) void js_flush(int id, int x, int y, int w, int h,
                                                                       const uint8_t *px, int len, int plane);
__attribute__((import_module("env"), import_name("refresh"))) void js_refresh(int id, int x, int y, int w, int h,
                                                                         int mode);
__attribute__((import_module("env"), import_name("busy"))) int js_busy(int id);

static void on_flush(void *user, const hp_rect *r, const uint8_t *px, size_t len, int plane) {
  js_flush((int)((screen *)user - screens), r->x, r->y, r->w, r->h, px, (int)len, plane);
}
static void on_refresh(void *user, const hp_rect *r, int mode) {
  js_refresh((int)((screen *)user - screens), r->x, r->y, r->w, r->h, mode);
}
static bool on_busy(void *user) { return js_busy((int)((screen *)user - screens)) != 0; }

static void on_tell(void *user, const hp_about *about) {
  static const char changing[] = ", changing";
  screen *s = user;
  if (!about->selected) return;
  size_t n = hp_say(about, s->said, sizeof s->said - sizeof changing);
  for (size_t i = 0; about->editing && i < sizeof changing; i++) s->said[n + i] = changing[i];
}

EXPORT(open) int open_screen(int id, int w, int h, int format, int flags, int zoom, int live_ms, int keep, int look) {
  screen *s = &screens[id];
  s->panel = hp_panel_web(w, h, zoom);
  s->panel.format = (uint8_t)format;
  s->panel.flags = (uint8_t)flags;
  s->panel.align = flags & HP_BISTABLE ? 8 : 1;
  s->panel.partial_limit = 8;
  s->panel.settle_ms = 350;
  s->panel.live_every_ms = (uint32_t)live_ms;
  s->panel.flush = on_flush;
  s->panel.refresh = on_refresh;
  s->panel.busy = on_busy;
  s->panel.tell = on_tell;
  s->panel.user = s;
  s->panel.palette = look == 1 ? hp_theme_light : look == 2 ? hp_theme_amber : hp_theme_dark;
  if (format == HP_FMT_2I) s->panel.palette = hp_colors_bwry;
  if (format == HP_FMT_4I) s->panel.palette = hp_colors_e6;
  if (!keep) {
    demo_init(&s->demo);
    pocket_init(&s->cards);
  }
  return hp_init(&s->ui, &s->panel, s->memory, sizeof s->memory, strip, sizeof strip) &&
         hp_font(&s->ui, hp_icons, HP_ICONS_SIZE) && hp_font(&s->ui, hp_smooth, HP_SMOOTH_SIZE) &&
         (page_font_slot == 1 ? hp_font(&s->ui, page_font, (size_t)page_font_len) : hp_font(&s->ui, demo_zh, sizeof demo_zh)) &&
         (page_font_slot == 2 ? hp_font(&s->ui, page_font, (size_t)page_font_len) : hp_font(&s->ui, demo_ja, sizeof demo_ja)) &&
         (page_font_slot == 3 ? hp_font(&s->ui, page_font, (size_t)page_font_len) : hp_font(&s->ui, demo_ko, sizeof demo_ko));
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

static void prepare(hp_ui *ui, int id) {
  static int16_t work[HP_DITHER_WORK(PHOTO_W)];
  hp_picture from = DEMO_PICTURE;
  const hp_panel *p = &screens[id].panel;
  hp_rect r = hp_peek(ui);
  int w = r.w, h = r.h, at = 0;
  from.fill = true;
  while (at < PREPARED - 1 && prepared[at].w && prepared[at].id != id) at++;
  if (p->format == HP_FMT_565 || w > PHOTO_W || h > PHOTO_H) {
    hp_image(ui, NULL, &from, NULL);
    return;
  }
  if (prepared[at].id != id || prepared[at].w != w || prepared[at].h != h || prepared[at].format != p->format ||
      prepared[at].stamp != from.stamp) {
    prepared[at].id = id;
    prepared[at].w = w;
    prepared[at].h = h;
    prepared[at].format = p->format;
    prepared[at].stamp = from.stamp;
    hp_dither(p, &from, w, h, prepared[at].px, work, &prepared[at].picture);
  }
  hp_image(ui, NULL, &prepared[at].picture, NULL);
}

EXPORT(photo) uint8_t *photo(void) {
  photo_shown.px = photo_px;
  photo_shown.w = PHOTO_W;
  photo_shown.h = PHOTO_H;
  photo_shown.format = HP_PIC_565;
  photo_shown.stamp++;
  return photo_px;
}

static void one(hp_ui *ui, demo_state *d, pocket_state *p, int which) {
  static const char *const badges[] = {"09:41", HP_ICON_WIFI_3, HP_ICON_BATTERY_2};
  hp_opt percent = {0}, degrees = {0}, green = {0}, blue = {0}, bpm = {0}, feet = {0};
  percent.unit = "%";
  percent.ink = green.ink = HP_B;
  percent.has_peak = true;
  percent.peak = 90;
  degrees.unit = "\xC2\xB0" "C";
  degrees.decimals = 1;
  degrees.history = d->history;
  degrees.history_len = 48;
  blue.ink = HP_A;
  bpm.unit = "BPM";
  feet.unit = "FT";
  feet.step = 100;
  switch (which) {
    case ONE_VALUE: hp_value(ui, "TEMP", d->temp, &degrees); break;
    case ONE_METER: hp_meter(ui, "BATTERY", d->peak, 0, 100, &percent); break;
    case ONE_SCALE: hp_scale(ui, "TUNING", d->peak, 0, 100, &blue); break;
    case ONE_SPARK: hp_spark(ui, "LOAD", d->history, 48, &blue); break;
    case ONE_LAMP: hp_lamp(ui, "INVERTER", (d->beat & 4) != 0, &green); break;
    case ONE_SCOPE: hp_scope(ui, "RADAR", d->blips, 4, (int)d->sweep, &green); break;
    case ONE_TIMELINE: hp_timeline(ui, demo_lanes, 3, d->events, 14, 0, 15, d->beat, NULL); break;
    case ONE_LABEL: hp_label(ui, "Text wraps to the space it has. \xE6\xB8\xA9\xE5\xBA\xA6 too.", NULL); break;
    case ONE_TITLE: hp_title(ui, "KITCHEN", NULL); break;
    case ONE_ICON: hp_icon(ui, HP_ICON_RAIN, "RAIN", &blue); break;
    case ONE_STATUS: hp_status(ui, "KITCHEN", badges, 3, NULL); break;
    case ONE_PRESS:
      if (hp_press(ui, "ADD ONE", NULL) == HP_COMMITTED) d->temp += 10;
      break;
    case ONE_SWITCH: hp_switch(ui, "PUMP", &d->pump, NULL); break;
    case ONE_STEPS: hp_steps(ui, "KCK", &d->steps[0], 16, (int)d->beat, &blue); break;
    case ONE_SELECT: hp_select(ui, "WAVE", demo_waves, 4, &d->wave, NULL); break;
    case ONE_FADER: hp_fader(ui, "MIX", &d->mix, 0, 100, NULL); break;
    case ONE_KNOB: hp_knob(ui, "CUTOFF", &d->cutoff, 0, 127, NULL); break;
    case ONE_STEPPER: hp_stepper(ui, "TEMPO", &d->tempo, 40, 240, &bpm); break;
    case ONE_GAUGE: hp_gauge(ui, "CPU", d->peak, 0, 100, &percent); break;
    case ONE_BARS: hp_bars(ui, "BANDS", d->bands, 16, 0, 100, &blue); break;
    case ONE_TIME: hp_time(ui, "ELAPSED", 3600 + d->seconds, NULL); break;
    case ONE_CHANGE: hp_change(ui, "LOAD", d->peak, 60, NULL); break;
    case ONE_COUNT: hp_count(ui, "STEPS", d->walked, 9000, NULL); break;
    case ONE_TABLE: hp_table(ui, demo_facts, demo_values, 4, NULL); break;
    case ONE_LOG: hp_log(ui, demo_lines + d->beat / 4, 4, NULL); break;
    case ONE_NOTICE: hp_notice(ui, HP_ICON_ALERT, "The door has been open for ten minutes", NULL); break;
    case ONE_KEYS: hp_keys(ui, "CHORD", 0, 24, d->notes, &blue); break;
    case ONE_LIST: hp_list(ui, "SONGS", demo_songs, 8, &d->song, NULL); break;
    case ONE_PADS: {
      int hit = hp_pads(ui, "HITS", demo_hits, 8, 4, NULL);
      if (hit >= 0) d->steps[0] ^= 1u << hit;
      break;
    }
    case ONE_RANGE: hp_range(ui, "LOOP", &d->from, &d->to, 0, 100, NULL); break;
    case ONE_IMAGE: {
      hp_picture lake = DEMO_PICTURE;
      lake.fill = true;
      hp_image(ui, NULL, &lake, NULL);
      break;
    }
    case ONE_HORIZON: hp_horizon(ui, NULL, (int)d->pitch, (int)d->roll, NULL); break;
    case ONE_TAPE: hp_tape(ui, "ALTITUDE", d->height, 0, 20000, &feet); break;
    case ONE_COMPASS: hp_compass(ui, "HEADING", (int)d->heading, 90, NULL); break;
    case ONE_WATERFALL: hp_waterfall(ui, "120 MHZ", d->band[0], 48, 24, (int)d->row, &blue); break;
    case ONE_TRAIL: hp_trail(ui, "TRACK", d->path, 40, NULL); break;
    case ONE_CALLOUT: {
      static const char *const names[] = {"SHIP", "KN"}, *const values[] = {"04", "11.5"};
      hp_scope(ui, NULL, d->blips, 4, -1, NULL);
      hp_callout(ui, d->blips[0].x, d->blips[0].y, names, values, 2, &green);
      break;
    }
    case ONE_INPUT: hp_input(ui, "NAME", d->secret, sizeof d->secret, NULL); break;
    case ONE_PLATE: hp_plate(ui, "TRACK", "4", HP_ICON_STEREO " DRUMS", NULL); break;
    case ONE_LEVELS: {
      static const char *const names[] = {"1", "2", "3", "4", "5", "6"};
      hp_levels(ui, "TRACKS", names, p->tracks, 6, 0, 100, 2, NULL);
      break;
    }
    case ONE_CURVE: hp_curve(ui, "EQ", p->tone, 24, -30, 30, &blue); break;
    case ONE_VU: hp_vu(ui, "GAIN", p->level[0], 0, 100, NULL); break;
    case ONE_WAVE: hp_wave(ui, "TRIM", p->clip, 60, 14, 46, NULL); break;
    case ONE_HINTS: {
      static const char *const names[] = {"HIGH", "MID", "LOW"};
      hp_hints(ui, names, p->knobs, 3, &blue);
      break;
    }
    case ONE_ART: hp_art(ui, "120 BPM", &hp_art_metronome, (const uint8_t[]){0, 1, 2, 1}[p->tick / 4 & 3], NULL); break;
    case ONE_QR: hp_qr(ui, NULL, "WIFI:T:WPA;S:Bench;P:tea+solder;;", NULL); break;
    case ONE_BALANCE: hp_balance(ui, "PAN", "L", "R", &p->pan, -50, 50, NULL); break;
    case ONE_MARK: {
      static const hp_drawing *const marks[] = {&hp_cert_ce, &hp_cert_fcc, &hp_cert_ukca, &hp_cert_kc, &hp_cert_ccc, &hp_cert_weee};
      hp_art(ui, "SAMPLE", marks[p->tick / 24 % 6], 0, NULL);
      break;
    }
    case ONE_RULER: hp_ruler(ui, "SEND", &p->spot, 0, 100, &blue); break;
    default: hp_xy(ui, "AIM", &d->pad_x, &d->pad_y, 0, 100, NULL); break;
  }
}

EXPORT(frame) int frame(int id, int which, uint32_t now) {
  screen *s = &screens[id];
  s->said[0] = 0;
  list_used = 0;
  hp_rtl(&s->ui, which == MIRRORED);
  hp_begin(&s->ui, now);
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
  return hp_end(&s->ui);
}

EXPORT(wake) uint32_t wake(int id) { return hp_wake_ms(&screens[id].ui); }
EXPORT(parts) int parts(int id) { return hp_parts(&screens[id].ui); }
EXPORT(used) int used(int id) { return (int)hp_used(&screens[id].ui); }
EXPORT(said) const char *said(int id) { return screens[id].said; }
EXPORT(key) void key(int id, int k) { hp_key(&screens[id].ui, k); }
EXPORT(button) void button(int id, int down, uint32_t now) { hp_button(&screens[id].ui, down != 0, now); }
EXPORT(touch) void touch(int id, int x, int y, int down) { hp_touch(&screens[id].ui, x, y, down != 0); }

EXPORT(typing) int typing(int id) { return screens[id].ui.typing != 0; }
EXPORT(type) void type(int id, int character) { hp_type(&screens[id].ui, character); }

EXPORT(parity) int parity(int id) {
  static const char *const names[] = {"A", "B", "C"};
  hp_ui *ui = &screens[id].ui;
  hp_opt temp = {0};
  int32_t pan = 25, mode = 1, level = 40;
  bool fan = true;
  temp.decimals = 1;
  temp.unit = "\xC2\xB0" "C";
  ui->smooth = NULL;
  list_used = 0;
  hp_begin(ui, 0);
  hp_rows(ui, 2, NULL);
  hp_cols(ui, 3, NULL);
  hp_meter(ui, "GAIN", 70, 0, 100, NULL);
  hp_knob(ui, "PAN", &pan, 0, 100, NULL);
  hp_value(ui, "TEMP", 215, &temp);
  hp_done(ui);
  hp_auto(ui, 4, 60, 20);
  hp_switch(ui, "FAN", &fan, NULL);
  hp_select(ui, "MODE", names, 3, &mode, NULL);
  hp_fader(ui, "MIX", &level, 0, 100, NULL);
  hp_lamp(ui, "LINK", true, NULL);
  hp_done(ui);
  hp_done(ui);
  return hp_end(ui);
}

EXPORT(theme) const uint16_t *theme(int which) {
  return which == 1 ? hp_theme_light : which == 2 ? hp_theme_amber : hp_theme_dark;
}
