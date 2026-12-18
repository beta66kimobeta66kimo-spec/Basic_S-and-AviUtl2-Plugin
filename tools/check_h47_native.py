"""Check native scratch evidence against real executable hash and the NumPy fixture oracle."""
import argparse
import hashlib
from pathlib import Path
import subprocess
import sys

m = Path('docs/research/benchmarks/phase_h/maturity')
parser = argparse.ArgumentParser()
parser.add_argument('exe', type=Path)
parser.add_argument('native', type=Path)
parser.add_argument('--reopen', type=Path, help='Separate scratch run for the two reopen drivers')
args = parser.parse_args()
first = args.native.resolve()/m
second = (args.reopen or args.native).resolve()/m
digest = hashlib.sha256(args.exe.read_bytes()).hexdigest()
for root in (first,second):
    if (root/'executable.txt').read_text().strip().lower()!=digest:
        raise SystemExit('Executable mismatch')
def check(root, name, lines):
    actual = (root/(name+'.txt')).read_text(encoding='utf-8-sig').splitlines()
    for line in lines:
        if not any(item.startswith(line) for item in actual):
            raise SystemExit(f'{name} missing {line}')
    if any('Exception' in item for item in actual):
        raise SystemExit(f'{name} failed')
    print(name, 'verified')
check(first,'hchxStep', ['ICIA,0,4,4 / 0.6','ICIA,0,9,9 / 1','ICIA,1,4,4 / 0.6','ICIA,1,9,Step 9 / 0.8'])
check(first,'hchxStepLive', ['stop,Cancelled','history,2','warning,Missing or stale analysis','ICIA,1,9,Step 9 / 0.8'])
check(first,'hchxTransfer', ['reopened,4','viz,png,'])
check(second,'hchcBoardTree', ['hits,0,2','hits,1,2'])
check(second,'hchcReopen', ['old,hxStepCheck,2,6,','old,hxFinalTree,4,3,','roundtrip,4'])
for root,name in [(first,'hchxTransfer'),(second,'hchcReopen-copy'),(second,'hchcBoardTree-board')]:
    # Replay without overwriting evidence. hxNativeOracle writes a sibling file.
    import tempfile, shutil
    with tempfile.TemporaryDirectory() as folder:
        target = Path(folder)/(name+'.bspj')
        shutil.copyfile(root/target.name, target)
        subprocess.run([sys.executable,'-E',m/'hxNativeOracle.py',target],check=True)
        results = target.with_suffix('.oracle.csv')
        saved = root/results.name
        if saved.exists():
            if saved.read_bytes()!=results.read_bytes():
                raise SystemExit(f'{name} changed on replay with current NumPy, compare the metrics')
        else:
            with saved.open('xb') as out:
                out.write(results.read_bytes())
print('Verified executable',digest)
