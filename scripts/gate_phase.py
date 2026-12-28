#!/usr/bin/env python3
"""
Deterministic phase-gate checker for the NSCAD Phase 1 -> 5 audit pipeline.

Each gate runs mechanical checks only (existence, pure ASCII, source-reference
ranges, plan structure, git state, optional fresh Release build). It never edits
any file in the repository and never fixes anything; it prints PASS/FAIL lines
and exits non-zero when any check fails.

Usage:
  python3 scripts/gate_phase.py <phase> <unit_id> [--batch N] [--audit-dir DIR] [--plan-dir DIR]
                                [--plan-file FILE] [--skip-build] [--json]
  --batch N is required for post-p3, pre-p4 and post-p4 (plan folder /tmp/nscad-plan/<unit_id>-<N>,
  plan actions/plan-<unit_id>-<N>.md) and refused for the other phases.

Phases:
  pre-p1   unit exists, verify_audit_units passes, clean git tree, index fresh, lessons.md ASCII
  post-p1  audit dir has internal.md/research.md/reproduce.md, ASCII, valid nscad refs, no binaries,
           evidence/ sets complete, internal.md claim blocks tagged (AGENTS.md Section 9),
           reproduce.md lists every evidence set, probe re-run reproduces every output body,
           red-test re-run reproduces every result table and verdict
  post-p2  audit dir has verify.md/verdict.md, verdict tokens, Action Items table, valid nscad refs,
           verify.md/verdict.md evidence tags, action items not from INSUFFICIENT_EVIDENCE items,
           verifier drivers differ from the internal auditor's, probe and red-test re-runs reproduce
           every body / result table
  post-p3  plan-vN.md + plan-review-vN.md (N <= 2, last review VERDICT: PASS, PLAN-SHA256 binding),
           permitted files, ACT ids in backlog, PROPOSED:ACT- placement, links, plan and review
           evidence tags, new tests RED (or CRASH) on base in the cited run with Q5 code equal to the
           red-run overlay, probe and red-test re-runs reproduce
           (--plan-file without --plan-dir: archived plan, structure checks only)
  pre-p4   approved plan exists and nscad/ is clean
  post-p4  changed files within the plan, ASCII, diff --check, optional fresh Release build + ctest
  post-p5  lint_wiki --strict, verify_audit_units, commits aligned, unit AUDITED, lessons ASCII,
           Tree/card preserve closed header keep classes

Exit codes: 0 = gate passed, 1 = gate failed, 2 = usage or missing catalog error.
"""

from __future__ import annotations

import argparse
import json
import os
import re
import shutil
import subprocess
import tempfile
import sys
from pathlib import Path
from typing import Any

sys.path.insert(0, str(Path(__file__).resolve().parent))

import evidence_check as evc  # noqa: E402
import nscad_wiki_lib as lib  # noqa: E402
import plan_schema  # noqa: E402


ROOT_DIR = Path(__file__).resolve().parent.parent
NSCAD_DIR = ROOT_DIR / "nscad"
INDEX_JSON = ROOT_DIR / "wiki" / "_generated" / "codebase_index.json"
UNITS_JSON = ROOT_DIR / "audits" / "units.json"
BACKLOG_MD = ROOT_DIR / "actions" / "backlog.md"
LESSONS_MD = ROOT_DIR / "lessons.md"
ACTIONS_DIR = ROOT_DIR / "actions"

ID_RE = re.compile(r"^[a-z0-9][a-z0-9_-]{0,25}$")
BT = chr(96)
PHASES = ("pre-p1", "post-p1-pass", "post-p1", "post-p2", "post-p3", "pre-p4", "post-p4", "post-p5")
BATCH_PHASES = ("post-p3", "pre-p4", "post-p4")

NSCAD_REF_RE = re.compile(
    r"(?<![A-Za-z0-9_./-])nscad/([A-Za-z0-9_./-]+\.(?:hpp|h|cpp|c|cc|txt|md|cmake|sh)):(\d+)(?:-(\d+))?\b"
)
ACT_ID_RE = lib.ACT_ID_RE
PLAN_STATUS_RE = re.compile(r"Plan Status:\W*(DRAFT|APPROVED|COMPLETED)\b")
VERDICT_TOKEN_RE = re.compile(r"\b(VERIFIED|CONTRADICTED|INSUFFICIENT_EVIDENCE)\b")
PERMITTED_BULLET_RE = re.compile(r"^\s*(?:[-*]|\d+\.)\s+" + BT + r"(nscad/[^" + BT + r"\s]+)" + BT)
MD_LINK_RE = re.compile(r"(?<!!)\[[^\]]+\]\(([^)\n]+)\)")
REQUIRED_ACTION_COLUMNS = ("ID", "Kind", "Target", "Summary", "Source")
BINARY_MAGICS = {
    b"\x7fELF": "ELF",
    b"\xcf\xfa\xed\xfe": "Mach-O 64 (little endian)",
    b"\xfe\xed\xfa\xcf": "Mach-O 64 (big endian)",
    b"\xce\xfa\xed\xfe": "Mach-O 32 (little endian)",
    b"\xfe\xed\xfa\xce": "Mach-O 32 (big endian)",
    b"\xca\xfe\xba\xbe": "Mach-O universal / Java class",
}


class Report:
    def __init__(self, phase: str, unit: str) -> None:
        self.phase = phase
        self.unit = unit
        self.checks: list[dict[str, Any]] = []

    def add(self, name: str, ok: bool, detail: str = "") -> bool:
        self.checks.append({"name": name, "ok": bool(ok), "detail": detail})
        return bool(ok)

    @property
    def passed(self) -> bool:
        return all(c["ok"] for c in self.checks)


def summarize(items: list[str], limit: int = 8) -> str:
    if len(items) <= limit:
        return "; ".join(items)
    return "; ".join(items[:limit]) + f"; (+{len(items) - limit} more)"


def run(cmd: list[str], cwd: Path | None = None, env: dict[str, str] | None = None) -> tuple[int, str]:
    try:
        proc = subprocess.run(
            cmd,
            cwd=str(cwd or ROOT_DIR),
            env=env,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            errors="replace",
        )
    except OSError as exc:
        return 127, f"cannot run {cmd[0]}: {exc}"
    return proc.returncode, proc.stdout


def git(*args: str) -> tuple[int, str]:
    return run(["git", *args])


def rel(path: Path) -> str:
    try:
        return path.resolve().relative_to(ROOT_DIR.resolve()).as_posix()
    except ValueError:
        return str(path)


def resolve_arg_path(value: str) -> Path:
    p = Path(value)
    return p if p.is_absolute() else (ROOT_DIR / p)


def load_json(path: Path) -> Any:
    if not path.exists():
        print(f"Error: {path} not found.", file=sys.stderr)
        sys.exit(2)
    return json.loads(path.read_text(encoding="utf-8"))


def read_text(path: Path) -> str:
    return path.read_text(encoding="utf-8", errors="replace")


def is_nonempty(path: Path) -> bool:
    return path.is_file() and bool(read_text(path).strip())


def ascii_problems(path: Path) -> list[str]:
    """Same rule as verify_audit_units.check_ascii: no byte above 0x7E, no control byte except TAB."""
    problems: list[str] = []
    raw = path.read_bytes()
    for lineno, line in enumerate(raw.splitlines(), start=1):
        for b in line:
            if b < 0x20 and b != 0x09:
                problems.append(f"{rel(path)}:{lineno}: control byte 0x{b:02x}")
                break
            if b > 0x7E:
                problems.append(f"{rel(path)}:{lineno}: non-ASCII byte 0x{b:02x}")
                break
    return problems


def check_ascii_files(rep: Report, name: str, paths: list[Path]) -> None:
    problems: list[str] = []
    for p in paths:
        if p.is_file():
            problems.extend(ascii_problems(p))
    rep.add(name, not problems, summarize(problems) if problems else f"{len(paths)} file(s) pure ASCII")


_line_counts: dict[Path, int] = {}


def nscad_ref_problems(path: Path) -> tuple[int, list[str]]:
    """Validate every nscad/<path>:<line>[-<end>] reference in one markdown file."""
    problems: list[str] = []
    count = 0
    text = read_text(path)
    nscad_root = NSCAD_DIR.resolve()
    for lno, line in enumerate(text.splitlines(), start=1):
        for m in NSCAD_REF_RE.finditer(line):
            count += 1
            sub, s_txt, e_txt = m.group(1), m.group(2), m.group(3)
            disp = f"nscad/{sub}:{s_txt}" + (f"-{e_txt}" if e_txt else "")
            target = (NSCAD_DIR / sub).resolve()
            try:
                target.relative_to(nscad_root)
            except ValueError:
                problems.append(f"{rel(path)}:{lno}: ref escapes nscad/: {disp}")
                continue
            if not target.is_file():
                problems.append(f"{rel(path)}:{lno}: missing file {disp}")
                continue
            if target not in _line_counts:
                _line_counts[target] = len(read_text(target).splitlines())
            max_ln = _line_counts[target]
            s_ln = int(s_txt)
            e_ln = int(e_txt) if e_txt else s_ln
            if s_ln < 1 or e_ln < s_ln or e_ln > max_ln:
                problems.append(f"{rel(path)}:{lno}: line out of range {disp} (file has {max_ln} lines)")
    return count, problems


def check_refs(rep: Report, name: str, paths: list[Path]) -> None:
    total = 0
    problems: list[str] = []
    for p in paths:
        if p.is_file():
            n, probs = nscad_ref_problems(p)
            total += n
            problems.extend(probs)
    rep.add(name, not problems, summarize(problems) if problems else f"{total} reference(s) valid")


def section_lines(text: str, heading_prefix: str) -> list[str] | None:
    lines = text.splitlines()
    start: int | None = None
    for i, ln in enumerate(lines):
        if ln.startswith("## ") and ln[3:].strip().lower().startswith(heading_prefix.lower()):
            start = i + 1
            break
    if start is None:
        return None
    end = len(lines)
    for j in range(start, len(lines)):
        if lines[j].startswith("## "):
            end = j
            break
    return lines[start:end]


def permitted_files(text: str) -> list[str] | None:
    sec = section_lines(text, "Files Permitted to Edit")
    if sec is None:
        return None
    out: list[str] = []
    for ln in sec:
        m = PERMITTED_BULLET_RE.match(ln)
        if m:
            out.append(m.group(1).rstrip(".,;:"))
    return out


def plan_status(text: str) -> str | None:
    m = PLAN_STATUS_RE.search(text)
    return m.group(1) if m else None


def split_row(line: str) -> list[str]:
    s = line.strip()
    if s.startswith("|"):
        s = s[1:]
    if s.endswith("|") and not s.endswith("\\|"):
        s = s[:-1]
    return [c.strip().strip(BT + "*").strip() for c in re.split(r"(?<!\\)\|", s)]


