"""Cross-check public metadata and optional, locally generated inputs."""
from pathlib import Path
from hashlib import sha256
import csv, json, uuid, re

a=Path(__file__).resolve().parent
root=a.parent
if not __debug__: raise SystemExit("Run without -O")
def digest(p): return sha256(p.read_bytes()).hexdigest()

manifest=(root/'src/manifest.h').read_text().splitlines()
assert (a/'diagnostic/manifest.h').read_text().splitlines()==manifest
with (a/'308-reference.tsv').open() as f: rows=list(csv.DictReader(f,delimiter='\t'))
assert len(rows)==len(manifest)==329
for item,line in zip(rows,manifest):
    guid=item['FFS_GUID']
    u=uuid.UUID(guid)
    fields=[int(t,0) for t in re.findall(r'0x[\da-fA-F]+|\d+',line)]
    assert fields==[*u.fields[:3],*u.bytes[8:],int(item['Section_hex'],16),int(item['Bytes']),*bytes.fromhex(item['SHA256'])],guid
print("PASS 329 module references, identical menu and read-only probe manifests")
if (a/'forms.jsonl').exists():
    raw=a/'Setup-308-IFR.txt'
    assert digest(raw)=='303e628c23d4b53aaad8283fda1de59af703afcc49617882b70b5678e3aec329'
    lines=raw.read_bytes().decode().split('\n')
    seen=set()
    for record in (a/'forms.jsonl').read_text(encoding='utf8').splitlines():
        r=json.loads(record)
        assert r['versions']=='308'
        assert lines[r['line']-1].strip()==r['source'].split('\n')[0]
        seen.add(r['line'])
    assert len(seen)==5930
    print("PASS 5930 distinct IFR source lines")
