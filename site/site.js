const calm = matchMedia("(prefers-reduced-motion: reduce)");
const screens = [];
const say = document.querySelector("#say");
let speaker = null;
const time = () => performance.now() >>> 0;
const rgba = ([r, g, b]) => (255 << 24) | (b << 16) | (g << 8) | r;

const { instance } = await WebAssembly.instantiateStreaming(fetch("bistable.wasm"), {
  env: {
    flush: (id, ...rest) => screens[id].flush(...rest),
    refresh: (id, ...rest) => screens[id].refresh(...rest),
    busy: (id) => (screens[id].drive ? 1 : 0),
  },
});
const ui = instance.exports;

const theme = (n) =>
  Array.from(new Uint16Array(ui.memory.buffer, ui.theme(n), 8), (c) => [(c >> 11) * 8.226, ((c >> 5) & 63) * 4.048, (c & 31) * 8.226].map(Math.round));
const PAPER = [226, 228, 224];
const mono = [PAPER, [30, 32, 34]];
const epaper = { bits: 1, format: 0, flags: 7, live: 3000, colors: mono, partial: 320, full: 900 };
const KINDS = {
  color: { name: "Dark", fine: true, look: 0, colors: theme(0), chips: [4, 5, 6, 7] },
  light: { name: "Light", fine: true, look: 1, colors: theme(1), chips: [4, 5, 6, 7] },
  amber: { name: "Amber", fine: true, look: 2, colors: theme(2), chips: [4, 6] },
  oled: { name: "OLED", bits: 1, format: 1, flags: 0, live: 0, colors: [[4, 6, 9], [206, 234, 255]], chips: [1] },
  lcd: { bits: 1, format: 1, flags: 0, live: 0, colors: [[214, 219, 212], [24, 26, 30]] },
  epaper: { name: "E-paper", ...epaper, chips: [0, 1] },
  four: { name: "4-color", bits: 2, format: 6, flags: 10, live: 15000, full: 1500, colors: [[34, 34, 36], PAPER, [222, 178, 44], [184, 48, 42]], chips: [0, 1, 2, 3] },
  six: {
    name: "6-color", bits: 4, format: 7, flags: 10, live: 20000, full: 1800, chips: [0, 1, 2, 3, 5, 6],
    colors: [[34, 34, 36], PAPER, [218, 186, 52], [172, 46, 44], PAPER, [48, 84, 160], [52, 122, 84]],
  },
};
const owner = (then) => (entries) => entries.forEach((e) => then(e.target.screen, e.isIntersecting));
const near = new IntersectionObserver(owner((s, here) => {
  s.near = here;
  if (here) s.build();
}), { rootMargin: "100% 0px" });
const seeing = new IntersectionObserver(owner((s, here) => (s.visible = here)), { rootMargin: "60px" });

class Screen {
  constructor(canvas, kind, scene, size, { follow = true, zoom = 0 } = {}) {
    this.id = screens.push(this) - 1;
    this.canvas = canvas;
    this.pen = canvas.getContext("2d");
    this.scene = scene;
    this.size = size;
    this.zoomed = zoom;
    this.follow = follow;
    this.home = kind;
    this.partials = this.fulls = 0;
    this.sent = 1;
    this.near = this.visible = this.opened = false;
    this.kind = kind;
    canvas.screen = this;
    near.observe(canvas);
    seeing.observe(canvas);
  }

  place(kind, [w, h, css]) {
    const look = KINDS[kind];
    const ratio = devicePixelRatio;
    const zoom = look.fine ? this.zoomed || Math.max(2, Math.min(4, Math.round(css * ratio))) : 1;
    const dot = look.fine ? css : Math.max(1, Math.floor(css * ratio)) / ratio;
    const key = [kind, w, h, zoom].join();
    this.kind = kind;
    this.look = look;
    this.dots = [w, h];
    const tall = look.format === 1 ? h & ~7 : h;
    this.canvas.style.width = `${w * dot}px`;
    this.canvas.style.height = `${tall * dot}px`;
    if (key === this.key) return;
    this.key = key;
    this.zoom = zoom;
    this.waiting = true;
    this.canvas.classList.toggle("fine", !!look.fine);
    const back = look.colors[look.format > 5 ? 1 : 0];
    this.canvas.parentElement.style.setProperty("--screen", `rgb(${back.join(" ")})`);
    if (this.near) this.build();
  }

