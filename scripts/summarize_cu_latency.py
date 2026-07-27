#!/usr/bin/env python3
from __future__ import annotations
import argparse, csv, statistics
from pathlib import Path

def pct(xs: list[float], p: float) -> float:
    xs=sorted(xs)
    return xs[min(len(xs)-1, max(0, round((len(xs)-1)*p)))]

def rate(data, *names):
    for name in names:
        if data and name in data[0]:
            return sum(int(float(r.get(name,0) or 0)) for r in data)/len(data)
    return 0.0

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument('files',nargs='+',type=Path)
    ap.add_argument('-o','--output',type=Path,default=Path('cu_latency_summary.csv'))
    a=ap.parse_args()
    rows=[]
    for path in a.files:
        with path.open(newline='',encoding='utf-8') as f:
            data=list(csv.DictReader(f))
        xs=[float(r['elapsed_us']) for r in data if r.get('elapsed_us') not in (None,'')]
        if not xs:
            continue
        rows.append({
            'file':str(path),'n':len(xs),'mean_us':statistics.fmean(xs),
            'p50_us':pct(xs,.50),'p95_us':pct(xs,.95),'p99_us':pct(xs,.99),'max_us':max(xs),
            'fallback_rate':rate(data,'fallback'),
            'incomplete_rate':rate(data,'incomplete'),
            'deadline_violation_rate':rate(data,'deadline_violation','timed_out'),
            'changed_rate':rate(data,'changed'),
            'mean_mandatory':statistics.fmean(float(r.get('mandatory',0) or 0) for r in data),
            'mean_eligible_total':statistics.fmean(float(r.get('eligible_total',r.get('eligible',0)) or 0) for r in data),
            'mean_kept':statistics.fmean(float(r.get('kept',0) or 0) for r in data),
        })
    if not rows:
        raise SystemExit('No non-empty selector CSV files were found.')
    a.output.parent.mkdir(parents=True,exist_ok=True)
    with a.output.open('w',newline='',encoding='utf-8') as f:
        w=csv.DictWriter(f,fieldnames=rows[0].keys()); w.writeheader(); w.writerows(rows)
    print(a.output)
if __name__=='__main__': main()
