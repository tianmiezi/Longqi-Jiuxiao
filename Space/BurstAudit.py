"""Stress scenario using the original headset's slowest five seconds, separately for each trace.

Freeze the observed sequence and stage, and estimate the capacity for a repeat
of that mix. Never stretch a Neo capture into a claimed Space flight.
"""
from pathlib import Path
import argparse,hashlib
from Compare import root,save
from Headroom import load,slowest

def inspect():
    p=argparse.ArgumentParser()
    p.add_argument('--tag',default='Ruby')
    p.add_argument('--source',type=Path,default=Path('E:/DVR/Delivery/0.22/Proof'))
    opt=p.parse_args()
    out=root/'Analysis'/opt.tag
    transfers=load(out/'Transfer.csv')
    reserves=load(out/'Reserve.csv')
    files=[opt.source/('Neo22-'+v+'.csv') for v in ('133307','133420','133917')]
    inputs=[];results=[]
    for name in files:
        rows=load(name)
        dt=[float(r['dt_ms']) for r in rows]
        _,_,_,rate,i,at=slowest(dt)
        n=round(rate*5)
        assert sum(dt[i:i+n])<=5000.00001 and sum(dt[i:i+n+1])>4999.99999
        stages=sorted({r['segment'] for r in rows[i:i+n+1]})
        assert len(stages)==1,(name,stages)
        stage=stages[0]
        inputs.append([name.name,hashlib.sha256(name.read_bytes()).hexdigest(),len(rows),round(sum(dt)/1000,4),stage,at,n,rate])
        for profile in sorted({v['preset'] for v in transfers}):
            v,=[r for r in transfers if r['segment']==stage and r['preset']==profile]
            ratio=float(v['proxy_mean_ms'])/float(v['neo_mean_ms'])
            for r in reserves:
                if r['preset']!=profile:continue
                reserve=float(r['reserve'])
                gain=float(r['gain_times'])
                cap=rate*gain*(1-reserve)/ratio
                results.append([name.name,stage,profile,rate,ratio,gain,reserve,cap])
    assert sum(row[2] for row in inputs)==25955
    save(out,'NeoBursts.csv','input sha256 intervals duration_s slow_section start_s frames_in_5s neo_low5s_fps'.split(),inputs)
    save(out,'BurstSensitivity.csv','source section preset observed_fps cost_ratio assumed_gain reserve repeat_mix_capacity_fps'.split(),results)
    print([(r[0],r[4],round(r[5],2),r[-1]) for r in inputs])
    print('Worst historic load mix at budget1536, diagnostic only',[(g,min(round(r[-1],1) for r in results if r[2]=='budget1536' and r[5]==g)) for g in [3.,4.]])
if __name__=='__main__':inspect()
