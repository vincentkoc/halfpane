#include "bistable.h"

enum { OP_FILL, OP_FRAME, OP_LINE, OP_CIRCLE, OP_MARK, OP_TEXT, OP_SPARK, OP_TICKS };
enum { BOX_ONE, BOX_ROWS, BOX_COLS, BOX_AUTO };
enum { KIND_VALUE, KIND_METER, KIND_FADER, KIND_SCALE };
enum { BUTTON_UP, BUTTON_DOWN, BUTTON_HELD };

#define TW 6
#define TH 7
#define ROW 9
#define LONG_PRESS_MS 500u

static const uint8_t font5[97][7] = {
    {0, 0, 0, 0, 0, 0, 0},
    {0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04},
    {0x0A, 0x0A, 0x0A, 0x00, 0x00, 0x00, 0x00},
    {0x0A, 0x0A, 0x1F, 0x0A, 0x1F, 0x0A, 0x0A},
    {0x04, 0x0F, 0x14, 0x0E, 0x05, 0x1E, 0x04},
    {0x18, 0x19, 0x02, 0x04, 0x08, 0x13, 0x03},
    {0x0C, 0x12, 0x14, 0x08, 0x15, 0x12, 0x0D},
    {0x04, 0x04, 0x04, 0x00, 0x00, 0x00, 0x00},
    {0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02},
    {0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08},
    {0x00, 0x04, 0x15, 0x0E, 0x15, 0x04, 0x00},
    {0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00},
    {0x00, 0x00, 0x00, 0x00, 0x0C, 0x04, 0x08},
    {0x00, 0x00, 0x00, 0x0E, 0x00, 0x00, 0x00},
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C},
    {0x00, 0x01, 0x02, 0x04, 0x08, 0x10, 0x00},
    {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E},
    {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E},
    {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F},
    {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E},
    {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02},
    {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E},
    {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E},
    {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08},
    {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E},
    {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C},
    {0x00, 0x0C, 0x0C, 0x00, 0x0C, 0x0C, 0x00},
    {0x00, 0x0C, 0x0C, 0x00, 0x0C, 0x04, 0x08},
    {0x02, 0x04, 0x08, 0x10, 0x08, 0x04, 0x02},
    {0x00, 0x00, 0x1F, 0x00, 0x1F, 0x00, 0x00},
    {0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08},
    {0x0E, 0x11, 0x01, 0x02, 0x04, 0x00, 0x04},
    {0x0E, 0x11, 0x01, 0x0D, 0x15, 0x15, 0x0E},
    {0x0E, 0x11, 0x11, 0x11, 0x1F, 0x11, 0x11},
    {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E},
    {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E},
    {0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C},
    {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F},
    {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10},
    {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F},
    {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11},
    {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E},
    {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C},
    {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11},
    {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F},
    {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11},
    {0x11, 0x11, 0x19, 0x15, 0x13, 0x11, 0x11},
    {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E},
    {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10},
    {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D},
    {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11},
    {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E},
    {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04},
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E},
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04},
    {0x11, 0x11, 0x11, 0x15, 0x15, 0x15, 0x0A},
    {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11},
    {0x11, 0x11, 0x11, 0x0A, 0x04, 0x04, 0x04},
    {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F},
    {0x0E, 0x08, 0x08, 0x08, 0x08, 0x08, 0x0E},
    {0x00, 0x10, 0x08, 0x04, 0x02, 0x01, 0x00},
    {0x0E, 0x02, 0x02, 0x02, 0x02, 0x02, 0x0E},
    {0x04, 0x0A, 0x11, 0x00, 0x00, 0x00, 0x00},
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1F},
    {0x08, 0x04, 0x02, 0x00, 0x00, 0x00, 0x00},
    {0x00, 0x00, 0x0E, 0x01, 0x0F, 0x11, 0x0F},
    {0x10, 0x10, 0x16, 0x19, 0x11, 0x11, 0x1E},
    {0x00, 0x00, 0x0E, 0x10, 0x10, 0x11, 0x0E},
    {0x01, 0x01, 0x0D, 0x13, 0x11, 0x11, 0x0F},
    {0x00, 0x00, 0x0E, 0x11, 0x1F, 0x10, 0x0E},
    {0x06, 0x09, 0x08, 0x1C, 0x08, 0x08, 0x08},
    {0x00, 0x0F, 0x11, 0x11, 0x0F, 0x01, 0x0E},
    {0x10, 0x10, 0x16, 0x19, 0x11, 0x11, 0x11},
    {0x04, 0x00, 0x0C, 0x04, 0x04, 0x04, 0x0E},
    {0x02, 0x00, 0x06, 0x02, 0x02, 0x12, 0x0C},
    {0x10, 0x10, 0x12, 0x14, 0x18, 0x14, 0x12},
    {0x0C, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E},
    {0x00, 0x00, 0x1A, 0x15, 0x15, 0x11, 0x11},
    {0x00, 0x00, 0x16, 0x19, 0x11, 0x11, 0x11},
    {0x00, 0x00, 0x0E, 0x11, 0x11, 0x11, 0x0E},
    {0x00, 0x00, 0x1E, 0x11, 0x1E, 0x10, 0x10},
    {0x00, 0x00, 0x0D, 0x13, 0x0F, 0x01, 0x01},
    {0x00, 0x00, 0x16, 0x19, 0x10, 0x10, 0x10},
    {0x00, 0x00, 0x0E, 0x10, 0x0E, 0x01, 0x1E},
    {0x08, 0x08, 0x1C, 0x08, 0x08, 0x09, 0x06},
    {0x00, 0x00, 0x11, 0x11, 0x11, 0x13, 0x0D},
    {0x00, 0x00, 0x11, 0x11, 0x11, 0x0A, 0x04},
    {0x00, 0x00, 0x11, 0x11, 0x15, 0x15, 0x0A},
    {0x00, 0x00, 0x11, 0x0A, 0x04, 0x0A, 0x11},
    {0x00, 0x00, 0x11, 0x11, 0x0F, 0x01, 0x0E},
    {0x00, 0x00, 0x1F, 0x02, 0x04, 0x08, 0x1F},
    {0x02, 0x04, 0x04, 0x08, 0x04, 0x04, 0x02},
    {0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04},
    {0x08, 0x04, 0x04, 0x02, 0x04, 0x04, 0x08},
    {0x00, 0x00, 0x08, 0x15, 0x02, 0x00, 0x00},
    {0x0C, 0x12, 0x12, 0x0C, 0x00, 0x00, 0x00},
    {0x00, 0x00, 0x11, 0x11, 0x13, 0x1D, 0x10}};

static const uint16_t font3[65] = {
    000000, 022202, 055000, 057575, 036362, 051245, 025253, 022000, 012221, 042224, 052500,
    002720, 000024, 000700, 000002, 011244, 075557, 026227, 071747, 071717, 055711, 074717,
    074757, 071111, 075757, 075717, 002020, 002024, 012421, 007070, 042124, 071202, 075543,
    025755, 065656, 034443, 065556, 074647, 074644, 034553, 055755, 072227, 011152, 055655,
    044447, 057755, 065555, 025552, 065644, 025563, 065655, 034216, 072222, 055557, 055552,
    055775, 055255, 055222, 071247, 064446, 044211, 062226, 025000, 000007, 025200};

static const uint8_t quarter_sine[65] = {
    0,   6,   13,  19,  25,  31,  37,  44,  50,  56,  62,  68,  74,  80,  86,  92,  98,
    103, 109, 115, 120, 126, 131, 136, 142, 147, 152, 157, 162, 167, 171, 176, 180, 185,
    189, 193, 197, 201, 205, 208, 212, 215, 219, 222, 225, 228, 231, 233, 236, 238, 240,
    242, 244, 246, 247, 249, 250, 251, 252, 253, 254, 254, 255, 255, 255};

static const uint16_t default_palette[BI_INKS] = {0x0841, 0xF79D, 0x7BCF, 0x18C3,
                                                  0x8D3F, 0x6EF5, 0xEB2B, 0xE4B9};

static int imin(int a, int b) { return a < b ? a : b; }
static int imax(int a, int b) { return a > b ? a : b; }

static int32_t clamp32(int32_t v, int32_t lo, int32_t hi) {
  if (v > hi) v = hi;
  return v < lo ? lo : v;
}

static bi_rect rect(int x, int y, int w, int h) {
  bi_rect r;
  r.x = (int16_t)x;
  r.y = (int16_t)y;
  r.w = (int16_t)imax(w, 0);
  r.h = (int16_t)imax(h, 0);
  return r;
}

static bi_rect meet(bi_rect a, bi_rect b) {
  int x = imax(a.x, b.x), y = imax(a.y, b.y);
  return rect(x, y, imin(a.x + a.w, b.x + b.w) - x, imin(a.y + a.h, b.y + b.h) - y);
}

static bool empty(bi_rect r) { return r.w <= 0 || r.h <= 0; }

static bi_rect join(bi_rect a, bi_rect b) {
  if (empty(a)) return b;
  if (empty(b)) return a;
  int x = imin(a.x, b.x), y = imin(a.y, b.y);
  return rect(x, y, imax(a.x + a.w, b.x + b.w) - x, imax(a.y + a.h, b.y + b.h) - y);
}

static bool same_rect(bi_rect a, bi_rect b) {
  return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h;
}

static bool inside(bi_rect r, int x, int y) {
  return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h;
}

static uint32_t hash_byte(uint32_t h, unsigned v) { return (h ^ (v & 255u)) * 16777619u; }

static uint32_t hash_16(uint32_t h, unsigned v) { return hash_byte(hash_byte(h, v), v >> 8); }

static int sine(int a) {
  a &= 255;
  int k = a & 127;
  int v = k <= 64 ? quarter_sine[k] : quarter_sine[128 - k];
  return a < 128 ? v : -v;
}

static int scale_to(int32_t v, int32_t lo, int32_t hi, int len) {
  if (hi <= lo || len <= 0) return 0;
  uint32_t span = (uint32_t)hi - (uint32_t)lo;
  uint32_t d = (uint32_t)clamp32(v, lo, hi) - (uint32_t)lo;
  while (span > 0xFFFFu) {
    span >>= 1;
    d >>= 1;
  }
  return (int)(d * (uint32_t)len / span);
}

static int32_t scale_from(int p, int len, int32_t lo, int32_t hi, int32_t step) {
  if (hi <= lo || len <= 0) return lo;
  uint32_t n = (uint32_t)clamp32(p, 0, len), l = (uint32_t)len;
  uint32_t span = (uint32_t)hi - (uint32_t)lo;
  uint32_t d = n * (span / l) + n * (span % l) / l;
  uint32_t s = step > 0 ? (uint32_t)step : 1u;
  if (n < l) d = (d + s / 2) / s * s;
  if (d > span) d = span;
  return (int32_t)((uint32_t)lo + d);
}

