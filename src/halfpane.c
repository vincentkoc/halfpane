/* Halfpane. Copyright (c) 2026 Vincent Koc. SPDX-License-Identifier: MIT */
#include "halfpane.h"

#ifndef HP_FORMATS
#define HP_FORMATS 0xFFu
#endif
#ifndef HP_EPAPER
#define HP_EPAPER 1
#endif
#define IS(format, want) (((HP_FORMATS) >> (want) & 1u) && (format) == (want))

enum { OP_FILL, OP_BOX, OP_LINE, OP_ARC, OP_MARK, OP_TEXT, OP_SPARK, OP_TICKS, OP_BARS, OP_IMAGE, OP_HORIZON, OP_HEAT, OP_TRAIL, OP_LADDER, OP_CURVE, OP_DOTS, OP_ART, OP_QR, OP_WAVE };
enum { NO_INK = HP_INKS, FULL = 32, HAIR = 24 };
enum { BOX_ONE, BOX_ROWS, BOX_COLS, BOX_AUTO };
enum { KIND_VALUE, KIND_METER, KIND_FADER, KIND_SCALE };
enum { BUTTON_UP, BUTTON_DOWN, BUTTON_HELD };

#define TW 6
#define WIDE 8
#define GLYPHS 97
#define TH 7
#define ROW 9
#define LONG_PRESS_MS 500u
#define REST_MS 180000u
#define RENEW_MS 86400000u

#ifdef __GNUC__
#define SHARED static __attribute__((noinline))
#else
#define SHARED static
#endif

#if defined(__OPTIMIZE_SIZE__) || !defined(__OPTIMIZE__)
#define QUICK static
#else
#define QUICK static inline
#endif

static const uint8_t font5[97][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00}, {0x21, 0x08, 0x42, 0x00, 0x80}, {0x52, 0x94, 0x00, 0x00, 0x00}, {0x52, 0xBE, 0xAF, 0xA9, 0x40},
    {0x23, 0xE8, 0xE2, 0xF8, 0x80}, {0xC6, 0x44, 0x44, 0x4C, 0x60}, {0x64, 0xA8, 0x8A, 0xC9, 0xA0}, {0x21, 0x08, 0x00, 0x00, 0x00},
    {0x11, 0x10, 0x84, 0x10, 0x40}, {0x41, 0x04, 0x21, 0x11, 0x00}, {0x01, 0x2A, 0xEA, 0x90, 0x00}, {0x01, 0x09, 0xF2, 0x10, 0x00},
    {0x00, 0x00, 0x06, 0x11, 0x00}, {0x00, 0x00, 0xE0, 0x00, 0x00}, {0x00, 0x00, 0x00, 0x31, 0x80}, {0x00, 0x44, 0x44, 0x40, 0x00},
    {0x74, 0x67, 0x5C, 0xC5, 0xC0}, {0x23, 0x08, 0x42, 0x11, 0xC0}, {0x74, 0x42, 0x22, 0x23, 0xE0}, {0xF8, 0x88, 0x20, 0xC5, 0xC0},
    {0x11, 0x95, 0x2F, 0x88, 0x40}, {0xFC, 0x3C, 0x10, 0xC5, 0xC0}, {0x32, 0x21, 0xE8, 0xC5, 0xC0}, {0xF8, 0x44, 0x44, 0x21, 0x00},
    {0x74, 0x62, 0xE8, 0xC5, 0xC0}, {0x74, 0x62, 0xF0, 0x89, 0x80}, {0x03, 0x18, 0x06, 0x30, 0x00}, {0x03, 0x18, 0x06, 0x11, 0x00},
    {0x11, 0x11, 0x04, 0x10, 0x40}, {0x00, 0x3E, 0x0F, 0x80, 0x00}, {0x41, 0x04, 0x11, 0x11, 0x00}, {0x74, 0x42, 0x22, 0x00, 0x80},
    {0x74, 0x42, 0xDA, 0xD5, 0xC0}, {0x74, 0x63, 0x1F, 0xC6, 0x20}, {0xF4, 0x63, 0xE8, 0xC7, 0xC0}, {0x74, 0x61, 0x08, 0x45, 0xC0},
    {0xE4, 0xA3, 0x18, 0xCB, 0x80}, {0xFC, 0x21, 0xE8, 0x43, 0xE0}, {0xFC, 0x21, 0xE8, 0x42, 0x00}, {0x74, 0x61, 0x78, 0xC5, 0xE0},
    {0x8C, 0x63, 0xF8, 0xC6, 0x20}, {0x71, 0x08, 0x42, 0x11, 0xC0}, {0x38, 0x84, 0x21, 0x49, 0x80}, {0x8C, 0xA9, 0x8A, 0x4A, 0x20},
    {0x84, 0x21, 0x08, 0x43, 0xE0}, {0x8E, 0xEB, 0x58, 0xC6, 0x20}, {0x8C, 0x73, 0x59, 0xC6, 0x20}, {0x74, 0x63, 0x18, 0xC5, 0xC0},
    {0xF4, 0x63, 0xE8, 0x42, 0x00}, {0x74, 0x63, 0x1A, 0xC9, 0xA0}, {0xF4, 0x63, 0xEA, 0x4A, 0x20}, {0x7C, 0x20, 0xE0, 0x87, 0xC0},
    {0xF9, 0x08, 0x42, 0x10, 0x80}, {0x8C, 0x63, 0x18, 0xC5, 0xC0}, {0x8C, 0x63, 0x18, 0xA8, 0x80}, {0x8C, 0x63, 0x5A, 0xD5, 0x40},
    {0x8C, 0x54, 0x45, 0x46, 0x20}, {0x8C, 0x62, 0xA2, 0x10, 0x80}, {0xF8, 0x44, 0x44, 0x43, 0xE0}, {0x72, 0x10, 0x84, 0x21, 0xC0},
    {0x04, 0x10, 0x41, 0x04, 0x00}, {0x70, 0x84, 0x21, 0x09, 0xC0}, {0x22, 0xA2, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x00, 0x03, 0xE0},
    {0x41, 0x04, 0x00, 0x00, 0x00}, {0x00, 0x1C, 0x17, 0xC5, 0xE0}, {0x84, 0x2D, 0x98, 0xC7, 0xC0}, {0x00, 0x1D, 0x08, 0x45, 0xC0},
    {0x08, 0x5B, 0x38, 0xC5, 0xE0}, {0x00, 0x1D, 0x1F, 0xC1, 0xC0}, {0x32, 0x51, 0xC4, 0x21, 0x00}, {0x03, 0xE3, 0x17, 0x85, 0xC0},
    {0x84, 0x2D, 0x98, 0xC6, 0x20}, {0x20, 0x18, 0x42, 0x11, 0xC0}, {0x10, 0x0C, 0x21, 0x49, 0x80}, {0x84, 0x25, 0x4C, 0x52, 0x40},
    {0x61, 0x08, 0x42, 0x11, 0xC0}, {0x00, 0x35, 0x5A, 0xC6, 0x20}, {0x00, 0x2D, 0x98, 0xC6, 0x20}, {0x00, 0x1D, 0x18, 0xC5, 0xC0},
    {0x00, 0x3D, 0x1F, 0x42, 0x00}, {0x00, 0x1B, 0x37, 0x84, 0x20}, {0x00, 0x2D, 0x98, 0x42, 0x00}, {0x00, 0x1D, 0x07, 0x07, 0xC0},
    {0x42, 0x38, 0x84, 0x24, 0xC0}, {0x00, 0x23, 0x18, 0xCD, 0xA0}, {0x00, 0x23, 0x18, 0xA8, 0x80}, {0x00, 0x23, 0x1A, 0xD5, 0x40},
    {0x00, 0x22, 0xA2, 0x2A, 0x20}, {0x00, 0x23, 0x17, 0x85, 0xC0}, {0x00, 0x3E, 0x22, 0x23, 0xE0}, {0x11, 0x08, 0x82, 0x10, 0x40},
    {0x21, 0x08, 0x42, 0x10, 0x80}, {0x41, 0x08, 0x22, 0x11, 0x00}, {0x00, 0x11, 0x51, 0x00, 0x00}, {0x64, 0xA4, 0xC0, 0x00, 0x00},
    {0x00, 0x23, 0x19, 0xF6, 0x00}};

static const uint8_t font3[65][2] = {
    {0x00, 0x00}, {0x49, 0x04}, {0xB4, 0x00}, {0xBE, 0xFA}, {0x79, 0xE4}, {0xA5, 0x4A}, {0x55, 0x56}, {0x48, 0x00},
    {0x29, 0x22}, {0x89, 0x28}, {0xAA, 0x80}, {0x0B, 0xA0}, {0x00, 0x28}, {0x03, 0x80}, {0x00, 0x04}, {0x25, 0x48},
    {0xF6, 0xDE}, {0x59, 0x2E}, {0xE7, 0xCE}, {0xE7, 0x9E}, {0xB7, 0x92}, {0xF3, 0x9E}, {0xF3, 0xDE}, {0xE4, 0x92},
    {0xF7, 0xDE}, {0xF7, 0x9E}, {0x08, 0x20}, {0x08, 0x28}, {0x2A, 0x22}, {0x1C, 0x70}, {0x88, 0xA8}, {0xE5, 0x04},
    {0xF6, 0xC6}, {0x57, 0xDA}, {0xD7, 0x5C}, {0x72, 0x46}, {0xD6, 0xDC}, {0xF3, 0x4E}, {0xF3, 0x48}, {0x72, 0xD6},
    {0xB7, 0xDA}, {0xE9, 0x2E}, {0x24, 0xD4}, {0xB7, 0x5A}, {0x92, 0x4E}, {0xBF, 0xDA}, {0xD6, 0xDA}, {0x56, 0xD4},
    {0xD7, 0x48}, {0x56, 0xE6}, {0xD7, 0x5A}, {0x71, 0x1C}, {0xE9, 0x24}, {0xB6, 0xDE}, {0xB6, 0xD4}, {0xB7, 0xFA},
    {0xB5, 0x5A}, {0xB5, 0x24}, {0xE5, 0x4E}, {0xD2, 0x4C}, {0x91, 0x12}, {0xC9, 0x2C}, {0x54, 0x00}, {0x00, 0x0E},
    {0x55, 0x00}};

static const uint8_t quarter_sine[65] = {
    0,   6,   13,  19,  25,  31,  37,  44,  50,  56,  62,  68,  74,  80,  86,  92,  98,
    103, 109, 115, 120, 126, 131, 136, 142, 147, 152, 157, 162, 167, 171, 176, 180, 185,
    189, 193, 197, 201, 205, 208, 212, 215, 219, 222, 225, 228, 231, 233, 236, 238, 240,
    242, 244, 246, 247, 249, 250, 251, 252, 253, 254, 254, 255, 255, 255};

static int imin(int a, int b) { return a < b ? a : b; }
static int imax(int a, int b) { return a > b ? a : b; }

static int32_t clamp32(int32_t v, int32_t lo, int32_t hi) {
  if (v > hi) v = hi;
  return v < lo ? lo : v;
}

static hp_rect rect(int x, int y, int w, int h) {
  hp_rect r;
  r.x = (int16_t)x;
  r.y = (int16_t)y;
  r.w = (int16_t)imax(w, 0);
  r.h = (int16_t)imax(h, 0);
  return r;
}

static bool empty(hp_rect r) { return r.w <= 0 || r.h <= 0; }

static hp_rect join(hp_rect a, hp_rect b) {
  if (empty(a)) return b;
  if (empty(b)) return a;
  int x = imin(a.x, b.x), y = imin(a.y, b.y);
  return rect(x, y, imax(a.x + a.w, b.x + b.w) - x, imax(a.y + a.h, b.y + b.h) - y);
}

SHARED bool inside(hp_rect r, int x, int y) {
  return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h;
}

static uint32_t hash_byte(uint32_t h, unsigned v) { return (h ^ (v & 255u)) * 16777619u; }

static uint32_t hash_word(uint32_t h, uint32_t v) {
  h = (h ^ v) * 16777619u;
  return h ^ h >> 15;
}

static uint32_t pair(int a, int b) { return (uint32_t)(uint16_t)a | (uint32_t)(uint16_t)b << 16; }

static int part_of(int v, int of, int whole) { return (int)((int32_t)v * of / whole); }

SHARED int sine(int a) {
  a &= 255;
  int k = a & 127;
  int v = k <= 64 ? quarter_sine[k] : quarter_sine[128 - k];
  return a < 128 ? v : -v;
}

SHARED int scale_to(int32_t v, int32_t lo, int32_t hi, int len) {
  if (hi <= lo || len <= 0) return 0;
  uint32_t span = (uint32_t)hi - (uint32_t)lo;
  uint32_t d = (uint32_t)clamp32(v, lo, hi) - (uint32_t)lo;
  while (span > 0xFFFFu) {
    span >>= 1;
    d >>= 1;
  }
  return (int)(d * (uint32_t)len / span);
}

SHARED int32_t scale_from(int p, int len, int32_t lo, int32_t hi, int32_t step) {
  if (hi <= lo || len <= 0) return lo;
  uint32_t n = (uint32_t)clamp32(p, 0, len), l = (uint32_t)len;
  uint32_t span = (uint32_t)hi - (uint32_t)lo;
  uint32_t d = n * (span / l) + n * (span % l) / l;
  uint32_t s = step > 0 ? (uint32_t)step : 1u;
  if (n < l) d = (d + s / 2) / s * s;
  if (d > span) d = span;
  return (int32_t)((uint32_t)lo + d);
}

static int length_of(const char *s) {
  int n = 0;
  while (s[n]) n++;
  return n;
}

static uint32_t next_code(const char **p) {
  const uint8_t *s = (const uint8_t *)*p;
  uint32_t c = *s;
  if (!c) return 0;
  s++;
  if (c >= 0xC0) {
    c &= c >= 0xF0 ? 7u : c >= 0xE0 ? 15u : 31u;
    while ((*s & 0xC0) == 0x80) c = c << 6 | (*s++ & 63u);
  }
  *p = (const char *)s;
  return c;
}

static unsigned font_count(const uint8_t *font) { return (unsigned)font[4] << 8 | font[5]; }

static int next_glyph(const hp_ui *ui, const char **p) {
  uint32_t c = next_code(p);
  if (!c) return -1;
  if (c >= 32 && c < 127) return (int)c - 32;
  if (c == 0xB0) return 95;
  if (c == 0xB5) return 96;
  int first = GLYPHS;
  for (int f = 0; f < ui->font_n; f++) {
    const uint8_t *font = ui->fonts[f];
    int lo = 0, hi = (int)font_count(font) - 1;
    while (lo <= hi) {
      int mid = (lo + hi) / 2;
      uint32_t at = (uint32_t)font[6 + mid * 2] << 8 | font[7 + mid * 2];
      if (at == c) return first + mid;
      if (at < c)
        lo = mid + 1;
      else
        hi = mid - 1;
    }
    first += (int)font_count(font);
  }
  return '?' - 32;
}

static int advance_of(int glyph) { return glyph < GLYPHS ? TW : WIDE; }

static int advance(const hp_ui *ui, const char *s) {
  int g, w = 0;
  if (s)
    while ((g = next_glyph(ui, &s)) >= 0) w += advance_of(g);
  return w;
}

SHARED int text_w(const hp_ui *ui, const char *s) { return imax(advance(ui, s) - 1, 0); }

SHARED int tiny_w(const char *s) {
  int n = 0;
  if (s)
    while (next_code(&s)) n++;
  return imax(n * 4 - 1, 0);
}

static void format_number(char out[16], int32_t v, int decimals) {
  char rev[16];
  int n = 0, o = 0;
  uint32_t u = v < 0 ? 0u - (uint32_t)v : (uint32_t)v;
  if (decimals > 9) decimals = 9;
  do {
    if (decimals && n == decimals) rev[n++] = '.';
    rev[n++] = (char)('0' + u % 10u);
    u /= 10u;
  } while (u || (decimals && n < decimals + 2));
  if (v < 0) out[o++] = '-';
  while (n) out[o++] = rev[--n];
  out[o] = 0;
}

typedef struct {
  uint8_t *px;
  const uint16_t *palette;
  int stride, bx, by, x0, y0, x1, y1, zoom, x, y, w, h;
  uint8_t format, plane;
  bool invert;
  const hp_ui *ui;
} raster;

static bool pattern(int ink, int x, int y) {
  switch (ink) {
    case HP_INK:
    case HP_C: return true;
    case HP_MUTED: return ((x + 2 * y) & 3) == 0;
    case HP_A: return ((x + y) & 1) == 0;
    case HP_B: return ((x + y) & 3) != 0;
    case HP_D: return (y & 1) == 0;
    default: return false;
  }
}

static int gray(int ink, int x, int y, bool fill) {
  if (ink == HP_PAPER || ink == HP_GROUND) return 0;
  if (ink == HP_INK || ink == HP_C) return 3;
  if (!fill) return ink == HP_MUTED ? 2 : 3;
  if (ink == HP_MUTED) return 1;
  if (ink == HP_A) return 2;
  return pattern(ink, x, y) ? 3 : 1;
}

#ifdef __GNUC__
typedef uint32_t __attribute__((may_alias)) word;
#endif

static void flood(uint8_t *p, unsigned high, unsigned low, size_t pairs) {
#ifdef __GNUC__
  if (pairs > 7 && !((uintptr_t)p & 1u)) {
    union {
      uint8_t raw[4];
      uint32_t all;
    } both = {{(uint8_t)high, (uint8_t)low, (uint8_t)high, (uint8_t)low}};
    if ((uintptr_t)p & 2u) {
      p[0] = (uint8_t)high;
      p[1] = (uint8_t)low;
      p += 2;
      pairs--;
    }
    for (; pairs > 1; pairs -= 2, p += 4) *(word *)(void *)p = both.all;
  }
#endif
  for (; pairs; pairs--, p += 2) {
    p[0] = (uint8_t)high;
    p[1] = (uint8_t)low;
  }
}

static void put565(uint8_t *p, uint32_t c) {
  p[0] = (uint8_t)(c >> 8);
  p[1] = (uint8_t)c;
}

static void blend565(uint8_t *p, uint32_t c, int cover) {
  if (cover < FULL) {
    uint32_t under = (uint32_t)p[0] << 8 | p[1];
    under = (under | under << 16) & 0x07E0F81Fu;
    c = (c | c << 16) & 0x07E0F81Fu;
    c = ((under * (uint32_t)(FULL - cover) + c * (uint32_t)cover) >> 5) & 0x07E0F81Fu;
    c |= c >> 16;
  }
  put565(p, c);
}

static void put_bits(const raster *r, int X, int Y, unsigned code) {
  int cx = X - r->bx, bits = IS(r->format, HP_FMT_4I) ? 4 : 2, per = 8 / bits, shift = 8 - bits - bits * (cx % per);
  unsigned mask = (1u << bits) - 1u;
  uint8_t *p = r->px + (Y - r->by) * r->stride + cx / per;
  *p = (uint8_t)((*p & ~(mask << shift)) | ((code & mask) << shift));
}

static void pixel(const raster *r, int X, int Y, int ink, int cover, bool fill) {
  int cx = X - r->bx, cy = Y - r->by, f = r->format;
  if (IS(f, HP_FMT_565)) {
    blend565(r->px + cy * r->stride + cx * 2, r->palette[ink], cover);
    return;
  }
  if (cover * 2 < FULL) return;
  if (IS(f, HP_FMT_1H) || IS(f, HP_FMT_BWR) || IS(f, HP_FMT_1V)) {
    bool on = fill ? pattern(ink, X, Y) : ink != HP_PAPER && ink != HP_GROUND;
    bool invert = r->invert;
    if (IS(f, HP_FMT_BWR)) {
      if (r->plane == HP_PLANE_RED) {
        on = ink == HP_C;
        invert = false;
      } else if (ink == HP_C) {
        on = false;
      }
    }
    uint8_t *p, m;
    if (IS(f, HP_FMT_1V)) {
      p = r->px + (cy >> 3) * r->stride + cx;
      m = (uint8_t)(1u << (cy & 7));
    } else {
      p = r->px + cy * r->stride + (cx >> 3);
      m = (uint8_t)(0x80u >> (cx & 7));
    }
    if (on != invert)
      *p = (uint8_t)(*p | m);
    else
      *p = (uint8_t)(*p & ~m);
  } else if (IS(f, HP_FMT_2H)) {
    int level = gray(ink, X, Y, fill);
    put_bits(r, X, Y, (unsigned)(r->invert ? 3 - level : level));
  } else if (IS(f, HP_FMT_2I) || IS(f, HP_FMT_4I)) {
    unsigned code = r->palette[ink];
    put_bits(r, X, Y, code & HP_DITHER && fill && !pattern(ink, X, Y) ? r->palette[HP_PAPER] : code);
  } else if (IS(f, HP_FMT_IDX8)) {
    r->px[cy * r->stride + cx] = (uint8_t)ink;
  }
}

static int row_bytes(int format, int w) {
  switch (format) {
    case HP_FMT_1H:
    case HP_FMT_BWR: return (w + 7) / 8;
    case HP_FMT_2H:
    case HP_FMT_2I: return (w + 3) / 4;
    case HP_FMT_4I: return (w + 1) / 2;
    case HP_FMT_565: return w * 2;
    default: return w;
  }
}

static uint32_t root(uint32_t v, uint32_t guess) {
  if (guess < 2) guess = 2;
  uint32_t r = (guess + v / guess) / 2;
  if (r > 65535u) r = 65535u;
  while (r * r > v) r = (r + v / r) / 2;
  return r;
}

static int32_t square(int v) { return (int32_t)v * v; }

static int cover_of(int32_t depth) { return (int)clamp32(depth * 2 + FULL / 2, 0, FULL); }

static int faint(const raster *r) { return IS(r->format, HP_FMT_565) ? HAIR : FULL; }

SHARED hp_rect within(const raster *r, int x, int y, int w, int h) {
  int x0 = imax(x, r->x0), y0 = imax(y, r->y0);
  return rect(x0, y0, imin(x + w, r->x1) - x0, imin(y + h, r->y1) - y0);
}

static void run(const raster *r, int X, int Y, int n, int ink, int cover, bool fill) {
  if (n <= 0) return;
  if (IS(r->format, HP_FMT_565)) {
    if (cover >= FULL) {
      flood(r->px + (Y - r->by) * r->stride + (X - r->bx) * 2, r->palette[ink] >> 8, r->palette[ink], (size_t)n);
      return;
    }
  } else if (n > 15 && !IS(r->format, HP_FMT_1V)) {
    int group = row_bytes(r->format, 8);
    for (; (X - r->bx) & 7; n--) pixel(r, X++, Y, ink, cover, fill);
    uint8_t *p = r->px + (Y - r->by) * r->stride + ((X - r->bx) >> 3) * group;
    for (int i = 0; i < 8; i++) pixel(r, X + i, Y, ink, cover, fill);
    for (int left = ((n >> 3) - 1) * group; left > 0; left--, p++) p[group] = *p;
    X += n & ~7;
    n &= 7;
  }
  for (; n > 0; n--) pixel(r, X++, Y, ink, cover, fill);
}

static void block(const raster *r, int x, int y, int w, int h, int ink, int cover, bool fill) {
  hp_rect b = within(r, x, y, w, h);
  for (int Y = b.y; Y < b.y + b.h; Y++) run(r, b.x, Y, b.w, ink, cover, fill);
}

static int corner(int at, int len, int round) {
  int p = 2 * at + 1;
  return p < round ? round - p : p > 2 * len - round ? p - 2 * len + round : 0;
}

static void draw_box(const raster *r, int x, int y, int w, int h, int round, int ink, int edge) {
  hp_rect b = within(r, x, y, w, h);
  int thick = edge ? r->zoom : 0, soft = faint(r);
  bool dither = imin(w, h) > 10 * r->zoom;
  round = imin(round, imin(w, h));
  int32_t past = square(round + 1), within_rim = round > 2 * thick ? square(round - 1 - 2 * thick) : -1;
  for (int Y = b.y; Y < b.y + b.h; Y++) {
    int i = Y - y, dy = corner(i, h, round), side = imin(i, h - 1 - i);
    int rim = dy ? round / 2 + 1 : thick, flat = imin(x + w - rim, b.x + b.w);
    for (int X = b.x; X < b.x + b.w; X++) {
      int j = X - x, dx = 0, out = FULL, in = FULL, end = 0;
      if (X >= x + rim && X < flat) {
        end = flat;
      } else if (dy && (dx = corner(j, w, round)) != 0) {
        int32_t far = square(dx) + square(dy);
        if (far >= past) continue;
        if (far <= within_rim) {
          end = imin(imax(x + w - j, X + 1), b.x + b.w);
        } else {
          int depth = round * 8 - (int)root((uint32_t)far * 64u, (uint32_t)round * 8u);
          out = cover_of(depth);
          in = cover_of(depth - thick * 16);
        }
      } else if (imin(side, imin(j, w - 1 - j)) < thick) {
        in = 0;
      }
      if (end) {
        if (ink != NO_INK) run(r, X, Y, end - X, ink, FULL, dither);
        if (side < thick) run(r, X, Y, end - X, edge, soft, false);
        X = end - 1;
        continue;
      }
      if (ink != NO_INK) pixel(r, X, Y, ink, out, dither);
      if (edge && out > in) pixel(r, X, Y, edge, (out - in) * soft / FULL, false);
    }
  }
}

static void draw_line(const raster *r, int x0, int y0, int x1, int y1, int half, int ink) {
  int pad = half + 16;
  int32_t dx = x1 - x0, dy = y1 - y0, len;
  int left = (imin(x0, x1) - pad) >> 4, top = (imin(y0, y1) - pad) >> 4;
  hp_rect b = within(r, left, top, ((imax(x0, x1) + pad) >> 4) - left + 1, ((imax(y0, y1) + pad) >> 4) - top + 1);
  int32_t steep = dy < 0 ? -dy : dy;
  len = (int32_t)root((uint32_t)(dx * dx) + (uint32_t)(dy * dy), (uint32_t)(steep + (dx < 0 ? -dx : dx)));
  int32_t wide = pad * len, solid = (half - 8) * len;
  for (int Y = b.y; Y < b.y + b.h; Y++) {
    int32_t py = Y * 16 + 8 - y0;
    int from = b.x, to = b.x + b.w;
    if (b.w > 16 && steep) {
      int32_t middle = dy < 0 ? -py * dx : py * dx;
      from = imax(from, (int)(((middle - wide) / steep + x0) >> 4) - 1);
      to = imin(to, (int)(((middle + wide) / steep + x0) >> 4) + 2);
    }
    for (int X = from; X < to; X++) {
      int32_t px = X * 16 + 8 - x0, along = px * dx + py * dy, far = px * dy - py * dx;
      if (far < 0) far = -far;
      if (far > wide) continue;
      if (along > 0 && along < len * len) {
        far = far <= solid ? 0 : far / len;
      } else {
        int32_t qy = along > 0 ? py - dy : py;
        if (along > 0) px -= dx;
        far = (int32_t)root((uint32_t)(px * px) + (uint32_t)(qy * qy), (uint32_t)pad);
      }
      pixel(r, X, Y, ink, cover_of(half - far), false);
    }
  }
}

static void draw_arc(const void *at, const hp_cmd *c, const uint8_t *data) {
  const raster *r = at;
  (void)data;
  int z = r->zoom, cx = r->x * 16 + z * 8, cy = r->y * 16 + z * 8;
  int32_t outer = r->w * 16 + z * 8, inner = outer - c->a * z * 16;
  int32_t past = (outer + 16) * (outer + 16), hollow = inner > 16 ? (inner - 16) * (inner - 16) : 0;
  int32_t full_from = inner > -8 ? (inner + 8) * (inner + 8) : 0, full_to = (outer - 8) * (outer - 8);
  int reach = (int)(outer >> 4) + 1;
  int ax = sine(c->b + 64), ay = sine(c->b), bx = sine(c->b + c->h + 64), by = sine(c->b + c->h);
  int cover = c->ink == HP_MUTED ? faint(r) : FULL;
  hp_rect b = within(r, (cx >> 4) - reach, (cy >> 4) - reach, 2 * reach + 1, 2 * reach + 1);
  for (int Y = b.y; Y < b.y + b.h; Y++)
    for (int X = b.x; X < b.x + b.w; X++) {
      int32_t px = X * 16 + 8 - cx, py = Y * 16 + 8 - cy, d = px * px + py * py;
      if (d > past) continue;
      if (d < hollow) {
        X = imax(X, (cx >> 3) - 1 - X);
        continue;
      }
      bool after = ax * py >= ay * px, before = px * by >= py * bx;
      if (c->h > 128 ? !after && !before : !after || !before) continue;
      if (d >= full_from && d <= full_to) {
        pixel(r, X, Y, c->ink, cover, false);
        continue;
      }
      int32_t near = d > full_to ? outer : inner > 1 ? inner : 1, far = (int32_t)root((uint32_t)d, (uint32_t)near);
      int32_t depth = outer - far < far - inner ? outer - far : far - inner;
      pixel(r, X, Y, c->ink, cover_of(depth) * cover / FULL, false);
    }
}

