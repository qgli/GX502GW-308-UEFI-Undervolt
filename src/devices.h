/* Only enumerate volumes on USB paths. Open files read-only. Honor firmware
   LoadImage policy. No automatic external boot or persistent Boot#### edits. */
static const CHAR16 external_name[]=L"\\EFI\\BOOT\\BOOTX64.EFI";
typedef struct {
    EFI_HANDLE handle;
    UINT32 mid,part;
    UINTN pathlen;
    UINT64 mib;
    char label[21];
    UINT8 path[1024+8+sizeof(external_name)] __attribute__((aligned(8)));
} Removable;
static Removable removable[12];
static int inspect_usb(EFI_HANDLE h,Removable *r){
    EFI_BOOT_SERVICES *bs=st->BootServices;
    EFI_GUID pathid=EFI_DEVICE_PATH_PROTOCOL_GUID,fsid=EFI_SIMPLE_FILE_SYSTEM_PROTOCOL_GUID;
    EFI_GUID blkid=EFI_BLOCK_IO_PROTOCOL_GUID,volid=EFI_FILE_SYSTEM_INFO_ID;
    UINT8 *p=NULL;EFI_BLOCK_IO_PROTOCOL *b=NULL;EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *fs=NULL;
    if(!h||h==system_partition||bs->HandleProtocol(h,&pathid,(VOID**)&p)!=EFI_SUCCESS||!p)return 0;
    UINTN n=0;int usb=0,end=0;
    memset(r,0,sizeof(*r));
    for(int k=0;k<48&&n<=1020;k++){
        UINT8 *q=p+n;UINTN len=readle16(q+2);
        if(len<4||len>1024-n)return 0;
        if(q[0]==0x7f){end=q[1]==0xff&&len==4;break;}
        if(q[0]==3&&(q[1]==5||q[1]==15||q[1]==16))usb=1;
        if(q[0]==4){
            if(q[1]!=1||len!=42)return 0;
            r->part=readle32(q+4);
        }
        n+=len;
    }
    if(!usb||!end||bs->HandleProtocol(h,&blkid,(VOID**)&b)!=EFI_SUCCESS||!b||!b->Media||
       !b->Media->MediaPresent||bs->HandleProtocol(h,&fsid,(VOID**)&fs)!=EFI_SUCCESS||!fs)return 0;
    r->mid=b->Media->MediaId;r->handle=h;r->pathlen=n;memcpy(r->path,p,n);
    r->mib=((b->Media->LastBlock+1)*b->Media->BlockSize)>>20;
    EFI_FILE_HANDLE root=NULL,file=NULL;
    if(fs->OpenVolume(fs,&root)!=EFI_SUCCESS||!root)return 0;
    EFI_STATUS rc=root->Open(root,&file,(CHAR16*)external_name,EFI_FILE_MODE_READ,0);
    if(rc!=EFI_SUCCESS||!file){root->Close(root);return 0;}
    UINT8 sig[2];UINTN sz=2;rc=file->Read(file,&sz,sig);file->Close(file);
    UINT8 info[512] __attribute__((aligned(8)));UINTN len=sizeof(info);
    if(root->GetInfo(root,&volid,&len,info)==EFI_SUCCESS&&len<=sizeof(info)){
        UINTN off=SIZE_OF_EFI_FILE_SYSTEM_INFO;
        for(unsigned i=0;i<20&&off+1<len;i++,off+=2){
            UINT16 c=readle16(info+off);if(!c)break;r->label[i]=c>=32&&c<=126?(char)c:'?';
        }
    }
    root->Close(root);
    return rc==EFI_SUCCESS&&sz==2&&sig[0]=='M'&&sig[1]=='Z';
}
static int scan_usb(void){
    EFI_HANDLE *hh=NULL;UINTN n=0;int count=0;
    EFI_GUID guid=EFI_SIMPLE_FILE_SYSTEM_PROTOCOL_GUID;
    EFI_BOOT_SERVICES *b=st->BootServices;
    if(b->LocateHandleBuffer(ByProtocol,&guid,NULL,&n,&hh)==EFI_SUCCESS&&hh){
        for(UINTN i=0;i<n&&count<12;i++)if(inspect_usb(hh[i],&removable[count]))count++;
        b->FreePool(hh);
    }
    return count;
}
static EFI_HANDLE one_time;
static int load_usb(EFI_HANDLE parent,int index){
    Removable *r=&removable[index],check;
    if(!inspect_usb(r->handle,&check)||!same(&check,r,sizeof(check)))return 0;
    UINT8 *fp=check.path+check.pathlen;UINT16 len=4+sizeof(external_name);
    fp[0]=4;fp[1]=4;fp[2]=(UINT8)len;fp[3]=0;
    memcpy(fp+4,external_name,sizeof(external_name));
    fp[len]=127;fp[len+1]=255;fp[len+2]=4;fp[len+3]=0;
    EFI_BOOT_SERVICES *b=st->BootServices;EFI_HANDLE app=NULL;
    EFI_GUID id=EFI_LOADED_IMAGE_PROTOCOL_GUID;EFI_LOADED_IMAGE_PROTOCOL *li=NULL;
    if(b->LoadImage(FALSE,parent,(EFI_DEVICE_PATH*)check.path,NULL,0,&app)==EFI_SUCCESS&&app&&
       b->HandleProtocol(app,&id,(VOID**)&li)==EFI_SUCCESS&&li&&li->DeviceHandle==check.handle&&
       li->ImageCodeType==EfiLoaderCode&&li->ParentHandle==parent){
        one_time=app;return 1;
    }
    if(app)b->UnloadImage(app);
    return 0;
}
static void picker_screen(int count,int selected,int err){
    if(visual()){
        layer(devices[language]);
        rect(140,413,1640,100,0x111112);layer(notices[4*language+3]);
        int top=selected>3?selected-3:0;
        for(int j=top;j<count&&j<top+3;j++){
            unsigned y=522+(j-top)*110;Removable *a=&removable[j];
            rect(140,y,1640,100,0x111112);
            ascii_at(200,y+25,"USB");number_at(280,y+25,j+1);
            ascii_at(360,y+25,a->label);number_at(755,y+25,a->mib);
            layer_at(parts[language],905,y+25);number_at(1110,y+25,a->part);
            ascii_at(1310,y+25,"UEFI / BOOTX64.EFI");
        }
        rect(140,selected==0?413:522+(selected-1-top)*110,6,100,0xff3046);
        layer(notices[4*language+(err?2:count?1:0)]);
        if(flush_ui())return;
    }
    st->ConOut->ClearScreen(st->ConOut);
    line(L"F8   One-time boot at stock voltage. Use only trusted media.");
    line(selected?L"    Internal Windows":L"  > Internal Windows");
    for(int i=0;i<count;i++){
        show(selected==i+1?L"  > USB ":L"    USB ");num(i+1,10);show(L"  ");
        num(removable[i].mib,10);show(L" MiB   Partition ");num(removable[i].part,10);
        show(L"   ");
        for(char *s=removable[i].label;*s;s++){CHAR16 val[]={*s,0};show(val);}
        line(L"");
    }
    if(err)line(L"Boot failed or media changed. R to rescan.");
    else if(!count)line(L"No bootable USB. R to rescan.");
    line(L"Up/Down  Select    Enter  Start once    R  Rescan    Esc  Back");
}
static int pick_once(EFI_HANDLE image,int saved){
    EFI_BOOT_SERVICES *b=st->BootServices;int n=scan_usb(),pos=0,error=0;
    EFI_EVENT e=st->ConIn->WaitForKey;
    for(;;){
        picker_screen(n,pos,error);UINTN i=0;EFI_INPUT_KEY k={0};
        if(b->WaitForEvent(1,&e,&i)!=EFI_SUCCESS||st->ConIn->ReadKeyStroke(st->ConIn,&k)!=EFI_SUCCESS)return 0;
        if(k.ScanCode==SCAN_ESC)return 1;
        if(k.ScanCode==SCAN_UP&&pos)pos--;
        else if(k.ScanCode==SCAN_DOWN&&pos<n)pos++;
        else if(k.UnicodeChar=='l'||k.UnicodeChar=='L')language=(language+1)%3;
        else if(k.UnicodeChar=='r'||k.UnicodeChar=='R'){n=scan_usb();pos=error=0;}
        else if(k.UnicodeChar==CHAR_CARRIAGE_RETURN){
            one_time=NULL;
            if(pos==0){if(load_target(image)==EFI_SUCCESS){one_time=child;child=NULL;}}
            else load_usb(image,pos-1);
            if(one_time){
                if(inherited.core)reset_checked(saved);
                Pair z={0};
                if(!unlocked_now()||!get_pair(&z)||!both_are(z,0))
                    stop_machine(L"Cannot verify stock voltage for one-time boot.");
                if(!visual())line(L"ONE-TIME BOOT. Stock voltage, saved profile unchanged.");
                logo_ui(pos==0);
                b->StartImage(one_time,NULL,NULL);
                restore_art();
                one_time=NULL;
                /* Never apply a new offset in this image after an external
                   loader ran. Return to firmware at stock only. */
                line(L"One-time loader returned. Returning to firmware.");
                return -1;
            }
            error=1;
        }
    }
}
