/* Bistable. Copyright (c) 2026 Vincent Koc. SPDX-License-Identifier: MIT */
#ifndef BISTABLE_H
#define BISTABLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BI_VERSION "0.1.0"
#define BI_NEVER 0xFFFFFFFFu
#define BI_MAX_DEPTH 6
#define BI_MAX_WEIGHTS 8
#define BI_MAX_PAGERS 4
#define BI_MAX_FONTS 5
#define BI_DRAWS 19
#define BI_MAX_TYPED 8
#define BI_DITHER 0x8000u
#define BI_RGB(r, g, b) ((uint16_t)(((r) >> 3 << 11) | ((g) >> 2 << 5) | ((b) >> 3)))

typedef struct {
  int16_t x, y, w, h;
} bi_rect;

enum { BI_PAPER, BI_INK, BI_MUTED, BI_GROUND, BI_A, BI_B, BI_C, BI_D, BI_INKS };

enum {
  BI_FMT_1H,
  BI_FMT_1V,
  BI_FMT_2H,
  BI_FMT_BWR,
  BI_FMT_565,
  BI_FMT_IDX8,
  BI_FMT_2I,
  BI_FMT_4I
};

/**
 * BI_TWO_STRIPS splits the strip in two, so one half can be sent while the next is drawn. `flush` may then
 * return before the pixels are sent. It must first wait for the ones from the call before, and so must
 * `refresh`.
 */
enum { BI_PAPER_IS_1 = 1, BI_BISTABLE = 2, BI_OLD_PLANE = 4, BI_FULL_ONLY = 8, BI_TWO_STRIPS = 16 };

enum { BI_PLANE_NEW, BI_PLANE_OLD, BI_PLANE_RED };

enum { BI_REFRESH_PARTIAL, BI_REFRESH_FULL };

enum { BI_DEFAULT, BI_STATIC, BI_SETTLE, BI_LIVE };

enum { BI_NONE, BI_CHANGED, BI_COMMITTED };

/** What bi_risks can find. */
enum { BI_RISK_REST = 1, BI_RISK_RENEW = 2, BI_RISK_PARTIAL = 4 };

/** What a widget is, in bi_about. BI_IS_BUTTON and those after it are controls. */
enum {
  BI_IS_TEXT,
  BI_IS_READING,
  BI_IS_GRAPH,
  BI_IS_PICTURE,
  BI_IS_LAMP,
  BI_IS_TILT,
  BI_IS_BUTTON,
  BI_IS_SWITCH,
  BI_IS_SLIDER,
  BI_IS_PAIR,
  BI_IS_CHOICE,
  BI_IS_FIELD,
  BI_IS_GRID
};

enum { BI_KEY_NEXT, BI_KEY_PREV, BI_KEY_OK, BI_KEY_BACK };

enum {
  BI_IDLE,
  BI_DREW,
  BI_WAITING,
  BI_REFRESHING,
  BI_ERR_MEMORY,
  BI_ERR_LAYOUT
};

enum {
  BI_PART_VALUE = 1,
  BI_PART_GRAPHIC = 2,
  BI_PART_LABEL = 4,
  BI_PART_SCALE = 8,
  BI_PART_HISTORY = 16,
  BI_PART_CONTROLS = 32
};

enum { BI_MARK_SQUARE, BI_MARK_DIAMOND, BI_MARK_PLUS, BI_MARK_CROSS, BI_MARK_TICK };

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
  bi_rect r;
  uint8_t kind, decimals, editing;
  bool selected;
} bi_about;

typedef struct {
  int16_t w, h;
  uint8_t format, flags, zoom, align;
  uint16_t partial_limit;
  uint16_t settle_ms;
  uint32_t full_every_ms;
  uint32_t live_every_ms;
  /**
   * The shortest time between two refreshes. Refreshing a color panel sooner than its maker allows can
   * damage it. Even bi_invalidate waits for this.
   */
  uint32_t rest_ms;
  /** The longest time without a refresh. Panels that hold one picture for days can keep a trace of it. */
  uint32_t renew_ms;
  const uint16_t *palette;
  void (*flush)(void *user, const bi_rect *r, const uint8_t *px, size_t len, int plane);
  void (*refresh)(void *user, const bi_rect *r, int mode);
  bool (*busy)(void *user);
  /** Called for each widget on the screen, in order, while you draw. Optional. */
  void (*tell)(void *user, const bi_about *about);
  void *user;
} bi_panel;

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
} bi_opt;

