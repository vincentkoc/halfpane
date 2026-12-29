#ifndef BISTABLE_DEMO_H
#define BISTABLE_DEMO_H

#include "bistable_art.h"
#include "bistable_icons.h"
#ifndef DEMO_PHOTO_READY
#include "demo_lake.h"
#endif

enum {
  DEMO_POWER,
  DEMO_SYNTH,
  DEMO_ROOM,
  DEMO_RADAR,
  DEMO_WEATHER,
  DEMO_GROOVE,
  DEMO_LANGUAGE,
  DEMO_ICONS,
  DEMO_CONSOLE,
  DEMO_OFFGRID,
  DEMO_STATION,
  DEMO_PLAYER,
  DEMO_SERVER,
  DEMO_WATCH,
  DEMO_KEYS,
  DEMO_FLIGHT,
  DEMO_HEALTH,
  DEMO_MONEY,
  DEMO_TRIP,
  DEMO_PHOTO,
  DEMO_RADIO,
  DEMO_TRACK,
  DEMO_SETUP,
  DEMO_MARKS,
  DEMO_HEBREW,
  DEMO_COUNT
};

typedef struct {
  int32_t battery, solar, load, temp, target, humidity;
  int32_t cutoff, resonance, drive, mix, tempo, wave, bank;
  int32_t pad_x, pad_y, mode, beat, sweep;
  int32_t gain, peak, volume, language, swing, channels[4];
  int32_t song, from, to, seconds, walked;
  int32_t speed, height, heading, pitch, roll, pulse;
  int32_t history[48], bands[16];
  uint32_t steps[4], notes;
  bool pump, fan, run, armed, loop, mute, taken;
  bi_blip blips[4];
  bi_event events[14];
  uint8_t band[24][48];
  int32_t row, step;
  bi_blip path[40];
  char secret[24];
  int32_t network;
  bool joined;
} demo_state;

static const char *const demo_modes[] = {"OFF", "HEAT", "COOL", "AUTO"};
static const char *const demo_waves[] = {"SIN", "TRI", "SAW", "SQR"};
static const char *const demo_lanes[] = {"KCK", "SNR", "HAT"};
static const char *const demo_songs[] = {"TIDE", "EMBER", "PAPER", "NIGHT", "SALT", "FIELD", "HARBOR", "TRAIN"};
static const char *const demo_facts[] = {"ADDRESS", "UP", "DISK", "TEMP"};
static const char *const demo_values[] = {"10.0.0.2", "41 DAYS", "61%", ("48\xC2\xB0" "C")};
static const char *const demo_lines[] = {"09:12 BACKUP DONE", "09:20 LOGIN OK", "09:31 FAN 40%", "09:41 READY",
                                         "09:12 BACKUP DONE", "09:20 LOGIN OK", "09:31 FAN 40%"};
static const char *const demo_buttons[] = {BI_ICON_PREVIOUS, BI_ICON_PLAY, BI_ICON_NEXT};
static const char *const demo_hits[] = {"KCK", "SNR", "HAT", "CLP", "TOM", "RIM", "COW", "CSH"};

static inline void demo_sweep(demo_state *d) {
  static const uint8_t shape[5] = {40, 120, 255, 120, 40};
  uint32_t n = (uint32_t)d->step * 2654435761u + 7;
  uint8_t *line = d->band[d->row];
  int drift = 30 + (int)(d->history[d->step % 48] / 8);
  for (int i = 0; i < 64; i++) {
    n = (n ^ n >> 13) * 1597334677u;
    line[i] = (uint8_t)(n >> 26);
  }
  for (int i = 0; i < 5; i++) {
    line[10 + i] = shape[i];
    if (d->step % 9 < 5) line[drift + i] = (uint8_t)(shape[i] * 3 / 4);
  }
}

static inline void demo_walk(demo_state *d, bi_blip *p, int at) {
  int leg = (at + d->step) % 24;
  p->x = (int8_t)((leg < 12 ? leg : 24 - leg) * 10 - 60 + at / 2);
  p->y = (int8_t)(at * 4 - 85);
  p->mark = BI_MARK_DIAMOND;
  p->ink = BI_D;
}

static inline void demo_init(demo_state *d) {
  static const int8_t wave[48] = {2,  3,  4,  6,  9,  12, 16, 20, 25, 31, 36, 40, 44, 47, 49, 50,
                                  50, 49, 47, 45, 42, 40, 39, 39, 40, 42, 45, 47, 48, 47, 44, 40,
                                  35, 30, 25, 21, 17, 14, 12, 10, 9,  8,  7,  6,  5,  4,  3,  2};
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
  d->gain = -60;
  d->peak = 72;
  d->volume = 65;
  d->swing = 12;
  d->steps[0] = 0x1111;
  d->steps[1] = 0x1010;
  d->steps[2] = 0x5555;
  d->steps[3] = 0x8420;
  d->channels[0] = 74;
  d->channels[1] = 58;
  d->channels[2] = 66;
  d->channels[3] = 31;
  d->song = 2;
  d->from = 20;
  d->to = 70;
  d->seconds = 83;
  d->walked = 7240;
  d->notes = 0x91;
  d->speed = 128;
  d->height = 2480;
  d->heading = 42;
  d->pitch = 4;
  d->roll = 14;
  d->pulse = 64;
  for (int i = 0; i < 16; i++) d->bands[i] = wave[(i * 7 + 9) % 48] * 2;
  d->pump = d->run = d->armed = d->loop = true;
  for (int i = 0; i < 48; i++) d->history[i] = wave[i];
  for (int i = 0; i < 4; i++) d->blips[i] = blips[i];
  for (int i = 0; i < 14; i++) {
    d->events[i].at = beats[i];
    d->events[i].lane = (uint8_t)(i < 5 ? 0 : i < 8 ? 1 : 2);
    d->events[i].mark = (uint8_t)(i < 5 ? BI_MARK_SQUARE : i < 8 ? BI_MARK_DIAMOND : BI_MARK_TICK);
    d->events[i].ink = BI_INK;
  }
  for (; d->step < 24; d->step++) {
    d->row = d->step;
    demo_sweep(d);
  }
  d->row = 23;
  for (int i = 0; i < 40; i++) demo_walk(d, &d->path[i], i);
}