  build() {
    if (!this.waiting) return;
    const { look, zoom } = this, [w, h] = this.dots, tall = look.format === 1 ? h & ~7 : h;
    this.waiting = false;
    this.w = this.canvas.width = w * zoom;
    this.h = this.canvas.height = tall * zoom;
    this.drive = null;
    this.stale = false;
    if (!look.fine) {
      this.next = new Uint8Array(w * tall);
      this.shown = new Uint8Array(w * tall);
      this.ghost = new Int8Array(w * tall);
      this.image = this.pen.createImageData(w, tall);
      this.pixels = new Uint32Array(this.image.data.buffer);
      this.solid = Uint32Array.from(look.colors, rgba);
      if (look.format > 5) this.shown.fill(1);
    }
    ui.open(this.id, this.w, this.h, look.fine ? 4 : look.format, look.flags || 0, zoom, look.live || 0, this.opened ? 1 : 0, look.look || 0);
    this.opened = true;
    this.fresh = true;
    this.due = this.stepped = 0;
    if (look.fine) this.draw(performance.now());
    else this.paint();
  }

  flush(x, y, w, h, at, len, plane) {
    if (plane) return;
    if (this.look.fine) {
      const colors = new Uint8ClampedArray(ui.memory.buffer, ui.expand(at, w * h), w * h * 4);
      this.pen.putImageData(new ImageData(colors, w, h), x, y);
      return;
    }
    const px = new Uint8Array(ui.memory.buffer, at, len);
    const { bits, format, flags } = this.look;
    const row = format === 1 ? w : Math.ceil((w * bits) / 8);
    const flip = flags & 1;
    const most = (1 << bits) - 1;
    for (let j = 0; j < h; j++) {
      let to = (y + j) * this.w + x;
      for (let i = 0; i < w; i++, to++) {
        if (format === 1) this.next[to] = (px[(j >> 3) * row + i] >> (j & 7)) & 1;
        else {
          const bit = i * bits;
          this.next[to] = ((px[j * row + (bit >> 3)] >> (8 - bits - (bit & 7))) & most) ^ flip;
        }
      }
    }
    if (!(flags & 2)) {
      this.shown.set(this.next);
      this.stale = true;
    }
  }

  refresh(x, y, w, h, mode) {
    if (this.fresh) {
      this.fresh = false;
      this.shown.set(this.next);
      this.stale = true;
      return;
    }
    this.sent = (w * h) / (this.w * this.h);
    if (mode) this.fulls++;
    else this.partials++;
    this.drive = { x, y, w, h, full: mode === 1, from: this.shown.slice(), start: performance.now() };
  }

  animate(now) {
    const d = this.drive;
    const t = (now - d.start) / (d.full ? this.look.full : this.look.partial);
    if (t < 1) return this.paint(d, t);
    for (let y = d.y; y < d.y + d.h; y++)
      for (let i = y * this.w + d.x, end = i + d.w; i < end; i++) {
        this.ghost[i] = d.full || d.from[i] === this.next[i] ? (d.full ? 0 : this.ghost[i]) : d.from[i] ? 1 : -1;
        this.shown[i] = this.next[i];
      }
    this.drive = null;
    this.due = 0;
    this.paint();
  }

  blend(a, b, t) {
    const p = this.look.colors[a], q = this.look.colors[b];
    return rgba(p.map((v, k) => Math.round(v + (q[k] - v) * t)));
  }

  paint(d, t) {
    const { shown, ghost, pixels: dots, solid, look } = this;
    const paper = look.flags & 2;
    if (!paper) for (let i = 0; i < shown.length; i++) dots[i] = solid[shown[i]];
    else {
      const faint = [this.blend(0, 1, look.bits === 1 ? 0.09 : 0), this.blend(1, 0, look.bits === 1 ? 0.12 : 0)];
      for (let i = 0; i < shown.length; i++) dots[i] = ghost[i] ? faint[shown[i]] : solid[shown[i]];
    }
    if (d) {
      const mixes = new Map();
      const beat = Math.floor(t * (look.bits === 1 ? 4 : 8));
      const flash = d.full && !calm.matches && t < 0.75;
      for (let y = d.y; y < d.y + d.h; y++)
        for (let i = y * this.w + d.x, end = i + d.w; i < end; i++) {
          const a = d.from[i], b = this.next[i], key = a * 16 + b;
          let color = mixes.get(key);
          if (color === undefined) {
            if (!flash) color = this.blend(a, b, calm.matches ? 1 : d.full ? (t - 0.75) * 4 : t);
            else if (look.bits === 1) color = solid[beat === 0 ? a ^ 1 : beat === 1 ? 1 : 0];
            else color = solid[beat % 2 ? b : beat < 4 ? (b === 1 ? 0 : 1) : beat === 4 ? 2 : 3];
            mixes.set(key, color);
          }
          if (d.full || a !== b) dots[i] = color;
        }
    }
    this.pen.putImageData(this.image, 0, 0);
  }

