import numpy as np
import sys
x=np.array([[0,1],[1,1],[5,0],[12,2],[22,1]],dtype=float)
def sse(a):
    return ((x[a]-x[a].mean(axis=0))**2).sum()
for name,fn in [('single',np.min),('complete',np.max),('average',np.mean),('ward',None)]:
    sets=[[i] for i in range(len(x))]
    def dist(a,b):
        if fn is None:
            return np.sqrt(2*(sse(a+b)-sse(a)-sse(b)))
        return fn(np.linalg.norm(x[a,None,:]-x[b],axis=2))
    while len(sets)>1:
        h,i,j=min((dist(a,b),i,j) for i,a in enumerate(sets) for j,b in enumerate(sets) if i<j)
        sets[i]+=sets.pop(j)
        print(name,len(sets[i]),float(h),sets[i])
        if len(sys.argv)>1:
            if 'lines' not in globals():
                lines=iter(open(sys.argv[1]))
            size,value=next(lines).split(',')
            assert int(size)==len(sets[i]) and abs(float(value)-h)<=1e-12*max(1,h)
