"""Compare repeated UE runs, keeping the desktop proxy separate from device data."""
import argparse,csv,math,statistics as stats
from Compare import root,run,save
p=argparse.ArgumentParser()
p.add_argument('--old',nargs='+',default=['Base2Stereo','RefStereo','ControlStereo','ControlRepeat'])
p.add_argument('--new',nargs='+',default=['FinalStereo','FinalRepeat','FinalThird'])
p.add_argument('--neo',default='E:/DVR/Delivery/0.22/Proof/Neo20-22.csv')
p.add_argument('--output',default='Repeat')
opt=p.parse_args()
if not set(opt.old).isdisjoint(opt.new) or len(set(opt.old))<2 or len(set(opt.new))<2:
    raise ValueError("Use disjoint sets of at least two runs.")
out=root/'Analysis'/opt.output
out.mkdir(exist_ok=True,parents=True)
allruns={tag:run(tag) for tag in opt.old+opt.new}
expected=('2304','1268','72','6','17565','2')
if any(setup!=expected for setup,_ in allruns.values()): raise ValueError("Proxy requires 0.22 reference eye size and an identical trajectory.")
with open(opt.neo,encoding='utf-8-sig') as f:
    actual={r[1]:(float(r[6]),float(r[8]),int(r[3])) for r in csv.reader(f) if r[0]=='0.22'}
fields=['intervals','wall_s','fps','mean_ms','p50_ms','p95_ms','p99_ms','max_ms','over50ms','over100ms','samples','game50','draw50','rhi50','gpu50','calls50','tris50','gpu95','calls95','tris95','peak_active_mib']
save(out,'Runs.csv',['run','segment']+fields,([tag,k]+values for tag,(_,data) in allruns.items() for k,values in data.items()))
result=[]
summary=[]
for key in allruns[opt.new[0]][1]:
    before=[allruns[x][1][key] for x in opt.old]
    after=[allruns[x][1][key] for x in opt.new]
    def med(rows,i):return stats.median(r[i] for r in rows)
    if min(r[0] for r in before+after)<120:continue
    if not all(math.isfinite(r[14]) and r[14]>0 for r in before+after):continue
    for name,rows in [('0.22',before),('Space',after)]:
        summary.append([name,key,len(rows),min(v[3] for v in rows),med(rows,3),max(v[3] for v in rows),med(rows,5),med(rows,6),med(rows,14),med(rows,17),med(rows,15),med(rows,16),max(v[20] for v in rows)])
    if key=='All' or key not in actual or actual[key][2]<120:continue
    neo,neo95,n=actual[key]
    # The range is a sensitivity check across pairs, not a confidence interval.
    ratios=[math.sqrt((b[3]/a[3])*(b[14]/a[14])) for a in before for b in after]
    ratio=math.sqrt((med(after,3)/med(before,3))*(med(after,14)/med(before,14)))
    tail=math.sqrt((med(after,5)/med(before,5))*(med(after,17)/med(before,17)))
    proxy=ratio*neo
    result.append([key,n,neo,neo95,ratio,proxy,neo*min(ratios),neo*max(ratios),proxy*.072,proxy*.090,max(proxy,tail*neo95)*.090,proxy/2,proxy/2.5,proxy/3])
save(out,'Medians.csv','build segment runs min_mean_ms median_mean_ms max_mean_ms median_p95_ms median_p99_ms gpu_median_ms gpu_p95_ms calls50 triangles50 peak_active_mib'.split(),summary)
save(out,'Scenarios.csv','segment neo_samples neo_mean_ms neo_p95_ms relative_cost proxy_ms pair_low_ms pair_high_ms need72x need90x p95_need90x if2x_ms if2.5x_ms if3x_ms'.split(),result)
for row in summary:
    if row[1] in ['All','Lake','Underwater','Island','Cloud']:print(*[round(x,3) if type(x) is float else x for x in row])
print('Highest mean threshold at 90 Hz:',max(result,key=lambda z:z[9]))
