#!/usr/bin/env python3
"""Read the UE XRFrames CSV files offline. No device access or network activity."""
from __future__ import annotations
import argparse, csv, hashlib, json, math, statistics
from collections import defaultdict
from pathlib import Path


def check(value, name):
    try:
        x = float(value)
    except (ValueError, TypeError) as exc:
        raise ValueError(f"Invalid {name}") from exc
    if not math.isfinite(x) or x <= 0:
        raise ValueError(f"Expected positive, finite {name}")
    return x


def read_frames(path):
    with path.open("r", encoding="utf-8-sig", newline="") as stream:
        rows = csv.DictReader(stream)
        if rows.fieldnames != ["segment", "dt_ms"]:
            raise ValueError("Expected exact UE header segment,dt_ms")
        output = []
        for row in rows:
            name = (row["segment"] or "").strip()
            if None in row or not name or name == "ALL" or len(name) > 80:
                raise ValueError(f"Invalid segment on line {rows.line_num}")
            dt = check(row["dt_ms"], f"dt_ms on line {rows.line_num}")
            output.append((name, dt))
    if not output:
        raise ValueError("No frame intervals")
    return output


def quantile(v, p):
    # Inclusive linear interpolation at (n-1)p, like numpy's default.
    ix = (len(v)-1)*p
    i = int(ix)
    return v[i]+(ix-i)*(v[min(i+1, len(v)-1)]-v[i])


def metrics(ms, period):
    ordered = sorted(ms)
    total = math.fsum(ms)
    n = len(ms)
    return dict(n=n, seconds=round(total/1000, 4), fps=round(n*1000/total, 3),
                p50_ms=round(quantile(ordered, .5), 4),
                p95_ms=round(quantile(ordered, .95), 4),
                p99_ms=round(quantile(ordered, .99), 4),
                max_ms=round(ordered[-1], 4),
                over_budget=sum(x > period for x in ms),
                over_two_periods=sum(x > period*2 for x in ms),
                over_100ms=sum(x > 100 for x in ms),
                short_sample=(n < 120 or total < 2000))


def summarize(path, hz, platform, build, route):
    hz = check(hz, "target Hz")
    data = read_frames(path)
    groups = defaultdict(list)
    elapsed = 0.
    spikes = []
    for i, (key, dt) in enumerate(data):
        groups[key].append(dt)
        spikes.append((dt, i, elapsed))
        elapsed += dt
    peak = []
    for dt, i, start in sorted(spikes, reverse=True)[:8]:
        peak.append(dict(row=i+2, at_s=round(start/1000, 4), dt_ms=dt,
                         segment=data[i][0], before=data[i-1][0] if i else None,
                         after=data[i+1][0] if i+1<len(data) else None))
    return dict(schema=1, platform=platform, build=build, route=route,
                target_hz=hz, budget_ms=round(1000/hz, 5),
                sha256=hashlib.sha256(path.read_bytes()).hexdigest(),
                total=metrics([dt for _,dt in data], 1000/hz),
                segments={k:metrics(v,1000/hz) for k,v in groups.items()},
                largest_intervals=peak)


def estimate(reference, candidate, target):
    """Per-segment p95 ratio from paired runs, never a device FPS claim."""
    if len(reference)<2:
        raise ValueError("Need at least two independent host / physical pairs")
    if candidate["platform"] != "host":
        raise ValueError("Candidate must be a host capture")
    used = {candidate["sha256"]}
    ratios = defaultdict(list)
    for host, real in reference:
        if host["platform"]!="host" or real["platform"]!=target:
            raise ValueError("Calibration requires host and requested physical platform")
        if (host["build"]!=real["build"] or
            not (host["route"]==real["route"]==candidate["route"]) or
            not (host["target_hz"]==real["target_hz"]==candidate["target_hz"])):
            raise ValueError("Mismatched build, route or budget")
        for run in (host, real):
            if run["sha256"] in used:
                raise ValueError("Repeated measurement, or candidate leaked into calibration")
            used.add(run["sha256"])
        for name in host["segments"].keys() & real["segments"].keys():
            x, y = host["segments"][name], real["segments"][name]
            if not (x["short_sample"] or y["short_sample"]) and x["p95_ms"]>0:
                ratios[name].append(y["p95_ms"]/x["p95_ms"])
    out = {}
    for name, rec in candidate["segments"].items():
        v = ratios[name]
        if len(v)<2 or rec["short_sample"]:
            out[name] = dict(pairs=len(v), status="insufficient")
        else:
            t = rec["p95_ms"]
            high = t*max(v)
            out[name] = dict(pairs=len(v), status="estimate",
                             p95_ms=round(t*statistics.median(v),3),
                             observed_range_ms=[round(t*min(v),3),round(high,3)],
                             worst_observed_margin_ms=round(1000/candidate["target_hz"]-high,3))
    return dict(schema=1, target=target, candidate_build=candidate["build"],
                route=candidate["route"], candidate_sha256=candidate["sha256"],
                basis=[(a["sha256"],b["sha256"]) for a,b in reference],
                note="Exploratory estimates. Observed spread is not a confidence interval or an FPS floor.",
                segments=out)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    modes = ap.add_subparsers(dest="mode", required=True)
    report = modes.add_parser("report")
    report.add_argument("csv", type=Path)
    report.add_argument("--platform", choices=["host","emulator","neo3","space-pro"], required=True)
    report.add_argument("--hz", type=float, required=True)
    report.add_argument("--build", required=True)
    report.add_argument("--route", required=True)
    pred = modes.add_parser("estimate")
    pred.add_argument("candidate", type=Path)
    pred.add_argument("--pair", nargs=2, action="append", required=True, type=Path, metavar=("HOST","DEVICE"))
    pred.add_argument("--target", choices=["neo3","space-pro"], required=True)
    for mode in (report,pred):
        mode.add_argument("--out", type=Path)
    args = ap.parse_args()
    def load(path):
        value=json.loads(path.read_text(encoding="utf-8-sig"))
        if value.get("schema")!=1 or "platform" not in value:
            raise ValueError("Use JSON produced by report")
        return value
    try:
        if args.mode=="report":
            result=summarize(args.csv,args.hz,args.platform,args.build,args.route)
        else:
            result=estimate([(load(x),load(y)) for x,y in args.pair],load(args.candidate),args.target)
        text=json.dumps(result,ensure_ascii=False,indent=2,allow_nan=False)
        if args.out:
            with args.out.open("x",encoding="utf8") as stream:
                stream.write(text+"\n")
        else:
            print(text)
    except (OSError,ValueError,KeyError,TypeError) as exc:
        ap.error(str(exc))


if __name__=="__main__":
    main()
