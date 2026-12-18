"""Compare prebuilt ice and runtime-decoded ice in the *same* Space APK.
The CPU marker covers only the landmark function. Entire frame intervals are
recorded separately. Do not add the two times or infer GPU timing from them.
"""
from Compare import root,save
from CloudEntry import trace
from CloudAudit import metrics
import argparse,hashlib,json,re
def stamp(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()
def case(tag,mode,apk):
    assert re.fullmatch('[A-Za-z0-9_-]+',tag)
    build=root/'Proof'/tag/'build.json'
    assert json.loads(build.read_text('utf-8-sig'))['sha256'].lower()==apk.lower()
    log=root/'Trace'/(tag+'-em.log')
    raw=log.read_text('utf-8-sig',errors='replace')
    assert 'XR_FINISH level=XR_World' in raw and 'SPACE_ICE fallback' not in raw
    assert 'XR_VIEWS left=1536x1536 right=1536x1536' in raw
    status='legacy' if mode=='baseline' else 'swap'
    assert ('SPACE_ICE resident' in raw)==(status=='swap')
    pattern=r'SPACE_ICE '+status+r' face=0 mirror=(-?\d) height_m=([\d.]+) game_ms=([\d.]+)'
    candidate=[(float(h),float(cost)) for mirror,h,cost in re.findall(pattern,raw) if 3100<float(h)<4200 and int(mirror)<=0]
    assert len(candidate)==1,(tag,candidate)
    h,cost=candidate[0]
    t=trace(tag)
    assert 3500<=h<=3740
    return [tag,mode,h,cost,t[1],t[4],t[5],t[7],stamp(log),stamp(root/'Proof'/tag/'Emulator.csv')]
def main():
    p=argparse.ArgumentParser()
    p.add_argument('--tag',default='S21')
    p.add_argument('--runs',default='S21,S21Warm,S21Soak')
    p.add_argument('--legacy',default='S21Legacy')
    p.add_argument('--views',default='IceTwo')
    p.add_argument('--only-visual',action='store_true')
    p.add_argument('--only-frame',action='store_true')
    a=p.parse_args()
    assert re.fullmatch('[A-Za-z0-9_-]+',a.tag) and not (a.only_visual and a.only_frame)
    out=root/'Analysis'/a.tag
    out.mkdir(parents=True,exist_ok=True)
    if not a.only_visual:
        installed=json.loads((root/'Proof'/a.tag/'Installed.json').read_text('utf-8-sig'))
        runs=a.runs.split(',')
        rows=[case(k,'baseline',installed['sha256']) for k in a.legacy.split(',')]
        rows.extend(case(k,'prebuilt',installed['sha256']) for k in runs)
        save(out,'IceBudget.csv','tag method switch_height_m function_ms cloud_start_frame worst_frame offset_frames worst_first_second_ms log_sha256 csv_sha256'.split(),rows)
        for r in rows:print(*r[:8])
    if not a.only_frame:
        assert re.fullmatch('[A-Za-z0-9_-]+',a.views)
        images=[]
        for key in ('Near','Far','Edge'):
            folders=[root/'Runs'/(a.views+key+k) for k in ('Legacy','Fixed')]
            transforms=[]
            for idx,d in enumerate(folders):
                log=(d/'Flight.log').read_text('utf-8-sig',errors='replace')
                assert re.search('XR_DONE .+failed=0',log)
                assert ('SPACE_ICE resident' in log)==bool(idx)
                assert 'SPACE_ICE fallback' not in log
                assert ('SPACE_ICE legacy' in log)==(idx==0)
                args=[v.lower() for v in (d/'Args.txt').read_text('utf-8-sig').splitlines() if v.lower().startswith(('-xr','-fps','-res')) and not v.lower().startswith('-xrtag')]
                transforms.append(args)
            assert transforms[0]==transforms[1]
            for frame in (96,166,258):
                source=[d/'Saved/XRProof'/('%s_%04d.png'%(d.name,frame)) for d in folders]
                diff=metrics(*source)
                images.append([key,frame,diff['width'],diff['height'],diff['rgb_MAE_255'],diff['pct_max_channel_gt8'],diff['full_png_sha256'],diff['cut_png_sha256']])
        save(out,'IcePixels.csv','view frame width height rgb_mae_255 changed_over8_percent source_png_sha256 baked_png_sha256'.split(),images)
        for r in images:print(*r[:6])
if __name__=='__main__':main()
