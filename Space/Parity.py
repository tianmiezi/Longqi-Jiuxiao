"""Recheck 1.0.4 flight parity and summarize CPU/GPU timings. Never infer headset FPS."""
from pathlib import Path
import argparse, re, json, statistics as st
from Compare import root, run, save, ms, read_intervals
groups='Reef Grove Cumulus Surf Granite A Eyes EyesB B High Live'.split()
eye_high=('HighEyes','HighEyesB')
focus=set(groups[:5])
core='intervals seconds fps mean_ms p50_ms p95_ms p99_ms max_ms over50ms over100ms'.split()
extra='samples game50 draw50 rhi50 gpu50 calls50 tris50 gpu95 calls95 tris95 peak_active_mib'.split()
def verify(tag):
    log=(root/'Runs'/tag/'Flight.log').read_text('utf-8',errors='replace')
    travel=re.findall(r'XR_TRAVEL22 t=(\S+) phase=(\S+).*? speed=(\S+) z=(\S+) x=(\S+) y=(\S+) eye_pitch=(\S+) grade=(\S+)',log)
    positions=re.findall(r'XR_ASCENT t=(\S+) x=(\S+) y=(\S+) h=(\S+)',log)
    # The redesigned reef changes seabed height even with exactly the same camera.
    origins=re.findall(r'XR_VIEW21 test=(\d+ start=X=\S+ Y=\S+ Z=\S+)',log)
    if origins:
        # Stationary Granite is now below the 3540 m cloud base. Ignore only the
        # phase name here. The timed route still requires all phase names to match.
        travel=[(t,*kinematics) for t,phase,*kinematics in travel]
        origins+=sorted(i for i in (root/'Runs'/tag/'Args.txt').read_text('utf-8-sig').splitlines() if i.startswith(('-XRLook21=','-XRSide21=','-XRAzim21=')))
    if not travel and not origins:raise ValueError('No path samples for '+tag)
    return (positions,travel,origins)
def main():
    cli=argparse.ArgumentParser()
    cli.add_argument('prefix')
    cli.add_argument('--only',default=','.join(groups))
    cli.add_argument('--emu',nargs='*',default=[])
    args=cli.parse_args()
    folder=root/'Analysis'/args.prefix;folder.mkdir(exist_ok=True,parents=True)
    rows=[];paired=[];em=[];summary={}
    for key in args.only.split(',') if args.only else []:
        if key not in groups and key not in eye_high:raise ValueError(key)
        name=args.prefix+'New'+key
        setup,cur=run(name,detail=key in focus)
        if key in focus:cur={key:cur["All"]}
        for seg,r in cur.items():rows.append([key,'New',seg,*setup,*r])
        if key=='Live':
            print('Native',setup,'mean,p95,gpu50',*(round(cur['All'][i],3) for i in (3,5,14)))
            continue
        ref=args.prefix+'Prior'+key
        conf,old=run(ref,detail=key in focus)
        loc=verify(name)
        if key in focus:old={key:old["All"]}
        def mask(t):
            f=root/'Runs'/t/'Affinity.txt'
            return int(f.read_text('ascii')) if f.exists() else 0
        if mask(name)!=mask(ref):raise ValueError('Different core pools '+key)
        if loc!=verify(ref) or conf!=setup or set(cur)!=set(old):raise ValueError('Camera, path, or timing mismatch '+key)
        if key not in focus and (len(loc[0])<230 or len(loc[1])<140):raise ValueError('Insufficient route coverage '+key)
        if key in focus and not loc[2]:raise ValueError('Missing location '+key)
        summary[key]=dict(setup=setup,process_mask=mask(name),samples=[len(i) for i in loc])
        for seg,r in old.items():
            rows.append([key,'Prior',seg,*setup,*r])
            t=cur[seg]
            if len(r)!=len(t) or r[0]!=t[0]:raise ValueError('Different segment lengths '+key+'/'+seg)
            metrics=[3,5,6,14,17,15,16,-1]
            paired.append([key,seg,r[0],*[v for i in metrics for v in (r[i],t[i],100.*(t[i]/r[i]-1) if r[i] else '')]])
            if seg=='All' or key in focus:
                print(key,seg,'mean p95 gpu50 gpu95 calls Ktris',' '.join('%.2f>%.2f'%(r[i]/d,t[i]/d) for i,d in [(3,1),(5,1),(14,1),(17,1),(15,1),(16,1000)]))
    for name in args.emu:
        src=root/'Proof'/name
        app=json.loads((src/'build.json').read_text('utf-8-sig'))
        log=(root/'Trace'/(name+'-em.log')).read_text('utf-8',errors='replace')
        if 'steps=127' not in log or 'Initialized OpenXR on Pico XRRuntime' not in log:raise ValueError(name)
        res=re.search(r'XR_VIEWS left=(\d+x\d+) right=(\d+x\d+)',log).groups()
        for k,v in read_intervals(src/'Emulator.csv').items():
            r=ms(v);em.append([name,app['version'],app['sha256'],*res,k,*r])
            if k=='All':print(name,app['version'],res,k,*[round(a,2) for a in r])
    if rows:
        save(folder,'Stereo.csv','group build segment width height hz start frames grade'.split()+core+extra,rows)
        save(folder,'Paired.csv',['group','segment','n']+[k+'_'+s for k in 'mean p95 p99 gpu50 gpu95 calls50 tris50 peak'.split() for s in ('prior','new','pct')],paired)
        (folder/'Route.json').write_text(json.dumps(summary,indent=2),'utf-8')
    if em:save(folder,'Android.csv','run version sha256 left right segment'.split()+core,em)
if __name__=='__main__':main()
