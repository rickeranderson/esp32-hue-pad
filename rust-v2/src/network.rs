#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Event {
    Wake,
    Initialize,
    Steer,
    Joined,
    Failed,
    SteerFailed,
    Left,
    Lost,
    Miss,
}
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Request {
    Init,
    Steer,
    Rejoin,
}

#[derive(Default)]
pub struct Network {
    pub online: bool,
    pending: Option<(u64, Request)>,
    retries: u32,
    misses: u32,
    first: u64,
    last: u64,
}
impl Network {
    pub fn event(&mut self, e: Event, now: u64) {
        use Event::*;
        match e {
            Wake => (),
            Initialize => self.pending = Some((now, Request::Init)),
            Steer => self.pending = Some((now, Request::Steer)),
            Joined => {
                *self = Self {
                    online: true,
                    ..Self::default()
                }
            }
            Failed | SteerFailed => {
                self.online = false;
                self.retries = self.retries.saturating_add(1);
                let delay = if self.retries <= 10 { 3000 } else { 60000 };
                let retry = if e == SteerFailed {
                    Request::Steer
                } else {
                    Request::Init
                };
                self.pending = Some((now + delay, retry));
            }
            Left => {
                self.online = false;
                self.pending = Some((now + 30000, Request::Init));
            }
            Lost if self.online => self.manual(now),
            Miss if self.online => {
                // Collapse a rapid burst of retries into one failed poll.
                if now - self.last > 6500 {
                    self.misses = 0;
                }
                if self.misses == 0 || now - self.last >= 2000 {
                    if self.misses == 0 {
                        self.first = now;
                    }
                    self.last = now;
                    self.misses += 1;
                    if self.misses >= 4 && now - self.first >= 6000 {
                        self.manual(now);
                    }
                }
            }
            Lost | Miss => (),
        }
    }
    pub fn manual(&mut self, now: u64) {
        if self.online {
            self.pending = Some((now, Request::Rejoin));
        } else if let Some((due, _)) = &mut self.pending {
            *due = now;
        }
    }
    pub fn due(&self) -> u64 {
        self.pending.map_or(u64::MAX, |p| p.0)
    }
    pub fn request(&self, now: u64) -> Option<Request> {
        self.pending.filter(|p| now >= p.0).map(|p| p.1)
    }
    pub fn submitted(&mut self, now: u64, r: Request, ok: bool) {
        if !ok {
            self.pending = Some((now + 5000, r));
            return;
        }
        self.pending = None;
        if r == Request::Rejoin {
            self.online = false;
            self.misses = 0;
            self.pending = Some((now + 30000, Request::Init));
        }
    }
}
