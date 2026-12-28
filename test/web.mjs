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

assert.ok(ui.open(0, 296, 128, 0, 0, 1, 0, 0));
assert.equal(ui.parity(0), 1);
assert.equal(hash.toString(16).padStart(8, "0"), readFileSync("test/parity.txt", "utf8").trim());

const scenes = [...Array(11).keys(), ...Array.from({ length: 19 }, (_, i) => 100 + i)];
const formats = [[0, 7], [1, 0], [5, 0], [6, 10], [7, 10]];
for (const demo of scenes)
  for (let w = 64; w <= 720; w += 41)
    for (let h = 32; h <= 400; h += 23)
      for (const [format, flags] of formats) {
        const high = format === 1 ? h & ~7 : h;
        assert.ok(ui.open(1, w, high, format, flags, 1, 0, 0));
        const result = ui.frame(1, demo, 0);
        assert.ok(result < 4, `scene ${demo} at ${w}x${high} format ${format} gave error ${result}`);
      }
assert.ok(flushed > 0);
console.log("ok web");
