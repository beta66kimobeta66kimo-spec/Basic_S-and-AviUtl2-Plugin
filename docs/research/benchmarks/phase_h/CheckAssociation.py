"""Independent correlation checks. No individual source observations are written."""
import csv,math,statistics,subprocess,sys
from pathlib import Path
import numpy as np
exe=Path('build_pr120/Release/StatisticalEngineTests.exe')
path=Path(sys.argv[1]) if len(sys.argv)>1 else Path.home()/'Downloads/Basic_S_Test_100000.csv'
out=Path(__file__).parent
raw=subprocess.check_output([str(exe),'--association',str(path)],text=True)
(out/'h5-pairs.csv').write_text(raw)
columns={k:[] for k in ['Age','Height_cm','Weight_kg']}
with path.open(encoding='utf-8-sig') as f:
    for row in csv.DictReader(f):
        for k,v in columns.items():
            v.append(float(row[k]) if row[k] else math.nan)
columns={k:np.array(v) for k,v in columns.items()}
def ranks(a):
    _,inv,n=np.unique(a,return_inverse=True,return_counts=True)
    return (np.cumsum(n)-(n-1)/2)[inv]
# Integrate the symmetric Pearson null density (1-r²)^((n-4)/2).
# For the large samples use u=sqrt(n)*r and truncate beyond 14 SD.
nodes,weights=np.polynomial.legendre.leggauss(96)
def integral(lo,hi,n):
    u=(nodes+1)*(hi-lo)/2+lo
    return (hi-lo)/2*sum(weights*np.exp((n-4)/2*np.log1p(-u*u/n)))
def tau(a,b):
    # Independent sweep over equal-X blocks using cumulative Y histograms.
    order=np.argsort(a)
    _,start,nx=np.unique(a[order],return_index=True,return_counts=True)
    _,yi,ny=np.unique(b[order],return_inverse=True,return_counts=True)
    hist=np.zeros(len(ny),dtype=np.int64)
    total=0
    for i,n in zip(start,nx):
        j=yi[i:i+n]
        prefix=np.cumsum(hist)
        total+=int(np.sum(2*prefix[j]-hist[j]-i))
        np.add.at(hist,j,1)
    def denom(freq):
        return int((len(a)**2-sum(int(v)**2 for v in freq))//2)
    return total/math.sqrt(denom(nx)*denom(ny))
def inference(r,n):
    z=statistics.NormalDist().inv_cdf(.975)/math.sqrt(n-3)
    p=1-abs(r) if n==4 else integral(abs(r)*math.sqrt(n),14,n)/integral(0,14,n)
    return [r,p,math.tanh(math.atanh(r)-z),math.tanh(math.atanh(r)+z)]
checks=[]
def compare(label,values,expected):
    assert len(values)==len(expected)
    for i,(a,b) in enumerate(zip(values,expected)):
        err=abs(a-b)
        tol=0 if i<2 else (2e-9 if i==3 else 2e-12)
        checks.append([label,['n','excluded','r','p','lo','hi'][i],a,b,err,err/abs(b) if b else '',tol,err<=tol])
for m,x,y,*values in csv.reader(raw.splitlines()):
    a,b=columns[x],columns[y]
    mask=np.isfinite(a)&np.isfinite(b)
    a,b=a[mask],b[mask]
    if m=='spearman.v1':a,b=ranks(a),ranks(b)
    r=tau(a,b) if m=='kendall.b.v1' else float(np.corrcoef(a,b)[0,1])
    compare(m+' '+x+'/'+y,list(map(float,values)),[len(a),len(mask)-len(a)]+(inference(r,len(a)) if m=='pearson.v1' else [r]))
line=next(s for s in subprocess.check_output([str(exe)],text=True).splitlines() if s.startswith('h5pair,'))
compare('toy n=4',list(map(float,line.split(',')[1:])),[4,0]+inference(5.5/math.sqrt(73.75),4))
with (out/'h5-pair-reference.csv').open('w',newline='') as f:
    w=csv.writer(f);w.writerow(['case','field','actual','reference','absolute','relative','tolerance','pass']);w.writerows(checks)
print(len(checks),[r for r in checks if not r[-1]][:2])
assert len(checks)==42 and all(r[-1] for r in checks)
