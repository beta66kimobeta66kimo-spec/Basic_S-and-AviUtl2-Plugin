"""Compare actual H.9 results with NumPy LAPACK SVD, independent of Basic_S."""
import csv
import numpy as np
from pathlib import Path

root = Path(__file__).parent
records = []
def compare(kind, actual, ref, scale=1.):
    diff = np.max(np.abs(actual-ref))
    norm = np.max(np.abs(ref))
    limit = 2e-11*max(norm,scale)
    records.append([case,method,kind,diff,diff/norm if norm else 'undefined',limit,diff<=limit])

def validate():
    a = np.array(raw)
    original = a[:,0].reshape(n,3)
    rebuilt = a[:,1].reshape(n,3)
    centered = original-original[0]
    centered -= centered.mean(axis=0)
    if method=='pca.cor':
        centered /= centered.std(axis=0,ddof=1)
    u,s,vt = np.linalg.svd(centered,full_matrices=False)
    assert np.linalg.matrix_rank(centered)==k
    lam=s**2/(n-1)
    eigen,singular,ratio=np.array(eig).T
    compare('singular',singular,s)
    compare('eigen',eigen,lam)
    compare('ratio',ratio,lam/lam.sum())
    v=np.array(load).reshape(3,k)
    t=np.array(score).reshape(n,k)
    compare('orthogonal',v.T@v,np.eye(k))
    compare('subspace',v@v.T,vt[:k].T@vt[:k])
    compare('factorization',t@v.T,centered)
    compare('reconstruction',rebuilt,original)
    if case!='tied':
        signs=np.sign((vt[:k]*v.T).sum(axis=1))
        compare('loading',v*signs,vt[:k].T)
        compare('score',t*signs,u[:,:k]*s[:k])
    else:
        compare('score_projector',(t/s[:k])@(t/s[:k]).T,u[:,:k]@u[:,:k].T)
    if method=='pca.cor':
        compare('normalized_reconstruction',(rebuilt-original)/original.std(axis=0,ddof=1),np.zeros_like(original))

case=None
for tag,*rest in csv.reader((root/'h9oracle.log').read_text(encoding='utf-8-sig').splitlines()):
    if tag=='case':
        if case:validate()
        case,method,n,k=rest
        n,k=int(n),int(k)
        raw,eig,load,score=[],[],[],[]
    elif tag=='x':raw.append(list(map(float,rest)))
    elif tag=='eig':eig.append(list(map(float,rest)))
    elif tag=='v':load.append(float(rest[0]))
    elif tag=='t':score.append(float(rest[0]))
    else:raise ValueError(tag)
validate()
with (root/'h9errors.csv').open('w',newline='') as f:
    out=csv.writer(f)
    out.writerow(['case','method','metric','max_abs','relative_inf','limit','pass'])
    out.writerows(records)
bad=[x for x in records if not x[-1]]
print(np.__version__,len(records),bad[:6])
assert not bad