def action_table_problems(text: str) -> tuple[list[str], int]:
    sec = section_lines(text, "Action Items")
    if sec is None:
        return ["missing '## Action Items' section"], 0
    rows = [ln for ln in sec if ln.strip().startswith("|")]
    if len(rows) < 2:
        return ["no Markdown table under '## Action Items'"], 0
    header = split_row(rows[0])
    problems: list[str] = []
    missing = [c for c in REQUIRED_ACTION_COLUMNS if c not in header]
    if missing:
        problems.append("missing column(s): " + ", ".join(missing))
    sep = rows[1].replace("|", "").replace(":", "").replace("-", "").strip()
    if sep:
        problems.append("second table row is not a separator row")
    data = rows[2:]
    for k, row in enumerate(data, start=1):
        cells = split_row(row)
        if len(cells) != len(header):
            problems.append(f"data row {k} has {len(cells)} cell(s), header has {len(header)}")
    return problems, len(data)


def strip_code(text: str) -> str:
    def blank(m: re.Match[str]) -> str:
        return "\n" * m.group(0).count("\n")

    cleaned = re.sub(BT * 3 + r"[\s\S]*?" + BT * 3, blank, text)
    return re.sub(BT + r"[^" + BT + r"\n]+" + BT, "", cleaned)


def link_problems(plan_text: str, plan_name: str) -> tuple[list[str], int]:
    problems: list[str] = []
    n = 0
    for lno, line in enumerate(strip_code(plan_text).splitlines(), start=1):
        for m in MD_LINK_RE.finditer(line):
            raw = m.group(1).strip()
            if raw.startswith(("http://", "https://", "mailto:", "#")):
                continue
            tgt = raw.split("#", 1)[0].strip()
            if not tgt:
                continue
            n += 1
            if not (ACTIONS_DIR / tgt).resolve().exists():
                problems.append(f"{plan_name}:{lno}: broken link ({tgt})")
    return problems, n


def find_unit(units: dict[str, Any], unit_id: str) -> dict[str, Any] | None:
    for key in ("vertical_units", "horizontal_units"):
        for u in units.get(key, []):
            if u.get("id") == unit_id:
                return u
    return None


def head_nscad_commit() -> str:
    rc, out = git("log", "-1", "--format=%h", "--", "nscad")
    return out.strip() if rc == 0 else ""


def same_commit(a: str | None, b: str | None) -> bool:
    if not a or not b:
        return False
    return a.startswith(b) or b.startswith(a)


def changed_nscad_files() -> tuple[list[str], list[str]]:
    """Return (all changed paths incl. deleted, existing changed paths) under nscad/."""
    rc, out = git("status", "--porcelain=v1", "-z", "--untracked-files=all", "--", "nscad")
    if rc != 0:
        return [], []
    parts = out.split("\0")
    changed: list[str] = []
    i = 0
    while i < len(parts):
        entry = parts[i]
        i += 1
        if len(entry) < 4:
            continue
        xy, path = entry[:2], entry[3:]
        changed.append(path)
        if "R" in xy or "C" in xy:
            i += 1
        # a rename lists the new path first, then the old path; old path is dropped above
    existing = [p for p in changed if (ROOT_DIR / p).is_file()]
    return changed, existing


# ----------------------------------------------------------------------------
# Phase gates
# ----------------------------------------------------------------------------

def gate_pre_p1(rep: Report, a: argparse.Namespace) -> None:
    units = load_json(UNITS_JSON)
    unit = find_unit(units, a.unit_id)
    rep.add("unit in audits/units.json", unit is not None,
            f"found '{a.unit_id}'" if unit else f"'{a.unit_id}' not in vertical_units or horizontal_units")

    rc, out = run([sys.executable, str(ROOT_DIR / "scripts" / "verify_audit_units.py"), "--unit", a.unit_id])
    rep.add("verify_audit_units.py --unit", rc == 0, "exit 0" if rc == 0 else f"exit {rc}: " + summarize(out.strip().splitlines()[-4:]))

    rc, out = git("status", "--short")
    dirty = [ln for ln in out.splitlines() if ln.strip()]
    rep.add("git status --short clean", rc == 0 and not dirty,
            "clean" if rc == 0 and not dirty else summarize(dirty))

    index = load_json(INDEX_JSON)
    idx_commit = index.get("source_commit")
    head = head_nscad_commit()
    rep.add("codebase_index.json source_commit == nscad HEAD", same_commit(idx_commit, head),
            f"index={idx_commit} nscad_head={head}")

    if LESSONS_MD.is_file():
        probs = ascii_problems(LESSONS_MD)
        rep.add("lessons.md exists and is pure ASCII", not probs, summarize(probs) if probs else "ok")
    else:
        rep.add("lessons.md exists and is pure ASCII", False, "lessons.md missing")


def gate_post_p1(rep: Report, a: argparse.Namespace) -> None:
    adir = resolve_arg_path(a.audit_dir) if a.audit_dir else Path("/tmp/nscad-audit") / a.unit_id
    if not rep.add("audit dir exists", adir.is_dir(), str(adir)):
        return
    names = ("internal.md", "research.md", "reproduce.md")
    bad = [n for n in names if not is_nonempty(adir / n)]
    rep.add("internal.md, research.md, reproduce.md exist and are non-empty", not bad,
            "ok" if not bad else "missing or empty: " + ", ".join(bad))
    check_ascii_files(rep, "all .md files in audit dir are pure ASCII", sorted(adir.rglob("*.md")))
    ref_files = [adir / "internal.md", adir / "reproduce.md"]
    if staged_audit(adir):
        ref_files.extend(evc.pass_report_files(adir))
    check_refs(rep, "nscad refs in internal.md, reproduce.md and pass reports resolve", ref_files)
    found: list[str] = []
    for f in sorted(adir.rglob("*")):
        if f.is_file() and not f.is_symlink():
            with f.open("rb") as fh:
                magic = fh.read(4)
            if magic in BINARY_MAGICS:
                found.append(f"{f.relative_to(adir).as_posix()} ({BINARY_MAGICS[magic]})")
    rep.add("no compiled binaries in audit dir", not found, summarize(found) if found else "none")

    ctx = audit_ctx(adir, a.unit_id)
    sets = check_evidence_sets(rep, ctx)
    probs = evc.manifest_problems(ctx, sets, adir / "reproduce.md")
    rep.add("reproduce.md lists every evidence set", not probs,
            summarize(probs, 40) if probs else f"{len(sets)} set(s) listed")
    if (adir / "internal.md").is_file():
        _, probs, claims = evc.check_internal(ctx, read_text(adir / "internal.md"))
        rep.add("internal.md claim blocks carry valid evidence tags", not probs,
                summarize(probs, 40) if probs else f"{claims} claim block(s) ok")
    check_rerun(rep, ctx, sets)
    if staged_audit(adir):
        staged_post_p1(rep, adir, a.unit_id)


def audit_ctx(adir: Path, unit_id: str) -> evc.Ctx:
    return evc.Ctx(ROOT_DIR, adir, base_commit=head_nscad_commit(),
                   prefixes=(str(adir), f"/tmp/nscad-audit/{unit_id}"))


def check_evidence_sets(rep: Report, ctx: evc.Ctx) -> list[evc.EvSet]:
    ev = ctx.report_dir / "evidence"
    if not rep.add("evidence/ folder exists", ev.is_dir(), str(ev)):
        return []
    sets, probs = evc.evidence_sets(ctx)
    rep.add("evidence sets complete, headers name nscad HEAD, sources match sha256", not probs,
            summarize(probs, 40) if probs else f"{len(sets)} set(s) ok")
    return sets


def check_rerun(rep: Report, ctx: evc.Ctx, sets: list[evc.EvSet]) -> None:
    probes = [s for s in sets if s.kind == "probe"]
    probs = evc.rerun_probe_problems(ctx, probes)
    rep.add("run_probe.py re-run reproduces every evidence output body", not probs,
            summarize(probs, 40) if probs else f"{len(probes)} probe(s) byte-identical")
    reds = [s for s in sets if s.kind == "red"]
    red_probs = evc.rerun_red_problems(ctx, reds)
    rep.add("run_red_test.py re-run reproduces every red-test result table and verdict", not red_probs,
            summarize(red_probs, 40) if red_probs else f"{len(reds)} red-test set(s) identical")
    oracles = evc.oracle_sets(ctx)
    oprobs = evc.rerun_oracle_problems(ctx)
    rep.add("ref_oracle.py re-run reproduces every .ref.txt evidence file", not oprobs,
            summarize(oprobs, 40) if oprobs else f"{len(oracles)} oracle file(s) byte-identical")


def gate_post_p2(rep: Report, a: argparse.Namespace) -> None:
    adir = resolve_arg_path(a.audit_dir) if a.audit_dir else Path("/tmp/nscad-audit") / a.unit_id
    if not rep.add("audit dir exists", adir.is_dir(), str(adir)):
        return
    names = ("verify.md", "verdict.md")
    bad = [n for n in names if not is_nonempty(adir / n)]
    rep.add("verify.md and verdict.md exist and are non-empty", not bad,
            "ok" if not bad else "missing or empty: " + ", ".join(bad))
    check_ascii_files(rep, "verify.md and verdict.md are pure ASCII", [adir / n for n in names])
    verify = adir / "verify.md"
    if verify.is_file():
        tokens = sorted(set(VERDICT_TOKEN_RE.findall(read_text(verify))))
        rep.add("verify.md has a verdict token", bool(tokens),
                ", ".join(tokens) if tokens else "none of VERIFIED, CONTRADICTED, INSUFFICIENT_EVIDENCE")
    else:
        rep.add("verify.md has a verdict token", False, "verify.md missing")
    verdict = adir / "verdict.md"
    if verdict.is_file():
        probs, rows = action_table_problems(read_text(verdict))
        rep.add("verdict.md Action Items table", not probs,
                summarize(probs) if probs else f"columns ok, {rows} data row(s)")
    else:
        rep.add("verdict.md Action Items table", False, "verdict.md missing")
    check_refs(rep, "nscad refs in verify.md and verdict.md resolve", [verify, verdict])

    ctx = audit_ctx(adir, a.unit_id)
    sets = check_evidence_sets(rep, ctx)
    reports: dict[str, list[evc.Tag]] = {}
    for name, fn in (("internal.md", evc.check_internal), ("verify.md", evc.check_verify),
                     ("verdict.md", evc.check_verdict)):
        f = adir / name
        if not f.is_file():
            continue
        tags, probs, claims = fn(ctx, read_text(f))
        reports[name] = tags
        if name != "internal.md":
            rep.add(f"{name} claims carry valid evidence tags", not probs,
                    summarize(probs, 40) if probs else f"{claims} claim(s) ok")
    if "internal.md" in reports and "verify.md" in reports:
        internal_tags = list(reports["internal.md"])
        for pf in evc.pass_report_files(adir):
            ptags, _ = evc.doc_tags(ctx, read_text(pf), pf.relative_to(adir).as_posix())
            internal_tags.extend(ptags)
        probs = evc.independence_problems(ctx, internal_tags, reports["verify.md"])
        rep.add("verifier probe drivers differ from the internal auditor's", not probs,
                summarize(probs, 40) if probs else "no shared driver sha256")
    check_rerun(rep, ctx, sets)
    if staged_audit(adir):
        staged_post_p2(rep, adir)


