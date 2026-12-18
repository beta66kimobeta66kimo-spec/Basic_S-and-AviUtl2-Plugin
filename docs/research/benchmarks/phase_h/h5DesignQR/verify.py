import csv,math
from pathlib import Path
import numpy as np
root=Path(__file__).parent
actual=dict(csv.reader((root/'qr.csv').read_text().splitlines()))
records=[]
def compare(name,**fields):
    for col,v in fields.items():
        key=name+'.'+col
        a=float(actual[key])
        records.append([key,a,v,abs(a-v),abs(a-v)/abs(v) if v else ''])
        assert math.isclose(a,v,abs_tol=1e-10,rel_tol=1e-10),records[-1]
# t tail by independent Gauss integration
def two(t,df):
    x,w=np.polynomial.legendre.leggauss(64)
    c=math.gamma((df+1)/2)/math.gamma(df/2)/math.sqrt(math.pi*df)
    return 1-abs(t)*c*np.dot(w,(1+((x+1)*t/2)**2/df)**(-(df+1)/2))
i=np.arange(23)
y=i*i%17+i%3
X=np.column_stack([np.ones(22),i[:22]%5,i[:22]])
targets=np.column_stack([i%7,y])[:22]
res=targets-X@np.linalg.lstsq(X,targets,rcond=None)[0]
r=np.corrcoef(res.T)[0,1]
t=r*math.sqrt(18/(1-r*r))
compare('qr.part',n=22,Excluded=1,df=18,rank=3,partialR=r,t=t,pTwoSided=two(t,18))
a=1-2*(i%2)
b=np.array([[1,0],[0,1],[-1,-1]])[i%3]
model=np.column_stack([np.ones(len(i)),a,b,a[:,None]*b])
def sse(*cols):
    x=model[:,[0,*cols]]
    return np.linalg.lstsq(x,y,rcond=None)[1][0]
e=sse(1,2,3,4,5)
for method,sa,sb in [('seq',sse()-sse(1),sse(1)-sse(1,2,3)),
                     ('marginal',sse(2,3)-sse(1,2,3),sse(1)-sse(1,2,3)),
                     ('adjusted',sse(2,3,4,5)-e,sse(1,4,5)-e)]:
    key='qr.anova.'+method
    for j,(s,df) in enumerate([(sa,1),(sb,2),(sse(1,2,3)-e,2)]):
        f=s/df/(e/17)
        p=two(math.sqrt(f),17) if df==1 else (1+2*f/17)**(-17/2)
        compare(key+str(j),SS=s,MS=s/df,df=df,F=f,p=p,partialEta2=s/(s+e))
    compare(key+'3',df=17,SS=e,MS=e/17)
    compare(key+'4',df=22,SS=sse())
with (root/'verified.csv').open('w',newline='') as f:
    csv.writer(f).writerows([['id','actual','expected','absolute','relative'],*records])
print(len(records),max(x[3] for x in records))
