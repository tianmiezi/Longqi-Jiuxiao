"""Audit the same 36 poses with the frozen Neo build and the Space mobile renderer."""
from pathlib import Path
import argparse,csv,re,statistics
from CloudAudit import w,metrics

def compare():
    p=argparse.ArgumentParser()
    p.add_argument('--neo',default='Neo027Column')
    p.add_argument('--space',default='OnyxViewColumn')
    p.add_argument('--out',default='S21')
    a=p.parse_args()
    assert all(re.fullmatch('[A-Za-z0-9_-]+',s) for s in vars(a).values())
    def collect(tag):
        d=w/'Runs'/tag
        v=(d/'Args.txt').read_text('utf-8-sig').splitlines()
        opts=[k for k in v if k.startswith('-') and not k.lower().startswith(('-xrtag=','-userdir=','-abslog='))]
        assert {'-XRShots','-XRColumn22','-XRHold22','-XRStress22=2','-FPS=72','-featureleveles31','-XRLevelEyes','-ResX=1440','-ResY=810'}<=set(opts)
        assert '-SpaceCutCloud' not in opts
        log=(d/'Flight.log').read_text('utf-8-sig',errors='ignore')
        assert re.search('XR_DONE .+frames=1007.+failed=0',log)
        marks=re.findall(r'XR_COLUMN22 f=(\d+) set=(\d+) h=([\d.]+)',log)
        assert len(marks)==36
        return opts,marks
    left,right=collect(a.neo),collect(a.space)
    assert left==right
    out=w/'Analysis'/a.out
    out.mkdir(exist_ok=True,parents=True)
    pairs=[]
    for f,idx,h in left[1]:
        n=int(f)
        angle=['level','down36','up52'][(n//28)%3]
        paths=[w/'Runs'/k/'Saved'/'XRProof'/('%s_%04d.png'%(k,n)) for k in (a.neo,a.space)]
        m=metrics(*paths)
        pairs.append(dict(altitude_m=int(float(h)),view=angle,frame=n,neo=a.neo,space=a.space,
                      neo_sha256=m.pop('full_png_sha256'),space_sha256=m.pop('cut_png_sha256'),**m))
    with (out/'NeoColumns.csv').open('w',encoding='utf-8-sig',newline='') as fp:
        cw=csv.DictWriter(fp,fieldnames=list(pairs[0]))
        cw.writeheader()
        cw.writerows(pairs)
    for name in ['level','up52','down36']:
        vals=[r for r in pairs if r['view']==name]
        print(name,'n',len(vals),'upper 55% mean abs RGB difference (0-255)',round(statistics.mean(r['upper55_MAE'] for r in vals),4),
                'max frame upper 55% avg',max(r['upper55_MAE'] for r in vals),'mean whole frame',round(statistics.mean(r['rgb_MAE_255'] for r in vals),4))
if __name__=='__main__':compare()
