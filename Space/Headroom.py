"""Frame pacing and conditional budgets. Never infer a device floor from PC FPS."""
from pathlib import Path
import argparse, csv, math, statistics as stats, json, hashlib
from Compare import root,save,ms

def load(path):
    with path.open(encoding='utf-8-sig',newline='') as f:return list(csv.DictReader(f))

def slowest(seq,n=120,span=5000):
    # seq is one chronological run. Never pool two flights or join two segments.
    acc=[0.]
    for x in seq:
        assert math.isfinite(x) and x>0
        acc.append(acc[-1]+x)
    if n>len(seq) or acc[-1]<span:raise ValueError('short capture')
    start=max(range(len(seq)-n+1),key=lambda i:acc[i+n]-acc[i])
    # Each 5s window can start immediately at a frame boundary. Count
    # completions in (start,start+span]. Do not shorten the last window.
    p=j=0;best=len(seq)+1
    for i,x in enumerate(acc):
        if x+span>acc[-1]:break
        while j<len(seq) and acc[j+1]<=x+span:j+=1
        if j-i<best:best=j-i;p=i
    return (n*1000/(acc[start+n]-acc[start]), start,acc[start]/1000,
            best*1000/span,p,acc[p]/1000)
def pacing(device,tag,file,out,usable):
    rows=load(file)
    for skip in (0,120):
        xx=[float(r['dt_ms']) for r in rows[skip:]]
        metrics=ms(xx)
        v,i,t,v5,j,t5=slowest(xx)
        t0=sum(float(r['dt_ms']) for r in rows[:skip])/1000
        ix=xx.index(max(xx))+skip
        extra=[ix+1,rows[ix]['segment'],v,skip+i+1,t+t0,rows[skip+i]['segment'],
               v5,skip+j+1,t5+t0,rows[skip+j]['segment']]
        # Only amortized throughput gets the illustrative reserve. Pacing
        # in a vsynced emulator includes blocked time and MUST NOT be scaled.
        extra+=([1000*usable/metrics[5],usable*v,usable*v5] if device=='PC' else ['']*3)
        _,_,_,v1,k,t1=slowest(xx,span=1000)
        extra.extend([v1,skip+k+1,t1+t0,rows[skip+k]['segment'],v1*usable if device=='PC' else ''])
        out.append([device,tag,skip,*metrics,*extra])
        if skip==0:print(tag,'fps=%0.2f p95=%0.2f max=%0.2f low120=%0.2f low5s=%0.1f'%(metrics[2],metrics[5],metrics[7],v,v5))

def anchor(path,records,usable,out,reference):
    # Do not use PC absolute FPS as the target. Anchor to measured Android
    # 0.22 on Neo, then apply only relative changes in the matched UE runs.
    # Two medians from crossed ordering, one scale per phase.
    stages=load(path)
    neo={r[1]:(int(r[3]),float(r[6]),float(r[8])) for r in csv.reader(
        reference.read_text('utf-8-sig').splitlines()) if r[0]=='0.22'}
    assert len(stages)>=9 and len({s['segment'] for s in stages})==len(stages)
    runs=[];envelope=[]
    for preset,groups,width,quality in [('matchNeo',('A','B'),2304,2),
        ('budget1536',('Eyes','EyesB'),3072,2),('detail1536',('HighEyes','HighEyesB'),3072,0)]:
        if not any(r['group'] in groups for r in records):continue
        candidates=[]
        for s in stages:
            phase=s['segment']
            count,mean,tail=neo[phase]
            assert count>=120 and int(s['neo_samples'])==count and abs(float(s['neo_mean_ms'])-mean)<.001 and abs(float(s['neo_p95_ms'])-tail)<.001
            def select(build,names,w,q):
                rr=[r for r in records if r['build']==build and r['group'] in names and r['segment']==phase]
                assert len(rr)==2 and len({r['group'] for r in rr})==2 and all(int(r['width'])==w and int(r['height'])==(1536 if w==3072 else 1268) and int(r['grade'])==q and int(r['intervals'])>=120 and int(r['samples'])>=3 for r in rr),(build,names,phase,rr)
                return rr
            prior=select('Prior',('A','B'),2304,2)
            now=select('New',groups,width,quality)
            def ratio(a,b,keys):
                def med(seq,f):return stats.median(float(r[f]) for r in seq)
                return math.sqrt(math.prod(med(b,k)/med(a,k) for k in keys))
            m=['mean_ms','gpu50'];t=['p95_ms','gpu95']
            scale=ratio(prior,now,m);ts=ratio(prior,now,t)
            cost=scale*float(s['proxy_ms'])
            p95=max(cost,ts*float(s['p95_need90x'])/.09)
            pair=[ratio([a],[b],m) for a in prior for b in now]
            low=min(pair)*float(s['pair_low_ms']);high=max(pair)*float(s['pair_high_ms'])
            candidates.append((phase,cost,p95,low,high))
            runs.append([preset,phase,count,mean,tail,scale,ts,cost,p95,low,high,cost*.090/usable,p95*.090/usable])
        worst=lambda idx:max(candidates,key=lambda p:p[idx])
        key,c=worst(1)[:2]
        slow,_,v=worst(2)[:3]
        for factor in (2.,2.5,3.,3.5,4.,4.5,5.,6.):
            pace=1000*usable*factor
            envelope.append([preset,factor,1-usable,key,pace/c,slow,pace/v,pace/worst(4)[4],pace/worst(3)[3],c*.09/usable,v*.09/usable])
        print(preset,'90Hz required mean %.2fx %s p95 %.2fx %s'%(c*.09/usable,key,v*.09/usable,slow))
    save(out,'Transfer.csv','preset segment neo_samples neo_mean_ms neo_p95_ms scale_mean scale_p95 proxy_mean_ms proxy_p95_ms pair_low_ms pair_high_ms mean_need90x p95_need90x'.split(),runs)
    save(out,'Reserve.csv','preset gain_times reserve mean_heaviest slowest_phase_mean_capacity_fps p95_heaviest p95_capacity_fps cross_pair_low_fps cross_pair_high_fps mean_need90x p95_need90x'.split(),envelope)

