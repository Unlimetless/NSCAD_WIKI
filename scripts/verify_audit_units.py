#!/usr/bin/env python3
"""
Deterministic 0-gap audit-unit catalog validator and zero-token CLI query tool.

Validates `audits/units.json` against `wiki/_generated/codebase_index.json`
to guarantee an exact 1-to-1 partition of all `nscad/` core files (`include/` +
`src/`) and 100% coverage of all core AST functions.

Usage:
  python3 scripts/verify_audit_units.py
  python3 scripts/verify_audit_units.py --table
  python3 scripts/verify_audit_units.py --unit math
  python3 scripts/verify_audit_units.py --unit policy --json
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from collections import defaultdict
from pathlib import Path
from typing import Any


ROOT_DIR = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(Path(__file__).resolve().parent))
import nscad_wiki_lib as lib  # noqa: E402
INDEX_JSON = ROOT_DIR / "wiki" / "_generated" / "codebase_index.json"
UNITS_JSON = ROOT_DIR / "audits" / "units.json"
ID_RE = re.compile(r"^[a-z0-9][a-z0-9_-]{0,25}$")


def load_json(path: Path) -> Any:
    if not path.exists():
        print(f"Error: {path} not found.", file=sys.stderr)
        sys.exit(2)
    return json.loads(path.read_text(encoding="utf-8"))


def check_ascii(path: Path) -> list[str]:
    errors: list[str] = []
    raw = path.read_bytes()
    for lineno, line in enumerate(raw.splitlines(), start=1):
        for b in line:
            if b < 0x20 and b not in (0x09,):
                errors.append(f"{path.relative_to(ROOT_DIR)}:{lineno}: control byte 0x{b:02x}")
                break
            if b > 0x7E:
                errors.append(f"{path.relative_to(ROOT_DIR)}:{lineno}: non-ASCII byte 0x{b:02x}")
                break
    return errors


def build_core_maps(index_data: dict[str, Any]) -> tuple[dict[str, dict[str, Any]], dict[str, list[dict[str, Any]]]]:
    core_files: dict[str, dict[str, Any]] = {}
    for entry in index_data.get("files", []):
        if entry.get("layer") in ("include", "src"):
            rel = f"nscad/{entry['path']}"
            core_files[rel] = entry

    funcs_by_file: dict[str, list[dict[str, Any]]] = defaultdict(list)
    for fn in index_data.get("functions", []):
        if fn.get("layer") in ("include", "src"):
            rel = f"nscad/{fn['file']}"
            funcs_by_file[rel].append(fn)

    for rel in funcs_by_file:
        funcs_by_file[rel].sort(key=lambda f: (int(f.get("line", 0)), f.get("qualified_name", "")))

    return core_files, funcs_by_file


def validate_catalog(units_data: dict[str, Any], index_data: dict[str, Any]) -> tuple[list[str], dict[str, Any]]:
    errors = check_ascii(UNITS_JSON)
    core_files, funcs_by_file = build_core_maps(index_data)

    v_units = units_data.get("vertical_units", [])
    h_units = units_data.get("horizontal_units", [])

    seen_ids: set[str] = set()
    file_to_units: dict[str, list[str]] = defaultdict(list)

    for section_name, section in (("vertical_units", v_units), ("horizontal_units", h_units)):
        for unit in section:
            uid = unit.get("id", "")
            if not ID_RE.match(uid):
                errors.append(f"{section_name}: invalid unit id {uid!r} (must match {ID_RE.pattern})")
            if uid in seen_ids:
                errors.append(f"Duplicate unit id: {uid!r}")
            seen_ids.add(uid)

            if section_name == "vertical_units":
                card = unit.get("card", "")
                if not card or not (ROOT_DIR / card).exists():
                    errors.append(f"Unit {uid}: missing card {card!r}")
                files = unit.get("files", [])
                if not files:
                    errors.append(f"Unit {uid}: empty files list")
                for rel in files:
                    file_to_units[rel].append(uid)
                    if rel not in core_files:
                        errors.append(f"Unit {uid}: file {rel!r} is not a core include/src file in codebase_index.json")
            else:
                refs = unit.get("index_refs", [])
                if not refs:
                    errors.append(f"Horizontal unit {uid}: empty index_refs list")
                for ref in refs:
                    if not (ROOT_DIR / ref).exists():
                        errors.append(f"Horizontal unit {uid}: missing index_ref {ref!r}")

    missing_files = sorted(rel for rel in core_files if rel not in file_to_units)
    for rel in missing_files:
        errors.append(f"Uncovered core file: {rel}")

    v_by_id = {u.get("id", ""): u for u in v_units}
    for rel, owners in sorted(file_to_units.items()):
        if len(owners) < 2:
            continue
        if all(isinstance(v_by_id.get(o, {}).get("functions"), list) and v_by_id[o]["functions"] for o in owners):
            continue
        errors.append(f"Core file assigned to multiple units ({', '.join(owners)}): {rel}"
                      " (allowed only when every sharing unit has a non-empty functions list)")

    # Function families: the functions lists of the units of one file partition its core AST functions
    # by mangled symbol_id (a unique qualified_name in that file is accepted; colliding overloads must
    # name their mangled key, and any entry matching >1 mangled key fails closed).
    for rel, owners in sorted(file_to_units.items()):
        scoped = [o for o in owners if "functions" in v_by_id.get(o, {})]
        if not scoped:
            continue
        rel_funcs = funcs_by_file.get(rel, [])
        by_sid: dict[str, list[dict[str, Any]]] = defaultdict(list)
        for fn in rel_funcs:
            by_sid[lib.symbol_id(fn)].append(fn)
        sid_owners: dict[str, list[str]] = defaultdict(list)
        for o in scoped:
            fl = v_by_id[o].get("functions")
            if not isinstance(fl, list) or not fl:
                errors.append(f"Unit {o}: functions must be a non-empty list")
                continue
            for entry in fl:
                entry_s = str(entry)
                matched_sids = sorted({
                    lib.symbol_id(fn) for fn in rel_funcs if lib.unit_entry_matches_func(fn, entry_s)
                })
                if not matched_sids:
                    errors.append(
                        f"Unit {o}: unknown function {entry_s!r} "
                        f"(not a core AST function of {', '.join(v_by_id[o].get('files', []))})"
                    )
                elif len(matched_sids) > 1:
                    errors.append(
                        f"Unit {o}: ambiguous function {entry_s!r} matches {len(matched_sids)} overloads "
                        f"in {rel} ({', '.join(matched_sids)}); use mangled key"
                    )
                else:
                    sid_owners[matched_sids[0]].append(o)
        for sid, fn_list in sorted(by_sid.items()):
            owners_n = sid_owners.get(sid, [])
            disp = f"{fn_list[0].get('qualified_name', '')} ({sid})"
            if not owners_n:
                errors.append(f"Function family gap in {rel}: {disp} is in no unit's functions list")
            elif len(owners_n) > 1:
                errors.append(f"Function family overlap in {rel}: {disp} is listed by {', '.join(owners_n)}")

    covered_func_keys: set[str] = set()
    total_core_funcs = sum(len(v) for v in funcs_by_file.values())
    for unit in v_units:
        fl = unit.get("functions")
        for rel in unit.get("files", []):
            for fn in funcs_by_file.get(rel, []):
                if isinstance(fl, list) and not any(lib.unit_entry_matches_func(fn, str(e)) for e in fl):
                    continue
                covered_func_keys.add(fn["key"])

    if len(covered_func_keys) != total_core_funcs:
        errors.append(f"Core AST function coverage mismatch: {len(covered_func_keys)} / {total_core_funcs}")

    summary = {
        "source_commit": index_data.get("source_commit"),
        "catalog_commit": units_data.get("source_commit"),
        "vertical_units": len(v_units),
        "horizontal_units": len(h_units),
        "core_files": len(core_files),
        "covered_files": len(set(file_to_units) & set(core_files)),
        "core_loc": sum(int(v.get("lines", 0)) for v in core_files.values()),
        "core_functions": total_core_funcs,
        "covered_functions": len(covered_func_keys),
    }
    return errors, summary


def unit_details(unit: dict[str, Any], core_files: dict[str, dict[str, Any]], funcs_by_file: dict[str, list[dict[str, Any]]], is_horizontal: bool) -> dict[str, Any]:
    if is_horizontal:
        return {
            "kind": "horizontal",
            "id": unit["id"],
            "archive_dir": unit.get("archive_dir", ""),
            "status": unit.get("status", ""),
            "focus": unit.get("focus", ""),
            "index_refs": unit.get("index_refs", []),
        }

    file_rows: list[dict[str, Any]] = []
    funcs: list[dict[str, Any]] = []
    direct_tests: set[str] = set()
    total_loc = 0

    for rel in unit.get("files", []):
        loc = int(core_files.get(rel, {}).get("lines", 0))
        total_loc += loc
        file_rows.append({"path": rel, "loc": loc})
        fl = unit.get("functions")
        for fn in funcs_by_file.get(rel, []):
            if isinstance(fl, list) and not any(lib.unit_entry_matches_func(fn, str(e)) for e in fl):
                continue
            funcs.append({
                "qualified_name": fn["qualified_name"],
                "signature": fn["signature"],
                "location": f"nscad/{fn['file']}:{fn['line']}",
                "module": fn["module"],
                "direct_tests": [f"nscad/{t}" for t in fn.get("direct_tests", [])],
            })
            for t in fn.get("direct_tests", []):
                direct_tests.add(f"nscad/{t}")

    return {
        "kind": "vertical",
        "id": unit["id"],
        "archive_dir": unit.get("archive_dir", ""),
        "card": unit.get("card", ""),
        "status": unit.get("status", ""),
        "focus": unit.get("focus", ""),
        "total_loc": total_loc,
        "files": file_rows,
        "core_functions": funcs,
        "direct_tests": sorted(direct_tests),
    }


def cmd_table(units_data: dict[str, Any], core_files: dict[str, dict[str, Any]], funcs_by_file: dict[str, list[dict[str, Any]]]) -> int:
    print("## Vertical Units")
    print("| # | ID | Files | LOC | Core AST Functions | Direct Tests | Status |")
    print("|---|---|---:|---:|---:|---:|---|")
    for idx, unit in enumerate(units_data.get("vertical_units", []), start=1):
        d = unit_details(unit, core_files, funcs_by_file, is_horizontal=False)
        print(
            f"| {idx} | `{d['id']}` | {len(d['files'])} | {d['total_loc']} | "
            f"{len(d['core_functions'])} | {len(d['direct_tests'])} | `{d['status']}` |"
        )
    print("\n## Horizontal Units")
    print("| # | ID | Status | Index Refs |")
    print("|---|---|---|---|")
    for idx, unit in enumerate(units_data.get("horizontal_units", []), start=1):
        refs = ", ".join(unit.get("index_refs", []))
        print(f"| {idx} | `{unit['id']}` | `{unit.get('status', '')}` | {refs} |")
    return 0


def cmd_unit(unit_id: str, units_data: dict[str, Any], core_files: dict[str, dict[str, Any]], funcs_by_file: dict[str, list[dict[str, Any]]], as_json: bool) -> int:
    for is_h, key in ((False, "vertical_units"), (True, "horizontal_units")):
        for unit in units_data.get(key, []):
            if unit.get("id") == unit_id:
                d = unit_details(unit, core_files, funcs_by_file, is_horizontal=is_h)
                if as_json:
                    print(json.dumps(d, indent=2, ensure_ascii=True))
                    return 0
                if is_h:
                    print(f"Unit      : {d['id']} (horizontal)")
                    print(f"Archive   : {d['archive_dir']}")
                    print(f"Status    : {d['status']}")
                    print(f"Focus     : {d['focus']}")
                    print(f"Index Refs ({len(d['index_refs'])}):")
                    for r in d["index_refs"]:
                        print(f"  - {r}")
                    return 0
                print(f"Unit      : {d['id']} (vertical)")
                print(f"Archive   : {d['archive_dir']}")
                print(f"Card      : {d['card']}")
                print(f"Status    : {d['status']}")
                print(f"Focus     : {d['focus']}")
                print(f"Totals    : {len(d['files'])} files, {d['total_loc']} LOC, {len(d['core_functions'])} core AST functions, {len(d['direct_tests'])} direct AST tests")
                print(f"Files ({len(d['files'])}):")
                for f in d["files"]:
                    print(f"  - {f['path']} ({f['loc']} LOC)")
                print(f"Core AST Functions ({len(d['core_functions'])}):")
                for fn in d["core_functions"]:
                    print(f"  - {fn['qualified_name']} @ {fn['location']}")
                print(f"Direct AST Tests ({len(d['direct_tests'])}):")
                if d["direct_tests"]:
                    for t in d["direct_tests"]:
                        print(f"  - {t}")
                else:
                    print("  - (none)")
                return 0
    print(f"Error: unknown unit id '{unit_id}'.", file=sys.stderr)
    return 1


def main() -> int:
    parser = argparse.ArgumentParser(description="Validate and query NSCAD audit units.")
    parser.add_argument("--table", action="store_true", help="Print Markdown summary table of all units")
    parser.add_argument("--unit", metavar="ID", help="Show exact files, core AST functions, and direct tests for one unit")
    parser.add_argument("--json", action="store_true", help="Emit JSON for --unit")
    args = parser.parse_args()

    index_data = load_json(INDEX_JSON)
    units_data = load_json(UNITS_JSON)
    errors, summary = validate_catalog(units_data, index_data)

    if errors:
        for err in errors:
            print(f"ERROR: {err}", file=sys.stderr)
        return 1

    core_files, funcs_by_file = build_core_maps(index_data)
    if args.unit:
        return cmd_unit(args.unit, units_data, core_files, funcs_by_file, args.json)
    if args.table:
        return cmd_table(units_data, core_files, funcs_by_file)

    print(
        f"NSCAD Audit Units -- {summary['vertical_units']} vertical + {summary['horizontal_units']} horizontal "
        f"(index @ {summary['source_commit']}, catalog @ {summary['catalog_commit']})"
    )
    print(
        f"Core coverage: {summary['covered_files']}/{summary['core_files']} files, "
        f"{summary['core_loc']} LOC, {summary['covered_functions']}/{summary['core_functions']} core AST functions."
    )
    print("ALL CHECKS PASSED.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
