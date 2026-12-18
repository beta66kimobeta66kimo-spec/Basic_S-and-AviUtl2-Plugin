"""Summarize synchronous command latency, not time to presentation."""
from pathlib import Path
import csv, math, sys, statistics
path = Path(__file__).with_name("switch-" + sys.argv[1] + ".txt")
lines = path.read_text(encoding="utf-8-sig").splitlines()
assert lines[-1].startswith("idle_5s_cpu_ms,")
rows = list(csv.DictReader(lines[next(i for i,v in enumerate(lines) if v.startswith("iteration,")):-1]))
assert len(rows) in (108,450)
with path.with_suffix(".csv").open("w", newline="") as stream:
    out = csv.writer(stream)
    out.writerow(["mode","warm_n","first_ms","p50_ms","p95_ms","max_ms"]+
                 [key+"_"+when for key in ("gdi","user","handles","working_set","private_bytes")
                  for when in ("first","last","peak")])
    for k,mode in enumerate(("40100","40101","40104")):
        group = rows[k::3]
        assert all(int(r["iteration"])==i and r["mode"]==mode for i,r in enumerate(group))
        ms = sorted(float(r["command_ms"]) for r in group[6:])
        stats = []
        for key in ("gdi","user","handles","working_set","private_bytes"):
            vals = [int(r[key]) for r in group]
            stats.extend([vals[0],vals[-1],max(vals)])
        out.writerow([mode,len(ms),group[0]["command_ms"],round(statistics.median(ms),4),
                      ms[math.ceil(len(ms)*.95)-1],ms[-1]]+stats)
print(lines[-1],rows[-1]["elapsed_ms"])
print(path.with_suffix(".csv").read_text())
