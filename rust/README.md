# Halfpane

Interface kit for e-paper, OLED and small color screens. You say what to show. Halfpane works out how much detail fits, which pixels changed, and when an e-paper panel should refresh.

The crate is `no_std` and builds its C core with `cc`, so you need a C compiler for your target.

```rust,ignore
use halfpane::Opt;

ui.frame(now, |f| {
    f.auto(3, 60, 24, |f| {
        f.meter(c"BATTERY", battery, 0, 100, Opt::default());
        if f.fader(c"TARGET", &mut target, 10, 30, Opt::default()).committed() {
            save(target);
        }
        f.switch(c"FAN", &mut fan, Opt::default());
    });
})?;
```

Implement `Device` to send pixels to your screen. With the `embedded-graphics` feature, you can use any `embedded-graphics` display instead.

The [guide](https://github.com/vincentkoc/halfpane/blob/main/docs/guide.md) covers layout, e-paper, input, icons and pictures.

## Licence

MIT. The smooth letters come from [JetBrains Mono](https://github.com/JetBrains/JetBrainsMono) under the SIL Open Font License 1.1. If your product uses them, include that licence too.
