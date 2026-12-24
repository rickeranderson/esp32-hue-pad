#pragma once
#include <stdbool.h>
#include <stdint.h>

// Times are monotonic milliseconds. One bit per physical key, starting at key 1.
enum { CORNERS = 0x101, REJOIN = 255, DEBOUNCE_MS = 18, COOLDOWN_MS = 250 };
typedef struct {
    unsigned raw, stable;
    int64_t changed[10], both_since, next_press;
    bool chord, fired;
} pad_t;

static inline unsigned pad_tick(pad_t *s, unsigned raw, int64_t now) {
    unsigned old = s->stable;
    for (int i=0; i<10; ++i) {
        unsigned bit = 1u << i;
        if ((s->raw ^ raw) & bit) s->changed[i] = now;
        if (now - s->changed[i] >= DEBOUNCE_MS)
            s->stable = (s->stable & ~bit) | (raw & bit);
    }
    s->raw = raw;
    unsigned pressed = s->stable & ~old & ~CORNERS;
    unsigned corners = s->stable & CORNERS;
    if (corners == CORNERS) {
        if ((old & CORNERS) != CORNERS) s->both_since = now;
        s->chord = true;
        if (!s->fired && (raw & CORNERS) == CORNERS && now-s->both_since >= 5000) {
            s->fired = true;
            return REJOIN;
        }
    } else if (!s->chord) {
        pressed |= old & ~s->stable & CORNERS;
    }
    if (!corners) s->chord = s->fired = false;
    if (!pressed || now < s->next_press) return 0;
    s->next_press = now + COOLDOWN_MS;
    return 1 + __builtin_ctz(pressed);
}

static inline int charge_pct(int mv) {
    const int v[] = {3300,3600,3700,3800,3900,4050,4200};
    const int pct[] = {0,10,25,50,70,90,100};
    if (mv <= v[0]) return 0;
    for (int i=1; i<7; ++i) {
        if (mv <= v[i]) {
            int span = v[i]-v[i-1];
            return pct[i-1]+((mv-v[i-1])*(pct[i]-pct[i-1])+span/2)/span;
        }
    }
    return 100;
}

static inline bool needs_charge(int mv, bool previous) {
    return mv <= 3600 || (previous && mv < 3750);
}
