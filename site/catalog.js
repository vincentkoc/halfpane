export const CATALOG = {
  Numbers: [
    ["Value", 100, "A number as large as fits, with its history when there is room.", 'hp_value(&ui, "TEMP", 215, &celsius);'],
    ["Meter", 101, "A number and a bar. It can mark a peak.", 'hp_meter(&ui, "BATTERY", 72, 0, 100, &percent);'],
    ["Gauge", 119, "A number inside a dial.", 'hp_gauge(&ui, "CPU", 72, 0, 100, &percent);', 88],
    ["Needle", 143, "A needle meter, for anything that swings.", 'hp_vu(&ui, "GAIN", level, 0, 100, NULL);', 88],
    ["Scale", 102, "A number on a ruler that slides past it.", 'hp_scale(&ui, "TUNING", 72, 0, 100, NULL);'],
    ["Change", 122, "A number and how far it moved.", 'hp_change(&ui, "LOAD", 72, 60, NULL);', 40],
    ["Count", 123, "How many out of a total.", 'hp_count(&ui, "STEPS", 7240, 9000, NULL);', 40],
    ["Time", 121, "A clock, a timer or a countdown, from seconds.", 'hp_time(&ui, "ELAPSED", 3683, NULL);', 40],
  ],
  Graphs: [
    ["Spark", 103, "Past values as a graph.", 'hp_spark(&ui, "LOAD", history, 48, NULL);'],
    ["Bars", 120, "Values side by side, such as a spectrum or a week.", 'hp_bars(&ui, "BANDS", bands, 16, 0, 100, NULL);'],
    ["Levels", 141, "Upright meters side by side, with one of them marked.", 'hp_levels(&ui, "TRACKS", names, levels, 6, 0, 100, 2, NULL);', 88],
    ["Curve", 142, "A filter, a heating plan or anything else with a fixed range.", 'hp_curve(&ui, "EQ", curve, 24, -30, 30, NULL);', 88],
    ["Wave", 144, "A recording, with the part you keep drawn solid.", 'hp_wave(&ui, "TRIM", clip, 60, 14, 46, NULL);', 88],
    ["Scope", 105, "Marks on a round plot, with a sweep if you want one.", 'hp_scope(&ui, "RADAR", blips, 4, sweep, NULL);', 88],
    ["Waterfall", 136, "Readings over time as shades, newest at the top.", 'hp_waterfall(&ui, "120 MHZ", band, 48, 24, newest, NULL);', 88],
    ["Trail", 137, "Where something has been. Older parts fade.", 'hp_trail(&ui, "TRACK", path, 40, NULL);', 88],
    ["Callout", 138, "A small box that points at something on another widget.", "hp_callout(&ui, x, y, names, values, 2, NULL);", 88],
    ["Timeline", 106, "Events in lanes, and a line for now.", "hp_timeline(&ui, lanes, 3, events, 14, 0, 15, now, NULL);"],
    ["Keys", 127, "Piano keys, with the ones held down lit.", 'hp_keys(&ui, "CHORD", 0, 24, notes, NULL);'],
  ],
  Flight: [
    ["Horizon", 132, "Pitch and roll, for anything that tilts.", "hp_horizon(&ui, NULL, pitch, roll, NULL);", 88],
    ["Tape", 133, "Numbers that slide past a marker. It turns on its side when it is wider than it is tall.", 'hp_tape(&ui, "ALTITUDE", feet, 0, 20000, &hundreds);', 48],
    ["Compass", 134, "A card that turns, with a marker for where you want to go.", 'hp_compass(&ui, "HEADING", heading, 90, NULL);', 88],
  ],
  "Text and pictures": [
    ["Title", 108, "One line, as large as fits.", 'hp_title(&ui, "KITCHEN", NULL);', 40],
    ["Plate", 140, "What you are editing, in a solid block.", 'hp_plate(&ui, "TRACK", "4", "DRUMS", NULL);'],
    ["Label", 107, "Text that wraps, including Chinese, Japanese and Korean.", "hp_label(&ui, text, NULL);", 40],
    ["Status", 110, "A title with badges. The least important badge goes first when space runs out.", 'hp_status(&ui, "KITCHEN", badges, 3, NULL);', 24],
    ["Notice", 126, "A message with an icon.", "hp_notice(&ui, HP_ICON_ALERT, text, NULL);", 48],
    ["Table", 124, "Names and their values.", "hp_table(&ui, names, values, 4, NULL);", 56],
    ["Log", 125, "The last lines that fit, newest at the bottom.", "hp_log(&ui, lines, 4, NULL);", 48],
    ["Icon", 109, "One of 64 icons, or your own. Icons also work inside text.", 'hp_icon(&ui, HP_ICON_RAIN, "RAIN", NULL);'],
    ["Drawing", 146, "One of 14 built-in drawings, or your own. Most of them move.", 'hp_art(&ui, "120 BPM", &hp_art_metronome, frame, NULL);', 88],
    ["Certification marks", 150, "CE, FCC, UKCA, KC, CCC and the crossed-out bin, for a settings page. Only show the ones your product has earned.", "hp_art(&ui, NULL, &hp_cert_ce, 0, NULL);", 88],
    ["QR code", 147, "Wi-Fi details or a link, made on the device.", 'hp_qr(&ui, NULL, "WIFI:T:WPA;S:Bench;P:tea+solder;;", NULL);', 88],
    ["Knob hints", 145, "What the real knobs beside the screen do on this page.", "hp_hints(&ui, names, values, 3, NULL);", 88],
    ["Image", 131, "A picture, scaled and dithered for the screen.", "hp_image(&ui, NULL, &photo, NULL);", 88],
    ["Lamp", 104, "On or off.", 'hp_lamp(&ui, "INVERTER", running, NULL);', 40],
  ],
  Controls: [
    ["Fader", 115, "Slide it, turn it or step it.", 'hp_fader(&ui, "MIX", &mix, 0, 100, NULL);'],
    ["Knob", 116, "The same idea, round.", 'hp_knob(&ui, "CUTOFF", &cutoff, 0, 127, NULL);'],
    ["Balance", 148, "A value with a middle, such as pan.", 'hp_balance(&ui, "PAN", "L", "R", &pan, -50, 50, NULL);'],
    ["Ruler", 149, "A tall ruler with a tag that carries the number.", 'hp_ruler(&ui, "SEND", &send, 0, 100, NULL);', 88],
    ["Stepper", 117, "A number with minus and plus.", 'hp_stepper(&ui, "TEMPO", &bpm, 40, 240, NULL);', 40],
    ["Range", 130, "Two ends that cannot cross.", 'hp_range(&ui, "LOOP", &from, &to, 0, 100, NULL);', 40],
    ["XY pad", 118, "Two values at once.", 'hp_xy(&ui, "AIM", &x, &y, 0, 100, NULL);', 88],
    ["Pads", 129, "Buttons in a grid. Tells you which one was hit.", 'int hit = hp_pads(&ui, "HITS", names, 8, 4, NULL);', 88],
    ["List", 128, "A list that scrolls when it is longer than its space.", 'hp_list(&ui, "SONGS", names, 8, &song, NULL);', 88],
    ["Select", 114, "One of a few names.", 'hp_select(&ui, "WAVE", waves, 4, &wave, NULL);', 40],
    ["Input", 139, "Text you can edit. Click it for a keyboard, or type on your own.", 'hp_input(&ui, "NAME", name, sizeof name, NULL);', 88],
    ["Steps", 113, "A row of up to 32 steps, for beats or schedules.", 'hp_steps(&ui, "KCK", &bits, 16, now, NULL);', 40],
    ["Switch", 112, "Turns something on or off.", 'hp_switch(&ui, "PUMP", &pump, NULL);', 40],
    ["Press", 111, "A button.", 'if (hp_press(&ui, "ADD ONE", NULL) == HP_COMMITTED)', 40],
  ],
};

