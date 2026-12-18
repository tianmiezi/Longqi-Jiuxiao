"""Restore one continuous, dual-LOD glacier from the project sculpt.
Usage: python -B Space/Glacier.py [path/to/Seracs.geom]
Only updates material 2 of the Space branch atlas. Units are metres.
The plane-fitting reducer and irradiance bake are based on Highlands12.
"""
from pathlib import Path
import sys, struct, math
from numba import njit
import numpy as np
BASE=Path(__file__).resolve().parents[1]/"Content"
MAP=Path(sys.argv[2]) if len(sys.argv)>2 else Path("E:/DVR/P/Content/Survey/Longqi")
OUT=BASE/"XRAtlas"
RAW=Path(sys.argv[1]).parent if len(sys.argv)>1 else Path("E:/Dailywork/WildCape/Saved/Biosphere")
chart=np.fromfile(OUT/'Island.bin','<u2').reshape(1921,2561,4)
bed=chart[...,0].astype('f')*.125-4096
ice=np.fromfile(MAP/'IceAtlas.bin','<u2',offset=24,count=1921*2481).reshape(2481,1921).astype('f')*.125-4096
def sample(p,x,y):
 x=x.clip(0,p.shape[1]-1.001);y=y.clip(0,p.shape[0]-1.001)
 i=x.astype(np.int32);j=y.astype(np.int32)
 x=x-i;y=y-j
 return (p[j,i]*(1-x)+p[j,i+1]*x)*(1-y)+(p[j+1,i]*(1-x)+p[j+1,i+1]*x)*y
def ground(x,y):
 z=sample(bed,x*.04+1280,y*.04+960)
 m=(x>-10470)&(x<-4530)&(y>-13720)&(y<-6030)
 z[m]=sample(ice,(x[m]+10500)*.32,(y[m]+13750)*.32)
 return z
@njit(cache=False)
def component(tri,n):
 # Do not weld two iceberg faces separated by a crevasse.
 par=np.arange(n,dtype=np.int32)
 for a,b,c in tri:
  for u in (b,c):
   i=a;j=u
   while par[i]!=i:
    par[i]=par[par[i]];i=par[i]
   while par[j]!=j:
    par[j]=par[par[j]];j=par[j]
   if i!=j:par[max(i,j)]=min(i,j)
 for i in range(n):
  while par[i]!=par[par[i]]:par[i]=par[par[i]]
 return par
@njit(cache=False)
def keys(v,group,dist):
 # Sparse hash table plus smooth and plane quadrics in one pass.
 n=len(v)
 m=1
 while m<n*2+1:m*=2
 tab=np.full(m,-1,np.int32); mask=len(tab)-1
 ids=np.empty(n,np.int32); code=np.empty(n,np.int64)
 size=0
 for j in range(n):
  x=int(math.floor(v[j,0]/dist))
  y=int(math.floor(v[j,1]/dist))
  z=int(math.floor(v[j,2]/(dist*1.08)))
  key=((((int(group[j])*16384+x+8192)*16384+y+8192)*16384)+z+8192)
  k=(x*73856093 ^ y*19349663 ^ z*83492791 ^ int(group[j])*24790067)&mask
  while tab[k]>=0 and code[tab[k]]!=key:k=(k+1)&mask
  if tab[k]<0:
   tab[k]=size;code[size]=key;size+=1
  ids[j]=tab[k]
 return ids,size
