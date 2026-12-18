# Phase F evidence index

The [original manifest](verification.json) records BENCH-F01 and BENCH-F02
on 2026-12-04. This 2026-12-18 audit checks preservation against Git
`2b0d3a8` and the local archive. It does not repeat the measurements.

## Finding the originals

Use the private BasicS-Hygiene47 inventory `before/files.csv` identified in
[the retention record](../../development/INVENTORY.md). Its SHA-256 is
`14f7c4f90d5b7d91893da6a6a1e7bad6b68d7c69c2b94aec325090161b997534`.
Select `root_directory=project` and the exact `relative_path`. Inventory
paths use forward slashes. For each table key below prepend
`docs/research/benchmarks/` except for the root-relative header.
The [Mind Map record](phase_h/maturity/mindmap/README.md) uses the same
inventory separately. Its eleven cited samples, log and images matched
the inventory and are outside the 79 Phase F records.

The archive retains the local files in place. The private inventory records
their sizes and hashes and supplies no backup bytes. Preserve the original
tree and inventory together. Do not run the benchmark scripts there.
`run.py` writes case outputs and `verify_results.py` rewrites the manifest.

## Verification and reproducibility

- **REPOSITORY VERIFIED (6)**. Four Git blobs match directly. For two
  outputs marked CRLF, replace each LF in the LF-only Git blob with CRLF
  before hashing. The local bytes match directly for all six.
- **LOCAL ARCHIVE VERIFIED (72)**. Each file matched both the historical
  SHA-256 and the private inventory. The 35 CSVs and 35 logs are original
  observations for 35 synthetic cases (23 completed, 12 resource skips).
  Keep the run manifest with them. It records commands, budgets and exits.
  The executable is a build product, retained separately from the 71 raw
  records. None of these 72 files ships in this commit.
- **HISTORICAL REFERENCE (1)**. The input header can be reconstructed
  exactly as described below. The inventory holds its successor.
- **UNKNOWN (0)**. Every manifest key has a disposition.

The [benchmark procedure](README.md) and CMake target permit a fresh build
and new synthetic runs in isolation. Use the reconstructed header for the
historical baseline. Compiler and SDK differences can change the binary.
New timings, resource skips, logs and manifest bytes depend on the host.
Recover the original bytes from local storage for exact comparisons.
This audit neither rebuilt the executable nor reran the experiments.

## Versioned header

The [contemporaneous inspection](../EXISTING_ARCHITECTURE.md) records
uncommitted edits. The verifier read HEAD for `base_commit` and hashed
working files. The following SHA-256 values use UTF-8 without BOM and LF.

| Version of `include/TypedDataset.h` | SHA-256 |
|---|---|
| Git `34e0fff` | `f6fe7bdef06b38714fdc45c68254e244f091238060c851871593f6109b6fc6f6` |
| Phase F working file | `86a918e0d8b739b4b8fc7abc201819e086d28d599e94ffd9dd0be95290e74c08` |
| Git `b8df971`, `2b0d3a8` and current inventory | `89404fca7e36e13163db4d4fbfd4a77f67bd216863073e34078505e33df7af12` |

To reproduce the middle row in memory, start with the Git blob at
`34e0fff`. In `git diff -U0 34e0fff b8df971 -- include/TypedDataset.h`,
apply only the hunks starting at old lines 58 and 286. They add the local
civil time kind `LocalDateTimeNanoseconds` and its recognition in `IsKnown`.
This yielded the exact historical digest. Changing line endings or encoding
alone did not. The later version includes schema 3, Int64, Boolean, Invalid
and validation changes affecting the data contract. The [row storage change](../PHASE_G_STORAGE_CONTRACT.md)
separately replaces vector storage with shared chunks. The benchmark uses
the header for its basic layout. Historical measurements cannot establish
current performance.

## Per-file dispositions

| Manifest key | Classification | Evidence or recovery |
|---|---|---|
| `storage_bench.cpp` | REPOSITORY VERIFIED | Git blob |
| `CMakeLists.txt` | REPOSITORY VERIFIED | Git blob |
| `run.py` | REPOSITORY VERIFIED | Git blob |
| `verify_results.py` | REPOSITORY VERIFIED | Git blob |
| `build/Release/storage_bench.exe` | LOCAL ARCHIVE VERIFIED | Build product, rebuild with CMake |
| `summary.csv` | REPOSITORY VERIFIED | Git blob with CRLF restored |
| `parallel.json` | REPOSITORY VERIFIED | Git blob with CRLF restored |
| `include/TypedDataset.h` | HISTORICAL REFERENCE | Reconstruct the two hunks above |
| `raw/basic-10000-65536.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/basic-10000-65536.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/basic-100000-65536.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/basic-100000-65536.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/basic-1000000-65536.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/basic-1000000-65536.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/basic-10000000-65536.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/basic-10000000-65536.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/basic-100000000-65536.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/basic-100000000-65536.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/chunk-10000-262144.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/chunk-10000-262144.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/chunk-10000-4096.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/chunk-10000-4096.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/chunk-10000-65536.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/chunk-10000-65536.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/chunk-100000-262144.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/chunk-100000-262144.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/chunk-100000-4096.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/chunk-100000-4096.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/chunk-100000-65536.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/chunk-100000-65536.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/chunk-1000000-262144.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/chunk-1000000-262144.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/chunk-1000000-4096.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/chunk-1000000-4096.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/chunk-1000000-65536.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/chunk-1000000-65536.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/chunk-10000000-262144.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/chunk-10000000-262144.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/chunk-10000000-4096.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/chunk-10000000-4096.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/chunk-10000000-65536.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/chunk-10000000-65536.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/chunk-100000000-262144.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/chunk-100000000-262144.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/chunk-100000000-4096.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/chunk-100000000-4096.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/chunk-100000000-65536.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/chunk-100000000-65536.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/column-10000-65536.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/column-10000-65536.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/column-100000-65536.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/column-100000-65536.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/column-1000000-65536.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/column-1000000-65536.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/column-10000000-65536.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/column-10000000-65536.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/column-100000000-65536.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/column-100000000-65536.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/hybrid-10000-65536.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/hybrid-10000-65536.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/hybrid-100000-65536.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/hybrid-100000-65536.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/hybrid-1000000-65536.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/hybrid-1000000-65536.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/hybrid-10000000-65536.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/hybrid-10000000-65536.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/hybrid-100000000-65536.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/hybrid-100000000-65536.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/manifest.json` | LOCAL ARCHIVE VERIFIED | Run manifest, regenerate with new cases |
| `raw/row-10000-65536.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/row-10000-65536.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/row-100000-65536.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/row-100000-65536.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/row-1000000-65536.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/row-1000000-65536.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/row-10000000-65536.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/row-10000000-65536.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
| `raw/row-100000000-65536.csv` | LOCAL ARCHIVE VERIFIED | Raw case output, rerun for new data |
| `raw/row-100000000-65536.log` | LOCAL ARCHIVE VERIFIED | Case log, rerun for new trace |
