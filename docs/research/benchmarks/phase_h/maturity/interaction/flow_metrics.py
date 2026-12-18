"""Summarize hMapFlow native samples without changing older runs."""
import csv
import math
from pathlib import Path

root = Path(__file__).parent
def rows(run, action):
    with (root / (run + '.log')).open(encoding='utf-8-sig') as source:
        return [r for r in csv.reader(source) if r and r[0] == action]

def measure(name, values, n):
    a = sorted(map(float, values))
    assert len(a) == n, (name, len(a))
    out.writerow([name, n, a[math.ceil(.5*n)-1], a[math.ceil(.95*n)-1], a[-1]])

with (root / 'flow_metrics.csv').open('w', newline='') as f:
    out = csv.writer(f)
    out.writerow(['action','n','p50_ms','p95_ms','max_ms'])
    for action,n in [('resize',20),('sizing',30)]:
        measure(action,[r[2] for r in rows('flowLife',action)],n)
    for action in ['board-vis','vis-data','data-pad','pad-data','data-board']:
        runs = [r for r in rows('flowLife','extra') if r[1]==action][1:]
        assert all(r[4]=='0' for r in runs)
        measure(action,[r[3] for r in runs],40)
    cross = rows('flowReturn','cross')
    assert len(cross)==34 and all(r[8]=='0' for r in cross)
    measure('warm-return',[r[6] for r in cross[3:33]],30)
    measure('two-drags',[r[3] for r in rows('railGrid','range')[1:]],100)
    paired = rows('railGrid','paired')
    assert all(r[6]=='0' for r in paired)
    for away,scope in enumerate(['origin','scrolled']):
        for key,action in enumerate(['all','clear']):
            measure(scope+'-'+action,[r[5] for r in paired if int(r[3]) and
                int(r[2])==key and (int(r[1])%4 in (1,2))==away],100)
