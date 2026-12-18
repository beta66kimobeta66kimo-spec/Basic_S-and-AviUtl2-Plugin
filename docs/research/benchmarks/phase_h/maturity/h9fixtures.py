"""Write local deterministic synthetic CSVs into a new directory supplied by the caller."""
from pathlib import Path
import sys
out=Path(sys.argv[1])
out.mkdir(exist_ok=False)
for n,p in [(1000,5),(10000,12),(100000,12),(100000,32)]:
    seed=17
    with (out/f'pca{n}x{p}.csv').open('x',encoding='ascii') as f:
        print(','.join(f'V{i}' for i in range(p)),file=f)
        for i in range(n):
            row=[]
            for j in range(p):
                seed=(1664525*seed+1013904223)%2**32
                row.append(str(seed))
            print(','.join(row),file=f)

# Same dimensions, separate import-safe series under the 16 MiB parser limit.
seed=17
with (out/'compact100000x32.csv').open('x',encoding='ascii') as f:
    print(','.join(f'V{i}' for i in range(32)),file=f)
    for i in range(100000):
        row=[]
        for j in range(32):
            seed=(1664525*seed+1013904223)%2**32
            row.append(str(seed>>20))
        print(','.join(row),file=f)
