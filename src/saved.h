/* Only a small allowlist of saved preferences from the verified Setup layout.
   No writes. These flags are NOT measurements of runtime locks. */
static struct {const UINT16 idx;CHAR16 *name;UINT8 value;} fields[]={
    {0x78c,L"OC Lock",0},{0x6f0,L"CFG Lock",0},
    {0x858,L"OC Feature",0},{0x859,L"XTU Interface",0},
    {0x6dd,L"Package PL MSR Lock",0},{0x6f2,L"cTDP Lock",0},
    {0x6cf,L"PL3 Override",0},{0x6d6,L"PL3 Lock",0},
    {0x6dc,L"PL4 Lock",0},{0x825,L"IA TDC Lock",0},
    {0x82e,L"TCC Offset Lock",0},{0x72a,L"PROCHOT Lock",0},
    {0x78f,L"CPU Run Control Lock",0},{0xaa5,L"DDR Thermal Lock",0},
    {0xb74,L"USB Overcurrent Lock",0},{0xb4a,L"RTC Memory Lock",0},
    {0xb4b,L"BIOS Lock",0},{0x8d3,L"Core VR DC Override",0}
};
static UINT16 ac_raw,dc_raw;
static int populated;
static void collect_saved(const UINT8 *d){
    for(UINTN i=0;i<COUNT(fields);i++)fields[i].value=d[fields[i].idx];
    ac_raw=d[0x7ae]+256u*d[0x7af];dc_raw=d[0x7b8]+256u*d[0x7b9];populated=1;
}
static void show_saved(void){
    if(!capture)st->ConOut->ClearScreen(st->ConOut);
    line(L" GX502GW.308    /    SAVED SETUP PREFERENCES    /    v1.5.2");
    line(L" Saved flags only. Runtime enforcement may differ.");
    line(L"");
    if(populated){
        for(UINTN i=0;i<COUNT(fields);i++){
            CHAR16 *label=fields[i].name;
            show(L"  ");show(label);
            int w=0;while(label[w])w++;
            while(w++<23)show(L" ");
            show(toggle(fields[i].value));if(i%2)line(L"");else show(L"     ");
        }
        line(L"");
        show(L"  IA Loadline  AC raw ");num(ac_raw,10);
        show(L"     DC raw ");num(dc_raw,10);line(L"    (0 = auto)");
        line(L"  These are not ASUS LLC levels. PL3 Lock depends on PL3 Override.");
    }else line(L" Saved preferences unavailable.");
    line(L"");
    line(L" Any key returns to the menu.");
}
