"""Generate immutable GOP layers and approved-size interface previews."""
from pathlib import Path
# Import only the shared art and font definitions in the old design script.
D=Path(__file__).resolve().parent
exec((D/'art.py').read_text())
cache={};pack=open(D/'src/ui.bin','wb')
def piece(key,x=0,y=0,draw=None):
 if draw is None:draw=im
 w,h=draw.size
 assert x+w<=1920 and y+h<=1080
 layers[key]=(x,y,draw.copy())
 digest=hashlib.sha256(draw.tobytes()).digest()
 if digest not in cache:
  data=bytearray();n=0;prev=None
  for pixel in (draw.get_flattened_data() if hasattr(draw,'get_flattened_data') else draw.getdata()):
   if pixel!=prev or n==256:
    if n:data.extend((n-1,*prev[::-1]))
    n=0;prev=pixel
   n+=1
  data.extend((n-1,*prev[::-1]))
  cache[digest]=(pack.tell(),len(data));pack.write(data)
 a,b=cache[digest]
 out.write('static const Layer %s={%d,%d,%d,%d,%d,%d};\n'%(key,x,y,w,h,a,b))
def array(k,seq):
 out.write('static const Layer *const '+k+'[]={'+','.join('&'+s for s in seq)+'};\n')
def draw_screen(keys,img):
 canvas=Image.new('RGB',(1920,1080),bg)
 for k in keys:
  x,y,s=layers[k];canvas.paste(s,(x,y))
 canvas.save(D/(img+'.png'))
def label(x,y,s,sz,c=bright,bold=False,right=False,limit=900):
 f=boldface if bold else face
 while ft(f,sz).getlength(s)>limit:sz-=1
 assert sz>=16,(s,sz)
 t(x,y,s,sz,c,f,'rm' if right else 'lm')
def langhead():
 t(1215,103,'GXBOOT  /  1.5.2',23,dim,'m')
 t(1480,101,'L',25,blue,'b')
 for i,(x,a,f) in enumerate([(1530,'EN','b'),(1610,'中文','h'),(1700,'日本語','k')]):
  t(x,103,a,23,bright if i==lang else dim,f)
  if i==lang:rule(x,131,int(ft(f,23).getlength(a)),blue)
 for x in (1580,1677):t(x,104,'/',21,'#55555a')
def footer(keys):
 for sz in (23,22,21,20,19,18):
  widths=[ft('b',sz+2).getlength(k)+11+ft(face,sz).getlength(a) for k,a in keys]
  gap=(1646-sum(widths))/(len(keys)-1)
  if gap>=23:break
 assert gap>=20,gap
 x=137
 for (k,a),w in zip(keys,widths):
  t(round(x),1006,k,sz+2,blue,'b')
  t(round(x+ft('b',sz+2).getlength(k)+11),1008,a,sz,bright if k in ('F8','F12') else dim,face)
  x+=w+gap
def tr(en,zh,jp):return (en,zh,jp)[lang]
from presets import labels
vals=[v.replace('-',chr(0x2212)) for v in labels]
piece('scene')
piece('emblem',720,412,brand)
for i,v in enumerate(vals):
 new(805,184)
 t(0,82,v,146,bright,'l');t(round(ft('l',146).getlength(v))+29,114,'mV',45,blue)
 piece('value'+str(i),132,381)
