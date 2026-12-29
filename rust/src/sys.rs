use core::ffi::{c_char, c_int, c_void};

#[repr(C)]
#[derive(Clone, Copy)]
pub struct Rect {
    pub x: i16,
    pub y: i16,
    pub w: i16,
    pub h: i16,
}

#[repr(C)]
pub struct About {
    pub label: *const c_char,
    pub text: *const c_char,
    pub unit: *const c_char,
    pub value: i32,
    pub second: i32,
    pub lo: i32,
    pub hi: i32,
    pub id: u32,
    pub r: Rect,
    pub kind: u8,
    pub decimals: u8,
    pub editing: u8,
    pub selected: bool,
}

#[repr(C)]
pub struct Panel {
    pub w: i16,
    pub h: i16,
    pub format: u8,
    pub flags: u8,
    pub zoom: u8,
    pub align: u8,
    pub partial_limit: u16,
    pub settle_ms: u16,
    pub full_every_ms: u32,
    pub live_every_ms: u32,
    pub rest_ms: u32,
    pub renew_ms: u32,
    pub palette: *const u16,
    pub flush: Option<unsafe extern "C" fn(*mut c_void, *const Rect, *const u8, usize, c_int)>,
    pub refresh: Option<unsafe extern "C" fn(*mut c_void, *const Rect, c_int)>,
    pub busy: Option<unsafe extern "C" fn(*mut c_void) -> bool>,
    pub tell: Option<unsafe extern "C" fn(*mut c_void, *const About)>,
    pub user: *mut c_void,
}

#[repr(C)]
pub struct Opt {
    pub unit: *const c_char,
    pub decimals: u8,
    pub ink: u8,
    pub motion: u8,
    pub max_parts: u8,
    pub step: i32,
    pub has_peak: bool,
    pub peak: i32,
    pub history: *const i32,
    pub history_len: u16,
}

#[repr(C)]
#[derive(Clone, Copy, Debug)]
pub struct Picture {
    pub px: *const u8,
    pub w: u16,
    pub h: u16,
    pub format: u8,
    pub fill: bool,
    pub stamp: u16,
}

#[repr(C)]
#[derive(Clone, Copy, Debug)]
pub struct Drawing {
    pub bits: *const u8,
    pub w: u8,
    pub h: u8,
    pub frames: u8,
}

pub const UI_WORDS: usize = 96;

#[repr(C, align(8))]
pub struct Ui(pub [u64; UI_WORDS]);

pub const ICONS_SIZE: usize = 2374;
pub const SMOOTH_SIZE: usize = 14174;
pub const HEBREW_SIZE: usize = 276;

