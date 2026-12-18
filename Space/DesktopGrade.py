"""Pair the platform-specific mip payloads, including streamed Windows levels.

WindowsProof.ps1 cooks original desktop uassets with the UE 5.7 Windows
profile. Android bytes are read directly out of the distributed APK. No
resizing, colorspace conversion, sharpening or screen matching is performed.
"""
import argparse, hashlib, json, statistics as st, struct, tempfile
from pathlib import Path

import numpy as np
from PIL import Image

from Compare import root, save
from Headroom import load
from PackageMips import extract
from Report import sha
from TextureAudit import Codec, measure


def digest(buf):
    return hashlib.sha256(buf).hexdigest()


def check_bc7():
    # Mode 6: independent, unequal colors with identical endpoints. Both
    # endpoint p-bits are zero and all 4-bit index fields are zero.
    color=(42, 126, 232, 208)
    bits,shift=64,7
    for v in color:
        for i in range(2):
            bits|=(v>>1)<<shift
            shift+=7
    assert shift==63
    a=bc7(4,4,bits.to_bytes(16,'little'))
    assert (a==color).all(),a[0,0]


def bc7(w,h,data):
    return np.asarray(Image.frombytes('RGBA',(w,h),data,'bcn',(7,'BC7')))


def header(exp):
    index=exp.index(b'PF_',0,512)
    w,h,d,n=struct.unpack_from('<4I',exp,index-16)
    assert d==1 and 0<w<=8192 and 0<h<=8192
    fmt=exp[index:index+n-1].decode('ascii')
    start,count=struct.unpack_from('<2I',exp,index+n)
    assert start==0 and 0<count<=14,(fmt,start,count)
    assert fmt in ('PF_ASTC_4x4','PF_BC7','PF_B8G8R8A8'),fmt
    return index+n+8,w,h,count,fmt


def payloads(file):
    exp=file.read_bytes()
    bulkfile=file.with_suffix('.ubulk')
    bulk=bulkfile.read_bytes() if bulkfile.is_file() else b''
    pointer,w,h,count,fmt=header(exp)
    outside=0
    result=[]
    for i in range(count):
        index,=struct.unpack_from('<I',exp,pointer)
        assert index==i,(file,i,index,pointer)
        pointer+=4
        size=w*h*4 if fmt=='PF_B8G8R8A8' else ((w+3)//4)*((h+3)//4)*16
        shape=struct.pack('<3I',w,h,1)
        if exp[pointer:pointer+12]==shape:
            assert outside+size<=len(bulk),(file,i,w,h,size,len(bulk),outside)
            storage='bulk'
            data=bulk[outside:outside+size]
            outside+=size
        else:
            storage='inline'
            data=exp[pointer:pointer+size]
            pointer+=size
        assert len(data)==size and exp[pointer:pointer+12]==shape,(file,i,w,h,pointer)
        pointer+=12
        result.append((w,h,fmt,storage,data))
        w,h=max(1,w//2),max(1,h//2)
    assert outside==len(bulk),(file,outside,len(bulk))
    return result


def decoded(part,codec):
    w,h,fmt,where,data=part
    if fmt=='PF_B8G8R8A8':
        return np.frombuffer(data,np.uint8).reshape(h,w,4)[:,:,[2,1,0,3]]
    gw,gh=max(w,4),max(h,4)
    unpack=bc7 if fmt=='PF_BC7' else codec.decode
    out=unpack(gw,gh,data)
    return out[:h,:w]


def metrics(u,v):
    assert u.shape==v.shape
    if min(u.shape[:2])>=8:
        rows=measure(u,v)
        return [round(st.mean(row['SSIM8'] for row in rows),7),
                round(st.mean(row['MAE'] for row in rows),5),*[row['SSIM8'] for row in rows]]
    return ['',round(np.abs(u.astype(np.int16)-v).mean(),5),'','','','']


def check(tag,ue,pc):
    check_bc7()
    codec=Codec(ue/'astcenc_thunk_win64_5.0.1.dll')
    base=root/'Analysis'/tag
    folder=base/'WindowsProof'
    cooked=folder/'Saved/Cooked/Windows/MaskProof/Content/World'
    specs=load(base/'WindowsInputs.csv')
    apk=json.loads((root/'Delivery/release.json').read_text('utf-8-sig'))
    file=root/'Delivery'/apk['apk']
    assert apk['tag']==tag and sha(file).lower()==apk['sha256'].lower()
    assert len(specs)==5
    targets={r['texture']:r for r in load(base/'TextureAudit.csv')}
    traced={r['texture']:r for r in load(base/'PackageMips.csv')}
    summary=[]
    table=[]
    with tempfile.TemporaryDirectory(dir=root/'Cache/Temp',prefix='TwoPlatform-') as tmp:
        loc=Path(tmp)
        contents=extract(file,loc,ue/'UnrealPak.exe',base,tag+'Win')
        for row in specs:
            name=row['texture']
            uasset=folder/'Content/World'/(name+'.uasset')
            stamp=row['asset_sha256'].lower()
            assert stamp==sha(uasset).lower()==sha(pc/'Content/World'/uasset.name).lower()
            original=pc/'Saved/Biosphere'/(name+'.png')
            assert hashlib.md5(original.read_bytes()).hexdigest()==row['original_md5']==targets[name]['PC_source_md5']
            source=np.asarray(Image.open(original))
            wp=cooked/(name+'.uexp')
            mob,=contents.rglob(name+'.uexp')
            windows=payloads(wp)
            android=payloads(mob)
            assert len(windows)==len(android)==int(traced[name]['resident_mips'])
            assert digest(android[0][-1])==traced[name]['mip0_sha256']==targets[name]['Android_mip0_sha256']
            for i,(a,b) in enumerate(zip(windows,android)):
                assert a[:2]==b[:2],(name,i,a[:2],b[:2])
                u,v=decoded(a,codec),decoded(b,codec)
                comp=metrics(u,v)
                if i==0:
                    assert u.shape==v.shape==source.shape
                    ref=metrics(u,source)
                    mobile=metrics(v,source)
                    assert abs(mobile[0]-float(targets[name]['SSIM8']))<.000002
                    summary.append([name,*a[:3],b[2],len(windows),*comp[:2],*ref[:2],*mobile[:2],stamp,apk['sha256']])
                    print(name,*a[:3],b[2],len(windows),'pair pc-source apk-source',comp[0],ref[0],mobile[0],flush=True)
                table.append([name,i,*a[:3],b[2],a[3],b[3],*comp,len(a[-1]),len(b[-1]),digest(a[-1]),digest(b[-1])])
                del u,v
            del source,windows,android
    assert len(table)==53 and len(summary)==5
    save(base,'WindowsPair.csv',
         'texture width height pc_format android_format mip_count SSIM8 MAE pc_source_SSIM8 pc_source_MAE android_source_SSIM8 android_source_MAE pc_asset_sha256 apk_sha256'.split(),summary)
    save(base,'WindowsMips.csv',
         'texture mip width height pc_format android_format pc_storage android_storage SSIM8 MAE R G B A pc_bytes android_bytes pc_sha256 android_sha256'.split(),table)


if __name__=='__main__':
    args=argparse.ArgumentParser()
    args.add_argument('tag')
    args.add_argument('--ue',type=Path,default=Path('E:/DVR/UE57/Engine/Binaries/Win64'))
    args.add_argument('--pc',type=Path,default=Path('E:/Dailywork/WildCape'))
    a=args.parse_args()
    assert a.tag.isalnum()
    check(a.tag,a.ue,a.pc)
