"""Compare the five original Windows reference pairs against a candidate Space APK.
Run from the Space source tree. Uses UnrealPak and the project's IoStore extractor.
"""
import argparse, csv, hashlib, json, sys, tempfile
from pathlib import Path
here=Path(__file__).resolve().parent
branch=here.parents[1]
sys.path.insert(0, str(branch/'Space'))
from PackageMips import extract, first_mip
from Report import sha


def read(path):
    with path.open(encoding='utf-8-sig', newline='') as f:
        return {x['texture']:x for x in csv.DictReader(f)}


def main():
    p=argparse.ArgumentParser()
    p.add_argument('apk', type=Path)
    p.add_argument('--temp', type=Path, required=True)
    p.add_argument('--report', type=Path, required=True)
    p.add_argument('--unrealpak', type=Path, required=True)
    a=p.parse_args()
    if not __debug__:
        p.error('Do not use -O because binary readers include assertions')
    if a.report.exists():
        p.error('report already exists')
    pair=read(here.parent/'evidence/WindowsPair-S21.csv')
    mips=read(here.parent/'evidence/PackageMips-S21.csv')
    stamp=sha(a.apk).lower()
    rows=[]
    a.temp.mkdir(parents=True,exist_ok=True)
    (branch.parent/'Trace').mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(dir=a.temp,prefix='TopMip-') as temp:
        tmp=Path(temp)
        dest=extract(a.apk,tmp,a.unrealpak,tmp,'Pair'+stamp[:10])
        for key,b in pair.items():
            paths=[x for x in dest.rglob(key+'.uexp') if x.parent.name=='World']
            if len(paths)!=1:raise ValueError('Missing or ambiguous '+key)
            w,h,fmt,size,digest=first_mip(paths[0])
            ref=mips[key]
            matched=(ref['apk_sha256'].lower()==b['apk_sha256'].lower()
                     and (int(b['width']),int(b['height']),b['android_format'])==(w,h,fmt)
                     and ref['mip0_sha256'].lower()==digest.lower()
                     and int(ref['mip0_bytes'])==size)
            rows.append(dict(texture=key,width=w,height=h,android_format=fmt,bytes=size,
                             sha256=digest.lower(),same_android_bytes=matched,
                             reference_ssim8=float(b['SSIM8']) if matched else None))
    data=dict(apk_sha256=stamp,textures=rows)
    with a.report.open('x',encoding='utf8') as f:
        json.dump(data,f,indent=2)
        f.write('\n')
    print('Identical Android bitstreams:',sum(row['same_android_bytes'] for row in rows),'/',len(rows))
    if len(rows)!=5 or not all(row['same_android_bytes'] for row in rows):
        raise SystemExit('Reference score cannot be transferred to changed textures')


if __name__=='__main__':
    main()
