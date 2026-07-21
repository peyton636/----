mod buf;

use embedded_graphics_core::geometry::{OriginDimensions, Size};

use crate::interface::Interface;
use crate::{HEIGHT, WIDTH};

pub use buf::*;

/// The framebuffer size in bytes.
pub const BUFFER_SIZE: usize = (WIDTH as u32 / u8::BITS) as usize * HEIGHT as usize;

/// Builder for a display using an interface, for setting up the display with a framebuffer.
///
/// # Examples
///
/// ```
/// # use embedded_hal::spi;
/// # use embedded_hal_mock::eh1::MockError;
/// # use embedded_hal_mock::eh1::delay::NoopDelay as Delay;
/// # use embedded_hal_mock::eh1::digital::Mock as PinMock;
/// # use embedded_hal_mock::eh1::digital::State as PinState;
/// # use embedded_hal_mock::eh1::digital::Transaction as PinTransaction;
/// # use embedded_hal_mock::eh1::spi::Mock as SpiMock;
/// # use embedded_hal_mock::eh1::spi::Transaction as SpiTransaction;
/// # use ssd1619a::error::Error;
/// # use ssd1619a::interface::SpiError;
/// use ssd1619a::interface::SpiInterface;
/// use ssd1619a::{BUFFER_SIZE, Builder};
/// # use static_cell::ConstStaticCell;
///
/// static FRAMEBUFFER: ConstStaticCell<[u8; BUFFER_SIZE]> = ConstStaticCell::new([0x00; _]);
///
/// # let spi = SpiMock::new(&[
/// #     SpiTransaction::transaction_start(),
/// #     SpiTransaction::write(0x12),
/// #     SpiTransaction::transaction_end(),
/// #     SpiTransaction::transaction_start(),
/// #     SpiTransaction::write_vec(vec![]),
/// #     SpiTransaction::transaction_end(),
/// #     SpiTransaction::transaction_start(),
/// #     SpiTransaction::write(0x74),
/// #     SpiTransaction::transaction_end(),
/// #     SpiTransaction::transaction_start(),
/// #     SpiTransaction::write_vec(vec![0x54]),
/// #     SpiTransaction::transaction_end(),
/// #     SpiTransaction::transaction_start(),
/// #     SpiTransaction::write(0x7E),
/// #     SpiTransaction::transaction_end(),
/// #     SpiTransaction::transaction_start(),
/// #     SpiTransaction::write_vec(vec![0x3B]),
/// #     SpiTransaction::transaction_end(),
/// #     SpiTransaction::transaction_start(),
/// #     SpiTransaction::write(0x01),
/// #     SpiTransaction::transaction_end(),
/// #     SpiTransaction::transaction_start(),
/// #     SpiTransaction::write_vec(vec![0x2B, 0x01, 0x00]),
/// #     SpiTransaction::transaction_end(),
/// #     SpiTransaction::transaction_start(),
/// #     SpiTransaction::write(0x3A),
/// #     SpiTransaction::transaction_end(),
/// #     SpiTransaction::transaction_start(),
/// #     SpiTransaction::write_vec(vec![0x2C]),
/// #     SpiTransaction::transaction_end(),
/// #     SpiTransaction::transaction_start(),
/// #     SpiTransaction::write(0x3B),
/// #     SpiTransaction::transaction_end(),
/// #     SpiTransaction::transaction_start(),
/// #     SpiTransaction::write_vec(vec![0b00001010]),
/// #     SpiTransaction::transaction_end(),
/// #     SpiTransaction::transaction_start(),
/// #     SpiTransaction::write(0x3C),
/// #     SpiTransaction::transaction_end(),
/// #     SpiTransaction::transaction_start(),
/// #     SpiTransaction::write_vec(vec![0b00000101]),
/// #     SpiTransaction::transaction_end(),
/// #     SpiTransaction::transaction_start(),
/// #     SpiTransaction::write(0x21),
/// #     SpiTransaction::transaction_end(),
/// #     SpiTransaction::transaction_start(),
/// #     SpiTransaction::write_vec(vec![0b01001000, 0x00]),
/// #     SpiTransaction::transaction_end(),
/// #     SpiTransaction::transaction_start(),
/// #     SpiTransaction::write(0x0F),
/// #     SpiTransaction::transaction_end(),
/// #     SpiTransaction::transaction_start(),
/// #     SpiTransaction::write_vec(vec![0x00, 0x00]),
/// #     SpiTransaction::transaction_end(),
/// #     SpiTransaction::transaction_start(),
/// #     SpiTransaction::write(0x11),
/// #     SpiTransaction::transaction_end(),
/// #     SpiTransaction::transaction_start(),
/// #     SpiTransaction::write_vec(vec![0b00000011]),
/// #     SpiTransaction::transaction_end(),
/// #     SpiTransaction::transaction_start(),
/// #     SpiTransaction::write(0x44),
/// #     SpiTransaction::transaction_end(),
/// #     SpiTransaction::transaction_start(),
/// #     SpiTransaction::write_vec(vec![0x00, 0x31]),
/// #     SpiTransaction::transaction_end(),
/// #     SpiTransaction::transaction_start(),
/// #     SpiTransaction::write(0x45),
/// #     SpiTransaction::transaction_end(),
/// #     SpiTransaction::transaction_start(),
/// #     SpiTransaction::write_vec(vec![0x00, 0x00, 0x2B, 0x01]),
/// #     SpiTransaction::transaction_end(),
/// #     SpiTransaction::transaction_start(),
/// #     SpiTransaction::write(0x4E),
/// #     SpiTransaction::transaction_end(),
/// #     SpiTransaction::transaction_start(),
/// #     SpiTransaction::write_vec(vec![0x00]),
/// #     SpiTransaction::transaction_end(),
/// #     SpiTransaction::transaction_start(),
/// #     SpiTransaction::write(0x4F),
/// #     SpiTransaction::transaction_end(),
/// #     SpiTransaction::transaction_start(),
/// #     SpiTransaction::write_vec(vec![0x00, 0x00]),
/// #     SpiTransaction::transaction_end(),
/// #     SpiTransaction::transaction_start(),
/// #     SpiTransaction::write(0x10),
/// #     SpiTransaction::transaction_end(),
/// #     SpiTransaction::transaction_start(),
/// #     SpiTransaction::write_vec(vec![0x01]),
/// #     SpiTransaction::transaction_end(),
/// # ]);
/// # let dc = PinMock::new(&[
/// #     PinTransaction::set(PinState::Low),
/// #     PinTransaction::set(PinState::High),
/// #     PinTransaction::set(PinState::Low),
/// #     PinTransaction::set(PinState::High),
/// #     PinTransaction::set(PinState::Low),
/// #     PinTransaction::set(PinState::High),
/// #     PinTransaction::set(PinState::Low),
/// #     PinTransaction::set(PinState::High),
/// #     PinTransaction::set(PinState::Low),
/// #     PinTransaction::set(PinState::High),
/// #     PinTransaction::set(PinState::Low),
/// #     PinTransaction::set(PinState::High),
/// #     PinTransaction::set(PinState::Low),
/// #     PinTransaction::set(PinState::High),
/// #     PinTransaction::set(PinState::Low),
/// #     PinTransaction::set(PinState::High),
/// #     PinTransaction::set(PinState::Low),
/// #     PinTransaction::set(PinState::High),
/// #     PinTransaction::set(PinState::Low),
/// #     PinTransaction::set(PinState::High),
/// #     PinTransaction::set(PinState::Low),
/// #     PinTransaction::set(PinState::High),
/// #     PinTransaction::set(PinState::Low),
/// #     PinTransaction::set(PinState::High),
/// #     PinTransaction::set(PinState::Low),
/// #     PinTransaction::set(PinState::High),
/// #     PinTransaction::set(PinState::Low),
/// #     PinTransaction::set(PinState::High),
/// #     PinTransaction::set(PinState::Low),
/// #     PinTransaction::set(PinState::High),
/// # ]);
/// # let rst = PinMock::new(&[
/// #     PinTransaction::set(PinState::Low),
/// #     PinTransaction::set(PinState::High),
/// # ]);
/// # let busy = PinMock::new(&[
/// #     PinTransaction::get(PinState::Low),
/// #     PinTransaction::get(PinState::Low),
/// # ]);
/// #
/// let interface = SpiInterface::new(spi, dc, rst, busy);
/// let display = Builder::new(interface)
///     .with_buffer(FRAMEBUFFER.take())
///     .init(&mut Delay)?;
/// #
/// # let interface = display.release();
/// # let (mut spi, mut dc, mut rst, mut busy) = interface.release();
/// # spi.done();
/// # dc.done();
/// # rst.done();
/// # busy.done();
/// #
/// # Ok::<(), Error<_>>(())
/// ```
#[derive(Debug)]
#[cfg_attr(feature = "defmt", derive(defmt::Format))]
pub struct Builder<I: Interface, INNER>
where
    INNER: DisplayInner,
{
    interface: I,
    inner: INNER,
}