def gate_post_p3(rep: Report, a: argparse.Namespace) -> None:
    plan_dir = resolve_arg_path(a.plan_dir) if a.plan_dir else Path("/tmp/nscad-plan") / f"{a.unit_id}-{a.batch}"
    archived = bool(a.plan_file and not a.plan_dir)
    review: Path | None = None
    versions: list[tuple[int, Path, Path]] = []
    if archived:
        plan = resolve_arg_path(a.plan_file)
        rep.add("plan file exists and is non-empty", is_nonempty(plan), str(plan))
        check_ascii_files(rep, "plan file is pure ASCII", [plan] if plan.is_file() else [])
        rep.add("plan versions and review binding", True, "skipped (--plan-file without --plan-dir, archived plan)")
    else:
        versions, vprobs = evc.plan_versions(plan_dir)
        rep.add("plan-vN.md / plan-review-vN.md versions, verdicts and PLAN-SHA256 binding", not vprobs,
                summarize(vprobs) if vprobs else f"{len(versions)} version(s), plan-v{len(versions)}.md PASS")
        if not versions:
            return
        _, plan, review = versions[-1]
        rep.add("latest plan and review are non-empty", is_nonempty(plan) and is_nonempty(review),
                f"{plan.name}, {review.name}")
        check_ascii_files(rep, "plan and review files are pure ASCII", [p for v in versions for p in v[1:]])

    if not plan.is_file():
        return
    text = read_text(plan)
    files = permitted_files(text)
    if files is None:
        rep.add("Files Permitted to Edit section", False, "section missing")
    elif len(files) >= 1:
        rep.add("Files Permitted to Edit section", True, f"{len(files)} nscad/ path(s)")
    else:
        noop_dir = plan_dir if plan_dir is not None else (plan.parent / f"{plan.stem}-history")
        noop_ctx = evc.Ctx(
            ROOT_DIR,
            noop_dir,
            base_commit=head_nscad_commit(),
            prefixes=(str(noop_dir), f"/tmp/nscad-plan/{a.unit_id}-{a.batch}"),
        )
        noop_ok, noop_msg = plan_schema.allows_noop_test_gap(noop_ctx, text, plan.name)
        rep.add(
            "Files Permitted to Edit section",
            noop_ok,
            f"0 nscad/ path(s) ({noop_msg})" if noop_ok else noop_msg,
        )
    st = plan_status(text)
    rep.add("Plan Status line", st is not None, st or "no 'Plan Status:' with DRAFT, APPROVED or COMPLETED")

    ids = sorted(set(ACT_ID_RE.findall(text)))
    backlog_ids = set(ACT_ID_RE.findall(read_text(BACKLOG_MD))) if BACKLOG_MD.is_file() else set()
    missing = [i for i in ids if i not in backlog_ids]
    rep.add("ACT ids exist in actions/backlog.md", bool(ids) and not missing,
            f"{len(ids)} id(s) all in backlog" if ids and not missing
            else ("no ACT id found in plan" if not ids else "not in backlog: " + summarize(missing)))
    probs = evc.proposed_problems(text, plan.name)
    rep.add("PROPOSED:ACT- ids only in Included? = No rows or Proposed Backlog Additions", not probs,
            summarize(probs) if probs else f"{len(lib.PROPOSED_ACT_RE.findall(text))} proposed id(s) ok")
    probs, n = link_problems(text, plan.name)
    rep.add("relative links resolve from actions/", not probs,
            summarize(probs) if probs else f"{n} link(s) ok")
    if archived or review is None:
        return

    check_refs(rep, "nscad refs in plan and review resolve", [plan, review])
    ctx = evc.Ctx(ROOT_DIR, plan_dir, base_commit=head_nscad_commit(),
                  prefixes=(str(plan_dir), f"/tmp/nscad-plan/{a.unit_id}-{a.batch}"))
    sets = check_evidence_sets(rep, ctx)
    v2 = plan_schema.is_plan_v2_schema(text)
    if v2:
        _, probs, claims = evc.check_plan(ctx, text, plan.name, run_v2=False)
    else:
        _, probs, claims = evc.check_plan(ctx, text, plan.name)
    rep.add(f"{plan.name} Q1-Q3 evidence tags, new tests RED on base, Q5 code equals red-run overlay", not probs,
            summarize(probs, 40) if probs else f"{claims} claim block(s) ok, {len(evc.new_test_names(text))} new test(s) ok")
    if v2:
        wl_probs = plan_schema.validate_plan_dir_whitelist(plan_dir, label=plan.name)
        rep.add(
            f"{plan.name} plan folder whitelist (top-level, dryrun/, evidence/ sets)",
            not wl_probs,
            summarize(wl_probs, 40) if wl_probs else "clean",
        )
        ops, q5_probs = plan_schema.validate_q5_ops(ctx, text, plan.name, permitted=files)
        rep.add(f"{plan.name} plan-v2-schema Q5 4-op edit blocks", not q5_probs,
                summarize(q5_probs, 40) if q5_probs else f"{len(ops)} op(s) ok")
        if plan_schema.is_pure_test_gap_plan(ROOT_DIR, text, plan.name):
            tg_probs = plan_schema.validate_test_gap_closure(ctx, text, plan.name)
            rep.add(
                f"{plan.name} post-Q5 TEST_GAP remaining_gaps closure",
                not tg_probs,
                summarize(tg_probs, 40) if tg_probs else "0 remaining unpinned gap(s)",
            )
        cov_stats, cov_probs = plan_schema.validate_prep_coverage(ctx, text, plan.name, permitted=files)
        prep_obj, _, _ = plan_schema.load_prep_json(ctx, plan.name)
        q3_slice_probs = plan_schema.validate_q3_source_slices(ctx, text, plan.name, prep=prep_obj)
        cov_probs = list(cov_probs) + list(q3_slice_probs)
        rep.add(
            f"{plan.name} plan-prep coverage (callers, tests, constants, verdict hits, undocumented contracts)",
            not cov_probs,
            summarize(cov_probs, 40) if cov_probs else (
                f"callers={cov_stats.get('callers', 0)} tests={cov_stats.get('tests', 0)} "
                f"consts={cov_stats.get('constants', 0)} verdict_hits={cov_stats.get('verdict_hits', 0)} "
                f"undoc={cov_stats.get('undoc', 0)} ok"
            ),
        )
        if plan_schema.is_revision_plan(plan.name):
            fcount, fprobs = plan_schema.validate_fixes_applied(ctx, text, plan.name)
            rep.add(
                f"{plan.name} prior review-fixes applied",
                not fprobs,
                summarize(fprobs, 40) if fprobs else f"{fcount} fix(es) verified",
            )
        all_rf_probs: list[str] = []
        for _, _, rv_path in versions:
            _, rfp = plan_schema.validate_review_fixes_json(plan_dir, read_text(rv_path), rv_path.name)
            all_rf_probs.extend(rfp)
        rep.add(
            "review-fixes-vN.json schema for plan-v2-schema reviews",
            not all_rf_probs,
            summarize(all_rf_probs, 40) if all_rf_probs else f"{len(versions)} review(s) ok",
        )
        if plan_schema.is_revision_plan(plan.name) or any(
            ln.startswith("## ") and ln[3:].strip().lower().startswith("residue grep")
            for ln in text.splitlines()
        ):
            rcount, rprobs = plan_schema.validate_residue_grep(text, plan.name)
            rep.add(f"{plan.name} Residue grep", not rprobs,
                    summarize(rprobs, 40) if rprobs else f"{rcount} pattern(s), 0 stale hits")
    _, probs, claims = evc.check_review(ctx, read_text(review), review.name)
    rep.add(f"{review.name} findings carry valid evidence tags", not probs,
            summarize(probs, 40) if probs else f"{claims} finding block(s) ok")
    check_rerun(rep, ctx, sets)


def resolve_plan_file(a: argparse.Namespace) -> Path:
    if a.plan_file:
        return resolve_arg_path(a.plan_file)
    return ACTIONS_DIR / f"plan-{a.unit_id}-{a.batch}.md"


def gate_pre_p4(rep: Report, a: argparse.Namespace) -> None:
    plan = resolve_plan_file(a)
    if not rep.add("plan file exists", plan.is_file(), rel(plan)):
        return
    check_ascii_files(rep, "plan file is pure ASCII", [plan])
    st = plan_status(read_text(plan))
    rep.add("Plan Status is APPROVED", st == "APPROVED", f"status: {st}")
    rc, out = git("status", "--short", "nscad")
    dirty = [ln for ln in out.splitlines() if ln.strip()]
    rep.add("git status --short nscad is empty", rc == 0 and not dirty,
            "clean" if rc == 0 and not dirty else summarize(dirty))


def under_permitted(path: str, permitted: list[str]) -> bool:
    for p in permitted:
        if p.endswith("/"):
            if path.startswith(p):
                return True
        elif path == p:
            return True
    return False


ANSI_RE = re.compile(r"\x1b\[[0-9;?]*[A-Za-z]")


def strip_ansi(text: str) -> str:
    return ANSI_RE.sub("", text)


def parse_kernel_tests_summary(text: str) -> tuple[int, int, int] | None:
    """Parse (total, passed, failed) from kernel_tests stdout, ignoring ANSI color codes."""
    clean = strip_ansi(text)
    m = re.search(r"Total Tests:\s*(\d+)\s*\|\s*Passed:\s*(\d+)\s*\|\s*Failed:\s*(\d+)", clean)
    if not m:
        return None
    return int(m.group(1)), int(m.group(2)), int(m.group(3))