static inline void demo_step(demo_state *d) {
  d->sweep = (d->sweep + 6) & 255;
  d->beat = d->run ? (d->beat + 1) & 15 : d->beat;
  int32_t first = d->history[0];
  d->step = (d->step + 1) % 4320;
  d->row = (d->row + 1) % 24;
  demo_sweep(d);
  for (int i = 0; i < 47; i++) d->history[i] = d->history[i + 1];
  d->history[47] = first;
  d->solar = 1000 + d->history[47] * 8;
  d->load = 300 + d->history[24] * 4;
  d->peak = 40 + d->history[12];
  static const uint32_t chords[4] = {0x91, 0x221, 0x884, 0x94};
  if (d->run) d->notes = chords[d->beat / 4];
  if (d->beat % 8 == 0 && d->run) d->seconds = (d->seconds + 1) % 214;
  for (int i = 0; i < 16; i++) d->bands[i] = d->history[(i * 7 + 9) % 48] * 2;
  d->roll = d->history[10] * 7 / 10 - 18;
  d->pitch = d->history[30] / 5 - 4;
  d->speed = 112 + d->history[20] / 2;
  d->height = 2300 + d->history[36] * 6;
  d->heading = (d->heading + 360 + d->roll / 9) % 360;
  d->pulse = 58 + d->history[40] / 4;
  for (int i = 0; i < 40; i++) demo_walk(d, &d->path[i], i);
  for (int i = 0; i < 4; i++) d->channels[i] = 20 + d->history[(47 + i * 13) % 48] * (4 + i) / 4;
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
  static const int16_t split[2] = {3, 1};
  bool wide = bi_peek(ui).w >= 120;
  bi_opt sweep = {0};
  sweep.ink = BI_B;
  if (!wide) {
    bi_rows(ui, 2, split);
    bi_scope(ui, "SCOPE", d->blips, 4, (int)d->sweep, &sweep);
    bi_cols(ui, 2, NULL);
    bi_spark(ui, "SIGNAL", d->history, 48, NULL);
    bi_switch(ui, "ARMED", &d->armed, NULL);
    bi_done(ui);
    bi_done(ui);
    return;
  }
  bi_cols(ui, 2, NULL);
  bi_scope(ui, "SCOPE", d->blips, 4, (int)d->sweep, &sweep);
  bi_auto(ui, 3, 50, 18);
  bi_xy(ui, "AIM", &d->pad_x, &d->pad_y, 0, 100, NULL);
  bi_spark(ui, "SIGNAL", d->history, 48, NULL);
  bi_switch(ui, "ARMED", &d->armed, NULL);
  bi_done(ui);
  bi_done(ui);
}

static inline void demo_weather(bi_ui *ui, demo_state *d) {
  static const char *const badges[] = {"09:41", BI_ICON_WIFI_3, BI_ICON_BATTERY_3};
  static const int16_t split[3] = {-10, 3, 2};
  static const char *const icons[] = {BI_ICON_CLOUD, BI_ICON_RAIN, BI_ICON_SUN, BI_ICON_SNOW};
  static const char *const days[] = {"TUE 18", "WED 14", "THU 21", "FRI -2"};
  bi_opt degrees = {0}, sun = {0};
  degrees.unit = "\xC2\xB0" "C";
  degrees.decimals = 1;
  degrees.history = d->history;
  degrees.history_len = 48;
  sun.ink = BI_B;
  bi_rows(ui, 3, split);
  bi_status(ui, "WEATHER", badges, 3, NULL);
  bi_cols(ui, 2, NULL);
  bi_icon(ui, BI_ICON_SUN, "SUNNY", &sun);
  bi_value(ui, "NOW", d->temp, &degrees);
  bi_done(ui);
  bi_cols(ui, 4, NULL);
  for (int i = 0; i < 4; i++) bi_icon(ui, icons[i], days[i], NULL);
  bi_done(ui);
  bi_done(ui);
}

