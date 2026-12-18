"""Validate balanced-role computations independently of the application engine."""
import csv, math, statistics
from pathlib import Path
import numpy as np
root=Path(__file__).parent
checks=[]
def compare(k,a,b):
    delta=abs(a-b)
    checks.append((k,a,b,delta,delta/max(abs(b),1e-300)))
    assert math.isclose(a,b,rel_tol=2e-9,abs_tol=2e-10),checks[-1]
def partial(x,y,g):
    design=np.column_stack((np.ones(len(g)),g))
    pair=np.column_stack((x,y))
    residual=pair-design@np.linalg.lstsq(design,pair,rcond=None)[0]
    r=np.corrcoef(residual.T)[0,1]
    df=len(y)-3
    t=r*math.sqrt(df/(1-r*r))
    # Integrate t density, using exact central coefficient for df=6
    c=math.exp(math.lgamma((df+1)/2)-math.lgamma(df/2))/math.sqrt(df*math.pi)
    if df==6:c=15/(16*math.sqrt(6))
    u,w=np.polynomial.legendre.leggauss(96)
    p=1-c*abs(t)*np.dot(w,np.exp(-.5*(df+1)*np.log1p(((u+1)*t/2)**2/df)))
    return dict(n=len(y),df=df,partialR=r,t=t,pTwoSided=p)
def anova(y,g,diagnostic=False):
    sets=[y[g==j] for j in np.unique(g)]
    n=len(y)
    counts=np.array(list(map(len,sets)))
    means=np.array(list(map(np.mean,sets)))
    v=np.array([np.var(s,ddof=1) for s in sets])
    assert len(sets)==3
    total=np.dot(y-y.mean(),y-y.mean())
    within=np.dot(counts-1,v)
    b=total-within
    mse=within/(n-3)
    f=b/(2*mse)
    if diagnostic:
        return dict(n=n,df=2,SS=b,MS=b/2,F=f,p=math.exp(-(n-3)/2*math.log1p(2*f/(n-3))))
    weights=counts/v
    mid=np.average(means,weights=weights)
    a=sum((1-weights/weights.sum())**2/(counts-1))
    df=8/(3*a)
    fw=np.dot(weights,(means-mid)**2)/(2+a/2)
    def tail(f,d):return math.exp(-d/2*math.log1p(2*f/d))
    out={'one0':dict(n=n,df=2,SS=b,MS=b/2,F=f,p=tail(f,n-3),eta2=b/total,omega2=(b-2*mse)/(total+mse)),
         'one1':dict(df=n-3,SS=within,MS=mse),'one2':dict(df=n-1,SS=total),
         'welch0':dict(n=n,df=2,F=fw,p=tail(fw,df)),'welch1':dict(df=df)}
    for i in range(3):
        for method,start in [('one',3),('welch',2)]:
            out[method+str(start+i)]=dict(level=i+1,n=counts[i],mean=means[i],SD=math.sqrt(v[i]))
    return out
y=np.array([1.,3,2,5,8,4,7,9,12])
g=np.array([1,1,2,2,2,3,3,3,3])
ref={'anova.'+k:v for k,v in anova(y,g).items()}
ref['partial']=dict(Excluded=1,**partial(np.arange(1,10),y,g))
changed=y.copy()
changed[4]=14
for name,center in [('levene',np.mean),('bf',np.median)]:
    dev=changed.copy()
    for k in np.unique(g):
        dev[g==k]=np.abs(changed[g==k]-center(changed[g==k]))
    expected=anova(dev,g,True)
    ref['anova.'+name]={key:value for key,value in expected.items() if key not in ('eta2','omega2')}
obs=np.array([2,4,3,7,8,10,1,5,6,8,13,17],float)
a=np.repeat([-1.,1.],6)
b=np.tile(np.repeat([[1.,0.],[0.,1.],[-1.,-1.]],2,axis=0),(2,1))
model=np.column_stack((np.ones(12),a,b,a[:,None]*b))
def rss(X):
    err=obs-X@np.linalg.lstsq(X,obs,rcond=None)[0]
    return err@err
sse=rss(model)
for i,cols in enumerate([[1],[2,3],[4,5]]):
    df=len(cols)
    ss=rss(np.delete(model,cols,axis=1))-sse
    f=ss/df/(sse/6)
    # F(1,6) = t6 squared. F(2,6) has a closed tail.
    if df==1:
        t=math.sqrt(f)
        u,w=np.polynomial.legendre.leggauss(96)
        p=1-15/(16*math.sqrt(6))*t*np.dot(w,(1+((u+1)*t/2)**2/6)**-3.5)
    else:p=(1+f/3)**-3
    ref['two'+str(i)]=dict(df=df,SS=ss,MS=ss/df,F=f,p=p,partialEta2=ss/(ss+sse))
ref['two3']=dict(df=6,SS=sse,MS=sse/6)
ref['two4']=dict(df=11,SS=rss(model[:,:1]))
def rank(v):
    return np.array([1+(v<x).sum()+.5*((v==x).sum()-1) for x in v])
def ties(v):
    return sum(t**3-t for t in np.unique(v,return_counts=True)[1])
obs=np.array([[(i*3+j*5+i*j)%9+j//2 for j in range(7)] for i in range(18)])
v=obs[:,0]
c=1-ties(v)/(18**3-18)
H=(12/(18*19)*sum(rank(v)[j::3].sum()**2/6 for j in range(3))-3*19)/c
ref['kw']=dict(n=18,k=3,df=2,H=H,pApprox=math.exp(-H/2),epsilon2=H/17,tieCorrection=c,Excluded=0)
c=1-sum(map(ties,obs))/(18*(7**3-7))
q=(12/(18*7*8)*sum(np.sum(list(map(rank,obs)),axis=0)**2)-3*18*8)/c
ref['fried']=dict(Blocks=18,k=7,df=6,Q=q,pApprox=math.exp(-q/2)*(1+q/2+q*q/8),KendallW=q/(18*6),tieCorrection=c,Excluded=0)
raw=dict(csv.reader((root/'groupFixture.csv').read_text().splitlines()))
for name,fields in ref.items():
    for col,expected in fields.items():
        key=name+'.'+col
        compare(key,float(raw[key]),expected)
with (Path.home()/'Downloads/Basic_S_Test_100000.csv').open(encoding='utf-8-sig') as f:
    rows=list(csv.DictReader(f))
x,y,z=(np.array([float(row[k] or 'nan') for row in rows]) for k in ('Age','Height_cm','Weight_kg'))
idx=np.isfinite(x+y+z)
large=anova(x,np.array([r['Group'] for r in rows]))
expected={'partial.r1':dict(Excluded=len(x)-idx.sum(),**partial(x[idx],y[idx],z[idx])),
          'anova.one':large['one0'],'anova.welch':large['welch0']}
times={}
for method,i,ms,*vals in csv.reader((root/'groupBench.csv').read_text().splitlines()):
    times.setdefault(method,[]).append(float(ms))
    keys='n Excluded df partialR t pTwoSided' if method=='partial.r1' else '- - n - - SS df MS F p eta2 omega2'
    data=dict(zip(keys.split(),vals))
    for k,v in expected[method].items():compare(method+'.'+i+'.'+k,float(data[k]),v)
with (root/'groups-verified.csv').open('w',newline='') as f:
    w=csv.writer(f)
    w.writerow(['field','actual','reference','abs_error','relative_error'])
    w.writerows(checks)
print(len(checks),max(r[3] for r in checks))
for k,t in times.items():print(k,t[0],statistics.median(t[1:]),max(t[1:]))
