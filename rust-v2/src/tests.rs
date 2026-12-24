use crate::battery::{Battery, cell_mv, percent};
use crate::buttons::{Action, Buttons};
use crate::network::{Event, Network, Request};

#[test]
fn ten_keys_and_bounce() {
    for i in 0..10 {
        let mut keys = Buttons::default();
        let bit = 1 << i;
        let corner = i == 0 || i == 8;
        let action = Some(if i == 9 {
            Action::Off
        } else {
            Action::On(i + 1)
        });
        assert_eq!(keys.tick(bit, 0), None);
        assert_eq!(keys.tick(0, 5), None);
        assert_eq!(keys.tick(bit, 10), None);
        assert_eq!(keys.tick(bit, 27), None);
        assert_eq!(keys.tick(bit, 28), if corner { None } else { action });
        assert_eq!(keys.tick(bit, 8000), None);
        assert_eq!(keys.tick(0, 8100), None);
        assert_eq!(keys.tick(0, 8118), if corner { action } else { None });
        assert!(keys.idle());
    }
}
#[test]
fn recovery_and_cancel() {
    for first in [1, 256] {
        for hold in [4999, 5000] {
            let mut keys = Buttons::default();
            for (m, t) in [(first, 0), (first, 20), (257, 40), (257, 60)] {
                assert_eq!(keys.tick(m, t), None);
            }
            let end = hold + 60;
            assert_eq!(
                keys.tick(257, end),
                (hold >= 5000).then_some(Action::Rejoin)
            );
            for (m, t) in [
                (first, end + 1),
                (first, end + 25),
                (0, end + 26),
                (0, end + 50),
            ] {
                assert_eq!(keys.tick(m, t), None);
            }
            assert!(keys.idle());
        }
    }
}
#[test]
fn cooldown_boundary() {
    let mut keys = Buttons::default();
    for (mask, t, expected) in [
        (2, 0, None),
        (2, 18, Some(Action::On(2))),
        (4, 249, None),
        (4, 267, None),
        (0, 300, None),
        (0, 318, None),
        (512, 400, None),
        (512, 418, Some(Action::Off)),
    ] {
        assert_eq!(keys.tick(mask, t), expected);
    }
    let mut keys = Buttons::default();
    keys.tick(2, 0);
    keys.tick(2, 18);
    keys.tick(4, 250);
    assert_eq!(keys.tick(4, 268), Some(Action::On(3)));
}
#[test]
fn adc_and_battery() {
    assert_eq!(cell_mv([0, 0].into_iter()), None);
    assert_eq!(cell_mv([0, 1800, 2000].into_iter()), Some(3800));
    assert_eq!(percent(3800), 50);
    assert_eq!(percent(4250), 100);
    let mut b = Battery::default();
    let (mask, v) = b.sample(0, Some(3600)).unwrap();
    assert_eq!(mask, 7);
    assert!(v.low);
    assert!(b.sample(60000, Some(3600)).is_some()); // failed queue
    b.queued(60000, v);
    assert!(b.sample(120000, Some(3600)).is_none());
    assert_eq!(b.sample(960000, Some(3600)).unwrap().0, 7);
    assert!(b.sample(1020000, Some(3749)).unwrap().1.low);
    assert!(!b.sample(1080000, Some(3750)).unwrap().1.low);
    b.joined();
    assert_eq!(b.due(), 0);
}
#[test]
fn recover_only_on_sustained_failures() {
    let mut n = Network::default();
    n.event(Event::Joined, 0);
    for t in [100, 200, 300, 400, 7500, 9500, 11500] {
        n.event(Event::Miss, t);
    }
    assert_eq!(n.request(13499), None);
    n.event(Event::Miss, 13500);
    assert_eq!(n.request(13500), Some(Request::Rejoin));
    n.submitted(13500, Request::Rejoin, true);
    assert!(!n.online);
    assert_eq!(n.request(43500), Some(Request::Init));
    n.event(Event::Joined, 43501);
    assert_eq!(n.request(50000), None);
    n.manual(50001);
    assert_eq!(n.request(50001), Some(Request::Rejoin));
}
#[test]
fn join_backoff() {
    let mut n = Network::default();
    for i in 0..11 {
        let t = 5000 * i;
        n.event(Event::SteerFailed, t);
        assert_eq!(n.due() - t, if i < 10 { 3000 } else { 60000 });
    }
    n.manual(50001);
    assert_eq!(n.request(50001), Some(Request::Steer));
    n.event(Event::Joined, 50002);
    assert!(n.online);
    n.event(Event::Left, 50003);
    assert!(!n.online);
    assert_eq!(n.due(), 80003);
}

#[test]
#[ignore = "requires native-v2 reference trace, see README"]
fn reference_trace() {
    let mut b = Buttons::default();
    let mut battery = Battery::default();
    let data = std::fs::read_to_string("target/reference.txt").unwrap();
    assert_eq!(data.lines().count(), 100000);
    for row in data.lines() {
        let v: Vec<u32> = row.split_whitespace().map(|s| s.parse().unwrap()).collect();
        let key = match b.tick(v[1] as u16, v[0].into()) {
            None => 0,
            Some(Action::Rejoin) => 255,
            Some(Action::On(ep)) => u32::from(ep),
            Some(Action::Off) => 10,
        };
        assert_eq!(key, v[2], "{row}");
        let reading = battery.sample(v[0].into(), Some(v[3])).unwrap().1;
        assert_eq!(u32::from(reading.half_percent / 2), v[4]);
        assert_eq!(u32::from(reading.low), v[5]);
    }
}
