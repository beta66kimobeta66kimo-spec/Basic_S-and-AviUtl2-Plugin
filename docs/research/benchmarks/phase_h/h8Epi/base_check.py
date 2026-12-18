"""Independent checks for the H8-EPI fixture. Run from checkout root."""
from pathlib import Path
import csv, math, statistics, subprocess
d=Path(__file__).parent
out=subprocess.check_output(['build_pr120/Release/StatisticalEngineTests.exe','--epi'],text=True)
lines=[v for v in out.splitlines() if v.startswith('epi.')]
(d/'epi-results.csv').write_text('\n'.join(lines)+'\n')
res={(m[4:],key):[float(x) if x else None for x in nums] for m,key,*nums in csv.reader(lines)}
z=statistics.NormalDist().inv_cdf(.975)
def root(f,a,b):
    for _ in range(95):
        c=(a+b)/2
        if f(c)>0:b=c
        else:a=c
    return (a+b)/2
def bounds(p,n):
    def score(x):return n*(p-x)**2-z*z*x*(1-x)
    return root(lambda x:-score(x),0,p),root(score,p,1)
def gamma(k,p):
    return root(lambda x:1-math.exp(-x)*sum(x**j/math.factorial(j) for j in range(k))-p,0,100)/40
def logci(r,var):return tuple(math.exp(math.log(r)+s*z*math.sqrt(var)) for s in (-1,1))
results=[]
def check(m,k,*expected):
    for j,v in enumerate(expected):
        actual=res[m,k][j]
        results.append((m,k,j,v,actual,abs(v-actual)))
        assert math.isclose(v,actual,abs_tol=1e-11,rel_tol=1e-10),results[-1]
for m in ('cohort','cross','casecontrol'):
    check(m,'OR',16,*logci(16,1.25))
    if m=='casecontrol':
        assert {k for name,k in res if name==m}=={'a','b','c','d','OR','Pearson.crude','Pearson.crude.p','Fisher.crude.p'}
        continue
    check(m,'RR' if m=='cohort' else 'prevalence.ratio',4,*logci(4,.425))
    check(m,'cumulative.incidence' if m=='cohort' else 'prevalence',.5,*bounds(.5,20))
    lo,hi=bounds(.8,10)
    check(m,'risk.difference' if m=='cohort' else 'prevalence.difference',.6,.6-math.sqrt(2)*(.8-lo),.6+math.sqrt(2)*(hi-.8))
for m in ('incidence','mortality'):
    check(m,'person.time',40)
    check(m,m+'.rate',.25,gamma(10,.025),gamma(11,.975))
positive=[1]*8+[0]*2
negative=[1]*2+[0]*8
check('diagnostic','AUC',sum((x>y)+.5*(x==y) for x in positive for y in negative)/100)
for k in ('sensitivity','specificity','PPV','NPV'):check('diagnostic',k,.8,*bounds(.8,10))
check('diagnostic','LR+',4,*logci(4,.425))
check('diagnostic','LR-',.25,*logci(.25,.425))
with (d/'epi-reference.csv').open('w',newline='') as f:
    w=csv.writer(f)
    w.writerow(['method','measure','component','reference','actual','abs_error'])
    w.writerows(results)
print(len(results),max(x[-1] for x in results))
