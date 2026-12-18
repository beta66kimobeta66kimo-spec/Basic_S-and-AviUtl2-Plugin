"""Independent score-root reference using dense NumPy solves and SVD, without production QR."""
import numpy as np,math,subprocess,csv
from pathlib import Path
d=Path(__file__).parent
s=subprocess.check_output(['build_pr120/Release/StatisticalEngineTests.exe'],text=True)
raw='\n'.join(l for l in s.splitlines() if l.startswith('model.'))
(d/'glm-raw.csv').write_text(raw+'\n')
data=dict(csv.reader(raw.splitlines()))
rows=[]
i=np.arange(120)
x=i%5-2
arm=i%2
n=len(i)
for name in ['logit','poisson','linear']:
    def check(key,v):
        k='model.'+name+key
        a=float(data[k])
        rows.append([k,a,v,abs(a-v),abs(a-v)/abs(v) if v else ''])
        assert math.isclose(a,v,abs_tol=2e-9,rel_tol=2e-8),rows[-1]
    y=((i*17%31)<(13+x*2+arm*3)).astype(float) if name=='logit' else i*7%11+arm+x+2
    z=arm if name!='linear' else 2*arm-1
    X=np.column_stack([np.ones(n),x,z,x*z])
    if name=='linear':
        X=np.column_stack([X,x*x])
        b=np.linalg.lstsq(X,y,rcond=None)[0]
        mu=X@b
        se=np.sqrt(np.sum(np.linalg.pinv(X)**2,axis=1)*np.sum((y-mu)**2)/(n-5))
    else:
        binary=name=='logit'
        off=0 if binary else np.log(1+i%3)
        b=np.zeros(4)
        for _ in range(100):
            eta=X@b+off
            mu=1/(1+np.exp(-eta)) if binary else np.exp(eta)
            w=mu*(1-mu) if binary else mu
            information=X.T@(w[:,None]*X)
            step=np.linalg.solve(information,X.T@(y-mu))
            if np.max(np.abs(step))<1e-13:break
            b+=step
        else:raise ValueError('Reference did not converge')
        se=np.sqrt(np.sum(np.linalg.pinv(np.sqrt(w[:,None])*X)**2,axis=1))
        def ll(m):
            if binary:return np.sum(np.log(np.where(y==1,m,1-m)))
            return np.sum(y*np.log(m)-m-np.vectorize(math.lgamma)(y+1))
        loglik=ll(mu)
        null=ll(y.mean() if binary else np.exp(off)*np.sum(y)/np.sum(np.exp(off)))
        lr=2*(loglik-null)
        dev=-2*loglik if binary else 2*np.sum(y*np.log(np.where(y>0,y/mu,1))-y+mu)
        lrp=math.erfc(math.sqrt(lr/2))+math.sqrt(2*lr/math.pi)*math.exp(-lr/2)
        for key,v in dict(logLik=loglik,nullLogLik=null,LR=lr,lrP=lrp,AIC=8-2*loglik,BIC=4*math.log(n)-2*loglik,
                          deviance=dev,pearsonDispersion=np.sum((y-mu)**2/w)/(n-4),n=n,df=n-4,rank=4,converged=1).items():check('.'+key,v)
    for j,coef in enumerate(b):
        check(str(j)+'.estimate',coef);check(str(j)+'.SE',se[j])
        if name!='linear':
            z=coef/se[j]
            lo,hi=coef-1.959963984540054*se[j],coef+1.959963984540054*se[j]
            for key,v in dict(z=z,p=math.erfc(abs(z)/math.sqrt(2)),lower95=lo,upper95=hi,ratioLower=math.exp(lo),ratioUpper=math.exp(hi)).items():check(str(j)+'.'+key,v)
            check(str(j)+('.OR' if binary else '.IRR'),math.exp(coef))
    for j in range(n):
        check('.%d.2'%j,mu[j]);check('.%d.3'%j,y[j]-mu[j])
with (d/'glm-reference.csv').open('w',newline='') as f:csv.writer(f).writerows([['name','actual','reference','abs','rel'],*rows])
print(len(rows),max(r[3] for r in rows))
