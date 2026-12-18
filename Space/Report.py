# coding: utf-8
"""Verify the checked-in version, project measurements and original emulator captures."""
import math
from Compare import root, save, read_intervals, ms
import re, csv, json, shutil, argparse, hashlib
from pathlib import Path

def sha(p):
    h=hashlib.sha256()
    with p.open('rb') as f:
        for block in iter(lambda:f.read(4*1024*1024),b''):h.update(block)
    return h.hexdigest().upper()

def table(p):
    with p.open(encoding='utf-8-sig') as f:return list(csv.DictReader(f))

def pool_stereo(prefix, checks, data):
    # Pool the matching raw intervals before computing quantiles. Averaging
    # the two p95 values would not reproduce the p95 of the combined run.
    metrics=[]
    for keys in [('A','B'),('Eyes','EyesB'),('HighEyes','HighEyesB')]:
        if not all(k in checks for k in keys):continue
        pair='+'.join(keys)
        sizes=[]
        for version in ['Prior','New']:
            result={}
            for key in keys:
                tag=prefix+version+key
                (p,)=(root/'Runs'/tag/'Saved/XRFrames').glob('*.csv')
                for seg,v in read_intervals(p).items():
                    result.setdefault(seg,[]).extend(v)
                shutil.copyfile(p,data/(tag+'.csv'))
            sizes.append({k:len(v) for k,v in result.items()})
            setup=checks[keys[0]]['setup']
            for seg,values in result.items():
                perf=ms(values)
                metrics.append([pair,version,setup[0],setup[1],setup[-1],seg,*perf])
                if seg=='All':
                    print(pair,version,'frame ms, p95, p99',*(round(perf[j],3) for j in (3,5,6)))
        assert sizes[0]==sizes[1] and checks[keys[0]]['setup']==checks[keys[1]]['setup']
    head='pair build width height grade segment intervals seconds fps mean_ms p50_ms p95_ms p99_ms max_ms over50ms over100ms'
    save(data,'Pooled.csv',head.split(),metrics)

def focus_repeat(prefix, reverse, checks, data):
    from Parity import verify
    peers=root/'Analysis'/reverse
    setups=json.loads((peers/'Route.json').read_text('utf8'))
    rows=[]
    for key in ('Reef','Grove','Cumulus','Surf','Granite'):
        assert setups[key]==checks[key]
        assert int(setups[key]['process_mask'])>0
        signature=verify(prefix+'Prior'+key)
        for version in ('Prior','New'):
            intervals=[];series=[]
            for group in (prefix,reverse):
                tag=group+version+key
                d=root/'Runs'/tag
                assert signature==verify(tag),tag
                (p,)=(d/'Saved/XRFrames').glob('*.csv')
                v=read_intervals(p)['All']
                assert len(v)==int(setups[key]['setup'][4])-1
                intervals+=v
                series.append(ms(v)[3])
                shutil.copyfile(p,data/(tag+'.csv'))
            rows.append([key,version,*series,*ms(intervals)])
    save(data,'Focus.csv','site build forward_mean_ms reverse_mean_ms intervals seconds fps mean_ms p50_ms p95_ms p99_ms max_ms over50ms over100ms'.split(),rows)
    for name in ('Paired.csv','Stereo.csv','Route.json'):
        shutil.copyfile(peers/name,data/('Reverse'+name))