static int next_glyph(const char **p) {
  const uint8_t *s = (const uint8_t *)*p;
  if (!*s) return -1;
  int c = *s++;
  int g = '?' - 32;
  if (c >= 32 && c < 127) {
    g = c - 32;
  } else if (c >= 0xC0) {
    if (c == 0xC2 && *s == 0xB0) g = 95;
    if (c == 0xC2 && *s == 0xB5) g = 96;
    while ((*s & 0xC0) == 0x80) s++;
  }
  *p = (const char *)s;
  return g;
}

static int glyphs(const char *s) {
  int n = 0;
  if (!s) return 0;
  while (next_glyph(&s) >= 0) n++;
  return n;
}

static int text_w(const char *s) { return imax(glyphs(s) * TW - 1, 0); }
static int tiny_w(const char *s) { return imax(glyphs(s) * 4 - 1, 0); }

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
  int stride, bx, by, x0, y0, x1, y1, zoom;
  uint8_t format, plane;
  bool invert;
} raster;

static bool pattern(int ink, int x, int y) {
  switch (ink) {
    case BI_INK:
    case BI_C: return true;
    case BI_MUTED: return ((x + 2 * y) & 3) == 0;
    case BI_A: return ((x + y) & 1) == 0;
    case BI_B: return ((x + y) & 3) != 0;
    case BI_D: return (y & 1) == 0;
    default: return false;
  }
}

static int gray(int ink, int x, int y, bool fill) {
  if (ink == BI_PAPER || ink == BI_GROUND) return 0;
  if (ink == BI_INK || ink == BI_C) return 3;
  if (!fill) return ink == BI_MUTED ? 2 : 3;
  if (ink == BI_MUTED) return 1;
  if (ink == BI_A) return 2;
  return pattern(ink, x, y) ? 3 : 1;
}

