import { mkdirSync, readdirSync, readFileSync, writeFileSync } from "node:fs";
import { createHash } from "node:crypto";
import { ALBUM, CARDS, CATALOG, MAKERS, PANELS, RECIPES, SIZES, VIEWS, samples } from "../site/catalog.js";

const root = new URL("../site/", import.meta.url);
const read = (path) => readFileSync(new URL(path, root), "utf8");
const page = read("index.html");
const LANGS = [...page.matchAll(/<a href="[^"]+" lang="([^"]+)"/g)].map((m) => m[1]).filter((l) => l !== "en");
const TEXT = /<(title|h1|h2|h3|p|li|a|dt|dd|figcaption|legend|button|span|label)\b([^>]*)>([^<]*(?:<(?:span|a)\b[^>]*>[^<]*<\/(?:span|a)>[^<]*)*)<\/\1>|(<label class="pick">.*?>)([^<]+)(<\/label>)/g;
const NAMED = /(<meta name="description" content="|<meta property="og:(?:title|description|image:alt)" content="|<meta name="twitter:(?:title|description|image:alt)" content="|aria-label=")([^"]+)"/g;
const LOCALE = { de: "de_DE", es: "es_ES", fr: "fr_FR", ja: "ja_JP", ko: "ko_KR", ru: "ru_RU", "zh-CN": "zh_CN" };
const ALL = { en: "en_US", ...LOCALE };
// One share card per language, named halfpane[-lang]-<first 12 hex of its SHA-256>.png (tools/social.py).
const CARDS_ON_DISK = readdirSync(new URL("social/", root));
const card = (lang) => CARDS_ON_DISK.filter((f) => f.match(/^halfpane-(.+-)?[a-f0-9]{12}\.png$/)?.[1] === (lang === "en" ? undefined : `${lang}-`));
const localeTags = (lang) =>
  `<meta property="og:locale" content="${ALL[lang]}">\n` +
  Object.entries(ALL).filter(([l]) => l !== lang).map(([, c]) => `<meta property="og:locale:alternate" content="${c}">\n`).join("");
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
    .replace(/<meta property="og:locale" content="en_US">\n(<meta property="og:locale:alternate" content="[^"]+">\n)*/, localeTags(lang))
    .replaceAll(`social/${card("en")[0]}`, `social/${card(lang)[0]}`)
    .replace(/(<script type="application\/ld\+json">)(.*?)(<\/script>)/, (_, open, json, close) => {
      const data = JSON.parse(json);
      data.description = words[data.description] ?? data.description;
      data.url = `https://halfpane.com/${lang}/`;
      data.inLanguage = lang;
      return open + JSON.stringify(data) + close;
    })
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
for (const lang of ["en", ...LANGS]) if (card(lang).length !== 1) problem(`${lang}: expected one share card in site/social, found ${card(lang).length}. Run tools/social.py`);
for (const file of CARDS_ON_DISK) {
  const hash = createHash("sha256").update(readFileSync(new URL(`social/${file}`, root))).digest("hex").slice(0, 12);
  if (!file.endsWith(`-${hash}.png`)) problem(`social/${file} does not match its bytes (${hash})`);
}
if (page.split(`social/${card("en")[0]}`).length !== 4) problem(`index.html must use social/${card("en")[0]} for og:image, twitter:image and JSON-LD`);
if (!page.includes(localeTags("en"))) problem("index.html: og:locale alternates are out of date");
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
