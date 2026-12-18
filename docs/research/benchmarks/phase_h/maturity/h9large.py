"""Independent large correlation PCA oracle, regenerate deterministic LCG."""
from pathlib import Path
import csv
import numpy as np

root=Path(__file__).parent
results=[]
def rng(count):
    seed=17
    for _ in range(count):
        seed=(seed*1664525+1013904223)%(2**32)
        yield seed/2**32
def compare(key,actual,target):
    diff=np.max(np.abs(actual-target))
    scale=np.max(np.abs(target))
    threshold=1e-9*max(1,scale)
    results.append([n,p,key,diff,diff/scale,threshold,diff<=threshold])
def check():
    x=np.fromiter(rng(n*p),dtype=float,count=n*p).reshape(n,p)
    x-=x.mean(axis=0)
    x/=x.std(axis=0,ddof=1)
    # Independent symmetric LAPACK path, no production Jacobi code.
    w,b=np.linalg.eigh((x.T@x)/(n-1))
    w=w[::-1]
    b=b[:,::-1]
    v=np.array(load).reshape(p,p)
    sign=np.sign((v*b).sum(axis=0))
    compare('eigenvalues',np.array(e),w)
    compare('loadings',v*sign,b)
    compare('scores_3_rows',np.array(t).reshape(3,p)*sign,x[[0,n//2,-1]]@b)
    compare('orthogonal',v.T@v,np.eye(p))
    compare('rebuild',(x@v)@v.T,x)
n=0
for tag,*r in list(csv.reader((root/'h9reference.log').read_text(encoding='utf-8-sig').splitlines()))[1:]:
    if tag=='large':
        if n:check()
        n,p=map(int,r)
        e,load,t=[],[],[]
    else:{'t':t,'e':e,'v':load}[tag].append(float(r[0]))
check()
with (root/'h9large.csv').open('w',newline='') as f:
    out=csv.writer(f)
    out.writerow(['rows','p','metric','max_abs','relative_inf','limit','pass'])
    out.writerows(results)
print(np.__version__,len(results),[x for x in results if not x[-1]])
assert len(results)==20 and all(x[-1] for x in results)
