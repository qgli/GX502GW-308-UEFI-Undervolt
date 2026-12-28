/* Coffee Lake-H only. Package registers are sampled on explicit P, after
   model checks. Saved BIOS policy is separate from the RAPL MSR values.
   This module never issues a CPU write or a VR mailbox command. */
static struct {
    UINT32 pl1_mw,pl2_mw;
    UINT16 icc,tdc;
    UINT8 pl1_over,pl2_over,pl1_window,tdc_enabled,tdc_window;
    UINT8 tcc,dptf,passive,passive_en;
} policy;
static void collect_power(const UINT8 *d){
    memcpy(&policy.pl1_mw,d+0x6c4,4); memcpy(&policy.pl2_mw,d+0x6cb,4);
    memcpy(&policy.icc,d+0x7fe,2); memcpy(&policy.tdc,d+0x812,2);
    policy.pl1_over=d[0x6c8];policy.pl2_over=d[0x6ca];policy.pl1_window=d[0x6c9];
    policy.tdc_enabled=d[0x81b];policy.tdc_window=d[0x820];policy.tcc=d[0x72c];
    policy.dptf=d[0x39e];policy.passive=d[0x38b];policy.passive_en=d[0x391];
}
static void milli(UINT64 val){
    num(val/1000,10);show(L".");
    if((val%1000)<100)show(L"0");
    if((val%1000)<10)show(L"0");
    num(val%1000,10);
}
static void pwr_line(CHAR16 *name,UINT32 value,unsigned pu,unsigned tu){
    UINT64 mw=(1000ULL*(value&32767)+(1ULL<<pu)/2)>>pu;
    show(name);milli(mw);show(L" W    Enable ");show(toggle((value>>15)&1u));
    show(L"    Clamp ");show(toggle((value>>16)&1u));
    if(tu<=15){
        unsigned y=(value>>17)&31,f=(value>>22)&3;
        UINT64 ms=((1000ULL<<y)*(4+f)+(2ULL<<tu))>>(tu+2);
        show(L"    Tau ");milli(ms);show(L" s");
    }
    line(L"");
}
static void read_power_pages(void){
    UINT32 units=0,unused=0,lo=0,hi=0,temp=0;
    __asm__ volatile("rdmsr":"=a"(units),"=d"(unused):"c"(0x606u));
    __asm__ volatile("rdmsr":"=a"(lo),"=d"(hi):"c"(0x610u));
    __asm__ volatile("rdmsr":"=a"(temp),"=d"(unused):"c"(0x1a2u));
    if(!capture)st->ConOut->ClearScreen(st->ConOut);
    line(L" GX502GW.308   /   POWER & THERMALS   /   READ ONLY    v1.5.2");
    line(L" Live CPU package registers before Windows (MSR only)");
    unsigned pu=units&15,tu=(units>>16)&15;
    pwr_line(L"  PL1   ",lo,pu,tu);
    pwr_line(L"  PL2   ",hi,pu,16);
    show(L"  Package PL lock ");line(toggle(hi>>31));
    unsigned base=(temp>>16)&255,off=(temp>>24)&63;
    show(L"  Tj target ");num(base,10);show(L" C   TCC offset ");num(off,10);
    show(L" C   TCC target ");
    if(base>=off && base) {num(base-off,10);line(L" C");} else line(L"N/A");
    line(L"");
    line(L" Saved BIOS preferences only (Auto is not a measured limit)");
    show(L"  PL1 override ");show(toggle(policy.pl1_over));show(L"    field ");
    num(policy.pl1_mw,10);show(L" mW    time ");
    if(policy.pl1_window){num(policy.pl1_window,10);line(L" s");}else line(L"Auto");
    show(L"  PL2 override ");show(toggle(policy.pl2_over));show(L"    field ");
    num(policy.pl2_mw,10);line(L" mW    (0 = default policy)");
    show(L"  IA IccMax ");
    if(policy.icc){milli(policy.icc*250ULL);show(L" A");}else show(L"Auto");
    show(L"    TDC "); show(toggle(policy.tdc_enabled));show(L"    TDC limit ");
    if(policy.tdc){milli(policy.tdc*125ULL);show(L" A");}else show(L"Auto");
    show(L"    window ");num(policy.tdc_window,10);line(L" ms");
    show(L"  DPTF ");show(toggle(policy.dptf));show(L"    TCC offset ");num(policy.tcc,10);line(L" C");
    show(L"  ACPI passive trip ");show(toggle(policy.passive_en));
    show(L"    saved field ");
    if(policy.passive==127)line(L"disabled");else {num(policy.passive,10);line(L" C");}
    line(L"");
    line(L" Windows, EC and other limits may differ. No changes made.");
    line(L" Any key returns to the menu.");
}