extern "C" {
    pub static bi_icons: [u8; ICONS_SIZE];
    pub static bi_smooth: [u8; SMOOTH_SIZE];
    pub static bi_hebrew: [u8; HEBREW_SIZE];
    pub fn bi_rtl(ui: *mut Ui, on: bool);
    pub fn bi_pick(ui: *mut Ui, id: u32);
    pub fn bi_say(about: *const About, out: *mut c_char, size: usize) -> usize;
    pub static bi_theme_light: [u16; 8];
    pub static bi_theme_amber: [u16; 8];
    pub static bi_colors_bwry: [u16; 8];
    pub static bi_colors_e6: [u16; 8];
    pub fn bi_font(ui: *mut Ui, font: *const u8, len: usize) -> bool;
    pub fn bi_icon(ui: *mut Ui, icon: *const c_char, s: *const c_char, o: *const Opt);
    pub fn bi_status(
        ui: *mut Ui,
        s: *const c_char,
        items: *const *const c_char,
        n: c_int,
        o: *const Opt,
    );
    pub fn bi_steps(
        ui: *mut Ui,
        s: *const c_char,
        bits: *mut u32,
        n: c_int,
        now: c_int,
        o: *const Opt,
    ) -> c_int;
    pub fn bi_ui_size() -> usize;
    pub fn bi_init(
        ui: *mut Ui,
        p: *const Panel,
        mem: *mut c_void,
        mem_len: usize,
        strip: *mut u8,
        strip_len: usize,
    ) -> bool;
    pub fn bi_begin(ui: *mut Ui, now: u32);
    pub fn bi_end(ui: *mut Ui) -> c_int;
    pub fn bi_wake_ms(ui: *const Ui) -> u32;
    pub fn bi_invalidate(ui: *mut Ui);
    pub fn bi_parts(ui: *const Ui) -> c_int;
    pub fn bi_key(ui: *mut Ui, key: c_int);
    pub fn bi_turn(ui: *mut Ui, steps: c_int);
    pub fn bi_button(ui: *mut Ui, down: bool, now: u32);
    pub fn bi_touch(ui: *mut Ui, x: c_int, y: c_int, down: bool);
    pub fn bi_rows(ui: *mut Ui, n: c_int, weights: *const i16);
    pub fn bi_cols(ui: *mut Ui, n: c_int, weights: *const i16);
    pub fn bi_auto(ui: *mut Ui, n: c_int, w: c_int, h: c_int);
    pub fn bi_group(ui: *mut Ui, title: *const c_char);
    pub fn bi_done(ui: *mut Ui);
    pub fn bi_skip(ui: *mut Ui);
    pub fn bi_peek(ui: *const Ui) -> Rect;
    pub fn bi_label(ui: *mut Ui, s: *const c_char, o: *const Opt);
    pub fn bi_title(ui: *mut Ui, s: *const c_char, o: *const Opt);
    pub fn bi_value(ui: *mut Ui, s: *const c_char, v: i32, o: *const Opt);
    pub fn bi_meter(ui: *mut Ui, s: *const c_char, v: i32, lo: i32, hi: i32, o: *const Opt);
    pub fn bi_scale(ui: *mut Ui, s: *const c_char, v: i32, lo: i32, hi: i32, o: *const Opt);
    pub fn bi_spark(ui: *mut Ui, s: *const c_char, data: *const i32, n: c_int, o: *const Opt);
    pub fn bi_lamp(ui: *mut Ui, s: *const c_char, on: bool, o: *const Opt);
    pub fn bi_scope(
        ui: *mut Ui,
        s: *const c_char,
        blips: *const crate::Blip,
        n: c_int,
        sweep: c_int,
        o: *const Opt,
    );
    pub fn bi_timeline(
        ui: *mut Ui,
        lanes: *const *const c_char,
        lane_n: c_int,
        events: *const crate::Moment,
        event_n: c_int,
        from: i32,
        to: i32,
        now: i32,
        o: *const Opt,
    );
    pub fn bi_gauge(ui: *mut Ui, s: *const c_char, v: i32, lo: i32, hi: i32, o: *const Opt);
    pub fn bi_bars(
        ui: *mut Ui,
        s: *const c_char,
        data: *const i32,
        n: c_int,
        lo: i32,
        hi: i32,
        o: *const Opt,
    );
    pub fn bi_time(ui: *mut Ui, s: *const c_char, seconds: i32, o: *const Opt);
    pub fn bi_change(ui: *mut Ui, s: *const c_char, v: i32, before: i32, o: *const Opt);
    pub fn bi_count(ui: *mut Ui, s: *const c_char, v: i32, of: i32, o: *const Opt);
    pub fn bi_table(
        ui: *mut Ui,
        names: *const *const c_char,
        values: *const *const c_char,
        n: c_int,
        o: *const Opt,
    );
    pub fn bi_log(ui: *mut Ui, lines: *const *const c_char, n: c_int, o: *const Opt);
    pub fn bi_notice(ui: *mut Ui, icon: *const c_char, s: *const c_char, o: *const Opt);
    pub fn bi_keys(ui: *mut Ui, s: *const c_char, low: c_int, n: c_int, down: u32, o: *const Opt);
    pub fn bi_list(
        ui: *mut Ui,
        s: *const c_char,
        names: *const *const c_char,
        n: c_int,
        index: *mut i32,
        o: *const Opt,
    ) -> c_int;
    pub fn bi_pads(
        ui: *mut Ui,
        s: *const c_char,
        names: *const *const c_char,
        n: c_int,
        across: c_int,
        o: *const Opt,
    ) -> c_int;
    pub fn bi_range(
        ui: *mut Ui,
        s: *const c_char,
        from: *mut i32,
        to: *mut i32,
        lo: i32,
        hi: i32,
        o: *const Opt,
    ) -> c_int;
    pub fn bi_image(ui: *mut Ui, s: *const c_char, p: *const Picture, o: *const Opt);
    pub fn bi_horizon(ui: *mut Ui, s: *const c_char, pitch: c_int, roll: c_int, o: *const Opt);
    pub fn bi_tape(ui: *mut Ui, s: *const c_char, v: i32, lo: i32, hi: i32, o: *const Opt);
    pub fn bi_compass(ui: *mut Ui, s: *const c_char, heading: c_int, bug: c_int, o: *const Opt);
    pub fn bi_waterfall(
        ui: *mut Ui,
        s: *const c_char,
        data: *const u8,
        across: c_int,
        rows: c_int,
        newest: c_int,
        o: *const Opt,
    );
    pub fn bi_trail(
        ui: *mut Ui,
        s: *const c_char,
        path: *const crate::Blip,
        n: c_int,
        o: *const Opt,
    );
    pub fn bi_callout(
        ui: *mut Ui,
        x: c_int,
        y: c_int,
        names: *const *const c_char,
        values: *const *const c_char,
        n: c_int,
        o: *const Opt,
    );
    pub fn bi_input(
        ui: *mut Ui,
        s: *const c_char,
        text: *mut c_char,
        size: usize,
        o: *const Opt,
    ) -> c_int;
    pub fn bi_type(ui: *mut Ui, character: c_int);
    pub fn bi_dither(
        panel: *const Panel,
        from: *const Picture,
        w: c_int,
        h: c_int,
        px: *mut u8,
        work: *mut i16,
        out: *mut Picture,
    ) -> bool;
    pub fn bi_press(ui: *mut Ui, s: *const c_char, o: *const Opt) -> c_int;
    pub fn bi_switch(ui: *mut Ui, s: *const c_char, on: *mut bool, o: *const Opt) -> c_int;
    pub fn bi_select(
        ui: *mut Ui,
        s: *const c_char,
        names: *const *const c_char,
        n: c_int,
        index: *mut i32,
        o: *const Opt,
    ) -> c_int;
    pub fn bi_fader(
        ui: *mut Ui,
        s: *const c_char,
        v: *mut i32,
        lo: i32,
        hi: i32,
        o: *const Opt,
    ) -> c_int;
    pub fn bi_knob(
        ui: *mut Ui,
        s: *const c_char,
        v: *mut i32,
        lo: i32,
        hi: i32,
        o: *const Opt,
    ) -> c_int;
    pub fn bi_stepper(
        ui: *mut Ui,
        s: *const c_char,
        v: *mut i32,
        lo: i32,
        hi: i32,
        o: *const Opt,
    ) -> c_int;
    pub fn bi_xy(
        ui: *mut Ui,
        s: *const c_char,
        x: *mut i32,
        y: *mut i32,
        lo: i32,
        hi: i32,
        o: *const Opt,
    ) -> c_int;
    pub fn bi_plate(
        ui: *mut Ui,
        s: *const c_char,
        big: *const c_char,
        note: *const c_char,
        o: *const Opt,
    );
    pub fn bi_levels(
        ui: *mut Ui,
        s: *const c_char,
        names: *const *const c_char,
        values: *const i32,
        n: c_int,
        lo: i32,
        hi: i32,
        at: c_int,
        o: *const Opt,
    );
    pub fn bi_curve(
        ui: *mut Ui,
        s: *const c_char,
        data: *const i32,
        n: c_int,
        lo: i32,
        hi: i32,
        o: *const Opt,
    );
    pub fn bi_vu(ui: *mut Ui, s: *const c_char, v: i32, lo: i32, hi: i32, o: *const Opt);
    pub fn bi_wave(
        ui: *mut Ui,
        s: *const c_char,
        data: *const i32,
        n: c_int,
        from: c_int,
        to: c_int,
        o: *const Opt,
    );
    pub fn bi_hints(
        ui: *mut Ui,
        names: *const *const c_char,
        values: *const i32,
        n: c_int,
        o: *const Opt,
    );
    pub fn bi_risks(panel: *const Panel) -> c_int;
    pub fn bi_art(ui: *mut Ui, s: *const c_char, art: *const Drawing, frame: c_int, o: *const Opt);
    pub fn bi_qr(ui: *mut Ui, s: *const c_char, text: *const c_char, o: *const Opt) -> bool;
    pub fn bi_balance(
        ui: *mut Ui,
        s: *const c_char,
        low: *const c_char,
        high: *const c_char,
        v: *mut i32,
        lo: i32,
        hi: i32,
        o: *const Opt,
    ) -> c_int;
    pub fn bi_ruler(
        ui: *mut Ui,
        s: *const c_char,
        v: *mut i32,
        lo: i32,
        hi: i32,
        o: *const Opt,
    ) -> c_int;
}
