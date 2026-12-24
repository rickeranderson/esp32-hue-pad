#include <assert.h>
#include <stdio.h>
#include "../main/pad.h"

int main(void) {
    for (int k=1;k<=10;k++) {
        pad_t p={0};
        unsigned bit=1u<<(k-1);
        bool corner=bit & CORNERS;
        assert(!pad_tick(&p,bit,0));
        assert(!pad_tick(&p,0,6)); // bounce
        assert(!pad_tick(&p,bit,10));
        assert(pad_tick(&p,bit,28)==(corner?0:k));
        assert(!pad_tick(&p,bit,8000));
        assert(!pad_tick(&p,0,8100));
        assert(pad_tick(&p,0,8118)==(corner?k:0));
        assert(!pad_tick(&p,0,8500));
    }
    for (unsigned first=1;first<=256;first*=256) {
        pad_t s={0};
        assert(!pad_tick(&s,first,0));
        assert(!pad_tick(&s,first,20));
        assert(!pad_tick(&s,CORNERS,40));
        assert(!pad_tick(&s,CORNERS,60));
        assert(!pad_tick(&s,CORNERS,5059));
        assert(pad_tick(&s,CORNERS,5060)==REJOIN);
        assert(!pad_tick(&s,CORNERS,11000));
        assert(!pad_tick(&s,first,11001));
        assert(!pad_tick(&s,first,11021));
        assert(!pad_tick(&s,0,11022));
        assert(!pad_tick(&s,0,11042));
        assert(!s.chord);
        assert(!pad_tick(&s,CORNERS,12000));
        assert(!pad_tick(&s,CORNERS,12020));
        assert(!pad_tick(&s,0,13000));
        assert(!pad_tick(&s,0,13020));
        assert(!pad_tick(&s,0,19000));
    }
    pad_t p={0};
    assert(!pad_tick(&p,2,0));
    assert(pad_tick(&p,2,18)==2);
    assert(!pad_tick(&p,4,40));
    assert(!pad_tick(&p,4,58));
    assert(!pad_tick(&p,8,250));
    assert(pad_tick(&p,8,268)==4);
    assert(charge_pct(3200)==0 && charge_pct(3800)==50 && charge_pct(4300)==100);
    for (int v=3000;v<4500;v++) assert(charge_pct(v)<=charge_pct(v+1));
    assert(needs_charge(3600,false) && needs_charge(3749,true));
    assert(!needs_charge(3700,false) && !needs_charge(3750,true));
    puts("All input and battery checks passed");
}
