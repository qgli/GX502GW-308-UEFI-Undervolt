/* The installer preallocates this one sector on the local ESP. No create,
   delete, rename, truncation or write to any other file from this image. */
#define STATE_FILE L"\\EFI\\GX502GW\\PROFILE.DAT"
static void state_bytes(UINT8 *v,unsigned index){
    for(unsigned j=0;j<512;j+=8){
        memcpy(v+j,PROFILE_PREFIX,5); v[j+5]='0'+index; v[j+6]=13; v[j+7]=10;
    }
}
static int get_slot(void){
    EFI_FILE_HANDLE root=NULL,file=NULL;
    if(open_esp(&root)!=EFI_SUCCESS)return -1;
    EFI_STATUS rc=root->Open(root,&file,STATE_FILE,EFI_FILE_MODE_READ,0);root->Close(root);
    if(rc!=EFI_SUCCESS || !file)return -1;
    UINT8 v[513],expected[512];UINTN n=sizeof(v);
    rc=file->Read(file,&n,v);file->Close(file);
    if(rc!=EFI_SUCCESS||n!=512)return -1;
    for(unsigned j=0;j<4;j++){
        state_bytes(expected,j);
        if(same(v,expected,512))return j;
    }
    return -1;
}
static int store_slot(unsigned slot){
    if(slot>3)return 0;
    int current=get_slot();
    if(current<0)return 0;
    if(slot==(unsigned)current)return 1;
    EFI_FILE_HANDLE root=NULL,file=NULL;
    if(open_esp(&root)!=EFI_SUCCESS)return 0;
    EFI_STATUS rc=root->Open(root,&file,STATE_FILE,EFI_FILE_MODE_READ|EFI_FILE_MODE_WRITE,0);
    root->Close(root);
    if(rc!=EFI_SUCCESS||!file)return 0;
    UINT8 v[512];UINTN n=sizeof(v);state_bytes(v,slot);
    rc=file->Write(file,&n,v);
    if(rc==EFI_SUCCESS&&n==512)rc=file->Flush(file);
    EFI_STATUS end=file->Close(file);
    return rc==EFI_SUCCESS&&end==EFI_SUCCESS&&n==512&&get_slot()==(int)slot;
}
