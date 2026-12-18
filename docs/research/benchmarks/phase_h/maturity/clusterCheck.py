"""Independent partition oracle via NumPy and enumeration of 1D interval splits."""
from pathlib import Path
import numpy as np
import itertools,csv
d=Path(__file__).parent
x=np.array([0,0,1,2,10,11,12,12.])
x=np.column_stack((x,x/2))
def cost(data):
    return ((data-data.mean(axis=0))**2).sum()
rows=[]
for line in csv.reader((d/'kmRef.log').read_text(encoding='utf-8-sig').splitlines()):
    k=int(line[0])
    w,t,b,s=map(float,line[1:5])
    centers=np.array(line[5:-8],dtype=float).reshape(k,2)
    labels=np.array(line[-8:],dtype=int)-1
    # These fixtures are sorted along a single line.
    optimal=min(sum(map(cost,np.split(x,split))) for split in itertools.combinations(range(1,8),k-1))
    loss=((x[:,None]-centers)**2).sum(axis=2)
    assigned=loss[np.arange(8),labels]
    assert np.allclose(assigned,loss.min(axis=1)) and len(set(labels))==k
    means=np.array([x[labels==i].mean(axis=0) for i in range(k)])
    metrics={'within':(w,assigned.sum()),'optimum_on_fixture':(w,optimal),'total':(t,cost(x)),
             'between':(b,((means[labels]-x.mean(axis=0))**2).sum()),'centers':(centers,means)}
    if k>1:
        distances=np.linalg.norm(x[:,None]-x,axis=2)
        silhouettes=[]
        for i,g in enumerate(labels):
            same=np.flatnonzero((labels==g)&(np.arange(8)!=i))
            a=distances[i,same].mean() if len(same) else 0
            other=min(distances[i,labels==j].mean() for j in range(k) if j!=g)
            silhouettes.append((other-a)/max(a,other) if len(same) else 0.)
        metrics['silhouette']=(s,np.mean(silhouettes))
    for name,(actual,ref) in metrics.items():
        err=np.max(np.abs(actual-ref))
        den=np.max(np.abs(ref))
        rows.append([k,name,err,err/den if den else 'undefined',err<=1e-12*max(1,den)])
with (d/'clusterErrors.csv').open('w',newline='') as f:
    out=csv.writer(f)
    out.writerow(['k','metric','abs','relative','pass']);out.writerows(rows)
print(len(rows),max(r[2] for r in rows))
assert len(rows)==17 and all(r[-1] for r in rows)
