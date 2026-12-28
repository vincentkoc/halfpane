const calm = matchMedia("(prefers-reduced-motion: reduce)");
const screens = [];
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
  color: { name: "Color", bits: 8, format: 5, flags: 0, live: 0, colors: theme(0) },
  light: { name: "Light", bits: 8, format: 5, flags: 0, live: 0, colors: theme(1) },
  amber: { name: "Amber", bits: 8, format: 5, flags: 0, live: 0, colors: theme(2) },
  oled: { name: "OLED", bits: 1, format: 1, flags: 0, live: 0, colors: [[4, 6, 9], [206, 234, 255]] },
  epaper: { name: "E-paper", ...epaper },
  four: { name: "4-color", bits: 2, format: 6, flags: 10, live: 15000, full: 2400, colors: [[34, 34, 36], PAPER, [222, 178, 44], [184, 48, 42]] },
  six: {
    name: "6-color", bits: 4, format: 7, flags: 10, live: 20000, full: 3000,
    colors: [[34, 34, 36], PAPER, [218, 186, 52], [172, 46, 44], PAPER, [48, 84, 160], [52, 122, 84]],
  },
};

class Screen {
  constructor(canvas, kind, w, h, scene, scale, follow = true) {
    this.id = screens.push(this) - 1;
    this.canvas = canvas;
    this.pen = canvas.getContext("2d");
    this.scene = scene;
    this.scale = scale;
    this.follow = follow;
    this.home = kind;
    this.partials = this.fulls = 0;
    this.sent = 1;
    this.visible = false;
    this.setup(kind, w, h, false);
    new IntersectionObserver(([e]) => (this.visible = e.isIntersecting), { rootMargin: "60px" }).observe(canvas);
  }

  setup(kind, w, h, keep = true) {
    this.kind = kind;
    this.look = KINDS[kind];
    this.asked = [w, h];
    if (this.look.format === 1) h &= ~7;
    this.w = w;
    this.h = h;
    this.next = new Uint8Array(w * h);
    this.shown = new Uint8Array(w * h);
    this.ghost = new Int8Array(w * h);
    this.drive = null;
    this.canvas.width = w;
    this.canvas.height = h;
    this.image = this.pen.createImageData(w, h);
    this.dots = new Uint32Array(this.image.data.buffer);
    this.solid = Uint32Array.from(this.look.colors, rgba);
    const edge = this.look.format < 6 ? 0 : 1;
    this.canvas.style.boxShadow = `0 0 0 6px rgb(${this.look.colors[edge].join(" ")})`;
    this.fit();
    ui.open(this.id, w, h, this.look.format, this.look.flags, 1, this.look.live, keep ? 1 : 0);
    this.due = this.stepped = 0;
    if (this.look.format > 5) this.shown.fill(1);
    this.paint();
  }

  fit() {
    const dot = this.scale(this.w, this.h);
    this.canvas.style.width = `${this.w * dot}px`;
    this.canvas.style.height = `${this.h * dot}px`;
  }

