"""Collect fresh native evidence. Supply completed Methods scratch root, kit and empty output."""
import csv, hashlib, re, shutil, sys
from pathlib import Path
from PIL import Image
scratch, kit, dest = map(Path, sys.argv[1:4])
dest.mkdir(parents=True,exist_ok=False)
m=Path("docs/research/benchmarks/phase_h/maturity")
primary=scratch/m
replay=Path(sys.argv[4])/m if len(sys.argv)==5 else primary
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
build=sha(kit/'BasicS.exe')
for source in {primary,replay}:
    if build!=(source/'executable.txt').read_text().strip().lower():
        raise ValueError('Different binary')
guide=(kit/'Documentation/Methods.md').read_text(encoding='utf8')
heads=[line for line in guide.splitlines() if line.startswith('### ')]
ids=dict(re.findall(r'^\|(\d+) ([^|]+)\|',Path('docs/research/H_FINAL_METHOD_MATRIX.md').read_text(encoding='utf8'),re.M))
assert len(heads)==len(ids)==47
with (m/'hxExports.csv').open(encoding='utf-8-sig') as f:
 rows=list(csv.DictReader(f))
assert [int(r['index']) for r in rows]==list(range(47))
with (dest/'matrix.csv').open('x',encoding='utf-8-sig',newline='') as f:
 out=csv.writer(f)
 out.writerow('id method build_id manual_heading execution png screen export_sha256 log same_pixels_as_previous status'.split())
 for row in rows:
    key=row['index']
    log=row['log']
    src=primary if log in ('hxFinal26.log','hxFinalStudy.log') else replay
    logfile=src/log
    raw=logfile.read_text(encoding='utf-8-sig') if logfile.exists() else ''
    ok=bool(re.search('^method,'+key+',(?:rows|modes),[1-9]',raw,re.M))
    if key=='46':ok='tree,3,rows,24' in raw and 'reopened,4' in raw
    if raw and not re.search(r'(?i)[a-z]:[\\/]|/Users/',raw):
        (dest/(Path(log).stem+'.txt')).write_text(raw,encoding='utf8')
    same=''; digest=''
    for kind in ('png','screen'):
        p=src/row[kind]
        if not p.exists():
            ok=False
            continue
        with Image.open(p) as img:
            assert img.format=='PNG' and min(img.size)>100
            img.load()
            assert any(b-a>20 for a,b in img.convert('RGB').getextrema())
            if kind=='png':
                digest=sha(p)
                with Image.open(m/row[kind]) as old:
                    same=old.size==img.size and old.convert('RGB').tobytes()==img.convert('RGB').tobytes()
        shutil.copyfile(p,dest/p.name)
    out.writerow([key,ids[key],build,heads[int(key)],'PASS' if ok else 'MANUAL PENDING',
                  Path(row['png']).name,Path(row['screen']).name,digest,Path(log).stem+'.txt',same,'CONDITIONAL'])
