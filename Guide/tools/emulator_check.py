#!/usr/bin/env python3
"""Observe the running Space loop on a local PICO emulator. No device writes."""
from __future__ import annotations
import argparse, csv, datetime, hashlib, json, re, subprocess, time
from pathlib import Path

PACKAGE="com.longqi.jiuxiao.space"
ROOT="/sdcard/Android/data/"+PACKAGE+"/files/UnrealGame/WildCape/WildCape/Saved"
LOG=ROOT+"/Logs/WildCape.log"
CSV=re.compile(r'XR_CSV saved=.+/XRFrames/(XR_World-\d+-\d+-\d+.csv) count=(\d+)')
FINISH=re.compile(r'XR_FINISH level=XR_World t=([\d.]+) steps=(\d+) surface_seconds=([\d.]+)')
HEART=re.compile(r'(\[[0-9.:-]+\])\[.*?XR_NEO_FLIGHT n=(\d+) segment=(\w+) .*?free_mib=(\d+)')
FAULTS=("Fatal error","Assertion failed","XR_CHECK_FAIL","Unhandled Exception","Signal 11","GPU crashed","Out of device memory","Failed to compile Material")


def stamp():
    return datetime.datetime.now().astimezone().isoformat(timespec="seconds")


def require(condition,message):
    if not condition:
        raise RuntimeError(message)


def observe(adb,port,code,output,seconds):
    require(5554<=port<=5682 and port%2==0,"Select an even emulator port")
    require(0<seconds<=7200,"Use a bounded duration in seconds")
    target="emulator-"+str(port)
    def device(*args):
        return subprocess.check_output([str(adb),"-s",target,*args],timeout=150)
    def shell(command):
        return device("shell",command).decode("utf-8","replace").strip()
    def process():
        return tuple(sorted(shell("pidof "+PACKAGE).split()))
    require(shell("getprop ro.product.device")=="pico_spaceos_emulator_x86_64","Not the PICO OS emulator")
    require("versionCode="+str(code)+" " in shell("dumpsys package "+PACKAGE),"Version mismatch")
    install=shell("pm path "+PACKAGE).removeprefix("package:")
    require(re.fullmatch(r"/data/app/[\w.~/=-]+/com\.longqi\.jiuxiao\.space-[\w=-]+/base\.apk",install),"Unexpected package path")
    checksum=shell("sha256sum "+install).split()[0]
    require(re.fullmatch(r"[a-fA-F0-9]{64}",checksum),"Invalid device hash")
    initial=process()
    require(initial,"Launch the loop before starting the monitor")
    output.mkdir(exist_ok=False,parents=True)
    begin=time.monotonic()
    data=""
    while time.monotonic()-begin<100:
        data=shell("cat "+LOG)
        if HEART.search(data) and "XR_REPLAY 1 guided=1" in data:
            break
        time.sleep(1)
    require("XR_DEPART stop=6 " in data and "XR_READY level=XR_World" in data and
        "Initialized OpenXR on Pico XRRuntime" in data and "synthetic=0" in data and
        "XR_REPLAY 1 guided=1" in data and HEART.search(data),"Waiting for a valid guided start failed")
    eye=re.search(r"XR_VIEWS left=(\d+x\d+) right=(\d+x\d+)",data)
    require(eye,"Missing stereo eye dimensions")
    t0=stamp()
    start=time.monotonic()
    prev=None
    stalled=0
    seen={fn for fn,_ in CSV.findall(data)}
    before=len(FINISH.findall(data))
    files=[]
    n=0
    with (output/"heartbeat.csv").open("x",newline="",encoding="utf-8") as f:
        writer=csv.writer(f)
        writer.writerow(["elapsed_s","active","advancing","segment","finished","available_mib"])
        while True:
            require(process()==initial,"Process has changed")
            elapsed=time.monotonic()-start
            active=PACKAGE+"/" in shell("dumpsys window | grep mCurrentFocus=")
            text=shell("tail -n 600 "+LOG)
            matches=HEART.findall(text)
            require(matches,"Log heartbeat unavailable")
            current=matches[-1]
            live=current[:2]!=prev
            stalled=0 if live else stalled+1
            prev=current[:2]
            require(stalled<3 and active,"Lost focus or stalled heartbeat")
            for fn,count in CSV.findall(text):
                if fn in seen:
                    continue
                seen.add(fn)
                raw=device("exec-out","cat",ROOT+"/XRFrames/"+fn)
                require(raw.startswith(b"segment,dt_ms") and len(raw.splitlines())==int(count)+1,"Incomplete intervals")
                name="lap-%02d.csv"%(len(files)+1)
                (output/name).write_bytes(raw)
                files.append([name,int(count)])
                print("End marker",len(files),round(elapsed),name,count,flush=True)
            writer.writerow([round(elapsed,2),int(active),int(live),current[2],len(files),current[3]])
            f.flush()
            n+=1
            if elapsed>=seconds:break
            time.sleep(min(8.5,max(1.5,seconds-elapsed)))
    final=shell("cat "+LOG)
    routes=FINISH.findall(final)[before:]
    issues=[term for term in FAULTS if term in final]
    info=dict(start=t0,end=stamp(),wall_s=round(elapsed,2),same_process=process()==initial,
              active_samples=n,routes=routes,csv=files,faults=issues,apk_sha256=checksum,
              version_code=code,eyes=eye.groups())
    (output/"summary.json").write_text(json.dumps(info,indent=2)+"\n",encoding="utf-8")
    print(info["wall_s"],"seconds,",n,"checks,",len(routes),"finish markers")
    require(not issues and info["same_process"],"Check logs or process lifetime")
    require(len(routes)==len(files) and all(int(r[1])==127 for r in routes),"Incomplete stage evidence")
    if seconds>=1800:
        require(len(routes)>=3,"Too few traversals for a continuous run")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--adb",required=True,type=Path)
    parser.add_argument("--port",default=5580,type=int)
    parser.add_argument("--code",required=True,type=int)
    parser.add_argument("--seconds",default=1810,type=float)
    parser.add_argument("--out",required=True,type=Path)
    a=parser.parse_args()
    observe(a.adb,a.port,a.code,a.out,a.seconds)
