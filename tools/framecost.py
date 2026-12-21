"""Compare frame-time CSVs from matched GRID runs. All intervals are in ms."""
import argparse
import csv
import json
import math
from pathlib import Path
from statistics import fmean, median

def load(path, column=None):
    with Path(path).open(encoding="utf-8-sig", newline="") as stream:
        rows = csv.DictReader(stream)
        names = rows.fieldnames or []
        key = column or next((c for c in ("MsBetweenPresents", "FrameTime", "frametime_ms") if c in names), None)
        if not key or key not in names:
            raise ValueError("Choose an interval column in milliseconds with --column.")
        values, apps, chains = [], set(), set()
        for line, row in enumerate(rows, 2):
            for name, owners in (("Application",apps),("SwapChainAddress",chains)):
                if row.get(name):
                    owners.add(row[name])
            try:
                ms = float(row[key])
            except (TypeError, ValueError):
                raise ValueError(f"Invalid interval on CSV line {line}") from None
            if not math.isfinite(ms) or ms <= 0:
                raise ValueError(f"Non-positive or non-finite interval on CSV line {line}")
            values.append(ms)
    if len(apps)>1 or len(chains)>1:
        raise ValueError("Filter to one application and one swap chain before comparison.")
    if len(values)<100:
        raise ValueError("At least 100 valid frame times per capture are required.")
    return values

def metrics(times):
    ordered = sorted(times)
    n = len(ordered)
    slow = ordered[-math.ceil(n*.01):]
    return dict(frames=n, seconds=sum(ordered)/1000, mean_ms=fmean(ordered),
                median_ms=median(ordered), p99_ms=ordered[math.ceil(n*.99)-1],
                average_fps=1000/fmean(ordered), one_percent_low_fps=1000/fmean(slow))

def delta(a,b):
    return dict(fps_lost_pct=100*(1-b["average_fps"]/a["average_fps"]),
                extra_ms=b["mean_ms"]-a["mean_ms"],
                p99_extra_ms=b["p99_ms"]-a["p99_ms"])

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--pair",nargs=2,action="append",metavar=("BASE","MOD"),required=True)
    p.add_argument("--column",help="Frame interval field in milliseconds")
    p.add_argument("--scene",required=True,help="Track, camera and conditions")
    args=p.parse_args()
    pairs=[]
    for a,b in args.pair:
        if Path(a).samefile(b):
            p.error("Provide two different files.")
        base,mod=[metrics(load(f,args.column)) for f in (a,b)]
        pairs.append(dict(base=base,mod=mod,**delta(base,mod)))
    summary={k:median(row[k] for row in pairs) for k in ("fps_lost_pct","extra_ms","p99_extra_ms")}
    print(json.dumps(dict(scene=args.scene,pairs=pairs,median_of_paired_deltas=summary),indent=2))

if __name__=="__main__":
    main()