static void draw_mark(const raster *r, int x, int y, int s, int mark, int ink) {
  int z = r->zoom, cx = (x * 16 + 8) * z, cy = (y * 16 + 8) * z, k = s * 16 * z, half = z * 8;
  if (mark == HP_MARK_SQUARE) {
    draw_box(r, (x - s + 1) * z, (y - s + 1) * z, (2 * s - 1) * z, (2 * s - 1) * z, z, ink, 0);
  } else if (mark == HP_MARK_DIAMOND) {
    hp_rect b = within(r, (x - s) * z, (y - s) * z, (2 * s + 1) * z, (2 * s + 1) * z);
    for (int Y = b.y; Y < b.y + b.h; Y++)
      for (int X = b.x; X < b.x + b.w; X++) {
        int dx = X * 16 + 8 - cx, dy = Y * 16 + 8 - cy;
        int depth = part_of(k + half - (dx < 0 ? -dx : dx) - (dy < 0 ? -dy : dy), 181, 256);
        int out = cover_of(depth), in = s > 1 ? cover_of(depth - z * 16) : 0;
        pixel(r, X, Y, ink, out, false);
        pixel(r, X, Y, HP_PAPER, in, false);
      }
  } else {
    int lean = mark == HP_MARK_CROSS ? k : 0;
    draw_line(r, cx - lean, cy - k, cx + lean, cy + k, half, ink);
    if (mark == HP_MARK_CROSS) draw_line(r, cx + k, cy - k, cx - k, cy + k, half, ink);
    if (mark == HP_MARK_PLUS) draw_line(r, cx - k, cy, cx + k, cy, half, ink);
  }
}

static bool lit(const uint8_t *bits, int col) { return bits[col >> 3] >> (7 - (col & 7)) & 1; }

static void draw_bits(const raster *r, const uint8_t *bits, int w, int h, int pitch, int x, int y, int scale, int ink) {
  for (int row = 0, first = 0; row < h && y < r->y1; row++, y += scale, first += pitch) {
    bits += first >> 3;
    first &= 7;
    if (y + scale <= r->y0) continue;
    for (int col = 0; col < w; col++) {
      int from = col;
      while (col < w && lit(bits, first + col)) col++;
      if (col > from) block(r, x + from * scale, y, (col - from) * scale, scale, ink, FULL, false);
    }
  }
}

enum { LETTER_W = 14, LETTER_H = 20, SIGN_W = 16, SIGN_H = 14, SIGNS = 0xE000, ROW_AGAIN = 0x20 };

typedef struct {
  const uint8_t *next, *row;
  int seen, w, h, ends[2];
  uint8_t cells[2][SIGN_W + 2];
} letter;

static void load_row(letter *l, int v) {
  uint8_t *out = l->cells[v & 1];
  const uint8_t *next = l->next, *data = l->row;
  int w = l->w, want = (int)clamp32(v, 0, l->h - 1);
  for (int seen = l->seen; seen < want; seen++) {
    int from = *next >> 4, to = *next & 15;
    if (*next != ROW_AGAIN) data = next;
    next += to < from ? 1 : 2 + (to - from) / 2;
  }
  l->seen = imax(l->seen, want);
  l->next = next;
  l->row = data;
  int from = *data >> 4, to = *data++ & 15;
  l->ends[v & 1] = to < from ? 0 : to + 1;
  for (int i = 0; i < w + 2; i++) out[i] = 0;
  for (int i = from; i <= to; i += 2, data++) {
    out[i + 1] = *data >> 4;
    out[i + 2] = *data & 15;
  }
  out[0] = out[1];
  if (to == w - 1) out[w + 1] = out[w];
}

static void draw_exact(const raster *r, const uint8_t *next, int h, int x, int y, int ink) {
  const uint8_t *row = next;
  bool rich = IS(r->format, HP_FMT_565);
  for (int end = imin(y + h, r->y1); y < end; y++) {
    int from = *next >> 4, to = *next & 15;
    if (*next != ROW_AGAIN) row = next;
    next += to < from ? 1 : 2 + (to - from) / 2;
    if (y < r->y0) continue;
    from = x + (*row >> 4);
    to = imin(x + (*row & 15), r->x1 - 1);
    const uint8_t *data = row + 1;
    for (int X = from; X <= to; X++) {
      int depth = (X - from) & 1 ? *data++ & 15 : *data >> 4;
      if (depth < 6 || X < r->x0) continue;
      int cover = depth > 9 ? FULL : 8 * depth - 44;
      if (rich)
        blend565(r->px + (y - r->by) * r->stride + (X - r->bx) * 2, r->palette[ink], cover);
      else
        pixel(r, X, y, ink, cover, false);
    }
  }
}

static void draw_field(const raster *r, const uint8_t *field, int w, int h, int x, int y, int W, int H, int ink) {
  hp_rect b = within(r, x, y, W, H);
  letter l;
  int slope = imax(H * 16 / h, 8), hop = w * 16 / W, spare = w * 16 % W, held = -9;
  int32_t first = (int32_t)(2 * (b.x - x) + 1) * (w * 8);
  int start = (int)(first / W) + 8, over = (int)(first % W);
  int blank = -((FULL * 256 + slope - 1) / slope), solid = imin(-blank, 1920);
  bool rich = IS(r->format, HP_FMT_565);
  if (empty(b)) return;
  if (W == w && H == h) {
    draw_exact(r, field, h, x, y, ink);
    return;
  }
  l.next = field;
  l.seen = -1;
  l.w = w;
  l.h = h;
  for (int Y = b.y; Y < b.y + b.h; Y++) {
    int v = part_of(2 * (Y - y) + 1, h * 8, H) - 8, down = v & 15, last = -1, left = 0, right = 0;
    v >>= 4;
    if (v != held + 1 && v != held) load_row(&l, v);
    if (v != held) load_row(&l, v + 1);
    held = v;
    const uint8_t *above = l.cells[v & 1], *below = l.cells[(v + 1) & 1];
    int end = imax(l.ends[0], l.ends[1]), u = start, rest = over;
    uint8_t *p = r->px + (Y - r->by) * r->stride + (b.x - r->bx) * 2;
    if (!end) continue;
    for (int X = b.x; X < b.x + b.w; X++, p += 2) {
      int at = u >> 4;
      if (at != last) {
        if (at > end) break;
        left = above[at] * (16 - down) + below[at] * down;
        right = above[at + 1] * (16 - down) + below[at + 1] * down;
        last = at;
      }
      if (left | right) {
        int level = left * 16 + (right - left) * (u & 15) - 1920;
        if (level > blank) {
          int cover = level >= solid ? FULL : FULL / 2 + (int)((int32_t)level * slope / 512);
          if (rich)
            blend565(p, r->palette[ink], cover);
          else
            pixel(r, X, Y, ink, cover, false);
        }
      }
      u += hop;
      rest += spare;
      if (rest >= W) {
        rest -= W;
        u++;
      }
    }
  }
}

static const uint8_t *font_with(const hp_ui *ui, int *glyph) {
  const uint8_t *const *font = ui->fonts;
  *glyph -= GLYPHS;
  while (*glyph >= (int)font_count(*font)) *glyph -= (int)font_count(*font++);
  return *font;
}

static const uint8_t *field_at(const uint8_t *smooth, int i) {
  const uint8_t *at = smooth + 6 + 2 * i;
  return smooth + ((unsigned)at[0] << 8 | at[1]);
}

static bool draw_smooth(const void *at, const hp_cmd *c, int x, int y, int g) {
  const raster *r = at;
  const uint8_t *smooth = r->ui->smooth;
  int scale = c->a ? c->a * r->zoom : r->zoom;
  if (!smooth || scale < (g < GLYPHS || IS(r->format, HP_FMT_565) ? 2 : 4)) return false;
  if (g < GLYPHS) {
    int W = c->a ? TW * scale * LETTER_W / 12 : 21 * scale / 5, H = (c->a ? TH : 5) * scale * LETTER_H / 14;
    draw_field(r, field_at(smooth, g), LETTER_W, LETTER_H, x - W / LETTER_W, y - H / LETTER_H, W, H,
               c->ink);
    return true;
  }
  const uint8_t *font = font_with(r->ui, &g);
  int32_t sign = ((int32_t)font[6 + g * 2] << 8 | font[7 + g * 2]) - (int32_t)SIGNS;
  if (sign < 0 || sign >= (int)font_count(r->ui->smooth) - GLYPHS) return false;
  draw_field(r, field_at(smooth, GLYPHS + (int)sign), SIGN_W, SIGN_H, x, y,
             WIDE * scale, TH * scale, c->ink);
  return true;
}

static bool draw_wide(const void *at, const hp_cmd *c, int x, int y, int g) {
  const raster *r = at;
  const uint8_t *font = font_with(r->ui, &g);
  unsigned n = font_count(font);
  const uint8_t *bits = font + 6 + n * 2;
  int size = c->a * r->zoom;
  if (!font[3] || size & 1)
    draw_bits(r, bits + g * 7, 8, TH, 8, x, y, size, c->ink);
  else
    draw_bits(r, bits + n * 7 + (unsigned)g * 28u, 16, 2 * TH, 16, x, y, size / 2, c->ink);
  return true;
}

static void draw_text(const void *at, const hp_cmd *c, const uint8_t *data) {
  const raster *r = at;
  int z = r->zoom, x = r->x, y = r->y, size = imax(c->a, 1) * z;
  if (y - size >= r->y1 || y + 10 * size <= r->y0) return;
  for (int i = 0; i < c->len; i++) {
    int g = data[i];
    if (g & 0x80) g = (g & 0x7F) << 8 | data[++i];
    int step = (c->a ? advance_of(g) * c->a : 4) * z;
    if (x < r->x1 && x + step + z > r->x0 && !(r->ui->soft && r->ui->soft(r, c, x, y, g))) {
      if (c->a == 0) {
        if (g == 96) g = 'U' - 32;
        if (g > 64 && g < 91) g -= 32;
        if (g == 95) g = 64;
        if (g > 64) g = '-' - 32;
        draw_bits(r, font3[g], 3, 5, 3, x, y, z, c->ink);
      } else if (g < GLYPHS) {
        draw_bits(r, font5[g], 5, TH, 5, x, y, c->a * z, c->ink);
      } else if (r->ui->wide) {
        r->ui->wide(r, c, x, y, g);
      }
    }
    x += step;
  }
}

static int spark_y(const hp_cmd *c, const uint8_t *data, int col, int z) {
  int32_t pos = imax(c->w * z - 1, 1), at = (int32_t)imax(col, 0) * (c->len - 1);
  int i = (int)(at / pos), f = (int)(at % pos * 16 / pos), v = data[i] * 16;
  if (f) v += (data[i + 1] - data[i]) * f;
  return (c->y + c->h) * z * 16 - z * 8 - part_of(v, (c->h - 1) * z, c->b);
}

static void plot(const raster *r, const hp_cmd *c, const uint8_t *data, int half, bool filled) {
  int z = r->zoom;
  hp_rect b = within(r, r->x, r->y, r->w, r->h);
  int now = spark_y(c, data, b.x - r->x - 1, z);
  for (int X = b.x; X < b.x + b.w; X++) {
    int before = now;
    now = spark_y(c, data, X - r->x, z);
    int top = imin(now, before) - z * half, bottom = imax(now, before) + z * half;
    for (int Y = imax(b.y, top >> 4); Y < b.y + b.h; Y++) {
      int cover = imin(bottom, Y * 16 + 16) - imax(top, Y * 16);
      if (filled && Y * 16 >= now) pixel(r, X, Y, c->a, FULL, true);
      if (cover > 0) pixel(r, X, Y, c->ink, cover * 2, false);
    }
  }
}

static void draw_spark(const void *at, const hp_cmd *c, const uint8_t *data) { plot(at, c, data, 8, true); }

static void op_curve(const void *at, const hp_cmd *c, const uint8_t *data) { plot(at, c, data, 16, false); }

static void op_ladder(const void *at, const hp_cmd *c, const uint8_t *data) {
  const raster *r = at;
  int z = r->zoom, bottom = c->y + c->h;
  for (int i = 0; i < c->len; i++) {
    int x = (c->x + i * c->b) * z, lit = part_of(data[i], c->h, 255);
    block(r, x, (bottom - lit) * z, c->a * z, lit * z, c->ink, FULL, true);
    for (int k = 1; k <= c->h; k += 2)
      if (k > lit) block(r, x, (bottom - k) * z, c->a * z, z, HP_MUTED, FULL, false);
  }
}

static void op_wave(const void *at, const hp_cmd *c, const uint8_t *data) {
  const raster *r = at;
  int z = r->zoom;
  for (int i = 0; i < c->len; i++) {
    int v = data[i], high = part_of(v & 127, r->h, 127);
    block(r, r->x + i * r->w, r->y - high, r->w - z, 2 * high + z, v & 128 ? c->ink : HP_MUTED, FULL, v < 128);
  }
}

static void op_dots(const void *at, const hp_cmd *c, const uint8_t *data) {
  const raster *r = at;
  int z = r->zoom;
  (void)data;
  for (int y = 0; y < c->h; y += c->b)
    for (int x = 0; x < c->w; x += c->a) block(r, r->x + x * z, r->y + y * z, z, z, c->ink, FULL, false);
}

static const uint8_t *borrowed(const uint8_t *data) {
  union {
    const uint8_t *at;
    uint8_t raw[sizeof(uint8_t *)];
  } p;
  for (size_t i = 0; i < sizeof p; i++) p.raw[i] = data[i];
  return p.at;
}

static int number_at(const uint8_t *data, int i) {
  data += sizeof(uint8_t *) + 2 * i;
  return data[0] | data[1] << 8;
}

static void op_art(const void *at, const hp_cmd *c, const uint8_t *data) {
  const raster *r = at;
  draw_bits(r, borrowed(data), c->w, c->h, (c->w + 7) & ~7, r->x, r->y, c->a * r->zoom, c->ink);
}

enum { QR_EDGE = 4 };

static void op_qr(const void *at, const hp_cmd *c, const uint8_t *data) {
  const raster *r = at;
  int edge = QR_EDGE * c->a;
  draw_bits(r, data, c->w, c->w, (c->w + 7) & ~7, r->x + edge, r->y + edge, c->a, c->ink);
}

static void op_fill(const void *at, const hp_cmd *c, const uint8_t *data) {
  const raster *r = at;
  (void)data;
  block(r, r->x, r->y, r->w, r->h, c->ink, c->b ? faint(r) : FULL, !c->a);
}

static void op_box(const void *at, const hp_cmd *c, const uint8_t *data) {
  const raster *r = at;
  (void)data;
  draw_box(r, r->x, r->y, r->w, r->h, c->b * r->zoom, c->ink, c->a);
}

static void op_line(const void *at, const hp_cmd *c, const uint8_t *data) {
  const raster *r = at;
  (void)data;
  draw_line(r, r->x * 4, r->y * 4, r->w * 4, r->h * 4, c->b * r->zoom * 4, c->ink);
}

static void op_mark(const void *at, const hp_cmd *c, const uint8_t *data) {
  (void)data;
  draw_mark(at, c->x, c->y, c->b, c->a, c->ink);
}

static void op_bars(const void *at, const hp_cmd *c, const uint8_t *data) {
  const raster *r = at;
  int z = r->zoom, h = r->h;
  for (int i = 0; i < c->len; i++) {
    int left = (int)((int32_t)i * (c->w + 1) / c->len) * z, right = (int)((int32_t)(i + 1) * (c->w + 1) / c->len) * z;
    int high = imax((int)((int32_t)data[i] * h / 255), z), wide = right - left - (c->w >= 2 * c->len ? z : 0);
    block(r, r->x + left, r->y + h - high, wide, high, c->ink, FULL, true);
  }
}

static void op_ticks(const void *at, const hp_cmd *c, const uint8_t *data) {
  const raster *r = at;
  int z = r->zoom, h = r->h;
  (void)data;
  for (int i = 0; i <= c->a; i++) {
    bool major = i == 0 || i == c->a || i * 2 == c->a;
    block(r, r->x + part_of(i, c->w - 1, c->a) * z, r->y, z, major ? h : imax(h - 2 * z, z), c->ink, FULL, false);
  }
}

static const uint8_t noise[1024] = {
    227, 4, 238, 120, 213, 87, 231, 182, 134, 79, 221, 183, 18, 253, 189, 138, 66, 96, 124, 178, 141, 17, 201, 93,
    33, 77, 169, 123, 243, 173, 103, 44, 164, 77, 52, 170, 14, 140, 65, 9, 110, 26, 202, 92, 148, 36, 101, 221,
    46, 247, 23, 70, 240, 108, 225, 125, 190, 250, 105, 214, 27, 73, 205, 118, 211, 143, 189, 99, 253, 46, 196, 218,
    156, 244, 55, 114, 229, 64, 126, 12, 172, 147, 188, 211, 35, 165, 53, 24, 149, 7, 57, 154, 92, 138, 239, 31,
    91, 17, 222, 33, 154, 115, 173, 74, 41, 130, 175, 10, 195, 162, 238, 202, 83, 115, 55, 98, 135, 84, 180, 214,
    71, 175, 236, 37, 198, 2, 180, 65, 249, 110, 130, 67, 206, 90, 24, 235, 100, 210, 81, 144, 47, 88, 26, 142,
    39, 219, 5, 236, 201, 13, 252, 106, 132, 89, 191, 112, 226, 54, 124, 156, 194, 51, 233, 182, 1, 244, 128, 148,
    7, 185, 32, 250, 215, 108, 184, 62, 252, 174, 152, 70, 111, 158, 61, 36, 227, 16, 139, 67, 164, 96, 215, 11,
    166, 29, 147, 85, 165, 47, 193, 62, 223, 116, 160, 69, 128, 1, 226, 121, 96, 22, 124, 186, 30, 218, 142, 196,
    170, 51, 206, 23, 253, 34, 141, 84, 242, 101, 213, 22, 119, 217, 98, 172, 38, 86, 230, 21, 197, 168, 53, 150,
    199, 79, 209, 47, 241, 82, 3, 94, 117, 245, 152, 78, 118, 189, 228, 64, 179, 126, 69, 191, 144, 75, 27, 249,
    132, 204, 53, 104, 143, 77, 237, 14, 42, 245, 141, 66, 169, 128, 161, 235, 68, 11, 102, 222, 169, 15, 105, 43,
    3, 221, 40, 254, 8, 227, 160, 110, 19, 152, 182, 247, 39, 216, 99, 183, 159, 109, 6, 224, 101, 21, 203, 40,
    184, 135, 201, 38, 58, 130, 207, 156, 94, 136, 169, 113, 54, 92, 202, 60, 233, 77, 4, 123, 163, 26, 135, 59,
    213, 84, 192, 38, 181, 254, 57, 91, 224, 27, 159, 90, 233, 186, 78, 237, 195, 21, 84, 207, 149, 179, 36, 136,
    192, 101, 213, 58, 91, 198, 246, 115, 20, 231, 126, 145, 76, 112, 153, 128, 173, 71, 242, 123, 7, 146, 32, 52,
    151, 228, 63, 239, 16, 127, 246, 10, 167, 43, 134, 228, 177, 10, 74, 147, 48, 167, 62, 206, 10, 229, 31, 212,
    1, 109, 44, 215, 170, 105, 252, 119, 176, 108, 31, 187, 104, 72, 216, 87, 115, 241, 25, 150, 106, 41, 211, 184,
    237, 102, 28, 243, 176, 50, 194, 79, 249, 137, 196, 83, 64, 22, 209, 73, 5, 205, 136, 163, 45, 199, 154, 51,
    179, 66, 198, 80, 254, 168, 126, 88, 1, 195, 120, 82, 137, 97, 117, 157, 59, 176, 14, 149, 224, 184, 133, 44,
    83, 231, 56, 91, 250, 2, 121, 236, 19, 218, 122, 12, 56, 218, 29, 63, 136, 222, 158, 42, 219, 168, 19, 236,
    33, 90, 231, 121, 37, 97, 159, 240, 125, 154, 15, 216, 131, 172, 37, 102, 147, 85, 161, 188, 140, 94, 156, 245,
    175, 21, 72, 252, 9, 66, 210, 131, 188, 111, 205, 54, 247, 9, 61, 187, 34, 196, 107, 180, 62, 83, 212, 185,
    57, 248, 41, 109, 232, 6, 203, 114, 38, 97, 191, 111, 139, 195, 94, 46, 152, 20, 72, 164, 193, 143, 220, 102,
    254, 76, 43, 238, 25, 148, 232, 14, 133, 208, 26, 201, 74, 48, 180, 80, 225, 150, 210, 49, 174, 30, 239, 76,
    216, 253, 133, 28, 107, 80, 174, 18, 205, 139, 166, 120, 200, 100, 48, 114, 78, 158, 98, 170, 122, 251, 137, 23,
    58, 125, 3, 81, 228, 127, 162, 109, 6, 177, 93, 208, 237, 45, 130, 58, 111, 11, 225, 87, 5, 251, 167, 194,
    223, 0, 242, 61, 16, 215, 88, 162, 234, 185, 249, 155, 99, 15, 54, 200, 145, 39, 60, 149, 2, 181, 227, 158,
    244, 68, 178, 50, 157, 131, 30, 60, 142, 42, 129, 186, 146, 37, 190, 118, 13, 103, 65, 35, 217, 181, 245, 71,
    220, 118, 243, 190, 75, 116, 22, 89, 187, 31, 134, 202, 74, 214, 93, 239, 176, 106, 203, 82, 235, 107, 67, 206,
    49, 168, 129, 197, 75, 112, 140, 25, 89, 171, 18, 100, 217, 142, 199, 46, 146, 221, 96, 241, 18, 113, 186, 12,
    73, 232, 24, 52, 160, 11, 246, 144, 224, 28, 241, 146, 8, 166, 45, 193, 131, 229, 49, 157, 35, 64, 233, 104,
    167, 0, 119, 42, 171, 226, 50, 151, 124, 165, 95, 211, 181, 121, 34, 98, 73, 179, 88, 55, 235, 208, 93, 255,
    3, 68, 204, 127, 248, 172, 19, 78, 255, 59, 192, 153, 69, 138, 89, 255, 36, 219, 8, 137, 71, 230, 155, 200,
    125, 16, 204, 107, 33, 122, 63, 173, 143, 104, 164, 85, 7, 114, 212, 129, 32, 207, 87, 244, 29, 208, 4, 197,
    60, 189, 116, 248, 45, 92, 5, 56, 255, 162, 134, 225, 185, 157, 15, 220, 43, 238, 29, 223, 194, 72, 47, 178,
    144, 112, 20, 127, 177, 97, 132, 166, 108, 80, 153, 27, 203, 163, 222, 190, 103, 44, 69, 4, 79, 242, 103, 197,
    76, 119, 182, 57, 133, 153, 234, 95, 226, 70, 160, 230, 53, 219, 39, 240, 23, 229, 51, 183, 105, 129, 68, 141,
    20, 232, 209, 174, 145, 52, 132, 25, 155, 210, 13, 99, 246, 24, 191, 6, 50, 214, 183, 9, 81, 117, 150, 70,
    177, 123, 209, 86, 12, 243, 35, 178, 85, 151, 120, 95, 28, 217, 188, 90, 248, 61, 145, 175, 40, 110, 75, 165,
    122, 30, 100, 138, 247, 192, 17, 207, 95, 2, 140, 234, 171, 55, 212, 113, 240, 32, 56, 193, 251, 116, 41, 171,
    0, 113, 230, 86, 198, 220, 135, 251, 86, 151, 200, 63, 34, 161, 106, 49, 250, 163, 40, 67, 117, 155, 81, 0,
    199, 161, 223, 8, 82, 159, 65, 234, 139, 204, 48, 17, 148, 59, 13, 187};

static const uint8_t real[8][3] = {{0, 0, 0},    {255, 255, 255}, {240, 205, 30}, {200, 40, 35},
                                   {90, 90, 90}, {40, 80, 180},   {50, 130, 80},  {170, 170, 170}};

enum { ONLY_MONO = 3, ONLY_GRAY = 0x93, ONLY_BWR = 0x0B, ONLY_BWRY = 0x0F, ONLY_SIX = 0x6F };

static bool by_code(int format) { return IS(format, HP_FMT_2I) || IS(format, HP_FMT_4I); }

static bool lights_up(const raster *r) { return r->invert || by_code(r->format); }

SHARED unsigned colors_of(int format) {
  if (IS(format, HP_FMT_2H)) return ONLY_GRAY;
  if (IS(format, HP_FMT_BWR)) return ONLY_BWR;
  if (IS(format, HP_FMT_2I)) return ONLY_BWRY;
  if (IS(format, HP_FMT_4I)) return ONLY_SIX;
  return ONLY_MONO;
}

static int nearest(const int c[3], unsigned allowed) {
  int best = 0;
  uint32_t least = HP_NEVER;
  for (int i = 0; i < 8; i++) {
    if (!(allowed >> i & 1u)) continue;
    int32_t dr = c[0] - real[i][0], dg = c[1] - real[i][1], db = c[2] - real[i][2];
    uint32_t far = (uint32_t)(dr * dr * 3 + dg * dg * 5 + db * db * 2);
    if (far >= least) continue;
    least = far;
    best = i;
  }
  return best;
}

static int bright(const int c[3]) { return (int)(((int32_t)c[0] * 77 + (int32_t)c[1] * 150 + (int32_t)c[2] * 29) >> 8); }

QUICK void split565(unsigned v, int c[3]) {
  c[0] = (int)(v >> 11) * 33 >> 2;
  c[1] = (int)(v >> 5 & 63) * 65 >> 4;
  c[2] = (int)(v & 31) * 33 >> 2;
}

QUICK void fetch(const hp_picture *p, int x, int y, int c[3]) {
  x = (int)clamp32(x, 0, p->w - 1);
  y = (int)clamp32(y, 0, p->h - 1);
  int v;
  if (p->format == HP_PIC_565) {
    const uint8_t *s = p->px + ((size_t)y * p->w + (size_t)x) * 2;
    split565((unsigned)s[0] << 8 | s[1], c);
    return;
  }
  if (p->format == HP_PIC_CODES) {
    v = p->px[(size_t)y * ((p->w + 1u) / 2u) + (size_t)(x >> 1)] >> (x & 1 ? 0 : 4) & 7;
    for (int i = 0; i < 3; i++) c[i] = real[v][i];
    return;
  }
  if (p->format == HP_PIC_1)
    v = p->px[(size_t)y * ((p->w + 7u) / 8u) + (size_t)(x >> 3)] >> (7 - (x & 7)) & 1 ? 255 : 0;
  else
    v = p->px[(size_t)y * p->w + (size_t)x];
  c[0] = c[1] = c[2] = v;
}

static bool dotted(const hp_picture *p) { return p->format == HP_PIC_1 || p->format == HP_PIC_CODES; }

typedef struct {
  const hp_picture *p;
  int32_t step, offset[4];
  int n, share, x, y;
  uint32_t left[3], right[3];
} sampler;

QUICK uint32_t between(uint32_t a, uint32_t b, uint32_t part) { return ((a << 8) + (b - a) * part) >> 8 & 0xFF00FFu; }

QUICK void load_column(sampler *s, int x, int y) {
  int above[3], below[3];
  fetch(s->p, x, y, above);
  fetch(s->p, x, y + 1, below);
  s->right[0] = (uint32_t)above[0] << 16 | (uint32_t)above[2];
  s->right[1] = (uint32_t)below[0] << 16 | (uint32_t)below[2];
  s->right[2] = (uint32_t)above[1] << 16 | (uint32_t)below[1];
}

static void load_square(sampler *s, int x, int y) {
  if (x != s->x + 1 || y != s->y) load_column(s, x, y);
  for (int i = 0; i < 3; i++) s->left[i] = s->right[i];
  load_column(s, x + 1, y);
  s->x = x;
  s->y = y;
}

static void start_sampling(sampler *s, const hp_picture *p, int32_t step) {
  s->p = p;
  s->step = step;
  s->x = s->y = -9;
  s->n = step == 256 || dotted(p) ? 1 : step < 256 ? 0 : step > 512 ? 4 : 3;
  s->share = s->n == 4 ? 4096 : 7282;
  for (int i = 0; i < s->n; i++) s->offset[i] = step * (2 * i + 1) / (2 * s->n);
}

static void sample(sampler *s, int32_t u, int32_t v, int c[3]) {
  int n = s->n;
  if (n == 1) {
    fetch(s->p, (int)((u + s->offset[0]) >> 8), (int)((v + s->offset[0]) >> 8), c);
    return;
  }
  if (!n) {
    u += s->step / 2 + 128;
    v += s->step / 2 + 128;
    int x = (int)(u >> 8) - 1, y = (int)(v >> 8) - 1;
    if (x != s->x || y != s->y) load_square(s, x, y);
    uint32_t at[3], down = (uint32_t)v & 255u;
    for (int i = 0; i < 3; i++) at[i] = between(s->left[i], s->right[i], (uint32_t)u & 255u);
    uint32_t outer = between(at[0], at[1], down);
    c[0] = (int)(outer >> 16);
    c[1] = (int)between(at[2] >> 16, at[2] & 255u, down);
    c[2] = (int)(outer & 255u);
    return;
  }
  int32_t sum[3] = {0, 0, 0};
  for (int i = 0; i < n; i++)
    for (int k = 0; k < n; k++) {
      fetch(s->p, (int)((u + s->offset[k]) >> 8), (int)((v + s->offset[i]) >> 8), c);
      for (int j = 0; j < 3; j++) sum[j] += c[j];
    }
  for (int j = 0; j < 3; j++) c[j] = (int)(sum[j] * s->share >> 16);
}

typedef struct {
  int x, y, w, h;
  int32_t u, v, step;
} placing;

static placing place(const hp_picture *p, int w, int h) {
  placing at;
  int32_t across = (int32_t)p->w * 256 / w, down = (int32_t)p->h * 256 / h;
  at.step = p->fill == (across < down) ? across : down;
  if (dotted(p)) at.step = at.step > 256 ? 256 : 256 / imin((int)(256 / (at.step > 0 ? at.step : 1)), 8);
  if (at.step < 1) at.step = 1;
  at.w = (int)clamp32((int32_t)p->w * 256 / at.step, 1, w);
  at.h = (int)clamp32((int32_t)p->h * 256 / at.step, 1, h);
  at.x = (w - at.w) / 2;
  at.y = (h - at.h) / 2;
  at.u = ((int32_t)p->w * 256 - at.w * at.step) / 2;
  at.v = ((int32_t)p->h * 256 - at.h * at.step) / 2;
  return at;
}

