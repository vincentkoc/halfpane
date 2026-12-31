import { mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { ALBUM, CARDS, CATALOG, MAKERS, PANELS, RECIPES, SIZES, VIEWS, samples } from "../site/catalog.js";

const root = new URL("../site/", import.meta.url);
const read = (path) => readFileSync(new URL(path, root), "utf8");
const page = read("index.html");
const LANGS = [...page.matchAll(/<a href="[^"]+" lang="([^"]+)"/g)].map((m) => m[1]).filter((l) => l !== "en");
const TEXT = /<(title|h1|h2|h3|p|li|a|dt|dd|figcaption|legend|button|span|label)\b([^>]*)>([^<]*(?:<(?:span|a)\b[^>]*>[^<]*<\/(?:span|a)>[^<]*)*)<\/\1>|(<label class="pick">.*?>)([^<]+)(<\/label>)/g;
const NAMED = /(<meta name="description" content="|<meta property="og:(?:title|description)" content="|<meta name="twitter:(?:title|description)" content="|aria-label=")([^"]+)"/g;
const LOCALE = { de: "de_DE", es: "es_ES", fr: "fr_FR", ja: "ja_JP", ko: "ko_KR", ru: "ru_RU", "zh-CN": "zh_CN" };
const wanted = new Set();
const translate = (html, say) =>
  html
    .replace(TEXT, (all, tag, attributes, inner, before, label, after) => {
      if (label) return before + say(label) + after;
      if (!/\p{L}/u.test(inner.replace(/<[^>]*>/g, "")) || /translate="no"|\blang="/.test(attributes)) return all;
      if (/^(?:<(span|a)\b[^>]*>[^<]*<\/\1>)+$/.test(inner)) return all.replace(inner, translate(inner, say));
      return `<${tag}${attributes}>${say(inner)}</${tag}>`;
    })
    .replace(NAMED, (_, before, text) => `${before}${say(text)}"`);

translate(page, (text) => (wanted.add(text), text));
for (const m of read("site.js").matchAll(/\bt\("([^"]+)"\)/g)) wanted.add(m[1]);
for (const [group, items] of Object.entries(CATALOG)) {
  wanted.add(group);
  for (const [name, , about] of items) wanted.add(name).add(about);
}
for (const [name, , , , , , screen] of RECIPES) wanted.add(name).add(screen);
for (const name of CARDS) wanted.add(name);
for (const [name, about] of PANELS) wanted.add(name).add(about);
for (const [, , note] of SIZES) wanted.add(note);
for (const [, board] of MAKERS) if (board.includes(" ")) wanted.add(board);
for (const [name] of ALBUM) wanted.add(name);
for (const name of [...Object.values(VIEWS), ...Object.keys(samples)]) wanted.add(name);

if (process.argv[2] === "--list") {
  console.log([...wanted].join("\n"));
  process.exit();
}
const check = process.argv[2] === "--check";
let problems = 0;
const problem = (text) => (problems++, console.error(text));
for (const lang of LANGS) {
  const words = JSON.parse(read(`i18n/${lang}.json`));
  for (const text of wanted) {
    if (!words[text]) problem(`${lang}: missing "${text}"`);
    else if ((words[text].match(/<[^>]*>/g) || []).sort().join() !== (text.match(/<[^>]*>/g) || []).sort().join()) problem(`${lang}: different tags in "${text}"`);
    else if (/"/.test(words[text].replace(/<[^>]*>/g, ""))) problem(`${lang}: straight quote in "${text}"`);
  }
  for (const text of Object.keys(words)) if (!wanted.has(text)) problem(`${lang}: unused "${text}"`);
  const out = translate(page, (text) => words[text] ?? text)
    .replace('<html lang="en">', `<html lang="${lang}">`)
    .replace('<script src="detect.js"></script>\n', "")
    .replace('rel="canonical" href="https://halfpane.com/"', `rel="canonical" href="https://halfpane.com/${lang}/"`)
    .replace('property="og:url" content="https://halfpane.com/"', `property="og:url" content="https://halfpane.com/${lang}/"`)
    .replace('property="og:locale" content="en_US"', `property="og:locale" content="${LOCALE[lang]}"`)
    .replace(/(href|src)="(?!https?:|#|data:)([^"]*)"/g, (_, name, path) => `${name}="../${path.replace(/^\.\//, "")}"`)
    .replace(`<a href="../${lang}/"`, `<a href="./" aria-current="page"`);
  const at = `${lang}/index.html`;
  if (check) {
    let now = "";
    try {
      now = read(at);
    } catch {}
    if (now !== out) problem(`${at} is out of date. Run node tools/site.mjs`);
  } else {
    mkdirSync(new URL(`${lang}/`, root), { recursive: true });
    writeFileSync(new URL(at, root), out);
  }
}
for (const lang of LANGS) if (!LOCALE[lang]) problem(`${lang}: no og:locale`);
const pages = [["x-default", ""], ["en", ""], ...LANGS.map((lang) => [lang, `${lang}/`])];
const links = pages.map(([lang, path]) => `    <xhtml:link rel="alternate" hreflang="${lang}" href="https://halfpane.com/${path}"/>`).join("\n");
const sitemap = `<?xml version="1.0" encoding="UTF-8"?>
<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9" xmlns:xhtml="http://www.w3.org/1999/xhtml">
${pages.slice(1).map(([, path]) => `  <url>\n    <loc>https://halfpane.com/${path}</loc>\n${links}\n  </url>`).join("\n")}
</urlset>
`;
if (check) {
  let now = "";
  try {
    now = read("sitemap.xml");
  } catch {}
  if (now !== sitemap) problem("sitemap.xml is out of date. Run node tools/site.mjs");
} else writeFileSync(new URL("sitemap.xml", root), sitemap);
console.log(`${wanted.size} texts, ${LANGS.length} translations, ${problems} problems`);
process.exit(problems ? 1 : 0);
