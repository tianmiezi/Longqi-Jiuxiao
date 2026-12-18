"""Read-only numerical check of the installed UE 5.7 Android ASTC cook against the author's PC geology originals.

No resaved PNGs or screen grabs are used. Decompression is performed by the
engine's own ASTC DLL. Compare all RGBA channels in linear mask space. For a
smaller mip0, evaluate the actual bilinear reconstruction at PC texel centres.
"""
from pathlib import Path
import argparse, csv, ctypes as c, hashlib, json, math, re, struct
import numpy as np
from PIL import Image

SPACE=Path(__file__).resolve().parent
W=SPACE.parent.parent
HEADER=struct.Struct('<4I')
class Unpack(c.Structure):
    _fields_=[('swizzle_options',c.c_ubyte*8),('weights',c.c_float*5),('limit',c.c_bool),
        ('tasks',c.c_uint32),('width',c.c_uint32),('height',c.c_uint32),('depth',c.c_uint32),
        ('planes',c.POINTER(c.c_void_p)),('kind',c.c_ubyte),('bits',c.c_void_p),('n',c.c_uint64)]

class Codec:
    def __init__(self, where):
        assert c.sizeof(Unpack)==80 and Unpack.bits.offset==64
        self.dll=c.CDLL(str(where))
        self.crt=c.CDLL('ucrtbase.dll')
        for op,ret,types in [('SetAllocators',None,[c.c_void_p]*2),
                  ('Create',c.c_char_p,[c.POINTER(Unpack),c.POINTER(c.c_void_p)]),
                  ('DoWork',c.c_char_p,[c.c_void_p,c.c_uint32]),('Destroy',None,[c.c_void_p])]:
            f=getattr(self.dll,'AstcEncThunk_'+op)
            f.restype=ret
            f.argtypes=types
            setattr(self,op,f)
        self.SetAllocators(self.crt._aligned_malloc,self.crt._aligned_free)
        # Void-extent block whose four channels all differ, including alpha.
        rgba=[31,192,104,236]
        selftest=bytes.fromhex('fcfdffffffffffff')+struct.pack('<4H',*[v*257 for v in rgba])
        assert np.array_equal(self.decode(4,4,selftest)[0,0],rgba)
    def decode(self,w,h,buf):
        x=np.empty((h,w,4),dtype=np.uint8)
        slices=(c.c_void_p*1)(x.ctypes.data)
        data=c.c_char_p(buf)
        p=Unpack((c.c_ubyte*8)(0,1,2,3,1,4,98,4),(c.c_float*5)(1,1,1,1,10),
                 False,1,w,h,1,slices,0,c.cast(data,c.c_void_p),len(buf))
        ctx=c.c_void_p()
        err=self.Create(c.byref(p),c.byref(ctx))
        if err:raise RuntimeError(err)
        try:
            err=self.DoWork(ctx,0)
            if err:raise RuntimeError(err)
        finally:
            self.Destroy(ctx)
        return x

def unpack(path,codec):
    with path.open('rb') as f:
        header=f.read(512)
        kind=header.index(b'PF_')
        w,h,d,n=HEADER.unpack_from(header,kind-16)
        assert d==1 and 0<w<=8192 and 0<h<=8192
        fmt=header[kind:kind+n-1].decode('ascii')
        assert fmt in ['PF_ASTC_4x4','PF_B8G8R8A8'],fmt
        f.seek(kind+n+12)
        buf=f.read((w*h if fmt=='PF_ASTC_4x4' else w*h*4))
        assert struct.unpack('<3I',f.read(12))==(w,h,1), 'unexpected UE payload layout'
        if fmt=='PF_ASTC_4x4':x=codec.decode(w,h,buf)
        else:x=np.frombuffer(buf,np.uint8).reshape(h,w,4)[:,:,[2,1,0,3]]
        return x,fmt,len(buf),hashlib.sha256(buf).hexdigest()