def check():
    p=argparse.ArgumentParser()
    p.add_argument('--pc',default='Ruby')
    p.add_argument('--milestone',type=int,default=0)
    p.add_argument('--ride',default='OnyxRide')
    p.add_argument('--runs',default='S21,S21Warm')
    p.add_argument('--reference',default='S4,S4Warm')
    p.add_argument('--sites',default='')
    p.add_argument('--reef',default='')
    p.add_argument('--second',default='')
    p.add_argument('--focus-only',action='store_true',help='Only accept static PC pairs, no PC tour claims')
    a=p.parse_args()
    out=root/'Delivery' if not a.milestone else root/'Builds/Milestones'/('%d-Delivery'%a.milestone)
    data=out/'性能数据';data.mkdir(exist_ok=True)
    meta=json.loads((out/'release.json').read_text('utf-8-sig'))
    assert (out/meta['apk']).stat().st_size==meta['bytes'] and sha(out/meta['apk'])==meta['sha256']
    package=root/'Builds'/meta['tag']/'Android_ASTC'/'WildCape-arm64.apk'
    assert sha(package)==meta['sha256']
    assert meta['package']=='com.longqi.jiuxiao.space'
    cfg=(Path(__file__).resolve().parents[1]/'Config/DefaultEngine.ini').read_text('utf-8-sig')
    assert 'StoreVersion='+str(meta['code']) in cfg and 'VersionDisplayName='+meta['version'] in cfg
    assert 'HornInput26=True' in cfg and 'OfficialPICO28=True' in cfg
    assert 'xr.MobileLDRDynamicResolution' not in cfg and 'xr.MobilePrimaryScalingMode' in cfg
    shaders=root/'Analysis'/meta['tag']/'GlobalShaders.json'
    spec=json.loads(shaders.read_text('utf8'))
    assert spec['apk_sha256'].upper()==meta['sha256'] and spec['FPICOCubemapPS'] and spec['FDisplayMappingPixelShader']
    shutil.copyfile(shaders,data/shaders.name)
    if a.sites:
        checkPath=root/'Proof'/a.sites/'FreeFlight'/'build.json'
        assert json.loads(checkPath.read_text('utf-8-sig'))==meta
        free=root/'Analysis'/a.sites
        sites=table(free/'FreeSummary.csv')
        assert len(sites)==18 and {int(r['stop']) for r in sites}==set(range(19))-{6}
        records=table(free/'FreeWindows.csv')
        for s in sites:
            windows=[r for r in records if r['site']==s['site']]
            assert len(windows)>=4 and all(int(r['to_frame'])==120*(k+1) for k,r in enumerate(windows))
            count=(len(windows)-1)*120
            assert count==int(s['subsequent_frames'])
            measured=count/sum(120/float(r['app_fps']) for r in windows[1:])
            assert abs(measured-float(s['subsequent_fps']))<.006
            assert max(float(r['max_ms']) for r in windows[1:])==float(s['subsequent_max_ms'])
        assert len(records)==sum(1+int(s['subsequent_frames'])//120 for s in sites)
        for f in ('FreeSummary.csv','FreeWindows.csv'):shutil.copyfile(free/f,data/f)
    if a.reef:
        fp=root/'Analysis'/a.reef/'Patches.csv'
        audit=table(fp)
        assert len(audit)==70 and min(int(a['near_after']) for a in audit)>400
        shutil.copyfile(fp,data/'Reef.csv')
    (out/'SHA256.txt').write_text(f"{meta['sha256']}  {meta['apk']}\n",'ascii')
    raw=[];hitches=[];windows=[]
    sets=a.runs.split(',')
    for tag in a.reference.split(',')+sets:
        assert re.fullmatch('[a-zA-Z0-9_-]+',tag)
        src=root/'Proof'/tag
        app=json.loads((src/'build.json').read_text('utf-8-sig'))
        if tag in sets:assert app==meta
        else:assert app['code']==104 and app['package']==meta['package']
        log=(root/'Trace'/f'{tag}-em.log').read_text('utf-8',errors='replace')
        assert 'XR_VIEWS left=1536x1536 right=1536x1536' in log
        guide=re.search(r'XR_FINISH level=XR_World t=(\d+\.\d+) steps=127',log)
        assert guide and 'XR_READY' in log and 'MV=1' in log and 'VULKAN_ES3_1_ANDROID' in log
        assert ('Texture pool is 1280 MB' if tag in sets else 'Texture pool is 1024 MB') in log and 'Initialized OpenXR on Pico XRRuntime' in log
        assert not re.search(r'XR_.*FAIL|: Error:|Fatal error|default material will be used',log,re.I)
        if tag in sets:
            assert 'XR_PROVIDER28 PICOOpenXRInput owns physical controller profiles' in log
            assert 'XR_INPUT pre_session=1 registered=1 values=12 mappings=84' in log
            assert 'SPACE_ICE fallback' not in log and 'SPACE_ICE resident id=' in log
            peers=table(src/'HostPeers.csv')
            assert len(peers)>8 and all(int(t['vm_count'])>=1 for t in peers)
            shutil.copyfile(src/'HostPeers.csv',data/(tag+'-host.csv'))
            sensors=log.count('XR_SENSOR26 ')
            assert 0<sensors<70, 'Unexpected hand-provider diagnostic frequency'
        perf={k:ms(v) for k,v in read_intervals(src/'Emulator.csv').items()}
        assert int(re.search(r'XR_CSV saved=.+count=(\d+)',log)[1])==perf['All'][0]
        # Values from the Android app, prior to the post-flight frame counter reset.
        # calls and triangles are instantaneous samples at the end of the window.
        pattern=r'XR_NEO_FLIGHT n=(\d+) segment=(\w+) t=(\S+) app_fps=(\S+) max_ms=(\S+) calls=(\d+) triangles=(\d+) free_mib=(\d+)'
        items=re.findall(pattern,log.split('XR_FINISH level=',1)[0])
        assert items and 0<=perf['All'][0]-int(items[-1][0])<=120
        for i,r in enumerate(items):
            assert int(r[0])==120*(i+1)
            windows.append([tag,*r])
        raw.extend([tag,app['version'],guide[1],seg,*row] for seg,row in perf.items())
        t=0
        for i,event in enumerate(table(src/'Emulator.csv')):
            dt=float(event['dt_ms']);t+=.001*dt
            if dt>50:hitches.append([tag,i+1,t,event['segment'],dt])
        shutil.copyfile(src/'Emulator.csv',data/f'{tag}-frames.csv')
        markers=['XR_FINISH','XR_CSV','XR_WATERS','XR_VIEWS','XR_READY','Texture pool is','Initialized OpenXR','XR_BUDGET22','XR_TRAVEL22','XR_REACH23','XR_LIFE21','XR_HMD20','XR_PHASE','XR_SENSOR26','XR_GLOVE26','XR_PROVIDER28','XR_INPUT pre_session','SPACE_ICE','XR_TARGET ']
        (data/f'{tag}-events.txt').write_text('\n'.join(line for line in log.splitlines() if any(m in line for m in markers))+'\n','utf8')
        print(tag,app['version'],guide[1],*(round(v,2) for v in perf['All']))
    save(data,'Emulator.csv','run version route_s segment intervals seconds fps mean_ms p50_ms p95_ms p99_ms max_ms over50ms over100ms'.split(),raw)
    save(data,'Hitches.csv','run frame elapsed_s segment dt_ms'.split(),hitches)
    save(data,'AndroidWindows.csv','run end_frame segment_at_end seconds app_fps max_ms last_calls last_triangles available_mib'.split(),windows)
    src=root/'Analysis'/a.pc
    for file in ['Paired.csv','Stereo.csv','Route.json']:shutil.copyfile(src/file,data/file)
    checks=json.loads((src/'Route.json').read_text('utf8'))
    static={'Grove','Reef','Granite','Cumulus','Surf'}
    assert static.issubset(set(checks))
    if a.second:focus_repeat(a.pc,a.second,checks,data)
    if a.focus_only:
        assert set(checks)==static
    else:
        for key in ['A','Eyes','EyesB','B']+[s for s in ('HighEyes','HighEyesB') if s in checks]:
            assert checks[key]['samples'][:2]==[244,147] and checks[key]['process_mask']>0
        pool_stereo(a.pc,checks,data)
    frames=root/'Analysis'/sets[0]/'Frames.csv'
    pics=table(frames);assert len(pics)==19
    shutil.copyfile(frames,data/'Images.csv')
    for picture in pics:
        image=root/'Proof'/sets[0]/(picture['name']+'.png')
        assert sha(image)==picture['frame_sha256']
        assert all(picture[name]=='True' for name in ('openxr','eye_1536','vulkan','multiview','texture_pool_1280','streams','sdk_input','mapped'))
        assert picture['ue_errors']=='False'
        assert int(picture['red_samples'])<=16

    lines=[]
    for name in ['Hands','Seat','Calm','Turn','ForestMenu','ReefMenu','Menu27','Motion27','EstuaryMenu','StagMenu','WhaleMenu','PodMenu','TurtleMenu','MantaMenu','EgretMenu']:
        test=a.ride+name
        text=(root/'Runs'/test/'Flight.log').read_text('utf8',errors='replace')
        assert re.search('XR_DONE .*failed=0',text) and 'XR_CHECK_FAIL' not in text
        for hz in (18,24,36,48,72,90,120):
            assert f'XR_HOLD25 hz={hz} ' in text and f'XR_BASIC26 hz={hz} ok=1' in text
        if name=='Hands':
            assert 'state=interrupted hands=1' in text and 'state=gripped hands=3' in text
            for tick,count in [(52,0),(84,1),(126,3),(188,3),(351,3),(419,3),(656,1),(677,0)]:
                assert f'XR_POSE26 f={tick} matched=1 bound={count} ' in text
        if name=='Menu27':
            for label in ('upturned_hand_menu','head_dwell','pinch_steering_page','pinch_hands_only',
                          'pad_return_in_hands_only','pad_menu_in_hands_only','pad_flight_blocked','left_pad_menu'):
                assert 'XR_CHECK_OK '+label+' ' in text
        if name=='Motion27':
            events=re.findall(r'XR_WEAVE27 f=(\d+) n=(\d+) thrust=([\d.]+)',text)
            assert [int(q[1]) for q in events]==[1,2] and all(float(q[2])>0. for q in events)
            for label in ('rest','rise_from_rest','weave_lrl','weave_rlr'):
                assert 'XR_CHECK_OK '+label+' ' in text
        if name=='StagMenu':assert 'XR_DEPART stop=13 ' in text
        if name=='WhaleMenu':assert 'XR_DEPART stop=14 ' in text
        if name=='PodMenu':assert 'XR_DEPART stop=15 ' in text
        if name=='TurtleMenu':assert 'XR_DEPART stop=16 ' in text
        if name=='MantaMenu':assert 'XR_DEPART stop=17 ' in text
        if name=='EgretMenu':assert 'XR_DEPART stop=18 ' in text
        if name=='EstuaryMenu':assert 'XR_DEPART stop=12 ' in text
        if name=='ForestMenu':assert 'XR_DEPART stop=11 ' in text
        if name=='ReefMenu':assert 'XR_DEPART stop=10 ' in text
        lines+=['# '+name]+[s for s in text.splitlines() if re.search(r'XR_(HOLD25|BASIC26|CHECK_OK|SOURCE27|MOTION27|WEAVE27|SADDLE|YAW21|GRIP26|POSE26|GLOVE26|DEPART|DONE|TRAVEL destination)',s)]
    spine=(root/'Runs'/(a.ride+'Spine27')/'Flight.log').read_text('utf8',errors='replace')
    assert 'XR_DONE' in spine and 'failed=0' in spine and 'XR_CHECK_FAIL' not in spine
    poses=[]
    for tick,pos,lat in re.findall(r'XR_SPINE27 f=(\d+) xyz=([0-9. -]+) lat=([0-9. -]+)',spine):
        poses.append([int(tick),*map(float,pos.split()),*map(float,lat.split())])
    assert [p[0] for p in poses]==list(range(1,741))
    assert all(len(p)==11 and all(math.isfinite(v) for v in p) for p in poses)
    assert all(min(p[k] for p in poses)<0<max(p[k] for p in poses) for k in range(7,11))
    save(data,'Spine.csv','frame tail_x tail_y tail_z tangent_x tangent_y tangent_z lateral96 lateral306 lateral470 lateral592'.split(),poses)
    (data/'Riding.txt').write_text('\n'.join(lines)+'\n','utf8')
    print('Verified',meta['version'],meta['sha256'],len(pics),'views')
if __name__=='__main__':check()