@njit(cache=False)
def project(v,tri,ids,m,cell):
 q=np.zeros((m,21),np.float64)
 for i in range(len(v)):
  a=ids[i]
  for j in range(11):q[a,j]+=v[i,j]
  x,y,z=v[i,3],v[i,4],v[i,5]
  d=x*v[i,0]+y*v[i,1]+z*v[i,2]
  q[a,11]+=1.
  q[a,12]+=x*x;q[a,13]+=x*y;q[a,14]+=x*z;q[a,15]+=y*y;q[a,16]+=y*z;q[a,17]+=z*z
  q[a,18]+=d*x;q[a,19]+=d*y;q[a,20]+=d*z
 out=np.empty((m,11),np.float32)
 for i in range(m):
  inv=1./q[i,11]
  for j in range(11):out[i,j]=q[i,j]*inv
  # Plane fit with a centroid penalty to keep the result inside its cell.
  k=q[i,11]*.178
  a=q[i,12]+k;b=q[i,13];c=q[i,14];d=q[i,15]+k;e=q[i,16];f=q[i,17]+k
  g=q[i,18]+k*out[i,0];h=q[i,19]+k*out[i,1];r=q[i,20]+k*out[i,2]
  inv=1./(a*d*f+2.*b*c*e-a*e*e-d*c*c-f*b*b)
  out[i,0]=((d*f-e*e)*g+(c*e-b*f)*h+(b*e-c*d)*r)*inv
  out[i,1]=((c*e-b*f)*g+(a*f-c*c)*h+(b*c-a*e)*r)*inv
  out[i,2]=((b*e-c*d)*g+(b*c-a*e)*h+(a*d-b*b)*r)*inv
  inv=1./max(1.e-6,math.sqrt(q[i,3]**2+q[i,4]**2+q[i,5]**2))
  for j in range(3,6):out[i,j]=q[i,j]*inv
 idx=np.empty_like(tri)
 z=0
 for i in range(len(tri)):
  a=ids[tri[i,0]];b=ids[tri[i,1]];c=ids[tri[i,2]]
  if a==b or b==c or a==c:continue
  idx[z,0]=a;idx[z,1]=b;idx[z,2]=c;z+=1
 return out,idx[:z].copy()
@njit(cache=False)
def raster(a,i,nx,ny):
 z=np.full((ny,nx),-1.e8,np.float32)
 for j in range(len(i)):
  ai,bi,ci=i[j]
  x,y,h=a[ai];u,v,s=a[bi];m,n,t=a[ci]
  det=(u-x)*(n-y)-(v-y)*(m-x)
  if abs(det)<1.e-7:continue
  for r in range(max(0,int(math.ceil(min(y,v,n)))),min(ny,int(math.floor(max(y,v,n)))+1)):
   for c in range(max(0,int(math.ceil(min(x,u,m)))),min(nx,int(math.floor(max(x,u,m)))+1)):
    w=((c-x)*(n-y)-(r-y)*(m-x))/det
    g=((u-x)*(r-y)-(v-y)*(c-x))/det
    if min(w,g,1.-w-g)<-.000001:continue
    p=h+(s-h)*w+(t-h)*g
    z[r,c]=max(z[r,c],p)
 return z
def unit(x):return x/np.maximum(np.linalg.norm(x,axis=-1,keepdims=True),.00001)
SUN=unit(np.array([.34,.706,.628],dtype='f'))
def occlusion(v,idx,dir,width=1440):
 up=unit(np.array(dir,dtype='f'))
 side=unit(np.cross(up,[1.,0.,0.]))
 yz=np.cross(up,side)
 t=v[:,:3]@np.stack([side,yz,up]).T.astype('f')
 pitch=max(.35,np.ptp(t,0)[:2].max()/width)
 t[:,:2]=(t[:,:2]-t[:,:2].min(axis=0))*(1./pitch)+2
 w,h=np.ceil(t[:,:2].max(0)).astype(int)+4
 patch=raster(t,idx,w,h)
 x,y,z=t.T
 l=x.round().astype(int);r=y.round().astype(int)
 # Filter biased visibility, avoid faceting and acne on grazing walls.
 cut=(1.62+1.6*(1.-np.abs(v[:,3:6]@up)))*pitch
 light=0.
 for a,b in [(0,0),(0,1),(1,0),(-1,0),(0,-1)]:
  light=light+np.clip((patch[r+a,l+b]-z-cut)*(.48/pitch),0.,1.)
 return 1.-light*.2
