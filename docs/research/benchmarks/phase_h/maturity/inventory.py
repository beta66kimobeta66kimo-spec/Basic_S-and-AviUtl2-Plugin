import subprocess, pathlib, csv, re
root=pathlib.Path(__file__).resolve().parent
def files(*args):
 return set(subprocess.check_output(['git','ls-files','-z',*args]).decode().strip('\0').split('\0'))-{''}
tracked=files()
other=files('--others','--exclude-standard')
release=pathlib.Path('build_pr120/Release')
ext={'.png','.jpg','.jpeg','.bmp','.gif','.ico','.svg','.ttf','.otf','.woff','.woff2','.webp','.cur'}
with (root/'release-review.csv').open('w',encoding='utf8',newline='') as o:
 w=csv.writer(o)
 w.writerow(['file','tracked','standalone_dir','bytes','review'])
 for name in sorted(tracked|other|{x.as_posix() for x in release.rglob('*') if x.is_file()}):
  f=pathlib.Path(name)
  if not f.is_file():continue
  kinds=[]
  if f.suffix.lower() in ext:kinds.append('asset-rights')
  if re.search(r'(license|copying|third.party|vendor|external/)',name,re.I):kinds.append('dependency')
  if f.is_relative_to(release):kinds.append('build-output')
  if f.suffix.lower() in {'.md','.h','.cpp','.ps1','.py','.txt','.json','.inl','.csv','.log','.cs','.cmake'} and f.stat().st_size<4000000:
   if re.search(rb'(?i)[a-z]:[\\/]+users[\\/]+',f.read_bytes().replace(b'\0',b'')):kinds.append('private-path-review')
  if kinds:w.writerow([name,int(name in tracked),int(f.is_relative_to(release)),f.stat().st_size,'+'.join(kinds)])
print('tracked',len(tracked),'other',len(other))