static int even_out(int v, bool paper) {
  int dark = part_of(v, v, 255);
  return paper ? (v + dark) / 2 : dark;
}

typedef struct {
  uint8_t n, code[8];
  int32_t pull[8][8];
  uint32_t color, mix;
} blend;

static int32_t alike(const uint8_t *a, const uint8_t *b) {
  return (int32_t)a[0] * b[0] * 6 + (int32_t)a[1] * b[1] * 10 + (int32_t)a[2] * b[2] * 4;
}

static void plan_blend(blend *m, int format) {
  unsigned allowed = colors_of(format);
  m->n = 0;
  m->color = HP_NEVER;
  if (!IS(format, HP_FMT_BWR) && !by_code(format)) return;
  for (int i = 0; i < 8; i++)
    if (allowed >> i & 1u) m->code[m->n++] = (uint8_t)i;
  for (int i = 0; i < m->n; i++)
    for (int k = 0; k < m->n; k++) m->pull[i][k] = alike(real[m->code[i]], real[m->code[k]]);
}

static uint32_t mix_of(const blend *m, const int c[3]) {
  static const uint8_t by_light[8] = {0, 5, 3, 4, 6, 7, 2, 1};
  int32_t far[8], drift[8];
  uint8_t count[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  int n = m->n, best = 0;
  for (int i = 0; i < n; i++) {
    const uint8_t *to = real[m->code[i]];
    drift[i] = (int32_t)c[0] * to[0] * 6 + (int32_t)c[1] * to[1] * 10 + (int32_t)c[2] * to[2] * 4;
    far[i] = m->pull[i][i] / 2 - drift[i];
    if (far[i] < far[best]) best = i;
  }
  for (int turn = 0; turn < 8; turn++) {
    const int32_t *pull = m->pull[best];
    int32_t least = INT32_MAX;
    count[m->code[best]]++;
    for (int i = 0; i < n; i++) {
      int32_t now = far[i] + pull[i] - drift[i];
      far[i] = now;
      if (now >= least) continue;
      least = now;
      best = i;
    }
  }
  uint32_t mix = 0;
  for (int i = 7; i >= 0; i--)
    for (int k = count[by_light[i]]; k > 0; k--) mix = mix << 4 | by_light[i];
  return mix;
}

static int blend_of(blend *m, const int c[3], int threshold) {
  uint32_t color = (uint32_t)c[0] << 16 | (uint32_t)c[1] << 8 | (uint32_t)c[2];
  if (m->color != color) {
    m->color = color;
    m->mix = mix_of(m, c);
  }
  return (int)(m->mix >> (threshold >> 5) * 4 & 15u);
}

QUICK void mix565(uint8_t *p, const int c[3], int t) {
  uint32_t red = (uint32_t)imin(c[0] + (t >> 5), 255), green = (uint32_t)imin(c[1] + (t >> 6), 255);
  uint32_t blue = (uint32_t)imin(c[2] + (t >> 5), 255);
  put565(p, red >> 3 << 11 | green >> 2 << 5 | blue >> 3);
}

static void put_color(const raster *r, blend *m, int X, int Y, int c[3], bool ready) {
  int f = r->format, t = noise[(Y & 31) << 5 | (X & 31)];
  bool paper = lights_up(r);
  if (!ready)
    for (int i = 0; i < 3; i++) c[i] = even_out(c[i], paper);
  if (IS(f, HP_FMT_2H)) {
    put_bits(r, X, Y, (unsigned)((bright(c) * 3 + (ready ? 127 : t)) / 255));
  } else if (IS(f, HP_FMT_BWR) || by_code(f)) {
    int code = ready ? nearest(c, colors_of(f)) : blend_of(m, c, t);
    if (IS(f, HP_FMT_BWR))
      pixel(r, X, Y, code == 3 ? HP_C : (code == 1) == paper ? HP_PAPER : HP_INK, FULL, false);
    else
      put_bits(r, X, Y, (unsigned)code);
  } else {
    pixel(r, X, Y, (bright(c) > (ready ? 127 : t)) == paper ? HP_PAPER : HP_INK, FULL, false);
  }
}

static void enlarge565(sampler *s, uint8_t *out, const uint8_t *grain, int X, int end, int32_t u, int32_t v) {
  uint32_t step = (uint32_t)s->step, down;
  u += s->step / 2 + 128;
  v += s->step / 2 + 128;
  down = (uint32_t)v & 255u;
  while (X < end) {
    load_square(s, (int)(u >> 8) - 1, (int)(v >> 8) - 1);
    uint32_t at[3], by[3], part = (uint32_t)u & 255u;
    for (int i = 0; i < 3; i++) {
      by[i] = s->right[i] - s->left[i];
      at[i] = (s->left[i] << 8) + by[i] * part;
      by[i] *= step;
    }
    for (; X < end && part < 256; X++, part += step, u += s->step, out += 2) {
      uint32_t over = at[0] >> 8 & 0xFF00FFu, under = at[1] >> 8 & 0xFF00FFu, outer = between(over, under, down);
      int c[3];
      c[0] = (int)(outer >> 16);
      c[1] = (int)between(at[2] >> 24, at[2] >> 8 & 255u, down);
      c[2] = (int)(outer & 255u);
      mix565(out, c, grain[X & 31]);
      for (int i = 0; i < 3; i++) at[i] += by[i];
    }
  }
}

static void op_image(const void *at, const hp_cmd *c, const uint8_t *data) {
  const raster *r = at;
  hp_picture p;
  p.px = borrowed(data);
  p.w = (uint16_t)number_at(data, 0);
  p.h = (uint16_t)number_at(data, 1);
  p.format = c->a;
  p.fill = c->b != 0;
  placing to = place(&p, r->w, r->h);
  int x = r->x + to.x, y = r->y + to.y, rgb[3];
  hp_rect b = within(r, x, y, to.w, to.h);
  sampler s;
  blend m;
  bool rich = IS(r->format, HP_FMT_565);
  start_sampling(&s, &p, to.step);
  plan_blend(&m, r->format);
  for (int Y = b.y; Y < b.y + b.h; Y++) {
    uint8_t *out = rich ? r->px + (Y - r->by) * r->stride + (b.x - r->bx) * 2 : NULL;
    const uint8_t *grain = noise + ((Y & 31) << 5);
    int32_t u = to.u + (b.x - x) * to.step, v = to.v + (Y - y) * to.step;
    if (!s.n && rich) {
      enlarge565(&s, out, grain, b.x, b.x + b.w, u, v);
      continue;
    }
    for (int X = b.x; X < b.x + b.w; X++, u += to.step) {
      sample(&s, u, v, rgb);
      if (rich)
        mix565(out + (X - b.x) * 2, rgb, grain[X & 31]);
      else
        put_color(r, &m, X, Y, rgb, dotted(&p));
    }
  }
}

static void color_of(const raster *r, int ink, int c[3]) {
  int f = r->format, paper = lights_up(r);
  if (IS(f, HP_FMT_565)) {
    split565(r->palette[ink], c);
    return;
  }
  int code = ink == HP_PAPER ? paper : ink == HP_INK ? !paper : ink == HP_C && IS(f, HP_FMT_BWR) ? 3 : -1;
  if (by_code(f)) code = r->palette[ink] & 7;
  for (int i = 0; i < 3; i++) c[i] = code < 0 ? 128 : real[code][i];
}

static void op_heat(const void *at, const hp_cmd *c, const uint8_t *data) {
  const raster *r = at;
  const uint8_t *cells = borrowed(data);
  int across = number_at(data, 0), rows = number_at(data, 1), newest = number_at(data, 2);
  int x = r->x, y = r->y, w = r->w, h = r->h, stops[3][3];
  color_of(r, HP_PAPER, stops[0]);
  color_of(r, c->ink, stops[1]);
  color_of(r, HP_INK, stops[2]);
  hp_rect b = within(r, x, y, w, h);
  blend m;
  bool rich = IS(r->format, HP_FMT_565);
  plan_blend(&m, r->format);
  for (int Y = b.y; Y < b.y + b.h; Y++) {
    int row = newest - (int)((int32_t)(Y - y) * rows / h), last = -1, shade[3] = {0, 0, 0};
    const uint8_t *line = cells + (size_t)(row < 0 ? row + rows : row) * (size_t)across;
    uint8_t *out = rich ? r->px + (Y - r->by) * r->stride + (b.x - r->bx) * 2 : NULL;
    const uint8_t *grain = noise + ((Y & 31) << 5);
    int32_t first = (int32_t)(b.x - x) * across;
    int at_col = (int)(first / w), rest = (int)(first % w);
    for (int X = b.x; X < b.x + b.w; X++, rest += across) {
      for (; rest >= w; rest -= w) at_col++;
      int v = line[at_col], rgb[3];
      if (v != last) {
        const int *lo = stops[v >= 160], *hi = lo + 3;
        int part = v < 160 ? v : v - 160, whole = v < 160 ? 160 : 95;
        for (int i = 0; i < 3; i++) shade[i] = lo[i] + (hi[i] - lo[i]) * part / whole;
        last = v;
      }
      if (rich) {
        mix565(out + (X - b.x) * 2, shade, grain[X & 31]);
        continue;
      }
      for (int i = 0; i < 3; i++) rgb[i] = shade[i];
      put_color(r, &m, X, Y, rgb, false);
    }
  }
}

static void op_trail(const void *at, const hp_cmd *c, const uint8_t *data) {
  const raster *r = at;
  int z = r->zoom * 4, n = c->len / 2;
  for (int i = 1; i < n; i++) {
    int age = i * 3 / n, k[4];
    for (int j = 0; j < 4; j++) {
      int v = (int8_t)data[(i - 1) * 2 + j];
      k[j] = j & 1 ? (c->y * 4 + 2 - part_of(v, c->h * 4, 100)) * z : (c->x * 4 + 2 + part_of(v, c->w * 4, 100)) * z;
    }
    draw_line(r, k[0], k[1], k[2], k[3], (age == 2 ? 4 : 2) * z, age ? c->ink : HP_MUTED);
  }
}

static void op_horizon(const void *at, const hp_cmd *c, const uint8_t *data) {
  const raster *r = at;
  int z = r->zoom, w = r->w, h = r->h, cx = r->x * 16 + w * 8, cy = r->y * 16 + h * 8;
  int cosine = sine(c->a + 64), slope = sine(c->a), degree = imax(h * 16 / 50, 1), rise = (int8_t)c->b * degree;
  bool vivid = IS(r->format, HP_FMT_565) || IS(r->format, HP_FMT_4I) || IS(r->format, HP_FMT_IDX8);
  hp_rect b = within(r, r->x, r->y, w, h);
  int32_t rung = degree * 10, n = 0;
  (void)data;
  for (int Y = b.y; Y < b.y + b.h; Y++) {
    int32_t px = b.x * 16 + 8 - cx, py = Y * 16 + 8 - cy, down = py * cosine - px * slope;
    for (int X = b.x; X < b.x + b.w; X++, px += 16, down -= 16 * slope) {
      int32_t below = down / 255 - rise;
      bool sky = below < 0;
      if (sky == vivid) pixel(r, X, Y, vivid ? c->ink : HP_MUTED, FULL, true);
      int32_t far = below - n * rung;
      if (far >= rung / 2 || far <= -rung / 2) {
        n = (below + (sky ? -rung : rung) / 2) / rung;
        far = below - n * rung;
      }
      int cover = cover_of(z * 8 - (far < 0 ? -far : far));
      if (!cover || n > 6 || n < -6) continue;
      int32_t along = (px * cosine + py * slope) / 255, reach = n ? (n & 1 ? w : w * 2) * (int32_t)16 / 10 : w * (int32_t)32;
      if (along <= reach && along >= -reach) pixel(r, X, Y, HP_INK, n ? cover * 3 / 4 : cover, false);
    }
  }
}

static int zoom_of(const hp_panel *p) { return p->zoom ? p->zoom : 1; }

static hp_rect physical(const hp_ui *ui, hp_rect r) {
  if (empty(r)) return r;
  const hp_panel *p = ui->panel;
  int z = zoom_of(p), ax = imax(p->align, 1), ay = imax(ax, p->format == HP_FMT_1V ? 8 : 1);
  int least = p->format == HP_FMT_1V || p->format == HP_FMT_IDX8 ? 1 : 8 / imin(row_bytes(p->format, 8), 8);
  ax = imax(ax, least);
  int x0 = r.x * z / ax * ax, y0 = r.y * z / ay * ay;
  int x1 = ((r.x + r.w) * z + ax - 1) / ax * ax, y1 = ((r.y + r.h) * z + ay - 1) / ay * ay;
  return rect(x0, y0, imin(x1, p->w) - x0, imin(y1, p->h) - y0);
}

static uint32_t strip_part(const hp_panel *p, uint32_t len) { return p->flags & HP_TWO_STRIPS ? len / 8 * 4 : len; }

static void paint(hp_ui *ui, hp_rect area, int plane) {
  const hp_panel *p = ui->panel;
  if (empty(area) || !p->flush || !ui->strip_len) return;
  int unit = p->format == HP_FMT_1V ? 8 : 1;
  int stride = row_bytes(p->format, area.w);
  uint32_t part = strip_part(p, ui->strip_len);
  int lines = imin((int)(part / (uint32_t)stride), 4000) * unit;
  if (p->align > 1 && lines > p->align) lines -= lines % p->align;
  const hp_cmd *cmds = (const hp_cmd *)(const void *)ui->arena;
  raster r;
  r.ui = ui;
  r.palette = p->palette ? p->palette : hp_theme_dark;
  r.stride = stride;
  r.zoom = zoom_of(p);
  r.format = p->format;
  r.plane = (uint8_t)plane;
  r.invert = (p->flags & HP_PAPER_IS_1) != 0;
  for (int y = area.y; y < area.y + area.h; y += lines) {
    hp_rect band = rect(area.x, y, area.w, imin(lines, area.y + area.h - y));
    size_t len = (size_t)stride * (size_t)((band.h + unit - 1) / unit);
    r.bx = band.x;
    r.by = band.y;
    r.px = ui->strip + (ui->second ? part : 0);
    unsigned blank = r.invert && plane != HP_PLANE_RED && p->format != HP_FMT_IDX8 ? 0xFFFFu : 0;
    if (IS(p->format, HP_FMT_565)) blank = r.palette[0];
    if (IS(p->format, HP_FMT_2I)) blank = (r.palette[0] & 3u) * 0x5555u;
    if (IS(p->format, HP_FMT_4I)) blank = (r.palette[0] & 15u) * 0x1111u;
    flood(r.px, blank >> 8, blank, len / 2);
    if (len & 1) r.px[len - 1] = (uint8_t)blank;
    for (int i = 0; i < ui->item_n; i++) {
      const hp_item *it = &ui->items[i];
      int z = r.zoom;
      r.x0 = imax(it->r.x * z, band.x);
      r.y0 = imax(it->r.y * z, band.y);
      r.x1 = imin((it->r.x + it->r.w) * z, band.x + band.w);
      r.y1 = imin((it->r.y + it->r.h) * z, band.y + band.h);
      if (r.x0 >= r.x1 || r.y0 >= r.y1) continue;
      int last = i + 1 < ui->item_n ? ui->items[i + 1].cmd : ui->cmd_n;
      for (const hp_cmd *c = cmds + it->cmd; c < cmds + last; c++) {
        r.x = c->x * z;
        r.y = c->y * z;
        r.w = c->w * z;
        r.h = c->h * z;
        ui->draw[c->op](&r, c, ui->arena + c->data);
      }
    }
    p->flush(p->user, &band, r.px, len, plane);
    ui->second = p->flags & HP_TWO_STRIPS && !ui->second;
  }
}

static void paint_new(hp_ui *ui, hp_rect area) {
  paint(ui, area, HP_PLANE_NEW);
  if (ui->panel->format == HP_FMT_BWR) paint(ui, area, HP_PLANE_RED);
}

static void fail(hp_ui *ui, int code) {
  if (!ui->error) ui->error = (uint8_t)code;
}

static uint32_t look(int ink, int a, int b) {
  return (uint32_t)(uint8_t)ink | (uint32_t)(uint8_t)a << 8 | (uint32_t)(uint8_t)b << 16;
}

SHARED uint8_t *emit(hp_ui *ui, int op, hp_draw draw, uint32_t style, int x, int y, int w, int h, int len) {
  if (!ui->recording || ui->error == HP_ERR_MEMORY) return NULL;
  uint32_t bytes = ui->bytes + (uint32_t)len;
  if (((uint32_t)ui->cmd_n + 1) * sizeof(hp_cmd) + bytes > ui->arena_len) {
    fail(ui, HP_ERR_MEMORY);
    return NULL;
  }
  hp_cmd *c = &((hp_cmd *)(void *)ui->arena)[ui->cmd_n++];
  if (ui->mirror && op != OP_LINE && op != OP_TEXT) x = ui->mirror - x - (op == OP_ARC || op == OP_MARK ? 1 : w);
  ui->draw[op] = draw;
  ui->bytes = bytes;
  c->op = (uint8_t)op;
  c->ink = (uint8_t)style;
  c->a = (uint8_t)(style >> 8);
  c->b = (uint8_t)(style >> 16);
  c->x = (int16_t)x;
  c->y = (int16_t)y;
  c->w = (int16_t)w;
  c->h = (int16_t)h;
  c->data = (uint16_t)(ui->arena_len - bytes);
  c->len = (uint16_t)len;
  return ui->arena + c->data;
}

SHARED void lend(uint8_t *out, const uint8_t *data, const uint16_t *numbers, int n) {
  union {
    const uint8_t *at;
    uint8_t raw[sizeof(uint8_t *)];
  } p;
  if (!out) return;
  p.at = data;
  for (size_t i = 0; i < sizeof p; i++) *out++ = p.raw[i];
  for (; n > 0; n--, numbers++) {
    *out++ = (uint8_t)*numbers;
    *out++ = (uint8_t)(*numbers >> 8);
  }
}

SHARED void shape(hp_ui *ui, int x, int y, int w, int h, uint32_t style) {
  if (w > 0 && h > 0) emit(ui, OP_FILL, op_fill, style, x, y, w, h, 0);
}

static void fill(hp_ui *ui, int x, int y, int w, int h, int ink) { shape(ui, x, y, w, h, look(ink, 0, 0)); }

SHARED void hair(hp_ui *ui, int x, int y, int w, int h) { shape(ui, x, y, w, h, look(HP_MUTED, 0, 1)); }

static void tint(hp_ui *ui, int x, int y, int w, int h, int ink) { shape(ui, x, y, w, h, look(ink, ink != HP_INK, 0)); }

static void solid(hp_ui *ui, int x, int y, int w, int h) { fill(ui, x, y, w, h, HP_INK); }

static unsigned edge_of(int ink, int edge, int round) { return (unsigned)(ink | edge << 4) | (unsigned)imin(round, 255) << 8; }

SHARED void box(hp_ui *ui, int x, int y, int w, int h, unsigned style) {
  if (w > 0 && h > 0) emit(ui, OP_BOX, op_box, look((int)(style & 15u), (int)(style >> 4 & 15u), (int)(style >> 8)), x, y, w, h, 0);
}

static void well(hp_ui *ui, int x, int y, int w, int h, int round) { box(ui, x, y, w, h, edge_of(NO_INK, HP_MUTED, round)); }

static void dots(hp_ui *ui, int x, int y, int w, int h, int across, int down) {
  if (w > 0 && h > 0) emit(ui, OP_DOTS, op_dots, look(HP_MUTED, across, down), x, y, w, h, 0);
}

SHARED void ring(hp_ui *ui, int x, int y, int radius, int ink) {
  if (radius > 0) box(ui, x - radius, y - radius, 2 * radius + 1, 2 * radius + 1, edge_of(ink, HP_MUTED, 2 * radius + 1));
}

static void arc_from(hp_ui *ui, int x, int y, int radius, int from, int sweep, int thick, int ink) {
  emit(ui, OP_ARC, draw_arc, look(ink, thick, from), x, y, radius, sweep, 0);
}

SHARED void arc(hp_ui *ui, int x, int y, int radius, int sweep, int thick, int ink) {
  arc_from(ui, x, y, radius, 96, sweep, thick, ink);
}

static void needle(hp_ui *ui, int x, int y, int angle, int from, int to, int width, int ink) {
  int dx = sine(angle + 64), dy = sine(angle);
  if (ui->mirror) x = ui->mirror - 1 - x;
  emit(ui, OP_LINE, op_line, look(ink, 0, width), x * 4 + 2 + part_of(dx, from * 4, 255),
       y * 4 + 2 + part_of(dy, from * 4, 255), x * 4 + 2 + part_of(dx, to * 4, 255),
       y * 4 + 2 + part_of(dy, to * 4, 255), 0);
}

SHARED void mark(hp_ui *ui, int x, int y, int size, int kind, int ink) {
  emit(ui, OP_MARK, op_mark, look(ink, kind, size), x, y, 0, 0, 0);
}

SHARED void ticks(hp_ui *ui, int x, int y, int w, int h) {
  emit(ui, OP_TICKS, op_ticks, look(HP_MUTED, w >= 100 ? 10 : 4, 0), x, y, w, h, 0);
}

static int fitting(const hp_ui *ui, const char *s, int size, int max_w, int *bytes) {
  int w = 0, space = imax(size, 1), g, word_w = 0, whole = 0;
  *bytes = 0;
  while (s && (g = next_glyph(ui, &s)) >= 0) {
    int step = size ? advance_of(g) * size : 4;
    if (!g) {
      word_w = w;
      whole = *bytes;
    }
    if (w + step - space > max_w) {
      if (whole) {
        w = word_w;
        *bytes = whole;
      }
      break;
    }
    w += step;
    *bytes += g < GLYPHS ? 1 : 2;
  }
  return imax(w - space, 0);
}

static int put_glyph(uint8_t *out, int g) {
  int wide = g >= GLYPHS;
  if (wide) *out++ = (uint8_t)(0x80 | g >> 8);
  *out = (uint8_t)g;
  return 1 + wide;
}

static bool rightward(uint32_t c) {
  return (c >= 0x590 && c < 0x900) || (c >= 0xFB1D && c < 0xFE00) || (c >= 0xFE70 && c < 0xFF00);
}

SHARED void face(hp_ui *ui, hp_rect r) {
  ui->mirror = (int16_t)(ui->order ? 2 * r.x + r.w : 0);
  ui->tx = ui->mirror ? (int16_t)(ui->mirror - 1 - ui->touch_x) : ui->touch_x;
}

static hp_rect placed(const hp_ui *ui, hp_rect r) {
  if (ui->mirror) r.x = (int16_t)(ui->mirror - r.x - r.w);
  return r;
}

SHARED hp_rect steady(hp_ui *ui, hp_rect r) {
  r = placed(ui, r);
  ui->mirror = 0;
  ui->tx = ui->touch_x;
  return r;
}

SHARED int together(hp_ui *ui, int x, int w, const char *tail) {
  if (!ui->mirror || rightward(next_code(&tail))) return x;
  x = ui->mirror - x - w;
  ui->mirror = 0;
  return x;
}

static int type_of(int size, int ink) { return ink | size << 4; }

static void glyphs(hp_ui *ui, int x, int y, int style, const char *s, int n) {
  if (n <= 0) return;
  uint8_t *out = emit(ui, OP_TEXT, draw_text, look(style & 15, style >> 4, 0), x, y, 0, 0, n);
  if (!out) return;
  if (ui->order)
    ui->order(ui, out, s, n);
  else
    for (int i = 0; i < n;) i += put_glyph(out + i, next_glyph(ui, &s));
}

SHARED void text(hp_ui *ui, int x, int y, int style, const char *s, int max_w) {
  int n;
  fitting(ui, s, style >> 4, max_w, &n);
  glyphs(ui, x, y, style, s, n);
}

SHARED void words(hp_ui *ui, int x, int y, const char *s, int max_w) { text(ui, x, y, type_of(1, HP_INK), s, max_w); }

static void range_text(hp_ui *ui, int x, int y, int w, int32_t lo, int32_t hi, int decimals) {
  char a[16], b[16];
  format_number(a, lo, decimals);
  format_number(b, hi, decimals);
  int bw = tiny_w(b);
  if (tiny_w(a) + bw + 4 > w) return;
  text(ui, x, y, type_of(0, HP_MUTED), a, w);
  text(ui, x + w - bw, y, type_of(0, HP_MUTED), b, bw);
}

SHARED void number(hp_ui *ui, int x, int y, int size, const char *s, int max_w) {
  int need = size ? advance(ui, s) * size - size : tiny_w(s);
  bool fits = need <= max_w;
  text(ui, x, y, type_of(fits ? size : 0, HP_INK), fits ? s : "#", max_w);
}

SHARED void label_text(hp_ui *ui, int x, int y, const char *s, int max_w, bool inverse) {
  if (inverse) box(ui, x - 1, y - 1, imin(text_w(ui, s), max_w) + 2, ROW, edge_of(HP_INK, 0, 0));
  text(ui, x, y, type_of(1, inverse ? HP_PAPER : HP_INK), s, max_w);
}

SHARED hp_rect titled(hp_ui *ui, hp_rect r, const char *label) {
  label_text(ui, r.x, r.y, label, r.w, false);
  return rect(r.x, r.y + ROW + 1, r.w, r.h - ROW - 1);
}

static void plain_number(hp_ui *ui, hp_rect r, const char *num) {
  number(ui, r.x, r.y, text_w(ui, num) <= r.w && r.h >= TH ? 1 : 0, num, r.w);
}

static int widest_of(const hp_ui *ui, int32_t lo, int32_t hi, int decimals) {
  char num[16];
  format_number(num, lo, decimals);
  int w = text_w(ui, num);
  format_number(num, hi, decimals);
  return imax(w, text_w(ui, num));
}

SHARED int largest(int wide, int room, int high, int most) {
  return imax(imin(imin(wide > 0 ? room / wide : most, high / TH), most), 1);
}

static void chosen(hp_ui *ui, int x, int y, int w, int h, int ink) {
  int f = ui->panel->format;
  bool plain = f == HP_FMT_1H || f == HP_FMT_1V || f == HP_FMT_BWR || f == HP_FMT_2I;
  box(ui, x, y, w, h, edge_of(plain && ink != HP_C ? HP_INK : ink, 0, 0));
}

static hp_box *top(hp_ui *ui) { return &ui->stack[ui->depth - 1]; }

static hp_box *push(hp_ui *ui, hp_rect r, int kind, int n, uint32_t id) {
  static const hp_box zero = {{0, 0, 0, 0}, 0, 0, 0, 0, 0, 0, {0}, 0, 0, 0, 0, 0, 0, false};
  if (ui->depth >= HP_MAX_DEPTH) {
    fail(ui, HP_ERR_LAYOUT);
    return NULL;
  }
  hp_box *b = &ui->stack[ui->depth++];
  *b = zero;
  b->r = r;
  b->kind = (uint8_t)kind;
  b->n = (uint8_t)clamp32(n, 0, 255);
  b->id = id;
  int least = imin(ui->panel->w, ui->panel->h) / zoom_of(ui->panel);
  b->gap = least < 80 ? 3 : least < 200 ? 6 : 10;
  if (n < 0 || n > 255) fail(ui, HP_ERR_LAYOUT);
  return b;
}

static hp_rect cell(const hp_ui *ui, const hp_box *b) {
  hp_rect none = {0, 0, 0, 0};
  int i = b->i;
  if (i >= b->n || empty(b->r)) return none;
  int x = 0, y = 0, right = b->r.w, low = b->r.h, g = b->gap;
  if (b->kind == BOX_AUTO) {
    int cols = b->cols, rows = b->fixed;
    if (b->cap) {
      if (i / b->cap != ui->pages[b->pager]) return none;
      i %= b->cap;
    }
    int row = i / cols, col = i % cols, across = cols;
    if (!b->cap && row == rows - 1) across = b->n - row * cols;
    x = part_of(col, right + g, across);
    y = part_of(row, low + g, rows);
    right = part_of(col + 1, right + g, across) - g;
    low = part_of(row + 1, low + g, rows) - g;
  } else if (b->kind != BOX_ONE) {
    int weight = b->weighted ? b->weights[i] : 1, before = b->fixed + i * g, from = before, to;
    if (b->sum) from += (int)(b->acc * b->room / b->sum);
    to = weight > 0 ? before + (int)((b->acc + weight) * b->room / b->sum) : from - weight;
    if (b->kind == BOX_ROWS) {
      y = from;
      low = imin(low, to);
    } else {
      x = from;
      right = imin(right, to);
    }
  }
  hp_rect r = rect(b->r.x + (ui->order ? b->r.w - right : x), b->r.y + y, right - x, low - y);
  return empty(r) ? none : r;
}

static hp_rect take(hp_ui *ui) {
  hp_box *b = top(ui);
  hp_rect r = cell(ui, b);
  if (b->i >= b->n) {
    fail(ui, HP_ERR_LAYOUT);
    return r;
  }
  if (b->kind == BOX_ROWS || b->kind == BOX_COLS) {
    int weight = b->weighted ? b->weights[b->i] : 1;
    if (weight > 0)
      b->acc += weight;
    else
      b->fixed = (int16_t)(b->fixed - weight);
  }
  b->i++;
  return r;
}

SHARED uint32_t make_id(hp_ui *ui, const char *label) {
  const hp_box *b = top(ui);
  uint32_t h = hash_byte(b->id, b->i);
  while (label && *label) h = hash_byte(h, (uint8_t)*label++);
  return h ? h : 1;
}

static void open_item(hp_ui *ui, hp_rect r, int motion) {
  if (!ui->recording) return;
  if (ui->item_n >= ui->item_cap) {
    fail(ui, HP_ERR_MEMORY);
    ui->recording = false;
    return;
  }
  hp_item *it = &ui->items[ui->item_n++];
  it->r = r;
  it->cmd = ui->cmd_n;
  it->motion = (uint8_t)motion;
  it->hash = 0;
  it->spare = 0;
}

static void close_item(hp_ui *ui) {
  if (!ui->recording || !ui->item_n) return;
  hp_item *it = &ui->items[ui->item_n - 1];
  const hp_cmd *c = &((const hp_cmd *)(const void *)ui->arena)[it->cmd];
  uint32_t h = 2166136261u;
  for (int n = ui->cmd_n - it->cmd; n > 0; n--, c++) {
    h = hash_word(h, pair(c->op | c->ink << 8, c->a | c->b << 8));
    h = hash_word(hash_word(h, pair(c->x, c->y)), pair(c->w, c->h));
    for (int i = 0; i < c->len; i++) h = hash_byte(h, ui->arena[c->data + i]);
  }
  it->hash = h;
}

typedef struct {
  hp_rect r, area;
  uint32_t id;
  const hp_opt *o;
  bool focus, hot, edit, tap;
  const char *label, *tail;
  int32_t second;
} widget;

static bool take_focus(hp_ui *ui, uint32_t id, bool interactive) {
  bool paged = false;
  for (int i = 0; i < ui->depth; i++) paged = paged || ui->stack[i].cap;
  if (!interactive && !paged) return false;
  int idx = ui->focus_n++;
  bool hit = ui->focus_want >= 0 ? idx == ui->focus_want : id == ui->focus_id;
  if (!hit || ui->focus_seen) return true;
  if (ui->focus_id != id) ui->edit = 0;
  ui->focus_id = id;
  ui->focus_idx = (int16_t)idx;
  ui->focus_want = -1;
  ui->focus_seen = true;
  if (!ui->focus_on) return true;
  for (int i = 0; i < ui->depth; i++) {
    const hp_box *b = &ui->stack[i];
    if (!b->cap) continue;
    int page = (b->i - 1) / b->cap;
    if (ui->pages[b->pager] != page) {
      ui->pages[b->pager] = (uint8_t)page;
      ui->again = true;
    }
  }
  return true;
}

static widget open(hp_ui *ui, const char *label, bool interactive, const hp_opt *o, int motion) {
  static const hp_opt none = {NULL, 0, 0, 0, 0, 0, false, 0, NULL, 0};
  widget w;
  w.o = o ? o : &none;
  if (w.o->motion) motion = w.o->motion;
  ui->plot = ui->field = w.area = w.r = take(ui);
  w.id = make_id(ui, label);
  w.label = label;
  w.tail = NULL;
  w.second = 0;
  face(ui, w.r);
  if (ui->press && interactive && inside(w.r, ui->tx, ui->ty)) {
    ui->active_id = w.id;
    ui->focus_id = w.id;
    ui->focus_want = -1;
    ui->edit = 0;
  }
  bool stop = take_focus(ui, w.id, interactive);
  w.focus = stop && ui->focus_seen && ui->focus_id == w.id;
  w.hot = interactive && ui->active_id == w.id;
  w.edit = w.focus && ui->edit;
  w.tap = w.hot && ui->release && inside(w.area, ui->tx, ui->ty);
  open_item(ui, w.r, motion);
  ui->parts = 0;
  int gutter = (int)clamp32(w.r.w - 12, 0, ui->panel->w / zoom_of(ui->panel) < 60 ? 2 : 4);
  w.r = rect(w.r.x + gutter, w.r.y, w.r.w - gutter, w.r.h);
  if (w.focus && ui->focus_on)
    box(ui, w.area.x, w.area.y, imax(gutter / 2, 1), imin(w.area.h, 24), edge_of(HP_INK, 0, 2));
  return w;
}

SHARED void announce(const hp_ui *ui, hp_about *a, hp_rect r) {
  const hp_panel *p = ui->panel;
  int z = zoom_of(p);
  if (!p->tell || empty(r)) return;
  a->r = rect(r.x * z, r.y * z, r.w * z, r.h * z);
  p->tell(p->user, a);
}

SHARED void tell(const hp_ui *ui, const widget *w, int kind, const char *text, int32_t v, int32_t lo, int32_t hi) {
  hp_about a;
  a.label = w->label;
  a.text = text;
  a.unit = w->tail ? w->tail : w->o->unit;
  a.value = v;
  a.second = w->second;
  a.lo = lo;
  a.hi = hi;
  a.id = w->id;
  a.kind = (uint8_t)kind;
  a.decimals = w->o->decimals;
  a.selected = w->focus && ui->focus_on;
  a.editing = a.selected && w->edit ? ui->edit : 0;
  announce(ui, &a, w->area);
}

SHARED void tell_text(const hp_ui *ui, uint32_t id, hp_rect r, const char *label, const char *text) {
  hp_about a = {NULL, NULL, NULL, 0, 0, 0, 0, 0, {0, 0, 0, 0}, HP_IS_TEXT, 0, 0, false};
  a.label = label;
  a.text = text;
  a.id = id;
  announce(ui, &a, r);
}

SHARED void finish(hp_ui *ui, const widget *w, int kind, const char *text, int32_t v, int32_t lo, int32_t hi) {
  tell(ui, w, kind, text, v, lo, hi);
  close_item(ui);
}

SHARED void finish_plain(hp_ui *ui, const widget *w, int kind) { finish(ui, w, kind, NULL, 0, 0, 0); }

static const char *on_name(bool on) { return on ? "ON" : "OFF"; }

static int capped(const hp_opt *o, int level) { return o->max_parts ? imin(level, o->max_parts) : level; }

static int accent(const hp_opt *o, int fallback) { return o->ink && o->ink < HP_INKS ? o->ink : fallback; }

static int32_t step_of(const hp_opt *o) { return o->step > 0 ? o->step : 1; }

SHARED bool nudge(hp_ui *ui, int32_t *v, int32_t lo, int32_t hi, int32_t step) {
  int32_t before = *v;
  int n = ui->adjust;
  if (hi < lo) hi = lo;
  *v = clamp32(*v, lo, hi);
  if (ui->one_button && n > 0) {
    uint32_t tenth = ((uint32_t)hi - (uint32_t)lo) / 10u;
    uint32_t s = (uint32_t)step;
    uint32_t big = tenth > s ? tenth / s * s : s;
    for (; n > 0; n--) {
      uint32_t left = (uint32_t)hi - (uint32_t)*v;
      *v = !left ? lo : left < big ? hi : (int32_t)((uint32_t)*v + big);
    }
  }
  for (; n > 0; n--) {
    uint32_t left = (uint32_t)hi - (uint32_t)*v;
    *v = left < (uint32_t)step ? hi : *v + step;
  }
  for (; n < 0; n++) {
    uint32_t left = (uint32_t)*v - (uint32_t)lo;
    *v = left < (uint32_t)step ? lo : *v - step;
  }
  ui->adjust = 0;
  return *v != before;
}

static bool confirmed(hp_ui *ui, const widget *w) {
  if (!w->focus || !ui->focus_on || !ui->ok) return w->tap;
  ui->ok = false;
  return true;
}

static bool differs(const hp_ui *ui, const int32_t *x, const int32_t *y) {
  return *x != ui->undo[0] || (y && *y != ui->undo[1]);
}

static int edit_value(hp_ui *ui, widget *w, int32_t *x, int32_t *y, int32_t lo, int32_t hi,
                      int32_t step) {
  int event = HP_NONE;
  if (!w->focus || !ui->focus_on) return event;
  if (ui->edit && ui->adjust && nudge(ui, ui->edit == 1 ? x : y, lo, hi, step)) event = HP_CHANGED;
  if (ui->ok) {
    ui->ok = false;
    if (!ui->edit) {
      ui->undo[0] = *x;
      if (y) ui->undo[1] = *y;
    }
    ui->edit = ui->edit < (y ? 2 : 1) ? (uint8_t)(ui->edit + 1) : 0;
    if (!ui->edit && differs(ui, x, y)) event = HP_COMMITTED;
  }
  if (ui->back && ui->edit) {
    ui->back = false;
    ui->edit = 0;
    if (differs(ui, x, y)) event = HP_CHANGED;
    *x = ui->undo[0];
    if (y) *y = ui->undo[1];
  }
  w->edit = ui->edit != 0;
  return event;
}

SHARED int drag_value(hp_ui *ui, int32_t *x, int32_t to_x, int32_t *y, int32_t to_y) {
  if (ui->press) {
    ui->undo[0] = *x;
    if (y) ui->undo[1] = *y;
  }
  bool moved = *x != to_x || (y && *y != to_y);
  *x = to_x;
  if (y) *y = to_y;
  if (ui->release) return differs(ui, x, y) ? HP_COMMITTED : HP_NONE;
  return moved ? HP_CHANGED : HP_NONE;
}

static void draw_history(hp_ui *ui, int x, int y, int w, int h, const int32_t *data, int n, int ink) {
  if (!data || n < 1 || w < 2 || h < 2) return;
  int count = imin(n, w);
  int depth = ui->panel->flags & HP_BISTABLE ? imin(h - 1, 255) : 255;
  int32_t lo = data[0], hi = data[0];
  for (int i = 1; i < n; i++) {
    if (data[i] < lo) lo = data[i];
    if (data[i] > hi) hi = data[i];
  }
  uint8_t *out = emit(ui, OP_SPARK, draw_spark, look(HP_INK, ink, depth), x, y, w, h, count);
  for (int i = 0; out && i < count; i++) {
    int at = count > 1 ? (int)((int32_t)i * (n - 1) / (count - 1)) : n - 1;
    out[i] = (uint8_t)(hi > lo ? scale_to(data[at], lo, hi, depth) : depth / 2);
  }
}

typedef struct {
  hp_rect track;
  bool vertical;
} reading;

static void rail(hp_ui *ui, int x, int y, int w) {
  solid(ui, x, y + 3, w, 1);
  solid(ui, x, y + 1, 1, 5);
  solid(ui, x + w - 1, y + 1, 1, 5);
}

static void draw_bar(hp_ui *ui, hp_rect b, bool vertical, int kind, const int32_t span[3], const hp_opt *o) {
  int32_t v = span[0], lo = span[1], hi = span[2];
  int len = vertical ? b.h : b.w;
  int ink = accent(o, kind == KIND_FADER ? HP_D : HP_A);
  if (kind == KIND_FADER) {
    int at = scale_to(v, lo, hi, len - 7) + 3;
    if (vertical) {
      int cx = b.x + b.w / 2, y = b.y + b.h - 1 - at;
      solid(ui, cx, b.y, 1, b.h);
      solid(ui, cx - 2, b.y, 5, 1);
      solid(ui, cx - 2, b.y + b.h - 1, 5, 1);
      mark(ui, cx, y, 3, HP_MARK_DIAMOND, ink);
    } else {
      rail(ui, b.x, b.y, b.w);
      mark(ui, b.x + at, b.y + 3, 3, HP_MARK_DIAMOND, ink);
    }
    return;
  }
  if (kind == KIND_SCALE) {
    ticks(ui, b.x, b.y, b.w, imin(b.h, 5));
    box(ui, b.x + scale_to(v, lo, hi, b.w - 1) - 1, b.y, 3, b.h, edge_of(ink == HP_A ? HP_INK : ink, 0, 2));
    return;
  }
  int at = scale_to(v, lo, hi, len - 2);
  well(ui, b.x, b.y, b.w, b.h, 0);
  if (vertical)
    fill(ui, b.x + 1, b.y + b.h - 1 - at, b.w - 2, at, ink);
  else
    fill(ui, b.x + 1, b.y + 1, at, b.h - 2, ink);
  if (o->has_peak) {
    int peak = scale_to(o->peak, lo, hi, len - 3);
    if (vertical)
      fill(ui, b.x, b.y + b.h - 2 - peak, b.w, 1, HP_C);
    else
      fill(ui, b.x + 1 + peak, b.y, 1, b.h, HP_C);
  }
}

static void draw_value(hp_ui *ui, int x, int y, int w, int size, const char *num, const char *unit,
                       bool right) {
  int nw = size ? advance(ui, num) * size - size : tiny_w(num);
  int uw = unit ? 3 + (size ? text_w(ui, unit) : tiny_w(unit)) : 0;
  if (nw + uw > w) uw = 0;
  if (right) x += w - nw - uw;
  int mirror = ui->mirror;
  if (uw) x = together(ui, x, nw + uw, unit);
  number(ui, x, y, size, num, right ? nw : w);
  if (uw && size)
    text(ui, x + nw + 3, y + TH * (size - 1), type_of(1, HP_MUTED), unit, uw);
  else if (uw)
    text(ui, x + nw + 3, y, type_of(0, HP_MUTED), unit, uw);
  ui->mirror = (int16_t)mirror;
}

SHARED bool granted(int *room, int *more, int need, bool wide) {
  if (!wide || *more < 1 || need > *room) {
    *more = 0;
    return false;
  }
  *room -= need;
  --*more;
  return true;
}

static reading read_out(hp_ui *ui, const widget *w, const int32_t span[3], int kind, bool edit) {
  hp_rect r = w->r;
  const char *label = w->label;
  const hp_opt *o = w->o;
  reading out;
  char num[16];
  int dec = o->decimals;
  const char *unit = o->unit;
  bool history = o->history && o->history_len > 1;
  int graph_h = kind == KIND_FADER ? 7 : kind == KIND_SCALE ? 5 : 4;
  out.track = r;
  out.vertical = false;
  if (r.h < 5 || r.w < 3) return out;
  if (label && !*label) label = NULL;
  format_number(num, span[0], dec);
  int vw = text_w(ui, num), uw = unit ? 3 + text_w(ui, unit) : 0, lw = text_w(ui, label);
  int parts = tiny_w(num) <= r.w ? HP_PART_VALUE : 0;
  int cap = o->max_parts ? o->max_parts : 99;

  if (kind && cap >= 3 && r.h >= TH && r.h < TH + 2 + graph_h && r.w >= lw + vw + uw + 36) {
    int x = r.x + (label ? lw + 6 : 0);
    int bar_w = r.x + r.w - vw - uw - 6 - x;
    if (label) label_text(ui, r.x, r.y, label, lw, edit);
    out.track = rect(x, r.y + (kind == KIND_METER ? 1 : 0), bar_w, kind == KIND_METER ? 5 : TH);
    draw_bar(ui, out.track, false, kind, span, o);
    draw_value(ui, r.x, r.y, r.w, 1, num, unit, true);
    ui->parts = (uint8_t)(HP_PART_VALUE | HP_PART_GRAPHIC | HP_PART_LABEL);
    return out;
  }

  if ((kind == KIND_METER || kind == KIND_FADER) && r.h >= 44 && r.w < 40 && r.h > 2 * r.w &&
      cap >= 2) {
    int y = r.y, bottom = r.y + r.h;
    if (r.w >= 11 && cap >= 3) {
      if (label && lw <= r.w)
        label_text(ui, r.x, y, label, r.w, edit);
      else if (label)
        text(ui, r.x, y, type_of(0, HP_INK), label, r.w);
      y += ROW + 1;
      parts |= HP_PART_LABEL;
    }
    number(ui, r.x, bottom - TH, vw <= r.w ? 1 : 0, num, r.w);
    int bw = imin(r.w, kind == KIND_FADER ? 7 : 10);
    out.track = rect(r.x, y, bw, bottom - TH - 3 - y);
    out.vertical = true;
    draw_bar(ui, out.track, true, kind, span, o);
    ui->parts = (uint8_t)(parts | HP_PART_GRAPHIC);
    return out;
  }

  bool tiny = vw > r.w || r.h < TH;
  bool beside = label && !tiny && r.w >= lw + 6 + vw + uw;
  int spare = r.h - (r.h < TH ? 5 : TH), more = cap - 1;
  bool has_graph = kind && granted(&spare, &more, 2 + graph_h, r.w >= 16);
  bool has_label = granted(&spare, &more, beside || !label ? 0 : ROW, r.w >= 17);
  bool has_scale = kind && granted(&spare, &more, kind == KIND_SCALE ? 7 : 11, r.w >= 48);
  bool has_history = history && granted(&spare, &more, 13, r.w >= 16);
  int size = tiny ? 0 : 1;
  if (!tiny && (has_label || !label)) {
    for (int s = 2; s <= 8; s++) {
      int extra = (s - 1) * TH + (beside && label ? ROW : 0) + 2;
      if (extra > (has_history ? spare / 2 : spare)) break;
      if (advance(ui, num) * s - s + uw > r.w) break;
      size = s;
    }
  }
  if (size > 1) spare -= (size - 1) * TH + (beside && label ? ROW : 0) + 2;
  int thicker = has_graph && kind == KIND_METER ? imin(has_history ? spare / 3 : spare, 6) : 0;
  spare -= thicker;

  int y = r.y;
  if (has_label && label) {
    bool shared = beside && size == 1;
    label_text(ui, r.x, y, label, shared ? lw : r.w, edit);
    if (!shared) y += ROW;
  }
  bool right = has_label && beside && size == 1;
  draw_value(ui, r.x, y, r.w, size, num, unit, right);
  y += size ? TH * size : 5;
  if (size > 1) y += 2;
  if (has_graph) {
    y += 2;
    out.track = rect(r.x, y, r.w, graph_h + thicker);
    draw_bar(ui, out.track, false, kind, span, o);
    y += graph_h + thicker;
  }
  if (has_scale) {
    y += 1;
    if (kind != KIND_SCALE) {
      ticks(ui, r.x, y, r.w, 3);
      y += 4;
    } else {
      y += 1;
    }
    range_text(ui, r.x, y, r.w, span[1], span[2], dec);
    y += 5;
  }
  if (has_history) {
    y += 3;
    draw_history(ui, r.x, y, r.w, r.y + r.h - y, o->history, o->history_len, accent(o, HP_A));
  }
  if (has_graph) parts |= HP_PART_GRAPHIC;
  if (has_label) parts |= HP_PART_LABEL;
  if (has_scale) parts |= HP_PART_SCALE;
  if (has_history) parts |= HP_PART_HISTORY;
  ui->parts = (uint8_t)parts;
  return out;
}

bool hp_init(hp_ui *ui, const hp_panel *panel, void *mem, size_t mem_len, uint8_t *strip,
             size_t strip_len) {
  if (!ui || !panel || !mem || !strip || panel->w < 1 || panel->h < 1) return false;
  if (panel->format > 7 || !((HP_FORMATS) >> panel->format & 1u)) return false;
  if (!(HP_EPAPER) && panel->flags & HP_BISTABLE) return false;
  uint8_t *raw = (uint8_t *)ui;
  for (size_t i = 0; i < sizeof *ui; i++) raw[i] = 0;
  uint8_t *base = (uint8_t *)mem;
  size_t skew = (size_t)((4u - ((uintptr_t)base & 3u)) & 3u);
  if (mem_len < skew + 256) return false;
  if (strip_part(panel, (uint32_t)strip_len) < (uint32_t)row_bytes(panel->format, panel->w)) return false;
  base += skew;
  mem_len -= skew;
  size_t cap = mem_len / 136u;
  if (cap < 4) cap = 4;
  if (cap > 1000) cap = 1000;
  ui->panel = panel;
  ui->item_cap = (uint16_t)cap;
  ui->items = (hp_item *)(void *)base;
  ui->shown = (hp_shown *)(void *)(base + cap * sizeof(hp_item));
  size_t tables = cap * (sizeof(hp_item) + sizeof(hp_shown));
  ui->arena = base + tables;
  size_t arena = mem_len - tables;
  ui->arena_len = (uint32_t)(arena > 65535u ? 65535u : arena);
  ui->strip = strip;
  ui->strip_len = (uint32_t)strip_len;
  ui->focus_want = -1;
  ui->redraw = true;
  ui->wake = 0;
  return true;
}

bool hp_font(hp_ui *ui, const uint8_t *font, size_t len) {
  if (font && len > 6 && font[0] == 'B' && font[1] == 'F' && font[2] == 3) {
    unsigned n = font_count(font);
    if (n < GLYPHS || len < 8 + 2 * n || field_at(font, (int)n) != font + len) return false;
    ui->smooth = font;
    ui->soft = draw_smooth;
    ui->redraw = true;
    return true;
  }
  if (!font || len < 6 || font[0] != 'B' || font[1] != 'F' || font[2] != 1 || ui->font_n >= HP_MAX_FONTS)
    return false;
  size_t each = font[3] ? 37 : 9, total = font_count(font);
  for (int i = 0; i < ui->font_n; i++) total += font_count(ui->fonts[i]);
  if (len < 6 + font_count(font) * each || total + GLYPHS > 0x7FFF) return false;
  ui->fonts[ui->font_n++] = font;
  ui->wide = draw_wide;
  ui->redraw = true;
  return true;
}

bool hp_poll(hp_ui *ui, uint32_t now_ms) {
  ui->now = now_ms;
  if (!(HP_EPAPER) || !ui->refreshing) return true;
  const hp_panel *p = ui->panel;
  if (p->busy && p->busy(p->user)) return false;
  if (p->flags & HP_OLD_PLANE) paint(ui, ui->refresh_rect, HP_PLANE_OLD);
  ui->refreshing = false;
  return true;
}

void hp_begin(hp_ui *ui, uint32_t now_ms) {
  hp_poll(ui, now_ms);
  if (ui->button == BUTTON_DOWN && now_ms - ui->button_at >= LONG_PRESS_MS) {
    ui->button = BUTTON_HELD;
    hp_key(ui, HP_KEY_OK);
  }
  ui->recording = !ui->refreshing;
  if (ui->recording) {
    ui->item_n = 0;
    ui->cmd_n = 0;
    ui->bytes = 0;
  }
  ui->error = 0;
  ui->plot = rect(0, 0, 0, 0);
  ui->again = false;
  ui->pager_n = 0;
  ui->depth = 0;
  ui->press = ui->t_press;
  ui->release = ui->t_release;
  ui->t_press = ui->t_release = false;
  if (ui->nav && ui->focus_total > 0) {
    int want = (ui->focus_idx + ui->nav) % ui->focus_total;
    ui->focus_want = (int16_t)(want < 0 ? want + ui->focus_total : want);
  }
  ui->nav = 0;
  ui->focus_n = 0;
  ui->focus_seen = false;
  const hp_panel *p = ui->panel;
  int z = zoom_of(p), w = p->w / z, h = p->h / z, least = imin(w, h);
  int pad = least < 80 ? 0 : least < 200 ? 4 : 10;
  int left = imax(pad - 4, 0);
  push(ui, rect(ui->order ? pad : left, pad, w - pad - left, h - 2 * pad), BOX_ONE, 1, 2166136261u);
}

SHARED bool changed(const hp_ui *ui, int i) {
  if (i >= ui->item_n || i >= ui->shown_n) return true;
  return ui->items[i].hash != ui->shown[i].hash;
}

static hp_rect change_rect(const hp_ui *ui, int i) {
  hp_rect r = {0, 0, 0, 0};
  if (i < ui->item_n) r = ui->items[i].r;
  if (i < ui->shown_n) r = join(r, ui->shown[i].r);
  return r;
}

static void remember(hp_ui *ui) {
  for (int i = 0; i < ui->item_n; i++) {
    ui->shown[i].hash = ui->items[i].hash;
    ui->shown[i].r = ui->items[i].r;
  }
  ui->shown_n = ui->item_n;
  ui->redraw = false;
}

SHARED uint32_t until(uint32_t now, uint32_t since, uint32_t wait) {
  uint32_t gone = now - since;
  return gone >= wait ? 0 : wait - gone;
}

static uint32_t cleaning_in(const hp_ui *ui) {
  const hp_panel *p = ui->panel;
  uint32_t due = HP_NEVER;
  if (p->full_every_ms && ui->partials) due = until(ui->now, ui->last_full, p->full_every_ms);
  if (p->renew_ms && ui->lit) {
    uint32_t renew = until(ui->now, ui->last_refresh, p->renew_ms);
    if (renew < due) due = renew;
  }
  return due;
}

static int show(hp_ui *ui) {
  const hp_panel *p = ui->panel;
  bool holds = HP_EPAPER && p->flags & HP_BISTABLE;
  hp_rect all = {0, 0, 0, 0}, whole = rect(0, 0, p->w, p->h);
  uint32_t wait = HP_NEVER, settle = 2166136261u;
  int32_t area = 0;
  int n = imax(ui->item_n, ui->shown_n);
  for (int i = 0; holds && i < ui->item_n; i++)
    if (ui->items[i].motion == HP_SETTLE) settle = hash_word(settle, ui->items[i].hash);
  if (settle != ui->settle_sig) {
    ui->settle_sig = settle;
    ui->settle_since = ui->now;
  }
  for (int i = 0; i < n; i++) {
    if (!changed(ui, i)) continue;
    hp_rect r = change_rect(ui, i);
    area += (int32_t)r.w * r.h;
    all = join(all, r);
    int motion = holds && i < ui->item_n ? ui->items[i].motion : HP_STATIC;
    uint32_t due = 0;
    if (motion == HP_LIVE) due = until(ui->now, ui->last_refresh, p->live_every_ms);
    if (motion == HP_SETTLE) due = until(ui->now, ui->settle_since, p->settle_ms);
    if (due < wait) wait = due;
  }
  if (!holds) {
    if (!ui->redraw && empty(all)) return HP_IDLE;
    if (ui->redraw || area >= (int32_t)all.w * all.h / 4 * 3) {
      paint_new(ui, ui->redraw ? whole : physical(ui, all));
    } else {
      for (int i = 0; i < n; i++)
        if (changed(ui, i)) paint_new(ui, physical(ui, change_rect(ui, i)));
    }
    remember(ui);
    return HP_DREW;
  }
  uint32_t cleaning = cleaning_in(ui), rest = ui->lit ? until(ui->now, ui->last_refresh, p->rest_ms) : 0;
  bool clean = ui->redraw || !cleaning;
  if (rest) {
    if (clean || wait < rest) wait = rest;
    if (cleaning < rest) cleaning = rest;
    clean = false;
  }
  if (!clean && wait) {
    ui->wake = wait < cleaning ? wait : cleaning;
    return wait == HP_NEVER ? HP_IDLE : HP_WAITING;
  }
  if (p->flags & HP_FULL_ONLY || (p->partial_limit && ui->partials >= p->partial_limit)) clean = true;
  ui->refresh_rect = clean ? whole : physical(ui, all);
  paint_new(ui, ui->refresh_rect);
  if (p->refresh) p->refresh(p->user, &ui->refresh_rect, clean ? HP_REFRESH_FULL : HP_REFRESH_PARTIAL);
  ui->last_refresh = ui->now;
  ui->lit = true;
  if (clean) {
    ui->last_full = ui->now;
    ui->partials = 0;
  } else {
    ui->partials++;
  }
  ui->refresh_full = clean;
  ui->refreshing = true;
  remember(ui);
  hp_poll(ui, ui->now);
  ui->wake = ui->refreshing ? 0 : cleaning_in(ui);
  return HP_DREW;
}

int hp_end(hp_ui *ui) {
  if (ui->depth != 1) fail(ui, HP_ERR_LAYOUT);
  ui->ok = ui->back = false;
  ui->typed_n = 0;
  ui->press = false;
  if (ui->release) ui->active_id = 0;
  ui->release = false;
  if (!ui->edit) ui->adjust = 0;
  ui->focus_total = ui->focus_n;
  if (!ui->focus_seen && ui->focus_n > 0) {
    ui->focus_want = (int16_t)imin(ui->focus_idx, ui->focus_n - 1);
    ui->edit = 0;
    ui->again = ui->again || ui->focus_on;
  }
  ui->wake = HP_NEVER;
  int result;
  if (ui->error) {
    ui->redraw = true;
    result = ui->error;
  } else if (ui->refreshing) {
    ui->wake = 0;
    result = HP_REFRESHING;
  } else if (ui->again) {
    ui->wake = 0;
    result = HP_WAITING;
  } else {
    result = show(ui);
  }
  if (ui->button == BUTTON_DOWN) {
    uint32_t due = until(ui->now, ui->button_at, LONG_PRESS_MS);
    if (due < ui->wake) ui->wake = due;
  }
  return result;
}

uint32_t hp_wake_ms(const hp_ui *ui) { return ui->wake; }
void hp_invalidate(hp_ui *ui) { ui->redraw = true; }
int hp_parts(const hp_ui *ui) { return ui->parts; }

size_t hp_ui_size(void) { return sizeof(hp_ui); }

int hp_risks(const hp_panel *p) {
  if (!(p->flags & HP_BISTABLE)) return 0;
  bool whole = p->flags & HP_FULL_ONLY, three = p->format == HP_FMT_BWR, slow = whole || three || by_code(p->format);
  int risks = 0;
  if (slow && p->rest_ms < REST_MS) risks |= HP_RISK_REST;
  if (!p->renew_ms || p->renew_ms > RENEW_MS) risks |= HP_RISK_RENEW;
  if (!whole && (three || (!p->partial_limit && !p->full_every_ms))) risks |= HP_RISK_PARTIAL;
  return risks;
}

size_t hp_used(const hp_ui *ui) {
  return (size_t)ui->item_n * (sizeof(hp_item) + sizeof(hp_shown)) +
         (size_t)ui->cmd_n * sizeof(hp_cmd) + ui->bytes;
}

SHARED void move_by(hp_ui *ui, int n) {
  if (!ui->focus_on) {
    ui->focus_on = true;
    return;
  }
  if (ui->edit)
    ui->adjust = (int16_t)clamp32(ui->adjust + n, -1000, 1000);
  else
    ui->nav = (int16_t)clamp32(ui->nav + n, -1000, 1000);
}

void hp_key(hp_ui *ui, int key) {
  if (key == HP_KEY_NEXT) move_by(ui, 1);
  if (key == HP_KEY_PREV) move_by(ui, -1);
  if (key == HP_KEY_OK) {
    if (ui->focus_on) ui->ok = true;
    ui->focus_on = true;
  }
  if (key == HP_KEY_BACK) {
    if (ui->edit)
      ui->back = true;
    else
      ui->focus_on = false;
  }
}

void hp_turn(hp_ui *ui, int steps) {
  if (steps) move_by(ui, steps);
}

void hp_button(hp_ui *ui, bool down, uint32_t now_ms) {
  ui->one_button = true;
  if (down && ui->button == BUTTON_UP) {
    ui->button = BUTTON_DOWN;
    ui->button_at = now_ms;
  } else if (!down && ui->button != BUTTON_UP) {
    bool held = ui->button == BUTTON_HELD;
    ui->button = BUTTON_UP;
    if (!held) hp_key(ui, now_ms - ui->button_at >= LONG_PRESS_MS ? HP_KEY_OK : HP_KEY_NEXT);
  }
}

void hp_type(hp_ui *ui, int character) {
  if (ui->typed_n < HP_MAX_TYPED && character > 0 && character < 127) ui->typed[ui->typed_n++] = (char)character;
}

void hp_touch(hp_ui *ui, int x, int y, bool down) {
  int z = zoom_of(ui->panel);
  if (down || ui->t_down) {
    ui->touch_x = ui->tx = (int16_t)(x / z);
    ui->ty = (int16_t)(y / z);
  }
  if (down && !ui->t_down) {
    ui->t_press = true;
    ui->focus_on = false;
  }
  if (!down && ui->t_down) ui->t_release = true;
  ui->t_down = down;
}

void hp_pick(hp_ui *ui, uint32_t id) {
  ui->focus_id = id;
  ui->focus_want = -1;
  ui->focus_on = true;
  ui->edit = 0;
  ui->nav = ui->adjust = 0;
}

static bool drawn_only(uint32_t c) { return c >= 0xE000 && c < 0xF900; }

static size_t speak(char *out, size_t size, size_t n, const char *between, const char *s) {
  bool first = n > 0;
  while (s && *s) {
    const char *from = s;
    if (drawn_only(next_code(&s)) || (first && *from == ' ')) continue;
    size_t gap = first ? (size_t)length_of(between) : 0, len = (size_t)(s - from);
    if (n + gap + len + 1 > size) break;
    for (size_t i = 0; i < gap; i++) out[n++] = between[i];
    for (size_t i = 0; i < len; i++) out[n++] = from[i];
    first = false;
  }
  out[n] = 0;
  return n;
}

size_t hp_say(const hp_about *a, char *out, size_t size) {
  char num[16];
  int kind = a->kind;
  bool two = kind == HP_IS_PAIR || kind == HP_IS_TILT, counts = two || kind == HP_IS_READING || kind == HP_IS_SLIDER;
  if (!size) return 0;
  size_t n = speak(out, size, 0, "", a->label);
  if (!a->text ? counts : kind == HP_IS_GRID && a->value) {
    format_number(num, a->value, kind == HP_IS_GRID ? 0 : a->decimals);
    n = speak(out, size, n, ", ", num);
  }
  if (two) {
    format_number(num, a->second, a->decimals);
    n = speak(out, size, n, ", ", num);
  }
  n = speak(out, size, n, ", ", a->text);
  return counts || kind == HP_IS_FIELD ? speak(out, size, n, counts ? " " : ", ", a->unit) : n;
}

static bool counted(uint32_t c) { return c >= '0' && c <= '9'; }

static bool leftward(uint32_t c) {
  if (c < 128) return counted(c) || ((c | 32) >= 'a' && (c | 32) <= 'z');
  return c != 0xB0 && !rightward(c) && !drawn_only(c) && (c < 0x2000 || c >= 0x2E80);
}

static bool one_of(uint32_t c, const char *set) {
  while (*set && (uint8_t)*set != c) set++;
  return *set != 0;
}

static bool money(uint32_t c) { return c == '$' || (c >= 0x20A0 && c < 0x20D0); }

static int left_run(const hp_ui *ui, const char *s, int n, uint32_t before) {
  const char *p = s, *look = s;
  uint32_t c = next_code(&look);
  int run = 0;
  bool sign = (money(c) || (!rightward(before) && one_of(c, "-+/."))) && counted(next_code(&look));
  if (!sign && !leftward(c)) return 0;
  look = s;
  for (int k = 0; k < n; before = c) {
    k += next_glyph(ui, &p) < GLYPHS ? 1 : 2;
    c = next_code(&look);
    if (rightward(c)) break;
    if (leftward(c) || (counted(before) && (money(c) || c == 0xB0 || one_of(c, "%+")))) run = k;
  }
  return run;
}

static void order_right(void *at, uint8_t *out, const char *s, int n) {
  hp_ui *ui = at;
  hp_cmd *cmd = &((hp_cmd *)(void *)ui->arena)[ui->cmd_n - 1];
  const char *end = s, *look = s;
  bool any = false;
  int size = cmd->a, w = -imax(size, 1);
  for (int i = 0; i < n;) {
    any |= rightward(next_code(&look));
    int g = next_glyph(ui, &end);
    i += g < GLYPHS ? 1 : 2;
    w += size ? advance_of(g) * size : 4;
  }
  if (ui->mirror) cmd->x = (int16_t)(ui->mirror - cmd->x - w);
  for (uint32_t before = 0; n > 0;) {
    int run = any ? left_run(ui, s, n, before) : n;
    before = 0;
    if (run) {
      for (int i = n - run; i < n;) i += put_glyph(out + i, next_glyph(ui, &s));
      n -= run;
      continue;
    }
    look = s;
    before = next_code(&look);
    int g = next_glyph(ui, &s);
    if (one_of(before, "([{<"))
      g += before == '(' ? 1 : 2;
    else if (one_of(before, ")]}>"))
      g -= before == ')' ? 1 : 2;
    n -= g < GLYPHS ? 1 : 2;
    put_glyph(out + n, g);
  }
}

void hp_rtl(hp_ui *ui, bool on) {
  if (on == (ui->order != NULL)) return;
  ui->order = on ? order_right : NULL;
  ui->redraw = true;
}

SHARED void set_parts(hp_ui *ui, int level, int first, int second, int third) {
  ui->parts = (uint8_t)((level >= 1 ? first : 0) | (level >= 2 ? second : 0) | (level >= 3 ? third : 0));
}

SHARED void on_off(hp_ui *ui, int right, int y, bool on) {
  text(ui, right - (on ? 11 : 17), y, type_of(1, on ? HP_B : HP_MUTED), on_name(on), 17);
}

static void split(hp_ui *ui, int kind, int n, const int16_t *weights) {
  hp_rect r = take(ui);
  uint32_t id = make_id(ui, NULL);
  hp_box *b = push(ui, r, kind, n, id);
  if (!b) return;
  if (weights && n > HP_MAX_WEIGHTS) {
    fail(ui, HP_ERR_LAYOUT);
    weights = NULL;
  }
  int fixed = 0;
  b->weighted = weights != NULL;
  for (int i = 0; i < b->n; i++) {
    int weight = weights ? weights[i] : 1;
    if (weight > 1000) weight = 1000;
    if (weights) b->weights[i] = (int16_t)weight;
    if (weight > 0)
      b->sum += weight;
    else
      fixed -= weight;
  }
  int size = kind == BOX_ROWS ? r.h : r.w;
  b->room = (int16_t)imax(size - fixed - (b->n - 1) * b->gap, 0);
}

void hp_rows(hp_ui *ui, int n, const int16_t *weights) { split(ui, BOX_ROWS, n, weights); }
void hp_cols(hp_ui *ui, int n, const int16_t *weights) { split(ui, BOX_COLS, n, weights); }

void hp_auto(hp_ui *ui, int n, int min_w, int min_h) {
  hp_rect r = take(ui);
  uint32_t id = make_id(ui, NULL);
  hp_box *b = push(ui, r, BOX_AUTO, n, id);
  if (!b) return;
  n = b->n;
  int pager = ui->pager_n;
  int g = b->gap, W = r.w + g, H = r.h + g;
  int32_t best = -1;
  min_w = imax(min_w, 1);
  min_h = imax(min_h, 1);
  b->cols = 1;
  b->fixed = (int16_t)imax(n, 1);
  for (int cols = 1; cols <= n; cols++) {
    int rows = (n + cols - 1) / cols;
    int w = W / cols - g, h = H / rows - g;
    if (w < min_w || h < min_h) continue;
    int32_t score = (int32_t)w * min_h, other = (int32_t)h * min_w;
    if (other < score) score = other;
    if (score > best) {
      best = score;
      b->cols = (uint8_t)cols;
      b->fixed = (int16_t)rows;
    }
  }
  if (best >= 0 || n < 2 || empty(r)) return;
  if (pager >= HP_MAX_PAGERS) {
    fail(ui, HP_ERR_LAYOUT);
    return;
  }
  ui->pager_n++;
  int cols = imin(imax(W / (min_w + g), 1), n);
  int rows = imax((H - 4) / (min_h + g), 1);
  int cap = imin(cols * rows, 255);
  int pages = (n + cap - 1) / cap;
  b->cols = (uint8_t)cols;
  b->fixed = (int16_t)rows;
  b->cap = (uint8_t)cap;
  b->pager = (uint8_t)pager;
  if (ui->pages[pager] >= pages) ui->pages[pager] = (uint8_t)(pages - 1);
  if (r.h <= 12) return;
  b->r.h = (int16_t)(r.h - 4);
  open_item(ui, rect(r.x, r.y + r.h - 2, r.w, 2), HP_STATIC);
  face(ui, r);
  for (int i = 0; i < pages; i++) {
    int x = r.x + imin(i * W / pages, r.w - 1);
    fill(ui, x, r.y + r.h - 2, imax(W / pages - g, 1), i == ui->pages[pager] ? 2 : 1, HP_INK);
  }
  close_item(ui);
}

void hp_group(hp_ui *ui, const char *title) {
  hp_rect r = take(ui);
  uint32_t id = make_id(ui, title);
  if (r.w >= 60 && r.h >= 30) {
    open_item(ui, r, HP_STATIC);
    face(ui, r);
    int tw = imin(text_w(ui, title), r.w - 12);
    box(ui, r.x, r.y + 3, r.w, r.h - 3, edge_of(NO_INK, HP_MUTED, 5));
    if (tw > 0) {
      fill(ui, r.x + 4, r.y, tw + 4, TH, HP_PAPER);
      words(ui, r.x + 6, r.y, title, tw);
    }
    close_item(ui);
    r = rect(r.x + 6, r.y + 11, r.w - 12, r.h - 16);
  }
  if (title) tell_text(ui, id, r, title, NULL);
  push(ui, r, BOX_ONE, 1, id);
}

void hp_done(hp_ui *ui) {
  if (ui->depth > 1)
    ui->depth--;
  else
    fail(ui, HP_ERR_LAYOUT);
}

void hp_skip(hp_ui *ui) { take(ui); }
hp_rect hp_peek(const hp_ui *ui) { return cell(ui, &ui->stack[ui->depth - 1]); }

void hp_title(hp_ui *ui, const char *s, const hp_opt *o) {
  widget w = open(ui, s, false, o, HP_STATIC);
  o = w.o;
  int size = largest(advance(ui, s) - 1, w.r.w, w.r.h, 4);
  if (w.r.h >= TH) {
    text(ui, w.r.x, w.r.y, type_of(size, accent(o, HP_INK)), s, w.r.w);
    ui->parts = HP_PART_LABEL;
  }
  finish_plain(ui, &w, HP_IS_TEXT);
}

static bool clings(const char *s) {
  static const uint16_t marks[] = {0x3001, 0x3002, 0x300D, 0x300F, 0x3011, 0x30FC,
                                   0xFF01, 0xFF09, 0xFF0C, 0xFF1A, 0xFF1B, 0xFF1F};
  uint32_t c = next_code(&s);
  for (unsigned i = 0; i < sizeof marks / sizeof *marks; i++)
    if (marks[i] == c) return true;
  return false;
}

static int coded(const hp_ui *ui, const char *from, const char *to) {
  int n = 0;
  while (from < to) n += next_glyph(ui, &from) < GLYPHS ? 1 : 2;
  return n;
}

static void wrap(hp_ui *ui, hp_rect r, const char *s, int ink) {
  int y = r.y;
  while (s && *s && y + TH <= r.y + r.h) {
    const char *p = s, *cut = NULL;
    int used = 0;
    bool wide = false;
    while (*p && *p != '\n') {
      const char *before = p;
      int g = next_glyph(ui, &p);
      if (before > s && (*before == ' ' || ((wide || g >= GLYPHS) && !clings(before)))) cut = before;
      wide = g >= GLYPHS;
      used += advance_of(g);
      if (used - 1 <= r.w) continue;
      p = cut ? cut : before;
      break;
    }
    if (p == s) break;
    glyphs(ui, r.x, y, type_of(1, ink), s, coded(ui, s, p));
    s = p;
    while (*s == ' ') s++;
    if (*s == '\n') s++;
    y += ROW;
    ui->parts |= HP_PART_LABEL;
  }
}

void hp_label(hp_ui *ui, const char *s, const hp_opt *o) {
  widget w = open(ui, s, false, o, HP_STATIC);
  wrap(ui, w.r, s, accent(w.o, HP_INK));
  finish_plain(ui, &w, HP_IS_TEXT);
}

void hp_notice(hp_ui *ui, const char *icon, const char *s, const hp_opt *o) {
  widget w = open(ui, s, false, o, HP_STATIC);
  hp_rect r = w.r;
  int ink = accent(w.o, HP_C), wide = advance(ui, icon);
  if (r.w >= 11 && r.h >= TH + 6) {
    int size = r.h >= 2 * TH + 6 && r.w >= 2 * wide + 60 ? 2 : 1;
    bool shown = wide > 0 && r.w >= size * wide + 30;
    box(ui, r.x, r.y, r.w, r.h, edge_of(HP_GROUND, HP_MUTED, 6));
    box(ui, r.x, r.y, 3, r.h, edge_of(ink, 0, 3));
    int x = r.x + 7;
    if (shown) {
      text(ui, x, r.y + 3, type_of(size, ink), icon, size * wide);
      x += size * wide + 3;
      ui->parts = HP_PART_GRAPHIC;
    }
    wrap(ui, rect(x, r.y + 3, r.x + r.w - 3 - x, r.h - 6), s, HP_INK);
  }
  finish_plain(ui, &w, HP_IS_TEXT);
}

static void figure(hp_ui *ui, const char *label, const char *main, const char *tail, int ink, const hp_opt *o, int motion) {
  widget w = open(ui, label, false, o, motion);
  hp_rect r = w.r;
  if (label && !*label) label = NULL;
  int mw = text_w(ui, main), tw = tail ? 4 + text_w(ui, tail) : 0, lw = text_w(ui, label), parts = 0;
  bool tailed = tail && r.w >= mw + tw, beside = label && r.w >= lw + 6 + mw + tw;
  bool named = label && capped(w.o, 2) == 2 && r.w >= imax(mw, 17) && (beside || r.h >= ROW + TH);
  if (r.h >= TH && r.w >= mw) {
    int size = largest(mw, r.w - tw, r.h - (named ? ROW + 1 : 0), 8);
    int y = r.y, x = r.x, big = (mw + 1) * size - size;
    if (named) label_text(ui, x, y, label, beside && size == 1 ? lw : r.w, false);
    if (named && beside && size == 1)
      x += r.w - big - (tailed ? tw : 0);
    else if (named)
      y += ROW + (size > 1);
    int mirror = ui->mirror;
    if (tailed) x = together(ui, x, big + tw, tail);
    text(ui, x, y, type_of(size, accent(w.o, HP_INK)), main, big);
    if (tailed) text(ui, x + big + 4, y + TH * (size - 1), type_of(1, ink), tail, tw);
    ui->mirror = (int16_t)mirror;
    parts = HP_PART_VALUE | (named ? HP_PART_LABEL : 0) | (tailed ? HP_PART_SCALE : 0);
  } else if (r.h >= 5 && tiny_w(main) <= r.w) {
    text(ui, r.x, r.y, type_of(0, accent(w.o, HP_INK)), main, r.w);
    parts = HP_PART_VALUE;
  }
  ui->parts = (uint8_t)parts;
  w.tail = tail;
  finish(ui, &w, HP_IS_READING, main, 0, 0, 0);
}

void hp_time(hp_ui *ui, const char *label, int32_t seconds, const hp_opt *o) {
  char out[16];
  uint32_t left = seconds < 0 ? 0u - (uint32_t)seconds : (uint32_t)seconds, hours = left / 3600u;
  int n = 0;
  if (seconds < 0) out[n++] = '-';
  if (hours) {
    format_number(out + n, (int32_t)hours, 0);
    while (out[n]) n++;
    out[n++] = ':';
  }
  uint32_t two[2] = {left / 60u % 60u, left % 60u};
  for (int i = 0; i < 2; i++) {
    out[n++] = (char)('0' + two[i] / 10u);
    out[n++] = (char)('0' + two[i] % 10u);
    if (!i) out[n++] = ':';
  }
  out[n] = 0;
  figure(ui, label, out, o ? o->unit : NULL, HP_MUTED, o, HP_LIVE);
}

void hp_change(hp_ui *ui, const char *label, int32_t v, int32_t before, const hp_opt *o) {
  char now[16], by[18];
  int decimals = o ? o->decimals : 0;
  int32_t d = (int32_t)((uint32_t)v - (uint32_t)before);
  format_number(now, v, decimals);
  by[0] = '+';
  format_number(by + (d > 0), d, decimals);
  figure(ui, label, now, by, d > 0 ? HP_B : d < 0 ? HP_C : HP_MUTED, o, HP_STATIC);
}

void hp_count(hp_ui *ui, const char *label, int32_t v, int32_t of, const hp_opt *o) {
  char now[16], all[18] = "/";
  format_number(now, v, 0);
  format_number(all + 1, of, 0);
  figure(ui, label, now, all, HP_MUTED, o, HP_STATIC);
}

void hp_table(hp_ui *ui, const char *const *names, const char *const *values, int n, const hp_opt *o) {
  widget w = open(ui, names && n > 0 ? names[0] : NULL, false, o, HP_STATIC);
  hp_rect r = w.r;
  int rows = n > 0 ? imin(n, (r.h + 2) / ROW) : 0, pitch = rows ? (int)clamp32((r.h + 2) / rows, ROW, 14) : 0;
  for (int i = 0; names && values && i < rows; i++) {
    int y = r.y + i * pitch, vw = text_w(ui, values[i]);
    if (vw > r.w) continue;
    text(ui, r.x + r.w - vw, y, type_of(1, accent(w.o, HP_INK)), values[i], vw);
    ui->parts |= HP_PART_VALUE;
    if (r.w - vw - 6 >= 17) {
      label_text(ui, r.x, y, names[i], r.w - vw - 6, false);
      ui->parts |= HP_PART_LABEL;
    }
    if (pitch >= 12 && i + 1 < rows) hair(ui, r.x, y + pitch - 3, r.w, 1);
  }
  for (int i = 0; names && values && i < rows; i++) tell_text(ui, w.id + (uint32_t)i, w.area, names[i], values[i]);
  close_item(ui);
}

void hp_log(hp_ui *ui, const char *const *lines, int n, const hp_opt *o) {
  widget w = open(ui, NULL, false, o, HP_LIVE);
  hp_rect r = w.r;
  int rows = lines ? (int)clamp32((r.h + 2) / ROW, 0, imax(n, 0)) : 0;
  for (int i = 0; i < rows && r.w >= 17; i++) {
    text(ui, r.x, r.y + i * ROW, type_of(1, i == rows - 1 ? accent(w.o, HP_INK) : HP_MUTED), lines[n - rows + i], r.w);
    ui->parts = HP_PART_LABEL;
  }
  for (int i = 0; i < rows; i++) tell_text(ui, w.id + (uint32_t)i, w.area, lines[n - rows + i], NULL);
  close_item(ui);
}

void hp_value(hp_ui *ui, const char *label, int32_t v, const hp_opt *o) {
  widget w = open(ui, label, false, o, HP_STATIC);
  o = w.o;
  const int32_t span[3] = {v, 0, 0};
  read_out(ui, &w, span, KIND_VALUE, false);
  finish(ui, &w, HP_IS_READING, NULL, v, 0, 0);
}

void hp_meter(hp_ui *ui, const char *label, int32_t v, int32_t lo, int32_t hi, const hp_opt *o) {
  widget w = open(ui, label, false, o, HP_LIVE);
  o = w.o;
  const int32_t span[3] = {v, lo, hi};
  read_out(ui, &w, span, KIND_METER, false);
  finish(ui, &w, HP_IS_READING, NULL, v, lo, hi);
}

void hp_scale(hp_ui *ui, const char *label, int32_t v, int32_t lo, int32_t hi, const hp_opt *o) {
  widget w = open(ui, label, false, o, HP_LIVE);
  o = w.o;
  const int32_t span[3] = {v, lo, hi};
  read_out(ui, &w, span, KIND_SCALE, false);
  finish(ui, &w, HP_IS_READING, NULL, v, lo, hi);
}

void hp_spark(hp_ui *ui, const char *label, const int32_t *data, int n, const hp_opt *o) {
  widget w = open(ui, label, false, o, HP_LIVE);
  o = w.o;
  hp_rect r = w.r;
  if (r.w >= 8 && r.h >= 7 && data && n > 0) {
    char num[16];
    const char *unit = o->unit;
    format_number(num, data[n - 1], o->decimals);
    int vw = text_w(ui, num) + (unit ? 3 + text_w(ui, unit) : 0), lw = text_w(ui, label);
    bool beside = label && r.w >= lw + 6 + vw;
    int level = 1, head = 0;
    if (r.h >= 7 + ROW + 1 && r.w >= vw) level = 2;
    if (level == 2 && label && r.w >= 17 && (beside || r.h >= 7 + 2 * ROW + 1)) level = 3;
    level = capped(o, level);
    if (level == 2) draw_value(ui, r.x, r.y, r.w, 1, num, unit, false);
    if (level == 3) {
      label_text(ui, r.x, r.y, label, beside ? lw : r.w, false);
      draw_value(ui, r.x, r.y + (beside ? 0 : ROW), r.w, 1, num, unit, beside);
    }
    if (level >= 2) head = level == 3 && !beside ? 2 * ROW + 1 : ROW + 1;
    draw_history(ui, r.x, r.y + head, r.w, r.h - head, data, n, accent(o, HP_A));
    set_parts(ui, level, HP_PART_GRAPHIC, HP_PART_VALUE, HP_PART_LABEL);
  }
  finish(ui, &w, data && n > 0 ? HP_IS_READING : HP_IS_GRAPH, NULL, data && n > 0 ? data[n - 1] : 0, 0, 0);
}

void hp_bars(hp_ui *ui, const char *label, const int32_t *data, int n, int32_t lo, int32_t hi, const hp_opt *o) {
  widget w = open(ui, label, false, o, HP_LIVE);
  hp_rect r = w.r;
  if (data && n > 0 && r.w >= 8 && r.h >= 7) {
    bool named = label && capped(w.o, r.h >= 7 + ROW + 1 && r.w >= 17 ? 2 : 1) == 2;
    if (named) {
      r = titled(ui, r, label);
    }
    int count = imin(n, r.w);
    uint8_t *out = emit(ui, OP_BARS, op_bars, look(accent(w.o, HP_A), 0, 0), r.x, r.y, r.w, r.h, count);
    for (int i = 0; out && i < count; i++) out[i] = (uint8_t)scale_to(data[n - count + i], lo, hi, 255);
    set_parts(ui, named ? 2 : 1, HP_PART_GRAPHIC, HP_PART_LABEL, 0);
  }
  finish_plain(ui, &w, HP_IS_GRAPH);
}

void hp_gauge(hp_ui *ui, const char *label, int32_t v, int32_t lo, int32_t hi, const hp_opt *o) {
  widget w = open(ui, label, false, o, HP_LIVE);
  o = w.o;
  hp_rect r = w.r;
  char num[16];
  format_number(num, v, o->decimals);
  int vw = text_w(ui, num), need = imax(24, tiny_w(num) + 12), parts = 0;
  bool round = capped(o, 2) == 2 && imin(r.w, r.h) >= need;
  bool named = round && label && capped(o, 3) == 3 && imin(r.w, r.h - ROW - 1) >= need;
  if (named) {
    r = titled(ui, r, label);
  }
  if (round) {
    int radius = (imin(r.w, r.h + r.h / 8) - 1) / 2, thick = (int)clamp32(radius / 5, 2, 12);
    int cx = r.x + radius, cy = r.y + radius, inner = 2 * (radius - thick) - 4;
    int sweep = scale_to(v, lo, hi, 192);
    arc(ui, cx, cy, radius, 192, thick, HP_GROUND);
    arc(ui, cx, cy, radius, 192, 1, HP_MUTED);
    if (sweep) arc(ui, cx, cy, radius, sweep, thick, accent(o, HP_A));
    int size = vw > inner ? 0 : largest(vw + 1, inner, radius, 8);
    int wide = size ? (vw + 1) * size - size : tiny_w(num), high = size ? TH * size : 5;
    number(ui, cx - wide / 2, cy - high / 2, size, num, wide);
    if (o->unit && size && text_w(ui, o->unit) <= inner / 2 && cy + high / 2 + 3 + TH <= r.y + r.h)
      text(ui, cx - text_w(ui, o->unit) / 2, cy + high / 2 + 3, type_of(1, HP_MUTED), o->unit, inner);
    parts = HP_PART_VALUE | HP_PART_GRAPHIC | (named ? HP_PART_LABEL : 0);
  } else if (r.h >= 5 && tiny_w(num) <= r.w) {
    plain_number(ui, r, num);
    parts = HP_PART_VALUE;
  }
  ui->parts = (uint8_t)parts;
  finish(ui, &w, HP_IS_READING, NULL, v, lo, hi);
}

void hp_keys(hp_ui *ui, const char *label, int low, int n, uint32_t down, const hp_opt *o) {
  static const uint8_t black[12] = {0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0};
  widget w = open(ui, label, false, o, HP_LIVE);
  hp_rect r = w.r;
  int white = 0, at = 0;
  n = (int)clamp32(n, 1, 32);
  low = imax(low, 0);
  for (int i = 0; i < n; i++) white += !black[(low + i) % 12];
  if (white && r.w >= white * 5 && r.h >= 12) {
    bool named = label && capped(w.o, r.h >= 12 + ROW + 1 ? 2 : 1) == 2;
    if (named) {
      r = titled(ui, r, label);
    }
    r = steady(ui, r);
    int h = imin(r.h, 48);
    for (int pass = 0; pass < 2; pass++) {
      at = 0;
      for (int i = 0; i < n; i++) {
        bool dark = black[(low + i) % 12], on = down >> i & 1u;
        int left = r.x + part_of(at, r.w, white), k = r.w / white;
        if (pass && dark) {
          int half = imax(k / 3, 1), from = imax(left - half - 1, r.x), to = imin(left + half, r.x + r.w);
          box(ui, from - (from > r.x), r.y, to - from + 1 + (from > r.x), h * 3 / 5, edge_of(on ? accent(w.o, HP_A) : HP_PAPER, HP_MUTED, 2));
        } else if (!pass && !dark) {
          int right = r.x + part_of(at + 1, r.w, white);
          box(ui, left, r.y, right - left - 1, h, edge_of(on ? accent(w.o, HP_A) : HP_INK, 0, 3));
        }
        at += !dark;
      }
    }
    set_parts(ui, named ? 2 : 1, HP_PART_GRAPHIC, HP_PART_LABEL, 0);
  }
  finish_plain(ui, &w, HP_IS_GRAPH);
}

void hp_lamp(hp_ui *ui, const char *label, bool on, const hp_opt *o) {
  widget w = open(ui, label, false, o, HP_STATIC);
  o = w.o;
  hp_rect r = w.r;
  if (r.w >= 7 && r.h >= 7) {
    int lw = text_w(ui, label), level = 1;
    if (label && r.w >= 11 + 11) level = 2;
    if (level == 2 && r.w >= 11 + lw + 6 + 17) level = 3;
    level = capped(o, level);
    box(ui, r.x, r.y, 7, 7, edge_of(on ? accent(o, HP_B) : HP_GROUND, HP_MUTED, 7));
    if (level >= 2) words(ui, r.x + 11, r.y, label, r.w - 11);
    if (level >= 3) on_off(ui, r.x + r.w, r.y, on);
    set_parts(ui, level, HP_PART_GRAPHIC, HP_PART_LABEL, HP_PART_VALUE);
  }
  finish(ui, &w, HP_IS_LAMP, on_name(on), on, 0, 1);
}

void hp_icon(hp_ui *ui, const char *icon, const char *label, const hp_opt *o) {
  widget w = open(ui, label ? label : icon, false, o, HP_STATIC);
  o = w.o;
  hp_rect r = w.r;
  int lw = text_w(ui, label), wide = imax(advance(ui, icon), 1);
  int size = imin(r.w / wide, r.h / TH);
  int below = imin(r.w / wide, (r.h - ROW - 1) / TH), beside = imin((r.w - lw - 4) / wide, r.h / TH);
  bool named = label && capped(o, 2) == 2 && imax(below, beside) > 0 && (beside > 0 || r.w >= 17);
  if (named) size = imax(below, beside);
  if (size > 1) size = imin(size & ~1, 16);
  if (size > 0) {
    text(ui, r.x, r.y, type_of(size, accent(o, HP_INK)), icon, r.w);
    if (named && beside >= below)
      words(ui, r.x + size * wide + 4, r.y + (size - 1) * TH / 2, label, lw);
    else if (named)
      words(ui, r.x, r.y + size * TH + 2, label, r.w);
    set_parts(ui, named ? 2 : 1, HP_PART_GRAPHIC, HP_PART_LABEL, 0);
  }
  w.label = label;
  finish_plain(ui, &w, HP_IS_PICTURE);
}

void hp_status(hp_ui *ui, const char *title, const char *const *items, int n, const hp_opt *o) {
  widget w = open(ui, title, false, o, HP_STATIC);
  o = w.o;
  hp_rect r = w.r;
  int size = imin(r.h / TH, 3), all = text_w(ui, title), shown = 0;
  if (n < 1) items = NULL;
  int count = items ? n : 0;
  for (int i = 0; i < n; i++) all += text_w(ui, items[i]) + 4;
  while (size > 1 && all * size > r.w) size--;
  int gap = 4 * size, right = r.x + r.w, keep = 0;
  while (size > 0 && n > 0) {
    int k = text_w(ui, items[--n]) * size;
    if (right - k - keep < r.x) break;
    keep = (imin(text_w(ui, title), 23) + 4) * size;
    text(ui, right - k, r.y, type_of(size, accent(o, HP_INK)), items[n], k);
    right -= k + gap;
    shown = HP_PART_VALUE;
  }
  int bytes, fit = size > 0 && (shown || !items) ? fitting(ui, title, size, right - r.x, &bytes) : 0;
  if (fit && (bytes > 2 || fit == text_w(ui, title) * size)) {
    text(ui, r.x, r.y, type_of(size, HP_INK), title, fit);
    shown |= HP_PART_LABEL;
  }
  ui->parts = (uint8_t)shown;
  tell(ui, &w, HP_IS_TEXT, NULL, 0, 0, 0);
  for (int i = 0; i < count; i++) tell_text(ui, w.id + 1u + (uint32_t)i, w.area, items[i], NULL);
  close_item(ui);
}

static int cursor(hp_ui *ui, widget *w, int n) {
  int at = -1;
  if (!w->focus || !ui->focus_on) return at;
  if (ui->edit) {
    ui->undo[1] += ui->adjust;
    if (ui->one_button && ui->undo[1] >= n) ui->edit = 0;
    ui->undo[1] = clamp32(ui->undo[1], 0, n - 1);
    if (ui->ok && ui->edit) at = (int)ui->undo[1];
  } else if (ui->ok) {
    ui->edit = 1;
    ui->undo[1] = 0;
  }
  if (ui->back) ui->edit = 0;
  ui->ok = ui->back = false;
  ui->adjust = 0;
  w->edit = ui->edit != 0;
  return at;
}

int hp_steps(hp_ui *ui, const char *label, uint32_t *bits, int n, int now, const hp_opt *o) {
  widget w = open(ui, label, true, o, HP_SETTLE);
  o = w.o;
  hp_rect r = w.r;
  int event = HP_NONE, at, lw = text_w(ui, label);
  n = (int)clamp32(n, 1, 32);
  int name_w = label ? imax(lw, 17) + 5 : 0;
  bool named = label && capped(o, 2) == 2 && r.w - name_w >= n * 5;
  int x = r.x + (named ? name_w : 0), room = r.x + r.w - x, h = imin(r.h, 24);
  at = cursor(ui, &w, n);
  if (named && room >= n * 2 && h >= 3 && r.h >= TH) label_text(ui, r.x, r.y + (h - TH) / 2, label, lw, w.edit);
  x = steady(ui, rect(x, r.y, room, h)).x;
  if (w.tap && room > 0 && ui->tx >= x) at = (int)clamp32((int32_t)(ui->tx - x) * n / room, 0, n - 1);
  if (at >= 0) {
    *bits ^= 1u << at;
    event = HP_COMMITTED;
  }
  if (room >= n * 2 && h >= 3) {
    for (int i = 0; i < n; i++) {
      int left = x + part_of(i, room, n), k = x + part_of(i + 1, room, n) - left - 1;
      bool on = *bits >> i & 1u;
      if (on)
        fill(ui, left, r.y, k, h, i == now ? HP_D : accent(o, HP_INK));
      else if (k >= 3)
        well(ui, left, r.y, k, h, 0);
      if (i == now) fill(ui, left + 1, r.y + h - 2, k - 2, 1, on ? HP_PAPER : HP_D);
      if (w.edit && i == ui->undo[1]) tint(ui, left + k / 2 - 1, r.y + h / 2 - 1, 3, 3, on ? HP_PAPER : HP_INK);
    }
    set_parts(ui, named ? 2 : 1, HP_PART_CONTROLS, HP_PART_LABEL, 0);
  }
  finish(ui, &w, HP_IS_GRID, w.edit ? on_name(*bits >> ui->undo[1] & 1u) : NULL, w.edit ? ui->undo[1] + 1 : 0, 0, n);
  return event;
}

int hp_press(hp_ui *ui, const char *label, const hp_opt *o) {
  widget w = open(ui, label, true, o, HP_SETTLE);
  o = w.o;
  int event = confirmed(ui, &w) ? HP_COMMITTED : HP_NONE;
  hp_rect r = w.r;
  if (r.w >= 11 && r.h >= TH) {
    bool down = w.hot && !ui->release, framed = capped(o, r.h >= 13 && r.w >= 17 ? 2 : 1) == 2;
    int h = framed ? imin(r.h, 24) : imin(r.h, ROW);
    int room = r.w - (framed ? 6 : 2), bytes, tw = fitting(ui, label, 1, room, &bytes);
    if (framed && !down)
      well(ui, r.x, r.y, r.w, h, 0);
    else
      box(ui, r.x, r.y, r.w, h, edge_of(HP_INK, 0, 0));
    text(ui, r.x + (r.w - tw) / 2, r.y + (h - TH) / 2, type_of(1, framed && !down ? HP_INK : HP_PAPER), label, room);
    ui->parts = (uint8_t)(HP_PART_LABEL | (framed ? HP_PART_GRAPHIC : 0));
  }
  finish_plain(ui, &w, HP_IS_BUTTON);
  return event;
}

int hp_switch(hp_ui *ui, const char *label, bool *on, const hp_opt *o) {
  widget w = open(ui, label, true, o, HP_STATIC);
  o = w.o;
  int event = HP_NONE;
  hp_rect r = w.r;
  if (confirmed(ui, &w)) {
    *on = !*on;
    event = HP_COMMITTED;
  }
  if (r.w >= 15 && r.h >= 7) {
    int lw = text_w(ui, label), level = 1;
    if (label && r.w >= 15 + 6 + 11) level = 2;
    if (level == 2 && r.w >= lw + 6 + 17 + 4 + 15) level = 3;
    level = capped(o, level);
    int x = level == 1 ? r.x : r.x + r.w - 15;
    if (*on)
      box(ui, x, r.y, 15, 7, edge_of(accent(o, HP_B), 0, 0));
    else
      well(ui, x, r.y, 15, 7, 0);
    box(ui, x + (*on ? 8 : 2), r.y + (*on ? 1 : 2), *on ? 6 : 5, *on ? 5 : 3, edge_of(*on ? HP_PAPER : HP_INK, 0, 0));
    if (level >= 2) words(ui, r.x, r.y, label, r.w - 21 - (level == 3 ? 21 : 0));
    if (level >= 3) on_off(ui, x - 4, r.y, *on);
    set_parts(ui, level, HP_PART_CONTROLS, HP_PART_LABEL, HP_PART_VALUE);
  }
  finish(ui, &w, HP_IS_SWITCH, on_name(*on), *on, 0, 1);
  return event;
}

int hp_select(hp_ui *ui, const char *label, const char *const *names, int n, int32_t *index,
              const hp_opt *o) {
  widget w = open(ui, label, true, o, HP_SETTLE);
  o = w.o;
  hp_rect r = w.r;
  int event = edit_value(ui, &w, index, NULL, 0, n - 1, 1);
  if (n > 0) *index = clamp32(*index, 0, n - 1);
  int total = 0, widest = 0, lw = text_w(ui, label), level = 0, how = 0;
  for (int i = 0; i < n; i++) {
    int k = text_w(ui, names[i]);
    total += k + 8;
    widest = imax(widest, k);
  }
  int head = label ? ROW + 1 : 0;
  if (n > 0 && r.h >= TH && r.w >= 5) level = 1;
  if (level && label && (r.w >= lw + 6 + widest || (r.h >= ROW + TH && r.w >= 17))) level = 2;
  if (level && r.h >= ROW && r.w >= (label ? lw + 6 : 0) + total) how = 1;
  if (level && !how && r.h >= head + ROW && r.w >= total) how = 2;
  if (level && !how && r.h >= head + n * ROW + 1 && r.w >= widest + 4) how = 3;
  if (how) level = 3;
  level = capped(o, level);
  if (level == 3) {
    int x = r.x, y = r.y;
    if (label) label_text(ui, x, y + (how == 1), label, r.w, w.edit);
    if (how == 1 && label) x += lw + 6;
    if (how != 1) y += head;
    for (int i = 0, from = x; i < n * 2; i++) {
      int at = i % n, k = text_w(ui, names[at]);
      if (!at) x = from;
      hp_rect spot = how == 3 ? rect(x, y + at * ROW, imin(r.w, widest + 6), ROW) : rect(x, y, k + 6, ROW);
      if (i >= n) {
        bool on = at == *index;
        if (on) chosen(ui, spot.x, spot.y, spot.w, ROW, accent(o, HP_A));
        text(ui, x + (how == 3 ? 2 : 3), spot.y + 1, type_of(1, on ? HP_PAPER : HP_INK), names[at], k);
      } else if (w.tap && inside(spot, ui->tx, ui->ty)) {
        event = *index != at ? HP_COMMITTED : event;
        *index = at;
      }
      if (how != 3) x += k + 8;
    }
    ui->parts = HP_PART_VALUE | HP_PART_LABEL | HP_PART_CONTROLS;
  } else if (level) {
    const char *name = names[*index];
    if (w.tap && n > 1) {
      *index = (*index + 1) % n;
      name = names[*index];
      event = HP_COMMITTED;
    }
    int k = imin(text_w(ui, name), r.w);
    if (level == 2 && r.w >= lw + 6 + widest) {
      label_text(ui, r.x, r.y, label, lw, w.edit);
      words(ui, r.x + r.w - k, r.y, name, k);
    } else if (level == 2) {
      label_text(ui, r.x, r.y, label, r.w, w.edit);
      words(ui, r.x, r.y + ROW, name, r.w);
    } else {
      label_text(ui, r.x, r.y, name, r.w, w.edit);
    }
    ui->parts = (uint8_t)(HP_PART_VALUE | (level == 2 ? HP_PART_LABEL : 0));
  }
  finish(ui, &w, HP_IS_CHOICE, n > 0 ? names[*index] : NULL, *index, 0, n - 1);
  return event;
}

int hp_list(hp_ui *ui, const char *label, const char *const *names, int n, int32_t *index, const hp_opt *o) {
  widget w = open(ui, label, true, o, HP_SETTLE);
  hp_rect r = w.r;
  int event = edit_value(ui, &w, index, NULL, 0, n - 1, 1);
  if (n > 0) *index = clamp32(*index, 0, n - 1);
  bool named = label && r.h >= 2 * ROW + 2 && r.w >= 17 && capped(w.o, 2) == 2;
  int y = r.y + (named ? ROW + 2 : 0), room = r.y + r.h - y;
  int least = room >= 3 * (ROW + 2) ? ROW + 2 : ROW, rows = imin(room / least, n);
  if (rows > 0 && r.w >= 11) {
    int pitch = (int)clamp32(room / rows, ROW, 13), wide = r.w - (rows < n ? 5 : 0);
    int first = (int)clamp32(*index - rows / 2, 0, n - rows);
    if (w.tap && ui->ty >= y && ui->ty < y + rows * pitch) {
      int32_t to = first + (ui->ty - y) / pitch;
      if (to != *index) event = HP_COMMITTED;
      *index = to;
    }
    if (named) label_text(ui, r.x, r.y, label, r.w, w.edit);
    for (int i = 0; i < rows; i++) {
      bool on = first + i == *index;
      if (on) chosen(ui, r.x, y + i * pitch, wide, pitch, accent(w.o, HP_A));
      text(ui, r.x + 3, y + i * pitch + (pitch - TH) / 2, type_of(1, on ? HP_PAPER : HP_INK), names[first + i], wide - 6);
    }
    if (rows < n) {
      int tall = rows * pitch, bar = imax(part_of(tall, rows, n), 5);
      fill(ui, r.x + r.w - 2, y, 1, tall, HP_MUTED);
      box(ui, r.x + r.w - 3, y + part_of(tall - bar, first, n - rows), 3, bar, edge_of(HP_INK, 0, 0));
    }
    set_parts(ui, named ? 2 : 1, HP_PART_VALUE, HP_PART_LABEL, 0);
  }
  finish(ui, &w, HP_IS_CHOICE, n > 0 ? names[*index] : NULL, *index, 0, n - 1);
  return event;
}

int hp_pads(hp_ui *ui, const char *label, const char *const *names, int n, int across, const hp_opt *o) {
  widget w = open(ui, label, true, o, HP_SETTLE);
  hp_rect r = w.r;
  n = (int)clamp32(n, 1, 32);
  across = (int)clamp32(across, 1, n);
  int down = (n + across - 1) / across, hit = cursor(ui, &w, n);
  bool named = label && r.h >= down * (ROW + 3) + ROW + 1 && capped(w.o, 2) == 2;
  if (named) r = rect(r.x, r.y + ROW + 1, r.w, r.h - ROW - 1);
  if (r.w >= across * 12 && r.h >= down * (ROW + 2)) {
    if (named) label_text(ui, r.x, r.y - ROW - 1, label, r.w, w.edit);
    r = steady(ui, r);
    for (int i = 0; i < n; i++) {
      int col = i % across, row = i / across, x = r.x + col * (r.w + 3) / across, y = r.y + row * (r.h + 3) / down;
      hp_rect pad = rect(x, y, r.x + (col + 1) * (r.w + 3) / across - 3 - x, r.y + (row + 1) * (r.h + 3) / down - 3 - y);
      bool over = inside(pad, ui->tx, ui->ty), lit = (w.hot && over && !ui->release) || (w.edit && ui->undo[1] == i);
      if (w.tap && over) hit = i;
      int bytes, tw = fitting(ui, names[i], 1, pad.w - 4, &bytes);
      if (lit || hit == i)
        chosen(ui, pad.x, pad.y, pad.w, pad.h, accent(w.o, HP_A));
      else
        well(ui, pad.x, pad.y, pad.w, pad.h, 0);
      text(ui, pad.x + (pad.w - tw) / 2, pad.y + (pad.h - TH) / 2, type_of(1, lit || hit == i ? HP_PAPER : HP_INK), names[i], tw);
    }
    set_parts(ui, named ? 2 : 1, HP_PART_CONTROLS, HP_PART_LABEL, 0);
  }
  finish(ui, &w, HP_IS_GRID, w.edit ? names[ui->undo[1]] : NULL, 0, 0, n);
  return hit;
}

int hp_range(hp_ui *ui, const char *label, int32_t *from, int32_t *to, int32_t lo, int32_t hi, const hp_opt *o) {
  widget w = open(ui, label, true, o, HP_SETTLE);
  o = w.o;
  hp_rect r = w.r;
  int32_t step = step_of(o);
  int event = edit_value(ui, &w, from, to, lo, hi, step);
  if (event && *to < *from) {
    if (ui->edit == 1)
      *from = *to;
    else
      *to = *from;
  }
  char a[16], b[16];
  format_number(a, *from, o->decimals);
  format_number(b, *to, o->decimals);
  int aw = text_w(ui, a), bw = text_w(ui, b), lw = text_w(ui, label), len = r.w - 7, level = 0;
  if (r.w >= 24 && r.h >= 7) level = 1;
  if (level && r.h >= ROW + 8 && r.w >= imax(aw + bw + 9, 70)) level = 2;
  if (level == 2 && label && (r.w >= lw + 130 || r.h >= 2 * ROW + 8)) level = 3;
  level = capped(o, level);
  bool beside = level == 3 && r.w >= lw + 130;
  int y = r.y + (level == 3 && !beside ? 2 * ROW : level >= 2 ? ROW : 0);
  if (w.hot && level) {
    int p = ui->tx - r.x - 3, pa = scale_to(*from, lo, hi, len), pb = scale_to(*to, lo, hi, len);
    if (ui->press) ui->grip = (uint8_t)(p * 2 > pa + pb);
    int32_t want = scale_from(p, len, lo, hi, step);
    if (ui->grip)
      event = drag_value(ui, from, *from, to, want < *from ? *from : want);
    else
      event = drag_value(ui, from, want > *to ? *to : want, to, *to);
  }
  format_number(a, *from, o->decimals);
  format_number(b, *to, o->decimals);
  if (level) {
    int pa = scale_to(*from, lo, hi, len) + 3, pb = imax(scale_to(*to, lo, hi, len) + 3, pa);
    if (level == 3) label_text(ui, r.x, r.y, label, beside ? lw : r.w, w.edit || w.hot);
    if (level >= 2) {
      int x = beside ? r.x + lw + 6 : r.x, row = y - ROW;
      bw = text_w(ui, b);
      text(ui, x, row, type_of(1, w.edit && ui->edit == 1 ? HP_A : HP_INK), a, text_w(ui, a));
      text(ui, r.x + r.w - bw, row, type_of(1, w.edit && ui->edit == 2 ? HP_A : HP_INK), b, bw);
    }
    rail(ui, r.x, y, r.w);
    fill(ui, r.x + pa, y + 2, pb - pa + 1, 3, accent(o, HP_D));
    mark(ui, r.x + pa, y + 3, 3, HP_MARK_DIAMOND, accent(o, HP_D));
    mark(ui, r.x + pb, y + 3, 3, HP_MARK_DIAMOND, accent(o, HP_D));
  }
  set_parts(ui, level, HP_PART_GRAPHIC, HP_PART_VALUE, HP_PART_LABEL);
  w.second = *to;
  finish(ui, &w, HP_IS_PAIR, NULL, *from, lo, hi);
  return event;
}

int hp_fader(hp_ui *ui, const char *label, int32_t *v, int32_t lo, int32_t hi, const hp_opt *o) {
  widget w = open(ui, label, true, o, HP_SETTLE);
  o = w.o;
  int event = edit_value(ui, &w, v, NULL, lo, hi, step_of(o));
  if (w.hot) {
    bool recording = ui->recording;
    ui->recording = false;
    const int32_t before[3] = {*v, lo, hi};
    reading at = read_out(ui, &w, before, KIND_FADER, w.edit);
    ui->recording = recording;
    int len = (at.vertical ? at.track.h : at.track.w) - 7;
    int p = at.vertical ? at.track.y + at.track.h - 4 - ui->ty : ui->tx - at.track.x - 3;
    event = drag_value(ui, v, scale_from(p, len, lo, hi, step_of(o)), NULL, 0);
  }
  const int32_t span[3] = {*v, lo, hi};
  read_out(ui, &w, span, KIND_FADER, w.edit || w.hot);
  finish(ui, &w, HP_IS_SLIDER, NULL, *v, lo, hi);
  return event;
}

int hp_stepper(hp_ui *ui, const char *label, int32_t *v, int32_t lo, int32_t hi, const hp_opt *o) {
  widget w = open(ui, label, true, o, HP_SETTLE);
  o = w.o;
  hp_rect r = w.r;
  int event = edit_value(ui, &w, v, NULL, lo, hi, step_of(o));
  if (w.tap) {
    ui->adjust = ui->tx < r.x + r.w / 2 ? -1 : 1;
    bool one = ui->one_button;
    ui->one_button = false;
    if (nudge(ui, v, lo, hi, step_of(o))) event = HP_COMMITTED;
    ui->one_button = one;
  }
  char num[16];
  format_number(num, *v, o->decimals);
  int vw = imax(text_w(ui, num), widest_of(ui, lo, hi, o->decimals)), lw = text_w(ui, label);
  int body = vw + 2 * 15, level = 0;
  bool beside = label && r.w >= lw + 6 + body;
  if (r.h >= 5 && r.w >= 3) level = 1;
  if (level && r.h >= ROW && r.w >= body) level = 2;
  if (level == 2 && label && (beside || r.h >= 2 * ROW + 1)) level = 3;
  level = capped(o, level);
  if (level >= 2) {
    int x = r.x, y = r.y, bw = body;
    if (level == 3) {
      label_text(ui, r.x, r.y + (beside ? 1 : 0), label, beside ? lw : r.w, w.edit);
      if (beside) x = r.x + r.w - body;
      if (!beside) y += ROW + 1;
      if (!beside) bw = r.w;
    } else {
      bw = r.w;
    }
    well(ui, x, y, 11, ROW, 0);
    solid(ui, x + 3, y + 4, 5, 1);
    well(ui, x + bw - 11, y, 11, ROW, 0);
    solid(ui, x + bw - 8, y + 4, 5, 1);
    solid(ui, x + bw - 6, y + 2, 1, 5);
    int nw = text_w(ui, num);
    if (w.edit && level == 2) solid(ui, x + (bw - nw) / 2 - 1, y, nw + 2, ROW);
    text(ui, x + (bw - nw) / 2, y + 1, type_of(1, w.edit && level == 2 ? HP_PAPER : HP_INK), num, nw);
  } else if (level) {
    plain_number(ui, r, num);
  }
  int shown = level == 1 && tiny_w(num) > r.w ? 0 : HP_PART_VALUE;
  set_parts(ui, level, shown, HP_PART_CONTROLS, HP_PART_LABEL);
  finish(ui, &w, HP_IS_SLIDER, NULL, *v, lo, hi);
  return event;
}

int hp_knob(hp_ui *ui, const char *label, int32_t *v, int32_t lo, int32_t hi, const hp_opt *o) {
  widget w = open(ui, label, true, o, HP_SETTLE);
  o = w.o;
  hp_rect r = w.r;
  int event = edit_value(ui, &w, v, NULL, lo, hi, step_of(o));
  if (w.hot) {
    if (ui->press) {
      ui->undo[0] = *v;
      ui->undo[1] = ui->ty;
    }
    int from = scale_to(ui->undo[0], lo, hi, 100);
    int to = (int)clamp32(from + (ui->undo[1] - ui->ty), 0, 100);
    int32_t target = to == from ? ui->undo[0] : scale_from(to, 100, lo, hi, step_of(o));
    event = drag_value(ui, v, target, NULL, 0);
  }
  char num[16];
  format_number(num, *v, o->decimals);
  int vw = text_w(ui, num), lw = text_w(ui, label), tw = imax(vw, lw);
  int side = imin(r.h, r.w - tw - 4), stacked = imin(r.w, r.h - TH - 2 - ROW);
  int parts = r.h >= 5 && tiny_w(num) <= r.w ? HP_PART_VALUE : 0, d = 0, cx = 0, cy = 0;
  int cap = o->max_parts ? o->max_parts : 99;
  if (side >= 15 && cap >= 2 && (r.h < 33 || side >= 21 || side >= stacked)) {
    d = side;
    cx = r.x + d / 2;
    cy = r.y + d / 2;
    int x = r.x + d + 4;
    if (r.h >= 16 && cap >= 3) {
      if (label) label_text(ui, x, r.y, label, lw, w.edit || w.hot);
      int wide = r.w - d - 4, size = largest(vw + 1, wide + 1, d - ROW - 1, 6);
      number(ui, x, r.y + ROW + (size > 1), size, num, wide);
      parts |= HP_PART_LABEL;
    } else {
      number(ui, x, r.y + (r.h - TH) / 2, 1, num, r.w - d - 4);
    }
  } else if (r.w >= 15 && r.h >= 15 + 2 + TH && cap >= 2) {
    bool named = r.h >= 15 + 2 + TH + ROW && cap >= 3 && r.w >= 17;
    int y = r.y;
    if (named) {
      if (label) label_text(ui, r.x, y, label, r.w, w.edit || w.hot);
      y += ROW;
      parts |= HP_PART_LABEL;
    }
    d = imin(r.w, r.y + r.h - TH - 2 - y);
    cx = r.x + d / 2;
    cy = y + d / 2;
    number(ui, r.x, y + d + 2, vw <= r.w ? 1 : 0, num, r.w);
  } else if (parts) {
    plain_number(ui, r, num);
  }
  if (d) {
    int radius = (d - 1) / 2, sweep = scale_to(*v, lo, hi, 192), body = radius - imax(radius / 5, 2) - 1;
    ring(ui, cx, cy, body, NO_INK);
    for (int i = 0; i <= 8; i++)
      if (radius >= 14 || !(i & 3)) needle(ui, cx, cy, 96 + i * 24, body + 2, i & 3 ? radius - 1 : radius, 2, HP_MUTED);
    needle(ui, cx, cy, 96 + sweep, body / 4, body - 1, radius >= 14 ? 4 : 2, accent(o, HP_A));
    parts |= HP_PART_GRAPHIC;
  }
  ui->parts = (uint8_t)parts;
  finish(ui, &w, HP_IS_SLIDER, NULL, *v, lo, hi);
  return event;
}

void hp_scope(hp_ui *ui, const char *label, const hp_blip *blips, int n, int sweep, const hp_opt *o) {
  widget w = open(ui, label, false, o, HP_LIVE);
  o = w.o;
  hp_rect r = w.r;
  int d = imin(r.w, r.h);
  if (d >= 21) {
    bool named = capped(o, r.h >= 21 + ROW + 1 ? 2 : 1) == 2;
    if (named) {
      r = titled(ui, r, label);
      d = imin(r.w, r.h);
    }
    r = steady(ui, r);
    int radius = (d - 1) / 2, cx = r.x + r.w / 2, cy = r.y + r.h / 2;
    if (cx + radius >= r.x + r.w) cx = r.x + r.w - 1 - radius;
    if (cy + radius >= r.y + r.h) cy = r.y + r.h - 1 - radius;
    ui->field = r;
    ui->plot = rect(cx - radius, cy - radius, 2 * radius + 1, 2 * radius + 1);
    ring(ui, cx, cy, radius, NO_INK);
    if (radius >= 16) ring(ui, cx, cy, radius * 2 / 3, NO_INK);
    if (radius >= 24) ring(ui, cx, cy, radius / 3, NO_INK);
    hair(ui, cx - radius, cy, 2 * radius + 1, 1);
    hair(ui, cx, cy - radius, 1, 2 * radius + 1);
    if (sweep >= 0)
      needle(ui, cx, cy, sweep - 64, 0, radius - 1, 2, accent(o, HP_B));
    for (int i = 0; blips && i < n; i++) {
      int bx = clamp32(blips[i].x, -100, 100), by = clamp32(blips[i].y, -100, 100);
      mark(ui, cx + part_of(bx, radius - 3, 100), cy - part_of(by, radius - 3, 100), 2, blips[i].mark,
           blips[i].ink ? blips[i].ink % HP_INKS : HP_B);
    }
    ui->parts = (uint8_t)(HP_PART_GRAPHIC | (named ? HP_PART_LABEL : 0));
  }
  finish_plain(ui, &w, HP_IS_GRAPH);
}

static void axis(hp_ui *ui, int x, int y, const char *name, int32_t v, int decimals, int w, bool edit) {
  char num[16];
  format_number(num, v, decimals);
  if (edit)
    label_text(ui, x, y, name, 5, true);
  else
    text(ui, x, y, type_of(1, HP_MUTED), name, 5);
  number(ui, x + 9, y, 1, num, w);
}

int hp_xy(hp_ui *ui, const char *label, int32_t *x, int32_t *y, int32_t lo, int32_t hi,
          const hp_opt *o) {
  widget w = open(ui, label, true, o, HP_SETTLE);
  o = w.o;
  hp_rect r = w.r;
  int event = edit_value(ui, &w, x, y, lo, hi, step_of(o));
  int dec = o->decimals, lw = text_w(ui, label), one = 9 + widest_of(ui, lo, hi, dec), coords = 2 * one + 6;
  bool beside = label && r.w >= lw + 6 + coords;
  int level = r.w >= 15 && r.h >= 15 ? 1 : 0, head = 0;
  if (level && r.w >= coords && r.h >= 15 + ROW + 1) level = 2;
  if (level == 2 && label && (beside || r.h >= 15 + 2 * ROW + 1)) level = 3;
  level = capped(o, level);
  if (level == 2) head = ROW + 1;
  if (level == 3) head = beside ? ROW + 1 : 2 * ROW + 1;
  bool turned = ui->mirror != 0;
  if (level == 3) label_text(ui, r.x, r.y, label, beside ? lw : r.w, w.hot);
  r = steady(ui, r);
  hp_rect plot = rect(r.x, r.y + head, r.w, r.h - head);
  ui->plot = ui->field = plot;
  if (w.hot && level) {
    int32_t nx = scale_from(ui->tx - plot.x - 3, plot.w - 7, lo, hi, step_of(o));
    int32_t ny = scale_from(plot.y + plot.h - 4 - ui->ty, plot.h - 7, lo, hi, step_of(o));
    event = drag_value(ui, x, nx, y, ny);
  }
  if (level) {
    well(ui, plot.x, plot.y, plot.w, plot.h, 0);
    hair(ui, plot.x + 1, plot.y + plot.h / 2, plot.w - 2, 1);
    hair(ui, plot.x + plot.w / 2, plot.y + 1, 1, plot.h - 2);
    int px = plot.x + 3 + scale_to(*x, lo, hi, plot.w - 7);
    int py = plot.y + plot.h - 4 - scale_to(*y, lo, hi, plot.h - 7);
    mark(ui, px, py, 3, HP_MARK_DIAMOND, accent(o, HP_D));
  }
  if (level >= 2) {
    int cx = r.x, cy = r.y;
    if ((level == 3 && beside) != turned) cx = r.x + r.w - coords;
    if (level == 3 && !beside) cy += ROW;
    axis(ui, cx, cy, "X", *x, dec, one - 9, w.edit && ui->edit == 1);
    axis(ui, cx + one + 6, cy, "Y", *y, dec, one - 9, w.edit && ui->edit == 2);
  }
  set_parts(ui, level, HP_PART_GRAPHIC, HP_PART_VALUE, HP_PART_LABEL);
  w.second = *y;
  finish(ui, &w, HP_IS_PAIR, NULL, *x, lo, hi);
  return event;
}

void hp_timeline(hp_ui *ui, const char *const *lanes, int lane_n, const hp_event *events, int event_n,
                 int32_t from, int32_t to, int32_t now, const hp_opt *o) {
  widget w = open(ui, lanes && lane_n > 0 ? lanes[0] : NULL, false, o, HP_LIVE);
  o = w.o;
  static const uint8_t lane_inks[3] = {HP_A, HP_B, HP_D};
  hp_rect r = steady(ui, w.r);
  if (lanes && lane_n > 0 && r.w >= 24 && r.h >= lane_n * 5) {
    int widest = 0, level = 1;
    for (int i = 0; i < lane_n; i++) widest = imax(widest, text_w(ui, lanes[i]));
    if (r.h >= lane_n * ROW && r.w >= widest + 5 + 40) level = 2;
    if (level == 2 && r.h >= lane_n * ROW + 11) level = 3;
    level = capped(o, level);
    int x = r.x + (level >= 2 ? widest + 5 : 0), width = r.x + r.w - x;
    int body = r.h - (level >= 3 ? 11 : 0), pitch = imin(body / lane_n, 24);
    for (int i = 0; i < lane_n; i++) {
      int cy = r.y + i * pitch + pitch / 2;
      if (level >= 2) label_text(ui, r.x, cy - 3, lanes[i], widest, false);
      hair(ui, x, cy, width, 1);
    }
    for (int i = 0; events && i < event_n; i++) {
      if (events[i].lane >= lane_n || events[i].at < from || events[i].at > to) continue;
      int cy = r.y + events[i].lane * pitch + pitch / 2;
      mark(ui, x + 2 + scale_to(events[i].at, from, to, width - 5), cy, imin(2, pitch / 2), events[i].mark,
           events[i].ink ? events[i].ink % HP_INKS : lane_inks[events[i].lane % 3]);
    }
    if (now >= from && now <= to)
      fill(ui, x + 2 + scale_to(now, from, to, width - 5), r.y, 1, pitch * lane_n, accent(o, HP_INK));
    if (level >= 3) {
      int y = r.y + pitch * lane_n + 1;
      ticks(ui, x, y, width, 3);
      range_text(ui, x, y + 5, width, from, to, o->decimals);
    }
    set_parts(ui, level, HP_PART_GRAPHIC, HP_PART_LABEL, HP_PART_SCALE);
  }
  for (int i = 0; lanes && i < lane_n; i++) tell_text(ui, w.id + (uint32_t)i, w.area, lanes[i], NULL);
  close_item(ui);
}

void hp_image(hp_ui *ui, const char *label, const hp_picture *p, const hp_opt *o) {
  widget w = open(ui, label, false, o, HP_STATIC);
  hp_rect r = w.r;
  bool named = label && r.h >= 16 + ROW + 1 && r.w >= 17 && capped(w.o, 2) == 2;
  if (named) {
    r = titled(ui, r, label);
  }
  ui->plot = ui->field = placed(ui, r);
  if (p && p->px && p->w && p->h && r.w >= 8 && r.h >= 8) {
    const uint16_t rest[3] = {p->w, p->h, p->stamp};
    lend(emit(ui, OP_IMAGE, op_image, look(0, p->format, p->fill), r.x, r.y, r.w, r.h, (int)sizeof p->px + 6), p->px, rest, 3);
    set_parts(ui, named ? 2 : 1, HP_PART_GRAPHIC, HP_PART_LABEL, 0);
  }
  finish_plain(ui, &w, HP_IS_PICTURE);
}

bool hp_dither(const hp_panel *panel, const hp_picture *from, int w, int h, uint8_t *px, int16_t *work, hp_picture *out) {
  if (!panel || !from || !from->px || !px || !work || !out || !from->w || !from->h || w < 1 || h < 1 || w > 4096 || h > 4096)
    return false;
  if (panel->format == HP_FMT_565) return false;
  placing at = place(from, w, h);
  unsigned allowed = colors_of(panel->format);
  bool paper = panel->flags & HP_PAPER_IS_1 || panel->format == HP_FMT_2I || panel->format == HP_FMT_4I;
  int row = (at.w + 2) * 3;
  sampler s;
  start_sampling(&s, from, at.step);
  size_t stride = ((size_t)at.w + 1) / 2;
  for (int i = 0; i < row * 2; i++) work[i] = 0;
  for (size_t i = 0; i < stride * (size_t)at.h; i++) px[i] = 0;
  for (int y = 0; y < at.h; y++) {
    int16_t *now = work + (y & 1 ? row : 0), *next = work + (y & 1 ? 0 : row);
    int way = y & 1 ? -1 : 1;
    for (int i = 0; i < row; i++) next[i] = 0;
    for (int n = 0; n < at.w; n++) {
      int x = way > 0 ? n : at.w - 1 - n, c[3];
      int16_t *here = now + (x + 1) * 3, *under = next + (x + 1) * 3;
      sample(&s, at.u + x * at.step, at.v + y * at.step, c);
      for (int i = 0; i < 3; i++) c[i] = (int)clamp32(even_out(c[i], paper) + here[i] / 16, -64, 319);
      if (allowed == ONLY_MONO || allowed == ONLY_GRAY) c[0] = c[1] = c[2] = bright(c);
      int code = nearest(c, allowed);
      px[(size_t)y * stride + (size_t)(x >> 1)] |= (uint8_t)(code << (x & 1 ? 0 : 4));
      for (int i = 0; i < 3; i++) {
        int off = c[i] - real[code][i];
        here[way * 3 + i] = (int16_t)(here[way * 3 + i] + off * 7);
        under[i - way * 3] = (int16_t)(under[i - way * 3] + off * 3);
        under[i] = (int16_t)(under[i] + off * 5);
        under[i + way * 3] = (int16_t)(under[i + way * 3] + off);
      }
    }
  }
  out->px = px;
  out->w = (uint16_t)at.w;
  out->h = (uint16_t)at.h;
  out->format = HP_PIC_CODES;
  out->fill = false;
  out->stamp = (uint16_t)(out->stamp + 1);
  return true;
}

SHARED int degrees_to(int32_t degrees) {
  int32_t d = degrees % 360;
  return (int)((d < 0 ? d + 360 : d) * 256 / 360);
}

void hp_horizon(hp_ui *ui, const char *label, int pitch, int roll, const hp_opt *o) {
  widget w = open(ui, label, false, o, HP_LIVE);
  o = w.o;
  hp_rect r = w.r;
  if (r.w >= 24 && r.h >= 20) {
    bool named = label && r.h >= 20 + ROW + 1 && capped(o, 2) == 2;
    if (named) {
      r = titled(ui, r, label);
    }
    r = steady(ui, r);
    int turn = degrees_to(-(roll % 360)), cx = r.x + r.w / 2, cy = r.y + r.h / 2, wing = imax(r.w / 8, 4);
    emit(ui, OP_HORIZON, op_horizon, look(accent(o, HP_A), turn, (int)clamp32(pitch, -90, 90)), r.x, r.y, r.w, r.h, 0);
    box(ui, r.x, r.y, r.w, r.h, edge_of(NO_INK, HP_MUTED, 0));
    if (imin(r.w, r.h) >= 48) {
      int radius = imin(r.w, r.h) / 2 - 3;
      for (int i = -2; i <= 2; i++) needle(ui, cx, cy, 192 + i * 21, radius - (i ? 3 : 5), radius, 2, HP_INK);
      needle(ui, cx, cy, 192 + turn, radius - 11, radius - 6, 4, HP_D);
    }
    fill(ui, cx - wing - 4, cy - 2, wing + 2, 4, HP_PAPER);
    fill(ui, cx + 3, cy - 2, wing + 2, 4, HP_PAPER);
    fill(ui, cx - wing - 3, cy - 1, wing, 2, HP_D);
    fill(ui, cx + 4, cy - 1, wing, 2, HP_D);
    fill(ui, cx - 1, cy - 1, 3, 2, HP_D);
    set_parts(ui, named ? 2 : 1, HP_PART_GRAPHIC, HP_PART_LABEL, 0);
  }
  w.second = roll;
  finish(ui, &w, HP_IS_TILT, NULL, pitch, -90, 90);
}

void hp_tape(hp_ui *ui, const char *label, int32_t v, int32_t lo, int32_t hi, const hp_opt *o) {
  widget w = open(ui, label, false, o, HP_LIVE);
  o = w.o;
  hp_rect r = w.r;
  char num[16];
  int32_t step = clamp32(o->step > 0 ? o->step : 10, 1, 500000), limit = 1000000000;
  lo = clamp32(lo, -limit, limit);
  hi = clamp32(hi, lo, limit);
  v = clamp32(v, lo, hi);
  format_number(num, v, o->decimals);
  int vw = text_w(ui, num), parts = tiny_w(num) <= r.w && r.h >= 5 ? HP_PART_VALUE : 0;
  bool tall = r.h >= r.w, room = r.w >= imax(vw + 6, 21) && r.h >= 21 && capped(o, 2) == 2;
  bool named = room && label && r.h >= 21 + ROW + 2 && capped(o, 3) == 3;
  int top = r.y + (named ? ROW + 2 : 0), high = r.y + r.h - top;
  if (room) {
    hp_rect all = r;
    int mirror = ui->mirror;
    if (!tall) r = steady(ui, r);
    int32_t base = v / step * step;
    int pitch = tall ? 20 : imax(vw + 14, 32), middle = tall ? top + high / 2 : r.x + r.w / 2;
    int n = imin((tall ? high : r.w) / pitch / 2 + 2, 40), fine = step % 5 ? step % 2 ? 1 : 2 : 5;
    int first = tall ? top : r.x, length = tall ? high : r.w, base_y = top + high - 1;
    if (tall)
      solid(ui, r.x, top, 1, high);
    else
      solid(ui, r.x, base_y, r.w, 1);
    int bw = tall ? r.w : vw + 8, bh = tall ? 13 : imin(high - 6, TH + 8), bx = tall ? r.x : middle - bw / 2;
    int by = tall ? middle - 6 : top + (high - 6 - bh) / 2;
    for (int k = -n * fine; k < (n + 1) * fine; k++) {
      int whole = (k + n * fine) / fine - n, part = k - whole * fine;
      int32_t at = base + whole * step + part * (step / fine);
      if (at < lo || at > hi) continue;
      int off = (int)((at - v) * pitch / step), spot = tall ? middle - off : middle + off, tick = part ? 2 : 4;
      if (spot >= first && spot < first + length)
        fill(ui, tall ? r.x + 1 : spot, tall ? spot : base_y - tick, tall ? tick : 1, tall ? 1 : tick, part ? HP_MUTED : HP_INK);
      if (part) continue;
      char name[16];
      format_number(name, at, o->decimals);
      int wide = text_w(ui, name);
      bool small = tall && wide > r.w - 7;
      if (small) wide = tiny_w(name);
      int x = tall ? r.x + 7 : spot - wide / 2, y = tall ? spot - (small ? 2 : 3) : top + (high - 6 - TH) / 2;
      bool hidden = x < bx + bw && x + wide > bx && y < by + bh && y + TH > by;
      if (!hidden && x >= r.x && x + wide <= r.x + r.w && y >= top && y + TH <= r.y + r.h) text(ui, x, y, type_of(small ? 0 : 1, HP_MUTED), name, wide);
    }
    box(ui, bx, by, bw, bh, edge_of(HP_PAPER, accent(o, HP_D), 0));
    text(ui, bx + (bw - vw) / 2, by + (bh - TH) / 2, type_of(1, HP_INK), num, vw);
    parts |= HP_PART_GRAPHIC;
    ui->mirror = (int16_t)mirror;
    r = all;
    if (named) {
      fill(ui, r.x, r.y, r.w, ROW + 1, HP_PAPER);
      int lw = imin(text_w(ui, label), r.w), uw = text_w(ui, o->unit);
      label_text(ui, r.x, r.y, label, lw, false);
      if (uw && lw + 4 + uw <= r.w) text(ui, r.x + r.w - uw, r.y, type_of(1, HP_MUTED), o->unit, uw);
      parts |= HP_PART_LABEL;
    }
  } else if (parts) {
    plain_number(ui, r, num);
  }
  ui->parts = (uint8_t)parts;
  finish(ui, &w, HP_IS_READING, NULL, v, lo, hi);
}

void hp_compass(hp_ui *ui, const char *label, int heading, int bug, const hp_opt *o) {
  static const char points[4][2] = {"N", "E", "S", "W"};
  widget w = open(ui, label, false, o, HP_LIVE);
  o = w.o;
  hp_rect r = w.r;
  char num[16];
  int32_t whole = heading % 360;
  format_number(num, whole < 0 ? whole + 360 : whole, 0);
  bool round = imin(r.w, r.h) >= 31 && capped(o, 2) == 2;
  bool named = round && label && imin(r.w, r.h - ROW - 1) >= 31 && capped(o, 3) == 3;
  int parts = r.h >= 5 && r.w >= 11 ? HP_PART_VALUE : 0;
  if (named) {
    r = titled(ui, r, label);
    parts |= HP_PART_LABEL;
  }
  if (round) {
    r = steady(ui, r);
    int radius = (imin(r.w, r.h) - 1) / 2, cx = r.x + r.w / 2, cy = r.y + radius, turn = degrees_to(heading);
    int vw = text_w(ui, num), fine = radius >= 36 ? 36 : 12;
    ring(ui, cx, cy, radius, NO_INK);
    for (int i = 0; i < fine; i++) {
      bool major = i % (fine / 12) == 0;
      needle(ui, cx, cy, i * 256 / fine - turn - 64, radius - (major ? 4 : 2), radius, 2, major ? HP_INK : HP_MUTED);
    }
    if (radius >= 22)
      for (int i = 0; i < 4; i++) {
        int a = i * 64 - turn - 64, far = radius - 9;
        text(ui, cx + part_of(sine(a + 64), far, 255) - 2, cy + part_of(sine(a), far, 255) - 3, type_of(1, i ? HP_INK : HP_C), points[i], 5);
      }
    if (bug >= 0) {
      int a = degrees_to(bug) - turn - 64;
      mark(ui, cx + part_of(sine(a + 64), radius - 2, 255), cy + part_of(sine(a), radius - 2, 255), 2, HP_MARK_DIAMOND, HP_D);
    }
    needle(ui, cx, cy, 192, radius - 5, radius, 6, accent(o, HP_D));
    int inner = 2 * (radius - (radius >= 22 ? 17 : 5));
    int size = vw > inner ? 0 : largest(vw + 1, inner, inner * 2 / 3, 6);
    int wide = size ? (vw + 1) * size - size : tiny_w(num), tall = size ? TH * size : 5;
    number(ui, cx - wide / 2, cy - tall / 2, size, num, wide);
    parts |= HP_PART_GRAPHIC;
  } else if (parts) {
    plain_number(ui, r, num);
  }
  ui->parts = (uint8_t)parts;
  finish(ui, &w, HP_IS_READING, NULL, whole < 0 ? whole + 360 : whole, 0, 359);
}

static hp_rect headed(hp_ui *ui, const widget *w, const char *label, int least) {
  hp_rect r = w->r;
  bool named = label && r.h >= least + ROW + 1 && r.w >= 17 && capped(w->o, 2) == 2;
  if (named) {
    r = titled(ui, r, label);
  }
  ui->plot = ui->field = placed(ui, r);
  if (r.w >= least && r.h >= least) set_parts(ui, named ? 2 : 1, HP_PART_GRAPHIC, HP_PART_LABEL, 0);
  return r;
}

void hp_waterfall(hp_ui *ui, const char *label, const uint8_t *data, int across, int rows, int newest,
                  const hp_opt *o) {
  widget w = open(ui, label, false, o, HP_LIVE);
  hp_rect r = headed(ui, &w, label, 8);
  if (ui->parts && data && across > 0 && rows > 0 && across <= 4096 && rows <= 4096) {
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < (size_t)across * (size_t)rows; i++) h = hash_byte(h, data[i]);
    const uint16_t rest[5] = {(uint16_t)across, (uint16_t)rows, (uint16_t)clamp32(newest, 0, rows - 1), (uint16_t)h,
                              (uint16_t)(h >> 16)};
    lend(emit(ui, OP_HEAT, op_heat, look(accent(w.o, HP_A), 0, 0), r.x, r.y, r.w, r.h, (int)sizeof data + 10), data, rest, 5);
  }
  finish_plain(ui, &w, HP_IS_GRAPH);
}

