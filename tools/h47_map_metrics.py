"""Read BASICS_MAP_CONTINUOUS native test records and write one line per node count and gesture."""
import csv
import math
import sys
from pathlib import Path

with Path(sys.argv[1]).open(encoding='utf-8-sig') as f:
    data = list(csv.DictReader(f))
if len(data) != 4*4*61:
    raise SystemExit('Incomplete or unexpected map run')
out = csv.writer(sys.stdout, lineterminator='\n')
out.writerow('nodes operation n dispatch_p95_ms fence_p95_ms interval_p50_ms interval_p95_ms max_interval_ms over16_67 over33_33 cpu_sum_ms peak_bytes max_gdi max_handles'.split())
for size in (10,100,500,1000):
    for op in ('panHeld','dragHeld','wheel','tools'):
        rows = [r for r in data if int(r['nodes']) == size and r['operation'] == op]
        if [int(r['sample']) for r in rows] != list(range(61)) or any(int(r['dwm_hr']) for r in rows):
            raise SystemExit((size, op))
        def series(key):
            vals = sorted(float(r[key]) for r in rows[1:])
            if not all(math.isfinite(v) and v >= 0 for v in vals):
                raise ValueError(key)
            return vals
        t = series('interval_ms')
        out.writerow([size,op,60,series('dispatch_ms')[56],series('fence_ms')[56],t[29],t[56],t[-1],
                      sum(x>16.67 for x in t),sum(x>33.33 for x in t),round(sum(series('cpu_ms')),3),
                      *(int(series(key)[-1]) for key in ('peak_bytes','gdi','handles'))])
