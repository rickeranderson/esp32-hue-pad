//! Only unsafe boundary. C owns all SDK handles and FreeRTOS objects.
//! Invoked from app_main after initialization, never from an IRQ or radio callback.
//! All arguments are copied scalars. See main/bridge.h for the matching ABI.
use crate::{
    battery::Reading,
    network::{Event, Request},
};
unsafe extern "C" {
    fn abort() -> !;
    fn pad_ms() -> u64;
    fn pad_wait(arm: bool, timeout: u32) -> u32;
    fn pad_read() -> u16;
    fn pad_adc_mv() -> u32;
    fn pad_send(endpoint: u8, on: bool);
    fn pad_commission(steer: bool) -> bool;
    fn pad_rejoin() -> bool;
    fn pad_report(mask: u8, volts: u8, pct: u8, alarm: u32) -> bool;
}

#[panic_handler]
fn panic(_: &core::panic::PanicInfo) -> ! {
    unsafe { abort() }
}

// SAFETY: unique symbol called once by the ESP-IDF main task.
#[unsafe(no_mangle)]
pub extern "C" fn pad_run() -> ! {
    super::run()
}

pub fn now() -> u64 {
    unsafe { pad_ms() }
}
pub fn read() -> u16 {
    unsafe { pad_read() }
}
pub fn adc() -> u32 {
    unsafe { pad_adc_mv() }
}
pub fn send(endpoint: u8, on: bool) {
    unsafe { pad_send(endpoint, on) }
}
pub fn request(r: Request) -> bool {
    unsafe {
        match r {
            Request::Rejoin => pad_rejoin(),
            Request::Steer => pad_commission(true),
            Request::Init => pad_commission(false),
        }
    }
}
pub fn report(mask: u8, r: Reading) -> bool {
    unsafe { pad_report(mask, r.decivolts, r.half_percent, r.low.into()) }
}
pub fn wait(arm: bool, timeout: u32) -> Event {
    match unsafe { pad_wait(arm, timeout) } {
        1 => Event::Initialize,
        2 => Event::Steer,
        3 => Event::Joined,
        4 => Event::Failed,
        5 => Event::Left,
        6 => Event::Lost,
        7 => Event::Miss,
        8 => Event::SteerFailed,
        _ => Event::Wake,
    }
}