static void pixel(const raster *r, int X, int Y, int ink, int x, int y, bool fill) {
  int cx = X - r->bx, cy = Y - r->by;
  switch (r->format) {
    case BI_FMT_1H:
    case BI_FMT_BWR:
    case BI_FMT_1V: {
      bool on = fill ? pattern(ink, x, y) : ink != BI_PAPER && ink != BI_GROUND;
      bool invert = r->invert;
      if (r->format == BI_FMT_BWR) {
        if (r->plane == BI_PLANE_RED) {
          on = ink == BI_C;
          invert = false;
        } else if (ink == BI_C) {
          on = false;
        }
      }
      uint8_t *p, m;
      if (r->format == BI_FMT_1V) {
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
      break;
    }
    case BI_FMT_2H: {
      int v = gray(ink, x, y, fill);
      if (r->invert) v = 3 - v;
      uint8_t *p = r->px + cy * r->stride + (cx >> 2);
      int shift = 6 - 2 * (cx & 3);
      *p = (uint8_t)((*p & ~(3 << shift)) | (v << shift));
      break;
    }
    case BI_FMT_565: {
      uint8_t *p = r->px + cy * r->stride + cx * 2;
      p[0] = (uint8_t)(r->palette[ink] >> 8);
      p[1] = (uint8_t)r->palette[ink];
      break;
    }
    default: r->px[cy * r->stride + cx] = (uint8_t)ink; break;
  }
}

static void block(const raster *r, int x, int y, int w, int h, int ink, bool fill) {
  int z = r->zoom;
  int x0 = imax(x * z, r->x0), x1 = imin((x + w) * z, r->x1);
  int y0 = imax(y * z, r->y0), y1 = imin((y + h) * z, r->y1);
  if (x0 >= x1 || y0 >= y1) return;
  if (z == 1) {
    for (int Y = y0; Y < y1; Y++)
      for (int X = x0; X < x1; X++) pixel(r, X, Y, ink, X, Y, fill);
    return;
  }
  for (int Y = y0; Y < y1; Y++)
    for (int X = x0; X < x1; X++) pixel(r, X, Y, ink, X / z, Y / z, fill);
}

static void dot(const raster *r, int x, int y, int ink) { block(r, x, y, 1, 1, ink, false); }

static void draw_line(const raster *r, int x0, int y0, int x1, int y1, int ink) {
  int dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y0 - y1 : y1 - y0;
  int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy;
  for (;;) {
    dot(r, x0, y0, ink);
    if (x0 == x1 && y0 == y1) return;
    int e2 = 2 * e;
    if (e2 >= dy) {
      e += dy;
      x0 += sx;
    }
    if (e2 <= dx) {
      e += dx;
      y0 += sy;
    }
  }
}

static void draw_circle(const raster *r, int cx, int cy, int radius, int ink, bool solid) {
  int x = radius, y = 0, e = 1 - radius;
  while (x >= y) {
    if (solid) {
      block(r, cx - x, cy - y, 2 * x + 1, 1, ink, true);
      block(r, cx - x, cy + y, 2 * x + 1, 1, ink, true);
      block(r, cx - y, cy - x, 2 * y + 1, 1, ink, true);
      block(r, cx - y, cy + x, 2 * y + 1, 1, ink, true);
    } else {
      dot(r, cx + x, cy + y, ink);
      dot(r, cx - x, cy + y, ink);
      dot(r, cx + x, cy - y, ink);
      dot(r, cx - x, cy - y, ink);
      dot(r, cx + y, cy + x, ink);
      dot(r, cx - y, cy + x, ink);
      dot(r, cx + y, cy - x, ink);
      dot(r, cx - y, cy - x, ink);
    }
    y++;
    if (e < 0) {
      e += 2 * y + 1;
    } else {
      x--;
      e += 2 * (y - x) + 1;
    }
  }
}

static void draw_mark(const raster *r, int x, int y, int s, int mark, int ink) {
  switch (mark) {
    case BI_MARK_SQUARE: block(r, x - s + 1, y - s + 1, 2 * s - 1, 2 * s - 1, ink, false); break;
    case BI_MARK_DIAMOND:
      for (int d = -s; d <= s; d++) {
        int k = s - (d < 0 ? -d : d);
        block(r, x - k, y + d, 2 * k + 1, 1, ink, false);
        if (k > 1) block(r, x - k + 1, y + d, 2 * k - 1, 1, BI_PAPER, false);
      }
      break;
    case BI_MARK_PLUS:
      block(r, x - s, y, 2 * s + 1, 1, ink, false);
      block(r, x, y - s, 1, 2 * s + 1, ink, false);
      break;
    case BI_MARK_CROSS:
      for (int d = -s; d <= s; d++) {
        dot(r, x + d, y + d, ink);
        dot(r, x + d, y - d, ink);
      }
      break;
    default: block(r, x, y - s, 1, 2 * s + 1, ink, false); break;
  }
}

static void draw_text(const raster *r, const bi_cmd *c, const uint8_t *codes) {
  int x = c->x;
  for (int i = 0; i < c->len; i++) {
    int g = codes[i];
    if (c->a == 0) {
      if (g == 96) g = 'U' - 32;
      if (g > 64 && g < 91) g -= 32;
      if (g == 95) g = 64;
      if (g > 64) g = '-' - 32;
      for (int row = 0; row < 5; row++)
        for (int col = 0; col < 3; col++)
          if (font3[g] >> (14 - row * 3 - col) & 1) dot(r, x + col, c->y + row, c->ink);
      x += 4;
    } else {
      for (int row = 0; row < TH; row++)
        for (int col = 0; col < 5; col++)
          if (font5[g][row] >> (4 - col) & 1)
            block(r, x + col * c->a, c->y + row * c->a, c->a, c->a, c->ink, false);
      x += TW * c->a;
    }
  }
}

static int spark_y(const bi_cmd *c, const uint8_t *data, int col) {
  if (c->len < 2 || c->w < 2) return data[0];
  int32_t pos = (int32_t)col * (c->len - 1);
  int i = (int)(pos / (c->w - 1)), f = (int)(pos % (c->w - 1));
  if (i >= c->len - 1) return data[c->len - 1];
  return data[i] + (data[i + 1] - data[i]) * f / (c->w - 1);
}

static void draw_spark(const raster *r, const bi_cmd *c, const uint8_t *data) {
  int before = spark_y(c, data, 0), base = c->y + c->h;
  for (int col = 0; col < c->w; col++) {
    int now = spark_y(c, data, col);
    int hi = imax(before, now), lo = imin(before, now);
    if (hi > lo && now > before) lo++;
    if (hi > lo && now < before) hi--;
    int top = base - 1 - hi;
    block(r, c->x + col, base - 1 - lo, 1, lo + 1, c->a, true);
    block(r, c->x + col, top, 1, hi - lo + 1, c->ink, false);
    before = now;
  }
}

static void draw_command(const raster *r, const bi_cmd *c, const uint8_t *arena) {
  switch (c->op) {
    case OP_FILL: block(r, c->x, c->y, c->w, c->h, c->ink, true); break;
    case OP_FRAME:
      block(r, c->x, c->y, c->w, 1, c->ink, false);
      block(r, c->x, c->y + c->h - 1, c->w, 1, c->ink, false);
      block(r, c->x, c->y, 1, c->h, c->ink, false);
      block(r, c->x + c->w - 1, c->y, 1, c->h, c->ink, false);
      break;
    case OP_LINE: draw_line(r, c->x, c->y, c->w, c->h, c->ink); break;
    case OP_CIRCLE: draw_circle(r, c->x, c->y, c->w, c->ink, c->a != 0); break;
    case OP_MARK: draw_mark(r, c->x, c->y, c->b, c->a, c->ink); break;
    case OP_TEXT: draw_text(r, c, arena + c->data); break;
    case OP_SPARK: draw_spark(r, c, arena + c->data); break;
    case OP_TICKS:
      for (int i = 0; i <= c->a; i++) {
        bool major = i == 0 || i == c->a || i * 2 == c->a;
        int h = major ? c->h : imax(c->h - 2, 1);
        block(r, c->x + i * (c->w - 1) / c->a, c->y, 1, h, c->ink, false);
      }
      break;
    default: break;
  }
}

static int row_bytes(int format, int w) {
  switch (format) {
    case BI_FMT_1H:
    case BI_FMT_BWR: return (w + 7) / 8;
    case BI_FMT_2H: return (w + 3) / 4;
    case BI_FMT_565: return w * 2;
    default: return w;
  }
}

static int zoom_of(const bi_panel *p) { return p->zoom ? p->zoom : 1; }

static bi_rect physical(const bi_ui *ui, bi_rect r) {
  if (empty(r)) return r;
  const bi_panel *p = ui->panel;
  int z = zoom_of(p), ax = imax(p->align, 1), ay = imax(ax, p->format == BI_FMT_1V ? 8 : 1);
  int least = p->format == BI_FMT_1H || p->format == BI_FMT_BWR ? 8 : p->format == BI_FMT_2H ? 4 : 1;
  ax = imax(ax, least);
  int x0 = r.x * z / ax * ax, y0 = r.y * z / ay * ay;
  int x1 = ((r.x + r.w) * z + ax - 1) / ax * ax, y1 = ((r.y + r.h) * z + ay - 1) / ay * ay;
  return rect(x0, y0, imin(x1, p->w) - x0, imin(y1, p->h) - y0);
}

static void paint(bi_ui *ui, bi_rect area, int plane) {
  const bi_panel *p = ui->panel;
  if (empty(area) || !p->flush || !ui->strip_len) return;
  int unit = p->format == BI_FMT_1V ? 8 : 1;
  int stride = row_bytes(p->format, area.w);
  int lines = imin((int)(ui->strip_len / (uint32_t)stride), 4096) * unit;
  if (p->align > 1 && lines > p->align) lines -= lines % p->align;
  const bi_cmd *cmds = (const bi_cmd *)(const void *)ui->arena;
  raster r;
  r.px = ui->strip;
  r.palette = p->palette ? p->palette : default_palette;
  r.stride = stride;
  r.zoom = zoom_of(p);
  r.format = p->format;
  r.plane = (uint8_t)plane;
  r.invert = (p->flags & BI_PAPER_IS_1) != 0;
  for (int y = area.y; y < area.y + area.h; y += lines) {
    bi_rect band = rect(area.x, y, area.w, imin(lines, area.y + area.h - y));
    size_t len = (size_t)stride * (size_t)((band.h + unit - 1) / unit);
    r.bx = band.x;
    r.by = band.y;
    if (p->format == BI_FMT_565) {
      for (size_t i = 0; i + 1 < len; i += 2) {
        r.px[i] = (uint8_t)(r.palette[0] >> 8);
        r.px[i + 1] = (uint8_t)r.palette[0];
      }
    } else {
      bool ones = r.invert && plane != BI_PLANE_RED && p->format != BI_FMT_IDX8;
      for (size_t i = 0; i < len; i++) r.px[i] = ones ? 0xFF : 0;
    }
    for (int i = 0; i < ui->item_n; i++) {
      const bi_item *it = &ui->items[i];
      int z = r.zoom;
      r.x0 = imax(it->r.x * z, band.x);
      r.y0 = imax(it->r.y * z, band.y);
      r.x1 = imin((it->r.x + it->r.w) * z, band.x + band.w);
      r.y1 = imin((it->r.y + it->r.h) * z, band.y + band.h);
      if (r.x0 >= r.x1 || r.y0 >= r.y1) continue;
      int last = i + 1 < ui->item_n ? ui->items[i + 1].cmd : ui->cmd_n;
      for (int c = it->cmd; c < last; c++) draw_command(&r, &cmds[c], ui->arena);
    }
    p->flush(p->user, &band, ui->strip, len, plane);
  }
}

static void paint_new(bi_ui *ui, bi_rect area) {
  paint(ui, area, BI_PLANE_NEW);
  if (ui->panel->format == BI_FMT_BWR) paint(ui, area, BI_PLANE_RED);
}

static void fail(bi_ui *ui, int code) {
  if (!ui->error) ui->error = (uint8_t)code;
}

static bi_cmd *emit(bi_ui *ui, int op, int ink, int x, int y, int w, int h) {
  if (!ui->recording || ui->error == BI_ERR_MEMORY) return NULL;
  if (((uint32_t)ui->cmd_n + 1) * sizeof(bi_cmd) + ui->bytes > ui->arena_len) {
    fail(ui, BI_ERR_MEMORY);
    return NULL;
  }
  bi_cmd *c = &((bi_cmd *)(void *)ui->arena)[ui->cmd_n++];
  c->op = (uint8_t)op;
  c->ink = (uint8_t)ink;
  c->a = c->b = 0;
  c->x = (int16_t)x;
  c->y = (int16_t)y;
  c->w = (int16_t)w;
  c->h = (int16_t)h;
  c->data = c->len = 0;
  return c;
}

static uint8_t *attach(bi_ui *ui, bi_cmd *c, int len) {
  if (!c) return NULL;
  if ((uint32_t)ui->cmd_n * sizeof(bi_cmd) + ui->bytes + (uint32_t)len > ui->arena_len) {
    ui->cmd_n--;
    fail(ui, BI_ERR_MEMORY);
    return NULL;
  }
  ui->bytes += (uint32_t)len;
  c->data = (uint16_t)(ui->arena_len - ui->bytes);
  c->len = (uint16_t)len;
  return ui->arena + c->data;
}

static void fill(bi_ui *ui, int x, int y, int w, int h, int ink) {
  if (w > 0 && h > 0) emit(ui, OP_FILL, ink, x, y, w, h);
}

static void frame(bi_ui *ui, int x, int y, int w, int h, int ink) {
  if (w > 0 && h > 0) emit(ui, OP_FRAME, ink, x, y, w, h);
}

static void line(bi_ui *ui, int x0, int y0, int x1, int y1, int ink) {
  emit(ui, OP_LINE, ink, x0, y0, x1, y1);
}

static void circle(bi_ui *ui, int x, int y, int radius, int ink, bool solid) {
  bi_cmd *c = radius > 0 ? emit(ui, OP_CIRCLE, ink, x, y, radius, 0) : NULL;
  if (c) c->a = solid;
}

static void mark(bi_ui *ui, int x, int y, int size, int kind, int ink) {
  bi_cmd *c = emit(ui, OP_MARK, ink, x, y, 0, 0);
  if (!c) return;
  c->a = (uint8_t)kind;
  c->b = (uint8_t)size;
}

static void ticks(bi_ui *ui, int x, int y, int w, int h, int n, int ink) {
  bi_cmd *c = n > 0 ? emit(ui, OP_TICKS, ink, x, y, w, h) : NULL;
  if (c) c->a = (uint8_t)n;
}

static void text(bi_ui *ui, int x, int y, int size, int ink, const char *s, int max_w) {
  int advance = size ? TW * size : 4, space = size ? size : 1;
  int n = imin(glyphs(s), (max_w + space) / advance);
  if (n <= 0) return;
  uint8_t *out = attach(ui, emit(ui, OP_TEXT, ink, x, y, 0, 0), n);
  if (!out) return;
  ((bi_cmd *)(void *)ui->arena)[ui->cmd_n - 1].a = (uint8_t)size;
  for (int i = 0; i < n; i++) out[i] = (uint8_t)next_glyph(&s);
}

static void number(bi_ui *ui, int x, int y, int size, int ink, const char *s, int max_w) {
  int need = size ? glyphs(s) * TW * size - size : tiny_w(s);
  if (need <= max_w)
    text(ui, x, y, size, ink, s, max_w);
  else
    text(ui, x, y, 0, ink, "#", max_w);
}

static void label_text(bi_ui *ui, int x, int y, const char *s, int max_w, bool inverse, int ink) {
  int w = imin(text_w(s), max_w);
  if (inverse) {
    fill(ui, x - 1, y - 1, w + 2, ROW, BI_INK);
    ink = BI_PAPER;
  }
  text(ui, x, y, 1, ink, s, max_w);
}

static bi_box *top(bi_ui *ui) { return &ui->stack[ui->depth - 1]; }

static bi_box *push(bi_ui *ui, bi_rect r, int kind, int n, uint32_t id) {
  static const bi_box zero = {{0, 0, 0, 0}, 0, 0, 0, 0, 0, 0, {0}, 0, 0, 0, 0, 0, 0, false};
  if (ui->depth >= BI_MAX_DEPTH) {
    fail(ui, BI_ERR_LAYOUT);
    return NULL;
  }
  bi_box *b = &ui->stack[ui->depth++];
  *b = zero;
  b->r = r;
  b->kind = (uint8_t)kind;
  b->n = (uint8_t)clamp32(n, 0, 255);
  b->id = id;
  int least = imin(ui->panel->w, ui->panel->h) / zoom_of(ui->panel);
  b->gap = least < 80 ? 3 : least < 200 ? 6 : 10;
  if (n < 0 || n > 255) fail(ui, BI_ERR_LAYOUT);
  return b;
}

static bi_rect cell(const bi_ui *ui, const bi_box *b) {
  bi_rect none = {0, 0, 0, 0};
  int i = b->i;
  if (i >= b->n || empty(b->r)) return none;
  if (b->kind == BOX_ONE) return b->r;
  if (b->kind == BOX_AUTO) {
    int cols = b->cols, rows = b->fixed;
    if (b->cap) {
      if (i / b->cap != ui->pages[b->pager]) return none;
      i %= b->cap;
    }
    int row = i / cols, col = i % cols, across = cols;
    if (!b->cap && row == rows - 1) across = b->n - row * cols;
    int W = b->r.w + b->gap, H = b->r.h + b->gap;
    int x = col * W / across, y = row * H / rows;
    return rect(b->r.x + x, b->r.y + y, (col + 1) * W / across - b->gap - x,
                (row + 1) * H / rows - b->gap - y);
  }
  int weight = b->weighted ? b->weights[i] : 1;
  int from = b->fixed + i * b->gap + (b->sum ? (int)(b->acc * b->room / b->sum) : 0);
  int size = -weight;
  if (weight > 0) size = b->fixed + i * b->gap + (int)((b->acc + weight) * b->room / b->sum) - from;
  bi_rect r = b->kind == BOX_ROWS ? rect(b->r.x, b->r.y + from, b->r.w, size)
                                  : rect(b->r.x + from, b->r.y, size, b->r.h);
  r = meet(r, b->r);
  return empty(r) ? none : r;
}

static bi_rect take(bi_ui *ui) {
  bi_box *b = top(ui);
  bi_rect r = cell(ui, b);
  if (b->i >= b->n) {
    fail(ui, BI_ERR_LAYOUT);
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

static uint32_t make_id(bi_ui *ui, const char *label) {
  const bi_box *b = top(ui);
  uint32_t h = hash_byte(b->id, b->i);
  while (label && *label) h = hash_byte(h, (uint8_t)*label++);
  return h ? h : 1;
}

static void open_item(bi_ui *ui, bi_rect r, int motion) {
  if (!ui->recording) return;
  if (ui->item_n >= ui->item_cap) {
    fail(ui, BI_ERR_MEMORY);
    ui->recording = false;
    return;
  }
  bi_item *it = &ui->items[ui->item_n++];
  it->r = r;
  it->cmd = ui->cmd_n;
  it->motion = (uint8_t)motion;
  it->hash = 0;
  it->spare = 0;
}

static void close_item(bi_ui *ui) {
  if (!ui->recording || !ui->item_n) return;
  bi_item *it = &ui->items[ui->item_n - 1];
  const bi_cmd *c = &((const bi_cmd *)(const void *)ui->arena)[it->cmd];
  uint32_t h = 2166136261u;
  for (int n = ui->cmd_n - it->cmd; n > 0; n--, c++) {
    h = hash_byte(hash_byte(hash_byte(hash_byte(h, c->op), c->ink), c->a), c->b);
    h = hash_16(hash_16(h, (uint16_t)c->x), (uint16_t)c->y);
    h = hash_16(hash_16(h, (uint16_t)c->w), (uint16_t)c->h);
    for (int i = 0; i < c->len; i++) h = hash_byte(h, ui->arena[c->data + i]);
  }
  it->hash = h;
}

typedef struct {
  bi_rect r, area;
  uint32_t id;
  bool focus, hot, edit;
} widget;

static bool take_focus(bi_ui *ui, uint32_t id, bool interactive) {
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
    const bi_box *b = &ui->stack[i];
    if (!b->cap) continue;
    int page = (b->i - 1) / b->cap;
    if (ui->pages[b->pager] != page) {
      ui->pages[b->pager] = (uint8_t)page;
      ui->again = true;
    }
  }
  return true;
}

static widget open(bi_ui *ui, const char *label, bool interactive, int motion) {
  widget w;
  w.area = w.r = take(ui);
  w.id = make_id(ui, label);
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
  open_item(ui, w.r, motion);
  ui->parts = 0;
  int gutter = (int)clamp32(w.r.w - 12, 0, 4);
  w.r = rect(w.r.x + gutter, w.r.y, w.r.w - gutter, w.r.h);
  if (w.focus && ui->focus_on)
    fill(ui, w.area.x, w.area.y, imax(gutter / 2, 1), imin(w.area.h, 24), BI_INK);
  return w;
}

static int capped(const bi_opt *o, int level) {
  return o && o->max_parts ? imin(level, o->max_parts) : level;
}

static int accent(const bi_opt *o, int fallback) {
  return o && o->ink && o->ink < BI_INKS ? o->ink : fallback;
}

static int motion_of(const bi_opt *o, int fallback) { return o && o->motion ? o->motion : fallback; }

static int32_t step_of(const bi_opt *o) { return o && o->step > 0 ? o->step : 1; }

static bool nudge(bi_ui *ui, int32_t *v, int32_t lo, int32_t hi, int32_t step) {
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

static int edit_value(bi_ui *ui, widget *w, int32_t *v, int32_t lo, int32_t hi, int32_t step) {
  int event = BI_NONE;
  if (!w->focus || !ui->focus_on) return event;
  if (ui->edit && ui->adjust && nudge(ui, v, lo, hi, step)) event = BI_CHANGED;
  if (ui->ok) {
    ui->ok = false;
    if (!ui->edit) {
      ui->edit = 1;
      ui->undo[0] = *v;
    } else {
      ui->edit = 0;
      if (*v != ui->undo[0]) event = BI_COMMITTED;
    }
  }
  if (ui->back && ui->edit) {
    ui->back = false;
    ui->edit = 0;
    if (*v != ui->undo[0]) event = BI_CHANGED;
    *v = ui->undo[0];
  }
  w->edit = ui->edit != 0;
  return event;
}

static int drag_value(bi_ui *ui, const widget *w, int32_t *v, int32_t target) {
  if (!w->hot) return BI_NONE;
  if (ui->press) ui->undo[0] = *v;
  bool moved = *v != target;
  *v = target;
  if (ui->release) return *v != ui->undo[0] ? BI_COMMITTED : BI_NONE;
  return moved ? BI_CHANGED : BI_NONE;
}

static void draw_history(bi_ui *ui, int x, int y, int w, int h, const int32_t *data, int n, int ink) {
  if (!data || n < 1 || w < 2 || h < 2) return;
  int count = imin(n, w);
  int depth = imin(h - 1, 255);
  int32_t lo = data[0], hi = data[0];
  for (int i = 1; i < n; i++) {
    if (data[i] < lo) lo = data[i];
    if (data[i] > hi) hi = data[i];
  }
  uint8_t *out = attach(ui, emit(ui, OP_SPARK, BI_INK, x, y, w, h), count);
  if (!out) return;
  ((bi_cmd *)(void *)ui->arena)[ui->cmd_n - 1].a = (uint8_t)ink;
  for (int i = 0; i < count; i++) {
    int at = count > 1 ? (int)((int32_t)i * (n - 1) / (count - 1)) : n - 1;
    out[i] = (uint8_t)(hi > lo ? scale_to(data[at], lo, hi, depth) : depth / 2);
  }
}

typedef struct {
  bi_rect track;
  bool vertical;
} reading;

static void draw_bar(bi_ui *ui, bi_rect b, bool vertical, int kind, int32_t v, int32_t lo, int32_t hi,
                     const bi_opt *o) {
  int len = vertical ? b.h : b.w;
  int ink = accent(o, BI_A);
  if (kind == KIND_FADER) {
    int at = scale_to(v, lo, hi, len - 7) + 3;
    if (vertical) {
      int cx = b.x + b.w / 2;
      fill(ui, cx, b.y, 1, b.h, BI_INK);
      fill(ui, cx - 2, b.y, 5, 1, BI_INK);
      fill(ui, cx - 2, b.y + b.h - 1, 5, 1, BI_INK);
      mark(ui, cx, b.y + b.h - 1 - at, 3, BI_MARK_DIAMOND, BI_INK);
    } else {
      int cy = b.y + 3;
      fill(ui, b.x, cy, b.w, 1, BI_INK);
      fill(ui, b.x, cy - 2, 1, 5, BI_INK);
      fill(ui, b.x + b.w - 1, cy - 2, 1, 5, BI_INK);
      mark(ui, b.x + at, cy, 3, BI_MARK_DIAMOND, BI_INK);
    }
    return;
  }
  if (kind == KIND_SCALE) {
    ticks(ui, b.x, b.y, b.w, imin(b.h, 5), b.w >= 100 ? 10 : 4, BI_INK);
    fill(ui, b.x + scale_to(v, lo, hi, b.w - 1) - 1, b.y, 3, b.h, ink == BI_A ? BI_INK : ink);
    return;
  }
  int at = scale_to(v, lo, hi, len - 2);
  frame(ui, b.x, b.y, b.w, b.h, BI_INK);
  if (vertical)
    fill(ui, b.x + 1, b.y + b.h - 1 - at, b.w - 2, at, ink);
  else
    fill(ui, b.x + 1, b.y + 1, at, b.h - 2, ink);
  if (o && o->has_peak) {
    int peak = scale_to(o->peak, lo, hi, len - 3);
    if (vertical)
      fill(ui, b.x, b.y + b.h - 2 - peak, b.w, 1, BI_C);
    else
      fill(ui, b.x + 1 + peak, b.y, 1, b.h, BI_C);
  }
}

static void draw_value(bi_ui *ui, int x, int y, int w, int size, const char *num, const char *unit,
                       bool right) {
  int nw = size ? glyphs(num) * TW * size - size : tiny_w(num);
  int uw = unit ? 3 + (size ? text_w(unit) : tiny_w(unit)) : 0;
  if (nw + uw > w) uw = 0;
  if (right) x += w - nw - uw;
  number(ui, x, y, size, BI_INK, num, right ? nw : w);
  if (uw && size)
    text(ui, x + nw + 3, y + TH * (size - 1), 1, BI_MUTED, unit, uw);
  else if (uw)
    text(ui, x + nw + 3, y, 0, BI_MUTED, unit, uw);
}

static reading read_out(bi_ui *ui, bi_rect r, const char *label, int32_t v, int32_t lo, int32_t hi,
                        const bi_opt *o, int kind, bool edit) {
  reading out;
  char num[16];
  int dec = o ? o->decimals : 0;
  const char *unit = o ? o->unit : NULL;
  bool history = o && o->history && o->history_len > 1;
  int graph_h = kind == KIND_FADER ? 7 : kind == KIND_SCALE ? 5 : 4;
  out.track = r;
  out.vertical = false;
  if (r.h < 5 || r.w < 3) return out;
  if (label && !*label) label = NULL;
  format_number(num, v, dec);
  int vw = text_w(num), uw = unit ? 3 + text_w(unit) : 0, lw = text_w(label);
  int parts = tiny_w(num) <= r.w ? BI_PART_VALUE : 0;
  int cap = o && o->max_parts ? o->max_parts : 99;

  if (kind && cap >= 3 && r.h >= TH && r.h < TH + 2 + graph_h && r.w >= lw + vw + uw + 36) {
    int x = r.x + (label ? lw + 6 : 0);
    int bar_w = r.x + r.w - vw - uw - 6 - x;
    if (label) label_text(ui, r.x, r.y, label, lw, edit, BI_INK);
    out.track = rect(x, r.y + (kind == KIND_METER ? 1 : 0), bar_w, kind == KIND_METER ? 5 : TH);
    draw_bar(ui, out.track, false, kind, v, lo, hi, o);
    draw_value(ui, r.x, r.y, r.w, 1, num, unit, true);
    ui->parts = (uint8_t)(BI_PART_VALUE | BI_PART_GRAPHIC | BI_PART_LABEL);
    return out;
  }

  if ((kind == KIND_METER || kind == KIND_FADER) && r.h >= 44 && r.w < 40 && r.h > 2 * r.w &&
      cap >= 2) {
    int y = r.y, bottom = r.y + r.h;
    if (r.w >= 11 && cap >= 3) {
      if (label && lw <= r.w)
        label_text(ui, r.x, y, label, r.w, edit, BI_INK);
      else if (label)
        text(ui, r.x, y, 0, BI_INK, label, r.w);
      y += ROW + 1;
      parts |= BI_PART_LABEL;
    }
    number(ui, r.x, bottom - TH, vw <= r.w ? 1 : 0, BI_INK, num, r.w);
    int bw = imin(r.w, kind == KIND_FADER ? 7 : 10);
    out.track = rect(r.x, y, bw, bottom - TH - 3 - y);
    out.vertical = true;
    draw_bar(ui, out.track, true, kind, v, lo, hi, o);
    ui->parts = (uint8_t)(parts | BI_PART_GRAPHIC);
    return out;
  }

  bool tiny = vw > r.w || r.h < TH;
  bool beside = label && !tiny && r.w >= lw + 6 + vw + uw;
  bool scale_part = kind == KIND_METER || kind == KIND_FADER || kind == KIND_SCALE;
  int used = r.h < TH ? 5 : TH, level = 1;
  bool go = true, has_graph = false, has_label = false, has_scale = false, has_history = false;
  if (kind) {
    go = level < cap && used + 2 + graph_h <= r.h && r.w >= 16;
    if (go) {
      used += 2 + graph_h;
      level++;
      has_graph = true;
    }
  }
  if (go) {
    int need = beside ? 0 : ROW;
    go = level < cap && used + need <= r.h && r.w >= 17;
    if (go) {
      used += need;
      level++;
      has_label = true;
    }
  }
  if (go && scale_part) {
    int need = kind == KIND_SCALE ? 7 : 11;
    go = level < cap && used + need <= r.h && r.w >= 48;
    if (go) {
      used += need;
      level++;
      has_scale = true;
    }
  }
  if (go && history && level < cap && used + 13 <= r.h && r.w >= 16) {
    used += 13;
    has_history = true;
  }
  int spare = r.h - used, size = tiny ? 0 : 1;
  if (!tiny && (has_label || !label)) {
    for (int s = 2; s <= 8; s++) {
      int extra = (s - 1) * TH + (beside && label ? ROW : 0) + 2;
      if (extra > (has_history ? spare / 2 : spare)) break;
      if (glyphs(num) * TW * s - s + uw > r.w) break;
      size = s;
    }
  }
  if (size > 1) spare -= (size - 1) * TH + (beside && label ? ROW : 0) + 2;
  int thicker = has_graph && kind == KIND_METER ? imin(has_history ? spare / 3 : spare, 6) : 0;
  spare -= thicker;

  int y = r.y;
  if (has_label && label) {
    bool shared = beside && size == 1;
    label_text(ui, r.x, y, label, shared ? lw : r.w, edit, BI_INK);
    if (!shared) y += ROW;
  }
  bool right = has_label && beside && size == 1;
  draw_value(ui, r.x, y, r.w, size, num, unit, right);
  y += size ? TH * size : 5;
  if (size > 1) y += 2;
  if (has_graph) {
    y += 2;
    out.track = rect(r.x, y, r.w, graph_h + thicker);
    draw_bar(ui, out.track, false, kind, v, lo, hi, o);
    y += graph_h + thicker;
  }
  if (has_scale) {
    char a[16], b[16];
    format_number(a, lo, dec);
    format_number(b, hi, dec);
    y += 1;
    if (kind != KIND_SCALE) {
      ticks(ui, r.x, y, r.w, 3, r.w >= 100 ? 10 : 4, BI_INK);
      y += 4;
    } else {
      y += 1;
    }
    if (tiny_w(a) + tiny_w(b) + 4 <= r.w) {
      text(ui, r.x, y, 0, BI_MUTED, a, r.w);
      text(ui, r.x + r.w - tiny_w(b), y, 0, BI_MUTED, b, tiny_w(b));
    }
    y += 5;
  }
  if (has_history) {
    y += 3;
    draw_history(ui, r.x, y, r.w, r.y + r.h - y, o->history, o->history_len, accent(o, BI_A));
  }
  if (has_graph) parts |= BI_PART_GRAPHIC;
  if (has_label) parts |= BI_PART_LABEL;
  if (has_scale) parts |= BI_PART_SCALE;
  if (has_history) parts |= BI_PART_HISTORY;
  ui->parts = (uint8_t)parts;
  return out;
}

bool bi_init(bi_ui *ui, const bi_panel *panel, void *mem, size_t mem_len, uint8_t *strip,
             size_t strip_len) {
  if (!ui || !panel || !mem || !strip || panel->w < 1 || panel->h < 1) return false;
  uint8_t *raw = (uint8_t *)ui;
  for (size_t i = 0; i < sizeof *ui; i++) raw[i] = 0;
  uint8_t *base = (uint8_t *)mem;
  size_t skew = (size_t)((4u - ((uintptr_t)base & 3u)) & 3u);
  if (mem_len < skew + 256) return false;
  if (strip_len < (size_t)row_bytes(panel->format, panel->w)) return false;
  base += skew;
  mem_len -= skew;
  size_t cap = mem_len / 136u;
  if (cap < 4) cap = 4;
  if (cap > 1000) cap = 1000;
  ui->panel = panel;
  ui->item_cap = (uint16_t)cap;
  ui->items = (bi_item *)(void *)base;
  ui->shown = (bi_shown *)(void *)(base + cap * sizeof(bi_item));
  size_t tables = cap * (sizeof(bi_item) + sizeof(bi_shown));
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

bool bi_poll(bi_ui *ui, uint32_t now_ms) {
  ui->now = now_ms;
  if (!ui->refreshing) return true;
  const bi_panel *p = ui->panel;
  if (p->busy && p->busy(p->user)) return false;
  if (p->flags & BI_OLD_PLANE) paint(ui, ui->refresh_rect, BI_PLANE_OLD);
  ui->refreshing = false;
  return true;
}

void bi_begin(bi_ui *ui, uint32_t now_ms) {
  bi_poll(ui, now_ms);
  if (ui->button == BUTTON_DOWN && now_ms - ui->button_at >= LONG_PRESS_MS) {
    ui->button = BUTTON_HELD;
    bi_key(ui, BI_KEY_OK);
  }
  ui->recording = !ui->refreshing;
  if (ui->recording) {
    ui->item_n = 0;
    ui->cmd_n = 0;
    ui->bytes = 0;
  }
  ui->error = 0;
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
  const bi_panel *p = ui->panel;
  int z = zoom_of(p), w = p->w / z, h = p->h / z, least = imin(w, h);
  int pad = least < 80 ? 0 : least < 200 ? 4 : 10;
  int left = imax(pad - 4, 0);
  push(ui, rect(left, pad, w - pad - left, h - 2 * pad), BOX_ONE, 1, 2166136261u);
}

static bool changed(const bi_ui *ui, int i) {
  if (i >= ui->item_n || i >= ui->shown_n) return true;
  return ui->items[i].hash != ui->shown[i].hash || !same_rect(ui->items[i].r, ui->shown[i].r);
}

static bi_rect change_rect(const bi_ui *ui, int i) {
  bi_rect r = {0, 0, 0, 0};
  if (i < ui->item_n) r = ui->items[i].r;
  if (i < ui->shown_n) r = join(r, ui->shown[i].r);
  return r;
}

static void remember(bi_ui *ui) {
  for (int i = 0; i < ui->item_n; i++) {
    ui->shown[i].hash = ui->items[i].hash;
    ui->shown[i].r = ui->items[i].r;
  }
  ui->shown_n = ui->item_n;
  ui->redraw = false;
}

static int show_live(bi_ui *ui) {
  bi_rect all = {0, 0, 0, 0};
  int32_t area = 0;
  int n = imax(ui->item_n, ui->shown_n);
  for (int i = 0; i < n; i++) {
    if (!changed(ui, i)) continue;
    bi_rect r = change_rect(ui, i);
    area += (int32_t)r.w * r.h;
    all = join(all, r);
  }
  if (ui->redraw) {
    paint_new(ui, rect(0, 0, ui->panel->w, ui->panel->h));
  } else if (empty(all)) {
    return BI_IDLE;
  } else if (area >= (int32_t)all.w * all.h / 4 * 3) {
    paint_new(ui, physical(ui, all));
  } else {
    for (int i = 0; i < n; i++)
      if (changed(ui, i)) paint_new(ui, physical(ui, change_rect(ui, i)));
  }
  remember(ui);
  return BI_DREW;
}

static uint32_t until(uint32_t now, uint32_t since, uint32_t wait) {
  uint32_t gone = now - since;
  return gone >= wait ? 0 : wait - gone;
}

static int show_bistable(bi_ui *ui) {
  const bi_panel *p = ui->panel;
  bi_rect all = {0, 0, 0, 0};
  uint32_t wait = BI_NEVER, settle = 2166136261u;
  int n = imax(ui->item_n, ui->shown_n);
  for (int i = 0; i < ui->item_n; i++)
    if (ui->items[i].motion == BI_SETTLE)
      settle = hash_16(hash_16(settle, ui->items[i].hash & 0xFFFFu), ui->items[i].hash >> 16);
  if (settle != ui->settle_sig) {
    ui->settle_sig = settle;
    ui->settle_since = ui->now;
  }
  for (int i = 0; i < n; i++) {
    if (!changed(ui, i)) continue;
    all = join(all, change_rect(ui, i));
    int motion = i < ui->item_n ? ui->items[i].motion : BI_STATIC;
    uint32_t due = 0;
    if (motion == BI_LIVE) due = until(ui->now, ui->last_refresh, p->live_every_ms);
    if (motion == BI_SETTLE) due = until(ui->now, ui->settle_since, p->settle_ms);
    if (due < wait) wait = due;
  }
  bool clean = ui->redraw;
  if (p->full_every_ms && ui->partials) {
    uint32_t due = until(ui->now, ui->last_full, p->full_every_ms);
    if (!due) clean = true;
    if (due < wait) wait = due;
  }
  if (!clean && wait) {
    ui->wake = wait;
    return wait == BI_NEVER ? BI_IDLE : BI_WAITING;
  }
  if (p->partial_limit && ui->partials >= p->partial_limit) clean = true;
  ui->refresh_rect = clean ? rect(0, 0, p->w, p->h) : physical(ui, all);
  paint_new(ui, ui->refresh_rect);
  if (p->refresh) p->refresh(p->user, &ui->refresh_rect, clean ? BI_REFRESH_FULL : BI_REFRESH_PARTIAL);
  ui->last_refresh = ui->now;
  if (clean) {
    ui->last_full = ui->now;
    ui->partials = 0;
  } else {
    ui->partials++;
  }
  ui->refresh_full = clean;
  ui->refreshing = true;
  remember(ui);
  bi_poll(ui, ui->now);
  ui->wake = ui->refreshing ? 0 : BI_NEVER;
  return BI_DREW;
}

int bi_end(bi_ui *ui) {
  if (ui->depth != 1) fail(ui, BI_ERR_LAYOUT);
  ui->ok = ui->back = false;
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
  ui->wake = BI_NEVER;
  int result;
  if (ui->error) {
    ui->redraw = true;
    result = ui->error;
  } else if (ui->refreshing) {
    ui->wake = 0;
    result = BI_REFRESHING;
  } else if (ui->again) {
    ui->wake = 0;
    result = BI_WAITING;
  } else {
    result = ui->panel->flags & BI_BISTABLE ? show_bistable(ui) : show_live(ui);
  }
  if (ui->button == BUTTON_DOWN) {
    uint32_t due = until(ui->now, ui->button_at, LONG_PRESS_MS);
    if (due < ui->wake) ui->wake = due;
  }
  return result;
}

uint32_t bi_wake_ms(const bi_ui *ui) { return ui->wake; }
void bi_invalidate(bi_ui *ui) { ui->redraw = true; }
int bi_parts(const bi_ui *ui) { return ui->parts; }

size_t bi_ui_size(void) { return sizeof(bi_ui); }

size_t bi_used(const bi_ui *ui) {
  return (size_t)ui->item_n * (sizeof(bi_item) + sizeof(bi_shown)) +
         (size_t)ui->cmd_n * sizeof(bi_cmd) + ui->bytes;
}

static void move_by(bi_ui *ui, int n) {
  if (!ui->focus_on) {
    ui->focus_on = true;
    return;
  }
  if (ui->edit)
    ui->adjust = (int16_t)clamp32(ui->adjust + n, -1000, 1000);
  else
    ui->nav = (int16_t)clamp32(ui->nav + n, -1000, 1000);
}

void bi_key(bi_ui *ui, int key) {
  if (key == BI_KEY_NEXT) move_by(ui, 1);
  if (key == BI_KEY_PREV) move_by(ui, -1);
  if (key == BI_KEY_OK) {
    if (ui->focus_on) ui->ok = true;
    ui->focus_on = true;
  }
  if (key == BI_KEY_BACK) {
    if (ui->edit)
      ui->back = true;
    else
      ui->focus_on = false;
  }
}

void bi_turn(bi_ui *ui, int steps) {
  if (steps) move_by(ui, steps);
}

void bi_button(bi_ui *ui, bool down, uint32_t now_ms) {
  ui->one_button = true;
  if (down && ui->button == BUTTON_UP) {
    ui->button = BUTTON_DOWN;
    ui->button_at = now_ms;
  } else if (!down && ui->button != BUTTON_UP) {
    bool held = ui->button == BUTTON_HELD;
    ui->button = BUTTON_UP;
    if (!held) bi_key(ui, now_ms - ui->button_at >= LONG_PRESS_MS ? BI_KEY_OK : BI_KEY_NEXT);
  }
}

void bi_touch(bi_ui *ui, int x, int y, bool down) {
  int z = zoom_of(ui->panel);
  if (down || ui->t_down) {
    ui->tx = (int16_t)(x / z);
    ui->ty = (int16_t)(y / z);
  }
  if (down && !ui->t_down) {
    ui->t_press = true;
    ui->focus_on = false;
  }
  if (!down && ui->t_down) ui->t_release = true;
  ui->t_down = down;
}

static void split(bi_ui *ui, int kind, int n, const int16_t *weights) {
  bi_rect r = take(ui);
  uint32_t id = make_id(ui, NULL);
  bi_box *b = push(ui, r, kind, n, id);
  if (!b) return;
  if (weights && n > BI_MAX_WEIGHTS) {
    fail(ui, BI_ERR_LAYOUT);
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

void bi_rows(bi_ui *ui, int n, const int16_t *weights) { split(ui, BOX_ROWS, n, weights); }
void bi_cols(bi_ui *ui, int n, const int16_t *weights) { split(ui, BOX_COLS, n, weights); }

void bi_auto(bi_ui *ui, int n, int min_w, int min_h) {
  bi_rect r = take(ui);
  uint32_t id = make_id(ui, NULL);
  bi_box *b = push(ui, r, BOX_AUTO, n, id);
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
    int32_t score = imin(w * min_h, h * min_w);
    if (score > best) {
      best = score;
      b->cols = (uint8_t)cols;
      b->fixed = (int16_t)rows;
    }
  }
  if (best >= 0 || n < 2 || empty(r)) return;
  if (pager >= BI_MAX_PAGERS) {
    fail(ui, BI_ERR_LAYOUT);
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
  open_item(ui, rect(r.x, r.y + r.h - 2, r.w, 2), BI_STATIC);
  for (int i = 0; i < pages; i++) {
    int x = r.x + i * W / pages;
    fill(ui, x, r.y + r.h - 2, imax(W / pages - g, 1), i == ui->pages[pager] ? 2 : 1, BI_INK);
  }
  close_item(ui);
}

void bi_group(bi_ui *ui, const char *title) {
  bi_rect r = take(ui);
  uint32_t id = make_id(ui, title);
  if (r.w >= 60 && r.h >= 30) {
    open_item(ui, r, BI_STATIC);
    int tw = imin(text_w(title), r.w - 12);
    frame(ui, r.x, r.y + 3, r.w, r.h - 3, BI_INK);
    if (tw > 0) {
      fill(ui, r.x + 4, r.y, tw + 4, TH, BI_PAPER);
      text(ui, r.x + 6, r.y, 1, BI_INK, title, tw);
    }
    close_item(ui);
    r = rect(r.x + 6, r.y + 11, r.w - 12, r.h - 16);
  }
  push(ui, r, BOX_ONE, 1, id);
}

void bi_done(bi_ui *ui) {
  if (ui->depth > 1)
    ui->depth--;
  else
    fail(ui, BI_ERR_LAYOUT);
}

void bi_skip(bi_ui *ui) { take(ui); }
bi_rect bi_peek(const bi_ui *ui) { return cell(ui, &ui->stack[ui->depth - 1]); }

void bi_title(bi_ui *ui, const char *s, const bi_opt *o) {
  widget w = open(ui, s, false, motion_of(o, BI_STATIC));
  int size = 1, n = glyphs(s);
  while (size < 4 && TH * (size + 1) <= w.r.h && n * TW * (size + 1) - size - 1 <= w.r.w) size++;
  if (w.r.h >= TH) {
    text(ui, w.r.x, w.r.y, size, accent(o, BI_INK), s, w.r.w);
    ui->parts = BI_PART_LABEL;
  }
  close_item(ui);
}

void bi_label(bi_ui *ui, const char *s, const bi_opt *o) {
  widget w = open(ui, s, false, motion_of(o, BI_STATIC));
  int per_line = (w.r.w + 1) / TW, y = w.r.y;
  while (s && *s && per_line > 0 && y + TH <= w.r.y + w.r.h) {
    const char *p = s, *cut = NULL;
    int n = 0;
    while (*p && *p != '\n' && n < per_line) {
      if (*p == ' ') cut = p;
      next_glyph(&p);
      n++;
    }
    if (*p && *p != ' ' && *p != '\n' && cut) p = cut;
    int count = 0;
    for (const char *q = s; q < p; count++) next_glyph(&q);
    text(ui, w.r.x, y, 1, accent(o, BI_INK), s, count * TW - 1);
    s = p;
    while (*s == ' ') s++;
    if (*s == '\n') s++;
    y += ROW;
    ui->parts = BI_PART_LABEL;
  }
  close_item(ui);
}

void bi_value(bi_ui *ui, const char *label, int32_t v, const bi_opt *o) {
  widget w = open(ui, label, false, motion_of(o, BI_STATIC));
  read_out(ui, w.r, label, v, 0, 0, o, KIND_VALUE, false);
  close_item(ui);
}

void bi_meter(bi_ui *ui, const char *label, int32_t v, int32_t lo, int32_t hi, const bi_opt *o) {
  widget w = open(ui, label, false, motion_of(o, BI_LIVE));
  read_out(ui, w.r, label, v, lo, hi, o, KIND_METER, false);
  close_item(ui);
}

void bi_scale(bi_ui *ui, const char *label, int32_t v, int32_t lo, int32_t hi, const bi_opt *o) {
  widget w = open(ui, label, false, motion_of(o, BI_LIVE));
  read_out(ui, w.r, label, v, lo, hi, o, KIND_SCALE, false);
  close_item(ui);
}

void bi_spark(bi_ui *ui, const char *label, const int32_t *data, int n, const bi_opt *o) {
  widget w = open(ui, label, false, motion_of(o, BI_LIVE));
  bi_rect r = w.r;
  if (r.w >= 8 && r.h >= 7 && data && n > 0) {
    char num[16];
    const char *unit = o ? o->unit : NULL;
    format_number(num, data[n - 1], o ? o->decimals : 0);
    int vw = text_w(num) + (unit ? 3 + text_w(unit) : 0), lw = text_w(label);
    bool beside = label && r.w >= lw + 6 + vw;
    int level = 1, head = 0;
    if (r.h >= 7 + ROW + 1 && r.w >= vw) level = 2;
    if (level == 2 && label && r.w >= 17 && (beside || r.h >= 7 + 2 * ROW + 1)) level = 3;
    level = capped(o, level);
    if (level == 2) draw_value(ui, r.x, r.y, r.w, 1, num, unit, false);
    if (level == 3) {
      text(ui, r.x, r.y, 1, BI_INK, label, beside ? lw : r.w);
      draw_value(ui, r.x, r.y + (beside ? 0 : ROW), r.w, 1, num, unit, beside);
    }
    if (level >= 2) head = level == 3 && !beside ? 2 * ROW + 1 : ROW + 1;
    draw_history(ui, r.x, r.y + head, r.w, r.h - head, data, n, accent(o, BI_A));
    ui->parts = (uint8_t)(level == 1   ? BI_PART_GRAPHIC
                          : level == 2 ? BI_PART_GRAPHIC | BI_PART_VALUE
                                       : BI_PART_GRAPHIC | BI_PART_VALUE | BI_PART_LABEL);
  }
  close_item(ui);
}

void bi_lamp(bi_ui *ui, const char *label, bool on, const bi_opt *o) {
  widget w = open(ui, label, false, motion_of(o, BI_STATIC));
  bi_rect r = w.r;
  if (r.w >= 7 && r.h >= 7) {
    int lw = text_w(label), level = 1;
    if (label && r.w >= 11 + 11) level = 2;
    if (level == 2 && r.w >= 11 + lw + 6 + 17) level = 3;
    level = capped(o, level);
    if (on) fill(ui, r.x, r.y, 7, 7, accent(o, BI_INK));
    frame(ui, r.x, r.y, 7, 7, BI_INK);
    if (level >= 2) text(ui, r.x + 11, r.y, 1, BI_INK, label, r.w - 11);
    if (level >= 3)
      text(ui, r.x + r.w - (on ? 11 : 17), r.y, 1, on ? BI_INK : BI_MUTED, on ? "ON" : "OFF", 17);
    ui->parts = (uint8_t)(BI_PART_GRAPHIC | (level >= 2 ? BI_PART_LABEL : 0) |
                          (level >= 3 ? BI_PART_VALUE : 0));
  }
  close_item(ui);
}

int bi_press(bi_ui *ui, const char *label, const bi_opt *o) {
  widget w = open(ui, label, true, motion_of(o, BI_SETTLE));
  int event = BI_NONE;
  bi_rect r = w.r;
  if (w.focus && ui->focus_on && ui->ok) {
    ui->ok = false;
    event = BI_COMMITTED;
  }
  if (w.hot && ui->release && inside(w.area, ui->tx, ui->ty)) event = BI_COMMITTED;
  if (r.w >= 11 && r.h >= TH) {
    bool down = w.hot && !ui->release, framed = capped(o, r.h >= 13 && r.w >= 17 ? 2 : 1) == 2;
    int h = framed ? imin(r.h, 24) : imin(r.h, ROW);
    int room = r.w - (framed ? 6 : 2), tw = imin(text_w(label), (room + 1) / TW * TW - 1);
    if (framed && !down)
      frame(ui, r.x, r.y, r.w, h, BI_INK);
    else
      fill(ui, r.x, r.y, r.w, h, BI_INK);
    text(ui, r.x + (r.w - tw) / 2, r.y + (h - TH) / 2, 1, framed && !down ? BI_INK : BI_PAPER, label,
         room);
    ui->parts = (uint8_t)(BI_PART_LABEL | (framed ? BI_PART_GRAPHIC : 0));
  }
  close_item(ui);
  return event;
}

int bi_switch(bi_ui *ui, const char *label, bool *on, const bi_opt *o) {
  widget w = open(ui, label, true, motion_of(o, BI_STATIC));
  int event = BI_NONE;
  bi_rect r = w.r;
  bool flip = w.hot && ui->release && inside(w.area, ui->tx, ui->ty);
  if (w.focus && ui->focus_on && ui->ok) {
    ui->ok = false;
    flip = true;
  }
  if (flip) {
    *on = !*on;
    event = BI_COMMITTED;
  }
  if (r.w >= 15 && r.h >= 7) {
    int lw = text_w(label), level = 1;
    if (label && r.w >= 15 + 6 + 11) level = 2;
    if (level == 2 && r.w >= lw + 6 + 17 + 4 + 15) level = 3;
    level = capped(o, level);
    int x = level == 1 ? r.x : r.x + r.w - 15;
    fill(ui, x, r.y + 3, 15, 1, BI_INK);
    fill(ui, x + (*on ? 8 : 0), r.y, 7, 7, *on ? BI_INK : BI_PAPER);
    frame(ui, x + (*on ? 8 : 0), r.y, 7, 7, BI_INK);
    if (level >= 2) text(ui, r.x, r.y, 1, BI_INK, label, r.w - 21 - (level == 3 ? 21 : 0));
    if (level >= 3)
      text(ui, x - (*on ? 15 : 21), r.y, 1, *on ? BI_INK : BI_MUTED, *on ? "ON" : "OFF", 17);
    ui->parts = (uint8_t)(BI_PART_CONTROLS | (level >= 2 ? BI_PART_LABEL : 0) |
                          (level >= 3 ? BI_PART_VALUE : 0));
  }
  close_item(ui);
  return event;
}

int bi_select(bi_ui *ui, const char *label, const char *const *names, int n, int32_t *index,
              const bi_opt *o) {
  widget w = open(ui, label, true, motion_of(o, BI_SETTLE));
  bi_rect r = w.r;
  int event = edit_value(ui, &w, index, 0, n - 1, 1);
  if (n > 0) *index = clamp32(*index, 0, n - 1);
  int total = 0, widest = 0, lw = text_w(label), level = 0, how = 0;
  for (int i = 0; i < n; i++) {
    int k = text_w(names[i]);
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
  bool tapped = w.hot && ui->release && inside(w.area, ui->tx, ui->ty), picked = false;
  if (level == 3) {
    int x = r.x, y = r.y;
    if (label) label_text(ui, x, y + (how == 1), label, r.w, w.edit, BI_INK);
    if (how == 1 && label) x += lw + 6;
    if (how != 1) y += head;
    for (int i = 0; i < n; i++) {
      int k = text_w(names[i]);
      bi_rect box = how == 3 ? rect(x, y + i * ROW, imin(r.w, widest + 6), ROW) : rect(x, y, k + 6, ROW);
      if (tapped && inside(box, ui->tx, ui->ty)) {
        event = *index != i ? BI_COMMITTED : event;
        *index = i;
        picked = true;
      }
      if (how != 3) x += k + 8;
    }
    x = how == 1 && label ? r.x + lw + 6 : r.x;
    for (int i = 0; i < n; i++) {
      int k = text_w(names[i]);
      int oy = how == 3 ? y + i * ROW : y;
      if (i == *index) fill(ui, x, oy, how == 3 ? imin(r.w, widest + 6) : k + 6, ROW, BI_INK);
      text(ui, x + (how == 3 ? 2 : 3), oy + 1, 1, i == *index ? BI_PAPER : BI_INK, names[i], k);
      if (how != 3) x += k + 8;
    }
    ui->parts = BI_PART_VALUE | BI_PART_LABEL | BI_PART_CONTROLS;
  } else if (level) {
    const char *name = names[*index];
    if (tapped && !picked && n > 1) {
      *index = (*index + 1) % n;
      name = names[*index];
      event = BI_COMMITTED;
    }
    int k = imin(text_w(name), r.w);
    if (level == 2 && r.w >= lw + 6 + widest) {
      label_text(ui, r.x, r.y, label, lw, w.edit, BI_INK);
      text(ui, r.x + r.w - k, r.y, 1, BI_INK, name, k);
    } else if (level == 2) {
      label_text(ui, r.x, r.y, label, r.w, w.edit, BI_INK);
      text(ui, r.x, r.y + ROW, 1, BI_INK, name, r.w);
    } else {
      label_text(ui, r.x, r.y, name, r.w, w.edit, BI_INK);
    }
    ui->parts = (uint8_t)(BI_PART_VALUE | (level == 2 ? BI_PART_LABEL : 0));
  }
  close_item(ui);
  return event;
}

int bi_fader(bi_ui *ui, const char *label, int32_t *v, int32_t lo, int32_t hi, const bi_opt *o) {
  widget w = open(ui, label, true, motion_of(o, BI_SETTLE));
  int event = edit_value(ui, &w, v, lo, hi, step_of(o));
  if (w.hot) {
    bool recording = ui->recording;
    ui->recording = false;
    reading at = read_out(ui, w.r, label, *v, lo, hi, o, KIND_FADER, w.edit);
    ui->recording = recording;
    int len = (at.vertical ? at.track.h : at.track.w) - 7;
    int p = at.vertical ? at.track.y + at.track.h - 4 - ui->ty : ui->tx - at.track.x - 3;
    event = drag_value(ui, &w, v, scale_from(p, len, lo, hi, step_of(o)));
  }
  read_out(ui, w.r, label, *v, lo, hi, o, KIND_FADER, w.edit || w.hot);
  close_item(ui);
  return event;
}

int bi_stepper(bi_ui *ui, const char *label, int32_t *v, int32_t lo, int32_t hi, const bi_opt *o) {
  widget w = open(ui, label, true, motion_of(o, BI_SETTLE));
  bi_rect r = w.r;
  int event = edit_value(ui, &w, v, lo, hi, step_of(o));
  if (w.hot && ui->release && inside(w.area, ui->tx, ui->ty)) {
    ui->adjust = ui->tx < r.x + r.w / 2 ? -1 : 1;
    bool one = ui->one_button;
    ui->one_button = false;
    if (nudge(ui, v, lo, hi, step_of(o))) event = BI_COMMITTED;
    ui->one_button = one;
  }
  char num[16], a[16], b[16];
  int dec = o ? o->decimals : 0;
  format_number(num, *v, dec);
  format_number(a, lo, dec);
  format_number(b, hi, dec);
  int vw = imax(text_w(num), imax(text_w(a), text_w(b))), lw = text_w(label);
  int body = vw + 2 * 15, level = 0;
  bool beside = label && r.w >= lw + 6 + body;
  if (r.h >= 5 && r.w >= 3) level = 1;
  if (level && r.h >= ROW && r.w >= body) level = 2;
  if (level == 2 && label && (beside || r.h >= 2 * ROW + 1)) level = 3;
  level = capped(o, level);
  if (level >= 2) {
    int x = r.x, y = r.y, bw = body;
    if (level == 3) {
      label_text(ui, r.x, r.y + (beside ? 1 : 0), label, beside ? lw : r.w, w.edit, BI_INK);
      if (beside) x = r.x + r.w - body;
      if (!beside) y += ROW + 1;
      if (!beside) bw = r.w;
    } else {
      bw = r.w;
    }
    frame(ui, x, y, 11, ROW, BI_INK);
    fill(ui, x + 3, y + 4, 5, 1, BI_INK);
    frame(ui, x + bw - 11, y, 11, ROW, BI_INK);
    fill(ui, x + bw - 8, y + 4, 5, 1, BI_INK);
    fill(ui, x + bw - 6, y + 2, 1, 5, BI_INK);
    int nw = text_w(num);
    if (w.edit && level == 2) fill(ui, x + (bw - nw) / 2 - 1, y, nw + 2, ROW, BI_INK);
    text(ui, x + (bw - nw) / 2, y + 1, 1, w.edit && level == 2 ? BI_PAPER : BI_INK, num, nw);
  } else if (level) {
    bool small = text_w(num) > r.w || r.h < TH;
    number(ui, r.x, r.y, small ? 0 : 1, BI_INK, num, r.w);
  }
  int shown = level == 1 && tiny_w(num) > r.w ? 0 : BI_PART_VALUE;
  if (level)
    ui->parts = (uint8_t)(shown | (level >= 2 ? BI_PART_CONTROLS : 0) | (level >= 3 ? BI_PART_LABEL : 0));
  close_item(ui);
  return event;
}

int bi_knob(bi_ui *ui, const char *label, int32_t *v, int32_t lo, int32_t hi, const bi_opt *o) {
  widget w = open(ui, label, true, motion_of(o, BI_SETTLE));
  bi_rect r = w.r;
  int event = edit_value(ui, &w, v, lo, hi, step_of(o));
  if (w.hot) {
    if (ui->press) {
      ui->undo[0] = *v;
      ui->undo[1] = ui->ty;
    }
    int from = scale_to(ui->undo[0], lo, hi, 100);
    int to = (int)clamp32(from + (ui->undo[1] - ui->ty), 0, 100);
    int32_t target = to == from ? ui->undo[0] : scale_from(to, 100, lo, hi, step_of(o));
    bool moved = target != *v;
    *v = target;
    event = moved ? BI_CHANGED : BI_NONE;
    if (ui->release) event = *v != ui->undo[0] ? BI_COMMITTED : BI_NONE;
  }
  char num[16];
  format_number(num, *v, o ? o->decimals : 0);
  int vw = text_w(num), lw = text_w(label), tw = imax(vw, lw);
  int side = imin(r.h, r.w - tw - 4), stacked = imin(r.w, r.h - TH - 2 - ROW);
  int parts = r.h >= 5 && tiny_w(num) <= r.w ? BI_PART_VALUE : 0, d = 0, cx = 0, cy = 0;
  int cap = o && o->max_parts ? o->max_parts : 99;
  if (side >= 15 && cap >= 2 && (r.h < 33 || side >= stacked)) {
    d = side;
    cx = r.x + d / 2;
    cy = r.y + d / 2;
    int x = r.x + d + 4;
    if (r.h >= 16 && cap >= 3) {
      if (label) label_text(ui, x, r.y, label, lw, w.edit || w.hot, BI_INK);
      number(ui, x, r.y + ROW, 1, BI_INK, num, r.w - d - 4);
      parts |= BI_PART_LABEL;
    } else {
      number(ui, x, r.y + (r.h - TH) / 2, 1, BI_INK, num, r.w - d - 4);
    }
  } else if (r.w >= 15 && r.h >= 15 + 2 + TH && cap >= 2) {
    bool named = r.h >= 15 + 2 + TH + ROW && cap >= 3 && r.w >= 17;
    int y = r.y;
    if (named) {
      if (label) label_text(ui, r.x, y, label, r.w, w.edit || w.hot, BI_INK);
      y += ROW;
      parts |= BI_PART_LABEL;
    }
    d = imin(r.w, r.y + r.h - TH - 2 - y);
    cx = r.x + d / 2;
    cy = y + d / 2;
    number(ui, r.x, y + d + 2, vw <= r.w ? 1 : 0, BI_INK, num, r.w);
  } else if (parts) {
    number(ui, r.x, r.y, vw <= r.w && r.h >= TH ? 1 : 0, BI_INK, num, r.w);
  }
  if (d) {
    int radius = (d - 1) / 2, angle = 96 + scale_to(*v, lo, hi, 192);
    int dx = sine(angle + 64), dy = sine(angle);
    circle(ui, cx, cy, radius, BI_INK, false);
    line(ui, cx + dx * (radius / 3) / 255, cy + dy * (radius / 3) / 255, cx + dx * (radius - 1) / 255,
         cy + dy * (radius - 1) / 255, BI_INK);
    if (radius >= 10)
      mark(ui, cx + dx * (radius - 3) / 255, cy + dy * (radius - 3) / 255, 2, BI_MARK_SQUARE, accent(o, BI_INK));
    parts |= BI_PART_GRAPHIC;
  }
  ui->parts = (uint8_t)parts;
  close_item(ui);
  return event;
}

void bi_scope(bi_ui *ui, const char *label, const bi_blip *blips, int n, int sweep, const bi_opt *o) {
  widget w = open(ui, label, false, motion_of(o, BI_LIVE));
  bi_rect r = w.r;
  int d = imin(r.w, r.h);
  if (d >= 21) {
    bool named = capped(o, r.h >= 21 + ROW + 1 ? 2 : 1) == 2;
    if (named) {
      if (label) text(ui, r.x, r.y, 1, BI_INK, label, r.w);
      r = rect(r.x, r.y + ROW + 1, r.w, r.h - ROW - 1);
      d = imin(r.w, r.h);
    }
    int radius = (d - 1) / 2, cx = r.x + r.w / 2, cy = r.y + r.h / 2;
    if (cx + radius >= r.x + r.w) cx = r.x + r.w - 1 - radius;
    if (cy + radius >= r.y + r.h) cy = r.y + r.h - 1 - radius;
    circle(ui, cx, cy, radius, BI_INK, false);
    if (radius >= 16) circle(ui, cx, cy, radius * 2 / 3, BI_MUTED, false);
    if (radius >= 24) circle(ui, cx, cy, radius / 3, BI_MUTED, false);
    fill(ui, cx - radius, cy, 2 * radius + 1, 1, BI_MUTED);
    fill(ui, cx, cy - radius, 1, 2 * radius + 1, BI_A);
    if (sweep >= 0)
      line(ui, cx, cy, cx + sine(sweep) * (radius - 1) / 255, cy - sine(sweep + 64) * (radius - 1) / 255,
           accent(o, BI_B));
    for (int i = 0; blips && i < n; i++) {
      int bx = clamp32(blips[i].x, -100, 100), by = clamp32(blips[i].y, -100, 100);
      mark(ui, cx + bx * (radius - 3) / 100, cy - by * (radius - 3) / 100, 2, blips[i].mark,
           blips[i].ink ? blips[i].ink % BI_INKS : BI_INK);
    }
    ui->parts = (uint8_t)(BI_PART_GRAPHIC | (named ? BI_PART_LABEL : 0));
  }
  close_item(ui);
}

int bi_xy(bi_ui *ui, const char *label, int32_t *x, int32_t *y, int32_t lo, int32_t hi,
          const bi_opt *o) {
  widget w = open(ui, label, true, motion_of(o, BI_SETTLE));
  bi_rect r = w.r;
  int event = BI_NONE;
  if (w.focus && ui->focus_on) {
    if (ui->edit && ui->adjust && nudge(ui, ui->edit == 1 ? x : y, lo, hi, step_of(o)))
      event = BI_CHANGED;
    if (ui->ok) {
      ui->ok = false;
      if (!ui->edit) {
        ui->undo[0] = *x;
        ui->undo[1] = *y;
      }
      ui->edit = (uint8_t)((ui->edit + 1) % 3);
      if (!ui->edit && (*x != ui->undo[0] || *y != ui->undo[1])) event = BI_COMMITTED;
    }
    if (ui->back && ui->edit) {
      ui->back = false;
      ui->edit = 0;
      if (*x != ui->undo[0] || *y != ui->undo[1]) event = BI_CHANGED;
      *x = ui->undo[0];
      *y = ui->undo[1];
    }
    w.edit = ui->edit != 0;
  }
  char a[16], b[16];
  int dec = o ? o->decimals : 0, lw = text_w(label);
  format_number(a, lo, dec);
  format_number(b, hi, dec);
  int one = 9 + imax(text_w(a), text_w(b)), coords = 2 * one + 6;
  bool beside = label && r.w >= lw + 6 + coords;
  int level = r.w >= 15 && r.h >= 15 ? 1 : 0, head = 0;
  if (level && r.w >= coords && r.h >= 15 + ROW + 1) level = 2;
  if (level == 2 && label && (beside || r.h >= 15 + 2 * ROW + 1)) level = 3;
  level = capped(o, level);
  if (level == 2) head = ROW + 1;
  if (level == 3) head = beside ? ROW + 1 : 2 * ROW + 1;
  bi_rect plot = rect(r.x, r.y + head, r.w, r.h - head);
  if (w.hot && level) {
    if (ui->press) {
      ui->undo[0] = *x;
      ui->undo[1] = *y;
    }
    int32_t nx = scale_from(ui->tx - plot.x - 3, plot.w - 7, lo, hi, step_of(o));
    int32_t ny = scale_from(plot.y + plot.h - 4 - ui->ty, plot.h - 7, lo, hi, step_of(o));
    event = nx != *x || ny != *y ? BI_CHANGED : BI_NONE;
    *x = nx;
    *y = ny;
    if (ui->release) event = nx != ui->undo[0] || ny != ui->undo[1] ? BI_COMMITTED : BI_NONE;
  }
  if (level) {
    frame(ui, plot.x, plot.y, plot.w, plot.h, BI_INK);
    fill(ui, plot.x + 1, plot.y + plot.h / 2, plot.w - 2, 1, BI_MUTED);
    fill(ui, plot.x + plot.w / 2, plot.y + 1, 1, plot.h - 2, BI_A);
    int px = plot.x + 3 + scale_to(*x, lo, hi, plot.w - 7);
    int py = plot.y + plot.h - 4 - scale_to(*y, lo, hi, plot.h - 7);
    mark(ui, px, py, 3, BI_MARK_DIAMOND, accent(o, BI_INK));
  }
  if (level >= 2) {
    int cx = r.x, cy = r.y;
    if (level == 3) {
      label_text(ui, r.x, r.y, label, beside ? lw : r.w, w.hot, BI_INK);
      if (beside)
        cx = r.x + r.w - coords;
      else
        cy += ROW;
    }
    format_number(a, *x, dec);
    format_number(b, *y, dec);
    label_text(ui, cx, cy, "X", 5, w.edit && ui->edit == 1, BI_MUTED);
    number(ui, cx + 9, cy, 1, BI_INK, a, one - 9);
    label_text(ui, cx + one + 6, cy, "Y", 5, w.edit && ui->edit == 2, BI_MUTED);
    number(ui, cx + one + 15, cy, 1, BI_INK, b, one - 9);
  }
  if (level)
    ui->parts = (uint8_t)(BI_PART_GRAPHIC | (level >= 2 ? BI_PART_VALUE : 0) |
                          (level >= 3 ? BI_PART_LABEL : 0));
  close_item(ui);
  return event;
}

void bi_timeline(bi_ui *ui, const char *const *lanes, int lane_n, const bi_event *events, int event_n,
                 int32_t from, int32_t to, int32_t now, const bi_opt *o) {
  widget w = open(ui, lanes && lane_n > 0 ? lanes[0] : NULL, false, motion_of(o, BI_LIVE));
  bi_rect r = w.r;
  if (lanes && lane_n > 0 && r.w >= 24 && r.h >= lane_n * 5) {
    int widest = 0, level = 1;
    for (int i = 0; i < lane_n; i++) widest = imax(widest, text_w(lanes[i]));
    if (r.h >= lane_n * ROW && r.w >= widest + 5 + 40) level = 2;
    if (level == 2 && r.h >= lane_n * ROW + 11) level = 3;
    level = capped(o, level);
    int x = r.x + (level >= 2 ? widest + 5 : 0), width = r.x + r.w - x;
    int body = r.h - (level >= 3 ? 11 : 0), pitch = imin(body / lane_n, 24);
    for (int i = 0; i < lane_n; i++) {
      int cy = r.y + i * pitch + pitch / 2;
      if (level >= 2) text(ui, r.x, cy - 3, 1, BI_INK, lanes[i], widest);
      fill(ui, x, cy, width, 1, BI_MUTED);
    }
    for (int i = 0; events && i < event_n; i++) {
      if (events[i].lane >= lane_n || events[i].at < from || events[i].at > to) continue;
      int cy = r.y + events[i].lane * pitch + pitch / 2;
      mark(ui, x + 2 + scale_to(events[i].at, from, to, width - 5), cy, imin(2, pitch / 2), events[i].mark,
           events[i].ink ? events[i].ink % BI_INKS : BI_INK);
    }
    if (now >= from && now <= to)
      fill(ui, x + 2 + scale_to(now, from, to, width - 5), r.y, 1, pitch * lane_n, accent(o, BI_INK));
    if (level >= 3) {
      char a[16], b[16];
      int dec = o ? o->decimals : 0, y = r.y + pitch * lane_n + 1;
      format_number(a, from, dec);
      format_number(b, to, dec);
      ticks(ui, x, y, width, 3, width >= 100 ? 10 : 4, BI_INK);
      if (tiny_w(a) + tiny_w(b) + 4 <= width) {
        text(ui, x, y + 5, 0, BI_MUTED, a, width);
        text(ui, x + width - tiny_w(b), y + 5, 0, BI_MUTED, b, tiny_w(b));
      }
    }
    ui->parts = (uint8_t)(BI_PART_GRAPHIC | (level >= 2 ? BI_PART_LABEL : 0) |
                          (level >= 3 ? BI_PART_SCALE : 0));
  }
  close_item(ui);
}

static bi_panel make_panel(int w, int h, int format, int flags) {
  bi_panel p;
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
  p.palette = NULL;
  p.flush = NULL;
  p.refresh = NULL;
  p.busy = NULL;
  p.user = NULL;
  return p;
}

static bi_panel make_epd(int w, int h, int zoom) {
  bi_panel p = make_panel(w, h, BI_FMT_1H, BI_PAPER_IS_1 | BI_BISTABLE | BI_OLD_PLANE);
  p.zoom = (uint8_t)zoom;
  p.align = 8;
  p.partial_limit = 20;
  p.settle_ms = 400;
  p.full_every_ms = 3600000u;
  p.live_every_ms = 30000u;
  return p;
}

bi_panel bi_panel_oled_128x64(void) { return make_panel(128, 64, BI_FMT_1V, 0); }
bi_panel bi_panel_epd_212x104(void) { return make_epd(212, 104, 1); }
bi_panel bi_panel_epd_250x122(void) { return make_epd(250, 122, 1); }
bi_panel bi_panel_epd_296x128(void) { return make_epd(296, 128, 1); }
bi_panel bi_panel_epd_400x300(void) { return make_epd(400, 300, 1); }
bi_panel bi_panel_epd_800x480(void) { return make_epd(800, 480, 2); }

bi_panel bi_panel_epd_bwr_296x128(void) {
  bi_panel p = make_epd(296, 128, 1);
  p.format = BI_FMT_BWR;
  p.flags = BI_PAPER_IS_1 | BI_BISTABLE;
  p.partial_limit = 1;
  p.live_every_ms = 300000u;
  return p;
}

bi_panel bi_panel_tft_240x135(void) { return make_panel(240, 135, BI_FMT_565, 0); }
bi_panel bi_panel_tft_320x240(void) { return make_panel(320, 240, BI_FMT_565, 0); }

bi_panel bi_panel_web(int w, int h, int zoom) {
  bi_panel p = make_panel(w, h, BI_FMT_IDX8, 0);
  p.zoom = (uint8_t)clamp32(zoom, 1, 8);
  return p;
}
