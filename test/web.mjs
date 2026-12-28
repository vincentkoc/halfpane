import { readFileSync } from "node:fs";
import assert from "node:assert/strict";

const module = new WebAssembly.Module(readFileSync(process.argv[2]));
let hash = 2166136261;
let flushed = 0;
const { exports: ui } = new WebAssembly.Instance(module, {
  env: {
    flush: (id, x, y, w, h, px, len) => {
      flushed += len;
      for (const b of new Uint8Array(ui.memory.buffer, px, len)) hash = Math.imul(hash ^ b, 16777619) >>> 0;
    },
    refresh: () => {},
    busy: () => 0,
  },
});

assert.ok(ui.open(0, 296, 128, 0, 0, 1, 0, 0));
assert.equal(ui.parity(0), 1);
assert.equal(hash.toString(16).padStart(8, "0"), readFileSync("test/parity.txt", "utf8").trim());

for (let demo = 0; demo < 7; demo++)
  for (let w = 64; w <= 400; w += 7)
    for (let h = 32; h <= 300; h += 11)
      for (const format of [0, 5]) {
        assert.ok(ui.open(1, w, h, format, 0, 1, 0, 0));
        const result = ui.frame(1, demo, 0);
        assert.ok(result < 4, `demo ${demo} at ${w}x${h} gave error ${result}`);
      }
assert.ok(flushed > 0);
console.log("ok web");
