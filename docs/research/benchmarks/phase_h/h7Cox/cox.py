"""Independent risk masks and vectorized conditional moments. Run from checkout root."""
from pathlib import Path
import math, numpy as np, subprocess, csv
d=Path(__file__).parent
rows=[]
for n in [150,100000]:
    output=subprocess.check_output(['build_pr120/Release/StatisticalEngineTests.exe']+(['--cox'] if n>150 else []),text=True)
    raw=[line for line in output.splitlines() if line.startswith('cox')]
    (d/f'cox-{n}.csv').write_text('\n'.join(raw)+'\n')
    values=dict(csv.reader(raw))
    i=np.arange(n)
    times=(i*37+i//7)%23+1
    event=(i%4!=0)
    x=np.column_stack([(i*13+i//11)%17-8,i%3!=0]).astype(float)
    # Compress equal covariates, then rebuild each risk set independently.
    unique,ix=np.unique(x,axis=0,return_inverse=True)
    moments=np.column_stack([np.ones(len(unique)),unique,unique[:,0]**2,unique.prod(axis=1),unique[:,1]**2])
    counts=[]
    for t in np.unique(times[event]):
        f=(times==t)&event
        counts.append((np.bincount(ix[times>=t],minlength=len(unique)),
            np.bincount(ix[f],minlength=len(unique)),sum(f)))
    for method in ['coxE','coxB']:
        def likelihood(beta):
            z=unique@beta
            w=np.exp(z)[:,None]*moments
            partial=0.
            grad=np.zeros(2)
            info=np.zeros((2,2))
            for risk,failed,count in counts:
                a=np.arange(count)/count if method=='coxE' else np.zeros(count)
                moments_t=(risk@w)[None,:]-a[:,None]*(failed@w)[None,:]
                partial+=failed@z-np.log(moments_t[:,0]).sum()
                u=moments_t[:,1:]/moments_t[:,0,None]
                grad+=failed@unique-u[:,:2].sum(axis=0)
                info+=u[:,[2,3,3,4]].sum(axis=0).reshape(2,2)-u[:,:2].T@u[:,:2]
            return partial,grad,info
        b=np.zeros(2)
        null=likelihood(b)[0]
        for iteration in range(20):
            ll,g,h=likelihood(b)
            step=np.linalg.solve(h,g)
            if max(abs(step))<1e-13:break
            b+=step
        else:raise ValueError('Reference convergence')
        se=np.sqrt(np.diag(np.linalg.solve(h,np.eye(2))))
        def check(key,expected):
            actual=float(values[method+key])
            err=abs(actual-expected)
            rows.append([n,method+key,actual,expected,err,err/abs(expected) if expected else ''])
            if expected==0 and key in ['.lrP','0.p','1.p']:return
            assert math.isclose(actual,expected,rel_tol=1e-7,abs_tol=2e-8 if not key.endswith('.p') else 1e-20),rows[-1]
        lr=2*(ll-null)
        for k,v in dict(n=n,events=event.sum(),partialLogLik=ll,nullPartialLogLik=null,LR=lr,rank=2,converged=1).items():check('.'+k,v)
        if math.exp(-lr/2):check('.lrP',math.exp(-lr/2))
        for j in range(2):
            z=b[j]/se[j]
            low=b[j]-1.959963984540054*se[j]
            high=b[j]+1.959963984540054*se[j]
            for k,v in dict(estimate=b[j],SE=se[j],z=z,HR=math.exp(b[j]),lower95=low,upper95=high,
                    ratioLower=math.exp(low),ratioUpper=math.exp(high)).items():check(str(j)+'.'+k,v)
            tail=math.erfc(abs(z)/math.sqrt(2))
            if tail:check(str(j)+'.p',tail)
            else:assert method+str(j)+'.p' not in values
with (d/'cox-reference.csv').open('w',newline='') as f:
    csv.writer(f).writerows([['n','field','actual','reference','absolute','relative'],*rows])
print(len(rows),max(row[4] for row in rows))
