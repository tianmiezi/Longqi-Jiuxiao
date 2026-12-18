"""Fit dorsoventral/lateral tangent oscillations, with one held-out individual.
Input: files from TheSochaLab (see METHODS.md). No network I/O.
"""
from pathlib import Path
import argparse, hashlib, csv, json
import numpy as np

def load(p):
    with p.open(encoding='utf8') as f:return list(csv.DictReader(f))
def raw_trial(path,trial):
    z=np.genfromtxt(path,skip_header=11,delimiter='\t')
    t=z[:,1]-z[0,1]
    p=z[:,2:].reshape(len(z),-1,3)
    dp=np.diff(p,axis=1)
    ds=np.nanmedian(np.linalg.norm(dp,axis=2),axis=0)
    u=(np.cumsum(ds)-ds*.5)/ds.sum()
    # In the world horizontal plane, unwrap each segment over time. Use
    # segment elevation rather than world-space height to remove falling motion.
    horiz=np.arctan2(dp[:,:,0],dp[:,:,1])
    elev=np.arctan2(dp[:,:,2],np.hypot(dp[:,:,0],dp[:,:,1]))
    result={}
    for label,series,key in [('yaw',horiz,'f_theta'),('pitch',elev,'f_psi')]:
        w=float(trial[key])*2*np.pi
        X=np.stack([np.ones_like(t),t-t.mean(),np.sin(-w*t),np.cos(-w*t)],axis=1)
        amp=[];phase=[];r2=[]
        for y in series.T:
            keep=np.isfinite(y)
            x=X[keep]
            y=np.unwrap(y[keep])
            coeff=np.linalg.lstsq(x,y,rcond=None)[0]
            wave=x[:,2:]@coeff[2:]
            resid=y-x@coeff
            r2.append(1.-np.sum(resid**2)/np.sum((wave+resid)**2))
            amp.append(float(np.linalg.norm(coeff[2:])))
            phase.append(np.arctan2(coeff[3],coeff[2]))
        phi=np.unwrap(phase)
        out=np.interp(np.linspace(0,1,9),u,amp)
        result[label]=dict(peak_rad=out.round(6).tolist(),median_detrended_R2=round(float(np.median(r2)),4),
            phase_cycles=round(float(np.polyfit(u,phi,1)[0]/(2*np.pi)),4))
    result.update(frames=len(z),markers=p.shape[1],missing_3d=int((~np.isfinite(p).all(axis=2)).sum()),
                  hz=round(1/np.median(np.diff(t)),3),sha256=hashlib.sha256(path.read_bytes()).hexdigest())
    return result

def fit(root):
    summary=load(root/'COD_36_paper_trial.csv')
    assert len(summary)==36
    trials={(r['Trial ID'],r['Snake ID']):r for r in summary}
    picked=['205_81','308_91','605_95']
    allruns={key:raw_trial(root/(key+'_filled.tsv'),trials[tuple(key.split('_'))]) for key in picked}
    train=[r for r in summary if r['Snake ID']!='95']
    med=lambda key:float(np.median([float(r[key]) for r in train]))
    ratio=med('f_ratio')
    # Interpolate at 9 stations on the measured marker span. Fit two animals,
    # never mix the held-out animal into the target curve or ratios.
    result={'trials':allruns,'held_out':picked[-1],'fit_summary_rows':len(train),
        'vertical_hz_ratio':ratio,'lateral_cycles_per_svl':med('nu_theta'),'spatial_ratio':med('nu_ratio')}
    for key in ['yaw','pitch']:
        data=np.array([row[key]['peak_rad'] for row in allruns.values()])
        fit_curve=data[:2].mean(axis=0)
        result[key]=fit_curve.round(6).tolist()
        result[key+'_test_mae_deg']=float(np.rad2deg(abs(data[2]-fit_curve).mean()))
        result[key+'_flat_mae_deg']=float(np.rad2deg(abs(data[2]-fit_curve.mean()).mean()))
    return result

if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('folder',type=Path)
    parser.add_argument('report',type=Path)
    args=parser.parse_args()
    result=fit(args.folder)
    args.report.write_text(json.dumps(result,indent=2)+'\n',encoding='utf8')
    for k,v in result.items():
        if k!='trials':print(k,v)
    for k,v in result['trials'].items():print(k,[(a, v[a]['median_detrended_R2'],v[a]['phase_cycles']) for a in ['yaw','pitch']])
