"""From checkout root, Python standard library only. Emits fresh calculations."""
from pathlib import Path
from statistics import NormalDist, variance
from fractions import Fraction as F
from math import sqrt, erfc, comb, ceil, exp
import subprocess,csv
root=Path(__file__).parent
raw=subprocess.check_output(['build_pr120/Release/StatisticalEngineTests.exe','--epi2'],text=True)
(root/'actual.csv').write_text(raw)
rows={k:[float(x) if x else None for x in rest] for k,*rest in csv.reader(raw.splitlines())}
evidence=[]
def compare(name,value,index=0):
    actual=rows[name][index]
    err=abs(float(value)-actual)
    evidence.append([name,index,actual,float(value),err,err/abs(float(value)) if value else ''])
    assert err<=max(2e-11,abs(float(value))*1e-9),evidence[-1]
z=NormalDist().inv_cdf(.975)
for i in range(5):
    v0,v1=(1,1) if i<=2 else (.21,.24)
    if i==2:v0=v1=2
    if i==4:v0,v1=.455,.45
    n=next(n for n in range(2,5000) if NormalDist().cdf((.1*sqrt(n)-z*sqrt(v0))/sqrt(v1))>=.8)
    compare(f'size.{i}',n);compare(f'size.{i}',n if i in (2,4) else 0,1);compare(f'size.{i}',ceil(n/.9),2)
cells=[(8,2,2,8),(3,9,6,2)]
a,b,c,d=map(sum,zip(*cells))
n=a+b+c+d
m=a+b;k=a+c
p=F(a,m);q=F(c,n-m)
compare('epi.trial.NNH',1/(p-q))
compare('epi.population.AF.exposed',1-q/p)
compare('epi.population.PAF',1-q/F(k,n))
# Delta method with 4 multinomial cell gradients, separate from C++ conditional expansion.
base=[a/n,b/n,c/n,d/n]
from math import log
for key,formula in [('PAF',lambda i,j,l,h:log((l/(l+h))/(i+l))),('AF.exposed',lambda i,j,l,h:log((l/(l+h))/(i/(i+j))))]:
    step=1.e-6
    grad=[]
    for col in range(4):
        shifted=base.copy()
        shifted[col]+=step
        upper=formula(*shifted)
        shifted[col]-=2*step
        grad.append((upper-formula(*shifted))/(2*step))
    avg=sum(u*v for u,v in zip(base,grad))
    se=sqrt(sum(u*(v-avg)**2 for u,v in zip(base,grad))/n)
    for idx,direction in [(1,1),(2,-1)]:
        compare('epi.population.'+key,1-exp(formula(*base)+direction*z*se),idx)
compare('epi.rates.IRR' ,p/(2*q))
compare('epi.rates.rate.difference',p/2-q)
def mass(i):return comb(m,i)*comb(n-m,k-i)
fisher=F(sum(mass(i) for i in range(k+1) if mass(i)<=mass(a)),comb(n,k))
chi=sum((obs-F(row*col,n))**2/F(row*col,n) for row,pair in [(m,(a,b)),(n-m,(c,d))] for col,obs in zip([k,n-k],pair))
odds=F(70,58)
diffs=[];vars=[];cmh=F(0);vv=F(0)
for i,j,l,h in cells:
    t=i+j+l+h;r=i+j;s=i+l
    cmh+=i-F(r*s,t)
    vv+=F(r*s*(t-r)*(t-s),t*t*(t-1))
    # Smaller root of the fixed-margin quadratic at the common odds ratio.
    A=1-odds;B=t-r-s+odds*(r+s);C=-odds*r*s
    x=-2*C/(B+sqrt(B*B-4*A*C))
    diffs.append(i-x);vars.append(1/sum(1/y for y in (x,r-x,s-x,t-r-s+x)))
bd=sum((x-v*sum(diffs)/sum(vars))**2/v for x,v in zip(diffs,vars))
for method in ['epi.mh.','epi.mhcc.']:
    compare(method+'MH.OR',odds)
    compare(method+'Fisher.crude.p',fisher)
    for key,x in [('CMH',cmh**2/vv),('BD.Tarone',bd),('Pearson.crude',chi)]:
        compare(method+key,x);compare(method+key+'.p',erfc(sqrt(x/2)))
compare('epi.mh.MH.RR',F(8*10+3*8,2*10+6*12))
for method,sign in [('epi.diagnostic.',1),('epi.low.',-1)]:
    pos=[sign]*a+[0]*c;neg=[sign]*b+[0]*d
    wins=lambda x,y:(x>y)+.5*(x==y)
    u=[sum(wins(x,y) for y in neg)/len(neg) for x in pos]
    v=[sum(wins(x,y) for x in pos)/len(pos) for y in neg]
    auc=sum(u)/len(u);se=sqrt(variance(u)/len(u)+variance(v)/len(v))
    compare(method+'AUC',auc);compare(method+'AUC.SE',se)
    compare(method+'AUC',max(0,auc-z*se),1);compare(method+'AUC',min(1,auc+z*se),2)
    compare(method+'accuracy',(a+d if sign>0 else b+c)/n)
    compare(method+'Youden',sign*(a/k-b/(n-k)))
compare('epi.direct.standardized.rate',F(1,15))
for idx,sign in [(1,-1),(2,1)]:
    compare('epi.direct.standardized.rate',1/15+sign*z*sqrt(40/(3000**2)+20*4/(750**2)),idx)
compare('epi.direct.crude.rate' ,F(60,1250))
for key in ('smr','sir'): compare('epi.'+key+'.'+key.upper(),2)
# Central Poisson bounds via summing integer mass probabilities, no chi-square calls.
def poissonbound(shape,tail):
    left,right=0,500
    for _ in range(90):
        x=(left+right)/2
        prob=term=exp(-x)
        for i in range(1,shape):
            term*=x/i
            prob+=term
        if prob>tail:left=x
        else:right=x
    return (left+right)/2
for key,count,total in [('epi.smr.SMR',60,30),('epi.sir.SIR',60,30),('epi.rates.rate.exposed',11,44),('epi.rates.rate.reference',8,18)]:
    compare(key,poissonbound(count,.975)/total,1);compare(key,poissonbound(count+1,.025)/total,2)
for g,i in zip("AB",cells):
    t,u,v,w=i
    compare('epi.mh.stratum.'+g+'.OR',F(t*w,u*v))
    compare('epi.mh.stratum.'+g+'.RR',F(t*(v+w),v*(t+u)))
    compare('epi.mh.stratum.'+g+'.n',sum(i))
import bisect
pos=[0]*k;neg=[0]*(n-k)
for i in range(40,100000):(neg if i%19 else pos).append(i%317)
neg.sort()
compare('large.AUC',sum(bisect.bisect_left(neg,x)+bisect.bisect_right(neg,x) for x in pos)/(2*len(pos)*len(neg)))
with (root/'reference.csv').open('w',newline='') as f:
    w=csv.writer(f);w.writerow(['key','component','actual','reference','absolute','relative']);w.writerows(evidence)
print(len(evidence),max(v[4] for v in evidence))