  poke() {
    this.due = 0;
    this.asked = true;
  }

  speak() {
    this.asked = false;
    if (document.activeElement !== this.canvas) return;
    const at = ui.said(this.id), bytes = new Uint8Array(ui.memory.buffer, at, 96);
    const text = new TextDecoder().decode(bytes.subarray(0, bytes.indexOf(0)));
    if (!text || (text === say.textContent && this === speaker)) return;
    speaker = this;
    say.lang = this.canvas.lang;
    say.textContent = text;
  }

  draw(now) {
    this.result = ui.frame(this.id, this.scene, now >>> 0);
    if (this.asked) this.speak();
    if (this.stale) {
      this.stale = false;
      this.paint();
    }
    const wake = ui.wake(this.id) >>> 0;
    this.due = this.drive ? now + 60 : wake === 0xffffffff ? now + 1000 : now + Math.max(wake, 16);
  }

  tick(now) {
    if (!this.visible || this.waiting) return;
    if (this.drive) this.animate(now);
    if (!calm.matches && now - this.stepped > (this.look.flags & 2 ? 1000 : 125)) {
      this.stepped = now;
      ui.step(this.id);
      if (!this.drive) this.due = 0;
    }
    if (now >= this.due) this.draw(now);
  }
}

function arrange(list, mode) {
  const sizes = list.map((s) => s.size());
  list.forEach((s, i) => s.place(mode === undefined ? s.kind : mode || s.home, sizes[i]));
}

function touchable(screen) {
  const { canvas } = screen;
  canvas.setAttribute("aria-describedby", "keys");
  canvas.addEventListener("focus", () => screen.poke());
  const send = (e, down) => {
    const box = canvas.getBoundingClientRect();
    ui.touch(screen.id, Math.floor(((e.clientX - box.left) / box.width) * screen.w), Math.floor(((e.clientY - box.top) / box.height) * screen.h), down ? 1 : 0);
    screen.poke();
  };
  canvas.addEventListener("pointerdown", (e) => {
    canvas.setPointerCapture(e.pointerId);
    send(e, true);
  });
  canvas.addEventListener("pointermove", (e) => canvas.hasPointerCapture(e.pointerId) && send(e, true));
  canvas.addEventListener("pointerup", (e) => send(e, false));
  canvas.addEventListener("pointercancel", (e) => send(e, false));
  const keys = { ArrowRight: 0, ArrowDown: 0, ArrowLeft: 1, ArrowUp: 1, Enter: 2, " ": 2, Escape: 3 };
  const typed = { Backspace: 8, Enter: 13 };
  canvas.addEventListener("keydown", (e) => {
    if (e.ctrlKey || e.metaKey || e.altKey) return;
    const character = typed[e.key] || (e.key.length === 1 && e.key.charCodeAt(0));
    if (character && character < 127 && ui.typing(screen.id)) {
      e.preventDefault();
      ui.type(screen.id, character);
      screen.poke();
      return;
    }
    if (!(e.key in keys)) return;
    e.preventDefault();
    ui.key(screen.id, keys[e.key]);
    screen.poke();
  });
  return screen;
}

const make = (html) => {
  const box = document.createElement("template");
  box.innerHTML = html.trim();
  return box.content.firstElementChild;
};
const room = (el) => {
  const style = getComputedStyle(el);
  return el.clientWidth - parseFloat(style.paddingLeft) - parseFloat(style.paddingRight);
};
const BEZEL = 28;
const DOT = () => (innerWidth > 1900 ? 2.5 : 2);
const fill = (el, most, tall) => () => {
  const css = DOT(), w = Math.max(64, Math.min(most, Math.floor((room(el) - BEZEL) / css / 2) * 2));
  return [w, typeof tall === "function" ? tall(w) : tall, css];
};

const heroStage = document.querySelector("#hero-stage");
const heroTall = (w) => (w < 280 ? 236 : Math.round(Math.max(224, Math.min(272, (innerHeight - 200) / DOT())) / 8) * 8);
const heroMost = fill(heroStage, 720, heroTall);
let sized = null;
const hero = touchable(new Screen(document.querySelector("#hero"), "color", 8, () => {
  const [w, h, css] = heroMost();
  return sized ? [Math.min(w, sized[0]), sized[1], css] : [w, h, css];
}));
const resize = (w, h) => {
  sized = [Math.max(64, Math.round(w / 8) * 8), Math.max(32, Math.min(400, Math.round(h / 8) * 8))];
  arrange([hero]);
};
const grip = document.querySelector("#grip");
let grab;
grip.addEventListener("pointerdown", (e) => {
  grip.setPointerCapture(e.pointerId);
  grab = { x: e.clientX, y: e.clientY, w: hero.dots[0], h: hero.dots[1] };
});
grip.addEventListener("pointermove", (e) => {
  if (!grab || !grip.hasPointerCapture(e.pointerId)) return;
  resize(grab.w + (e.clientX - grab.x) / DOT(), grab.h + (e.clientY - grab.y) / DOT());
});
grip.addEventListener("lostpointercapture", () => (grab = null));
grip.addEventListener("keydown", (e) => {
  const by = { ArrowRight: [8, 0], ArrowLeft: [-8, 0], ArrowDown: [0, 8], ArrowUp: [0, -8] }[e.key];
  if (!by) return;
  e.preventDefault();
  resize(hero.dots[0] + by[0], hero.dots[1] + by[1]);
});

