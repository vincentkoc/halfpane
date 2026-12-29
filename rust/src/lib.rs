//! UI that holds still: an adaptive UI kit for e-ink, small screens and DIY hardware.
//!
//! Text is passed as C string literals, such as `c"GAIN"`, so no allocation is needed.
#![no_std]
#![warn(missing_docs)]
#![warn(clippy::undocumented_unsafe_blocks)]

use core::cell::Cell;
use core::ffi::{c_char, c_int, c_void, CStr};
use core::marker::PhantomData;
use core::mem::MaybeUninit;
use core::ptr;

pub mod art;
pub mod icons;

/// Smooth letters and icons for colour screens. Add it with [`Ui::font`].
pub fn smooth() -> &'static [u8] {
    // SAFETY: constant data in the C core.
    unsafe { &sys::bi_smooth }
}

/// Hebrew letters for [`Ui::font`]. Use them with [`Ui::rtl`].
pub fn hebrew() -> &'static [u8] {
    // SAFETY: constant data in the C core.
    unsafe { &sys::bi_hebrew }
}

mod sys;

#[cfg(feature = "embedded-graphics")]
pub mod graphics;

const MAX_NAMES: usize = 32;

/// An area of the panel in pixels.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Area {
    /// Left edge.
    pub x: i16,
    /// Top edge.
    pub y: i16,
    /// Width.
    pub w: i16,
    /// Height.
    pub h: i16,
}

/// How pixels are packed for the panel.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(u8)]
pub enum Format {
    /// 1 bit, rows, leftmost pixel in the high bit. Most e-paper.
    Mono = 0,
    /// 1 bit, eight-pixel pages, top pixel in the low bit. SSD1306.
    MonoPages = 1,
    /// 2 bits, rows. Four grays.
    Gray2 = 2,
    /// Black and red planes, 1 bit each.
    BlackRed = 3,
    /// 16-bit colour, high byte first.
    Rgb565 = 4,
    /// One byte per pixel holding an ink number.
    Ink = 5,
    /// 2 bits holding a panel colour. Black, white, yellow and red e-paper.
    Index2 = 6,
    /// 4 bits holding a panel colour. Six-colour e-paper.
    Index4 = 7,
}

/// Which image a flush belongs to.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Plane {
    /// The image to show next.
    New,
    /// The image already shown, for controllers that compare the two.
    Old,
    /// The red plane of a black and red panel.
    Red,
}

/// A colour role. Each panel shows it as best it can.
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
#[repr(u8)]
pub enum Ink {
    /// The widget's own choice.
    #[default]
    Default = 0,
    /// Main ink.
    Ink = 1,
    /// Quieter ink.
    Muted = 2,
    /// First accent.
    A = 4,
    /// Second accent.
    B = 5,
    /// Third accent, red on black and red panels.
    C = 6,
    /// Fourth accent.
    D = 7,
}

/// When a change is worth a refresh on e-paper.
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
#[repr(u8)]
pub enum Motion {
    /// The widget's own choice.
    #[default]
    Default = 0,
    /// Show at once.
    Static = 1,
    /// Show once it stops changing.
    Settle = 2,
    /// Show at the panel's live interval.
    Live = 3,
}

/// What a control did this frame.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Event {
    /// Nothing.
    None,
    /// The value moved but the user has not finished.
    Changed,
    /// The user finished. Save it now.
    Committed,
}

impl Event {
    fn from_c(v: c_int) -> Self {
        match v {
            1 => Event::Changed,
            2 => Event::Committed,
            _ => Event::None,
        }
    }

    /// True when the user finished an edit.
    pub fn committed(self) -> bool {
        self == Event::Committed
    }
}

/// What `frame` did.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Outcome {
    /// Nothing changed.
    Idle,
    /// Pixels were sent.
    Drew,
    /// A change is waiting until it is worth a refresh.
    Waiting,
    /// The panel is still refreshing.
    Refreshing,
}

/// Why something could not be drawn.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Error {
    /// The memory block is too small for this screen.
    Memory,
    /// More widgets than cells, or a container left open.
    Layout,
    /// The strip is shorter than one row of the panel.
    Strip,
}

/// A navigation key.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(u8)]
pub enum Key {
    /// Next control, or up while editing.
    Next = 0,
    /// Previous control, or down while editing.
    Previous = 1,
    /// Start or finish an edit.
    Ok = 2,
    /// Undo an edit.
    Back = 3,
}

/// The shape of a mark on a scope or timeline.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(u8)]
pub enum Mark {
    /// Filled square.
    Square = 0,
    /// Diamond.
    Diamond = 1,
    /// Plus.
    Plus = 2,
    /// Cross.
    Cross = 3,
    /// Vertical tick.
    Tick = 4,
}

/// A mark on a scope. Positions run from -100 to 100.
#[repr(C)]
#[derive(Clone, Copy, Debug)]
pub struct Blip {
    /// Right is positive.
    pub x: i8,
    /// Up is positive.
    pub y: i8,
    /// Shape.
    pub mark: Mark,
    /// Colour role.
    pub ink: Ink,
}

/// A mark on a timeline.
#[repr(C)]
#[derive(Clone, Copy, Debug)]
pub struct Moment {
    /// Position on the axis.
    pub at: i32,
    /// Lane number, from 0.
    pub lane: u8,
    /// Shape.
    pub mark: Mark,
    /// Colour role.
    pub ink: Ink,
}

/// Colours for the eight inks. RGB565 on colour screens, panel codes on colour e-paper.
pub type Palette = [u16; 8];

/// Ready-made palettes.
#[derive(Clone, Copy, Debug, Default)]
pub enum Colors<'a> {
    /// Light ink on black.
    #[default]
    Dark,
    /// Dark ink on white.
    Light,
    /// Amber on black.
    Amber,
    /// Your own.
    Custom(&'a Palette),
}

/// Panel settings.
#[derive(Clone, Copy, Debug)]
pub struct Panel<'a> {
    /// Width in pixels.
    pub width: i16,
    /// Height in pixels.
    pub height: i16,
    /// Pixel packing.
    pub format: Format,
    /// True when a 1 bit means paper, as on most e-paper.
    pub paper_is_one: bool,
    /// True when the panel needs an explicit refresh and holds its image.
    pub bistable: bool,
    /// True when the controller needs the shown image as well as the next one.
    pub old_plane: bool,
    /// Pixels per dot, from 1.
    pub zoom: u8,
    /// Partial refreshes before a full one. 0 means no limit.
    pub partial_limit: u16,
    /// How long a control must rest before it is shown.
    pub settle_ms: u16,
    /// Longest time between full refreshes. 0 means no limit.
    pub full_every_ms: u32,
    /// Shortest time between refreshes for live values.
    pub live_every_ms: u32,
    /// Shortest time between two refreshes. Refreshing a colour panel sooner than its maker allows
    /// can damage it. Check changes with [`Panel::risks`].
    pub rest_ms: u32,
    /// Longest time without a refresh. Panels that hold one picture for days can keep a trace of it.
    pub renew_ms: u32,
    /// True when the panel can only refresh as a whole.
    pub full_only: bool,
    /// Colours for colour screens.
    pub colors: Colors<'a>,
}

