"""Alternating 100k × 32 restore validation. Pass old probe directory and new scratch root."""
import csv,sys,subprocess,io
from pathlib import Path
o,b=map(Path,sys.argv[1:])
with (b/'paired.csv').open('x',newline='') as f:
 w=csv.writer(f)
 for pair in range(5):
  for k in [pair%2,1-pair%2]:
   exe=[o/'after.exe',b/'new.exe'][k]
   header,*rows=csv.reader(io.StringIO(subprocess.check_output([exe,'100000','32','2'],text=True,timeout=120)))
   if not f.tell():w.writerow(['pair','variant',*header])
   assert len(rows)==18
   w.writerows([[pair,['old','new'][k],*r] for r in rows]);f.flush()