export const RECIPES = [
  ["Weather clock", "color", 120, 120, 4, "240×240", "color"],
  ["Music player", "color", 120, 120, 11, "240×240", "color"],
  ["Radio", "color", 120, 120, 20, "240×240", "color"],
  ["Thermostat", "four", 250, 122, 2, "250×122", "four-color e-paper"],
  ["Boarding pass", "epaper", 296, 128, 18, "296×128", "e-paper"],
  ["Health", "color", 120, 120, 16, "240×240", "color"],
  ["Cockpit", "color", 120, 120, 15, "240×240", "color"],
  ["Household money", "light", 160, 120, 17, "320×240", "color"],
  ["Boat track", "light", 120, 120, 21, "240×240", "color"],
  ["Radar", "amber", 160, 120, 3, "320×240", "color"],
  ["Running watch", "color", 120, 120, 13, "240×240", "color"],
  ["Home server", "light", 160, 120, 12, "320×240", "color"],
  ["Wi-Fi setup", "color", 120, 120, 22, "240×240", "color"],
  ["Battery box", "oled", 128, 64, 0, "128×64", "OLED"],
  ["Beat maker", "light", 160, 120, 5, "320×240", "color"],
  ["Four languages", "color", 160, 120, 6, "320×240", "color"],
  ["Right to left", "color", 160, 120, 99, "320×240", "color"],
  ["Picture frame", "six", 240, 160, 19, "240×160", "six-color e-paper"],
  ["Every icon", "epaper", 296, 128, 7, "296×128", "e-paper"],
  ["Pocket synth", "oled", 128, 64, 1, "128×64", "OLED"],
  ["Solar meter", "color", 120, 120, 0, "240×240", "color"],
];

