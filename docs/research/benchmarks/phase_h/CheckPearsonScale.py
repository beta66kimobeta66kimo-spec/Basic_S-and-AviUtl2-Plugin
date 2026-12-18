"""Run from root after building Release ExploratoryStatisticsTests."""
import csv
from decimal import Decimal as D, getcontext
from pathlib import Path
import subprocess
getcontext().prec = 100
raw = subprocess.check_output(['build_pr120/Release/ExploratoryStatisticsTests.exe','--scale'], text=True)
rows = []
for line in raw.splitlines():
    s, negative, mixed = map(float, line.split(','))
    for x, y, actual in (([-s,0,s],[s,0,-s],negative),([s,2*s,3*s,4*s],[3,2,7,5],mixed)):
        # Unscaled raw-moment identity on the actual binary64 inputs.
        a,b = list(map(D,x)),list(map(D,y))
        def cross(u,v):
            return len(u)*sum(i*j for i,j in zip(u,v))-sum(u)*sum(v)
        expected = cross(a,b)/(cross(a,a)*cross(b,b)).sqrt()
        err = abs(D(actual)-expected)
        rows.append((x,y,actual,expected,err,err/abs(expected),err<D("1e-13")))
with Path(__file__).with_name('pearsonScale.csv').open('w',newline='') as f:
    w=csv.writer(f)
    w.writerow(['x','y','actual','reference','absolute','relative','pass'])
    w.writerows(rows)
print(len(rows),max(r[4] for r in rows))
assert len(rows)==8 and all(r[-1] for r in rows)
