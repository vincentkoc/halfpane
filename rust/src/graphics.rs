//! Draws to any `embedded-graphics` display.

use crate::{Area, Device, Plane};
use embedded_graphics_core::draw_target::DrawTarget;
use embedded_graphics_core::geometry::{Point, Size};
use embedded_graphics_core::pixelcolor::{raw::RawU16, BinaryColor, Rgb565};
use embedded_graphics_core::primitives::Rectangle;

fn rectangle(a: Area) -> Rectangle {
    Rectangle::new(
        Point::new(a.x.into(), a.y.into()),
        Size::new(a.w as u32, a.h as u32),
    )
}

/// A one-colour display. Use `Format::Mono` with `paper_is_one` off.
pub struct Mono<T>(pub T);

impl<T: DrawTarget<Color = BinaryColor>> Device for Mono<T> {
    fn flush(&mut self, area: Area, pixels: &[u8], plane: Plane) {
        if plane != Plane::New {
            return;
        }
        let width = area.w as usize;
        let rows = pixels.chunks(width.div_ceil(8));
        let colors = rows.flat_map(|row| {
            (0..width).map(move |x| BinaryColor::from(row[x / 8] >> (7 - x % 8) & 1 == 1))
        });
        let _ = self.0.fill_contiguous(&rectangle(area), colors);
    }
}

/// A 16-bit colour display. Use `Format::Rgb565`.
pub struct Color<T>(pub T);

impl<T: DrawTarget<Color = Rgb565>> Device for Color<T> {
    fn flush(&mut self, area: Area, pixels: &[u8], _plane: Plane) {
        let colors = pixels
            .chunks_exact(2)
            .map(|p| Rgb565::from(RawU16::new(u16::from_be_bytes([p[0], p[1]]))));
        let _ = self.0.fill_contiguous(&rectangle(area), colors);
    }
}
