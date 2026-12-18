"""Matched stereo-resolution diagnostics on the local D3D mobile preview."""
import argparse,hashlib,re
from Compare import run,save,root
from Headroom import load,slowest
from Parity import verify,core,extra


def compare(tag):
    dest=root/'Analysis'/tag
    dest.mkdir(exist_ok=True,parents=True)
    table=[]
    windows=[]
    for site,point in [(17,'Manta'),(11,'Grove')]:
        origin=None
        for grade in (2,0):
            for suffix in ('LowA','HighA','HighB','LowB'):
                name=tag+point+'G'+str(grade)+suffix
                d=root/'Runs'/name
                assert not load(d/'Overlap.csv')
                setup,rows=run(name,detail=True)
                width=1536 if suffix.startswith('Low') else 1920
                assert list(map(int,setup))==[width*2,width,72,site,1800,grade],setup
                pos,motion,origins=verify(name)
                assert all(int(sample[-1])==grade for sample in motion),name
                path=(pos,[sample[:-1] for sample in motion],origins)
                if origin is None:origin=path
                assert path==origin and len(path[2])>0,name
                metrics=rows['All']
                assert len(metrics)==len(core)+len(extra) and metrics[0]==1799 and metrics[10]>60
                assert 0<metrics[14]<=metrics[17]
                text=(d/'Flight.log').read_text('utf8',errors='replace')
                assert re.search('XR_DEPART stop='+str(site)+r' ',text)
                file,=(d/'Saved/XRFrames').glob('*.csv')
                digest=hashlib.sha256(file.read_bytes()).hexdigest()
                table.append([point,grade,suffix,width,*metrics,digest])
                seq=[float(frame['dt_ms']) for frame in load(file)]
                assert len(seq)==1799
                sec=slowest(seq,span=1000)
                five=slowest(seq)
                windows.append([name,point,grade,suffix,width,sec[3],five[3],round(.8*sec[3],2),
                                round(.8*five[3],2),round(sec[5],6),round(five[5],6),digest])
                print(point,grade,suffix,width,'ms / gpu50 / gpu95',*[round(metrics[i],3) for i in (3,14,17)])
    save(dest,'FixedWindows.csv','tag site grade repeat eye_size min1s_fps min5s_fps reserve1s reserve5s start1s_s start5s_s sha256'.split(),windows)
    save(dest,'ScaleSpots.csv',['site','grade','pass','eye_size',*core,*extra,'interval_sha256'],table)

if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('tag')
    tag=parser.parse_args().tag
    assert tag.isalnum()
    compare(tag)
