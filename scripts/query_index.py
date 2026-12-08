#!/usr/bin/env python3
"""
Zero-token CLI query tool over `wiki/_generated/codebase_index.json`.

Usage:
  python3 scripts/query_index.py --impact orient_sign
  python3 scripts/query_index.py --callers polygon_boolean
  python3 scripts/query_index.py --callees build_arrangement
  python3 scripts/query_index.py --symbol Polygon2D::is_simple
  python3 scripts/query_index.py --tolerance GEOMETRIC_EPS
  python3 scripts/query_index.py --tests polygon_boolean
"""

from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path
from typing import Any


ROOT_DIR = Path(__file__).resolve().parent.parent
INDEX_JSON = ROOT_DIR / "wiki" / "_generated" / "codebase_index.json"

LOWER_BOUND_NOTE = (
    'NOTE: Static AST call graph is a LOWER BOUND ("en az bunlar etkilenir"). '
    "Virtual calls, function pointers, std::function/callbacks, and uninstantiated "
    "templates may add runtime callers."
)


def load_index() -> dict[str, Any]:
    if not INDEX_JSON.exists():
        print(f"Error: {INDEX_JSON} not found. Run `python3 scripts/build_index.py` first.", file=sys.stderr)
        sys.exit(2)
    return json.loads(INDEX_JSON.read_text(encoding="utf-8"))


def find_functions(data: dict[str, Any], query: str, core_only: bool = True) -> list[dict[str, Any]]:
    q_low = query.lower()
    funcs = data.get("functions", [])
    if core_only:
        funcs = [f for f in funcs if f.get("layer") in ("include", "src")]

    exact_name = [f for f in funcs if f.get("name", "").lower() == q_low or f.get("qualified_name", "").lower() == q_low]
    if exact_name:
        return exact_name
    ends = [f for f in funcs if f.get("qualified_name", "").lower().endswith(f"::{q_low}")]
    if ends:
        return ends
    return [f for f in funcs if q_low in f.get("qualified_name", "").lower() or q_low in f.get("key", "").lower()]


def key_map(data: dict[str, Any]) -> dict[str, dict[str, Any]]:
    return {f["key"]: f for f in data.get("functions", [])}


def fmt_fn(f: dict[str, Any]) -> str:
    return f"{f['qualified_name']} ({f['signature']}) @ nscad/{f['file']}:{f['line']} [{f['module']}]"


def cmd_impact(data: dict[str, Any], query: str, as_json: bool) -> int:
    matches = find_functions(data, query, core_only=True)
    if not matches:
        print(f"No core AST function matched '{query}'.", file=sys.stderr)
        return 1
    kmap = key_map(data)
    payload: list[dict[str, Any]] = []
    for f in matches:
        direct_callers = [kmap[k] for k in f.get("callers", []) if k in kmap]
        trans_callers = [kmap[k] for k in f.get("transitive_callers", []) if k in kmap]
        indirect_in_chain = any(c.get("has_indirect_calls") for c in [f, *trans_callers])
        payload.append({
            "symbol": f["qualified_name"],
            "signature": f["signature"],
            "location": f"nscad/{f['file']}:{f['line']}",
            "module": f["module"],
            "has_indirect_calls": bool(f.get("has_indirect_calls")),
            "indirect_calls_in_blast_chain": indirect_in_chain,
            "direct_callers": [{"qualified_name": c["qualified_name"], "location": f"nscad/{c['file']}:{c['line']}", "module": c["module"]} for c in direct_callers],
            "transitive_blast_radius": [{"qualified_name": c["qualified_name"], "location": f"nscad/{c['file']}:{c['line']}", "module": c["module"]} for c in trans_callers],
            "affected_modules": f.get("affected_modules", []),
            "direct_tests": [f"nscad/{t}" for t in f.get("direct_tests", [])],
            "transitive_tests": [f"nscad/{t}" for t in f.get("transitive_tests", [])],
            "note": LOWER_BOUND_NOTE,
        })

    if as_json:
        print(json.dumps(payload, indent=2, ensure_ascii=False))
        return 0

    print(f"=== {LOWER_BOUND_NOTE} ===\n")
    for item in payload:
        print(f"Symbol   : {item['symbol']}")
        print(f"Signature: {item['signature']}")
        print(f"Location : {item['location']} (module: {item['module']})")
        print(f"Indirect : self={item['has_indirect_calls']}, in_blast_chain={item['indirect_calls_in_blast_chain']}")
        print(f"Affected Modules ({len(item['affected_modules'])}): {', '.join(item['affected_modules']) or '(none)'}")
        print(f"Direct Callers ({len(item['direct_callers'])}):")
        for c in item["direct_callers"]:
            print(f"  - {c['qualified_name']} @ {c['location']} [{c['module']}]")
        print(f"Transitive Blast Radius ({len(item['transitive_blast_radius'])}):")
        for c in item["transitive_blast_radius"][:50]:
            print(f"  - {c['qualified_name']} @ {c['location']} [{c['module']}]")
        if len(item["transitive_blast_radius"]) > 50:
            print(f"  ... (+{len(item['transitive_blast_radius']) - 50} more; use --json)")
        print(f"Direct Tests ({len(item['direct_tests'])}):")
        for t in item["direct_tests"]:
            print(f"  - {t}")
        print(f"Transitive Tests ({len(item['transitive_tests'])}):")
        for t in item["transitive_tests"][:30]:
            print(f"  - {t}")
        if len(item["transitive_tests"]) > 30:
            print(f"  ... (+{len(item['transitive_tests']) - 30} more; use --json)")
        print()
    return 0


