/* F12 only. No boot-order, BootNext or profile writes. */
static EFI_GUID gx_global=EFI_GLOBAL_VARIABLE;
static int ui_read(CHAR16 *name,UINT32 expected,UINT64 *bits,int optional){
    UINTN size=sizeof(*bits); UINT32 attributes=0;
    *bits=0;
    EFI_STATUS rc=st->RuntimeServices->GetVariable(name,&gx_global,&attributes,&size,bits);
    if(optional && rc==EFI_NOT_FOUND){*bits=0;return 1;}
    return rc==EFI_SUCCESS && size==sizeof(*bits) && attributes==expected;
}
static void enter_setup(int saved){
    EFI_RUNTIME_SERVICES *rt=st->RuntimeServices;
    const UINT32 live=EFI_VARIABLE_BOOTSERVICE_ACCESS|EFI_VARIABLE_RUNTIME_ACCESS;
    const UINT32 nv=live|EFI_VARIABLE_NON_VOLATILE;
    const UINT64 fw=EFI_OS_INDICATIONS_BOOT_TO_FW_UI;
    UINT64 supported=0,prior=0,observed=0;
    if(!rt||!rt->GetVariable||!rt->SetVariable||!rt->ResetSystem||
       !ui_read(L"OsIndicationsSupported",live,&supported,0)||!(supported&fw)||
       !ui_read(L"OsIndications",nv,&prior,1))return;
    /* Avoid combining a setup request with pending recovery or update actions. */
    if(prior & ~fw)return;
    if(inherited.core)reset_checked(saved);
    Pair check={0};
    if(!unlocked_now()||!get_pair(&check)||!both_are(check,0))
        stop_machine(L"Cannot confirm stock voltage before BIOS entry.");
    UINT64 request=prior|fw;
    if(request!=prior && rt->SetVariable(L"OsIndications",&gx_global,nv,sizeof(request),&request)!=EFI_SUCCESS)return;
    if(!ui_read(L"OsIndications",nv,&observed,0)||observed!=request)
        stop_machine(L"BIOS request not verified. Setup may open on next boot.");
    if(!setup_notice())line(L"Restarting into BIOS Setup. Saved profile unchanged.");
    rt->ResetSystem(EfiResetCold,EFI_SUCCESS,0,NULL);
    stop_machine(L"Firmware reset returned. BIOS entry pending.");
}
