"""Prepare a low-overdraw far water mesh from the authored island map.
The height channel is uint16 at byte offset 2, in eighths of a metre.
Shared chart vertices keep the rivers continuous across 6 km pages.
"""
from pathlib import Path
from collections import defaultdict
import struct
import numpy as np
root=Path(__file__).resolve().parents[1]/'Content'/'XRAtlas'
a=np.memmap(root/'Island.bin','<u2',mode='r',shape=(1921,2561,4))
terrain=a[...,0].astype('f')*.125-4096.
pool=a[...,1].astype('f')*.125
wet=(pool>.1)&(terrain<pool+1.2)
# Both level lakes are already present across the full map. Include only
# running water and its one-cell junction with the flat reservoirs.
grade=wet&(pool!=540.)&(pool!=3336.)
quads=grade[1:,1:]|grade[1:,:-1]|grade[:-1,1:]|grade[:-1,:-1]
fields=defaultdict(list)
for j,i in zip(*np.where(quads)):
    x=(int(i)-1280)*25;y=(int(j)-960)*25
    # The inset glacier survey, waterfalls and thermal pools are separate.
    if -10500<x<-4500 and -13750<y<-6000:continue
    if 6320<x<6800 and 1010<y<1270:continue
    if -7100<x<-5100 and 4500<y<6500:continue
    fields[((x+3000)//6000,(y+3000)//6000)].append((int(j),int(i)))
cache={}
def height(j,i):
    if (j,i) in cache:return cache[j,i]
    level=float(pool[j,i])
    if level<.1:
        z=pool[j-1:j+2,i-1:i+2]
        level=float(np.median(z[z>.1]))
    wet=level-float(terrain[j,i])
    cache[j,i]=((i-1280)*25,(j-960)*25,level,wet)
    return cache[j,i]
parts=[]
nv=ni=0
for key,group in sorted(fields.items()):
    point={};vertices=[];idx=[]
    for j,i in group:
        quad=((j,i),(j,i+1),(j+1,i+1),(j+1,i))
        pts=[height(*k) for k in quad]
        if max(p[2] for p in pts)-min(p[2] for p in pts)>64.:continue
        for k,p in zip(quad,pts):
            if k not in point:
                point[k]=len(vertices);vertices.append(p)
        l,r,s,t=map(point.get,quad)
        idx.extend((l,r,s,l,s,t))
    if not idx:continue
    assert len(vertices)<65535 and len(idx)<800000
    nv+=len(vertices);ni+=len(idx)
    parts.append(struct.pack('<II',len(vertices),len(idx))+np.asarray(vertices,'<f4').tobytes()+np.asarray(idx,'<u2').tobytes())
packed=struct.pack('<II',0x3357514c,len(parts))+b''.join(parts)
assert len(parts)<192 and 1000<nv<150000
(root/'Rivers.lqw').write_bytes(packed)
print('LQ_RIVERS pages=%d vertices=%d triangles=%d bytes=%d'%(len(parts),nv,ni//3,len(packed)))
