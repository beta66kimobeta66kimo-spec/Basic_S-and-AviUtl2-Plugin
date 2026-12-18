"""Eight-subject hand risk sets. Decimal arithmetic and normal reference quantile."""
from decimal import Decimal as D, getcontext
from pathlib import Path
from statistics import NormalDist
import csv, math, subprocess
getcontext().prec=50
path=Path(__file__).parent
lines=subprocess.check_output(['build_pr120/Release/StatisticalEngineTests.exe'],text=True)
raw=[s for s in lines.splitlines() if s.startswith('km')]
(path/'km-raw.csv').write_text('\n'.join(raw)+'\n')
actual=dict(csv.reader(raw))
records=[]
def check(key,value):
    a=float(actual[key])
    error=abs(a-float(value))
    records.append([key,a,value,error,error/abs(float(value)) if value else ''])
    assert error<1e-12, records[-1]
# A: 1+,2+,2c,4+ and B: 1c,2+,3c,4c. + denotes an event.
two_thirds=D(2)/3
for j,row in enumerate([
    (1,4,1,0,D('.75'),D(3)/64),
    (1,4,0,1,D(1),D(0)),
    (2,3,1,1,D('.5'),D(1)/16),
    (2,3,1,0,two_thirds,D(2)/27),
    (3,2,0,1,two_thirds,D(2)/27),
    (4,1,1,0,D(0),None),
    (4,1,0,1,two_thirds,D(2)/27)
]):
    prefix='km%d.'%j
    for field,v in zip(['time','risk','events','censored','survival','variance'],row):
        if v is not None:check(prefix+field,v)
        else:assert prefix+field not in actual
    s,var=row[-2:]
    if 0<s<1:
        center=(-s.ln()).ln()
        margin=D(str(NormalDist().inv_cdf(.975)))*var.sqrt()/(-s*s.ln())
        for label,a in [('lower95',center+margin),('upper95',center-margin)]:
            check(prefix+label,(-a.exp()).exp())
    else:
        assert prefix+'lower95' not in actual and prefix+'upper95' not in actual
# O-E = .5 + 0 + .5. Hypergeometric variance = .25 + .4 + .25.
check('km.p',2*NormalDist().cdf(-math.sqrt(10/9)))
with (path/'km-reference.csv').open('w',newline='') as f:
    csv.writer(f).writerows([['field','actual','reference','absolute','relative'],*records])
print(len(records),max(row[3] for row in records))
