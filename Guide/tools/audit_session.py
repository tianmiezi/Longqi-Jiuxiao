"""Recalculate the aggregate frame report from one PICO emulator session."""
from __future__ import annotations
import argparse, csv, json, re
from pathlib import Path
from collections import defaultdict
import flight_report as stats


def check(condition, msg):
    if not condition:
        raise ValueError(msg)


def read(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def collect(run, expected, hz):
    hz=stats.check(hz,"target Hz")
    d=read(run/("continuous.json" if (run/"continuous.json").exists() else "summary.json"))
    app=read(expected)
    check(d["version_code"]==app["code"],"Version mismatch")
    check(d["apk_sha256"].lower()==app["apk_sha256"].lower(),"APK digest mismatch")
    check(d["same_process"] and not d["faults"],"Process changed or fatal log entry")
    with (run/"heartbeat.csv").open(encoding="utf-8-sig",newline="") as f:
        h=list(csv.DictReader(f))
    check(h and len(h)==d["active_samples"],"Heartbeat count mismatch")
    check(all(x["active"]=="1" and x["advancing"] in ("0","1") for x in h),"Lost foreground or invalid sample")
    check(abs(float(h[-1]["elapsed_s"])-d["wall_s"])<.1,"Duration mismatch")
    times=[float(x["elapsed_s"]) for x in h]
    check(all(a<b for a,b in zip(times,times[1:])),"Non-monotonic samples")
    check(int(h[-1]["finished"])==len(d["routes"])==len(d["csv"])>=2,"Finish count mismatch")
    check(all(int(row[1])==127 for row in d["routes"]),"Incomplete route")
    check(sorted(x.name for x in run.glob("lap-*.csv"))==[x[0] for x in d["csv"]],"Unexpected laps")
    windows,combined=[],[]
    by_segment=defaultdict(list)
    peaks=[]
    for i,(name,length) in enumerate(d["csv"],1):
        check(name==f"lap-{i:02}.csv","Invalid sequence")
        path=run/name
        result=stats.summarize(path,hz,"emulator",app["version"],"full-loop")
        check(result["total"]["n"]==length,"Incomplete intervals")
        windows.append(dict(lap=i,sha256=result["sha256"],**result["total"]))
        for segment,ms in stats.read_frames(path):
            combined.append(ms)
            by_segment[segment].append(ms)
        peaks.extend(dict(lap=i,**v) for v in result["largest_intervals"])
    def metrics(samples):
        return stats.metrics(samples,1000./hz)
    summary=dict(target_hz=hz,total=metrics(combined),after_first=metrics(combined[windows[0]["n"]:]),
                 segments={k:metrics(v) for k,v in by_segment.items()},
                 max_sample_gap_s=round(max(b-a for a,b in zip(times,times[1:])),2),
                 advanced=sum(x["advancing"]=="1" for x in h),
                 worst=sorted(peaks,key=lambda x:x['dt_ms'],reverse=True)[:8])
    return {"performance.json":summary,"windows.json":windows}


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("session",type=Path)
    parser.add_argument("--expect",type=Path,required=True,help="verify_release.py JSON")
    parser.add_argument("--hz",type=float,default=60)
    parser.add_argument("--out",type=Path,help="Write a new directory, or omit to verify existing reports")
    a=parser.parse_args()
    results=collect(a.session,a.expect,a.hz)
    if a.out:
        a.out.mkdir(parents=True,exist_ok=False)
    for name,obj in results.items():
        if a.out:
            (a.out/name).write_text(json.dumps(obj,indent=2,ensure_ascii=False)+"\n",encoding="utf-8")
        else:
            check(read(a.session/name)==obj,"Report mismatch: "+name)
    print(json.dumps(results["performance.json"]["total"],indent=2))


if __name__=="__main__":
    main()
