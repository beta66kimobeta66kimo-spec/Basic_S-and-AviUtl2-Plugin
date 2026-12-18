"""Reference matrix checks using NumPy plus independent pair counts and quadrature."""
import csv, math, statistics
from pathlib import Path
import numpy as np
root=Path(__file__).parent
source=Path.home()/'Downloads'/'Basic_S_Test_100000.csv'
array={key:[] for key in ('Age','Height_cm','Weight_kg')}
with source.open(encoding='utf-8-sig') as f:
    for row in csv.DictReader(f):
        for k in array:array[k].append(float(row[k]) if row[k] else math.nan)
array={k:np.array(v) for k,v in array.items()}
def rank(a):
    _,i,c=np.unique(a,return_inverse=True,return_counts=True)
    return (np.cumsum(c)-.5*c+.5)[i]
def kendall(a,b):
    order=np.argsort(a)
    _,starts,nx=np.unique(a[order],return_index=True,return_counts=True)
    _,y,ny=np.unique(b[order],return_inverse=True,return_counts=True)
    hist=np.zeros(len(ny),dtype=np.int64)
    score=0
    for start,count in zip(starts,nx):
        j=y[start:start+count]
        score+=int(np.sum(2*np.cumsum(hist)[j]-hist[j]-start))
        np.add.at(hist,j,1)
    def terms(c):
        return [sum(math.comb(int(x),k) for x in c) for k in (2,3)]
    x2,x3=terms(nx);y2,y3=terms(ny)
    n=len(a);m=math.comb(n,2)
    # t(t-1)(2t+5)=12*C(t,3)+18*C(t,2)
    var=(n*(n-1)*(2*n+5)-12*(x3+y3))/18-x2-y2+x2*y2/m+x3*y3/math.comb(n,3)
    return score/math.sqrt((m-x2)*(m-y2)),math.erfc(abs(score)/math.sqrt(2*var))
nodes,weights=np.polynomial.legendre.leggauss(96)
def integrate(l,r,n):
    u=(nodes+1)*(r-l)/2+l
    return (r-l)/2*np.dot(weights,np.exp((n-4)/2*np.log1p(-u*u/n)))
def reference(key,row):
    size,method=key
    a,b=[array[name][:size] for name in row[4:6]]
    mask=np.isfinite(a)&np.isfinite(b)
    a,b=a[mask],b[mask]; n=len(a)
    if method.startswith('kendall'):r,p=kendall(a,b)
    else:
        if method.startswith('spearman'):a,b=rank(a),rank(b)
        r=float(np.corrcoef(a,b)[0,1])
        p=integrate(abs(r)*math.sqrt(n),14,n)/integrate(0,14,n)
    result=[n,size-n,r,p]
    if method.startswith('pearson'):
        h=statistics.NormalDist().inv_cdf(.975)/math.sqrt(n-3)
        result.extend(math.tanh(math.atanh(r)+i*h) for i in (-1,1))
    return result
groups={}
with (root/'matrixV2.csv').open() as f:
    for row in csv.reader(f):groups.setdefault((int(row[0]),row[1]),[]).append(row)
assert len(groups)==9
checks=[]
with (root/'matrixV2-summary.csv').open('w',newline='') as f:
    out=csv.writer(f);out.writerow(['size','method','first_ms','warm_median_ms','warm_max_ms'])
    for key,rows in groups.items():
        assert len(rows)==18
        times=[float(r[3]) for r in rows[::3]]
        out.writerow([*key,times[0],statistics.median(times[1:]),max(times[1:])])
        expected=[reference(key,r) for r in rows[:3]]
        ps=sorted(v[3] for v in expected)
        for i,values in enumerate(expected):
            p=values[3]
            values.extend([min(1,3*p),min(1,max((3-j)*q for j,q in enumerate(ps) if q<=p)),
                           min(1,min(3*q/(j+1) for j,q in enumerate(ps) if q>=p))])
            row=rows[i]
            assert all(r[4:]==row[4:] for r in rows[i::3])
            fields=['n','excluded','r','p']+(['lo','hi'] if len(values)==9 else [])+['bonferroni','holm','bh']
            for name,actual,target in zip(fields,map(float,row[6:-4]+row[-3:]),values,strict=True):
                diff=abs(actual-target)
                tol=0 if name in ('n','excluded') else 2e-12 if name in ('r','lo','hi') else 2e-9
                checks.append([*key,*row[4:6],name,actual,target,diff,diff/abs(target) if target else '',tol,diff<=tol])
with (root/'matrixV2-reference.csv').open('w',newline='') as f:
    w=csv.writer(f);w.writerow('size method x y field actual reference absolute relative tolerance pass'.split());w.writerows(checks)
print(len(checks),max(r[7] for r in checks),[r for r in checks if not r[-1]][:2])
assert len(checks)==207 and all(r[-1] for r in checks)
