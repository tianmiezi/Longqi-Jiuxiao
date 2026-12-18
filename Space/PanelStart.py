"""Compare true direct launch with one launch through the paused welcome panel."""
from pathlib import Path
from Headroom import pacing,load
from Compare import root,save
import argparse, re, hashlib,json
from datetime import datetime


def event(log,key):
    t,=re.findall(r'^\[([\d.:-]+)\].+?'+key,log,re.M)
    return datetime.strptime(t,'%Y.%m.%d-%H.%M.%S:%f')


def inspect(tag,build):
    folder=root/'Proof'/tag
    log=(root/'Trace'/(tag+'-em.log')).read_text('utf8',errors='replace')
    copy=json.loads((folder/'build.json').read_text('utf-8-sig'))
    assert copy==build and len(re.findall('XR_READY level=',log))==1
    assert 'XR_FINISH level=XR_World' in log and 'steps=127' in log
    assert set(re.findall(r'XR_VIEWS left=(\d+x\d+)',log))=={'1536x1536'}
    assert 'XR_TARGET native_hz=60 budget_hz=60' in log and 'SPACE_ICE swap' in log
    peers=load(folder/'HostPeers.csv')
    assert peers and all(x['own_count']=='1' for x in peers)
    overlap=max(int(r['other_vm_count'])+int(r['editor_count']) for r in peers)
    dwell=0.
    if tag.endswith('Panel'):
        hold=event(log,r'XR_HOLD requested=1 world=1')
        start=event(log,r'XR_CHOICE page=0 index=0 ')
        unpause=event(log,r'XR_HOLD requested=0 world=0')
        assert unpause>=start>hold
        dwell=(start-hold).total_seconds()
    else:
        assert 'XR_CHOICE ' not in log and 'XR_HOLD requested=1' not in log
    filename=folder/'Emulator.csv'
    intervals=load(filename)
    assert len(intervals)>8000 and intervals[0]['segment']=='Launch'
    early=[float(x['dt_ms']) for x in intervals[:120]]
    rows=[]
    pacing('PICO-Emulator',tag,filename,rows,.8)
    full,warm=rows
    assert len(full)==31 and full[2]==0 and warm[2]==120
    return [tag,dwell,120000./sum(early),max(early),early.index(max(early))+1,full[5],full[26],full[19],warm[5],
            warm[26],warm[19],warm[10],overlap,hashlib.sha256(filename.read_bytes()).hexdigest(),build['sha256']]


if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('tag')
    t=ap.parse_args().tag
    assert t.isalnum()
    b=json.loads((root/'Delivery/release.json').read_text('utf-8-sig'))
    assert t==b['tag']
    results=[inspect(t+x,b) for x in ('','Warm','Soak','Panel')]
    save(root/'Analysis'/t,'PanelStart.csv','run menu_s first120_fps first120_max_ms worst_index all_fps all_min1_fps all_min5_fps after_fps after_min1_fps after_min5_fps after_max_ms peers interval_sha256 apk_sha256'.split(),results)
    print('Worst interval in first 120, ms',[(r[0],round(r[3],2)) for r in results])