static inline void demo_groove(bi_ui *ui, demo_state *d) {
  static const char *const tracks[] = {"KCK", "SNR", "HAT", "CLP"};
  static const uint8_t inks[] = {BI_A, BI_B, BI_C, BI_D};
  static const int16_t split[3] = {-10, 3, 2};
  const char *badges[] = {d->loop ? "LOOP" : "ONCE", "120", d->run ? BI_ICON_PLAY : BI_ICON_PAUSE};
  bi_opt percent = {0};
  percent.unit = "%";
  bi_rows(ui, 3, split);
  bi_status(ui, "BEATS", badges, 3, NULL);
  bi_rows(ui, 4, NULL);
  for (int i = 0; i < 4; i++) {
    bi_opt o = {0};
    o.ink = inks[i];
    bi_steps(ui, tracks[i], &d->steps[i], 16, (int)d->beat, &o);
  }
  bi_done(ui);
  bi_auto(ui, 4, 52, 20);
  bi_knob(ui, "CUT", &d->cutoff, 0, 127, NULL);
  bi_knob(ui, "SWG", &d->swing, 0, 50, &percent);
  bi_fader(ui, BI_ICON_VOLUME, &d->volume, 0, 100, &percent);
  bi_switch(ui, "RUN", &d->run, NULL);
  bi_done(ui);
  bi_done(ui);
}

/* Call bi_rtl before bi_begin, and add bi_hebrew with bi_font. */
static inline void demo_hebrew(bi_ui *ui, demo_state *d) {
  static const char *const modes[] = {"חימום", "קירור", "כבוי"};
  static const char *const badges[] = {"09:41", BI_ICON_WIFI_2, BI_ICON_BATTERY_CHARGING};
  static const int16_t split[2] = {-10, 1};
  bi_opt degrees = {0}, target = {0}, percent = {0};
  degrees.unit = target.unit = "\xC2\xB0" "C";
  degrees.decimals = target.decimals = 1;
  degrees.ink = BI_B;
  target.step = 5;
  percent.unit = "%";
  bi_rows(ui, 2, split);
  bi_status(ui, "סלון", badges, 3, NULL);
  bi_auto(ui, 5, 56, 22);
  bi_value(ui, "טמפרטורה", d->temp, &degrees);
  bi_fader(ui, "יעד", &d->target, 100, 300, &target);
  bi_meter(ui, "לחות", d->humidity, 0, 100, &percent);
  bi_select(ui, "מצב", modes, 3, &d->mode, NULL);
  bi_switch(ui, "מאוורר", &d->fan, NULL);
  bi_done(ui);
  bi_done(ui);
}

static inline void demo_language(bi_ui *ui, demo_state *d) {
  static const char *const names[] = {"中文", "日本語", "한국어", "ENGLISH"};
  static const char *const text[4][5] = {{"客厅", "温度", "目标", "湿度", "风扇"},
                                         {"リビング", "温度", "設定", "湿度", "送風"},
                                         {"거실", "온도", "목표", "습도", "선풍기"},
                                         {"LIVING ROOM", "TEMP", "TARGET", "HUMIDITY", "FAN"}};
  static const char *const badges[] = {BI_ICON_WIFI_2, BI_ICON_BATTERY_CHARGING};
  static const int16_t split[2] = {-10, 1};
  const char *const *t = text[d->language & 3];
  bi_opt degrees = {0}, target = {0}, percent = {0};
  degrees.unit = target.unit = "\xC2\xB0" "C";
  degrees.decimals = target.decimals = 1;
  degrees.ink = BI_B;
  target.step = 5;
  percent.unit = "%";
  bi_rows(ui, 2, split);
  bi_status(ui, t[0], badges, 2, NULL);
  bi_auto(ui, 5, 56, 22);
  bi_select(ui, "LANG", names, 4, &d->language, NULL);
  bi_value(ui, t[1], d->temp, &degrees);
  bi_fader(ui, t[2], &d->target, 100, 300, &target);
  bi_meter(ui, t[3], d->humidity, 0, 100, &percent);
  bi_switch(ui, t[4], &d->fan, NULL);
  bi_done(ui);
  bi_done(ui);
}

static inline void demo_icons(bi_ui *ui, demo_state *d) {
  (void)d;
  bi_auto(ui, 64, 14, 14);
  for (int i = 0; i < 64; i++) {
    char name[4] = {(char)0xEE, (char)0x80, (char)(0x80 + i), 0};
    bi_icon(ui, name, NULL, NULL);
  }
  bi_done(ui);
}