def verify_nscad_matches_approved_plan(
    root: Path,
    plan_path: Path,
    changed_files: list[str],
    base_commit: str | None = None,
) -> tuple[bool, str]:
    """On plan-v2-schema plans, verify working nscad/ equals apply_q5_ops() on the base commit."""
    import plan_schema
    import run_plan_dryrun

    plan_text = read_text(plan_path)
    if not plan_schema.is_plan_v2_schema(plan_text):
        return True, "pre-v2 plan (skipped)"
    commit = base_commit or head_nscad_commit()
    if not commit:
        return False, "cannot determine nscad base commit"
    tmp = Path(tempfile.mkdtemp(prefix="nscad-gate-p4-eq-", dir="/tmp"))
    try:
        run_plan_dryrun.extract_nscad(root, commit, tmp)
        touched, probs = run_plan_dryrun.apply_q5_ops(tmp, plan_text, label=plan_path.name)
        if probs:
            return False, "failed to apply approved plan to base commit: " + summarize(probs, 5)
        want_set = set(touched)
        got_set = set(changed_files)
        if want_set != got_set:
            extra = sorted(got_set - want_set)
            missing = sorted(want_set - got_set)
            parts = []
            if extra:
                parts.append("extra=" + ",".join(extra))
            if missing:
                parts.append("missing=" + ",".join(missing))
            return False, "changed nscad/ file set differs from approved plan (" + "; ".join(parts) + ")"
        diffs: list[str] = []
        for rel_p in sorted(want_set):
            real_f = root / rel_p
            exp_f = tmp / rel_p
            if not real_f.is_file() or real_f.read_bytes() != exp_f.read_bytes():
                diffs.append(rel_p)
        if diffs:
            return False, "nscad/ content differs from approved plan Q5 apply: " + ", ".join(diffs)
        return True, f"{len(touched)} file(s) match approved plan byte-for-byte"
    except Exception as exc:
        return False, f"plan equality check failed: {exc}"
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def gate_post_p4(rep: Report, a: argparse.Namespace) -> None:
    plan = resolve_plan_file(a)
    permitted: list[str] = []
    if rep.add("plan file exists", plan.is_file(), rel(plan)):
        pf = permitted_files(read_text(plan))
        if pf is None:
            rep.add("Files Permitted to Edit section", False, "section missing")
        else:
            rep.add("Files Permitted to Edit section", True, f"{len(pf)} nscad/ path(s)")
            permitted = pf

    changed, existing = changed_nscad_files()
    outside = [p for p in changed if not under_permitted(p, permitted)]
    rep.add("every changed nscad/ file is permitted by the plan", not outside,
            summarize(outside) if outside else f"{len(changed)} changed file(s)")
    rep.add("at least one nscad/ file changed (or empty plan)", bool(changed) or not permitted,
            f"{len(changed)} changed" if changed else "no changed nscad/ file but plan permits edits")
    if plan.is_file():
        eq_ok, eq_detail = verify_nscad_matches_approved_plan(ROOT_DIR, plan, changed)
        rep.add("nscad/ equals approved plan Q5 apply on base tree", eq_ok, eq_detail)
    check_ascii_files(rep, "changed nscad/ files are pure ASCII", [ROOT_DIR / p for p in existing])

    rc, out = git("diff", "--check")
    rep.add("git diff --check", rc == 0, "clean" if rc == 0 else summarize(out.strip().splitlines()))
    if os.environ.get("NSCAD_SKIP_RECURSIVE_UNITTEST") == "1":
        rep.add("scripts/tests full unittest suite", True, "skipped (recursive unittest guard)")
    else:
        ut_env = dict(os.environ)
        ut_env["NSCAD_SKIP_RECURSIVE_UNITTEST"] = "1"
        ut_rc, ut_out = run(
            [sys.executable, "-m", "unittest", "discover", "-s", "scripts/tests"],
            env=ut_env,
        )
        ut_tail = [ln.strip() for ln in ut_out.strip().splitlines() if ln.strip()][-3:]
        rep.add("scripts/tests full unittest suite", ut_rc == 0, summarize(ut_tail))

    build_dir = NSCAD_DIR / "build"
    rep.add("no nscad/build directory", not build_dir.exists(), "absent" if not build_dir.exists() else str(build_dir))
    stale = Path("/tmp") / f"nscad-phase4-{a.unit_id}"
    rep.add(f"/tmp/nscad-phase4-{a.unit_id} removed", not stale.exists(), "absent" if not stale.exists() else str(stale))

    if a.skip_build:
        rep.add("fresh Release build and ctest", True, "skipped (--skip-build)")
        return
    out_dir = Path("/tmp") / f"nscad-gate-p4-{a.unit_id}"
    try:
        if out_dir.exists():
            shutil.rmtree(out_dir)
        rc, out = run(["cmake", "-S", "nscad", "-B", str(out_dir),
                       "-DCMAKE_BUILD_TYPE=Release", "-DNSCAD_BUILD_TESTS=ON"])
        if not rep.add("cmake configure", rc == 0, "exit 0" if rc == 0 else f"exit {rc}: " + summarize(out.strip().splitlines()[-4:])):
            return
        rc, out = run(["cmake", "--build", str(out_dir), "-j", "8"])
        if not rep.add("cmake --build", rc == 0, "exit 0" if rc == 0 else f"exit {rc}: " + summarize(out.strip().splitlines()[-4:])):
            return
        warns = [ln.strip() for ln in out.splitlines() if "warning:" in ln]
        rep.add("0 compiler warnings", not warns, "0" if not warns else f"{len(warns)}: " + summarize(warns, 3))
        rc, out = run(["ctest", "--output-on-failure"], cwd=out_dir)
        tail = [ln for ln in out.strip().splitlines() if ln.strip()][-3:]
        rep.add("ctest --output-on-failure", rc == 0, summarize(tail))
        kt_bin = next(
            (p for p in [out_dir / "kernel_tests", out_dir / "tests" / "kernel_tests",
                         *sorted(out_dir.rglob("kernel_tests"))]
             if p.is_file() and os.access(p, os.X_OK)),
            None,
        )
        if kt_bin is None:
            rep.add("kernel_tests", False, f"kernel_tests binary not found under {out_dir}")
        else:
            kt_rc, kt_out = run([str(kt_bin)], cwd=out_dir)
            parsed = parse_kernel_tests_summary(kt_out)
            if parsed is not None:
                total, passed, failed = parsed
                detail = f"Total Tests: {total} | Passed: {passed} | Failed: {failed}"
                rep.add("kernel_tests", kt_rc == 0 and total > 0 and failed == 0, detail)
            else:
                kt_tail = [strip_ansi(ln).strip() for ln in kt_out.splitlines() if strip_ansi(ln).strip()][-3:]
                rep.add("kernel_tests", False, f"exit {kt_rc}; summary line missing: " + summarize(kt_tail))
    finally:
        if out_dir.exists():
            shutil.rmtree(out_dir, ignore_errors=True)


def gate_post_p5(rep: Report, a: argparse.Namespace) -> None:
    rc, out = run([sys.executable, str(ROOT_DIR / "scripts" / "lint_wiki.py"), "--strict"])
    tail = [ln for ln in out.strip().splitlines() if ln.strip()][-3:]
    rep.add("lint_wiki.py --strict", rc == 0, summarize(tail))
    rc, out = run([sys.executable, str(ROOT_DIR / "scripts" / "verify_audit_units.py")])
    tail = [ln for ln in out.strip().splitlines() if ln.strip()][-2:]
    rep.add("verify_audit_units.py", rc == 0, summarize(tail))

    units = load_json(UNITS_JSON)
    index = load_json(INDEX_JSON)
    head = head_nscad_commit()
    u_commit, i_commit = units.get("source_commit"), index.get("source_commit")
    rep.add("units.json == codebase_index.json == nscad HEAD",
            same_commit(u_commit, i_commit) and same_commit(i_commit, head),
            f"units={u_commit} index={i_commit} nscad_head={head}")

    unit = find_unit(units, a.unit_id)
    status = str(unit.get("status", "")) if unit else ""
    rep.add("unit status starts with 'AUDITED ('", unit is not None and status.startswith("AUDITED ("),
            f"status: {status!r}" if unit else f"'{a.unit_id}' not in units.json")

    if LESSONS_MD.is_file():
        probs = ascii_problems(LESSONS_MD)
        rep.add("lessons.md is pure ASCII", not probs, summarize(probs) if probs else "ok")
        l_text = LESSONS_MD.read_text(encoding="utf-8", errors="replace")
        fm_m = re.match(r"^---\n(.*?)\n---", l_text, re.S)
        l_commit = None
        if fm_m:
            cm = re.search(r'^source_commit:\s*"?([0-9a-f]+)"?\s*$', fm_m.group(1), re.M)
            if cm:
                l_commit = cm.group(1)
        rep.add(
            "lessons.md source_commit == nscad HEAD",
            same_commit(l_commit, head),
            f"lessons={l_commit} nscad_head={head}",
        )
        ec_rc, ec_out = run([sys.executable, str(ROOT_DIR / "scripts" / "evidence_check.py"), "--lessons"])
        ec_lines = [ln.strip() for ln in ec_out.strip().splitlines() if ln.strip()]
        rep.add("evidence_check.py --lessons", ec_rc == 0, summarize(ec_lines[-4:]))
        p5_probs = evc.phase5_close_problems(ROOT_DIR, a.unit_id)
        rep.add(
            "Phase 5 Tree/card preserve closed header keep classes",
            not p5_probs,
            summarize(p5_probs) if p5_probs else "ok",
        )
    else:
        rep.add("lessons.md is pure ASCII", False, "lessons.md missing")
        rep.add("lessons.md source_commit == nscad HEAD", False, "lessons.md missing")
        rep.add("evidence_check.py --lessons", False, "lessons.md missing")
    rc, out = git("diff", "--check")
    rep.add("git diff --check", rc == 0, "clean" if rc == 0 else summarize(out.strip().splitlines()))
    if os.environ.get("NSCAD_SKIP_RECURSIVE_UNITTEST") == "1":
        rep.add("scripts/tests full unittest suite", True, "skipped (recursive unittest guard)")
    else:
        ut_env = dict(os.environ)
        ut_env["NSCAD_SKIP_RECURSIVE_UNITTEST"] = "1"
        ut_rc, ut_out = run(
            [sys.executable, "-m", "unittest", "discover", "-s", "scripts/tests"],
            env=ut_env,
        )
        ut_tail = [ln.strip() for ln in ut_out.strip().splitlines() if ln.strip()][-3:]
        rep.add("scripts/tests full unittest suite", ut_rc == 0, summarize(ut_tail))


# ---------------------------------------------------------------------------
# Staged internal audit: post-p1-pass and the staged checks of post-p1 / post-p2
# ---------------------------------------------------------------------------

STAGE_PASS = "post-p1-pass"
LIST_OF_PASS = {"oracle-math": "ORACLE", "siblings": "SIBLINGS", "helpers": "HELPER", "lessons": "LESSONS",
                "existing-tests": "TESTS", "caller-impact": "CALLER"}
CELL_ROW_RE = re.compile(r"(?<![A-Za-z0-9_.])(F[0-9]+(?:\.[A-Za-z0-9_]+)?\.C[0-9]+)(?![A-Za-z0-9_])")
ARG_C1213_RE = re.compile(r"^F[0-9]+\.[A-Za-z0-9_]+\.C1[23]$")
NAJ_REASON_RE = re.compile(r"NA_JUSTIFIED\s*\(([^)]*\S[^)]*)\)")


def _tsv(path: Path) -> list[dict[str, str]]:
    lines = path.read_text(encoding="utf-8").splitlines()
    head = lines[0].split("\t")
    return [dict(zip(head, ln.split("\t"))) for ln in lines[1:] if ln.strip()]


def _stage_mod():
    import audit_stage  # noqa: E402
    return audit_stage


def _row_has_tag(line: str) -> bool:
    return bool(re.search(r"EV:(MEASURED|SOURCE|REFERENCE|PROPERTY|CELL)\b", line))


