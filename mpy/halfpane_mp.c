#ifdef HALFPANE_NATMOD
#include "py/dynruntime.h"
#else
#include "py/runtime.h"
#endif

#include "../src/halfpane_icons.h"
#include "../src/halfpane_smooth.h"

#ifdef HALFPANE_NATMOD
void *memset(void *s, int c, size_t n) {
  volatile unsigned char *p = s;
  while (n--) *p++ = (unsigned char)c;
  return s;
}
void *memcpy(void *d, const void *s, size_t n) {
  volatile unsigned char *p = d;
  const unsigned char *q = s;
  while (n--) *p++ = *q++;
  return d;
}
size_t strlen(const char *s) {
  const volatile char *p = s;
  size_t n = 0;
  while (p[n]) n++;
  return n;
}
#endif

#define MAX_NAMES 32
#define MAX_BLIPS 64
#define MAX_EVENTS 32

typedef struct {
  hp_ui ui;
  hp_panel panel;
  mp_obj_t flush, refresh, busy, tell;
} screen;

static screen *screen_of(mp_obj_t o) {
  mp_buffer_info_t b;
  mp_get_buffer_raise(o, &b, MP_BUFFER_RW);
  if (b.len < sizeof(screen) + 8) mp_raise_ValueError(MP_ERROR_TEXT("not a screen"));
  return (screen *)(((uintptr_t)b.buf + 7) & ~(uintptr_t)7);
}

static void call_flush(void *user, const hp_rect *r, const uint8_t *px, size_t len, int plane) {
  screen *s = user;
  (void)px;
  mp_obj_t a[6] = {MP_OBJ_NEW_SMALL_INT(r->x),   MP_OBJ_NEW_SMALL_INT(r->y),
                   MP_OBJ_NEW_SMALL_INT(r->w),   MP_OBJ_NEW_SMALL_INT(r->h),
                   MP_OBJ_NEW_SMALL_INT((mp_int_t)len), MP_OBJ_NEW_SMALL_INT(plane)};
  mp_call_function_n_kw(s->flush, 6, 0, a);
}

static void call_refresh(void *user, const hp_rect *r, int mode) {
  screen *s = user;
  mp_obj_t a[5] = {MP_OBJ_NEW_SMALL_INT(r->x), MP_OBJ_NEW_SMALL_INT(r->y), MP_OBJ_NEW_SMALL_INT(r->w),
                   MP_OBJ_NEW_SMALL_INT(r->h), MP_OBJ_NEW_SMALL_INT(mode)};
  mp_call_function_n_kw(s->refresh, 5, 0, a);
}

static bool call_busy(void *user) {
  screen *s = user;
  return mp_obj_is_true(mp_call_function_n_kw(s->busy, 0, 0, NULL));
}

static void call_tell(void *user, const hp_about *a) {
  screen *s = user;
  char said[128];
  size_t n = hp_say(a, said, sizeof said);
  mp_obj_t r[4] = {MP_OBJ_NEW_SMALL_INT(a->r.x), MP_OBJ_NEW_SMALL_INT(a->r.y), MP_OBJ_NEW_SMALL_INT(a->r.w),
                   MP_OBJ_NEW_SMALL_INT(a->r.h)};
  mp_obj_t v[8] = {mp_obj_new_str(said, n),
                   mp_obj_new_int((int32_t)a->id),
                   MP_OBJ_NEW_SMALL_INT(a->kind),
                   mp_obj_new_int(a->value),
                   mp_obj_new_int(a->second),
                   mp_obj_new_bool(a->selected),
                   mp_obj_new_bool(a->editing != 0),
                   mp_obj_new_tuple(4, r)};
  mp_call_function_n_kw(s->tell, 8, 0, v);
}

static mp_obj_t size(void) { return MP_OBJ_NEW_SMALL_INT(sizeof(screen) + 8); }
static MP_DEFINE_CONST_FUN_OBJ_0(size_obj, size);

