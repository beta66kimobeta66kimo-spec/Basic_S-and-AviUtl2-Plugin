"""Nearest-rank latency summaries. Run after the native drivers."""
from pathlib import Path
from math import ceil
import csv
root=Path(__file__).parent
def records(f):
    return list(csv.reader(f.read_text(encoding='utf-8-sig').splitlines()))
def record(name,phase,v):
    x=sorted(float(t) for t in v)
    if x: out.writerow([name,phase,len(x),x[ceil(len(x)/2)-1],x[ceil(len(x)*.95)-1] if len(x)>=20 else '',x[-1]])
with (root/'hfMeasured.csv').open('w',newline='') as fp:
    out=csv.writer(fp)
    out.writerow(['fixture','boundary_ms','n','p50','p95','max'])
    for f in sorted(root.glob('hfWarm*.log')):
        if f.stem in ('hfWarm100000x32','hfWarm100000x12'):continue # original 1M limit, no distributions
        rows=records(f)
        a=[r for r in rows if r and r[0]=='mode']
        assert len(a)==97
        for i,phase in enumerate(['command','paint','dwm'],2):
            record(f.stem,'first.overview.'+phase,[a[0][i]])
            for j,key in enumerate(['overview','ECDF','table']):
                record(f.stem,key+'.'+phase,[row[i] for row in a[7+j::3]])
    for mb in [34,128]:
        record(str(mb),'import.dwm',[records(f)[-1][0] for f in sorted(root.glob('hfImport%d-*.log'%mb))])
    for f in [root/'hfBoardTrace.log',root/'hfReturn2.log',root/'hfLatestCross.log']:
        if not f.exists(): continue
        a=[r for r in records(f) if r and r[0]=='cross']
        for j,phase in enumerate(['dispatch','ready.paint','dwm'],4):
            for name,subset in [('cold',a[:3]),('warm',a[3:33]),('updated',a[33:])]:
                record(f.stem,name+'.'+phase,[r[j] for r in subset])

    f=root/'hfLatestLife.log'
    if f.exists():
        rows=records(f)
        for name in ['data-pad','pad-data','board-vis','vis-data','data-board']:
            a=[r for r in rows if r and r[:2]==['extra',name]]
            for j,phase in enumerate(['dispatch','dwm'],2):
                record(name,phase,[r[j] for r in a[1:]])
        for name in ['resize','sizing']:
            record(name,'dwm',[r[2] for r in rows if r and r[0]==name])