const paperStage = document.querySelector("#paper .stage");
const paper = touchable(new Screen(document.querySelector("#epaper"), "epaper", 2, () => [296, 128, Math.min((room(paperStage) - BEZEL) / 296, 2.5)], { follow: false }));
const one = document.querySelector("#one");
const press = (down) => {
  ui.button(paper.id, down ? 1 : 0, time());
  paper.poke();
};
one.addEventListener("pointerdown", (e) => {
  one.setPointerCapture(e.pointerId);
  press(true);
});
one.addEventListener("pointerup", () => press(false));
one.addEventListener("pointercancel", () => press(false));
one.addEventListener("keydown", (e) => (e.key === " " || e.key === "Enter") && !e.repeat && (e.preventDefault(), press(true)));
one.addEventListener("keyup", (e) => (e.key === " " || e.key === "Enter") && press(false));
one.addEventListener("contextmenu", (e) => e.preventDefault());

const ladder = document.querySelector("#ladder");
for (const [w, h, note] of [[32, 8, "Value"], [48, 16, "and bar"], [72, 24, "and label"], [96, 32, "and scale"], [140, 72, "and more room"]]) {
  const figure = make(`<figure><div class="device"><canvas aria-label="Battery meter, ${w} by ${h} dots" role="img"></canvas></div><figcaption>${w}×${h}<br>${note}</figcaption></figure>`);
  ladder.append(figure);
  new Screen(figure.querySelector("canvas"), "color", 101, () => [w, h, 2]);
}

const shots = document.querySelector("#shots");
const album = [["Color", "color", 120, 90, 2], ["Black and white e-paper", "epaper", 240, 180, 1], ["Four-color e-paper", "four", 240, 180, 1], ["Six-color e-paper", "six", 240, 180, 1], ["OLED", "oled", 128, 64, 1]].map(([name, kind, w, h, per]) => {
  const figure = make(`<figure><div class="device"><canvas role="img" aria-label="A lake at sunset on this screen: ${name}"></canvas></div><figcaption>${name}, ${w * per}×${h * per}</figcaption></figure>`);
  shots.append(figure);
  return new Screen(figure.querySelector("canvas"), kind, 135, () => [w, h, Math.min((room(figure) - BEZEL) / w, 360 / h)], { follow: false, zoom: 2 });
});
document.querySelector("#pick").addEventListener("change", async (e) => {
  const file = e.target.files[0];
  if (!file) return;
  const [w, h] = [240, 180];
  const note = document.querySelector("#pictures .note");
  let picture;
  try {
    picture = await createImageBitmap(file);
  } catch {
    note.textContent = "That file could not be read as a picture.";
    return;
  }
  note.textContent = "It stays in your browser.";
  const canvas = document.createElement("canvas");
  canvas.width = w;
  canvas.height = h;
  const pen = canvas.getContext("2d");
  const by = Math.max(w / picture.width, h / picture.height);
  pen.imageSmoothingQuality = "high";
  pen.fillStyle = "white";
  pen.fillRect(0, 0, w, h);
  pen.drawImage(picture, (w - picture.width * by) / 2, (h - picture.height * by) / 2, picture.width * by, picture.height * by);
  picture.close();
  const from = pen.getImageData(0, 0, w, h).data;
  const to = new Uint8Array(ui.memory.buffer, ui.photo(), w * h * 2);
  for (let i = 0, j = 0; j < to.length; i += 4, j += 2) {
    to[j] = (from[i] & 248) | (from[i + 1] >> 5);
    to[j + 1] = ((from[i + 1] << 3) & 224) | (from[i + 2] >> 3);
  }
  for (const s of screens) {
    s.poke();
    if (album.includes(s)) s.canvas.setAttribute("aria-label", "Your picture");
  }
});