def shade(parts,name,lod):
 if not parts:return
 vi=[];fi=[];starts=[0]
 for tag,v,i in parts:
  vi.append(v);fi.append(i+starts[-1]);starts.append(starts[-1]+len(v))
 v=np.concatenate(vi);idx=np.concatenate(fi)
 c=v[:,:3].mean(0);v[:,:3]-=c
 norm=v[:,3:6];up=norm[:,2]
 nd=norm@SUN
 shadow=occlusion(v,idx,SUN,1664)
 ambient=np.zeros(len(v),np.float32);weight=np.zeros_like(ambient)
 for d in [[0.,0.,1.],[.1,-.85,.515],[.89,.19,.47],[-.62,.57,.58],[-.68,-.61,.44],[.31,.88,.36]]:
  w=np.maximum(.02,norm@unit(np.array(d,dtype='f'))+.14)
  ambient+=occlusion(v,idx,d,792)*w;weight+=w
 ao=(ambient/weight).clip(0.,1.)
 direct=np.maximum(nd,0.)*shadow
 v[:,:3]+=c
 near=ground(*v[:,:2].T)
 foot=np.clip((v[:,2]-near)/18.,0.,1.)
 def rgb(a):return np.array(a,dtype='f')[None,:]
 def mix(a,b,q):return a+(b-a)*np.clip(q,0.,1.)[:,None]
 def mul(a,q):return a*q[:,None]
 tone=np.zeros((len(v),3),np.float32)
 vein,bubble,fissure=v[:,6:9].T
 if name in ICES:
  crest=np.clip((up-.25)*1.7+vein*.32+.4*(bubble-.51)-fissure*.18,0.,1.)
  body=mix(rgb((.014,.073,.138)),rgb((.151,.423,.597)),(.47*vein+.46*bubble+.21*up-.21*fissure+.06))
  body=mix(body,rgb((.78,.884,.95)),crest)
  tone=mul(body*rgb((.54,.739,.96)),.33+.43*ao+.17*up)+mul(body*rgb((1.03,.97,.89)),direct*.75)
  tone+=mul(rgb((.041,.104,.151)),shadow*.35*ao+bubble*.11)
  tone*= (.57+.43*ao**1.8)[:,None]
  waterline=np.clip((v[:,2]-3336.)/15.,0.,1.) if name=='Seracs' else 1.
  tone*=np.asarray(.74+.26*waterline).reshape(-1,1)
 else:
  alpine=name in NORTH
  # Blue sky and gold reflected sunlight. No realtime shadow cascade.
  grain=np.sin(.035*v[:,0]+.011*v[:,1]-.074*v[:,2])*.066+.07*(fissure-.5)
  heat=.42+.32*(bubble-.44)+.16*vein+grain
  base=mix(rgb((.057,.067,.075)),rgb((.325,.266,.192)),heat)
  if name in ('Rain','Roost','Western','Sanctum','Karst','Butte','Batholith','Ravine','Cascade','Headland'):
   base=mix(base,rgb((.058,.119,.036)),(up-.16)*1.32+grain*1.5-.12)
   base=mix(base,rgb((.263,.25,.216)),(1.-up)*.23+grain)
  if name in ('Pearl','Flues','Tufa'):
   base=mix(rgb((.285,.164,.072)),rgb((.827,.798,.67)),heat*.78+up*.32+.17)
  if alpine:
   base=mix(base,rgb((.819,.882,.962)),(up-.31)*2.88+.14*grain+np.clip((v[:,2]-3000.)*.00057,-.72,.32))
  tone=mul(base*rgb((.296,.451,.717)),.39+.56*ao+.21*up)+mul(base*rgb((1.081,.975,.766)),direct*1.18)
  tone*=((.432+.568*ao)*(.728+.272*foot))[:,None]
 # Store pre-lit colour in perceptual space for dim faces; square in the shader.
 colour=(np.sqrt(tone.clip(.0001,1.))*255.+.5).astype(np.uint8)
 for (tag,vv,ii),a,b in zip(parts,starts[:-1],starts[1:]):
  yield (tag,vv,ii,colour[a:b])
ICES={'Seracs','Cleft','Shelves','Gouges','Glaze','GlacierToe'}
NORTH={'Banks','Arista','Tailrace','Chimney'}
def source(name):
 ref=(MAP/('Geo_'+name+'.txt')).read_text().strip().splitlines()
 with open(RAW/(name+'.geom'),'rb') as f:
  magic,num=struct.unpack('<II',f.read(8));assert magic==0x32524742 and num==len(ref)
  for row in ref:
   tag,n,m=struct.unpack('<48sII',f.read(56))
   tag=tag.split(b'\0')[0].decode();key,mat,x,y,z,*tail=row.split()
   assert tag==key
   v=np.fromfile(f,'<f4',11*n).reshape(-1,11)
   i=np.fromfile(f,'<i4',3*m).reshape(-1,3)
   if mat in ('Foxfire','PendantRoot'):continue
   yield tag,v,i,np.float32([x,y,z])

