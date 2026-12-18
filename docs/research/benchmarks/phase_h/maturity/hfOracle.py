"""Independent small partitions and large singleton fixture. No label-order assumption."""
from pathlib import Path
import csv, numpy as np
d=Path(__file__).parent
_,big,small=list(csv.reader((d/'hfLargeFixed.log').read_text(encoding='utf-8-sig').splitlines()))
rows=[]
def check(case,key,a,b):
    absolute=np.max(np.abs(np.array(a)-np.array(b)))
    scale=np.max(np.abs(b))
    rows.append([case,key,absolute,absolute/scale if scale else '',absolute<=1e-12*max(1,scale)])
def validate(case,x,y,centers,w):
    # Recompute means and objective from assignments. Tie order is irrelevant.
    means=np.array([x[y==g].mean(axis=0) for g in range(len(centers))])
    costs=((x[:,None]-means)**2).sum(2)
    own=costs[np.arange(len(x)),y]
    check(case,'center',centers,means)
    check(case,'nearest excess',own-costs.min(1),0)
    check(case,'objective',float(w),own.sum())
x=np.column_stack((np.arange(100000)%11-5,np.full(100000,4))).astype(float)
x[0,0]+=10000
x=np.delete(x,7,axis=0)
assert len(x)==int(big[1])
centers=np.array(big[5:],float).reshape(-1,2)
y=np.full(len(x),centers[:,0].argmin())
y[0]=centers[:,0].argmax()
validate('large',x,y,centers,big[2])
check('large','total',float(big[3]),((x-x.mean(0))**2).sum())
check('large','between',float(big[4]),((centers[y]-x.mean(0))**2).sum())
seed=3980791681
a=[]
for _ in range(36):
    seed=(seed*1664525+1013904223)%2**32
    a.append(seed>>28)
assert int(small[1])>0
validate('repaired',np.array(a).reshape(-1,2),np.array(small[3:21],int),np.array(small[21:],float).reshape(-1,2),small[2])
with (d/'hfClusterErrors.csv').open('w',newline='') as out:
    f=csv.writer(out)
    f.writerow(['case','quantity','absolute','relative','pass'])
    f.writerows(rows)
print(rows)
assert all(r[-1] for r in rows)
