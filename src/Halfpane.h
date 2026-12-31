/* Halfpane. Copyright (c) 2026 Vincent Koc. SPDX-License-Identifier: MIT */
#ifndef HALFPANE_H
#define HALFPANE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HP_VERSION "0.1.0"
#define HP_NEVER 0xFFFFFFFFu
#define HP_MAX_DEPTH 6
#define HP_MAX_WEIGHTS 8
#define HP_MAX_PAGERS 4
#define HP_MAX_FONTS 4
#define HP_DRAWS 19
#define HP_MAX_TYPED 8
#define HP_DITHER 0x8000u
#define HP_RGB(r, g, b) ((uint16_t)(((r) >> 3 << 11) | ((g) >> 2 << 5) | ((b) >> 3)))

typedef struct {
  int16_t x, y, w, h;
} hp_rect;

enum { HP_PAPER, HP_INK, HP_MUTED, HP_GROUND, HP_A, HP_B, HP_C, HP_D, HP_INKS };

enum {
  HP_FMT_1H,
  HP_FMT_1V,
  HP_FMT_2H,
  HP_FMT_BWR,
  HP_FMT_565,
  HP_FMT_IDX8,
  HP_FMT_2I,
  HP_FMT_4I
};

/**
 * HP_TWO_STRIPS splits the strip in two, so one half can be sent while the next is drawn. `flush` may then
 * return before the pixels are sent. It must first wait for the ones from the call before, and so must
 * `refresh`.
 */
enum { HP_PAPER_IS_1 = 1, HP_BISTABLE = 2, HP_OLD_PLANE = 4, HP_FULL_ONLY = 8, HP_TWO_STRIPS = 16 };

enum { HP_PLANE_NEW, HP_PLANE_OLD, HP_PLANE_RED };

enum { HP_REFRESH_PARTIAL, HP_REFRESH_FULL };

enum { HP_DEFAULT, HP_STATIC, HP_SETTLE, HP_LIVE };

enum { HP_NONE, HP_CHANGED, HP_COMMITTED };

/** What hp_risks can find. */
enum { HP_RISK_REST = 1, HP_RISK_RENEW = 2, HP_RISK_PARTIAL = 4 };

/** What a widget is, in hp_about. HP_IS_BUTTON and those after it are controls. */
enum {
  HP_IS_TEXT,
  HP_IS_READING,
  HP_IS_GRAPH,
  HP_IS_PICTURE,
  HP_IS_LAMP,
  HP_IS_TILT,
  HP_IS_BUTTON,
  HP_IS_SWITCH,
  HP_IS_SLIDER,
  HP_IS_PAIR,
  HP_IS_CHOICE,
  HP_IS_FIELD,
  HP_IS_GRID
};

enum { HP_KEY_NEXT, HP_KEY_PREV, HP_KEY_OK, HP_KEY_BACK };

enum {
  HP_IDLE,
  HP_DREW,
  HP_WAITING,
  HP_REFRESHING,
  HP_ERR_MEMORY,
  HP_ERR_LAYOUT
};

enum {
  HP_PART_VALUE = 1,
  HP_PART_GRAPHIC = 2,
  HP_PART_LABEL = 4,
  HP_PART_SCALE = 8,
  HP_PART_HISTORY = 16,
  HP_PART_CONTROLS = 32
};

enum { HP_MARK_SQUARE, HP_MARK_DIAMOND, HP_MARK_PLUS, HP_MARK_CROSS, HP_MARK_TICK };

/**
 * What one widget shows, for speech or a screen reader. The text is only valid during the call.
 *
 * `text` is set when the widget shows words, such as a choice or ON. Otherwise the number is in `value`, and
 * the second number of a range or an XY pad in `second`. `r` is in pixels. `editing` is 1, or 2 when the
 * second number is being changed.
 */
typedef struct {
  const char *label, *text, *unit;
  int32_t value, second, lo, hi;
  uint32_t id;
  hp_rect r;
  uint8_t kind, decimals, editing;
  bool selected;
} hp_about;