array('figures',['value'+str(i) for i in range(4)])
for lang,code in enumerate(('en','zh','ja')):
 face,boldface=[('r','b'),('z','h'),('j','k')][lang]
 def put(k,x=0,y=0):piece(code+k,x,y)
 new(1920,1080);im.paste(layers['scene'][2]);langhead()
 label(140,272,tr('CPU voltage offset','处理器电压偏移','CPU 電圧オフセット'),34,bold=True,limit=332)
 t(141,348,tr('CORE   +   CACHE','核心   +   缓存','コア   +   キャッシュ'),23,blue,face);t(143,573,'Intel® Core™ i7-9750H',29,dim)
 label(1000,273,tr('Boot profile','选择启动档位','起動プロファイル'),35,bold=True)
 t(1780,277,'WINDOWS  11     /     NVMe',22,dim,'m','rm')
 footer(list(zip(['↑ ↓','Enter','0 / Esc','I','P','V','F','T','Q','F8','F12'],tr(
 ['Select','Save & boot','Stock','Locks','Limits','Verify','Aspect','Text','Exit','Boot device','BIOS'],
 ['选档','启动并保存','原压','锁项','功耗限制','引导校验','比例','文本','退出菜单','启动设备','进 BIOS'],
 ['選択','保存して起動','定格','ロック','電力制限','検証','比率','文字','終了','起動デバイス','BIOS']))))
 put('main')
 for i,v in enumerate(vals):
  for sel in (0,1):
   for remembered in (0,1):
    new(806,105);c=blue if sel else dim
    g.rounded_rectangle((6,3,800,101),14,fill='#1f090d' if sel else '#111112',outline=blue if sel else '#242426',width=2)
    g.ellipse([39,33,77,71],outline=c,width=2)
    if sel:g.ellipse([48,42,68,62],fill=c)
    t(104,54,'0'+str(i),23,c,'m')
    label(177,51,tr(['Stock','Light','Daily','Deep'],['原始电压','轻度降压','日常降压','深度降压'],['定格電圧','軽め','常用','最大'])[i],29,bold=sel,limit=182)
    if remembered:label(369,52,tr('Saved','上次','前回'),21,blue,limit=65)
    if i==3:label(451,52,tr('High risk','高风险','高リスク'),20,amber,limit=86)
    t(752,49,v+' mV',32,amber if i==3 else bright,'b','rm')
    put('row%d%d%d'%(i,sel,remembered),986,330+i*116)
 for i in range(11):
  new(788,89)
  label(2,27,tr('Booting in %d s','将在 %d 秒后自动启动','%d 秒後に起動')%i if i else tr('Countdown paused','倒计时已暂停','カウントダウン停止中'),26)
  t(782,27,tr('Windows Boot Manager','Windows 启动管理器','Windows ブート マネージャー'),25,dim,face,'rm')
  g.rounded_rectangle([2,69,783,75],3,fill='#2c2c2d')
  if i:g.rounded_rectangle([2,69,2+78*i,75],3,fill=blue)
  put('timer'+str(i),996,831)
 for i in range(5):
  new(460,55);g.ellipse([3,20,16,33],fill=blue if i!=4 else amber)
  s=tr('Stock voltage active','当前为原压','現在は定格電圧') if i==0 else tr('Invalid profile · Stock only','配置损坏，仅允许原压启动','設定異常のため定格のみ') if i==4 else tr('Retained','已核对保留值','保持値を確認')+'   '+vals[i]+' mV'
  label(35,26,s,23,blue if i!=4 else amber,limit=410)
  put('state'+str(i),481,247)
 for i,v in enumerate(vals):
  new(1030,248)
  g.ellipse([30,82,103,155],outline=blue,width=4)
  g.line([(49,119),(62,132),(87,104)],fill=blue,width=6)
  label(144,88,tr('Readback verified','电压读回一致','電圧オフセットを確認'),43,bold=True)
  t(146,162,tr('Core','核心','コア')+'   '+v+' mV     /     '+tr('Cache','缓存','キャッシュ')+'   '+v+' mV',33,blue,face)
  t(885,91,'Windows 11',27,dim,'r','rm')
  put('pass'+str(i),470,398)
 # USB picker. Numeric fields are supplied by firmware. No made-up devices.
 new(1920,1080);im.paste(layers['scene'][2].crop((0,0,1920,179)));langhead()
 label(140,264,tr('One-time boot','选择本次启动设备','今回のみの起動デバイス'),42,bold=True)
 label(140,347,tr('Stock voltage for this boot only. Your saved profile and boot order stay unchanged.','仅本次使用原压，保留已保存的降压档位和启动顺序。','今回のみ定格電圧で起動します。保存済みの設定と起動順序は変更しません。'),27,dim,limit=1600)
 rule(136,946,1648)
 footer([('↑ ↓',tr('Select device','选择设备','デバイス選択')),('Enter',tr('Boot once','仅本次启动','今回のみ起動')),('R',tr('Rescan','重新扫描','再スキャン')),('Esc',tr('Back','返回','戻る'))])
 put('usb')
 for i,s in enumerate([tr('No bootable USB volume detected. Insert a UEFI drive and press R.','未发现可启动的 U 盘。插入 UEFI 启动盘后按 R 重新扫描。','起動可能な USB がありません。接続して R を押してください。'),
 tr('Choose only a trusted USB drive. The menu does not verify the source of external media.','请只选择可信 U 盘。菜单无法验证外部介质的来源。','信頼できる USB のみを選択してください。外部メディアの配布元は検証されません。'),
 tr('Device changed or boot failed. Press R to rescan.','设备已更改或启动失败。按 R 重新扫描。','デバイスが変更されたか、起動に失敗しました。R で再スキャンしてください。'),
 tr('Windows Boot Manager   /   Internal NVMe','Windows Boot Manager   /   内置 NVMe','Windows Boot Manager   /   内蔵 NVMe')]):
  new(1510,54,'#111112' if i==3 else bg)
  label(0,26,s,28 if i==3 else 25,bright if i==3 else amber if i==2 else dim,limit=1490)
  put('usbtext'+str(i),201 if i==3 else 140,437 if i==3 else 879)
 exec((D/'extra.py').read_text())
 exec((D/'locale_ui.py').read_text())
 draw_screen([code+'main','value2',code+'state2',code+'timer8',code+'row000',code+'row100',code+'row211',code+'row300'],'GXBOOT-'+code)
out.write('static const char *const tokens[]={'+','.join('"'+x[0]+'"' for x in phrases)+'};\n')
for a,k,n in [('terms','term',len(phrases)),('fieldnames','field',len(locks)),('parts','part',1),('compact','compact',1),('markers','mark',1),('bios_page','setup',1),('details' ,'detail',4),('homes','main',1),('times','timer',11),('states','state',5),('results','pass',4),('devices','usb',1),('notices','usbtext',4)]:
 array(a,[l+k+(str(i) if n>1 else '') for l in ('en','zh','ja') for i in range(n)])
array('choices',[l+'row%d%d%d'%(i,s,r) for l in ('en','zh','ja') for i in range(4) for s in (0,1) for r in (0,1)])
for i in range(32,127):
 new(17,46,'#111112');t(0,24,chr(i),27,bright,'m');piece('glyph'+str(i))
array('alphabet',['glyph'+str(i) for i in range(32,127)])
out.write('#define ASSET_BYTES %dU\n'%pack.tell())
out.close();pack.close()
