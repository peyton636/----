mod cmd;

use self::cmd::*;
use embedded_hal::delay::DelayNs;

use crate::interface::Interface;
use crate::{HEIGHT, WIDTH};

/// The maximum _x_-address in bytes.
const MAX_X_BYTES: u8 = (WIDTH as u32 / u8::BITS - 1) as u8;

/// The maximum _y_-address in bits.
const MAX_Y_BITS: u16 = HEIGHT - 1;

pub struct WakeUp;
pub struct FullReset;
pub struct SetFullRefresh;
pub struct WriteRam<'a>(pub &'a [u8]);
pub struct UpdateDisplay;
pub struct DeepSleep;

impl WakeUp {
    pub fn execute<I: Interface>(
        self,
        interface: &mut I,
        delay_source: &mut impl DelayNs,
    ) -> Result<(), I::Error> {
        interface.reset(delay_source)?;

        while interface.busy()? {}

        Ok(())
    }
}

impl FullReset {
    pub fn execute<I: Interface>(
        self,
        interface: &mut I,
        delay_source: &mut impl DelayNs,
    ) -> Result<(), I::Error> {
        interface.reset(delay_source)?;

        Command::SoftReset.execute(interface)?;

        while interface.busy()? {}

        Ok(())
    }
}

impl SetFullRefresh {
    pub fn execute<I: Interface>(self, interface: &mut I) -> Result<(), I::Error> {
        let commands = [
            Command::SetAnalogBlock,
            Command::SetDigitalBlock,
            Command::SetDriverOutput(HEIGHT, ScanDirection::TopDown),
            Command::SetDummyLinePeriod,
            Command::SetGateLineWidth,
            Command::SetBorderWaveform,
            Command::SetDisplayUpdateOptions,
            Command::SetScanStartPosition(0),
            Command::SetDataEntryMode(DataEntryMode::new(
                AddressDelta::Increment,
                AddressDelta::Increment,
                AddressOrder::RowMajor,
            )),
            Command::SetXStartEndPosition(0, MAX_X_BYTES),
            Command::SetYStartEndPosition(0, MAX_Y_BITS),
            Command::SetXAddressCounter(0),
            Command::SetYAddressCounter(0),
        ];

        for command in commands {
            command.execute(interface)?;
        }

        while interface.busy()? {}

        Ok(())
    }
}

impl WriteRam<'_> {
    pub fn execute<I: Interface>(self, interface: &mut I) -> Result<(), I::Error> {
        Command::WriteRam(self.0).execute(interface)?;

        while interface.busy()? {}

        Ok(())
    }
}

impl UpdateDisplay {
    pub fn execute<I: Interface>(self, interface: &mut I) -> Result<(), I::Error> {
        let commands = [Command::SetDisplayUpdateSequence, Command::MasterActivation];

        for command in commands {
            command.execute(interface)?;
        }

        while interface.busy()? {}

        Ok(())
    }
}

impl DeepSleep {
    pub fn execute<I: Interface>(self, interface: &mut I) -> Result<(), I::Error> {
        Command::DeepSleep(DeepSleepMode::PreserveRam).execute(interface)
    }
}
