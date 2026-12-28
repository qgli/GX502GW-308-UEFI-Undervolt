from pathlib import Path as P
from mkid import identity,sha
import shutil,subprocess as sp,os,tempfile,time,re,sys,socket
from presets import prefix,labels
base=P.cwd();root=P(os.environ.get('GX_ROOT','/usr'));dirs=root.parent
env=dict(os.environ,LD_LIBRARY_PATH=os.environ.get('GX_LIB','')+':'+str(root/'lib/x86_64-linux-gnu')+':'+str(dirs/'lib/x86_64-linux-gnu'),QEMU_MODULE_DIR=str(root/'lib/x86_64-linux-gnu/qemu'))
idstr='9206bafd-b359-4ce0-a0cb-38c57dbe6550'
def run(*args):
    sp.run([str(i) for i in args],check=True,stdout=sp.DEVNULL)
def fakebuild(f):
    run('sh',f/'build.sh',root,f/'build')
    return f/'build/BOOTX64.EFI'
def mock(t,core='0',ring='0',label='menu',fault=''):
    f=t/label
    shutil.copytree(base/'src',f)
    build=(f/'build.sh').read_text().replace(')" = 1',')" = 0')
    (f/'build.sh').write_text(build)
    (f/'probe.c').write_text('''#include <efi.h>
void *memcpy(void *d,const void *p,UINTN n){for(UINTN i=0;i<n;i++)((char*)d)[i]=((const char*)p)[i];return d;}
EFI_STATUS efi_main(EFI_HANDLE h,EFI_SYSTEM_TABLE *s){
    s->ConOut->OutputString(s->ConOut,L"TEST CHILD STARTED. Returning.\\r\\n");
    return EFI_SUCCESS;
}''')
    if label=='graphics':
        p=f/'probe.c'
        src=p.read_text().replace('EFI_STATUS efi_main',(base/'child.inc').read_text()+'\nEFI_STATUS efi_main')
        src=src.replace('    s->ConOut->OutputString', r'''    int rc=validate_os_handoff(s);
    s->BootServices->Stall(2400000);
    CHAR16 err[]={L'E',L'R',L'R','0'+(rc/10),'0'+(rc%10),0};
    s->ConOut->OutputString(s->ConOut,rc?err:L"BGRT HANDOFF PASS ");
    s->ConOut->OutputString''')
        p.write_text(src)
    testbin=fakebuild(f)
    d=testbin.read_bytes()
    (f/'identity.h').write_text(identity(idstr,len(d),sha(d)))
    child=t/'dummy.efi';child.write_bytes(d)
    mockpower=(f/'limits.h').read_text()
    mockpower=mockpower.split('    __asm__ volatile')[0]+'''
    units=(10u<<16)|3;lo=(14u<<17)|(3u<<22)|0x8000u|560u;
    hi=(1u<<31)|0x8000u|856u;temp=(100u<<16)|(5u<<24);(void)unused;
    '''+'if(!capture)st->ConOut->ClearScreen'+mockpower.split('st->ConOut->ClearScreen',1)[1]
    (f/'limits.h').write_text(mockpower)
    orig=(base/'src/probe.c').read_text()
    (f/'probe.c').write_text(orig.split('EFI_STATUS efi_main')[0]+'''
EFI_STATUS efi_main(EFI_HANDLE h,EFI_SYSTEM_TABLE *s){ st=s;quiet=1;populated=1;fields[1].value=1;ac_raw=150;dc_raw=99;line(L"PRECHECK MOCK");operate(h);preflight_end(1);return EFI_SUCCESS; }
''')
    orig=(f/'trial.h').read_text()
    (f/'trial.h').write_text('''#include "presets.h"
static int right_processor(void){return 1;}
static int unlocked_now(void){return 1;}
static UINT32 regs[3]={MOCK_CORE,0,MOCK_RING};
static unsigned mock_calls;
static int xfer(unsigned i,unsigned c,UINT32 v,UINT32 *r){
    ++mock_calls;
    MOCK_FAULT
    if(c==APPLY){line(L"MOCK APPLY");regs[i]=v;}
    *r=c==CAPS?1024:regs[i];return 1;
}
#include "transaction.h"
'''.replace('MOCK_CORE',core).replace('MOCK_RING',ring).replace('MOCK_FAULT',fault)+orig.split('#include "transaction.h"')[1])
    if label=='graphics':
        p=f/'probe.c'
        p.write_text(p.read_text().replace('EFI_STATUS efi_main',(base/'fixture.inc').read_text()+'\nEFI_STATUS efi_main').replace('st=s;quiet=1;', 'st=s;if(!prepare_test_table()){line(L"MOCK BGRT ERROR");return EFI_ABORTED;}quiet=1;'))
    app=fakebuild(f)
    return app,child
