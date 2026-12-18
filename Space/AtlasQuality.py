"""Measure the mobile atlases against their own source, independently from PC fidelity."""
from pathlib import Path
import argparse,csv,hashlib,re,sys
import numpy as np
from PIL import Image
from TextureAudit import W,Codec,measure,unpack

def rows(path):
    with path.open(encoding='utf-8-sig',newline='') as fp:
        return list(csv.DictReader(fp))

def export(path,records):
    with path.open('w',encoding='utf-8-sig',newline='') as fp:
        w=csv.DictWriter(fp,fieldnames=list(records[0]))
        w.writeheader()
        w.writerows(records)

def family(name):
    key=name[2:]
    for group,keys in {
       'cloud':'Vapour25 WeatherEdge25 Froth25 Mantle Daylight',
       'water':'Tide WindSea Combers SeaSounding CoralLight SpaceShelf Passage Littoral Sounding21',
       'forest':'Arbour17 Bough17 Tufts Blossom Stand23 Periderm17',
       'sky':'Infinity Cyclone Monsoon Biosphere17 Transmission22 Incident22 Weather Vault25 Lunar27',
       'interaction':'Lacquer27 Cabin27 Livery26 Scute19 Pelt28'
    }.items():
        if key in keys.split():return group
    return 'land'

def audit():
    p=argparse.ArgumentParser()
    p.add_argument('tag')
    p.add_argument('--dll',type=Path,default=Path('E:/DVR/UE57/Engine/Binaries/Win64/astcenc_thunk_win64_5.0.1.dll'))
    p.add_argument('--cook',type=Path,default=W/'Branch/Saved/Cooked/Android_ASTC/WildCape/Content')
    p.add_argument('--allow-old',action='store_true')
    p.add_argument('--only',default='')
    a=p.parse_args()
    assert re.fullmatch('[A-Za-z0-9_-]+',a.tag)
    out=W/'Analysis'/a.tag
    live=rows(out/'RuntimeTextures.csv')
    refs={r['texture'] for r in rows(out/'TextureAudit.csv')}
    assert len(live)==len({r['asset'] for r in live})
    codec=Codec(a.dll)
    report=[];details=[]
    for entry in live:
        name=entry['asset'].split('.')[-1]
        if name in refs or (a.only and name not in a.only.split(',')):continue
        active=int(entry['mips'])==int(entry['resident']) and int(entry['bias'])==0
        if a.allow_old and (not active or entry['format']=='ASTC_6x6'):continue
        assert active,entry
        rel=Path(entry['asset'].split('.')[0].removeprefix('/Game/'))
        assert len(rel.parts)==2 and rel.parts[0] in ('XRKit','XRFlight')
        path=(W/'Branch/Content'/rel).with_suffix('.uasset')
        with path.open('rb') as fp:header=fp.read(32000)
        md5=re.search(rb'"FileMD5"\s*:\s*"([a-f0-9A-F]{32})"',header).group(1).decode().lower()
        src=Path(re.search(rb'"RelativeFilename"\s*:\s*"([^"]+)"',header).group(1).decode())
        # The Neo wildlife texture records the shared index relative to the
        # original project. Rebase only that known source and verify its MD5.
        if name=='T_Pelt28' and src.as_posix()=='../../../../Index/Neo12/T_Pelt28.tga':
            src=Path('E:/DVR/Index/Neo12/T_Pelt28.tga')
        assert src.suffix.lower()=='.tga' and src.stem==name and src.is_absolute()
        assert src.is_relative_to(W/'Cache/Survey') or src.is_relative_to(Path('E:/DVR/Index'))
        assert md5==hashlib.md5(src.read_bytes()).hexdigest(),name
        b,fmt,n,sha=unpack((a.cook/rel).with_suffix('.uexp'),codec)
        with Image.open(src) as im:
            channels=len(im.getbands())
            x=np.asarray(im.convert('RGBA'))
        assert x.shape==b.shape and b.shape[:2]==(int(entry['height']),int(entry['width'])),entry
        assert fmt=='PF_'+entry['format']
        scored=[]
        for c,r in enumerate(measure(x,b)[:channels]):
            # Constant mask channels would bias the average up.
            varying=int(x[...,c].min()!=x[...,c].max())
            details.append(dict(atlas=name,variable=varying,**r))
            if varying:scored.append(r)
        assert scored
        item=dict(atlas=name,group=family(name),width=b.shape[1],height=b.shape[0],format=fmt,
                  variable_channels=len(scored),SSIM8=round(np.mean([q['SSIM8'] for q in scored]),6),
                  MAE=round(np.mean([q['MAE'] for q in scored]),4),
                  source_md5=md5,android_mip0_sha256=sha)
        report.append(item)
        print(name,item['group'],item['SSIM8'],item['MAE'],flush=True)
    if not (a.only or a.allow_old):
        assert len(report)==len(live)-len(refs)
        assert {'T_Vapour25','T_Arbour17','T_Weather','T_SpaceShelf','T_CoralLight','T_Cabin27'}<={r['atlas'] for r in report}
    prefix='Test' if a.allow_old or a.only else ''
    export(out/(prefix+'AtlasQuality.csv'),report)
    export(out/(prefix+'AtlasChannels.csv'),details)
    for group in sorted({r['group'] for r in report}):
        v=[r['SSIM8'] for r in report if r['group']==group]
        print(group,len(v),round(np.mean(v),5),min(v))
if __name__=='__main__':audit()
