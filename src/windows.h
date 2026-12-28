#include "target.h"
#include "profile.h"
#include "retained.h"
static int start_called;
static Pair inherited;
static int cleared;
static int visual(void);
static void tone(UINTN c){if(st->ConOut->SetAttribute)st->ConOut->SetAttribute(st->ConOut,c);}
static __attribute__((noreturn)) void stop_machine(CHAR16 *message){
    if(quiet)preflight_end(1);
    else if(visual())st->ConOut->ClearScreen(st->ConOut);
    tone(EFI_WHITE|EFI_BACKGROUND_RED);
    line(message);
    line(L"STOP. Power off completely, then cold boot. Do not continue this boot.");
    for(;;)st->BootServices->Stall(500000);
}
static void reset_checked(int saved){
    if(get_slot()!=saved)stop_machine(L"Profile changed. No offset reset attempted.");
    enum ResetResult rc=clear_retained(inherited,saved);
    if(rc==UNCONFIRMED)stop_machine(L"Initial state no longer verified. No reset attempted.");
    if(rc!=AT_ZERO)stop_machine(L"OFFSET RESET NOT VERIFIED. Check required.");
    inherited=(Pair){0,0};cleared=1;
    if(!visual())line(L"RETAINED OFFSETS CLEARED: Core and Cache verified at zero twice.");
}
#include "visual.h"
#include "localized.h"
#include "setup-entry.h"
#include "devices.h"
static void diagnostics(int page){
    if(visual()){caprow=capcol=0;memset(diag,0,sizeof(diag));capture=1;}
    if(page)read_power_pages();else show_saved();
    if(capture){
        capture=0;
        layer(details[4*language+page]);
        if(!page && populated)draw_locks();
        int row=page?0:9;
        for(unsigned j=2;j<caprow&&j<24&&row<(page?9:10);j++){
            char *s=diag[j];
            if(!*s||s[0]!=' '||s[1]!=' ')continue;
            if(!page && (j<12 || !populated))continue;
            diagnostic_text(157,371+54*row++,s);
        }
        if(!flush_ui()){if(page)read_power_pages();else show_saved();}
    }
}
static void start_os(Pair p){
    if(!visual()){
        if(p.core)show_pair(L"READBACK MATCH ",p);
        else if(cleared)line(L"Both offsets read 0.00 mV after reset.");
        else line(L"Both offsets read 0.00 mV. No voltage write.");
        line(L"Starting Windows Boot Manager.");
    }
    Pair check={0};
    if(!unlocked_now()||!get_pair(&check)||!both_are(check,p.core)){
        child_result=EFI_ABORTED;return;
    }
    logo_ui(1);
    start_called=1;
    child_result=st->BootServices->StartImage(child,NULL,NULL);
    restore_art();
    st->ConOut->ClearScreen(st->ConOut);
}
static void timer_label(unsigned t){
    if(t){
        show(L" Windows in "); num(t,10); show(L" s    |    Any arrow pauses the countdown.       ");
    }else show(L" Countdown paused. Press Enter to start your selection.         ");
}
static void menu_screen(int selected,int saved,unsigned t){
    if(render_home(selected,saved,t))return;
    tone(EFI_LIGHTGRAY);
    st->ConOut->ClearScreen(st->ConOut);
    tone(EFI_WHITE|EFI_BACKGROUND_BLUE);
    line(L"  GX502GW   /   BIOS 308   /   i7-9750H             BOOT MENU   1.5.2");
    tone(EFI_LIGHTCYAN);
    if(inherited.core)show_pair(L"  Retained / verified:",inherited);
    else line(L"  CPU core + cache       Current 0.00 mV      Firmware checks passed");
    line(L"");
    tone(EFI_WHITE);
    line(L"  UP / DOWN    Select profile                  0 - 3    Shortcuts");
    line(L"");
    CHAR16 *items[]={
        L"  [0]     0.00 mV    Default voltage               ",
        L"  [1]   " LABEL_1 L" mV                               ",
        L"  [2]   " LABEL_2 L" mV                               ",
        L"  [3]   " LABEL_3 L" mV    Higher risk                "};
    for(int j=0;j<4;j++){
        tone(j==selected?EFI_WHITE|EFI_BACKGROUND_BLUE:j==3?EFI_YELLOW:EFI_LIGHTGRAY);
        show(j==selected?L"  >":L"   ");show(items[j]);line(saved==j?L"  Last  ":L"        ");
    }
    tone(EFI_LIGHTGRAY);line(L"");
    tone(EFI_LIGHTCYAN);
    line(L"  SYSTEM      Windows Boot Manager          NVMe / Internal");
    tone(EFI_LIGHTGRAY);line(L"");
    line(L"  Enter  Start & remember voltage      0 or Esc  Select safe 0 mV");
    line(L"  F8   Boot device     F12   BIOS Setup      T   Toggle graphics");
    if(inherited.core)line(L"  I  Locks   P  Power   V  Verify loader   Q  Reset then exit to firmware");
    else line(L"  I  Locks     P  Power     V  Verify Windows loader     Q  Firmware");
    tone(EFI_YELLOW);
    if(saved<0)line(L"  Profile invalid. Booting at stock only. Repair PROFILE.DAT.");
    else if(inherited.core)line(L"  Same profile keeps the current offset. To clear it, press 0 then Enter.");
    else line(L"  If a previous boot failed, press 0 then Enter. No OS crash detector.");
    tone(EFI_LIGHTCYAN);
    timer_label(t);
}
/* Timeout is active only while no key has been received. I/O errors must
   not trigger a remembered nonzero choice. Keys are never auto-confirmed. */
