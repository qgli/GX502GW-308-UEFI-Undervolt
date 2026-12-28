#define main cold_suite
#include "simulate.c"
#undef main
#include "src/retained.h"

static void set_pair(Pair p){
    init(p.core);reg[CORE]=p.core;reg[RING]=p.ring;
}
static void untouched(Pair a){
    assert(!writes && !calls && reg[CORE]==a.core && reg[RING]==a.ring);
}
int main(void){
    const UINT32 v[]={0,SLOT_1,SLOT_2,SLOT_3,0x00000001,SLOT_2|1u,0xffffffffu,0xf8000000u};
    for(unsigned i=0;i<8;i++)for(unsigned j=0;j<8;j++)for(int k=-1;k<=4;k++){
        Pair p={v[i],v[j]};set_pair(p);
        int ok=(k>=1 && k<=3 && (int)i==k && i==j);
        assert(retained_verified(p,k)==ok);untouched(p);
        if(!ok){assert(clear_retained(p,k)==UNCONFIRMED);untouched(p);}
    }
    for(unsigned i=1;i<=3;i++){
        Pair p={v[i],v[i]};
        set_pair(p);assert(retained_verified(p,i));untouched(p);
        unsigned readlen=ops;
        set_pair(p);assert(clear_retained(p,i)==AT_ZERO);
        assert(writes==2 && reg[CORE]==0 && reg[RING]==0 && calls==0);
        unsigned n=ops;
        for(unsigned t=1;t<=n;t++){
            set_pair(p);drop=t;assert(clear_retained(p,i)!=AT_ZERO);
            if(t<=readlen)untouched(p);
            set_pair(p);late=t;assert(clear_retained(p,i)!=AT_ZERO);
            if(t<=readlen)untouched(p);
            set_pair(p);deny=t;assert(clear_retained(p,i)!=AT_ZERO);
            if(t<=readlen)untouched(p);
        }
        set_pair(p);locked=1;assert(clear_retained(p,i)==UNCONFIRMED);untouched(p);
        set_pair(p);stuck=1;assert(clear_retained(p,i)==RESET_FAILED);
        for(unsigned d=0;d<=2;d+=2){
            set_pair(p);caps[d]=0x300;assert(clear_retained(p,i)==UNCONFIRMED);untouched(p);
            for(unsigned bit=0;bit<32;bit++){
                set_pair(p);reg[d]^=1u<<bit;assert(clear_retained(p,i)==UNCONFIRMED);assert(!writes);
                Pair x={p.core^(1u<<bit),p.ring^(1u<<bit)};
                set_pair(x);assert(clear_retained(x,i)==UNCONFIRMED);untouched(x);
            }
        }
        for(unsigned k=0;k<=3;k++){
            set_pair(p);
            if(k==i){assert(retained_verified(p,i));untouched(p);continue;}
            assert(clear_retained(p,i)==AT_ZERO);
            want=v[k];Transfer r=run_choice('0'+k,v[k],1,returned);
            ok(r);assert(calls==1 && writes==(k?6u:2u));
        }
    }
    printf("PASS: %u retained-state simulations. All fixed presets, mismatch, invalid profile, drift, caps, locks, write failure, reset, switch and unchanged handoff.\n",tests);
    return 0;
}