def surface(v,i,group,want):
    cell=4.0
    for _ in range(8):
        ids,n=keys(v,group,cell)
        if .955*want<n<1.045*want:break
        cell*=np.clip((n/want)**.535,.25,4.)
    u,j=project(v,i,ids,n,cell)
    # Weld the entire source before decimation. All adjacent partitions use
    # one quantised basis. Each LOD is switched as a unit, mirrors included.
    u[:,:3]+=origin
    t=np.sort(j,axis=1).astype('i8')
    j=j[np.sort(np.unique((t[:,0]*len(u)+t[:,1])*len(u)+t[:,2],return_index=True)[1])]
    keep,inv=np.unique(j,return_inverse=True)
    u=u[keep]
    j=inv.reshape(-1,3).astype('i4')
    _,p,idx,c=next(shade([('frontal',u,j)],'Seracs',0))
    print("ice",len(p),len(idx),cell,flush=True)
    assert len(p)<65535 and idx.size<700000 and np.isfinite(p).all()
    return p,idx,c

def encode(m,centre):
    p,idx,c=m
    xyz=np.rint((p[:,:3]-centre)*16.)
    assert np.max(np.abs(xyz))<32768
    b=np.empty((len(p),12),'u1')
    b[:,:6]=xyz.astype('<i2').view('u1').reshape(-1,6)
    b[:,6:9]=c
    b[:,9:12]=np.rint(128.+127.*p[:,3:6]).clip(1,255).astype('u1')
    return b.tobytes()+idx.astype('<u2').tobytes()

if __name__=='__main__':
    origin=np.array([-6000.,-9000.,3360.],dtype='f')
    pts=[];tri=[];off=0
    for tag,v,i,base in source('Seracs'):
        if int(tag[-3:])>=11: break
        v[:,:3]+=base-origin
        pts.append(v);tri.append(i+off);off+=len(v)
    v=np.concatenate(pts);i=np.concatenate(tri);del pts,tri
    # Rejoin partition cut vertices to within 1/64m, keeping independent
    # parts of the glacier in separate components.
    q=np.rint((v[:,:3]+2048.)*64.).astype('i8')
    _,take,remap=np.unique((q[:,0]*524288+q[:,1])*524288+q[:,2],return_index=True,return_inverse=True)
    print("rejoined",len(v)-len(take),"of",len(v),flush=True)
    v=v[take];i=remap[i].astype('i4')
    del q,take,remap
    group=component(i,len(v))
    print("shells",len(np.unique(group)),flush=True)
    fine=surface(v,i,group,60400)
    far=surface(v,i,group,13100)
    vertices=fine[0][:,:3]
    c=np.round(.5*(vertices.max(0)+vertices.min(0))*16.)/16.
    radius=float(np.linalg.norm(vertices-c,axis=1).max()+.25)
    fmt='<I4f4I'
    new=struct.pack(fmt,2,*c,radius,len(fine[0]),fine[1].size,len(far[0]),far[1].size)+encode(fine,c)+encode(far,c)
    path=OUT/'Landmarks.lqm'
    src=path.read_bytes()
    magic,count=struct.unpack_from('<II',src)
    assert magic==0x314d514c
    chunks=[];offset=8;replaced=False
    for _ in range(count):
        k,x,y,z,r,a,b,c,d=struct.unpack_from(fmt,src,offset)
        end=offset+36+12*(a+c)+2*(b+d)
        if k!=2:chunks.append(src[offset:end])
        elif not replaced:chunks.append(new);replaced=True
        offset=end
    assert offset==len(src) and replaced
    out=struct.pack('<II',magic,len(chunks))+b''.join(chunks)
    path.write_bytes(out)
    print("atlas",count,len(chunks),len(out),flush=True)