impl Panel<'_> {
    /// A panel that redraws freely.
    pub const fn live(width: i16, height: i16, format: Format) -> Self {
        Panel {
            width,
            height,
            format,
            paper_is_one: false,
            bistable: false,
            old_plane: false,
            zoom: 1,
            partial_limit: 0,
            settle_ms: 0,
            full_every_ms: 0,
            live_every_ms: 0,
            rest_ms: 0,
            renew_ms: 0,
            full_only: false,
            colors: Colors::Dark,
        }
    }

    /// A black and white e-paper panel. The timings are starting points for your panel.
    pub const fn epaper(width: i16, height: i16) -> Self {
        Panel {
            paper_is_one: true,
            bistable: true,
            old_plane: true,
            partial_limit: 20,
            settle_ms: 400,
            full_every_ms: 3_600_000,
            live_every_ms: 30_000,
            renew_ms: 86_400_000,
            ..Panel::live(width, height, Format::Mono)
        }
    }

    /// Black, white, yellow and red e-paper.
    pub const fn epaper_bwry(width: i16, height: i16) -> Self {
        Self::color_epaper(width, height, Format::Index2)
    }

    /// Six-colour e-paper.
    pub const fn epaper_six(width: i16, height: i16) -> Self {
        Self::color_epaper(width, height, Format::Index4)
    }

    const fn color_epaper(width: i16, height: i16, format: Format) -> Self {
        Panel {
            bistable: true,
            full_only: true,
            settle_ms: 400,
            full_every_ms: 3_600_000,
            live_every_ms: 600_000,
            rest_ms: 180_000,
            renew_ms: 86_400_000,
            ..Panel::live(width, height, format)
        }
    }

    /// Checks e-paper settings you have changed against what panel makers usually ask for.
    /// Your panel's data sheet has the last word.
    pub fn risks(&self) -> Risks {
        // SAFETY: `bi_risks` only reads the settings.
        let found = unsafe { sys::bi_risks(&self.settings()) };
        Risks {
            rest: found & 1 != 0,
            renew: found & 2 != 0,
            partial: found & 4 != 0,
        }
    }

    fn settings(&self) -> sys::Panel {
        sys::Panel {
            w: self.width,
            h: self.height,
            format: self.format as u8,
            flags: u8::from(self.paper_is_one)
                | u8::from(self.bistable) << 1
                | u8::from(self.old_plane) << 2
                | u8::from(self.full_only) << 3,
            zoom: self.zoom,
            align: if self.bistable { 8 } else { 1 },
            partial_limit: self.partial_limit,
            settle_ms: self.settle_ms,
            full_every_ms: self.full_every_ms,
            live_every_ms: self.live_every_ms,
            rest_ms: self.rest_ms,
            renew_ms: self.renew_ms,
            palette: ptr::null(),
            flush: None,
            refresh: None,
            busy: None,
            tell: None,
            user: ptr::null_mut(),
        }
    }
}

/// What [`Panel::risks`] found.
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Risks {
    /// A colour or full-refresh panel may refresh again within 180 seconds.
    pub rest: bool,
    /// A day can pass without a refresh.
    pub renew: bool,
    /// Ghosts are never cleared, or a three-colour panel gets part refreshes.
    pub partial: bool,
}

/// Your display.
pub trait Device {
    /// Writes packed pixels to an area.
    fn flush(&mut self, area: Area, pixels: &[u8], plane: Plane);
    /// Starts showing what was written. Only used by panels that hold their image.
    fn refresh(&mut self, _area: Area, _full: bool) {}
    /// True while a refresh is running.
    fn busy(&mut self) -> bool {
        false
    }
    /// Called for each widget on the screen, in order, while you draw. Use it for speech or a screen reader.
    fn tell(&mut self, _about: &About<'_>) {}
}

/// What a widget is.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Kind {
    /// Words.
    Text,
    /// A number.
    Reading,
    /// A graph.
    Graph,
    /// A picture, drawing or icon.
    Picture,
    /// A lamp that is on or off.
    Lamp,
    /// Pitch, and roll as the second number.
    Tilt,
    /// A button.
    Button,
    /// A switch.
    Switch,
    /// A number to change.
    Slider,
    /// Two numbers to change.
    Pair,
    /// One of a few names.
    Choice,
    /// Text to edit.
    Field,
    /// Steps or pads.
    Grid,
}

impl Kind {
    const ALL: [Kind; 13] = [
        Kind::Text,
        Kind::Reading,
        Kind::Graph,
        Kind::Picture,
        Kind::Lamp,
        Kind::Tilt,
        Kind::Button,
        Kind::Switch,
        Kind::Slider,
        Kind::Pair,
        Kind::Choice,
        Kind::Field,
        Kind::Grid,
    ];

    /// True for widgets that can be selected and changed.
    pub fn is_control(self) -> bool {
        self as u8 >= Kind::Button as u8
    }
}

/// What one widget shows, for [`Device::tell`].
pub struct About<'a> {
    raw: &'a sys::About,
}