def cmd_callers_callees(data: dict[str, Any], query: str, mode: str, as_json: bool) -> int:
    matches = find_functions(data, query, core_only=True)
    if not matches:
        print(f"No core AST function matched '{query}'.", file=sys.stderr)
        return 1
    kmap = key_map(data)
    out = []
    for f in matches:
        keys = f.get(mode, [])
        items = [kmap[k] for k in keys if k in kmap]
        out.append({
            "symbol": f["qualified_name"],
            "location": f"nscad/{f['file']}:{f['line']}",
            mode: [{"qualified_name": x["qualified_name"], "location": f"nscad/{x['file']}:{x['line']}", "module": x["module"]} for x in items],
        })
    if as_json:
        print(json.dumps(out, indent=2, ensure_ascii=False))
        return 0
    for row in out:
        print(f"{row['symbol']} @ {row['location']} — {mode} ({len(row[mode])}):")
        for x in row[mode]:
            print(f"  - {x['qualified_name']} @ {x['location']} [{x['module']}]")
        print()
    return 0


def cmd_symbol(data: dict[str, Any], query: str, as_json: bool) -> int:
    q_low = query.lower()
    matched_types = [t for t in data.get("types", []) if q_low in t["qualified_name"].lower()]
    matched_funcs = find_functions(data, query, core_only=False)
    if as_json:
        print(json.dumps({"types": matched_types, "functions": matched_funcs}, indent=2, ensure_ascii=False))
        return 0
    if not matched_types and not matched_funcs:
        print(f"No AST symbol matched '{query}'.", file=sys.stderr)
        return 1
    if matched_types:
        print(f"Types ({len(matched_types)}):")
        for t in matched_types[:30]:
            print(f"  - {t['kind']} {t['qualified_name']} @ nscad/{t['file']}:{t['line']} [{t['module']}]")
    if matched_funcs:
        print(f"Functions ({len(matched_funcs)}):")
        for f in matched_funcs[:30]:
            print(f"  - {fmt_fn(f)} (callers={len(f.get('callers', []))}, callees={len(f.get('callees', []))})")
    return 0


