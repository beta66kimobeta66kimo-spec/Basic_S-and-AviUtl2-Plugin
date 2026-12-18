"""Summarize portable_smoke resources.csv. No extrapolation beyond measured time."""
import csv, math, statistics, sys
from pathlib import Path
src,dest=map(Path,sys.argv[1:3])
with src.open(encoding='utf-8-sig') as f:
    records=list(csv.DictReader(f))
if not records:raise ValueError('Empty stream')
def number(row,key):return float(row[key])
def duration(a,b):return number(b,'elapsed_ms')-number(a,'elapsed_ms')
def one_core(a,b):
    return (number(b,'cpu_ms')-number(a,'cpu_ms'))*100/duration(a,b)
idle=[]
for a,b in zip(records,records[1:]):
    if a['command']==b['command']=='0' and duration(a,b)>=2900:
        idle.append([b['elapsed_ms'],duration(a,b),one_core(a,b),*[b[k] for k in 'private working peak_ws gdi user handles threads'.split()]])
with dest.with_suffix('.idle.csv').open('w',newline='') as f:
    out=csv.writer(f)
    out.writerow('elapsed_ms gap_ms process_cpu_pct_one_logical_core private working peak_ws gdi user handles threads'.split())
    out.writerows(idle)
with dest.with_suffix('.summary.csv').open('w',newline='') as f:
    out=csv.writer(f)
    out.writerow('command n p50_ms p95_ms maximum_ms first_private last_private max_private peak_ws max_gdi max_user max_handles max_threads'.split())
    for key in ['all',*sorted(set(r['command'] for r in records))]:
        rows=[r for r in records if key=='all' or r['command']==key]
        n=len(rows)
        v=sorted(number(r,'send_dwm_ms') for r in rows)
        out.writerow([key,n,v[math.ceil(n*.50)-1],v[math.ceil(n*.95)-1] if n>=30 else '',v[-1],rows[0]['private'],rows[-1]['private'],*[max(int(r[k]) for r in rows) for k in 'private peak_ws gdi user handles threads'.split()]])
print(src.name,len(records),'seconds',duration(records[0],records[-1])/1000,'CPU% of one logical core',round(one_core(records[0],records[-1]),2))
if idle:print('idle intervals',len(idle),'median CPU%',statistics.median(r[2] for r in idle),'first',idle[0],'last',idle[-1])