def probe_batch_problems(adir: Path, k: int) -> list[str]:
    probs: list[str] = []
    tables = adir / "tables"
    batches = _tsv(tables / "batches.tsv")
    cells = _tsv(tables / "cells.tsv")
    brow = [b for b in batches if b["batch"] == str(k)]
    if not brow:
        return [f"batch {k} is not in tables/batches.tsv"]
    fids = set(brow[0]["function_ids"].split(","))
    want = {c["cell_id"]: c["status"] for c in cells if c["cell_id"].split(".")[0] in fids}
    path = adir / "passes" / "probe-matrix" / f"b{k}" / "cells.md"
    if not path.is_file():
        return [f"{path.relative_to(adir).as_posix()} missing"]
    label = path.relative_to(adir).as_posix()
    seen: dict[str, int] = {}
    for lno, ln in enumerate(path.read_text(encoding="utf-8").splitlines(), start=1):
        s = ln.strip()
        if not s.startswith("|"):
            continue
        ids = CELL_ROW_RE.findall(s)
        if not ids:
            continue
        cid = ids[0]
        where = f"{label}:{lno}"
        if ARG_C1213_RE.match(cid):
            probs.append(f"{where}: {cid}: classes 12 and 13 exist only in the function table (F<nn>.C12 / F<nn>.C13)")
            continue
        seen[cid] = seen.get(cid, 0) + 1
        if cid not in want:
            probs.append(f"{where}: {cid} is not a cell of batch {k}")
            continue
        status = want[cid]
        is_naj = "NA_JUSTIFIED" in s
        if status == "NA_SCRIPT":
            if "NA_SCRIPT" not in s or is_naj:
                probs.append(f"{where}: {cid} is NA_SCRIPT in cells.tsv and must be reported as NA_SCRIPT")
            row_state = "NA_SCRIPT"
        else:
            if "NA_SCRIPT" in s:
                probs.append(f"{where}: {cid} is ACTIVE in cells.tsv but reported NA_SCRIPT")
            if is_naj:
                row_state = "NA_JUSTIFIED"
                if not NAJ_REASON_RE.search(s):
                    probs.append(f"{where}: {cid}: NA_JUSTIFIED needs a reason in parentheses")
                if not re.search(r"EV:SOURCE\s+nscad/", s):
                    probs.append(f"{where}: {cid}: NA_JUSTIFIED needs EV:SOURCE nscad/...")
            else:
                row_state = "ACTIVE"
                if "EV:CELL" not in s and not re.search(r"EV:SOURCE\s+nscad/", s):
                    probs.append(f"{where}: {cid}: ACTIVE cell needs EV:CELL or a justified source")
        probs.extend(f"{where}: {p}" if not p.startswith(where) else p
                     for p in evc.contract_row_problems(s, label, lno))
        m = re.search(r"CONTRACT=([A-Za-z_]+)", s)
        if m and m.group(1) == "NA" and row_state == "ACTIVE":
            if not any("CONTRACT=NA" in p for p in probs[-3:]):
                probs.append(f"{where}: {cid}: CONTRACT=NA is not allowed on a measured ACTIVE cell")
        if row_state == "ACTIVE" and C12_ID_RE.match(cid):
            crow = next((c for c in cells if c["cell_id"] == cid), {})
            probs.extend(c12_row_problems(adir, cid, s, crow, where))
        elif row_state == "ACTIVE" and cid.endswith(".C11"):
            crow = next((c for c in cells if c["cell_id"] == cid), {})
            probs.extend(c11_parallel_container_problems(adir, cid, s, crow, where))
        elif row_state == "ACTIVE" and cid.endswith(".C10"):
            crow = next((c for c in cells if c["cell_id"] == cid), {})
            probs.extend(c10_threshold_straddle_problems(adir, cid, s, crow, where))
    for cid in sorted(want):
        n = seen.get(cid, 0)
        if n == 0:
            probs.append(f"{label}: {cid} is missing")
        elif n > 1:
            probs.append(f"{label}: {cid} appears {n} times")
    return probs



# ---------------------------------------------------------------------------
# C1 (NaN) / C2 (+/-Inf) mechanical checks on the probe-matrix CELL lines
# ---------------------------------------------------------------------------

C12_ID_RE = re.compile(r"^(F[0-9]+)\.([A-Za-z0-9_]+)\.C([12])$")
EV_CELL_ANY_RE = re.compile(r"EV:CELL[ \t]+(F[0-9]+(?:\.[A-Za-z0-9_]+)?\.C[0-9]+)[ \t]+(evidence/[A-Za-z0-9_./-]+)")
TOKEN_RE = re.compile(r"^([A-Za-z_][A-Za-z0-9_]*)=(\S+)$")
COUNT_KEY_RE = re.compile(r"^(?:(.+)_)?in_n$")
RESULT_SUFFIX_RE = re.compile(r"_(hit|empty|out[A-Za-z0-9_]*)$")
DRIVE_RESULT_RE = re.compile(r"^(?:val|nan_.+|pinf(?:_.+)?|ninf(?:_.+)?)_(hit|empty)$")
ALT_NA_RE = re.compile(r"(?:^|[\s;,(])([A-Za-z_][A-Za-z0-9_]*)_NA_JUSTIFIED\b")

_LEAF_CACHE: dict[str, Any] = {}


def _leaf_solver():
    import nscad_type_leaves as tl  # noqa: E402
    key = str(ROOT_DIR)
    if key not in _LEAF_CACHE:
        index = load_json(ROOT_DIR / "wiki" / "_generated" / "codebase_index.json")
        classes = load_json(ROOT_DIR / "packs" / "nscad" / "classes.json")
        _LEAF_CACHE[key] = tl.Solver(index.get("types", []), classes)
    return _LEAF_CACHE[key]


def _num_class(v: str) -> str:
    s = v.strip().lower()
    if s in ("nan", "+nan", "-nan") or s.startswith("nan(") or s.startswith("+nan(") or s.startswith("-nan("):
        return "nan"
    if s in ("inf", "+inf", "infinity", "+infinity"):
        return "+inf"
    if s in ("-inf", "-infinity"):
        return "-inf"
    try:
        x = float(s)
    except ValueError:
        return "bad"
    if x != x:
        return "nan"
    if x == float("inf"):
        return "+inf"
    if x == float("-inf"):
        return "-inf"
    return "finite"


def _parse_cell_tokens(line: str, cid: str) -> tuple[dict[str, str], list[str]]:
    rest = line[len("CELL " + cid):].strip()
    toks: dict[str, str] = {}
    bad: list[str] = []
    for t in rest.split(" "):
        if not t:
            continue
        m = TOKEN_RE.match(t)
        if not m:
            bad.append(t)
            continue
        toks[m.group(1)] = m.group(2)
    return toks, bad


def _counts(toks: dict[str, str]) -> tuple[dict[str, int], list[str]]:
    counts: dict[str, int] = {}
    probs: list[str] = []
    for k, v in toks.items():
        m = COUNT_KEY_RE.match(k)
        if not m:
            continue
        if not re.fullmatch(r"[0-9]+", v) or int(v) < 1:
            probs.append(f"{k}={v} must be an integer >= 1")
            continue
        counts[k] = int(v)
    return counts, probs


def _shape_leaves(shape: dict[str, Any], counts: dict[str, int], probs: list[str], where: str,
                  prefix: str = "") -> list[str]:
    """Canonical leaf names of a shape: fixed leaves plus dynamic parts expanded by in_n."""
    import nscad_type_leaves as tl  # noqa: E402
    out: list[str] = []
    for x in shape.get("fixed", []):
        out.append(tl.join(prefix, x) if prefix else x)
    dyn = shape.get("dyn", [])
    multi = len(dyn) > 1
    for d in dyn:
        path = d["path"]
        n = None
        if path and prefix:
            n = counts.get(tl.join(prefix, path) + "_in_n", counts.get(path + "_in_n"))
        elif path:
            n = counts.get(path + "_in_n")
        if n is None and not multi:
            n = counts.get(prefix + "_in_n") if prefix else None
            if n is None:
                n = counts.get("in_n")
        if n is None:
            key = (path + "_in_n") if (multi and path) else ((prefix + "_in_n") if prefix else "in_n")
            probs.append(f"{where}: missing {key}=<N> (N >= 1) for dynamic container {path or '<parameter>'}")
            continue
        drop_path = (not multi) and not shape.get("fixed") and not prefix
        for i in range(n):
            base = f"i{i}" if drop_path else tl.join(path, f"i{i}")
            if prefix:
                base = tl.join(prefix, base)
            out += _shape_leaves(d["elem"], counts, probs, where, base)
    return out


def _check_vector(toks: dict[str, str], key: str, leaves: list[str], k: int, want: str,
                  where: str, probs: list[str]) -> None:
    if key not in toks:
        probs.append(f"{where}: missing {key}=[v0,v1,...] (full input vector, no spaces)")
        return
    v = toks[key]
    if not (v.startswith("[") and v.endswith("]")):
        probs.append(f"{where}: {key}={v} must be a bracketed vector [v0,v1,...]")
        return
    vals = v[1:-1].split(",")
    if len(vals) != len(leaves):
        probs.append(f"{where}: {key}={v} has {len(vals)} value(s), expected {len(leaves)} canonical leaves")
        return
    for j, (leaf, val) in enumerate(zip(leaves, vals)):
        c = _num_class(val)
        if j == k:
            if c != want:
                probs.append(f"{where}: {key}={v}: leaf {leaf} is {val!r}, expected {want}")
        elif c != "finite":
            probs.append(f"{where}: {key}={v}: sibling leaf {leaf} is {val!r}, expected a finite number")


def _has_result(toks: dict[str, str], prefix: str) -> bool:
    for key in toks:
        if key.startswith(prefix + "_") and RESULT_SUFFIX_RE.search(key[len(prefix):]):
            return True
    return False


def _check_drives(toks: dict[str, str], leaves: list[str], cls: int, scalar: bool, where: str,
                  probs: list[str], key_prefix: str = "") -> None:
    drives = [("nan", "nan")] if cls == 1 else [("pinf", "+inf"), ("ninf", "-inf")]
    if scalar and len(leaves) == 1 and not key_prefix:
        for d, want in drives:
            sk = "val_in" if d == "nan" else f"{d}_in"
            if sk not in toks:
                probs.append(f"{where}: missing {sk}={want}")
            elif _num_class(toks[sk]) != want:
                probs.append(f"{where}: {sk}={toks[sk]} expected {want}")
            rk = "val" if d == "nan" else d
            if not _has_result(toks, rk):
                probs.append(f"{where}: missing result key {rk}_hit / {rk}_empty / {rk}_out")
        return
    for d, want in drives:
        for k, leaf in enumerate(leaves):
            name = f"{key_prefix}_{leaf}" if key_prefix else leaf
            key = f"{d}_{name}_in"
            _check_vector(toks, key, leaves, k, want, where, probs)
            if not _has_result(toks, f"{d}_{name}"):
                probs.append(f"{where}: missing result key {d}_{name}_hit / {d}_{name}_empty / {d}_{name}_out")


