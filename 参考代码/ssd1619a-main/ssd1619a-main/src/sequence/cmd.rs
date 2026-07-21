use bilge::prelude::*;

use crate::interface::Interface;

use super::{HEIGHT, MAX_X_BYTES, MAX_Y_BITS};

pub enum Command<'a> {
    SoftReset,
    SetAnalogBlock,
    SetDigitalBlock,
    SetDriverOutput(u16, ScanDirection),
    SetDummyLinePeriod,
    SetGateLineWidth,
    SetBorderWaveform,
    SetDisplayUpdateOptions,
    SetScanStartPosition(u16),
    SetDataEntryMode(DataEntryMode),
    SetXStartEndPosition(u8, u8),
    SetYStartEndPosition(u16, u16),
    SetXAddressCounter(u8),
    SetYAddressCounter(u16),
    WriteRam(&'a [u8]),
    SetDisplayUpdateSequence,
    MasterActivation,
    DeepSleep(DeepSleepMode),
}

#[repr(u8)]
#[expect(dead_code)]
pub enum DeepSleepMode {
    NoSleep,
    PreserveRam,
    UltraLowPower,
}

#[repr(u8)]
#[expect(dead_code)]
pub enum ScanDirection {
    TopDown,
    BottomUp,
}

#[bitsize(3)]
#[derive(FromBits)]
pub struct DataEntryMode {
    delta_x: AddressDelta,
    delta_y: AddressDelta,
    order: AddressOrder,
}

#[bitsize(1)]
#[derive(FromBits)]
pub enum AddressDelta {
    Decrement,
    Increment,
}

#[bitsize(1)]
#[derive(FromBits)]
pub enum AddressOrder {
    RowMajor,
    ColumnMajor,
}

impl Command<'_> {
    pub fn execute<I: Interface>(self, interface: &mut I) -> Result<(), I::Error> {
        match self {
            Self::SoftReset => interface.send_command(0x12, &[]),
            Self::SetAnalogBlock => interface.send_command(0x74, &[0x54]),
            Self::SetDigitalBlock => interface.send_command(0x7E, &[0x3B]),
            Self::SetDriverOutput(length, dir) => {
                let [lower, upper] = (length.clamp(16, HEIGHT) - 1).to_le_bytes();

                interface.send_command(0x01, &[lower, upper, dir as u8])
            }
            Self::SetDummyLinePeriod => interface.send_command(0x3A, &[0x2C]),
            Self::SetGateLineWidth => interface.send_command(0x3B, &[0b00001010]),
            Self::SetBorderWaveform => interface.send_command(0x3C, &[0b00000101]),
            Self::SetDisplayUpdateOptions => interface.send_command(0x21, &[0b01001000, 0x00]),
            Self::SetScanStartPosition(start) => {
                let start = start.clamp(0, MAX_Y_BITS).to_le_bytes();

                interface.send_command(0x0F, start.as_slice())
            }
            Self::SetDataEntryMode(mode) => interface.send_command(0x11, &[mode.value.into()]),
            Self::SetXStartEndPosition(start, end) => {
                let start = start.clamp(0, MAX_X_BYTES);
                let end = end.clamp(0, MAX_X_BYTES);

                interface.send_command(0x44, &[start, end])
            }
            Self::SetYStartEndPosition(start, end) => {
                let start = start.clamp(0, MAX_Y_BITS).to_le_bytes();
                let end = end.clamp(0, MAX_Y_BITS).to_le_bytes();

                interface.send_command(0x45, [start, end].as_flattened())
            }
            Self::SetXAddressCounter(index) => {
                let index = index.clamp(0, MAX_X_BYTES);

                interface.send_command(0x4E, &[index])
            }
            Self::SetYAddressCounter(index) => {
                let index = index.clamp(0, MAX_Y_BITS).to_le_bytes();

                interface.send_command(0x4F, index.as_slice())
            }
            Self::WriteRam(bytes) => interface.send_command(0x24, bytes),
            Self::SetDisplayUpdateSequence => interface.send_command(0x22, &[0xF7]),
            Self::MasterActivation => interface.send_command(0x20, &[]),
            Self::DeepSleep(mode) => interface.send_command(0x10, &[mode as u8]),
        }
    }
}
