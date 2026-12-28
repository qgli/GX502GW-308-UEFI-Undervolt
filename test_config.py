"""Offline invariants for the profile namespace and private build boundary."""
from itertools import combinations
from mkid import render
from presets import parse, tag, label, steps, prefix
from pathlib import Path

def reject(func, data):
    try:
        func(data)
    except ValueError:
        return
    raise AssertionError(data)

for bad in ([1,1,2],[1,3,2],[0,10,12],[1,2,62],[-1,2,3],[True,2,3],[1,2.0,3],[10,20],None):
    reject(parse,dict(negative_steps=bad))
names = {tag(p) for p in combinations(range(1,62),3)}
assert len(names)==35990 and all(len(x.encode())==5 for x in names)
assert tag((31,51,61))=='GX13:'
assert [label(n) for n in (0,31,51,61)]==['0.00','-30.27','-49.80','-59.57']
assert Path('build/PROFILE.DAT').read_bytes()==(prefix+'0\r\n').encode()*64
assert 'LOADER_SIZE 0u' in render(None)
fixture = dict(Bus='NVMe', SectorBytes=512,Partition=1,StartLBA=4096,Sectors=614400,
               PartitionGuid='11111111-2222-4333-8444-555555555555',Bytes=2048,
               SHA256='ab'*32,Signature='Valid')
assert 'LOADER_SIZE 2048u' in render(fixture)
for key,value in [('Bus','USB'),('StartLBA',1),('Signature','Unknown'),('SHA256','bad'),('Bytes',0)]:
    reject(render,{**fixture,key:value})
print('PASS 35990 distinct profile IDs, stock state, limits and target checks')
