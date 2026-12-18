"""Summarize one native Performance kit. No extrapolation across methods or missing samples."""
import csv,sys,math
from pathlib import Path
d=Path(sys.argv[1])/'docs/research/benchmarks/phase_h/maturity'
def raw(name,prefix):
 with (d/('hc'+name+'.txt')).open(encoding='utf-8-sig') as f:
  return [row for row in csv.reader(f) if row and row[0]==prefix]
stats=[]
def measure(label,rows,i,n):
 if len(rows)!=n:raise ValueError((label,len(rows),n))
 a=sorted(float(r[i]) for r in rows)
 if not all(math.isfinite(x) and x>=0 for x in a):raise ValueError(label)
 stats.append([label,n,a[math.ceil(n/2)-1],a[math.ceil(.95*n)-1] if n>=30 else '',a[-1]])
modes=raw('hcMemory','mode')
if [r[1] for r in modes]!=list('2345670')+list('270')*30:raise ValueError('Unexpected view sequence')
for j,boundary in enumerate(('dispatch','paint','dwm'),2):
 measure('overview.cold.'+boundary,modes[:1],j,1)
 for off,key in enumerate(('overview','ecdf','table')):
  measure(key+'.warm.'+boundary,modes[7+off::3],j,30)
cross=raw('hfCross','cross')
first=raw('hfCross','initial')
if len(cross) not in (34,63):raise ValueError('revision count')
if len(cross)==63:
 if len(set(r[1] for r in raw('hfCross','editTop')))!=30:raise ValueError('distinct edits')
if not (list(range(len(cross)))==[int(r[1]) for r in cross]==[int(r[1]) for r in first]):raise ValueError('page order')
if not all(r[8]=='0' for r in cross):raise ValueError('DWM failed')
for tag,span,n in [('cold',slice(3),3),('warm',slice(3,33),30),('updated',slice(33,None),len(cross)-33)]:
 measure('board.'+tag+'.first',first[span],2,n)
 for i,name in enumerate(('dispatch','ready.paint','dwm'),4):measure('board.'+tag+'.'+name,cross[span],i,n)
for name in ('data-pad','pad-data','data-board','board-vis','vis-data'):
 rows=[r for r in raw('hfLife','extra') if r[1]==name][1:]
 if not all(r[4]=='0' for r in rows):raise ValueError('DWM failed')
 measure(name+'.dwm',rows,3,40)
for tag,n in [('resize',20),('sizing',30)]:measure(tag,raw('hfLife',tag),2,n)
with (d/'metrics.csv').open('x',encoding='utf-8',newline='') as f:
 w=csv.writer(f);w.writerow(['boundary_ms','n','p50','p95','max']);w.writerows(stats)
for r in raw('hcMemory','mem'):print(*r)
print(*[r for r in stats if r[0].endswith('.dwm') or r[0] in ('board.updated.first','resize','sizing')],sep='\n')


# Trace spans overlap. Retain absolute start/end offsets, not an additive total.
freq = int(sys.argv[2]) if len(sys.argv)>2 else None
if freq is not None:
 if freq<=0:raise ValueError('Invalid Stopwatch.Frequency')
 tick=int(cross[-1][3])
 with (d/'hchfCross.csv').open(encoding='utf-8-sig') as f:
  spans=[(int(a),int(b),k) for a,b,k,v in csv.reader(f) if int(a)>=tick]
 ready=next(b for a,b,k in spans if k=='ready')
 end=next(b for a,b,k in spans if k=='paint' and b>=ready)
 if (end-tick)*1000/freq>float(cross[-1][5])+0.1:raise ValueError('Check frequency and trace')
 with (d/'updated.csv').open('x',encoding='utf-8',newline='') as f:
  w=csv.writer(f);w.writerow(['event','start_ms','end_ms','duration_ms'])
  for a,b,k in spans:
   if b<=end:
    w.writerow([k,*[round(v*1000/freq,5) for v in (a-tick,b-tick,b-a)]])