void hp_trail(hp_ui *ui, const char *label, const hp_blip *path, int n, const hp_opt *o) {
  widget w = open(ui, label, false, o, HP_LIVE);
  hp_rect r = steady(ui, headed(ui, &w, label, 15));
  if (ui->parts) {
    int cx = r.x + r.w / 2, cy = r.y + r.h / 2, rx = (r.w - 7) / 2, ry = (r.h - 7) / 2, ink = accent(w.o, HP_D);
    well(ui, r.x, r.y, r.w, r.h, 0);
    hair(ui, r.x + 1, cy, r.w - 2, 1);
    hair(ui, cx, r.y + 1, 1, r.h - 2);
    int from = imax(n - 255, 0);
    if (path && n - from > 1) {
      uint8_t *out = emit(ui, OP_TRAIL, op_trail, look(ink, 0, 0), cx, cy, rx, ry, (n - from) * 2);
      for (int i = from; out && i < n; i++) {
        *out++ = (uint8_t)(int8_t)clamp32(path[i].x, -100, 100);
        *out++ = (uint8_t)(int8_t)clamp32(path[i].y, -100, 100);
      }
    }
    if (path && n > 0) {
      const hp_blip *end = &path[n - 1];
      int x = (int)clamp32(end->x, -100, 100), y = (int)clamp32(end->y, -100, 100);
      mark(ui, cx + part_of(x, rx, 100), cy - part_of(y, ry, 100), 2, end->mark, end->ink ? end->ink % HP_INKS : HP_INK);
    }
  }
  finish_plain(ui, &w, HP_IS_GRAPH);
}

