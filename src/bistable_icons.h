/* Bistable. Copyright (c) 2026 Vincent Koc. SPDX-License-Identifier: MIT */
#ifndef BISTABLE_ICONS_H
#define BISTABLE_ICONS_H

#include "bistable.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BI_ICONS_SIZE 2374

extern const uint8_t bi_icons[BI_ICONS_SIZE];

#define BI_ICON_WIFI_OFF "\xEE\x80\x80"
#define BI_ICON_WIFI_1 "\xEE\x80\x81"
#define BI_ICON_WIFI_2 "\xEE\x80\x82"
#define BI_ICON_WIFI_3 "\xEE\x80\x83"
#define BI_ICON_BATTERY_0 "\xEE\x80\x84"
#define BI_ICON_BATTERY_1 "\xEE\x80\x85"
#define BI_ICON_BATTERY_2 "\xEE\x80\x86"
#define BI_ICON_BATTERY_3 "\xEE\x80\x87"
#define BI_ICON_BATTERY_FULL "\xEE\x80\x88"
#define BI_ICON_BATTERY_CHARGING "\xEE\x80\x89"
#define BI_ICON_POWER "\xEE\x80\x8A"
#define BI_ICON_PLUG "\xEE\x80\x8B"
#define BI_ICON_SUN "\xEE\x80\x8C"
#define BI_ICON_MOON "\xEE\x80\x8D"
#define BI_ICON_CLOUD "\xEE\x80\x8E"
#define BI_ICON_RAIN "\xEE\x80\x8F"
#define BI_ICON_SNOW "\xEE\x80\x90"
#define BI_ICON_TEMPERATURE "\xEE\x80\x91"
#define BI_ICON_WATER "\xEE\x80\x92"
#define BI_ICON_FAN "\xEE\x80\x93"
#define BI_ICON_HEAT "\xEE\x80\x94"
#define BI_ICON_LIGHT "\xEE\x80\x95"
#define BI_ICON_HOME "\xEE\x80\x96"
#define BI_ICON_SETTINGS "\xEE\x80\x97"
#define BI_ICON_LOCK "\xEE\x80\x98"
#define BI_ICON_UNLOCK "\xEE\x80\x99"
#define BI_ICON_BELL "\xEE\x80\x9A"
#define BI_ICON_ALERT "\xEE\x80\x9B"
#define BI_ICON_CHECK "\xEE\x80\x9C"
#define BI_ICON_CLOSE "\xEE\x80\x9D"
#define BI_ICON_PLAY "\xEE\x80\x9E"
#define BI_ICON_PAUSE "\xEE\x80\x9F"
#define BI_ICON_STOP "\xEE\x80\xA0"
#define BI_ICON_NEXT "\xEE\x80\xA1"
#define BI_ICON_PREVIOUS "\xEE\x80\xA2"
#define BI_ICON_VOLUME "\xEE\x80\xA3"
#define BI_ICON_MUTE "\xEE\x80\xA4"
#define BI_ICON_MIC "\xEE\x80\xA5"
#define BI_ICON_BLUETOOTH "\xEE\x80\xA6"
#define BI_ICON_SIGNAL "\xEE\x80\xA7"
#define BI_ICON_CLOCK "\xEE\x80\xA8"
#define BI_ICON_CALENDAR "\xEE\x80\xA9"
#define BI_ICON_HEART "\xEE\x80\xAA"
#define BI_ICON_UP "\xEE\x80\xAB"
#define BI_ICON_DOWN "\xEE\x80\xAC"
#define BI_ICON_LEFT "\xEE\x80\xAD"
#define BI_ICON_RIGHT "\xEE\x80\xAE"
#define BI_ICON_PERSON "\xEE\x80\xAF"
#define BI_ICON_RECORD "\xEE\x80\xB0"
#define BI_ICON_LOOP "\xEE\x80\xB1"
#define BI_ICON_HEADPHONES "\xEE\x80\xB2"
#define BI_ICON_JACK "\xEE\x80\xB3"
#define BI_ICON_USB "\xEE\x80\xB4"
#define BI_ICON_METRONOME "\xEE\x80\xB5"
#define BI_ICON_MONO "\xEE\x80\xB6"
#define BI_ICON_STEREO "\xEE\x80\xB7"
#define BI_ICON_SINE "\xEE\x80\xB8"
#define BI_ICON_TRIANGLE "\xEE\x80\xB9"
#define BI_ICON_SAW "\xEE\x80\xBA"
#define BI_ICON_SQUARE "\xEE\x80\xBB"
#define BI_ICON_CAMERA "\xEE\x80\xBC"
#define BI_ICON_LEAF "\xEE\x80\xBD"
#define BI_ICON_CUP "\xEE\x80\xBE"
#define BI_ICON_TIMER "\xEE\x80\xBF"

static inline const char *bi_icon_wifi(int level) {
  static const char *const names[4] = {BI_ICON_WIFI_OFF, BI_ICON_WIFI_1, BI_ICON_WIFI_2, BI_ICON_WIFI_3};
  return names[level < 0 ? 0 : level > 3 ? 3 : level];
}

static inline const char *bi_icon_battery(int percent, bool charging) {
  if (charging) return BI_ICON_BATTERY_CHARGING;
  return percent < 10   ? BI_ICON_BATTERY_0
         : percent < 35 ? BI_ICON_BATTERY_1
         : percent < 65 ? BI_ICON_BATTERY_2
         : percent < 90 ? BI_ICON_BATTERY_3
                        : BI_ICON_BATTERY_FULL;
}

#ifdef __cplusplus
}
#endif

#endif
