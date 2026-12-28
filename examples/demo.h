#ifndef BISTABLE_DEMO_H
#define BISTABLE_DEMO_H

#include "bistable.h"

enum { DEMO_POWER, DEMO_SYNTH, DEMO_ROOM, DEMO_RADAR, DEMO_COUNT };

typedef struct {
  int32_t battery, solar, load, temp, target, humidity;
  int32_t cutoff, resonance, drive, mix, tempo, wave, bank;
  int32_t pad_x, pad_y, mode, beat, sweep;
  int32_t history[48];
  bool pump, fan, run, armed;
  bi_blip blips[4];
  bi_event events[14];
} demo_state;

static const char *const demo_modes[] = {"OFF", "HEAT", "COOL", "AUTO"};
static const char *const demo_waves[] = {"SIN", "TRI", "SAW", "SQR"};
static const char *const demo_lanes[] = {"KCK", "SNR", "HAT"};

static inline void demo_init(demo_state *d) {
  static const int8_t wave[48] = {2,  3,  4,  6,  9,  12, 16, 20, 25, 31, 36, 40, 44, 47, 49, 50,
                                  50, 49, 47, 45, 42, 40, 39, 39, 40, 42, 45, 47, 48, 47, 44, 40,
                                  35, 30, 25, 21, 17, 14, 12, 10, 9,  8,  8,  9,  11, 14, 18, 23};
  static const bi_blip blips[4] = {{-30, 28, BI_MARK_PLUS, BI_B},
                                   {24, 40, BI_MARK_DIAMOND, BI_INK},
                                   {37, -25, BI_MARK_CROSS, BI_D},
                                   {-24, -47, BI_MARK_SQUARE, BI_C}};
  static const uint8_t beats[14] = {0, 4, 8, 12, 14, 4, 12, 15, 1, 3, 5, 7, 9, 11};
  uint8_t *raw = (uint8_t *)d;
  for (size_t i = 0; i < sizeof *d; i++) raw[i] = 0;
  d->battery = 82;
  d->solar = 1240;
  d->load = 386;
  d->temp = 215;
  d->target = 220;
  d->humidity = 48;
  d->cutoff = 64;
  d->resonance = 30;
  d->drive = 45;
  d->mix = 76;
  d->tempo = 120;
  d->wave = 2;
  d->pad_x = 35;
  d->pad_y = 60;
  d->mode = 1;
  d->beat = 6;
  d->sweep = 40;
  d->pump = d->run = d->armed = true;
  for (int i = 0; i < 48; i++) d->history[i] = wave[i];
  for (int i = 0; i < 4; i++) d->blips[i] = blips[i];
  for (int i = 0; i < 14; i++) {
    d->events[i].at = beats[i];
    d->events[i].lane = (uint8_t)(i < 5 ? 0 : i < 8 ? 1 : 2);
    d->events[i].mark = (uint8_t)(i < 5 ? BI_MARK_SQUARE : i < 8 ? BI_MARK_DIAMOND : BI_MARK_TICK);
    d->events[i].ink = BI_INK;
  }
}

static inline void demo_step(demo_state *d) {
  d->sweep = (d->sweep + 6) & 255;
  d->beat = d->run ? (d->beat + 1) & 15 : d->beat;
  int32_t first = d->history[0];
  for (int i = 0; i < 47; i++) d->history[i] = d->history[i + 1];
  d->history[47] = first;
  d->solar = 1000 + d->history[47] * 8;
  d->load = 300 + d->history[24] * 4;
}

