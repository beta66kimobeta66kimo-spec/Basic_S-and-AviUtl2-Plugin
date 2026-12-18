"""Independent log-coordinate Gauss-Legendre quadrature, no incomplete gamma routines."""
from pathlib import Path
import csv, math, numpy as np
root=Path(__file__).parent
print(np.__version__)
nodes,w=np.polynomial.legendre.leggauss(64)
def integral(k,l,r):
    a=k/2
    edges=np.linspace(l,r,math.ceil((r-l)/3)+1)
    step=(r-l)/(2*(len(edges)-1))
    u=(edges[:-1,None]+step*(1+nodes))/math.sqrt(a)
    return step*np.sum(np.exp(a*(u-np.expm1(u)))*w)
def tails(k,z):
    p=integral(k,-220,z)
    q=integral(k,z,40)
    return p/(p+q),q/(p+q)
def quant(k,p):
    lo,hi=-200.,30.
    for _ in range(64):
        z=(lo+hi)/2
        a,b=tails(k,z)
        if (a<p if p<=.5 else b>1-p):lo=z
        else:hi=z
    return k*math.exp(z/math.sqrt(k/2))
rows=[]
def check(k,name,p,v,ref,limit):
    error=abs(v-ref)
    rows.append([k,name,p,v,ref,error,error/abs(ref),limit,error<=abs(ref)*limit])
for line in csv.reader((root/'largeChi.csv').open()):
    if not line or line[0] not in ('tail','inference'):continue
    k=int(line[1])
    p,x,c,s=map(float,line[2:])
    if line[0]=='tail':
        lp,rp=tails(k,math.sqrt(k/2)*math.log(x/k))
        check(k,'CDF',p,c,lp,3e-10)
        check(k,'SF',p,s,rp,3e-10)
        check(k,'quantile',p,x,quant(k,p),1e-11)
    else:
        check(k,'p',p,x,2*min(tails(k,math.sqrt(k/2)*math.log(100000/k))),3e-10)
        check(k,'CI-low',p,c,100000/quant(k,.975),1e-11)
        check(k,'CI-high',p,s,100000/quant(k,.025),1e-11)
with (root/'largeChiReference.csv').open('w',newline='') as f:
    out=csv.writer(f)
    out.writerow('df,method,input,actual,reference,absolute,relative,limit,pass'.split(','))
    out.writerows(rows)
print(len(rows),[r for r in rows if not r[-1]][:3])
assert len(rows)==171 and all(r[-1] for r in rows)
# Compare the rounded native Math Pad display to integer sums on the CSV.
import os, re
with (Path.home()/'Downloads'/'Basic_S_Test_100000.csv').open(encoding='utf-8-sig') as f:
    age=[int(r['Age']) for r in csv.DictReader(f)]
n=len(age)
assert n==100000
df=n-1
m2=(n*sum(x*x for x in age)-sum(age)**2)/n
stat=m2/500
native=(root/('pad29-'+os.getenv('PAD_TEST_RUN','largeChi')+'.txt')).read_text(encoding='utf-8-sig').split('variance.chi2.v1')[-1]
actual=list(map(float,re.findall(r'(?<![A-Za-z])\d+\.\d+(?:e[-+]\d+)?',native)))
assert len(actual)==5,actual
refs=[m2/df,stat,2*min(tails(df,math.sqrt(df/2)*math.log(stat/df))),m2/quant(df,.975),m2/quant(df,.025)]
rows.clear()
for name,value,expected in zip(['variance','statistic','p','ci-low','ci-high'],actual,refs):
    check(df,name,500,value,expected,1e-9)
with (root/'largeChiNative.csv').open('w',newline='') as f:
    out=csv.writer(f)
    out.writerow('df,method,input,actual,reference,absolute,relative,limit,pass'.split(','))
    out.writerows(rows)
print(rows[2])
assert all(r[-1] for r in rows)
