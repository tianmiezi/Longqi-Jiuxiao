"""Check the distribution, not just total polygon count, on the lagoon route."""
from pathlib import Path
import argparse, csv, re, hashlib
import numpy as np

root = Path(__file__).resolve().parents[2]

def profile(tag):
    if not re.fullmatch('[A-Za-z0-9_-]+',tag):
        raise ValueError(tag)
    folder = root / 'Runs' / tag
    text = (folder / 'Flight.log').read_text('utf8', errors='replace')
    m = re.search(r'XR_BAKE_REEF terrain=(\d+) far=(\d+) near=(\d+) saved=1 ',text)
    ground, broad, near = map(int, m.groups())
    geo = np.fromfile(folder / 'Saved/CoralShelf.f32', '<f4').reshape(-1,3,3)
    assert len(geo)==ground+broad+near and np.isfinite(geo).all()
    centres = geo[ground+broad:].mean(axis=1)
    x, y = centres[:,0], centres[:,1]
    cross = y + 3450.-2.4*np.sin(.047*(x-18064.))-4.2*np.sin(.017*(x-18064.))
    rows = []
    for k in range(-17,18):
        station=17985.+13.3*k
        for s in (-1,1):
            side = s*cross
            sel = (np.abs(x-station)<6.65)&(side>0.)&(side<21.)
            rows.append([round(station,1),s,int(sel.sum())])
    # SpaceReefExport writes soil then broad life for *each* 288 m cell.
    # Triangles and vertical skirts on the 78-step lattice identify the
    # original floor in these interleaved blocks. 1.18 mm covers float32
    # quantisation in metre coordinates near 18 km. Reject layout changes.
    blocks = geo[:ground+broad]
    lattice = blocks[:,:,:2].astype(np.float64)*(78./288.)
    soil = blocks[np.abs(lattice-np.rint(lattice)).max(axis=(1,2)) < .00032]
    assert len(soil)==ground, 'Unexpected seabed lattice'
    return rows, (ground, broad, near), hashlib.sha256(soil.tobytes()).digest()

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('old')
    p.add_argument('new')
    args=p.parse_args()
    a,sa,soil0=profile(args.old)
    b,sb,soil1=profile(args.new)
    # Ledge growth changes both near and broad cells. The actual seabed must
    # be identical, not merely the same face count.
    assert sa[0]==sb[0] and soil0==soil1, 'Different substrate'
    print('ground SHA256',soil0.hex())
    out=root/'Analysis'/args.new
    out.mkdir(parents=True,exist_ok=True)
    with (out/'Patches.csv').open('w',newline='',encoding='utf-8-sig') as f:
        table=csv.writer(f)
        table.writerow(['x_m','bank','near_before','near_after'])
        for row,other in zip(a,b):
            assert row[:2]==other[:2]
            table.writerow(row+other[2:])
    # Count all static near faces centred within 21 m of either bank.
    # Moving swimmers, suspended plants and the coarse shelf are excluded.
    for tag,data,info in [(args.old,a,sa),(args.new,b,sb)]:
        counts=np.array([r[2] for r in data])
        print(tag,'ground/broad/near',info,'min, p10, p50, p90, max',np.round(np.percentile(counts,[0,10,50,90,100]),1),
              'under 400',sum(counts<400),'of',len(counts))
