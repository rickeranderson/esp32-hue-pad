// Equal divider. Ignore failed conversions (zero) and clamp at the curve ends.
pub fn cell_mv(samples: impl Iterator<Item = u32>) -> Option<u32> {
    let (sum, count) = samples
        .filter(|v| (1..=3300).contains(v))
        .take(16)
        .fold((0, 0), |(s, n), v| (s + v, n + 1));
    (sum * 2u32).checked_div(count)
}
const CURVE: [(u32, u32); 7] = [
    (3300, 0),
    (3600, 10),
    (3700, 25),
    (3800, 50),
    (3900, 70),
    (4050, 90),
    (4200, 100),
];
pub fn percent(mv: u32) -> u8 {
    if mv <= CURVE[0].0 {
        return 0;
    }
    for pair in CURVE.windows(2) {
        let (v, p) = pair[0];
        let (end, q) = pair[1];
        if mv <= end {
            return (p + ((mv - v) * (q - p) + (end - v) / 2) / (end - v)) as u8;
        }
    }
    100
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Reading {
    pub decivolts: u8,
    pub half_percent: u8,
    pub low: bool,
}
#[derive(Default)]
pub struct Battery {
    low: bool,
    last: Option<Reading>,
    due: u64,
    refresh: u64,
}
impl Battery {
    pub fn joined(&mut self) {
        self.due = 0;
        self.refresh = 0;
    }
    pub fn due(&self) -> u64 {
        self.due
    }
    pub fn sample(&mut self, now: u64, mv: Option<u32>) -> Option<(u8, Reading)> {
        self.due = now + 60000;
        let mv = mv?;
        self.low = mv <= 3600 || (self.low && mv < 3750);
        let r = Reading {
            decivolts: ((mv + 50) / 100) as u8,
            half_percent: percent(mv) * 2,
            low: self.low,
        };
        let mask = match self.last {
            Some(old) if now < self.refresh => {
                u8::from(old.decivolts != r.decivolts)
                    | (u8::from(old.half_percent != r.half_percent) << 1)
                    | (u8::from(old.low != r.low) << 2)
            }
            _ => 7,
        };
        (mask != 0).then_some((mask, r))
    }
    // A rejected report must remain eligible on the next sample.
    pub fn queued(&mut self, now: u64, r: Reading) {
        self.last = Some(r);
        if now >= self.refresh {
            self.refresh = now + 900000;
        }
    }
}
