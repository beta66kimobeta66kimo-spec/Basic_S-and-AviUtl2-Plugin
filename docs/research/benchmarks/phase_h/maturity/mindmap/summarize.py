"""Local benchmark summary, Python standard library. Sample 0 is warm-up."""
import csv, sys, statistics, math
from pathlib import Path
base = Path(__file__).resolve().parent
with (base / "summary.csv").open("w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["run","nodes","operation","n","dispatch50","dispatch95","paint50","paint95","fence50","fence95","fenceMax","cpuMeanMs","maxWS","minGDI","maxGDI","minHandles","maxHandles"])
    for run in sys.argv[1:]:
        with (base / (run+".csv")).open() as src:
            raw=list(csv.DictReader(src))
        assert all(int(r["dwm_hr"])==0 for r in raw)
        for size in (10,100,500,1000):
            for op in ("pan","drag","dock","resize","selectAll","zoomPair"):
                rows=[r for r in raw if r["operation"]==op and int(r["nodes"])==size and int(r["sample"])>0]
                assert sorted(int(r["sample"]) for r in rows)==list(range(1,31))
                def vals(k):
                    return sorted(float(r[k]) for r in rows)
                line=[run,size,op,len(rows)]
                for col in ("dispatch_ms","paint_return_ms","fence_ms"):
                    a=vals(col)
                    line.extend([round(statistics.median(a),3),round(a[math.ceil(.95*len(a))-1],3)])
                line.extend([max(a),round(statistics.mean(vals("cpu_ms")),3),int(max(vals("working_bytes")))])
                for k in ("gdi","handles"):
                    line.extend([int(min(vals(k))),int(max(vals(k)))])
                w.writerow(line)
