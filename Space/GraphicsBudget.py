"""Describe the host GPU burden without inferring a mobile headset clock ratio."""
from Compare import root,save
from Headroom import load
import argparse
def local(out):
    rows=load(out/'Stereo.csv')
    pacing=load(out/'Pacing.csv')
    cap=[]
    for label,names in [('lean',('Eyes','EyesB')),('full',('HighEyes','HighEyesB')),('route',('Live',))]:
        group=[r for r in rows if r['build']=='New' and r['group'] in names]
        assert group and all(r['width']=='3072' and r['height']=='1536' for r in group)
        all_=[r for r in group if r['segment']=='All']
        assert len(all_)==len(names)
        frames=[r for r in pacing if r['device']=='PC' and r['tag'] in [out.name+'New'+k for k in names] and r['skip']=='0']
        assert len(frames)==len(names)
        for seg in sorted({r['segment'] for r in group}):
            tests=[r for r in group if r['segment']==seg]
            assert len(tests)==len(names)
            if any(int(r['samples'])<3 or int(r['intervals'])<120 for r in tests):continue
            hi=max(float(r['gpu95']) for r in tests)
            app=max(float(r['p95_ms']) for r in tests)
            assert hi>0. and app>0.
            # 90 Hz with 20 percent headroom leaves 8.89 ms. This is a
            # host-only limit. The app percentile also contains non-GPU cost.
            cap.append([label,seg,len(tests),sum(int(t['samples']) for t in tests),hi,app,.8*1000./90,
                        .8*1000./(90*hi),.8*1000./max(hi,app),
                        min(float(x['min1s_fps']) for x in frames)*.8 if seg=='All' else '',
                        min(float(x['min5s_fps']) for x in frames)*.8 if seg=='All' else ''])
        print(label,'slowest GPU P95 section',max((r[4],r[1]) for r in cap if r[0]==label and r[1]!='All'))
    save(out,'GraphicsBudget.csv','mode stage runs gpu_samples gpu_p95_slower_ms frame_p95_slower_ms budget_90hz_ms gpu_cost_limit_factor p95_capacity_fps min1s_reserved_fps min5s_reserved_fps'.split(),cap)

if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('tag')
    src=parser.parse_args().tag
    assert src.isalnum()
    local(root/'Analysis'/src)
