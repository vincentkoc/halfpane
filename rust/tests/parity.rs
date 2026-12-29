use bistable::{About, Area, Device, Event, Format, Key, Memory, Opt, Outcome, Panel, Plane, Ui};

struct Hash(u32);

impl Device for Hash {
    fn flush(&mut self, _: Area, pixels: &[u8], _: Plane) {
        for &b in pixels {
            self.0 = (self.0 ^ u32::from(b)).wrapping_mul(16777619);
        }
    }
}

fn expected() -> u32 {
    let text = std::fs::read_to_string(concat!(env!("CARGO_MANIFEST_DIR"), "/../test/parity.txt"))
        .unwrap();
    u32::from_str_radix(text.trim(), 16).unwrap()
}

#[test]
fn matches_the_c_core() {
    let (mut memory, mut strip, mut hash) = (Memory::<512>::new(), [0; 37 * 16], Hash(2166136261));
    let (mut pan, mut mode, mut level, mut fan) = (25, 1, 40, true);
    let mut ui = Ui::new(
        Panel::live(296, 128, Format::Mono),
        &mut memory,
        &mut strip,
        &mut hash,
    )
    .unwrap();
    let outcome = ui.frame(0, |f| {
        f.rows(2, |f| {
            f.cols(3, |f| {
                f.meter(c"GAIN", 70, 0, 100, Opt::default());
                f.knob(c"PAN", &mut pan, 0, 100, Opt::default());
                f.value(
                    c"TEMP",
                    215,
                    Opt {
                        decimals: 1,
                        unit: Some(c"°C"),
                        ..Opt::default()
                    },
                );
            });
            f.auto(4, 60, 20, |f| {
                f.switch(c"FAN", &mut fan, Opt::default());
                f.select(c"MODE", &[c"A", c"B", c"C"], &mut mode, Opt::default());
                f.fader(c"MIX", &mut level, 0, 100, Opt::default());
                f.lamp(c"LINK", true, Opt::default());
            });
        });
    });
    assert_eq!(outcome, Ok(Outcome::Drew));
    assert_eq!(format!("{:08x}", hash.0), format!("{:08x}", expected()));
}

#[test]
fn edits_a_value_with_keys() {
    let (mut memory, mut strip, mut hash) = (Memory::<512>::new(), [0; 16 * 8], Hash(0));
    let mut level = 40;
    let mut ui = Ui::new(
        Panel::live(128, 64, Format::MonoPages),
        &mut memory,
        &mut strip,
        &mut hash,
    )
    .unwrap();
    let mut events = vec![];
    for key in [
        None,
        Some(Key::Next),
        Some(Key::Ok),
        Some(Key::Next),
        Some(Key::Ok),
    ] {
        if let Some(key) = key {
            ui.key(key);
        }
        ui.frame(0, |f| {
            events.push(f.fader(c"MIX", &mut level, 0, 100, Opt::default()))
        })
        .unwrap();
    }
    assert_eq!(level, 41);
    assert_eq!(
        events,
        [
            Event::None,
            Event::None,
            Event::None,
            Event::Changed,
            Event::Committed
        ]
    );
}

#[test]
fn draws_every_other_widget() {
    let (mut memory, mut strip, mut hash) = (Memory::<1024>::new(), [0; 640 * 16], Hash(0));
    let mut ui = Ui::new(
        Panel::live(320, 240, Format::Rgb565),
        &mut memory,
        &mut strip,
        &mut hash,
    )
    .unwrap();
    assert!(ui.font(bistable::icons::font()));
    assert!(ui.font(bistable::smooth()));
    let (mut index, mut from, mut to) = (1, 20, 80);
    let o = Opt::default();
    let outcome = ui.frame(0, |f| {
        f.auto(12, 70, 40, |f| {
            f.gauge(c"CPU", 40, 0, 100, o);
            f.bars(c"BANDS", &[1, 5, 3, 9], 0, 10, o);
            f.time(c"LEFT", 75, o);
            f.change(c"TEMP", 21, 19, o);
            f.count(c"STEPS", 700, 1000, o);
            f.table(&[c"IP", c"UP"], &[c"10.0.0.2", c"3 D"], o);
            f.log(&[c"BOOT", c"READY"], o);
            f.notice(bistable::icons::ALERT, c"DOOR OPEN", o);
            f.keys(c"KEYS", 0, 12, 0b1001_0001, o);
            f.list(c"MODE", &[c"A", c"B", c"C"], &mut index, o);
            assert_eq!(f.pads(c"PADS", &[c"1", c"2", c"3", c"4"], 2, o), None);
            f.range(c"LOOP", &mut from, &mut to, 0, 100, o);
        });
    });
    assert_eq!(outcome, Ok(Outcome::Drew));
    assert_eq!((index, from, to), (1, 20, 80));
}

