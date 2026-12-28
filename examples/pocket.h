#ifndef BISTABLE_POCKET_H
#define BISTABLE_POCKET_H

#include "bistable_art.h"
#include "bistable_icons.h"

enum { POCKET_COUNT = 40 };

typedef struct {
  int32_t level[2], tracks[6], cells[4], gain, pan, cut, reso, mode, menu, freq, minute, spot;
  int32_t low_cut[24], tone[24], swirl[40], decay[24], clip[60], heat[24];
  int32_t knobs[3];
  int tick;
  bool lit;
} pocket_state;

static inline void pocket_step(pocket_state *p, int by) {
  static const int8_t wave[24] = {0, 13, 25, 35, 43, 48, 50, 48, 43, 35, 25, 13, 0, -13, -25, -35, -43, -48, -50, -48, -43, -35, -25, -13};
  p->tick += by;
  int t = p->tick;
  for (int i = 0; i < 2; i++) p->level[i] = 48 + wave[(t * 5 + i * 3) % 24] / 2 + wave[(t * 7 + i) % 24] / 5;
  for (int i = 0; i < 6; i++) p->tracks[i] = 52 + wave[(t * 3 + i * 7) % 24] * 4 / 5;
  for (int i = 0; i < 40; i++) p->swirl[i] = wave[(i * 3 + t) % 24];
}

static inline void pocket_init(pocket_state *p) {
  static const int8_t bend[24] = {0, 0, 0, 0, 1, 2, 4, 8, 14, 22, 30, 37, 42, 45, 47, 48, 49, 50, 50, 50, 50, 50, 50, 50};
  static const int8_t tone[24] = {20, 19, 17, 13, 8, 2, -4, -9, -12, -13, -13, -12, -10, -7, -3, 1, 6, 11, 15, 18, 20, 21, 22, 22};
  static const int8_t fall[24] = {100, 98, 96, 93, 88, 80, 70, 60, 51, 43, 36, 30, 25, 21, 17, 14, 11, 9, 7, 5, 4, 3, 2, 1};
  static const uint8_t heat[24] = {16, 16, 16, 16, 16, 17, 20, 21, 21, 20, 18, 18, 18, 18, 18, 19, 20, 21, 21, 21, 21, 19, 17, 16};
  uint8_t *raw = (uint8_t *)p;
  for (size_t i = 0; i < sizeof *p; i++) raw[i] = 0;
  for (int i = 0; i < 24; i++) {
    p->low_cut[i] = bend[i];
    p->tone[i] = tone[i];
    p->decay[i] = fall[i];
    p->heat[i] = heat[i];
  }
  uint32_t n = 77;
  for (int i = 0; i < 60; i++) {
    n = (n ^ n >> 13) * 1597334677u;
    p->clip[i] = (int32_t)(n >> 26) + 4 + (i % 15 < 6 ? (6 - i % 15) * 22 : 0);
  }
  for (int i = 0; i < 4; i++) p->cells[i] = 372 + i * 9 - (i == 2) * 30;
  p->gain = 4;
  p->pan = -14;
  p->cut = 62;
  p->reso = 35;
  p->mode = 1;
  p->menu = 1;
  p->freq = 440;
  p->minute = 24;
  p->spot = 50;
  p->knobs[0] = 80;
  p->knobs[1] = 45;
  p->knobs[2] = 20;
  p->lit = true;
  pocket_step(p, 5);
}

static inline void pocket_meters(bi_ui *ui, pocket_state *p) {
  static const char *const sides[] = {"L", "R"};
  bi_levels(ui, NULL, sides, p->level, 2, 0, 100, -1, NULL);
}

static inline void pocket_effect(bi_ui *ui, const char *slot, const char *name) {
  static const int16_t split[4] = {-11, -7, 1, -7};
  bi_rows(ui, 4, split);
  bi_plate(ui, NULL, slot, NULL, NULL);
  bi_label(ui, name, NULL);
}

static inline void pocket_track(bi_ui *ui, const char *number, const char *name, const char *value) {
  static const int16_t split[3] = {-18, -7, 1};
  bi_rows(ui, 3, split);
  bi_plate(ui, "TR", number, BI_ICON_STEREO, NULL);
  bi_table(ui, &name, &value, 1, NULL);
}

static inline void pocket_picture(bi_ui *ui, const bi_drawing *art, int frame, const char *label) {
  bi_art(ui, label, art, frame, NULL);
}

