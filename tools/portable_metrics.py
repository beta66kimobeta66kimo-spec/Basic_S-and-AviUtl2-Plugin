"""Run in evidence folder with Stopwatch frequency as argument. Never pool cold and warm."""
import sys,csv,math
from pathlib import Path
freq=int(sys.argv[1])
if freq<=0:raise ValueError("Stopwatch frequency")
def read(path):
 with Path(path).open(encoding='utf-8-sig') as f:return list(csv.reader(f))
def stats(v):
 a=sorted(map(float,v))
 assert all(math.isfinite(x) and x>=0 for x in a)
 return [len(a),a[(len(a)-1)//2],a[math.ceil(.95*len(a))-1] if len(a)>=30 else '',a[-1]]
with open('portable_metrics.csv','x',encoding='utf8',newline='') as f:
 w=csv.writer(f);w.writerow('run command n p50_ms p95_ms max_ms'.split())
 for p in ['resources','quiet']:
  rows=read(p+'.csv')[1:]
  sequence=['40100','490','500','40102','40101']
  seq=[r[1] for r in rows[3:-2]]
  if not seq or seq!=sequence*(len(seq)//5):raise ValueError(p)
  for code in sequence:
   w.writerow([p,code,*stats(r[2] for r in rows if r[1]==code)])
with open('board_repeats.csv','x',encoding='utf8',newline='') as f:
 w=csv.writer(f)
 w.writerow('run stage n first_median_ms first_p95_ms ready_paint_median_ms ready_paint_p95_ms projection_ms raster_ms'.split())
 for tag in ('hchfCross','cross2','cross3'):
  lines=read(tag+'.txt')
  data=[r for r in lines if r and r[0]=='cross']
  first=[r for r in lines if r and r[0]=='initial']
  if not [int(r[1]) for r in data]==list(range(34))==[int(r[1]) for r in first] or any(r[8]!='0' for r in data):raise ValueError(tag)
  for name,a,b in [('cold',0,3),('warm',3,33),('updated',33,34)]:
   extra=['','']
   if a==33:
    tick=int(data[a][3]);spans=[(int(x),int(y),k) for x,y,k,v in read(tag+'.csv') if int(x)>=tick]
    end=next(y for x,y,k in spans if k=='ready')
    if (end-tick)*1000/freq>float(data[a][5])+.1:raise ValueError(tag)
    extra=[round(sum(y-x for x,y,k in spans if k==event and y<=end)*1000/freq,4) for event in ('pageValidateProject','boardRaster')]
   w.writerow([tag,name,b-a,*stats(r[2] for r in first[a:b])[1:3],*stats(r[5] for r in data[a:b])[1:3],*extra])
