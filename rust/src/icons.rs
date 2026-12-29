//! Icons to use in any text, once [`font`] has been added to the screen.
//!
//! Inside your own text, write the character itself, such as `c"\u{E00C} SUNNY"`.

use core::ffi::CStr;

/// The icon font.
pub fn font() -> &'static [u8] {
    // SAFETY: constant data in the C core.
    unsafe { &crate::sys::hp_icons }
}

/// Wifi off.
pub const WIFI_OFF: &CStr = c"\u{E000}";
/// Wifi 1.
pub const WIFI_1: &CStr = c"\u{E001}";
/// Wifi 2.
pub const WIFI_2: &CStr = c"\u{E002}";
/// Wifi 3.
pub const WIFI_3: &CStr = c"\u{E003}";
/// Battery 0.
pub const BATTERY_0: &CStr = c"\u{E004}";
/// Battery 1.
pub const BATTERY_1: &CStr = c"\u{E005}";
/// Battery 2.
pub const BATTERY_2: &CStr = c"\u{E006}";
/// Battery 3.
pub const BATTERY_3: &CStr = c"\u{E007}";
/// Battery full.
pub const BATTERY_FULL: &CStr = c"\u{E008}";
/// Battery charging.
pub const BATTERY_CHARGING: &CStr = c"\u{E009}";
/// Power.
pub const POWER: &CStr = c"\u{E00A}";
/// Plug.
pub const PLUG: &CStr = c"\u{E00B}";
/// Sun.
pub const SUN: &CStr = c"\u{E00C}";
/// Moon.
pub const MOON: &CStr = c"\u{E00D}";
/// Cloud.
pub const CLOUD: &CStr = c"\u{E00E}";
/// Rain.
pub const RAIN: &CStr = c"\u{E00F}";
/// Snow.
pub const SNOW: &CStr = c"\u{E010}";
/// Temperature.
pub const TEMPERATURE: &CStr = c"\u{E011}";
/// Water.
pub const WATER: &CStr = c"\u{E012}";
/// Fan.
pub const FAN: &CStr = c"\u{E013}";
/// Heat.
pub const HEAT: &CStr = c"\u{E014}";
/// Light.
pub const LIGHT: &CStr = c"\u{E015}";
/// Home.
pub const HOME: &CStr = c"\u{E016}";
/// Settings.
pub const SETTINGS: &CStr = c"\u{E017}";
/// Lock.
pub const LOCK: &CStr = c"\u{E018}";
/// Unlock.
pub const UNLOCK: &CStr = c"\u{E019}";
/// Bell.
pub const BELL: &CStr = c"\u{E01A}";
/// Alert.
pub const ALERT: &CStr = c"\u{E01B}";
/// Check.
pub const CHECK: &CStr = c"\u{E01C}";
/// Close.
pub const CLOSE: &CStr = c"\u{E01D}";
/// Play.
pub const PLAY: &CStr = c"\u{E01E}";
/// Pause.
pub const PAUSE: &CStr = c"\u{E01F}";
/// Stop.
pub const STOP: &CStr = c"\u{E020}";
/// Next.
pub const NEXT: &CStr = c"\u{E021}";
/// Previous.
pub const PREVIOUS: &CStr = c"\u{E022}";
/// Volume.
pub const VOLUME: &CStr = c"\u{E023}";
/// Mute.
pub const MUTE: &CStr = c"\u{E024}";
/// Mic.
pub const MIC: &CStr = c"\u{E025}";
/// Bluetooth.
pub const BLUETOOTH: &CStr = c"\u{E026}";
/// Signal.
pub const SIGNAL: &CStr = c"\u{E027}";
/// Clock.
pub const CLOCK: &CStr = c"\u{E028}";
/// Calendar.
pub const CALENDAR: &CStr = c"\u{E029}";
/// Heart.
pub const HEART: &CStr = c"\u{E02A}";
/// Up.
pub const UP: &CStr = c"\u{E02B}";
/// Down.
pub const DOWN: &CStr = c"\u{E02C}";
/// Left.
pub const LEFT: &CStr = c"\u{E02D}";
/// Right.
pub const RIGHT: &CStr = c"\u{E02E}";
/// Person.
pub const PERSON: &CStr = c"\u{E02F}";
/// Record.
pub const RECORD: &CStr = c"\u{E030}";
/// Loop.
pub const LOOP: &CStr = c"\u{E031}";
/// Headphones.
pub const HEADPHONES: &CStr = c"\u{E032}";
/// Jack.
pub const JACK: &CStr = c"\u{E033}";
/// Usb.
pub const USB: &CStr = c"\u{E034}";
/// Metronome.
pub const METRONOME: &CStr = c"\u{E035}";
/// Mono.
pub const MONO: &CStr = c"\u{E036}";
/// Stereo.
pub const STEREO: &CStr = c"\u{E037}";
/// Sine.
pub const SINE: &CStr = c"\u{E038}";
/// Triangle.
pub const TRIANGLE: &CStr = c"\u{E039}";
/// Saw.
pub const SAW: &CStr = c"\u{E03A}";
/// Square.
pub const SQUARE: &CStr = c"\u{E03B}";
/// Camera.
pub const CAMERA: &CStr = c"\u{E03C}";
/// Leaf.
pub const LEAF: &CStr = c"\u{E03D}";
/// Cup.
pub const CUP: &CStr = c"\u{E03E}";
/// Timer.
pub const TIMER: &CStr = c"\u{E03F}";
