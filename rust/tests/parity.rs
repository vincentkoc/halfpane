use bistable::{Area, Device, Event, Format, Key, Memory, Opt, Outcome, Panel, Plane, Ui};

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
