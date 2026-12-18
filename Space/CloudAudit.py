"""Measure the isolated near-volume contribution, with the distant bank retained.
Decodes QA frames for statistics only. No conversion, resizing or retouching.
"""
from pathlib import Path
import argparse,csv,hashlib,json,re
import numpy as np
from PIL import Image

w=Path(__file__).resolve().parents[2]
def metrics(a,b):
    def load(p):
        x=np.asarray(Image.open(p))
        assert x.dtype==np.uint8 and x.ndim==3 and x.shape[-1]>=3
        return x[:,:,:3].astype(np.int16)
    x=load(a)
    y=load(b)
    assert x.shape==y.shape
    # RGB difference measured in the actual output transfer function.
    d=np.abs(x-y)
    delta=d.max(axis=2)
    upper=d[:int(.55*d.shape[0])]
    return dict(width=x.shape[1],height=x.shape[0],rgb_MAE_255=round(d.mean(),4),
        pct_max_channel_gt8=round(100*np.mean(delta>8),4),upper55_MAE=round(upper.mean(),4),
        upper55_pct_gt8=round(100*(upper.max(axis=2)>8).mean(),4),
        full_png_sha256=hashlib.sha256(a.read_bytes()).hexdigest(),
        cut_png_sha256=hashlib.sha256(b.read_bytes()).hexdigest())
def pc(tag):
    ref=[tag+'Column',tag+'Cut']
    tests=[w/'Runs'/n for n in ref]
    marks=[]
    for i,dir in enumerate(tests):
        log=(dir/'Flight.log').read_text('utf-8',errors='replace')
        assert 'failed=0' in log and 'XR_CHECK_FAIL' not in log
        vals=re.findall(r'XR_COLUMN22 f=(\d+) set=(\d+) h=([\d.]+)',log)
        assert len(vals)==36
        marks.append(vals)
        flags=(dir/'Args.txt').read_text('utf-8-sig').splitlines()
        assert ('-SpaceCutCloud' in flags)==bool(i)
        assert '-XRColumn22' in flags and '-XRHold22' in flags and '-UseFixedTimeStep' in flags
    assert marks[0]==marks[1]
    for f,idx,height in marks[0]:
        num=int(f)
        angle=['level','down36','up52'][(num//28)%3]
        paths=[dr/'Saved/XRProof'/('%s_%04d.png'%(k,num)) for dr,k in zip(tests,ref)]
        yield dict(device='UE-ES31',altitude_m=int(float(height)),view=angle,on_frame=num,
                    cut_frame=num,**metrics(*paths))
def emu(tag):
    base=w/'Proof'/tag/'Plates'
    info=json.loads((base/'Complete.json').read_text('utf-8-sig'))
    assert int(info['count'])==22
    apps=w/'Proof'/tag/'build.json'
    if apps.is_file():
        assert info['apk_sha256']==json.loads(apps.read_text('utf-8-sig'))['sha256']
    with (base/'Plates.csv').open(encoding='utf-8-sig') as f: rows=list(csv.DictReader(f))
    assert len(rows)==22
    for a,b in zip(rows[::2],rows[1::2]):
        assert a['h']==b['h'] and a['excluded']=='0' and b['excluded']=='1'
        assert a['quality']==b['quality'],(a,b)
        assert abs(float(a['eye_m'])-float(b['eye_m']))<.05,(a,b)
        assert int(a['layer'])==int(960<int(a['h'])<26200) and b['layer']=='0'
        yield dict(device='PICO-Emulator',altitude_m=int(a['h']),view='level',on_frame=int(a['frame']),
                  cut_frame=int(b['frame']),**metrics(base/a['file'],base/b['file']))
def main():
    ap=argparse.ArgumentParser()
    ap.add_argument('report')
    ap.add_argument('--pc')
    ap.add_argument('--android')
    args=ap.parse_args()
    assert all(re.fullmatch('[A-Za-z0-9_-]+',s) for s in vars(args).values() if s)
    rows=[]
    if args.pc:rows+=list(pc(args.pc))
    if args.android:rows+=list(emu(args.android))
    out=w/'Analysis'/args.report
    out.mkdir(exist_ok=True,parents=True)
    assert rows
    with (out/'CloudAudit.csv').open('w',newline='',encoding='utf-8-sig') as f:
        wr=csv.DictWriter(f,fieldnames=list(rows[0]))
        wr.writeheader()
        wr.writerows(rows)
    for dev in sorted(set(d['device'] for d in rows)):
        group=[d for d in rows if d['device']==dev]
        near=[d for d in group if 3500<=d['altitude_m']<=10500 and d['view']=='level']
        far=[d for d in group if d['altitude_m']>=26500 or d['altitude_m']<960]
        print(dev,'samples',len(group),'altitude / percent RGB change >8, level:',
              [(d['altitude_m'],d['pct_max_channel_gt8']) for d in group if d['view']=='level'])
        assert len(near)>=4 and len(far)>=3
        assert np.median([d['rgb_MAE_255'] for d in near])>np.median([d['rgb_MAE_255'] for d in far])+3,dev
if __name__=='__main__':main()
