/* Host-only failure injection. No firmware or CPU interaction. */
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <efi.h>
static EFI_SYSTEM_TABLE sys,*st=&sys;
static EFI_BOOT_SERVICES bs;
typedef EFI_GRAPHICS_OUTPUT_BLT_PIXEL Pixel;
static UINT32 data[1920*1080],*canvas=data;
static UINTN pw=1920,ph=1080;
static int visual(void){return 1;}
static int same(void *x,const void *y,UINTN l){return memcmp(x,y,l)==0;}
static int checksum(UINT8 *p,UINTN n){UINT8 c=0;while(n--)c+=*p++;return !c;}
static UINT16 readle16(UINT8 *s){UINT16 x;memcpy(&x,s,2);return x;}
static UINT32 readle32(UINT8 *s){UINT32 x;memcpy(&x,s,4);return x;}
static UINT64 readle64(UINT8 *s){UINT64 x;memcpy(&x,s,8);return x;}
#include "src/bgrt.h"
static BootArt current,original;
static UINTN key;
static int present,removeCalls,installCalls,allocations,fault;
static EFI_STATUS EFIAPI add(GxTables *a,VOID *p,UINTN n,UINTN *k){
    assert(!present&&n==56);++installCalls;
    if(fault==1&&installCalls==1)return EFI_OUT_OF_RESOURCES;
    memcpy(&current,p,56);*k=++key;present=1;return 0;
}
static EFI_STATUS EFIAPI del(GxTables *a,UINTN k){
    assert(present&&key==k);++removeCalls;
    if(fault==2)return EFI_ACCESS_DENIED;
    present=0;return 0;
}
static EFI_STATUS EFIAPI get(UINTN i,UINT8 **pp,UINT32 *v,UINTN *k){
    if(fault==3)return EFI_DEVICE_ERROR;
    if(!present||i>(fault==4?1:0))return EFI_NOT_FOUND;
    if(fault==5&&installCalls==1)return EFI_DEVICE_ERROR;
    *pp=current.bytes;*k=key;return 0;
}
static GxSdt sd={1,get};
static GxTables api={add,del};
static EFI_STATUS EFIAPI find(EFI_GUID *g,VOID *reg,VOID **v){
    if(fault==6)return EFI_NOT_FOUND;
    *v=(g==&gx_sdt?(void*)&sd:(void*)&api);return 0;
}
static EFI_STATUS EFIAPI alloc(EFI_MEMORY_TYPE t,UINTN n,VOID **p){
    if(fault==7)return EFI_OUT_OF_RESOURCES;
    assert(t==EfiBootServicesData);*p=malloc(n);allocations++;return 0;
}
static EFI_STATUS EFIAPI release(VOID *p){allocations--;free(p);return 0;}
int main(void){
    bs.AllocatePool=alloc;bs.FreePool=release;bs.LocateProtocol=find;sys.BootServices=&bs;
    UINT8 *p=original.bytes;
    memcpy(p,"BGRT",4);p[4]=56;p[8]=p[36]=p[40]=1;
    put32le(p+48,720);put32le(p+52,412);art_sum(&original);
    for(fault=0;fault<16;fault++){
        current=original;present=1;key=0;installCalls=removeCalls=0;pw=1920;
        if(fault==8)current.bytes[9]++;
        if(fault==9)current.bytes[38]=1;
        if(fault==10)current.bytes[39]=2;
        if(fault==11)current.bytes[52]++;
        if(fault==12)pw=1024;
        if(fault==13)present=0;
        if(fault==14)current.bytes[38]=2;
        if(fault==15)current.bytes[40]=0;
        if(fault!=8)art_sum(&current);
        BootArt before=current;
        int ok=publish_art();
        assert(ok==(fault==0||fault==9));
        if(!fault){assert(current.bytes[38]==1&&checksum(current.bytes,56));restore_art();}
        if(fault>0&&fault!=1&&fault!=5)assert(!installCalls);
        if(fault>2&&fault!=5)assert(!removeCalls);
        assert(same(&before,&current,sizeof(before))&&present==(fault!=13)&&!allocations&&!art.changed);
    }
    puts("PASS 16 BGRT cases including rollback, duplicate, invalid table, missing protocol, low memory, mode mismatch and loader return.");
}