def nvme(t,child):
    disk=t/'unit.img'
    with disk.open('wb') as o:o.truncate(320*1024*1024)
    run('sgdisk','-n1:4096:618495','-t1:ef00','-u1:'+idstr,disk)
    run('mkfs.fat','-F32','--offset=4096',disk,'307200')
    where=str(disk)+'@@2097152'
    for d in ['::EFI','::EFI/Microsoft','::EFI/Microsoft/Boot','::EFI/GX502GW','::EFI/Boot']:
        run('mmd','-i',where,d)
    run('mcopy','-i',where,child,'::EFI/Microsoft/Boot/bootmgfw.efi')
    return disk
def test(t,app,disk,name,steps,expect,forbid):
    usb=t/'usb'
    (usb/'EFI/BOOT').mkdir(parents=True,exist_ok=True)
    shutil.copyfile(app,usb/'EFI/BOOT/BOOTX64.EFI')
    sock=t/(name+'.sock');log=base/('q-'+name+'.log')
    args=[root/'bin/qemu-system-x86_64','-machine','q35,accel=tcg','-cpu','max','-m','256','-nodefaults','-no-reboot','-display','none','-L',root/'share/qemu','-bios',root/'share/OVMF/OVMF.fd','-serial','stdio','-monitor','unix:'+str(sock)+',server=on,wait=off','-net','none','-drive','format=raw,file=fat:ro:'+str(usb)+',if=ide,snapshot=on,media=disk','-drive','if=none,id=n0,format=raw,snapshot=on,file='+str(disk),'-device','nvme,drive=n0,serial=TEST001']
    run('mcopy','-o','-i',str(disk)+'@@2097152',app,'::EFI/BOOT/BOOTX64.EFI')
    args=[a for a in args if not str(a).startswith('format=raw,file=fat:ro:')]
    del args[args.index('-drive')]
    if name=='firmware':args+=['-smbios','type=0,version=GX502GW.308,date=02/15/2020','-smbios','type=2,product=GX502GW']
    if os.environ.get('GX_VGA') and name.startswith('display'):
        args+=['-device','VGA,romfile='+os.environ['GX_VGA']+',xres=1920,yres=1080']
    def read():return re.sub(r'\x1b\[[0-9;=?]*[a-zA-Z]','',log.read_text(errors='replace'))
    with log.open('wb') as out:
        proc=sp.Popen(args,env=env,stdout=out,stderr=sp.STDOUT,stdin=sp.DEVNULL)
        try:
            def wait(word):
                end=time.monotonic()+36
                while time.monotonic()<end and proc.poll()==None:
                    if word in read():return
                    time.sleep(.09)
                raise RuntimeError('Not found '+word+' in '+read()[-900:])
            for word,key in steps:
                wait(word);time.sleep(.35)
                with socket.socket(socket.AF_UNIX) as s:
                    s.connect(str(sock));s.settimeout(2);s.recv(4096)
                    s.sendall(('sendkey '+key+'\n').encode());time.sleep(.22)
            wait(expect);time.sleep(.35)
            for no in forbid:assert no not in read(),read()[-450:]
            print('PASS',name,expect,flush=True)
        finally:
            proc.terminate();proc.wait(timeout=6)

