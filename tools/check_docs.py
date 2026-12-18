"""Check local Markdown links and Statistics evidence from repository root."""
from pathlib import Path
from urllib.parse import unquote
import csv,hashlib,re,sys
root=Path.cwd().resolve()
if not (root/'CONSTITUTION.md').is_file():raise SystemExit('Run at project root')
files=sorted([*root.glob('*.md'),*(root/'docs').rglob('*.md'),*(root/'research').rglob('*.md')])
errors=[];total=0
def read(p):return p.read_text(encoding='utf-8-sig',errors='replace')
def plain(p):
 return re.sub(r'\x60[^\x60\n]+\x60','',re.sub(r'(?ms)^ {0,3}(\x60{3}|~~~).*?^\s*\1\s*$','',read(p)))
def anchors(p):
 s=read(p)
 names=set(re.findall(r'<a (?:name|id)="([^"]+)"',s))
 for title in re.findall(r'^#+\s+(.+)$',s,re.M):
  names.add(''.join(c for c in title.lower() if c.isalnum() or c in '- _').replace(' ','-'))
 return names
for f in files:
 for target in re.findall(r'(?:\]\(|^\s*\[[^\]\n]+\]:\s*)(<[^>\n]+>|[^ \t\n)]+)',plain(f),re.M):
  if re.match(r'^(https?:|mailto:|data:|//)',target):continue
  total+=1
  path,_,frag=unquote(target.strip('<>')).partition('#')
  p=(f.parent/path if path else f).resolve()
  if not p.is_relative_to(root) or not p.exists() or (frag and p.suffix.lower()=='.md' and frag not in anchors(p)):
   errors.append((str(f.relative_to(root)),target))
print('markdown',len(files),'local links',total,'issues',len(errors))
for issue in errors:print(*issue)
d=root/'docs/research/benchmarks/phase_h/maturity'
spec=read(root/'src/StatisticalEngine.cpp').split('static const std::vector<Method> methods{')[1].split('return methods;')[0]
ids=re.findall(r'\{"([^"]+)","[^"]+","[^"]+","[^"]+",\w+\}',spec)
matrix=read(root/'docs/research/H_FINAL_METHOD_MATRIX.md')
manual=read(root/'docs/statistics/README.md')
rows=list(csv.DictReader((d/'hxExports.csv').open(encoding='utf-8-sig')))
if not len(ids)==len(rows)==len(set(ids))==len(re.findall(r'^### ',manual,re.M))==len(re.findall(r'^\|\d+ ',matrix,re.M))>=47:raise SystemExit('coverage count')
for i,(mid,row) in enumerate(zip(ids,rows)):
 if f'|{i} {mid}|' not in matrix or f'|{mid}|' not in manual or f'id="m{i}"' not in manual or int(row['index'])!=i:raise SystemExit(mid)
 for k in ('screen','png','log'):
  file=(d/row[k]).resolve()
  if not file.is_relative_to(d) or not file.is_file() or file.stat().st_size==0:raise SystemExit(row[k])
  if k=='png' and hashlib.sha256(file.read_bytes()).hexdigest()!=row['sha256']:raise SystemExit(str(file))
print('IDs, method entries, screen and log presence, PNG hashes:',len(ids))
sys.exit(bool(errors))
