"""Independent two-pass Decimal reference for the existing public extracts.

No downloads or third-party packages. Stdlib Decimal at 60-digit precision;
source status sidecars determine missingness before arithmetic.
"""
import csv
import decimal
import json
from pathlib import Path

decimal.getcontext().prec = 60
D = decimal.Decimal
root = Path(__file__).resolve().parent.parent / "public_data"
results = []
for name, column in [("slowscript", "value_lexeme"), ("nurse", "value_lexeme"), ("selfpay", "fee")]:
    with (root / f"{name}.csv").open(encoding="utf-8-sig", newline="") as source:
        rows = list(csv.DictReader(source))
    values = [D(row[column]) for row in rows if row[column] and row.get("status", "valid") == "valid"]
    total = sum(values, D(0))
    mean = total / len(values)
    variance = sum(((value - mean) ** 2 for value in values), D(0)) / (len(values) - 1)
    results.append(dict(dataset=name, valid=len(values), missing=len(rows)-len(values),
                        sum=str(total), mean=str(mean), sample_variance=str(variance)))
print(json.dumps(results, indent=2))
