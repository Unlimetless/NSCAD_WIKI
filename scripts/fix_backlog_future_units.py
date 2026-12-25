#!/usr/bin/env python3
"""
Deterministic single-row `future unit` token updater for actions/backlog.md (0 tokens).

Rewrites a single backlog row's backticked `future unit` / `Future unit` token to a valid
catalog unit id from audits/units.json without hand-editing actions/backlog.md.
Pure ASCII.
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import nscad_wiki_lib as lib  # noqa: E402


class Refused(Exception):
    pass


def rewrite_future_unit(
    root: Path,
    act_id: str,
    old_unit: str,
    new_unit: str,
    dry_run: bool = False,
) -> tuple[bool, str]:
    units = lib.load_units(root)
    valid_ids = {str(u.get("id", "")) for u in lib.all_units(units) if u.get("id")}
    if new_unit not in valid_ids:
        raise Refused(f"new unit id {new_unit!r} is not in audits/units.json")

    bpath = root / "actions" / "backlog.md"
    if not bpath.is_file():
        raise Refused(f"{bpath} not found")
    orig_text = lib.read_text(bpath)
    bl = lib.Backlog(orig_text)
    row = bl.find(act_id)
    if row is None:
        raise Refused(f"backlog row {act_id!r} not found in actions/backlog.md")

    pat = re.compile(
        r"(\bfuture\s+unit\s+" + lib.BT + r")" + re.escape(old_unit) + r"(" + lib.BT + r")",
        re.I,
    )
    old_line = bl.lines[row.line]
    matches = list(pat.finditer(old_line))
    if not matches:
        already_pat = re.compile(
            r"\bfuture\s+unit\s+" + lib.BT + re.escape(new_unit) + lib.BT,
            re.I,
        )
        if already_pat.search(old_line):
            return False, f"{act_id}: already names future unit {new_unit!r}"
        raise Refused(f"{act_id}: line {row.line + 1} does not contain future unit `{old_unit}`")
    if len(matches) != 1:
        raise Refused(f"{act_id}: line {row.line + 1} matched {len(matches)} occurrences of `{old_unit}`")

    new_line = pat.sub(r"\g<1>" + new_unit + r"\g<2>", old_line, count=1)
    bl.lines[row.line] = new_line
    new_text = bl.text()
    probs = lib.ascii_problems(new_text.encode("utf-8"), "actions/backlog.md")
    if probs:
        raise Refused("non-ASCII output: " + lib.summarize(probs))

    if not dry_run:
        lib.write_text(bpath, new_text)
    return True, f"{act_id}: future unit `{old_unit}` -> `{new_unit}` (line {row.line + 1})"


def main() -> int:
    ap = argparse.ArgumentParser(
        description="Deterministically rewrite one backlog row's future unit id to a valid catalog id."
    )
    ap.add_argument("--act-id", required=True, help="Exact ACT-... id in actions/backlog.md")
    ap.add_argument("--old", required=True, dest="old_unit", help="Current wrong future unit id")
    ap.add_argument("--new", required=True, dest="new_unit", help="Replacement catalog unit id")
    ap.add_argument("--root", metavar="DIR", help="Repository root (default: parent of scripts/)")
    ap.add_argument("--dry-run", action="store_true", help="Print change without writing")
    args = ap.parse_args()

    root = Path(args.root).resolve() if args.root else lib.DEFAULT_ROOT
    try:
        changed, msg = rewrite_future_unit(
            root, args.act_id, args.old_unit, args.new_unit, dry_run=args.dry_run
        )
    except Refused as exc:
        print(f"REFUSED: {exc}", file=sys.stderr)
        return 1
    except (OSError, ValueError) as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 2
    prefix = "DRY RUN: " if args.dry_run else ("UPDATED: " if changed else "UNCHANGED: ")
    print(prefix + msg)
    return 0


if __name__ == "__main__":
    sys.exit(main())