static inline void demo_power(bi_ui *ui, demo_state *d) {
  bi_opt percent = {0}, watts = {0}, solar = {0};
  percent.unit = "%";
  watts.unit = solar.unit = "W";
  watts.ink = BI_D;
  solar.ink = BI_B;
  solar.history = d->history;
  solar.history_len = 48;
  bi_auto(ui, 4, 58, 26);
  bi_meter(ui, "BATTERY", d->battery, 0, 100, &percent);
  bi_meter(ui, "SOLAR", d->solar, 0, 2000, &solar);
  bi_meter(ui, "LOAD", d->load, 0, 2000, &watts);
  bi_rows(ui, 2, NULL);
  bi_lamp(ui, "GRID", d->armed, NULL);
  bi_switch(ui, "PUMP", &d->pump, NULL);
  bi_done(ui);
  bi_done(ui);
}

static inline void demo_synth(bi_ui *ui, demo_state *d) {
  bi_opt accent = {0}, bpm = {0};
  accent.ink = BI_A;
  bpm.unit = "BPM";
  bi_auto(ui, 8, 60, 20);
  bi_knob(ui, "CUTOFF", &d->cutoff, 0, 127, &accent);
  bi_knob(ui, "RESO", &d->resonance, 0, 127, &accent);
  bi_fader(ui, "DRIVE", &d->drive, 0, 100, NULL);
  bi_fader(ui, "MIX", &d->mix, 0, 100, NULL);
  bi_select(ui, "WAVE", demo_waves, 4, &d->wave, NULL);
  bi_stepper(ui, "TEMPO", &d->tempo, 40, 240, &bpm);
  bi_timeline(ui, demo_lanes, 3, d->events, 14, 0, 15, d->beat, NULL);
  bi_switch(ui, "RUN", &d->run, NULL);
  bi_done(ui);
}

static inline void demo_room(bi_ui *ui, demo_state *d) {
  static const int16_t split[2] = {3, 2};
  bi_opt degrees = {0}, target = {0}, percent = {0};
  bool wide = bi_peek(ui).w >= 180;
  degrees.unit = target.unit = "\xC2\xB0" "C";
  degrees.decimals = target.decimals = 1;
  degrees.history = d->history;
  degrees.history_len = 48;
  target.step = 5;
  percent.unit = "%";
  if (wide) {
    bi_cols(ui, 2, split);
    bi_value(ui, "LIVING ROOM", d->temp, &degrees);
  }
  bi_auto(ui, wide ? 4 : 5, 58, 18);
  if (!wide) bi_value(ui, "ROOM", d->temp, &degrees);
  bi_fader(ui, "TARGET", &d->target, 100, 300, &target);
  bi_select(ui, "MODE", demo_modes, 4, &d->mode, NULL);
  bi_meter(ui, "HUMIDITY", d->humidity, 0, 100, &percent);
  bi_switch(ui, "FAN", &d->fan, NULL);
  bi_done(ui);
  if (wide) bi_done(ui);
}

static inline void demo_radar(bi_ui *ui, demo_state *d) {
  static const int16_t split[2] = {1, 1};
  bool wide = bi_peek(ui).w >= 120;
  bi_opt sweep = {0};
  sweep.ink = BI_B;
  if (wide) {
    bi_cols(ui, 2, split);
    bi_scope(ui, "SCOPE", d->blips, 4, (int)d->sweep, &sweep);
  }
  bi_auto(ui, wide ? 3 : 4, 50, 18);
  if (!wide) bi_scope(ui, "SCOPE", d->blips, 4, (int)d->sweep, &sweep);
  bi_xy(ui, "AIM", &d->pad_x, &d->pad_y, 0, 100, NULL);
  bi_spark(ui, "SIGNAL", d->history, 48, NULL);
  bi_switch(ui, "ARMED", &d->armed, NULL);
  bi_done(ui);
  if (wide) bi_done(ui);
}

static inline void demo_draw(bi_ui *ui, demo_state *d, int which) {
  switch (which) {
    case DEMO_POWER: demo_power(ui, d); break;
    case DEMO_SYNTH: demo_synth(ui, d); break;
    case DEMO_ROOM: demo_room(ui, d); break;
    default: demo_radar(ui, d); break;
  }
}

#endif
