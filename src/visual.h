/* GX502GW 1920x1080 internal display. Only GOP Blt, no raw physical memory. */
typedef struct {UINT32 x,y,w,h,off,len;} Layer;
#include "layers.h"
__asm__(".pushsection .rodata\n.balign 8\n.global gx_data\ngx_data:\n.incbin \"ui.bin\"\n.popsection");
extern const UINT8 gx_data[];
typedef EFI_GRAPHICS_OUTPUT_BLT_PIXEL Pixel;
static EFI_GRAPHICS_OUTPUT_PROTOCOL *gop;
static UINT32 *canvas,*scaled;
static UINTN pw,ph;
static unsigned language;
static int legacy,fit;
static int visual(void){return gop && (!legacy || language) && canvas && scaled;}
static int alloc_pixels(UINTN n,UINT32 **out){
    return st->BootServices->AllocatePool(EfiLoaderData,n*4,(VOID**)out)==EFI_SUCCESS&&*out;
}
static void visual_init(void){
    EFI_BOOT_SERVICES *b=st->BootServices;
    EFI_GUID guid=EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID;
    EFI_GRAPHICS_OUTPUT_PROTOCOL *p=NULL;
    if(b->HandleProtocol(st->ConsoleOutHandle,&guid,(VOID**)&p)!=EFI_SUCCESS||!p){
        if(b->LocateProtocol(&guid,NULL,(VOID**)&p)!=EFI_SUCCESS||!p)return;
    }
    if(!p->Mode||!p->Mode->Info||!p->Blt)return;
    if(p->Mode->Info->HorizontalResolution!=1920||p->Mode->Info->VerticalResolution!=1080){
        for(UINT32 i=0;i<p->Mode->MaxMode && i<128;i++){
            EFI_GRAPHICS_OUTPUT_MODE_INFORMATION *a=NULL;UINTN n=0;
            if(!p->QueryMode||!p->SetMode||p->QueryMode(p,i,&n,&a)!=EFI_SUCCESS||!a)continue;
            int exact=n>=sizeof(*a)&&a->HorizontalResolution==1920&&a->VerticalResolution==1080;
            b->FreePool(a);
            if(exact&&p->SetMode(p,i)==EFI_SUCCESS)break;
        }
    }
    if(!p->Mode||!p->Mode->Info)return;
    pw=p->Mode->Info->HorizontalResolution;ph=p->Mode->Info->VerticalResolution;
    if(pw<800||ph<600||pw>3840||ph>2160||!alloc_pixels(1920*1080,&canvas))return;
    if(pw==1920&&ph==1080)scaled=canvas;
    else if(!alloc_pixels(pw*ph,&scaled))return;
    gop=p;
}
static void visual_free(void){
    if(scaled&&scaled!=canvas)st->BootServices->FreePool(scaled);
    if(canvas)st->BootServices->FreePool(canvas);
    canvas=scaled=NULL;gop=NULL;
}
static void rect(unsigned x,unsigned y,unsigned w,unsigned h,UINT32 v){
    if(w>1920||h>1080||x>1920-w||y>1080-h)return;
    for(unsigned i=0;i<h;i++){
        UINT32 *p=canvas+1920*(y+i)+x;
        for(unsigned j=0;j<w;j++)p[j]=v;
    }
}
static void layer_at(const Layer *l,unsigned x,unsigned y){
    if(l->w>1920||l->h>1080||x>1920-l->w||y>1080-l->h||l->off>=ASSET_BYTES||
       l->len>ASSET_BYTES-l->off||l->len%4)return;
    const UINT8 *p=gx_data+l->off;
    unsigned left=0;UINT32 v=0;
    for(unsigned j=0;j<l->h;j++){
        UINT32 *q=canvas+(y+j)*1920+x;
        for(unsigned i=0;i<l->w;i++){
            if(!left){
                if(p>=gx_data+l->off+l->len)return;
                left=1+p[0];v=p[1]+(p[2]<<8)+(p[3]<<16);p+=4;
            }
            q[i]=v;left--;
        }
    }
}
static void layer(const Layer *l){layer_at(l,l->x,l->y);}
static void ascii_at(unsigned x,unsigned y,const char *s){
    for(;*s&&x<1690;x+=17,s++)layer_at(alphabet[*s>=32&&*s<=126?*s-32:31],x,y);
}
static void number_at(unsigned x,unsigned y,UINT64 v){
    char t[23];int i=22;t[i]=0;do{t[--i]='0'+v%10;v/=10;}while(v);
    ascii_at(x,y,t+i);
}
static int flush_ui(void){
    if(!visual())return 0;
    if(gop->Mode->Info->HorizontalResolution!=pw||gop->Mode->Info->VerticalResolution!=ph)goto bad;
    if(scaled!=canvas){
        /* Default inverse stretch on this 16:9 panel. F selects square-pixel fit. */
        UINTN w=pw,h=ph;
        if(fit){
            if(w*9>h*16)w=h*16/9;else h=w*9/16;
            memset(scaled,0,pw*ph*4);
        }
        UINT32 xs[3840];
        for(UINTN x=0;x<w;x++)xs[x]=x*1920/w;
        for(UINTN y=0;y<h;y++){
            UINT32 *row=scaled+((ph-h)/2+y)*pw+(pw-w)/2,*from=canvas+1920*(y*1080/h);
            for(UINTN x=0;x<w;x++)row[x]=from[xs[x]];
        }
    }
    if(gop->Blt(gop,(Pixel*)scaled,EfiBltBufferToVideo,0,0,0,0,pw,ph,pw*4)==EFI_SUCCESS)return 1;
bad:
    gop=NULL;return 0;
}
static int render_home(int slot,int saved,unsigned timer){
    if(!visual())return 0;
    unsigned l=language;
    if(legacy){
        layer(compact[l]);
        rect(148,337+85*slot,7,50,0xff3046);
        if(saved>=0&&saved<4)layer_at(markers[l],1160,335+85*saved);
        layer_at(states[5*l+(saved<0?4:inherited.core?saved:0)],1160,247);
        return flush_ui();
    }
    layer(homes[l]);layer(figures[slot]);
    layer(states[5*l+(saved<0?4:inherited.core?saved:0)]);
    for(int i=0;i<4;i++)layer(choices[16*l+4*i+(slot==i)*2+(saved==i)]);
    layer(times[11*l+timer]);
    return flush_ui();
}
#include "bgrt.h"
typedef struct LogoProtocol LogoProtocol;
struct LogoProtocol {EFI_STATUS(EFIAPI *set)(LogoProtocol*,Pixel*,UINTN,UINTN,UINTN,UINTN);};
/* Only report the logo after a successful native-resolution draw. */
static void logo_ui(int publish){
    if(!visual())return;
    memset(canvas,0,1920*1080*4);layer(&emblem);
    if(!flush_ui()||!publish||pw!=1920||ph!=1080)return;
    if(publish_art())return;
    EFI_GUID ids[]={{0x4b5dc1df,0x1eaa,0x48b2,{0xa7,0xe9,0xea,0xc4,0x89,0xa0,0x0b,0x5c}},
                    {0xcdea2bd3,0xfc25,0x4c1c,{0xb9,0x7c,0xb3,0x11,0x86,6,0x49,0x90}}};
    for(int i=0;i<2;i++){
        LogoProtocol *api=NULL;
        if(st->BootServices->LocateProtocol(&ids[i],NULL,(VOID**)&api)==EFI_SUCCESS&&api&&api->set){
            for(UINTN row=0;row<270;row++)memcpy(canvas+480*row,canvas+1920*(412+row)+720,480*4);
            api->set(api,(Pixel*)canvas,720,412,480,270);break;
        }
    }
}
