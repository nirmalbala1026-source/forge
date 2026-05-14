#!/usr/bin/env python3
"""
preprocess.py — FMCG data preprocessing helper.

Reads raw CSV files, cleans missing values, normalises numeric columns,
and writes processed output ready for the C++ analytics engine.

Usage:
    python preprocess.py --input ../data/sales.csv --output ../data/sales_clean.csv
"""

import argparse
import csv
import sys
from pathlib import Path
from typing import List, Dict


def read_csv(path: Path) -> List[Dict[str, str]]:
    """Read a CSV file and return a list of row dicts."""
    with open(path, newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))


def clean_rows(rows: List[Dict[str, str]]) -> List[Dict[str, str]]:
    """Drop rows with missing numeric fields and strip whitespace."""
    numeric_fields = ["units_sold", "revenue", "price"]
    cleaned = []
    for row in rows:
        row = {k: v.strip() for k, v in row.items()}
        if all(row.get(f) for f in numeric_fields):
            try:
                for f in numeric_fields:
                    float(row[f])
                cleaned.append(row)
            except ValueError:
                continue
    return cleaned


def normalise(rows: List[Dict[str, str]], columns: List[str]) -> List[Dict[str, str]]:
    """Min-max normalise the specified numeric columns."""
    if not rows:
        return rows

    for col in columns:
        values = [float(r[col]) for r in rows]
        lo, hi = min(values), max(values)
        rng = hi - lo if hi != lo else 1.0
        for r in rows:
            r[col] = f"{(float(r[col]) - lo) / rng:.6f}"

    return rows


def write_csv(path: Path, rows: List[Dict[str, str]]) -> None:
    """Write row dicts to a CSV file."""
    if not rows:
        print("⚠  No rows to write.", file=sys.stderr)
        return
    with open(path, "w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=rows[0].keys())
        writer.writeheader()
        writer.writerows(rows)


def main() -> None:
    parser = argparse.ArgumentParser(description="FMCG data preprocessor")
    parser.add_argument("--input", required=True, help="Path to raw CSV")
    parser.add_argument("--output", required=True, help="Path to cleaned CSV")
    parser.add_argument(
        "--normalise",
        nargs="*",
        default=["units_sold", "revenue", "price"],
        help="Columns to min-max normalise",
    )
    args = parser.parse_args()

    rows = read_csv(Path(args.input))
    print(f"📂  Loaded {len(rows)} rows from {args.input}")

    rows = clean_rows(rows)
    print(f"🧹  {len(rows)} rows after cleaning")

    rows = normalise(rows, args.normalise)
    print(f"📏  Normalised columns: {args.normalise}")

    write_csv(Path(args.output), rows)
    print(f"✅  Written to {args.output}")


if __name__ == "__main__":
    main()
