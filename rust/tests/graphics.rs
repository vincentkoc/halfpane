#![cfg(feature = "embedded-graphics")]

use bistable::graphics::{Color, Mono};
use bistable::{Format, Memory, Opt, Panel, Ui};
use embedded_graphics_core::draw_target::DrawTarget;
use embedded_graphics_core::geometry::{OriginDimensions, Size};
use embedded_graphics_core::pixelcolor::{BinaryColor, Rgb565};
use embedded_graphics_core::Pixel;

struct Screen<C>(Vec<C>);

impl<C> OriginDimensions for Screen<C> {
    fn size(&self) -> Size {
        Size::new(128, 64)
    }
}

impl<C: embedded_graphics_core::pixelcolor::PixelColor> DrawTarget for Screen<C> {
    type Color = C;
    type Error = core::convert::Infallible;
    fn draw_iter<I: IntoIterator<Item = Pixel<C>>>(
        &mut self,
        pixels: I,
    ) -> Result<(), Self::Error> {
        for Pixel(p, c) in pixels {
            self.0[p.y as usize * 128 + p.x as usize] = c;
        }
        Ok(())
    }
}

#[test]
fn mono_and_color_agree_on_text() {
    let mut mono = Mono(Screen(vec![BinaryColor::Off; 128 * 64]));
    let mut color = Color(Screen(vec![Rgb565::new(0, 0, 0); 128 * 64]));
    let mut memory = Memory::<256>::new();
    let mut strip = [0; 256];
    Ui::new(
        Panel::live(128, 64, Format::Mono),
        &mut memory,
        &mut strip,
        &mut mono,
    )
    .unwrap()
    .frame(0, |f| f.title(c"HOLD", Opt::default()))
    .unwrap();
    Ui::new(
        Panel::live(128, 64, Format::Rgb565),
        &mut memory,
        &mut strip,
        &mut color,
    )
    .unwrap()
    .frame(0, |f| f.title(c"HOLD", Opt::default()))
    .unwrap();
    let paper = color.0 .0[128 * 64 - 1];
    let lit: Vec<bool> = mono.0 .0.iter().map(|c| c.is_on()).collect();
    let colored: Vec<bool> = color.0 .0.iter().map(|c| *c != paper).collect();
    assert!(lit.iter().any(|&on| on));
    assert_eq!(lit, colored);
}
