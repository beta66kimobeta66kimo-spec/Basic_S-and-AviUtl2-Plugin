"""Read-only inventory. Run from checkout root. Output must be a new external directory."""
from pathlib import Path
import sys,os,csv,hashlib,subprocess,collections,re,json
root=Path.cwd().resolve()
out=Path(sys.argv[1]).resolve()
assert (root/'CONSTITUTION.md').is_file() and root not in (out,*out.parents)
out.mkdir(exist_ok=False)
def git(*args):
 return set(subprocess.check_output(['git',*args]).decode().strip('\0').split('\0'))
tracked=git('ls-files','-z')
untracked=git('ls-files','--others','--exclude-standard','-z')
def write(name,head,rows):
 with (out/(name+'.csv')).open('w',encoding='utf-8-sig',newline='') as f:
  w=csv.writer(f);w.writerow(head.split());w.writerows(rows)
dirs=collections.defaultdict(collections.Counter)
counts=collections.Counter()
duplicates=collections.defaultdict(list)
files=[]; refs=collections.Counter(); texts={}; flags=[]; skipped=[]
sensitive={'path':rb'(?i)(?:[a-z]:[\\/]+(?:Users|Program Files|Temp)|/home/|/Users/)', 'email':rb'[\w.+-]{1,100}@[\w.-]+\.[a-zA-Z]{2,}', 'credential':rb'(?:-----BEGIN \w+ PRIVATE KEY|gh[pousr]_[A-Za-z0-9]{24,}|AKIA[A-Z0-9]{16}|sk-[a-zA-Z0-9_-]{30,})'}
# Optional unchanged-file cache for follow-up comparisons. Baselines hash every file.
# Reuse only when size and mtime match a prior run of this version.
old={}
if len(sys.argv)>2:
 with Path(sys.argv[2]).open(encoding='utf-8-sig') as stream:
  old={r['path']:r for r in csv.DictReader(stream)}
for base,folders,names in os.walk('.',onerror=lambda e:skipped.append([e.filename,e.errno])):
 for n in folders[:]+names[:]:
  f=Path(base,n)
  if f.is_symlink() or getattr(f.lstat(),'st_file_attributes',0)&1024:
   (folders if n in folders else names).remove(n);skipped.append([str(f),'link'])
 for n in names:
  f=Path(base,n);p=f.as_posix();e=f.suffix.lower();top=f.parts[0]
  build=top.startswith('build') or top=='Testing'
  state='metadata' if top=='.git' else 'tracked' if p in tracked else 'untracked' if p in untracked else 'ignored'
  kind='git' if top=='.git' else 'test-exe' if e=='.exe' and 'test' in n.lower() else 'intermediate' if e in ('.obj','.ilk','.pdb','.tlog','.lib') else 'build' if build else 'code' if e in '.cpp .inl .h .hpp .c .cc'.split() else 'markdown' if e=='.md' else 'document' if e in '.txt .pdf .docx .html .bib .rst'.split() else 'image' if e in '.png .svg .jpg .jpeg .ico .bmp .webp'.split() else 'font' if e in '.ttf .otf .woff .woff2'.split() else 'raw' if e in '.csv .log .tsv .json .bspj'.split() else 'other'
  cat='G' if top=='.git' else 'C' if build else 'B' if 'benchmarks' in f.parts else 'D' if n.startswith('PR') else 'A' if top in ['src','include','tests','docs','research'] or state=='tracked' else 'G'
  try:
   size=f.stat().st_size
   stamp=f.stat().st_mtime_ns
   if p in old and str(stamp)==old[p].get('mtime_ns') and str(size)==old[p]['bytes']:
    h=old[p]['sha256']
   else:
    digest=hashlib.sha256()
    with f.open('rb') as stream:
     for block in iter(lambda:stream.read(1048576),b''):digest.update(block)
    h=digest.hexdigest()
  except OSError as ex:skipped.append([p,ex.errno]);continue
  lines=0;risks=[]
  if not build and top!='.git' and size<16000000 and e in '.cpp .h .inl .hpp .c .md .txt .yml .yaml .py .ps1 .csv .json .log .js .html .cs .bat .cmake .xml .svg .bib .ini .tsv'.split():
   b=f.read_bytes().replace(b'\0',b'')
   risks=[k for k,v in sensitive.items() if re.search(v,b)]
   if risks:flags.append([p,state,';'.join(risks)])
   if kind=='code':lines=len(b.splitlines())
   if e not in ['.csv','.log','.tsv']:
    refs.update(set(re.findall(rb'[\w.-]+\.[a-z0-9]{1,9}',b.lower())))
   if kind=='code':texts[p]=[lines,b.count(b'#include'),b.count(b'InvalidateRect('),b.count(b'Layout('),b.count(b'CreateWindowEx'),b.count(b'extern ')]
  if top!='.git':duplicates[h].append([p,size,state,cat])
  files.append([p,size,state,kind,cat,h,lines,';'.join(risks),stamp])
  for k in [state,kind,cat]:counts[k]+=1;counts[k+'.bytes']+=size
  counts['lines']+=lines
  for folder in f.parents:dirs[folder.as_posix()].update(files=1,bytes=size,lines=lines)
write('files','path bytes git kind class sha256 lines flags mtime_ns',files)
write('directories','path files bytes lines',([k,v['files'],v['bytes'],v['lines']] for k,v in sorted(dirs.items())))
write('duplicates','sha256 path bytes git class',([k,*r] for k,g in duplicates.items() if len(g)>1 for r in g))
write('review','path git flags',flags)
write('no-name-reference','path git kind',([p,state,kind] for p,size,state,kind,*_ in files if kind in ('image','font','markdown','code') and not refs[Path(p).name.lower().encode()]))
write('assets','path bytes git kind sha256 review',([p,size,state,kind,h,'UNKNOWN'] for p,size,state,kind,cat,h,*_ in files if kind in ('image','font')))
write('code','path lines includes invalidate layout create extern',([k,*v] for k,v in sorted(texts.items(),key=lambda x:-x[1][0])))
write('skipped','path reason',skipped)
summary=dict(counts,total=dirs['.']['bytes'],files=len(files),skipped=len(skipped),flags=len(flags),groups=sum(len(g)>1 for g in duplicates.values()),extra=sum((len(g)-1)*g[0][1] for g in duplicates.values()))
(out/'summary.json').write_text(json.dumps(summary,indent=2))
print(summary)