def _cell_evidence_lines(adir: Path, cid: str, row: str) -> list[tuple[str, str | None]]:
    out: list[tuple[str, str | None]] = []
    for m in EV_CELL_ANY_RE.finditer(row):
        if m.group(1) != cid:
            continue
        stem = m.group(2)
        for lv in ("O0", "O2"):
            f = adir / f"{stem}-{lv}.txt"
            label = f"{stem}-{lv}.txt"
            if not f.is_file():
                out.append((label, None))
                continue
            hits = evc.cell_lines(f.read_text(encoding="utf-8", errors="replace").splitlines(), cid)
            out.append((label, hits[0] if len(hits) == 1 else None))
    return out


def c12_row_problems(adir: Path, cid: str, row: str, cell: dict[str, str], where: str) -> list[str]:
    """ACTIVE C1/C2 argument rows: full input vector with finite siblings on the CELL line."""
    m = C12_ID_RE.match(cid)
    if not m:
        return []
    cls = int(m.group(3))
    if "NA_JUSTIFIED" in row:
        return []
    probs: list[str] = []
    if "CONTRACT=REJECT" in row:
        pass
    ev = _cell_evidence_lines(adir, cid, row)
    if not ev:
        return [f"{where}: {cid}: ACTIVE C{cls} cell needs EV:CELL {cid} evidence/<stem>"]
    param = cell.get("param", "")
    ptype = param.split(":", 1)[1].strip() if ":" in param else param.strip()
    res = _leaf_solver().resolve(ptype)
    kind = res["kind"]
    lines: list[tuple[str, dict[str, str]]] = []
    for label, ln in ev:
        w = f"{where}: {cid}: {label}"
        if ln is None:
            probs.append(f"{w}: no single 'CELL {cid} ...' line")
            continue
        toks, bad = _parse_cell_tokens(ln, cid)
        if bad:
            probs.append(f"{w}: unparsed token(s) {' '.join(bad)} (vector values must have no spaces)")
        lines.append((w, toks))
        if "CONTRACT=REJECT" in row:
            for key, val in toks.items():
                dm = DRIVE_RESULT_RE.match(key)
                if dm and ((dm.group(1) == "hit" and val.strip() == "1")
                           or (dm.group(1) == "empty" and val.strip() == "0")):
                    probs.append(f"{w}: CONTRACT=REJECT but {key}={val} shows a produced result")
    if kind == "unknown":
        probs.append(f"{where}: {cid}: floating leaves of {ptype!r} cannot be resolved; "
                     "use NA_JUSTIFIED (<reason>) with EV:SOURCE")
        return probs
    if kind in ("opaque_context", "no_floating"):
        probs.append(f"{where}: {cid}: {ptype!r} has no drivable floating leaf ({kind})")
        return probs
    for w, toks in lines:
        counts, cp = _counts(toks)
        probs += [f"{w}: {p}" for p in cp]
        shape = {"fixed": res.get("leaves", []), "dyn": res.get("dyn", [])}
        if kind == "variant":
            leaves = list(res.get("leaves", []))
            for d in res.get("dyn", []):
                leaves += _shape_leaves({"fixed": [], "dyn": [d]}, counts, probs, w)
            if leaves:
                _check_drives(toks, leaves, cls, False, w, probs)
            justified = set(ALT_NA_RE.findall(row)) | set(ALT_NA_RE.findall(" ".join(toks.keys())))
            has_src = bool(re.search(r"EV:SOURCE\s+nscad/", row))
            for alt, ash in (res.get("alternatives") or {}).items():
                alt_leaves = _shape_leaves(ash, counts, [], w)
                if not alt_leaves and not ash.get("dyn"):
                    continue
                driven = any(key.startswith(("nan_", "pinf_", "ninf_")) and f"_{alt}_" in key for key in toks)
                if driven:
                    if alt_leaves:
                        _check_drives(toks, leaves + alt_leaves, cls, False, w, probs, key_prefix=alt)
                    continue
                if alt in justified and has_src:
                    continue
                probs.append(f"{w}: variant alternative {alt} is neither driven ({alt}_<leaf>) nor "
                             f"covered by {alt}_NA_JUSTIFIED with EV:SOURCE on the row")
            continue
        leaves = _shape_leaves(shape, counts, probs, w)
        if not leaves:
            if not probs:
                probs.append(f"{w}: no canonical floating leaf for {ptype!r}")
            continue
        _check_drives(toks, leaves, cls, kind == "scalar", w, probs)
    return probs


KNOWN_THRESHOLDS: dict[str, float] = {
    "is_zero": 1e-6,
    "nearly_equal": 1e-6,
    "GEOMETRIC_EPS": 1e-6,
    "ANGLE_EPS": 1e-9,
    "ANGLE_ABS": 1e-14,
    "PARALLEL_REL_TOL": 1e-7,
    "MIN_LEN_SQ": 1e-12,
    "DET_EPS": 1e-12,
    "AREA_EPS": 1e-5,
    "DENOM_EPS": 1e-15,
    "UNDERFLOW_EPS": 1e-300,
    "TESSELLATION_CHORD_ERROR": 0.01,
    "DIM_CHAIN_MERGE_DIST": 1e-3,
}
THRESHOLD_STRADDLE_RE = re.compile(r"threshold_straddle:([A-Za-z0-9_,]+)")


def _check_excess_vector(toks: dict[str, str], key: str, want: str, base_n: int, where: str, probs: list[str]) -> None:
    if key not in toks:
        probs.append(f"{where}: missing {key}=[v0,...,{want}] (excess element {want})")
        return
    v = toks[key]
    if not (v.startswith("[") and v.endswith("]")):
        probs.append(f"{where}: {key}={v} must be a bracketed vector [v0,...,{want}]")
        return
    vals = v[1:-1].split(",")
    if len(vals) <= base_n:
        probs.append(
            f"{where}: {key}={v} has {len(vals)} element(s), must be strictly longer than base_n={base_n} "
            f"so {want} sits at an excess index >= {base_n}"
        )
        return
    for j, val in enumerate(vals[:-1]):
        if _num_class(val) != "finite":
            probs.append(f"{where}: {key}={v}: leading element {j} is {val!r}, expected a finite number")
    if _num_class(vals[-1]) != want:
        probs.append(f"{where}: {key}={v}: excess element is {vals[-1]!r}, expected {want}")


def c11_parallel_container_problems(adir: Path, cid: str, row: str, cell: dict[str, str], where: str) -> list[str]:
    """ACTIVE C11 parallel_containers row: base_n=<N> plus excess-element NaN, +Inf and -Inf drives."""
    if "NA_JUSTIFIED" in row or "parallel_containers" not in cell.get("rule", ""):
        return []
    ev = _cell_evidence_lines(adir, cid, row)
    if not ev:
        return [f"{where}: {cid}: parallel_containers C11 cell needs EV:CELL {cid} evidence/<stem>"]
    probs: list[str] = []
    for label, ln in ev:
        w = f"{where}: {cid}: {label}"
        if ln is None:
            probs.append(f"{w}: no single 'CELL {cid} ...' line")
            continue
        toks, bad = _parse_cell_tokens(ln, cid)
        if bad:
            probs.append(f"{w}: unparsed token(s) {' '.join(bad)} (vector values must have no spaces)")
        raw_bn = toks.get("base_n", "")
        if not re.fullmatch(r"[0-9]+", raw_bn) or int(raw_bn) < 1:
            probs.append(f"{w}: missing or invalid base_n=<N> (primary container length, integer >= 1)")
            continue
        base_n = int(raw_bn)
        for prefix, want in (("over_nan", "nan"), ("over_pinf", "+inf"), ("over_ninf", "-inf")):
            _check_excess_vector(toks, f"{prefix}_in", want, base_n, w, probs)
            if not _has_result(toks, prefix):
                probs.append(f"{w}: missing result key {prefix}_hit / {prefix}_empty / {prefix}_out")
            if "CONTRACT=REJECT" in row:
                for suf, bad_val in (("hit", "1"), ("empty", "0")):
                    rk = f"{prefix}_{suf}"
                    if rk in toks and toks[rk].strip() == bad_val:
                        probs.append(f"{w}: CONTRACT=REJECT but {rk}={toks[rk]} shows a produced result")
    return probs


def _parse_finite_float(val: str) -> float | None:
    if _num_class(val) != "finite":
        return None
    try:
        return float(val)
    except ValueError:
        return None


def c10_threshold_straddle_problems(adir: Path, cid: str, row: str, cell: dict[str, str], where: str) -> list[str]:
    """ACTIVE C10 threshold_straddle row: eps_val plus finite below_eps and above_eps bracketing eps_val."""
    rule = cell.get("rule", "")
    if "NA_JUSTIFIED" in row or "threshold_straddle:" not in rule:
        return []
    ev = _cell_evidence_lines(adir, cid, row)
    if not ev:
        return [f"{where}: {cid}: threshold_straddle C10 cell needs EV:CELL {cid} evidence/<stem>"]
    m = THRESHOLD_STRADDLE_RE.search(rule)
    names = [n for n in m.group(1).split(",") if n] if m else []
    expected_eps = (
        {KNOWN_THRESHOLDS[n] for n in names}
        if names and all(n in KNOWN_THRESHOLDS for n in names)
        else None
    )
    probs: list[str] = []
    for label, ln in ev:
        w = f"{where}: {cid}: {label}"
        if ln is None:
            probs.append(f"{w}: no single 'CELL {cid} ...' line")
            continue
        toks, bad = _parse_cell_tokens(ln, cid)
        if bad:
            probs.append(f"{w}: unparsed token(s) {' '.join(bad)} (vector values must have no spaces)")
        eps = _parse_finite_float(toks.get("eps_val", ""))
        if eps is None or eps <= 0.0:
            probs.append(f"{w}: missing or invalid eps_val=<positive finite float>")
            eps = None
        elif expected_eps is not None:
            if not any(abs(eps - e) <= max(1e-9 * e, 0.0) for e in expected_eps):
                allowed = ", ".join(f"{e:g}" for e in sorted(expected_eps))
                probs.append(f"{w}: eps_val={toks['eps_val']} does not match threshold(s) [{', '.join(names)}] ({allowed})")
        for prefix in ("below_eps", "above_eps"):
            ik = f"{prefix}_in"
            if ik not in toks:
                probs.append(f"{w}: missing {ik}=<finite scalar>")
            elif _parse_finite_float(toks[ik]) is None:
                probs.append(f"{w}: {ik}={toks[ik]} must be a finite scalar")
            if not _has_result(toks, prefix):
                probs.append(f"{w}: missing result key {prefix}_hit / {prefix}_empty / {prefix}_out")
        if eps is not None:
            bv = _parse_finite_float(toks.get("below_eps_in", ""))
            av = _parse_finite_float(toks.get("above_eps_in", ""))
            if bv is not None and not (0.0 < abs(bv) < eps):
                probs.append(f"{w}: below_eps_in={toks['below_eps_in']} must satisfy 0 < |below_eps_in| < eps_val ({eps:g})")
            if av is not None and not (eps < abs(av) <= 100.0 * eps):
                probs.append(
                    f"{w}: above_eps_in={toks['above_eps_in']} must satisfy eps_val ({eps:g}) < |above_eps_in| <= {100.0 * eps:g}"
                )
    return probs