export const CARDS = ["Big number", "Battery and meters", "Channel two", "Channel volume", "Metronome", "Menu", "Stereo mode", "Main output", "Low cut", "Track EQ", "Compressor", "Track gain", "Track pan", "Solo", "Track levels", "Knob hints", "Return", "Chorus", "Reverb", "Trim a clip", "Tape deck", "Filter", "Coffee timer", "Plant is fine", "Plant needs water", "Tuner", "Focus timer", "Interval camera", "3D printer", "Fan speed", "Desk lamp", "Moon phase", "Dice", "Wi-Fi code", "Next bus", "Bike speed", "Cat feeder", "Heating plan", "Battery cells", "Charger"];

export const PANELS = [
  ["Beat machine", "Four tracks, two dials and a fader. Click the steps.", "color", (w) => (w < 280 ? 170 : 210), 5],
  ["Flight deck", "Speed, attitude, altitude and heading, for a simulator or a drone.", "color", (w) => (w < 280 ? 200 : 220), 15],
  ["Keyboard", "Keys, drum pads and a loop range.", "color", (w) => (w < 280 ? 170 : 200), 14],
  ["Health", "Pulse, sleep, steps and a reminder.", "light", (w) => (w < 280 ? 220 : 190), 16],
  ["Off grid", "Solar, battery and what is drawing power.", "color", (w) => (w < 280 ? 200 : 260), 9],
  ["Weather station", "Six-color e-paper redraws the whole sheet each time, so it updates rarely. Real panels take much longer than this one.", "six", 240, 10],
];