static inline void demo_console(bi_ui *ui, demo_state *d) {
  static const char *const badges[] = {"44.1 KHZ", BI_ICON_CLOCK " 09:41", BI_ICON_WIFI_3, BI_ICON_BATTERY_FULL};
  static const char *const tracks[] = {"KCK", "SNR", "HAT", "CLP"};
  static const char *const strips[] = {"CH 1", "CH 2", "CH 3", "CH 4"};
  static const uint8_t inks[] = {BI_A, BI_B, BI_C, BI_D};
  static const int16_t split[3] = {-16, 5, 3}, thirds[3] = {4, 5, 4}, halves[2] = {1, 1};
  bi_opt gain = {0}, peak = {0}, green = {0}, blue = {0}, bpm = {0}, percent = {0};
  bool wide = bi_peek(ui).w >= 280;
  gain.unit = peak.unit = "DB";
  gain.decimals = 1;
  gain.history = d->history;
  gain.history_len = 48;
  gain.ink = blue.ink = BI_A;
  peak.has_peak = true;
  peak.peak = 90;
  peak.ink = green.ink = BI_B;
  bpm.unit = "BPM";
  percent.unit = "%";
  if (!wide) {
    static const int16_t stack[7] = {-9, 5, 6, 5, 5, 3, -9};
    bi_rows(ui, 7, stack);
    bi_status(ui, "BISTABLE", &badges[2], 2, NULL);
    bi_cols(ui, 2, NULL);
    bi_fader(ui, "GAIN", &d->gain, -240, 120, &gain);
    bi_meter(ui, "PEAK", d->peak, 0, 100, &peak);
    bi_done(ui);
    bi_cols(ui, 2, NULL);
    bi_scope(ui, "SCOPE", d->blips, 4, (int)d->sweep, &green);
    bi_xy(ui, "PAD", &d->pad_x, &d->pad_y, 0, 100, NULL);
    bi_done(ui);
    bi_cols(ui, 2, NULL);
    bi_knob(ui, "CUTOFF", &d->cutoff, 0, 127, &blue);
    bi_stepper(ui, "TEMPO", &d->tempo, 40, 240, &bpm);
    bi_done(ui);
    bi_spark(ui, "SIGNAL", d->history, 48, &blue);
    bi_steps(ui, "KCK", &d->steps[0], 16, (int)d->beat, &blue);
    bi_cols(ui, 2, NULL);
    bi_select(ui, "WAVE", demo_waves, 4, &d->wave, NULL);
    bi_switch(ui, "RUN", &d->run, NULL);
    bi_done(ui);
    bi_done(ui);
    return;
  }
  bi_rows(ui, 3, split);
  bi_status(ui, "BISTABLE", badges, 4, NULL);
  bi_cols(ui, 3, thirds);
  bi_rows(ui, 3, NULL);
  bi_fader(ui, "GAIN", &d->gain, -240, 120, &gain);
  bi_meter(ui, "PEAK", d->peak, 0, 100, &peak);
  bi_cols(ui, 3, NULL);
  bi_knob(ui, "FRQ", &d->cutoff, 0, 127, &blue);
  bi_knob(ui, "RES", &d->resonance, 0, 127, &blue);
  bi_knob(ui, "SWG", &d->swing, 0, 50, NULL);
  bi_done(ui);
  bi_done(ui);
  bi_rows(ui, 2, halves);
  bi_cols(ui, 2, halves);
  bi_scope(ui, "SCOPE", d->blips, 4, (int)d->sweep, &green);
  bi_xy(ui, "PAD", &d->pad_x, &d->pad_y, 0, 100, NULL);
  bi_done(ui);
  bi_timeline(ui, demo_lanes, 3, d->events, 14, 0, 15, d->beat, NULL);
  bi_done(ui);
  bi_rows(ui, 6, NULL);
  for (int i = 0; i < 4; i++) {
    bi_opt o = {0};
    o.ink = inks[i];
    bi_meter(ui, strips[i], d->channels[i], 0, 100, &o);
  }
  bi_select(ui, "WAVE", demo_waves, 4, &d->wave, NULL);
  bi_cols(ui, 2, NULL);
  bi_lamp(ui, "LINK", true, &green);
  bi_switch(ui, "CUE", &d->mute, NULL);
  bi_done(ui);
  bi_done(ui);
  bi_done(ui);
  bi_cols(ui, 2, thirds);
  bi_rows(ui, 3, NULL);
  bi_stepper(ui, "TEMPO", &d->tempo, 40, 240, &bpm);
  bi_fader(ui, BI_ICON_VOLUME " VOLUME", &d->volume, 0, 100, &percent);
  bi_cols(ui, 2, NULL);
  bi_switch(ui, BI_ICON_PLAY " RUN", &d->run, NULL);
  bi_switch(ui, "LOOP", &d->loop, NULL);
  bi_done(ui);
  bi_done(ui);
  bi_rows(ui, 4, NULL);
  for (int i = 0; i < 4; i++) {
    bi_opt o = {0};
    o.ink = inks[i];
    bi_steps(ui, tracks[i], &d->steps[i], 16, (int)d->beat, &o);
  }
  bi_done(ui);
  bi_done(ui);
  bi_done(ui);
}

static inline void demo_offgrid(bi_ui *ui, demo_state *d) {
  static const char *const badges[] = {BI_ICON_ALERT " 1", BI_ICON_CLOCK " 09:41", BI_ICON_SIGNAL, BI_ICON_BATTERY_3};
  static const char *const loads[] = {"PUMP", "HEAT", "CAR"};
  static const char *const sources[] = {"SOLAR", "GRID", "AUTO"};
  static const int16_t split[2] = {-16, 1}, thirds[3] = {4, 6, 4}, tall[2] = {3, 2}, side[4] = {2, 2, 1, 1};
  static const bi_event plan[7] = {{2, 0, BI_MARK_SQUARE, BI_A},  {9, 0, BI_MARK_SQUARE, BI_A},   {18, 0, BI_MARK_SQUARE, BI_A},
                                   {6, 1, BI_MARK_DIAMOND, BI_C}, {17, 1, BI_MARK_DIAMOND, BI_C}, {12, 2, BI_MARK_PLUS, BI_B},
                                   {13, 2, BI_MARK_PLUS, BI_B}};
  bi_opt percent = {0}, solar = {0}, watts = {0}, degrees = {0}, green = {0}, red = {0}, hours = {0};
  if (bi_peek(ui).w < 280) {
    demo_power(ui, d);
    return;
  }
  percent.unit = "%";
  percent.ink = green.ink = solar.ink = BI_B;
  solar.unit = watts.unit = "W";
  watts.ink = BI_D;
  red.ink = BI_C;
  degrees.unit = "\xC2\xB0" "C";
  degrees.decimals = hours.decimals = 1;
  degrees.history = d->history;
  degrees.history_len = 48;
  hours.unit = "H";
  bi_rows(ui, 2, split);
  bi_status(ui, "OFF GRID", badges, 4, NULL);
  bi_cols(ui, 3, thirds);
  bi_rows(ui, 4, side);
  bi_meter(ui, BI_ICON_BATTERY_3 " BATTERY", d->battery, 0, 100, &percent);
  bi_value(ui, "LEFT AT THIS LOAD", 187, &hours);
  bi_lamp(ui, "INVERTER", true, &green);
  bi_lamp(ui, "GRID", false, NULL);
  bi_done(ui);
  bi_rows(ui, 2, tall);
  bi_spark(ui, BI_ICON_SUN " SUN TODAY", d->history, 48, &percent);
  bi_timeline(ui, loads, 3, plan, 7, 0, 24, 10 + d->beat / 4, NULL);
  bi_done(ui);
  bi_rows(ui, 6, NULL);
  bi_meter(ui, "SOLAR", d->solar, 0, 2000, &solar);
  bi_meter(ui, "LOAD", d->load, 0, 2000, &watts);
  bi_value(ui, "CELLS", d->temp, &degrees);
  bi_select(ui, "SOURCE", sources, 3, &d->language, NULL);
  bi_switch(ui, BI_ICON_WATER " PUMP", &d->pump, NULL);
  bi_switch(ui, BI_ICON_HEAT " HEAT", &d->fan, NULL);
  bi_done(ui);
  bi_done(ui);
  bi_done(ui);
}

