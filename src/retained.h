/* Only an exact, repeated match to the saved preset can be reused.  In
   particular, comparing the human-readable offset discards control bits.
   Keep ready() and run_choice() strict about a zero starting point. */
static int retained_matches(Pair initial, int saved) {
    if(saved < 1 || saved > 3) return 0;
    UINT32 expected=preset_for('0'+(unsigned)saved);
    return is_target(expected) && both_are(initial,expected);
}
static int retained_verified(Pair initial, int saved) {
    Pair a={0},b={0};
    UINT32 c=0,r=0;
    if(!retained_matches(initial,saved) || !unlocked_now())return 0;
    if(!get_pair(&a) || !both_are(a,initial.core))return 0;
    if(!xfer(CORE,CAPS,0,&c) || !xfer(RING,CAPS,0,&r))return 0;
    if(!(c&0x400u) || !(r&0x400u))return 0;
    return get_pair(&b) && both_are(b,initial.core) && unlocked_now();
}
/* Called for a deliberate profile change, an explicit firmware exit or a
   returning child. Never send an APPLY on the unchanged handoff path.
   Refuse to touch a state which has drifted since the initial observation. */
enum ResetResult { UNCONFIRMED, AT_ZERO, RESET_FAILED };
static enum ResetResult clear_retained(Pair initial, int saved) {
    Pair between={0},a={0},b={0};UINT32 out=0;
    if(!retained_verified(initial,saved))return UNCONFIRMED;
    if(!xfer(RING,APPLY,0,&out) || !get_pair(&between) ||
       between.core!=initial.core || between.ring!=0 || !unlocked_now())
        return RESET_FAILED;
    if(!xfer(CORE,APPLY,0,&out) || !get_pair(&a) || !both_are(a,0) ||
       !get_pair(&b) || !both_are(b,0) || !unlocked_now())return RESET_FAILED;
    return AT_ZERO;
}