export const samples = {
  "C and Arduino": `hp_begin(&ui, millis());
hp_auto(&ui, 3, 60, 24);

hp_meter(&ui, "BATTERY", battery, 0, 100, NULL);
if (hp_fader(&ui, "TARGET", &target, 10, 30, NULL) == HP_COMMITTED)
  save(target);
hp_switch(&ui, "FAN", &fan, NULL);

hp_done(&ui);
hp_end(&ui);`,
  "Rust": `ui.frame(now, |f| {
    f.auto(3, 60, 24, |f| {
        f.meter(c"BATTERY", battery, 0, 100, Opt::default());
        if f.fader(c"TARGET", &mut target, 10, 30, Opt::default()).committed() {
            save(target);
        }
        f.switch(c"FAN", &mut fan, Opt::default());
    });
})?;`,
  "MicroPython": `ui.begin(ticks_ms())
with ui.auto(3, 60, 24):
    ui.meter("BATTERY", battery, 0, 100)
    target = ui.fader("TARGET", target, 10, 30)
    if ui.event == halfpane.COMMITTED:
        save(target)
    fan = ui.switch("FAN", fan)
ui.end()`,
  "Go and TinyGo": `ui.Begin(now)
ui.Auto(3, 60, 24)

ui.Meter("BATTERY", battery, 0, 100, nil)
if ui.Fader("TARGET", &target, 10, 30, nil) == halfpane.Committed {
    save(target)
}
ui.Switch("FAN", &fan, nil)

ui.Done()
ui.End()`,
};

export const SIZES = [[32, 8, "Value"], [48, 16, "and bar"], [72, 24, "and label"], [96, 32, "and scale"], [140, 72, "and more room"]];

export const ALBUM = [["Color", "color", 120, 90, 2], ["Black and white e-paper", "epaper", 240, 180, 1], ["Four-color e-paper", "four", 240, 180, 1], ["Six-color e-paper", "six", 240, 180, 1], ["OLED", "oled", 128, 64, 1]];

export const VIEWS = { mixed: "Mixed", color: "Dark", light: "Light", amber: "Amber", oled: "OLED", epaper: "E-paper", four: "4-color", six: "6-color" };

