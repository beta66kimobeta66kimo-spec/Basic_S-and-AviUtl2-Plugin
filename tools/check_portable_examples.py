"""Local-only reference calculations, not a dependency of the Windows application."""
import csv, math, sys
from pathlib import Path
import numpy as np

directory=Path(sys.argv[1])/'Examples'
def rows(name):
    with (directory/name).open(encoding='utf-8-sig',newline='') as f:
        return list(csv.DictReader(f))
def check(label,value,target,tolerance=0):
    print(label,value,target,tolerance,sep=',')
    if not math.isfinite(value) or abs(value-target)>tolerance:
        raise ValueError(label)
print('metric,reference,manual,absolute_tolerance')
d1=rows('hfD1.csv')
a=[int(r['Measure']) for r in d1 if r['Measure']]
check('rows',len(d1),6)
check('valid',len(a),5)
check('mean',sum(a)/len(a),5)
check('median',np.median(a),4)
for version,x in enumerate([a,[19 if i==9 else i for i in a]]):
    for t,target in [(4,.6),(5,.6),(9,1 if not version else .8)]:
        check('v%d_F%d'%(version+1,t),sum(i<=t for i in x)/len(x),target)
records=rows('hx.csv')
check('n',len(records),24)
xyz=np.array([[float(r[c]) for c in 'XYZ'] for r in records])
x,y,z=xyz.T
check('r',np.corrcoef(x,y)[0,1],.09818,.000005)
slope,intercept=np.linalg.lstsq(np.column_stack([x,np.ones(len(x))]),y,rcond=None)[0]
check('slope',slope,.10973,.000005)
check('intercept',intercept,8.64610,.000005)
check('x0',x[0],1)
check('y0',y[0],2)
first=min(int(r['Time']) for r in records)
check('first_time',first,10)
check('first_events',sum(int(r['Event']) for r in records if int(r['Time'])==first),1)
for group in '01':
    g=[int(r['Event']) for r in records if r['Exposure']==group]
    check('n_'+group,len(g),12)
    check('events_'+group,sum(g),5)
ev=np.linalg.eigvalsh(np.cov(xyz,rowvar=False))[::-1]
check('ev1',ev[0],52.6362,.00005)
check('ev2',ev[1],30.3230,.00005)
check('retained_percent',100*sum(ev[:2])/sum(ev),78.6,.05)