static int choose(EFI_HANDLE image,int saved){
    EFI_BOOT_SERVICES *bs=st->BootServices;
    if(!st->ConIn||!st->ConIn->WaitForKey)return -1;
    EFI_EVENT ev[2];ev[0]=st->ConIn->WaitForKey;
    int slot=saved>=0?saved:0;
    unsigned left=10;
    if(bs->CreateEvent(EVT_TIMER,TPL_APPLICATION,NULL,NULL,&ev[1])!=EFI_SUCCESS)return -1;
    menu_screen(slot,saved,left);
    if(bs->SetTimer(ev[1],TimerPeriodic,10000000ULL)!=EFI_SUCCESS){bs->CloseEvent(ev[1]);return -1;}
    int result=-1;
    for(;;){
        UINTN ix=0;EFI_INPUT_KEY k={0};
        if(bs->WaitForEvent(left?2:1,ev,&ix)!=EFI_SUCCESS)break;
        if(ix==1){
            if(!(--left)){result=slot;break;}
            if(visual()){
                layer(times[language*11+left]);
                if(!flush_ui())menu_screen(slot,saved,left);
            }else {show(L"\r");timer_label(left);}
            continue;
        }
        if(st->ConIn->ReadKeyStroke(st->ConIn,&k)!=EFI_SUCCESS)break;
        if(left){left=0;bs->SetTimer(ev[1],TimerCancel,0);}
        if(k.UnicodeChar=='l'||k.UnicodeChar=='L'){language=(language+1)%3;}
        else if(k.UnicodeChar=='t'||k.UnicodeChar=='T'){legacy=!legacy;}
        else if(k.UnicodeChar=='f'||k.UnicodeChar=='F'){fit=!fit;}
        else if(k.ScanCode==SCAN_F8){
            int r=pick_once(image,saved);
            if(r<=0){result=r<0?-2:-1;break;}
        }
        else if(k.ScanCode==SCAN_F12){
            if(!visual())st->ConOut->ClearScreen(st->ConOut);
            enter_setup(saved);
            line(L"BIOS request failed. Countdown paused. Press a key to return.");
            if(bs->WaitForEvent(1,ev,&ix)!=EFI_SUCCESS||st->ConIn->ReadKeyStroke(st->ConIn,&k)!=EFI_SUCCESS)break;
        }
        else if(k.ScanCode==SCAN_ESC||k.UnicodeChar=='0')slot=0;
        else if(k.ScanCode==SCAN_UP){if(slot>0)slot--;}
        else if(k.ScanCode==SCAN_DOWN){if(slot<3)slot++;}
        else if(k.UnicodeChar>='1'&&k.UnicodeChar<='3')slot=k.UnicodeChar-'0';
        else if(k.UnicodeChar==CHAR_CARRIAGE_RETURN){result=slot;break;}
        else if(k.UnicodeChar=='q'||k.UnicodeChar=='Q'){result=-2;break;}
        else if(k.UnicodeChar=='i'||k.UnicodeChar=='I'||k.UnicodeChar=='p'||k.UnicodeChar=='P'||k.UnicodeChar=='v'||k.UnicodeChar=='V'){
            if(k.UnicodeChar=='i'||k.UnicodeChar=='I')diagnostics(0);
            else if(k.UnicodeChar=='p'||k.UnicodeChar=='P')diagnostics(1);
            else{
                int ok=0;
                if(!visual())st->ConOut->ClearScreen(st->ConOut);
                if(load_target(image)==EFI_SUCCESS){
                    EFI_STATUS rc=bs->UnloadImage(child);child=NULL;
                    if(rc!=EFI_SUCCESS)break;
                    if(!visual())line(L"VERIFIED: Windows loader.");
                    ok=1;
                }else if(!visual())line(L"Verification failed. No offsets written.");
                if(!visual())line(L"Press any key to return to menu.");
                if(visual()){layer(details[4*language+(ok?2:3)]);flush_ui();}
            }
            if(bs->WaitForEvent(1,ev,&ix)!=EFI_SUCCESS||st->ConIn->ReadKeyStroke(st->ConIn,&k)!=EFI_SUCCESS)break;
        }
        if(saved<0)slot=0;
        menu_screen(slot,saved,0);
    }
    bs->CloseEvent(ev[1]);
    if(!visual()||result<0){tone(EFI_LIGHTGRAY);st->ConOut->ClearScreen(st->ConOut);}
    return result;
}
static void clear_profile(void){
    if(store_slot(0))line(L"Safe profile 0 mV saved.");
    else line(L"Cannot save safe profile. Use 0 or native firmware boot menu next time.");
}
static void operate(EFI_HANDLE image){
    if(!right_processor()||!unlocked_now()){line(L"Unsupported CPU or OC lock. No changes.");return;}
    start_called=0;cleared=0;inherited=(Pair){0,0};
    Pair before={0};int why=ready(&before);
    if(why && why!=2){
        show(L"Precheck stopped: ");num(why,10);line(L". No changes.");return;
    }
    if(why==2)show_pair(L"Initial readback:",before);
    UINT8 path[2048];UINTN length=0;
    if(locate_target(path,&length)!=EFI_SUCCESS){
        if(why==2)stop_machine(L"Cannot verify the local profile. No offset write attempted.");
        return;
    }
    int saved=get_slot();
    if(why==2){
        if(!retained_matches(before,saved)){
            show(L"Raw Core 0x");num(before.core,16);show(L"  Cache 0x");num(before.ring,16);line(L"");
            stop_machine(L"Initial values do not match the saved profile. No offset writes.");
        }
        if(!retained_verified(before,saved))
            stop_machine(L"Initial state did not pass verification. No offset writes.");
        inherited=before;
    }
    visual_init();
    preflight_end(!visual());
    int slot=choose(image,saved);
    if(slot<0||slot>3){
        if(inherited.core){
            if(slot!=-2)stop_machine(L"Menu input error with retained offsets. No offset writes.");
            reset_checked(saved);
        }
        return;
    }
    EFI_STATUS rc=load_target(image);
    if(rc!=EFI_SUCCESS){
        if(inherited.core)stop_machine(L"Windows loader not verified. Retained offsets unchanged.");
        line(L"Boot check failed. No voltage change. Returning to native boot order.");
        if(saved>0)clear_profile();
        return;
    }
    child_result=EFI_NOT_STARTED;
    if(inherited.core){
        if(slot==saved){
            if(get_slot()!=saved || !retained_verified(inherited,saved))
                stop_machine(L"Retained state changed before handoff. No offset writes.");
            if(!visual())line(L"KEEPING VERIFIED OFFSET. No voltage write before handoff.");
            start_os(inherited);
            /* A successful handoff never returns. Do not fall through to
               another loader with an undervolt after an unsuccessful one. */
            reset_checked(saved);
            if(!start_called)st->BootServices->UnloadImage(child);
            child=NULL;
            clear_profile();
            line(L"Windows handoff returned. Verified stock voltage.");
            return;
        }
        /* Any different selection requires an explicit key and Enter. */
        reset_checked(saved);
    }
    if(saved<0)slot=0;
    else if(!store_slot(slot)){
        line(L"Profile save unverified. Booting at 0 mV only.");
        clear_profile();slot=0;
    }
    unsigned key=(unsigned)slot+'0';UINT32 target=preset_for(key);
    Transfer r=run_choice(key,target,1,start_os);
    if(r.touched&&!r.restored)stop_machine(L"OFFSET RESET NOT VERIFIED. Recovery failed.");
    if(r.touched)line(L"RESTORED: Core and Cache verified at zero twice.");
    else if(!cleared)line(L"No voltage change.");
    else line(L"Retained offsets were cleared.");
    if(!start_called)st->BootServices->UnloadImage(child);
    child=NULL;
    if(slot)clear_profile();
    show(L"Boot returned or verification failed. Status 0x");num(child_result,16);line(L".");
}
