use embedded_graphics_core::Pixel;
use embedded_graphics_core::draw_target::DrawTarget;
use embedded_graphics_core::geometry::Point;
use embedded_graphics_core::pixelcolor::{BinaryColor, IntoStorage};
use embedded_hal::delay::DelayNs;

use crate::display::{BUFFER_SIZE, Builder, Display, DisplayInner};
use crate::error::{DrawError, Error};
use crate::interface::Interface;
use crate::sequence::*;
use crate::{HEIGHT, WIDTH};

/// The lack of a framebuffer.
#[derive(Debug, Clone, Copy)]
#[cfg_attr(feature = "defmt", derive(defmt::Format))]
pub struct NoBuffer;

/// Device framebuffer with capacity to hold a single frame of black-and-white image.
#[derive(Debug)]
#[cfg_attr(feature = "defmt", derive(defmt::Format))]
pub struct Buffer<'a>(pub &'a mut [u8; BUFFER_SIZE]);

impl<'a> Buffer<'a> {
    /// Sets the color of the specified pixel to either black or white.
    pub fn set_pixel(&mut self, Pixel(point, color): Pixel<BinaryColor>) -> Result<(), Point> {
        if let Ok(x) = point.x.try_into()
            && let Ok(y) = point.y.try_into()
            && (0..WIDTH).contains(&x)
            && (0..HEIGHT).contains(&y)
        {
            let Self(buffer) = self;
            let pixel = WIDTH as u32 * y as u32;
            let pixel = pixel + x as u32;
            let byte = (pixel / u8::BITS) as usize;
            let bit = pixel % u8::BITS;
            let mask = u8::MAX ^ (1 << (u8::BITS - 1 - bit));
            let value = color.into_storage() << (u8::BITS - 1 - bit);
            buffer[byte] &= mask;
            buffer[byte] |= value;

            Ok(())
        } else {
            Err(point)
        }
    }
}

impl DisplayInner for NoBuffer {}

impl DisplayInner for Buffer<'_> {}

impl<'a, I: Interface> Builder<I, Buffer<'a>> {
    /// Initializes the display device, which then enters deep sleep mode.
    pub fn init(
        mut self,
        delay_source: &mut impl DelayNs,
    ) -> Result<Display<I, Buffer<'a>>, Error<I::Error>> {
        FullReset
            .execute(&mut self.interface, delay_source)
            .map_err(Error::FullReset)?;

        SetFullRefresh
            .execute(&mut self.interface)
            .map_err(Error::SetFullRefresh)?;

        DeepSleep
            .execute(&mut self.interface)
            .map_err(Error::DeepSleep)?;

        let display = Display {
            interface: self.interface,
            inner: self.inner,
        };

        Ok(display)
    }
}

impl<I: Interface> Display<I, Buffer<'_>> {
    /// Wakes up the controller on the display device, transfers graphics data from the framebuffer
    /// to its random-access memory, which then gets to be shown on the display before it goes back
    /// to deep sleep mode.
    pub fn update(&mut self, delay_source: &mut impl DelayNs) -> Result<(), Error<I::Error>> {
        WakeUp
            .execute(&mut self.interface, delay_source)
            .map_err(Error::WakeUp)?;

        WriteRam(self.inner.0)
            .execute(&mut self.interface)
            .map_err(Error::WriteRam)?;

        UpdateDisplay
            .execute(&mut self.interface)
            .map_err(Error::UpdateDisplay)?;

        DeepSleep
            .execute(&mut self.interface)
            .map_err(Error::DeepSleep)?;

        Ok(())
    }
}

impl<I: Interface> DrawTarget for Display<I, Buffer<'_>> {
    type Color = BinaryColor;
    type Error = Error<I::Error>;

    fn draw_iter<T>(&mut self, pixels: T) -> Result<(), Self::Error>
    where
        T: IntoIterator<Item = Pixel<Self::Color>>,
    {
        for pixel in pixels {
            self.inner
                .set_pixel(pixel)
                .map_err(DrawError::InvalidPoint)?;
        }

        Ok(())
    }

    fn clear(&mut self, color: Self::Color) -> Result<(), Self::Error> {
        let value = color.into_storage().wrapping_neg();

        self.inner.0.fill(value);

        Ok(())
    }
}
