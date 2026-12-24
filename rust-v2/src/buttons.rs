const CORNERS: u16 = 1 | (1 << 8);
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Action {
    On(u8),
    Off,
    Rejoin,
}

#[derive(Default)]
pub struct Buttons {
    raw: u16,
    stable: u16,
    changed: [u64; 10],
    chord: bool,
    both_since: u64,
    fired: bool,
    next: u64,
}
impl Buttons {
    pub fn idle(&self) -> bool {
        self.raw | self.stable == 0
    }
    pub fn tick(&mut self, mask: u16, now: u64) -> Option<Action> {
        let old = self.stable;
        for (i, at) in self.changed.iter_mut().enumerate() {
            let bit = 1 << i;
            if (mask ^ self.raw) & bit != 0 {
                *at = now;
            }
            if now - *at >= 18 {
                self.stable = (self.stable & !bit) | (mask & bit);
            }
        }
        self.raw = mask;
        let mut pressed = self.stable & !old & !CORNERS;
        let corners = self.stable & CORNERS;
        // Corner keys fire on solo release. Any overlap suppresses both releases.
        if corners == CORNERS {
            if old & CORNERS != CORNERS {
                self.both_since = now;
            }
            self.chord = true;
            if !self.fired && mask & CORNERS == CORNERS && now - self.both_since >= 5000 {
                self.fired = true;
                return Some(Action::Rejoin);
            }
        } else if !self.chord {
            pressed |= old & !self.stable & CORNERS;
        }
        if corners == 0 {
            self.chord = false;
            self.fired = false;
        }
        if pressed == 0 || now < self.next {
            return None;
        }
        self.next = now + 250;
        let key = pressed.trailing_zeros() as u8 + 1;
        Some(if key == 10 {
            Action::Off
        } else {
            Action::On(key)
        })
    }
}
