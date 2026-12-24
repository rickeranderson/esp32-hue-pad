// Generate deterministic input/output rows using the unmodified C implementation.
#include "../../native-v2/main/pad.h"
#include <stdio.h>
int main(void) {
    pad_t pad={0};
    uint32_t rng=13, mask=0;
    bool low=false;
    for (unsigned i=0;i<100000;i++) {
        rng=rng*1664525u+1013904223u;
        if (i%10000<1200) mask=CORNERS;
        else if ((rng>>24)<20) mask ^= 1u << ((rng>>12)%10);
        int mv=3100+(rng%1250);
        unsigned key=pad_tick(&pad,mask,i*5);
        low=needs_charge(mv,low);
        printf("%u %u %u %d %d %d\n",i*5,mask,key,mv,charge_pct(mv),low);
    }
    return 0;
}
