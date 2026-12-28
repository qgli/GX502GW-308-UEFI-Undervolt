"""Consume an offline, private Windows inventory. Never inspect or mount a disk."""
from pathlib import Path
import uuid, hashlib, json, re

def sha(b): return hashlib.sha256(b).digest()
def arr(b): return '{'+','.join('0x%02x'%c for c in b)+'}'
def identity(idstr,size,h):
    return 'static const UINT8 esp_id_sha[32]='+arr(sha(uuid.UUID(idstr).bytes_le))+';\n#define LOADER_SIZE '+str(size)+'u\nstatic const UINT8 win_sha[32]='+arr(h)+';\n'

def render(report):
    if report is None:
        return identity(str(uuid.UUID(int=0)),0,bytes(32))
    if (report.get('Signature') != 'Valid' or report.get('Bus') != 'NVMe'
        or [report.get(k) for k in ('SectorBytes','Partition','StartLBA','Sectors')] != [512,1,4096,614400]
        or not uuid.UUID(report['PartitionGuid']).int
        or type(report['Bytes']) is not int or not 0 < report['Bytes'] <= 16*1024*1024
        or not re.fullmatch('[0-9a-fA-F]{64}',report['SHA256'])):
        raise ValueError("Unexpected ESP geometry, identity or Windows loader evidence")
    return identity(report['PartitionGuid'],report['Bytes'],bytes.fromhex(report['SHA256']))

if __name__=='__main__':
    import sys
    if sys.argv[1:] not in (['unbound'],['local']):
        raise SystemExit("use unbound or local")
    local = sys.argv[1]=='local'
    info=json.loads(Path('private/target.json').read_text('utf-8-sig')) if local else None
    if local and info is None: raise ValueError("empty target")
    Path('src/identity.h').write_text(render(info))
    print("Local target" if local else "UNBOUND: cannot match a real Windows loader")