CONTRACT_TOK_RE = re.compile(r"\bCONTRACT=(OK|REJECT|CLAMP|SILENT_DROP|WRONG|NA)\b")
USED_BY_RE = re.compile(r"\bUSED_BY=\S+")
TEST_STATUS_RE = re.compile(r"\bSTATUS=(COVERS|PINS_BUG|UNRELATED)\b")
LESSON_APPLIES_RE = re.compile(r"\bAPPLIES=(YES|NO)\b")


def _check_pass_tokens(pid: str, hits: list[str], label: str, where_item: str, probs: list[str]) -> None:
    if pid == "helpers":
        if not any(USED_BY_RE.search(ln) for ln in hits):
            probs.append(f"{label}: answer for {where_item} needs USED_BY=<func|none>")
        if not any(CONTRACT_TOK_RE.search(ln) for ln in hits):
            probs.append(f"{label}: answer for {where_item} needs CONTRACT=<OK|REJECT|CLAMP|SILENT_DROP|WRONG|NA>")
    elif pid == "existing-tests":
        if not any(TEST_STATUS_RE.search(ln) for ln in hits):
            probs.append(f"{label}: answer for {where_item} needs STATUS=<COVERS|PINS_BUG|UNRELATED>")
    elif pid == "lessons":
        if not any(LESSON_APPLIES_RE.search(ln) for ln in hits):
            probs.append(f"{label}: answer for {where_item} needs APPLIES=<YES|NO>")
    elif pid in ("siblings", "oracle-math", "caller-impact", "copy-sweep"):
        if not any(CONTRACT_TOK_RE.search(ln) for ln in hits):
            probs.append(f"{label}: answer for {where_item} needs CONTRACT=<OK|REJECT|CLAMP|SILENT_DROP|WRONG|NA>")


def list_pass_problems(adir: Path, pid: str) -> list[str]:
    kind = LIST_OF_PASS[pid]
    rows = [r for r in _tsv(adir / "tables" / "lists.tsv") if r["list"] == kind]
    path = adir / "passes" / pid / "report.md"
    if not path.is_file():
        return [f"passes/{pid}/report.md missing"]
    label = f"passes/{pid}/report.md"
    lines = path.read_text(encoding="utf-8").splitlines()
    probs: list[str] = []
    for r in rows:
        keys = {r["id"], r["ref"]} - {""}
        hits = [ln for ln in lines if any(re.search(r"(?<![A-Za-z0-9_./-])" + re.escape(key) + r"(?![A-Za-z0-9_/-])", ln)
                                          for key in keys)]
        if not hits:
            probs.append(f"{label}: no answer line for {kind} {r['id']} {r['ref']}")
            continue
        if not any(_row_has_tag(ln) for ln in hits):
            probs.append(f"{label}: answer for {kind} {r['id']} {r['ref']} has no evidence tag")
        _check_pass_tokens(pid, hits, label, f"{kind} {r['id']} {r['ref']}", probs)
    if pid == "oracle-math":
        for r in rows:
            keys = {r["id"], r["ref"]}
            hits = [ln for ln in lines if any(key in ln for key in keys)]
            if hits and not any("EV:REFERENCE" in ln for ln in hits):
                probs.append(f"{label}: {r['id']} needs EV:REFERENCE to a ref_oracle output "
                             "or a closed form recorded as EV:REFERENCE")
    if pid == "caller-impact":
        for lno, ln in enumerate(lines, start=1):
            if re.search(r"\bFINDING F-[0-9]+\b", ln) and "EV:CELL" not in ln:
                probs.append(f"{label}:{lno}: finding needs EV:CELL through a real caller")
    return probs


def copy_sweep_problems(adir: Path) -> list[str]:
    d = adir / "passes" / "copy-sweep"
    probs: list[str] = []
    sw, pats = d / "sweep.tsv", d / "patterns.txt"
    if not sw.is_file() or not pats.is_file():
        return ["passes/copy-sweep/sweep.tsv or patterns.txt missing (run audit_stage.py --sweep)"]
    st = _stage_mod()
    want = st.sweep_text(ROOT_DIR, pats.read_text(encoding="utf-8"))
    if sw.read_text(encoding="utf-8") != want:
        probs.append("passes/copy-sweep/sweep.tsv differs from a fresh audit_stage.py --sweep run")
    rep = d / "report.md"
    if not rep.is_file():
        return probs + ["passes/copy-sweep/report.md missing"]
    label = "passes/copy-sweep/report.md"
    lines = rep.read_text(encoding="utf-8").splitlines()
    for r in _tsv(sw):
        name = r["function"]
        hits = [ln for ln in lines if name in ln]
        if not hits:
            probs.append(f"{label}: no answer line for candidate {name}")
            continue
        if not any(_row_has_tag(ln) for ln in hits):
            probs.append(f"{label}: answer for {name} has no evidence tag")
        _check_pass_tokens("copy-sweep", hits, label, f"candidate {name}", probs)
    return probs


def pass_result(adir: Path, pid: str, batch: int | None) -> tuple[str, list[str]]:
    """Returns (PASS | FAIL | SKIP, problems)."""
    man = adir / "tables" / "passes" / f"{pid}.json"
    if man.is_file():
        m = load_json(man)
        if m.get("empty") and m.get("skip_if_empty"):
            if pid == "existing-tests":
                st = _stage_mod()
                try:
                    units = load_json(UNITS_JSON)
                    index = load_json(INDEX_JSON)
                    unit = find_unit(units, str(m.get("unit", "")))
                    if unit is not None:
                        hits = st.test_files_for_unit(ROOT_DIR, st.unit_functions(unit, index))
                        if hits:
                            return "FAIL", [
                                f"existing-tests manifest is empty, but nscad/tests/ references unit functions "
                                f"({len(hits)} file(s), e.g. {hits[0][0]})"
                            ]
                except Exception as exc:
                    return "FAIL", [f"existing-tests fallback check failed: {exc}"]
            return "SKIP", []
    if pid == "probe-matrix":
        if batch is None:
            return "FAIL", ["--batch K is required for probe-matrix"]
        probs = probe_batch_problems(adir, batch)
        if batch > 1:
            prev = probe_batch_problems(adir, batch - 1)
            if prev:
                probs.append(f"previous batch {batch - 1} has not passed: " + summarize(prev, 3))
    elif pid == "copy-sweep":
        probs = copy_sweep_problems(adir)
    elif pid in LIST_OF_PASS:
        probs = list_pass_problems(adir, pid)
    else:
        return "FAIL", [f"unknown pass {pid!r}"]
    return ("FAIL" if probs else "PASS"), probs


def gate_post_p1_pass(rep: Report, a: argparse.Namespace) -> None:
    adir = resolve_arg_path(a.audit_dir) if a.audit_dir else Path("/tmp/nscad-audit") / a.unit_id
    if not rep.add("audit dir exists", adir.is_dir(), str(adir)):
        return
    pid = a.pass_id
    if not rep.add("pass tables exist", (adir / "tables" / "cells.tsv").is_file(),
                   "tables/cells.tsv (run scripts/audit_stage.py --tables)"):
        return
    state, probs = pass_result(adir, pid, a.batch)
    if state == "SKIP":
        rep.add(f"pass {pid}: SKIP (input manifest is empty)", True, "SKIP")
        rep.skipped = True
        return
    rep.add(f"pass {pid}" + (f" batch {a.batch}" if a.batch is not None else ""), not probs,
            summarize(probs, 40) if probs else "ok")
    pfiles = _stage_mod().pass_output_files(adir, pid)
    if pid == "probe-matrix" and a.batch is not None:
        pf = adir / "passes" / "probe-matrix" / f"b{a.batch}" / "cells.md"
        pfiles = [pf] if pf.is_file() else []
    if pfiles:
        check_refs(rep, f"nscad refs in pass {pid} resolve", pfiles)
        ctx = audit_ctx(adir, a.unit_id)
        eprobs: list[str] = []
        for pf in pfiles:
            prel = pf.relative_to(adir).as_posix()
            _, pp, _ = evc.check_pass_report(ctx, read_text(pf), prel)
            eprobs.extend(pp)
        rep.add(f"pass {pid} report carries valid evidence tags", not eprobs,
                summarize(eprobs, 40) if eprobs else f"{len(pfiles)} file(s) ok")
    if (adir / "evidence").is_dir():
        ctx = audit_ctx(adir, a.unit_id)
        sets, _ = evc.evidence_sets(ctx)
        check_rerun(rep, ctx, sets)


def staged_audit(adir: Path) -> bool:
    return (adir / "tables" / "passes").is_dir()


def staged_post_p1(rep: Report, adir: Path, unit: str) -> None:
    passes = load_json(ROOT_DIR / "packs" / "nscad" / "passes.json")
    bad: list[str] = []
    states: list[str] = []
    for p in passes:
        pid = str(p["id"])
        if pid == "probe-matrix":
            try:
                batches = _tsv(adir / "tables" / "batches.tsv")
            except OSError:
                batches = []
            for b in batches or [{"batch": "1"}]:
                st, pr = pass_result(adir, pid, int(b["batch"]))
                states.append(f"{pid}/b{b['batch']}={st}")
                if st == "FAIL":
                    bad.append(f"{pid} batch {b['batch']}: " + summarize(pr, 3))
            continue
        st, pr = pass_result(adir, pid, None)
        states.append(f"{pid}={st}")
        if st == "FAIL":
            bad.append(f"{pid}: " + summarize(pr, 3))
    rep.add("every pass in packs/nscad/passes.json is PASS or SKIP", not bad,
            summarize(bad, 10) if bad else ", ".join(states))
    pfiles = evc.pass_report_files(adir)
    ctx = audit_ctx(adir, unit)
    pprobs: list[str] = []
    for pf in pfiles:
        prel = pf.relative_to(adir).as_posix()
        _, pp, _ = evc.check_pass_report(ctx, read_text(pf), prel)
        pprobs.extend(pp)
    rep.add("pass reports carry valid evidence tags", not pprobs,
            summarize(pprobs, 40) if pprobs else f"{len(pfiles)} pass file(s) ok")
    try:
        want_sum = _stage_mod().summary_text(ROOT_DIR, unit, adir)
        sum_path = adir / "wave1-summary.md"
        ok_sum = sum_path.is_file() and sum_path.read_text(encoding="utf-8") == want_sum
        rep.add("wave1-summary.md equals the audit_stage.py --summary output byte for byte", ok_sum,
                "ok" if ok_sum else "wave1-summary.md missing or edited by hand")
    except Exception as exc:
        rep.add("wave1-summary.md equals the audit_stage.py --summary output byte for byte", False, str(exc))
    try:
        want = _stage_mod().merge_outputs(ROOT_DIR, unit, adir)
    except Exception as exc:  # missing tables
        want = {}
        rep.add("merge output can be recomputed", False, str(exc))
    for name in ("internal.md", "reproduce.md"):
        f = adir / name
        ok = name in want and f.is_file() and f.read_text(encoding="utf-8") == want[name]
        rep.add(f"{name} equals the audit_stage.py --merge output byte for byte", ok,
                "ok" if ok else f"{name} missing or edited by hand")
    rep.add("na-justified.md exists", (adir / "na-justified.md").is_file(), "na-justified.md")
    if "na-justified.md" in want and (adir / "na-justified.md").is_file():
        ok = (adir / "na-justified.md").read_text(encoding="utf-8") == want["na-justified.md"]
        rep.add("na-justified.md equals the audit_stage.py --merge output byte for byte", ok, "ok" if ok else "edited")


