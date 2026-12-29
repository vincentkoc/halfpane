//! Drawings for [`Frame::art`](crate::Frame::art), made by `tools/art.py`.
use crate::{sys, Drawing};
use core::marker::PhantomData;

extern "C" {
    static bi_art_metronome: sys::Drawing;
    static bi_art_tape: sys::Drawing;
    static bi_art_plug: sys::Drawing;
    static bi_art_cup: sys::Drawing;
    static bi_art_plant: sys::Drawing;
    static bi_art_hourglass: sys::Drawing;
    static bi_art_bulb: sys::Drawing;
    static bi_art_fan: sys::Drawing;
    static bi_art_dice: sys::Drawing;
    static bi_art_speaker: sys::Drawing;
    static bi_art_moon: sys::Drawing;
    static bi_art_cat: sys::Drawing;
    static bi_art_printer: sys::Drawing;
    static bi_art_camera: sys::Drawing;
    static bi_cert_ce: sys::Drawing;
    static bi_cert_ukca: sys::Drawing;
    static bi_cert_fcc: sys::Drawing;
    static bi_cert_ccc: sys::Drawing;
    static bi_cert_kc: sys::Drawing;
    static bi_cert_weee: sys::Drawing;
}

fn built_in(raw: &'static sys::Drawing) -> Drawing<'static> {
    Drawing {
        raw: *raw,
        borrow: PhantomData,
    }
}

/// Metronome, 3 frames.
pub fn metronome() -> Drawing<'static> {
    // SAFETY: constant data in the C core.
    unsafe { built_in(&bi_art_metronome) }
}

/// Tape, 4 frames.
pub fn tape() -> Drawing<'static> {
    // SAFETY: constant data in the C core.
    unsafe { built_in(&bi_art_tape) }
}

/// Plug, 1 frame.
pub fn plug() -> Drawing<'static> {
    // SAFETY: constant data in the C core.
    unsafe { built_in(&bi_art_plug) }
}

/// Cup, 3 frames.
pub fn cup() -> Drawing<'static> {
    // SAFETY: constant data in the C core.
    unsafe { built_in(&bi_art_cup) }
}

/// Plant, 3 frames.
pub fn plant() -> Drawing<'static> {
    // SAFETY: constant data in the C core.
    unsafe { built_in(&bi_art_plant) }
}

/// Hourglass, 4 frames.
pub fn hourglass() -> Drawing<'static> {
    // SAFETY: constant data in the C core.
    unsafe { built_in(&bi_art_hourglass) }
}

/// Bulb, 2 frames.
pub fn bulb() -> Drawing<'static> {
    // SAFETY: constant data in the C core.
    unsafe { built_in(&bi_art_bulb) }
}

/// Fan, 3 frames.
pub fn fan() -> Drawing<'static> {
    // SAFETY: constant data in the C core.
    unsafe { built_in(&bi_art_fan) }
}

/// Dice, 6 frames.
pub fn dice() -> Drawing<'static> {
    // SAFETY: constant data in the C core.
    unsafe { built_in(&bi_art_dice) }
}

/// Speaker, 3 frames.
pub fn speaker() -> Drawing<'static> {
    // SAFETY: constant data in the C core.
    unsafe { built_in(&bi_art_speaker) }
}

/// Moon, 8 frames.
pub fn moon() -> Drawing<'static> {
    // SAFETY: constant data in the C core.
    unsafe { built_in(&bi_art_moon) }
}

/// Cat, 2 frames.
pub fn cat() -> Drawing<'static> {
    // SAFETY: constant data in the C core.
    unsafe { built_in(&bi_art_cat) }
}

/// Printer, 3 frames.
pub fn printer() -> Drawing<'static> {
    // SAFETY: constant data in the C core.
    unsafe { built_in(&bi_art_printer) }
}

/// Camera, 2 frames.
pub fn camera() -> Drawing<'static> {
    // SAFETY: constant data in the C core.
    unsafe { built_in(&bi_art_camera) }
}

/// CE, for the European Union. Only show it on a product that has earned it.
pub fn cert_ce() -> Drawing<'static> {
    // SAFETY: constant data in the C core.
    unsafe { built_in(&bi_cert_ce) }
}

/// UKCA, for Great Britain. Only show it on a product that has earned it.
pub fn cert_ukca() -> Drawing<'static> {
    // SAFETY: constant data in the C core.
    unsafe { built_in(&bi_cert_ukca) }
}

/// FCC, for the United States. Only show it on a product that has earned it.
pub fn cert_fcc() -> Drawing<'static> {
    // SAFETY: constant data in the C core.
    unsafe { built_in(&bi_cert_fcc) }
}

/// CCC, for China. Only show it on a product that has earned it.
pub fn cert_ccc() -> Drawing<'static> {
    // SAFETY: constant data in the C core.
    unsafe { built_in(&bi_cert_ccc) }
}

/// KC, for South Korea. Only show it on a product that has earned it.
pub fn cert_kc() -> Drawing<'static> {
    // SAFETY: constant data in the C core.
    unsafe { built_in(&bi_cert_kc) }
}

/// Do not put in the bin, for the European Union. Only show it on a product that has earned it.
pub fn cert_weee() -> Drawing<'static> {
    // SAFETY: constant data in the C core.
    unsafe { built_in(&bi_cert_weee) }
}
