/* Halfpane. Copyright (c) 2026 Vincent Koc. SPDX-License-Identifier: MIT */
#ifndef HALFPANE_ICONS_H
#define HALFPANE_ICONS_H

#include "Halfpane.h"

#ifdef __cplusplus
extern "C" {
#endif

#define HP_ICONS_SIZE 2374

extern const uint8_t hp_icons[HP_ICONS_SIZE];

#define HP_ICON_WIFI_OFF "\xEE\x80\x80"
#define HP_ICON_WIFI_1 "\xEE\x80\x81"
#define HP_ICON_WIFI_2 "\xEE\x80\x82"
#define HP_ICON_WIFI_3 "\xEE\x80\x83"
#define HP_ICON_BATTERY_0 "\xEE\x80\x84"
#define HP_ICON_BATTERY_1 "\xEE\x80\x85"
#define HP_ICON_BATTERY_2 "\xEE\x80\x86"
#define HP_ICON_BATTERY_3 "\xEE\x80\x87"
#define HP_ICON_BATTERY_FULL "\xEE\x80\x88"
#define HP_ICON_BATTERY_CHARGING "\xEE\x80\x89"
#define HP_ICON_POWER "\xEE\x80\x8A"
#define HP_ICON_PLUG "\xEE\x80\x8B"
#define HP_ICON_SUN "\xEE\x80\x8C"
#define HP_ICON_MOON "\xEE\x80\x8D"
#define HP_ICON_CLOUD "\xEE\x80\x8E"
#define HP_ICON_RAIN "\xEE\x80\x8F"
#define HP_ICON_SNOW "\xEE\x80\x90"
#define HP_ICON_TEMPERATURE "\xEE\x80\x91"
#define HP_ICON_WATER "\xEE\x80\x92"
#define HP_ICON_FAN "\xEE\x80\x93"
#define HP_ICON_HEAT "\xEE\x80\x94"
#define HP_ICON_LIGHT "\xEE\x80\x95"
#define HP_ICON_HOME "\xEE\x80\x96"
#define HP_ICON_SETTINGS "\xEE\x80\x97"
#define HP_ICON_LOCK "\xEE\x80\x98"
#define HP_ICON_UNLOCK "\xEE\x80\x99"
#define HP_ICON_BELL "\xEE\x80\x9A"
#define HP_ICON_ALERT "\xEE\x80\x9B"
#define HP_ICON_CHECK "\xEE\x80\x9C"
#define HP_ICON_CLOSE "\xEE\x80\x9D"
#define HP_ICON_PLAY "\xEE\x80\x9E"
#define HP_ICON_PAUSE "\xEE\x80\x9F"
#define HP_ICON_STOP "\xEE\x80\xA0"
#define HP_ICON_NEXT "\xEE\x80\xA1"
#define HP_ICON_PREVIOUS "\xEE\x80\xA2"
#define HP_ICON_VOLUME "\xEE\x80\xA3"
#define HP_ICON_MUTE "\xEE\x80\xA4"
#define HP_ICON_MIC "\xEE\x80\xA5"
#define HP_ICON_BLUETOOTH "\xEE\x80\xA6"
#define HP_ICON_SIGNAL "\xEE\x80\xA7"
#define HP_ICON_CLOCK "\xEE\x80\xA8"
#define HP_ICON_CALENDAR "\xEE\x80\xA9"
#define HP_ICON_HEART "\xEE\x80\xAA"
#define HP_ICON_UP "\xEE\x80\xAB"
#define HP_ICON_DOWN "\xEE\x80\xAC"
#define HP_ICON_LEFT "\xEE\x80\xAD"
#define HP_ICON_RIGHT "\xEE\x80\xAE"
#define HP_ICON_PERSON "\xEE\x80\xAF"
#define HP_ICON_RECORD "\xEE\x80\xB0"
#define HP_ICON_LOOP "\xEE\x80\xB1"
#define HP_ICON_HEADPHONES "\xEE\x80\xB2"
#define HP_ICON_JACK "\xEE\x80\xB3"
#define HP_ICON_USB "\xEE\x80\xB4"
#define HP_ICON_METRONOME "\xEE\x80\xB5"
#define HP_ICON_MONO "\xEE\x80\xB6"
#define HP_ICON_STEREO "\xEE\x80\xB7"
#define HP_ICON_SINE "\xEE\x80\xB8"
#define HP_ICON_TRIANGLE "\xEE\x80\xB9"
#define HP_ICON_SAW "\xEE\x80\xBA"
#define HP_ICON_SQUARE "\xEE\x80\xBB"
#define HP_ICON_CAMERA "\xEE\x80\xBC"
#define HP_ICON_LEAF "\xEE\x80\xBD"
#define HP_ICON_CUP "\xEE\x80\xBE"
#define HP_ICON_TIMER "\xEE\x80\xBF"

static inline const char *hp_icon_wifi(int level) {
  static const char *const names[4] = {HP_ICON_WIFI_OFF, HP_ICON_WIFI_1, HP_ICON_WIFI_2, HP_ICON_WIFI_3};
  return names[level < 0 ? 0 : level > 3 ? 3 : level];
}

static inline const char *hp_icon_battery(int percent, bool charging) {
  if (charging) return HP_ICON_BATTERY_CHARGING;
  return percent < 10   ? HP_ICON_BATTERY_0
         : percent < 35 ? HP_ICON_BATTERY_1
         : percent < 65 ? HP_ICON_BATTERY_2
         : percent < 90 ? HP_ICON_BATTERY_3
                        : HP_ICON_BATTERY_FULL;
}

#ifdef __cplusplus
}
#endif

#endif
