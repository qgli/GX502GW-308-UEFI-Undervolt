"""Fetch verified inputs into ignored directories. No system changes or flashing."""
import argparse
import hashlib
from pathlib import Path
import subprocess
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
CACHE = ROOT/'downloads'
FW = ROOT/'firmware'
CAB = 'https://catalog.s.download.windowsupdate.com/c/msdownload/update/driver/drvs/2020/04/catcab_89e8bef7518fa9a8d4f1f355eb05cac8de4aaafb.cab'
CAB_SHA = 'ef28869277edbf09b2729f7a070dfbdb3e6ba7ef43bce4bba0942b0814bb1aaa'
BIOS_SHA = '290270366278739a86a1dc647cb0778429a4c0c8081fbfee2637900d2c49eaf3'
BMP_SHA = 'a24e170d971e4e3ba9d3e9febc3659ef807d8e7c85c5779d0e82436a568b51f3'
EXTRACT = 'https://github.com/LongSoft/UEFITool/releases/download/0.40.0/UEFIExtract_0.40.0_x64_linux.zip'
EXTRACT_SHA = 'ca2e48d3040b315cafbc593410dc9d142870a453a2909f097ec42834d557cb73'
IFR = 'https://github.com/LongSoft/IFRExtractor-RS/releases/download/v1.6.1/ifrextractor_1.6.1_linux.zip'
IFR_SHA = '5a18e253e560270387657d0165f317d7319cf6296cd5e58b1f13074557514c57'

def checked(data, expected):
    if hashlib.sha256(data).hexdigest() != expected:
        raise SystemExit('SHA-256 mismatch. Stop and check the original source.')
    return data

def save(path, data):
    if path.exists():
        if path.read_bytes()!=data:
            raise SystemExit(f'Existing file differs: {path}')
        return
    path.parent.mkdir(parents=True,exist_ok=True)
    with path.open('xb') as f:
        f.write(data)

def fetch(url, digest):
    dst = CACHE/url.split('/')[-1]
    if not dst.exists():
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp)/'response'
            subprocess.run(['curl','--proto','=https','--proto-redir','=https','-fsSL',
                            '--retry','2','--max-time','180',url,'-o',p],check=True)
            save(dst,checked(p.read_bytes(),digest))
    checked(dst.read_bytes(),digest)
    return dst

def tool(tmp, url, digest, name):
    path=tmp/name
    with zipfile.ZipFile(fetch(url,digest)) as z:
        save(path,z.read(name))
    path.chmod(0o700)
    return path

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('--capsule',type=Path,help='local matching GX502GW.308 or Microsoft CAB')
    parser.add_argument('--research',action='store_true',help='also extract the 308 Setup form listing')
    args=parser.parse_args()
    capsule=FW/'GX502GW-AS.308'
    source=args.capsule or (capsule if capsule.exists() else fetch(CAB,CAB_SHA))
    with tempfile.TemporaryDirectory(prefix='gx-input-') as temp:
        tmp=Path(temp)
        raw=source.read_bytes()
        if hashlib.sha256(raw).hexdigest()==CAB_SHA:
            subprocess.run(['cabextract','-q','-F','GX502GW.308','-d',tmp,source.resolve()],check=True)
            raw=(tmp/'GX502GW.308').read_bytes()
        save(capsule,checked(raw,BIOS_SHA))
        save(tmp/'capsule',raw)
        extract=tool(tmp,EXTRACT,EXTRACT_SHA,'uefiextract')
        def section(guid,name,typ,digest):
            subprocess.run([extract,'capsule',guid,'-o',name,'-m','body','-t',typ],
                           cwd=tmp,check=True,stdout=subprocess.DEVNULL)
            return checked((tmp/name/'body.bin').read_bytes(),digest)
        bmp=section('51E778F1-0C9A-48CC-A357-B12055FDFF4F','splash','19',BMP_SHA)
        save(FW/'original.bmp',bmp)
        print('Verified GX502GW.308 and 480 x 270 boot art. No flash operation.')
        if args.research:
            ifr=tool(tmp,IFR,IFR_SHA,'ifrextractor')
            section('899407D7-99FE-43D8-9A21-79EC328CAC21','setup','10',
                    '90049672cd1ff6f0a525cf308b1b59e657f1a9edd6859c275e45f3dc5aaa1e82')
            subprocess.run([ifr,'body.bin'],cwd=tmp/'setup',check=True)
            data=(tmp/'setup/body.bin.0.0.en-US.uefi.ifr.txt').read_bytes()
            save(ROOT/'analysis/Setup-308-IFR.txt',checked(data,
                 '303e628c23d4b53aaad8283fda1de59af703afcc49617882b70b5678e3aec329'))

if __name__=='__main__':
    main()
