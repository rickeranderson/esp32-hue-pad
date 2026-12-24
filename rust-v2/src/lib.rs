#![cfg_attr(target_os = "none", no_std)]
#![deny(unsafe_code)]
pub mod battery;
pub mod buttons;
#[cfg(target_os = "none")]
#[allow(unsafe_code)]
mod ffi;
pub mod network;

#[cfg(target_os = "none")]
fn run() -> ! {
    use battery::{Battery, cell_mv};
    use buttons::{Action, Buttons};
    use network::{Event, Network};
    let mut keys = Buttons::default();
    let mut radio = Network::default();
    let mut battery = Battery::default();
    let mut event = Event::Wake;
    loop {
        let now = ffi::now();
        radio.event(event, now);
        if event == Event::Joined {
            battery.joined();
        }
        match keys.tick(ffi::read(), now) {
            Some(Action::Rejoin) => radio.manual(now),
            Some(Action::On(key)) if radio.online => ffi::send(key, true),
            Some(Action::Off) if radio.online => ffi::send(11, false),
            _ => (),
        }
        if let Some(r) = radio.request(now) {
            radio.submitted(now, r, ffi::request(r));
        }
        if radio.online && now >= battery.due() {
            let samples = (0..16).map(|_| ffi::adc());
            if let Some((mask, data)) = battery.sample(now, cell_mv(samples))
                && ffi::report(mask, data)
            {
                battery.queued(now, data);
            }
        }
        // Block on GPIO or stack events between deadlines, scanning only during key activity.
        let mut deadline = radio.due();
        if radio.online {
            deadline = deadline.min(battery.due());
        }
        let wait = deadline
            .saturating_sub(ffi::now())
            .min(if keys.idle() { 60000 } else { 5 });
        event = ffi::wait(keys.idle(), wait as u32);
    }
}

#[cfg(test)]
mod tests;
