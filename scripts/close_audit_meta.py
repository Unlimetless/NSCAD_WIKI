#!/usr/bin/env python3
"""
Deterministic Phase 4b meta closer (0 tokens). Run it after Ibrahim committed and pushed
the Phase 4 nscad/ changes, build_index.py rebuilt the index, and refresh_live_refs.py
updated shifted live nscad/ line refs in lessons.md and manual wiki sections.

For unit <slug> and the new nscad commit <sha> it:
  0. Pre-write lint gate: runs lint_wiki.py --strict --root <root> BEFORE writing any
     file (unless --skip-lint-check is given, or on a minimal synthetic root without
     index.md under --skip-git-check). Refuses without writing if lint fails, so a plan
     is never stamped 'COMPLETED ... verified via lint_wiki.py --strict' on a failing tree.
  1. actions/backlog.md: sets every fixed ACT row from APPROVED to FIXED (<sha>) and
     recomputes the Summary counts of the touched modules. Fixed ids are --fixed ids, or
     by default the scope-table rows with Included? Yes in actions/plan-<slug>-<N>.md
     (batch N, --batch N is required).
     A row already FIXED (<sha>) is left alone; any other status aborts the run.
  2. actions/plan-<slug>-<N>.md: Plan Status becomes COMPLETED (<sha>) with the verified
     ctest and kernel_tests counts you pass, in the wording of plan-exact-predicates.md.
  3. audits/units.json: top-level source_commit = <sha>, and optional --add-file
     nscad/... paths appended to the unit file list. The unit status becomes
     AUDITED (<sha>) only when no APPROVED row of the unit remains; otherwise it is
     unchanged and the output says "NOTE: APPROVED rows remain for this unit: <ids>".
     A unit row is a backlog row whose Source links ../<archive_dir>/<sha>/verdict.md
     of this unit or whose Target names a file of this unit. Only those text spans
     change, so the rest of the file stays byte-identical.
  4. Post-write lint confirmation: re-runs lint_wiki.py --strict --root <root> after
     writing to confirm the closed state stays 0/0 clean.

Checks before writing (skip with --skip-git-check): the repo is git, <sha> is the latest
commit touching nscad/, and git status --short nscad is empty. Nothing is written when
any check fails. --dry-run prints the changes and writes nothing.

Usage:
  python3 scripts/close_audit_meta.py --unit <slug> --batch N --sha <sha> --ctest 10/10 --kernel-tests 1743/1743
                                      [--fixed ACT-ID ...] [--add-file nscad/PATH ...]
                                      [--skip-lint-check] [--dry-run] [--root DIR]

Exit codes: 0 done, 1 refused (nothing changed), 2 usage or catalog error.
"""

from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import nscad_wiki_lib as lib  # noqa: E402

BT = lib.BT
COUNT_RE = re.compile(r"^[0-9]+/[0-9]+$")


class Refused(Exception):
    pass


def edit_units_text(text: str, unit_id: str, sha: str, add_files: list[str], audited: bool = True) -> str:
    new, n = re.subn(r'("source_commit":\s*")[^"]*(")', lambda m: m.group(1) + sha + m.group(2), text, count=1)
    if n != 1:
        raise Refused("audits/units.json has no top-level source_commit")
    m = re.search(r'"id":\s*"' + re.escape(unit_id) + r'"', new)
    if m is None:
        raise Refused(f"unit {unit_id!r} not found in audits/units.json text")
    start = m.start()
    nxt = re.search(r'"id":\s*"', new[m.end():])
    block_end = m.end() + nxt.start() if nxt else len(new)
    st = re.compile(r'("status":\s*")[^"]*(")').search(new, start, block_end)
    if st is None:
        raise Refused(f"unit {unit_id!r} has no status field")
    if audited:
        new = new[:st.start()] + st.group(1) + f"AUDITED ({sha})" + st.group(2) + new[st.end():]
    if add_files:
        fm = re.compile(r'("files":\s*\[)(.*?)(\n[ \t]*\])', re.S).search(new, start)
        if fm is None:
            raise Refused(f"unit {unit_id!r} has no files array")
        body = fm.group(2)
        have = re.findall(r'"([^"]+)"', body)
        todo = [p for p in add_files if p not in have]
        if todo:
            indents = re.findall(r'\n([ \t]*)"', body)
            indent = indents[-1] if indents else "        "
            insert = "".join(f',\n{indent}"{p}"' for p in todo)
            new = new[:fm.end(2)] + insert + new[fm.end(2):]
    return new