void hp_callout(hp_ui *ui, int x, int y, const char *const *names, const char *const *values, int n,
                const hp_opt *o) {
  hp_rect p = ui->plot, f = ui->field;
  if (empty(p) || !names || !values || n < 1) return;
  int px = p.x + p.w / 2 + part_of((int)clamp32(x, -100, 100), (p.w - 7) / 2, 100);
  int py = p.y + p.h / 2 - part_of((int)clamp32(y, -100, 100), (p.h - 7) / 2, 100);
  int right = f.x + f.w - px, left = px - f.x + 1, name_w = 0, value_w = 0, lines = 0, w = 0;
  int most = imin(n, (f.h - 5) / ROW);
  for (; lines < most; lines++) {
    int a = imax(name_w, text_w(ui, names[lines])), b = imax(value_w, text_w(ui, values[lines]));
    if (a + b + 19 > imax(left, right)) break;
    name_w = a;
    value_w = b;
    w = a + b + 11;
  }
  if (!lines) return;
  int h = lines * ROW + 3;
  bool after = right >= left || w + 8 <= right;
  int bx = after ? px + 8 : px - 7 - w, by = (int)clamp32(py - h - 2, f.y, f.y + f.h - h);
  int ink = o ? accent(o, HP_D) : HP_D, edge = after ? bx : bx + w - 1, meet_y = (int)clamp32(py, by, by + h - 1);
  open_item(ui, f, o && o->motion ? o->motion : HP_LIVE);
  ui->mirror = 0;
  emit(ui, OP_LINE, op_line, look(ink, 0, 4), px * 4 + 2, py * 4 + 2, edge * 4 + 2, meet_y * 4 + 2, 0);
  box(ui, bx, by, w, h, edge_of(HP_PAPER, ink, 0));
  box(ui, px - 1, py - 1, 3, 3, edge_of(ink, 0, 0));
  for (int i = 0; i < lines; i++) {
    int k = text_w(ui, values[i]);
    text(ui, bx + 3, by + 2 + i * ROW, type_of(1, HP_MUTED), names[i], name_w);
    words(ui, bx + w - 3 - k, by + 2 + i * ROW, values[i], k);
  }
  for (int i = 0; i < lines; i++) tell_text(ui, make_id(ui, names[i]), f, names[i], values[i]);
  close_item(ui);
}

