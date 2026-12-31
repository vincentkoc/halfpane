import { ALBUM, BOARDS, CARDS, CATALOG, MAKERS, MARKS, PANELS, RECIPES, SIZES, VIEWS, samples } from "./catalog.js";

const calm = matchMedia("(prefers-reduced-motion: reduce)");
const screens = [];
const say = document.querySelector("#say");
let speaker = null;
const time = () => performance.now() >>> 0;
const rgba = ([r, g, b]) => (255 << 24) | (b << 16) | (g << 8) | r;

const { lang } = document.documentElement;
const beside = (path) => fetch(new URL(path, import.meta.url));
const [words, { instance }] = await Promise.all([
  lang === "en" ? {} : beside(`i18n/${lang}.json`).then((r) => r.json()),
  WebAssembly.instantiateStreaming(beside("halfpane.wasm"), {
    env: {
      flush: (id, ...rest) => screens[id].flush(...rest),
      refresh: (id, ...rest) => screens[id].refresh(...rest),
      busy: (id) => (screens[id].drive ? 1 : 0),
    },
  }),
]);
const t = (text) => words[text] ?? text;
const ui = instance.exports;

// The demo screens take their words, and the glyphs those words need, from the page language.
const FONT_SLOT = { "zh-CN": 1, ja: 2, ko: 3, ru: 3 };
if (lang !== "en") {
  const [labels, font] = await Promise.all([
    beside(`screens/${lang}.json`).then((r) => (r.ok ? r.json() : {})),
    FONT_SLOT[lang] ? beside(`screens/${lang}.bin`).then((r) => (r.ok ? r.arrayBuffer() : null)) : null,
  ]);
  const pairs = new TextEncoder().encode(Object.entries(labels).flat().map((w) => w + "\0").join(""));
  new Uint8Array(ui.memory.buffer, ui.word_buffer(), pairs.length).set(pairs);
  ui.use_words(pairs.length);
  if (font) {
    new Uint8Array(ui.memory.buffer, ui.font_buffer(), font.byteLength).set(new Uint8Array(font));
    ui.use_font(font.byteLength, FONT_SLOT[lang]);
  }
}

const theme = (n) =>
  Array.from(new Uint16Array(ui.memory.buffer, ui.theme(n), 8), (c) => [(c >> 11) * 8.226, ((c >> 5) & 63) * 4.048, (c & 31) * 8.226].map(Math.round));
const PAPER = [226, 228, 224];
const mono = [PAPER, [30, 32, 34]];
const epaper = { bits: 1, format: 0, flags: 7, live: 3000, colors: mono, partial: 320, full: 900 };
const KINDS = {
  color: { fine: true, look: 0, colors: theme(0), chips: [4, 5, 6, 7] },
  light: { fine: true, look: 1, colors: theme(1), chips: [4, 5, 6, 7] },
  amber: { fine: true, look: 2, colors: theme(2), chips: [4, 6] },
  oled: { bits: 1, format: 1, flags: 0, live: 0, colors: [[4, 6, 9], [206, 234, 255]], chips: [1] },
  lcd: { bits: 1, format: 1, flags: 0, live: 0, colors: [[214, 219, 212], [24, 26, 30]] },
  epaper: { ...epaper, chips: [0, 1] },
  four: { bits: 2, format: 6, flags: 10, live: 15000, full: 1500, colors: [[34, 34, 36], PAPER, [222, 178, 44], [184, 48, 42]], chips: [0, 1, 2, 3] },
  six: {
    bits: 4, format: 7, flags: 10, live: 20000, full: 1800, chips: [0, 1, 2, 3, 5, 6],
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
  grip.classList.add("used");
  resize(grab.w + (e.clientX - grab.x) / DOT(), grab.h + (e.clientY - grab.y) / DOT());
});
grip.addEventListener("lostpointercapture", () => (grab = null));
grip.addEventListener("keydown", (e) => {
  const by = { ArrowRight: [8, 0], ArrowLeft: [-8, 0], ArrowDown: [0, 8], ArrowUp: [0, -8] }[e.key];
  if (!by) return;
  e.preventDefault();
  grip.classList.add("used");
  resize(hero.dots[0] + by[0], hero.dots[1] + by[1]);
});

