/* Temporary graphics handoff. Exact 308 layout only. ACPI table APIs own all
 * link/checksum work. Never follow firmware-supplied bitmap pointers, edit
 * firmware memory directly, patch Windows or intercept boot services. */
typedef struct GxTables GxTables;
struct GxTables {
    EFI_STATUS (EFIAPI *install)(GxTables *,VOID *,UINTN,UINTN *);
    EFI_STATUS (EFIAPI *remove)(GxTables *,UINTN);
};
typedef struct {
    UINT32 version;
    EFI_STATUS (EFIAPI *get)(UINTN,UINT8 **,UINT32 *,UINTN *);
} GxSdt;
static EFI_GUID gx_sdt={0xeb97088e,0xcfdf,0x49c6,{0xbe,0x4b,0xd9,6,0xa5,0xb2,0x0e,0x86}};
static EFI_GUID gx_act={0xffe06bdd,0x6107,0x46a6,{0x7b,0xb2,0x5a,0x9c,0x7e,0xc5,0x27,0x5c}};
typedef struct {UINT8 bytes[56];} BootArt;
static struct {
    BootArt old;
    GxTables *api;
    UINTN installed;
    UINT8 *bmp;
    int changed;
} art;
static void put32le(UINT8 *p,UINT32 v){
    for(int k=0;k<4;k++)p[k]=(UINT8)(v>>(8*k));
}
static void art_sum(BootArt *t){
    UINT8 c=0;t->bytes[9]=0;
    for(unsigned i=0;i<sizeof(*t);i++)c-=t->bytes[i];
    t->bytes[9]=c;
}
/* Reject ambiguous or non-stock BGRT layouts. Zero is a valid table key. */
static int find_art(GxSdt *s,BootArt *out,UINTN *key){
    int count=0;
    for(UINTN i=0;i<256;i++){
        UINT8 *p=NULL;UINTN k=0;UINT32 v=0;
        EFI_STATUS r=s->get(i,&p,&v,&k);
        if(r==EFI_NOT_FOUND)return count==1;
        if(r!=EFI_SUCCESS||!p)return 0;
        if(!same(p,"BGRT",4))continue;
        if(count++||readle32(p+4)!=56||p[8]!=1||readle16(p+36)!=1||
           p[38]>1||p[39]!=0||!readle64(p+40)||!checksum(p,56)||
           readle32(p+48)!=720||readle32(p+52)!=412)return 0;
        *key=k;memcpy(out->bytes,p,56);
    }
    return 0;
}
/* Only used if StartImage returns, or if the new table did not verify. */
static void restore_art(void){
    if(!art.changed)return;
    if(art.api->remove(art.api,art.installed)!=EFI_SUCCESS)return;
    art.changed=0;
    UINTN k=0;
    art.api->install(art.api,art.old.bytes,56,&k);
    st->BootServices->FreePool(art.bmp);art.bmp=NULL;
}
static int publish_art(void){
    if(art.changed||!visual()||pw!=1920||ph!=1080)return 0;
    EFI_BOOT_SERVICES *bs=st->BootServices;
    GxSdt *s=NULL;GxTables *t=NULL;
    if(bs->LocateProtocol(&gx_sdt,NULL,(VOID**)&s)!=EFI_SUCCESS||!s||!s->get||
       bs->LocateProtocol(&gx_act,NULL,(VOID**)&t)!=EFI_SUCCESS||!t||!t->install||!t->remove)return 0;
    UINTN oldKey=0;
    if(!find_art(s,&art.old,&oldKey))return 0;
    /* Skip a replacement if firmware already advertises its original logo.
       Canvas matches the known ROM bitmap and the advertised placement. */
    if(art.old.bytes[38]==1)return 1;
    enum { BW=480,BH=270,Pixels=BW*BH*3,Bytes=54+Pixels };
    UINT8 *b=NULL;
    if(bs->AllocatePool(EfiBootServicesData,Bytes,(VOID**)&b)!=EFI_SUCCESS||!b)return 0;
    memset(b,0,54);b[0]='B';b[1]='M';put32le(b+2,Bytes);b[10]=54;b[14]=40;
    put32le(b+18,BW);put32le(b+22,BH);b[26]=1;b[28]=24;put32le(b+34,Pixels);
    for(unsigned j=0;j<BH;j++){
        const Pixel *row=(const Pixel*)(canvas+(412+BH-1-j)*1920+720);
        UINT8 *dest=b+54+j*BW*3;
        for(unsigned i=0;i<BW;i++){
            *dest++=row[i].Blue;*dest++=row[i].Green;*dest++=row[i].Red;
        }
    }
    BootArt next=art.old;
    UINT64 addr=(UINTN)b;
    memcpy(next.bytes+40,&addr,8);next.bytes[38]=1;art_sum(&next);
    BootArt check;UINTN key=0;
    if(!find_art(s,&check,&key)||key!=oldKey||!same(check.bytes,art.old.bytes,56)||
       t->remove(t,oldKey)!=EFI_SUCCESS){bs->FreePool(b);return 0;}
    if(t->install(t,next.bytes,56,&art.installed)!=EFI_SUCCESS){
        t->install(t,art.old.bytes,56,&key);bs->FreePool(b);return 0;
    }
    art.changed=1;art.api=t;art.bmp=b;
    if(!find_art(s,&check,&key)||key!=art.installed||
       !same(check.bytes+36,next.bytes+36,20)){restore_art();return 0;}
    return 1;
}
