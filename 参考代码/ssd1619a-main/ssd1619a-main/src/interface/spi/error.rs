use core::convert::Infallible;

#[cfg(test)]
use embedded_hal_mock::eh1::MockError;
use thiserror::Error;

/// Error that occurs while communicating with the display device through an SPI interface.
#[derive(Error, Debug)]
#[cfg_attr(feature = "defmt", derive(defmt::Format))]
pub enum SpiError<SPI, DC, RST, BUSY> {
    /// Error that occurred while sending a command or its arguments to the display device.
    #[error("failed to send command")]
    SendCommand(#[from] SendCommandError<SPI, DC>),
    /// Error that occurred while setting the output level of the reset pin.
    #[error("unable to access output pin for reset")]
    Reset(RST),
    /// Error that occurred while getting the input level of the busy pin.
    #[error("unable to access input pin for busy")]
    Busy(BUSY),
}

/// Error that occurs while sending commands and data through an SPI interface.
#[derive(Error, Debug)]
#[cfg_attr(feature = "defmt", derive(defmt::Format))]
pub enum SendCommandError<SPI, DC> {
    /// Error that occurred while writing binary data to the MOSI pin of the SPI interface.
    #[error("unable to write to SPI bus")]
    Spi(SPI),
    /// Error that occurred while setting the output level of the D/C pin.
    #[error("unable to access D/C pin")]
    Dc(DC),
}

impl<SPI, DC, RST, BUSY> From<Infallible> for SpiError<SPI, DC, RST, BUSY> {
    fn from(x: Infallible) -> Self {
        match x {}
    }
}

#[cfg(test)]
impl<SPI, DC, RST, BUSY> From<MockError> for SpiError<SPI, DC, RST, BUSY> {
    fn from(_: MockError) -> Self {
        unimplemented!();
    }
}
