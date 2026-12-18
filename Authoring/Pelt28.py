# coding: utf-8
# Anatomical plate fields baked once. One sample replaces generic rock grain.
from pathlib import Path
import numpy as np
from scipy.ndimage import gaussian_filter, map_coordinates
from scipy.spatial import cKDTree
from PIL import Image
rng=np.random.default_rng(813872)
N=1024
y,x=np.mgrid[:N,:N].astype('f')/(N-1)
def wave(u,v=None):
 v=v or u
 m=rng.normal(0,.57,(v,u)).astype('f')
 return map_coordinates(m,(y*v,x*u),order=3,mode='grid-wrap')
def ramp(a,b,t):
 d=np.clip((t-a)/(b-a),0.,1.)
 return d*d*(3-2*d)
def tile(*channels):
 return np.uint8(np.clip(np.stack(channels,axis=-1),0.,1.)*255+.5)
def deer():
 # x=[-1,.83], z=[.715,1.58]. The spot rows sag with the flank.
 d=wave(48,191);scatter=wave(127,392)
 x1=x+.0038*d+.0017*scatter
 y1=y-.024*np.sin(x*9)+.005*wave(69,92)+.0017*scatter
 fur=wave(72,351)*.21+wave(38,178)*.13+.058*wave(10,24)+.52
 fog=np.zeros_like(x)
 for i,(h,step,size) in enumerate([(.39,.097,.013),(.51,.073,.016),(.603,.052,.012),(.719,.049,.012),(.794,.061,.009)]):
    for j in np.arange(.121+i*.027,.896-i*.018,step):
       if rng.random()<.15:continue
       u=j+rng.uniform(-.014,.017)
       v=h+rng.uniform(-.034,.031)
       a=size*rng.uniform(.72,1.32)
       q=((x1-u)/a)**2+((y1-v)/(a*1.705))**2
       fog=np.maximum(fog,(1.-ramp(.51,1.49,q))*rng.uniform(.53,.99))
 return tile(fur,fog,.47+.16*wave(11,6)+.07*d,.5+.14*scatter)
def ocean():
 wash=.142*wave(11)+.087*wave(29)+.05*wave(121)
 scars=.05*wave(55,82)+.166*wave(26,183)+.031*wave(212)
 pores=ramp(.5,1.23,scars*1.35+wash*1.98+wave(114)*.328)
 return tile(.51+wash*.65+scars,.466+scars,pores,.51+wave(38)*.26)
def shell():
 u=x*2-1;v=y*2-1
 a=u+.013*wave(8)+.003*wave(32)
 b=v+.009*wave(6)+.004*wave(48)
 points=[(-.84,0),(-.506,0),(-.116,0),(.307,0),(.708,0)]
 for s in (-1,1):
    for p in [-.663,-.287,.154,.562]:
       points.append((p,s*(.581-.434*p*p)))
    for angle in np.linspace(.085,3.03,13):
       points.append((.934*np.cos(angle)-.027,s*.924*np.sin(angle)))
 dist,idx=cKDTree(points).query(np.stack([a,b],axis=-1),2,workers=2)
 seam=dist[:,:,1]-dist[:,:,0]
 delta=np.stack((a,b),-1)-np.array(points)[idx[:,:,0]]
 angle=np.arctan2(delta[:,:,1],delta[:,:,0])
 radial=dist[:,:,0]
 grain=wave(28)*.08+wave(213)*.031+wave(11)*.129
 plate=.355+rng.uniform(-.098,.214,len(points))[idx[:,:,0]]+grain+.062*np.sin(102*radial+3.4*angle+grain*9)+.064*np.sin(19*angle+radial*83)
 rim=1-ramp(.032,.093,seam)
 vein=1-ramp(.004,.023,seam)
 tort=.441+.207*wave(26)+.09*wave(72)+.065*wave(180)
 return tile(plate,rim,vein,tort)
def side():
 # Flippers, wings, and black-and-white markings.
 field=.36*wave(14)+.15*wave(83)+.064*wave(181)
 u=x+.021*wave(7)+.005*wave(44)
 v=y+.015*wave(11)+.006*wave(28)
 d,k=cKDTree(rng.random((173,2))).query(np.stack((u,v),axis=2),k=2,workers=2)
 retic=ramp(.001,.009,d[:,:,1]-d[:,:,0])
 return tile(.52+field,ramp(.017,.009,d[:,:,0]),retic,.54+.16*wave(15,134))
atlas=np.vstack((np.hstack((deer(),ocean())),np.hstack((shell(),side()))))
out=Path(__file__).with_name("T_Pelt28.tga")
Image.fromarray(atlas).save(out)
print("PELTS",atlas.shape,out.stat().st_size)
