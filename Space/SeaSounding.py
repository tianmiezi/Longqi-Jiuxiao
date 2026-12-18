"""Deterministic map-space ocean/ice horizon. Input is the game's own world survey.
64 azimuth slices, one atlas; no render targets, scene captures or eye-specific buffers.
Bake from D:/Longqi-Space with python -B Branch/Space/SeaSounding.py.
"""
from pathlib import Path
import hashlib, math, os, struct
os.environ.setdefault('NUMBA_NUM_THREADS', '3')
import numpy as np
from numba import njit, prange

project=Path(__file__).resolve().parents[1]
def field():
    raw=np.fromfile(project/'Content/XRAtlas/Island.bin',
        np.dtype([('z','<u2'),('w','<u2'),('c','u1',4)])).reshape(1921,2561)
    z=raw['z'].astype(np.float32)/8-4096.
    tree=raw['c'][:,:,1].astype(np.float32)/255
    wet=raw['w'].astype(np.float32)/8>z+.3
    # The elevation of the silhouette includes canopy above exposed ground.
    rise=np.where(wet,-8192.,z+tree*22.)
    dy,dx=np.gradient(z,25.)
    sky=np.clip((.63-.348*dx-.706*dy)/np.sqrt(1.+dx*dx+dy*dy),0,1)
    return tuple(np.ascontiguousarray(a,dtype=np.float32) for a in (rise,tree,sky))

@njit(parallel=True)
def sound(ground,leaf,sun):
    out=np.empty((4096,4096,4),np.uint8)
    for j in prange(4096):
        y=j%512
        ice=y>=384
        v=(960.+(-13750.+(y-385.5)*7750./124.)/25. if ice
           else 960.+(-24000.+(y-1.5)*48000./380.)/25.)
        stage=3336. if ice else 0.
        for k in range(4096):
            ray=k//512+8*(j//512)
            f=(ray%16)/16.
            if ray<16: dx,dy=1.-f,f
            elif ray<32: dx,dy=-f,1.-f
            elif ray<48: dx,dy=f-1.,-f
            else: dx,dy=f,f-1.
            norm=.04/math.hypot(dx,dy)
            dx*=norm
            dy*=norm
            u=(1280.+(-10500.+(k%512-1.5)*6000./508.)/25. if ice
               else 1280.+(-32000.+(k%512-1.5)*64000./508.)/25.)
            slope=forest=light=0.
            far=24000.
            distance=28. if ice else 69.
            for sample in range(80):
                ix=int(u+.5+distance*dx)
                iy=int(v+.5+distance*dy)
                if ix<0 or iy<0 or ix>=2561 or iy>=1921: break
                h=ground[iy,ix]-stage
                if h>1.33 and h>distance*slope:
                    slope=h/distance
                    forest=leaf[iy,ix]
                    light=sun[iy,ix]
                    far=distance
                distance=distance*1.074+(11. if ice else 21.)
                if distance>(8700. if ice else 31500.): break
            # BGRA unsigned normalized. Encode the angular height as sqrt(sin).
            out[j,k,0]=round(255*min(forest,1.))
            out[j,k,1]=round(255*min(light,1.))
            out[j,k,2]=round(255*math.sqrt(slope/math.sqrt(1.+slope*slope)))
            out[j,k,3]=round(255*min(1.,math.sqrt(far/24000.)))
    return out
if __name__=='__main__':
    a=sound(*field())
    dest=project.parent/'Cache'/'Survey'
    dest.mkdir(parents=True,exist_ok=True)
    target=dest/'T_SeaSounding.tga'
    with target.open('wb') as output:
        output.write(struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,4096,4096,32,40))
        a.tofile(output)
    assert target.stat().st_size==4096*4096*4+18
    print('OCEAN_SKYLINE', target, hashlib.sha256(target.read_bytes()).hexdigest())
    for name,x,y,z in [('sea',19400.,-3525.,0.),('ice',-5866.,-8375.,3336.)]:
        u=round((x+32000)*508/64000+1.5) if z==0 else round((x+10500)*508/6000+1.5)
        v=round((y+24000)*380/48000+1.5) if z==0 else round((y+13750)*124/7750+385.5)
        edge=a[v::512,u::512,2].ravel()/255.
        horizon=np.degrees(np.arcsin(edge*edge))
        print(name, 'skyline_degrees',horizon[::4].round(2))
        assert horizon.max()>2. and horizon.ptp()>1.
