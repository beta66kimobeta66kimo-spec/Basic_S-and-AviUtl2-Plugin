"""Join two inventory.py outputs to the reviewed migration. Never follow archive paths."""
import csv,sys,re,collections,shutil
from pathlib import Path
before,after,manifest,out=map(Path,sys.argv[1:])
if Path.cwd().resolve() in [out.resolve(),*out.resolve().parents]:raise ValueError('external review directory required')
out.mkdir(exist_ok=False)
def read(path):
 with path.open(encoding='utf-8-sig',newline='') as f:return list(csv.DictReader(f))
def save(name,columns,rows):
 with (out/name).open('x',newline='',encoding='utf8') as f:
  w=csv.writer(f);w.writerow(columns.split());w.writerows(rows)
moved={r['from']:r for r in read(manifest)}
old,new=[read(d/'files.csv') for d in (before,after)]
names=collections.defaultdict(set)
for row in old+new:
 p=row['path']
 if not p.startswith('.git/'):names[Path(p).name.lower()].add(p)
refs=collections.defaultdict(set)
boundaries={
 'project':r'ResolveProjectResourcePath|MakeProjectRelativeResourcePath|ProjectSerializer::(?:Load|Save)',
 'runtime':r'GetModuleFileName|LoadLibrary|LoadImage|LoadIcon|AddFontResource|GetOpenFileName|GetSaveFileName|SHGetKnownFolderPath',
 'temporary':r'GetTempPath|temp_directory_path|TemporaryDirectory|\$env:TEMP',
 'cwd':r'current_path|current_directory|GetCurrentDirectory|Path\.cwd|Resolve-Path|GetFullPathName',
 'absolute':r'[a-zA-Z]:[\\/](?!/)|/Users/|/home/',
 'build':r'(?i)include_directories|target_link_libraries|configure_file|add_test|CMAKE_(?:SOURCE|BINARY)_DIR',
 'legacy':r'build-pr118f'
}
boundary_refs=[]
for row in new:
 p=Path(row['path'])
 if p.parts[0].startswith(('build','.git','dist')) or int(row['bytes'])>8*1024*1024:continue
 if p.suffix.lower() not in '.cpp .c .h .rc .inl .hpp .md .txt .py .ps1 .bat .cmake .cs .yml .json .html .css .js .cff'.split():continue
 content=p.read_text(encoding='utf8',errors='replace')
 for kind,pattern in boundaries.items():
  if re.search(pattern,content):
   boundary_refs.extend((p.as_posix(),i,kind) for i,line in enumerate(content.splitlines(),1) if re.search(pattern,line))
 for name in set(re.findall(r'[\w.-]+\.[\w]+',content.lower())) & names.keys():
  for target in names[name]:
   if target!=p.as_posix():refs[target].add(p.as_posix())
save('dependencies.csv','referencer basename_candidate ambiguous',((s,t,len(names[Path(t).name.lower()])>1) for t in sorted(refs) for s in sorted(refs[t])))
save('path_boundaries.csv','path line kind',sorted(boundary_refs))
def annotate(row):
 p=row['path'];path=Path(p);kind=row['kind'];top=path.parts[0]
 built=top.startswith('build')
 module='/'.join(path.parts[:2]) if len(path.parts)>2 else top if len(path.parts)>1 else 'root'
 scope='PUBLIC REVIEW REQUIRED'
 if built or top=='tools' or p.startswith(('docs/development/','docs/validation/')) or 'benchmarks' in path.parts:scope='INTERNAL ONLY'
 if top in ('.git','.vs','.vscode') or row['flags'] or p.startswith('docs/internal/'):scope='PRIVATE'
 if p in moved:scope='ARCHIVED'
 action='preserve'
 if p in moved:
  if row['sha256'].lower()!=moved[p]['sha256'].lower():raise ValueError(p)
  action=moved[p]['to']
 elif scope=='PRIVATE':action='restrict and review'
 elif built:action='hold for active path or provenance review'
 risk='critical' if top in ('.git','src','include','tests') or p=='CMakeLists.txt' else 'low' if p in moved else 'review'
 return [*row.values(),module,scope,action,risk,'build-specific intermediate' if p in moved else 'not assumed',len(refs[p])]
for label,source,rows in [('before',before,old),('after',after,new)]:
 fields=' '.join(rows[0])+' module scope action risk regeneration potential_references'
 save(label+'-tree.csv',fields,map(annotate,rows))
 for f in source.iterdir():
  if f.is_file() and f.suffix in ('.csv','.json'):shutil.copyfile(f,out/(label+'-'+f.name))
save('document_scope.csv',fields,(annotate(r) for r in new if r['kind'] in ('document','markdown') or r['path'].startswith(('docs/','research/'))))
a={r['path']:r['sha256'] for r in old};b={r['path']:r['sha256'] for r in new}
save('changes.csv','path change sha_before sha_after',((p,'archived' if p in moved else 'new' if p not in a else 'missing' if p not in b else 'changed',a.get(p,''),b.get(p,'')) for p in sorted(a.keys()|b.keys()) if a.get(p)!=b.get(p)))
print('files',len(old),len(new),'moved',len(moved),'unaccounted',len(a.keys()-b.keys()-moved.keys()))
