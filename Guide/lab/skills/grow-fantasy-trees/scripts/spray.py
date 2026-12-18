"""A 3D twig and its orthographic texture bake. Blender's bundled numpy suffices."""
import math, random, struct, zlib
import numpy as np

def png(path, pixels):
    # Linear byte RGB for tangent space data, sRGB bytes for base colour.
    h,w,ch = pixels.shape
    def block(tag,data):
        return struct.pack('>I',len(data))+tag+data+struct.pack('>I',zlib.crc32(tag+data))
    buf=b''.join(b'\x00'+row.tobytes() for row in pixels[::-1])
    path.write_bytes(b'\x89PNG\r\n\x1a\n'+block(b'IHDR',struct.pack('>IIBBBBB',w,h,8,6 if ch==4 else 2,0,0,0))
                     +block(b'IDAT',zlib.compress(buf,7))+block(b'IEND',b''))

def sprig(seed):
    # Local UV in [0,1]; base of twig at (0.5, 0.045). Z stores real depth.
    r=random.Random(seed)
    P=[];F=[];C=[]
    def strip(rows):
        start=len(P)
        for i,row in enumerate(rows):
            for v,c in row:
                P.append(v);C.append(c)
            if i:
                for j in range(len(row)-1):
                    k=start+(i-1)*len(row)+j
                    F.extend([(k,k+1,k+len(row)+1),(k,k+len(row)+1,k+len(row))])
    for stem,angle in enumerate([-.92,.90,-.48,.49,0.]):
        axis=np.array([math.sin(angle),math.cos(angle),r.uniform(-.08,.14)])
        side=np.array([axis[1],-axis[0],0.])
        root=np.array([.5,.045,0.])+np.array([0,.12*abs(angle),.02*stem])
        span=.635-.31*abs(angle)
        if stem==4:attachment=root.copy()
        wood=(.34,.235,.12)
        strip([[(root+span*t*axis+s*side*.013*(1.15-t),wood) for s in (-1,1)] for t in (0,.4,1)])
        for j in range(12):
            a=(.07+.78*j/11)*span
            p=root+axis*a
            s=(-1 if j%2 else 1)
            th=angle+s*(1.24-.86*j/11+r.uniform(-.18,.18))
            d=np.array([math.sin(th),math.cos(th),r.uniform(-.22,.25)])
            b=np.array([d[1],-d[0],0.])
            length=min(r.uniform(.23,.345),(.955-p[1])/max(.02,d[1]),
                       ((.945-p[0]) if d[0]>0 else (p[0]-.055))/max(.02,abs(d[0])))
            color=np.array([.145,.349,.298])*r.uniform(.73,1.38)
            if j>8: color+=np.array([.12,.12,.03])
            if stem==4 and j>=9:color=np.array([.84,.56,.22])
            rows=[]
            for t in np.linspace(0,1,6):
                center=p+length*(d*t+np.array([0,0,.27*math.sin(t*3.5)]))
                w=length*.118*(.05+math.sin(math.pi*t)**.75)
                rows.append([(center+b*w*u+np.array([0,0,w*(.45-.42*abs(u))]),
                              color*(.75+.28*t)+np.array([.12,.09,.022])*(u==0)) for u in (-1.,0.,1.)])
            strip(rows)
        if stem!=4:
            strip([[(v+np.array([s*.009,0,0]),wood) for s in (-1,1)]
                   for v in (np.array([.5,.045,.08]),root)])
    P=np.array(P)
    # Fit the complete spray, including curled tips. Retain the attachment UV.
    minimum=P[:,:2].min(0)
    fit=.91/np.max(P[:,:2].max(0)-minimum)
    offset=.5-(P[:,:2].max(0)+minimum)*.5*fit
    P[:,:2]=P[:,:2]*fit+offset
    attachment[:2]=attachment[:2]*fit+offset
    P[:,2]*=fit;attachment[2]*=fit
    return P,np.array(F),np.array(C),attachment

def bake_spray(part, n, folder):
    p,f,c=part[:3]
    if np.any(p[:,:2]<.004) or np.any(p[:,:2]>.996):raise ValueError("spray outside atlas")
    Z=np.full((n,n),-np.inf)
    A=np.zeros((n,n,4),np.uint8);N=np.full((n,n,3),[128,128,255],np.uint8)
    for face in f:
        tri=p[face]
        pts=tri[:,:2]*n-.5
        i,j=np.maximum(np.floor(pts.min(0)).astype(int),0)
        k,l=np.minimum(np.ceil(pts.max(0)).astype(int)+1,n)
        y,x=np.mgrid[j:l,i:k]
        a,b,d=pts
        u,v=b-a,d-a
        den=u[0]*v[1]-u[1]*v[0]
        if abs(den)<1e-10:continue
        s=((x-a[0])*v[1]-(y-a[1])*v[0])/den
        t=(u[0]*(y-a[1])-u[1]*(x-a[0]))/den
        weights=np.stack((1-s-t,s,t),axis=2)
        depth=weights@tri[:,2]
        active=(weights.min(2)>=-1e-8)&(depth>Z[j:l,i:k])
        if not active.any():continue
        normal=np.cross(tri[1]-tri[0],tri[2]-tri[0])
        normal*=np.sign(normal[2])/np.linalg.norm(normal)
        Z[j:l,i:k][active]=depth[active]
        A[j:l,i:k,:3][active]=np.clip(255*(weights[active]@c[face]),0,255).astype('u1')
        A[j:l,i:k,3][active]=255
        N[j:l,i:k][active]=np.round((normal+1)*127.5).astype('u1')
    visible=A[:,:,3]>0
    valid=visible.copy()
    # Leave coverage untouched. Extend the RGB channels for bilinear filtering.
    for _ in range(max(4,n//80)):
        last=valid.copy()
        for offset in [(0,1),(0,-1),(1,0),(-1,0)]:
            edge=np.roll(last,offset,(0,1))&~valid
            for channel in [A[:,:,:3],N]:
                channel[edge]=np.roll(channel,offset,(0,1))[edge]
            valid|=edge
    png(folder/'fan_rgba.png',A);png(folder/'fan_n_gl.png',N)
    return dict(projected_triangles=len(f),mask_fill=round(float(visible.mean()),4),
                normal_std=round(float(N[:,:,0][visible].std()),3),
                edge_pixels=int(np.sum(visible[[0,-1],:])+np.sum(visible[:,[0,-1]])))

def bark(n, folder):
    y,x=np.mgrid[:n,:n]*math.tau/n
    a=x+.4*np.sin(y)+.065*np.cos(3*y+4*x)+.05*np.cos(5*y+6*x)
    q=np.sin(9*a+.8*np.sin(4*a+2*y))
    height=.36*q+.28*np.cos(16*a-y)+.21*np.sin(23*a+3*y)+.11*np.cos(37*a+2*y)+.048*np.sin(84*a-6*y)
    slope=np.stack([(np.roll(height,1,k)-np.roll(height,-1,k))*n/190 for k in [1,0]]+[np.ones_like(x)],-1)
    slope/=np.linalg.norm(slope,axis=2,keepdims=True)
    color=(np.array([106,76,55])*(1+.41*height[:,:,None])+
           (np.sin(4*a+y)>0)[:,:,None]*np.array([13,8,3])+
           np.random.default_rng(19).normal(0,6,(n,n,1)))
    png(folder/'bark.png',np.uint8(np.clip(color,0,255)))
    png(folder/'bark_n_gl.png',np.uint8(np.round((1+slope)*127.5)))
