# BENCH-G01: production row COW and contiguous scan evidence

Uses the actual `DatasetRowStorage`, `DatasetReadSnapshot` and `DatasetColumnSnapshot` headers. Independent optimized executable; no external dependencies. Same one-Float64-column DatasetRow representation and exact deterministic `row % 1000` values in both the legacy `vector<DatasetRow>` and production COW cases. This isolates snapshot storage differences rather than dictionary encoding differences.

```powershell
$cmake = 'C:/Program Files (x86)/Microsoft Visual Studio/18/BuildTools/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe'
& $cmake -S docs/research/benchmarks/phase_g -B docs/research/benchmarks/phase_g/build -A x64
& $cmake --build docs/research/benchmarks/phase_g/build --config Release -j 2
python docs/research/benchmarks/phase_g/run.py
```

MSVC x64 Release /O2 /fp:precise, fixed deterministic fixture, no randomness. Same host as Phase F. One first-call and eight warm samples per operation; report median/min/max/stdev, not P95/P99 tail claims. `first_call` does not mean flushed OS cache. `run.py` runs one process per size, 60-second timeout; executable refuses over 1M and preflights `768 * rows + 2 GiB` available memory. This is a conservative estimate, not an OS hard quota. No 10M run in this checkpoint. No forced allocation to pass a resource gate.

All 10K/100K/1M processes exited 0. Saved CSVs are raw measurements, logs retain errors, manifest records commands/source and executable SHA-256; summary.json contains derived statistics. Integrity checks validate old-source isolation, modified readback, expected sums, and scalar consistency across repetitions/layouts. Separate focused tests verify actual shared addresses, one-chunk detach, escaped-reference isolation and history behavior.

1M warm medians (ms):

| Operation | Median |
|---|---:|
| Legacy full-row snapshot + edit/readback | 207.69935 |
| COW snapshot + one-chunk edit/readback | 0.12210 |
| COW snapshot only (includes shared-count validation) | 0.18045 |
| Row-chunk batch scan | 12.14225 |
| Contiguous column scan, projection already built | 1.07035 |
| Column projection build | 19.13130 |

This workload supports bounded snapshot copying and amortized repeated column scans. Projection construction must not be omitted from a one-shot operation cost. Snapshot-only includes an extra chunk-count validation, so it is not a strict subset timing of snapshot-edit. Small-operation variance is substantial; do not extrapolate exact speedups to UI latency or all hardware.

Peak working set is **process lifetime**, and legacy runs first while baseline, shared input and projection coexist. The recorded 1M peak 660,865,024 bytes is therefore not a per-backend comparison and does not demonstrate a RAM reduction by itself. `private_bytes` is an actual process counter at sample completion; freed allocations may remain in the allocator. Allocation-call counts and allocated/copy bytes are not instrumented in this harness. Copy granularity is verified structurally (256 rows, one chunk detached), not mislabeled as measured bytes.

Pending: actual Registry Apply timing, Undo/Redo timing, history retention pressure, allocations, high-cardinality text, mixed statuses and multi-column throughput, viewport/UI responsiveness, real-workload memory attribution. Draft/Apply/Undo semantics are tested separately, but not benchmarked here. This is neither the full Phase F rerun nor complete G.2/G.6 performance acceptance.

## BENCH-G02: production Draft / Apply / History

The Apply/Undo timing gap above is now partially addressed by `history_evidence.cpp`, linked against production BasicSCore. Reproduce with `cmake --build build_pr120 --config Release --target PhaseGHistoryBenchmark -j 2`, then `build_pr120/Release/PhaseGHistoryBenchmark.exe`. Redirect stdout to a new CSV (do not overwrite published evidence unintentionally). The harness checks at least 1 GiB available physical memory, fixes the workload at 100,000 sequential Int64 rows, edits rows 255 and 256 to values above 2^53, retains nine document histories and checks exact values after Undo/Redo. Run with a 60-second external timeout for unattended use.

Artifacts: `history_100K_release.csv`, `history_summary.json`, `history_manifest.json`. First sample is retained as cold process-order observation; remaining eight are warm samples. P95 uses nearest rank and therefore equals the maximum with this small sample count.

| Production stage | Warm median ms | Warm P95 ms |
|---|---:|---:|
| Registry copy + draft + two edits + Apply | 12.22935 | 23.3095 |
| History commit | 13.8318 | 21.3204 |
| Undo | 0.0073 | 0.0156 |
| Redo | 0.0050 | 0.0103 |

Process peak working set reached 33,878,016 bytes; end-of-sample working set increased from 28,028,928 to 30,117,888 bytes across the nine retained revisions. These include runtime/allocator residency, not solely history allocation. No allocation-call count or per-chunk byte measurement is claimed. This measures EditorStateSession production history, not HWND frame latency or the entire LiveDocument Prepare/Commit validation path. Cross-boundary COW is cheap, but validation/commit still scan data: the sub-millisecond storage microbenchmark must not be presented as end-to-end UI latency. Mixed-width/string workloads and long-duration resource soak remain pending.