const paperStage = document.querySelector("#paper .stage");
const gadget = document.querySelector(".gadget");
const besides = () => {
  const style = getComputedStyle(gadget), key = gadget.querySelector("button");
  const edges = gadget.offsetWidth - gadget.clientWidth + parseFloat(style.paddingLeft) + parseFloat(style.paddingRight);
  return edges + (style.flexDirection === "row" ? key.offsetWidth + parseFloat(style.columnGap) : 0);
};
const paper = touchable(new Screen(document.querySelector("#epaper"), "epaper", 2, () => [296, 128, Math.min((room(paperStage) - BEZEL - besides()) / 296, 2.5)], { follow: false }));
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
for (const [w, h, note] of SIZES) {
  const figure = make(`<figure><div class="device"><canvas aria-label="${t("Battery meter")}, ${w}×${h}" role="img"></canvas></div><figcaption>${w}×${h}<br>${t(note)}</figcaption></figure>`);
  ladder.append(figure);
  new Screen(figure.querySelector("canvas"), "color", 101, () => [w, h, Math.min(2, (room(ladder) - BEZEL) / w)]);
}

const shots = document.querySelector("#shots");
const album = ALBUM.map(([name, kind, w, h, per]) => {
  const figure = make(`<figure><div class="device"><canvas role="img" aria-label="${t("Two parrots")}: ${t(name)}"></canvas></div><figcaption>${t(name)}, ${w * per}×${h * per}</figcaption></figure>`);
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
    note.textContent = t("That file could not be read as a picture.");
    return;
  }
  note.textContent = t("It stays in your browser.");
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
    if (album.includes(s)) s.canvas.setAttribute("aria-label", t("Your picture"));
  }
});

const index = document.querySelector("#index");
const cards = document.querySelector("#cards");
const seen = new IntersectionObserver(
  (entries) => {
    for (const e of entries) if (e.isIntersecting) for (const a of index.querySelectorAll("a")) a.toggleAttribute("aria-current", a.hash === `#${e.target.id}`);
  },
  { rootMargin: "-20% 0px -65% 0px" },
);
for (const [group, items] of Object.entries(CATALOG)) {
  index.append(make(`<p>${t(group)}</p>`));
  for (const [name, scene, about, call, h = 64] of items) {
    const id = `w-${name.toLowerCase().replace(" ", "-")}`;
    index.append(make(`<a href="#${id}">${t(name)}</a>`));
    const live = group === "Controls";
    const card = make(`<article id="${id}"><div class="device"><canvas aria-label="${t(name)}" ${live ? 'tabindex="0" role="application"' : 'role="img"'}></canvas></div><h3>${t(name)}</h3><p>${t(about)}</p><code></code></article>`);
    card.querySelector("code").textContent = call;
    cards.append(card);
    const screen = new Screen(card.querySelector("canvas"), "color", scene, fill(card, 240, h));
    if (live) touchable(screen);
    seen.observe(card);
  }
}

const recipes = document.querySelector("#recipe-list");
for (const [name, kind, w, h, scene, size, screen] of RECIPES) {
  const figure = make(`<figure><div class="device"><canvas tabindex="0" role="application" aria-label="${t(name)}"></canvas></div><figcaption><b>${t(name)}</b><span>${size} ${t(screen)}</span></figcaption></figure>`);
  recipes.append(figure);
  touchable(new Screen(figure.querySelector("canvas"), kind, scene, () => [w, h, Math.min((room(figure) - BEZEL) / w, 340 / h)], { zoom: 2 }));
}

const HANDS_ON = new Set([3, 5, 11, 12, 21, 39]);
const pocket = document.querySelector("#pocket-list");
CARDS.forEach((name, i) => {
  const live = HANDS_ON.has(i);
  const figure = make(`<figure title="${t(name)}"><div class="device"><canvas aria-label="${t(name)}" ${live ? 'tabindex="0" role="application"' : 'role="img"'}></canvas></div></figure>`);
  pocket.append(figure);
  const screen = new Screen(figure.querySelector("canvas"), "lcd", 200 + i, () => [48, 64, (room(figure) - 18) / 48]);
  if (live) touchable(screen);
});

const panels = document.querySelector("#panel-list");
for (const [name, about, kind, h, scene] of PANELS) {
  const figure = make(`<figure class="panel"><figcaption><b>${t(name)}</b><span>${t(about)}</span></figcaption><div class="device"><canvas tabindex="0" role="application" aria-label="${t(name)}"></canvas></div></figure>`);
  panels.append(figure);
  touchable(new Screen(figure.querySelector("canvas"), kind, scene, fill(panels, 720, h)));
}