def measure(u,v):
    # Per-channel population moments in consecutive non-overlapping 8x8
    # windows. Crop only incomplete border blocks for SSIM; MAE is global.
    h,w=u.shape[:2]
    assert u.shape[2]==4 and (u.shape==v.shape or (v.shape[0]*2,v.shape[1]*2,4)==u.shape)
    def window(a):
        return a[:(len(a)//8)*8,:(w//8)*8].reshape(len(a)//8,8,w//8,8).mean((1,3))
    results=[]
    for ch in range(4):
        ae=se=ssim=n=0
        peak=0.
        for i in range(0,h,256):
            a=u[i:i+256,:,ch].astype(np.float64)
            if u.shape==v.shape:b=v[i:i+256,:,ch].astype(np.float64)
            else:
                # Clamp in Y and X at the sample boundaries. Four samples.
                def weights(low,high,count):
                    x=(np.arange(low,high)+.5)*.5-.5
                    y=np.floor(x).astype(int)
                    return np.clip(y,0,count-1),np.clip(y+1,0,count-1),x-y
                l,r,f=weights(0,w,w//2)
                t,j,g=weights(i,i+len(a),h//2)
                d= v[:,:,ch]
                def row(y):return (1-f)*d[y[:,None],l]+f*d[y[:,None],r]
                b=row(t)*(1-g[:,None])+row(j)*g[:,None]
            diff=np.abs(a-b)
            ae+=diff.sum()
            se+=(diff*diff).sum()
            peak=max(peak,diff.max())
            ma=window(a)
            mb=window(b)
            cov=window(a*b)-ma*mb
            variance=window(a*a+b*b)-ma*ma-mb*mb
            sims=(2*ma*mb+6.5025)*(2*cov+58.5225)/((ma*ma+mb*mb+6.5025)*(variance+58.5225))
            ssim+=sims.sum()
            n+=sims.size
        mse=se/(h*w)
        results.append(dict(channel="RGBA"[ch],SSIM8=round(ssim/n,7),MAE=round(ae/(h*w),5),
                 PSNR_dB=round(10*math.log10(255*255/mse),4) if mse>0 else 'inf',
                 MaxError=round(peak,4)))
    return results

def verify_inputs(asset,m):
    assert hashlib.sha256(asset.read_bytes()).hexdigest().upper()==m['Hash'],f'PC source changed: {asset}'
    with asset.open('rb') as f:source=f.read(25000)
    md5=re.search(rb'"FileMD5"\s*:\s*"([a-f0-9A-F]{32})"',source).group(1).decode().lower()
    png=asset.parents[2]/'Saved'/'Biosphere'/(asset.stem+'.png')
    assert png.name.encode() in source and hashlib.md5(png.read_bytes()).hexdigest()==md5,str(png)
    return png,md5

def inventory(origin,rt,verified):
    # Reporting the denominator prevents a mask SSIM from being interpreted as
    # the fraction of the PC game's full-screen shading that was retained.
    def imported(p):
        with p.open('rb') as f:header=f.read(25000)
        m=re.search(rb'"FileMD5"\s*:\s*"([a-f0-9A-F]{32})"',header)
        return m.group(1).decode().lower() if m else ''
    mapping={}
    for p in (W/'Branch/Content').rglob('T_*.uasset'):
        h=imported(p)
        if h and (not rt or p.stem in rt):
            mapping.setdefault(h,[]).append(p.stem)
    details=[]
    observed=set()
    for p in sorted(origin.rglob('T_*.uasset')):
        h=imported(p)
        matches=mapping.get(h,[])
        if matches:observed.add(p.stem)
        details.append(dict(pc_uasset=p.relative_to(origin).as_posix(),pc_import_md5=h,
                       shared_import=' '.join(sorted(matches)),compared=int(p.stem in verified)))
    assert set(verified)==observed,(verified,observed)
    print('Matched imports',len(observed),'of',len(details),'T_ files in PC content')
    return details

def main():
    p=argparse.ArgumentParser()
    p.add_argument('tag')
    p.add_argument('--cook',type=Path,default=W/'Branch/Saved/Cooked/Android_ASTC/WildCape/Content/World')
    p.add_argument('--dll',type=Path,default=Path('E:/DVR/UE57/Engine/Binaries/Win64/astcenc_thunk_win64_5.0.1.dll'))
    p.add_argument('--runtime',type=Path)
    opts=p.parse_args()
    assert re.fullmatch('[A-Za-z0-9_-]+',opts.tag)
    out=W/'Analysis'/opts.tag
    out.mkdir(exist_ok=True,parents=True)
    codec=Codec(opts.dll)
    rt={}
    if opts.runtime:
        log=opts.runtime.read_text('utf-8-sig',errors='ignore')
        r=r'XR_RESIDENT name=(\S+) width=(\d+) height=(\d+) mips=(\d+) resident=(\d+) bias=(-?\d+) format=([^\s\r\n]+)'
        for name,x,y,m,live,bias,fmt in re.findall(r,log):
            rt[name.split('.')[-1]]=dict(asset=name,width=int(x),height=int(y),mips=int(m),resident=int(live),bias=int(bias),format=fmt)
        assert rt and 'XR_RESIDENT_END' in log
    details=[]
    table=[]
    for m in json.loads((SPACE/'OriginalSurfaces.json').read_text('utf-8-sig')):
        asset=Path(m['Path'])
        source,md5=verify_inputs(asset,m)
        a=np.asarray(Image.open(source))
        b,fmt,n,sha=unpack(opts.cook/(asset.stem+'.uexp'),codec)
        if opts.runtime:
            check=rt[asset.stem]
            assert check['width']==b.shape[1] and check['height']==b.shape[0],check
            assert check['mips']==check['resident'] and check['bias']==0,check
        rows=measure(a,b)
        common=dict(texture=asset.stem,PC_width=a.shape[1],PC_height=a.shape[0],Space_width=b.shape[1],Space_height=b.shape[0],format=fmt)
        details.extend([dict(**common,**q) for q in rows])
        table.append(dict(**common,pixel_fraction=b.size/a.size,SSIM8=round(np.mean([q['SSIM8'] for q in rows]),6),
                     MAE=round(np.mean([q['MAE'] for q in rows]),5),mip0_bytes=n,PC_source_md5=md5,Android_mip0_sha256=sha))
        print(asset.stem,fmt,b.shape,'mean SSIM8',table[-1]['SSIM8'],'MAE',table[-1]['MAE'],flush=True)
    catalog=inventory(asset.parents[1],rt,[r['texture'] for r in table])
    for file,rows in [('PCImports',catalog),('TextureAudit',table),('TextureChannels',details),('RuntimeTextures',list(rt.values()))]:
        if not rows:continue
        with (out/(file+'.csv')).open('w',newline='',encoding='utf-8-sig') as f:
            wr=csv.DictWriter(f,fieldnames=list(rows[0]))
            wr.writeheader()
            wr.writerows(rows)
if __name__=='__main__':main()
