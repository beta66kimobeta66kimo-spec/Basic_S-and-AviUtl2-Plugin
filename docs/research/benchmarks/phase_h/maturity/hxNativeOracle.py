"""Check the four small H1 native archives embedded in one synthetic BSPJ.
Only for this fixture. No general-purpose project decoding or production writes.
"""
from pathlib import Path
import csv, struct, sys
import numpy as np
root=Path(__file__).resolve().parent
file=root/sys.argv[1]
raw=file.read_bytes()
x=np.loadtxt(root/'hx.csv',skiprows=1,usecols=(0,1,2),delimiter=',')
assert x.shape==(24,3)
def arrays(name):
    tag=struct.pack('<I',len(name))+name.encode()
    pos=0
    while (start:=raw.find(tag,pos))!=-1:
        pos=start+len(tag)
        def token():
            nonlocal pos
            length=struct.unpack_from('<I',raw,pos)[0]
            assert 0<length<=64
            pos+=4
            value=raw[pos:pos+length]
            pos+=length
            return value
        kind=int(token())
        assert kind in (1,2)
        dims=(int(token()),int(token())) if kind==2 else (-1,)
        n=int(token())
        assert 0<n<=128
        yield np.array([float(token()) for _ in range(n)]).reshape(dims)
def sse(a):
    return float(((x[a]-x[a].mean(0))**2).sum())
def height(a,b,method):
    if method=='ward':
        return np.sqrt(max(0,2*(sse(a+b)-sse(a)-sse(b))))
    d=np.linalg.norm(x[a,None,:]-x[b],axis=2)
    return {'single':np.min,'complete':np.max,'average':np.mean}[method](d)
def metric(tag,v,ref):
    err=abs(v-ref)
    out.writerow([method,tag,v,ref,err,err/abs(ref) if ref else '',1e-11+1e-11*abs(ref)])
    assert err<=1e-11+1e-11*abs(ref)
with open(file.with_suffix('.oracle.csv'),'x',newline='') as fp:
    out=csv.writer(fp)
    out.writerow(['method','check','actual','expected','absolute','relative','limit'])
    for num,(method,merges,labels,counts,pc) in enumerate(zip(
        ['single','complete','average','ward'],arrays('tree.merges'),arrays('row.hi.lo.cluster'),
        arrays('tree.counts'),arrays('cluster.pc'),strict=True)):
        groups={i:[i] for i in range(24)}
        assert merges.shape==(23,4) and labels.shape==(24,3)
        assert np.array_equal(labels[:,1],np.arange(1,25)) and np.all(labels[:,0]==0)
        assert np.array_equal(pc[:,2],np.arange(24))
        cut=None
        for i,(u,v,h,size) in enumerate(merges):
            # Compare the objective, allowing alternative tie breaking.
            lowest=min(height(a,b,method) for j,a in groups.items() for k,b in groups.items() if j<k)
            metric(f'minimum.{i}',h,lowest)
            a,b=groups.pop(int(u)),groups.pop(int(v))
            metric(f'chosen.{i}',h,height(a,b,method))
            assert len(a+b)==size
            groups[24+i]=a+b
            if (num%2 and h<=8) or (num%2==0 and len(groups)==3):
                cut={frozenset(g) for g in groups.values()}
        assert cut=={frozenset(np.flatnonzero(labels[:,2]==c)) for c in np.unique(labels[:,2])}
        assert np.array_equal(counts,np.bincount(labels[:,2].astype(int))[1:])
        u,s,_=np.linalg.svd(x-x.mean(axis=0),full_matrices=False)
        expected=u[:,:2]*s[:2]
        metric('pc.gram.max',np.max(abs(pc[:,:2]@pc[:,:2].T-expected@expected.T)),0.)
        print(method,len(cut),'clusters')
print('NumPy',np.__version__)
