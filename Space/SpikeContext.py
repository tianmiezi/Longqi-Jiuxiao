"""Correlate large frame intervals with other log events. Do not assign cause."""
import argparse,hashlib,json,re
from Compare import root,save
from Headroom import load

frames=re.compile(r'XR_NEO_FLIGHT n=(\d+) segment=(\w+) t=([\d.]+) app_fps=([\d.]+) max_ms=([\d.]+) calls=(\d+) triangles=(\d+) free_mib=(-?\d+)')
budget=re.compile(r'XR_POOL(?:29)? frame=\d+ .*?(?:excess_bytes|over)=(\d+)\b')
audio=re.compile('Audio Buffer Underrun',re.I)
def sample(name,scene,path):
    buf=path.read_bytes()
    stamp=hashlib.sha256(buf).hexdigest()
    values=buf.decode('utf-8-sig',errors='replace')
    assert 'XR_READY' in values and 'VULKAN_ES3_1_ANDROID' in values,path
    rows=[]
    prev=None
    # Reaching orbit resets the diagnostic counter. Only use the
    # original trip, bounded by the same finish event as Emulator.csv.
    if scene=='Tour':
        assert 'XR_FINISH' in values,path
        values=values.split('XR_FINISH',1)[0]
    for point in frames.finditer(values):
        n,phase,t,fps,ms,calls,tris,free=point.groups()
        if prev is not None:
            assert int(n)==int(prev[1])+120
            between=values[prev.end():point.start()]
            pool=list(map(int,budget.findall(between)))
            rows.append([name,scene,int(n),phase,t,fps,float(ms),int(prev[8]),int(free),int(free)-int(prev[8]),
                         int(calls),int(tris),len(audio.findall(between)),len(pool),max(pool) if pool else '',stamp])
        prev=point
    assert rows,path
    return rows

def scan(tag):
    dest=root/'Analysis'/tag
    release=json.loads((root/'Delivery/release.json').read_text('utf-8-sig'))
    assert release['tag']==tag
    sites=load(dest/'ResolutionSites.csv')
    assert len(sites)==27
    results=[]
    for d in sites:
        assert d['apk_sha256'].lower()==release['sha256'].lower()
        path=root/'Proof'/d['run']/'FreeFlight'/(d['site']+'.log')
        # Match the seven windows in ResolutionSites, regardless of
        # extra frames during APK shutdown.
        obs=[r for r in sample(d['run'],d['site'],path) if r[2]<=960]
        assert len(obs)==7 and obs[0][-1]==d['log_sha256'].lower()
        assert abs(max(o[6] for o in obs)-float(d['max_ms']))<.02
        results.extend(obs)
    for suffix in ['','Warm','Soak','Control','Native','NativeRepeat','Panel']:
        run=tag+suffix
        package=json.loads((root/'Proof'/run/'build.json').read_text('utf-8-sig'))
        assert package['sha256'].lower()==release['sha256'].lower()
        rows=sample(run,'Tour',root/'Trace'/(run+'-em.log'))
        intervals=load(root/'Proof'/run/'Emulator.csv')
        assert len(rows)>=60 and 0<=len(intervals)-rows[-1][2]<120,(run,len(rows),len(intervals))
        for r in rows:
            observed=max(float(item['dt_ms']) for item in intervals[r[2]-120:r[2]])
            assert abs(observed-r[6])<.02,(run,r[2],observed,r[6])
        results.extend(rows)
    assert max(r[14] for r in results if r[13])==0
    save(dest,'SpikeContext.csv',
         'run scene end_frame segment end_time_s fps120 max_ms free_before_mib free_after_mib change_mib calls triangles audio_notices pool_samples over_bytes log_sha256'.split(),results)
    bad=[r for r in results if r[6]>100]
    print(len(results),'complete 120-frame windows excluding the initial one;',len(bad),'over 100 ms')
    print('all notices',sum(r[12]!=0 for r in results),'free increase >=300 MiB',sum(r[9]>=300 for r in results))
    for r in bad:print(r[:10],r[12:15])


if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('tag')
    tag=p.parse_args().tag
    assert tag.isalnum()
    scan(tag)
