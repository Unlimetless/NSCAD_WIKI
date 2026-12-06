#!/usr/bin/env python3
"""Compare two JSONL runs from the same bench program.

Matches rows on scenario and n. Exits 1 when a row is missing or when
allocs, alloc_bytes, peak_live_bytes, result_size, or result_checksum
differ. Time fields and cv are ignored. The checksum is compared as text.
"""

import json
import sys

FIELDS = (
    "allocs",
    "alloc_bytes",
    "peak_live_bytes",
    "result_size",
    "result_checksum",
)


def load_rows(path):
    found = {}
    with open(path, encoding="ascii") as handle:
        for line in handle:
            text = line.strip()
            if not text:
                continue
            obj = json.loads(text)
            if "scenario" not in obj:
                continue
            key = (obj["scenario"], obj["n"])
            if key in found:
                raise ValueError("duplicate row")
            found[key] = obj
    return found


def main():
    if len(sys.argv) != 3:
        return 2
    try:
        left = load_rows(sys.argv[1])
        right = load_rows(sys.argv[2])
    except (OSError, ValueError, json.JSONDecodeError):
        return 2
    if set(left) != set(right):
        return 1
    for key, row in left.items():
        other = right[key]
        for field in FIELDS:
            if row.get(field) != other.get(field):
                return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