typedef struct {
  int16_t w, h;
  uint8_t format, flags, zoom, align;
  uint16_t partial_limit;
  uint16_t settle_ms;
  uint32_t full_every_ms;
  uint32_t live_every_ms;
  /**
   * The shortest time between two refreshes. Refreshing a color panel sooner than its maker allows can
   * damage it. Even hp_invalidate waits for this.
   */
  uint32_t rest_ms;
  /** The longest time without a refresh. Panels that hold one picture for days can keep a trace of it. */
  uint32_t renew_ms;
  const uint16_t *palette;
  void (*flush)(void *user, const hp_rect *r, const uint8_t *px, size_t len, int plane);
  void (*refresh)(void *user, const hp_rect *r, int mode);
  bool (*busy)(void *user);
  /** Called for each widget on the screen, in order, while you draw. Optional. */
  void (*tell)(void *user, const hp_about *about);
  void *user;
} hp_panel;

typedef struct {
  const char *unit;
  uint8_t decimals;
  uint8_t ink;
  uint8_t motion;
  uint8_t max_parts;
  int32_t step;
  bool has_peak;
  int32_t peak;
  const int32_t *history;
  uint16_t history_len;
} hp_opt;

typedef struct {
  int8_t x, y;
  uint8_t mark, ink;
} hp_blip;

typedef struct {
  int32_t at;
  uint8_t lane, mark, ink;
} hp_event;

enum { HP_PIC_GRAY, HP_PIC_565, HP_PIC_1, HP_PIC_CODES };

/**
 * A picture. The pixels are read when a frame ends. On e-paper, keep them unchanged until the refresh
 * has finished as well.
 *
 * HP_PIC_GRAY has one byte per pixel and HP_PIC_565 has two, high byte first. Both are scaled and
 * dithered for the panel as they are drawn. HP_PIC_1 has one bit per pixel, and HP_PIC_CODES is what
 * hp_dither and tools/image.py make. Those two are shown dot for dot.
 */
typedef struct {
  const uint8_t *px;
  uint16_t w, h;
  uint8_t format;
  /** Fill the space and crop the rest. Otherwise the whole picture is shown. */
  bool fill;
  /** Change this when the pixels change. */
  uint16_t stamp;
} hp_picture;

/** A drawing in one ink, one bit per pixel. Frames follow each other in `bits`, which must stay in memory. */
typedef struct {
  const uint8_t *bits;
  uint8_t w, h, frames;
} hp_drawing;

typedef struct {
  hp_rect r;
  uint32_t id;
  int32_t acc, sum;
  int16_t fixed, gap, room;
  int16_t weights[HP_MAX_WEIGHTS];
  uint8_t kind, n, i, cols, cap, pager;
  bool weighted;
} hp_box;

typedef struct {
  uint32_t hash;
  hp_rect r;
  uint16_t cmd;
  uint8_t motion, spare;
} hp_item;

typedef struct {
  uint32_t hash;
  hp_rect r;
} hp_shown;

typedef struct {
  uint8_t op, ink, a, b;
  int16_t x, y, w, h;
  uint16_t data, len;
} hp_cmd;

typedef void (*hp_draw)(const void *raster, const hp_cmd *cmd, const uint8_t *data);
typedef bool (*hp_glyph)(const void *raster, const hp_cmd *cmd, int x, int y, int glyph);

typedef struct {
  const hp_panel *panel;
  hp_item *items;
  hp_shown *shown;
  uint8_t *arena;
  uint8_t *strip;
  uint32_t arena_len;
  uint32_t strip_len;
  uint32_t bytes;
  uint16_t item_cap, item_n, shown_n, cmd_n;
  const uint8_t *fonts[HP_MAX_FONTS];
  const uint8_t *smooth;
  hp_draw draw[HP_DRAWS];
  hp_glyph soft, wide;
  void (*order)(void *ui, uint8_t *out, const char *text, int n);
  uint8_t font_n;

  hp_box stack[HP_MAX_DEPTH];
  uint8_t depth;
  uint8_t pages[HP_MAX_PAGERS];
  uint8_t pager_n;
  uint8_t error;
  uint8_t parts;
  bool recording, redraw, again, refreshing, refresh_full, second, lit;
  hp_rect refresh_rect;

  uint32_t now, last_refresh, last_full, wake;
  uint32_t settle_sig, settle_since;
  uint16_t partials;

  uint32_t focus_id, active_id;
  int16_t focus_idx, focus_n, focus_total, focus_want;
  int16_t nav, adjust;
  uint8_t edit, grip;
  bool focus_seen, focus_on, ok, back, one_button;
  int32_t undo[2];

  int16_t tx, ty, touch_x, mirror;
  bool t_down, t_press, t_release, press, release;

  uint32_t button_at;
  uint8_t button;
  uint8_t typed_n, key_page;
  char typed[HP_MAX_TYPED];
  int16_t key_at;
  uint32_t typing, typed_from;
  hp_rect plot, field;
} hp_ui;