typedef struct {
  int8_t x, y;
  uint8_t mark, ink;
} bi_blip;

typedef struct {
  int32_t at;
  uint8_t lane, mark, ink;
} bi_event;

enum { BI_PIC_GRAY, BI_PIC_565, BI_PIC_1, BI_PIC_CODES };

/**
 * A picture. The pixels are read when a frame ends. On e-paper, keep them unchanged until the refresh
 * has finished as well.
 *
 * BI_PIC_GRAY has one byte per pixel and BI_PIC_565 has two, high byte first. Both are scaled and
 * dithered for the panel as they are drawn. BI_PIC_1 has one bit per pixel, and BI_PIC_CODES is what
 * bi_dither and tools/image.py make. Those two are shown dot for dot.
 */
typedef struct {
  const uint8_t *px;
  uint16_t w, h;
  uint8_t format;
  /** Fill the space and crop the rest. Otherwise the whole picture is shown. */
  bool fill;
  /** Change this when the pixels change. */
  uint16_t stamp;
} bi_picture;

/** A drawing in one ink, one bit per pixel. Frames follow each other in `bits`, which must stay in memory. */
typedef struct {
  const uint8_t *bits;
  uint8_t w, h, frames;
} bi_drawing;

typedef struct {
  bi_rect r;
  uint32_t id;
  int32_t acc, sum;
  int16_t fixed, gap, room;
  int16_t weights[BI_MAX_WEIGHTS];
  uint8_t kind, n, i, cols, cap, pager;
  bool weighted;
} bi_box;

typedef struct {
  uint32_t hash;
  bi_rect r;
  uint16_t cmd;
  uint8_t motion, spare;
} bi_item;

typedef struct {
  uint32_t hash;
  bi_rect r;
} bi_shown;

typedef struct {
  uint8_t op, ink, a, b;
  int16_t x, y, w, h;
  uint16_t data, len;
} bi_cmd;

typedef void (*bi_draw)(const void *raster, const bi_cmd *cmd, const uint8_t *data);
typedef bool (*bi_glyph)(const void *raster, const bi_cmd *cmd, int x, int y, int glyph);

typedef struct {
  const bi_panel *panel;
  bi_item *items;
  bi_shown *shown;
  uint8_t *arena;
  uint8_t *strip;
  uint32_t arena_len;
  uint32_t strip_len;
  uint32_t bytes;
  uint16_t item_cap, item_n, shown_n, cmd_n;
  const uint8_t *fonts[BI_MAX_FONTS];
  const uint8_t *smooth;
  bi_draw draw[BI_DRAWS];
  bi_glyph soft, wide;
  void (*order)(void *ui, uint8_t *out, const char *text, int n);
  uint8_t font_n;

  bi_box stack[BI_MAX_DEPTH];
  uint8_t depth;
  uint8_t pages[BI_MAX_PAGERS];
  uint8_t pager_n;
  uint8_t error;
  uint8_t parts;
  bool recording, redraw, again, refreshing, refresh_full, second, lit;
  bi_rect refresh_rect;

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
  char typed[BI_MAX_TYPED];
  int16_t key_at;
  uint32_t typing, typed_from;
  bi_rect plot, field;
} bi_ui;

bool bi_init(bi_ui *ui, const bi_panel *panel, void *mem, size_t mem_len, uint8_t *strip,
             size_t strip_len);
bool bi_font(bi_ui *ui, const uint8_t *font, size_t len);
/**
 * Lays the screen out from right to left, for Hebrew and Arabic. Call it before bi_begin. Numbers and Latin
 * words still read from left to right. Graphs, dials, maps and keyboards keep their direction.
 */
