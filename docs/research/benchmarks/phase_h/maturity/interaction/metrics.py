import csv, statistics, math
from pathlib import Path
p=Path(__file__).parent
def read(f):
 b=f.read_bytes()
 return list(csv.reader(b.decode('utf16' if b.startswith(b'\xff\xfe') else 'utf-8-sig',errors='replace').splitlines()))
with (p/'metrics.csv').open('w',newline='') as o:
 w=csv.writer(o)
 w.writerow(['run','metric','N','p50','p95','p99_exploratory','max','peakWS','gdiMin','gdiMax','handlesMin','handlesMax','cpuDeltaMs'])
 for f in sorted(p.glob('*.log')):
  data=read(f)
  def add(metric,rr,i,resources=False):
   if not rr:return
   v=sorted(float(r[i]) for r in rr)
   res=[]
   if resources:
    res=[max(int(r[-3]) for r in rr)]+[fn(int(r[k]) for r in rr) for k in (-2,-1) for fn in (min,max)]+[float(rr[-1][-4])-float(rr[0][-4])]
   w.writerow([f.stem,metric,len(v),statistics.median(v),v[math.ceil(.95*len(v))-1] if len(v)>=20 else '',v[math.ceil(.99*len(v))-1] if len(v)>=100 else '',v[-1]]+res)
  grid=any(r[:1]==['origin'] for r in data)
  for k,kind in enumerate(['selectAll','clear'] if grid else ['cards','candidates','roundtrip']):
   rr=[r for r in data if r[:2]==['sample',str(k)] and int(r[2]) and int(r[5])==0]
   add(kind+'.dispatch',rr,3)
   add(kind+'.fence',rr,4,True)
  rr=[r for r in data if r[:1]==['range'] and int(r[1]) and int(r[4])==0]
  add('multi.dispatch',rr,2)
  add('multi.fence',rr,3,True)
  rr=[r for r in data if r[:1]==['settled'] and int(r[1])>=12 and r[7]=='True' and int(r[8])==0]
  add('cached.dispatch',rr,4)
  add('cached.ready',rr,5)
  add('cached.fence',rr,6,True)
  for src,dst in [(40104,40100),(40100,40102),(40102,40100),(40100,40104)]:
   rr=[r for r in data if r[:1]==['switchdir'] and r[2:4]==[str(src),str(dst)] and int(r[1]) and int(r[6])==0]
   add(f'{src}-{dst}.dispatch',rr,4)
   add(f'{src}-{dst}.fence',rr,5,True)
  for index in [0,1]:
   rr=[r for r in data if r[:1]==['directions'] and int(r[1])]
   add(['toData.dispatch','toBoard.dispatch'][index],rr,2+index)
  for label in sorted({r[1] for r in data if r[:1]==['extra']}):
   rr=[r for r in data if r[:2]==['extra',label] and int(r[4])==0]
   if len(rr)<2:continue
   add(label+'.dispatch',rr[1:],2)
   add(label+'.fence',rr[1:],3)
  add('resize.fence',[r for r in data if r[:1]==['resize']],2)
  add('resize.repeat',[r for r in data if r[:1]==['resize']][2:],2)
  add('sizing.fence',[r for r in data if r[:1]==['sizing']],2)
  for label in ('data-pad','pad-data','data-board','board-vis','vis-data'):
   rr=[r for r in data if r[:2]==['extra',label] and int(r[4])==0]
   if len(rr)>1:add(label+'.workingSetBytes',rr[1:],6)
  for kind,start,end in [('cold',0,3),('revisit',3,33),('edited',33,34)]:
   rr=[r for r in data if r[:1]==['cross'] and start<=int(r[1])<end and int(r[8])==0]
   if len(rr)!=end-start:continue
   add(kind+'.dispatch',rr,4)
   add(kind+'.initial',[r for r in data if r[:1]==['initial'] and start<=int(r[1])<end],2)
   add(kind+'.ready',rr,5)
   add(kind+'.fence',rr,6,True)
  if not any(r[:1]==['cross'] or r[:1]==['extra'] or r[:1]==['origin'] or r[:1]==['sample'] or r[:1]==['settled'] for r in data):continue
  if not f.with_suffix('.csv').exists():continue
  trace=read(f.with_suffix('.csv'))
  for label in sorted(set(r[2] for r in trace if len(r)==4)):
   rr=[[ (int(b)-int(a))/10000 ] for a,b,t,_ in trace if t==label]
   add('trace.'+label,rr,0)
  add('worker.ms',[[float(r[3])] for i,r in enumerate(trace[:-1]) if r[2]=='projection' and trace[i+1][2]=='completed'],0)