bool hp_init(hp_ui *ui, const hp_panel *panel, void *mem, size_t mem_len, uint8_t *strip,
             size_t strip_len);
bool hp_font(hp_ui *ui, const uint8_t *font, size_t len);
/**
 * Lays the screen out from right to left. Call it before hp_begin. Numbers and Latin words still read from left
 * to right. Graphs, dials, maps and keyboards keep their direction.
 */
void hp_rtl(hp_ui *ui, bool on);
void hp_begin(hp_ui *ui, uint32_t now_ms);
int hp_end(hp_ui *ui);
bool hp_poll(hp_ui *ui, uint32_t now_ms);
uint32_t hp_wake_ms(const hp_ui *ui);
void hp_invalidate(hp_ui *ui);
int hp_parts(const hp_ui *ui);
size_t hp_used(const hp_ui *ui);
size_t hp_ui_size(void);
/**
 * Checks e-paper settings you have changed against what panel makers usually ask for. Returns 0 or a mix of:
 * HP_RISK_REST when a color or full-refresh panel may refresh again within 180 seconds, HP_RISK_RENEW when a
 * day can pass without a refresh, and HP_RISK_PARTIAL when ghosts are never cleared or a three-color panel
 * gets part refreshes. Your panel's data sheet has the last word.
 */
int hp_risks(const hp_panel *panel);

void hp_key(hp_ui *ui, int key);
void hp_turn(hp_ui *ui, int steps);
void hp_button(hp_ui *ui, bool down, uint32_t now_ms);
/** A key from a real keyboard: printable ASCII, 8 to delete or 13 to finish. Goes to the hp_input in use. */
void hp_type(hp_ui *ui, int character);
void hp_touch(hp_ui *ui, int x, int y, bool down);
/** Selects a control by its `id` from hp_about, for a screen reader that moves by itself. */
void hp_pick(hp_ui *ui, uint32_t id);
/** Writes what a widget says, such as "FAN, ON" or "TEMP, 21.5 C". Returns the length without the 0. */
size_t hp_say(const hp_about *about, char *out, size_t size);

void hp_rows(hp_ui *ui, int n, const int16_t *weights);
void hp_cols(hp_ui *ui, int n, const int16_t *weights);
void hp_auto(hp_ui *ui, int n, int min_w, int min_h);
void hp_group(hp_ui *ui, const char *title);
void hp_done(hp_ui *ui);
void hp_skip(hp_ui *ui);
hp_rect hp_peek(const hp_ui *ui);

void hp_label(hp_ui *ui, const char *text, const hp_opt *opt);
void hp_title(hp_ui *ui, const char *text, const hp_opt *opt);
void hp_icon(hp_ui *ui, const char *icon, const char *label, const hp_opt *opt);
void hp_status(hp_ui *ui, const char *title, const char *const *items, int n, const hp_opt *opt);
void hp_value(hp_ui *ui, const char *label, int32_t value, const hp_opt *opt);
void hp_meter(hp_ui *ui, const char *label, int32_t value, int32_t lo, int32_t hi,
              const hp_opt *opt);
void hp_scale(hp_ui *ui, const char *label, int32_t value, int32_t lo, int32_t hi,
              const hp_opt *opt);
void hp_spark(hp_ui *ui, const char *label, const int32_t *data, int n, const hp_opt *opt);
void hp_lamp(hp_ui *ui, const char *label, bool on, const hp_opt *opt);
void hp_gauge(hp_ui *ui, const char *label, int32_t value, int32_t lo, int32_t hi,
              const hp_opt *opt);
void hp_bars(hp_ui *ui, const char *label, const int32_t *data, int n, int32_t lo, int32_t hi,
             const hp_opt *opt);
