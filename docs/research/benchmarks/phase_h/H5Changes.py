"""Read-only inventory of repository sources relative to the H.3/4 orderReplay worktree."""
from pathlib import Path
from collections import Counter
import hashlib, subprocess, csv
out=Path(__file__).parent
def git(*args):
    return subprocess.check_output(['git','-c','core.quotepath=false',*args]).decode('utf-8').splitlines()
def sha(p):
    return hashlib.sha256(Path(p).read_bytes()).hexdigest().upper() if Path(p).is_file() else ''
prior={r['path']:r['sha256'] for r in csv.DictReader((out/'orderReplay-baseline.csv').read_text(encoding='utf-8-sig').splitlines())}
scope=['--','include','src','tests','CMakeLists.txt']
paths=set(git('ls-files','--cached','--others','--exclude-standard',*scope))
tracked=set(git('diff','HEAD','--name-only',*scope))
untracked=set(git('ls-files','--others','--exclude-standard',*scope))
c=Counter()
with (out/'h5MatrixGroup-sources.csv').open('w',newline='',encoding='utf8') as f:
    w=csv.writer(f)
    w.writerow(['path','git','orderReplay','sha256'])
    for p in sorted(paths|prior.keys()):
        h=sha(p)
        base=('absent' if p not in prior else 'identical' if prior[p]==h else 'changed' if h else 'missing')
        state='untracked' if p in untracked else 'modified' if p in tracked else 'clean'
        w.writerow([p,state,base,h])
        c[state,base]+=1
status=git('status','--short')
(out/'h5MatrixGroup-status.txt').write_text('\n'.join(git('rev-parse','HEAD')+status)+'\n',encoding='utf8')
print(c)
print(Counter(x[:2] for x in status))
