"""Run bounded production-storage comparisons; no third-party packages."""
import csv
import hashlib
import json
import pathlib
import statistics
import subprocess

root = pathlib.Path(__file__).resolve().parent
exe = root / 'build/Release/storage_evidence.exe'
manifest = []
summary = []
for rows in [10000, 100000, 1000000]:
    command = [str(exe), str(rows)]
    try:
        result = subprocess.run(command, capture_output=True, text=True, timeout=60)
        (root / f'{rows}.csv').write_text(result.stdout, encoding='utf8')
        (root / f'{rows}.log').write_text(result.stderr, encoding='utf8')
        manifest.append(dict(rows=rows, command=command, exit=result.returncode))
        if result.returncode:
            continue
        groups = {}
        for row in csv.DictReader(result.stdout.splitlines()):
            groups.setdefault(row['operation'], []).append(row)
        for operation, samples in groups.items():
            assert len(samples) == 9
            assert len({r['result'] for r in samples}) == 1
            values = [float(r['ms']) for r in samples if r['phase'] == 'warm']
            summary.append(dict(rows=rows, operation=operation, warm_samples=len(values),
                median_ms=statistics.median(values), min_ms=min(values), max_ms=max(values),
                stdev_ms=statistics.stdev(values),
                peak_working_set=max(int(r['process_peak_working_set']) for r in samples)))
        assert groups['legacy_snapshot_edit_readback'][0]['result'] == groups['cow_snapshot_edit_readback'][0]['result']
        assert groups['row_chunk_batch_scan'][0]['result'] == groups['contiguous_column_scan'][0]['result']
    except subprocess.TimeoutExpired:
        manifest.append(dict(rows=rows, command=command, exit='TIMEOUT'))
(root / 'manifest.json').write_text(json.dumps(dict(cases=manifest,
    executable_sha256=hashlib.sha256(exe.read_bytes()).hexdigest(),
    sources={str(p.relative_to(root.parents[3])):hashlib.sha256(p.read_bytes()).hexdigest()
        for p in [root/'storage_evidence.cpp',root/'CMakeLists.txt',root.parents[3]/'include/DatasetRowStorage.h',
                  root.parents[3]/'include/TypedDataset.h',root.parents[3]/'include/Application/DatasetColumnSnapshot.h']}
    ), indent=2), encoding='utf8')
(root / 'summary.json').write_text(json.dumps(summary, indent=2), encoding='utf8')
print(json.dumps(manifest, indent=2))