void hp_time(hp_ui *ui, const char *label, int32_t seconds, const hp_opt *opt);
void hp_change(hp_ui *ui, const char *label, int32_t value, int32_t before, const hp_opt *opt);
void hp_count(hp_ui *ui, const char *label, int32_t value, int32_t of, const hp_opt *opt);
void hp_table(hp_ui *ui, const char *const *names, const char *const *values, int n,
              const hp_opt *opt);
void hp_log(hp_ui *ui, const char *const *lines, int n, const hp_opt *opt);
void hp_notice(hp_ui *ui, const char *icon, const char *text, const hp_opt *opt);
/** Piano keys from note `low` (0 is a C). Bit 0 of `down` is the first key. */
void hp_keys(hp_ui *ui, const char *label, int low, int n, uint32_t down, const hp_opt *opt);
void hp_scope(hp_ui *ui, const char *label, const hp_blip *blips, int n, int sweep,
              const hp_opt *opt);
void hp_timeline(hp_ui *ui, const char *const *lanes, int lane_n, const hp_event *events,
                 int event_n, int32_t from, int32_t to, int32_t now, const hp_opt *opt);

/**
 * Rows of readings from 0 to 255 as shades, newest at the top, such as a spectrum over time. `data` holds
 * `rows` rows of `across` bytes, and `newest` is the row written last. Going down the screen, it reads
 * backwards from there and wraps. Keep the bytes in place, as for a picture.
 */
void hp_waterfall(hp_ui *ui, const char *label, const uint8_t *data, int across, int rows, int newest,
                  const hp_opt *opt);
/** Where something has been. Points go from oldest to newest, from -100 to 100, and older ones fade. */
void hp_trail(hp_ui *ui, const char *label, const hp_blip *path, int n, const hp_opt *opt);
/**
 * Names and values in a small box that points at a spot on the widget drawn just before. It takes no cell.
 * `x` and `y` go from -100 to 100.
 */
void hp_callout(hp_ui *ui, int x, int y, const char *const *names, const char *const *values, int n,
                const hp_opt *opt);
/**
 * Text the user can edit in place. `size` is the size of `text` in bytes, counting the 0 at the end.
 * OK or a touch opens a keyboard, and HP_COMMITTED means the user has finished. Going back keeps what was
 * typed.
 */
int hp_input(hp_ui *ui, const char *label, char *text, size_t size, const hp_opt *opt);
/** A picture, dithered for the panel. */
void hp_image(hp_ui *ui, const char *label, const hp_picture *picture, const hp_opt *opt);
/** An artificial horizon. Pitch and roll are in degrees. Nose up and right wing down are positive. */
void hp_horizon(hp_ui *ui, const char *label, int pitch, int roll, const hp_opt *opt);
/** A tape that slides past a number. `opt->step` is the distance between numbers, 10 by default. */
void hp_tape(hp_ui *ui, const char *label, int32_t value, int32_t lo, int32_t hi, const hp_opt *opt);
/** A compass card. `bug` marks a bearing, or is -1. */
void hp_compass(hp_ui *ui, const char *label, int heading, int bug, const hp_opt *opt);

/** What is being edited: `big` in a solid block, such as a track number, with a name and a note beside it. */
void hp_plate(hp_ui *ui, const char *label, const char *big, const char *note, const hp_opt *opt);
/** Up to 32 upright meters side by side. `names` is optional, and `at` marks one of them, or is -1. */
void hp_levels(hp_ui *ui, const char *label, const char *const *names, const int32_t *values, int n, int32_t lo,
               int32_t hi, int at, const hp_opt *opt);
/** A curve on a dotted grid with a fixed range, such as a filter or a heating plan. */
void hp_curve(hp_ui *ui, const char *label, const int32_t *data, int n, int32_t lo, int32_t hi, const hp_opt *opt);
/** A needle meter. */
void hp_vu(hp_ui *ui, const char *label, int32_t value, int32_t lo, int32_t hi, const hp_opt *opt);
/** A recording as a waveform. The part from `from` up to `to` is solid, and the rest is faint. */
void hp_wave(hp_ui *ui, const char *label, const int32_t *data, int n, int from, int to, const hp_opt *opt);
/** What the real knobs beside the screen do now, from top to bottom. `values` is optional, from 0 to 100. */
void hp_hints(hp_ui *ui, const char *const *names, const int32_t *values, int n, const hp_opt *opt);
/** A drawing at the largest whole size that fits, such as one from halfpane_art.h. */
void hp_art(hp_ui *ui, const char *label, const hp_drawing *art, int frame, const hp_opt *opt);
/**
 * A QR code for up to 134 bytes of text, such as "WIFI:T:WPA;S:name;P:password;;". It is always dark on
 * light. Returns false if the text is too long or the cell too small.
 */
