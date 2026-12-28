typedef struct { UINT32 core,ring; } Pair;

static int get_pair(Pair *r){
    UINT32 x=0,y=0;
    int a=xfer(CORE,QUERY,0,&x);
    int b=xfer(RING,QUERY,0,&y);
    if(!a || !b) return 0;
    r->core=x; r->ring=y; return 1;
}
static int both_are(Pair p,UINT32 value){return p.core==value && p.ring==value;}
static Pair last_caps;
static int ready(Pair *p){
    Pair second={0}; UINT32 c=0,r=0;
    if(!get_pair(p)) return 1;
    if(!both_are(*p,0)) return 2;
    if(!xfer(CORE,CAPS,0,&c) || !xfer(RING,CAPS,0,&r)) return 3;
    last_caps.core=c; last_caps.ring=r;
    /* Bit 10 specifically advertises offset support. Bits 8 and 9 alone
       indicate ratio or voltage override only, neither is sufficient. */
    if(!(c&0x400u) || !(r&0x400u)) return 4;
    if(!get_pair(&second) || !both_are(second,0)) return 5;
    return 0;
}

/* Return from a successful Windows start is not expected. Every returning
 * path after a write attempt, even a timed-out one, must pass rollback. */
typedef struct { Pair readback; int touched,handed,restored; } Transfer;
static int recover_zero(int ring_attempted){
    Pair a={0},b={0}; UINT32 out=0;
    for(unsigned i=0;i<3;i++){
        if(ring_attempted) (void)xfer(RING,APPLY,0,&out);
        (void)xfer(CORE,APPLY,0,&out);
        if(get_pair(&a) && both_are(a,0) && get_pair(&b) && both_are(b,0))return 1;
    }
    return 0;
}
static Transfer run_choice(unsigned key,UINT32 displayed,int confirmed,void (*start)(Pair)){
    Pair initial={0},check={0},final={0}; Transfer r={0}; UINT32 out=0;
    if(!start || !confirmed || key<'0' || key>'3' || displayed!=preset_for(key))return r;
    if(key!='0' && !is_target(displayed))return r;
    if(!unlocked_now() || ready(&initial) || !unlocked_now())return r;
    if(key=='0'){r.handed=1; start(initial);return r;}
    r.touched=1;
    int ring_attempted=0;
    if(xfer(CORE,APPLY,displayed,&out) && get_pair(&check) && check.core==displayed
       && check.ring==0 && unlocked_now()){
        ring_attempted=1;
        if(xfer(RING,APPLY,displayed,&out) && get_pair(&r.readback)
           && both_are(r.readback,displayed) && get_pair(&final)
           && both_are(final,displayed) && unlocked_now()){
            r.handed=1; start(final);
        }
    }
    r.restored=recover_zero(ring_attempted);
    return r;
}