impl<'a> About<'a> {
    fn words(&self, text: *const c_char) -> Option<&'a CStr> {
        // SAFETY: the core passes null or text that ends in 0 and lives as long as this call.
        (!text.is_null()).then(|| unsafe { CStr::from_ptr(text) })
    }

    /// The label.
    pub fn label(&self) -> Option<&'a CStr> {
        self.words(self.raw.label)
    }

    /// The words it shows, such as a choice or `ON`. Otherwise use [`About::value`].
    pub fn text(&self) -> Option<&'a CStr> {
        self.words(self.raw.text)
    }

    /// What follows the number.
    pub fn unit(&self) -> Option<&'a CStr> {
        self.words(self.raw.unit)
    }

    /// The number, before the decimal point is placed.
    pub fn value(&self) -> i32 {
        self.raw.value
    }

    /// The second number of a range, an XY pad or a tilt.
    pub fn second(&self) -> i32 {
        self.raw.second
    }

    /// The lowest and highest value.
    pub fn limits(&self) -> (i32, i32) {
        (self.raw.lo, self.raw.hi)
    }

    /// Digits after the point.
    pub fn decimals(&self) -> u8 {
        self.raw.decimals
    }

    /// Stays the same from frame to frame. Give it to [`Ui::pick`].
    pub fn id(&self) -> u32 {
        self.raw.id
    }

    /// What it is.
    pub fn kind(&self) -> Kind {
        Kind::ALL[usize::from(self.raw.kind).min(Kind::ALL.len() - 1)]
    }

    /// Where it is, in pixels.
    pub fn area(&self) -> Area {
        let r = self.raw.r;
        Area {
            x: r.x,
            y: r.y,
            w: r.w,
            h: r.h,
        }
    }

    /// True for the selected control.
    pub fn selected(&self) -> bool {
        self.raw.selected
    }

    /// True while the keys change its value.
    pub fn editing(&self) -> bool {
        self.raw.editing != 0
    }

    /// Writes what it says, such as `FAN, ON`, and returns it.
    pub fn say<'b>(&self, out: &'b mut [u8]) -> &'b str {
        // SAFETY: the core writes at most `out.len()` bytes and returns how many come before the 0.
        let len = unsafe { sys::bi_say(self.raw, out.as_mut_ptr().cast(), out.len()) };
        core::str::from_utf8(&out[..len]).unwrap_or_default()
    }
}

/// Memory for one screen. `WORDS` counts 32-bit words; 512 suits about ten widgets.
pub struct Memory<const WORDS: usize> {
    ui: MaybeUninit<sys::Ui>,
    panel: MaybeUninit<sys::Panel>,
    words: [u32; WORDS],
}

impl<const WORDS: usize> Memory<WORDS> {
    /// Empty memory, usable in a `static`.
    pub const fn new() -> Self {
        Memory {
            ui: MaybeUninit::uninit(),
            panel: MaybeUninit::uninit(),
            words: [0; WORDS],
        }
    }
}

impl<const WORDS: usize> Default for Memory<WORDS> {
    fn default() -> Self {
        Self::new()
    }
}

/// Optional extras for a widget.
#[derive(Clone, Copy, Debug, Default)]
pub struct Opt<'a> {
    /// Shown after the number.
    pub unit: Option<&'a CStr>,
    /// Digits after the point: 215 with 1 shows as 21.5.
    pub decimals: u8,
    /// Colour role.
    pub ink: Ink,
    /// Refresh behaviour on e-paper.
    pub motion: Motion,
    /// Most parts to show. 0 means as many as fit.
    pub max_parts: u8,
    /// Smallest change. 0 means 1.
    pub step: i32,
    /// Marks a peak on a meter.
    pub peak: Option<i32>,
    /// Past values, oldest first.
    pub history: &'a [i32],
}

impl Opt<'_> {
    fn to_c(self) -> sys::Opt {
        sys::Opt {
            unit: optional(self.unit),
            decimals: self.decimals,
            ink: self.ink as u8,
            motion: self.motion as u8,
            max_parts: self.max_parts,
            step: self.step,
            has_peak: self.peak.is_some(),
            peak: self.peak.unwrap_or(0),
            history: self.history.as_ptr(),
            history_len: self.history.len().min(u16::MAX as usize) as u16,
        }
    }
}

/// How the pixels of a [`Picture`] are stored.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(u8)]
pub enum PictureFormat {
    /// One byte per pixel, 0 is black.
    Gray = 0,
    /// Two bytes per pixel, high byte first.
    Rgb565 = 1,
    /// One bit per pixel, 1 is white. Shown dot for dot.
    Bits = 2,
    /// Made by [`dither`] or `tools/image.py`. Shown dot for dot.
    Codes = 3,
}

/// A picture for [`Frame::image`].
#[derive(Clone, Copy, Debug)]
pub struct Picture<'a> {
    raw: sys::Picture,
    borrow: PhantomData<&'a [u8]>,
}

impl<'a> Picture<'a> {
    /// Wraps pixels. Returns `None` if there are too few for the size, or the size is 0.
    pub const fn new(
        pixels: &'a [u8],
        width: u16,
        height: u16,
        format: PictureFormat,
    ) -> Option<Self> {
        let (w, h) = (width as usize, height as usize);
        let row = match format {
            PictureFormat::Gray => w,
            PictureFormat::Rgb565 => w * 2,
            PictureFormat::Bits => w.div_ceil(8),
            PictureFormat::Codes => w.div_ceil(2),
        };
        if w == 0 || h == 0 || pixels.len() / row < h {
            return None;
        }
        Some(Picture {
            raw: sys::Picture {
                px: pixels.as_ptr(),
                w: width,
                h: height,
                format: format as u8,
                fill: false,
                stamp: 0,
            },
            borrow: PhantomData,
        })
    }

    /// Fills the space and crops the rest, instead of showing the whole picture.
    pub const fn fill(mut self) -> Self {
        self.raw.fill = true;
        self
    }

    /// Pass a different number when the pixels change.
    pub const fn stamp(mut self, stamp: u16) -> Self {
        self.raw.stamp = stamp;
        self
    }

    /// Width in pixels.
    pub const fn width(&self) -> u16 {
        self.raw.w
    }

    /// Height in pixels.
    pub const fn height(&self) -> u16 {
        self.raw.h
    }
}

/// A drawing in one ink for [`Frame::art`]. The [`art`] module holds the built-in ones.
#[derive(Clone, Copy, Debug)]
pub struct Drawing<'a> {
    raw: sys::Drawing,
    borrow: PhantomData<&'a [u8]>,
}

impl<'a> Drawing<'a> {
    /// Wraps one bit per pixel, with the leftmost pixel in the high bit of each byte. Frames follow each
    /// other. Returns `None` if there are too few bits for the size, or the size is 0.
    pub const fn new(bits: &'a [u8], width: u8, height: u8, frames: u8) -> Option<Self> {
        let size = (width as usize).div_ceil(8) * height as usize * frames as usize;
        if size == 0 || bits.len() < size {
            return None;
        }
        Some(Drawing {
            raw: sys::Drawing {
                bits: bits.as_ptr(),
                w: width,
                h: height,
                frames,
            },
            borrow: PhantomData,
        })
    }

    /// How many frames it has.
    pub const fn frames(&self) -> u8 {
        self.raw.frames
    }
}

/// Bytes that [`dither`] needs for its result.
pub const fn dither_bytes(width: u16, height: u16) -> usize {
    (width as usize).div_ceil(2) * height as usize
}