export const MARKS = {
  C: `
.....######.....
...##......##...
.##..........##.
#.....####.....#
#...########...#
#...##....##...#
#..###.........#
#..##..........#
#..##..........#
#..###.........#
#...##....##...#
#...########...#
#.....####.....#
.##..........##.
...##......##...
.....######.....`,
  Arduino: `
................
................
................
..###......###..
.#####....#####.
##...##..##...##
#.....####..#..#
#.###..##..###.#
#.....####..#..#
##...##..##...##
.#####....#####.
..###......###..
................
................
................
................`,
  Rust: `
......#..#......
..#.########.#..
...##########...
.####......####.
..##........##..
###..#####...###
.##..#...##..##.
###..#...##..###
###..#####...###
.##..#..##...##.
###..#...##..###
..##........##..
.####......####.
...##########...
..#.########.#..
......#..#......`,
  MicroPython: `
...#..#..#..#...
...#..#..#..#...
..############..
###..........###
..#..######..#..
..#.##....#..#..
###.#.##.....###
..#.#........#..
..#..#####...#..
###.......#..###
..#.......#..#..
..#..#####...#..
###..........###
..############..
...#..#..#..#...
...#..#..#..#...`,
  Go: `
................
................
................
.....####..####.
....##....##..##
.##.##....##..##
....##.##.##..##
###.##..#.##..##
....##..#.##..##
.##.##..#.##..##
....##..#.##..##
.....####..####.
................
................
................
................`,
  TinyGo: `
...#..#..#..#...
...#..#..#..#...
..############..
###..........###
..#...####...#..
..#..##..##..#..
###..##......###
..#..##.###..#..
..#..##..##..#..
###..##..##..###
..#...####...#..
..#..........#..
###..........###
..############..
...#..#..#..#...
...#..#..#..#...`,
};
export const MARKED = { "C and Arduino": ["C", "Arduino"], Rust: ["Rust"], MicroPython: ["MicroPython"], "Go and TinyGo": ["Go", "TinyGo"] };
export const BOARDS = {
  Espressif: `
........................
.....##############.....
....#..............#....
....#.####..####.#.#....
....#.#..#..#..#.#.#....
....#.#..#..#..#.#.#....
....#.#..####..###.#....
....#..............#....
....#..............#....
..###.############.###..
....#.############.#....
..###.##........##.###..
....#.############.#....
..###.##.....#####.###..
....#.############.#....
..###.############.###..
....#.############.#....
..###.############.###..
....#.############.#....
..###.############.###..
....#..............#....
....#..............#....
.....##############.....
........................`,
  Arduino: `
........................
........................
........................
........................
....##################..
...#..................#.
.#####..#.#.#.#.#.#.#.#.
.#...#................#.
.#...#................#.
.#...#................#.
.#####....########....#.
...#......########....#.
...#......########....#.
...#......########....#.
.####.................#.
.####.................#.
.####.................#.
.####...#.#.#.#.#.#.#.#.
...#..................#.
....##################..
........................
........................
........................
........................`,
  "Raspberry Pi": `
.........######.........
.......###....###.......
......#..#....#..#......
......##.######.##......
......#..........#......
......##........##......
......#..........#......
......##........##......
......#..........#......
......##.######.##......
......#..#....#..#......
......##.#.##.#.##......
......#..#.##.#..#......
......##.#....#.##......
......#..######..#......
......##........##......
......#..........#......
......##........##......
......#...####...#......
......##........##......
......#..........#......
......##........##......
.......##########.......
........................`,
  Adafruit: `
........................
........................
........................
..####################..
.#....................#.
.#.##################.#.
.#.#................#.#.
.#.#................#.#.
.#.#.##.##...##.....#.#.
.#.#.##.##...##..#..#.#.
.#.#.##.##...##..#..#.#.
.#.#.##.##...##.###.#.#.
.#.#.##.##.#.##..#..#.#.
.#.#................#.#.
.#.#................#.#.
.#.##################.#.
.#....................#.
.#....................#.
.#.###..###..###..###.#.
.#....................#.
..####################..
........................
........................
........................`,
  M5Stack: `
........................
........................
...##################...
..#..................#..
..#.################.#..
..#.#..............#.#..
..#.#..............#.#..
..#.#........##....#.#..
..#.#........##....#.#..
..#.#.....##.##....#.#..
..#.#.....##.##.##.#.#..
..#.#.....##.##.##.#.#..
..#.#..##.##.##.##.#.#..
..#.#..##.##.##.##.#.#..
..#.#..##.##.##.##.#.#..
..#.#..............#.#..
..#.################.#..
..#..................#..
..#..................#..
..#...##...##...##...#..
..#..................#..
...##################...
........................
........................`,
  "Seeed Studio": `
........................
.........######.........
.........#....#.........
......####....####......
.....#...#....#...#.....
.....#...######...#.....
...###............###...
.....#............#.....
...###..########..###...
.....#..#......#..#.....
...###..########..###...
.....#..########..#.....
...###..########..###...
.....#..########..#.....
...###..########..###...
.....#............#.....
...###............###...
.....#..##....##..#.....
...###..##....##..###...
.....#............#.....
......############......
........................
........................
........................`,
  Waveshare: `
........................
........................
..####################..
.#....................#.
.#.##################.#.
.#.#................#.#.
.#.#................#.#.
.#.#................#.#.
.#.#........##......#.#.
.#.#....##..####....#.#.
.#.#....########..###.#.
.#.#..###############.#.
.#.##################.#.
.#.##################.#.
.#.##################.#.
.#....................#.
..####################..
.........######.........
.........#.#.##.........
.........#.#.##.........
.........#.#.##.........
........########........
........########........
........................`,
};
export const MAKERS = [["Espressif", "ESP32"], ["Arduino", "Mega"], ["Raspberry Pi", "Pico"], ["Adafruit", "MagTag"], ["M5Stack", "Core"], ["Seeed Studio", "XIAO"], ["Waveshare", "E-paper panels"]];
