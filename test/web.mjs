import { readFileSync } from "node:fs";
import assert from "node:assert/strict";

const module = new WebAssembly.Module(readFileSync(process.argv[2]));
let hash = 2166136261;
let flushed = 0;
const { exports: ui } = new WebAssembly.Instance(module, {
  env: {
    flush: (id, x, y, w, h, px, len) => {
      flushed += len;
      if (id === 0) for (const b of new Uint8Array(ui.memory.buffer, px, len)) hash = Math.imul(hash ^ b, 16777619) >>> 0;
    },
    refresh: () => {},
    busy: () => 0,
  },
});

assert.ok(ui.open(0, 296, 128, 0, 0, 1, 0, 0, 0));
assert.equal(ui.parity(0), 1);
assert.equal(hash.toString(16).padStart(8, "0"), readFileSync("test/parity.txt", "utf8").trim());

const scenes = [...Array(23).keys(), ...Array.from({ length: 40 }, (_, i) => 100 + i)];
new Uint8Array(ui.memory.buffer, ui.photo(), 240 * 180 * 2).fill(90);
const formats = [[0, 7], [1, 0], [4, 0], [6, 10], [7, 10]];
for (const demo of scenes)
  for (let w = 64; w <= 720; w += 82)
    for (let h = 32; h <= 400; h += 46)
      for (const [format, flags] of formats) {
        const high = format === 1 ? h & ~7 : h;
        const zoom = format === 4 ? 2 : 1;
        assert.ok(ui.open(1, w * zoom, high * zoom, format, flags, zoom, 0, 0, 0));
        const result = ui.frame(1, demo, 0);
        assert.ok(result < 4, `scene ${demo} at ${w}x${high} format ${format} gave error ${result}`);
      }
assert.ok(ui.open(2, 240, 176, 4, 0, 1, 0, 0, 0));
ui.frame(2, 139, 0);
for (const down of [1, 0]) ui.touch(2, 60, 20, down);
ui.frame(2, 139, 1);
assert.equal(ui.typing(2), 1);
ui.type(2, 13);
ui.frame(2, 139, 2);
assert.equal(ui.typing(2), 0);
assert.ok(flushed > 0);
console.log("ok web");