def cmd_tolerance(data: dict[str, Any], query: str, as_json: bool) -> int:
    q_low = query.lower()
    defs = [c for c in data.get("policy_constants", []) if q_low in c["name"].lower()]
    usage = {k: v for k, v in data.get("tolerance_usage", {}).items() if q_low in k.lower()}
    helpers = {k: v for k, v in data.get("tolerance_helper_usage", {}).items() if q_low in k.lower()}
    if as_json:
        print(json.dumps({"definitions": defs, "usage": usage, "helpers": helpers}, indent=2, ensure_ascii=False))
        return 0
    if not defs and not usage and not helpers:
        print(f"No tolerance constant/helper matched '{query}'.", file=sys.stderr)
        return 1
    for d in defs:
        print(f"Const {d['name']} = {d['value']} ({d['type']}) @ nscad/{d['defined_in']}:{d['line']}")
        if d.get("doc"):
            print(f"  Doc: {d['doc']}")
    for k, refs in usage.items():
        print(f"\nUsage of {k} ({len(refs)} refs):")
        for r in refs:
            print(f"  - nscad/{r['file']}:{r['line']} [{r['module']}]: {r['snippet']}")
    for k, refs in helpers.items():
        print(f"\nCalls to detail::{k} ({len(refs)} calls):")
        for r in refs:
            print(f"  - nscad/{r['file']}:{r['line']} [{r['module']}]: {r['snippet']}")
    return 0


def cmd_tests(data: dict[str, Any], query: str, as_json: bool) -> int:
    q_low = query.lower()
    mod_ids = {m["id"] for m in data.get("modules", [])}
    if q_low in mod_ids:
        funcs = [f for f in data.get("functions", []) if f.get("module") == q_low and f.get("layer") in ("include", "src")]
        direct = sorted({t for f in funcs for t in f.get("direct_tests", [])})
        trans = sorted({t for f in funcs for t in f.get("transitive_tests", [])})
        res = {"module": q_low, "direct_tests": direct, "transitive_tests": trans}
        if as_json:
            print(json.dumps(res, indent=2, ensure_ascii=False))
            return 0
        print(f"Module {q_low} — Direct AST tests ({len(direct)}):")
        for t in direct:
            print(f"  - nscad/{t}")
        print(f"Transitive AST tests ({len(trans)}):")
        for t in trans:
            print(f"  - nscad/{t}")
        return 0

    matches = find_functions(data, query, core_only=True)
    if not matches:
        print(f"No core function or module matched '{query}'.", file=sys.stderr)
        return 1
    out = [{
        "symbol": f["qualified_name"],
        "location": f"nscad/{f['file']}:{f['line']}",
        "direct_tests": [f"nscad/{t}" for t in f.get("direct_tests", [])],
        "transitive_tests": [f"nscad/{t}" for t in f.get("transitive_tests", [])],
    } for f in matches]
    if as_json:
        print(json.dumps(out, indent=2, ensure_ascii=False))
        return 0
    for row in out:
        print(f"{row['symbol']} @ {row['location']}:")
        print(f"  Direct ({len(row['direct_tests'])}):")
        for t in row["direct_tests"]:
            print(f"    - {t}")
        print(f"  Transitive ({len(row['transitive_tests'])}):")
        for t in row["transitive_tests"][:25]:
            print(f"    - {t}")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description="Zero-token query tool for NSCAD codebase_index.json")
    grp = parser.add_mutually_exclusive_group(required=True)
    grp.add_argument("--impact", metavar="SYMBOL", help="Show direct callers, transitive blast radius, and covering tests")
    grp.add_argument("--callers", metavar="SYMBOL", help="Show direct 1-hop callers")
    grp.add_argument("--callees", metavar="SYMBOL", help="Show direct 1-hop callees")
    grp.add_argument("--symbol", metavar="NAME", help="Search AST types and functions")
    grp.add_argument("--tolerance", metavar="CONST", help="Inspect policy constant/helper usage")
    grp.add_argument("--tests", metavar="TARGET", help="Show AST-mapped tests for symbol or module")
    parser.add_argument("--json", action="store_true", help="Output JSON")
    args = parser.parse_args()

    data = load_index()
    if args.impact:
        return cmd_impact(data, args.impact, args.json)
    if args.callers:
        return cmd_callers_callees(data, args.callers, "callers", args.json)
    if args.callees:
        return cmd_callers_callees(data, args.callees, "callees", args.json)
    if args.symbol:
        return cmd_symbol(data, args.symbol, args.json)
    if args.tolerance:
        return cmd_tolerance(data, args.tolerance, args.json)
    if args.tests:
        return cmd_tests(data, args.tests, args.json)
    return 1


if __name__ == "__main__":
    sys.exit(main())
