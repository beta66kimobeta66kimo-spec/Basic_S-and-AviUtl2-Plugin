"""Summarize saved BENCH-G03 samples; no dependency installation or CSV data upload."""
import csv
import io
import json
import math
from pathlib import Path
from statistics import median, pvariance

root = Path(__file__).resolve().parent
result = {"scope": "Core import chain, not GUI end-to-end", "runs": {}}
for name in ("before_debug", "before_release", "after_debug", "after_release", "debug_roundtrip_recheck", "after_debug_verified"):
    path = root / f"import_{name}.csv"
    if not path.exists():
        continue
    raw = path.read_bytes()
    text = raw.decode("utf-16" if raw.startswith((b"\xff\xfe", b"\xfe\xff")) else "utf-8-sig")
    rows = list(csv.DictReader(io.StringIO(text)))
    if not rows:
        continue
    measurements = {}
    for key in rows[0]:
        values = [float(row[key]) for row in rows]
        ordered = sorted(values)
        measurements[key] = {
            "median": median(values), "p95_nearest_rank": ordered[math.ceil(.95 * len(values)) - 1],
            "variance": pvariance(values), "samples": len(values),
        }
    result["runs"][name] = measurements
result["limitations"] = [
    "Three samples only; first-in-process is not cold disk cache.",
    "Baseline runs overlapped other build/benchmark activity; no controlled speedup claim.",
    "Optimized runs add C++ new counters absent in baseline; counts exclude aligned/OS allocations.",
    "after_debug completed import/history measurements but failed the old serializer row bound; see separate corrected recheck.",
    "Cells/storage and parser/UTF-8 validation stages are combined; GUI performance remains pending.",
]
(root / "import_summary.json").write_text(json.dumps(result, indent=2), encoding="utf-8")
print(json.dumps({name: stats["total_ms"] for name, stats in result["runs"].items()}, indent=2))
