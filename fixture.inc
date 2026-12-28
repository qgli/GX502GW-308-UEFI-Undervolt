/* Synthetic BGRT used only inside QEMU. Use OVMF's actual SDT/table interfaces. */
static int prepare_test_table(void){
    GxTables *t=NULL;GxSdt *s=NULL;EFI_BOOT_SERVICES *bs=st->BootServices;
    if(bs->LocateProtocol(&gx_sdt,NULL,(VOID**)&s)!=EFI_SUCCESS||
       bs->LocateProtocol(&gx_act,NULL,(VOID**)&t)!=EFI_SUCCESS)return 0;
    for(UINTN i=0;i<256;i++){
        UINT8 *p=NULL;UINTN k=0;UINT32 v=0;
        EFI_STATUS r=s->get(i,&p,&v,&k);
        if(r==EFI_NOT_FOUND)break;
        if(r!=EFI_SUCCESS||!p)return 0;
        if(same(p,"BGRT",4)){if(t->remove(t,k)!=EFI_SUCCESS)return 0;break;}
    }
    BootArt old={{0}};UINT8 *p=old.bytes;
    memcpy(p,"BGRT",4);p[4]=56;p[8]=1;memcpy(p+10,"GXTEST",6);memcpy(p+16,"GOPCHECK",8);
    p[36]=1;p[38]=0;UINT8 *b=NULL;
    if(bs->AllocatePool(EfiBootServicesData,388854,(VOID**)&b)!=EFI_SUCCESS)return 0;
    memset(b,0,388854);b[0]='B';b[1]='M';put32le(b+2,388854);b[10]=54;b[14]=40;
    put32le(b+18,480);put32le(b+22,270);b[26]=1;b[28]=24;put32le(b+34,388800);
    memcpy(p+40,&b,8);put32le(p+48,720);put32le(p+52,412);art_sum(&old);
    UINTN k=0;if(t->install(t,p,56,&k)!=EFI_SUCCESS)return 0;
    BootArt state;
    return find_art(s,&state,&k)&&!state.bytes[38];
}