const CATALOG = {
  Numbers: [
    ["Value", 100, "A number as large as fits, with its history when there is room.", 'bi_value(&ui, "TEMP", 215, &celsius);'],
    ["Meter", 101, "A number and a bar. It can mark a peak.", 'bi_meter(&ui, "BATTERY", 72, 0, 100, &percent);'],
    ["Gauge", 119, "A number inside a dial.", 'bi_gauge(&ui, "CPU", 72, 0, 100, &percent);', 88],
    ["Needle", 143, "A needle meter, for anything that swings.", 'bi_vu(&ui, "GAIN", level, 0, 100, NULL);', 88],
    ["Scale", 102, "A number on a ruler that slides past it.", 'bi_scale(&ui, "TUNING", 72, 0, 100, NULL);'],
    ["Change", 122, "A number and how far it moved.", 'bi_change(&ui, "LOAD", 72, 60, NULL);', 40],
    ["Count", 123, "How many out of a total.", 'bi_count(&ui, "STEPS", 7240, 9000, NULL);', 40],
    ["Time", 121, "A clock, a timer or a countdown, from seconds.", 'bi_time(&ui, "ELAPSED", 3683, NULL);', 40],
  ],
  Graphs: [
    ["Spark", 103, "Past values as a graph.", 'bi_spark(&ui, "LOAD", history, 48, NULL);'],
    ["Bars", 120, "Values side by side, such as a spectrum or a week.", 'bi_bars(&ui, "BANDS", bands, 16, 0, 100, NULL);'],
    ["Levels", 141, "Upright meters side by side, with one of them marked.", 'bi_levels(&ui, "TRACKS", names, levels, 6, 0, 100, 2, NULL);', 88],
    ["Curve", 142, "A filter, a heating plan or anything else with a fixed range.", 'bi_curve(&ui, "EQ", curve, 24, -30, 30, NULL);', 88],
    ["Wave", 144, "A recording, with the part you keep drawn solid.", 'bi_wave(&ui, "TRIM", clip, 60, 14, 46, NULL);', 88],
    ["Scope", 105, "Marks on a round plot, with a sweep if you want one.", 'bi_scope(&ui, "RADAR", blips, 4, sweep, NULL);', 88],
    ["Waterfall", 136, "Readings over time as shades, newest at the top.", 'bi_waterfall(&ui, "120 MHZ", band, 48, 24, newest, NULL);', 88],
    ["Trail", 137, "Where something has been. Older parts fade.", 'bi_trail(&ui, "TRACK", path, 40, NULL);', 88],
    ["Callout", 138, "A small box that points at something on another widget.", "bi_callout(&ui, x, y, names, values, 2, NULL);", 88],
    ["Timeline", 106, "Events in lanes, and a line for now.", "bi_timeline(&ui, lanes, 3, events, 14, 0, 15, now, NULL);"],
    ["Keys", 127, "Piano keys, with the ones held down lit.", 'bi_keys(&ui, "CHORD", 0, 24, notes, NULL);'],
  ],
  Flight: [
    ["Horizon", 132, "Pitch and roll, for anything that tilts.", "bi_horizon(&ui, NULL, pitch, roll, NULL);", 88],
    ["Tape", 133, "Numbers that slide past a marker. It turns on its side when it is wider than it is tall.", 'bi_tape(&ui, "ALTITUDE", feet, 0, 20000, &hundreds);', 48],
    ["Compass", 134, "A card that turns, with a marker for where you want to go.", 'bi_compass(&ui, "HEADING", heading, 90, NULL);', 88],
  ],
  "Text and pictures": [
    ["Title", 108, "One line, as large as fits.", 'bi_title(&ui, "KITCHEN", NULL);', 40],
    ["Plate", 140, "What you are editing, in a solid block.", 'bi_plate(&ui, "TRACK", "4", "DRUMS", NULL);'],
    ["Label", 107, "Text that wraps, including Chinese, Japanese and Korean.", "bi_label(&ui, text, NULL);", 40],
    ["Status", 110, "A title with badges. The least important badge goes first when space runs out.", 'bi_status(&ui, "KITCHEN", badges, 3, NULL);', 24],
    ["Notice", 126, "A message with an icon.", "bi_notice(&ui, BI_ICON_ALERT, text, NULL);", 48],
    ["Table", 124, "Names and their values.", "bi_table(&ui, names, values, 4, NULL);", 56],
    ["Log", 125, "The last lines that fit, newest at the bottom.", "bi_log(&ui, lines, 4, NULL);", 48],
    ["Icon", 109, "One of 64 icons, or your own. Icons also work inside text.", 'bi_icon(&ui, BI_ICON_RAIN, "RAIN", NULL);'],
    ["Drawing", 146, "One of 14 built-in drawings, or your own. Most of them move.", 'bi_art(&ui, "120 BPM", &bi_art_metronome, frame, NULL);', 88],
    ["Certification marks", 150, "CE, FCC, UKCA, KC, CCC and the crossed-out bin, for a settings page. Only show the ones your product has earned.", "bi_art(&ui, NULL, &bi_cert_ce, 0, NULL);", 88],
    ["QR code", 147, "Wi-Fi details or a link, made on the device.", 'bi_qr(&ui, NULL, "WIFI:T:WPA;S:Bench;P:tea+solder;;", NULL);', 88],
    ["Knob hints", 145, "What the real knobs beside the screen do on this page.", "bi_hints(&ui, names, values, 3, NULL);", 88],
    ["Image", 131, "A picture, scaled and dithered for the screen.", "bi_image(&ui, NULL, &photo, NULL);", 88],
    ["Lamp", 104, "On or off.", 'bi_lamp(&ui, "INVERTER", running, NULL);', 40],
  ],
  Controls: [
    ["Fader", 115, "Slide it, turn it or step it.", 'bi_fader(&ui, "MIX", &mix, 0, 100, NULL);'],
    ["Knob", 116, "The same idea, round.", 'bi_knob(&ui, "CUTOFF", &cutoff, 0, 127, NULL);'],
    ["Balance", 148, "A value with a middle, such as pan.", 'bi_balance(&ui, "PAN", "L", "R", &pan, -50, 50, NULL);'],
    ["Ruler", 149, "A tall ruler with a tag that carries the number.", 'bi_ruler(&ui, "SEND", &send, 0, 100, NULL);', 88],
    ["Stepper", 117, "A number with minus and plus.", 'bi_stepper(&ui, "TEMPO", &bpm, 40, 240, NULL);', 40],
    ["Range", 130, "Two ends that cannot cross.", 'bi_range(&ui, "LOOP", &from, &to, 0, 100, NULL);', 40],
    ["XY pad", 118, "Two values at once.", 'bi_xy(&ui, "AIM", &x, &y, 0, 100, NULL);', 88],
    ["Pads", 129, "Buttons in a grid. Tells you which one was hit.", 'int hit = bi_pads(&ui, "HITS", names, 8, 4, NULL);', 88],
    ["List", 128, "A list that scrolls when it is longer than its space.", 'bi_list(&ui, "SONGS", names, 8, &song, NULL);', 88],
    ["Select", 114, "One of a few names.", 'bi_select(&ui, "WAVE", waves, 4, &wave, NULL);', 40],
    ["Input", 139, "Text you can edit. Click it for a keyboard, or type on your own.", 'bi_input(&ui, "NAME", name, sizeof name, NULL);', 88],
    ["Steps", 113, "A row of up to 32 steps, for beats or schedules.", 'bi_steps(&ui, "KCK", &bits, 16, now, NULL);', 40],
    ["Switch", 112, "Turns something on or off.", 'bi_switch(&ui, "PUMP", &pump, NULL);', 40],
    ["Press", 111, "A button.", 'if (bi_press(&ui, "ADD ONE", NULL) == BI_COMMITTED)', 40],
  ],
};
const index = document.querySelector("#index");
const cards = document.querySelector("#cards");
const seen = new IntersectionObserver(
  (entries) => {
    for (const e of entries) if (e.isIntersecting) for (const a of index.querySelectorAll("a")) a.toggleAttribute("aria-current", a.hash === `#${e.target.id}`);
  },
  { rootMargin: "-20% 0px -65% 0px" },
);
for (const [group, items] of Object.entries(CATALOG)) {
  index.append(make(`<p>${group}</p>`));
  for (const [name, scene, about, call, h = 64] of items) {
    const id = `w-${name.toLowerCase().replace(" ", "-")}`;
    index.append(make(`<a href="#${id}">${name}</a>`));
    const live = group === "Controls";
    const card = make(`<article id="${id}"><div class="device"><canvas aria-label="${name}" ${live ? 'tabindex="0" role="application"' : 'role="img"'}></canvas></div><h3>${name}</h3><p>${about}</p><code></code></article>`);
    card.querySelector("code").textContent = call;
    cards.append(card);
    const screen = new Screen(card.querySelector("canvas"), "color", scene, fill(card, 240, h));
    if (live) touchable(screen);
    seen.observe(card);
  }
}

