"""Paired local instrumentation. Arguments: before.exe after.exe new_output.csv."""
import csv, subprocess, io, sys, hashlib
from pathlib import Path
bins=[Path(s).resolve() for s in sys.argv[1:3]]
digests=[hashlib.sha256(p.read_bytes()).hexdigest() for p in bins]
expected=['base','construct','compute','publish','snapshot','refresh','restore','verify','released']
with Path(sys.argv[3]).open('x',encoding='utf8',newline='') as f:
    out=csv.writer(f)
    for i,n in enumerate([1000,10000,50000,100000]):
        for j,p in enumerate([1,5,12,32]):
            for k in ([0,1] if (i+j)%2==0 else [1,0]):
                run=subprocess.run([bins[k],str(n),str(p),'4'],capture_output=True,text=True,timeout=180,check=True)
                header,*rows=csv.reader(io.StringIO(run.stdout))
                if [a[3] for a in rows] != expected*4:raise ValueError(run.stdout[-260:])
                if f.tell()==0:out.writerow(['variant','probe_sha256',*header])
                for row in rows:out.writerow([('before','after')[k],digests[k],*row])
                f.flush()
                print(n,p,k,flush=True)
