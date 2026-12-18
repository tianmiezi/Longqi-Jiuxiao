"""Verify local Neo source inputs and Space's own generated assets, without changing either project."""
from pathlib import Path
import re,hashlib,csv,argparse,json
import numpy as np
from PIL import Image
from Compare import root,save

branch=root/'Branch'
def text_at(p):return p.read_text('utf-8-sig').replace('Basic26','HornInput26')
def digest(p):
    h=hashlib.sha256()
    with p.open('rb') as f:
        for block in iter(lambda:f.read(1024*1024),b''):h.update(block)
    return h.hexdigest()
def imported(asset,raw):
    with asset.open('rb') as fh:meta=fh.read(25000)
    sig=re.search(rb'"FileMD5"\s*:\s*"([a-f0-9A-F]{32})"',meta).group(1).decode().lower()
    assert hashlib.md5(raw.read_bytes()).hexdigest()==sig,asset
def verify():
    p=argparse.ArgumentParser()
    p.add_argument('tag')
    p.add_argument('--source',type=Path,default=Path('E:/DVR/P'))
    p.add_argument('--inputs',type=Path,default=Path('E:/DVR/Tools/ShadersR25'))
    p.add_argument('--art',type=Path,default=Path('D:/Longqi-XR27/Work'))
    p.add_argument('--runtime',action='store_true')
    a=p.parse_args()
    out=root/'Analysis'/a.tag
    out.mkdir(exist_ok=True,parents=True)
    current={}
    if a.runtime:
        with (out/'RuntimeTextures.csv').open(encoding='utf-8-sig') as stream:
            current={s['asset'].split('.')[-1]:s for s in csv.DictReader(stream)}
        assert len(current)>35
    rows=[]
    def audit(area,name,source,target,kind):
        f=digest(source);g=digest(target)
        if kind=='binary':assert f==g,name
        elif kind=='normalized':assert text_at(source)==text_at(target),name
        else:assert kind in ('ported','menu')
        rr=current.get(target.stem,{})
        if a.runtime and kind in ('binary','menu') and target.stem.startswith('T_'):
            assert rr and rr['mips']==rr['resident'] and rr['bias']=='0',name
        rows.append([area,name,kind,f,g,rr.get('width',''),rr.get('height',''),rr.get('format',''),rr.get('resident','')])
    for category,items in {
        'cloud_volume':'Vapour25 Froth25 WeatherEdge25 Daylight',
        'sky_planet':'Vault25 Mantle Cyclone Monsoon Biosphere17 Lunar27',
        'rock_coast':'Ranges23 Rim27 Shingle27',
        'forest':'Arbour17 Bough17 Stand23',
        'wildlife':'Pelt28',
        'water':'Tide'}.items():
        for key in items.split():
            name='T_'+key+'.uasset'
            rel=Path('Content/XRFlight')/name
            audit(category,name,a.source/rel,branch/rel,'binary')
    rel=Path('Content/XRAtlas/Island.bin')
    audit('shape',rel.name,a.source/rel,branch/rel,'binary')
    actions=sorted((a.source/'Content/XRKit').glob('IA_*.uasset'))
    assert len(actions)==12
    context=Path('Content/XRKit/IMC_Longqi.uasset')
    for src in actions+[a.source/context]:
        audit('input',src.name,src,branch/'Content/XRKit'/src.name,'binary')
    current_map=(branch/context).read_bytes()
    keys=sorted(set(k.decode('ascii') for k in re.findall(rb'PICO(?:Neo3|4|Ultra)_(?:Left|Right)_\w+',current_map)))
    groups=['PICONeo3','PICO4','PICOUltra']
    assert len(keys)==36 and all(sum(k.startswith(g+'_') for k in keys)==12 for g in groups)
    save(out,'Controllers.csv','profile hand key'.split(),[k.split('_',2) for k in keys])
    # .uasset binary data includes path and compiler metadata. Compare the
    # code that actually creates the two materials, independently from TGA data.
    material=text_at(branch/'Space/PilotMaterials.py')
    def sub(s,start,end=''):
        value=s[s.index(start):]
        return value[:value.index(end)].strip() if end else value.strip()
    for label,src,start,end in [
            ('hand',Path('E:/DVR/Tools/Labels26.py'),'def gauntlet():',''),
            ('menu',a.art/'Menu27.py',"letters=panelTexture('T_Cabin27'","done()")]:
        left=sub(text_at(src),start,end)
        right=sub(material,start,end)
        assert len(left)>480 and left==right,label
        code=hashlib.sha256(left.encode('utf-8')).hexdigest()
        rows.append(['material',label,'generator-section',code,code,'','','',''])
    for name in ('T_Lacquer27','T_Cabin27'):
        rel=Path('Content/XRKit')/(name+'.uasset')
        neo=a.art/(name+'.tga');ours=root/'Cache/Survey'/(name+'.tga')
        imported(a.source/rel,neo)
        imported(branch/rel,ours)
        u=np.asarray(Image.open(neo));v=np.asarray(Image.open(ours))
        assert u.shape==v.shape
        change=np.any(u!=v,axis=-1)
        if name=='T_Cabin27':
            assert u.shape[:2]==(4096,2048)
            # Atlas has two columns of 64 entries. Grove (124) is the only added cell.
            y,x=np.where(change)
            assert len(x)>0 and np.all((x//1024)*64+y//64==124)
        else:assert not change.any()
        print(name,'changed texels',int(change.sum()))
        audit('menu',name+'.tga',neo,ours,'menu')
    for name in 'Vambrace26.cpp HornAnchors26.h HornGrip26.h DragonFlight.cpp JadeRun27.inl JadeFauna27.inl JadeWild28.inl JadeFlocks28.inl HornGrip26.cpp Cabin27.inl Cabin.cpp JadeFlight.cpp JadeScenery.cpp ReinFlight.cpp LongqiXR.cpp'.split():
        rel=Path('Source/WildCape')/name
        kind='normalized' if name in ('Vambrace26.cpp','HornAnchors26.h','HornGrip26.h','DragonFlight.cpp','JadeRun27.inl','JadeFauna27.inl','JadeWild28.inl','JadeFlocks28.inl') else 'ported'
        audit('logic',name,a.source/rel,branch/rel,kind)
    for name in 'Clouds Day Earth Bank20 ShoreJoint27 Ocean22 Valley Swell Reef Swimmers Fauna27 Swim27'.split():
        rel=name+'.ush'
        audit('shader',rel,a.inputs/rel,branch/'Space/Shaders'/rel,'normalized' if name in ('Fauna27','Swim27') else 'ported')
    sky=branch/'Space/Shaders'
    cast=text_at(sky/'Clouds.ush')
    assert all(term in cast for term in ('Budget.x','count25','SceneCm','h*64.','Texture2DSampleLevel(Column,','for(int j=0;','alpha','Erosion'))
    assert 'worldWind27' in text_at(sky/'Earth.ush') and 'LunaEast' in text_at(sky/'Day.ush')
    assert 'RimTex' in text_at(sky/'ShoreJoint27.ush')
    assert text_at(sky/'Valley.ush').count('Shingle,ShingleSampler')>=2
    save(out,'Lineage.csv','system source check neo_sha256 space_sha256 runtime_width runtime_height format mips'.split(),rows)
    print('Compared',len(rows),'files including',sum(1 for r in rows if r[2]=='binary' and r[1].startswith('T_') and r[1].endswith('.uasset')),'identical textures')
if __name__=='__main__':verify()