bool hp_qr(hp_ui *ui, const char *label, const char *text, const hp_opt *opt);

/** Bytes for `px` and numbers for `work` in hp_dither. */
#define HP_DITHER_BYTES(w, h) (((size_t)(w) + 1) / 2 * (size_t)(h))
#define HP_DITHER_WORK(w) (((size_t)(w) + 2) * 6)
/**
 * Prepares a picture for one panel by spreading the error of each dot to its neighbours. This looks
 * better than the dithering hp_image does by itself, and needs memory for the result. `w` and `h` are
 * the space it has in pixels. Returns false for RGB565 panels, which do not need it.
 */
bool hp_dither(const hp_panel *panel, const hp_picture *from, int w, int h, uint8_t *px, int16_t *work,
               hp_picture *out);

int hp_press(hp_ui *ui, const char *label, const hp_opt *opt);
int hp_switch(hp_ui *ui, const char *label, bool *on, const hp_opt *opt);
int hp_steps(hp_ui *ui, const char *label, uint32_t *bits, int n, int now, const hp_opt *opt);
int hp_select(hp_ui *ui, const char *label, const char *const *names, int n, int32_t *index,
              const hp_opt *opt);
int hp_list(hp_ui *ui, const char *label, const char *const *names, int n, int32_t *index,
            const hp_opt *opt);
/** Returns the pad that was hit, or -1. */
int hp_pads(hp_ui *ui, const char *label, const char *const *names, int n, int across,
            const hp_opt *opt);
int hp_range(hp_ui *ui, const char *label, int32_t *from, int32_t *to, int32_t lo, int32_t hi,
             const hp_opt *opt);
int hp_fader(hp_ui *ui, const char *label, int32_t *value, int32_t lo, int32_t hi,
             const hp_opt *opt);
int hp_knob(hp_ui *ui, const char *label, int32_t *value, int32_t lo, int32_t hi,
            const hp_opt *opt);
/** A value with a middle, such as pan. `low` and `high` name the ends. */
int hp_balance(hp_ui *ui, const char *label, const char *low, const char *high, int32_t *value, int32_t lo,
               int32_t hi, const hp_opt *opt);
/** A tall ruler with a tag that carries the number. */
int hp_ruler(hp_ui *ui, const char *label, int32_t *value, int32_t lo, int32_t hi, const hp_opt *opt);
int hp_stepper(hp_ui *ui, const char *label, int32_t *value, int32_t lo, int32_t hi,
               const hp_opt *opt);
int hp_xy(hp_ui *ui, const char *label, int32_t *x, int32_t *y, int32_t lo, int32_t hi,
          const hp_opt *opt);

extern const uint16_t hp_theme_dark[HP_INKS];
extern const uint16_t hp_theme_light[HP_INKS];
extern const uint16_t hp_theme_amber[HP_INKS];
extern const uint16_t hp_colors_bwry[HP_INKS];
extern const uint16_t hp_colors_e6[HP_INKS];

hp_panel hp_panel_oled_128x64(void);
hp_panel hp_panel_oled_128x32(void);
hp_panel hp_panel_oled_72x40(void);
hp_panel hp_panel_oled_64x48(void);
hp_panel hp_panel_epd_212x104(void);
hp_panel hp_panel_epd_250x122(void);
hp_panel hp_panel_epd_296x128(void);
hp_panel hp_panel_epd_400x300(void);
hp_panel hp_panel_epd_800x480(void);
hp_panel hp_panel_epd_bwr_296x128(void);
hp_panel hp_panel_epd_bwry_250x122(void);
hp_panel hp_panel_epd_e6_800x480(void);
hp_panel hp_panel_tft_240x135(void);
hp_panel hp_panel_tft_320x240(void);
hp_panel hp_panel_web(int w, int h, int zoom);

#ifdef __cplusplus
}
#endif

#endif
