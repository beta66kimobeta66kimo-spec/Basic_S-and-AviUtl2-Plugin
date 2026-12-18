"""Verify saved results without rerunning benchmarks; record artifact fingerprints."""
import collections
import csv
import hashlib
import json
import pathlib
import subprocess
import xml.etree.ElementTree as ET

ROOT = pathlib.Path(__file__).resolve().parent
REPO = ROOT.parents[2]
manifest = json.loads((ROOT / 'raw/manifest.json').read_text())
groups = collections.defaultdict(set)
samples = collections.Counter()
raw_count = 0
errors = []
warnings = []
for case in manifest:
    if case['exit'] == 3:
        if 'SKIP resource' not in (ROOT / 'raw' / (case['case'] + '.log')).read_text():
            errors.append('Unexplained skip: ' + case['case'])
        continue
    if case['exit'] != 0 or case['stop']:
        errors.append('Failed/stopped: ' + case['case'])
        continue
    with (ROOT / 'raw' / (case['case'] + '.csv')).open() as f:
        for row in csv.DictReader(f):
            raw_count += 1
            groups[(row['rows'], row['operation'])].add(row['result'])
            samples[(case['case'], row['workers'], row['operation'])] += 1
            if float(row['ms']) <= 0:
                warnings.append('Below timer resolution / possible optimized-away edit: ' + case['case'] + ':' + row['operation'])
for key, values in groups.items():
    if len(values) != 1:
        errors.append('Result mismatch: ' + str(key))
for key, count in samples.items():
    if count != 6:
        errors.append('Incomplete repetitions: ' + str(key))
for name in ['storage.svg', 'parallel.svg']:
    ET.parse(ROOT / name)
# Annotate derived summaries without altering measured raw data.
with (ROOT / 'summary.csv').open(newline='') as f:
    summary = list(csv.DictReader(f))
for row in summary:
    row['measurement_status'] = ('EXCLUDED_POSSIBLE_OPTIMIZATION_OR_TIMER_RESOLUTION'
        if row['operation'] == 'single_cell_edit_restore' else 'SEE_SCOPE_LIMITATIONS')
with (ROOT / 'summary.csv').open('w', newline='') as f:
    writer = csv.DictWriter(f, fieldnames=list(summary[0]))
    writer.writeheader()
    writer.writerows(summary)
paths = [ROOT / n for n in ['storage_bench.cpp', 'CMakeLists.txt', 'run.py',
         'verify_results.py', 'build/Release/storage_bench.exe', 'summary.csv', 'parallel.json']]
paths += [REPO / 'include/TypedDataset.h']
paths += sorted((ROOT / 'raw').glob('*'))
hashes = {str(p.relative_to(REPO)): hashlib.sha256(p.read_bytes()).hexdigest()
          for p in paths if p.is_file()}
result = dict(verified_date='2026-12-04 Asia/Taipei',
    base_commit=subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=REPO, text=True).strip(),
    cases=len(manifest), successful=sum(c['exit'] == 0 for c in manifest),
    resource_skipped=sum(c['exit'] == 3 for c in manifest), raw_samples=raw_count,
    operation_worker_groups=len(samples), equal_result_groups=len(groups), errors=errors, warnings=warnings,
    excluded_performance_operations=['single_cell_edit_restore'],
    scope='Checks returned scalar summaries, repetitions, skip reasons and SVG XML; not full vector equality or general numerical correctness.',
    sha256=hashes)
(ROOT / 'verification.json').write_text(json.dumps(result, indent=2), encoding='utf8')
print(json.dumps({k: v for k, v in result.items() if k != 'sha256'}, indent=2))
raise SystemExit(bool(errors))