static inline void demo_station(bi_ui *ui, demo_state *d) {
  static const char *const badges[] = {"MON 28 DEC", BI_ICON_WIFI_3, BI_ICON_BATTERY_2};
  static const char *const icons[] = {BI_ICON_CLOUD, BI_ICON_RAIN, BI_ICON_SUN, BI_ICON_SNOW, BI_ICON_CLOUD};
  static const char *const days[] = {"TUE 18", "WED 14", "THU 21", "FRI -2", "SAT 9"};
  static const uint8_t inks[] = {BI_INK, BI_A, BI_B, BI_INK, BI_INK};
  static const int16_t split[4] = {-16, 4, 3, 3}, top[3] = {2, 3, 3};
  bi_opt degrees = {0}, sun = {0}, percent = {0}, wind = {0}, pressure = {0}, rain = {0};
  if (bi_peek(ui).w < 280) {
    demo_weather(ui, d);
    return;
  }
  degrees.unit = "\xC2\xB0" "C";
  degrees.decimals = rain.decimals = 1;
  sun.ink = BI_B;
  percent.unit = "%";
  percent.ink = pressure.ink = BI_A;
  wind.unit = "KM/H";
  rain.unit = "MM";
  bi_rows(ui, 4, split);
  bi_status(ui, "WEATHER STATION", badges, 3, NULL);
  bi_cols(ui, 3, top);
  bi_icon(ui, BI_ICON_SUN, "SUNNY", &sun);
  bi_value(ui, "OUTSIDE", 215, &degrees);
  bi_rows(ui, 3, NULL);
  bi_meter(ui, "HUMIDITY", d->humidity, 0, 100, &percent);
  bi_value(ui, "WIND", 14, &wind);
  bi_value(ui, "RAIN TODAY", 23, &rain);
  bi_done(ui);
  bi_done(ui);
  bi_cols(ui, 5, NULL);
  for (int i = 0; i < 5; i++) {
    bi_opt o = {0};
    o.ink = inks[i];
    bi_icon(ui, icons[i], days[i], &o);
  }
  bi_done(ui);
  bi_spark(ui, "WIND, LAST 48 HOURS", d->history, 48, &pressure);
  bi_done(ui);
}

static inline void demo_player(bi_ui *ui, demo_state *d) {
  static const char *const badges[] = {BI_ICON_BLUETOOTH, BI_ICON_BATTERY_3};
  static const int16_t split[4] = {-10, 5, 3, 3};
  const char *buttons[3] = {demo_buttons[0], d->run ? BI_ICON_PAUSE : BI_ICON_PLAY, demo_buttons[2]};
  bi_opt blue = {0}, whole = {0};
  blue.ink = BI_A;
  whole.unit = "/ 03:34";
  bi_rows(ui, 4, split);
  bi_status(ui, "PLAYING", badges, 2, NULL);
  bi_cols(ui, 2, NULL);
  bi_list(ui, NULL, demo_songs, 8, &d->song, &blue);
  bi_bars(ui, NULL, d->bands, 12, 0, 100, NULL);
  bi_done(ui);
  bi_time(ui, demo_songs[d->song & 7], d->seconds, &whole);
  int hit = bi_pads(ui, NULL, buttons, 3, 3, NULL);
  bi_done(ui);
  if (hit == 1) d->run = !d->run;
  if (hit == 0 || hit == 2) {
    d->song = (d->song + hit + 7) & 7;
    d->seconds = 0;
  }
}

static inline void demo_server(bi_ui *ui, demo_state *d) {
  static const char *const badges[] = {"4 UP", BI_ICON_WIFI_3};
  static const int16_t split[4] = {-10, 4, 3, 3};
  bi_opt percent = {0}, green = {0};
  bool wide = bi_peek(ui).w >= 200;
  percent.unit = "%";
  green.unit = "%";
  green.ink = BI_B;
  bi_rows(ui, 4, split);
  bi_status(ui, "HOME SERVER", badges, 2, NULL);
  bi_cols(ui, wide ? 3 : 2, NULL);
  bi_gauge(ui, "CPU", d->peak, 0, 100, &percent);
  bi_gauge(ui, "MEMORY", 61, 0, 100, &green);
  if (wide) bi_gauge(ui, "DISK", 38, 0, 100, NULL);
  bi_done(ui);
  bi_table(ui, demo_facts, demo_values, 4, NULL);
  bi_log(ui, demo_lines + d->beat / 4, 4, NULL);
  bi_done(ui);
}

