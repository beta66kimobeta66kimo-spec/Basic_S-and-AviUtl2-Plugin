"""Run on the collected, redacted RC47 evidence directory. stdlib only."""
import csv, math, statistics as st, sys
from pathlib import Path
root=Path(sys.argv[1])
build=(root/'executable.txt').read_text().strip().lower()
candidate=(root/'final/executable.txt').read_text().strip().lower()
def read(file,records=False):
    with file.open(encoding='utf-8-sig',newline='') as f:
        return list((csv.DictReader if records else csv.reader)(f))
def save(name,header,rows):
    with (root/name).open('w',encoding='utf-8',newline='') as f:
        w=csv.writer(f)
        w.writerow(header.split())
        w.writerows(rows)
data=[]
def add(exp,run,op,i,ms,n='',p='',cards='',cache='',state='repeat',warm='',pb='',ws='',peak='',gdi='',user='',handles='',threads='',note='',version=build,status='PASS'):
    assert math.isfinite(float(ms)) and float(ms)>=0
    data.append([exp,version,run,op,n,p,cards,cache,state,i,warm,ms,pb,ws,peak,gdi,user,handles,threads,status,note])
for file in [root.parent/'h47R/clean.csv',root/'current.csv']:
    for r in read(file,True):
        a,b,i=r['rows'],r['variables'],r['trial']
        add(file.stem,r['variant']+'-'+a+'x'+b,r['stage'],i,r['ms'],a,b,state='first' if i=='0' else 'repeat',warm=int(i=='0'),pb=r['private_bytes'],ws=r['working_bytes'],peak=r['peak_bytes'],gdi=r['gdi'],user=r['user'],handles=r['handles'],version=r['probe_sha256'])
series={}
for file in sorted(root.glob('hchfCross*.txt')):
    rows=read(file)
    initial={int(r[1]):r[2] for r in rows if r and r[0]=='initial'}
    for r in rows:
        if not r or r[0]!='cross':continue
        i=int(r[1])
        cache='cold-page' if i<3 else 'warm' if i<33 else 'revision'
        for op,value in zip(['dispatch','initial','ready-paint','composed'],[r[4],initial[i],r[5],r[6]]):
            add('board',file.stem,op,i,value,100000,12,12,cache,peak=r[10],gdi=r[11],handles=r[12],note='surfaceHit='+r[7],status='PASS' if r[8]=='0' else 'FAIL',version=candidate if file.stem.endswith('B') else build)
            if r[8]=='0':series.setdefault((file.stem,cache,op),[]).append(float(value))
for suffix,exe in [('',build),('B',candidate)]:
    for i,r in enumerate(read(root/f'hchfLife{suffix}.txt')):
        if r and r[0]=='extra':
            add('workspace','life'+suffix,r[1],i,r[3],100000,12,12,ws=r[6],gdi=r[7],handles=r[8],status='PASS' if r[4]=='0' else 'FAIL',version=exe)
    map_id=(root/f'map{suffix}.sha256').read_text().strip().lower()
    for r in read(root/f'map{suffix}.csv',True):
        add('map',r['nodes'],r['operation'],r['sample'],r['fence_ms'],warm=int(r['sample']=='0'),ws=r['working_bytes'],peak=r['peak_bytes'],gdi=r['gdi'],handles=r['handles'],note='node count in run_id',status='PASS' if r['dwm_hr']=='0' else 'FAIL',version=map_id)
    for prefix in ('hchcMemory','single'):
        trial=0
        for r in read(root/f'{prefix}{suffix}.txt'):
            if not r:continue
            if r[0]=='table_fence':
                add('analysis',prefix+suffix,'table_fence',0,r[1],100000,32,state='first',note='measures='+('1' if prefix=='single' else '32'),version=exe,status='PASS' if r[2]=='0' else 'FAIL')
            if r[0]=='mode':
                add('analysis',prefix+suffix,'mode-'+r[1],trial,r[4],100000,32,warm=int(trial<7),version=exe)
                trial+=1
for file in root.glob('*resources.csv'):
    for i,r in enumerate(read(file,True)):
        add('lifecycle',file.stem,r['command'],i,r['send_dwm_ms'],pb=r['private'],ws=r['working'],peak=r['peak_ws'],gdi=r['gdi'],user=r['user'],handles=r['handles'],threads=r['threads'],note='t_ms='+r['elapsed_ms'],version=candidate if file.name.startswith('smokeB') else build)
