"""Cross-check OpenXR-reported sub-images and active densities for emulator flights."""
import argparse,hashlib,json,re
from Compare import root,save
from Headroom import load,pacing
from GradeBands import inspect


def measure(tag, release):
    folder=root/'Proof'/tag
    build=json.loads((folder/'build.json').read_text('utf-8-sig'))
    assert build==release
    path=folder/'Emulator.csv'
    log=(root/'Trace'/(tag+'-em.log')).read_text('utf-8-sig',errors='replace')
    assert 'XR_FINISH level=XR_World' in log and 'steps=127' in log and 'SPACE_ICE swap' in log
    views=re.findall(r'XR_VIEWS left=(\d+)x(\d+) right=(\d+)x(\d+) array=0,1',log)
    info=re.findall(r'XR_HMD20 frame=(\d+) ideal=(\d+)x(\d+) runtime_density=([\d.]+)',log)
    assert views and info and int(info[-1][0])>=120
    width,height,rw,rh=map(int,views[-1])
    f,bw,bh,ratio=info[-1]
    assert (width,height)==(rw,rh)==(round(int(bw)*float(ratio)),round(int(bh)*float(ratio)))
    assert all(abs(float(row[3])-float(ratio))<.001 for row in info[1:])
    assert (('XR_BUFFER request=100.0' in log)==(float(ratio)==1.))
    peers=load(folder/'HostPeers.csv')
    assert peers and all(p['own_count']=='1' for p in peers)
    max_vm=max(int(r['other_vm_count']) for r in peers)
    max_ue=max(int(r['editor_count']) for r in peers)
    data=[]
    pacing('PICO-Emulator',tag,path,data,.8)
    _,bands=inspect(tag)
    digest=hashlib.sha256(path.read_bytes()).hexdigest()
    for r in data:
        assert len(r)==31 and r[1]==tag
        yield [tag,r[2],width,height,ratio,bands[1],r[3],r[5],r[8],r[9],r[10],r[26],r[19],r[15],*bands[-3:],max_vm,max_ue,digest,release['sha256']]


def main():
    p=argparse.ArgumentParser()
    p.add_argument('labels',nargs='+')
    tags=p.parse_args().labels
    assert all(t.isalnum() for t in tags) and len(set(tags))==len(tags)
    release=json.loads((root/'Delivery/release.json').read_text('utf-8-sig'))
    rows=[r for tag in tags for r in measure(tag,release)]
    assert {float(r[4]) for r in rows}=={.8,1.}
    save(root/'Analysis'/release['tag'],'EyeScale.csv',
         'run skip width height density refresh_hz intervals fps p95_ms p99_ms maximum_ms min1s_fps min5s_fps min120_fps full_pct mid_pct limited_pct peer_vms peer_editors csv_sha256 apk_sha256'.split(),rows)


if __name__=='__main__':
    main()
