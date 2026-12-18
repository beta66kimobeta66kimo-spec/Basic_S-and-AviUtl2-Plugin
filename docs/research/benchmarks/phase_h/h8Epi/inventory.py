"""Read-only inventory. Emits aggregate counts only. No publication clearance."""
from pathlib import Path
import hashlib,re,subprocess,json,collections
root=Path('.')
sizes=collections.defaultdict(list)
summary={}
paths=assets=0
for item in root.iterdir():
    if item.name=='.git' or item.is_symlink(): continue
    build=item.name.startswith('build') and item.is_dir()
    files=total=0
    for f in item.rglob('*') if item.is_dir() else [item]:
        if not f.is_file() or f.is_symlink():continue
        n=f.stat().st_size;files+=1;total+=n
        if build:continue
        if 4096<=n<=8*1024**2:sizes[n].append(f)
        if f.suffix.lower() in ('.png','.svg','.ico','.ttf','.otf'):assets+=1
        if n<=2*1024**2 and f.suffix.lower() in ('.log','.txt','.md','.py','.ps1','.cpp','.h','.inl','.json','.csv','.html'):
            paths+=bool(re.search(rb'[A-Za-z]:[\\/]+Users[\\/]',f.read_bytes(),re.I))
    if build:summary[item.name]=[files,total]
extra=0
for group in sizes.values():
    if len(group)>1:extra+=len(group)-len({hashlib.sha256(f.read_bytes()).digest() for f in group})
history=subprocess.check_output(['git','rev-list','--objects','--all']).splitlines()
sensitive=sum(bool(re.search(rb'(?i)(/| )(\.env|id_rsa|[^/]+\.(pfx|pem|key))$',row)) for row in history)
print(json.dumps(dict(build_files_bytes=summary,build_total_bytes=sum(x[1] for x in summary.values()),
 duplicate_extra_occurrences=extra,user_path_files=paths,image_font_candidates=assets,
 history_object_filename_candidates=sensitive),indent=2))
