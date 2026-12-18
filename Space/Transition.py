"""Cloud sampling at the old v.z=0.08 boundary, with a no-cloud control.

A level 94 degree *horizontal* FOV is part of the desktop fixture. Do not
apply it to the headset lens or the emulator's compositor output.
"""
import argparse
import hashlib
from pathlib import Path
import numpy as np
from PIL import Image
from Compare import root, save

def measured(path):
    with Image.open(path) as im:
        assert im.size==(1440,810)
        pixels=np.asarray(im)[:,:,:3].astype(np.float32)
    height,width,_=pixels.shape
    xx=np.arange(width)
    f=width*.5/np.tan(np.deg2rad(47.))
    # y is a continuous position in the pixel-edge coordinate system.
    # Pixel centres of row i and i+1 cross an integer y at i+1.
    boundary=height*.5-(.08/np.sqrt(1.-.08**2))*np.hypot(xx+.5-width*.5,f)
    row=np.rint(boundary-1).astype(int)
    gradient=np.abs(np.diff(pixels,axis=0)).max(axis=2)
    values=gradient[row,xx]
    near=np.asarray([gradient[row+i,xx] for i in range(-6,7) if i])
    return [round(float(values.mean()),5),round(float(near.mean()),5),
            round(float(values.mean()/max(.0001,near.mean())),4),
            round(float((values>4).mean()*100.),4),int(np.percentile(values,95)),
            hashlib.sha256(path.read_bytes()).hexdigest()]

def main():
    p=argparse.ArgumentParser()
    p.add_argument('--old',default='Haze17')
    p.add_argument('--new',default='AzureView')
    p.add_argument('--tag',default='S21')
    args=p.parse_args()
    assert all(t.isalnum() for t in (args.old,args.new,args.tag))
    metrics=[]
    for frame,h in [(274,9460),(358,11000),(442,14600),(526,19200)]:
        config=set()
        for option in ('Column','Cut'):
            for label in (args.old,args.new):
                name=label+option
                folder=root/'Runs'/name
                content=(folder/'Flight.log').read_text(encoding='utf-8-sig',errors='replace')
                assert 'XR_DONE ' in content and 'failed=0' in content and 'XR_COLUMN22 f=%d '%frame in content
                opts=(folder/'Args.txt').read_text('utf-8-sig').splitlines()
                assert '-XRStress22=2' in opts and ('-SpaceCutCloud' in opts)==(option=='Cut')
                config.add(tuple(v for v in opts if v.startswith(('-XR','-Res','-FPS')) and not v.startswith('-XRTag')))
                path=folder/'Saved/XRProof'/('%s_%04d.png'%(name,frame))
                row=[name,option,frame,h]+measured(path)
                metrics.append(row)
                if h==11000:print(*row[:-1])
        assert len(config)==1
    save(root/'Analysis'/args.tag,'CloudBoundary.csv','tag pass frame altitude_m edge_rgb neighboring_rgb edge_ratio percent_over4 p95 png_sha256'.split(),metrics)
    signal=[r for r in metrics if r[3]==11000 and r[1]=='Column']
    assert signal[1][6]<1.5 and signal[1][4]<signal[0][4]
if __name__=='__main__':main()