static inline void demo_watch(bi_ui *ui, demo_state *d) {
  static const int16_t split[3] = {4, 5, 3};
  bi_opt heart = {0}, kilos = {0};
  heart.unit = BI_ICON_HEART;
  heart.ink = BI_C;
  kilos.decimals = 1;
  bi_rows(ui, 3, split);
  bi_time(ui, "RUN", 1500 + d->seconds, NULL);
  bi_cols(ui, 2, NULL);
  bi_gauge(ui, "HEART", 100 + d->history[8], 60, 180, &heart);
  bi_rows(ui, 2, NULL);
  bi_count(ui, "STEPS", d->walked, 9000, NULL);
  bi_change(ui, "KM", 52, 47, &kilos);
  bi_done(ui);
  bi_done(ui);
  bi_spark(ui, "PACE", d->history, 48, &heart);
  bi_done(ui);
}

static inline void demo_keys(bi_ui *ui, demo_state *d) {
  static const int16_t split[3] = {3, 3, 2};
  bi_opt green = {0}, blue = {0};
  bool wide = bi_peek(ui).w >= 280;
  green.ink = BI_B;
  blue.ink = BI_A;
  bi_rows(ui, 3, split);
  bi_cols(ui, wide ? 3 : 2, NULL);
  bi_bars(ui, "BANDS", d->bands, 16, 0, 100, &green);
  if (wide) bi_gauge(ui, "LEVEL", d->peak, 0, 100, &blue);
  int hit = bi_pads(ui, "HITS", demo_hits, wide ? 8 : 4, wide ? 4 : 2, NULL);
  bi_done(ui);
  bi_keys(ui, "KEYS", 0, wide ? 29 : 17, d->notes, &blue);
  bi_cols(ui, 2, NULL);
  bi_range(ui, "LOOP", &d->from, &d->to, 0, 100, &blue);
  bi_select(ui, "WAVE", demo_waves, 4, &d->wave, NULL);
  bi_done(ui);
  bi_done(ui);
  if (hit >= 0) d->steps[hit & 3] ^= 1u << (d->beat & 15);
}

static inline void demo_flight(bi_ui *ui, demo_state *d) {
  static const int16_t split[2] = {5, 2}, deck[3] = {-28, 1, -34}, wide_deck[4] = {2, 6, 2, 5};
  bi_opt knots = {0}, feet = {0}, bearing = {0};
  bi_rect all = bi_peek(ui);
  bool wide = all.w >= 280;
  knots.unit = "KT";
  knots.step = 10;
  feet.step = 100;
  feet.unit = "FT";
  bearing.step = 10;
  bi_rows(ui, wide ? 1 : 2, split);
  bi_cols(ui, wide ? 4 : 3, wide ? wide_deck : deck);
  bi_tape(ui, "SPD", d->speed, 0, 400, &knots);
  bi_horizon(ui, wide ? "ATTITUDE" : NULL, (int)d->pitch, (int)d->roll, NULL);
  bi_tape(ui, "ALT", d->height, 0, 20000, &feet);
  if (wide) {
    bi_rows(ui, 2, split);
    bi_compass(ui, "HEADING", (int)d->heading, 90, NULL);
    bi_cols(ui, 2, NULL);
    bi_lamp(ui, "AP", true, NULL);
    bi_switch(ui, "LDG", &d->armed, NULL);
    bi_done(ui);
    bi_done(ui);
  }
  bi_done(ui);
  if (!wide) bi_tape(ui, "HDG", d->heading, 0, 360, &bearing);
  bi_done(ui);
}

static inline void demo_health(bi_ui *ui, demo_state *d) {
  static const char *const badges[] = {"MON 28", BI_ICON_BATTERY_3};
  static const int32_t sleep[7] = {62, 71, 55, 80, 68, 90, 76};
  static const int16_t split[4] = {-10, 5, 4, -9}, wide_split[3] = {-16, 4, 3};
  bi_opt heart = {0}, percent = {0}, violet = {0}, green = {0};
  bool wide = bi_peek(ui).w >= 280;
  heart.unit = "BPM";
  heart.ink = BI_C;
  heart.history = d->history;
  heart.history_len = 48;
  percent.unit = "%";
  violet.ink = BI_D;
  green.ink = BI_B;
  bi_rows(ui, wide ? 3 : 4, wide ? wide_split : split);
  bi_status(ui, "TODAY", badges, 2, NULL);
  bi_cols(ui, wide ? 3 : 2, NULL);
  bi_value(ui, BI_ICON_HEART " PULSE", d->pulse, &heart);
  bi_gauge(ui, "MOVE", d->walked / 90, 0, 100, &green);
  if (wide) bi_count(ui, "STEPS", d->walked, 9000, NULL);
  bi_done(ui);
  bi_cols(ui, wide ? 3 : 2, NULL);
  bi_bars(ui, "SLEEP", sleep, 7, 0, 100, &violet);
  bi_meter(ui, "OXYGEN", 97, 80, 100, &percent);
  if (wide) bi_switch(ui, "TABLETS TAKEN", &d->taken, &green);
  bi_done(ui);
  if (!wide) bi_switch(ui, "TABLETS", &d->taken, &green);
  bi_done(ui);
}

