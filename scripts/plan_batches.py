#!/usr/bin/env python3
"""
Read-only batch planner for one audit unit (0 tokens). It never writes any file.

It groups the unit's remaining APPROVED backlog rows into sequential fix batches of
about 6-8 ACT ids.

Unit rows are the union of two sets:
  - rows whose Source cell links ../<archive_dir>/<sha>/verdict.md of this unit, and
  - rows whose Target cell names a file of this unit in audits/units.json (same
    matching as close_audit_meta.py: lib.matched_unit_files(lib.file_refs(target))).
APPROVED rows are grouped; FIXED (...) rows are done and ignored.

Grouping:
  1. Rows linked to the same verdict.md Item (Action Items Source cell "Item N")
     stay together; a row linked to several Items joins those groups.
  2. A row's target symbols are, for each nscad/src/ or nscad/include/ target
     nscad/<file>:<line>, the function in that file with the greatest start line
     <= <line>. For a range <start>-<end>, the symbols also include every function
     in that file whose start line is in (<start>, <end>]. TEST_GAP rows (and any
     nscad/tests/ target) get no symbols.
  Item links come from the archived verdict.md folders that the unit's APPROVED
  rows link in their Source cell. An Item link is keyed by (verdict folder, Item
  number), so the same Item number in two folders never joins rows. Several such folders are merged by ACT id; the
  run is refused only if one ACT id maps to different Items in two folders. If no
  APPROVED row links a folder, the folders found under archive_dir are used, and
  more than one such folder is refused.
  3. Two rows whose target symbols have a direct callers/callees edge in
     wiki/_generated/codebase_index.json stay together. A declaration and its
     definition are the same symbol (same mangled name in the index key, or the
     same qualified_name).

Packing: groups are ordered by their smallest ACT number. The next unused group
starts a batch; then unused groups are added, again in smallest-ACT order, while
the batch stays at 8 ACT ids or fewer. A group larger than 8 is its own batch.
The packing is repeated over the remaining APPROVED rows only, so batch contents
stay stable as earlier batches become FIXED.

Usage:
  python3 scripts/plan_batches.py --unit <slug> --next
  python3 scripts/plan_batches.py --unit <slug> --start N
      [--root DIR]

--next prints the next batch's ACT ids and the remaining APPROVED count.
--start N prints every remaining batch, numbered N, N+1, ..., with its ACT ids.
N is given by the caller; the script never derives it from files.

Exit codes: 0 ok, 1 refused (input cannot be grouped), 2 usage or catalog error.
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path
from typing import Any

sys.path.insert(0, str(Path(__file__).resolve().parent))

import nscad_wiki_lib as lib  # noqa: E402

MAX_BATCH = 8
CODE_PREFIXES = ("nscad/src/", "nscad/include/")
TARGET_REF_RE = re.compile(
    r"(nscad/[A-Za-z0-9_./+-]+\.(?:hpp|h|cpp|c|cc)):(\d+)(?:-(\d+))?")
ITEM_RE = re.compile(r"\bitem\s+(\d+)\b", re.I)
HREF_RE = re.compile(r"\]\(([^)]+)\)")


class Refused(Exception):
    pass


def act_number(act_id: str) -> tuple[int, str]:
    m = re.search(r"-(\d+)$", act_id)
    return (int(m.group(1)) if m else 0, act_id)


def source_links_unit(source: str, archive_dir: str) -> bool:
    pat = re.compile(r"^\.\./" + re.escape(archive_dir) + r"/[^/]+/verdict\.md(?:#.*)?$")
    return any(pat.match(h.strip()) for h in HREF_RE.findall(source))


def unit_rows(bl: lib.Backlog, archive_dir: str, unit_files: list[str]) -> list[lib.Item]:
    out = []
    for it in bl.items():
        by_source = source_links_unit(it.source, archive_dir)
        by_target = bool(lib.matched_unit_files(lib.file_refs(it.target), unit_files))
        if by_source or by_target:
            out.append(it)
    return out


def verdict_folders(approved: list[lib.Item], archive_dir: str, root: Path) -> tuple[list[str], bool]:
    """Folders linked by APPROVED rows' Source cells (linked=True), else the
    archive subfolders that contain verdict.md (linked=False)."""
    pat = re.compile(r"^\.\./" + re.escape(archive_dir) + r"/([^/]+)/verdict\.md(?:#.*)?$")
    found: list[str] = []
    for it in approved:
        for h in HREF_RE.findall(it.source):
            m = pat.match(h.strip())
            if m and m.group(1) not in found:
                found.append(m.group(1))
    if found:
        return found, True
    base = root / archive_dir
    if base.is_dir():
        found = sorted(p.name for p in base.iterdir() if (p / "verdict.md").is_file())
    return found, False


def item_links(verdict_text: str) -> dict[str, set[int]]:
    items, probs = lib.parse_action_items(verdict_text)
    if probs:
        raise Refused("verdict.md Action Items: " + lib.summarize(probs))
    return {it["id"]: {int(n) for n in ITEM_RE.findall(it["source"])} for it in items}


def symbol_id(fn: dict[str, Any]) -> str:
    key = str(fn.get("key", ""))
    if "::" in key:
        key = key.split("::", 1)[1]
    return key.split("|", 1)[0]


class Index:
    def __init__(self, data: dict[str, Any]) -> None:
        self.funcs: list[dict[str, Any]] = [f for f in data.get("functions", [])
                                            if f.get("layer") in ("src", "include")]
        self.by_key = {f["key"]: f for f in data.get("functions", [])}
        self.by_file: dict[str, list[dict[str, Any]]] = {}
        for f in self.funcs:
            self.by_file.setdefault("nscad/" + str(f.get("file", "")), []).append(f)
        # union declaration and definition: same mangled id or same qualified_name
        self.parent: dict[str, str] = {}
        seen_name: dict[str, str] = {}
        for f in self.funcs:
            sid = symbol_id(f)
            self.parent.setdefault(sid, sid)
            qn = str(f.get("qualified_name", ""))
            if qn in seen_name:
                self.union(sid, seen_name[qn])
            else:
                seen_name[qn] = sid

    def find(self, x: str) -> str:
        while self.parent.get(x, x) != x:
            x = self.parent[x]
        return x

    def union(self, a: str, b: str) -> None:
        ra, rb = self.find(a), self.find(b)
        if ra != rb:
            self.parent[max(ra, rb)] = min(ra, rb)

    def symbol_at(self, path: str, line: int) -> str | None:
        best = None
        for f in self.by_file.get(path, []):
            fl = int(f.get("line", 0))
            if fl <= line and (best is None or fl > int(best.get("line", 0))
                               or (fl == int(best.get("line", 0)) and f.get("is_definition")
                                   and not best.get("is_definition"))):
                best = f
        return None if best is None else self.find(symbol_id(best))

    def neighbours(self, sym: str) -> set[str]:
        out: set[str] = set()
        for f in self.funcs:
            if self.find(symbol_id(f)) != sym:
                continue
            for k in list(f.get("callers", [])) + list(f.get("callees", [])):
                g = self.by_key.get(k)
                if g is not None and g.get("layer") in ("src", "include"):
                    out.add(self.find(symbol_id(g)))
        return out


def row_symbols(target: str, kind: str, index: Index) -> set[str]:
    if kind == "TEST_GAP":
        return set()
    out: set[str] = set()
    for m in TARGET_REF_RE.finditer(target.replace(lib.BT, " ")):
        path = m.group(1)
        if not path.startswith(CODE_PREFIXES):
            continue
        start = int(m.group(2))
        sym = index.symbol_at(path, start)
        if sym is not None:
            out.add(sym)
        if m.group(3) is not None:
            end = int(m.group(3))
            for f in index.by_file.get(path, []):
                if start < int(f.get("line", 0)) <= end:
                    out.add(index.find(symbol_id(f)))
    return out


class Groups:
    def __init__(self, ids: list[str]) -> None:
        self.parent = {i: i for i in ids}

    def find(self, x: str) -> str:
        while self.parent[x] != x:
            x = self.parent[x]
        return x

    def union(self, a: str, b: str) -> None:
        ra, rb = self.find(a), self.find(b)
        if ra != rb:
            if act_number(rb) < act_number(ra):
                ra, rb = rb, ra
            self.parent[rb] = ra


def compute_batches(root: Path, unit_id: str) -> tuple[list[list[str]], int]:
    units = lib.load_units(root)
    unit = lib.find_unit(units, unit_id)
    if unit is None:
        raise ValueError(f"unit {unit_id!r} not found in audits/units.json")
    archive_dir = str(unit.get("archive_dir", "")).rstrip("/")
    if not archive_dir:
        raise Refused(f"unit {unit_id!r} has no archive_dir in audits/units.json")
    unit_files = list(unit.get("files", []))
    backlog_path = root / "actions" / "backlog.md"
    if not backlog_path.is_file():
        raise Refused(f"{backlog_path} not found")
    rows = unit_rows(lib.Backlog(lib.read_text(backlog_path)), archive_dir, unit_files)
    approved = [it for it in rows if it.status == "APPROVED"]
    remaining = len(approved)
    if not approved:
        return [], 0

    folders, linked = verdict_folders(approved, archive_dir, root)
    links: dict[str, set[tuple[str, int]]] = {}
    if not linked and len(folders) > 1:
        raise Refused(f"unit {unit_id!r} has more than one verdict folder: " + ", ".join(folders))
    origin: dict[str, tuple[str, set[int]]] = {}
    for folder in folders:
        vpath = root / archive_dir / folder / "verdict.md"
        if not vpath.is_file():
            raise Refused(f"{vpath} not found")
        for act, items in item_links(lib.read_text(vpath)).items():
            if act in origin and origin[act][1] != items:
                raise Refused(f"{act} maps to conflicting Items in verdict folders "
                              f"{origin[act][0]} {sorted(origin[act][1])} and {folder} {sorted(items)}")
            origin.setdefault(act, (folder, items))
            links.setdefault(act, set()).update((folder, n) for n in items)

    index_path = root / "wiki" / "_generated" / "codebase_index.json"
    if not index_path.is_file():
        raise Refused(f"{index_path} not found")
    index = Index(json.loads(lib.read_text(index_path)))

    ids = [it.act_id for it in approved]
    if len(set(ids)) != len(ids):
        raise Refused("duplicate ACT ids among the unit's APPROVED rows")
    groups = Groups(ids)

    by_item: dict[tuple[str, int], str] = {}
    for it in approved:
        for key in sorted(links.get(it.act_id, set())):
            if key in by_item:
                groups.union(by_item[key], it.act_id)
            else:
                by_item[key] = it.act_id

    symbols = {it.act_id: row_symbols(it.target, it.kind, index) for it in approved}
    neigh = {}
    for sid in sorted({s for ss in symbols.values() for s in ss}):
        neigh[sid] = index.neighbours(sid)
    for i, a in enumerate(approved):
        for b in approved[i + 1:]:
            sa, sb = symbols[a.act_id], symbols[b.act_id]
            if sa & sb or any(x in neigh.get(s, set()) for s in sa for x in sb):
                groups.union(a.act_id, b.act_id)

    members: dict[str, list[str]] = {}
    for i in ids:
        members.setdefault(groups.find(i), []).append(i)
    ordered = sorted((sorted(v, key=act_number) for v in members.values()),
                     key=lambda g: act_number(g[0]))

    batches: list[list[str]] = []
    unused = list(ordered)
    while unused:
        first = unused.pop(0)
        batch = list(first)
        if len(first) <= MAX_BATCH:
            k = 0
            while k < len(unused):
                if len(batch) + len(unused[k]) <= MAX_BATCH:
                    batch.extend(unused.pop(k))
                else:
                    k += 1
        batches.append(sorted(batch, key=act_number))
    return batches, remaining


def main() -> int:
    ap = argparse.ArgumentParser(description="Group one unit's remaining APPROVED backlog rows into fix batches (read-only).")
    ap.add_argument("--unit", required=True, help="Audit unit id from audits/units.json")
    mode = ap.add_mutually_exclusive_group(required=True)
    mode.add_argument("--next", action="store_true", help="Print the next batch and the remaining APPROVED count")
    mode.add_argument("--start", type=int, metavar="N", help="Print all remaining batches numbered N, N+1, ...")
    ap.add_argument("--root", metavar="DIR", help="Repository root (default: parent of scripts/)")
    a = ap.parse_args()
    if not lib.UNIT_ID_RE.match(a.unit):
        print(f"Error: invalid unit id {a.unit!r}", file=sys.stderr)
        return 2
    if a.start is not None and a.start < 1:
        print("Error: --start N must be 1 or greater", file=sys.stderr)
        return 2
    root = Path(a.root).resolve() if a.root else lib.DEFAULT_ROOT
    try:
        batches, remaining = compute_batches(root, a.unit)
    except Refused as exc:
        print(f"REFUSED: {exc}", file=sys.stderr)
        return 1
    except (ValueError, OSError, json.JSONDecodeError) as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 2
    if a.next:
        ids = ", ".join(batches[0]) if batches else "none"
        print(f"Next batch: {ids}")
        print(f"Remaining APPROVED: {remaining}")
    else:
        for k, b in enumerate(batches):
            print(f"Batch {a.start + k}: " + ", ".join(b))
        print(f"Remaining APPROVED: {remaining}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