/// Numbers that [`dither`] needs while it works.
pub const fn dither_work(width: u16) -> usize {
    (width as usize + 2) * 6
}

/// Prepares a picture for one panel by spreading the error of each dot to its neighbours. This looks
/// better than what [`Frame::image`] does by itself. `width` and `height` are the space it has.
///
/// Returns `None` for RGB565 panels, which do not need it, or if a buffer is too small.
pub fn dither<'p>(
    panel: &Panel<'_>,
    from: &Picture<'_>,
    width: u16,
    height: u16,
    pixels: &'p mut [u8],
    work: &mut [i16],
) -> Option<Picture<'p>> {
    if pixels.len() < dither_bytes(width, height) || work.len() < dither_work(width) {
        return None;
    }
    let c_panel = sys::Panel {
        flags: u8::from(panel.paper_is_one),
        zoom: 1,
        align: 1,
        ..panel.settings()
    };
    let mut raw = from.raw;
    // SAFETY: the source length was checked by `Picture::new` and both buffers were checked above.
    // The core only reads the panel's format and flags here.
    let ok = unsafe {
        sys::bi_dither(
            &c_panel,
            &from.raw,
            width.into(),
            height.into(),
            pixels.as_mut_ptr(),
            work.as_mut_ptr(),
            &mut raw,
        )
    };
    ok.then_some(Picture {
        raw,
        borrow: PhantomData,
    })
}

unsafe extern "C" fn flush<D: Device>(
    user: *mut c_void,
    r: *const sys::Rect,
    px: *const u8,
    len: usize,
    plane: c_int,
) {
    // SAFETY: `user` is the exclusive device borrow held by `Ui`, and the core passes a valid
    // rectangle and `len` initialised bytes for the duration of this call.
    let (device, r, pixels) = unsafe {
        (
            &mut *user.cast::<D>(),
            *r,
            core::slice::from_raw_parts(px, len),
        )
    };
    let plane = match plane {
        1 => Plane::Old,
        2 => Plane::Red,
        _ => Plane::New,
    };
    device.flush(
        Area {
            x: r.x,
            y: r.y,
            w: r.w,
            h: r.h,
        },
        pixels,
        plane,
    );
}

unsafe extern "C" fn refresh<D: Device>(user: *mut c_void, r: *const sys::Rect, mode: c_int) {
    // SAFETY: as for `flush`.
    let (device, r) = unsafe { (&mut *user.cast::<D>(), *r) };
    device.refresh(
        Area {
            x: r.x,
            y: r.y,
            w: r.w,
            h: r.h,
        },
        mode == 1,
    );
}

unsafe extern "C" fn busy<D: Device>(user: *mut c_void) -> bool {
    // SAFETY: as for `flush`.
    unsafe { (*user.cast::<D>()).busy() }
}

unsafe extern "C" fn tell<D: Device>(user: *mut c_void, about: *const sys::About) {
    // SAFETY: as for `flush`. The core passes a valid struct for the duration of this call.
    unsafe { (*user.cast::<D>()).tell(&About { raw: &*about }) }
}

/// A screen bound to a device.
pub struct Ui<'a, D: Device> {
    raw: *mut sys::Ui,
    device: *mut D,
    borrow: PhantomData<&'a mut D>,
}

impl<'a, D: Device> Ui<'a, D> {
    /// Binds memory, a strip and a device. The strip must hold at least one row.
    pub fn new<const WORDS: usize>(
        panel: Panel<'a>,
        memory: &'a mut Memory<WORDS>,
        strip: &'a mut [u8],
        device: &'a mut D,
    ) -> Result<Self, Error> {
        // SAFETY: takes no arguments and reads no state.
        assert!(unsafe { sys::bi_ui_size() } <= core::mem::size_of::<sys::Ui>());
        let device: *mut D = device;
        // SAFETY: the palettes are constant data in the C core.
        let palette: *const u16 = unsafe {
            match (panel.format, panel.colors) {
                (_, Colors::Custom(p)) => p.as_ptr(),
                (Format::Index2, _) => sys::bi_colors_bwry.as_ptr(),
                (Format::Index4, _) => sys::bi_colors_e6.as_ptr(),
                (_, Colors::Light) => sys::bi_theme_light.as_ptr(),
                (_, Colors::Amber) => sys::bi_theme_amber.as_ptr(),
                (_, Colors::Dark) => ptr::null(),
            }
        };
        let c_panel = memory.panel.write(sys::Panel {
            palette,
            flush: Some(flush::<D>),
            refresh: Some(refresh::<D>),
            busy: Some(busy::<D>),
            tell: Some(tell::<D>),
            user: device.cast(),
            ..panel.settings()
        });
        let raw = memory.ui.as_mut_ptr();
        // SAFETY: every pointer comes from a borrow that lives for 'a, and `raw` is large enough
        // for `bi_ui` as asserted above. `bi_init` writes all of it before returning true.
        let ok = unsafe {
            sys::bi_init(
                raw,
                c_panel,
                memory.words.as_mut_ptr().cast(),
                WORDS * 4,
                strip.as_mut_ptr(),
                strip.len(),
            )
        };
        if ok {
            Ok(Ui {
                raw,
                device,
                borrow: PhantomData,
            })
        } else if WORDS * 4 < 260 {
            Err(Error::Memory)
        } else {
            Err(Error::Strip)
        }
    }

    /// Adds a font made by `tools/font.py`, such as [`icons::font`] or [`smooth`]. Five fit, plus
    /// the smooth one.
    /// Returns false if the data is not a font or there is no room.
    pub fn font(&mut self, font: &'a [u8]) -> bool {
        // SAFETY: the core checks the length and the data is borrowed for 'a.
        unsafe { sys::bi_font(self.raw, font.as_ptr(), font.len()) }
    }

    /// Lays the screen out from right to left, for Hebrew and Arabic. Numbers and Latin words still read
    /// from left to right. Graphs, dials, maps and keyboards keep their direction.
    pub fn rtl(&mut self, on: bool) {
        // SAFETY: `raw` is initialised and exclusively borrowed.
        unsafe { sys::bi_rtl(self.raw, on) }
    }

    /// Selects a control by its [`About::id`], for a screen reader that moves by itself.
    pub fn pick(&mut self, id: u32) {
        // SAFETY: as above.
        unsafe { sys::bi_pick(self.raw, id) }
    }

