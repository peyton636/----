//! Interface types for various communication protocols.

mod spi;

use core::fmt::Debug;

use embedded_hal::delay::DelayNs;

pub use spi::{SendCommandError, SpiError, SpiInterface};

/// Interface for sending commands to the display device.
///
/// The interface is also used for resetting the controller and for determining whether the display
/// device is busy or is ready to receive commands.
pub trait Interface {
    /// Error type describing which part of the interface causes a given failure.
    type Error: Debug;

    /// Sends a command, followed by zero or more bytes of data as its arguments, to the controller.
    fn send_command(&mut self, command: u8, args: &[u8]) -> Result<(), Self::Error>;

    /// Resets the controller on the display device without clearing its random-access memory.
    fn reset(&mut self, delay_source: &mut impl DelayNs) -> Result<(), Self::Error>;

    /// Checks whether the controller on the display device has asserted the busy pin.
    fn busy(&mut self) -> Result<bool, Self::Error>;
}
