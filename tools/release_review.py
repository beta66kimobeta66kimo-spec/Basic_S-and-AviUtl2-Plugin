"""Summarize local inventory and reachable Git trees without printing sensitive matches."""
import csv,sys,re,subprocess,json,collections
from pathlib import Path
src=Path(sys.argv[1])
dest=Path('docs/development/inventory')
dest.mkdir(parents=True,exist_ok=False)
def output(n,h,values):
 with (dest/(n+'.csv')).open('x',encoding='utf-8-sig',newline='') as f:
  w=csv.writer(f);w.writerow(h.split());w.writerows(values)
def rows(name):
 with (src/(name+'.csv')).open(encoding='utf-8-sig') as f:return list(csv.DictReader(f))
def git(*args):return subprocess.check_output(['git',*args])
files=rows('files')
out=collections.defaultdict(lambda:[0,0])
for f in files:
 key=(f['path'].split('/')[0] if '/' in f['path'] else '(root)',f['git'],f['kind'])
 out[key][0]+=1;out[key][1]+=int(f['bytes'])
output('baseline','root state kind files bytes',([*key,*value] for key,value in sorted(out.items())))
for name in ['code','assets','review','no-name-reference','duplicates','directories']:
 data=rows(name)
 output(name,' '.join(data[0]),(v.values() for v in data))
history=[]
cat=subprocess.Popen(['git','cat-file','--batch'],stdin=subprocess.PIPE,stdout=subprocess.PIPE)
for revision in git('rev-list','--all').decode().splitlines():
 counts=collections.Counter()
 for line in git('ls-tree','-rlz',revision).split(b'\0'):
  if not line:continue
  meta,file=line.split(b'\t',1)
  mode,kind,oid,size=meta.split()
  if kind!=b'blob' or int(size)>8000000:counts['skip']+=1;continue
  cat.stdin.write(oid+b'\n');cat.stdin.flush()
  hdr=cat.stdout.readline().split()
  if hdr!=[oid,kind,size]:raise ValueError(hdr)
  data=cat.stdout.read(int(size))
  if cat.stdout.read(1)!=b'\n':raise ValueError('truncated blob')
  if b'\0' in data[:512]:counts['binary']+=1;continue
  counts['text']+=1
  counts['local']+=bool(re.search(rb'(?i)([a-z]:[\\/]+Users[\\/]|/home/|/Users/)',data))
  counts['email']+=bool(re.search(rb'[\w.+-]{1,100}@[\w.-]{1,120}\.[a-zA-Z]{2,}',data))
  counts['token']+=bool(re.search(rb'(-----BEGIN \w+ PRIVATE KEY|gh[pousr]_[A-Za-z0-9]{24,}|AKIA[A-Z0-9]{16}|sk-[a-zA-Z0-9_-]{30,})',data))
 history.append([revision,*[counts[k] for k in 'text local email token binary skip'.split()]])
cat.stdin.close()
if cat.wait():raise RuntimeError('git cat-file failed')
output('history','commit text local email token binary skip',history)
print(history)
print('flags',collections.Counter(v['flags'] for v in rows('review')))
print('asset states',collections.Counter(v['git'] for v in rows('assets')))
print('tracked build',sum(1 for f in files if f['class']=='C' and f['git']=='tracked'))
