"""Decode the matching highest Android mip and inspect its actual density cells."""
from pathlib import Path
from TextureAudit import W,Codec,unpack
from Headroom import load
from Compare import save
import argparse,hashlib,json,numpy as np

def inspect(tag):
    out=W/'Analysis'/tag
    rel=json.loads((W/'Delivery/release.json').read_text('utf-8-sig'))
    name='T_Vapour25'
    r,=[x for x in load(out/'PackageMips.csv') if x['texture']==name]
    assert rel['tag']==tag and rel['sha256'].lower()==r['apk_sha256'].lower()
    shader=(W/'Branch/Space/Shaders/Clouds.ush').read_text('utf8')
    for key in ('float low=1.32,top=15.4','(st*504.+4.)/512.','h*64.-.5','raw.r*(1.-rainShadow)','lerp(Texture2DSampleLevel(Column','frac(slice)','float3 p=rayBase+v*t','[loop]for','stopKm=sceneRange'):
        assert key in shader,key
    path=W/'Branch/Saved/Cooked/Android_ASTC/WildCape/Content/XRFlight'/f'{name}.uexp'
    codec=Codec(Path('E:/DVR/UE57/Engine/Binaries/Win64/astcenc_thunk_win64_5.0.1.dll'))
    image,fmt,n,digest=unpack(path,codec)
    assert (image.shape,fmt,n,digest.lower())==((4096,4096,4),r['format'],int(r['mip0_bytes']),r['mip0_sha256'].lower())
    # Skip the four gutter texels on each side, matching the shader.
    data=image[:,:,0].reshape(8,512,8,512).transpose(0,2,1,3).reshape(64,512,512)[:,4:-4,4:-4].copy()
    records=[]
    for level,tile in enumerate(data):
        current=tile.astype(float)
        edge=abs(current-data[level-1]).mean() if level else None
        # A density field above 0.009 can contribute before shadowing, depth
        # and view transmittance. This is not a measure of visible cloud cover.
        records.append([level,(1.32+(15.4-1.32)*(level+.5)/64.)*1000,
                        float(current.mean()),float(current.std()),int(current.max()),
                        float((current>.009*255).mean()*100),float(edge) if level else '',
                        hashlib.sha256(tile.tobytes()).hexdigest(),digest])
    unique=len({r[-2] for r in records})
    live=sum(r[4]>2 for r in records)
    varying=sum(r[3]>1e-6 for r in records)
    assert unique>=24 and live>=24 and varying>=24
    save(out,'VolumeSlices.csv','index z_center_m mean_raw_r std_raw_r maximum_raw_r samples_over_threshold_pct mean_abs_diff_to_previous slice_sha256 mip0_sha256'.split(),records)
    print('64 source slices / different, non-empty, varying',unique,live,varying)
    print('Density maxima by level:',[r[4] for r in records])
if __name__=='__main__':
    args=argparse.ArgumentParser()
    args.add_argument('tag')
    t=args.parse_args().tag
    assert t.isalnum()
    inspect(t)
