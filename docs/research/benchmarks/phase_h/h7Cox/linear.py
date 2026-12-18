"""Independent NumPy SVD and integrated Student density. Run from repository root."""
import csv,subprocess,math
from pathlib import Path
import numpy as np
d=Path(__file__).parent
data=subprocess.check_output(['build_pr120/Release/StatisticalEngineTests.exe'],text=True)
text='\n'.join(s for s in data.splitlines() if s.startswith('ols'))
(d/'linear.csv').write_text(text+'\n')
raw=dict(csv.reader(text.splitlines()))
records=[]
nodes,weights=np.polynomial.legendre.leggauss(96)
for k,n in [(1,23),(2,22)]:
    i=np.arange(n)
    y=i*i%17+i%3
    x=np.column_stack([np.ones(n),i%7,i])[:,:k+1]
    u,s,v=np.linalg.svd(x,full_matrices=False)
    df=n-k-1
    beta=v.T@((u.T@y)/s)
    pred=x@beta
    res=y-pred
    sse=res@res
    sst=(y-y.mean())@(y-y.mean())
    se=np.sqrt(np.diag((v.T/s**2)@v)*(sse/df))
    def tail(t):
        t=abs(t)
        return 1-t*math.gamma((df+1)/2)/math.gamma(df/2)/math.sqrt(math.pi*df)*np.dot(weights,(1+((nodes+1)*t/2)**2/df)**(-(df+1)/2))
    def check(col,value):
        name='ols'+str(k)+'.'+col
        actual=float(raw[name])
        records.append([name,actual,value,abs(actual-value),abs(actual-value)/abs(value) if value else ''])
        assert math.isclose(actual,value,abs_tol=1e-9,rel_tol=1e-10),records[-1]
    lo,hi=0,10
    for _ in range(64):
        mid=(lo+hi)/2
        if tail(mid)>.05:lo=mid
        else:hi=mid
    for j in range(k+1):
        b=beta[j]
        for col,value in dict(estimate=b,SE=se[j],t=b/se[j],p=tail(b/se[j]),lower95=b-mid*se[j],upper95=b+mid*se[j]).items():
            check(str(j)+'.'+col,value)
    f=((sst-sse)/k)/(sse/df)
    for col,value in dict(n=n,rank=k+1,excluded=23-n,R2=1-sse/sst,adjustedR2=1-sse*(n-1)/(df*sst),residualSE=math.sqrt(sse/df),F=f,
                          modelP=tail(math.sqrt(f)) if k==1 else (1+2*f/df)**(-df/2),prediction=beta@[1,2.5,7][:k+1]).items():
        check(col,value)
    leverage=np.sum(u**2,axis=1)
    for hc,factor in enumerate([np.ones(n),np.full(n,n/df),1/(1-leverage),1/(1-leverage)**2]):
        influence=np.linalg.pinv(x)
        cov=(influence*(res**2*factor))@influence.T
        for j,vv in enumerate(np.sqrt(np.diag(cov))):
            check('HC.SE.'+str(hc*(k+1)+j),vv)
    std=res/np.sqrt(sse/df*(1-leverage))
    deleted=res/np.sqrt(((sse-res**2/(1-leverage))/(df-1))*(1-leverage))
    cook=std**2*leverage/((k+1)*(1-leverage))
    for j,value in enumerate(np.column_stack([leverage,std,deleted,cook,np.ones(n),np.ones(n)]).ravel()):
        check('influence.'+str(j),value)
    for j in range(1,k+1):
        target=x[:,j]
        other=np.delete(x,j,axis=1)
        error=target-other@np.linalg.lstsq(other,target,rcond=None)[0]
        check('vif.'+str(j-1),np.sum((target-target.mean())**2)/(error@error))
    query=np.array([1.,2.5,7][:k+1])
    h=np.sum((np.linalg.pinv(x).T@query)**2)
    for name,extra in [('mean',0),('individual',1)]:
        margin=mid*math.sqrt((extra+h)*sse/df)
        check(name+'Lower',query@beta-margin)
        check(name+'Upper',query@beta+margin)
    for j,value in enumerate([k,sst-sse,df,sse,n-1,sst]):check('anova.dfSS.'+str(j),value)
    for j,value in enumerate(np.column_stack([np.zeros(n),i+1,pred,res]).ravel()):check('row.hi.lo.fit.residual.'+str(j),value)
with (d/'linear-reference.csv').open('w',newline='') as f:
    csv.writer(f).writerows([['field','actual','reference','absolute','relative'],*records])
print(len(records),max(r[3] for r in records))
