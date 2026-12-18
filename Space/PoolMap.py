"""Bake water separation and wind exposure on the existing 25 m island lattice."""
from pathlib import Path
import numpy as np
from scipy.ndimage import map_coordinates as remap,gaussian_filter as blur,distance_transform_edt as edt
from PIL import Image
w=Path(__file__).resolve().parents[2]
a=np.memmap(w/'Branch/Content/XRAtlas/Island.bin',dtype='<u2',shape=(1921,2561,4),mode='r')
z=a[:,:,0].astype('f')*.125-4096.
pool=a[:,:,1].astype('f')*.125
# No triangle of the global ocean should be visible *inside* the banks
# of a lake whose floor descends below sea level. End the mask on dry
# land, or midway between the last pool and the first sea cell.
inland=(pool>1.)&(z<pool+1.)
sea=(pool<.1)&(z<0.)
d=edt(~inland)-edt(~sea)
mask=np.clip(.5-.71*d,0.,1.)
assert not np.any(mask[sea]>.01) and not np.any(mask[inland]<.99)
# Wind aligns with the long streaks in Ocean22. Maximum positive slope
# on each windward ray approximates shelter at a 2 m wave crest.
y,x=np.indices(z.shape,dtype=np.float32)
cover=np.zeros_like(z)
for dist in (125,250,475,815,1390,2140,3460):
    heights=remap(z,[y+.452*dist/25,x-.892*dist/25],order=1,mode='nearest')
    cover=np.maximum(cover,np.clip((heights-1.)/(8.+dist*.09),0.,1.))
shade=blur(cover,2.7)
shelf=blur(np.clip(1+z/115.,0.,1.),.6)
tan=np.hypot(*np.gradient(blur(z,1.4)))/25.
chalk=blur(np.clip((.47-tan)*2.25,0.,1.),.83)*np.clip(1+z/110.,0.,1.)
n=2048
u,v=np.meshgrid((np.arange(n,dtype='f')+.5)*2560/n,(np.arange(n,dtype='f')+.5)*1920/n)
def pack(a):
    return np.rint(255*remap(a,[v,u],order=1,mode='nearest').clip(0,1)).astype('u1')
pixels=np.stack([pack(shelf),pack(shade),pack(chalk),pack(mask)],axis=-1)
out=w/'Cache/Survey/T_SpaceShelf.tga'
out.parent.mkdir(exist_ok=True,parents=True)
Image.fromarray(pixels).save(out)
print('Flooded cells',int(((z<0)&inland).sum()),'mask bytes',pixels.nbytes)
for x,y in [(10120,10480),(16122,1472),(13366,13714),(18064,-3450),(19342,-3530)]:
    print(x,y,pixels[int((.5+y/48000)*n),int((.5+x/64000)*n)])
