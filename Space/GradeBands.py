"""Sample auto quality by wall time along a finished flight. Boundaries use the game's log."""
import argparse,re
from Compare import root,save
def inspect(tag):
    assert re.fullmatch('[A-Za-z0-9_-]+',tag)
    t=(root/'Trace'/(tag+'-em.log')).read_text('utf-8-sig',errors='ignore')
    hz,cap=map(float,re.search(r'XR_TARGET native_hz=([\d.]+) budget_hz=([\d.]+)',t).groups())
    s=float(re.search(r'XR_FINISH level=XR_World t=([\d.]+) steps=127',t)[1])
    spans=[(float(k),int(v),float(z)) for k,v,z in re.findall(r'XR_BUDGET22 t=([\d.]+) grade=(\d) h=([-\d.]+)',t) if float(k)<s]
    assert spans[0][0]==0 and all(0<=r[1]<=2 for r in spans)
    breaks=[];duration=[0.,0.,0.]
    for j,(at,g,h) in enumerate(spans):
        end=spans[j+1][0] if j+1<len(spans) else s
        assert end>=at
        duration[g]+=end-at
        breaks.append([tag,at,end,end-at,g,h])
    assert abs(sum(duration)-s)<.01
    return breaks,[tag,hz,cap,s,len(spans)-1,*duration,*[100*d/s for d in duration]]
def main():
    a=argparse.ArgumentParser()
    a.add_argument('tags',nargs='+')
    opt=a.parse_args()
    out=root/'Analysis'/opt.tags[0]
    out.mkdir(parents=True,exist_ok=True)
    rows=[];bands=[]
    for tag in opt.tags:
        v,b=inspect(tag)
        rows+=v;bands.append(b)
        print(tag,'grade duration % (full/intermediate/conservative)',[round(n,2) for n in b[-3:]])
    save(out,'GradeChanges.csv','run start_s end_s seconds grade change_alt_m'.split(),rows)
    save(out,'GradeBands.csv','run refresh_hz target_hz route_s changes full_s mid_s limited_s full_pct mid_pct limited_pct'.split(),bands)
if __name__=='__main__':main()