  flush(x, y, w, h, at, len, plane) {
    if (plane) return;
    const px = new Uint8Array(ui.memory.buffer, at, len);
    const { bits, format, flags } = this.look;
    const row = format === 1 ? w : Math.ceil((w * bits) / 8);
    const flip = flags & 1;
    const most = (1 << bits) - 1;
    for (let j = 0; j < h; j++) {
      let to = (y + j) * this.w + x;
      for (let i = 0; i < w; i++, to++) {
        if (bits === 8) this.next[to] = px[j * row + i];
        else if (format === 1) this.next[to] = (px[(j >> 3) * row + i] >> (j & 7)) & 1;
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
    const { shown, ghost, dots, solid, look } = this;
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
  }

  tick(now) {
    if (!this.visible) return;
    if (this.drive) this.animate(now);
    if (!calm.matches && now - this.stepped > (this.look.flags & 2 ? 1000 : 125)) {
      this.stepped = now;
      ui.step(this.id);
      if (!this.drive) this.due = 0;
    }
    if (now < this.due) return;
    this.result = ui.frame(this.id, this.scene, now >>> 0);
    if (this.stale) {
      this.stale = false;
      this.paint();
    }
    const wake = ui.wake(this.id) >>> 0;
    this.due = this.drive ? now + 60 : wake === 0xffffffff ? now + 1000 : now + Math.max(wake, 16);
  }
}

function touchable(screen) {
  const { canvas } = screen;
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
  canvas.addEventListener("keydown", (e) => {
    if (!(e.key in keys)) return;
    e.preventDefault();
    ui.key(screen.id, keys[e.key]);
    screen.poke();
  });
  return screen;
}

const snap = (dot) => Math.max(1, Math.floor(dot * devicePixelRatio)) / devicePixelRatio;
const inside = (el) => {
  const style = getComputedStyle(el);
  return el.clientWidth - parseFloat(style.paddingLeft) - parseFloat(style.paddingRight);
};
const make = (html) => {
  const box = document.createElement("template");
  box.innerHTML = html.trim();
  return box.content.firstElementChild;
};

const heroStage = document.querySelector(".hero");
const heroRoom = () => inside(heroStage) - 12;
const heroDot = () => snap(innerWidth > 1700 ? 3 : innerWidth > 700 ? 2 : 1.5);
const heroMost = () => [Math.floor(heroRoom() / heroDot() / 8) * 8, 400];
const heroTall = () => Math.round(Math.max(200, Math.min(270, (innerHeight - 190) / heroDot())) / 8) * 8;
const hero = touchable(new Screen(document.querySelector("#hero"), "color", heroMost()[0], heroTall(), 8, heroDot));
let sized = false;

function resize(w, h) {
  const [wide, high] = heroMost();
  w = Math.max(64, Math.min(wide, 720, Math.round(w / 8) * 8));
  h = Math.max(32, Math.min(high, Math.round(h / 8) * 8));
  if (w !== hero.asked[0] || h !== hero.asked[1]) hero.setup(hero.kind, w, h);
}
const grip = document.querySelector("#grip");
let grab;
grip.addEventListener("pointerdown", (e) => {
  grip.setPointerCapture(e.pointerId);
  sized = true;
  grab = { x: e.clientX, y: e.clientY, w: hero.w, h: hero.h };
});
grip.addEventListener("pointermove", (e) => {
  if (!grab || !grip.hasPointerCapture(e.pointerId)) return;
  resize(grab.w + (e.clientX - grab.x) / heroDot(), grab.h + (e.clientY - grab.y) / heroDot());
});
grip.addEventListener("lostpointercapture", () => (grab = null));
grip.addEventListener("keydown", (e) => {
  const by = { ArrowRight: [8, 0], ArrowLeft: [-8, 0], ArrowDown: [0, 8], ArrowUp: [0, -8] }[e.key];
  if (!by) return;
  e.preventDefault();
  sized = true;
  resize(hero.w + by[0], hero.h + by[1]);
});

const paperStage = document.querySelector("#paper .stage");
const paper = touchable(new Screen(document.querySelector("#epaper"), "epaper", 296, 128, 2, () => snap(Math.min((inside(paperStage) - 12) / 296, 3)), false));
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
for (const [w, h, note] of [[32, 8, "Value"], [48, 16, "and bar"], [72, 24, "and label"], [96, 32, "and scale"], [152, 72, "and more room"]]) {
  const figure = make(`<figure><div class="device"><canvas aria-label="Battery meter, ${w} by ${h} dots" role="img"></canvas></div><figcaption>${w}×${h}<br>${note}</figcaption></figure>`);
  ladder.append(figure);
  new Screen(figure.querySelector("canvas"), "color", w, h, 101, () => snap(2));
}

const CATALOG = {
  Readouts: [
    ["Value", 100, "A number as large as fits, with its history when there is room.", 'bi_value(&ui, "TEMP", 215, &celsius);'],
    ["Meter", 101, "A number and a bar. It can mark a peak.", 'bi_meter(&ui, "BATTERY", 72, 0, 100, &percent);'],
    ["Scale", 102, "A number on a ruler that slides past it.", 'bi_scale(&ui, "TUNING", 72, 0, 100, NULL);'],
    ["Spark", 103, "Past values as a graph.", 'bi_spark(&ui, "LOAD", history, 48, NULL);'],
    ["Lamp", 104, "On or off.", 'bi_lamp(&ui, "INVERTER", running, NULL);'],
    ["Scope", 105, "Marks on a round plot, with a sweep if you want one.", 'bi_scope(&ui, "RADAR", blips, 4, sweep, NULL);', 88],
    ["Timeline", 106, "Events in lanes, and a line for now.", "bi_timeline(&ui, lanes, 3, events, 14, 0, 15, now, NULL);"],
    ["Icon", 109, "One of 48 icons, or your own. Icons also work inside text.", 'bi_icon(&ui, BI_ICON_RAIN, "RAIN", NULL);'],
    ["Status", 110, "A title with badges. The least important badge goes first when space runs out.", 'bi_status(&ui, "KITCHEN", badges, 3, NULL);', 24],
    ["Title", 108, "One line, as large as fits.", 'bi_title(&ui, "KITCHEN", NULL);', 40],
    ["Label", 107, "Text that wraps, including Chinese, Japanese and Korean.", "bi_label(&ui, text, NULL);", 40],
  ],
  Controls: [
    ["Fader", 115, "Slide it, turn it or step it.", 'bi_fader(&ui, "MIX", &mix, 0, 100, NULL);'],
    ["Knob", 116, "The same idea, round.", 'bi_knob(&ui, "CUTOFF", &cutoff, 0, 127, NULL);'],
    ["Stepper", 117, "A number with minus and plus.", 'bi_stepper(&ui, "TEMPO", &bpm, 40, 240, NULL);', 40],
    ["Pad", 118, "Two values at once.", 'bi_xy(&ui, "AIM", &x, &y, 0, 100, NULL);', 88],
    ["Steps", 113, "A row of up to 32 steps, for beats or schedules.", 'bi_steps(&ui, "KCK", &bits, 16, now, NULL);', 40],
    ["Select", 114, "One of a few names.", 'bi_select(&ui, "WAVE", waves, 4, &wave, NULL);', 40],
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
    const id = `w-${name.toLowerCase()}`;
    index.append(make(`<a href="#${id}">${name}</a>`));
    const live = group === "Controls";
    const card = make(`<article id="${id}"><div class="device"><canvas aria-label="${name}" ${live ? 'tabindex="0" role="application"' : 'role="img"'}></canvas></div><h3>${name}</h3><p>${about}</p><code></code></article>`);
    card.querySelector("code").textContent = call;
    cards.append(card);
    const screen = new Screen(card.querySelector("canvas"), "color", 160, h, scene, () => snap(Math.min((cards.clientWidth - 12) / 160, 2)));
    if (live) touchable(screen);
    seen.observe(card);
  }
}

const RECIPES = [
  ["Weather clock", "color", 160, 128, 4, "160×128 color"],
  ["Thermostat", "four", 250, 122, 2, "250×122 four-color e-paper"],
  ["Four languages", "color", 240, 135, 6, "240×135 color"],
  ["Battery box", "oled", 128, 64, 0, "128×64 OLED"],
  ["Radar", "amber", 160, 128, 3, "160×128 color"],
  ["Pocket synth", "oled", 128, 64, 1, "128×64 OLED"],
  ["Beat maker", "light", 240, 135, 5, "240×135 color"],
  ["Every icon", "epaper", 296, 128, 7, "296×128 e-paper"],
];
const recipes = document.querySelector("#recipe-list");
for (const [name, kind, w, h, scene, note] of RECIPES) {
  const figure = make(`<figure><div class="device"><canvas tabindex="0" role="application" aria-label="${name}"></canvas></div><figcaption><b>${name}</b>${note}</figcaption></figure>`);
  recipes.append(figure);
  touchable(new Screen(figure.querySelector("canvas"), kind, w, h, scene, () => snap(Math.min((recipes.clientWidth - 12) / w, 2))));
}

const PANELS = [
  ["01", "Beat machine", "Four tracks, two dials and a fader. Click the steps.", "color", 210, 5],
  ["02", "Off grid", "Solar, battery and what is drawing power.", "color", 260, 9],
  ["03", "Weather station", "Six-color e-paper redraws the whole sheet each time, so it updates rarely. Real panels take much longer than this one.", "six", 240, 10],
];
const panels = document.querySelector("#panel-list");
for (const [number, name, about, kind, h, scene] of PANELS) {
  const figure = make(`<figure class="panel"><figcaption>${number}<b>${name}</b><span></span><span>${about}</span></figcaption><div class="device"><canvas tabindex="0" role="application" aria-label="${name}"></canvas></div></figure>`);
  panels.append(figure);
  const wide = () => Math.min(720, Math.floor((panels.clientWidth - 12) / heroDot() / 8) * 8);
  const screen = touchable(new Screen(figure.querySelector("canvas"), kind, kind === "six" ? Math.min(400, wide()) : wide(), h, scene, heroDot));
  screen.wide = () => (kind === "six" ? Math.min(400, wide()) : wide());
}

const view = document.querySelector("#view");
for (const [value, name] of [["", "As built"], ...Object.entries(KINDS).map(([k, v]) => [k, v.name])]) {
  view.append(make(`<label><input type="radio" name="view" value="${value}"${value ? "" : " checked"}>${name}</label>`));
}
view.addEventListener("change", (e) => {
  for (const s of screens) if (s.follow) s.setup(e.target.value || s.home, ...s.asked);
});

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

const set = (id, text) => {
  const el = document.querySelector(id);
  if (el.textContent !== text) el.textContent = text;
};
const state = (s) => (s.drive ? (s.drive.full ? "Cleaning" : "Refreshing") : s.result === 2 ? "Waiting" : "Holding");

addEventListener("resize", () => {
  for (const s of screens) {
    if (s.wide && s.wide() !== s.asked[0]) s.setup(s.kind, s.wide(), s.asked[1]);
    s.fit();
  }
  resize(sized ? hero.asked[0] : 720, sized ? hero.asked[1] : heroTall());
});

function loop(now) {
  for (const s of screens) s.tick(now);
  set("#hero-size", `${hero.w}×${hero.h} dots`);
  set("#now", state(paper));
  set("#partial", String(paper.partials));
  set("#full", String(paper.fulls));
  set("#area", `${Math.round(paper.sent * 100)}%`);
  requestAnimationFrame(loop);
}
requestAnimationFrame(loop);
