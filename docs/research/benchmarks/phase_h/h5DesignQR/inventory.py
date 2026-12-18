"""Local-only inventory. No content, credentials or user paths in report."""
import subprocess,os,csv,re,hashlib
from collections import Counter,defaultdict
from pathlib import Path
out=Path(__file__).parent
def git(*args):
    return subprocess.check_output(['git','-c','core.quotepath=false',*args]).decode().splitlines()
def digest(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest().upper()
base={r['path']:r['sha256'] for r in csv.DictReader((out.parent/'h5MatrixGroup-sources.csv').read_text(encoding='utf-8-sig').splitlines())}
now=set(git('ls-files','--cached','--others','--exclude-standard','--','src','include','tests','CMakeLists.txt'))
with (out/'changes.csv').open('w',newline='') as f:
    w=csv.writer(f);w.writerow(['path','before','after'])
    for p in sorted(now|set(base)):
        h=digest(p) if Path(p).is_file() else ''
        if h!=base.get(p):w.writerow([p,base.get(p,''),h])
count=Counter();size=Counter();flags=Counter();buckets=defaultdict(list)
for top,dirs,files in os.walk('.',followlinks=False):
    dirs[:]=[x for x in dirs if x!='.git' and not (Path(top)/x).is_symlink()]
    for name in files:
        path=Path(top)/name
        if path.is_symlink():continue
        s=path.as_posix()
        if s.startswith(out.as_posix()+'/'):continue
        ext=path.suffix.lower()
        kind=path.parts[0] if len(path.parts)>1 else 'root'
        if not kind.startswith('build'):
            if ext in ('.tmp','.bak','.log','.dmp'):kind='temp and logs'
            elif ext in ('.png','.jpg','.bmp'):kind='images'
            elif ext in ('.csv','.tsv','.bspj','.xlsx') and 'benchmarks' not in s:kind='data candidates'
            elif 'benchmarks/' in s:kind='benchmarks'
            elif 'docs/research/' in s:kind='research docs'
            if re.search(r'(?i)(token|credential|private|\.env|\.pem|\.pfx|secret)',name):flags['review filenames']+=1
            if ext in ('.md','.txt','.ps1','.py','.cpp','.h','.inl','.log') and path.stat().st_size<2**21:
                data=path.read_bytes()
                if re.search(rb'(?i)[a-z]:[\\/]Users[\\/]',data):flags['absolute user paths']+=1
                if re.search(rb'BEGIN [A-Z ]*PRIVATE KEY|gh[pousr]_[A-Za-z0-9]{30,}|AKIA[A-Z0-9]{16}',data):flags['secret pattern hits']+=1
            if 4096<=path.stat().st_size<=8*2**20:buckets[path.stat().st_size].append(path)
        count[kind]+=1;size[kind]+=path.stat().st_size
with (out/'inventory.csv').open('w',newline='') as f:
    w=csv.writer(f);w.writerow(['bucket','files','bytes'])
    for k in sorted(count):w.writerow([k,count[k],size[k]])
dupes=0
for paths in buckets.values():
    if len(paths)>1:dupes+=len(paths)-len({digest(p) for p in paths})
print(dupes,flags)
print('history filename candidates',sum(bool(re.search(r'(?i)(credential|\.env|\.pem|\.pfx|secret)',name)) for name in set(git('log','--all','--name-only','--pretty=format:'))))
print('HEAD',*git('rev-parse','HEAD'),'status',Counter(x[:2] for x in git('status','--short')))
