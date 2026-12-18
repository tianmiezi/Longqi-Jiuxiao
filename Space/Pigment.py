"""Author a linear colour/gloss LUT for the nine existing fish lofts.
U is measured along the spine. V follows the dorsal and ventral contours.
The last four tiles hold periodic polyp and encrusting-algae material data.
"""
from pathlib import Path
import hashlib, struct
import numpy as np

root = Path(__file__).resolve().parents[2]
target = root/'Cache/Survey/T_Livery26.tga'

def sat(t):
    return np.clip(t,0.,1.)

def ramp(a,b,t):
    x = sat((t-a)/(b-a))
    return x*x*(3.-2.*x)

def mix(a,b,t):
    s = np.asarray(t)[...,None]
    return a*(1.-s)+b*s

def ink(s):
    return (np.array(list(bytes.fromhex(s)),float)/255.)**2.12

def pattern(k):
    y,x = np.indices((256,512),dtype=np.float32)
    u,v = sat((x-8.)/495.),sat((y-8.)/239.)
    z = v-.5
    # Copperband, bannerfish, tang, scad, fusilier, anthias,
    # lanternfish, river shiner and char. Tail and eye are separate geometry.
    colours = [
        ('a06021','fff0c4','e7ded0'),('242d47','f2f0d2','d4e7de'),
        ('162b73','1962d4','79adec'),('21455b','98d7de','efe8cb'),
        ('225083','4ea2d3','c1d8d8'),('ce3f42','fb764c','ffcf99'),
        ('102035','255e79','86a2a7'),('30452e','91b38b','e2dcb5'),
        ('324b38','867c54','e7a668')]
    back,side,keel = map(ink,colours[k])
    colour = mix(back,side,ramp(.005,.418,v))
    colour = mix(colour,keel,ramp(.52,.985,v))
    def stripe(field,inside,outside):
        return 1.-ramp(inside,outside,np.abs(field))
    def paint(c,t):
        nonlocal colour
        colour = mix(colour,ink(c),sat(t))
    lateral = z+.058*np.sin(u*3.45)-.09*(u-.3)
    gill = u-(.283 if k in (3,4,6,7,8) else .317)-.41*z*z+.081*z
    gloss=.25+.53*stripe(lateral,.01,.31)
    flank = ramp(.17,.31,u)*ramp(1.03,.86,u)
    if k==0:
        q = u-.123*z+.122*z*z
        for x0,w in [(.179,.034),(.405,.055),(.647,.058),(.914,.079)]:
            paint('af491e',stripe(q-x0,w+.008,w+.023))
            paint('ffae38',stripe(q-x0,w-.017,w+.007))
        spot=np.hypot(u-.674,(v-.193)*.62)
        paint('fff0cb',1.-ramp(.043,.051,spot))
        paint('132635',1.-ramp(.032,.037,spot))
    elif k==1:
        paint('192438',stripe(u+.34*z-.18*z*z-.253,.076,.095))
        paint('1b2635',stripe(u+.237*z-.11*z*z-.647,.104,.119))
        paint('ffc027',ramp(.77,.86,u+.14*z))
        paint('dceadd',stripe(u+.21*z-.443,.042,.064)*.64)
    elif k==2:
        band = stripe(v-(.341+.11*np.sin(6.*u)),.078,.118)*ramp(.09,.18,u)
        paint('0a1d37',band)
        paint('0c1931',stripe(v-(.26+.851*(u-.274)),.028,.053)*ramp(.11,.36,u)*ramp(.78,.68,u))
        paint('fbd32d',ramp(.889,.938,u+.07*np.cos(6.*v)))
        paint('63ceee',stripe(lateral-.031,.012,.037)*.62)
    elif k==5:
        q=u-.15*z+.07*z*z
        for x0 in [.268,.56,.852]:
            paint('8a2c37',stripe(q-x0,.052,.071))
            paint('ffe8cf',stripe(q-x0,.032,.047))
        paint('ffad56',.68*stripe(z+.34,.014,.062))
        gloss*=.57
    elif k in (3,4,7):
        paint(('f9ce41' if k==4 else '203d40'),stripe(lateral+.043,.018,.064)*ramp(.07,.36,u))
        paint('e1faed',.75*stripe(lateral-.026,.012,.032))
        if k==3:
            paint('152939',1.-ramp(.019,.032,np.hypot(gill-.022,z+.135)))
        if k==4:
            paint('fcc349',.97*ramp(.72,.94,u))
        if k==7:
            paint('b8a02b',.26+.26*np.sin(28.*u+v*2.))
    else:
        for j in range(12):
            du=u-(.312+.048*j)
            phase=(.175 if k==6 else .271*np.sin(17.*j))
            dv=z-phase
            paint(('b5f7e2' if k==6 else 'f9b87c'),1.-ramp(.007,.015,np.hypot(du,dv*.69)))
    # Scale arcs, gill cover and narrow lateral line remain fixed to the
    # animated mesh, independent of the eye or the world-space light pattern.
    rows = 20.5*(z+.047*np.sin(5.*u))
    arc = (u*39.+.5*np.floor(rows)+.26*np.cos(np.pi*(rows%1.-.5)))%1.
    scales = flank*(.111*stripe(arc-.53,.019,.165)-.194*stripe(arc-.37,.026,.117))
    paint('263543',stripe(gill,.002,.008)*stripe(z,.148,.291)*.68)
    paint('eed9b4',stripe(gill+.009,.002,.014)*stripe(z,.129,.31)*.41)
    paint('fff4d2',.29*stripe(lateral,.0008,.0048)*flank)
    colour *= (1.+scales)[...,None]
    gloss += .22*flank*stripe(arc-.51,.015,.139)
    return np.dstack((colour,gloss))