static void centered(hp_ui *ui, int middle, int y, int size, int ink, const char *s, int max_w) {
  int bytes, w = fitting(ui, s, size, max_w, &bytes);
  text(ui, middle - w / 2, y, type_of(size, ink), s, max_w);
}

void hp_plate(hp_ui *ui, const char *label, const char *big, const char *note, const hp_opt *o) {
  widget w = open(ui, label ? label : big, false, o, HP_STATIC);
  hp_rect r = w.r;
  int one = advance(ui, big), need = one + 3;
  if (one && r.w >= need && r.h >= ROW) {
    int lw = text_w(ui, label), nw = text_w(ui, note), side = imin(r.h, 80);
    bool named = label && lw && r.w >= need + 3 + lw && capped(w.o, 2) == 2;
    bool noted = named && nw && r.h >= 2 * ROW && r.w >= need + 3 + imax(lw, nw) && capped(w.o, 3) == 3;
    int room = named ? r.w - 3 - (noted ? imax(lw, nw) : lw) : r.w;
    int size = largest(one - 1, room - 4, side - 4, 12);
    int wide = named ? imin(imax(one * size - size + 4, side), room) : r.w, tall = named ? side : imin(side, TH * size + 6);
    int x = r.x + r.w - wide;
    box(ui, x, r.y, wide, tall, edge_of(accent(w.o, HP_INK), 0, 0));
    text(ui, x + (wide - one * size + size) / 2, r.y + (tall - TH * size) / 2, type_of(size, HP_PAPER), big, one * size);
    int grown = largest(lw, r.w - wide - 3, (side / ROW - 1) * TH, 4);
    if (named) text(ui, r.x, r.y, type_of(grown, HP_INK), label, (lw + 1) * grown);
    if (noted) text(ui, r.x, r.y + side - TH, type_of(1, HP_INK), note, nw);
    ui->parts = (uint8_t)(HP_PART_VALUE | (named ? HP_PART_LABEL : 0) | (noted ? HP_PART_SCALE : 0));
  }
  w.label = label;
  w.tail = note;
  finish(ui, &w, HP_IS_READING, big, 0, 0, 0);
}

