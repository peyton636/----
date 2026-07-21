//! Platform-agnostic driver for electrophoretic display devices which use the **SSD1619A** display
//! controller; this crate is compatible with `no_std` and provides an interface that is applicable
//! to embedded devices.
//!
//! # Example of drawing a single frame
//!
//! ```
//! # use embedded_hal::spi;
//! # use embedded_hal_mock::eh1::MockError;
//! # use embedded_hal_mock::eh1::delay::NoopDelay as Delay;
//! # use embedded_hal_mock::eh1::digital::Mock as PinMock;
//! # use embedded_hal_mock::eh1::digital::State as PinState;
//! # use embedded_hal_mock::eh1::digital::Transaction as PinTransaction;
//! # use embedded_hal_mock::eh1::spi::Mock as SpiMock;
//! # use embedded_hal_mock::eh1::spi::Transaction as SpiTransaction;
//! # use embedded_graphics::geometry::{Size, Point};
//! # use embedded_graphics::pixelcolor::BinaryColor;
//! # use embedded_graphics::primitives::{Primitive, PrimitiveStyleBuilder, Rectangle};
//! # use embedded_graphics::Drawable;
//! # use ssd1619a::error::Error;
//! # use ssd1619a::interface::SpiError;
//! use ssd1619a::interface::SpiInterface;
//! use ssd1619a::{BUFFER_SIZE, Builder};
//! # use static_cell::ConstStaticCell;
//!
//! static FRAMEBUFFER: ConstStaticCell<[u8; BUFFER_SIZE]> = ConstStaticCell::new([0x00; _]);
//!
//! # let mut graphics = Vec::with_capacity(15000);
//! # graphics.extend([0x00; 2000]);
//! # graphics.extend([0xFF; 11000]);
//! # graphics.extend([0x00; 2000]);
//! #
//! # let spi = SpiMock::new(&[
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write(0x12),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write_vec(vec![]),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write(0x74),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write_vec(vec![0x54]),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write(0x7E),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write_vec(vec![0x3B]),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write(0x01),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write_vec(vec![0x2B, 0x01, 0x00]),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write(0x3A),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write_vec(vec![0x2C]),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write(0x3B),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write_vec(vec![0b00001010]),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write(0x3C),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write_vec(vec![0b00000101]),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write(0x21),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write_vec(vec![0b01001000, 0x00]),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write(0x0F),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write_vec(vec![0x00, 0x00]),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write(0x11),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write_vec(vec![0b00000011]),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write(0x44),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write_vec(vec![0x00, 0x31]),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write(0x45),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write_vec(vec![0x00, 0x00, 0x2B, 0x01]),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write(0x4E),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write_vec(vec![0x00]),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write(0x4F),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write_vec(vec![0x00, 0x00]),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write(0x10),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write_vec(vec![0x01]),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write(0x24),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write_vec(graphics),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write(0x22),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write_vec(vec![0xF7]),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write(0x20),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write_vec(vec![]),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write(0x10),
//! #     SpiTransaction::transaction_end(),
//! #     SpiTransaction::transaction_start(),
//! #     SpiTransaction::write_vec(vec![0x01]),
//! #     SpiTransaction::transaction_end(),
//! # ]);
//! # let dc = PinMock::new(&[
//! #     PinTransaction::set(PinState::Low),
//! #     PinTransaction::set(PinState::High),
//! #     PinTransaction::set(PinState::Low),
//! #     PinTransaction::set(PinState::High),
//! #     PinTransaction::set(PinState::Low),
//! #     PinTransaction::set(PinState::High),
//! #     PinTransaction::set(PinState::Low),
//! #     PinTransaction::set(PinState::High),
//! #     PinTransaction::set(PinState::Low),
//! #     PinTransaction::set(PinState::High),
//! #     PinTransaction::set(PinState::Low),
//! #     PinTransaction::set(PinState::High),
//! #     PinTransaction::set(PinState::Low),
//! #     PinTransaction::set(PinState::High),
//! #     PinTransaction::set(PinState::Low),
//! #     PinTransaction::set(PinState::High),
//! #     PinTransaction::set(PinState::Low),
//! #     PinTransaction::set(PinState::High),
//! #     PinTransaction::set(PinState::Low),
//! #     PinTransaction::set(PinState::High),
//! #     PinTransaction::set(PinState::Low),
//! #     PinTransaction::set(PinState::High),
//! #     PinTransaction::set(PinState::Low),
//! #     PinTransaction::set(PinState::High),
//! #     PinTransaction::set(PinState::Low),
//! #     PinTransaction::set(PinState::High),
//! #     PinTransaction::set(PinState::Low),
//! #     PinTransaction::set(PinState::High),
//! #     PinTransaction::set(PinState::Low),
//! #     PinTransaction::set(PinState::High),
//! #     PinTransaction::set(PinState::Low),
//! #     PinTransaction::set(PinState::High),
//! #     PinTransaction::set(PinState::Low),
//! #     PinTransaction::set(PinState::High),
//! #     PinTransaction::set(PinState::Low),
//! #     PinTransaction::set(PinState::High),
//! #     PinTransaction::set(PinState::Low),
//! #     PinTransaction::set(PinState::High),
//! # ]);
//! # let rst = PinMock::new(&[
//! #     PinTransaction::set(PinState::Low),
//! #     PinTransaction::set(PinState::High),
//! #     PinTransaction::set(PinState::Low),
//! #     PinTransaction::set(PinState::High),
//! # ]);
//! # let busy = PinMock::new(&[
//! #     PinTransaction::get(PinState::Low),
//! #     PinTransaction::get(PinState::Low),
//! #     PinTransaction::get(PinState::Low),
//! #     PinTransaction::get(PinState::Low),
//! #     PinTransaction::get(PinState::Low),
//! # ]);
//! #
//! let interface = SpiInterface::new(spi, dc, rst, busy);
//! let mut display = Builder::new(interface)
//!     .with_buffer(FRAMEBUFFER.take())
//!     .init(&mut Delay)?;
//!
//! let style = PrimitiveStyleBuilder::new()
//!     .fill_color(BinaryColor::On) // Black
//!     .build();
//!
//! Rectangle::new(Point::new(0, 40), Size::new(400, 220))
//!     .into_styled(style)
//!     .draw(&mut display)?;
//!
//! display.update(&mut Delay)?;
//! #
//! # let interface = display.release();
//! # let (mut spi, mut dc, mut rst, mut busy) = interface.release();
//! # spi.done();
//! # dc.done();
//! # rst.done();
//! # busy.done();
//! #
//! # Ok::<(), Error<_>>(())
//! ```

#![no_std]
#![warn(missing_docs)]
#![warn(missing_debug_implementations)]
#![warn(missing_copy_implementations)]

mod display;
mod sequence;

pub mod error;
pub mod interface;

pub use display::*;

/// The display width in pixels.
const WIDTH: u16 = 400;

/// The display height in pixels.
const HEIGHT: u16 = 300;
