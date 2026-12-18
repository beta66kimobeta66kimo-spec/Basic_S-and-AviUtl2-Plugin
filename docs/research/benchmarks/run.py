"""Standard-library-only sequential runner, watchdog, raw CSV and statistics.
Reproduce: python docs/research/benchmarks/run.py
No dependencies are installed; benchmark processes have a 180 second deadline.
"""
import csv,ctypes,json,math,pathlib,statistics,subprocess,time,hashlib
ROOT=pathlib.Path(__file__).resolve().parent
RAW=ROOT/'raw';RAW.mkdir(exist_ok=True)
EXE=ROOT/'build/Release/storage_bench.exe'
class Memory(ctypes.Structure):
    _fields_=[('length',ctypes.c_ulong),('load',ctypes.c_ulong)]+[(x,ctypes.c_ulonglong) for x in ['total','available','page','pagefree','virtual','virtualfree','extended']]
def available():
    m=Memory();m.length=ctypes.sizeof(m);ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(m));return m.available
class Counters(ctypes.Structure):
    _fields_=[('cb',ctypes.c_ulong),('faults',ctypes.c_ulong)]+[(x,ctypes.c_size_t) for x in ['peak','working','peakPaged','paged','peakNonPaged','nonPaged','page','peakPage','private']]
def usage(p):
    c=Counters();c.cb=ctypes.sizeof(c)
    ctypes.windll.psapi.GetProcessMemoryInfo(ctypes.c_void_p(int(p._handle)),ctypes.byref(c),c.cb)
    return max(c.working,c.private)
manifest=[]
cases=[(l,n,k) for n in [10000,100000,1000000,10000000,100000000]
       for l,ks in [('basic',[65536]),('row',[65536]),('column',[65536]),('chunk',[4096,65536,262144]),('hybrid',[65536])] for k in ks]
for layout,n,chunk in cases:
    stem=f'{layout}-{n}-{chunk}';budget=min(1536*1024**2,max(0,available()-2*1024**3))
    command=[str(EXE),layout,str(n),str(chunk),str(budget)]
    before=time.monotonic();reason='';print(stem,flush=True)
    with (RAW/(stem+'.csv')).open('w',encoding='utf8') as out,(RAW/(stem+'.log')).open('w',encoding='utf8') as err:
        p=subprocess.Popen(command,cwd=RAW,stdout=out,stderr=err)
        while p.poll() is None:
            if time.monotonic()-before>180:reason='deadline'
            elif available()<1536*1024**2:reason='system free memory floor'
            elif usage(p)>budget:reason='process memory budget'
            if reason:p.kill();break
            time.sleep(.05)
        code=p.wait()
    manifest.append(dict(case=stem,command=command,exit=code,stop=reason,seconds=time.monotonic()-before,budget=budget))
    (RAW/'manifest.json').write_text(json.dumps(manifest,indent=2),encoding='utf8')
groups={}
for item in manifest:
    if item['exit']:continue
    for row in csv.DictReader((RAW/(item['case']+'.csv')).open(encoding='utf8')):
        key=tuple(row[x] for x in ['layout','rows','chunk','workers','operation'])
        groups.setdefault(key,[]).append(row)
summary=[]
for key,rows in groups.items():
    warm=[float(r['ms']) for r in rows if r['phase']=='warm'];ordered=sorted(warm)
    summary.append(dict(zip(['layout','rows','chunk','workers','operation'],key),median_ms=statistics.median(warm),p95_ms=ordered[math.ceil(.95*len(ordered))-1],stdev_ms=statistics.stdev(warm),cv=statistics.stdev(warm)/statistics.mean(warm) if statistics.mean(warm) else 0,first_call_ms=float(rows[0]['ms']),peak_ram=max(int(r['process_peak_ram_bytes']) for r in rows),median_allocations=statistics.median(int(r['new_calls']) for r in rows[1:]),median_allocated_bytes=statistics.median(int(r['new_requested_bytes']) for r in rows[1:]),estimated_copy_bytes=int(rows[0]['estimated_snapshot_payload_bytes'])))
with (ROOT/'summary.csv').open('w',newline='',encoding='utf8') as f:
    writer=csv.DictWriter(f,fieldnames=list(summary[0]));writer.writeheader();writer.writerows(summary)
speed=[]
for r in summary:
    if r['operation']!='pool_reduction':continue
    baseline=next(x for x in summary if x['operation']==r['operation'] and x['rows']==r['rows'] and x['workers']=='1')
    v=baseline['median_ms']/r['median_ms'];speed.append(dict(rows=r['rows'],workers=r['workers'],speedup=v,efficiency=v/int(r['workers'])))
(ROOT/'parallel.json').write_text(json.dumps(speed,indent=2))
# Standalone SVG; no plotting dependency or interactive service.
def chart(name,rows,title,value):
    width=920;height=65+len(rows)*27;maximum=max(v for _,v in rows) or 1
    body=[f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}"><rect width="100%" height="100%" fill="#f5f2f8"/><text x="16" y="25" font-family="sans-serif" font-size="16">{title}</text>']
    for i,(label,v) in enumerate(rows):
        y=50+i*27;body.append(f'<text x="15" y="{y+13}" font-size="12" font-family="sans-serif">{label}</text><rect x="310" y="{y}" width="{v/maximum*470:.2f}" height="18" fill="#87709f"/><text x="790" y="{y+13}" font-size="12">{v:.3f} {value}</text>')
    (ROOT/name).write_text(''.join(body)+'</svg>',encoding='utf8')
chart('storage.svg',[(f"{r['layout']} chunk={r['chunk']} n={r['rows']}",r['median_ms']) for r in summary if r['rows']=='1000000' and r['operation']=='column_scan_mean_variance'],'BENCH-F01: 1M numeric scan + exact-moment reduction (median)','ms')
chart('parallel.svg',[(f"n={r['rows']} workers={r['workers']}",r['speedup']) for r in speed],'BENCH-F02: fixed-chunk pool speedup against 1 pool worker','x')
print(json.dumps({'cases':len(manifest),'passed':sum(x['exit']==0 for x in manifest),'skipped_or_failed':sum(x['exit']!=0 for x in manifest),'sha256':hashlib.sha256(EXE.read_bytes()).hexdigest()}),flush=True)