static mp_obj_t init(size_t n, const mp_obj_t *a) {
  (void)n;
  screen *s = screen_of(a[0]);
  mp_obj_t *v;
  size_t count;
  mp_obj_get_array(a[1], &count, &v);
  if (count != 12) mp_raise_ValueError(MP_ERROR_TEXT("panel needs 12 numbers"));
  mp_buffer_info_t mem, strip;
  mp_get_buffer_raise(a[2], &mem, MP_BUFFER_RW);
  mp_get_buffer_raise(a[3], &strip, MP_BUFFER_RW);
  s->panel.w = (int16_t)mp_obj_get_int(v[0]);
  s->panel.h = (int16_t)mp_obj_get_int(v[1]);
  s->panel.format = (uint8_t)mp_obj_get_int(v[2]);
  s->panel.flags = (uint8_t)mp_obj_get_int(v[3]);
  s->panel.zoom = (uint8_t)mp_obj_get_int(v[4]);
  s->panel.align = s->panel.flags & HP_BISTABLE ? 8 : 1;
  s->panel.partial_limit = (uint16_t)mp_obj_get_int(v[5]);
  s->panel.settle_ms = (uint16_t)mp_obj_get_int(v[6]);
  s->panel.full_every_ms = (uint32_t)mp_obj_get_int(v[7]);
  s->panel.live_every_ms = (uint32_t)mp_obj_get_int(v[8]);
  s->panel.rest_ms = (uint32_t)mp_obj_get_int(v[9]);
  s->panel.renew_ms = (uint32_t)mp_obj_get_int(v[10]);
  switch (mp_obj_get_int(v[11])) {
    case 1: s->panel.palette = hp_theme_light; break;
    case 2: s->panel.palette = hp_theme_amber; break;
    default: s->panel.palette = NULL; break;
  }
  if (s->panel.format == HP_FMT_2I) s->panel.palette = hp_colors_bwry;
  if (s->panel.format == HP_FMT_4I) s->panel.palette = hp_colors_e6;
  s->flush = a[4];
  s->refresh = a[5];
  s->busy = a[6];
  s->tell = a[7];
  s->panel.flush = call_flush;
  s->panel.refresh = s->refresh == mp_const_none ? NULL : call_refresh;
  s->panel.busy = s->busy == mp_const_none ? NULL : call_busy;
  s->panel.tell = s->tell == mp_const_none ? NULL : call_tell;
  s->panel.user = s;
  if (!hp_init(&s->ui, &s->panel, mem.buf, mem.len, strip.buf, strip.len))
    mp_raise_ValueError(MP_ERROR_TEXT("memory or strip too small"));
  return MP_OBJ_NEW_SMALL_INT(hp_risks(&s->panel));
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(init_obj, 8, 8, init);

static mp_obj_t font(mp_obj_t o, mp_obj_t data) {
  hp_ui *ui = &screen_of(o)->ui;
  if (data == mp_const_none) return mp_obj_new_bool(hp_font(ui, hp_icons, HP_ICONS_SIZE));
  if (data == mp_const_true) {
#ifdef HALFPANE_NATMOD
    return mp_const_false;
#else
    return mp_obj_new_bool(hp_font(ui, hp_smooth, HP_SMOOTH_SIZE));
#endif
  }
  mp_buffer_info_t b;
  mp_get_buffer_raise(data, &b, MP_BUFFER_READ);
  return mp_obj_new_bool(hp_font(ui, b.buf, b.len));
}
static MP_DEFINE_CONST_FUN_OBJ_2(font_obj, font);

static mp_obj_t begin(mp_obj_t o, mp_obj_t now) {
  hp_begin(&screen_of(o)->ui, (uint32_t)mp_obj_get_int(now));
  return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_2(begin_obj, begin);

static mp_obj_t end(mp_obj_t o) { return MP_OBJ_NEW_SMALL_INT(hp_end(&screen_of(o)->ui)); }
static MP_DEFINE_CONST_FUN_OBJ_1(end_obj, end);

static mp_obj_t wake(mp_obj_t o) {
  uint32_t ms = hp_wake_ms(&screen_of(o)->ui);
  return MP_OBJ_NEW_SMALL_INT(ms == HP_NEVER ? -1 : (mp_int_t)(ms > 0x3FFFFFFF ? 0x3FFFFFFF : ms));
}
static MP_DEFINE_CONST_FUN_OBJ_1(wake_obj, wake);

enum { DO_KEY, DO_TURN, DO_BUTTON, DO_TOUCH, DO_INVALIDATE, DO_AUTO, DO_DONE, DO_SKIP, DO_TYPE, DO_RTL, DO_PICK };

static mp_obj_t act(size_t n, const mp_obj_t *a) {
  hp_ui *ui = &screen_of(a[0])->ui;
  int v[3] = {0, 0, 0};
  for (size_t i = 2; i < n; i++) v[i - 2] = mp_obj_get_int(a[i]);
  switch (mp_obj_get_int(a[1])) {
    case DO_KEY: hp_key(ui, v[0]); break;
    case DO_TURN: hp_turn(ui, v[0]); break;
    case DO_BUTTON: hp_button(ui, v[0] != 0, (uint32_t)v[1]); break;
    case DO_TOUCH: hp_touch(ui, v[0], v[1], v[2] != 0); break;
    case DO_INVALIDATE: hp_invalidate(ui); break;
    case DO_AUTO: hp_auto(ui, v[0], v[1], v[2]); break;
    case DO_DONE: hp_done(ui); break;
    case DO_TYPE: hp_type(ui, v[0]); break;
    case DO_RTL: hp_rtl(ui, v[0] != 0); break;
    case DO_PICK: hp_pick(ui, (uint32_t)v[0]); break;
    default: hp_skip(ui); break;
  }
  return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(act_obj, 2, 5, act);

static mp_obj_t split(mp_obj_t o, mp_obj_t across, mp_obj_t list) {
  hp_ui *ui = &screen_of(o)->ui;
  mp_obj_t *v;
  size_t n;
  int16_t w[HP_MAX_WEIGHTS];
  mp_obj_get_array(list, &n, &v);
  bool plain = n > HP_MAX_WEIGHTS;
  for (size_t i = 0; i < n && !plain; i++) w[i] = (int16_t)mp_obj_get_int(v[i]);
  if (mp_obj_is_true(across))
    hp_cols(ui, (int)n, plain ? NULL : w);
  else
    hp_rows(ui, (int)n, plain ? NULL : w);
  return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_3(split_obj, split);

static mp_obj_t peek(mp_obj_t o) {
  hp_rect r = hp_peek(&screen_of(o)->ui);
  mp_obj_t v[4] = {MP_OBJ_NEW_SMALL_INT(r.x), MP_OBJ_NEW_SMALL_INT(r.y), MP_OBJ_NEW_SMALL_INT(r.w),
                   MP_OBJ_NEW_SMALL_INT(r.h)};
  return mp_obj_new_tuple(4, v);
}
static MP_DEFINE_CONST_FUN_OBJ_1(peek_obj, peek);

enum {
  W_GROUP, W_LABEL, W_TITLE, W_VALUE, W_METER, W_SCALE, W_SPARK, W_LAMP, W_PRESS,
  W_SWITCH, W_SELECT, W_FADER, W_KNOB, W_STEPPER, W_XY, W_SCOPE, W_TIMELINE, W_ICON, W_STATUS, W_STEPS,
  W_GAUGE, W_BARS, W_TIME, W_CHANGE, W_COUNT, W_TABLE, W_LOG, W_NOTICE, W_KEYS, W_LIST, W_PADS, W_RANGE,
  W_IMAGE, W_HORIZON, W_TAPE, W_COMPASS, W_WATERFALL, W_TRAIL, W_CALLOUT, W_INPUT,
  W_PLATE, W_LEVELS, W_CURVE, W_VU, W_WAVE, W_HINTS, W_ART, W_QR, W_BALANCE, W_RULER
};

static const int32_t *ints(mp_obj_t o, int *n) {
  mp_buffer_info_t b;
  if (o == mp_const_none) {
    *n = 0;
    return NULL;
  }
  mp_get_buffer_raise(o, &b, MP_BUFFER_READ);
  *n = (int)(b.len / 4);
  return b.buf;
}

static int names_of(mp_obj_t o, const char **out) {
  mp_obj_t *v;
  size_t n;
  mp_obj_get_array(o, &n, &v);
  if (n > MAX_NAMES) mp_raise_ValueError(MP_ERROR_TEXT("at most 32 names"));
  for (size_t i = 0; i < n; i++) out[i] = mp_obj_str_get_str(v[i]);
  return (int)n;
}

static const char *maybe(mp_obj_t o) { return o == mp_const_none ? NULL : mp_obj_str_get_str(o); }

static void options(hp_opt *o, mp_obj_t list) {
  mp_obj_t *v;
  size_t n;
  int history;
  mp_obj_get_array(list, &n, &v);
  if (n != 8) mp_raise_ValueError(MP_ERROR_TEXT("options need 8 items"));
  o->unit = v[0] == mp_const_none ? NULL : mp_obj_str_get_str(v[0]);
  o->decimals = (uint8_t)mp_obj_get_int(v[1]);
  o->ink = (uint8_t)mp_obj_get_int(v[2]);
  o->motion = (uint8_t)mp_obj_get_int(v[3]);
  o->max_parts = (uint8_t)mp_obj_get_int(v[4]);
  o->step = mp_obj_get_int(v[5]);
  o->has_peak = v[6] != mp_const_none;
  o->peak = o->has_peak ? mp_obj_get_int(v[6]) : 0;
  o->history = ints(v[7], &history);
  o->history_len = (uint16_t)(history > 65535 ? 65535 : history);
}

static hp_blip *blips_of(const int32_t *data, int n, hp_blip *out) {
  if (n > MAX_BLIPS) mp_raise_ValueError(MP_ERROR_TEXT("at most 64 marks"));
  for (int i = 0; i < n; i++, data += 4) {
    out[i].x = (int8_t)data[0];
    out[i].y = (int8_t)data[1];
    out[i].mark = (uint8_t)data[2];
    out[i].ink = (uint8_t)data[3];
  }
  return out;
}

static hp_event *events_of(const int32_t *data, int n, hp_event *out) {
  if (n > MAX_EVENTS) mp_raise_ValueError(MP_ERROR_TEXT("at most 32 events"));
  for (int i = 0; i < n; i++, data += 4) {
    out[i].at = data[0];
    out[i].lane = (uint8_t)data[1];
    out[i].mark = (uint8_t)data[2];
    out[i].ink = (uint8_t)data[3];
  }
  return out;
}

static void picture_of(hp_picture *p, const mp_buffer_info_t *b, int wide, int high, int format) {
  p->format = (uint8_t)format;
  size_t row = p->format == HP_PIC_565 ? (size_t)wide * 2 : p->format == HP_PIC_1 ? ((size_t)wide + 7) / 8
               : p->format == HP_PIC_CODES ? ((size_t)wide + 1) / 2 : (size_t)wide;
  if (wide < 1 || high < 1 || wide > 65535 || high > 65535 || p->format > HP_PIC_CODES || b->len / row < (size_t)high)
    mp_raise_ValueError(MP_ERROR_TEXT("too few pixels for that size"));
  p->px = b->buf;
  p->w = (uint16_t)wide;
  p->h = (uint16_t)high;
  p->fill = false;
  p->stamp = 0;
}

static mp_obj_t dither(size_t n, const mp_obj_t *a) {
  (void)n;
  screen *s = screen_of(a[0]);
  hp_picture from, out;
  mp_buffer_info_t pixels;
  mp_get_buffer_raise(a[1], &pixels, MP_BUFFER_READ);
  picture_of(&from, &pixels, mp_obj_get_int(a[2]), mp_obj_get_int(a[3]), mp_obj_get_int(a[4]));
  mp_obj_t *v;
  size_t count;
  mp_obj_get_array(a[5], &count, &v);
  if (count != 4) mp_raise_ValueError(MP_ERROR_TEXT("needs width, height and two buffers"));
  int w = mp_obj_get_int(v[0]), h = mp_obj_get_int(v[1]);
  mp_buffer_info_t px, work;
  mp_get_buffer_raise(v[2], &px, MP_BUFFER_WRITE);
  mp_get_buffer_raise(v[3], &work, MP_BUFFER_WRITE);
  if (w < 1 || h < 1 || w > 4096 || h > 4096 || px.len < HP_DITHER_BYTES(w, h) || work.len / 2 < HP_DITHER_WORK(w))
    mp_raise_ValueError(MP_ERROR_TEXT("buffer too small"));
  out.stamp = 0;
  if (!hp_dither(&s->panel, &from, w, h, px.buf, work.buf, &out)) return mp_const_none;
  mp_obj_t size_of[2] = {MP_OBJ_NEW_SMALL_INT(out.w), MP_OBJ_NEW_SMALL_INT(out.h)};
  return mp_obj_new_tuple(2, size_of);
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(dither_obj, 6, 6, dither);

enum { NUMBER = 'i', TEXT = 's', MAYBE_TEXT = 'o', NAMES = 'n', MAYBE_NAMES = 'm', DATA = 'd', READ = 'r', WRITE = 'w' };
static const char takes[W_RULER + 1][6] = {
    [W_VALUE] = "i", [W_METER] = "iii", [W_SCALE] = "iii", [W_SPARK] = "d", [W_LAMP] = "i", [W_SWITCH] =
    "i", [W_SELECT] = "in", [W_FADER] = "iii", [W_KNOB] = "iii", [W_STEPPER] = "iii", [W_XY] = "iiii",
    [W_SCOPE] = "di", [W_TIMELINE] = "ndiii", [W_ICON] = "s", [W_STATUS] = "n", [W_STEPS] = "iii", [W_GAUGE]
    = "iii", [W_BARS] = "dii", [W_TIME] = "i", [W_CHANGE] = "ii", [W_COUNT] = "ii", [W_TABLE] = "nn",
    [W_LOG] = "n", [W_NOTICE] = "s", [W_KEYS] = "iii", [W_LIST] = "in", [W_PADS] = "ni", [W_RANGE] = "iiii",
    [W_IMAGE] = "riiii", [W_HORIZON] = "ii", [W_TAPE] = "iii", [W_COMPASS] = "ii", [W_WATERFALL] = "riii",
    [W_TRAIL] = "d", [W_CALLOUT] = "iinn", [W_INPUT] = "w", [W_PLATE] = "so", [W_LEVELS] = "dmiii",
    [W_CURVE] = "dii", [W_VU] = "iii", [W_WAVE] = "dii", [W_HINTS] = "nd", [W_ART] = "riiii", [W_QR] = "s",
    [W_BALANCE] = "iiioo", [W_RULER] = "iii"};

static mp_obj_t widget(size_t n, const mp_obj_t *a) {
  hp_ui *ui = &screen_of(a[0])->ui;
  int kind = mp_obj_get_int(a[1]), event = 0;
  const char *label = maybe(a[2]);
  hp_opt o;
  options(&o, a[3]);
  if (kind < 0 || kind > W_RULER) mp_raise_ValueError(MP_ERROR_TEXT("unknown widget"));

  int32_t v[5] = {0, 0, 0, 0, 0}, *number = v;
  const char *text[2] = {NULL, NULL}, **word = text;
  const char *first[MAX_NAMES];
  union {
    const char *second[MAX_NAMES];
    hp_blip blips[MAX_BLIPS];
    hp_event events[MAX_EVENTS];
    hp_picture picture;
    hp_drawing art;
  } u;
  const char **names[2] = {first, u.second};
  int name_n[2] = {0, 0}, lists = 0, count = 0;
  const int32_t *data = NULL;
  mp_buffer_info_t b = {0};
  const mp_obj_t *next = a + 4, *stop = a + n;
  for (const char *type = takes[kind]; *type; type++, next++) {
    if (next == stop) mp_raise_ValueError(MP_ERROR_TEXT("too few values"));
    switch (*type) {
      case NUMBER: *number++ = mp_obj_get_int(*next); break;
      case TEXT: *word++ = mp_obj_str_get_str(*next); break;
      case MAYBE_TEXT: *word++ = maybe(*next); break;
      case MAYBE_NAMES:
        if (*next == mp_const_none) break;
      /* fall through */
      case NAMES:
        name_n[lists] = names_of(*next, names[lists]);
        lists++;
        break;
      case DATA: data = ints(*next, &count); break;
      default: mp_get_buffer_raise(*next, &b, *type == WRITE ? MP_BUFFER_RW : MP_BUFFER_READ); break;
    }
  }
  int pairs = name_n[0] < name_n[1] ? name_n[0] : name_n[1];

  switch (kind) {
    case W_GROUP: hp_group(ui, label); break;
    case W_LABEL: hp_label(ui, label, &o); break;
    case W_TITLE: hp_title(ui, label, &o); break;
    case W_VALUE: hp_value(ui, label, v[0], &o); break;
    case W_METER: hp_meter(ui, label, v[0], v[1], v[2], &o); break;
    case W_SCALE: hp_scale(ui, label, v[0], v[1], v[2], &o); break;
    case W_SPARK: hp_spark(ui, label, data, count, &o); break;
    case W_LAMP: hp_lamp(ui, label, v[0] != 0, &o); break;
    case W_PRESS: event = hp_press(ui, label, &o); break;
    case W_SWITCH: {
      bool on = v[0] != 0;
      event = hp_switch(ui, label, &on, &o);
      v[0] = on;
      break;
    }
    case W_SELECT: event = hp_select(ui, label, names[0], name_n[0], &v[0], &o); break;
    case W_FADER: event = hp_fader(ui, label, &v[0], v[1], v[2], &o); break;
    case W_KNOB: event = hp_knob(ui, label, &v[0], v[1], v[2], &o); break;
    case W_STEPPER: event = hp_stepper(ui, label, &v[0], v[1], v[2], &o); break;
    case W_XY: event = hp_xy(ui, label, &v[0], &v[1], v[2], v[3], &o); break;
    case W_SCOPE: hp_scope(ui, label, blips_of(data, count / 4, u.blips), count / 4, v[0], &o); break;
    case W_TIMELINE:
      hp_timeline(ui, names[0], name_n[0], events_of(data, count / 4, u.events), count / 4, v[0], v[1], v[2], &o);
      break;
    case W_ICON: hp_icon(ui, text[0], label, &o); break;
    case W_STATUS: hp_status(ui, label, names[0], name_n[0], &o); break;
    case W_STEPS: {
      uint32_t bits = (uint32_t)v[0];
      event = hp_steps(ui, label, &bits, v[1], v[2], &o);
      v[0] = (int32_t)bits;
      break;
    }
    case W_GAUGE: hp_gauge(ui, label, v[0], v[1], v[2], &o); break;
    case W_BARS: hp_bars(ui, label, data, count, v[0], v[1], &o); break;
    case W_TIME: hp_time(ui, label, v[0], &o); break;
    case W_CHANGE: hp_change(ui, label, v[0], v[1], &o); break;
    case W_COUNT: hp_count(ui, label, v[0], v[1], &o); break;
    case W_TABLE: hp_table(ui, names[0], names[1], pairs, &o); break;
    case W_LOG: hp_log(ui, names[0], name_n[0], &o); break;
    case W_NOTICE: hp_notice(ui, text[0], label, &o); break;
    case W_KEYS: hp_keys(ui, label, v[0], v[1], (uint32_t)v[2], &o); break;
    case W_LIST: event = hp_list(ui, label, names[0], name_n[0], &v[0], &o); break;
    case W_PADS:
      v[0] = hp_pads(ui, label, names[0], name_n[0], v[0], &o);
      event = v[0] < 0 ? HP_NONE : HP_COMMITTED;
      break;
    case W_RANGE: event = hp_range(ui, label, &v[0], &v[1], v[2], v[3], &o); break;
    case W_IMAGE:
      picture_of(&u.picture, &b, v[0], v[1], v[2] & 7);
      u.picture.fill = (v[2] & 8) != 0;
      u.picture.stamp = (uint16_t)v[3];
      hp_image(ui, label, &u.picture, &o);
      break;
    case W_HORIZON: hp_horizon(ui, label, v[0], v[1], &o); break;
    case W_TAPE: hp_tape(ui, label, v[0], v[1], v[2], &o); break;
    case W_COMPASS: hp_compass(ui, label, v[0], v[1], &o); break;
    case W_WATERFALL:
      picture_of(&u.picture, &b, v[0], v[1], HP_PIC_GRAY);
      hp_waterfall(ui, label, u.picture.px, u.picture.w, u.picture.h, v[2], &o);
      break;
    case W_TRAIL: hp_trail(ui, label, blips_of(data, count / 4, u.blips), count / 4, &o); break;
    case W_CALLOUT: hp_callout(ui, v[0], v[1], names[0], names[1], pairs, &o); break;
    case W_INPUT:
      if (!b.len) mp_raise_ValueError(MP_ERROR_TEXT("buffer too small"));
      ((char *)b.buf)[b.len - 1] = 0;
      event = hp_input(ui, label, b.buf, b.len, &o);
      break;
    case W_PLATE: hp_plate(ui, label, text[0], text[1], &o); break;
    case W_LEVELS:
      if (name_n[0] && name_n[0] < count) count = name_n[0];
      hp_levels(ui, label, name_n[0] ? names[0] : NULL, data, count, v[0], v[1], v[2], &o);
      break;
    case W_CURVE: hp_curve(ui, label, data, count, v[0], v[1], &o); break;
    case W_VU: hp_vu(ui, label, v[0], v[1], v[2], &o); break;
    case W_WAVE: hp_wave(ui, label, data, count, v[0], v[1], &o); break;
    case W_HINTS: hp_hints(ui, names[0], data, data && count < name_n[0] ? count : name_n[0], &o); break;
    case W_ART:
      if (v[0] < 1 || v[1] < 1 || v[2] < 1 || v[0] > 255 || v[1] > 255 || v[2] > 255 ||
          b.len < ((size_t)v[0] + 7) / 8 * (size_t)v[1] * (size_t)v[2])
        mp_raise_ValueError(MP_ERROR_TEXT("too few pixels for that size"));
      u.art.bits = b.buf;
      u.art.w = (uint8_t)v[0];
      u.art.h = (uint8_t)v[1];
      u.art.frames = (uint8_t)v[2];
      hp_art(ui, label, &u.art, v[3], &o);
      break;
    case W_QR: v[0] = hp_qr(ui, label, text[0], &o); break;
    case W_BALANCE: event = hp_balance(ui, label, text[0], text[1], &v[0], v[1], v[2], &o); break;
    default: event = hp_ruler(ui, label, &v[0], v[1], v[2], &o); break;
  }
  mp_obj_t out[3] = {MP_OBJ_NEW_SMALL_INT(event), mp_obj_new_int(v[0]), mp_obj_new_int(v[1])};
  return mp_obj_new_tuple(3, out);
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(widget_obj, 4, 9, widget);

#ifdef HALFPANE_NATMOD
mp_obj_t mpy_init(mp_obj_fun_bc_t *self, size_t n_args, size_t n_kw, mp_obj_t *args) {
  MP_DYNRUNTIME_INIT_ENTRY
  mp_store_global(MP_QSTR_size, MP_OBJ_FROM_PTR(&size_obj));
  mp_store_global(MP_QSTR_init, MP_OBJ_FROM_PTR(&init_obj));
  mp_store_global(MP_QSTR_font, MP_OBJ_FROM_PTR(&font_obj));
  mp_store_global(MP_QSTR_begin, MP_OBJ_FROM_PTR(&begin_obj));
  mp_store_global(MP_QSTR_end, MP_OBJ_FROM_PTR(&end_obj));
  mp_store_global(MP_QSTR_wake, MP_OBJ_FROM_PTR(&wake_obj));
  mp_store_global(MP_QSTR_act, MP_OBJ_FROM_PTR(&act_obj));
  mp_store_global(MP_QSTR_split, MP_OBJ_FROM_PTR(&split_obj));
  mp_store_global(MP_QSTR_peek, MP_OBJ_FROM_PTR(&peek_obj));
  mp_store_global(MP_QSTR_dither, MP_OBJ_FROM_PTR(&dither_obj));
  mp_store_global(MP_QSTR_widget, MP_OBJ_FROM_PTR(&widget_obj));
  MP_DYNRUNTIME_INIT_EXIT
}
#else
static const mp_rom_map_elem_t globals_table[] = {
    {MP_ROM_QSTR(MP_QSTR___name__), MP_ROM_QSTR(MP_QSTR__halfpane)},
    {MP_ROM_QSTR(MP_QSTR_size), MP_ROM_PTR(&size_obj)},
    {MP_ROM_QSTR(MP_QSTR_init), MP_ROM_PTR(&init_obj)},
    {MP_ROM_QSTR(MP_QSTR_font), MP_ROM_PTR(&font_obj)},
    {MP_ROM_QSTR(MP_QSTR_begin), MP_ROM_PTR(&begin_obj)},
    {MP_ROM_QSTR(MP_QSTR_end), MP_ROM_PTR(&end_obj)},
    {MP_ROM_QSTR(MP_QSTR_wake), MP_ROM_PTR(&wake_obj)},
    {MP_ROM_QSTR(MP_QSTR_act), MP_ROM_PTR(&act_obj)},
    {MP_ROM_QSTR(MP_QSTR_split), MP_ROM_PTR(&split_obj)},
    {MP_ROM_QSTR(MP_QSTR_peek), MP_ROM_PTR(&peek_obj)},
    {MP_ROM_QSTR(MP_QSTR_dither), MP_ROM_PTR(&dither_obj)},
    {MP_ROM_QSTR(MP_QSTR_widget), MP_ROM_PTR(&widget_obj)},
};
static MP_DEFINE_CONST_DICT(globals, globals_table);

const mp_obj_module_t halfpane_module = {
    .base = {&mp_type_module},
    .globals = (mp_obj_dict_t *)&globals,
};
MP_REGISTER_MODULE(MP_QSTR__halfpane, halfpane_module);
#endif
