/* GX502GW.308: local menu, four allowed presets, two verified targets. */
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
/* Avoid touching ConsoleOut at all between POST and the graphics menu.
   Replay the preflight trace only on failure or on text fallback. */
static CHAR16 trace[4096];
static UINTN trace_n;
static int quiet;
static void preflight_end(int display){
    if(!quiet)return;
    quiet=0;
    if(display){
        st->ConOut->ClearScreen(st->ConOut);
        trace[trace_n]=0;
        st->ConOut->OutputString(st->ConOut,trace);
    }
    trace_n=0;
}
static char diag[24][96];
static unsigned caprow,capcol;
static int capture;
static void show(CHAR16 *s){
    if(quiet){
        while(*s&&trace_n<COUNT(trace)-1)trace[trace_n++]=*s++;
        return;
    }
    if(!capture){st->ConOut->OutputString(st->ConOut,s);return;}
    for(;*s&&caprow<24;s++){
        if(*s=='\n'){caprow++;capcol=0;}
        else if(*s>=32&&capcol<95)diag[caprow][capcol++]=*s<=126?(char)*s:'?';
    }
}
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
    return verdict[0]==1 && verdict[1]==1 && verdict[2]==1 && verdict[3]==1 && verdict[4]==1 && hit>=316 && !bad;
}
static CHAR16 *toggle(UINT8 n){return n==0?L"OFF":n==1?L"ON":L"?";}
#include "saved.h"
#include "limits.h"
static int settings(int verified){
    int allow=0;
    EFI_GUID setup={0xEC87D643,0xEBA4,0x4BB5,{0xA1,0xE5,0x3F,0x3E,0x36,0xB2,0x0D,0xA9}};
    UINTN len=0x1472; UINT32 attrs=0; static UINT8 data[0x1472];
    EFI_STATUS s=st->RuntimeServices->GetVariable(L"Setup",&setup,&attrs,&len,data);
    show(L"Setup: ");
    if(s!=EFI_SUCCESS){show(L"unavailable, EFI status 0x");num(s,16);line(L"");}
    else if(len!=sizeof(data) || !verified) {
        show(L"bytes ");num(len,10);line(L". Layout unverified; no decoding.");
    } else {
        show(L"saved preferences only, attributes 0x");num(attrs,16);line(L"");
        collect_saved(data);
        collect_power(data);
        show(L"  OC Lock ");show(toggle(data[0x78c]));show(L"   OC Feature ");show(toggle(data[0x858]));
        show(L"   XTU interface ");line(toggle(data[0x859]));
        show(L"  Core ");show(data[0x85b]==0?L"Adaptive":data[0x85b]==1?L"Override":L"?");
        show(L"   offset "); UINTN mv=data[0x85e]+256u*data[0x85f];
        if(data[0x860]<=1 && mv<=1000){
            allow=(data[0x78c]==0 && data[0x858]==0 && data[0x859]==0 && data[0x85b]==0 && mv==0 && data[0x860]==0 && attrs==3);
            if(mv) show(data[0x860]?L"-":L"+");
            num(mv,10);line(L" mV (saved, not measured)");
        } else line(L"unknown");
    }
    volatile UINT8 *p=data; for(UINTN i=0;i<sizeof(data);i++) p[i]=0;
    return allow;
}
#include "trial.h"
EFI_STATUS efi_main(EFI_HANDLE image,EFI_SYSTEM_TABLE *table){
    (void)image; st=table;
    if(!st || !st->ConOut || !st->BootServices || !st->RuntimeServices) return EFI_UNSUPPORTED;
    quiet=1;trace_n=0;
    line(L"GX502GW  /  BIOS 308       LOCAL BOOT MENU        v1.5.2");
    line(L"Checking firmware before reading local profile.");
    static const UINT8 abc[32]={0xba,0x78,0x16,0xbf,0x8f,0x01,0xcf,0xea,0x41,0x41,0x40,0xde,0x5d,0xae,0x22,0x23,0xb0,0x03,0x61,0xa3,0x96,0x17,0x7a,0x9c,0xb4,0x10,0xff,0x61,0xf2,0x00,0x15,0xad};
    if(!digest_matches("abc",3,abc)) line(L"SHA-256 self-test failed. Stopped.");
    else if(!right_machine()) line(L"SMBIOS board, BIOS or date not matched. Stopped.");
    else {
        line(L"SMBIOS: GX502GW / GX502GW.308 / 02-15-2020 matched.");
        int ok=check_volumes();
        if(settings(ok) && ok){ operate(image); preflight_end(1); visual_free(); st->BootServices->Stall(3000000);return EFI_ABORTED; }
        line(L"Baseline or module guard failed. No CPU test.");
    }
    preflight_end(1);
    st->BootServices->Stall(3000000);
    return EFI_ABORTED;
}
