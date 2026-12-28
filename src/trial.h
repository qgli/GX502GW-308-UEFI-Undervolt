/* GX502GW.308 only. Use the firmware's native CPU tuning interface only if
   the lock is clear. Do not unlock anything, load a driver, or change NVRAM. */
static int right_processor(void){
    unsigned a,b,c,d; char model[49]={0};
    __cpuid(0,a,b,c,d);
    if(a<1 || b!=0x756e6547 || d!=0x49656e69 || c!=0x6c65746e) return 0;
    __cpuid(1,a,b,c,d);
    if(a!=0x906eau || (c&0x80000000u)) return 0;
    __cpuid(0x80000000u,a,b,c,d);
    if(a<0x80000004u) return 0;
    for(int i=0;i<3;i++){
        __cpuid(0x80000002u+i,a,b,c,d);
        memcpy(model+i*16,&a,4);memcpy(model+i*16+4,&b,4);
        memcpy(model+i*16+8,&c,4);memcpy(model+i*16+12,&d,4);
    }
    for(int i=0;i<=40;i++) if(same(model+i,"i7-9750H",8)) return 1;
    return 0;
}
static int unlocked_now(void){
    UINT32 lo,hi;
    __asm__ volatile("rdmsr":"=a"(lo),"=d"(hi):"c"(0x194u):"memory");
    return !(lo&(1u<<20));
}
static int wait_idle(UINT32 *data,UINT32 *response){
    for(unsigned i=0;i<500;++i){
        UINT32 lo,hi;
        __asm__ volatile("rdmsr":"=a"(lo),"=d"(hi):"c"(0x150u):"memory");
        if(!(hi&0x80000000u)){*data=lo;*response=hi;return 1;}
        if(st->BootServices->Stall(10)!=EFI_SUCCESS) break;
    }
    return 0;
}
#include "presets.h"
static UINT32 last_error;
__attribute__((noinline)) static int xfer(unsigned domain,unsigned command,UINT32 payload,UINT32 *reply){
    UINT32 data,stat;
    if((domain!=0 && domain!=2) ||
       (command!=1 && command!=0x10 && command!=0x11) ||
       (payload!=0 && !(command==0x11 && is_target(payload)))) return 0;
    if(!wait_idle(&data,&stat)){last_error=0x100;return 0;}
    UINT32 req=0x80000000u | (domain<<8) | command;
    __asm__ volatile("wrmsr"::"c"(0x150u),"a"(payload),"d"(req):"memory");
    if(st->BootServices->Stall(20)!=EFI_SUCCESS){last_error=0x102;return 0;}
    if(!wait_idle(&data,&stat)){last_error=0x101;return 0;}
    if(stat&255u){last_error=stat&255u;return 0;}
    *reply=data;
    return 1;
}
#include "transaction.h"
static void offset(UINT32 payload){
    int n=payload>>21;
    if(n>=1024) n-=2048;
    if(n<0){show(L"-");n=-n;}else if(n>0)show(L"+");
    UINT32 x=((UINT32)n*100000u+512u)/1024u;
    num(x/100,10);show(L"."); if(x%100<10)show(L"0");num(x%100,10);
}
static void show_pair(CHAR16 *tag,Pair p){
    show(tag);show(L" Core ");offset(p.core);show(L" mV    Cache ");offset(p.ring);line(L" mV");
}
#include "windows.h"