static inline void demo_money(bi_ui *ui, demo_state *d) {
  static const char *const badges[] = {"DEC", BI_ICON_LOCK};
  static const char *const bills[] = {"RENT", "POWER", "PHONE", "WATER"};
  static const char *const due[] = {"1 JAN", "4 JAN", "9 JAN", "15 JAN"};
  static const int16_t split[4] = {-10, 3, 3, 4}, wide_split[2] = {-16, 1}, halves[2] = {3, 2}, tall[2] = {2, 3};
  bi_opt cents = {0}, blue = {0}, percent = {0};
  bool wide = bi_peek(ui).w >= 280;
  cents.decimals = 2;
  blue.ink = BI_A;
  percent.unit = "%";
  percent.ink = BI_B;
  if (wide) {
    bi_rows(ui, 2, wide_split);
    bi_status(ui, "HOUSEHOLD", badges, 2, NULL);
    bi_cols(ui, 2, halves);
    bi_rows(ui, 2, tall);
    bi_change(ui, "BALANCE", 248015, 243740, &cents);
    bi_bars(ui, "SPENT EACH DAY", d->history, 30, 0, 50, &blue);
    bi_done(ui);
    bi_rows(ui, 2, tall);
    bi_meter(ui, "BUDGET LEFT", 38, 0, 100, &percent);
    bi_table(ui, bills, due, 4, NULL);
    bi_done(ui);
    bi_done(ui);
    bi_done(ui);
    return;
  }
  bi_rows(ui, 4, split);
  bi_status(ui, "MONEY", badges, 2, NULL);
  bi_change(ui, "BALANCE", 248015, 243740, &cents);
  bi_meter(ui, "BUDGET", 38, 0, 100, &percent);
  bi_table(ui, bills, due, 4, NULL);
  bi_done(ui);
}

static inline void demo_trip(bi_ui *ui, demo_state *d) {
  static const char *const badges[] = {"ON TIME", BI_ICON_WIFI_2};
  static const char *const names[] = {"GATE", "SEAT", "BOARDS"};
  static const char *const values[] = {"24B", "17A", "10:35"};
  static const char *const legs[] = {"FLY", "RAIL"};
  static const bi_event plan[5] = {{2, 0, BI_MARK_SQUARE, BI_A}, {12, 0, BI_MARK_DIAMOND, BI_A}, {14, 1, BI_MARK_SQUARE, BI_D},
                                   {17, 1, BI_MARK_PLUS, BI_D}, {19, 1, BI_MARK_DIAMOND, BI_D}};
  static const int16_t split[4] = {-10, 3, 4, 3}, wide_split[2] = {-16, 1}, halves[2] = {3, 2}, right[2] = {4, 3};
  bi_opt blue = {0};
  bool wide = bi_peek(ui).w >= 270;
  blue.ink = BI_A;
  bi_rows(ui, wide ? 2 : 4, wide ? wide_split : split);
  bi_status(ui, wide ? "BX 204 TO TOKYO" : "BX 204", badges, 2, NULL);
  if (wide) {
    bi_cols(ui, 2, halves);
    bi_rows(ui, 2, NULL);
    bi_title(ui, "SYD-NRT", &blue);
    bi_timeline(ui, legs, 2, plan, 5, 0, 20, d->beat, NULL);
    bi_done(ui);
    bi_rows(ui, 2, right);
    bi_table(ui, names, values, 3, NULL);
    bi_time(ui, "TO BOARDING", 2700 - d->seconds, NULL);
    bi_done(ui);
    bi_done(ui);
  } else {
    bi_title(ui, "SYD-NRT", &blue);
    bi_table(ui, names, values, 3, NULL);
    bi_timeline(ui, legs, 2, plan, 5, 0, 20, d->beat, NULL);
  }
  bi_done(ui);
}

static inline void demo_photo(bi_ui *ui, demo_state *d) {
  bi_picture lake = demo_lake;
  (void)d;
  lake.fill = true;
  bi_image(ui, NULL, &lake, NULL);
}

static inline void demo_radio(bi_ui *ui, demo_state *d) {
  static const char *const badges[] = {BI_ICON_SIGNAL, BI_ICON_BATTERY_3};
  static const char *const bands[] = {"FM", "AIR", "HAM"};
  static const char *const names[] = {"MHZ", "DB"}, *const values[] = {"120.10", "-42"};
  static const int16_t split[4] = {-10, 3, 5, -9}, wide_split[2] = {3, 2};
  bi_opt blue = {0}, mhz = {0};
  bool wide = bi_peek(ui).w >= 280;
  blue.ink = BI_A;
  mhz.unit = "MHZ";
  mhz.decimals = 2;
  if (wide) {
    bi_cols(ui, 2, wide_split);
    bi_waterfall(ui, "120 TO 121 MHZ", d->band[0], 48, 24, (int)d->row, &blue);
    bi_callout(ui, -47, 40, names, values, 2, NULL);
    bi_rows(ui, 4, NULL);
    bi_value(ui, "TUNED", 12010, &mhz);
    bi_spark(ui, "SIGNAL", d->history, 48, &blue);
    bi_fader(ui, BI_ICON_VOLUME " VOLUME", &d->volume, 0, 100, NULL);
    bi_select(ui, "BAND", bands, 3, &d->bank, NULL);
    bi_done(ui);
    bi_done(ui);
    return;
  }
  bi_rows(ui, 4, split);
  bi_status(ui, "RADIO", badges, 2, NULL);
  bi_value(ui, NULL, 12010, &mhz);
  bi_waterfall(ui, NULL, d->band[0], 48, 24, (int)d->row, &blue);
  bi_callout(ui, -47, 40, names, values, 2, NULL);
  bi_select(ui, NULL, bands, 3, &d->bank, NULL);
  bi_done(ui);
}

