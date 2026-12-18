"""Visual and log checks of one recorded lake-to-reef selection in each APK."""
from pathlib import Path
import argparse, hashlib, json, subprocess, re, datetime
import numpy as np
from Compare import root,save
from Headroom import load

# Timestamps come from the original samples. The raw image stream only needs
# frame index correspondence, so use a uniform encoder timebase for raw output.
def vids(file):
    import numpy as np
    pts=np.array(json.loads(subprocess.check_output(['ffprobe','-v','error','-select_streams','v:0','-threads','2','-show_entries','frame=best_effort_timestamp_time','-of','json',str(file)]))['frames'])
    pts=np.array([float(d['best_effort_timestamp_time']) for d in pts])
    raw=subprocess.check_output(['ffmpeg','-nostdin','-hide_banner','-v','error','-threads','2','-i',str(file),'-an','-vf','scale=96:96:flags=area,setpts=N/(60*TB)','-fps_mode','passthrough','-enc_time_base','1:60','-c:v','rawvideo','-threads','1','-pix_fmt','rgb24','-f','rawvideo','pipe:1'])
    data=np.frombuffer(raw,dtype=np.uint8).reshape(-1,96,96,3)
    assert len(data)==len(pts) and len(pts)>480
    return pts,data


def analyze(tag):
    source=root/'Proof'/tag/'Cabin'
    app=json.loads((source/'Build.json').read_text('utf-8-sig'))
    hand=load(source/'HandPose.csv')
    raw=(source/'Replay.log').read_text('utf-8-sig',errors='replace')
    movie=source/'Hands.mp4'
    t,image=vids(movie)
    assert min(np.diff(t))>=0
    assert 'SPACE_CABIN input=synthetic_joints device=emulator' in raw and 'XR_DEPART stop=17 ' in raw
    assert re.findall(r'XR_CHOICE page=(\d+) index=(\d+)',raw)==[
        ('0','2'),('2','0'),('6','3'),('2','7'),('0','1'),('1','6'),('5','7'),('10','3')]
    assert 'XR_PALM27 ' in raw and len(re.findall(r'XR_GAZE27 .+pinch=1',raw))==7
    assert 'XR_SOURCE27 applied' not in raw
    pads=[r for r in hand if r['grip']=='3' and r['visible']=='1']
    banks=[float(r['turn']) for r in pads]
    assert min(banks)<-.25 and max(banks)>.25
    # The menu covers the central lake. Between the last menu and the first
    # turquoise underwater frame, count every frame interval, including holds.
    sky=image[:,10:29,14:78,:].mean(axis=(1,2))
    middle=image[:,38:60,36:60,:].mean(axis=(1,2))
    wet=(sky[:,0]<90)&(sky[:,1]-sky[:,0]>52)&(sky[:,2]>105)
    panel=(middle[:,0]<66)&(middle[:,1]<94)&(sky[:,0]>110)
    first=np.flatnonzero((t>17)&wet)[0]
    last=np.flatnonzero((t<t[first])&panel)[-1]
    assert t[last]>17 and t[first]>t[last] and wet[first:].mean()>.90
    assert panel[max(0,last-8):last+1].mean()>.7
    print(tag,'last menu',t[last],'first water',t[first],'gap ms',round(1e3*(t[first]-t[last])))
    def event(needle):
        stamp,=re.findall(r'^\[([\d.:-]+)\].*?'+needle,raw,flags=re.M)
        return datetime.datetime.strptime(stamp,'%Y.%m.%d-%H.%M.%S:%f')
    # Unlike a screenrecord file, the application clock also advances while
    # no frames are delivered, including the long map reset in S19.
    decision_ms=round((event(r'XR_REPLAY \d+ guided=0 segment=Underwater start=X=18324')-event(r'XR_CHOICE page=10 index=3')).total_seconds()*1000)
    print(tag,'choice to underwater game state',decision_ms,'ms')
    views=re.findall(r'XR_VIEWS left=(\d+x\d+)',raw)
    assert views[0]==views[-1]=='1536x1536'
    same=int('SPACE_ARRIVE stop=17 map_reused=1 underwater=1 reduced=1' in raw)
    costs=re.findall(r'SPACE_ARRIVE .+game_ms=(\S+)',raw)
    assert not same or (len(views)==1 and len(costs)==1)
    pools=re.findall(r'XR_POOL29 frame=(\d+) stage=(\S+) limit=(\d+) need=(\d+) over=(\d+) fixed_kib=(\d+) streamed_kib=(\d+)',raw)
    assert any(p[1]=='Menu' for p in pools) and all(int(p[4])==0 for p in pools)
    return ([tag,app['version'],len(pads),min(banks),max(banks),max(float(p['pitch']) for p in pads),same,'/'.join(views),t[last],t[first],
             round(1e3*(t[first]-t[last]),2),costs[0] if costs else '',decision_ms,hashlib.sha256(movie.read_bytes()).hexdigest(),app['sha256']],
             [[tag,*p] for p in pools])


def main():
    p=argparse.ArgumentParser()
    p.add_argument('current')
    p.add_argument('--previous',default='S19')
    a=p.parse_args()
    assert all(t.isalnum() for t in (a.current,a.previous))
    out=root/'Analysis'/a.current
    before,oldPool=analyze(a.previous)
    after,newPool=analyze(a.current)
    assert before[6]==0 and after[6]==1
    save(out,'CabinTravel.csv','tag version grip_samples turn_min turn_max pitch_max reused eye_sizes last_menu_s first_reef_s frame_gap_ms game_thread_ms choice_to_underwater_ms video_sha256 apk_sha256'.split(),[before,after])
    save(out,'CabinPool.csv','tag frame stage limit_bytes required_bytes over_bytes fixed_kib streamed_kib'.split(),oldPool+newPool)


if __name__=='__main__':
    main()
