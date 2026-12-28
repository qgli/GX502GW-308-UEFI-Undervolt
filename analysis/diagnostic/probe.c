/* GX502GW.308 offline diagnostic. No disk, flash, NVRAM or MSR writes. */
#include <efi.h>
#include <libsmbios.h>
#include <sha2.h>
#include <cpuid.h>
#include <stddef.h>
#define COUNT(a) (sizeof(a)/sizeof((a)[0]))

void *memcpy(void *out,const void *in,size_t n){
    UINT8 *d=out; const UINT8 *s=in;
    while(n--) *d++=*s++;
    return out;
}
void *memset(void *out,int val,size_t n){
    UINT8 *d=out;
    while(n--) *d++=(UINT8)val;
    return out;
}
static int same(const void *a,const void *b,UINTN n){
    const UINT8 *x=a,*y=b;
    while(n--) if(*x++!=*y++) return 0;
    return 1;
}
static EFI_SYSTEM_TABLE *st;
static void show(CHAR16 *s){ st->ConOut->OutputString(st->ConOut,s); }
static void line(CHAR16 *s){ show(s);show(L"\r\n"); }
static void num(UINT64 v,unsigned radix){
    CHAR16 a[32]; unsigned i=31;
    a[i]=0;
    do{a[--i]=L"0123456789ABCDEF"[v%radix];v/=radix;}while(v&&i);
    show(a+i);
}
static int checksum(UINT8 *p,UINTN n){
    UINT8 sum=0; while(n--) sum+=*p++; return !sum;
}
static int matches(UINT8 *p, UINT8 *end, unsigned idx,const char *expected) {
    if(!idx) return 0;
    while(idx>1 && p<end){while(p<end && *p) ++p; if(p<end) ++p; --idx;}
    while(*expected && p<end && *p==(UINT8)*expected) { ++expected; ++p; }
    return !*expected && p<=end && !*p;
}
static int right_smbios(UINT8 *t,UINTN len) {
    if(!t || len<8 || len>16*1024*1024 || (UINTN)t+len<(UINTN)t) return 0;
    UINT8 *end=t+len; int board=0,bios=0,date=0;
    while((UINTN)(end-t)>=6 && t[0]!=127){
        if(t[1]<4 || t[1]>(UINTN)(end-t)-2) break;
        UINT8 *s=t+t[1],*z=s;
        while(z+1<end && (z[0]||z[1])) ++z;
        if(z+1>=end) break;
        if(t[0]==0 && t[1]>8){
            bios=matches(s,z,t[5],"GX502GW.308");
            date=matches(s,z,t[8],"02/15/2020");
        }
        if(t[0]==2 && t[1]>5) board=matches(s,z,t[5],"GX502GW");
        if(board && bios && date) return 1;
        t=z+2;
    }
    return 0;
}
static int right_machine(void){
    EFI_GUID sm2=SMBIOS_TABLE_GUID, sm3=SMBIOS3_TABLE_GUID;
    for(UINTN i=0;i<st->NumberOfTableEntries;++i){
        EFI_CONFIGURATION_TABLE *c=st->ConfigurationTable+i;
        if(!c->VendorTable) continue;
        if(same(&c->VendorGuid,&sm2,16)){
            SMBIOS_STRUCTURE_TABLE *s=c->VendorTable;
            if(same(s,"_SM_",4) && s->EntryPointLength==31 && checksum((UINT8*)s,31)
               && right_smbios((UINT8*)(UINTN)s->TableAddress,s->TableLength)) return 1;
        } else if(same(&c->VendorGuid,&sm3,16)){
            SMBIOS3_STRUCTURE_TABLE *s=c->VendorTable;
            if(same(s,"_SM3_",5) && s->EntryPointLength==24 && checksum((UINT8*)s,24)
               && right_smbios((UINT8*)(UINTN)s->TableAddress,s->TableMaximumSize)) return 1;
        }
    }
    return 0;
}
typedef struct _fv FV;
/* First four slots of EFI_FIRMWARE_VOLUME2_PROTOCOL. Only ReadSection is used. */
struct _fv {
    void *unused[3];
    EFI_STATUS (EFIAPI *ReadSection)(const FV*,const EFI_GUID*,UINT8,UINTN,void**,UINTN*,UINT32*);
};
typedef struct { EFI_GUID guid; UINT8 kind; UINTN size; UINT8 hash[32]; } REF;
static const REF refs[]={
#include "manifest.h"
};
static CHAR16 *names[]={L"  Setup              ",L"  AMITSE             ",L"  NvramPei           ",
                        L"  PlatformInitPreMem ",L"  FspmWrapperPeim    ",L"  SiInitPreMemFsp    "};