with tempfile.TemporaryDirectory(prefix='gx141-') as name:
    t=P(name);app,child=mock(t);disk=nvme(t,child)
    def put(v,fn='::EFI/GX502GW/PROFILE.DAT'):
        f=t/'profile';f.write_bytes(v)
        run('mcopy','-o','-i',str(disk)+'@@2097152',f,fn)
    def setslot(v):
        put((prefix.encode()+bytes([48+v,13,10]))*64)
    pause='Countdown paused'
    sel='Windows in 10 s'
    for key in '0123':
        setslot(0)
        keys=['down']*int(key)+(['right'] if int(key)%2 else [])+['ret']
        test(t,app,disk,'profile'+key,[(sel if i==0 else pause,k) for i,k in enumerate(keys)],'Safe profile 0 mV saved' if key!='0' else 'No voltage change.', ['OFFSET RESET NOT VERIFIED','Profile save unverified','Boot check failed'])
        s=(base/('q-profile'+key+'.log')).read_text()
        assert 'TEST CHILD STARTED' in s and 'Starting Windows' in s
        if key!='0':
            assert 'RESTORED:' in s and labels[int(key)] in s.split('READBACK MATCH')[-1]
    setslot(2)
    test(t,app,disk,'timeout',[],'Safe profile 0 mV saved',['OFFSET RESET NOT VERIFIED'])
    s=(base/'q-timeout.log').read_text()
    assert 'Starting Windows' in s and 'READBACK MATCH' in s and labels[2] in s.split('READBACK MATCH')[-1] and 'TEST CHILD STARTED' in s
    setslot(2)
    test(t,app,disk,'reset',[(sel,'esc'),(pause,'ret')],'No voltage change.',['READBACK MATCH'])
    test(t,app,disk,'verify',[(sel,'right'),(pause,'v')],'VERIFIED: Windows',['READBACK MATCH','TEST CHILD STARTED'])
    put(b'X'*512)
    test(t,app,disk,'badstate',[(sel,'3'),(pause,'ret')],'No voltage change.',['READBACK MATCH'])
    assert 'Profile invalid' in (base/'q-badstate.log').read_text()
    warm,child=mock(t,'SLOT_2','SLOT_2','retained')
    def result(name):
        return re.sub(r'\x1b\[[0-9;=?]*[a-zA-Z]','',(base/('q-'+name+'.log')).read_text(errors='replace'))
    def before_child(name):
        s=result(name)
        assert 'TEST CHILD STARTED' in s and 'Retained / verified' in s
        return s.split('TEST CHILD STARTED')[0]
    forbid=['Starting Windows','MOCK APPLY','TEST CHILD STARTED']
    test(t,warm,disk,'warmbadprofile',[],'do not match the saved profile',forbid)
    setslot(2)
    test(t,warm,disk,'warmtimeout',[],'Windows handoff returned',['NOT VERIFIED','No offset writes.'])
    s=before_child('warmtimeout')
    assert 'KEEPING VERIFIED OFFSET' in s and 'MOCK APPLY' not in s and 'Windows in 10 s' in s
    assert f'Core {labels[2]} mV    Cache {labels[2]} mV' in s and 'READBACK MATCH' in s
    assert result('warmtimeout').split('TEST CHILD STARTED')[1].count('MOCK APPLY')==2
    test(t,warm,disk,'warmenter',[(sel,'ret')],'Windows handoff returned',['NOT VERIFIED'])
    assert 'MOCK APPLY' not in before_child('warmenter')
    test(t,warm,disk,'warmzero',[(sel,'0'),(pause,'ret')],'Retained offsets were cleared.',['KEEPING VERIFIED','NOT VERIFIED'])
    s=before_child('warmzero')
    assert s.count('MOCK APPLY')==2 and 'Both offsets read 0.00 mV after reset.' in s
    test(t,warm,disk,'warmchange',[(sel,'up'),(pause,'ret')],'Safe profile 0 mV saved',['KEEPING VERIFIED','NOT VERIFIED'])
    s=before_child('warmchange')
    assert s.count('MOCK APPLY')==4 and f'Core {labels[1]} mV    Cache {labels[1]} mV' in s.split('RETAINED OFFSETS CLEARED:')[1]
    test(t,warm,disk,'warmquit',[(sel,'q')],'RETAINED OFFSETS CLEARED:',['TEST CHILD STARTED','NOT VERIFIED'])
    assert result('warmquit').count('MOCK APPLY')==2
    setslot(1)
    test(t,warm,disk,'warmslot',[],'do not match the saved profile',forbid)
    setslot(2)
    mixed,_=mock(t,'SLOT_2','SLOT_1','mixed')
    test(t,mixed,disk,'warmmixed',[],'do not match the saved profile',forbid)
    extra,_=mock(t,'SLOT_2|1u','SLOT_2|1u','extra')
    test(t,extra,disk,'warmextra',[],'do not match the saved profile',forbid)
    drift,_=mock(t,'SLOT_2','SLOT_2','drift','if(mock_calls==9)regs[2]=0;')
    test(t,drift,disk,'warmdrift',[(sel,'ret')],'state changed before handoff',forbid)
    failed,_=mock(t,'SLOT_2','SLOT_2','failed','if(c==APPLY)return 0;')
    test(t,failed,disk,'warmfailed',[(sel,'esc'),(pause,'ret')],'OFFSET RESET NOT VERIFIED',['TEST CHILD STARTED','Starting Windows'])
    put(b'X','::EFI/Microsoft/Boot/bootmgfw.efi')
    test(t,warm,disk,'warmbadwin',[(sel,'ret')],'Windows loader not verified',forbid)
    setslot(3)
    put(b'X','::EFI/Microsoft/Boot/bootmgfw.efi')
    test(t,app,disk,'badwin',[(sel,'right'),(pause,'ret')],'Safe profile 0 mV saved',['READBACK MATCH','TEST CHILD STARTED'])
    for case,word in [('wrong','SMBIOS board, BIOS or date not matched'),('firmware','Baseline or module guard failed')]:
        test(t,base/'build/BOOTX64.EFI',disk,case,[],word,[sel,'TEST CHILD STARTED'])
