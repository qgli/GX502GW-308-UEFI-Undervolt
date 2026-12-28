/* Independent reader in the test loader. Walk QEMU XSDT like an OS. */
static int validate_os_handoff(EFI_SYSTEM_TABLE *st){
    EFI_GUID id=ACPI_20_TABLE_GUID;
    UINT8 *root=0,*xsdt=0,*art=0,*bmp=0;UINT32 len=0;
    for(UINTN j=0;j<st->NumberOfTableEntries;j++){
        EFI_CONFIGURATION_TABLE *e=&st->ConfigurationTable[j];
        unsigned k=0;while(k<16&&((UINT8*)&e->VendorGuid)[k]==((UINT8*)&id)[k])k++;
        if(k==16)root=e->VendorTable;
    }
    if(!root||root[15]<2)return 1;
    memcpy(&xsdt,root+24,8);
    if(!xsdt||xsdt[0]!='X')return 2;
    memcpy(&len,xsdt+4,4);
    if(len<36||len>65536)return 3;
    for(unsigned j=36;j+8<=len;j+=8){
        UINT8 *p=0;memcpy(&p,xsdt+j,8);
        if(p&&p[0]=='B'&&p[1]=='G'&&p[2]=='R'&&p[3]=='T'){
            if(art)return 4;
            art=p;
        }
    }
    if(!art||art[4]!=56)return 5;
    UINT8 sum=0;for(unsigned j=0;j<56;j++)sum+=art[j];
    if(sum||art[38]!=1||art[39]!=0)return 6;
    if(art[48]!=208||art[49]!=2||art[52]!=156||art[53]!=1)return 7;
    memcpy(&bmp,art+40,8);
    if(!bmp||bmp[0]!='B'||bmp[1]!='M'||bmp[28]!=24||bmp[18]!=224||bmp[19]!=1||
        bmp[22]!=14||bmp[23]!=1||bmp[10]!=54)return 8;
    EFI_GUID g=EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID;
    EFI_GRAPHICS_OUTPUT_PROTOCOL *gpu=0;
    if(st->BootServices->LocateProtocol(&g,NULL,(VOID**)&gpu)!=EFI_SUCCESS||!gpu)return 9;
    EFI_GRAPHICS_OUTPUT_BLT_PIXEL *pix=NULL;
    if(st->BootServices->AllocatePool(EfiLoaderData,480*270*4,(VOID**)&pix)!=EFI_SUCCESS)return 10;
    if(gpu->Blt(gpu,pix,EfiBltVideoToBltBuffer,720,412,0,0,480,270,480*4)!=EFI_SUCCESS)return 11;
    for(unsigned y=0;y<270;y++)for(unsigned x=0;x<480;x++){
        UINT8 *p=bmp+54+((269-y)*480+x)*3;EFI_GRAPHICS_OUTPUT_BLT_PIXEL *q=pix+y*480+x;
        if(p[0]!=q->Blue||p[1]!=q->Green||p[2]!=q->Red)return 12;
    }
    st->BootServices->FreePool(pix);
    return 0;
}
