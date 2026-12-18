"""Independent direct risk masks and exact fractions. Run from repository root."""
from pathlib import Path
import csv, math, statistics, subprocess
from fractions import Fraction as Q
d=Path(__file__).parent
raw=subprocess.check_output(['build_pr120/Release/StatisticalEngineTests.exe','--km-large'],text=True)
(d/'km-large.csv').write_text(raw)
records=list(csv.reader(raw.splitlines()))
_,stat,pval=records.pop()
table={(arm,int(t)):values for arm,t,*values in records}
assert len(table)==202
out=[]
def compare(key,value,expected):
    err=abs(float(value)-float(expected))
    out.append([key,value,float(expected),err])
    assert math.isclose(float(value),float(expected),abs_tol=1e-12,rel_tol=1e-10),out[-1]
people=[[(i%101+1,i%13==0) for i in range(group,100000,2)] for group in range(2)]
s=[Q(1),Q(1)]
green=[Q(0),Q(0)]
score=variance=Q(0)
z=statistics.NormalDist().inv_cdf(.975)
for t in range(1,102):
    risk=[];fail=[]
    for g,arm in enumerate('AB'):
        n=sum(u>=t for u,event in people[g])
        k=sum(u==t and event for u,event in people[g])
        c=sum(u==t and not event for u,event in people[g])
        risk.append(n);fail.append(k)
        s[g]*=Q(n-k,n)
        green[g]+=Q(k,n*(n-k))
        spread=z*math.sqrt(green[g])/(-math.log(s[g]))
        expected=[n,k,c,s[g],s[g]**2*green[g],float(s[g])**math.exp(spread),float(s[g])**math.exp(-spread)]
        for j,v in enumerate(expected):compare(f'{arm}/{t}/{j}',table[arm,t][j],v)
    n,k=sum(risk),sum(fail)
    score+=fail[0]-Q(k*risk[0],n)
    variance+=Q(k*risk[0]*risk[1]*(n-k),n*n*(n-1))
chi=score**2/variance
compare('chi2',stat,chi);compare('p',pval,math.erfc(math.sqrt(chi/2)))
with (d/'km-reference.csv').open('w',newline='') as f:
    w=csv.writer(f)
    w.writerow(['field','actual','reference','abs_error'])
    w.writerows(out)
print(len(out),max(row[-1] for row in out),stat,pval)
