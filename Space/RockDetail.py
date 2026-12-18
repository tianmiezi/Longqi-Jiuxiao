"""Compare texture detail without letting flat areas choose the sample.

Rank non-overlapping 256x256 squares using only the imported PC source.
Compute the same per-channel block SSIM as TextureAudit. Keep all 1024
locations, including low-scoring ones, in the released CSV.
"""
from pathlib import Path
import argparse, hashlib
import numpy as np
from PIL import Image
from TextureAudit import Codec, unpack, measure
from Compare import root, save
from Headroom import load


def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('tag')
    parser.add_argument('--dll',type=Path,default=Path('E:/DVR/UE57/Engine/Binaries/Win64/astcenc_thunk_win64_5.0.1.dll'))
    parser.add_argument('--source',type=Path,default=Path('E:/Dailywork/WildCape/Saved/Biosphere'))
    parser.add_argument('--cook',type=Path,default=root/'Branch/Saved/Cooked/Android_ASTC/WildCape/Content/World')
    args=parser.parse_args()
    assert args.tag.isalnum()
    out=root/'Analysis'/args.tag
    known={r['texture']:r['mip0_sha256'] for r in load(out/'PackageMips.csv')}
    results=[]
    summary=[]
    codec=Codec(args.dll)
    for record in load(out/'TextureAudit.csv'):
        if record['format']!='PF_ASTC_4x4':continue
        name=record['texture']
        source=args.source/(name+'.png')
        assert hashlib.md5(source.read_bytes()).hexdigest()==record['PC_source_md5']
        with Image.open(source) as img:
            pc=np.array(img)
        apk,fmt,n,digest=unpack(args.cook/(name+'.uexp'),codec)
        assert fmt==record['format'] and digest==known[name]==record['Android_mip0_sha256']
        assert pc.shape==apk.shape==(4096,4096,4)
        tiles=[]
        for y in range(0,4096,256):
            for x in range(0,4096,256):
                ref=pc[y:y+256,x:x+256]
                other=apk[y:y+256,x:x+256]
                data=ref.astype(np.float32)
                # Finite differences inside the tile only. No wrap-around.
                dx=np.abs(np.diff(data,axis=1)).mean()
                dy=np.abs(np.diff(data,axis=0)).mean()
                energy=float(dx+dy)*.5
                per_channel=[r['SSIM8'] for r in measure(ref,other)]
                tiles.append([x,y,energy,float(np.mean(per_channel)),*per_channel])
        tiles.sort(key=lambda item:-item[2])
        results.extend([name,i+1,*row] for i,row in enumerate(tiles))
        scores=[row[3] for row in tiles]
        assert abs(float(record['SSIM8'])-np.mean(scores))<.000002
        top=np.mean(scores[:64])
        low=min(scores)
        worst=tiles[scores.index(low)]
        summary.append([name,len(tiles),float(np.mean(scores)),float(top),float(np.percentile(scores,5)),low,*worst[:2]])
        print(name,'dense quarter %.5f all %.5f p05 %.5f min %.5f'%(top,np.mean(scores),np.percentile(scores,5),low))
    assert len(results)==1024 and len(summary)==4
    save(out,'RockDetail.csv','texture tiles ssim_all ssim_dense_quarter ssim_p05 ssim_min min_x min_y'.split(),summary)
    save(out,'RockTiles.csv','texture source_detail_rank x y source_mean_abs_gradient ssim r g b a'.split(),results)
    print('High-detail quarter %.5f, worst tile %.5f'%(np.mean([r[3] for r in summary]),min(r[5] for r in summary)))


if __name__=='__main__':
    main()
