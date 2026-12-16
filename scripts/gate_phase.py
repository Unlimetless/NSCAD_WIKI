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
  post-p5  lint_wiki --strict, verify_audit_units, commits aligned, unit AUDITED, lessons ASCII

Exit codes: 0 = gate passed, 1 = gate failed, 2 = usage or missing catalog error.
"""

from __future__ import annotations

import argparse
import json
import re
import shutil
import subprocess
import sys
from pathlib import Path
from typing import Any

sys.path.insert(0, str(Path(__file__).resolve().parent))

import evidence_check as evc  # noqa: E402
import nscad_wiki_lib as lib  # noqa: E402


ROOT_DIR = Path(__file__).resolve().parent.parent
NSCAD_DIR = ROOT_DIR / "nscad"
INDEX_JSON = ROOT_DIR / "wiki" / "_generated" / "codebase_index.json"
UNITS_JSON = ROOT_DIR / "audits" / "units.json"
BACKLOG_MD = ROOT_DIR / "actions" / "backlog.md"
LESSONS_MD = ROOT_DIR / "lessons.md"
ACTIONS_DIR = ROOT_DIR / "actions"

ID_RE = re.compile(r"^[a-z0-9][a-z0-9_-]{0,25}$")
BT = chr(96)
PHASES = ("pre-p1", "post-p1", "post-p2", "post-p3", "pre-p4", "post-p4", "post-p5")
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


def run(cmd: list[str], cwd: Path | None = None) -> tuple[int, str]:
    try:
        proc = subprocess.run(
            cmd,
            cwd=str(cwd or ROOT_DIR),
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
    check_refs(rep, "nscad refs in internal.md and reproduce.md resolve",
               [adir / "internal.md", adir / "reproduce.md"])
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
        probs = evc.independence_problems(ctx, reports["internal.md"], reports["verify.md"])
        rep.add("verifier probe drivers differ from the internal auditor's", not probs,
                summarize(probs, 40) if probs else "no shared driver sha256")
    check_rerun(rep, ctx, sets)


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
    else:
        rep.add("Files Permitted to Edit section", len(files) >= 1,
                f"{len(files)} nscad/ path(s)" if files else "no bulleted nscad/ path")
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
    _, probs, claims = evc.check_plan(ctx, text, plan.name)
    rep.add(f"{plan.name} Q1-Q3 evidence tags, new tests RED on base, Q5 code equals red-run overlay", not probs,
            summarize(probs, 40) if probs else f"{claims} claim block(s) ok, {len(evc.new_test_names(text))} new test(s) ok")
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
    check_ascii_files(rep, "changed nscad/ files are pure ASCII", [ROOT_DIR / p for p in existing])

    rc, out = git("diff", "--check")
    rep.add("git diff --check", rc == 0, "clean" if rc == 0 else summarize(out.strip().splitlines()))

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
    else:
        rep.add("lessons.md is pure ASCII", False, "lessons.md missing")
    rc, out = git("diff", "--check")
    rep.add("git diff --check", rc == 0, "clean" if rc == 0 else summarize(out.strip().splitlines()))


GATES = {
    "pre-p1": gate_pre_p1,
    "post-p1": gate_post_p1,
    "post-p2": gate_post_p2,
    "post-p3": gate_post_p3,
    "pre-p4": gate_pre_p4,
    "post-p4": gate_post_p4,
    "post-p5": gate_post_p5,
}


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
    args = parser.parse_args()

    if not ID_RE.match(args.unit_id):
        print(f"Error: invalid unit id {args.unit_id!r} (must match {ID_RE.pattern})", file=sys.stderr)
        return 2
    if args.phase in BATCH_PHASES and args.batch is None:
        print(f"Error: --batch N is required for {args.phase}", file=sys.stderr)
        return 2
    if args.phase not in BATCH_PHASES and args.batch is not None:
        print("Error: --batch is only valid with post-p3, pre-p4 and post-p4", file=sys.stderr)
        return 2
    if args.batch is not None and args.batch < 1:
        print("Error: --batch N must be 1 or greater", file=sys.stderr)
        return 2

    rep = Report(args.phase, args.unit_id)
    GATES[args.phase](rep, args)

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
