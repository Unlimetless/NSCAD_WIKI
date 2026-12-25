#!/usr/bin/env python3
"""
Backlog carry-over for one audit unit (read-only, 0 tokens).

Reads audits/units.json for the unit's files, parses actions/backlog.md, and lists every
OPEN row whose Target cell names any file of the unit (for function-family units that list
`functions`, rows are further filtered by nscad_wiki_lib.row_families()). A reference matches
a unit file on full-path equality, on a path-boundary suffix (src/polygon/PolygonSlice.cpp),
or, for a bare file name, on the basename (PolygonSlice.cpp). It never edits any file.

The orchestrator passes this list to the internal auditor and to the planner at unit
start. The blind web researcher never receives it. Use --no-links for the internal
auditor, which must not be pointed at any file under audits/.

Usage:
  python3 scripts/unit_backlog.py --unit <slug> [--format md|json] [--status OPEN[,APPROVED]]
                                  [--no-links] [--root DIR]

Exit codes: 0 = listing printed (also when 0 items match), 2 = usage or catalog error.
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


def build(root: Path, unit_id: str, statuses: list[str]) -> dict[str, Any]:
    units = lib.load_units(root)
    unit = lib.find_unit(units, unit_id)
    if unit is None:
        raise ValueError(f"unit {unit_id!r} not found in audits/units.json")
    files = list(unit.get("files", []))
    if not files:
        raise ValueError(f"unit {unit_id!r} has no files in audits/units.json")
    backlog_path = root / "actions" / "backlog.md"
    if not backlog_path.is_file():
        raise ValueError(f"{backlog_path} not found")
    bl = lib.Backlog(lib.read_text(backlog_path))
    all_items = bl.items()
    scoped = lib.is_scoped(unit)
    funcs = lib._index_functions(root) if scoped else None
    out_items: list[dict[str, Any]] = []
    for it in all_items:
        if it.status not in statuses:
            continue
        refs = lib.file_refs(it.target)
        matched = lib.matched_unit_files(refs, files)
        if not matched:
            continue
        if scoped:
            fams = lib.row_families(it, units, root, funcs)
            if fams is not None and unit_id not in fams:
                continue
        hrefs = re.findall(r"\]\(([^)]+)\)", it.source)
        out_items.append({
            "id": it.act_id,
            "kind": it.kind,
            "status": it.status,
            "target": it.target.replace(lib.BT, "").strip(),
            "matched_files": matched,
            "summary": it.summary,
            "module": it.module,
            "section": it.section.replace("### ", "", 1).replace(lib.BT, "").strip(),
            "backlog_line": it.line + 1,
            "links": [lib.href_to_repo_path(h) for h in hrefs],
        })
    return {
        "unit": unit_id,
        "card": unit.get("card", ""),
        "files": files,
        "statuses": statuses,
        "count": len(out_items),
        "items": out_items,
        "next_act_id": lib.next_act_id(all_items, str(unit.get("card", "mod-unknown"))),
    }


def render_md(data: dict[str, Any], links: bool) -> str:
    bt = lib.BT
    out: list[str] = []
    out.append(f"# Backlog carry-over for unit {bt}{data['unit']}{bt}")
    out.append("")
    out.append(f"Unit files ({len(data['files'])}): " + ", ".join(bt + f + bt for f in data["files"]))
    out.append("")
    if data["count"] == 0:
        out.append(f"None: no {'/'.join(data['statuses'])} backlog item targets a file of this unit.")
    else:
        out.append(f"{data['count']} {'/'.join(data['statuses'])} item(s) target files of this unit:")
        for it in data["items"]:
            out.append("")
            out.append(f"## {it['id']} ({it['kind']}, {it['status']})")
            out.append(f"- Target: {bt}{it['target']}{bt}")
            out.append("- Matched unit files: " + ", ".join(bt + f + bt for f in it["matched_files"]))
            out.append(f"- Summary: {it['summary']}")
            if links:
                out.append(f"- Origin: backlog section {it['section']} (actions/backlog.md:{it['backlog_line']})")
                out.append("- Links: " + (", ".join(it["links"]) if it["links"] else "none"))
    out.append("")
    out.append(f"Next free ACT id for card {bt}{data['card']}{bt}: {bt}{data['next_act_id']}{bt}")
    return "\n".join(out) + "\n"


def main() -> int:
    ap = argparse.ArgumentParser(description="List OPEN backlog items that target the files of one audit unit.")
    ap.add_argument("--unit", required=True, help="Audit unit id from audits/units.json")
    ap.add_argument("--format", choices=("md", "json"), default="md", help="Output format (default md)")
    ap.add_argument("--status", default="OPEN", help="Comma list of backlog statuses to include (default OPEN)")
    ap.add_argument("--no-links", action="store_true", help="Omit origin and link lines (for the internal auditor)")
    ap.add_argument("--root", metavar="DIR", help="Repository root (default: parent of scripts/)")
    args = ap.parse_args()

    if not lib.UNIT_ID_RE.match(args.unit):
        print(f"Error: invalid unit id {args.unit!r}", file=sys.stderr)
        return 2
    statuses = [s.strip().upper() for s in args.status.split(",") if s.strip()]
    bad = [s for s in statuses if s not in lib.STATUS_WORDS]
    if not statuses or bad:
        print(f"Error: bad --status value(s) {bad or args.status!r}; use {', '.join(lib.STATUS_WORDS)}", file=sys.stderr)
        return 2
    root = Path(args.root).resolve() if args.root else lib.DEFAULT_ROOT
    try:
        data = build(root, args.unit, statuses)
    except (ValueError, OSError, json.JSONDecodeError) as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 2
    if args.format == "json":
        if args.no_links:
            for it in data["items"]:
                it.pop("links", None)
                it.pop("section", None)
                it.pop("module", None)
                it.pop("backlog_line", None)
        print(json.dumps(data, indent=2, ensure_ascii=True))
    else:
        sys.stdout.write(render_md(data, links=not args.no_links))
    return 0


if __name__ == "__main__":
    sys.exit(main())

