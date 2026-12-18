"""Independent order-statistic density integrated over midpoint and range, then chi."""
import numpy as np,math,csv
from pathlib import Path
from functools import lru_cache
root=Path(__file__).parent
z,w=np.polynomial.legendre.leggauss(144)
m,v=np.polynomial.hermite.hermgauss(144)
def erf(a):
    return np.fromiter(map(math.erf,a.ravel()),float,count=a.size).reshape(a.shape)
@lru_cache(None)
def chi(df):
    # Integrate normalized kernel on the positive axis with a power at zero
    mode=math.sqrt(df-1)
    lo=max(0,mode-12)
    t=(z+1)*.5
    if lo==0:
        u=(mode+12)*t**3
        weight=w*t**2
    else:
        u=mode+12*z
        weight=w
    weight=weight*np.exp((df-1)*np.log(u/mode)-(u*u-mode*mode)/2)
    return u/math.sqrt(df),weight/sum(weight)
def sf(q,k,df):
    s,wt=chi(df)
    lower=np.minimum(21,q*s[:,None])
    r=lower+(21-lower)*(z+1)/2
    if k==2:return np.dot(wt,1-erf(np.minimum(q*s/2,8))) if q<5 else sum(x*math.erfc(q*u/2) for x,u in zip(wt,s))
    if k==3:
        inner=math.sqrt(math.pi)*erf(r/math.sqrt(12))
    else:
        mid=(m[None,None,:]+r[:,:,None]*.5)/math.sqrt(2)
        other=(m[None,None,:]-r[:,:,None]*.5)/math.sqrt(2)
        mass=.5*(erf(mid)-erf(other))
        inner=np.sum(mass**(k-2)*v,axis=-1)
    density=k*(k-1)/(2*math.pi)*np.exp(-r*r/4)*inner
    return np.dot(wt,np.sum(density*w,axis=1)*(21-lower[:,0])/2)
rows=[]
def test(name,val,ref):
    delta=abs(val-ref)
    rows.append((name,val,ref,delta,delta/max(abs(ref),1e-300),math.isclose(val,ref,abs_tol=2e-15,rel_tol=2e-8)))
for _,k,df,q,val in csv.reader((root/'range.csv').read_text().splitlines()):
    test('/'.join([k,df,q]),float(val),sf(float(q),int(k),float(df)))
actual=dict(csv.reader((root/'qr.csv').read_text().splitlines()))
sets=[[1,3],[2,5,8],[4,7,9,12]]
for method in ['games','tukey']:
    for pos,(i,j) in enumerate([(0,1),(0,2),(1,2)]):
        name='qr.anova.'+method+str(pos)+'.'
        a,b=sets[i],sets[j]
        diff=np.mean(a)-np.mean(b)
        if method=='games':
            u,t=np.var(a,ddof=1)/len(a),np.var(b,ddof=1)/len(b)
            df=(u+t)**2/(u*u/(len(a)-1)+t*t/(len(b)-1))
            se=math.sqrt(u+t)
        else:
            df=6
            se=math.sqrt(9*(1/len(a)+1/len(b)))
        q=abs(diff)*math.sqrt(2)/se
        hi,lo=32,0
        for _ in range(40):
            mid=(hi+lo)/2
            if sf(mid,3,df)>.05:lo=mid
            else:hi=mid
        h=mid*se/math.sqrt(2)
        for col,ref in dict(diff=diff,df=df,q=q,SEdiff=se,lower95=diff-h,upper95=diff+h,pAdjusted=sf(q,3,df)).items():
            test(name+col,float(actual[name+col]),ref)
with (root/'range-reference.csv').open('w',newline='') as f:
    csv.writer(f).writerows([['case','actual','expected','absolute','relative','pass'],*rows])
bad=[row for row in rows if not row[-1]]
print(len(rows),len(bad),bad[:4])
assert not bad
