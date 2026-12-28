"""Build the local GX menu's immutable run-length encoded GOP layers."""
from PIL import Image,ImageDraw,ImageFont
from pathlib import Path
from functools import lru_cache
from math import sin,cos,exp,pi
import struct,random,hashlib
D=Path(__file__).resolve().parent
import os
F=Path(os.environ.get('GX_FONTS','/mnt/c/Windows/Fonts'))
@lru_cache(None)
def ft(name,sz):return ImageFont.truetype(str(F/(dict(r='segoeui.ttf',b='seguisb.ttf',l='segoeuil.ttf',z='msyh.ttc',h='msyhbd.ttc',m='consola.ttf',j='meiryo.ttc',k='meiryob.ttc')[name])),sz)
bg='#070707'; bright='#fafafa'; dim='#a1a1a6';blue='#ff3046'; amber='#ff996a';line='#323234'
def new(w,h,c=bg):
 global im,g
 im=Image.new('RGB',(w,h),c);g=ImageDraw.Draw(im)
def t(x,y,s,z,c=bright,f='r',a='lm'):
 g.text((x,y),s,font=ft(f,z),fill=c,anchor=a)
def rule(x,y,w,c=line):g.line((x,y,x+w,y),fill=c,width=2)
def rgb(c):return tuple(bytes.fromhex(c[1:]))
def mix(a,b,q):return tuple(round(x*(1-q)+y*q) for x,y in zip(rgb(a),rgb(b)))
out=open(D/'src/layers.h','w')
out.write('/* Generated local display resources. Runs are count-1, B, G, R. */\n')
layers={}
new(1920,1080)
# Draw the eye from the GX502GW.308 splash resource in the header slot.
logo=D/'firmware/original.bmp'
assert hashlib.sha256(logo.read_bytes()).hexdigest()=='a24e170d971e4e3ba9d3e9febc3659ef807d8e7c85c5779d0e82436a568b51f3'
brand=Image.open(logo).convert('RGB')
eye=brand.resize((96,52),Image.Resampling.LANCZOS,box=(124,48,350,171))
im.paste(eye,(133,76),eye.convert('L').point(lambda l:min(l*32,255)))
t(250,100,'Z E P H Y R U S',27,bright,'b'); t(515,105,'GX502GW    /    BIOS 308',24,dim,'m')
rng=random.Random(502)
for i in range(107):
 x=rng.randrange(145,887); y=rng.randrange(629,855)
 g.point((x,y),fill=mix(bg,blue,rng.uniform(.2,.75)))
def peak(x,c,w):return exp(-((x-c)/w)**2)
for j in range(35):
 pts=[]
 for x in range(0,750,2):
  u=x/750;v=j/34
  ampl=sin(pi*u)**.85
  y=793+v*100-ampl*((110+24*cos(10*u+v*3))*peak(u,.62-.22*v,.16)+82*peak(u,.30+.22*v,.12)+42*peak(u,.82,.08)+9*sin(31*u+v*5))*(1-v**2)
  pts.append((139+x,round(y)))
 g.line(pts,fill=mix('#830314',blue,(cos(v*4.6)+1)/2) if v<.81 else mix('#830314',bg,(v-.81)/.22),width=2)
rule(136,946,1648)
rule(136,174,1648)