def colony(n,seed,fan):
    # Periodic cell borders, recessed centres and radial ridges. Bake once.
    y,x=np.indices((512,512),dtype=np.float32)
    x=x*n/512.;y=y*n/512.
    x+=.171*np.cos(y*np.pi*6./n)+.148*np.sin(y*np.pi*24./n+x*np.pi*6./n)
    y+=.147*np.sin(x*np.pi*8./n)+.132*np.cos(x*np.pi*38./n-y*np.pi*6./n)
    ix=np.floor(x).astype(np.int32)
    iy=np.floor(y).astype(np.int32)
    offsets=np.random.default_rng(seed).uniform(.17,.83,(n,n,3))
    first=np.full_like(x,50.); second=first.copy()
    angle=np.zeros_like(x); lumen=angle.copy()
    for i in (-1,0,1):
        for j in (-1,0,1):
            cells=offsets[(iy+j)%n,(ix+i)%n]
            s=x-ix-i-cells[...,0]
            t=y-iy-j-cells[...,1]
            r=s*s+t*t
            pick=r<first
            second=np.minimum(np.maximum(first,r),second)
            angle=np.where(pick,np.arctan2(s,t),angle)
            lumen=np.where(pick,cells[...,2],lumen)
            first=np.minimum(first,r)
    r=np.sqrt(first)
    rim=np.sqrt(second)-r
    boundary=1.-ramp(.01,.13,rim)
    centre=1.-ramp(.023,.222,r)
    septa=(.52+.48*np.cos((13. if fan else 9.)*angle+2.2*r))*ramp(.061,.213,r)
    tone=.753-.33*centre+.243*lumen+.168*septa-.32*boundary
    return np.dstack((tone,centre,boundary,lumen))

def main():
    a=np.zeros((1024,2048,4),np.float32)
    for k in range(9):
        x,y=k%4*512,k//4*256
        a[y:y+256,x:x+512,:]=pattern(k)
    a[512:,512:1024]=colony(18,27,True)
    a[512:,1024:1536]=colony(33,42,False)
    a[512:,1536:]=colony(12,56,False)
    assert np.isfinite(a).all()
    raw=np.rint(sat(a[:,:,[2,1,0,3]])*255.).astype('u1')
    target.parent.mkdir(parents=True,exist_ok=True)
    with target.open('wb') as f:
        f.write(struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,2048,1024,32,40))
        f.write(raw.tobytes())
    print('REEF_PIGMENT',target,hashlib.sha256(target.read_bytes()).hexdigest())

if __name__=='__main__':
    main()
