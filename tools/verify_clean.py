"""Fresh local build from the working files, no network, checkout or deployment."""
from pathlib import Path
import argparse,hashlib,subprocess,shutil,csv,os
parser=argparse.ArgumentParser()
parser.add_argument('destination',type=Path)
parser.add_argument('--generator',default='Visual Studio 18 2026')
parser.add_argument('--jobs',type=int,default=4)
args=parser.parse_args()
root=Path.cwd().resolve()
base=args.destination.resolve()
if not (root/'CONSTITUTION.md').is_file() or base.is_relative_to(root) or args.jobs<1:
 raise SystemExit('Use the checkout root and a new external destination')
src=base/'snapshot'
build=base/'out'
base.mkdir(parents=True,exist_ok=False)
def check(file):
 if file.is_symlink() or getattr(file.lstat(),'st_file_attributes',0)&1024 or not file.resolve().is_relative_to(root):
  raise RuntimeError(f'Unexpected link: {file}')
def inputs():
 yield Path('CMakeLists.txt')
 for top in ['src','tests','include','docs/research/benchmarks/public_data','docs/research/benchmarks/phase_g']:
  for part in [*Path(top).parents,Path(top)]:check(part)
  for path,children,names in os.walk(top):
   for name in children:check(Path(path,name))
   for name in names:
    f=Path(path,name)
    if top.endswith('phase_g') and f.suffix not in ('.cpp','.h','.inl'):continue
    yield f
with (base/'inputs.csv').open('x',encoding='utf8',newline='') as stream:
 w=csv.writer(stream);w.writerow(['path','sha256'])
 for f in inputs():
  check(f)
  target=src/f
  target.parent.mkdir(parents=True,exist_ok=True)
  shutil.copyfile(f,target)
  digest=lambda path:hashlib.sha256(path.read_bytes()).hexdigest()
  if digest(f)!=digest(target):raise RuntimeError(f)
  w.writerow([f.as_posix(),digest(f)])
def run(tag,*cmd):
 print(tag,flush=True)
 with (base/(tag+'.log')).open('xb') as log:
  subprocess.run(cmd,stdout=log,stderr=subprocess.STDOUT,check=True)
run('configure','cmake','-S',src,'-B',build,'-G',args.generator,'-A','x64','-DBUILD_TESTING=ON')
for cfg in ('Release','Debug'):
 run('build'+cfg,'cmake','--build',build,'--config',cfg,'--parallel',str(args.jobs))
 run('test'+cfg,'ctest','--test-dir',build,'-C',cfg,'--output-on-failure')
