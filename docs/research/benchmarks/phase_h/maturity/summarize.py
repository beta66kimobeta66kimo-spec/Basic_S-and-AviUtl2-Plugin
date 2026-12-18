from pathlib import Path
import math,statistics
d=Path(__file__).parent
print('run,kind,measure,N,cold,median,p95,p99,max,cpuDelta,peakWS,gdiMin,gdiMax,handlesMin,handlesMax')
for run in ['initial','after','boardFinal','selection2']:
 raw=(d/(run+'.log')).read_bytes()
 data=raw.decode('utf-16' if raw.startswith(b'\xff\xfe') else 'utf-8-sig')
 for k in range(3):
  rows=[list(map(float,line.split(',')[2:])) for line in data.splitlines() if line.startswith(f'sample,{k},')]
  assert len(rows)==31 and all(row[3]==0 for row in rows),(run,k,len(rows))
  if run=='selection2' and k==2:assert len(set(row[-1] for row in rows))>=2
  for j,measure in [(1,'dispatch'),(2,'fence')]:
   values=sorted(row[j] for row in rows[1:])
   print(run,k,measure,len(values),rows[0][j],round(statistics.median(values),4),values[28],values[29],max(values),rows[-1][4]-rows[0][4],max(r[5] for r in rows),*(fn(r[c] for r in rows) for c in [6,7] for fn in [min,max]),sep=',')