void hp_levels(hp_ui *ui, const char *label, const char *const *names, const int32_t *values, int n, int32_t lo,
               int32_t hi, int at, const hp_opt *o) {
  widget w = open(ui, label, false, o, HP_LIVE);
  hp_rect r = steady(ui, headed(ui, &w, label, 9));
  n = (int)clamp32(n, 0, 32);
  if (values && n && r.w >= n * 3 && r.h >= 9) {
    int pitch = (int)clamp32((r.w + 1) / n, 2, 24), wide = pitch - (pitch > 5 ? pitch / 4 + 1 : 1), widest = 0;
    for (int i = 0; names && i < n; i++) widest = imax(widest, text_w(ui, names[i]));
    bool named = names && widest && widest + 1 <= pitch && r.h >= 9 + ROW + 2 && capped(w.o, 3) == 3;
    int high = r.h - (named ? ROW + 2 : 0), x = r.x + (r.w - n * pitch + pitch - wide) / 2;
    uint8_t *out = emit(ui, OP_LADDER, op_ladder, look(accent(w.o, HP_INK), wide, pitch), x, r.y, 0, high, n);
    for (int i = 0; out && i < n; i++) out[i] = (uint8_t)scale_to(values[i], lo, hi, 255);
    for (int i = 0; named && i < n; i++) {
      int middle = x + i * pitch + wide / 2, tw = text_w(ui, names[i]);
      if (i == at) box(ui, middle - tw / 2 - 1, r.y + r.h - ROW, tw + 2, ROW, edge_of(HP_INK, 0, 0));
      text(ui, middle - tw / 2, r.y + r.h - TH - 1, type_of(1, i == at ? HP_PAPER : HP_INK), names[i], tw);
    }
    if (named) ui->parts |= HP_PART_VALUE;
  } else {
    ui->parts = 0;
  }
  finish_plain(ui, &w, HP_IS_GRAPH);
}

int hp_balance(hp_ui *ui, const char *label, const char *low, const char *high, int32_t *v, int32_t lo, int32_t hi,
               const hp_opt *o) {
  widget w = open(ui, label, true, o, HP_SETTLE);
  o = w.o;
  hp_rect r = w.r;
  int event = edit_value(ui, &w, v, NULL, lo, hi, step_of(o)), half = (r.w - 3) / 2, middle = r.x + half + 1;
  int32_t zero = lo < 0 && hi > 0 ? 0 : lo + (int32_t)(((uint32_t)hi - (uint32_t)lo) / 2u);
  char num[16];
  int lw = text_w(ui, label), widest = widest_of(ui, lo, hi, o->decimals);
  bool beside = label && r.w >= lw + 6 + widest;
  int level = r.w >= 17 && r.h >= 9 ? 1 : 0;
  if (level && r.w >= widest && r.h >= 9 + ROW + (label && !beside ? ROW : 0)) level = 2;
  if (level == 2 && low && high && r.h >= 9 + 2 * ROW + 1 + (label && !beside ? ROW : 0) &&
      r.w >= text_w(ui, low) + text_w(ui, high) + 13)
    level = 3;
  level = capped(o, level);
  int y = r.y + (level >= 2 ? ROW + (label && !beside ? ROW : 0) : 0);
  int tall = imin(r.y + r.h - y - (level == 3 ? ROW + 1 : 0), 17);
  bool turned = ui->mirror != 0;
  if (level >= 2 && label) label_text(ui, r.x, r.y, label, beside ? lw : r.w, w.edit || w.hot);
  r = steady(ui, r);
  middle = r.x + half + 1;
  if (w.hot && level) {
    int off = ui->tx - middle;
    int32_t to = off < 0 ? lo + (zero - scale_from(-off, half, 0, zero - lo, step_of(o)) - lo)
                         : zero + scale_from(off, half, 0, hi - zero, step_of(o));
    event = drag_value(ui, v, clamp32(to, lo, hi), NULL, 0);
  }
  format_number(num, *v, o->decimals);
  if (level) {
    int off = *v < zero ? -scale_to(zero - *v, 0, zero - lo, half) : scale_to(*v - zero, 0, hi - zero, half);
    for (int i = -5; i <= 5; i++) {
      int long_tick = i ? tall / 3 | 1 : tall - 6;
      if (r.w < 40 && i & 1) continue;
      fill(ui, middle + part_of(i, half, 5), y + (tall - long_tick) / 2, 1, long_tick, i ? HP_MUTED : HP_INK);
    }
    if (off) fill(ui, off < 0 ? middle + off : middle, y + tall / 2, off < 0 ? -off : off, 1, accent(o, HP_INK));
    box(ui, middle + off - 1, y, 3, tall, edge_of(accent(o, HP_INK), 0, 0));
  }
  if (level >= 2) {
    int nw = text_w(ui, num);
    text(ui, beside != turned ? r.x + r.w - nw : r.x, y - ROW, type_of(1, HP_INK), num, nw);
  }
  if (level == 3) {
    int hw = text_w(ui, high), base = r.y + imin(r.h, y - r.y + tall + ROW + 1) - TH;
    words(ui, r.x, base, low, text_w(ui, low));
    words(ui, r.x + r.w - hw, base, high, hw);
  }
  set_parts(ui, level, HP_PART_GRAPHIC, HP_PART_VALUE, HP_PART_LABEL);
  finish(ui, &w, HP_IS_SLIDER, NULL, *v, lo, hi);
  return event;
}

int hp_ruler(hp_ui *ui, const char *label, int32_t *v, int32_t lo, int32_t hi, const hp_opt *o) {
  widget w = open(ui, label, true, o, HP_SETTLE);
  o = w.o;
  int event = edit_value(ui, &w, v, NULL, lo, hi, step_of(o));
  hp_rect r = w.r;
  char num[16];
  int widest = widest_of(ui, lo, hi, o->decimals), parts = 0;
  bool drawn = r.w >= widest + 11 && r.h >= 25 && capped(o, 2) == 2;
  bool named = drawn && label && r.h >= 25 + ROW + 1 && capped(o, 3) == 3;
  int y = r.y + (named ? ROW + 1 : 0), high = r.h - (y - r.y), len = high - ROW;
  if (w.hot && drawn)
    event = drag_value(ui, v, scale_from(y + high - 1 - ROW / 2 - ui->ty, len, lo, hi, step_of(o)), NULL, 0);
  format_number(num, *v, o->decimals);
  int vw = text_w(ui, num);
  if (drawn) {
    int rows = imin(len / 3, 20) / 5 * 5, at = y + high - 1 - ROW / 2 - scale_to(*v, lo, hi, len);
    if (rows < 5) rows = 5;
    for (int i = 0; i <= rows; i++) {
      bool major = i % 5 == 0;
      fill(ui, r.x + (major ? 0 : 2), y + ROW / 2 + part_of(i, len, rows), major ? 5 : 3, 1, major ? HP_INK : HP_MUTED);
    }
    int x = r.x + 6, ink = accent(o, HP_INK);
    for (int i = 0; i < 3; i++) fill(ui, x + i, at - i, 1, 2 * i + 1, ink);
    fill(ui, x + 3, at - ROW / 2, vw + 2, ROW, ink);
    text(ui, x + 4, at - TH / 2, type_of(1, HP_PAPER), num, vw);
    if (named) label_text(ui, r.x, r.y, label, r.w, w.edit || w.hot);
    parts = HP_PART_VALUE | HP_PART_GRAPHIC | (named ? HP_PART_LABEL : 0);
  } else if (r.h >= 5 && tiny_w(num) <= r.w) {
    plain_number(ui, r, num);
    parts = (widest + 1) / TW * 4 - 1 <= r.w ? HP_PART_VALUE : 0;
  }
  ui->parts = (uint8_t)parts;
  finish(ui, &w, HP_IS_SLIDER, NULL, *v, lo, hi);
  return event;
}

