# Phase F reproducible benchmarks

Independent research executable; **no production CMake/source/schema modification**. MSVC x64 Release `/O2 /fp:precise`, C++20, Windows SDK. No packages installed. IDs: BENCH-F01 storage / BENCH-F02 bounded parallel reduction. Public data probe is separate (DATA-F01–03).

```powershell
$cmake = 'C:/Program Files (x86)/Microsoft Visual Studio/18/BuildTools/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe'
& $cmake -S docs/research/benchmarks -B docs/research/benchmarks/build -A x64
& $cmake --build docs/research/benchmarks/build --config Release --parallel 4
python docs/research/benchmarks/run.py
python docs/research/dataset_probe.py
```

Run a single case from an independent scratch/current directory:

```powershell
& ./docs/research/benchmarks/build/Release/storage_bench.exe column 1000000 65536 1610612736
```

The final argument is a maximum memory budget, not a request to allocate it. Exit 3 means preflight resource skip; exit 1 semantic/allocation/runtime failure. Do not treat skipped cases as zero milliseconds. `run.py` writes raw CSV/log per case and manifest with commands/budget/exit/deadline; raw successful cases alone enter summary.csv. Failed/partial outputs are not benchmark results.

## Dataset and equality

Fixed seed 20261203 and integer mixing; numeric values are bounded multiples of 1/16 in [-625,625], ~5% numeric missing; text IDs 0–1023, category IDs 0–31, int64 epoch-day dates, uint64 stable row IDs. Numeric missing is separate from payload. The benchmark covers valid/missing only; production's other statuses are not collapsed by any production code.

- `basic`: actual TypedDataset/Row/Cell physical types and owned textual/category strings; registry, validation, provenance content and serializer overhead are outside timing. Metadata completeness is not an engine adoption test.
- `row`: contiguous compact structs with integer dictionary codes.
- `column`: separate contiguous vectors using the **same compact encoding** as row.
- `chunk`: same column representation partitioned at 4096/65536/262144 rows; deep snapshot copy.
- `hybrid`: 65536-row column chunks, immutable shared snapshot references and copy-on-write changed chunks. This is a minimal COW storage experiment, not a complete transaction engine or proven optimal hybrid.

The dictionaries are implicit fixture mappings (`code` → decimal text). Low-cardinality text benefits from encoding; comparing basic with compact structures confounds layout, metadata and encoding by design. Compare row vs column and flat column vs chunk for controlled layout/chunk effects. Long/high-cardinality UTF-8 strings need a separate future workload.

Read operations validate exact integer sums, sums of squares, valid counts or reconstructed row checksums. Snapshot-edit verifies original isolation; binary import validates every field against generated rows. `single_cell_edit_restore` batches 1000 edits/restores, not one timing sample per cell. Append operations explicitly include snapshot creation on each repeat; do not call them pure append latency.

Mean/population variance uses exact int64 moments on this bounded fixture (not a general floating variance algorithm). Arithmetic stays within int64 at requested sizes; final division uses double. Parallel fixed chunks combine in ascending chunk order, worker count independent. Raw returned results can be compared across all layouts. No Welford/Chan implementation is claimed; high-offset, tiny-variance, nonfinite and all-missing numerical stress cases remain pending.

## Timing and resources

Post-run quality review: exclude **all `single_cell_edit_restore` performance results** from decisions. Three samples report 0 ms/infinite throughput; immediate restore may permit compiler elimination or fall below timer resolution. Raw samples remain intact. This operation needs an observable edit workload before latency claims. See verification.json and ../PHASE_F_REPORT.md.

- Six invocations per operation: first_call separately, then five warm samples. P95 is nearest rank (with five warm repeats it is their maximum); stdev and CV reported. `first_call` is **not** a cold disk/cache claim: construction touches memory and OS cache is not flushed. No privileged cache operations.
- Time includes the operation's allocations/checks and destruction where scoped inside the lambda. Construction of storage and pool startup are outside timed operations; not full application startup.
- Throughput units are rows/accesses as stated by operation. Binary import validates streamed records without rebuilding a complete table; it is not production CSV import speed. Export is buffered file I/O without fsync, so not durable disk throughput. Files are field-wise 33-byte records on the tested little-endian Windows host, **not a versioned cross-platform project format**.
- `process_peak_ram_bytes` is process-lifetime PeakWorkingSetSize at sample end, not per-operation incremental memory. Preflight estimate is separately labeled, not measured RAM. No direct DRAM bandwidth counter measurement.
- Allocation counters instrument ordinary global C++ new/new[] requested bytes. They do not count malloc inside CRT/OS or over-aligned new; `Sum` is cache-line aligned. Estimated snapshot payload excludes allocator overhead/dictionary metadata; COW estimate counts reference array only, while actual new bytes capture changed chunk allocations.
- Runner executes one process at a time; budget min(1.5 GiB, available RAM−2 GiB); preflight uses 3×estimated data +128 MiB and rechecks available RAM. Watchdog stops at 180 s, process private/working memory above budget, or system available RAM below 1.5 GiB. Poll 50 ms; this is a guardrail, not an OS hard memory reservation. Failed/killed cases stay visible in manifest.
- 10K/100K/1M/10M/100M requested; 100M attempted only through preflight, no allocation if unsafe. Files are at most one current case's export, removed on normal completion; interrupted temporary files may remain in this dedicated raw directory and must not be confused with results.

## Parallel scope

Persistent std::thread pool 1/2/4/8/12 workers (hardware-supported only), dynamic atomic chunk assignment, 64-byte-aligned partial sums, deterministic final merge; no nested pools. Speedup=T(pool-1)/T(pool-p), efficiency=speedup/p; serial direct reduction is separately recorded. This is not oneTBB/DuckDB/Polars performance evidence.

Pre-requested cancellation is tested. Mid-task cancellation latency, concurrent competing analyses, scheduling priority, asymmetric P/E-core affinity, oversubscription, hardware counters/false-sharing ablation, explicit SIMD and true out-of-core query execution are research limitations, not claimed implemented features. Cache locality is inferred from controlled timings, not directly measured cache misses.

Artifacts: raw/*.csv, raw/*.log, raw/manifest.json, summary.csv, parallel.json, storage.svg, parallel.svg, cpu.json, os_memory.json. Same hardware and background load matter; do not extrapolate these measurements to all computers.
