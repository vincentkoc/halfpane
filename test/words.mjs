// Draws every demo screen and lists the words it passes to widgets.
//   node test/words.mjs site/halfpane.wasm                 prints them
//   node test/words.mjs site/halfpane.wasm site/screens/de.json   fails on words with no translation
import { readFileSync } from "node:fs";

const module = new WebAssembly.Module(readFileSync(process.argv[2]));
const { exports: ui } = new WebAssembly.Instance(module, { env: { flush: () => {}, refresh: () => {}, busy: () => 0 } });
const scenes = [...Array(24).keys(), 99, ...Array.from({ length: 51 }, (_, i) => 100 + i), ...Array.from({ length: 40 }, (_, i) => 200 + i)];
const sizes = [[64, 32], [128, 64], [240, 240], [296, 128], [480, 320], [800, 480]];
ui.collect(1);
for (const which of scenes)
  for (const [w, h] of sizes)
    for (const [format, flags] of [[4, 0], [1, 0], [0, 7]]) {
      ui.open(1, w, format === 1 ? h & ~7 : h, format, flags, 1, 0, 0, 0);
      for (let now = 0; now < 4; now++) {
        ui.frame(1, which, now * 400);
        ui.step(1);
      }
    }
const bytes = new Uint8Array(ui.memory.buffer, ui.collected(), ui.collected_bytes());
export const seen = new TextDecoder().decode(bytes).split("\0").filter(Boolean);
// Words that need an entry: two letters in a row, not already Chinese, Japanese or Korean.
export const wanted = seen.filter((w) => /\p{L}{2}/u.test(w) && !/[\u3000-\u9fff\uac00-\ud7af]/.test(w)).sort();
if (process.argv[3]) {
  const table = JSON.parse(readFileSync(process.argv[3], "utf8"));
  const missing = wanted.filter((w) => !(w in table));
  if (missing.length) {
    console.error(`${process.argv[3]}: no translation for ${missing.map((w) => JSON.stringify(w)).join(", ")}`);
    process.exit(1);
  }
  console.log(`${process.argv[3]}: ${wanted.length} words`);
} else if (import.meta.url === `file://${process.argv[1]}`) console.log(JSON.stringify(wanted, null, 1));
