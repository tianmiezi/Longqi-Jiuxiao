"""Check same-process site changes in the installed Android app.

The colour check only flags a regression to the open, cyan backing geometry
seen at the grotto in S20. Do not interpret it as an image quality score.
"""
import argparse, hashlib, json, re
from PIL import Image
import numpy as np
from Compare import root,save
from Headroom import load


def hues(file):
    with Image.open(file) as im:
        assert min(im.size)>900
        a=np.asarray(im.convert('RGB').resize((240,240)),float)[12:125,65:175]
    r,g,b=a.transpose(2,0,1)
    return [float(((r>b+8)&(r>g-7)).mean()*100),float(((r<g-20)&(r<b-20)).mean()*100)]


def check(tag):
    folder=root/'Proof'/tag/'Travel'
    release=json.loads((root/'Delivery/release.json').read_text('utf-8-sig'))
    copy=json.loads((folder/'Build.json').read_text('utf-8-sig'))
    assert release['sha256'].lower()==copy['sha256'].lower()
    out=root/'Analysis'/tag
    raw=(folder/'Visits.log').read_text('utf-8-sig',errors='replace')
    assert raw.count('XR_READY level=')==1 and 'XR_BUFFER request=' not in raw
    assert set(re.findall(r'XR_VIEWS left=(\d+x\d+)',raw))=={'1536x1536'}
    visits=load(folder/'Visits.csv')
    assert len(visits)==19 and sorted([int(v['stop']) for v in visits])==list(range(19))
    fills=re.findall(r'SPACE_LANDING stop=(\d+) cell=(-?\d+),(-?\d+) ready=(\d) gallery=(\d) reef=(\d) primed=(\d) uploads=(\d+) ms=([\d.]+)',raw)
    trace={row[0]:row[1:] for row in fills}
    rows=[]
    for v in visits:
        p=folder/(v['site']+'.png')
        assert hashlib.sha256(p.read_bytes()).hexdigest().upper()==v['png_sha256'].upper()
        stop=v['stop']
        info=trace.get(stop,['']*8)
        if stop=='9':assert info[2:4]==('1','1'),info
        rows.append([v['site'],stop,v['wet'],v['reduced'],v['game_ms'],*info,v['png_sha256']])
    save(out,'Landing.csv','site stop wet reduced game_ms x y page_ready gallery reef first_upload parts priming_ms png_sha256'.split(),rows)
    masks=[]
    for label in ('S20/Cavern','S20/Travel/Waterfall',tag+'/Travel/Waterfall'):
        file=root/'Proof'/(label+'.png')
        masks.append([label,*hues(file),hashlib.sha256(file.read_bytes()).hexdigest()])
    save(out,'Grotto.csv','image warm_rock_pct cyan_pct png_sha256'.split(),masks)
    print('Old and new foreground masks',[(r[0],round(r[1],1),round(r[2],1)) for r in masks])
    print('Submitted pages',len(trace),'longest reset, ms',max(float(r[4]) for r in rows))
    assert masks[0][1]>55. and masks[1][2]>40. and masks[2][1]>50. and masks[2][2]<8.,masks


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('tag')
    tag=parser.parse_args().tag
    assert tag.isalnum()
    check(tag)