const view = document.querySelector("#view");
const menu = document.querySelector("#menu");
for (const [value, name, chips] of Object.entries(VIEWS).map(([k, name]) => [k in KINDS ? k : "", t(name), KINDS[k]?.chips.map((i) => `rgb(${KINDS[k].colors[i].join(" ")})`) ?? ["#82a4ff", "#ffa028", "#e2e4e0"]])) {
  view.append(make(`<label><input type="radio" name="view" value="${value}"><i>${chips.map((c) => `<b style="background:${c}"></b>`).join("")}</i>${name}</label>`));
  menu.append(new Option(name, value));
}
function show(mode, save) {
  if (!KINDS[mode] || !VIEWS[mode]) mode = "";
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

const mark = (picture) => {
  const rows = picture.trim().split("\n");
  const runs = rows.flatMap((row, y) => Array.from(row.matchAll(/#+/g), (m) => `M${m.index} ${y}h${m[0].length}v1h-${m[0].length}z`));
  return `<svg width="${rows[0].length}" height="${rows.length}" viewBox="0 0 ${rows[0].length} ${rows.length}" aria-hidden="true"><path d="${runs.join("")}"/></svg>`;
};
const makers = document.querySelector("#makers");
for (const [name, board] of MAKERS) makers.append(make(`<li>${mark(BOARDS[name])}<b translate="no">${name}</b><span>${t(board)}</span></li>`));
const tabs = document.querySelector("#tabs");
const sample = document.querySelector("#sample code");
const choose = (name, focus) => {
  sample.textContent = samples[name];
  for (const tab of tabs.children) {
    const on = tab.dataset.name === name;
    tab.setAttribute("aria-selected", on);
    tab.tabIndex = on ? 0 : -1;
    if (on && focus) tab.focus();
  }
};
for (const name of Object.keys(samples)) {
  const tab = document.createElement("button");
  tab.type = "button";
  tab.role = "tab";
  tab.dataset.name = name;
  tab.innerHTML = mark(MARKS[name]);
  tab.append(t(name));
  tab.setAttribute("aria-controls", "sample");
  tab.addEventListener("click", () => choose(name));
  tabs.append(tab);
}
tabs.addEventListener("keydown", (e) => {
  const step = { ArrowRight: 1, ArrowLeft: -1 }[e.key];
  if (!step) return;
  const names = Object.keys(samples);
  const at = names.indexOf(document.activeElement.dataset.name);
  choose(names[(at + step + names.length) % names.length], true);
});
choose("C and Arduino");

const said = {};
const set = (id, text) => {
  if (said[id] === text) return;
  said[id] = text;
  document.getElementById(id).textContent = text;
};
const STATES = { full: t("Cleaning"), part: t("Refreshing"), waiting: t("Waiting"), holding: t("Holding") };
const state = (s) => (s.drive ? (s.drive.full ? STATES.full : STATES.part) : s.result === 2 ? STATES.waiting : STATES.holding);

const DOTS = t("dots");
const chosen = document.querySelector("#lang");
for (const link of document.querySelectorAll(".langs a")) {
  chosen.append(new Option(link.textContent, link.lang, false, link.lang === lang));
  link.addEventListener("click", (e) => {
    e.preventDefault();
    speakIn(link.lang);
  });
}
const speakIn = (next) => {
  try {
    localStorage.setItem("lang", next);
  } catch {}
  const link = document.querySelector(`.langs a[lang="${next}"]`);
  location.href = link.pathname + location.search + location.hash;
};
chosen.addEventListener("change", () => speakIn(chosen.value));

let resizing = 0;
addEventListener("resize", () => {
  cancelAnimationFrame(resizing);
  resizing = requestAnimationFrame(() => arrange(screens));
});

function loop(now) {
  for (const s of screens) s.tick(now);
  set("hero-size", `${hero.dots[0]}×${hero.dots[1]} ${DOTS}`);
  set("now", state(paper));
  set("partial", String(paper.partials));
  set("full", String(paper.fulls));
  set("area", `${Math.round(paper.sent * 100)}%`);
  requestAnimationFrame(loop);
}
requestAnimationFrame(loop);
if (location.hash) document.getElementById(location.hash.slice(1))?.scrollIntoView({ behavior: "instant" });
