#include <stdint.h>
#include <stdio.h>
#include <assert.h>
typedef uint32_t UINT32;
#include "src/presets.h"
static int xfer(unsigned,unsigned,UINT32,UINT32*);
static int unlocked_now(void);
#include "src/transaction.h"
static unsigned ops,drop,late,deny,ignore,stuck,locked,calls,writes,tests;
static UINT32 reg[3],caps[3],want;
static int unlocked_now(void){return !locked;}
static int xfer(unsigned d,unsigned op,UINT32 v,UINT32 *out){
    ++ops;
    assert((d==CORE||d==RING) && (op==CAPS||op==QUERY||op==APPLY));
    assert(!v || (is_target(v)&&v==want&&op==APPLY));
    if(ops==drop)return 0;
    if(op==CAPS)*out=caps[d];
    if(op==QUERY)*out=reg[d];
    if(op==APPLY){writes++;if(ops!=ignore && !(stuck&&!v))reg[d]=v;*out=0;}
    if(ops==deny)locked=1;
    return ops!=late;
}
static void returned(Pair r){
    assert(!locked && both_are(r,want) && reg[CORE]==want && reg[RING]==want);
    calls++;assert(calls==1);
}
static void init(UINT32 v){
    drop=late=deny=locked=calls=ops=stuck=ignore=writes=0;
    reg[0]=reg[2]=0; caps[0]=caps[2]=1024;want=v;tests++;
}
static void ok(Transfer t){
    assert(!reg[0]&&!reg[2]);assert(!t.touched||t.restored);
    assert(t.handed==(int)calls);
}
int main(void){
    UINT32 jobs[]={0,SLOT_1,SLOT_2,SLOT_3};
    int n[]={0,TICKS_1,TICKS_2,TICKS_3};
    for(unsigned j=0;j<4;j++){
        unsigned k='0'+j; UINT32 v=jobs[j];
        assert(preset_for(k)==v && v==((UINT32)-n[j]<<21));
        init(v);Transfer r=run_choice(k,v,1,returned);ok(r);
        assert(calls==1 && writes==(j?4:0));unsigned len=ops;
        init(v);ok(run_choice(k,v,0,returned));assert(!calls&&!writes);
        init(v);ok(run_choice(k,v^1,1,returned));assert(!calls&&!writes);
        init(v);locked=1;ok(run_choice(k,v,1,returned));assert(!calls&&!writes);
        for(unsigned i=1;i<=len;i++){
            init(v);drop=i;ok(run_choice(k,v,1,returned));
            init(v);late=i;ok(run_choice(k,v,1,returned));
            init(v);deny=i;ok(run_choice(k,v,1,returned));
            init(v);ignore=i;ok(run_choice(k,v,1,returned));
        }
        for(unsigned d=0;d<3;d+=2){
            for(int b=0;b<32;b++){
                init(v);reg[d]=1u<<b;run_choice(k,v,1,returned);
                assert(!calls&&!writes&&reg[d]==(1u<<b));
            }
            for(int a=0;a<4;a++){
                init(v);caps[d]=(a<<8)|45;ok(run_choice(k,v,1,returned));assert(!calls&&!writes);
            }
        }
        if(j){init(v);stuck=1;r=run_choice(k,v,1,returned);assert(r.touched&&!r.restored);}
    }
    for(unsigned i=0;i<256;i++)if(i<'0'||i>'3'){
        init(0);ok(run_choice(i,0,1,returned));assert(!calls&&!writes);
    }
    printf("PASS: %u simulated transactions including 4 menu choices, abort, read errors, partial writes, locks, return and rollback failure.\n",tests);
    return 0;
}