#[test]
fn draws_a_waterfall_and_edits_text() {
    use bistable::{Blip, Ink, Mark};
    use std::cell::Cell;
    let band: Vec<Cell<u8>> = (0..=255).map(Cell::new).collect();
    let path = [(-50, -50), (0, 20), (60, 40)].map(|(x, y)| Blip {
        x,
        y,
        mark: Mark::Diamond,
        ink: Ink::D,
    });
    let (mut memory, mut strip, mut hash) = (Memory::<1024>::new(), [0; 40 * 16], Hash(0));
    let mut name = *b"ab\0\0";
    let mut ui = Ui::new(
        Panel::live(320, 240, Format::Mono),
        &mut memory,
        &mut strip,
        &mut hash,
    )
    .unwrap();
    let o = Opt::default();
    let mut events = vec![];
    for (step, want) in [Outcome::Drew, Outcome::Drew, Outcome::Waiting]
        .into_iter()
        .enumerate()
    {
        if step == 1 {
            band[20].set(255);
            ui.touch(20, 180, true);
            ui.touch(20, 180, false);
        }
        if step == 2 {
            b"cd\x08d\r".iter().for_each(|&c| ui.type_key(c));
        }
        let outcome = ui.frame(0, |f| {
            f.rows(2, |f| {
                f.cols(2, |f| {
                    f.waterfall(Some(c"BAND"), &band, 32, 3, o);
                    f.callout(0, 0, &[c"HZ"], &[c"440"], o);
                    f.trail(None, &path, o);
                });
                events.push(f.input(c"NAME", &mut name, o));
            });
        });
        assert_eq!(outcome, Ok(want), "step {step}");
    }
    assert_eq!(events, [Event::None, Event::None, Event::Committed]);
    assert_eq!(&name, b"abd\0");
    let mut full = *b"abcd";
    ui.frame(0, |f| {
        f.input(c"NAME", &mut full, o);
    })
    .unwrap();
    assert_eq!(&full, b"abc\0");
    ui.frame(0, |f| {
        f.input(c"NAME", &mut [], o);
    })
    .unwrap();
}

#[test]
fn draws_pictures_and_instruments() {
    use bistable::{dither, dither_bytes, dither_work, Picture, PictureFormat};
    let gray = [90u8; 40 * 30];
    assert!(Picture::new(&gray, 41, 30, PictureFormat::Gray).is_none());
    assert!(Picture::new(&gray, 0, 30, PictureFormat::Gray).is_none());
    let photo = Picture::new(&gray, 40, 30, PictureFormat::Gray).unwrap();
    let panel = Panel::epaper(320, 240);
    let (mut dots, mut work) = ([0; dither_bytes(40, 30)], [0; dither_work(40)]);
    assert!(dither(&panel, &photo, 41, 30, &mut dots, &mut work).is_none());
    let ready = dither(&panel, &photo, 40, 30, &mut dots, &mut work).unwrap();
    assert_eq!((ready.width(), ready.height()), (40, 30));
    let (mut memory, mut strip, mut hash) = (Memory::<1024>::new(), [0; 40 * 16], Hash(0));
    let mut ui = Ui::new(panel, &mut memory, &mut strip, &mut hash).unwrap();
    let o = Opt::default();
    let outcome = ui.frame(0, |f| {
        f.auto(5, 90, 90, |f| {
            f.image(Some(c"LIVE"), photo.fill(), o);
            f.image(None, ready, o);
            f.horizon(None, 5, -12, o);
            f.tape(c"ALT", 2480, 0, 9000, Opt { step: 100, ..o });
            f.compass(c"HDG", 42, Some(90), o);
        });
    });
    assert_eq!(outcome, Ok(Outcome::Drew));
}

