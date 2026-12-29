/* Halfpane. Copyright (c) 2026 Vincent Koc. SPDX-License-Identifier: MIT */
#ifndef HALFPANE_ART_H
#define HALFPANE_ART_H

#include "halfpane.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Metronome, 3 frames. */
extern const hp_drawing hp_art_metronome;
/** Tape, 4 frames. */
extern const hp_drawing hp_art_tape;
/** Plug, 1 frame. */
extern const hp_drawing hp_art_plug;
/** Cup, 3 frames. */
extern const hp_drawing hp_art_cup;
/** Plant, 3 frames. */
extern const hp_drawing hp_art_plant;
/** Hourglass, 4 frames. */
extern const hp_drawing hp_art_hourglass;
/** Bulb, 2 frames. */
extern const hp_drawing hp_art_bulb;
/** Fan, 3 frames. */
extern const hp_drawing hp_art_fan;
/** Dice, 6 frames. */
extern const hp_drawing hp_art_dice;
/** Speaker, 3 frames. */
extern const hp_drawing hp_art_speaker;
/** Moon, 8 frames. */
extern const hp_drawing hp_art_moon;
/** Cat, 2 frames. */
extern const hp_drawing hp_art_cat;
/** Printer, 3 frames. */
extern const hp_drawing hp_art_printer;
/** Camera, 2 frames. */
extern const hp_drawing hp_art_camera;

/*
 * Certification marks for a settings page. A mark is a legal claim about the finished product, and Halfpane
 * itself is not certified. Only show one your product has earned, and see "Certification marks" in the guide.
 */
/** CE, for the European Union. */
extern const hp_drawing hp_cert_ce;
/** UKCA, for Great Britain. */
extern const hp_drawing hp_cert_ukca;
/** FCC, for the United States. */
extern const hp_drawing hp_cert_fcc;
/** CCC, for China. */
extern const hp_drawing hp_cert_ccc;
/** KC, for South Korea. */
extern const hp_drawing hp_cert_kc;
/** Do not put in the bin, for the European Union. */
extern const hp_drawing hp_cert_weee;

#ifdef __cplusplus
}
#endif

#endif