const RECIPES = [
  ["Weather clock", "color", 120, 120, 4, "240×240 color"],
  ["Music player", "color", 120, 120, 11, "240×240 color"],
  ["Radio", "color", 120, 120, 20, "240×240 color"],
  ["Thermostat", "four", 250, 122, 2, "250×122 four-color e-paper"],
  ["Boarding pass", "epaper", 296, 128, 18, "296×128 e-paper"],
  ["Health", "color", 120, 120, 16, "240×240 color"],
  ["Cockpit", "color", 120, 120, 15, "240×240 color"],
  ["Household money", "light", 160, 120, 17, "320×240 color"],
  ["Boat track", "light", 120, 120, 21, "240×240 color"],
  ["Radar", "amber", 160, 120, 3, "320×240 color"],
  ["Running watch", "color", 120, 120, 13, "240×240 color"],
  ["Home server", "light", 160, 120, 12, "320×240 color"],
  ["Wi-Fi setup", "color", 120, 120, 22, "240×240 color"],
  ["Battery box", "oled", 128, 64, 0, "128×64 OLED"],
  ["Beat maker", "light", 160, 120, 5, "320×240 color"],
  ["Four languages", "color", 160, 120, 6, "320×240 color"],
  ["Right to left", "color", 160, 120, 24, "Hebrew, 320×240 color"],
  ["Picture frame", "six", 240, 160, 19, "240×160 six-color e-paper"],
  ["Every icon", "epaper", 296, 128, 7, "296×128 e-paper"],
  ["Pocket synth", "oled", 128, 64, 1, "128×64 OLED"],
  ["Solar meter", "color", 120, 120, 0, "240×240 color"],
];
const recipes = document.querySelector("#recipe-list");
for (const [name, kind, w, h, scene, note] of RECIPES) {
  const figure = make(`<figure><div class="device"><canvas tabindex="0" role="application" aria-label="${name}"></canvas></div><figcaption><b>${name}</b><span>${note}</span></figcaption></figure>`);
  recipes.append(figure);
  if (scene === 24) figure.querySelector("canvas").lang = "he";
  touchable(new Screen(figure.querySelector("canvas"), kind, scene, () => [w, h, Math.min((room(figure) - BEZEL) / w, 340 / h)], { zoom: 2 }));
}

