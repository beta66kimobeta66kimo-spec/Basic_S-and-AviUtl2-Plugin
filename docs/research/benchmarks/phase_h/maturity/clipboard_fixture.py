"""Generate synthetic files only. Never access the system clipboard."""
import csv
from pathlib import Path
for valid in (True, False):
 path=Path(__file__).with_name('mixed.tsv' if valid else 'invalid.tsv')
 with path.open('x',newline='',encoding='utf8') as f:
  w=csv.writer(f,delimiter='\t',quoting=csv.QUOTE_MINIMAL)
  for i in range(100000):
   w.writerow([9007199254740993+i if valid or i<99999 else 'bad-int','00017','  中文\nA\t"B"  ' if i%3==0 else '  test  ',str(bool(i%2)).lower(),'group',1.25,1.25,'' if i%7==0 else 1.25,1.25,1.25,1.25,1.25])