save('study.csv','experiment_id build_id run_id operation dataset_rows dataset_columns chart_count cache_state process_state iteration warmup elapsed_ms private_bytes working_set_bytes peak_working_set_bytes gdi_objects user_objects handle_count thread_count status notes',data)
stats=[];points=[]
for key,a in series.items():
    a.sort();n=len(a)
    q=lambda p:a[math.ceil(n*p)-1]
    stats.append([*key,n,st.mean(a),st.median(a),st.stdev(a) if n>1 else '',min(a),q(.25),q(.50),q(.75),q(.95) if n>=30 else '',max(a),sum(x>100 for x in a)/n])
    points.extend([*key,x,a.count(x),sum(y<=x for y in a)/n] for x in sorted(set(a)))
save('board.csv','run cache operation n mean median sd min q1 p50 q3 p95 max fraction_over100',stats)
save('ecdf.csv','run cache operation ms count F',points)
# Time ranges overlap (background jobs, nested calls). Never add these as a total.
trace=[]
for file in sorted(root.glob('hchfCross*.txt')):
    spans=[(int(a),int(b),name) for a,b,name,v in read(file.with_suffix('.csv'))]
    for r in read(file):
        if not r or r[0]!='cross':continue
        start=int(r[3]); freq=int((root/'frequency.txt').read_text().strip())
        ready=next(b for a,b,k in spans if a>=start and k=='ready')
        paint=next(b for a,b,k in spans if a>=start and k=='paint' and b>=ready)
        assert (paint-start)*1000/freq<=float(r[5])+.1
        for a,b,k in spans:
            if start<=a<=b<=paint:
                trace.append([file.stem,r[1],k,(a-start)*1000/freq,(b-start)*1000/freq,(b-a)*1000/freq])
save('phases.csv','run iteration phase start_ms end_ms duration_ms',trace)
# Direct SVG from raw samples. Whiskers min/max. Log scale maps 0 to the origin.
for name in sorted({k[0] for k in series}):
    groups=[(c,o,series[(name,c,o)]) for c in ('cold-page','warm','revision') for o in ('initial','composed')]
    maximum=max(max(v) for c,o,v in groups)
    x=lambda t:round(220+620*math.log1p(t)/math.log1p(maximum*1.1),2)
    g=['<svg xmlns="http://www.w3.org/2000/svg" width="900" height="638" viewBox="0 0 900 638" font-family="Segoe UI, sans-serif" font-size="14" fill="#302e47">',
       '<rect width="900" height="638" fill="#faf9fe"/>',
       '<text x="24" y="36" font-size="22">Dashboard · '+name+' · latency (ms)</text>',
       '<text x="24" y="63">Min – Q1 – P50 – Q3 – max   /   Empirical CDF below   /   log(1 + ms)</text>']
    for t in [0,1,5,10,20,50,100,200,500,1000,2000,5000]:
        if t>maximum*1.1:continue
        color='#d26949' if t==100 else '#dedce6'
        g.append(f'<path d="M{x(t)} 88 V575" stroke="{color}" /><text text-anchor="middle" x="{x(t)}" y="598">{t}</text>')
    for t in (0,.25,.5,.75,1):
        y=575-210*t
        g.append(f'<text x="170" y="{y+4}">{t:.2f}</text><path d="M220 {y} H840" stroke="#dedce6"/>')
    for i,(c,o,v) in enumerate(groups):
        n=len(v)
        col=['#346787','#7352b3','#a74062'][i//2]
        dash='stroke-dasharray="5 3"' if i%2==0 else ''
        a,b,m,d,f=[x(v[max(0,math.ceil(n*p)-1)]) for p in (0,.25,.5,.75,1)]
        y=105+i*39
        g.append(f'<text x="24" y="{y+5}" fill="{col}">{c} · {o} ({n})</text><path d="M{a} {y} H{f}" stroke="{col}" {dash}/><rect x="{b}" y="{y-9}" width="{d-b}" height="18" fill="{col}" fill-opacity=".21" stroke="{col}"/><path d="M{m} {y-10} v20" stroke="{col}" stroke-width="3"/>')
        path='M220 575'+''.join(f' H{x(t)} V{575-210*(j+1)/n:.2f}' for j,t in enumerate(v))+' H840'
        g.append(f'<path d="{path}" stroke="{col}" stroke-width="2" fill="none" {dash}/>')
    g.append('<text x="24" y="625">Dashed = initial · solid = composed · vertical reference = 100 ms · same process</text></svg>')
    (root/(name+'.svg')).write_text('\n'.join(g),encoding='utf8')