#[test]
fn draws_the_studio_widgets() {
    use bistable::{art, Drawing};
    let bits = [0xF0, 0x90, 0x90, 0xF0, 0x00, 0x60, 0x60, 0x00];
    assert!(Drawing::new(&bits, 4, 4, 3).is_none());
    assert!(Drawing::new(&bits, 0, 4, 1).is_none());
    let square = Drawing::new(&bits, 4, 4, 2).unwrap();
    let (mut memory, mut strip, mut hash) = (Memory::<2048>::new(), [0; 40 * 16], Hash(0));
    let mut ui = Ui::new(
        Panel::live(320, 240, Format::Mono),
        &mut memory,
        &mut strip,
        &mut hash,
    )
    .unwrap();
    let (o, mut pan, mut send) = (Opt::default(), -14, 60);
    for (step, want) in [Outcome::Drew, Outcome::Idle, Outcome::Drew]
        .into_iter()
        .enumerate()
    {
        let frame = step as i32 / 2;
        let outcome = ui.frame(0, |f| {
            f.auto(12, 70, 50, |f| {
                f.plate(Some(c"TR"), c"4", Some(c"ST"), o);
                f.levels(
                    Some(c"OUT"),
                    &[c"L", c"R"],
                    &[40, 70, 90],
                    (0, 100),
                    Some(1),
                    o,
                );
                f.levels(None, &[], &[40, 70, 90], (0, 100), None, o);
                f.curve(Some(c"EQ"), &[0, 5, 9, 9], 0, 10, o);
                f.vu(Some(c"COMP"), 40, 0, 100, o);
                f.wave(Some(c"TRIM"), &[1, 9, 4, 7, 2], 1..3, o);
                f.hints(&[c"HIGH", c"MID"], None, o);
                f.hints(&[c"HIGH", c"MID"], Some(&[80, 20]), o);
                f.art(Some(c"BEAT"), art::metronome(), frame, o);
                f.art(None, square, frame, o);
                f.balance(c"PAN", (c"L", c"R"), &mut pan, -50, 50, o);
                f.ruler(c"SEND", &mut send, 0, 100, o);
            });
        });
        assert_eq!(outcome, Ok(want), "step {step}");
    }
    assert_eq!((pan, send), (-14, 60));
    ui.frame(0, |f| assert!(f.qr(None, c"WIFI:T:WPA;S:Bench;P:tea;;", o)))
        .unwrap();
}

struct Listener(Vec<(String, u32, bool, bool)>);

impl Device for Listener {
    fn flush(&mut self, _: Area, _: &[u8], _: Plane) {}
    fn tell(&mut self, about: &About<'_>) {
        let mut out = [0; 48];
        let said = about.say(&mut out).to_string();
        self.0.push((
            said,
            about.id(),
            about.kind().is_control(),
            about.selected(),
        ));
    }
}

#[test]
fn tells_what_the_screen_shows() {
    for rtl in [false, true] {
        let (mut memory, mut strip, mut device) =
            (Memory::<512>::new(), [0; 16 * 8], Listener(vec![]));
        let (mut level, mut fan) = (40, true);
        let mut ui = Ui::new(
            Panel::live(128, 64, Format::MonoPages),
            &mut memory,
            &mut strip,
            &mut device,
        )
        .unwrap();
        assert!(ui.font(bistable::hebrew()));
        ui.rtl(rtl);
        for pass in 0..2 {
            ui.device().0.clear();
            ui.frame(pass, |f| {
                f.rows(3, |f| {
                    f.value(c"\u{5D0}", 7, Opt::default());
                    f.fader(c"MIX", &mut level, 0, 100, Opt::default());
                    f.switch(c"FAN", &mut fan, Opt::default());
                });
            })
            .unwrap();
            let heard = ui.device().0.clone();
            let said: Vec<&str> = heard.iter().map(|w| w.0.as_str()).collect();
            assert_eq!(said, ["\u{5D0}, 7", "MIX, 40", "FAN, ON"]);
            let controls: Vec<bool> = heard.iter().map(|w| w.2).collect();
            assert_eq!(controls, [false, true, true]);
            let selected: Vec<bool> = heard.iter().map(|w| w.3).collect();
            assert_eq!(selected, [false, false, pass == 1]);
            ui.pick(heard[2].1);
        }
    }
}