/// Display which implements the [`DrawTarget`](embedded_graphics_core::draw_target::DrawTarget)
/// trait.
#[derive(Debug)]
#[cfg_attr(feature = "defmt", derive(defmt::Format))]
pub struct Display<I: Interface, INNER>
where
    INNER: DisplayInner,
{
    interface: I,
    inner: INNER,
}

/// The inner part of the display type which is switched out with the configuration.
pub trait DisplayInner {}

impl<I: Interface> Builder<I, NoBuffer> {
    /// Creates a new, empty builder without a framebuffer.
    pub const fn new(interface: I) -> Self {
        Self {
            interface,
            inner: NoBuffer,
        }
    }

    /// Consumes the builder, returning a new one which has exclusive access to a framebuffer to be
    /// used for transferring graphics data to the display device.
    pub fn with_buffer<'a>(self, buffer: &'a mut [u8; BUFFER_SIZE]) -> Builder<I, Buffer<'a>> {
        Builder {
            interface: self.interface,
            inner: Buffer(buffer),
        }
    }
}

impl<I: Interface, INNER> Display<I, INNER>
where
    INNER: DisplayInner,
{
    /// Consumes the display, releasing the interface that it uses.
    pub fn release(self) -> I {
        self.interface
    }
}

impl<I: Interface, INNER> OriginDimensions for Display<I, INNER>
where
    INNER: DisplayInner,
{
    fn size(&self) -> Size {
        Size::new(WIDTH.into(), HEIGHT.into())
    }
}