static inline void pocket_draw(bi_ui *ui, pocket_state *p, int which) {
  static const char *const menu[] = {"SOLO", "USB", "KNOBS", "METERS", "LIMIT", "NOTES"};
  static const char *const modes[] = {BI_ICON_MONO, BI_ICON_STEREO, BI_ICON_LOOP};
  static const char *const numbers[] = {"1", "2", "3", "4", "5", "6"};
  static const char *const bands[] = {"HIGH", "MID", "LOW"};
  static const char *const cells[] = {"A", "B", "C", "D"};
  static const int16_t beside[2] = {1, -15}, big[2] = {-11, 1}, top[2] = {1, -7}, under[2] = {1, -16};
  static const int32_t solo[6] = {80, 0, 0, 0, 62, 0};
  bi_opt plain = {0}, percent = {0}, degrees = {0}, volts = {0};
  int t = p->tick;
  percent.unit = "%";
  degrees.unit = "\xC2\xB0";
  plain.max_parts = 1;
  volts.decimals = 2;
  switch (which) {
    case 0:
      bi_rows(ui, 2, (const int16_t[]){-34, 1});
      bi_plate(ui, NULL, "48", NULL, NULL);
      bi_label(ui, "BY 64\nDOTS", NULL);
      bi_done(ui);
      break;
    case 1:
      bi_cols(ui, 2, beside);
      bi_rows(ui, 3, (const int16_t[]){-7, 1, -16});
      bi_label(ui, BI_ICON_BATTERY_3 BI_ICON_POWER, NULL);
      bi_skip(ui);
      bi_value(ui, NULL, p->level[1], NULL);
      bi_done(ui);
      pocket_meters(ui, p);
      bi_done(ui);
      break;
    case 2:
      bi_cols(ui, 2, beside);
      bi_rows(ui, 2, under);
      bi_plate(ui, NULL, "2", NULL, NULL);
      bi_value(ui, NULL, p->level[0], NULL);
      bi_done(ui);
      pocket_meters(ui, p);
      bi_done(ui);
      break;
    case 3:
      bi_cols(ui, 2, beside);
      bi_ruler(ui, "CH", &p->spot, 0, 100, NULL);
      pocket_meters(ui, p);
      bi_done(ui);
      break;
    case 4: pocket_picture(ui, &bi_art_metronome, (const uint8_t[]){0, 1, 2, 1}[t / 4 & 3], "100"); break;
    case 5: bi_list(ui, NULL, menu, 6, &p->menu, NULL); break;
    case 6:
      bi_rows(ui, 2, top);
      bi_icon(ui, modes[p->mode], NULL, NULL);
      bi_label(ui, "STEREO", NULL);
      bi_done(ui);
      break;
    case 7: pocket_picture(ui, &bi_art_plug, 0, "MAIN"); break;
    case 8:
      pocket_track(ui, "1", "63", "HZ");
      bi_curve(ui, NULL, p->low_cut, 24, -8, 58, NULL);
      bi_done(ui);
      break;
    case 9:
      pocket_track(ui, "2", "EQ", "+6.1");
      bi_curve(ui, NULL, p->tone, 24, -30, 30, NULL);
      bi_done(ui);
      break;
    case 10:
      pocket_track(ui, "3", "COMP", "4:1");
      bi_vu(ui, NULL, p->level[0], 0, 100, NULL);
      bi_done(ui);
      break;
    case 11:
      pocket_track(ui, "4", "+4", "DB");
      bi_knob(ui, NULL, &p->cut, 0, 100, NULL);
      bi_done(ui);
      break;
    case 12:
      bi_rows(ui, 2, (const int16_t[]){-18, 1});
      bi_plate(ui, "TR", "5", BI_ICON_STEREO, NULL);
      bi_balance(ui, "PAN", "L", "R", &p->pan, -50, 50, NULL);
      bi_done(ui);
      break;
    case 13:
      bi_rows(ui, 2, top);
      bi_levels(ui, NULL, numbers, solo, 6, 0, 100, 0, NULL);
      bi_label(ui, "SOLO", NULL);
      bi_done(ui);
      break;
    case 14:
      bi_rows(ui, 2, top);
      bi_levels(ui, NULL, numbers, p->tracks, 6, 0, 100, 2, NULL);
      bi_label(ui, "TRACKS", NULL);
      bi_done(ui);
      break;
    case 15:
      bi_rows(ui, 2, big);
      bi_plate(ui, NULL, "EQ", NULL, NULL);
      bi_hints(ui, bands, p->knobs, 3, NULL);
      bi_done(ui);
      break;
    case 16: pocket_picture(ui, &bi_art_speaker, t / 2 % 3, "RETURN"); break;
    case 17:
      pocket_effect(ui, "II", "CHORUS");
      bi_curve(ui, NULL, p->swirl, 40, -60, 60, NULL);
      bi_label(ui, "SUBTLE", NULL);
      bi_done(ui);
      break;
    case 18:
      pocket_effect(ui, "I", "REVERB");
      bi_spark(ui, NULL, p->decay, 24, &plain);
      bi_label(ui, "DRONE", NULL);
      bi_done(ui);
      break;
    case 19:
      pocket_effect(ui, "II", "TRIM");
      bi_wave(ui, NULL, p->clip, 60, 14, 46, NULL);
      bi_label(ui, "12-88", NULL);
      bi_done(ui);
      break;
    case 20: pocket_picture(ui, &bi_art_tape, t / 2, "SIDE A"); break;
    case 21:
      bi_rows(ui, 2, big);
      bi_plate(ui, NULL, "FILTER", NULL, NULL);
      bi_cols(ui, 2, NULL);
      bi_knob(ui, "CUT", &p->cut, 0, 100, NULL);
      bi_knob(ui, "RES", &p->reso, 0, 100, NULL);
      bi_done(ui);
      bi_done(ui);
      break;
    case 22: pocket_picture(ui, &bi_art_cup, t / 3, "03:20"); break;
    case 23: pocket_picture(ui, &bi_art_plant, 2, "61%"); break;
    case 24: pocket_picture(ui, &bi_art_plant, 0, "WATER!"); break;
    case 25:
      bi_rows(ui, 3, (const int16_t[]){-22, 1, -7});
      bi_plate(ui, NULL, "A", NULL, NULL);
      bi_vu(ui, NULL, 50 + p->swirl[0] / 4, 0, 100, NULL);
      bi_value(ui, "HZ", p->freq, NULL);
      bi_done(ui);
      break;
    case 26: pocket_picture(ui, &bi_art_hourglass, t / 12, "24 MIN"); break;
    case 27: pocket_picture(ui, &bi_art_camera, t % 24 == 23, "128/500"); break;
    case 28: pocket_picture(ui, &bi_art_printer, t / 10, "84/200"); break;
    case 29: pocket_picture(ui, &bi_art_fan, t % 3, "40%"); break;
    case 30: pocket_picture(ui, &bi_art_bulb, p->lit, "ON"); break;
    case 31: pocket_picture(ui, &bi_art_moon, 3, "GIBBOUS"); break;
    case 32: pocket_picture(ui, &bi_art_dice, t / 12 * 5 + 5, NULL); break;
    case 33: bi_qr(ui, "WI-FI", "WIFI:T:WPA;S:Bench;P:tea+solder;;", NULL); break;
    case 34:
      bi_rows(ui, 3, (const int16_t[]){-26, 1, -7});
      bi_plate(ui, NULL, "38", NULL, NULL);
      bi_value(ui, NULL, 4, NULL);
      bi_label(ui, "MIN", NULL);
      bi_done(ui);
      break;
    case 35:
      bi_rows(ui, 3, (const int16_t[]){1, -16, -7});
      bi_vu(ui, NULL, 24, 0, 50, NULL);
      bi_value(ui, NULL, 24, NULL);
      bi_label(ui, "KM/H", NULL);
      bi_done(ui);
      break;
    case 36: pocket_picture(ui, &bi_art_cat, t % 24 == 23, "08:10"); break;
    case 37:
      bi_rows(ui, 3, (const int16_t[]){-16, 1, -7});
      bi_value(ui, NULL, 21, &degrees);
      bi_curve(ui, NULL, p->heat, 24, 14, 23, NULL);
      bi_label(ui, "TODAY", NULL);
      bi_done(ui);
      break;
    case 38:
      bi_rows(ui, 2, (const int16_t[]){-7, 1});
      bi_value(ui, "V", 1512, &volts);
      bi_levels(ui, NULL, cells, p->cells, 4, 300, 420, 2, NULL);
      bi_done(ui);
      break;
    default:
      bi_rows(ui, 4, (const int16_t[]){-7, 1, 1, 1});
      bi_icon(ui, BI_ICON_BATTERY_2, NULL, NULL);
      bi_meter(ui, "IN", 62, 0, 100, &percent);
      bi_meter(ui, "OUT", 35, 0, 100, &percent);
      bi_switch(ui, "USB", &p->lit, NULL);
      bi_done(ui);
      break;
  }
}

static inline void pocket_wall(bi_ui *ui, pocket_state *p, int first, int across, int down) {
  bi_rows(ui, down, NULL);
  for (int y = 0; y < down; y++) {
    bi_cols(ui, across, NULL);
    for (int x = 0; x < across; x++) pocket_draw(ui, p, (first + y * across + x) % POCKET_COUNT);
    bi_done(ui);
  }
  bi_done(ui);
}

#endif
