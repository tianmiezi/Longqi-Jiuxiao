"""Locate the worst interval in the first second of the cloud segment.
Only phase entry altitude and time are sampled directly. The estimated
height uses a time-local linear fit, not a per-frame position reading.
"""
import argparse,csv,re
from Compare import root,save
def trace(tag):
    assert re.fullmatch(r'[A-Za-z0-9_-]+',tag)
    text=(root/'Trace'/(tag+'-em.log')).read_text('utf-8-sig',errors='ignore')
    t,h=map(float,re.search(r'XR_PHASE Cloud t=([\d.]+) x=[\d.-]+ h=([\d.]+)',text).groups())
    tp,hp=next((float(u),float(z)) for u,z in re.findall(r'XR_TRAVEL22 t=([\d.]+) phase=Cloud .*? z=([\d.]+)',text) if float(u)>t+.5)
    assert 0<tp-t<3.
    with (root/'Proof'/tag/'Emulator.csv').open(encoding='utf-8-sig') as stream:
        samples=list(csv.DictReader(stream))
    start=next(i for i,v in enumerate(samples) if v['segment']=='Cloud')
    best=0.;elapsed=0.;at=0.;end=start
    for i in range(start,len(samples)):
        v=samples[i]
        if elapsed>=1000. or v['segment']!='Cloud':break
        dur=float(v['dt_ms'])
        if dur>best:
            best,at,end=dur,elapsed,i
        elapsed+=dur
    assert elapsed>=1000.
    return [tag,start+1,t,h,end+1,end-start,at,best,round(h+at*.001*(hp-h)/(tp-t))]
if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('runs',nargs='+')
    args=p.parse_args()
    rows=[trace(k) for k in args.runs]
    out=root/'Analysis'/args.runs[0]
    out.mkdir(exist_ok=True,parents=True)
    save(out,'CloudEntry.csv','tag first_frame gate_s gate_m worst_frame offset_frames delay_ms interval_ms estimated_alt_m'.split(),rows)
    for r in rows:print(*r)
