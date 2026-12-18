"""Retain fresh-process trial zero and show the warm median separately."""
import csv,sys,statistics
from collections import defaultdict
groups=defaultdict(dict)
with open(sys.argv[1],encoding='utf-8-sig') as f:
 for row in csv.DictReader(f):
  key=tuple(row[s] for s in ('variant','rows','variables','trial'))
  assert row['stage'] not in groups[key]
  groups[key][row['stage']]=row
summary=defaultdict(list)
for (version,n,p,i),r in groups.items():
 assert len(r)==9
 def diff(a,b='base',field='private_bytes'):
  return (int(r[a][field])-int(r[b][field]))/2**20
 summary[version,n,p,'warm' if int(i) else 'first'].append([
 diff('compute','construct'),diff('publish','compute'),diff('refresh','publish'),diff('restore','refresh'),
 diff('verify','construct'),diff('released'),int(r['released']['peak_bytes'])/2**20,
 *[float(r[stage]['ms']) for stage in ('compute','publish','snapshot','refresh','restore')]])
with open(sys.argv[2],'x',newline='',encoding='utf8') as f:
 w=csv.writer(f)
 w.writerow('variant rows variables run repeats compute_MiB publish_MiB two_copies_MiB restore_MiB retained_over_data_MiB release_minus_start_MiB process_peak_ws_MiB compute_ms publish_ms snapshot_ms refresh_ms restore_ms'.split())
 for key,rows in summary.items():
  assert len(rows)==(1 if key[-1]=='first' else 3)
  w.writerow([*key,len(rows),*[round(statistics.median(a),5) for a in zip(*rows)]])