def _run_lint_strict(root: Path) -> tuple[int, str]:
    lint_script = Path(__file__).resolve().parent / "lint_wiki.py"
    proc = subprocess.run(
        [sys.executable, str(lint_script), "--strict", "--root", str(root)],
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
        errors="replace",
    )
    return proc.returncode, proc.stdout


def run(root: Path, a: argparse.Namespace) -> int:
    if not lib.SHA_RE.match(a.sha):
        raise ValueError(f"bad --sha {a.sha!r}")
    for label, val in (("--ctest", a.ctest), ("--kernel-tests", a.kernel_tests)):
        if not COUNT_RE.match(val):
            raise ValueError(f"{label} must look like 10/10, got {val!r}")
    units_path = root / "audits" / "units.json"
    units = lib.load_units(root)
    unit = lib.find_unit(units, a.unit)
    if unit is None:
        raise ValueError(f"unit {a.unit!r} not found in audits/units.json")
    if not a.skip_git_check and lib.is_git_root(root):
        head = lib.nscad_head(root)
        if not lib.same_commit(head, a.sha):
            raise Refused(f"--sha {a.sha} is not the latest nscad commit ({head}); commit and push first")
        dirty = lib.nscad_dirty(root)
        if dirty:
            raise Refused("git status --short nscad is not empty: " + lib.summarize(dirty))
    for p in a.add_file or []:
        if not p.startswith("nscad/") or lib.ascii_problems(p.encode("utf-8"), p) or not (root / p).is_file():
            raise Refused(f"--add-file {p!r} must be an existing ASCII path under nscad/")

    plan_name = f"plan-{a.unit}-{a.batch}.md"
    plan_path = root / "actions" / plan_name
    if not plan_path.is_file():
        raise Refused(f"{plan_path.relative_to(root)} not found")
    plan_text = lib.read_text(plan_path)
    fixed = list(a.fixed) if a.fixed else lib.plan_included_ids(plan_text)
    if not fixed:
        raise Refused("no ACT ids: pass --fixed or fix the plan scope table (Included? Yes rows)")

    backlog_path = root / "actions" / "backlog.md"
    bl = lib.Backlog(lib.read_text(backlog_path))
    modules: list[str] = []
    changed: list[str] = []
    for act in fixed:
        it = bl.find(act)
        if it is None:
            raise Refused(f"{act} is not in actions/backlog.md")
        if it.status == "FIXED":
            if it.resolution != a.sha:
                raise Refused(f"{act} is already FIXED ({it.resolution}), not {a.sha}")
            continue
        if it.status != "APPROVED":
            raise Refused(f"{act} has status {it.status}; only APPROVED rows can become FIXED")
        bl.set_status(act, f"FIXED ({a.sha})")
        changed.append(act)
        if it.module not in modules:
            modules.append(it.module)
    for mod in modules:
        bl.recompute_summary(mod)
    pending = []
    unit_files = list(unit.get("files", []))
    archive_dir = str(unit.get("archive_dir", "")).rstrip("/")
    for it in lib.unit_rows_for(bl, unit, units, root):
        if it.status == "APPROVED" and it.act_id not in fixed:
            pending.append(it.act_id)
    audited = not pending

    status = lib.plan_status(plan_text)
    new_line = ("- **Plan Status:** " + BT + f"COMPLETED ({a.sha})" + BT +
                " (applied to local twin " + BT + "NSCAD_WIKI/nscad/" + BT + " by owner push, verified via " +
                BT + "ctest" + BT + f" {a.ctest} + " + BT + "kernel_tests" + BT + f" {a.kernel_tests} + " +
                BT + "build_index.py" + BT + " + " + BT + "lint_wiki.py --strict" + BT + ")")
    if status == "COMPLETED":
        if f"COMPLETED ({a.sha})" not in plan_text:
            raise Refused("plan is already COMPLETED with a different commit")
        new_plan = lib.PLAN_STATUS_LINE_RE.sub(lambda m: new_line, plan_text, count=1)
    elif status == "APPROVED":
        if len(lib.PLAN_STATUS_LINE_RE.findall(plan_text)) != 1:
            raise Refused("expected exactly one '- **Plan Status:**' line in the plan")
        new_plan = lib.PLAN_STATUS_LINE_RE.sub(lambda m: new_line, plan_text, count=1)
    else:
        raise Refused(f"plan status is {status}; expected APPROVED (or COMPLETED for a re-run)")

    units_text = lib.read_text(units_path)
    new_units = edit_units_text(units_text, a.unit, a.sha, list(a.add_file or []), audited)
    parsed = json.loads(new_units)
    pu = lib.find_unit(parsed, a.unit)
    want_status = f"AUDITED ({a.sha})" if audited else unit.get("status")
    if pu is None or pu.get("status") != want_status or parsed.get("source_commit") != a.sha:
        raise Refused("units.json edit check failed")

    new_backlog = bl.text()
    should_lint = not a.skip_lint_check and ((root / "index.md").is_file() or not a.skip_git_check)
    if should_lint:
        lrc, lout = _run_lint_strict(root)
        if lrc != 0:
            tail = "\n".join(lout.splitlines()[:25])
            raise Refused("pre-write lint_wiki.py --strict failed (nothing written):\n" + tail)

    print(f"close_audit_meta: unit {a.unit}, batch {a.batch}, commit {a.sha}")
    print(f"  backlog.md: FIXED ({a.sha}) set on {len(changed)} row(s): " + (", ".join(changed) or "none (already FIXED)")
          + (f"; summary recomputed for {', '.join(modules)}" if modules else ""))
    print(f"  {plan_name}: Plan Status -> COMPLETED ({a.sha}), ctest {a.ctest}, kernel_tests {a.kernel_tests}"
          if new_plan != plan_text else f"  {plan_name}: already up to date")
    print(f"  units.json: source_commit {units.get('source_commit')} -> {a.sha}; unit status {unit.get('status')} -> {want_status}"
          + (f"; files added: {', '.join(a.add_file)}" if a.add_file else ""))
    if pending:
        print("NOTE: APPROVED rows remain for this unit: " + ", ".join(pending))
    if a.dry_run:
        print("DRY RUN: nothing written.")
        return 0
    if new_backlog != lib.read_text(backlog_path):
        lib.write_text(backlog_path, new_backlog)
    if new_plan != plan_text:
        lib.write_text(plan_path, new_plan)
    if new_units != units_text:
        lib.write_text(units_path, new_units)
    after = lib.Backlog(lib.read_text(backlog_path))
    bad = [i for i in fixed if after.find(i) is None or after.find(i).status != "FIXED"]
    if bad or lib.plan_status(lib.read_text(plan_path)) != "COMPLETED" \
            or lib.find_unit(lib.load_units(root), a.unit).get("status") != want_status:
        raise Refused("read-back check failed: " + ", ".join(bad))
    if should_lint:
        lrc2, lout2 = _run_lint_strict(root)
        if lrc2 != 0:
            tail2 = "\n".join(lout2.splitlines()[:25])
            raise Refused("post-write lint_wiki.py --strict failed:\n" + tail2)
    print("DONE.")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description="Phase 4b mechanical updates: backlog FIXED, plan COMPLETED, units.json AUDITED when no APPROVED row of the unit remains.")
    ap.add_argument("--unit", required=True, help="Audit unit id from audits/units.json")
    ap.add_argument("--batch", type=int, metavar="N", help="Batch number N of actions/plan-<unit>-<N>.md (required)")
    ap.add_argument("--sha", required=True, help="New nscad commit short hash after the Phase 4 push")
    ap.add_argument("--ctest", required=True, metavar="P/T", help="Verified ctest pass count, for example 10/10")
    ap.add_argument("--kernel-tests", required=True, metavar="P/T", help="Verified kernel_tests count, for example 1743/1743")
    ap.add_argument("--fixed", nargs="+", metavar="ACT-ID", help="ACT ids to mark FIXED (default: plan scope table Yes rows)")
    ap.add_argument("--add-file", nargs="+", metavar="PATH", help="New nscad/ files to append to the unit file list")
    ap.add_argument("--skip-git-check", action="store_true", help="Skip the git commit and clean-tree checks")
    ap.add_argument("--skip-lint-check", action="store_true", help="Skip the pre-write and post-write lint_wiki.py --strict checks")
    ap.add_argument("--dry-run", action="store_true", help="Print the changes and write nothing")
    ap.add_argument("--root", metavar="DIR", help="Repository root (default: parent of scripts/)")
    a = ap.parse_args()
    if not lib.UNIT_ID_RE.match(a.unit):
        print(f"Error: invalid unit id {a.unit!r}", file=sys.stderr)
        return 2
    if a.batch is None:
        print("Error: --batch N is required", file=sys.stderr)
        return 2
    if a.batch < 1:
        print("Error: --batch N must be 1 or greater", file=sys.stderr)
        return 2
    root = Path(a.root).resolve() if a.root else lib.DEFAULT_ROOT
    try:
        return run(root, a)
    except Refused as exc:
        print(f"REFUSED: {exc}", file=sys.stderr)
        return 1
    except lib.UnitScopeError as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        return 1
    except (ValueError, OSError, json.JSONDecodeError) as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())

