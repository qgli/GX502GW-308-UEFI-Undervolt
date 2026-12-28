from pathlib import Path as P
import json
from PIL import Image,ImageChops
src=P('qtest.py').read_text()
exec(src[:src.index('with tempfile.TemporaryDirectory')])
with tempfile.TemporaryDirectory(prefix='gx-gop-') as tmp:
 t=P(tmp);app,child=mock(t,'SLOT_2','SLOT_2','graphics');disk=nvme(t,child)
 def put(path,f):run('mcopy','-o','-i',str(disk)+'@@2097152',f,path)
 pref=t/'profile';pref.write_bytes((prefix.encode()+b'2\r\n')*64)
 put('::EFI/GX502GW/PROFILE.DAT',pref);put('::EFI/BOOT/BOOTX64.EFI',app)
 # Synthetic device: benign test EFI returning to OVMF, not a Windows environment.
 usb=t/'usb.img'
 with open(usb,'wb') as f:f.truncate(64*1024*1024)
 run('mkfs.fat','-F32','-n','TEST_PE',usb)
 for path in ['::EFI','::EFI/BOOT']:run('mmd','-i',usb,path)
 run('mcopy','-i',usb,child,'::EFI/BOOT/BOOTX64.EFI')
 sock=t/'qmp';log=base/'gop-log.txt'
 def query(cmd,**kw):
  pipe.write((json.dumps({'execute':cmd,'arguments':kw})+'\n').encode())
  while True:
   obj=json.loads(pipe.readline())
   if 'return' in obj:return obj['return']
   if 'error' in obj:raise ValueError(obj)
 def send(key,delay=.46):
  query('human-monitor-command',**{'command-line':'sendkey '+key});time.sleep(delay)
 def shot(name):
  query('screendump',filename=str(t/'screen.ppm'))
  a=Image.open(t/'screen.ppm').convert('RGB')
  if name:a.save(base/(name+'.png'));print(name,a.size,flush=True)
  return a
 def wait(txt,secs=35):
  limit=time.monotonic()+secs
  while proc.poll()==None and time.monotonic()<limit:
   if txt in log.read_text(errors='ignore'):return
   time.sleep(.08)
  raise Exception('missing '+txt+': '+log.read_text(errors='ignore')[-450:])
 def boot(case,w=1920,h=1080):
  global proc,pipe
  args=[root/'bin/qemu-system-x86_64','-machine','q35,accel=tcg','-cpu','max','-m','384','-nodefaults','-no-reboot','-display','none','-L',root/'share/qemu','-bios',root/'share/OVMF/OVMF.fd','-serial','stdio','-qmp','unix:'+str(sock)+',server=on,wait=off','-net','none','-drive','if=none,id=n0,format=raw,snapshot=on,file='+str(disk),'-device','nvme,drive=n0,serial=TEST001,bootindex=1','-device','VGA,romfile='+os.environ['GX_VGA']+',xres='+str(w)+',yres='+str(h)]
  if case=='aspect':
   # Limit the emulated VGA adapter to a 4:3 1024x768 framebuffer.
   args[-1]=args[-1].replace('xres=1920,yres=1080','xres=1024,yres=768,vgamem_mb=4')
  if case=='bios':
   ovmf=root/'share/OVMF'
   shutil.copyfile(ovmf/'OVMF_VARS.fd',t/'vars.fd')
   a=args.index('-bios');del args[a:a+2]
   args.remove('-no-reboot')
   args+=['-drive','if=pflash,format=raw,unit=0,readonly=on,file='+str(ovmf/'OVMF_CODE.fd'),'-drive','if=pflash,format=raw,unit=1,file='+str(t/'vars.fd')]
  args[args.index('if=none,id=n0,format=raw,snapshot=on,file='+str(disk))]='if=none,id=n0,format=raw,file='+str(disk)
  put('::EFI/GX502GW/PROFILE.DAT',pref)
  if case=='usb':args+=['-device','qemu-xhci,id=usb','-drive','if=none,id=u0,format=raw,snapshot=on,file='+str(usb),'-device','usb-storage,bus=usb.0,drive=u0,bootindex=2']
  with log.open('wb') as out:
   proc=sp.Popen(args,env=env,stdout=out,stderr=sp.STDOUT,stdin=sp.DEVNULL)
   try:
    wait('BdsDxe: starting')
    with socket.socket(socket.AF_UNIX) as s:
     s.connect(str(sock));s.settimeout(12)
     pipe=s.makefile('rwb',buffering=0)
     pipe.readline();query('qmp_capabilities')
     for i in range(34):
      time.sleep(.18)
      a=shot(None)
      if a.size==(1920,1080) and a.getpixel((200,174))==(50,50,52):break
      if case=='aspect' and a.size==(1024,768) and a.getpixel((99,124))==(50,50,52):break
     pre=log.read_text(errors='ignore')
     assert 'PRECHECK MOCK' not in pre and 'Initial readback' not in pre
     a=shot('vm-'+case)
     if case=='aspect':
      assert a.size==(1024,768),a.size
      send('f');b=shot('vm-letterbox')
      assert b.crop((0,0,1024,96)).getbbox() is None
      assert b.crop((0,672,1024,768)).getbbox() is None
      assert b.getbbox() is not None
      print('PASS 4:3 GOP compensation and fit',flush=True)
      return
     if a.size!=(1920,1080):raise Exception('Unexpected resolution')
     assert ImageChops.difference(a.crop((0,0,1920,810)),Image.open('GXBOOT-en.png').crop((0,0,1920,810))).getbbox()==None
     if case=='l10n':
      seen={}
      for code in ['en','zh','ja']:
       if code!='en':send('l')
       for k,page in [('i','locks'),('p','limits'),('v','verified'),('f8','device'),('t','compact')]:
        send(k);a=shot('vm-'+code+'-'+page)
        if not (code=='en' and k=='t'):
         assert a.crop((130,185,1800,940)).getbbox()
         box=(140,370,1780,904) if k in ('i','p') else (130,185,1800,940)
         key=sha(a.crop(box).tobytes())
         assert key not in seen,(code,page,seen.get(key))
         seen[key]=(code,page)
        send('t' if k=='t' else 'esc')
      print('PASS three languages across locks, limits, loader, F8 and text',flush=True)
      return
     if case=='diagnostic':
      send('l');send('i');shot('vm-locks');send('esc')
      send('p');shot('vm-limits');send('esc')
      send('l');send('v');shot('vm-verified');send('esc')
      send('f8');send('ret');wait('TEST CHILD STARTED',8)
     if case=='lang':
      for code in ['zh','ja','en']:
       send('l');a=shot('vm-'+code)
       assert ImageChops.difference(a.crop((0,0,1920,810)),Image.open('GXBOOT-'+code+'.png').crop((0,0,1920,810))).getbbox()==None
      send('f8');shot('vm-empty');send('esc');send('t');wait('Countdown paused')
      send('t');send('l');send('up');shot('vm-light')
      send('ret');time.sleep(.15);a=shot('vm-direct');time.sleep(.45);b=shot('vm-rog');assert ImageChops.difference(a,b).getbbox() is None;assert b.crop((720,412,1200,682)).tobytes()==Image.open('firmware/original.bmp').convert('RGB').tobytes();wait('TEST CHILD STARTED')
      assert 'READBACK MATCH' not in log.read_text()
     if case=='usb':
      send('f8');send('r');send('l');send('down');shot('vm-usb-list')
      send('ret');wait('TEST CHILD STARTED',8)
      assert log.read_text().split('TEST CHILD STARTED')[0].count('MOCK APPLY')==2
     if case=='bios':
      send('f12');wait('UiApp',24);time.sleep(4);shot('vm-bios-ui')
     if case=='timed':
      wait('TEST CHILD STARTED',24)
      before=log.read_text().split('TEST CHILD STARTED')[0]
      assert all(w not in before for w in ('PRECHECK MOCK','Initial readback','READBACK MATCH','KEEPING VERIFIED','Starting Windows','MOCK APPLY')),before
      print('PASS quiet handoff: no preflight, retained or start text',flush=True)
      assert 'MOCK APPLY' not in log.read_text().split('TEST CHILD STARTED')[0]
     if case in ('lang','timed','diagnostic'):
      assert 'BGRT HANDOFF PASS' in log.read_text(errors='ignore'),log.read_text(errors='ignore')[-1200:]
      print('PASS valid BGRT via XSDT, logo matches GOP, '+case,flush=True)
     if case=='usb':
      assert 'ERR06TEST CHILD' in log.read_text(errors='ignore')
     print('PASS '+case,flush=True)
   finally:
    if proc.poll()==None:proc.terminate();proc.wait(timeout=6)
    shutil.copyfile(log,'vm-'+case+'.log')
  if case in ['usb','bios','diagnostic']:
   run('mcopy','-o','-i',str(disk)+'@@2097152','::EFI/GX502GW/PROFILE.DAT',t/('verify-'+case))
   assert (t/('verify-'+case)).read_bytes()==pref.read_bytes()
   print('PASS unchanged PROFILE.DAT',case,flush=True)
 for case in sys.argv[1:] or ['l10n','lang','timed','diagnostic','usb','bios','aspect']:boot(case)