void bi_rtl(bi_ui *ui, bool on);
void bi_begin(bi_ui *ui, uint32_t now_ms);
int bi_end(bi_ui *ui);
bool bi_poll(bi_ui *ui, uint32_t now_ms);
uint32_t bi_wake_ms(const bi_ui *ui);
void bi_invalidate(bi_ui *ui);
int bi_parts(const bi_ui *ui);
size_t bi_used(const bi_ui *ui);
size_t bi_ui_size(void);
/**
 * Checks e-paper settings you have changed against what panel makers usually ask for. Returns 0 or a mix of:
 * BI_RISK_REST when a color or full-refresh panel may refresh again within 180 seconds, BI_RISK_RENEW when a
 * day can pass without a refresh, and BI_RISK_PARTIAL when ghosts are never cleared or a three-color panel
 * gets part refreshes. Your panel's data sheet has the last word.
 */
int bi_risks(const bi_panel *panel);

void bi_key(bi_ui *ui, int key);
void bi_turn(bi_ui *ui, int steps);
void bi_button(bi_ui *ui, bool down, uint32_t now_ms);
/** A key from a real keyboard: printable ASCII, 8 to delete or 13 to finish. Goes to the bi_input in use. */
void bi_type(bi_ui *ui, int character);
void bi_touch(bi_ui *ui, int x, int y, bool down);
/** Selects a control by its `id` from bi_about, for a screen reader that moves by itself. */
void bi_pick(bi_ui *ui, uint32_t id);
/** Writes what a widget says, such as "FAN, ON" or "TEMP, 21.5 C". Returns the length without the 0. */
size_t bi_say(const bi_about *about, char *out, size_t size);

void bi_rows(bi_ui *ui, int n, const int16_t *weights);
void bi_cols(bi_ui *ui, int n, const int16_t *weights);
void bi_auto(bi_ui *ui, int n, int min_w, int min_h);
void bi_group(bi_ui *ui, const char *title);
void bi_done(bi_ui *ui);
void bi_skip(bi_ui *ui);
bi_rect bi_peek(const bi_ui *ui);

void bi_label(bi_ui *ui, const char *text, const bi_opt *opt);
void bi_title(bi_ui *ui, const char *text, const bi_opt *opt);
void bi_icon(bi_ui *ui, const char *icon, const char *label, const bi_opt *opt);
void bi_status(bi_ui *ui, const char *title, const char *const *items, int n, const bi_opt *opt);
void bi_value(bi_ui *ui, const char *label, int32_t value, const bi_opt *opt);
void bi_meter(bi_ui *ui, const char *label, int32_t value, int32_t lo, int32_t hi,
              const bi_opt *opt);
void bi_scale(bi_ui *ui, const char *label, int32_t value, int32_t lo, int32_t hi,
              const bi_opt *opt);
void bi_spark(bi_ui *ui, const char *label, const int32_t *data, int n, const bi_opt *opt);
void bi_lamp(bi_ui *ui, const char *label, bool on, const bi_opt *opt);
void bi_gauge(bi_ui *ui, const char *label, int32_t value, int32_t lo, int32_t hi,
              const bi_opt *opt);
void bi_bars(bi_ui *ui, const char *label, const int32_t *data, int n, int32_t lo, int32_t hi,
             const bi_opt *opt);
void bi_time(bi_ui *ui, const char *label, int32_t seconds, const bi_opt *opt);
void bi_change(bi_ui *ui, const char *label, int32_t value, int32_t before, const bi_opt *opt);
void bi_count(bi_ui *ui, const char *label, int32_t value, int32_t of, const bi_opt *opt);
void bi_table(bi_ui *ui, const char *const *names, const char *const *values, int n,
              const bi_opt *opt);