const CARDS = ["Big number", "Battery and meters", "Channel two", "Channel volume", "Metronome", "Menu", "Stereo mode", "Main output", "Low cut", "Track EQ", "Compressor", "Track gain", "Track pan", "Solo", "Track levels", "Knob hints", "Return", "Chorus", "Reverb", "Trim a clip", "Tape deck", "Filter", "Coffee timer", "Plant is fine", "Plant needs water", "Tuner", "Focus timer", "Interval camera", "3D printer", "Fan speed", "Desk lamp", "Moon phase", "Dice", "Wi-Fi code", "Next bus", "Bike speed", "Cat feeder", "Heating plan", "Battery cells", "Charger"];
const HANDS_ON = new Set([3, 5, 11, 12, 21, 39]);
const pocket = document.querySelector("#pocket-list");
CARDS.forEach((name, i) => {
  const live = HANDS_ON.has(i);
  const figure = make(`<figure title="${name}"><div class="device"><canvas aria-label="${name}" ${live ? 'tabindex="0" role="application"' : 'role="img"'}></canvas></div></figure>`);
  pocket.append(figure);
  const screen = new Screen(figure.querySelector("canvas"), "lcd", 200 + i, () => [48, 64, (room(figure) - 18) / 48]);
  if (live) touchable(screen);
});

const PANELS = [
  ["Beat machine", "Four tracks, two dials and a fader. Click the steps.", "color", (w) => (w < 280 ? 170 : 210), 5],
  ["Flight deck", "Speed, attitude, altitude and heading, for a simulator or a drone.", "color", (w) => (w < 280 ? 200 : 220), 15],
  ["Keyboard", "Keys, drum pads and a loop range.", "color", (w) => (w < 280 ? 170 : 200), 14],
  ["Health", "Pulse, sleep, steps and a reminder.", "light", (w) => (w < 280 ? 220 : 190), 16],
  ["Off grid", "Solar, battery and what is drawing power.", "color", (w) => (w < 280 ? 200 : 260), 9],
  ["Weather station", "Six-color e-paper redraws the whole sheet each time, so it updates rarely. Real panels take much longer than this one.", "six", 240, 10],
];
const panels = document.querySelector("#panel-list");
for (const [name, about, kind, h, scene] of PANELS) {
  const figure = make(`<figure class="panel"><figcaption><b>${name}</b><span>${about}</span></figcaption><div class="device"><canvas tabindex="0" role="application" aria-label="${name}"></canvas></div></figure>`);
  panels.append(figure);
  touchable(new Screen(figure.querySelector("canvas"), kind, scene, fill(panels, kind === "six" ? 400 : 720, h)));
}