def main():
    p=argparse.ArgumentParser()
    p.add_argument('--pc',default='Ruby')
    p.add_argument('--runs',default='S21,S21Warm')
    p.add_argument('--out',default='')
    p.add_argument('--reserve',type=float,default=.20)
    p.add_argument('--scenarios',type=Path,default=root/'Builds/Milestones/104-Original/性能数据/Scenarios.csv')
    p.add_argument('--measurements',type=Path,default=Path('E:/DVR/Delivery/0.22/Proof/Neo20-22.csv'))
    p.add_argument('--preview',action='store_true',help='allow partial studies in Analysis only')
    a=p.parse_args()
    assert 0<=a.reserve<.75
    usable=1-a.reserve
    out=root/'Analysis'/(a.out or a.pc)
    out.mkdir(exist_ok=True,parents=True)
    vals=[];sources=[]
    for tag in a.runs.split(','):
        d=root/'Proof'/tag
        csvpath=d/'Emulator.csv'
        pacing('PICO-Emulator',tag,csvpath,vals,usable)
        sources+=[csvpath,d/'build.json',root/'Trace'/(tag+'-em.log')]
    ster=root/'Analysis'/a.pc/'Stereo.csv'
    if ster.is_file():
        rs=load(ster)
        groups=set(r['group'] for r in rs)
        if not a.preview:assert set('A Eyes EyesB B HighEyes HighEyesB Live'.split())<=groups
        for key in ('A','B','Eyes','EyesB','HighEyes','HighEyesB','Live'):
            if key not in groups:continue
            for label in (['New'] if key=='Live' else ['Prior','New']):
                tag=a.pc+label+key
                dr=root/'Runs'/tag
                path,=(dr/'Saved/XRFrames').glob('*.csv')
                ov=dr/'Overlap.csv'
                if not a.preview:assert not load(ov), 'Peer during '+tag
                pacing('PC',tag,path,vals,usable)
                r,=[v for v in rs if v['group']==key and v['build']==label and v['segment']=='All']
                assert abs(float(r['fps'])-vals[-2][5])<.001 and int(r['intervals'])==vals[-2][3]
                sources+=[path,dr/'Args.txt']
        if 'A' in groups and 'B' in groups:
            anchor(a.scenarios,rs,usable,out,a.measurements)
            sources+=[ster,a.scenarios,a.measurements]
    else:assert a.preview
    save(out,'Pacing.csv','device tag skip intervals seconds fps mean_ms p50_ms p95_ms p99_ms max_ms over50ms over100ms max_at_frame max_at_stage min120_fps min120_from_frame min120_start_s min120_start_stage min5s_fps min5s_from_frame min5s_start_s min5s_start_stage pc_reserved_p95_capacity pc_reserved_120_capacity pc_reserved_5s_capacity min1s_fps min1s_from_frame min1s_start_s min1s_start_stage pc_reserved_1s_capacity'.split(),vals)
    save(out,'PacingSources.csv',['input','sha256'],([str(x.relative_to(root)) if x.is_relative_to(root) else str(x),hashlib.sha256(x.read_bytes()).hexdigest()] for x in sources))
if __name__=='__main__': main()
