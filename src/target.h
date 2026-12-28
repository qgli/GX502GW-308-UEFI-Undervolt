/* Use only the intended internal NVMe ESP. All disk I/O here is read-only.
   Validate the boot manager before any tuning and pass the same bytes and
   their full path to LoadImage. UEFI's own image security policy still applies. */
#include "identity.h"
static const CHAR16 winpath[]=L"\\EFI\\Microsoft\\Boot\\bootmgfw.efi";
static UINT16 readle16(const UINT8 *p){return (UINT16)p[0]+((UINT16)p[1]<<8);}
static UINT32 readle32(const UINT8 *p){return readle16(p)+((UINT32)readle16(p+2)<<16);}
static UINT64 readle64(const UINT8 *p){return readle32(p)+((UINT64)readle32(p+4)<<32);}
static UINTN good_esp(const UINT8 *path){
    UINTN off=0; int nvme=0,hd=0;
    if(!path)return 0;
    for(unsigned k=0;k<64 && off<2048;k++){
        const UINT8 *p=path+off;
        UINT16 size=readle16(p+2);
        if(size<4 || size>2048-off) return 0;
        if(p[0]==0x7f)return p[1]==0xff && size==4 && hd && nvme ? off:0;
        if(hd)return 0;
        if(p[0]==3){
            if(p[1]==0x17 && size==16)nvme=1;
            if(p[1]==5 || p[1]==0xf || p[1]==0x10)return 0;
        }
        if(p[0]==4){
            if(p[1]!=1 || size!=42 || !nvme || p[40]!=2 || p[41]!=2 ||
               readle32(p+4)!=1 || readle64(p+8)!=4096 || readle64(p+16)!=614400 ||
               !digest_matches(p+24,16,esp_id_sha))return 0;
            hd=1;
        }
        off+=size;
    }
    return 0;
}
static EFI_HANDLE child;
static EFI_STATUS child_result;
static EFI_HANDLE system_partition;
static EFI_STATUS locate_target(UINT8 *full, UINTN *outlen){
    EFI_BOOT_SERVICES *bs=st->BootServices;
    EFI_GUID pathid=EFI_DEVICE_PATH_PROTOCOL_GUID,fsid=EFI_SIMPLE_FILE_SYSTEM_PROTOCOL_GUID;
    EFI_GUID blkid=EFI_BLOCK_IO_PROTOCOL_GUID;
    EFI_HANDLE *hh=NULL,target=NULL; UINTN n=0,pathlen=0;

    EFI_STATUS rc=bs->LocateHandleBuffer(ByProtocol,&fsid,NULL,&n,&hh);
    if(rc!=EFI_SUCCESS || !hh)return EFI_NOT_FOUND;
    unsigned found=0;
    for(UINTN j=0;j<n;j++){
        UINT8 *p=NULL; EFI_BLOCK_IO_PROTOCOL *b=NULL;
        if(bs->HandleProtocol(hh[j],&pathid,(VOID**)&p)!=EFI_SUCCESS) continue;
        UINTN len=good_esp(p);
        if(!len) continue;
        if(bs->HandleProtocol(hh[j],&blkid,(VOID**)&b)!=EFI_SUCCESS || !b || !b->Media ||
           b->Media->RemovableMedia || !b->Media->MediaPresent || !b->Media->LogicalPartition ||
           b->Media->BlockSize!=512 || b->Media->LastBlock!=614399)continue;
        found++;target=hh[j];pathlen=len;memcpy(full,p,len);
    }
    bs->FreePool(hh);
    if(found!=1){line(L"Expected one matching internal Windows ESP. Stopped.");return EFI_NOT_FOUND;}
    *outlen=pathlen;
    system_partition=target;
    return EFI_SUCCESS;
}
static EFI_STATUS open_esp(EFI_FILE_HANDLE *root){
    *root=NULL;
    EFI_GUID fsid=EFI_SIMPLE_FILE_SYSTEM_PROTOCOL_GUID;
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *fs=NULL;
    if(!system_partition || st->BootServices->HandleProtocol(system_partition,&fsid,(VOID**)&fs)!=EFI_SUCCESS || !fs) return EFI_NOT_FOUND;
    EFI_STATUS rc=fs->OpenVolume(fs,root);
    return (rc==EFI_SUCCESS && *root)?EFI_SUCCESS:EFI_NOT_FOUND;
}
static EFI_STATUS verified_file(const CHAR16 *name,UINTN size,const UINT8 *expected,VOID **out){
    EFI_BOOT_SERVICES *bs=st->BootServices;
    *out=NULL;
    EFI_FILE_HANDLE root=NULL,file=NULL;
    if(open_esp(&root)!=EFI_SUCCESS)return EFI_NOT_FOUND;
    EFI_STATUS rc=root->Open(root,&file,(CHAR16*)name,EFI_FILE_MODE_READ,0);
    root->Close(root);
    if(rc!=EFI_SUCCESS || !file)return EFI_NOT_FOUND;
    VOID *data=NULL;UINTN count=size+1;
    rc=bs->AllocatePool(EfiLoaderData,count,&data);
    if(rc!=EFI_SUCCESS||!data){file->Close(file);return EFI_OUT_OF_RESOURCES;}
    rc=file->Read(file,&count,data);file->Close(file);
    if(rc!=EFI_SUCCESS||count!=size||!digest_matches(data,count,expected)){
        bs->FreePool(data);return EFI_LOAD_ERROR;
    }
    *out=data;return EFI_SUCCESS;
}
static EFI_STATUS load_target(EFI_HANDLE self){
    EFI_BOOT_SERVICES *bs=st->BootServices;
    EFI_GUID liid=EFI_LOADED_IMAGE_PROTOCOL_GUID;
    UINT8 full[2048+4+sizeof(winpath)+4] __attribute__((aligned(8)));
    UINTN pathlen=0;
    EFI_HANDLE previous=system_partition;
    if(locate_target(full,&pathlen)!=EFI_SUCCESS||system_partition!=previous)return EFI_NOT_FOUND;
    EFI_HANDLE target=system_partition;
    UINTN sz=sizeof(winpath);
    const CHAR16 *bootpath=winpath;
    UINT8 *fp=full+pathlen;UINT16 len=4+sz;
    fp[0]=4;fp[1]=4;fp[2]=(UINT8)len;fp[3]=(UINT8)(len>>8);
    memcpy(fp+4,bootpath,sz);
    fp[len]=0x7f;fp[len+1]=0xff;fp[len+2]=4;fp[len+3]=0;
    VOID *data=NULL;
    UINTN count=LOADER_SIZE;
    EFI_STATUS rc=verified_file(bootpath,count,win_sha,&data);
    if(rc!=EFI_SUCCESS){
        line(L"Selected loader changed or unavailable. No tuning.");return rc;
    }
    EFI_LOADED_IMAGE_PROTOCOL *info=NULL;
    child=NULL;
    rc=bs->LoadImage(FALSE,self,(EFI_DEVICE_PATH*)full,data,count,&child);
    bs->FreePool(data);
    if(rc==EFI_SUCCESS && child){
        rc=bs->HandleProtocol(child,&liid,(VOID**)&info);
        if(rc==EFI_SUCCESS && info && info->DeviceHandle==target &&
           info->FilePath && same(info->FilePath,fp,4) &&
           same(info->FilePath,fp,len+4))return EFI_SUCCESS;
        line(L"Loaded image device or path not confirmed.");
        rc=EFI_LOAD_ERROR;
    }
    if(child)bs->UnloadImage(child);
    child=NULL;
    return rc==EFI_SUCCESS?EFI_LOAD_ERROR:rc;
}