const view = document.querySelector("#view");
const menu = document.querySelector("#menu");
for (const [value, name, chips] of [["", "Mixed", ["#82a4ff", "#ffa028", "#e2e4e0"]], ...Object.entries(KINDS).filter(([, v]) => v.name).map(([k, v]) => [k, v.name, v.chips.map((i) => `rgb(${v.colors[i].join(" ")})`)])]) {
  view.append(make(`<label><input type="radio" name="view" value="${value}"><i>${chips.map((c) => `<b style="background:${c}"></b>`).join("")}</i>${name}</label>`));
  menu.append(new Option(name, value));
}
function show(mode, save) {
  if (!KINDS[mode]?.name) mode = "";
  menu.value = mode;
  view.querySelector(`[value="${mode}"]`).checked = true;
  document.documentElement.dataset.view = mode;
  document.querySelector("meta[name=theme-color]").content = getComputedStyle(document.documentElement).backgroundColor;
  arrange(screens.filter((s) => s.follow), mode);
  if (!save) return;
  const url = new URL(location);
  if (mode) url.searchParams.set("view", mode);
  else url.searchParams.delete("view");
  history.replaceState(null, "", url);
}
view.addEventListener("change", (e) => show(e.target.value, true));
menu.addEventListener("change", () => show(menu.value, true));
arrange(screens);
show(new URL(location).searchParams.get("view") || "");

const samples = {
  "C and Arduino": `bi_begin(&ui, millis());
bi_auto(&ui, 3, 60, 24);

bi_meter(&ui, "BATTERY", battery, 0, 100, NULL);
if (bi_fader(&ui, "TARGET", &target, 10, 30, NULL) == BI_COMMITTED)
  save(target);
bi_switch(&ui, "FAN", &fan, NULL);

bi_done(&ui);
bi_end(&ui);`,
  Rust: `ui.frame(now, |f| {
    f.auto(3, 60, 24, |f| {
        f.meter(c"BATTERY", battery, 0, 100, Opt::default());
        if f.fader(c"TARGET", &mut target, 10, 30, Opt::default()).committed() {
            save(target);
        }
        f.switch(c"FAN", &mut fan, Opt::default());
    });
})?;`,
  MicroPython: `ui.begin(ticks_ms())
with ui.auto(3, 60, 24):
    ui.meter("BATTERY", battery, 0, 100)
    target = ui.fader("TARGET", target, 10, 30)
    if ui.event == bistable.COMMITTED:
        save(target)
    fan = ui.switch("FAN", fan)
ui.end()`,
  "Go and TinyGo": `ui.Begin(now)
ui.Auto(3, 60, 24)

ui.Meter("BATTERY", battery, 0, 100, nil)
if ui.Fader("TARGET", &target, 10, 30, nil) == bistable.Committed {
    save(target)
}
ui.Switch("FAN", &fan, nil)

ui.Done()
ui.End()`,
};
const tabs = document.querySelector("#tabs");
const sample = document.querySelector("#sample code");
const choose = (name, focus) => {
  sample.textContent = samples[name];
  for (const tab of tabs.children) {
    const on = tab.textContent === name;
    tab.setAttribute("aria-selected", on);
    tab.tabIndex = on ? 0 : -1;
    if (on && focus) tab.focus();
  }
};
for (const name of Object.keys(samples)) {
  const tab = document.createElement("button");
  tab.type = "button";
  tab.role = "tab";
  tab.textContent = name;
  tab.setAttribute("aria-controls", "sample");
  tab.addEventListener("click", () => choose(name));
  tabs.append(tab);
}
tabs.addEventListener("keydown", (e) => {
  const step = { ArrowRight: 1, ArrowLeft: -1 }[e.key];
  if (!step) return;
  const names = Object.keys(samples);
  const at = names.indexOf(document.activeElement.textContent);
  choose(names[(at + step + names.length) % names.length], true);
});
choose("C and Arduino");

const said = {};
const set = (id, text) => {
  if (said[id] === text) return;
  said[id] = text;
  document.getElementById(id).textContent = text;
};
const state = (s) => (s.drive ? (s.drive.full ? "Cleaning" : "Refreshing") : s.result === 2 ? "Waiting" : "Holding");

let resizing = 0;
addEventListener("resize", () => {
  cancelAnimationFrame(resizing);
  resizing = requestAnimationFrame(() => arrange(screens));
});

function loop(now) {
  for (const s of screens) s.tick(now);
  set("hero-size", `${hero.dots[0]}×${hero.dots[1]} dots`);
  set("now", state(paper));
  set("partial", String(paper.partials));
  set("full", String(paper.fulls));
  set("area", `${Math.round(paper.sent * 100)}%`);
  requestAnimationFrame(loop);
}
requestAnimationFrame(loop);
if (location.hash) document.getElementById(location.hash.slice(1))?.scrollIntoView({ behavior: "instant" });