static int digest_matches(const void *bytes,UINTN n,const UINT8 *expected) {
    UINT8 digest[32];
    SHA2_CTX ctx; SHA256Init(&ctx); SHA256Update(&ctx,bytes,n); SHA256Final(digest,&ctx);
    return same(digest,expected,32);
}
static int check_volumes(void){
    EFI_BOOT_SERVICES *bs=st->BootServices;
    EFI_GUID id={0x220e73b6,0x6bdb,0x4413,{0x84,5,0xb9,0x74,0xb1,8,0x61,0x9a}};
    EFI_HANDLE *handles=NULL; UINTN nh=0;
    UINT8 verdict[COUNT(refs)]={0};
    UINTN hit=0,bad=0;
    line(L"Checking firmware sections against stock 308 (SHA-256) ...");
    if(bs->LocateHandleBuffer(ByProtocol,&id,NULL,&nh,&handles)==EFI_SUCCESS && handles){
        for(UINTN i=0;i<nh;i++){
            FV *fp=NULL;
            if(bs->HandleProtocol(handles[i],&id,(VOID**)&fp)!=EFI_SUCCESS || !fp || !fp->ReadSection) continue;
            for(UINTN k=0;k<COUNT(refs);k++){
                const REF *r=&refs[k]; void *buf=NULL; UINTN size=0; UINT32 auth=0;
                EFI_STATUS s=fp->ReadSection(fp,&r->guid,r->kind,0,&buf,&size,&auth);
                if(s!=EFI_SUCCESS || !buf) continue;
                if(size!=r->size || !digest_matches(buf,size,r->hash)) verdict[k]=2;
                else if(!verdict[k]) verdict[k]=1;
                bs->FreePool(buf);
            }
        }
        bs->FreePool(handles);
    }
    for(UINTN i=0;i<COUNT(refs);++i) {
        if(verdict[i]==1) hit++;
        if(verdict[i]==2) bad++;
        if(i<COUNT(names)){
            show(names[i]); line(verdict[i]==1?L"MATCH":verdict[i]==2?L"DIFF":L"N/A");
        }
    }
    show(L"All targets: MATCH ");num(hit,10);show(L"    DIFF ");num(bad,10);
    show(L"    N/A ");num(COUNT(refs)-hit-bad,10);line(L"");
    if(bad) line(L"Mismatch found. Do not apply stock assumptions.");
    else line(L"N/A = not exposed. This is not a full flash comparison.");
    return verdict[0]==1 && !bad;
}
static CHAR16 *toggle(UINT8 n){return n==0?L"OFF":n==1?L"ON":L"?";}
static void settings(int verified){
    EFI_GUID setup={0xEC87D643,0xEBA4,0x4BB5,{0xA1,0xE5,0x3F,0x3E,0x36,0xB2,0x0D,0xA9}};
    UINTN len=0x1472; UINT32 attrs=0; static UINT8 data[0x1472];
    EFI_STATUS s=st->RuntimeServices->GetVariable(L"Setup",&setup,&attrs,&len,data);
    show(L"Setup: ");
    if(s!=EFI_SUCCESS){show(L"unavailable, EFI status 0x");num(s,16);line(L"");}
    else if(len!=sizeof(data) || !verified) {
        show(L"bytes ");num(len,10);line(L". Layout unverified; no decoding.");
    } else {
        show(L"saved preferences only, attributes 0x");num(attrs,16);line(L"");
        show(L"  OC Lock ");show(toggle(data[0x78c]));show(L"   OC Feature ");show(toggle(data[0x858]));
        show(L"   XTU interface ");line(toggle(data[0x859]));
        show(L"  Core ");show(data[0x85b]==0?L"Adaptive":data[0x85b]==1?L"Override":L"?");
        show(L"   offset "); UINTN mv=data[0x85e]+256u*data[0x85f];
        if(data[0x860]<=1 && mv<=1000){
            if(mv) show(data[0x860]?L"-":L"+");
            num(mv,10);line(L" mV (saved, not measured)");
        } else line(L"unknown");
    }
    volatile UINT8 *p=data; for(UINTN i=0;i<sizeof(data);i++) p[i]=0;
}
static void cpu(void){
    unsigned a,b,c,d;
    __cpuid(0,a,b,c,d);
    if(a<1 || b!=0x756e6547 || d!=0x49656e69 || c!=0x6c65746e){line(L"CPU: skipped");return;}
    __cpuid(1,a,b,c,d);
    show(L"CPUID 0x");num(a,16);
    if(a!=0x906ea || (c&0x80000000u)){line(L"   MSR skipped (VM or other CPU)");return;}
    unsigned lo,hi;
    __asm__ volatile ("rdmsr" : "=a"(lo),"=d"(hi) : "c"(0x194u));
    show(L"   OC Lock bit now: ");line((lo&(1u<<20))?L"SET":L"CLEAR (not a voltage test)");
}
static void wait_for_exit(void){
    EFI_BOOT_SERVICES *bs=st->BootServices;
    EFI_EVENT events[2]; UINTN index=0; EFI_INPUT_KEY key;
    if(!st->ConIn || !st->ConIn->WaitForKey) return;
    events[0]=st->ConIn->WaitForKey;
    if(bs->CreateEvent(EVT_TIMER,TPL_APPLICATION,NULL,NULL,events+1)!=EFI_SUCCESS) return;
    if(bs->SetTimer(events[1],TimerRelative,1200000000ULL)==EFI_SUCCESS) {
        line(L"Photo this screen. Enter or 120 seconds returns to firmware.");
        while(bs->WaitForEvent(2,events,&index)==EFI_SUCCESS && index==0){
            if(st->ConIn->ReadKeyStroke(st->ConIn,&key)==EFI_SUCCESS && key.UnicodeChar==13) break;
        }
    }
    bs->CloseEvent(events[1]);
}
EFI_STATUS efi_main(EFI_HANDLE image,EFI_SYSTEM_TABLE *table){
    (void)image; st=table;
    if(!st || !st->ConOut || !st->BootServices || !st->RuntimeServices) return EFI_UNSUPPORTED;
    st->ConOut->ClearScreen(st->ConOut);
    line(L"GX502GW  /  BIOS 308       READ-ONLY CHECK    v1.0");
    line(L"No changes to voltage, settings, drives or boot order.");
    static const UINT8 abc[32]={0xba,0x78,0x16,0xbf,0x8f,0x01,0xcf,0xea,0x41,0x41,0x40,0xde,0x5d,0xae,0x22,0x23,0xb0,0x03,0x61,0xa3,0x96,0x17,0x7a,0x9c,0xb4,0x10,0xff,0x61,0xf2,0x00,0x15,0xad};
    if(!digest_matches("abc",3,abc)) line(L"SHA-256 self-test failed. Stopped.");
    else if(!right_machine()) line(L"SMBIOS board, BIOS or date not matched. Stopped.");
    else {
        line(L"SMBIOS: GX502GW / GX502GW.308 / 02-15-2020 matched.");
        int ok=check_volumes(); settings(ok); cpu();
    }
    wait_for_exit();
    return EFI_SUCCESS;
}