static inline void demo_track(bi_ui *ui, demo_state *d) {
  static const int16_t split[2] = {5, 2}, across[2] = {3, 2};
  static const char *const names[] = {"KN", "HDG"};
  const char *const values[] = {"6.4", d->path[39].x > d->path[38].x ? "045" : "315"};
  const bi_blip *end = &d->path[39];
  bi_opt knots = {0}, depth = {0};
  bool wide = bi_peek(ui).w >= 280;
  knots.unit = "KN";
  depth.unit = "M";
  knots.decimals = depth.decimals = 1;
  if (wide)
    bi_cols(ui, 2, across);
  else
    bi_rows(ui, 2, split);
  bi_trail(ui, "TRACK", d->path, 40, NULL);
  bi_callout(ui, end->x, end->y, names, values, 2, NULL);
  if (wide)
    bi_rows(ui, 3, NULL);
  else
    bi_cols(ui, 2, NULL);
  bi_value(ui, "SPEED", 64, &knots);
  bi_value(ui, "DEPTH", 100 + d->history[20], &depth);
  if (wide) bi_compass(ui, "HEADING", (int)d->heading, 90, NULL);
  bi_done(ui);
  bi_done(ui);
}

static inline void demo_setup(bi_ui *ui, demo_state *d) {
  static const char *const badges[] = {BI_ICON_WIFI_2};
  static const char *const networks[] = {"Kitchen", "Workshop", "Garden", "Upstairs"};
  static const int16_t split[4] = {-10, 2, 3, -13};
  bi_rows(ui, 4, split);
  bi_status(ui, d->joined ? "JOINED" : "WI-FI SETUP", badges, 1, NULL);
  bi_list(ui, NULL, networks, 4, &d->network, NULL);
  bi_input(ui, "PASSWORD", d->secret, sizeof d->secret, NULL);
  if (bi_press(ui, "JOIN", NULL) == BI_COMMITTED) d->joined = true;
  bi_done(ui);
}

static inline void demo_marks(bi_ui *ui, demo_state *d) {
  static const char *const names[] = {"MODEL", "FCC ID"};
  static const char *const values[] = {"SAMPLE-1", "NOT REAL"};
  static const char *const badges[] = {"SAMPLE"};
  static const bi_drawing *const marks[] = {&bi_cert_ce, &bi_cert_fcc, &bi_cert_ukca, &bi_cert_kc, &bi_cert_ccc, &bi_cert_weee};
  static const int16_t split[3] = {-10, 1, -20};
  bool tall = bi_peek(ui).h >= 90;
  (void)d;
  bi_rows(ui, tall ? 3 : 2, split);
  bi_status(ui, "REGULATORY", badges, 1, NULL);
  bi_auto(ui, 6, 54, 48);
  for (int i = 0; i < 6; i++) bi_art(ui, NULL, marks[i], 0, NULL);
  bi_done(ui);
  if (tall) bi_table(ui, names, values, 2, NULL);
  bi_done(ui);
}

static inline void demo_draw(bi_ui *ui, demo_state *d, int which) {
  switch (which) {
    case DEMO_POWER: demo_power(ui, d); break;
    case DEMO_SYNTH: demo_synth(ui, d); break;
    case DEMO_ROOM: demo_room(ui, d); break;
    case DEMO_RADAR: demo_radar(ui, d); break;
    case DEMO_WEATHER: demo_weather(ui, d); break;
    case DEMO_GROOVE: demo_groove(ui, d); break;
    case DEMO_LANGUAGE: demo_language(ui, d); break;
    case DEMO_HEBREW: demo_hebrew(ui, d); break;
    case DEMO_ICONS: demo_icons(ui, d); break;
    case DEMO_OFFGRID: demo_offgrid(ui, d); break;
    case DEMO_STATION: demo_station(ui, d); break;
    case DEMO_PLAYER: demo_player(ui, d); break;
    case DEMO_SERVER: demo_server(ui, d); break;
    case DEMO_WATCH: demo_watch(ui, d); break;
    case DEMO_KEYS: demo_keys(ui, d); break;
    case DEMO_FLIGHT: demo_flight(ui, d); break;
    case DEMO_HEALTH: demo_health(ui, d); break;
    case DEMO_MONEY: demo_money(ui, d); break;
    case DEMO_TRIP: demo_trip(ui, d); break;
    case DEMO_PHOTO: demo_photo(ui, d); break;
    case DEMO_RADIO: demo_radio(ui, d); break;
    case DEMO_TRACK: demo_track(ui, d); break;
    case DEMO_SETUP: demo_setup(ui, d); break;
    case DEMO_MARKS: demo_marks(ui, d); break;
    default: demo_console(ui, d); break;
  }
}

#endif
