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
        # Augmented score information using exact risk masks and event midranks.
        center=(x.min(0)+x.max(0))/2
        scores=np.exp((x-center)@b)
        total=event.sum()
        I=np.zeros((4,4));U=np.zeros(4);base=[];sch=[]
        fitted=np.zeros(n);cum=0.;seen=0
        for time in np.unique(times[event]):
            died=(times==time)&event
            count=died.sum()
            g=(seen+count/2)/total-.5
            seen+=count
            a=np.arange(count)/count if method=='coxE' else np.zeros(count)
            at=times>=time
            weights=scores*at
            dead=scores*died
            den=weights.sum()-a*dead.sum()
            jump=np.sum(1/den)
            cum+=jump
            base.append([time,cum,math.exp(-cum)])
            fitted+=weights*jump-dead*np.sum(a/den)
            design=np.column_stack([x,g*x])
            sums=(weights[:,None]*design).sum(0)
            fail=(dead[:,None]*design).sum(0)
            means=(sums-a[:,None]*fail)/den[:,None]
            I+=design.T@(weights[:,None]*design)*jump-design.T@(dead[:,None]*design)*np.sum(a/den)-means.T@means
            U+=design[died].sum(0)-means.sum(0)
            ids=np.where(died)[0]+1
            raw=x[died]-means[:,:2].mean(0)
            sch.append(np.column_stack([np.full(count,time),np.zeros(count),ids,raw,total*raw@np.linalg.solve(h,np.eye(2))]))
        mart=event.astype(float)-fitted
        dev=np.sign(mart)*np.sqrt(np.maximum(0,-2*(mart+np.log(np.where(event,fitted,1)))))
        for label,mat in [('baseline',np.array(base)),('schoenfeld',np.vstack(sch[::-1])),('martingale.deviance',np.column_stack([np.zeros(n),i+1,mart,dev]))]:
            for j,vv in enumerate(mat.ravel()):
                if n<1000 or j<100 or j+100>=mat.size:check('.'+label+'.'+str(j),vv)
        check('.prediction',math.exp(-np.exp((np.array([2,1])-center)@b)*[v for t,v,s in base if t<=12][-1]))
        stat=U@np.linalg.solve(I,U)
        check('.PH.chi2',stat)
        check('.PH.globalP',math.exp(-stat/2))
        for j in (2,3):
            idx=[0,1,j]
            test=U[idx]@np.linalg.solve(I[np.ix_(idx,idx)],U[idx])
            check('.PH.p.'+str(j-1),math.erfc(math.sqrt(test/2)))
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
