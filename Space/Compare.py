"""Compare local UE stereo captures, never turn simulator FPS into headset FPS.

Standalone in a Space worktree. No external dependencies. Each QA run must
contain a full guided flight, zero capture draws and a frame interval CSV.
"""
from pathlib import Path
import csv, re, argparse, statistics as stats, math
from collections import defaultdict
root=Path(__file__).resolve().parents[2]
def quant(x,q):
    if not x:return math.nan
    t=sorted(x);pos=(len(t)-1)*q
    return t[int(pos)]+(pos%1)*(t[math.ceil(pos)]-t[int(pos)])
def read_intervals(path):
    by=defaultdict(list)
    with open(path,encoding='utf-8-sig') as stream:
        for row in csv.DictReader(stream):
            value=float(row['dt_ms'])
            if value>0 and math.isfinite(value):
                by['All'].append(value)
                by[row['segment']].append(value)
    return by
def ms(group):
    return [len(group),sum(group)*.001,1000/stats.mean(group),stats.mean(group),quant(group,.5),quant(group,.95),quant(group,.99),max(group),sum(t>50 for t in group),sum(t>100 for t in group)]
def run(tag,*,detail=False):
    d=root/'Runs'/tag
    text=(d/'Flight.log').read_text('utf-8',errors='replace')
    if detail:
        assert re.search(r'XR_DONE.*draws=0 seen=\d+ failed=0',text),tag
    else:
        assert re.search(r'XR_DONE.*draws=0 seen=127 failed=0',text) and 'XR_FINISH level=XR_World' in text,tag
    args=(d/'Args.txt').read_text('utf-8-sig').splitlines()
    def flag(p):
        return next(a.split('=')[1] for a in args if a.startswith('-'+p+'='))
    keys=['ResX','ResY','FPS','XRStop','XRFrames','XRStress22']
    setup=tuple(map(flag,keys))
    assert '-emulatestereo' in args and 'XRShots' not in ' '.join(args)
    assert '-UseFixedTimeStep' in args and ('-XRHold22' if detail else '-XRRequireRoute') in args
    samples=defaultdict(list)
    for rec in re.findall(r'XR_SAMPLE section=(\w+) game_ms=(\S+) draw_ms=(\S+) rhi_ms=(\S+) gpu_ms=(\S+) calls=(\d+) prim=(\d+)',text):
        p=tuple(map(float,rec[1:]))
        if min(p[:4])<=0:continue
        samples['All'].append(p)
        samples[rec[0]].append(p)
    (path,)=(d/'Saved/XRFrames').glob('*.csv')
    by=read_intervals(path)
    assert len(by['All'])==int(setup[4])-1
    mem=max(map(float,re.findall('XR_RESIDENT estimateMiB=[0-9.]+ highMiB=([0-9.]+)',text)),default=0)
    rows={}
    for key,group in by.items():
        cols=list(zip(*samples[key]))
        rows[key]=ms(group)+[len(samples[key])]+[quant(x,.5) for x in cols]+[quant(cols[3],.95),quant(cols[4],.95),quant(cols[5],.95),mem]
    return setup,rows
def save(folder,name,head,values):
    with (folder/name).open('w',encoding='utf-8-sig',newline='') as f:
        w=csv.writer(f)
        w.writerow(head)
        w.writerows([[round(x,4) if isinstance(x,float) else x for x in row] for row in values])
def main():
    arg=argparse.ArgumentParser()
    arg.add_argument('base');arg.add_argument('test')
    arg.add_argument('--neo',default='E:/DVR/Delivery/0.22/Proof/Neo20-22.csv')
    arg.add_argument('--emu')
    opts=arg.parse_args()
    folder=root/'Analysis'/opts.test;folder.mkdir(exist_ok=True,parents=True)
    sa,ref=run(opts.base);sb,cur=run(opts.test)
    if sa!=sb:raise ValueError((sa,sb))
    head='intervals seconds fps mean_ms p50_ms p95_ms p99_ms max_ms over50ms over100ms'.split()
    extra='samples game50 draw50 rhi50 gpu50 calls50 tris50 gpu95 calls95 tris95 peak_active_mib'.split()
    save(folder,'PC.csv',['run','segment']+head+extra,([tag,k]+r for tag,rows in [(opts.base,ref),(opts.test,cur)] for k,r in rows.items()))
    if opts.emu:
        em=read_intervals(root/'Proof'/opts.emu/'Emulator.csv')
        save(folder,'Emulator.csv',['segment']+head,([key]+ms(group) for key,group in em.items()))
    with open(opts.neo,encoding='utf-8-sig') as f:
        actual={r[1]:(float(r[6]),float(r[8]),int(r[3])) for r in csv.reader(f) if r[0]=='0.22'}
    metrics=[]
    for k,b in cur.items():
        if k not in ref:continue
        a=ref[k]
        change=lambda i:b[i]/a[i]
        print('%-13s %5d   %5.2f>%5.2f  p95=%5.2f>%5.2f  gpu=%5.2f>%5.2f   draw=%3d>%3d   tris=%4dk>%4dk'%(k,b[0],a[3],b[3],a[5],b[5],a[14],b[14],a[15],b[15],a[16]/1000,b[16]/1000))
        z=[k,b[0],change(3),change(5),change(14),change(15),change(16)]
        # This estimate only applies at the Neo eye-buffer size. Its transfer
        # factor is net of device, software, target eye size and clock effects.
        # A 4x SoC spec cannot be substituted for measured effective throughput.
        if k in actual and k!='All' and min(a[0],b[0],actual[k][2])>=120 and int(sb[0])==2304 and int(sb[1])==1268:
            mean,tail,n=actual[k]
            relative=math.sqrt(change(3)*change(14))
            rough=mean*relative
            z.extend([n,mean,relative,rough,rough/13.888889,rough/11.111111,tail*math.sqrt(change(5)*change(17))/11.111111,rough/2,rough/2.5,rough/3])
        metrics.append(z)
    print('pair',sa,'peak_mib',ref['All'][-1],cur['All'][-1])
    save(folder,'Change.csv','segment intervals pc_cost_ratio pc_p95_ratio pc_gpu50_ratio pc_calls_ratio pc_tris_ratio neo_n neo_mean_ms relative_proxy same_device_ms need_72x need_90x p95_need90x if2x_ms if2.5x_ms if3x_ms'.split(),metrics)
if __name__=='__main__': main()