void bi_log(bi_ui *ui, const char *const *lines, int n, const bi_opt *opt);
void bi_notice(bi_ui *ui, const char *icon, const char *text, const bi_opt *opt);
/** Piano keys from note `low` (0 is a C). Bit 0 of `down` is the first key. */
void bi_keys(bi_ui *ui, const char *label, int low, int n, uint32_t down, const bi_opt *opt);
void bi_scope(bi_ui *ui, const char *label, const bi_blip *blips, int n, int sweep,
              const bi_opt *opt);
void bi_timeline(bi_ui *ui, const char *const *lanes, int lane_n, const bi_event *events,
                 int event_n, int32_t from, int32_t to, int32_t now, const bi_opt *opt);

/**
 * Rows of readings from 0 to 255 as shades, newest at the top, such as a spectrum over time. `data` holds
 * `rows` rows of `across` bytes, and `newest` is the row written last. Going down the screen, it reads
 * backwards from there and wraps. Keep the bytes in place, as for a picture.
 */
void bi_waterfall(bi_ui *ui, const char *label, const uint8_t *data, int across, int rows, int newest,
                  const bi_opt *opt);
/** Where something has been. Points go from oldest to newest, from -100 to 100, and older ones fade. */
void bi_trail(bi_ui *ui, const char *label, const bi_blip *path, int n, const bi_opt *opt);
/**
 * Names and values in a small box that points at a spot on the widget drawn just before. It takes no cell.
 * `x` and `y` go from -100 to 100.
 */
void bi_callout(bi_ui *ui, int x, int y, const char *const *names, const char *const *values, int n,
                const bi_opt *opt);
/**
 * Text the user can edit in place. `size` is the size of `text` in bytes, counting the 0 at the end.
 * OK or a touch opens a keyboard, and BI_COMMITTED means the user has finished. Going back keeps what was
 * typed.
 */
int bi_input(bi_ui *ui, const char *label, char *text, size_t size, const bi_opt *opt);
/** A picture, dithered for the panel. */
void bi_image(bi_ui *ui, const char *label, const bi_picture *picture, const bi_opt *opt);
/** An artificial horizon. Pitch and roll are in degrees. Nose up and right wing down are positive. */
void bi_horizon(bi_ui *ui, const char *label, int pitch, int roll, const bi_opt *opt);
/** A tape that slides past a number. `opt->step` is the distance between numbers, 10 by default. */
void bi_tape(bi_ui *ui, const char *label, int32_t value, int32_t lo, int32_t hi, const bi_opt *opt);
/** A compass card. `bug` marks a bearing, or is -1. */
void bi_compass(bi_ui *ui, const char *label, int heading, int bug, const bi_opt *opt);

/** What is being edited: `big` in a solid block, such as a track number, with a name and a note beside it. */
void bi_plate(bi_ui *ui, const char *label, const char *big, const char *note, const bi_opt *opt);
/** Up to 32 upright meters side by side. `names` is optional, and `at` marks one of them, or is -1. */
void bi_levels(bi_ui *ui, const char *label, const char *const *names, const int32_t *values, int n, int32_t lo,
               int32_t hi, int at, const bi_opt *opt);
/** A curve on a dotted grid with a fixed range, such as a filter or a heating plan. */
void bi_curve(bi_ui *ui, const char *label, const int32_t *data, int n, int32_t lo, int32_t hi, const bi_opt *opt);
/** A needle meter. */
void bi_vu(bi_ui *ui, const char *label, int32_t value, int32_t lo, int32_t hi, const bi_opt *opt);
/** A recording as a waveform. The part from `from` up to `to` is solid, and the rest is faint. */
void bi_wave(bi_ui *ui, const char *label, const int32_t *data, int n, int from, int to, const bi_opt *opt);
/** What the real knobs beside the screen do now, from top to bottom. `values` is optional, from 0 to 100. */
void bi_hints(bi_ui *ui, const char *const *names, const int32_t *values, int n, const bi_opt *opt);
/** A drawing at the largest whole size that fits, such as one from bistable_art.h. */
void bi_art(bi_ui *ui, const char *label, const bi_drawing *art, int frame, const bi_opt *opt);
/**
 * A QR code for up to 134 bytes of text, such as "WIFI:T:WPA;S:name;P:password;;". It is always dark on
 * light. Returns false if the text is too long or the cell too small.
 */
