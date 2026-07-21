mod error;

use core::fmt::Debug;

use embedded_hal::delay::DelayNs;
use embedded_hal::digital::{InputPin, OutputPin};
use embedded_hal::spi::SpiDevice;

use crate::interface::Interface;

pub use error::{SendCommandError, SpiError};

/// Duration of the active low reset pulse in µs.
const RESET_DURATION: u32 = 10_000;

/// Interface for sending commands to the display device through an SPI interface
///
/// The interface is also used for resetting the controller and for determining whether the display
/// device is busy or is ready to receive commands.
#[derive(Debug)]
#[cfg_attr(feature = "defmt", derive(defmt::Format))]
pub struct SpiInterface<SPI, DC, RST, BUSY>
where
    SPI: SpiDevice,
    DC: OutputPin,
    RST: OutputPin,
    BUSY: InputPin,
{
    /// The SPI device.
    spi: SPI,
    /// The D/C pin for 4-wire SPI.
    dc: DC,
    /// The reset pin. The pin is active low.
    rst: RST,
    /// The busy pin. The pin is active high.
    busy: BUSY,
}

impl<SPI, DC, RST, BUSY> SpiInterface<SPI, DC, RST, BUSY>
where
    SPI: SpiDevice,
    DC: OutputPin,
    RST: OutputPin,
    BUSY: InputPin,
{
    /// Creates a new interface to the SPI device that uses the specified general-purpose I/O pins.
    ///
    /// # Examples
    ///
    /// ```
    /// # use embedded_hal_mock::eh1::digital::Mock as PinMock;
    /// # use embedded_hal_mock::eh1::spi::Mock as SpiMock;
    /// use ssd1619a::interface::SpiInterface;
    /// #
    /// # let spi = SpiMock::new(&[]);
    /// # let dc = PinMock::new(&[]);
    /// # let rst = PinMock::new(&[]);
    /// # let busy = PinMock::new(&[]);
    ///
    /// let mut interface = SpiInterface::new(spi, dc, rst, busy);
    /// #
    /// # let (mut spi, mut dc, mut rst, mut busy) = interface.release();
    /// # spi.done();
    /// # dc.done();
    /// # rst.done();
    /// # busy.done();
    /// ```
    pub const fn new(spi: SPI, dc: DC, rst: RST, busy: BUSY) -> Self {
        Self { spi, dc, rst, busy }
    }

    /// Consumes the interface, releasing the SPI device and general-purpose I/O pins that it uses.
    pub fn release(self) -> (SPI, DC, RST, BUSY) {
        let Self { spi, dc, rst, busy } = self;

        (spi, dc, rst, busy)
    }
}

impl<SPI, DC, RST, BUSY> Interface for SpiInterface<SPI, DC, RST, BUSY>
where
    SPI: SpiDevice,
    DC: OutputPin,
    RST: OutputPin,
    BUSY: InputPin,
{
    type Error = SpiError<SPI::Error, DC::Error, RST::Error, BUSY::Error>;

    fn send_command(&mut self, command: u8, args: &[u8]) -> Result<(), Self::Error> {
        use SendCommandError::*;

        self.dc.set_low().map_err(Dc)?;
        self.spi.write(&[command]).map_err(Spi)?;
        self.dc.set_high().map_err(Dc)?;
        self.spi.write(args).map_err(Spi)?;

        Ok(())
    }

    fn reset(&mut self, delay_source: &mut impl DelayNs) -> Result<(), Self::Error> {
        self.rst.set_low().map_err(SpiError::Reset)?;
        delay_source.delay_us(RESET_DURATION);
        self.rst.set_high().map_err(SpiError::Reset)?;

        Ok(())
    }

    fn busy(&mut self) -> Result<bool, Self::Error> {
        let is_busy = !self.busy.is_low().map_err(SpiError::Busy)?;

        Ok(is_busy)
    }
}