    /// Draws one frame. `now_ms` may wrap.
    pub fn frame(
        &mut self,
        now_ms: u32,
        draw: impl FnOnce(&mut Frame<'a>),
    ) -> Result<Outcome, Error> {
        // SAFETY: `raw` was initialised by `new` and is exclusively borrowed.
        unsafe { sys::bi_begin(self.raw, now_ms) };
        draw(&mut Frame {
            raw: self.raw,
            borrow: PhantomData,
        });
        // SAFETY: as above.
        match unsafe { sys::bi_end(self.raw) } {
            0 => Ok(Outcome::Idle),
            1 => Ok(Outcome::Drew),
            2 => Ok(Outcome::Waiting),
            3 => Ok(Outcome::Refreshing),
            4 => Err(Error::Memory),
            _ => Err(Error::Layout),
        }
    }

    /// Milliseconds until the next frame is needed, or `None` if only input can change the screen.
    pub fn wake_ms(&self) -> Option<u32> {
        // SAFETY: `raw` is initialised.
        let ms = unsafe { sys::bi_wake_ms(self.raw) };
        (ms != u32::MAX).then_some(ms)
    }

    /// Redraws everything on the next frame.
    pub fn invalidate(&mut self) {
        // SAFETY: `raw` is initialised and exclusively borrowed.
        unsafe { sys::bi_invalidate(self.raw) }
    }

    /// Sends a key.
    pub fn key(&mut self, key: Key) {
        // SAFETY: as above.
        unsafe { sys::bi_key(self.raw, key as c_int) }
    }

    /// Sends encoder steps.
    pub fn turn(&mut self, steps: i32) {
        // SAFETY: as above.
        unsafe { sys::bi_turn(self.raw, steps) }
    }

    /// Reports the only button: a short press moves, a long press is OK.
    pub fn button(&mut self, down: bool, now_ms: u32) {
        // SAFETY: as above.
        unsafe { sys::bi_button(self.raw, down, now_ms) }
    }

    /// Reports a touch.
    pub fn touch(&mut self, x: i32, y: i32, down: bool) {
        // SAFETY: as above.
        unsafe { sys::bi_touch(self.raw, x, y, down) }
    }

    /// Sends a key from a real keyboard to the [`Frame::input`] in use: printable ASCII, 8 to delete or 13
    /// to finish.
    pub fn type_key(&mut self, character: u8) {
        // SAFETY: as above.
        unsafe { sys::bi_type(self.raw, character.into()) }
    }

    /// The device.
    pub fn device(&mut self) -> &mut D {
        // SAFETY: the device is borrowed for 'a and the core only uses it inside `frame`.
        unsafe { &mut *self.device }
    }
}

/// One frame in progress.
pub struct Frame<'f> {
    raw: *mut sys::Ui,
    borrow: PhantomData<fn(&'f ()) -> &'f ()>,
}

macro_rules! control {
    ($(#[$doc:meta])* $name:ident, $c:ident) => {
        $(#[$doc])*
        pub fn $name(&mut self, label: &CStr, value: &mut i32, lo: i32, hi: i32, opt: Opt<'_>) -> Event {
            // SAFETY: the pointers are valid for the call and the core keeps none of them.
            Event::from_c(unsafe { sys::$c(self.raw, label.as_ptr(), value, lo, hi, &opt.to_c()) })
        }
    };
}

fn optional(text: Option<&CStr>) -> *const c_char {
    text.map_or(ptr::null(), CStr::as_ptr)
}

fn pointers(names: &[&CStr]) -> ([*const c_char; MAX_NAMES], c_int) {
    let mut out = [ptr::null(); MAX_NAMES];
    for (slot, name) in out.iter_mut().zip(names) {
        *slot = name.as_ptr();
    }
    (out, names.len().min(MAX_NAMES) as c_int)
}

impl<'f> Frame<'f> {
    /// Splits the cell into equal rows.
    pub fn rows(&mut self, n: u8, draw: impl FnOnce(&mut Self)) {
        // SAFETY: a null weight list means equal shares.
        unsafe { sys::bi_rows(self.raw, n.into(), ptr::null()) };
        self.inside(draw);
    }

    /// Splits the cell into rows. Positive shares space, negative is a size in pixels.
    pub fn rows_by(&mut self, weights: &[i16], draw: impl FnOnce(&mut Self)) {
        // SAFETY: the core copies the weights during the call.
        unsafe { sys::bi_rows(self.raw, weights.len() as c_int, weights.as_ptr()) };
        self.inside(draw);
    }

    /// Splits the cell into equal columns.
    pub fn cols(&mut self, n: u8, draw: impl FnOnce(&mut Self)) {
        // SAFETY: a null weight list means equal shares.
        unsafe { sys::bi_cols(self.raw, n.into(), ptr::null()) };
        self.inside(draw);
    }

    /// Splits the cell into columns. Positive shares space, negative is a size in pixels.
    pub fn cols_by(&mut self, weights: &[i16], draw: impl FnOnce(&mut Self)) {
        // SAFETY: the core copies the weights during the call.
        unsafe { sys::bi_cols(self.raw, weights.len() as c_int, weights.as_ptr()) };
        self.inside(draw);
    }

    /// Picks a grid for `n` cells of at least this size, and pages if they do not fit.
    pub fn auto(&mut self, n: u8, min_w: i16, min_h: i16, draw: impl FnOnce(&mut Self)) {
        // SAFETY: `raw` is valid during a frame.
        unsafe { sys::bi_auto(self.raw, n.into(), min_w.into(), min_h.into()) };
        self.inside(draw);
    }

    /// Frames one cell with a title when there is room.
    pub fn group(&mut self, title: &CStr, draw: impl FnOnce(&mut Self)) {
        // SAFETY: the title is only read during the call.
        unsafe { sys::bi_group(self.raw, title.as_ptr()) };
        self.inside(draw);
    }

    fn inside(&mut self, draw: impl FnOnce(&mut Self)) {
        draw(self);
        // SAFETY: `raw` is valid during a frame.
        unsafe { sys::bi_done(self.raw) }
    }

    /// Leaves a cell empty.
    pub fn skip(&mut self) {
        // SAFETY: `raw` is valid during a frame.
        unsafe { sys::bi_skip(self.raw) }
    }

    /// The next cell's area.
    pub fn peek(&self) -> Area {
        // SAFETY: `raw` is valid during a frame.
        let r = unsafe { sys::bi_peek(self.raw) };
        Area {
            x: r.x,
            y: r.y,
            w: r.w,
            h: r.h,
        }
    }

    /// Bits for the parts the last widget showed.
    pub fn parts(&self) -> i32 {
        // SAFETY: `raw` is valid during a frame.
        unsafe { sys::bi_parts(self.raw) }
    }

    /// Wrapped text.
    pub fn label(&mut self, text: &CStr, opt: Opt<'_>) {
        // SAFETY: the core copies what it needs during the call.
        unsafe { sys::bi_label(self.raw, text.as_ptr(), &opt.to_c()) }
    }

    /// One line, as large as fits.
    pub fn title(&mut self, text: &CStr, opt: Opt<'_>) {
        // SAFETY: as for `label`.
        unsafe { sys::bi_title(self.raw, text.as_ptr(), &opt.to_c()) }
    }

    /// An icon as large as fits, with an optional name.
    pub fn icon(&mut self, icon: &CStr, label: Option<&CStr>, opt: Opt<'_>) {
        let label = optional(label);
        // SAFETY: as for `label`.
        unsafe { sys::bi_icon(self.raw, icon.as_ptr(), label, &opt.to_c()) }
    }

    /// A title with badges on the right. The last badge is the last to go when space runs out.
    pub fn status(&mut self, title: &CStr, badges: &[&CStr], opt: Opt<'_>) {
        let (list, n) = pointers(badges);
        // SAFETY: as for `label`.
        unsafe { sys::bi_status(self.raw, title.as_ptr(), list.as_ptr(), n, &opt.to_c()) }
    }

    /// A row of up to 32 steps. `now` is the step being played.
    pub fn steps(
        &mut self,
        label: &CStr,
        bits: &mut u32,
        n: u8,
        now: Option<u8>,
        opt: Opt<'_>,
    ) -> Event {
        let now = now.map_or(-1, c_int::from);
        // SAFETY: as for `label`.
        Event::from_c(unsafe {
            sys::bi_steps(self.raw, label.as_ptr(), bits, n.into(), now, &opt.to_c())
        })
    }

    /// A picture, dithered for the panel. The pixels stay borrowed for as long as the screen exists.
    pub fn image(&mut self, label: Option<&CStr>, picture: Picture<'f>, opt: Opt<'_>) {
        let label = optional(label);
        // SAFETY: the core copies the description, and the pixels are borrowed for as long as the
        // `Ui` that will read them.
        unsafe { sys::bi_image(self.raw, label, &picture.raw, &opt.to_c()) }
    }

    /// An artificial horizon, in degrees. Nose up and right wing down are positive.
    pub fn horizon(&mut self, label: Option<&CStr>, pitch: i32, roll: i32, opt: Opt<'_>) {
        let label = optional(label);
        // SAFETY: as for `label`.
        unsafe { sys::bi_horizon(self.raw, label, pitch, roll, &opt.to_c()) }
    }

    /// A tape that slides past a number. `opt.step` is the distance between numbers, 10 by default.
    pub fn tape(&mut self, label: &CStr, value: i32, lo: i32, hi: i32, opt: Opt<'_>) {
        // SAFETY: as for `label`.
        unsafe { sys::bi_tape(self.raw, label.as_ptr(), value, lo, hi, &opt.to_c()) }
    }

    /// A compass card. `bug` marks a bearing.
    pub fn compass(&mut self, label: &CStr, heading: i32, bug: Option<u16>, opt: Opt<'_>) {
        let bug = bug.map_or(-1, c_int::from);
        // SAFETY: as for `label`.
        unsafe { sys::bi_compass(self.raw, label.as_ptr(), heading, bug, &opt.to_c()) }
    }

    /// Rows of readings from 0 to 255 as shades, newest at the top. `data` holds rows of `across` bytes,
    /// and `newest` is the row written last. Going down the screen, it reads backwards from there and
    /// wraps.
    ///
    /// The cells stay borrowed for as long as the screen exists, and you can write to them between
    /// frames. On e-paper, wait until the refresh has finished.
    pub fn waterfall(
        &mut self,
        label: Option<&CStr>,
        data: &'f [Cell<u8>],
        across: u16,
        newest: u16,
        opt: Opt<'_>,
    ) {
        let label = optional(label);
        let rows = data.len().checked_div(across.into()).unwrap_or(0);
        // SAFETY: `Cell<u8>` has the layout of `u8`, `data` holds at least `across * rows` of them for as
        // long as the `Ui` that reads them, and cells cannot be written from another thread meanwhile.
        unsafe {
            sys::bi_waterfall(
                self.raw,
                label,
                data.as_ptr().cast(),
                across.into(),
                rows.min(c_int::MAX as usize) as c_int,
                newest.into(),
                &opt.to_c(),
            )
        }
    }

    /// Where something has been, from oldest to newest. Older parts fade.
    pub fn trail(&mut self, label: Option<&CStr>, path: &[Blip], opt: Opt<'_>) {
        let label = optional(label);
        // SAFETY: as for `label`.
        unsafe {
            sys::bi_trail(
                self.raw,
                label,
                path.as_ptr(),
                path.len() as c_int,
                &opt.to_c(),
            )
        }
    }

    /// Names and values in a small box that points at a spot on the widget drawn just before. It takes no
    /// cell. `x` and `y` go from -100 to 100.
    pub fn callout(&mut self, x: i8, y: i8, names: &[&CStr], values: &[&CStr], opt: Opt<'_>) {
        let ((left, n), (right, m)) = (pointers(names), pointers(values));
        // SAFETY: as for `table`.
        unsafe {
            sys::bi_callout(
                self.raw,
                x.into(),
                y.into(),
                left.as_ptr(),
                right.as_ptr(),
                n.min(m),
                &opt.to_c(),
            )
        }
    }

    /// Text the user can edit in place. It ends at the first 0, and the last byte becomes 0 if there is
    /// none. OK or a touch opens a keyboard, and [`Event::Committed`] means the user has finished.
    pub fn input(&mut self, label: &CStr, text: &mut [u8], opt: Opt<'_>) -> Event {
        if !text.contains(&0) {
            if let Some(last) = text.last_mut() {
                *last = 0;
            }
        }
        // SAFETY: `text` ends with a 0 inside its length, and the core keeps it that way.
        Event::from_c(unsafe {
            sys::bi_input(
                self.raw,
                label.as_ptr(),
                text.as_mut_ptr().cast(),
                text.len(),
                &opt.to_c(),
            )
        })
    }

    /// A drawing at the largest whole size that fits. Frames wrap.
    pub fn art(&mut self, label: Option<&CStr>, art: Drawing<'f>, frame: i32, opt: Opt<'_>) {
        let label = optional(label);
        // SAFETY: the core copies the description, and the bits are borrowed for as long as the `Ui` that
        // will read them.
        unsafe { sys::bi_art(self.raw, label, &art.raw, frame, &opt.to_c()) }
    }

    /// A QR code for up to 134 bytes of text. It is always dark on light. Returns false if the text is too
    /// long or the cell too small.
    pub fn qr(&mut self, label: Option<&CStr>, text: &CStr, opt: Opt<'_>) -> bool {
        let label = optional(label);
        // SAFETY: as for `label`.
        unsafe { sys::bi_qr(self.raw, label, text.as_ptr(), &opt.to_c()) }
    }

    /// What is being edited: `big` in a solid block, with a name and a note beside it.
    pub fn plate(&mut self, label: Option<&CStr>, big: &CStr, note: Option<&CStr>, opt: Opt<'_>) {
        let label = optional(label);
        let note = optional(note);
        // SAFETY: as for `label`.
        unsafe { sys::bi_plate(self.raw, label, big.as_ptr(), note, &opt.to_c()) }
    }

    /// Up to 32 upright meters side by side. `names` may be empty, and `at` marks one of them.
    pub fn levels(
        &mut self,
        label: Option<&CStr>,
        names: &[&CStr],
        values: &[i32],
        range: (i32, i32),
        at: Option<u8>,
        opt: Opt<'_>,
    ) {
        let label = optional(label);
        let (list, named) = pointers(names);
        let (list, n) = match named {
            0 => (ptr::null(), values.len().min(MAX_NAMES) as c_int),
            _ => (list.as_ptr(), named.min(values.len() as c_int)),
        };
        // SAFETY: as for `label`, and both lists hold at least `n` items.
        unsafe {
            sys::bi_levels(
                self.raw,
                label,
                list,
                values.as_ptr(),
                n,
                range.0,
                range.1,
                at.map_or(-1, c_int::from),
                &opt.to_c(),
            )
        }
    }

    /// A curve on a dotted grid with a fixed range, such as a filter or a heating plan.
    pub fn curve(&mut self, label: Option<&CStr>, data: &[i32], lo: i32, hi: i32, opt: Opt<'_>) {
        let label = optional(label);
        let n = data.len() as c_int;
        // SAFETY: as for `label`.
        unsafe { sys::bi_curve(self.raw, label, data.as_ptr(), n, lo, hi, &opt.to_c()) }
    }

    /// A needle meter.
    pub fn vu(&mut self, label: Option<&CStr>, value: i32, lo: i32, hi: i32, opt: Opt<'_>) {
        let label = optional(label);
        // SAFETY: as for `label`.
        unsafe { sys::bi_vu(self.raw, label, value, lo, hi, &opt.to_c()) }
    }

    /// A recording as a waveform. The part inside `solid` is solid, and the rest is faint.
    pub fn wave(
        &mut self,
        label: Option<&CStr>,
        data: &[i32],
        solid: core::ops::Range<u16>,
        opt: Opt<'_>,
    ) {
        let label = optional(label);
        // SAFETY: as for `label`.
        unsafe {
            sys::bi_wave(
                self.raw,
                label,
                data.as_ptr(),
                data.len() as c_int,
                solid.start.into(),
                solid.end.into(),
                &opt.to_c(),
            )
        }
    }

    /// What the real knobs beside the screen do now, from top to bottom. `values` go from 0 to 100.
    pub fn hints(&mut self, names: &[&CStr], values: Option<&[i32]>, opt: Opt<'_>) {
        let (list, n) = pointers(names);
        let (values, n) = match values {
            Some(v) => (v.as_ptr(), n.min(v.len() as c_int)),
            None => (ptr::null(), n),
        };
        // SAFETY: as for `label`, and both lists hold at least `n` items.
        unsafe { sys::bi_hints(self.raw, list.as_ptr(), values, n, &opt.to_c()) }
    }

    /// A value with a middle, such as pan. `ends` names the low and the high end.
    pub fn balance(
        &mut self,
        label: &CStr,
        ends: (&CStr, &CStr),
        value: &mut i32,
        lo: i32,
        hi: i32,
        opt: Opt<'_>,
    ) -> Event {
        // SAFETY: as for `label`.
        Event::from_c(unsafe {
            sys::bi_balance(
                self.raw,
                label.as_ptr(),
                ends.0.as_ptr(),
                ends.1.as_ptr(),
                value,
                lo,
                hi,
                &opt.to_c(),
            )
        })
    }

    /// A number.
    pub fn value(&mut self, label: &CStr, value: i32, opt: Opt<'_>) {
        // SAFETY: as for `label`.
        unsafe { sys::bi_value(self.raw, label.as_ptr(), value, &opt.to_c()) }
    }

    /// A number with a bar.
    pub fn meter(&mut self, label: &CStr, value: i32, lo: i32, hi: i32, opt: Opt<'_>) {
        // SAFETY: as for `label`.
        unsafe { sys::bi_meter(self.raw, label.as_ptr(), value, lo, hi, &opt.to_c()) }
    }

    /// A number on a ruler.
    pub fn scale(&mut self, label: &CStr, value: i32, lo: i32, hi: i32, opt: Opt<'_>) {
        // SAFETY: as for `label`.
        unsafe { sys::bi_scale(self.raw, label.as_ptr(), value, lo, hi, &opt.to_c()) }
    }

    /// Past values as a graph.
    pub fn spark(&mut self, label: &CStr, data: &[i32], opt: Opt<'_>) {
        // SAFETY: as for `label`.
        unsafe {
            sys::bi_spark(
                self.raw,
                label.as_ptr(),
                data.as_ptr(),
                data.len() as c_int,
                &opt.to_c(),
            )
        }
    }

    /// An indicator.
    pub fn lamp(&mut self, label: &CStr, on: bool, opt: Opt<'_>) {
        // SAFETY: as for `label`.
        unsafe { sys::bi_lamp(self.raw, label.as_ptr(), on, &opt.to_c()) }
    }

    /// A round plot. `sweep` is 0 to 255 around the circle.
    pub fn scope(&mut self, label: &CStr, blips: &[Blip], sweep: Option<u8>, opt: Opt<'_>) {
        let sweep = sweep.map_or(-1, c_int::from);
        // SAFETY: as for `label`.
        unsafe {
            sys::bi_scope(
                self.raw,
                label.as_ptr(),
                blips.as_ptr(),
                blips.len() as c_int,
                sweep,
                &opt.to_c(),
            )
        }
    }

    /// Events on up to 32 lanes.
    pub fn timeline(
        &mut self,
        lanes: &[&CStr],
        events: &[Moment],
        range: (i32, i32),
        now: i32,
        opt: Opt<'_>,
    ) {
        let (names, n) = pointers(lanes);
        // SAFETY: as for `label`.
        unsafe {
            sys::bi_timeline(
                self.raw,
                names.as_ptr(),
                n,
                events.as_ptr(),
                events.len() as c_int,
                range.0,
                range.1,
                now,
                &opt.to_c(),
            )
        }
    }

    /// A number inside a dial.
    pub fn gauge(&mut self, label: &CStr, value: i32, lo: i32, hi: i32, opt: Opt<'_>) {
        // SAFETY: as for `label`.
        unsafe { sys::bi_gauge(self.raw, label.as_ptr(), value, lo, hi, &opt.to_c()) }
    }

    /// Values side by side as columns.
    pub fn bars(&mut self, label: &CStr, data: &[i32], lo: i32, hi: i32, opt: Opt<'_>) {
        let n = data.len() as c_int;
        // SAFETY: as for `label`.
        unsafe {
            sys::bi_bars(
                self.raw,
                label.as_ptr(),
                data.as_ptr(),
                n,
                lo,
                hi,
                &opt.to_c(),
            )
        }
    }

    /// A clock or a countdown, from seconds.
    pub fn time(&mut self, label: &CStr, seconds: i32, opt: Opt<'_>) {
        // SAFETY: as for `label`.
        unsafe { sys::bi_time(self.raw, label.as_ptr(), seconds, &opt.to_c()) }
    }

    /// A number and how far it moved.
    pub fn change(&mut self, label: &CStr, value: i32, before: i32, opt: Opt<'_>) {
        // SAFETY: as for `label`.
        unsafe { sys::bi_change(self.raw, label.as_ptr(), value, before, &opt.to_c()) }
    }

    /// A number out of a total.
    pub fn count(&mut self, label: &CStr, value: i32, of: i32, opt: Opt<'_>) {
        // SAFETY: as for `label`.
        unsafe { sys::bi_count(self.raw, label.as_ptr(), value, of, &opt.to_c()) }
    }

    /// Up to 32 names with their values.
    pub fn table(&mut self, names: &[&CStr], values: &[&CStr], opt: Opt<'_>) {
        let ((left, n), (right, m)) = (pointers(names), pointers(values));
        // SAFETY: as for `label`, and both lists hold at least the smaller count.
        unsafe {
            sys::bi_table(
                self.raw,
                left.as_ptr(),
                right.as_ptr(),
                n.min(m),
                &opt.to_c(),
            )
        }
    }

    /// The last lines of a log that fit, newest at the bottom.
    pub fn log(&mut self, lines: &[&CStr], opt: Opt<'_>) {
        let (list, n) = pointers(&lines[lines.len().saturating_sub(MAX_NAMES)..]);
        // SAFETY: as for `label`.
        unsafe { sys::bi_log(self.raw, list.as_ptr(), n, &opt.to_c()) }
    }

    /// A message with an icon.
    pub fn notice(&mut self, icon: &CStr, text: &CStr, opt: Opt<'_>) {
        // SAFETY: as for `label`.
        unsafe { sys::bi_notice(self.raw, icon.as_ptr(), text.as_ptr(), &opt.to_c()) }
    }

    /// Piano keys from note `low`, where 0 is a C. Bit 0 of `down` is the first key.
    pub fn keys(&mut self, label: &CStr, low: u8, n: u8, down: u32, opt: Opt<'_>) {
        // SAFETY: as for `label`.
        unsafe {
            sys::bi_keys(
                self.raw,
                label.as_ptr(),
                low.into(),
                n.into(),
                down,
                &opt.to_c(),
            )
        }
    }

    /// A list of up to 32 names that scrolls.
    pub fn list(&mut self, label: &CStr, names: &[&CStr], index: &mut i32, opt: Opt<'_>) -> Event {
        let (list, n) = pointers(names);
        // SAFETY: as for `label`.
        Event::from_c(unsafe {
            sys::bi_list(
                self.raw,
                label.as_ptr(),
                list.as_ptr(),
                n,
                index,
                &opt.to_c(),
            )
        })
    }

    /// Up to 32 buttons in a grid. Returns the one that was hit.
    pub fn pads(
        &mut self,
        label: &CStr,
        names: &[&CStr],
        across: u8,
        opt: Opt<'_>,
    ) -> Option<usize> {
        let (list, n) = pointers(names);
        // SAFETY: as for `label`.
        let hit = unsafe {
            sys::bi_pads(
                self.raw,
                label.as_ptr(),
                list.as_ptr(),
                n,
                across.into(),
                &opt.to_c(),
            )
        };
        usize::try_from(hit).ok()
    }

    /// The two ends of a range.
    pub fn range(
        &mut self,
        label: &CStr,
        from: &mut i32,
        to: &mut i32,
        lo: i32,
        hi: i32,
        opt: Opt<'_>,
    ) -> Event {
        // SAFETY: as for `label`.
        Event::from_c(unsafe {
            sys::bi_range(self.raw, label.as_ptr(), from, to, lo, hi, &opt.to_c())
        })
    }

    /// A button.
    pub fn press(&mut self, label: &CStr, opt: Opt<'_>) -> bool {
        // SAFETY: as for `label`.
        unsafe { sys::bi_press(self.raw, label.as_ptr(), &opt.to_c()) == 2 }
    }

    /// An on/off switch.
    pub fn switch(&mut self, label: &CStr, on: &mut bool, opt: Opt<'_>) -> Event {
        // SAFETY: as for `label`.
        Event::from_c(unsafe { sys::bi_switch(self.raw, label.as_ptr(), on, &opt.to_c()) })
    }

    /// One of up to 32 names.
    pub fn select(
        &mut self,
        label: &CStr,
        names: &[&CStr],
        index: &mut i32,
        opt: Opt<'_>,
    ) -> Event {
        let (list, n) = pointers(names);
        // SAFETY: as for `label`.
        Event::from_c(unsafe {
            sys::bi_select(
                self.raw,
                label.as_ptr(),
                list.as_ptr(),
                n,
                index,
                &opt.to_c(),
            )
        })
    }

    control!(
        /// A slider.
        fader, bi_fader
    );
    control!(
        /// A tall ruler with a tag that carries the number.
        ruler, bi_ruler
    );
    control!(
        /// A dial.
        knob, bi_knob
    );
    control!(
        /// A number with minus and plus.
        stepper, bi_stepper
    );

    /// Two values on a pad.
    pub fn xy(
        &mut self,
        label: &CStr,
        x: &mut i32,
        y: &mut i32,
        lo: i32,
        hi: i32,
        opt: Opt<'_>,
    ) -> Event {
        // SAFETY: as for `label`.
        Event::from_c(unsafe { sys::bi_xy(self.raw, label.as_ptr(), x, y, lo, hi, &opt.to_c()) })
    }
}
