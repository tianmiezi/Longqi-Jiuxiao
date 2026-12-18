"""Bake static visibility for the limestone passage from the actual UE meshes.
Run with the tag emitted by Flight.ps1 -ExportReef. Requires numpy, numba, scipy.
Input positions are floats in world metres. Independently lit from both eyes.
"""
import hashlib, struct, math, sys, os
from pathlib import Path
os.environ.setdefault('NUMBA_NUM_THREADS','4')
import numpy as np
from numba import njit, prange
from scipy.ndimage import gaussian_filter

root=Path(__file__).resolve().parents[2]
width,height=4096,2048
left,bottom=17664.,-3578.
sx,sy=width/640.,height/256.
lx,ly=.371,.596

@njit
def raster(tris,rayx,rayy):
    z=np.full((height,width),-63.,np.float32)
    for tri in tris:
        ax,ay,az=tri[0]
        bx,by,bz=tri[1]
        cx,cy,cz=tri[2]
        ax=(ax-left-rayx*az)*sx-.5
        ay=(ay-bottom-rayy*az)*sy-.5
        bx=(bx-left-rayx*bz)*sx-.5
        by=(by-bottom-rayy*bz)*sy-.5
        cx=(cx-left-rayx*cz)*sx-.5
        cy=(cy-bottom-rayy*cz)*sy-.5
        d=(bx-ax)*(cy-ay)-(by-ay)*(cx-ax)
        if abs(d)<1.e-6:continue
        x0=max(0,math.ceil(min(ax,bx,cx)))
        x1=min(width,math.floor(max(ax,bx,cx))+1)
        y0=max(0,math.ceil(min(ay,by,cy)))
        y1=min(height,math.floor(max(ay,by,cy))+1)
        for j in range(y0,y1):
            for i in range(x0,x1):
                u=((i-ax)*(cy-ay)-(j-ay)*(cx-ax))/d
                v=((j-ay)*(bx-ax)-(i-ax)*(by-ay))/d
                if u>=-.00001 and v>=-.00001 and u+v<=1.00001:
                    h=az+(bz-az)*u+(cz-az)*v
                    z[j,i]=max(z[j,i],h)
    return z

@njit(parallel=True)
def visibility(z,sun,dx,dy,w):
    out=np.empty((height,width,2),np.float32)
    for y in prange(height):
        for x in range(width):
            h=z[y,x]
            if h< -52.:
                out[y,x,0]=out[y,x,1]=1.
                continue
            # integrate the obscured part of the upper hemisphere
            occ=0.
            for k in range(dx.shape[0]):
                up=0.
                for i in range(dx.shape[1]):
                    j=max(0,min(y+dy[k,i],height-1))
                    a=max(0,min(x+dx[k,i],width-1))
                    up=max(up,(z[j,a]-h-.069)*w[i])
                occ+=up*up/(1.+up*up)
            out[y,x,0]=max(.05,1.-occ/dx.shape[0])
            u=round(x-h*lx*sx)
            v=round(y-h*ly*sy)
            direct=0.
            for j in range(-1,2):
                for i in range(-1,2):
                    under=sun[min(height-1,max(0,v+j)),min(width-1,max(0,u+i))]-h
                    direct+=max(0.,min(1.,(.51-under)*3.1))
            out[y,x,1]=direct/9.
    return out

def quant(a):
    return np.rint(np.clip(a,0,1)*255.).astype('u1')

if __name__=='__main__':
    tag=sys.argv[1] if len(sys.argv)>1 else 'BuildReef1'
    tris=np.fromfile(root/'Runs'/tag/'Saved'/'CoralShelf.f32','<f4').reshape(-1,3,3)
    assert len(tris)>300000 and np.isfinite(tris).all()
    print('mesh',len(tris),hashlib.sha256(tris.tobytes()).hexdigest(),flush=True)
    z=raster(tris,0.,0.)
    sun=raster(tris,lx,ly)
    k=np.arange(14)*2*np.pi/14.
    r=np.array([.29,.58,1.07,1.78,2.95,4.83,8.52,13.75])
    dx=np.rint(sx*np.outer(np.cos(k),r)).astype(np.int32)
    dy=np.rint(sy*np.outer(np.sin(k),r)).astype(np.int32)
    intensity=visibility(z,sun,dx,dy,1./r)
    # BGRA file. RG = diffuse sky visibility and PCF-filtered direct light.
    # B and A hold heights in vertical and sun space. No dynamic objects.
    out=np.empty((height,width,4),np.uint8)
    out[:,:,2]=quant(gaussian_filter(intensity[:,:,0],1.11))
    out[:,:,1]=quant(gaussian_filter(intensity[:,:,1],.68))
    out[:,:,0]=quant((gaussian_filter(z,.71)+48.)/48.)
    out[:,:,3]=quant((sun+48.)/48.)
    view=out[685:1363,900:3622]
    assert np.count_nonzero(view[:,:,0]==0)<view[:,:,0].size//15
    print('channel_BGRA mean, std',view.mean(axis=(0,1)).round(3),view.std(axis=(0,1)).round(3))
    target=root/'Cache/Survey/T_CoralLight.tga'
    target.parent.mkdir(parents=True,exist_ok=True)
    with open(target,'wb') as f:
        f.write(struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,width,height,32,40))
        out.tofile(f)
    print('REEF_LIGHT',target,hashlib.sha256(target.read_bytes()).hexdigest())
