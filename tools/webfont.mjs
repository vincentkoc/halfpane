import { execFileSync } from "node:child_process";
import { readFileSync, writeFileSync } from "node:fs";
import { brotliCompressSync, constants } from "node:zlib";

const [font, unicodes, out] = process.argv.slice(2);
if (!out) {
  console.error("usage: node tools/webfont.mjs FONT.ttf U+0400-045F OUT.woff2");
  process.exit(2);
}
const ttf = `${out}.ttf`;
execFileSync("hb-subset", [font, `--unicodes=${unicodes}`, "--layout-features=", "--name-IDs=0,1,2,5,13,14", "--no-hinting", `--output-file=${ttf}`]);
const from = readFileSync(ttf);
const known = "cmap head hhea hmtx maxp name OS/2 post".split(" ");
const tables = Array.from({ length: from.readUInt16BE(4) }, (_, i) => {
  const at = 12 + i * 16;
  return { tag: from.toString("latin1", at, at + 4), data: from.subarray(from.readUInt32BE(at + 8), from.readUInt32BE(at + 8) + from.readUInt32BE(at + 12)) };
}).filter((t) => t.tag !== "DSIG");
const base128 = (n) => {
  const bytes = [n & 127];
  while ((n >>= 7)) bytes.unshift((n & 127) | 128);
  return Buffer.from(bytes);
};
const directory = Buffer.concat(tables.flatMap(({ tag, data }) => {
  const kept = tag === "glyf" || tag === "loca" ? 192 : 0;
  const index = known.indexOf(tag);
  return [index < 0 ? Buffer.concat([Buffer.from([63 | kept]), Buffer.from(tag, "latin1")]) : Buffer.from([index]), base128(data.length)];
}));
const body = brotliCompressSync(Buffer.concat(tables.map((t) => t.data)), { params: { [constants.BROTLI_PARAM_MODE]: constants.BROTLI_MODE_FONT, [constants.BROTLI_PARAM_QUALITY]: 11 } });
const header = Buffer.alloc(48);
header.write("wOF2", 0, "latin1");
header.writeUInt32BE(from.readUInt32BE(0), 4);
header.writeUInt16BE(tables.length, 12);
header.writeUInt32BE(12 + tables.reduce((n, t) => n + 16 + ((t.data.length + 3) & ~3), 0), 16);
header.writeUInt32BE(body.length, 20);
header.writeUInt16BE(1, 24);
const pad = Buffer.alloc((4 - ((48 + directory.length + body.length) % 4)) % 4);
const file = Buffer.concat([header, directory, body, pad]);
file.writeUInt32BE(file.length, 8);
writeFileSync(out, file);
console.log(`${out}: ${file.length} bytes`);