bool bi_qr(bi_ui *ui, const char *label, const char *text, const bi_opt *opt);

/** Bytes for `px` and numbers for `work` in bi_dither. */
#define BI_DITHER_BYTES(w, h) (((size_t)(w) + 1) / 2 * (size_t)(h))
#define BI_DITHER_WORK(w) (((size_t)(w) + 2) * 6)
/**
 * Prepares a picture for one panel by spreading the error of each dot to its neighbours. This looks
 * better than the dithering bi_image does by itself, and needs memory for the result. `w` and `h` are
 * the space it has in pixels. Returns false for RGB565 panels, which do not need it.
 */
bool bi_dither(const bi_panel *panel, const bi_picture *from, int w, int h, uint8_t *px, int16_t *work,
               bi_picture *out);

int bi_press(bi_ui *ui, const char *label, const bi_opt *opt);
int bi_switch(bi_ui *ui, const char *label, bool *on, const bi_opt *opt);
int bi_steps(bi_ui *ui, const char *label, uint32_t *bits, int n, int now, const bi_opt *opt);
int bi_select(bi_ui *ui, const char *label, const char *const *names, int n, int32_t *index,
              const bi_opt *opt);
int bi_list(bi_ui *ui, const char *label, const char *const *names, int n, int32_t *index,
            const bi_opt *opt);
/** Returns the pad that was hit, or -1. */
int bi_pads(bi_ui *ui, const char *label, const char *const *names, int n, int across,
            const bi_opt *opt);
int bi_range(bi_ui *ui, const char *label, int32_t *from, int32_t *to, int32_t lo, int32_t hi,
             const bi_opt *opt);
int bi_fader(bi_ui *ui, const char *label, int32_t *value, int32_t lo, int32_t hi,
             const bi_opt *opt);
int bi_knob(bi_ui *ui, const char *label, int32_t *value, int32_t lo, int32_t hi,
            const bi_opt *opt);
/** A value with a middle, such as pan. `low` and `high` name the ends. */
int bi_balance(bi_ui *ui, const char *label, const char *low, const char *high, int32_t *value, int32_t lo,
               int32_t hi, const bi_opt *opt);
/** A tall ruler with a tag that carries the number. */
int bi_ruler(bi_ui *ui, const char *label, int32_t *value, int32_t lo, int32_t hi, const bi_opt *opt);
int bi_stepper(bi_ui *ui, const char *label, int32_t *value, int32_t lo, int32_t hi,
               const bi_opt *opt);
int bi_xy(bi_ui *ui, const char *label, int32_t *x, int32_t *y, int32_t lo, int32_t hi,
          const bi_opt *opt);

extern const uint16_t bi_theme_dark[BI_INKS];
extern const uint16_t bi_theme_light[BI_INKS];
extern const uint16_t bi_theme_amber[BI_INKS];
extern const uint16_t bi_colors_bwry[BI_INKS];
extern const uint16_t bi_colors_e6[BI_INKS];

bi_panel bi_panel_oled_128x64(void);
bi_panel bi_panel_oled_128x32(void);
bi_panel bi_panel_oled_72x40(void);
bi_panel bi_panel_oled_64x48(void);
bi_panel bi_panel_epd_212x104(void);
bi_panel bi_panel_epd_250x122(void);
bi_panel bi_panel_epd_296x128(void);
bi_panel bi_panel_epd_400x300(void);
bi_panel bi_panel_epd_800x480(void);
bi_panel bi_panel_epd_bwr_296x128(void);
bi_panel bi_panel_epd_bwry_250x122(void);
bi_panel bi_panel_epd_e6_800x480(void);
bi_panel bi_panel_tft_240x135(void);
bi_panel bi_panel_tft_320x240(void);
bi_panel bi_panel_web(int w, int h, int zoom);

#ifdef __cplusplus
}
#endif

#endif