void hp_curve(hp_ui *ui, const char *label, const int32_t *data, int n, int32_t lo, int32_t hi, const hp_opt *o) {
  widget w = open(ui, label, false, o, HP_STATIC);
  hp_rect r = headed(ui, &w, label, 12);
  if (ui->parts) {
    int step = imin(r.w, r.h) >= 60 ? 4 : 2, across = imax((r.w - 1) / (step * 4), 1) * step, down = imax((r.h - 1) / (step * 2), 1) * step;
    dots(ui, r.x, r.y, r.w, r.h, across, step);
    dots(ui, r.x, r.y, r.w, r.h, step, down);
    if (data && n > 0) {
      int count = (int)clamp32(n, 2, r.w);
      uint8_t *out = emit(ui, OP_CURVE, op_curve, look(accent(w.o, HP_INK), 0, 255), r.x, r.y, r.w, r.h, count);
      for (int i = 0; out && i < count; i++) out[i] = (uint8_t)scale_to(data[(int32_t)i * (n - 1) / (count - 1)], lo, hi, 255);
    }
  }
  finish_plain(ui, &w, HP_IS_GRAPH);
}

void hp_vu(hp_ui *ui, const char *label, int32_t v, int32_t lo, int32_t hi, const hp_opt *o) {
  widget w = open(ui, label, false, o, HP_LIVE);
  o = w.o;
  hp_rect r = steady(ui, headed(ui, &w, label, 14));
  if (r.w >= 20 && r.h >= 14) {
    int radius = imin(part_of(r.w - 3, 181, 256), imax(r.h * 2, 20)), cx = r.x + r.w / 2, cy = r.y + 1 + radius;
    int reach = imin(radius - 3, r.h - 3), thick = (int)clamp32(radius / 10, 3, 8), at = 160 + scale_to(v, lo, hi, 64);
    arc_from(ui, cx, cy, radius, 160, 64, 1, HP_INK);
    arc_from(ui, cx, cy, radius, 206, 18, thick, HP_C);
    for (int i = 0; i <= 4; i++) needle(ui, cx, cy, 160 + i * 16, radius - thick - 1, radius, 2, HP_INK);
    needle(ui, cx, cy, at, radius - reach, radius - 2, radius >= 40 ? 6 : 4, accent(o, HP_INK));
    char num[16];
    format_number(num, v, o->decimals);
    int vw = text_w(ui, num), uw = o->unit ? 3 + text_w(ui, o->unit) : 0;
    if (r.h >= 40 && vw + uw <= r.w / 2 && capped(o, 3) == 3) {
      int size = largest(vw + 1, r.w / 2 - uw, r.h / 4, 4), wide = (vw + 1) * size - size + uw;
      fill(ui, cx - wide / 2 - 2, r.y + r.h - TH * size - 2, wide + 4, TH * size + 2, HP_PAPER);
      draw_value(ui, cx - wide / 2, r.y + r.h - TH * size, wide, size, num, o->unit, false);
      ui->parts |= HP_PART_VALUE;
    }
  } else {
    ui->parts = 0;
  }
  finish(ui, &w, HP_IS_READING, NULL, v, lo, hi);
}

void hp_wave(hp_ui *ui, const char *label, const int32_t *data, int n, int from, int to, const hp_opt *o) {
  widget w = open(ui, label, false, o, HP_STATIC);
  hp_rect r = steady(ui, headed(ui, &w, label, 9));
  if (ui->parts && data && n > 0) {
    int pitch = r.w >= 200 ? 3 : 2, bars = (r.w + 1) / pitch, tall = (r.h - 1) / 2, cy = r.y + r.h / 2, most = 1;
    for (int i = 0; i < n; i++) most = imax(most, (int)clamp32(data[i] < 0 ? -data[i] : data[i], 0, 32000));
    uint8_t *out = emit(ui, OP_WAVE, op_wave, look(accent(w.o, HP_INK), 0, 0), r.x, cy, pitch, tall, bars);
    if (out) {
      int32_t first = clamp32(from, 0, n), last = clamp32(to, 0, n);
      for (int i = 0; i < bars; i++) {
        int32_t a = (int32_t)i * n / bars, b = imax((int)((int32_t)(i + 1) * n / bars), (int)a + 1), peak = 0;
        for (int32_t k = a; k < b; k++) peak = clamp32(data[k] < 0 ? -data[k] : data[k], peak, 32000);
        out[i] = (uint8_t)(scale_to(peak, 0, most, 127) | (a >= first && a < last ? 128 : 0));
      }
    }
  }
  finish_plain(ui, &w, HP_IS_GRAPH);
}

void hp_hints(hp_ui *ui, const char *const *names, const int32_t *values, int n, const hp_opt *o) {
  widget w = open(ui, names && n > 0 ? names[0] : NULL, false, o, HP_STATIC);
  hp_rect r = w.r;
  n = names ? (int)clamp32(n, 0, 16) : 0;
  if (n && r.w >= 11 && r.h >= n * (ROW + 2)) {
    int pitch = imin((r.h + 2) / n, 26), room = r.w < 9 + 8 + 17 ? r.w : r.w - 8 - 17;
    int d = (int)clamp32(pitch - 2, 9, imin(room - 1, 21)) | 1, cx = r.x + d / 2;
    fill(ui, cx, r.y, 1, n * pitch - 2, HP_MUTED);
    for (int i = 0; i < n; i++) {
      int cy = r.y + i * pitch + (pitch - 2) / 2, ink = accent(w.o, HP_INK);
      box(ui, cx - d / 2, cy - d / 2, d, d, edge_of(HP_PAPER, HP_INK, d));
      if (values)
        needle(ui, cx, cy, 96 + scale_to(values[i], 0, 100, 192), 1, d / 2 - 1, d >= 15 ? 6 : 4, ink);
      else
        box(ui, cx - d / 4, cy - d / 4, d / 2 | 1, d / 2 | 1, edge_of(ink, 0, d));
      if (r.w < d + 8 + 17) continue;
      hair(ui, cx + d / 2 + 2, cy, 3, 1);
      text(ui, r.x + d + 6, cy - TH / 2, type_of(1, HP_INK), names[i], r.w - d - 6);
      ui->parts = HP_PART_LABEL;
    }
    ui->parts |= HP_PART_GRAPHIC;
  }
  for (int i = 0; i < n; i++) {
    w.label = names[i];
    tell(ui, &w, values ? HP_IS_READING : HP_IS_TEXT, NULL, values ? values[i] : 0, 0, 100);
  }
  close_item(ui);
}

void hp_art(hp_ui *ui, const char *label, const hp_drawing *art, int frame, const hp_opt *o) {
  widget w = open(ui, label, false, o, HP_STATIC);
  hp_rect r = steady(ui, w.r);
  if (art && art->bits && r.w >= art->w && r.h >= art->h) {
    bool named = label && r.h >= art->h + ROW + 2 && r.w >= 17 && capped(w.o, 2) == 2;
    int room = r.h - (named ? ROW + 2 : 0), size = (int)clamp32(imin(r.w / art->w, room / art->h), 1, 32);
    int tall = art->h * size + (named ? ROW + 2 : 0), y = r.y + (r.h - tall) / 2, frames = imax(art->frames, 1);
    const uint8_t *bits = art->bits + (size_t)((frame % frames + frames) % frames) * art->h * ((art->w + 7u) / 8u);
    lend(emit(ui, OP_ART, op_art, look(accent(w.o, HP_INK), size, 0), r.x + (r.w - art->w * size) / 2, y, art->w, art->h,
              (int)sizeof bits), bits, NULL, 0);
    if (named) centered(ui, r.x + r.w / 2, y + tall - TH, 1, HP_INK, label, r.w);
    set_parts(ui, named ? 2 : 1, HP_PART_GRAPHIC, HP_PART_LABEL, 0);
  }
  finish_plain(ui, &w, HP_IS_PICTURE);
}

enum { QR_VERSIONS = 6, QR_DATA = 136, QR_CHECK = 26 };

static const uint8_t qr_plans[QR_VERSIONS * 2][3] = {{16, 10, 1}, {19, 7, 1},  {28, 16, 1}, {34, 10, 1},  {44, 26, 1},  {55, 15, 1},
                                                    {64, 18, 2}, {80, 20, 1}, {86, 24, 2}, {108, 26, 1}, {108, 16, 4}, {136, 18, 2}};

static int qr_plan(int len) {
  int plan = 0;
  while (plan < QR_VERSIONS * 2 && len > qr_plans[plan][0] - 2) plan++;
  return plan;
}

SHARED uint8_t qr_times(unsigned a, unsigned b) {
  unsigned p = 0;
  for (int i = 7; i >= 0; i--) p = (p << 1 ^ (p >> 7) * 0x11Du) ^ (b >> i & 1u) * a;
  return (uint8_t)p;
}

SHARED void qr_check(const uint8_t *data, int n, int degree, uint8_t *rest) {
  uint8_t by[QR_CHECK];
  unsigned root_of = 1;
  for (int i = 0; i < degree; i++) by[i] = rest[i] = 0;
  by[degree - 1] = 1;
  for (int i = 0; i < degree; i++) {
    for (int j = 0; j < degree; j++) by[j] = (uint8_t)(qr_times(by[j], root_of) ^ (j + 1 < degree ? by[j + 1] : 0));
    root_of = qr_times(root_of, 2);
  }
  for (int i = 0; i < n; i++) {
    unsigned lead = data[i] ^ rest[0];
    for (int j = 0; j < degree; j++) rest[j] = (uint8_t)((j + 1 < degree ? rest[j + 1] : 0) ^ qr_times(by[j], lead));
  }
}

static int apart(int a, int b) { return a < b ? b - a : a - b; }

static int qr_fixed(int x, int y, int size, unsigned format) {
  int left = x < 8, high = y < 8;
  if ((left || x >= size - 8) && (high || y >= size - 8) && (left || high)) {
    int d = imax(apart(x, left ? 3 : size - 4), apart(y, high ? 3 : size - 4));
    return d != 2 && d != 4;
  }
  if (x == 6 || y == 6) return !((x + y) & 1);
  if (x == 8 && y == size - 8) return 1;
  if (x == 8 && (y < 9 || y > size - 8)) return format >> (y < 6 ? y : y < 9 ? y - 1 : y - size + 15) & 1u;
  if (y == 8 && (x < 9 || x >= size - 8)) return format >> (x < 6 ? 14 - x : x < 8 ? 15 - x : size - 1 - x) & 1u;
  int d = imax(apart(x, size - 7), apart(y, size - 7));
  return size > 21 && d <= 2 ? d != 1 : -1;
}

static void qr_draw(uint8_t *out, const char *s, int len, int plan) {
  uint8_t data[QR_DATA], check[4][QR_CHECK];
  int size = 21 + plan / 2 * 4, whole = qr_plans[plan][0], degree = qr_plans[plan][1], blocks = qr_plans[plan][2];
  int each = whole / blocks, row = (size + 7) / 8, bit = 0;
  data[0] = (uint8_t)(0x40 | len >> 4);
  data[1] = (uint8_t)(len << 4);
  for (int i = 0; i < len; i++) {
    data[i + 1] = (uint8_t)(data[i + 1] | (uint8_t)s[i] >> 4);
    data[i + 2] = (uint8_t)((uint8_t)s[i] << 4);
  }
  for (int i = len + 2; i < whole; i++) data[i] = (i - len) & 1 ? 0x11 : 0xEC;
  for (int i = 0; i < blocks; i++) qr_check(data + i * each, each, degree, check[i]);
  unsigned level = plan & 1 ? 8u : 0u, left = level << 10;
  for (int i = 4; i >= 0; i--)
    if (left >> (i + 10) & 1u) left ^= 0x537u << i;
  unsigned format = (level << 10 | left) ^ 0x5412u;
  for (int i = 0; i < row * size; i++) out[i] = 0;
  for (int pair = size - 1; pair > 0; pair -= 2) {
    if (pair == 6) pair = 5;
    for (int step = 0; step < size * 2; step++) {
      int x = pair - (step & 1), y = (pair + 1) & 2 ? step / 2 : size - 1 - step / 2;
      if (qr_fixed(x, y, size, format) >= 0) continue;
      int at = bit / 8, on = 0;
      if (at < whole)
        on = data[at % blocks * each + at / blocks] >> (7 - bit % 8) & 1;
      else if (at < whole + degree * blocks)
        on = check[(at - whole) % blocks][(at - whole) / blocks] >> (7 - bit % 8) & 1;
      bit++;
      if (on == ((x + y) & 1)) out[y * row + x / 8] |= (uint8_t)(128 >> x % 8);
    }
  }
  for (int y = 0; y < size; y++)
    for (int x = 0; x < size; x++)
      if (qr_fixed(x, y, size, format) == 1) out[y * row + x / 8] |= (uint8_t)(128 >> x % 8);
}

static bool light_paper(const hp_panel *p) {
  if (!p->palette || p->format == HP_FMT_2I || p->format == HP_FMT_4I) return p->palette || p->flags & HP_PAPER_IS_1;
  int paper[3], ink[3];
  split565(p->palette[HP_PAPER], paper);
  split565(p->palette[HP_INK], ink);
  return bright(paper) > bright(ink);
}

bool hp_qr(hp_ui *ui, const char *label, const char *s, const hp_opt *o) {
  widget w = open(ui, label, false, o, HP_STATIC);
  int len = s ? length_of(s) : 0, plan = qr_plan(len), size = 21 + plan / 2 * 4, whole = size + 2 * QR_EDGE;
  bool able = len && plan < QR_VERSIONS * 2;
  hp_rect r = steady(ui, headed(ui, &w, label, able ? whole : 30000));
  int zoom = zoom_of(ui->panel), scale = imin(part_of(imin(r.w, r.h), zoom, whole), 255);
  if (able && scale) {
    bool light = light_paper(ui->panel);
    int across = (whole * scale + zoom - 1) / zoom, x = r.x + (r.w - across) / 2, y = r.y + (r.h - across) / 2;
    if (!light) fill(ui, x, y, across, across, HP_INK);
    uint8_t *out = emit(ui, OP_QR, op_qr, look(light ? HP_INK : HP_PAPER, scale, 0), x, y, size, size, (size + 7) / 8 * size);
    if (out) qr_draw(out, s, len, plan);
  }
  finish_plain(ui, &w, HP_IS_PICTURE);
  return able && scale;
}

enum { KEYS_ACROSS = 10, KEY_PAGE = 0, KEY_SPACE, KEY_DELETE, KEY_DONE, KEY_EXTRAS };

static const char *key_set(int page, bool grid) {
  static const char sets[2][3][42] = {
      {"abcdefghijklmnopqrstuvwxyz1234567890-.@_", "ABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890-.@_",
       "!\"#$%&'()*+,-./:;<=>?@[\\]^_`{|}~"},
      {"1234567890qwertyuiopasdfghjkl-zxcvbnm.@_", "1234567890QWERTYUIOPASDFGHJKL-ZXCVBNM.@_",
       "!\"#$%&'()*+,-./:;<=>?@[\\]^_`{|}~"}};
  return sets[grid][page];
}

SHARED uint32_t hash_text(const char *s) {
  uint32_t h = 2166136261u;
  while (*s) h = hash_byte(h, (uint8_t)*s++);
  return h;
}

SHARED bool type_key(char *s, size_t size, int c) {
  size_t n = (size_t)length_of(s);
  if (c == 8 || c == 127) {
    if (!n) return false;
    do n--;
    while (n && ((uint8_t)s[n] & 0xC0u) == 0x80u);
    s[n] = 0;
    return true;
  }
  if (c < 32 || n + 2 > size) return false;
  s[n] = (char)c;
  s[n + 1] = 0;
  return true;
}

static void draw_key(hp_ui *ui, hp_rect k, const char *name, int size, bool lit, int ink) {
  int wide = size ? text_w(ui, name) : tiny_w(name), high = size ? TH : 5;
  if (lit) chosen(ui, k.x, k.y, k.w, k.h, ink);
  text(ui, k.x + (k.w - wide + 1) / 2, k.y + (k.h - high + 1) / 2, type_of(size, lit ? HP_PAPER : HP_INK), name, wide);
}

int hp_input(hp_ui *ui, const char *label, char *s, size_t size, const hp_opt *o) {
  static const char extras[KEY_EXTRAS + 2][6] = {"ABC", "#+=", "abc", "SPACE", "DEL", "OK"};
  static const char signs[KEY_EXTRAS][3] = {"AB", "SP", "DL", "OK"};
  widget w = open(ui, label, true, o, HP_SETTLE);
  o = w.o;
  hp_rect r = w.r;
  int event = HP_NONE, ink = accent(o, HP_A);
  bool able = s && size > 1, close = false, was = ui->typing == w.id;
  bool keys = w.focus && ui->focus_on;
  if (able && !was && (w.tap || (keys && ui->ok) || (w.focus && ui->typed_n))) {
    ui->typing = w.id;
    ui->typed_from = hash_text(s);
    ui->key_page = 0;
    ui->key_at = -1;
    if (keys) {
      ui->edit = 1;
      ui->ok = false;
    }
    if (ui->typed_n && ui->typed[0] == 13) ui->typed_n = 0;
  }
  bool live = able && ui->typing == w.id;
  hp_rect whole = r;
  int mirror = ui->mirror;
  if (live) r = steady(ui, r);
  if (live && ui->press && !inside(w.area, ui->tx, ui->ty)) close = true;
  if (live && ui->back && keys) {
    ui->back = false;
    close = true;
  }
  int field = r.h >= 13 && r.w >= 17 ? 13 : TH;
  bool grid = live && r.w >= KEYS_ACROSS * 9 && r.h >= field + 2 + 5 * ROW;
  bool strip = live && !grid && r.h >= field + 2 + ROW && r.w >= 27;
  int under = grid ? 5 * ROW + 2 : strip ? ROW + 2 : 0, level = r.w >= 11 && r.h >= TH ? 1 : 0;
  bool named = label && r.w >= 17 && r.h >= field + ROW + 1 + under && capped(o, 2) == 2;
  if (level && named) level = 2;
  if (level == 2 && field == 13 && capped(o, 3) == 3) level = 3;
  if (level != 3 && field == 13 && !live) field = TH;
  int y = r.y + (named ? ROW + 1 : 0), board = y + field + 2, room = r.y + r.h - board;
  const char *set = key_set(ui->key_page % 3, grid);
  int chars = length_of(set), total = chars + KEY_EXTRAS, hit = -1;
  if (live && ui->key_at < 0) ui->key_at = grid ? KEYS_ACROSS : 0;
  if (live && keys) {
    if (!ui->edit) ui->edit = 1;
    int at = (ui->key_at + ui->adjust) % total;
    ui->key_at = (int16_t)(at < 0 ? at + total : at);
    ui->adjust = 0;
    if (ui->ok) hit = ui->key_at;
    ui->ok = false;
  }
  int pitch = (int)clamp32(room / 5, ROW, 15), slots = imax(r.w / 9, 1);
  if (live && was && w.tap && ui->ty >= board) {
    int row = (ui->ty - board) / pitch;
    if (grid && row < 4) {
      int k = row * KEYS_ACROSS + (int)((int32_t)(ui->tx - r.x) * KEYS_ACROSS / r.w);
      if (ui->tx >= r.x && k < chars) hit = k;
    } else if (grid && row == 4) {
      hit = chars + (int)clamp32((int32_t)(ui->tx - r.x) * KEY_EXTRAS / r.w, 0, KEY_EXTRAS - 1);
    } else if (strip && ui->ty < board + ROW) {
      hit = (ui->key_at + (ui->tx - r.x) / 9 - slots / 2 + total * 2) % total;
    }
    if (hit >= 0) ui->key_at = (int16_t)hit;
  }
  bool changed_text = false;
  if (hit >= 0 && hit < chars) changed_text = type_key(s, size, set[hit]);
  if (hit == chars + KEY_SPACE) changed_text = type_key(s, size, ' ');
  if (hit == chars + KEY_DELETE) changed_text = type_key(s, size, 8);
  if (hit == chars + KEY_DONE) close = true;
  if (hit == chars + KEY_PAGE) {
    ui->key_page = (uint8_t)((ui->key_page + 1) % 3);
    set = key_set(ui->key_page, grid);
    chars = length_of(set);
    total = chars + KEY_EXTRAS;
    ui->key_at = (int16_t)(chars + KEY_PAGE);
  }
  for (int i = 0; live && i < ui->typed_n; i++) {
    if (ui->typed[i] == 13)
      close = true;
    else
      changed_text = type_key(s, size, ui->typed[i]) || changed_text;
  }
  if (live) ui->typed_n = 0;
  if (changed_text) event = HP_CHANGED;
  if (live && close) {
    ui->typing = 0;
    ui->edit = 0;
    if (ui->typed_from != hash_text(s)) event = HP_COMMITTED;
    live = grid = strip = false;
    ui->again = true;
  }
  if (level) {
    const char *tail = s && size ? s : "";
    int pad = level == 3 || (live && field == 13) ? 3 : 0, space = r.w - 2 * pad - (live ? 4 : 0);
    bool inline_key = live && !grid && !strip;
    if (inline_key) space -= 7;
    while (*tail && text_w(ui, tail) > space) {
      tail++;
      while (((uint8_t)*tail & 0xC0u) == 0x80u) tail++;
    }
    if (named) {
      int now = ui->mirror;
      ui->mirror = (int16_t)mirror;
      label_text(ui, whole.x, r.y, label, r.w, live && !grid);
      ui->mirror = (int16_t)now;
    }
    if (pad) box(ui, r.x, y, r.w, 13, edge_of(NO_INK, live ? ink : HP_MUTED, 0));
    int ty = y + (field - TH) / 2, tw = text_w(ui, tail);
    text(ui, r.x + pad, ty, type_of(1, HP_INK), tail, space);
    int caret = r.x + pad + tw + (tw ? 2 : 0);
    if (!live && !pad && !*tail) solid(ui, r.x, y + TH - 1, imin(r.w, 11), 1);
    if (live && !inline_key) fill(ui, caret, ty - 1, 1, TH + 2, ink);
    char one[2] = {0, 0};
    if (inline_key) {
      slots = 1;
      strip = true;
    }
    if (strip) {
      for (int i = 0; i < slots; i++) {
        int k = (ui->key_at + i - slots / 2 + total * 2) % total;
        one[0] = k < chars ? set[k] : 0;
        hp_rect spot = inline_key ? rect(caret, ty - 1, 7, field == TH ? TH : TH + 2) : rect(r.x + i * 9, board, 9, ROW);
        draw_key(ui, spot, one[0] ? one : signs[k - chars], one[0] != 0, i == slots / 2, ink);
      }
    }
    if (grid) {
      for (int i = 0; i < total; i++) {
        bool extra = i >= chars, lit = (keys && i == ui->key_at) || i == hit;
        int gap = extra ? 2 : 0, across = extra ? KEY_EXTRAS : KEYS_ACROSS, col = extra ? i - chars : i % KEYS_ACROSS;
        int left = col * (r.w + gap) / across, wide = (col + 1) * (r.w + gap) / across - left - (extra ? 2 : 1);
        hp_rect k = rect(r.x + left, board + (extra ? 4 : i / KEYS_ACROSS) * pitch, wide, pitch - 1);
        if (extra && !lit && pitch >= ROW + 4) well(ui, k.x, k.y, k.w, k.h, 0);
        one[0] = extra ? 0 : set[i];
        draw_key(ui, k, extra ? extras[col ? col + 2 : ui->key_page % 3] : one, 1, lit, ink);
      }
    }
    set_parts(ui, level, HP_PART_VALUE, HP_PART_LABEL, HP_PART_GRAPHIC);
  }
  char said[2] = {0, 0};
  if (live && keys) {
    int k = ui->key_at;
    said[0] = k < chars ? set[k] : 0;
    w.tail = said[0] ? said : extras[k > chars ? k - chars + 2 : ui->key_page % 3];
  }
  w.edit = live;
  finish(ui, &w, HP_IS_FIELD, s, 0, 0, 0);
  return event;
}

SHARED hp_panel make_panel(int w, int h, int format, int flags) {
  hp_panel p;
  p.w = (int16_t)w;
  p.h = (int16_t)h;
  p.format = (uint8_t)format;
  p.flags = (uint8_t)flags;
  p.zoom = 1;
  p.align = 1;
  p.partial_limit = 0;
  p.settle_ms = 0;
  p.full_every_ms = 0;
  p.live_every_ms = 0;
  p.rest_ms = 0;
  p.renew_ms = 0;
  p.palette = NULL;
  p.flush = NULL;
  p.refresh = NULL;
  p.busy = NULL;
  p.tell = NULL;
  p.user = NULL;
  return p;
}

SHARED hp_panel make_epd(int w, int h, int zoom) {
  hp_panel p = make_panel(w, h, HP_FMT_1H, HP_PAPER_IS_1 | HP_BISTABLE | HP_OLD_PLANE);
  p.zoom = (uint8_t)zoom;
  p.align = 8;
  p.partial_limit = 20;
  p.settle_ms = 400;
  p.full_every_ms = 3600000u;
  p.live_every_ms = 30000u;
  p.renew_ms = RENEW_MS;
  return p;
}

hp_panel hp_panel_oled_128x64(void) { return make_panel(128, 64, HP_FMT_1V, 0); }
hp_panel hp_panel_oled_128x32(void) { return make_panel(128, 32, HP_FMT_1V, 0); }
hp_panel hp_panel_oled_72x40(void) { return make_panel(72, 40, HP_FMT_1V, 0); }
hp_panel hp_panel_oled_64x48(void) { return make_panel(64, 48, HP_FMT_1V, 0); }
hp_panel hp_panel_epd_212x104(void) { return make_epd(212, 104, 1); }
hp_panel hp_panel_epd_250x122(void) { return make_epd(250, 122, 1); }
hp_panel hp_panel_epd_296x128(void) { return make_epd(296, 128, 1); }
hp_panel hp_panel_epd_400x300(void) { return make_epd(400, 300, 1); }
hp_panel hp_panel_epd_800x480(void) { return make_epd(800, 480, 2); }

hp_panel hp_panel_epd_bwr_296x128(void) {
  hp_panel p = make_epd(296, 128, 1);
  p.format = HP_FMT_BWR;
  p.flags = HP_PAPER_IS_1 | HP_BISTABLE | HP_FULL_ONLY;
  p.live_every_ms = 300000u;
  p.rest_ms = REST_MS;
  return p;
}

hp_panel hp_panel_tft_240x135(void) { return make_panel(240, 135, HP_FMT_565, 0); }
hp_panel hp_panel_tft_320x240(void) { return make_panel(320, 240, HP_FMT_565, 0); }

hp_panel hp_panel_web(int w, int h, int zoom) {
  hp_panel p = make_panel(w, h, HP_FMT_IDX8, 0);
  p.zoom = (uint8_t)clamp32(zoom, 1, 8);
  return p;
}

hp_panel hp_panel_epd_bwry_250x122(void) {
  hp_panel p = make_epd(250, 122, 1);
  p.format = HP_FMT_2I;
  p.flags = HP_BISTABLE | HP_FULL_ONLY;
  p.palette = hp_colors_bwry;
  p.live_every_ms = 600000u;
  p.rest_ms = REST_MS;
  return p;
}

hp_panel hp_panel_epd_e6_800x480(void) {
  hp_panel p = hp_panel_epd_bwry_250x122();
  p.w = 800;
  p.h = 480;
  p.zoom = 2;
  p.format = HP_FMT_4I;
  p.palette = hp_colors_e6;
  return p;
}

const uint16_t hp_colors_bwry[HP_INKS] = {1, 0, HP_DITHER, 1, HP_DITHER, 2, 3, HP_DITHER};
const uint16_t hp_colors_e6[HP_INKS] = {1, 0, HP_DITHER, 1, 5, 6, 3, 3};
const uint16_t hp_theme_light[HP_INKS] = {HP_RGB(244, 244, 240), HP_RGB(18, 20, 24),    HP_RGB(92, 96, 106),
                                          HP_RGB(222, 223, 220), HP_RGB(44, 84, 204),   HP_RGB(8, 108, 70),
                                          HP_RGB(176, 40, 32),   HP_RGB(156, 52, 130)};
const uint16_t hp_theme_amber[HP_INKS] = {HP_RGB(12, 8, 2),     HP_RGB(255, 190, 80), HP_RGB(176, 122, 48),
                                          HP_RGB(38, 26, 8),    HP_RGB(255, 160, 40), HP_RGB(255, 214, 130),
                                          HP_RGB(255, 96, 48),  HP_RGB(255, 236, 190)};
const uint16_t hp_theme_dark[HP_INKS] = {HP_RGB(7, 7, 10),      HP_RGB(240, 239, 230), HP_RGB(146, 149, 160),
                                         HP_RGB(27, 28, 35),    HP_RGB(130, 164, 255), HP_RGB(108, 221, 170),
                                         HP_RGB(240, 104, 92),  HP_RGB(226, 150, 210)};
