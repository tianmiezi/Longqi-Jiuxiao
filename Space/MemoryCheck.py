"""Collect the streaming manager's over-budget counter, including non-streamed RHI sizes."""
import csv,re,json,argparse
from pathlib import Path
import numpy as np
from PIL import Image
from Compare import root,save
def main():
    p=argparse.ArgumentParser()
    p.add_argument('--tag',default='S21')
    p.add_argument('--plate-only',action='store_true')
    p.add_argument('--more',default='',help='additional uncaptured tour timing tag')
    a=p.parse_args()
    assert re.fullmatch('[A-Za-z0-9_-]+',a.tag)
    src=root/'Proof'/a.tag
    out=root/'Analysis'/a.tag
    build=json.loads((src/'build.json').read_text('utf-8-sig'))
    pairs=json.loads((src/'Plates/Complete.json').read_text('utf-8-sig'))
    assert build['sha256']==pairs['apk_sha256']
    tests=[('twin',src/'Plates/Plates.log')]
    if not a.plate_only:
        tests.extend((tag,root/'Trace'/(tag+'-em.log')) for tag in (a.tag,a.tag+'Warm'))
        if a.more:
            assert re.fullmatch('[A-Za-z0-9_-]+',a.more)
            theap=json.loads((root/'Proof'/a.more/'build.json').read_text('utf-8-sig'))
            assert build==theap
            tests.append((a.more,root/'Trace'/(a.more+'-em.log')))
        trials=sorted((src/'FreeFlight').glob('*.log'))
        assert len(trials)==18
        tests.extend((d.stem,d) for d in trials)
    rows=[]
    for case,f in tests:
        log=f.read_text('utf-8-sig',errors='ignore')
        assert 'Texture pool is 1280 MB' in log and 'XR_READY' in log and 'VULKAN_ES3_1_ANDROID' in log,f
        entries=re.findall(r'XR_POOL frame=(\d+) limit_bytes=(\d+) needed_bytes=(\d+) excess_bytes=(\d+) stream_kib=(\d+) fixed_kib=(\d+)',log)
        assert len(entries)>=(25 if case=='twin' else 4), (f,len(entries))
        for entry in entries:
            n,limit,need,over,stream,fixed=map(int,entry)
            assert limit==(1280<<20),(case,n,limit)
            rows.append((case,n,limit,need,over,stream,fixed,round((stream+fixed)/1024,3)))
    save(out,'TextureBudget.csv','test frame limit_bytes streaming_required_bytes excess_bytes streaming_kib nonstreaming_kib rhi_textures_mib'.split(),rows)
    print('samples',len(rows),'maximum excess bytes',max(r[4] for r in rows),'maximum RHI texture MiB',max(r[-1] for r in rows))
    images=sorted((src/'Plates').glob('*.png'))
    assert len(images)==22
    if not a.plate_only:
        images.extend(sorted(src.glob('*.png')))
        jumps=sorted((src/'Travel').glob('*.png'))
        assert len(jumps)==19
        images.extend(jumps)
    pixels=[]
    for file in images:
        with Image.open(file) as im:
            im.load()
            r,g,b=np.asarray(im,dtype=np.float32)[:68,int(im.width*.155):int(im.width*.67),:3].transpose(2,0,1)
            # The top edge is partly clipped by the VR mirror.
            red=(r>93)&(g<.56*r)&(b<.57*r)
            count=int(red[::2,::2].sum())
            pixels.append((str(file.relative_to(src)),count,int(red.sum())))
    save(out,'FrameWarnings.csv','shot red_samples red_pixels'.split(),pixels)
    print('top edge',len(images),'frames, highest red count',max(q[1] for q in pixels))
    bad=[r for r in rows if r[4]>0]
    if bad or max(q[1] for q in pixels)>16:
        raise RuntimeError((bad[:2],sorted(pixels,key=lambda t:-t[1])[:3]))
if __name__=='__main__':main()
