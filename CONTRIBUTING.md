# Contributing

Bug reports, fixes and photos of Halfpane on real screens are all welcome. For a new widget or a change to how something looks, open an issue first.

## Check your change

You need a C compiler. This runs the tests with memory checks on:

```sh
tools/check.sh
```

If you changed drawing, compare it with the last commit:

```sh
tools/speed.sh
```

Rust, Go, MicroPython and the browser must all draw the same pixels as C. To check every language, run:

```sh
tools/everything.sh
```

It tells you what it skipped because a tool is missing.

## Things to know

- The core in `src/` uses no heap, no floats and no global state. Please keep it that way.
- Drivers under the GPL can appear in an example, but never in the core.
- Drawings, icons and pictures must be your own, or have a licence that allows them.
- Run `tools/keywords.py` after adding or renaming a function.

## The website

`site/index.html` and `site/catalog.js` hold the English text. Translations are in `site/i18n`. After changing either, run:

```sh
node tools/site.mjs
```

It rebuilds the page for each language and tells you what still needs translating. Corrections from native speakers are very welcome.

## Security

See [SECURITY.md](SECURITY.md).
