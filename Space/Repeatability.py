"""Keep the different emulator sessions separate when presenting site timings."""
from pathlib import Path
from Headroom import load
from Compare import root,save
import re, argparse, json, statistics, hashlib


def probe(release):
    rows=[]
    tag=release['tag']
    for suffix,width in [('',1536),('Native',1920),('Control',1536),('Fresh',1536),('FreshNative',1920),('Return',1536)]:
        trace=tag+suffix
        src=root/'Proof'/trace/'FreeFlight'
        metrics=root/'Analysis'/trace
        assert json.loads((src/'build.json').read_text('utf-8-sig'))==release
        results=load(metrics/'FreeSummary.csv')
        blocks=load(metrics/'FreeWindows.csv')
        for name in ('Manta','Pod','Turtle','Whale','Lake'):
            if suffix=='Return' and name not in ('Manta','Pod'):continue
            a,=[r for r in results if r['site']==name]
            win=[r for r in blocks if r['site']==name]
            assert len(win)==8 and [int(q['to_frame']) for q in win]==list(range(120,961,120))
            fps=840/sum(120/float(q['app_fps']) for q in win[1:])
            assert abs(float(a['subsequent_fps'])-fps)<.006
            peers=load(src/(name+'-host.csv'))
            assert peers and all(r['own_count']=='1' for r in peers)
            overlap=max(int(r['editor_count'])+int(r['other_vm_count']) for r in peers)
            p=src/(name+'.log')
            t=p.read_text('utf-8-sig',errors='replace')
            assert 'XR_DEPART stop='+a['stop']+' ' in t
            assert set(re.findall(r'XR_VIEWS left=(\d+x\d+) right=(\d+x\d+)',t))=={(f'{width}x{width}',)*2}
            samples=[float(z) for z in re.findall(r'XR_HMD20 frame=\d+ ideal=1920x1920 runtime_density=([\d.]+)',t)]
            assert samples and all(abs(v-width/1920)<.001 for v in samples)
            grade=re.findall(r'XR_BUDGET22 t=.+? grade=(\d)',t)
            rows.append([trace,name,width,a['first120_fps'],a['subsequent_fps'],a['slowest_window_fps'],a['subsequent_max_ms'],
                         round(statistics.median(int(w['last_calls']) for w in win[1:])),
                         round(statistics.median(int(w['last_tris']) for w in win[1:])),grade[-1] if grade else '',overlap,
                         hashlib.sha256(p.read_bytes()).hexdigest(),release['sha256']])
    assert len(rows)==27
    save(root/'Analysis'/tag,'ResolutionSites.csv','run site eye_px first120_fps subsequent_fps min120_fps max_ms median_calls median_prims final_grade other_processes log_sha256 apk_sha256'.split(),rows)
    for site in ('Manta','Pod','Turtle','Whale','Lake'):
        print(site, ' '.join(r[4] for r in rows if r[1]==site))


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('tag')
    a=parser.parse_args()
    b=json.loads((root/'Delivery/release.json').read_text('utf-8-sig'))
    assert a.tag==b['tag'] and a.tag.isalnum()
    probe(b)
