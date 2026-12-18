# BENCH-G03 measured results

Core API import chain only; not GUI end-to-end. See IMPORT_README.md for hardware, input hash, reproduction, failed runs and measurement limitations. Baseline overlapped other work; no controlled speedup claim. Three samples per configuration; P95 is the maximum of three, not a reliable tail estimate.

| Metric | Before Debug | Corrected Debug | Before Release | Corrected Release |
|---|---:|---:|---:|---:|
| total_ms (median) | 19977.400 | 6481.020 | 1433.050 | 373.064 |
| io_ms (median) | 308.908 | 321.424 | 80.446 | 52.778 |
| parse_utf8_ms (median) | 6810.200 | 2211.940 | 146.714 | 73.419 |
| inference_ms (median) | 5212.670 | 951.028 | 482.893 | 95.425 |
| categories_ms (median) | 413.805 | 132.478 | 51.880 | 10.250 |
| cells_storage_ms (median) | 5416.020 | 2485.150 | 491.523 | 73.246 |
| validation_ms (median) | 369.356 | 147.737 | 58.700 | 23.875 |
| snapshot_ms (median) | 0.676 | 0.065 | 0.028 | 0.007 |
| registry_ms (median) | 384.555 | 142.351 | 61.912 | 21.850 |
| history_ms (median) | 374.425 | 149.558 | 63.188 | 23.011 |
| peak_working_set (median) | 457945088.000 | 457764864.000 | 158580736.000 | 157347840.000 |

All durations in milliseconds; peak working set in bytes. Stage medians need not sum to median total. Debug samples vary substantially (5.909, 6.481, 14.337 s); do not replace the slow sample or claim guaranteed throughput.

Corrected Debug allocation calls: 10,077,997; requested bytes: 493,600,616. Release: 1,106,544 calls; 294,791,080 bytes. These are unaligned C++ new/new[] requests only; build-mode allocator differences mean counts are not directly comparable between Debug and Release. Baseline counts unavailable.

Latest full regression: 103/103 PASS (103.92 s). Runtime UI responsiveness, interactive cancellation, DPI/padding, and GUI end-to-end target remain MANUAL PENDING.