def na_justified_ids(adir: Path) -> list[str]:
    f = adir / "na-justified.md"
    if not f.is_file():
        return []
    ids: list[str] = []
    for ln in f.read_text(encoding="utf-8").splitlines():
        if ln.strip().startswith("|"):
            ids += CELL_ROW_RE.findall(ln)[:1]
    return ids


STAGED_FINDING_LINE_RE = re.compile(r"^\s*-\s+([a-z0-9-]+:F-[0-9]+)\b")
NON_SOURCE_EV_RE = re.compile(r"EV:(?:MEASURED|CELL|REFERENCE|PROPERTY)\b")


def staged_findings(adir: Path) -> list[tuple[str, bool]]:
    """Return ordered unique (pass:F-n, is_runtime) pairs from internal.md ## Findings."""
    f = adir / "internal.md"
    if not f.is_file():
        return []
    text = f.read_text(encoding="utf-8", errors="replace")
    if not evc.is_staged_index_v2(text):
        return []
    sec = section_lines(text, "Findings") or []
    out: list[tuple[str, bool]] = []
    seen: set[str] = set()
    for ln in sec:
        m = STAGED_FINDING_LINE_RE.match(ln)
        if m and m.group(1) not in seen:
            seen.add(m.group(1))
            out.append((m.group(1), bool(NON_SOURCE_EV_RE.search(ln))))
    return out


def staged_finding_ids(adir: Path) -> list[str]:
    return [fid for fid, _ in staged_findings(adir)]


def staged_post_p2(rep: Report, adir: Path) -> None:
    ids = na_justified_ids(adir)
    v = adir / "verify.md"
    lines = v.read_text(encoding="utf-8").splitlines() if v.is_file() else []
    missing = [cid for cid in ids
               if not any(ln.strip().startswith("|") and cid in CELL_ROW_RE.findall(ln) for ln in lines)]
    rep.add("every NA_JUSTIFIED cell in na-justified.md has a row in verify.md", not missing,
            ("missing: " + ", ".join(missing)) if missing else f"{len(ids)} NA_JUSTIFIED cell(s) reviewed")
    findings = staged_findings(adir)
    if findings:
        covered: set[str] = set()
        needs_runtime: set[str] = set()
        for ln in lines:
            if not ln.strip().startswith("|"):
                continue
            tok = evc.token_of_row(lib.split_cells(ln))
            if tok not in ("VERIFIED", "CONTRADICTED"):
                continue
            has_ns = bool(NON_SOURCE_EV_RE.search(ln))
            for fid, is_runtime in findings:
                if fid in covered:
                    continue
                if re.search(r"(?<![A-Za-z0-9_-])" + re.escape(fid) + r"(?![A-Za-z0-9_-])", ln):
                    if is_runtime and not has_ns:
                        needs_runtime.add(fid)
                    else:
                        covered.add(fid)
                        needs_runtime.discard(fid)
        missing_fids = [fid for fid, _ in findings if fid not in covered]
        bad_parts = [f"{fid} (needs non-SOURCE EV tag)" if fid in needs_runtime else fid for fid in missing_fids]
        rep.add(
            "every <pass>:<F-n> finding in internal.md has a VERIFIED or CONTRADICTED row in verify.md",
            not missing_fids,
            ("missing or INSUFFICIENT_EVIDENCE: " + ", ".join(bad_parts))
            if missing_fids else f"{len(findings)} finding(s) verified or contradicted",
        )


GATES = {
    "pre-p1": gate_pre_p1,
    "post-p1-pass": gate_post_p1_pass,
    "post-p1": gate_post_p1,
    "post-p2": gate_post_p2,
    "post-p3": gate_post_p3,
    "pre-p4": gate_pre_p4,
    "post-p4": gate_post_p4,
    "post-p5": gate_post_p5,
}


CLEAN_GUARD_PHASES = ("post-p1", "post-p2", "post-p3", "post-p4", "post-p5")
CLEAN_GUARD_PATHS = ("scripts/", "packs/", "AGENTS.md")
CLEAN_GUARD_NAME = "scripts/, packs/ and AGENTS.md are clean in git"


def clean_repo_guard(rep: Report) -> None:
    """Fail when scripts/, packs/ or AGENTS.md differ from git HEAD. Skipped when ROOT_DIR is not a git repo."""
    if not (ROOT_DIR / ".git").exists():
        rep.add(CLEAN_GUARD_NAME, True, "not a git repository, guard skipped")
        return
    try:
        proc = subprocess.run(["git", "status", "--porcelain", "--", *CLEAN_GUARD_PATHS], cwd=str(ROOT_DIR),
                              stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, errors="replace",
                              timeout=60)
    except (OSError, subprocess.TimeoutExpired) as exc:
        rep.add(CLEAN_GUARD_NAME, False, f"git status failed: {exc}")
        return
    if proc.returncode != 0:
        rep.add(CLEAN_GUARD_NAME, False, f"git status failed (exit {proc.returncode}): {proc.stderr.strip()}")
        return
    dirty = [ln[3:].strip() if len(ln) > 3 else ln.strip() for ln in proc.stdout.splitlines() if ln.strip()]
    rep.add(CLEAN_GUARD_NAME, not dirty,
            "clean" if not dirty else "changed or untracked: " + summarize(dirty, 40))


def main() -> int:
    parser = argparse.ArgumentParser(description="NSCAD Phase 1 -> 5 mechanical phase gate.")
    parser.add_argument("phase", choices=PHASES, help="Gate to run")
    parser.add_argument("unit_id", help="Audit unit id from audits/units.json")
    parser.add_argument("--audit-dir", metavar="DIR", help="Audit directory (default /tmp/nscad-audit/<unit_id>)")
    parser.add_argument("--batch", type=int, metavar="N",
                        help="Batch number N (required for post-p3, pre-p4 and post-p4, refused for the other phases)")
    parser.add_argument("--plan-dir", metavar="DIR", help="Plan directory (default /tmp/nscad-plan/<unit_id>-<N>)")
    parser.add_argument("--plan-file", metavar="FILE",
                        help="Archived plan file (default actions/plan-<unit_id>-<N>.md); post-p3 with --plan-file and "
                             "no --plan-dir checks an archived plan, otherwise the latest <plan-dir>/plan-vN.md")
    parser.add_argument("--skip-build", action="store_true", help="post-p4: skip the fresh Release build and ctest")
    parser.add_argument("--json", action="store_true", help="Print JSON output")
    parser.add_argument("--pass", dest="pass_id", metavar="ID", help="post-p1-pass: pass id from packs/nscad/passes.json")
    parser.add_argument("--root", metavar="DIR", help="Repository root (default: parent of scripts/)")
    args = parser.parse_args()
    if args.root:
        global ROOT_DIR, NSCAD_DIR, INDEX_JSON, UNITS_JSON, BACKLOG_MD, LESSONS_MD, ACTIONS_DIR
        ROOT_DIR = Path(args.root).resolve()
        NSCAD_DIR = ROOT_DIR / "nscad"
        INDEX_JSON = ROOT_DIR / "wiki" / "_generated" / "codebase_index.json"
        UNITS_JSON = ROOT_DIR / "audits" / "units.json"
        BACKLOG_MD = ROOT_DIR / "actions" / "backlog.md"
        LESSONS_MD = ROOT_DIR / "lessons.md"
        ACTIONS_DIR = ROOT_DIR / "actions"

    if not ID_RE.match(args.unit_id):
        print(f"Error: invalid unit id {args.unit_id!r} (must match {ID_RE.pattern})", file=sys.stderr)
        return 2
    if args.phase == STAGE_PASS:
        if not args.pass_id:
            print("Error: --pass <id> is required for post-p1-pass", file=sys.stderr)
            return 2
        if args.pass_id == "probe-matrix" and args.batch is None:
            print("Error: --batch K is required for post-p1-pass --pass probe-matrix", file=sys.stderr)
            return 2
        if args.pass_id != "probe-matrix" and args.batch is not None:
            print("Error: --batch is only valid with --pass probe-matrix for post-p1-pass", file=sys.stderr)
            return 2
    elif args.pass_id:
        print("Error: --pass is only valid with post-p1-pass", file=sys.stderr)
        return 2
    if args.phase in BATCH_PHASES and args.batch is None:
        print(f"Error: --batch N is required for {args.phase}", file=sys.stderr)
        return 2
    if args.phase not in BATCH_PHASES and args.phase != STAGE_PASS and args.batch is not None:
        print("Error: --batch is only valid with post-p3, pre-p4 and post-p4", file=sys.stderr)
        return 2
    if args.batch is not None and args.batch < 1:
        print("Error: --batch N must be 1 or greater", file=sys.stderr)
        return 2

    rep = Report(args.phase, args.unit_id)
    if args.phase in CLEAN_GUARD_PHASES:
        clean_repo_guard(rep)
    GATES[args.phase](rep, args)

    if getattr(rep, "skipped", False) and not args.json:
        print(f"NSCAD gate {rep.phase} for unit '{rep.unit}' --pass {args.pass_id}")
        print("  [SKIP] input manifest is empty")
        print("GATE SKIPPED.")
        return 0
    if args.json:
        print(json.dumps({"phase": rep.phase, "unit": rep.unit, "passed": rep.passed, "checks": rep.checks},
                         indent=2, ensure_ascii=True))
    else:
        print(f"NSCAD gate {rep.phase} for unit '{rep.unit}'")
        for c in rep.checks:
            tag = "PASS" if c["ok"] else "FAIL"
            line = f"  [{tag}] {c['name']}"
            if c["detail"]:
                line += f" -- {c['detail']}"
            print(line)
        nfail = sum(1 for c in rep.checks if not c["ok"])
        print(f"Checks: {len(rep.checks)} | Failed: {nfail}")
        print("GATE PASSED." if rep.passed else "GATE FAILED.")
    return 0 if rep.passed else 1


if __name__ == "__main__":
    sys.exit(main())
