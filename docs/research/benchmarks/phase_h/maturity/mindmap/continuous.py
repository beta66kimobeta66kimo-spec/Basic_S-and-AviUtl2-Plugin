"""Run from this directory or pass this script to Python 3 after both native traces."""
import csv, math, statistics as stats
from pathlib import Path
base=Path(__file__).parent
def pct(a):
    return round(stats.median(a),3), round(sorted(a)[math.ceil(.95*len(a))-1],3), round(max(a),3)
with (base/'continuous.csv').open('w',newline='') as out:
    w=csv.writer(out)
    w.writerow(['run','nodes','action','n']+[k+'_'+p for k in ('dispatch','paint','fence','interval') for p in ('p50','p95','max')]+['over16_67','over33_33','cpu_ms','peakWS','gdiMin','gdiMax','handlesMin','handlesMax'])
    for tag in ('heldBefore','heldAfter'):
        rows=list(csv.DictReader((base/(tag+'.csv')).open()))
        assert len(rows)==976
        for size in ('10','100','500','1000'):
            for action in ('panHeld','dragHeld','wheel','tools'):
                series=[r for r in rows if r['nodes']==size and r['operation']==action and int(r['sample'])]
                assert [int(r['sample']) for r in series]==list(range(1,61))
                assert all(int(r['height'])>0 and int(r['paints'])>0 and not int(r['dwm_hr']) for r in series)
                def col(k):return [float(r[k]) for r in series]
                values=[tag,size,action,len(series)]
                for k in ('dispatch_ms','paint_return_ms','fence_ms','interval_ms'):values.extend(pct(col(k)))
                gaps=col('interval_ms')
                values.extend([sum(v>t for v in gaps) for t in (1000/60,1000/30)])
                values.extend([sum(col('cpu_ms')),int(max(col('peak_bytes')))])
                for k in ('gdi','handles'):values.extend([int(min(col(k))),int(max(col(k)))])
                w.writerow(values)
