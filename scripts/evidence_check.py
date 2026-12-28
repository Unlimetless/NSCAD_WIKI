#!/usr/bin/env python3
"""
Evidence-rule checks (AGENTS.md Section 9) shared by gate_phase.py and lint_wiki.py.

This module only reads files. It validates evidence tags and claim blocks in the audit
reports (internal.md, verify.md, verdict.md), in versioned plans (plan-vN.md,
plan-review-vN.md) and in lessons.md entries, plus the evidence sets written by
run_probe.py and run_red_test.py. research.md is exempt.

Tag forms (no anchor, path relative to the report folder):
  EV:MEASURED evidence/<file>:<line>[-<end>]    output body line of an -O0/-O2 file or a
                                                .result.txt table row
  EV:SOURCE nscad/<path>:<line>[-<end>] | EV:SOURCE LES-<AREA>-<NNN> | EV:SOURCE Tree-<n>[.<n>]
  EV:REFERENCE evidence/<file>:<line>[-<end>]   file exists and line range only (for now)
  EV:PROPERTY evidence/<file>:<line>[-<end>]    file exists and line range only (for now)

The audits listed in LEGACY_ARCHIVES and the lessons in LEGACY_LESSONS predate the rule
and are exempt (frozen lists; never extend them).

Command line (read-only, for checking one file or one archived folder):
  python3 scripts/evidence_check.py --kind internal|verify|verdict|plan|review FILE
                                    [--base-commit SHA] [--source-commit SHA]
  python3 scripts/evidence_check.py --archive audits/<dir>/<sha>
  python3 scripts/evidence_check.py --lessons
`--lessons` also checks that a Closed Kernel Design Tree branch and a non-legacy
Verified Rule keep every header keep-class token (`Straight`, `short-chord Degenerate`,
`chord box`, `arc box`) when they name a function whose header documents both a keep
class and a failure class (`empty` or quiet NaN).
FILE's folder is the report folder (its evidence/ subfolder holds the evidence).
Exit codes: 0 = no problem, 1 = problems found, 2 = usage error.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import math
import re
import shutil
import struct
import subprocess
import sys
import tempfile
from dataclasses import dataclass, field
from fractions import Fraction
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import nscad_wiki_lib as lib  # noqa: E402
import plan_schema  # noqa: E402

BT = lib.BT

LEGACY_ARCHIVES = (
    "audits/exact-predicates/9b40265",
    "audits/geometry-primitives/3a57002",
    "audits/math/9106f00",
    "audits/mod-policy/8b747d5",
    "audits/mod-policy/8b747d5-2",
    "audits/mod-policy/c1d496b",
    "audits/transform2d/e84897a",
)
LEGACY_LESSONS = (
    "LES-POLICY-001", "LES-POLICY-002", "LES-POLICY-003", "LES-POLICY-004", "LES-POLICY-005",
    "LES-POLICY-006", "LES-POLICY-007", "LES-POLICY-008", "LES-POLICY-009", "LES-POLICY-010",
    "LES-POLICY-011", "LES-POLICY-012", "LES-POLICY-013",
    "LES-MATH-001", "LES-MATH-002", "LES-MATH-003", "LES-MATH-004", "LES-MATH-005",
    "LES-MATH-006", "LES-MATH-007", "LES-MATH-008", "LES-MATH-009",
    "LES-INTERNAL-001", "LES-INTERNAL-002", "LES-INTERNAL-003", "LES-INTERNAL-004",
    "LES-GEOMETRY-001", "LES-GEOMETRY-002", "LES-GEOMETRY-003", "LES-GEOMETRY-004",
    "LES-GEOMETRY-005", "LES-GEOMETRY-006", "LES-GEOMETRY-007", "LES-GEOMETRY-008",
)

TAG_KINDS = ("MEASURED", "SOURCE", "REFERENCE", "PROPERTY", "CELL")
CELL_TAG_RE = re.compile(r"EV:CELL[ \t]+(F[0-9]+(?:\.[A-Za-z0-9_]+)?\.C[0-9]+)[ \t]+(evidence/[A-Za-z0-9_./-]+?)(?![A-Za-z0-9_./:-])")
CELL_ID_RE = re.compile(r"^F[0-9]+(?:\.[A-Za-z0-9_]+)?\.C[0-9]+$")
CONTRACT_VALUES = ("OK", "REJECT", "CLAMP", "SILENT_DROP", "WRONG", "NA")
CONTRACT_RE = re.compile(r"CONTRACT=([A-Za-z_]+)")
FINDING_RE = re.compile(r"\bFINDING F-[0-9]+\b")
TAG_START_RE = re.compile(r"EV:([A-Za-z_]*)")
FILE_TAG_RE = re.compile(r"EV:(MEASURED|REFERENCE|PROPERTY)[ \t]+([A-Za-z0-9_./-]+):(\d+)(?:-(\d+))?(?![0-9])")
SOURCE_TAG_RE = re.compile(
    r"EV:SOURCE[ \t]+(?:nscad/([A-Za-z0-9_./-]+\.(?:hpp|h|cpp|c|cc|txt|md|cmake|sh)):(\d+)(?:-(\d+))?(?![0-9])"
    r"|(LES-[A-Z]+-[0-9]{3})(?![0-9])|Tree-([0-9]+(?:\.[0-9]+)*)(?![0-9.]))")
NSCAD_LINE_REF_RE = re.compile(r"(?<![A-Za-z0-9_./-])nscad/[A-Za-z0-9_./-]+\.(?:hpp|h|cpp|c|cc|txt|md|cmake|sh):\d+")
PLAN_LINE_REF_RE = re.compile(r"\bplan(?:-v[0-9]+)?\.md:\d+")
BULLET_RE = re.compile(r"^\s*(?:[-*+]|\d+\.)\s+")
HEADING_RE = re.compile(r"^(#{1,6})\s+(.*?)\s*$")
VERDICT_TOKENS = ("VERIFIED", "CONTRADICTED", "INSUFFICIENT_EVIDENCE")
ITEM_VERDICTS = ("CORRECT", "DEFECT", "DESIGN_DECISION", "INSUFFICIENT_EVIDENCE")
ITEM_HEAD_RE = re.compile(r"^## Item (\d+)\b")
ITEM_VERDICT_RE = re.compile(r"^\*\*Verdict:\*\*\s*" + BT + r"?([A-Za-z_]+)")
SOURCE_ITEM_RE = re.compile(r"\bItem (\d+)\b", re.I)
TEST_CASE_NAME_RE = re.compile(r"TEST_CASE\(\s*([A-Za-z_][A-Za-z0-9_]*)\s*\)")
REWRITE_TEST_RE = re.compile(r"REWRITE-TEST:\s*" + BT + r"?([A-Za-z_][A-Za-z0-9_]*)")
PLAN_V_RE = re.compile(r"^plan-v([0-9]+)\.md$")
REVIEW_V_RE = re.compile(r"^plan-review-v([0-9]+)\.md$")
ZREV_PROBE_RE = re.compile(r"^zrev-v([1-9][0-9]*)-.*-(?:O0|O2)\.txt$")
ZREV_ORACLE_RE = re.compile(r"^zrev-v([1-9][0-9]*)-.*\.ref\.txt$")
MAX_PLAN_VERSIONS = 3
OUTPUT_RE = re.compile(r"^(.+?)(\.base|\.fixed)?-(O0|O2)\.txt$")
ORACLE_OPS: frozenset[str] = frozenset({
    "orient2d",
    "distance",
    "signed_area",
    "segment_intersection",
    "segments_overlap",
    "circle_circle",
    "bulge_arc",
    "bulge_angles",
    "normalize_angle",
    "offset_edges_miter",
})
HEX_PIN_RE = re.compile(r"\b0[xX]([0-9a-fA-F]{8,16})(?:ULL|UL|LL|U|L)?\b")
STANDALONE_NUM_RE = re.compile(
    r"(?<![A-Za-z0-9_.])([+-]?(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][+-]?\d+)?)(?![A-Za-z0-9_.])"
)
FLOAT_GEOM_SIG_RE = re.compile(
    r"\b(?:double|float|Point2D|Bounds2D|Transform2D|Vec2|Arc|Segment|Polygon|Polyline)\b"
)
EPS_GUARD_RE = re.compile(r"\b(?:is_zero|nearly_equal|GEOMETRIC_EPS)\b")
STRADDLE_CTX_RE = re.compile(
    r"(?:eps|short|straddle|thresh|zero|len|ext|clip|below|above|nextafter|degen)",
    re.I,
)
NEG_NAN_FLAG_RE = re.compile(r"\b[A-Za-z0-9_]*nan\s*=\s*(?:0|false)\b", re.I)
NEG_INF_FLAG_RE = re.compile(r"\b[A-Za-z0-9_]*inf\s*=\s*(?:0|false)\b", re.I)
NAN_WORD_RE = re.compile(r"(?<![a-z])nan(?![a-z])", re.I)
INF_WORD_RE = re.compile(r"(?<![a-z])(?:[+-]?inf|pinf|ninf)(?![a-z])", re.I)
DBL_MAX_WORD_RE = re.compile(r"dbl_?max", re.I)
ORACLE_CASE_RE = re.compile(r"^case\s+(\d+)(?:\s+id=(\S+))?\s+op=(\S+)\s+input:\s*(.*)$")
ORACLE_MOD2PI_RE = re.compile(r"^case\s+\d+\s+mod_2pi\b")
ORACLE_ULP_RE = re.compile(r"\|\s*ulp\s+(\d+)\b")
ORACLE_MEASURED_RE = re.compile(r"\|\s*measured\s+([^\s|]+)")
TWO_PI_DOUBLE = math.tau
FOUR_PI_DOUBLE = 2.0 * math.tau

# internal.md H2 sections: claim sections need a tag on every block; exempt sections none.
INTERNAL_CLAIM = ("lessons checked", "contracts", "measurements", "findings", "not defects",
                  "tests inspected", "direct callee", "callees", "libm")
INTERNAL_EXEMPT = ("scope", "reproduce", "method", "commands")


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


# ---------------------------------------------------------------------------
# Context and caches
# ---------------------------------------------------------------------------

@dataclass
class Ctx:
    root: Path
    report_dir: Path
    base_commit: str | None = None     # evidence headers must name this commit (prefix match)
    source_commit: str | None = None   # EV:SOURCE nscad lines are checked at this commit (None = working tree)
    repo_evidence: bool = False        # lessons.md: evidence paths are audits/<dir>/<sha>/evidence/...
    prefixes: tuple[str, ...] = ()     # other spellings of report_dir (absolute /tmp path, archive path)
    _lines: dict[str, list[str]] = field(default_factory=dict)

    def lines_of(self, path: Path) -> list[str] | None:
        key = str(path)
        if key not in self._lines:
            if not path.is_file():
                return None
            self._lines[key] = path.read_text(encoding="utf-8", errors="replace").splitlines()
        return self._lines[key]

    def source_lines(self, sub: str) -> list[str] | None:
        key = "nscad@" + (self.source_commit or "WT") + ":" + sub
        if key not in self._lines:
            if self.source_commit:
                rc, out = lib.git(self.root, "show", f"{self.source_commit}:nscad/{sub}")
                if rc != 0:
                    return None
                self._lines[key] = out.splitlines()
            else:
                p = self.root / "nscad" / sub
                if not p.is_file():
                    return None
                self._lines[key] = p.read_text(encoding="utf-8", errors="replace").splitlines()
        return self._lines[key]


@dataclass
class Tag:
    kind: str
    target: str        # path as written, LES id or Tree node
    start: int
    end: int
    line: int          # line in the report
    path: Path | None = None
    cell: str = ""     # EV:CELL: the cell id
    text: str = ""     # the report line that holds the tag


@dataclass
class Block:
    start: int         # first line number (1-based)
    lines: list[str]
    h2: str
    h3: str
    kind: str          # bullet, row, para

    @property
    def text(self) -> str:
        return "\n".join(self.lines)


# ---------------------------------------------------------------------------
# Parsing
# ---------------------------------------------------------------------------

def strip_cell(cell: str) -> str:
    return cell.strip().strip(BT + "*").strip()


def is_separator_row(line: str) -> bool:
    return bool(re.fullmatch(r"\|[\s\-|:]+\|?", line.strip()))


def unfenced_lines(text: str) -> list[tuple[int, str]]:
    out: list[tuple[int, str]] = []
    fence = False
    for lno, ln in enumerate(text.splitlines(), start=1):
        if ln.lstrip().startswith(BT * 3):
            fence = not fence
            continue
        if not fence:
            out.append((lno, ln))
    return out


def blocks(text: str) -> list[Block]:
    """Claim-block candidates: each bullet, each table data row, each paragraph (fences skipped)."""
    out: list[Block] = []
    h2 = h3 = ""
    cur: Block | None = None
    table_row = 0
    fence = False

    def close() -> None:
        nonlocal cur
        if cur is not None:
            out.append(cur)
            cur = None

    for lno, ln in enumerate(text.splitlines(), start=1):
        s = ln.strip()
        if s.startswith(BT * 3):
            close()
            fence = not fence
            table_row = 0
            continue
        if fence:
            continue
        m = HEADING_RE.match(ln)
        if m:
            close()
            table_row = 0
            level, title = len(m.group(1)), m.group(2)
            if level <= 2:
                h2, h3 = (title if level == 2 else ""), ""
            elif level == 3:
                h3 = title
            continue
        if not s:
            close()
            table_row = 0
            continue
        if s.startswith("|"):
            close()
            table_row += 1
            if table_row == 1 or (table_row == 2 and is_separator_row(s)):
                continue
            out.append(Block(lno, [ln], h2, h3, "row"))
            continue
        table_row = 0
        if BULLET_RE.match(ln):
            close()
            cur = Block(lno, [ln], h2, h3, "bullet")
            continue
        if cur is None:
            cur = Block(lno, [ln], h2, h3, "para")
        else:
            cur.lines.append(ln)
    close()
    return out


def parse_tags(line: str, lno: int) -> tuple[list[Tag], list[str]]:
    tags: list[Tag] = []
    probs: list[str] = []
    for m in TAG_START_RE.finditer(line):
        kind = m.group(1)
        pos = m.start()
        if kind not in TAG_KINDS:
            probs.append(f"line {lno}: unknown evidence kind 'EV:{kind}'")
            continue
        if kind == "CELL":
            cm = CELL_TAG_RE.match(line, pos)
            if not cm:
                probs.append(f"line {lno}: malformed EV:CELL tag (expected EV:CELL <cell_id> evidence/<stem>)")
                continue
            tag = Tag("CELL", cm.group(2), 0, 0, lno)
            tag.cell = cm.group(1)
            tag.text = line
            tags.append(tag)
            continue
        if kind == "SOURCE":
            sm = SOURCE_TAG_RE.match(line, pos)
            if not sm:
                probs.append(f"line {lno}: malformed EV:SOURCE tag (nscad/<path>:<line>, LES-<AREA>-<NNN> or Tree-<n>)")
                continue
            if sm.group(1):
                s_ln = int(sm.group(2))
                e_ln = int(sm.group(3)) if sm.group(3) else s_ln
                tags.append(Tag("SOURCE", "nscad/" + sm.group(1), s_ln, e_ln, lno))
            elif sm.group(4):
                tags.append(Tag("SOURCE", sm.group(4), 0, 0, lno))
            else:
                tags.append(Tag("SOURCE", "Tree-" + sm.group(5), 0, 0, lno))
            continue
        fm = FILE_TAG_RE.match(line, pos)
        if not fm:
            probs.append(f"line {lno}: malformed EV:{kind} tag (expected EV:{kind} evidence/<file>:<line>[-<end>])")
            continue
        s_ln = int(fm.group(3))
        e_ln = int(fm.group(4)) if fm.group(4) else s_ln
        tags.append(Tag(kind, fm.group(2), s_ln, e_ln, lno))
    return tags, probs


def tags_in(tags: list[Tag], block: Block) -> list[Tag]:
    """The already validated document tags that lie inside block."""
    return [t for t in tags if block.start <= t.line < block.start + len(block.lines)]


# ---------------------------------------------------------------------------
# Evidence files
# ---------------------------------------------------------------------------

def header_value(lines: list[str], key: str) -> str | None:
    for ln in lines:
        if ln.startswith("run: ") or ln.startswith("| "):
            break
        if ln.startswith(key + ": "):
            return ln[len(key) + 2:].strip()
    return None


def header_inputs(lines: list[str], label: str) -> dict[str, str]:
    """input: <label> <name> sha256=<hex> lines -> {name: hex}."""
    out: dict[str, str] = {}
    for ln in lines:
        if ln.startswith("run: "):
            break
        m = re.match(r"^input: " + label + r" (\S+) sha256=([0-9a-f]{64})$", ln)
        if m:
            out[m.group(1)] = m.group(2)
    return out


def body_range(lines: list[str]) -> set[int]:
    """1-based line numbers of an output file that are evidence: status line and output lines."""
    ok: set[int] = set()
    try:
        run_i = next(i for i, ln in enumerate(lines) if ln.startswith("run: "))
    except StopIteration:
        return ok
    end_i = len(lines)
    for i in range(len(lines) - 1, run_i, -1):
        if lines[i] == "--- end ---":
            end_i = i
            break
    for i in range(run_i + 1, end_i):
        if lines[i] in ("--- stdout ---", "--- stderr ---"):
            continue
        ok.add(i + 1)
    return ok


def result_rows(lines: list[str]) -> dict[int, list[str]]:
    """1-based line -> cells for the data rows of a .result.txt table."""
    rows: dict[int, list[str]] = {}
    seen = 0
    for i, ln in enumerate(lines):
        if not ln.startswith("|"):
            seen = 0
            continue
        seen += 1
        if seen <= 2:
            continue
        rows[i + 1] = [c.strip() for c in ln.strip().strip("|").split("|")]
    return rows


def resolve_evidence(ctx: Ctx, target: str) -> tuple[Path | None, str]:
    if ".." in target.split("/"):
        return None, "path must be evidence/<file> inside the report folder"
    if ctx.repo_evidence:
        if not re.match(r"^audits/[^/]+/[^/]+/evidence/", target):
            return None, "lessons evidence path must be audits/<dir>/<sha>/evidence/<file>"
        return ctx.root / target, ""
    rel_t = target
    for pre in sorted(ctx.prefixes, key=len, reverse=True):
        pre = pre.rstrip("/")
        if rel_t.startswith(pre + "/"):
            rel_t = rel_t[len(pre) + 1:]
            break
    if not rel_t.startswith("evidence/"):
        return None, "path must be evidence/<file> inside the report folder"
    return ctx.report_dir / rel_t, ""


def check_tag(ctx: Ctx, tag: Tag, label: str) -> list[str]:
    where = f"{label}:{tag.line}"
    disp = f"EV:{tag.kind} {tag.target}" + (f":{tag.start}" + (f"-{tag.end}" if tag.end != tag.start else "")
                                            if tag.start else "")
    if tag.kind == "CELL":
        return check_cell_tag(ctx, tag, label)
    if tag.kind == "SOURCE":
        if tag.target.startswith("nscad/"):
            lines = ctx.source_lines(tag.target[len("nscad/"):])
            at = f" at {ctx.source_commit}" if ctx.source_commit else ""
            if lines is None:
                return [f"{where}: {disp}: file not found{at}"]
            if tag.start < 1 or tag.end < tag.start or tag.end > len(lines):
                return [f"{where}: {disp}: line out of range{at} (file has {len(lines)} lines)"]
            return []
        lessons = ctx.lines_of(ctx.root / "lessons.md") or []
        if tag.target.startswith("LES-"):
            if not any(ln.startswith("### " + tag.target + " ") or ln.strip() == "### " + tag.target
                       for ln in lessons):
                return [f"{where}: {disp}: no such lesson in lessons.md"]
            return []
        node = tag.target[len("Tree-"):]
        pat = re.compile(r"^\s*-\s+\*\*" + re.escape(node) + r"[.\s]")
        if not any(pat.match(ln) for ln in lessons):
            return [f"{where}: {disp}: no such Kernel Design Tree node in lessons.md"]
        return []
    path, err = resolve_evidence(ctx, tag.target)
    if path is None:
        return [f"{where}: {disp}: {err}"]
    tag.path = path
    lines = ctx.lines_of(path)
    if lines is None:
        return [f"{where}: {disp}: evidence file not found"]
    if tag.start < 1 or tag.end < tag.start or tag.end > len(lines):
        return [f"{where}: {disp}: line out of range (file has {len(lines)} lines)"]
    if tag.kind == "REFERENCE":
        lines_r = lines
        if not path.name.endswith(".ref.txt") or header_value_any(lines_r, "tool") != "scripts/ref_oracle.py":
            return [f"{where}: {disp}: EV:REFERENCE must cite a ref_oracle.py output (<name>.ref.txt)"]
        return []
    if tag.kind != "MEASURED":
        return []
    name = path.name
    probs: list[str] = []
    if OUTPUT_RE.match(name):
        ok = body_range(lines)
        bad = [n for n in range(tag.start, tag.end + 1) if n not in ok]
        if bad:
            probs.append(f"{where}: {disp}: line {bad[0]} is a header or marker line, not output")
        commit = header_value(lines, "commit")
    elif name.endswith(".result.txt"):
        rows = result_rows(lines)
        bad = [n for n in range(tag.start, tag.end + 1) if n not in rows]
        if bad:
            probs.append(f"{where}: {disp}: line {bad[0]} is not a result table data row")
        commit = header_value(lines, "base_commit")
    else:
        return [f"{where}: {disp}: EV:MEASURED must cite an -O0/-O2 output file or a .result.txt row"]
    if ctx.base_commit and not lib.same_commit(commit, ctx.base_commit):
        probs.append(f"{where}: {disp}: evidence commit {commit} is not the audited commit {ctx.base_commit}")
    return probs


def header_value_any(lines: list[str], key: str) -> str | None:
    """Header value before the first body marker of a probe or oracle output."""
    for ln in lines:
        if ln.startswith("run: ") or ln.startswith("| ") or ln == "--- end ---":
            break
        if ln.startswith(key + ": "):
            return ln[len(key) + 2:].strip()
    return None


def cell_lines(lines: list[str], cell: str) -> list[str]:
    body = body_range(lines)
    pre = "CELL " + cell
    out = []
    for i, ln in enumerate(lines, start=1):
        if i in body and (ln == pre or ln.startswith(pre + " ")):
            out.append(ln)
    return out


def check_cell_tag(ctx: Ctx, tag: Tag, label: str) -> list[str]:
    """EV:CELL <cell_id> evidence/<stem>: exactly one 'CELL <cell_id> ...' body line in
    <stem>-O0.txt and in <stem>-O2.txt; headers name the audited commit; when the two
    lines differ, the citing report line holds both lines."""
    where = f"{label}:{tag.line}"
    disp = f"EV:CELL {tag.cell} {tag.target}"
    stem_path, err = resolve_evidence(ctx, tag.target + "-O0.txt")
    if stem_path is None:
        return [f"{where}: {disp}: {err}"]
    ev_dir = stem_path.parent
    stem = stem_path.name[:-len("-O0.txt")]
    probs: list[str] = []
    found: dict[str, str] = {}
    for lv in ("O0", "O2"):
        f = ev_dir / f"{stem}-{lv}.txt"
        lines = ctx.lines_of(f)
        if lines is None:
            probs.append(f"{where}: {disp}: evidence/{stem}-{lv}.txt not found")
            continue
        commit = header_value(lines, "commit")
        if ctx.base_commit and not lib.same_commit(commit, ctx.base_commit):
            probs.append(f"{where}: {disp}: evidence commit {commit} of {stem}-{lv}.txt is not the audited commit {ctx.base_commit}")
        hits = cell_lines(lines, tag.cell)
        if not hits:
            probs.append(f"{where}: {disp}: cell {tag.cell} not found in {stem}-{lv}.txt")
        elif len(hits) > 1:
            probs.append(f"{where}: {disp}: cell {tag.cell} printed more than once in {stem}-{lv}.txt")
        else:
            found[lv] = hits[0]
    if len(found) == 2 and found["O0"] != found["O2"]:
        missing = [lv for lv in ("O0", "O2")
                   if found[lv] not in tag.text and found[lv][len("CELL " + tag.cell):].strip() not in tag.text]
        if missing:
            probs.append(f"{where}: {disp}: -O0 and -O2 lines of {tag.cell} differ; the citing line must hold both")
    return probs


def contract_row_problems(line: str, label: str, lno: int) -> list[str]:
    """One cell row: exactly one CONTRACT=<value> from CONTRACT_VALUES; SILENT_DROP and
    WRONG need FINDING F-<n>; NA only on NA_SCRIPT or NA_JUSTIFIED rows."""
    where = f"{label}:{lno}"
    vals = CONTRACT_RE.findall(line)
    if not vals:
        return [f"{where}: cell row has no CONTRACT= field"]
    if len(vals) > 1:
        return [f"{where}: cell row has {len(vals)} CONTRACT= fields"]
    v = vals[0]
    if v not in CONTRACT_VALUES:
        return [f"{where}: CONTRACT={v} is not one of " + ", ".join(CONTRACT_VALUES)]
    probs: list[str] = []
    if v in ("SILENT_DROP", "WRONG") and not FINDING_RE.search(line):
        probs.append(f"{where}: CONTRACT={v} requires FINDING F-<n>")
    if v == "NA" and "NA_SCRIPT" not in line and "NA_JUSTIFIED" not in line:
        probs.append(f"{where}: CONTRACT=NA is allowed only on NA_SCRIPT or NA_JUSTIFIED cells")
    return probs


def oracle_sets(ctx: Ctx) -> list[str]:
    ev = ctx.report_dir / "evidence"
    if not ev.is_dir():
        return []
    return sorted(p.name[:-len(".ref.txt")] for p in ev.glob("*.ref.txt"))


FROM_RE_ORACLE = re.compile(r"^evidence/([A-Za-z0-9_.-]+(?:/[A-Za-z0-9_.-]+)*):([0-9]+)$")


def copy_measured_from(spec: Path, ev: Path, tmp: Path) -> None:
    """Copy every file a spec cites in measured_from from ev into tmp, same relative path.

    ref_oracle.py resolves "evidence/<rel>:<line>" as <evidence dir>/<rel> and rejects any
    <rel> with a ".." component (FROM_RE). measured_from is a per-case field; a top-level
    field, if present, is handled the same way.
    """
    try:
        data = json.loads(spec.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return
    refs: list[str] = []
    if isinstance(data, dict):
        if isinstance(data.get("measured_from"), str):
            refs.append(data["measured_from"])
        cases = data.get("cases")
        if isinstance(cases, list):
            for c in cases:
                if isinstance(c, dict) and isinstance(c.get("measured_from"), str):
                    refs.append(c["measured_from"])
    ev_res = ev.resolve()
    tmp_res = tmp.resolve()
    for ref in refs:
        m = FROM_RE_ORACLE.match(ref)
        if not m or ".." in m.group(1).split("/"):
            continue
        rel = m.group(1)
        src = (ev / rel).resolve()
        dst = (tmp / rel).resolve()
        if ev_res not in src.parents or tmp_res not in dst.parents:
            continue
        if src.is_file() and not dst.exists():
            dst.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(src, dst)


def rerun_oracle_problems(ctx: Ctx, timeout: float = 600.0) -> list[str]:
    """Authenticity: re-run ref_oracle.py on evidence/src/<name>.ref.json; the .ref.txt
    must match byte for byte. Also checks that the saved spec equals the copy."""
    probs: list[str] = []
    ev = ctx.report_dir / "evidence"
    script = Path(__file__).resolve().parent / "ref_oracle.py"
    for name in oracle_sets(ctx):
        spec = ev / "src" / f"{name}.ref.json"
        if not spec.is_file():
            probs.append(f"evidence/{name}.ref.txt: evidence/src/{name}.ref.json not found")
            continue
        tmp = Path(tempfile.mkdtemp(prefix="nscad-evoracle-", dir="/tmp"))
        try:
            copy_measured_from(spec, ev, tmp)
            cmd = [sys.executable, str(script), "--spec", str(spec), "--evidence-dir", str(tmp),
                   "--name", name, "--root", str(ctx.root)]
            try:
                proc = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=timeout,
                                      text=True, errors="replace")
                rc, out = proc.returncode, proc.stdout
            except subprocess.TimeoutExpired:
                rc, out = None, "timeout"
            new = tmp / f"{name}.ref.txt"
            if rc not in (0, 1) or not new.is_file():
                tail_ = [ln for ln in out.splitlines() if ln.strip()][-2:]
                probs.append(f"evidence/{name}.ref.txt: oracle re-run failed (exit {rc}): " + " / ".join(tail_))
            elif new.read_bytes() != (ev / f"{name}.ref.txt").read_bytes():
                probs.append(f"evidence/{name}.ref.txt: oracle re-run output differs from the evidence file")
        finally:
            shutil.rmtree(tmp, ignore_errors=True)
    return probs


def doc_tags(ctx: Ctx, text: str, label: str) -> tuple[list[Tag], list[str]]:
    """Every tag outside fenced code, validated."""
    tags: list[Tag] = []
    probs: list[str] = []
    for lno, ln in unfenced_lines(text):
        t, p = parse_tags(ln, lno)
        probs.extend(f"{label}:{x[5:]}" if x.startswith("line ") else x for x in p)
        for tag in t:
            probs.extend(check_tag(ctx, tag, label))
        tags.extend(t)
    return tags, probs


def level_pair_problems(ctx: Ctx, block: Block, tags: list[Tag], label: str) -> list[str]:
    """A probe whose -O0/-O2 outputs differ must be cited at both levels in the same block."""
    probs: list[str] = []
    cited = {t.path for t in tags if t.path is not None}
    for t in tags:
        if t.kind != "MEASURED" or t.path is None:
            continue
        m = OUTPUT_RE.match(t.path.name)
        if not m or m.group(2):
            continue
        cmp_lines = ctx.lines_of(t.path.parent / f"{m.group(1)}.compare.txt") or []
        if "result: DIFFERENT" in cmp_lines:
            other = t.path.parent / f"{m.group(1)}-{'O2' if m.group(3) == 'O0' else 'O0'}.txt"
            if other not in cited:
                probs.append(f"{label}:{block.start}: -O0 and -O2 outputs of {m.group(1)} differ; cite both levels")
    return sorted(set(probs))


# ---------------------------------------------------------------------------
# Evidence sets (run_probe.py / run_red_test.py output)
# ---------------------------------------------------------------------------

@dataclass
class EvSet:
    stem: str
    kind: str                  # probe or red
    commit: str | None
    driver_sha: str | None = None


def evidence_sets(ctx: Ctx) -> tuple[list[EvSet], list[str]]:
    ev = ctx.report_dir / "evidence"
    sets: list[EvSet] = []
    probs: list[str] = []
    if not ev.is_dir():
        return sets, probs
    for cmd in sorted(ev.glob("*.commands.txt")):
        stem = cmd.name[:-len(".commands.txt")]
        if (ev / f"{stem}-O0.txt").is_file() or (ev / f"{stem}-O2.txt").is_file():
            need = [f"{stem}-O0.txt", f"{stem}-O2.txt", f"{stem}.compare.txt", f"src/{stem}.cpp"]
            miss = [n for n in need if not (ev / n).is_file()]
            if miss:
                probs.append(f"evidence/{stem}: probe set incomplete, missing " + ", ".join(miss))
                continue
            l0 = ctx.lines_of(ev / f"{stem}-O0.txt") or []
            l2 = ctx.lines_of(ev / f"{stem}-O2.txt") or []
            c0, c2 = header_value(l0, "commit"), header_value(l2, "commit")
            if header_value(l0, "tool") != "scripts/run_probe.py":
                probs.append(f"evidence/{stem}-O0.txt: header does not name scripts/run_probe.py")
            if c0 != c2:
                probs.append(f"evidence/{stem}: -O0 and -O2 headers name different commits")
            if ctx.base_commit and not lib.same_commit(c0, ctx.base_commit):
                probs.append(f"evidence/{stem}: evidence commit {c0} is not the audited commit {ctx.base_commit}")
            drv = (ev / "src" / f"{stem}.cpp").read_bytes()
            want = sha256_bytes(drv)
            shas = list(header_inputs(l0, "driver").values()) + list(header_inputs(l2, "driver").values())
            if len(shas) != 2 or any(s != want for s in shas):
                probs.append(f"evidence/{stem}: driver sha256 in the headers does not match evidence/src/{stem}.cpp")
            sets.append(EvSet(stem, "probe", c0, want))
        elif (ev / f"{stem}.result.txt").is_file():
            need = [f"{stem}.base-O0.txt", f"{stem}.base-O2.txt"]
            miss = [n for n in need if not (ev / n).is_file()]
            if not (ev / "src" / stem).is_dir():
                miss.append(f"src/{stem}/")
            if miss:
                probs.append(f"evidence/{stem}: red-test set incomplete, missing " + ", ".join(miss))
                continue
            res = ctx.lines_of(ev / f"{stem}.result.txt") or []
            commit = header_value(res, "base_commit")
            if ctx.base_commit and not lib.same_commit(commit, ctx.base_commit):
                probs.append(f"evidence/{stem}: base commit {commit} is not the audited commit {ctx.base_commit}")
            for lv in ("O0", "O2"):
                lines = ctx.lines_of(ev / f"{stem}.base-{lv}.txt") or []
                if not lib.same_commit(header_value(lines, "commit"), commit):
                    probs.append(f"evidence/{stem}.base-{lv}.txt: commit differs from {stem}.result.txt")
                for dest, sha in header_inputs(lines, "overlay").items():
                    copy = ev / "src" / stem / dest
                    if not copy.is_file() or sha256_bytes(copy.read_bytes()) != sha:
                        probs.append(f"evidence/{stem}.base-{lv}.txt: overlay {dest} does not match evidence/src/{stem}/{dest}")
            sets.append(EvSet(stem, "red", commit))
        else:
            probs.append(f"evidence/{cmd.name}: commands file without a probe or red-test result")
    return sets, probs


def body_bytes(data: bytes) -> bytes:
    i = data.find(b"\nrun: ")
    return data[i + 1:] if i >= 0 else data


def rerun_probe_problems(ctx: Ctx, sets: list[EvSet], timeout: float = 600.0) -> list[str]:
    """Authenticity: re-run run_probe.py on evidence/src/<stem>.cpp; output bodies must match byte for byte.

    When the recorded evidence header names `plan:` and `q5_sha256:`, resolves that plan file
    beside `evidence/` (works in both live /tmp/nscad-plan/ and archived plan-*-history/),
    verifies `q5_sha256`, and re-runs `run_probe.py --plan`.
    """
    probs: list[str] = []
    ev = ctx.report_dir / "evidence"
    script = Path(__file__).resolve().parent / "run_probe.py"
    for s in sets:
        if s.kind != "probe" or not s.commit:
            continue
        old_o0 = ev / f"{s.stem}-O0.txt"
        old_lines = ctx.lines_of(old_o0) or []
        plan_name = header_value(old_lines, "plan")
        q5_sha = header_value(old_lines, "q5_sha256")
        plan_path: Path | None = None
        if plan_name or q5_sha:
            if not plan_name or not q5_sha:
                probs.append(
                    f"evidence/{s.stem}-O0.txt: incomplete Q5 probe header (need both 'plan:' and 'q5_sha256:')"
                )
                continue
            plan_path = ctx.report_dir / plan_name
            if not plan_path.is_file():
                probs.append(
                    f"evidence/{s.stem}-O0.txt: header plan {plan_name!r} not found in {ctx.report_dir}"
                )
                continue
            actual_q5 = plan_schema.q5_production_sha256(
                plan_path.read_text(encoding="utf-8", errors="replace"), plan_name
            )
            if actual_q5 != q5_sha:
                probs.append(
                    f"evidence/{s.stem}-O0.txt: header q5_sha256 {q5_sha[:12]} does not match "
                    f"{plan_name} ({actual_q5[:12] or 'none'})"
                )
                continue
        tmp = Path(tempfile.mkdtemp(prefix="nscad-evcheck-", dir="/tmp"))
        try:
            cmd = [sys.executable, str(script), "--driver", str(ev / "src" / f"{s.stem}.cpp"),
                   "--evidence-dir", str(tmp), "--name", s.stem, "--commit", s.commit, "--root", str(ctx.root)]
            if plan_path is not None:
                cmd += ["--plan", str(plan_path)]
            try:
                proc = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=timeout,
                                      text=True, errors="replace")
                rc, out = proc.returncode, proc.stdout
            except subprocess.TimeoutExpired:
                rc, out = None, "timeout"
            if rc not in (0, 1, 4):
                tail = [ln for ln in out.splitlines() if ln.strip()][-2:]
                probs.append(f"evidence/{s.stem}: probe re-run failed (exit {rc}): " + " / ".join(tail))
                continue
            for lv in ("O0", "O2"):
                new = tmp / f"{s.stem}-{lv}.txt"
                old = ev / f"{s.stem}-{lv}.txt"
                if not new.is_file():
                    probs.append(f"evidence/{s.stem}-{lv}.txt: probe re-run wrote no output")
                elif body_bytes(new.read_bytes()) != body_bytes(old.read_bytes()):
                    probs.append(f"evidence/{s.stem}-{lv}.txt: probe re-run output body differs from the evidence file")
        finally:
            shutil.rmtree(tmp, ignore_errors=True)
    return probs


def rerun_red_problems(ctx: Ctx, sets: list[EvSet], timeout: float = 3600.0,
                       script: Path | None = None) -> list[str]:
    """Authenticity: re-run run_red_test.py for every red set with the archived overlays
    (evidence/src/<stem>/<dest>), the recorded base (and fixed) commit and test names; the
    result table rows and the verdict line must equal the recorded <stem>.result.txt."""
    probs: list[str] = []
    ev = ctx.report_dir / "evidence"
    script = script or Path(__file__).resolve().parent / "run_red_test.py"

    def table_and_verdict(lines: list[str]) -> list[str]:
        return [
            ln.rstrip()
            for ln in lines
            if ln.startswith("|") or ln.startswith("verdict: ") or ln.startswith("mode: ")
        ]

    for s in sets:
        if s.kind != "red":
            continue
        rel = f"evidence/{s.stem}.result.txt"
        lines = ctx.lines_of(ev / f"{s.stem}.result.txt") or []
        base = header_value(lines, "base_commit")
        fixed = header_value(lines, "fixed_commit")
        mode = header_value(lines, "mode")
        dests = [ln[len("overlay: "):].strip() for ln in lines if ln.startswith("overlay: ")]
        names = [cells[0] for cells in result_rows(lines).values() if cells]
        if not base or not dests or not names:
            probs.append(f"{rel}: cannot re-run (missing base_commit, overlay lines or test rows)")
            continue
        tmp = Path(tempfile.mkdtemp(prefix="nscad-evcheck-", dir="/tmp"))
        try:
            cmd = [sys.executable, str(script)]
            for dest in dests:
                cmd += ["--overlay", f"{dest}={ev / 'src' / s.stem / dest}"]
            for n in names:
                cmd += ["--test", n]
            cmd += ["--evidence-dir", str(tmp), "--name", s.stem, "--commit", base, "--root", str(ctx.root)]
            if fixed:
                cmd += ["--fixed", fixed]
            if mode == "test-gap-green":
                cmd += ["--expect-green"]
            try:
                proc = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=timeout,
                                      text=True, errors="replace")
                rc, out = proc.returncode, proc.stdout
            except subprocess.TimeoutExpired:
                rc, out = None, "timeout"
            new = tmp / f"{s.stem}.result.txt"
            if not new.is_file():
                tail = [ln for ln in out.splitlines() if ln.strip()][-2:]
                probs.append(f"{rel}: red-test re-run wrote no result (exit {rc}): " + " / ".join(tail))
                continue
            new_lines = new.read_text(encoding="utf-8", errors="replace").splitlines()
            if table_and_verdict(new_lines) != table_and_verdict(lines):
                probs.append(f"{rel}: red-test re-run result table or verdict differs from the evidence file")
        finally:
            shutil.rmtree(tmp, ignore_errors=True)
    return probs


def driver_shas(ctx: Ctx, tags: list[Tag]) -> dict[str, list[int]]:
    """driver sha256 -> report lines, for EV:MEASURED tags that cite probe output."""
    out: dict[str, list[int]] = {}
    for t in tags:
        if t.kind != "MEASURED" or t.path is None or not t.path.is_file():
            continue
        lines = ctx.lines_of(t.path) or []
        for sha in header_inputs(lines, "driver").values():
            out.setdefault(sha, []).append(t.line)
    return out


def independence_problems(ctx: Ctx, internal_tags: list[Tag], verify_tags: list[Tag]) -> list[str]:
    own = driver_shas(ctx, internal_tags)
    probs: list[str] = []
    for sha, lines in sorted(driver_shas(ctx, verify_tags).items()):
        if sha in own:
            probs.append(f"verify.md:{lines[0]}: cites probe output whose driver sha256 {sha[:12]} is the internal "
                         f"auditor's (internal.md:{own[sha][0]}); the verifier must run its own driver")
    return probs


def manifest_problems(ctx: Ctx, sets: list[EvSet], reproduce: Path) -> list[str]:
    text = reproduce.read_text(encoding="utf-8", errors="replace") if reproduce.is_file() else ""
    return [f"reproduce.md: evidence set {s.stem} is not listed" for s in sets if s.stem not in text]


# ---------------------------------------------------------------------------
# Report checks
# ---------------------------------------------------------------------------

def non_source(tags: list[Tag]) -> bool:
    return any(t.kind != "SOURCE" for t in tags)


STAGED_INDEX_FORMAT = "Format: staged-index-v2"


def is_staged_index_v2(text: str) -> bool:
    """True when internal.md declares the thin staged-index-v2 format."""
    return any(ln.strip() == STAGED_INDEX_FORMAT for ln in text.splitlines()[:30])


def pass_report_files(adir: Path) -> list[Path]:
    """Return sorted markdown report files under <adir>/passes/."""
    pdir = adir / "passes"
    if not pdir.is_dir():
        return []
    return sorted(p for p in pdir.rglob("*.md") if p.is_file())


def check_pass_report(ctx: Ctx, text: str, label: str) -> tuple[list[Tag], list[str], int]:
    """Validate evidence tags and level-pairs inside one pass report."""
    tags, probs = doc_tags(ctx, text, label)
    claims = 0
    is_cells = label.endswith("/cells.md")
    all_blocks = blocks(text)
    if is_cells:
        for b in all_blocks:
            if b.kind != "row":
                continue
            bt = tags_in(tags, b)
            if bt:
                claims += 1
                probs.extend(level_pair_problems(ctx, b, bt, label))
        return tags, probs, claims

    sec_counts: dict[str, int] = {}
    for b in all_blocks:
        sec = b.h2.lower()
        if sec:
            sec_counts[sec] = sec_counts.get(sec, 0) + 1
    for b in all_blocks:
        sec = b.h2.lower()
        if sec and (any(sec.startswith(x) for x in INTERNAL_EXEMPT) or "not executed" in sec):
            continue
        is_claim = b.kind in ("bullet", "row") or (
            b.kind == "paragraph" and bool(sec) and any(sec.startswith(x) for x in INTERNAL_CLAIM)
        )
        if not is_claim:
            continue
        if (
            sec
            and sec_counts.get(sec, 0) == 1
            and b.kind == "bullet"
            and len(b.lines) == 1
            and b.lines[0].strip() == "- none"
        ):
            continue
        claims += 1
        bt = tags_in(tags, b)
        if not bt:
            probs.append(f"{label}:{b.start}: claim {b.kind} in '## {b.h2 or 'top'}' has no evidence tag")
        else:
            probs.extend(level_pair_problems(ctx, b, bt, label))
    return tags, probs, claims


def check_internal(ctx: Ctx, text: str, label: str = "internal.md") -> tuple[list[Tag], list[str], int]:
    tags, probs = doc_tags(ctx, text, label)
    claims = 0
    unknown: list[str] = []
    all_blocks = blocks(text)
    sec_counts: dict[str, int] = {}
    for b in all_blocks:
        sec = b.h2.lower()
        if sec:
            sec_counts[sec] = sec_counts.get(sec, 0) + 1
    for b in all_blocks:
        sec = b.h2.lower()
        if not sec or any(sec.startswith(x) for x in INTERNAL_EXEMPT) or "not executed" in sec:
            continue
        if not any(sec.startswith(x) for x in INTERNAL_CLAIM):
            if b.h2 not in unknown:
                unknown.append(b.h2)
            continue
        if (
            sec_counts.get(sec, 0) == 1
            and b.kind == "bullet"
            and len(b.lines) == 1
            and b.lines[0].strip() == "- none"
        ):
            continue
        claims += 1
        bt = tags_in(tags, b)
        if not bt:
            probs.append(f"{label}:{b.start}: claim {b.kind} in '## {b.h2}' has no evidence tag")
        else:
            probs.extend(level_pair_problems(ctx, b, bt, label))
    for h in unknown:
        probs.append(f"{label}: section '## {h}' is neither a claim nor an exempt section")
    return tags, probs, claims


def token_of_row(cells: list[str]) -> str | None:
    for c in cells:
        v = strip_cell(c)
        for tok in VERDICT_TOKENS:
            if v.startswith(tok):
                return tok
    return None


def check_verify(ctx: Ctx, text: str, label: str = "verify.md") -> tuple[list[Tag], list[str], int]:
    tags, probs = doc_tags(ctx, text, label)
    claims = 0
    for b in blocks(text):
        if b.kind != "row":
            continue
        cells = lib.split_cells(b.lines[0])
        tok = token_of_row(cells)
        if tok is None or tok == "INSUFFICIENT_EVIDENCE":
            continue
        claims += 1
        bt = tags_in(tags, b)
        src_only = any(strip_cell(c).startswith("SRC:") for c in cells)
        if not bt:
            probs.append(f"{label}:{b.start}: {tok} row has no evidence tag")
        elif tok == "VERIFIED" and not src_only and not non_source(bt):
            probs.append(f"{label}:{b.start}: VERIFIED row needs EV:MEASURED, EV:REFERENCE or EV:PROPERTY "
                         "(or a claim cell starting with SRC:)")
        else:
            probs.extend(level_pair_problems(ctx, b, bt, label))
    return tags, probs, claims


def verdict_items(text: str) -> dict[int, tuple[int, int, str | None]]:
    """Item number -> (heading line, last line, verdict word or None)."""
    lines = text.splitlines()
    items: dict[int, tuple[int, int, str | None]] = {}
    i = 0
    while i < len(lines):
        m = ITEM_HEAD_RE.match(lines[i])
        if not m:
            i += 1
            continue
        j = i + 1
        while j < len(lines) and not lines[j].startswith("## "):
            j += 1
        verdict = None
        for ln in lines[i:j]:
            vm = ITEM_VERDICT_RE.match(ln.strip())
            if vm:
                verdict = vm.group(1)
                break
        items[int(m.group(1))] = (i + 1, j, verdict)
        i = j
    return items


def check_verdict(ctx: Ctx, text: str, label: str = "verdict.md") -> tuple[list[Tag], list[str], int]:
    tags, probs = doc_tags(ctx, text, label)
    items = verdict_items(text)
    claims = 0
    for num, (lno, last, verdict) in sorted(items.items()):
        if verdict is None:
            probs.append(f"{label}:{lno}: Item {num} has no '**Verdict:**' line")
            continue
        if verdict not in ITEM_VERDICTS:
            probs.append(f"{label}:{lno}: Item {num} verdict {verdict!r} is not one of " + ", ".join(ITEM_VERDICTS))
            continue
        if verdict == "INSUFFICIENT_EVIDENCE":
            continue
        claims += 1
        it_tags = [t for t in tags if lno <= t.line <= last]
        if not it_tags:
            probs.append(f"{label}:{lno}: Item {num} ({verdict}) has no evidence tag")
        elif verdict in ("DEFECT", "DESIGN_DECISION") and not non_source(it_tags):
            probs.append(f"{label}:{lno}: Item {num} ({verdict}) needs EV:MEASURED, EV:REFERENCE or EV:PROPERTY")
    acts, aprobs = lib.parse_action_items(text)
    probs.extend(f"{label}: Action Items: {p}" for p in aprobs)
    for a in acts:
        nums = [int(x) for x in SOURCE_ITEM_RE.findall(a["source"])]
        if not nums:
            probs.append(f"{label}:{a['line']}: {a['id']} Source names no 'Item N'")
            continue
        for n in nums:
            if n not in items:
                probs.append(f"{label}:{a['line']}: {a['id']} Source names Item {n}, which does not exist")
            elif items[n][2] == "INSUFFICIENT_EVIDENCE":
                probs.append(f"{label}:{a['line']}: {a['id']} comes from Item {n} (INSUFFICIENT_EVIDENCE)")
    return tags, probs, claims


# ---------------------------------------------------------------------------
# Plans
# ---------------------------------------------------------------------------

def review_header(path: Path) -> tuple[str, str, str]:
    """(first line, PLAN-FILE value, PLAN-SHA256 value) of a plan review."""
    vals = [ln.strip() for ln in path.read_text(encoding="utf-8", errors="replace").splitlines() if ln.strip()][:3]
    vals += [""] * (3 - len(vals))
    pf = vals[1][len("PLAN-FILE:"):].strip() if vals[1].startswith("PLAN-FILE:") else ""
    ps = vals[2][len("PLAN-SHA256:"):].strip() if vals[2].startswith("PLAN-SHA256:") else ""
    return vals[0], pf, ps


def plan_versions(plan_dir: Path) -> tuple[list[tuple[int, Path, Path]], list[str]]:
    """Versions (n, plan-vn.md, plan-review-vn.md) in order, with every naming/binding problem."""
    probs: list[str] = []
    if not plan_dir.is_dir():
        return [], [f"plan dir {plan_dir} does not exist"]
    for old in ("plan.md", "plan-review.md"):
        if (plan_dir / old).exists():
            probs.append(f"{old}: old unversioned name; use plan-vN.md / plan-review-vN.md")
    plans = {int(m.group(1)): p for p in plan_dir.iterdir() if (m := PLAN_V_RE.match(p.name))}
    reviews = {int(m.group(1)): p for p in plan_dir.iterdir() if (m := REVIEW_V_RE.match(p.name))}
    if not plans:
        probs.append("no plan-v1.md")
        return [], probs
    top = max(plans)
    for n in sorted(plans):
        if n > MAX_PLAN_VERSIONS:
            probs.append(
                f"plan-v{n}.md: at most {MAX_PLAN_VERSIONS} plan versions "
                "(one revision + one bounded close-out round)"
            )
    for n in range(1, top + 1):
        if n not in plans:
            probs.append(f"plan-v{n}.md missing (versions must be 1..{top} without gaps)")
    for n in sorted(reviews):
        if n not in plans:
            probs.append(f"plan-review-v{n}.md has no plan-v{n}.md")
    out: list[tuple[int, Path, Path]] = []
    for n in sorted(plans):
        rv = reviews.get(n)
        if rv is None:
            probs.append(f"plan-review-v{n}.md missing (every plan version needs its review)")
            continue
        first, pf, ps = review_header(rv)
        want = "VERDICT: PASS" if n == top else "VERDICT: REVISE"
        if not first.startswith(want):
            probs.append(f"{rv.name}: first line must start with {want!r}, got {first[:60]!r}")
        if pf != f"plan-v{n}.md":
            probs.append(f"{rv.name}: second line must be 'PLAN-FILE: plan-v{n}.md'")
        actual = sha256_bytes(plans[n].read_bytes())
        if not re.fullmatch(r"[0-9a-f]{64}", ps):
            probs.append(f"{rv.name}: third line must be 'PLAN-SHA256: <64 hex>'")
        elif ps != actual:
            probs.append(f"{rv.name}: PLAN-SHA256 {ps[:12]} does not match plan-v{n}.md {actual[:12]} "
                         "(plan edited after review)")
        out.append((n, plans[n], rv))
    return out, probs


def proposed_problems(text: str, label: str) -> list[str]:
    """PROPOSED:ACT- ids only in 'Included? = No' rows or under '## Proposed Backlog Additions'."""
    probs: list[str] = []
    h2 = ""
    header: list[str] | None = None
    for lno, ln in unfenced_lines(text):
        if ln.startswith("## "):
            h2 = ln[3:].strip()
        s = ln.strip()
        if not s.startswith("|"):
            header = None
        elif header is None:
            header = [strip_cell(c) for c in lib.split_cells(s)]
            continue
        if not lib.PROPOSED_ACT_RE.search(ln):
            continue
        if h2.lower().startswith("proposed backlog additions"):
            continue
        if header is not None and s.startswith("|"):
            inc = next((k for k, c in enumerate(header) if c.startswith("Included")), None)
            cells = lib.split_cells(s)
            if inc is not None and inc < len(cells) and strip_cell(cells[inc]).lower().startswith("no"):
                continue
        probs.append(f"{label}:{lno}: PROPOSED:ACT- id outside an 'Included? = No' row or "
                     "'## Proposed Backlog Additions'")
    return probs


def balanced_case(text: str, name: str) -> str | None:
    """TEST_CASE(name) through its matching closing brace (strings, chars and comments skipped)."""
    m = re.search(r"TEST_CASE\(\s*" + re.escape(name) + r"\s*\)", text)
    if not m:
        return None
    i = text.find("{", m.end())
    if i < 0:
        return None
    depth = 0
    k = i
    n = len(text)
    while k < n:
        c = text[k]
        if c in "\"'":
            q = c
            k += 1
            while k < n and text[k] != q:
                k += 2 if text[k] == "\\" else 1
        elif text.startswith("//", k):
            k = text.find("\n", k)
            if k < 0:
                return None
        elif text.startswith("/*", k):
            k = text.find("*/", k + 2)
            if k < 0:
                return None
            k += 1
        elif c == "{":
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                return text[m.start():k + 1]
        k += 1
    return None


def norm_ws(s: str) -> str:
    return re.sub(r"\s+", " ", s).strip()


def fenced_code(text: str) -> str:
    out: list[str] = []
    fence = False
    for ln in text.splitlines():
        if ln.lstrip().startswith(BT * 3):
            fence = not fence
            continue
        if fence:
            out.append(ln)
    return "\n".join(out)


def q_sections(text: str, q: str) -> list[tuple[int, str]]:
    """(heading line, text) of every '### <q>.' subsection."""
    lines = text.splitlines()
    out: list[tuple[int, str]] = []
    for i, ln in enumerate(lines):
        if ln.startswith("### " + q + ".") or ln.startswith("### " + q + " "):
            j = i + 1
            while j < len(lines) and not lines[j].startswith(("## ", "### ")):
                j += 1
            out.append((i + 1, "\n".join(lines[i + 1:j])))
    return out


def new_test_names(text: str) -> list[str]:
    names: list[str] = []
    for _, sec in q_sections(text, "Q4"):
        for n in TEST_CASE_NAME_RE.findall(sec):
            if n not in names:
                names.append(n)
    for n in REWRITE_TEST_RE.findall(text):
        if n not in names:
            names.append(n)
    return names


RED_TEST_STATES = ("RED", "CRASH")   # base-commit states that show the defect (run_red_test.py)


def run_order(stem: str) -> tuple[str, int]:
    """Run order of a red-test stem: run_red_test.py names repeats <name>-2, <name>-3, ...,
    so <name> < <name>-2 < <name>-10 (plain lexical order would put <name>-10 and <name>-2 first)."""
    m = re.fullmatch(r"(.+)-([0-9]+)", stem)
    if m and int(m.group(2)) >= 2:
        return m.group(1), int(m.group(2))
    return stem, 1


def red_runs(ctx: Ctx) -> dict[str, list[tuple[Path, int, dict[str, str], str]]]:
    """Test name -> every (result file, row line, column -> state, stem) over evidence/*.result.txt,
    oldest run first (run_order)."""
    out: dict[str, list[tuple[Path, int, dict[str, str], str]]] = {}
    ev = ctx.report_dir / "evidence"
    results = list(ev.glob("*.result.txt")) if ev.is_dir() else []
    for res in sorted(results, key=lambda p: run_order(p.name[:-len(".result.txt")])):
        lines = ctx.lines_of(res) or []
        head = next((ln for ln in lines if ln.startswith("| Test |")), None)
        if head is None:
            continue
        cols = [c.strip() for c in head.strip().strip("|").split("|")]
        for lno, cells in result_rows(lines).items():
            if len(cells) == len(cols):
                out.setdefault(cells[0], []).append(
                    (res, lno, dict(zip(cols[1:], cells[1:])), res.name[:-len(".result.txt")]))
    return out


def red_rows(ctx: Ctx) -> dict[str, tuple[Path, int, dict[str, str], str]]:
    """Test name -> the latest run (result file, row line, column -> state, stem)."""
    return {name: runs[-1] for name, runs in red_runs(ctx).items()}


def check_plan(
    ctx: Ctx,
    text: str,
    label: str,
    run_v2: bool = True,
    prep_file: Path | None = None,
) -> tuple[list[Tag], list[str], int]:
    tags, probs = doc_tags(ctx, text, label)
    claims = 0
    for b in blocks(text):
        if not re.match(r"^Q[123][.\s]", b.h3):
            continue
        claims += 1
        if not tags_in(tags, b):
            probs.append(f"{label}:{b.start}: claim {b.kind} in '### {b.h3}' has no evidence tag")
    runs = red_runs(ctx)
    v2 = plan_schema.is_plan_v2_schema(text)
    code = plan_schema.post_edit_q5_code(text) if v2 else fenced_code(text)
    patched_test_files = plan_schema.apply_q5_test_files(ctx, text, label) if v2 else {}
    pure_test_gap_test_only = (
        v2
        and plan_schema.is_pure_test_gap_plan(ctx.root, text, label)
        and plan_schema.is_test_only_q5(text, label)
    )
    for name in new_test_names(text):
        cand = runs.get(name)
        if not cand:
            probs.append(f"{label}: new test {name}: no run_red_test.py result row in evidence/*.result.txt")
            continue
        # The run the plan cites decides; without a cited run the latest run is reported.
        cited = [h for h in cand
                 if any(t.kind == "MEASURED" and t.path == h[0] and t.start <= h[1] <= t.end for t in tags)]
        res, lno, states, stem = cited[-1] if cited else cand[-1]
        res_mode = header_value(ctx.lines_of(res) or [], "mode")
        if pure_test_gap_test_only:
            if res_mode != "test-gap-green":
                probs.append(
                    f"{label}: TEST_GAP test {name}: must use run_red_test.py --expect-green "
                    f"(missing 'mode: test-gap-green' in {res.name})"
                )
            bad = {c: s for c, s in states.items() if c.startswith("base ") and s != "GREEN"}
            if bad or not any(c.startswith("base ") for c in states):
                probs.append(
                    f"{label}: TEST_GAP test {name}: not GREEN on base at both levels ({res.name}:{lno})"
                )
        else:
            if res_mode == "test-gap-green":
                probs.append(
                    f"{label}: new test {name}: mode 'test-gap-green' (--expect-green) is allowed ONLY "
                    f"for pure TEST_GAP plans editing nscad/tests/ only ({res.name}:{lno})"
                )
            bad = {c: s for c, s in states.items() if c.startswith("base ") and s not in RED_TEST_STATES}
            if bad or not any(c.startswith("base ") for c in states):
                probs.append(f"{label}: new test {name}: not RED (or CRASH) on base at both levels ({res.name}:{lno})")
        if not cited:
            probs.append(f"{label}: new test {name}: plan cites no EV:MEASURED evidence/{res.name}:{lno}")
        overlay_dir = ctx.report_dir / "evidence" / "src" / stem
        overlay = None
        for f in sorted(overlay_dir.rglob("*")) if overlay_dir.is_dir() else []:
            if f.is_file():
                body = balanced_case(f.read_text(encoding="utf-8", errors="replace"), name)
                if body is not None:
                    overlay = (f, body)
                    break
        if overlay is None:
            probs.append(f"{label}: new test {name}: TEST_CASE not found in evidence/src/{stem}/")
            continue
        planned = None
        if v2 and patched_test_files:
            for ftext in patched_test_files.values():
                planned = balanced_case(ftext, name)
                if planned is not None:
                    break
        if planned is None:
            planned = balanced_case(code, name)
        if planned is None:
            probs.append(f"{label}: new test {name}: plan has no fenced TEST_CASE({name}) code to compare")
        elif norm_ws(planned) != norm_ws(overlay[1]):
            rel_o = overlay[0].relative_to(ctx.report_dir).as_posix()
            probs.append(f"{label}: new test {name}: Q5 code differs from the red-run overlay {rel_o} "
                         "(whitespace-normalised)")
    if v2 and run_v2:
        probs.extend(plan_schema.check_plan_v2(ctx, text, label, prep_file=prep_file))
        probs.extend(_check_plan_q5_probes(ctx, text, label, tags, prep_file=prep_file))
    return tags, probs, claims


# ---------------------------------------------------------------------------
# Q5-patched probe, copy-driver, and oracle measured_from checks
# ---------------------------------------------------------------------------

_PROBE_OUT_RE = re.compile(r"^(.+)-O[02]\.txt$")
_MEASURED_FROM_ZREV_RE = re.compile(r"^evidence/(zrev-v([0-9]+)-.+-O[02]\.txt):([0-9]+)$")


def _sig_return_and_params(signature: str, fname: str = "") -> tuple[str, list[str]] | None:
    """Parse normalized (return_type, param_types) from a codebase_index signature string."""
    s = signature.strip()
    lp = s.find("(")
    if lp <= 0:
        return None
    depth = 0
    rp = -1
    for j in range(lp, len(s)):
        if s[j] == "(":
            depth += 1
        elif s[j] == ")":
            depth -= 1
            if depth == 0:
                rp = j
                break
    if rp == -1:
        return None
    ret_raw = s[:lp].strip()
    if fname:
        ret_raw = re.sub(rf"(?:\b[A-Za-z_][A-Za-z0-9_]*::)*\b{re.escape(fname)}\s*$", "", ret_raw).strip()
    ret = lib._norm_cpp_type(ret_raw)
    params = lib._parse_cpp_param_types(s[lp + 1:rp])
    return ret, params


def _extract_local_return_type(src_lines: list[str], func_rec: dict) -> str:
    """Extract normalized return type preceding short_name in a parsed local C++ definition."""
    sline = max(1, int(func_rec.get("start_line", 1)))
    eline = min(len(src_lines), int(func_rec.get("end_line", sline)))
    chunk = "\n".join(src_lines[sline - 1:min(eline, sline + 8)])
    clean = lib._strip_cpp_for_scan(chunk)
    brace = clean.find("{")
    if brace >= 0:
        clean = clean[:brace]
    header_s = lib._strip_leading_templates_and_attrs(clean)
    short = str(func_rec.get("short_name", ""))
    owner = str(func_rec.get("owner_qual", ""))
    target = f"{owner}::{short}" if owner else short
    idx = header_s.find(target)
    if idx < 0:
        idx = header_s.find(short)
    if idx <= 0:
        return ""
    ret = header_s[:idx].strip()
    ret = re.sub(r"\b(?:static|inline|constexpr|consteval|virtual|explicit|extern)\b", "", ret).strip()
    return lib._norm_cpp_type(ret)


def _driver_defines_changed_copy(driver_cpp: Path, changed_fns: list[dict]) -> list[str]:
    """Return descriptions of any local definition in driver_cpp copying a changed function."""
    if not driver_cpp.is_file():
        return []
    raw = driver_cpp.read_text(encoding="utf-8", errors="replace")
    src_lines = raw.splitlines()
    parsed = lib.parse_cpp_functions(raw)

    changed_targets: list[tuple[str, tuple[str, list[str]] | None]] = []
    for fn in changed_fns:
        fname = str(fn.get("name", ""))
        sig = str(fn.get("signature", ""))
        if fname:
            changed_targets.append((fname, _sig_return_and_params(sig, fname)))

    bad: list[str] = []
    for rec in parsed:
        if not rec.get("is_definition"):
            continue
        short = str(rec.get("short_name", ""))
        if not short or short == "main":
            continue
        l_params = list(rec.get("param_types", []))
        l_ret = _extract_local_return_type(src_lines, rec)
        for fname, sig_info in changed_targets:
            if short == fname:
                bad.append(f"local definition {short!r} (same name as changed function {fname!r})")
                break
            if sig_info is not None and l_ret:
                c_ret, c_params = sig_info
                if c_ret and l_ret == c_ret and l_params == c_params:
                    bad.append(
                        f"local definition {short!r} (same signature {c_ret}({', '.join(c_params)}) "
                        f"as changed function {fname!r})"
                    )
                    break
    return bad


_CPP_KEYWORDS: frozenset[str] = frozenset({
    "alignas", "alignof", "auto", "bool", "break", "case", "catch", "char", "class",
    "const", "consteval", "constexpr", "constinit", "continue", "decltype", "default",
    "delete", "do", "double", "else", "enum", "explicit", "extern", "false", "final",
    "float", "for", "friend", "goto", "if", "inline", "int", "long", "mutable",
    "namespace", "new", "noexcept", "nullptr", "operator", "override", "private",
    "protected", "public", "return", "short", "signed", "sizeof", "static", "struct",
    "switch", "template", "this", "throw", "true", "try", "typedef", "typename",
    "union", "unsigned", "using", "virtual", "void", "volatile", "while",
})

_VALID_AST_FN_KINDS: frozenset[str] = frozenset({
    "FunctionDecl",
    "CXXMethodDecl",
    "CXXConstructorDecl",
    "CXXDestructorDecl",
    "CXXConversionDecl",
})


_IDENT_RE = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")


def _resolve_fn_owner_short(fn: dict) -> str:
    """Resolve short class/struct owner name from owner_type, or deterministically for ctor/dtor/conversion."""
    owner = str(fn.get("owner_type", "") or "").strip()
    if owner:
        tail = owner.rsplit("::", 1)[-1].strip()
        if _IDENT_RE.fullmatch(tail):
            return tail
    kind = str(fn.get("kind", "") or "")
    fname = str(fn.get("name", "") or "").strip()
    if kind == "CXXConstructorDecl" and _IDENT_RE.fullmatch(fname):
        return fname
    if kind == "CXXDestructorDecl" and fname.startswith("~") and _IDENT_RE.fullmatch(fname[1:]):
        return fname[1:]
    if kind == "CXXConversionDecl":
        qn = str(fn.get("qualified_name", "") or "").strip()
        parts = [p.strip() for p in qn.split("::") if p.strip()]
        if len(parts) >= 2 and parts[-2] != "(anon)" and _IDENT_RE.fullmatch(parts[-2]):
            return parts[-2]
    return ""


def _changed_fn_call_metadata_problem(fn: dict) -> str | None:
    """Fail-closed check that a changed_functions entry carries valid AST call metadata."""
    fname = str(fn.get("name", "") or "<unnamed>")
    kind = str(fn.get("kind", "") or "")
    if kind not in _VALID_AST_FN_KINDS:
        return (
            f"prep changed_functions entry {fname!r} has missing or invalid AST kind {kind!r} "
            "(regenerate plan-prep.json)"
        )
    if kind == "CXXMethodDecl":
        owner = str(fn.get("owner_type", "") or "").strip()
        owner_short = owner.rsplit("::", 1)[-1] if owner else ""
        if not owner_short:
            return f"prep changed_functions entry {fname!r} (CXXMethodDecl) is missing owner_type"
        if not isinstance(fn.get("is_static_method"), bool):
            return f"prep changed_functions entry {fname!r} (CXXMethodDecl) is missing boolean is_static_method"
    elif kind in ("CXXConstructorDecl", "CXXDestructorDecl", "CXXConversionDecl"):
        if not _resolve_fn_owner_short(fn):
            return f"prep changed_functions entry {fname!r} ({kind}) cannot resolve owner type"
    return None


def _has_direct_owner_temp_call(clean: str, owner_short: str, fname: str) -> bool:
    """True when clean contains OwnerShort{...}.fname( or OwnerShort(...).fname( (with nested delimiters)."""
    esc_o = re.escape(owner_short)
    esc_f = re.escape(fname)
    call_after = re.compile(rf"\s*\.\s*{esc_f}\s*\(")
    n = len(clean)
    for m in re.finditer(rf"(?<![A-Za-z0-9_]){esc_o}\s*([\({{])", clean):
        open_ch = m.group(1)
        close_ch = ")" if open_ch == "(" else "}"
        pos = m.end() - 1
        depth = 0
        end_pos = -1
        while pos < n:
            c = clean[pos]
            if c == open_ch:
                depth += 1
            elif c == close_ch:
                depth -= 1
                if depth == 0:
                    end_pos = pos
                    break
            pos += 1
        if end_pos >= 0 and call_after.match(clean, end_pos + 1):
            return True
    return False


def _collect_owner_typed_vars(clean: str, owner_short: str) -> tuple[set[str], set[str], set[str]]:
    """Collect (direct_vars, smart_ptr_or_opt_vars, seq_container_vars) typed as owner_short."""
    esc_o = re.escape(owner_short)
    direct: set[str] = set()
    smart: set[str] = set()
    seq: set[str] = set()

    # 1) Direct declarations/params: [const] [ns::]Owner [&|*] var [, [&|*] var2 ...]
    decl_pat = re.compile(
        rf"(?<![A-Za-z0-9_>])(?:[A-Za-z_][A-Za-z0-9_]*::)*{esc_o}(?!\s*::)"
        rf"\s*(?:const\s*)?(?:[&*]\s*(?:const\s*)?)*([A-Za-z_][A-Za-z0-9_]*)"
    )
    for m in decl_pat.finditer(clean):
        var = m.group(1)
        if var not in _CPP_KEYWORDS:
            direct.add(var)
        # Scan comma-separated declarators at depth 0 up to ';' or ')'
        pos = m.end()
        n = len(clean)
        pdepth = bdepth = adepth = 0
        while pos < n:
            ch = clean[pos]
            if ch in "({[<":
                if ch == "(":
                    pdepth += 1
                elif ch == "{":
                    bdepth += 1
                elif ch == "[":
                    adepth += 1
            elif ch in ")}]":
                if ch == ")":
                    if pdepth == 0:
                        break
                    pdepth -= 1
                elif ch == "}":
                    if bdepth == 0:
                        break
                    bdepth -= 1
                elif ch == "]":
                    if adepth > 0:
                        adepth -= 1
            elif ch == ";" and pdepth == 0 and bdepth == 0 and adepth == 0:
                break
            elif ch == "," and pdepth == 0 and bdepth == 0 and adepth == 0:
                cm = re.match(r"\s*(?:[&*]\s*(?:const\s*)?)*([A-Za-z_][A-Za-z0-9_]*)", clean[pos + 1:])
                if cm and cm.group(1) not in _CPP_KEYWORDS:
                    # Only treat as another declarator of the same type if NOT followed by another type name
                    tail_after = clean[pos + 1 + cm.end():].lstrip()
                    if not tail_after or tail_after[0] in (",", ";", "=", "(", "{", "["):
                        direct.add(cm.group(1))
            pos += 1

    # 2) auto var = [ns::]Owner(...|{...)
    auto_pat = re.compile(
        rf"(?<![A-Za-z0-9_])auto\s*(?:[&*]\s*)*([A-Za-z_][A-Za-z0-9_]*)\s*=\s*"
        rf"(?:[A-Za-z_][A-Za-z0-9_]*::)*{esc_o}\s*[\({{]"
    )
    for m in auto_pat.finditer(clean):
        if m.group(1) not in _CPP_KEYWORDS:
            direct.add(m.group(1))

    # 3) std::optional/unique_ptr/shared_ptr<Owner> var
    smart_pat = re.compile(
        rf"\b(?:std::)?(?:optional|unique_ptr|shared_ptr)\s*<\s*(?:const\s+)?"
        rf"(?:[A-Za-z_][A-Za-z0-9_]*::)*{esc_o}\s*>\s*(?:const\s*)?(?:[&*]\s*)*([A-Za-z_][A-Za-z0-9_]*)"
    )
    for m in smart_pat.finditer(clean):
        if m.group(1) not in _CPP_KEYWORDS:
            smart.add(m.group(1))

    # 4) std::vector/span/array<Owner[, N]> var
    seq_pat = re.compile(
        rf"\b(?:std::)?(?:vector|span|array)\s*<\s*(?:const\s+)?"
        rf"(?:[A-Za-z_][A-Za-z0-9_]*::)*{esc_o}(?:\s*,\s*[^>]*)?\s*>\s*(?:const\s*)?(?:[&*]\s*)*([A-Za-z_][A-Za-z0-9_]*)"
    )
    for m in seq_pat.finditer(clean):
        if m.group(1) not in _CPP_KEYWORDS:
            seq.add(m.group(1))

    # 5) Range-for `for (const auto& elem : seq_var)` binds elem as direct owner var
    if seq:
        rfor_pat = re.compile(
            r"\bfor\s*\(\s*(?:const\s+)?auto\s*(?:[&*]\s*)*([A-Za-z_][A-Za-z0-9_]*)\s*:\s*([A-Za-z_][A-Za-z0-9_]*)\s*\)"
        )
        for m in rfor_pat.finditer(clean):
            if m.group(2) in seq and m.group(1) not in _CPP_KEYWORDS:
                direct.add(m.group(1))

    return direct, smart, seq


def _is_in_owner_decl_prefix(clean: str, pos: int, owner_short: str) -> bool:
    """True when `pos` sits inside a declaration declarator for owner_short (or auto) before '=' / '[' / '('."""
    stmt_start = max(clean.rfind(";", 0, pos), clean.rfind("{", 0, pos), clean.rfind("}", 0, pos))
    prefix = clean[stmt_start + 1:pos].strip()
    if not prefix or "=" in prefix:
        return False
    return bool(re.match(
        rf"^(?:(?:const|volatile|static|mutable|constexpr)\s+)*"
        rf"(?:(?:[A-Za-z_][A-Za-z0-9_]*::)*{re.escape(owner_short)}|auto)\b",
        prefix,
    ))


def _has_owner_construction(clean: str, owner_short: str) -> bool:
    """True when clean constructs an OwnerShort object (direct temp, init, or default value decl)."""
    esc_o = re.escape(owner_short)
    # 1) Direct temporary or explicit init: Owner(...) or Owner{...}
    if re.search(rf"(?<![A-Za-z0-9_]){esc_o}\s*[\({{]", clean):
        return True
    # 2) make_unique/make_shared<Owner>(...) or new Owner
    if re.search(rf"\bmake_(?:unique|shared)\s*<\s*(?:[A-Za-z_][A-Za-z0-9_]*::)*{esc_o}\s*>", clean):
        return True
    if re.search(rf"\bnew\s+(?:[A-Za-z_][A-Za-z0-9_]*::)*{esc_o}\b", clean):
        return True
    # 3) Value variable declaration (NOT pointer/reference): [const] [ns::]Owner var [;|=|(|{|,]
    val_decl = re.compile(
        rf"(?<![A-Za-z0-9_>])(?:[A-Za-z_][A-Za-z0-9_]*::)*{esc_o}(?!\s*::)"
        rf"(?:\s+const)?\s+([A-Za-z_][A-Za-z0-9_]*)\s*(?=[;=({{,\[])"
    )
    for m in val_decl.finditer(clean):
        if m.group(1) not in _CPP_KEYWORDS:
            # Exclude function signatures like `Owner make_owner(int x) {` where '(' is followed by ')' then '{'
            # (`Owner v(1);` ends in ';', not '{').
            tail = clean[m.end():].lstrip()
            if tail.startswith("("):
                # Find matching ')'
                depth = 0
                j = 0
                while j < len(tail):
                    if tail[j] == "(":
                        depth += 1
                    elif tail[j] == ")":
                        depth -= 1
                        if depth == 0:
                            after_p = tail[j + 1:].lstrip()
                            if after_p.startswith(("{", "noexcept", "const")):
                                break
                            return True
                    j += 1
                continue
            return True
    # 4) Value container std::vector/array<Owner> var
    if re.search(
        rf"\b(?:std::)?(?:vector|array)\s*<\s*(?:[A-Za-z_][A-Za-z0-9_]*::)*{esc_o}(?:\s*,\s*[^>]*)?\s*>",
        clean,
    ):
        return True
    return False


def _op_token_pattern(op_sym: str) -> str:
    """Regex matching a C++ operator symbol without matching a longer operator token."""
    esc = re.escape(op_sym)
    if op_sym == "=":
        return r"(?<![=!<>+\-*/%^&|~])=(?!=)"
    if op_sym == "+":
        return r"(?<!\+)\+(?![+=])"
    if op_sym == "-":
        return r"(?<!-)-(?![-=>])"
    if op_sym == "*":
        return r"\*(?!=)"
    if op_sym == "/":
        return r"/(?!=)"
    if op_sym == "<":
        return r"(?<!<)<(?![<=])"
    if op_sym == ">":
        return r"(?<![->])>(?![>=])"
    return esc


def _line_invokes_member_operator(
    clean_line: str,
    owner_short: str,
    op_sym: str,
    direct: set[str],
    smart: set[str],
    seq: set[str],
) -> bool:
    """Line-level check (comments/strings already stripped) for member operator `op_sym` on owner_short."""
    esc_o = re.escape(owner_short)
    esc_op = re.escape(op_sym)
    if re.search(rf"(?:(?<![A-Za-z0-9_]){esc_o}\s*::|(?:\.|->))\s*operator\s*{esc_op}\s*\(", clean_line):
        return True

    if op_sym == "[]":
        for var in direct:
            ev = re.escape(var)
            for m in re.finditer(rf"(?<![A-Za-z0-9_.>]){ev}\s*\[", clean_line):
                if not _is_in_owner_decl_prefix(clean_line, m.start(), owner_short):
                    return True
        for var in seq:
            ev = re.escape(var)
            if re.search(rf"(?<![A-Za-z0-9_.>]){ev}\s*\[[^;\[\]]*\]\s*\[", clean_line):
                return True
        for var in smart:
            ev = re.escape(var)
            if re.search(rf"\(\s*\*\s*{ev}\s*\)\s*\[|(?<![A-Za-z0-9_.>]){ev}\s*\.\s*value\s*\(\s*\)\s*\[", clean_line):
                return True
        return bool(re.search(rf"(?<![A-Za-z0-9_]){esc_o}\s*(?:\{{[^;{{}}]*\}}|\([^;()]*\))\s*\[", clean_line))

    if op_sym == "()":
        for var in direct:
            ev = re.escape(var)
            for m in re.finditer(rf"(?<![A-Za-z0-9_.>]){ev}\s*\(", clean_line):
                if not _is_in_owner_decl_prefix(clean_line, m.start(), owner_short):
                    return True
        return bool(re.search(rf"(?<![A-Za-z0-9_]){esc_o}\s*\{{[^;{{}}]*\}}\s*\(", clean_line))

    if op_sym == "=":
        for var in direct:
            ev = re.escape(var)
            for m in re.finditer(rf"(?<![A-Za-z0-9_.>]){ev}\s*(?<![=!<>+\-*/%^&|~])=(?!=)", clean_line):
                if not _is_in_owner_decl_prefix(clean_line, m.start(), owner_short):
                    return True
        for var in seq:
            ev = re.escape(var)
            if re.search(rf"(?<![A-Za-z0-9_.>]){ev}\s*\[[^;\[\]]*\]\s*(?<![=!<>+\-*/%^&|~])=(?!=)", clean_line):
                return True
        for var in smart:
            ev = re.escape(var)
            if re.search(rf"\*\s*{ev}\s*(?<![=!<>+\-*/%^&|~])=(?!=)", clean_line):
                return True
        return False

    op_re = _op_token_pattern(op_sym)
    for var in direct:
        ev = re.escape(var)
        for m in re.finditer(rf"(?<![A-Za-z0-9_.>]){ev}\s*{op_re}", clean_line):
            if op_sym == "*" and _is_in_owner_decl_prefix(clean_line, m.start(), owner_short):
                continue
            return True
        if op_sym not in ("+=", "-=", "*=", "/="):
            for m in re.finditer(rf"{op_re}\s*{ev}(?![A-Za-z0-9_])", clean_line):
                if op_sym == "*" and _is_in_owner_decl_prefix(clean_line, m.start(), owner_short):
                    continue
                return True
    for var in seq:
        ev = re.escape(var)
        if re.search(rf"(?<![A-Za-z0-9_.>]){ev}\s*\[[^;\[\]]*\]\s*{op_re}", clean_line):
            return True
    if re.search(rf"(?<![A-Za-z0-9_]){esc_o}\s*(?:\{{[^;{{}}]*\}}|\([^;()]*\))\s*{op_re}", clean_line):
        return True
    return False


def _member_operator_matches_owner(clean: str, owner_short: str, op_sym: str) -> bool:
    """True when clean invokes overloaded member operator `op_sym` on a receiver typed as owner_short."""
    direct, smart, seq = _collect_owner_typed_vars(clean, owner_short)
    if _line_invokes_member_operator(clean, owner_short, op_sym, direct, smart, seq):
        return True
    if op_sym == "[]" and _has_direct_owner_temp_call(clean, owner_short, "operator[]"):
        return True
    return False


def _conversion_matches_owner(clean: str, owner_short: str, fname: str) -> bool:
    """True when clean invokes a conversion operator (e.g. operator bool) on an owner_short value."""
    esc_o = re.escape(owner_short)
    target_t = fname[len("operator"):].strip() if fname.startswith("operator") else ""
    if target_t and re.search(rf"(?:(?<![A-Za-z0-9_]){esc_o}\s*::|(?:\.|->))\s*operator\s+{re.escape(target_t)}\s*\(", clean):
        return True
    direct, smart, seq = _collect_owner_typed_vars(clean, owner_short)
    if target_t == "bool":
        for var in direct:
            ev = re.escape(var)
            if re.search(
                rf"\b(?:if|while)\s*\(\s*!?\s*{ev}\b"
                rf"|!\s*{ev}(?![A-Za-z0-9_])"
                rf"|\bstatic_cast\s*<\s*bool\s*>\s*\(\s*{ev}\s*\)"
                rf"|\bbool\s*\(\s*{ev}\s*\)"
                rf"|(?<![A-Za-z0-9_.>]){ev}\s*(?:\?|&&|\|\|)"
                rf"|(?:&&|\|\|)\s*{ev}(?![A-Za-z0-9_])"
                rf"|\bbool\s+[A-Za-z_][A-Za-z0-9_]*\s*=\s*(?:static_cast\s*<\s*bool\s*>\s*\()?\s*!?\s*{ev}\b",
                clean,
            ):
                return True
        if re.search(
            rf"(?:\b(?:if|while)\s*\(\s*!?|!\s*|\bstatic_cast\s*<\s*bool\s*>\s*\(\s*|\bbool\s*\(\s*)"
            rf"(?:[A-Za-z_][A-Za-z0-9_]*::)*{esc_o}\s*[\({{]",
            clean,
        ):
            return True
    return bool(direct or smart or seq) and target_t != "bool"


def _free_fn_call_matches(clean: str, fn: dict) -> bool:
    """Match free/namespace FunctionDecl call using namespaces from qualified_name (no hardcoded allowlist)."""
    fname = str(fn.get("name", ""))
    qn = str(fn.get("qualified_name", "") or "")
    ns_parts = [p for p in qn.split("::")[:-1] if p and p != "(anon)"]

    # Free overloaded operator (e.g. operator*(double, const Point2D&))
    if fname.startswith("operator"):
        op_sym = fname[len("operator"):].strip()
        esc_op = re.escape(op_sym)
        if re.search(rf"(?<![A-Za-z0-9_.>:])operator\s*{esc_op}\s*\(", clean):
            return True
        if ns_parts:
            suffixes = [r"\s*::\s*".join(re.escape(p) for p in ns_parts[i:]) for i in range(len(ns_parts))]
            if re.search(rf"(?<![A-Za-z0-9_])(?:{'|'.join(suffixes)})\s*::\s*operator\s*{esc_op}\s*\(", clean):
                return True
        if op_sym in ("new", "new[]", "delete", "delete[]"):
            kw = "new" if op_sym.startswith("new") else "delete"
            return bool(re.search(rf"\b{kw}\b", clean))
        # Match natural operator usage against any non-builtin parameter type in signature
        sig_info = _sig_return_and_params(str(fn.get("signature", "")), fname)
        if sig_info:
            _, ptypes = sig_info
            builtin = {"void", "bool", "char", "short", "int", "long", "float", "double", "size_t", "uint64_t", "int64_t", "uint32_t", "int32_t"}
            for pt in ptypes:
                base_t = re.sub(r"\b(?:const|volatile|unsigned|signed|struct|class)\b", "", pt)
                base_t = re.sub(r"[&*\s]", "", base_t).rsplit("::", 1)[-1]
                if base_t and base_t not in builtin and _IDENT_RE.fullmatch(base_t):
                    if _member_operator_matches_owner(clean, base_t, op_sym):
                        return True
        return False

    esc = re.escape(fname)
    # 1) Unqualified free call (rejects .fn(, ->fn(, OtherType::fn()
    if re.search(rf"(?<![A-Za-z0-9_.>:]){esc}\s*\(", clean):
        return True
    # 2) Qualified with any namespace suffix from qualified_name (e.g. attribute_ops::fn, kernel::attribute_ops::fn)
    if ns_parts:
        suffixes = [r"\s*::\s*".join(re.escape(p) for p in ns_parts[i:]) for i in range(len(ns_parts))]
        if re.search(rf"(?<![A-Za-z0-9_])(?:{'|'.join(suffixes)})\s*::\s*{esc}\s*\(", clean):
            return True
    return False


def _top_level_code_blocks(clean: str) -> list[tuple[int, int, str]]:
    """Split a comment/string-stripped C++ file into (start_line, end_line, block_text) spans
    for functions and TEST_CASE(...) blocks, preserving header/signature lines before '{'."""
    lines = clean.splitlines()
    n = len(lines)
    blocks: list[tuple[int, int, str]] = []
    depth = 0
    block_start = 1
    in_block = False
    for idx, ln in enumerate(lines, start=1):
        if depth == 0 and re.match(r"^\s*namespace\b", ln) and "{" in ln and "}" not in ln:
            block_start = idx + 1
            continue
        for ch in ln:
            if ch == "{":
                if depth == 0:
                    in_block = True
                depth += 1
            elif ch == "}":
                if depth > 0:
                    depth -= 1
                    if depth == 0 and in_block:
                        blocks.append((block_start, idx, "\n".join(lines[block_start - 1:idx])))
                        in_block = False
                        block_start = idx + 1
        if depth == 0 and ";" in ln and not in_block:
            block_start = idx + 1
    if not blocks and n > 0:
        blocks.append((1, n, clean))
    return blocks


def _line_invokes_member_fn(
    clean_line: str,
    owner_short: str,
    fname: str,
    direct: set[str],
    smart: set[str],
    seq: set[str],
) -> bool:
    """Line-level check (comments/strings stripped) for non-static member call `fname` on owner_short."""
    if fname.startswith("operator"):
        return _line_invokes_member_operator(clean_line, owner_short, fname[len("operator"):].strip(), direct, smart, seq)

    esc_o = re.escape(owner_short)
    esc_f = re.escape(fname)
    if re.search(rf"(?<![A-Za-z0-9_]){esc_o}\s*::\s*{esc_f}\s*\(", clean_line):
        return True
    if _has_direct_owner_temp_call(clean_line, owner_short, fname):
        return True
    if re.search(
        rf"\bstatic_cast\s*<\s*(?:const\s+)?(?:[A-Za-z_][A-Za-z0-9_]*::)*{esc_o}\s*[&*]?\s*>"
        rf"\s*\([^;()]*\)\s*(?:\.|->)\s*{esc_f}\s*\(",
        clean_line,
    ):
        return True
    for var in direct:
        ev = re.escape(var)
        if re.search(rf"(?<![A-Za-z0-9_.>]){ev}\s*(?:\.|->)\s*{esc_f}\s*\(", clean_line):
            return True
    for var in smart:
        ev = re.escape(var)
        if re.search(
            rf"(?:(?<![A-Za-z0-9_.>]){ev}\s*->|\(\s*\*\s*{ev}\s*\)\s*\.|(?<![A-Za-z0-9_.>]){ev}\s*\.\s*value\s*\(\s*\)\s*\.)\s*{esc_f}\s*\(",
            clean_line,
        ):
            return True
    for var in seq:
        ev = re.escape(var)
        if re.search(
            rf"(?<![A-Za-z0-9_.>]){ev}\s*(?:\[[^;\[\]]*\]|\.\s*(?:at\s*\([^;()]*\)|front\s*\(\s*\)|back\s*\(\s*\)))\s*\.\s*{esc_f}\s*\(",
            clean_line,
        ):
            return True
    return False


def _member_call_matches_owner(clean: str, owner_short: str, fname: str) -> bool:
    """True only when a non-static member call to fname is bound to a receiver of type owner_short."""
    if fname.startswith("operator"):
        return _member_operator_matches_owner(clean, owner_short, fname[len("operator"):].strip())
    direct, smart, seq = _collect_owner_typed_vars(clean, owner_short)
    return _line_invokes_member_fn(clean, owner_short, fname, direct, smart, seq)


def _driver_calls_changed_fn(driver_cpp: Path, fn: dict) -> bool:
    """True when driver_cpp contains a real qualified/receiver-typed call (outside comments/strings) to fn.

    Fail-closed: returns False whenever AST metadata (kind/owner_type/is_static_method) is missing.
    """
    if not driver_cpp.is_file():
        return False
    fname = str(fn.get("name", ""))
    if not fname or _changed_fn_call_metadata_problem(fn) is not None:
        return False
    clean = lib._strip_cpp_for_scan(driver_cpp.read_text(encoding="utf-8", errors="replace"))
    esc = re.escape(fname)
    kind = str(fn.get("kind", "") or "")
    is_static = fn.get("is_static_method")
    owner_short = _resolve_fn_owner_short(fn)

    if kind == "CXXMethodDecl" and is_static is True:
        # Static class method: a probe driver outside the class must qualify as Owner::fn(
        return bool(re.search(rf"(?<![A-Za-z0-9_]){re.escape(owner_short)}\s*::\s*{esc}\s*\(", clean))
    if kind == "CXXMethodDecl" and is_static is False:
        return _member_call_matches_owner(clean, owner_short, fname)
    if kind == "CXXConstructorDecl":
        return _has_owner_construction(clean, owner_short)
    if kind == "CXXDestructorDecl":
        # Destructor runs when a constructed/local Owner leaves scope or via delete/explicit ~Owner()
        return _has_owner_construction(clean, owner_short) or bool(
            re.search(rf"~\s*{re.escape(owner_short)}\s*\(", clean)
        )
    if kind == "CXXConversionDecl":
        return _conversion_matches_owner(clean, owner_short, fname)
    if kind == "FunctionDecl":
        return _free_fn_call_matches(clean, fn)
    return False


def _probe_links_unpatched_base(ctx: Ctx, probe_path: Path, stem: str) -> bool:
    """True when header kernel_lib or .commands.txt links an unpatched base commit build dir."""
    lines = ctx.lines_of(probe_path) or []
    commit = header_value(lines, "commit")
    klib = header_value(lines, "kernel_lib")
    if klib and "-plan-" not in klib:
        return True
    cmd_path = probe_path.parent / f"{stem}.commands.txt"
    if cmd_path.is_file() and commit:
        cmd_txt = cmd_path.read_text(encoding="utf-8", errors="replace")
        if f"/nscad-evidence/{commit}/build-" in cmd_txt:
            return True
    return False


def _load_prep_for_q5_gate(ctx: Ctx, label: str, prep_file: Path | None = None) -> dict | None:
    prep, _, _ = plan_schema.load_prep_json(ctx, label, prep_file=prep_file)
    return prep if isinstance(prep, dict) else None


def _drivers_cover_changed_fn(drivers: list[Path], fn: dict) -> tuple[bool, str]:
    """Check that the union of `drivers` covers one changed function (directly or via its own probe_entry_functions)."""
    fname = str(fn.get("name", "") or "<unnamed>")
    if fn.get("internal_linkage"):
        entries = fn.get("probe_entry_functions")
        if not isinstance(entries, list) or not entries:
            return (
                False,
                f"internal changed function {fname!r} has no probe_entry_functions in prep (fail-closed)",
            )
        entry_names: list[str] = []
        for ent in entries:
            if not isinstance(ent, dict):
                return False, f"internal changed function {fname!r} has malformed probe_entry_functions entry"
            meta_err = _changed_fn_call_metadata_problem(ent)
            if meta_err:
                return False, f"probe_entry_functions of {fname!r}: {meta_err}"
            entry_names.append(str(ent.get("qualified_name") or ent.get("name") or "?"))
            if any(_driver_calls_changed_fn(d, ent) for d in drivers):
                return True, ""
        return (
            False,
            f"does not call any probe entry function for internal changed function {fname!r} "
            f"(expected one of: {', '.join(entry_names)})",
        )
    meta_err = _changed_fn_call_metadata_problem(fn)
    if meta_err:
        return False, meta_err
    if any(_driver_calls_changed_fn(d, fn) for d in drivers):
        return True, ""
    return False, f"does not call changed function {fname!r}"


def _check_plan_q5_probes(
    ctx: Ctx,
    text: str,
    label: str,
    tags: list[Tag],
    prep_file: Path | None = None,
) -> list[str]:
    """Enforce Q5-tree post-fix probes and ban local Q5 copies on new preps."""
    prep = _load_prep_for_q5_gate(ctx, label, prep_file=prep_file)
    if not prep or not prep.get("review_requires_q5_probe"):
        return []
    changed_fns = [fn for fn in prep.get("changed_functions", []) if isinstance(fn, dict) and fn.get("name")]
    if not changed_fns:
        return []

    probs: list[str] = []
    ev_dir = ctx.report_dir / "evidence"
    cited_stems: dict[str, Path] = {}
    for t in tags:
        if t.kind != "MEASURED" or t.path is None or not t.path.is_file():
            continue
        pm = _PROBE_OUT_RE.fullmatch(t.path.name)
        if not pm:
            continue
        stem = pm.group(1)
        if stem.startswith("zrev-"):
            continue
        cited_stems.setdefault(stem, t.path)

    plan_q5_sha = plan_schema.q5_production_sha256(text, label)
    matching_q5_drivers: list[Path] = []

    for stem, probe_path in sorted(cited_stems.items()):
        driver_cpp = ev_dir / "src" / f"{stem}.cpp"
        for desc in _driver_defines_changed_copy(driver_cpp, changed_fns):
            probs.append(
                f"{label}: cited probe evidence/src/{stem}.cpp reimplements a changed function ({desc}); "
                "call the kernel with run_probe.py --plan instead of copying Q5"
            )
        lines = ctx.lines_of(probe_path) or []
        hdr_plan = header_value(lines, "plan")
        hdr_q5 = header_value(lines, "q5_sha256")
        if hdr_plan or hdr_q5:
            if not hdr_plan or not hdr_q5:
                probs.append(
                    f"{label}: cited Q5 probe evidence/{probe_path.name} has incomplete header "
                    "(need both 'plan:' and 'q5_sha256:')"
                )
            elif plan_q5_sha and hdr_q5 != plan_q5_sha:
                probs.append(
                    f"{label}: cited Q5 probe evidence/{probe_path.name} q5_sha256 {hdr_q5[:12]} "
                    f"does not match {label} non-test Q5 ops ({plan_q5_sha[:12]})"
                )
            elif _probe_links_unpatched_base(ctx, probe_path, stem):
                probs.append(
                    f"{label}: cited Q5 probe evidence/{probe_path.name} links unpatched base libnscad_kernel.a"
                )
            else:
                matching_q5_drivers.append(driver_cpp)

    if plan_q5_sha:
        if not matching_q5_drivers:
            probs.append(
                f"{label}: plan has non-test Q5 ops (q5_sha256={plan_q5_sha[:12]}) but cites no "
                "run_probe.py --plan Q5-tree post-fix probe"
            )
        else:
            for fn in changed_fns:
                ok_cov, err_cov = _drivers_cover_changed_fn(matching_q5_drivers, fn)
                if not ok_cov:
                    probs.append(f"{label}: union of cited Q5-tree planner drivers {err_cov}")
    return probs


# ---------------------------------------------------------------------------
# Mechanical PASS gates for plan-v2-schema reviews
# ---------------------------------------------------------------------------

def _strip_cpp_comments(text: str) -> str:
    """Remove // and /* */ comments while keeping string/code tokens intact."""
    out: list[str] = []
    i = 0
    n = len(text)
    while i < n:
        c = text[i]
        if c in "\"'":
            q = c
            out.append(c)
            i += 1
            while i < n:
                ch = text[i]
                out.append(ch)
                if ch == "\\" and i + 1 < n:
                    out.append(text[i + 1])
                    i += 2
                    continue
                i += 1
                if ch == q:
                    break
        elif text.startswith("//", i):
            nl = text.find("\n", i)
            if nl < 0:
                break
            out.append("\n")
            i = nl + 1
        elif text.startswith("/*", i):
            end = text.find("*/", i + 2)
            if end < 0:
                break
            out.append("\n" * text[i:end + 2].count("\n"))
            i = end + 2
        else:
            out.append(c)
            i += 1
    return "".join(out)


def _double_bits(val: float) -> int:
    return struct.unpack(">Q", struct.pack(">d", val))[0]


def _parse_num_literal(raw: str) -> float | None:
    s = raw.strip()
    if not s:
        return None
    # Strip trailing C++ float suffixes (f/F/l/L) when not hex
    if not s.lower().startswith(("0x", "+0x", "-0x")):
        s = re.sub(r"[fFlL]+$", "", s)
    try:
        v = float.fromhex(s) if s.lstrip("+-").lower().startswith("0x") else float(s)
    except ValueError:
        return None
    return v if math.isfinite(v) else None


def _parse_spec_float(val: Any) -> float | None:
    if isinstance(val, (int, float)) and not isinstance(val, bool):
        v = float(val)
        return v if math.isfinite(v) else None
    if isinstance(val, str):
        s = val.strip()
        if "/" in s and not s.lower().startswith(("0x", "+0x", "-0x")):
            try:
                v = float(Fraction(s))
                return v if math.isfinite(v) else None
            except (ValueError, ZeroDivisionError):
                return None
        return _parse_num_literal(s)
    return None


def _extract_assert_near_pins(code: str) -> list[tuple[str, float, str, float]]:
    """Extract (expected_raw, expected_val, tol_raw, tol_val) from ASSERT_NEAR(actual, expected, tol)."""
    clean = _strip_cpp_comments(code)
    local_consts: dict[str, float] = {}
    for cm in re.finditer(
        r"\b(?:(?:constexpr|const|static)\s+)*(?:double|float|auto)\s+([A-Za-z_][A-Za-z0-9_]*)\s*=\s*([^;]+);",
        clean,
    ):
        val = _parse_num_literal(cm.group(2))
        if val is not None:
            local_consts[cm.group(1)] = val

    out: list[tuple[str, float, str, float]] = []
    n = len(clean)
    for m in re.finditer(r"\bASSERT_NEAR\s*\(", clean):
        i = m.end()
        depth = 1
        args: list[str] = []
        buf: list[str] = []
        while i < n and depth > 0:
            c = clean[i]
            if c in "\"'":
                q = c
                buf.append(c)
                i += 1
                while i < n:
                    ch = clean[i]
                    buf.append(ch)
                    if ch == "\\" and i + 1 < n:
                        buf.append(clean[i + 1])
                        i += 2
                        continue
                    i += 1
                    if ch == q:
                        break
                continue
            if c == "(":
                depth += 1
                buf.append(c)
            elif c == ")":
                depth -= 1
                if depth == 0:
                    args.append("".join(buf).strip())
                else:
                    buf.append(c)
            elif c == "," and depth == 1:
                args.append("".join(buf).strip())
                buf = []
            else:
                buf.append(c)
            i += 1
        if len(args) >= 3:
            exp_raw, tol_raw = args[1], args[2]
            exp_v = _parse_num_literal(exp_raw)
            if exp_v is None and exp_raw in local_consts:
                exp_v = local_consts[exp_raw]
            tol_v = _parse_num_literal(tol_raw)
            if tol_v is None and tol_raw in local_consts:
                tol_v = local_consts[tol_raw]
            if exp_v is not None and tol_v is not None and tol_v >= 0.0:
                out.append((exp_raw, exp_v, tol_raw, tol_v))
    return out


def _q5_test_post_edit_code(plan_text: str) -> str:
    ops, _ = plan_schema.parse_q5_ops(plan_text)
    chunks: list[str] = []
    for op in ops:
        if not op.file.startswith("nscad/tests/"):
            continue
        if op.kind == "REPLACE" and op.replacement is not None:
            chunks.append(op.replacement)
        elif op.kind in ("INSERT_AFTER", "APPEND", "CREATE") and op.content is not None:
            chunks.append(op.content)
    return "\n".join(chunks)


def _probe_output_body_lines(lines: list[str]) -> list[str]:
    """Extract only stdout/stderr output body lines from a run_probe.py -O0/-O2 file."""
    out: list[str] = []
    in_body = False
    for ln in lines:
        s = ln.strip()
        if not in_body:
            if s.startswith("status:"):
                in_body = True
            continue
        if s in ("--- stdout ---", "--- stderr ---", "--- end ---"):
            continue
        out.append(ln)
    return out


def _oracle_body_lines(lines: list[str]) -> list[str]:
    """Extract non-header lines from a ref_oracle.py .ref.txt file."""
    out: list[str] = []
    for ln in lines:
        s = ln.strip()
        if not s or s.startswith(("#", "tool:", "input:", "commit:")):
            continue
        out.append(ln)
    return out


def _standalone_floats(line: str) -> list[float]:
    vals: list[float] = []
    for m in STANDALONE_NUM_RE.finditer(line):
        try:
            v = float(m.group(1))
        except ValueError:
            continue
        if math.isfinite(v):
            vals.append(v)
    return vals


def _line_has_overflow(line: str) -> bool:
    if DBL_MAX_WORD_RE.search(line):
        return True
    return any(abs(v) >= 1e300 for v in _standalone_floats(line))


def _line_has_nan(line: str) -> bool:
    cleaned = NEG_NAN_FLAG_RE.sub("", line)
    return bool(NAN_WORD_RE.search(cleaned))


def _line_has_inf(line: str) -> bool:
    cleaned = NEG_INF_FLAG_RE.sub("", line)
    return bool(INF_WORD_RE.search(cleaned))


def _fn_body_uses_eps(ctx: Ctx, fn: dict) -> bool:
    f_rel = str(fn.get("file", ""))
    lno = int(fn.get("line", 0))
    if not f_rel.startswith("nscad/") or lno < 1:
        return False
    lines = ctx.source_lines(f_rel[len("nscad/"):])
    if not lines or lno > len(lines):
        return False
    tail = "\n".join(lines[lno - 1:])
    brace_i = tail.find("{")
    if brace_i < 0:
        return False
    depth = 0
    k = brace_i
    n = len(tail)
    end_pos = -1
    while k < n:
        c = tail[k]
        if c in "\"'":
            q = c
            k += 1
            while k < n and tail[k] != q:
                k += 2 if tail[k] == "\\" else 1
        elif tail.startswith("//", k):
            nl = tail.find("\n", k)
            if nl < 0:
                break
            k = nl
        elif tail.startswith("/*", k):
            end_c = tail.find("*/", k + 2)
            if end_c < 0:
                break
            k = end_c + 1
        elif c == "{":
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                end_pos = k
                break
        k += 1
    body = tail[brace_i:end_pos + 1] if end_pos >= 0 else tail[brace_i:brace_i + 4000]
    return bool(EPS_GUARD_RE.search(_strip_cpp_comments(body)))


def _is_normalize_angle_wrap_zero_exempt(op: str, x_val: float | None, line: str) -> bool:
    """True only for owner-contract TWO_PI / 2*TWO_PI -> 0 wrap lines on normalize_angle."""
    if op != "normalize_angle" or x_val is None:
        return False
    if x_val != TWO_PI_DOUBLE and x_val != FOUR_PI_DOUBLE:
        return False
    mm = ORACLE_MEASURED_RE.search(line)
    if not mm:
        return False
    mv = _parse_num_literal(mm.group(1))
    return mv is not None and mv == 0.0


def _oracle_line_contexts(
    lines: list[str],
    spec_cases: list[dict],
) -> list[tuple[str, str, float | None]]:
    """Return 1-indexed (case_id_lower, op, x_val) context for each line of a .ref.txt file."""
    contexts: list[tuple[str, str, float | None]] = []
    cur_id = ""
    cur_op = ""
    cur_x: float | None = None
    for ln in lines:
        cm = ORACLE_CASE_RE.match(ln.strip())
        if cm:
            cnum = int(cm.group(1))
            cur_id = (cm.group(2) or "").lower()
            cur_op = cm.group(3)
            cur_x = None
            if 1 <= cnum <= len(spec_cases) and isinstance(spec_cases[cnum - 1], dict):
                cur_x = _parse_spec_float(spec_cases[cnum - 1].get("x"))
            if cur_x is None:
                xm = re.search(r"\bx=([^\s]+)", cm.group(4))
                if xm:
                    cur_x = _parse_num_literal(xm.group(1))
        contexts.append((cur_id, cur_op, cur_x))
    return contexts


def _check_v2_pass_gates(
    ctx: Ctx,
    review_text: str,
    plan_text: str,
    label: str,
    ver: int,
    tags: list[Tag],
) -> list[str]:
    """Mechanical PASS gates for plan-v2-schema reviews."""
    probs: list[str] = []

    # Collect cited zrev-v<k>- (1 <= k <= ver) probe and oracle files + cited line spans
    cited_probes: dict[Path, list[tuple[int, int]]] = {}
    cited_oracles: dict[Path, list[tuple[int, int]]] = {}
    for t in tags:
        if t.path is None or not t.path.is_file():
            continue
        if t.kind == "MEASURED":
            pm = ZREV_PROBE_RE.fullmatch(t.path.name)
            if pm and 1 <= int(pm.group(1)) <= ver:
                cited_probes.setdefault(t.path, []).append((t.start, t.end))
        elif t.kind == "REFERENCE":
            om = ZREV_ORACLE_RE.fullmatch(t.path.name)
            if om and 1 <= int(om.group(1)) <= ver:
                cited_oracles.setdefault(t.path, []).append((t.start, t.end))

    probe_body_lines: list[str] = []
    for p in sorted(cited_probes):
        probe_body_lines.extend(_probe_output_body_lines(ctx.lines_of(p) or []))

    oracle_body_lines: list[str] = []
    for p in sorted(cited_oracles):
        oracle_body_lines.extend(_oracle_body_lines(ctx.lines_of(p) or []))

    all_zrev_lines = probe_body_lines + oracle_body_lines
    zrev_hex_tokens: set[str] = set()
    zrev_floats: list[float] = []
    zrev_bits: set[int] = set()
    for ln in all_zrev_lines:
        for hm in HEX_PIN_RE.finditer(ln):
            hd = hm.group(1).lower()
            zrev_hex_tokens.add("0x" + hd)
            if len(hd) == 16:
                zrev_bits.add(int(hd, 16))
        for fv in _standalone_floats(ln):
            zrev_floats.append(fv)
            zrev_bits.add(_double_bits(fv))

    # Gate 1a: Every Q4 new / rewritten test name must appear in a block with a zrev-v<k>- tag
    zrev_block_texts: list[str] = []
    for blk in blocks(review_text):
        btags = tags_in(tags, blk)
        has_zrev_in_blk = any(
            t.path is not None
            and (
                (t.kind == "MEASURED" and (pm := ZREV_PROBE_RE.fullmatch(t.path.name)) and 1 <= int(pm.group(1)) <= ver)
                or (t.kind == "REFERENCE" and (om := ZREV_ORACLE_RE.fullmatch(t.path.name)) and 1 <= int(om.group(1)) <= ver)
            )
            for t in btags
        )
        if has_zrev_in_blk:
            zrev_block_texts.append(blk.text)
    for tname in new_test_names(plan_text):
        pat = rf"(?<![A-Za-z0-9_]){re.escape(tname)}(?![A-Za-z0-9_])"
        if not any(re.search(pat, bt) for bt in zrev_block_texts):
            probs.append(
                f"{label}: PASS review does not bind Q4/rewritten test {tname} "
                f"to a block carrying a zrev-v<k>- evidence tag"
            )

    # Gate 1b: Bit-exact verification of hex pins and ASSERT_NEAR pins in Q5 test edits
    test_post_code = _strip_cpp_comments(_q5_test_post_edit_code(plan_text))
    seen_hex: set[str] = set()
    for hm in HEX_PIN_RE.finditer(test_post_code):
        hd = hm.group(1).lower()
        pin = "0x" + hd
        if pin in seen_hex:
            continue
        seen_hex.add(pin)
        matched = pin in zrev_hex_tokens
        if not matched and len(hd) == 16:
            matched = int(hd, 16) in zrev_bits
        if not matched:
            probs.append(
                f"{label}: PASS review has no cited zrev-v<k>- output verifying hex pin {pin}"
            )

    seen_near: set[tuple[str, str]] = set()
    for exp_raw, exp_v, tol_raw, tol_v in _extract_assert_near_pins(test_post_code):
        key = (exp_raw, tol_raw)
        if key in seen_near:
            continue
        seen_near.add(key)
        if tol_v == 0.0:
            if _double_bits(exp_v) not in zrev_bits:
                probs.append(
                    f"{label}: PASS review has no bit-exact (0 ULP) cited zrev-v<k>- output "
                    f"matching ASSERT_NEAR pin {exp_raw} (tol=0.0)"
                )
        else:
            if not any(abs(m - exp_v) <= tol_v for m in zrev_floats):
                probs.append(
                    f"{label}: PASS review has no cited zrev-v<k>- output within tol={tol_raw} "
                    f"of ASSERT_NEAR pin {exp_raw}"
                )

    # Load active prep JSON for Gate 2 (oracle ops) & Gate 3 (non-oracle scale/envelope/straddle)
    prep_path = ctx.report_dir / ("plan-prep-frozen.json" if ver >= 2 else "plan-prep.json")
    if not prep_path.is_file():
        prep_path = ctx.report_dir / "plan-prep.json"
    prep: dict = {}
    if prep_path.is_file():
        try:
            loaded = json.loads(prep_path.read_text(encoding="utf-8"))
            if isinstance(loaded, dict):
                prep = loaded
        except (OSError, ValueError):
            prep = {}

    is_pure_tg_test_only = (
        plan_schema.is_pure_test_gap_plan(ctx.root, plan_text, f"plan-v{ver}.md")
        and plan_schema.is_test_only_q5(plan_text, f"plan-v{ver}.md")
    )
    changed_fns = prep.get("changed_functions") if isinstance(prep.get("changed_functions"), list) else []

    # Pure TEST_GAP test-only PASS gate (no production Q5 ops -> base-kernel zrev-v<k>- drivers
    # must call EVERY scoped public unit function and must never define local copies; fail-closed
    # on missing AST call metadata).
    if is_pure_tg_test_only and not changed_fns:
        tgi, tg_err = plan_schema.recompute_test_gap_inventory(
            ctx, plan_text, f"plan-v{ver}.md", file_overrides=None
        )
        if tgi is None:
            probs.append(f"{label}: PASS review TEST_GAP function check failed: {tg_err}")
            return probs
        scoped_fns = tgi.get("scoped_functions")
        if not isinstance(scoped_fns, list) or not scoped_fns:
            probs.append(
                f"{label}: PASS review TEST_GAP inventory has no scoped_functions (fail-closed)"
            )
            return probs
        ev_dir = ctx.report_dir / "evidence"
        seen_zrev_stems: dict[str, Path] = {}
        for p in sorted(cited_probes):
            pm = _PROBE_OUT_RE.fullmatch(p.name)
            if pm:
                seen_zrev_stems.setdefault(pm.group(1), p)
        if not seen_zrev_stems:
            probs.append(
                f"{label}: PASS review on pure TEST_GAP plan must cite at least one zrev-v<k>- "
                "base-kernel run_probe.py output covering scoped public functions"
            )
            return probs
        zrev_drivers: list[Path] = []
        for stem in sorted(seen_zrev_stems):
            driver_cpp = ev_dir / "src" / f"{stem}.cpp"
            zrev_drivers.append(driver_cpp)
            for desc in _driver_defines_changed_copy(driver_cpp, scoped_fns):
                probs.append(
                    f"{label}: PASS review driver evidence/src/{stem}.cpp reimplements a scoped "
                    f"unit function ({desc}); local copies are forbidden"
                )
        for fn in scoped_fns:
            if not isinstance(fn, dict):
                probs.append(f"{label}: PASS review malformed scoped_functions entry (fail-closed)")
                continue
            ok_cov, err_cov = _drivers_cover_changed_fn(zrev_drivers, fn)
            if not ok_cov:
                probs.append(
                    f"{label}: PASS review union of cited zrev-v<k>- TEST_GAP drivers {err_cov}"
                )
        return probs

    if not prep or not changed_fns:
        return probs

    # Gate 1c: Q5-tree post-fix probe, no-copy driver, and union-call gate (new prep)
    require_q5_probe = bool(prep.get("review_requires_q5_probe"))
    plan_q5_sha = plan_schema.q5_production_sha256(plan_text, f"plan-v{ver}.md")
    ev_dir = ctx.report_dir / "evidence"
    valid_q5_zrev_files: set[str] = set()
    if require_q5_probe and plan_q5_sha:
        seen_zrev_stems: dict[str, Path] = {}
        for p in sorted(cited_probes):
            pm = _PROBE_OUT_RE.fullmatch(p.name)
            if pm:
                seen_zrev_stems.setdefault(pm.group(1), p)
        if not seen_zrev_stems:
            probs.append(
                f"{label}: PASS review cites no zrev-v<k>- run_probe.py --plan probe for Q5-patched kernel"
            )
        zrev_drivers: list[Path] = []
        for stem, probe_path in sorted(seen_zrev_stems.items()):
            lines = ctx.lines_of(probe_path) or []
            hdr_plan = header_value(lines, "plan")
            hdr_q5 = header_value(lines, "q5_sha256")
            driver_cpp = ev_dir / "src" / f"{stem}.cpp"
            if not hdr_plan or not hdr_q5:
                probs.append(
                    f"{label}: PASS review cites unpatched probe evidence/{probe_path.name} "
                    "(missing 'plan:' / 'q5_sha256:' header from run_probe.py --plan)"
                )
            elif hdr_q5 != plan_q5_sha:
                probs.append(
                    f"{label}: PASS review cites stale Q5 probe evidence/{probe_path.name} "
                    f"(q5_sha256 {hdr_q5[:12]} != plan-v{ver}.md {plan_q5_sha[:12]})"
                )
            elif _probe_links_unpatched_base(ctx, probe_path, stem):
                probs.append(
                    f"{label}: PASS review probe evidence/{probe_path.name} links unpatched base libnscad_kernel.a"
                )
            else:
                src_plan = ctx.report_dir / hdr_plan
                if not src_plan.is_file():
                    probs.append(
                        f"{label}: PASS review probe evidence/{probe_path.name} names missing plan {hdr_plan!r}"
                    )
                else:
                    src_q5 = plan_schema.q5_production_sha256(
                        src_plan.read_text(encoding="utf-8", errors="replace"), hdr_plan
                    )
                    if src_q5 != plan_q5_sha:
                        probs.append(
                            f"{label}: PASS review reused probe evidence/{probe_path.name} from {hdr_plan} "
                            "whose non-test Q5 ops differ from the reviewed plan"
                        )
                    else:
                        for lv in ("O0", "O2"):
                            valid_q5_zrev_files.add(f"{stem}-{lv}.txt")
                        zrev_drivers.append(driver_cpp)
            for desc in _driver_defines_changed_copy(driver_cpp, changed_fns):
                probs.append(
                    f"{label}: PASS review driver evidence/src/{stem}.cpp reimplements a changed function "
                    f"({desc}); Q5 copies are forbidden"
                )
        if zrev_drivers:
            for fn in changed_fns:
                ok_cov, err_cov = _drivers_cover_changed_fn(zrev_drivers, fn)
                if not ok_cov:
                    probs.append(f"{label}: PASS review union of cited zrev-v<k>- Q5-tree drivers {err_cov}")

    # Gate 2: Oracle-supported changed functions
    oracle_specs: list[tuple[Path, list[dict]]] = []
    oracle_contexts: dict[Path, list[tuple[str, str, float | None]]] = {}
    for ref_path in sorted(cited_oracles):
        lines = ctx.lines_of(ref_path) or []
        stem = ref_path.name[:-len(".ref.txt")]
        spec_path = ctx.report_dir / "evidence" / "src" / f"{stem}.ref.json"
        cases: list[dict] = []
        if spec_path.is_file():
            try:
                spec_data = json.loads(spec_path.read_text(encoding="utf-8"))
                raw_cases = spec_data.get("cases", []) if isinstance(spec_data, dict) else []
                if isinstance(raw_cases, list):
                    cases = raw_cases
                    oracle_specs.append((ref_path, cases))
            except (OSError, ValueError):
                pass
        if require_q5_probe and plan_q5_sha:
            for cidx, case in enumerate(cases, start=1):
                if not isinstance(case, dict):
                    continue
                cid = str(case.get("id", "")).lower()
                if cid.startswith(("base", "old")):
                    continue
                meas = case.get("measured")
                if not isinstance(meas, dict) or not meas:
                    continue
                mfrom = case.get("measured_from")
                if not isinstance(mfrom, str) or not mfrom.strip():
                    probs.append(
                        f"{label}: PASS review oracle {ref_path.name} case {cidx} ({cid or case.get('op', '')}) "
                        "has 'measured' without 'measured_from' pointing to a Q5-tree zrev-v<k>- probe line"
                    )
                    continue
                mf_m = _MEASURED_FROM_ZREV_RE.fullmatch(mfrom.strip())
                if not mf_m or not (1 <= int(mf_m.group(2)) <= ver):
                    probs.append(
                        f"{label}: PASS review oracle {ref_path.name} case {cidx} measured_from {mfrom!r} "
                        f"must point to a same-review zrev-v<1..{ver}>-*-O0.txt or -O2.txt line"
                    )
                    continue
                mf_file = mf_m.group(1)
                mf_lno = int(mf_m.group(3))
                mf_path = ev_dir / mf_file
                if not mf_path.is_file():
                    probs.append(
                        f"{label}: PASS review oracle {ref_path.name} case {cidx} measured_from file "
                        f"evidence/{mf_file} does not exist"
                    )
                    continue
                mf_lines = ctx.lines_of(mf_path) or []
                mf_q5 = header_value(mf_lines, "q5_sha256")
                if mf_q5 != plan_q5_sha or _probe_links_unpatched_base(
                    ctx, mf_path, mf_file[:-len("-O0.txt")]
                ):
                    probs.append(
                        f"{label}: PASS review oracle {ref_path.name} case {cidx} measured_from {mfrom!r} "
                        "does not come from a matching Q5-tree run_probe.py --plan probe"
                    )
                    continue
                if mf_lno < 1 or mf_lno > len(mf_lines):
                    probs.append(
                        f"{label}: PASS review oracle {ref_path.name} case {cidx} measured_from line "
                        f"{mfrom!r} out of range"
                    )
                    continue
                target_ln = mf_lines[mf_lno - 1]
                for fk, fv in meas.items():
                    fvs = str(fv)
                    if fvs not in target_ln:
                        probs.append(
                            f"{label}: PASS review oracle {ref_path.name} case {cidx} measured[{fk!r}]="
                            f"{fvs!r} not found on {mfrom}"
                        )
        line_ctxs = _oracle_line_contexts(lines, cases)
        oracle_contexts[ref_path] = line_ctxs
        for s_ln, e_ln in cited_oracles[ref_path]:
            for lno in range(s_ln, min(e_ln, len(lines)) + 1):
                txt = lines[lno - 1]
                _, c_op, c_x = line_ctxs[lno - 1]
                if ("-> OUTSIDE" in txt or "-> MISMATCH" in txt) and not _is_normalize_angle_wrap_zero_exempt(c_op, c_x, txt):
                    probs.append(
                        f"{label}: PASS review cites failing oracle line {ref_path.name}:{lno} ({txt.strip()[:80]})"
                    )

    oracle_fns = [fn for fn in changed_fns if str(fn.get("name", "")) in ORACLE_OPS]
    for fn in oracle_fns:
        fn_name = str(fn.get("name", ""))
        matching_cases: list[tuple[Path, dict]] = []
        for ref_path, cases in oracle_specs:
            for c in cases:
                if isinstance(c, dict) and c.get("op") == fn_name:
                    matching_cases.append((ref_path, c))
        if not matching_cases:
            probs.append(
                f"{label}: PASS review needs a cited zrev-v<k>- ref_oracle.py output "
                f"covering changed op {fn_name}"
            )
            continue
        # Reject any non-base failing verdict for this op anywhere in the cited .ref.txt file,
        # and enforce ulp == 0 on normalize_angle |x| >= TWO_PI (exempting TWO_PI/2*TWO_PI -> 0).
        seen_ref_files = {rp for rp, _ in matching_cases}
        for rp in sorted(seen_ref_files):
            rp_lines = ctx.lines_of(rp) or []
            rp_ctxs = oracle_contexts.get(rp) or _oracle_line_contexts(rp_lines, [])
            for lno, ln in enumerate(rp_lines, start=1):
                cur_id, cur_op, cur_x = rp_ctxs[lno - 1]
                if cur_op != fn_name or cur_id.startswith(("base", "old")):
                    continue
                if (
                    ("-> OUTSIDE" in ln or "-> MISMATCH" in ln)
                    and not _is_normalize_angle_wrap_zero_exempt(cur_op, cur_x, ln)
                ):
                    probs.append(
                        f"{label}: PASS review {fn_name} oracle {rp.name}:{lno} has failing post-fix verdict ({ln.strip()[:80]})"
                    )
                if (
                    fn_name == "normalize_angle"
                    and cur_x is not None
                    and abs(cur_x) >= TWO_PI_DOUBLE
                    and ORACLE_MOD2PI_RE.match(ln.strip())
                    and not _is_normalize_angle_wrap_zero_exempt(cur_op, cur_x, ln)
                ):
                    um = ORACLE_ULP_RE.search(ln)
                    if um is None:
                        if ORACLE_MEASURED_RE.search(ln):
                            probs.append(
                                f"{label}: PASS review normalize_angle oracle {rp.name}:{lno} "
                                f"is missing '| ulp 0' for |x| >= TWO_PI (x={cur_x!r})"
                            )
                    elif int(um.group(1)) != 0:
                        probs.append(
                            f"{label}: PASS review normalize_angle oracle {rp.name}:{lno} "
                            f"has ulp={um.group(1)} (requires ulp 0 for |x| >= TWO_PI; x={cur_x!r})"
                        )
        if fn_name == "normalize_angle":
            xs: list[float] = []
            for _, c in matching_cases:
                xv = _parse_spec_float(c.get("x"))
                if xv is not None:
                    xs.append(xv)
            if not any(x >= 1e7 for x in xs):
                probs.append(
                    f"{label}: PASS review zrev-v<k>- normalize_angle oracle spec is missing a large positive input (x >= 1e7)"
                )
            if not any(x <= -1e8 for x in xs):
                probs.append(
                    f"{label}: PASS review zrev-v<k>- normalize_angle oracle spec is missing a large negative input (x <= -1e8)"
                )

    # Gate 3: Non-oracle floating/geometry changed functions (output-body ONLY)
    non_oracle_float_fns = [
        fn for fn in changed_fns
        if str(fn.get("name", "")) not in ORACLE_OPS
        and FLOAT_GEOM_SIG_RE.search(str(fn.get("signature", "")))
    ]
    if non_oracle_float_fns:
        if not any(_line_has_overflow(ln) for ln in probe_body_lines):
            probs.append(
                f"{label}: PASS review cited zrev-v<k>- output body is missing DBL_MAX / overflow check "
                "(need abs(val) >= 1e300 or dbl_max/dblmax label)"
            )
        if not any(_line_has_nan(ln) for ln in probe_body_lines):
            probs.append(
                f"{label}: PASS review cited zrev-v<k>- output body is missing NaN check"
            )
        if not any(_line_has_inf(ln) for ln in probe_body_lines):
            probs.append(
                f"{label}: PASS review cited zrev-v<k>- output body is missing Inf check"
            )
        has_pos_cad = any(
            1e8 <= v < 1e15
            for ln in probe_body_lines
            for v in _standalone_floats(ln)
        )
        has_neg_cad = any(
            -1e15 < v <= -1e8
            for ln in probe_body_lines
            for v in _standalone_floats(ln)
        )
        if not has_pos_cad or not has_neg_cad:
            probs.append(
                f"{label}: PASS review cited zrev-v<k>- output body is missing CAD envelope +-1e8 "
                f"printed values (pos={has_pos_cad}, neg={has_neg_cad}; 1e8 <= |v| < 1e15)"
            )

        if any(_fn_body_uses_eps(ctx, fn) for fn in non_oracle_float_fns):
            ctx_vals = [
                v
                for ln in probe_body_lines
                if STRADDLE_CTX_RE.search(ln)
                for v in _standalone_floats(ln)
            ]
            has_below_eps = any(0.0 < abs(v) <= 1e-6 for v in ctx_vals)
            has_above_eps = any(1e-6 < abs(v) <= 1e-4 for v in ctx_vals)
            if not has_below_eps or not has_above_eps:
                probs.append(
                    f"{label}: PASS review cited zrev-v<k>- output body is missing 1e-6 threshold "
                    f"straddle on threshold-context lines (below={has_below_eps}, above={has_above_eps})"
                )

    return probs


def check_review(ctx: Ctx, text: str, label: str) -> tuple[list[Tag], list[str], int]:
    tags, probs = doc_tags(ctx, text, label)
    claims = 0
    for b in blocks(text):
        if not (PLAN_LINE_REF_RE.search(b.text) or NSCAD_LINE_REF_RE.search(b.text)):
            continue
        claims += 1
        if not tags_in(tags, b):
            probs.append(f"{label}:{b.start}: review finding cites plan or source lines but has no evidence tag")
    first = next((ln.strip() for ln in text.splitlines() if ln.strip()), "")
    reviewed_plan = ctx.report_dir / plan_schema.review_plan_name(label)
    is_v2_review = reviewed_plan.is_file() and plan_schema.is_plan_v2_schema(lib.read_text(reviewed_plan))
    if not is_v2_review:
        if first.startswith("VERDICT: PASS") and not any(t.kind == "MEASURED" for t in tags):
            probs.append(f"{label}: a PASS review needs at least one EV:MEASURED tag")
        return tags, probs, claims

    rm = plan_schema.REVIEW_NUM_RE.match(Path(label).name)
    ver = int(rm.group(1)) if rm else 1

    # Collect planner probe driver sha256s in evidence/ (excluding zrev-* reviewer sets)
    planner_shas: set[str] = set()
    ev_dir = ctx.report_dir / "evidence"
    src_dir = ev_dir / "src"
    if src_dir.is_dir():
        for cpp in src_dir.glob("*.cpp"):
            if cpp.is_file() and not cpp.stem.startswith("zrev-"):
                planner_shas.add(sha256_bytes(cpp.read_bytes()))
    if ev_dir.is_dir():
        for out_txt in ev_dir.glob("*-O[02].txt"):
            if out_txt.is_file() and not out_txt.name.startswith("zrev-"):
                planner_shas.update(header_inputs(ctx.lines_of(out_txt) or [], "driver").values())

    has_reviewer_postfix = False
    for t in tags:
        if t.path is None:
            continue
        if t.kind == "MEASURED":
            pm = ZREV_PROBE_RE.fullmatch(t.path.name)
            if pm:
                k = int(pm.group(1))
                if 1 <= k <= ver:
                    has_reviewer_postfix = True
                if t.path.is_file() and planner_shas:
                    for sha in header_inputs(ctx.lines_of(t.path) or [], "driver").values():
                        if sha in planner_shas:
                            probs.append(
                                f"{label}:{t.line}: reviewer probe {t.path.name} driver sha256 "
                                f"{sha[:12]} matches a planner probe driver; reviewer must run its own driver"
                            )
        elif t.kind == "REFERENCE":
            om = ZREV_ORACLE_RE.fullmatch(t.path.name)
            if om:
                k = int(om.group(1))
                if 1 <= k <= ver:
                    has_reviewer_postfix = True

    if first.startswith("VERDICT: PASS"):
        if not has_reviewer_postfix:
            probs.append(
                f"{label}: a PASS review on a plan-v2-schema plan needs at least one reviewer "
                f"EV:MEASURED or EV:REFERENCE tag citing zrev-v<k>- (1 <= k <= {ver}) post-fix output"
            )
        probs.extend(
            _check_v2_pass_gates(ctx, text, lib.read_text(reviewed_plan), label, ver, tags)
        )
    _, rf_probs = plan_schema.validate_review_fixes_json(ctx.report_dir, text, label)
    probs.extend(rf_probs)
    return tags, probs, claims


# ---------------------------------------------------------------------------
# Archives and lessons (lint)
# ---------------------------------------------------------------------------

def is_legacy_archive(rel_dir: str) -> bool:
    return rel_dir.rstrip("/") in LEGACY_ARCHIVES


def check_archive(root: Path, rel_dir: str) -> list[str]:
    """Static evidence checks of one archived audits/<dir>/<sha>/ folder (no re-run)."""
    adir = root / rel_dir
    sha = re.sub(r"-[0-9]+$", "", adir.name)
    ctx = Ctx(root, adir, base_commit=sha, source_commit=sha, prefixes=(rel_dir,))
    probs: list[str] = []
    sets, p = evidence_sets(ctx)
    probs.extend(p)
    if not (adir / "evidence").is_dir():
        probs.append("evidence/ folder missing")
    reports = {}
    internal_text = ""
    for name, fn in (("internal.md", check_internal), ("verify.md", check_verify), ("verdict.md", check_verdict)):
        f = adir / name
        if not f.is_file():
            probs.append(f"{name} missing")
            continue
        text = lib.read_text(f)
        if name == "internal.md":
            internal_text = text
        tags, p, _ = fn(ctx, text, name)
        reports[name] = tags
        probs.extend(p)
    internal_tags = list(reports.get("internal.md", []))
    v2_thin = is_staged_index_v2(internal_text)
    for pf in pass_report_files(adir):
        prel = pf.relative_to(adir).as_posix()
        ptext = lib.read_text(pf)
        if v2_thin:
            ptags, pprobs, _ = check_pass_report(ctx, ptext, prel)
            probs.extend(pprobs)
        else:
            ptags, _ = doc_tags(ctx, ptext, prel)
        internal_tags.extend(ptags)
    if "internal.md" in reports and "verify.md" in reports:
        probs.extend(independence_problems(ctx, internal_tags, reports["verify.md"]))
    return [f"{rel_dir}: {x}" for x in probs]


MD_ANCHOR_LINK_RE = re.compile(
    r"\[([^\]]+)\]\(((?:actions/backlog\.md|audits/[A-Za-z0-9_./-]+/verdict\.md))#L(\d+)(?:-L(\d+))?\)"
)
NSCAD_REF_WITH_RANGE_RE = re.compile(
    r"(?<![A-Za-z0-9_./-])nscad/([A-Za-z0-9_./-]+\.(?:hpp|h|cpp|c|cc|txt|md|cmake|sh)):(\d+)(?:-(\d+))?(?![0-9])"
)
BACKTICK_TOKEN_RE = re.compile(r"`([^`\n]+)`")


def _parse_verdict_items(verdict_lines: list[str]) -> dict[int, list[str]]:
    """Map item number N -> lines belonging to '## Item N ...' section in verdict.md."""
    items: dict[int, list[str]] = {}
    i = 0
    while i < len(verdict_lines):
        m = ITEM_HEAD_RE.match(verdict_lines[i])
        if not m:
            i += 1
            continue
        num = int(m.group(1))
        j = i + 1
        while j < len(verdict_lines) and not verdict_lines[j].startswith("## "):
            j += 1
        items[num] = verdict_lines[i:j]
        i = j
    return items


def _label_verdict_item_nums(label: str, line_before: str) -> list[int]:
    """Extract verdict item numbers referenced by a Markdown link label."""
    m_range = re.search(r"\bitems?\s+(\d+)\s*[-\u2013]\s*(\d+)\b", label, re.I)
    if m_range:
        lo, hi = int(m_range.group(1)), int(m_range.group(2))
        return list(range(lo, hi + 1)) if lo <= hi else [lo, hi]
    m_list = re.search(r"\bitems\s+(\d+(?:\s*(?:,|and)\s*\d+)+)\b", label, re.I)
    if m_list:
        return [int(x) for x in re.findall(r"\d+", m_list.group(1))]
    m_item = re.search(r"\bitem\s+(\d+)\b", label, re.I)
    if m_item:
        return [int(m_item.group(1))]
    m_bare = re.fullmatch(r"(\d+)[a-z]?", label.strip())
    if m_bare and re.search(r"\bitems\b", line_before, re.I):
        return [int(m_bare.group(1))]
    return []


def _slice_matches_verdict_item(slice_lines: list[str], num: int, raw_label: str) -> bool:
    """True when verdict.md lines start at '## Item N' or a table row naming Item N."""
    item_tok = raw_label.strip() if re.fullmatch(r"\d+[a-z]", raw_label.strip()) else str(num)
    head_re = re.compile(rf"^##\s+Item\s+{num}\b", re.I)
    tbl_item_re = re.compile(rf"\bitem\s*{re.escape(item_tok)}\b", re.I)
    tbl_col_re = re.compile(rf"^\|\s*`?{re.escape(item_tok)}`?\s*(?:\||\u00b7)")
    tbl_act_re = re.compile(rf"^\|\s*`?ACT-[A-Z0-9-]+`?\s*\|.*\bitem\s*{re.escape(item_tok)}\b", re.I)
    for ln in slice_lines:
        s = ln.strip()
        if head_re.match(s):
            return True
        if s.startswith("|") and (tbl_item_re.search(s) or tbl_col_re.match(s) or tbl_act_re.match(s)):
            return True
    return False


def _lessons_anchor_problems(root: Path, lines: list[str], ctx: Ctx) -> list[str]:
    """Verify #L anchor targets for actions/backlog.md and audits/.../verdict.md links in lessons.md."""
    probs: list[str] = []
    for idx, line in enumerate(lines, start=1):
        for m in MD_ANCHOR_LINK_RE.finditer(line):
            label, rel_target, s_str, e_str = m.group(1), m.group(2), m.group(3), m.group(4)
            s = int(s_str)
            e = int(e_str) if e_str else s
            tpath = root / rel_target
            tlines = ctx.lines_of(tpath)
            if tlines is None:
                continue
            if s < 1 or e < s or e > len(tlines):
                probs.append(
                    f"lessons.md:{idx}: link '[{label}]({rel_target}#L{s_str})' line out of range (1..{len(tlines)})"
                )
                continue
            sliced = tlines[s - 1 : e]
            if rel_target == "actions/backlog.md":
                act_m = re.search(r"\b(ACT-[A-Z]+-[0-9]{3})\b", label)
                if act_m:
                    act_id = act_m.group(1)
                    if not any(act_id in ln for ln in sliced):
                        found = sliced[0].strip()[:80]
                        probs.append(
                            f"lessons.md:{idx}: backlog link '[{label}]({rel_target}#L{s})' "
                            f"does not land on {act_id} (found: {found!r})"
                        )
            elif rel_target.endswith("/verdict.md"):
                before = line[: m.start()]
                nums = _label_verdict_item_nums(label, before)
                sections = _parse_verdict_items(tlines)
                for num in nums:
                    if num in sections:
                        # Archive has '## Item N' headings: require landing directly on the heading,
                        # never an Action Items table row.
                        head_re = re.compile(rf"^##\s+Item\s+{num}\b", re.I)
                        ok = any(head_re.match(ln.strip()) for ln in sliced)
                        if not ok:
                            found = sliced[0].strip()[:80]
                            probs.append(
                                f"lessons.md:{idx}: verdict link '[{label}]({rel_target}#L{s})' "
                                f"must land on '## Item {num}' heading (found: {found!r})"
                            )
                    elif not _slice_matches_verdict_item(sliced, num, label):
                        found = sliced[0].strip()[:80]
                        probs.append(
                            f"lessons.md:{idx}: verdict link '[{label}]({rel_target}#L{s})' "
                            f"does not land on Item {num} (found: {found!r})"
                        )
                if not nums:
                    if re.fullmatch(r"L\d+(?:-L\d+)?", label.strip()):
                        probs.append(
                            f"lessons.md:{idx}: verdict link '[{label}]({rel_target}#L{s})' "
                            "uses a raw line label instead of an item or C-section label"
                        )
                    else:
                        cm = re.search(r"\b(C[0-9]{2})\b", label)
                        if cm:
                            cid = cm.group(1)
                            if not any(re.search(rf"\b{re.escape(cid)}\b", ln) for ln in sliced):
                                found = sliced[0].strip()[:80]
                                probs.append(
                                    f"lessons.md:{idx}: verdict link '[{label}]({rel_target}#L{s})' "
                                    f"does not land on {cid} (found: {found!r})"
                                )
    return probs


def _extract_expr_tokens(expr: str) -> list[str]:
    """Extract concrete C++ identifier tokens required to appear at a Helper: ref line."""
    e = expr.strip()
    if not e or "/" in e and not e.startswith(("operator/", "Point2D::operator/")):
        return []
    # Call expression like std::isfinite(bulge) or std::numeric_limits<double>::quiet_NaN()
    m_call = re.fullmatch(r"([A-Za-z_][A-Za-z0-9_:<>]*)\(([^()]*)\)", e)
    if m_call:
        fn_part = m_call.group(1).split("::")[-1]
        arg_part = m_call.group(2).strip()
        toks = [fn_part] if len(fn_part) >= 3 else []
        if re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", arg_part) and len(arg_part) >= 3:
            toks.append(arg_part)
        return toks
    # Operator like Point2D::operator/ or Point2D::operator/=
    m_op = re.search(r"(operator\s*(?:/=|/|==|!=|<=|>=|\[\]|\(\)|[+\-*=]))$", e)
    if m_op:
        return [m_op.group(1)]
    # Qualified or unqualified identifier like policy::checked_ceil_to_size or finite_pt
    if re.fullmatch(r"[A-Za-z_][A-Za-z0-9_:]*", e):
        short = e.split("::")[-1]
        if len(short) >= 3 and short not in ("none", "true", "false"):
            return [short]
    return []


def _cpp_funcs_for(
    root: Path,
    rel_nscad: str,
    include_decls: bool,
    cache: dict[tuple[str, bool], list[dict[str, Any]]],
) -> list[dict[str, Any]]:
    key = (rel_nscad, include_decls)
    if key not in cache:
        p = root / rel_nscad
        if not p.is_file():
            cache[key] = []
        else:
            cache[key] = lib.parse_cpp_functions(lib.read_text(p), include_decls=include_decls)
    return cache[key]


def _slice_contains_token(slice_text: str, tok: str) -> bool:
    if tok.startswith("operator"):
        op_tail = tok[len("operator") :].strip()
        return bool(re.search(rf"\boperator\s*{re.escape(op_tail)}", slice_text))
    return bool(re.search(rf"(?<![A-Za-z0-9_]){re.escape(tok)}(?![A-Za-z0-9_])", slice_text))


def _lessons_tree_helper_problems(
    root: Path,
    lines: list[str],
    ctx: Ctx,
    cpp_cache: dict[tuple[str, bool], list[dict[str, Any]]],
) -> list[str]:
    """Verify live nscad/<path>:<line> symbol/content citations in Kernel Design Tree Helper: lines."""
    probs: list[str] = []
    in_tree = False
    for idx, line in enumerate(lines, start=1):
        if line.startswith("## "):
            in_tree = line.strip() == "## Kernel Design Tree"
            continue
        if not in_tree or "- Helper:" not in line:
            continue

        # 1. "`<helper>` (`nscad/...`) gates <fn_list> (<ref_list>)"
        m_gates = re.search(
            r"`([A-Za-z_][A-Za-z0-9_:]*)`\s*\(`nscad/[^`]+`\)\s+gates\s+([^(]+)\(([^)]+)\)",
            line,
        )
        if m_gates:
            helper_tok = m_gates.group(1).split("::")[-1]
            fn_names = [fn.split("::")[-1] for fn in BACKTICK_TOKEN_RE.findall(m_gates.group(2))]
            refs = list(NSCAD_REF_WITH_RANGE_RE.finditer(m_gates.group(3)))
            for r_i, rm in enumerate(refs):
                rel = "nscad/" + rm.group(1)
                s = int(rm.group(2))
                e = int(rm.group(3)) if rm.group(3) else s
                flines = ctx.lines_of(root / rel)
                if not flines or s < 1 or e > len(flines):
                    continue
                slice_text = "\n".join(flines[s - 1 : e])
                if not _slice_contains_token(slice_text, helper_tok):
                    probs.append(
                        f"lessons.md:{idx}: Tree Helper gates ref {rel}:{s}"
                        + (f"-{e}" if e != s else "")
                        + f" does not contain '{helper_tok}'"
                    )
                if len(fn_names) == len(refs):
                    want_fn = fn_names[r_i]
                    funcs = _cpp_funcs_for(root, rel, include_decls=False, cache=cpp_cache)
                    matching = [f for f in funcs if f["short_name"] == want_fn]
                    if matching and not any(
                        int(f["start_line"]) <= e and s <= int(f["end_line"]) for f in matching
                    ):
                        probs.append(
                            f"lessons.md:{idx}: Tree Helper gates ref {rel}:{s}"
                            + (f"-{e}" if e != s else "")
                            + f" is outside '{want_fn}'"
                        )

        # 2. Direct "`<expr>` (`nscad/<path>:<line>[-<end>]` ...)" pairs
        for dm in re.finditer(r"`([^`\n]+)`\s*\(([^)]+)\)", line):
            expr = dm.group(1)
            paren_body = dm.group(2)
            # Skip "gates" paren_body (already checked above; preceding backtick is last fn name)
            if m_gates and dm.start(2) == m_gates.start(3):
                continue
            toks = _extract_expr_tokens(expr)
            if not toks:
                continue
            refs = list(NSCAD_REF_WITH_RANGE_RE.finditer(paren_body))
            if not refs:
                continue
            # Only check the first ref when paren_body mentions another named symbol (e.g. default eps ...)
            check_refs = refs[:1] if re.search(r",\s*default\b|,\s*defined\b", paren_body) else refs
            for rm in check_refs:
                rel = "nscad/" + rm.group(1)
                s = int(rm.group(2))
                e = int(rm.group(3)) if rm.group(3) else s
                flines = ctx.lines_of(root / rel)
                if not flines or s < 1 or e > len(flines):
                    continue
                slice_text = "\n".join(flines[s - 1 : e])
                matched = all(_slice_contains_token(slice_text, t) for t in toks)
                # For non-call function/method names (e.g. `Geometry::intersect_segments` (`...:203`)),
                # also accept a line strictly inside that named function's definition body.
                if not matched and "(" not in expr and len(toks) == 1:
                    funcs = _cpp_funcs_for(root, rel, include_decls=False, cache=cpp_cache)
                    tok0 = toks[0]
                    matched = any(
                        (f["short_name"] == tok0 or f["short_name"].replace(" ", "") == tok0.replace(" ", ""))
                        and int(f["start_line"]) <= e
                        and s <= int(f["end_line"])
                        for f in funcs
                    )
                if not matched:
                    probs.append(
                        f"lessons.md:{idx}: Tree Helper ref {rel}:{s}"
                        + (f"-{e}" if e != s else "")
                        + f" does not match `{expr}` (expected {', '.join(toks)})"
                    )

        # 3. Sentence starting with "`<call_expr>` ... (`nscad/...:L1`, `nscad/...:L2`, ...)"
        #    e.g. "`std::isfinite(bulge)` is checked inline beside `finite_pt` on bulge metrics (`nscad/...:474`, ...)."
        for sent in re.split(r"\.\s+", line):
            ms = re.match(r"^\s*`([A-Za-z_][A-Za-z0-9_:<>]*\([^()]*\))`", sent)
            if not ms:
                continue
            expr = ms.group(1)
            toks = _extract_expr_tokens(expr)
            if not toks:
                continue
            mp = re.search(r"\(([^)]*nscad/[^)]*)\)\s*\.?\s*$", sent)
            if not mp:
                continue
            for rm in NSCAD_REF_WITH_RANGE_RE.finditer(mp.group(1)):
                rel = "nscad/" + rm.group(1)
                s = int(rm.group(2))
                e = int(rm.group(3)) if rm.group(3) else s
                flines = ctx.lines_of(root / rel)
                if not flines or s < 1 or e > len(flines):
                    continue
                slice_text = "\n".join(flines[s - 1 : e])
                if not all(_slice_contains_token(slice_text, t) for t in toks):
                    probs.append(
                        f"lessons.md:{idx}: Tree Helper clause `{expr}` ref {rel}:{s}"
                        + (f"-{e}" if e != s else "")
                        + f" does not contain {', '.join(toks)}"
                    )
    return probs


_CUE_TOKEN_RULES: tuple[tuple[str, tuple[str, ...]], ...] = (
    ("step clamp", ("steps", "256", "clamp")),
    ("documented cap", ("256", "cap", "clamp")),
    ("no angular floor", ("dtheta", "acos", "cos_half")),
)

_PROSE_OP_RULES: tuple[tuple[tuple[str, ...], tuple[str, ...]], ...] = (
    (
        ("deduplication", "drops the shared", "closing point", "trimming"),
        ("insert", "begin", "front", "back", "last", "pop_back", "erase"),
    ),
    (
        ("drops or clips", "counted drop", "counted and reported drop"),
        ("dropped_pattern_lines", "clipped_pattern_lines"),
    ),
)

_TRIVIAL_IDENTIFIERS: frozenset[str] = frozenset({
    "int", "double", "float", "bool", "char", "void", "auto", "const", "static",
    "size_t", "ptrdiff_t", "true", "false", "nan", "inf", "std", "policy",
    "detail", "nscad", "kernel", "math", "geometry", "return", "struct",
    "class", "enum", "span", "vector", "string", "nullptr", "abs", "min", "max",
})


def _is_doc_comment_line(ln: str) -> bool:
    return ln.strip().startswith("///")


def _doc_comment_body(ln: str) -> str:
    s = ln.strip()
    return s[3:].strip() if s.startswith("///") else ""


def _doc_sentence_continues(prev_ln: str, next_ln: str) -> bool:
    """True when prev_ln and next_ln are consecutive /// lines splitting one sentence."""
    if not (_is_doc_comment_line(prev_ln) and _is_doc_comment_line(next_ln)):
        return False
    pb = _doc_comment_body(prev_ln)
    nb = _doc_comment_body(next_ln)
    if not pb or not nb:
        return False
    return pb[-1] not in ".!:;)"


def _doc_block_len(flines: list[str], line_1based: int) -> int:
    if not (1 <= line_1based <= len(flines)) or not _is_doc_comment_line(flines[line_1based - 1]):
        return 0
    lo = line_1based
    while lo > 1 and _is_doc_comment_line(flines[lo - 2]):
        lo -= 1
    hi = line_1based
    while hi < len(flines) and _is_doc_comment_line(flines[hi]):
        hi += 1
    return hi - lo + 1


def _header_class_names(flines: list[str]) -> set[str]:
    names: set[str] = set()
    for ln in flines:
        m = re.match(r"^\s*(?:class|struct)\s+([A-Za-z_][A-Za-z0-9_]*)\b", ln)
        if m:
            names.add(m.group(1))
    return names


def header_slice_bleed_problems(
    flines: list[str],
    decls: list[dict[str, Any]],
    s: int,
    e: int,
    mentioned_symbols: set[str],
    has_subclause_cue: bool = False,
) -> list[str]:
    """Validate a cited header range [s, e] itself (no +6 lookahead masking).

    Rejects:
      1. First or last declaration overlapping [s, e] whose short_name is not in mentioned_symbols
         (allows intervening struct members between two mentioned methods, e.g. operator/..operator/=,
         and class-wide citations naming only the enclosing class/struct such as UndoStack/SpatialIndex).
      2. Starting or ending strictly mid-sentence inside a `///` doc-comment block (unless has_subclause_cue,
         or citing a sub-slice strictly within one long >12-line doc-comment block with no declarations).
      3. A doc-comment-only trailing slice whose immediately attached declaration is not in mentioned_symbols.
    """
    probs: list[str] = []
    if not flines or s < 1 or e < s or e > len(flines) or not mentioned_symbols:
        return probs

    mentioned_low = {m.lower() for m in mentioned_symbols}
    class_names = _header_class_names(flines)
    # If the claim names ONLY class/struct name(s) (no specific member function), member methods
    # inside that class are part of the class citation rather than unrelated declarations.
    class_only = bool(mentioned_symbols) and all(m in class_names for m in mentioned_symbols)

    def _is_mentioned(name: str) -> bool:
        n_clean = name.replace(" ", "")
        return (
            name in mentioned_symbols
            or name.lower() in mentioned_low
            or n_clean in mentioned_symbols
            or n_clean.lower() in mentioned_low
        )

    overlapping = sorted(
        (d for d in decls if int(d["start_line"]) <= e and int(d["end_line"]) >= s),
        key=lambda d: (int(d["start_line"]), int(d["end_line"])),
    )
    if overlapping and not class_only:
        boundary_bad = sorted(
            {
                d["short_name"]
                for d in (overlapping[0], overlapping[-1])
                if not _is_mentioned(d["short_name"])
            }
        )
        if boundary_bad:
            probs.append(
                f"overlaps unrelated declaration(s) {', '.join(boundary_bad)} "
                f"(expected subset of {', '.join(sorted(mentioned_symbols))})"
            )

    if not has_subclause_cue:
        long_pure_doc_s = not overlapping and _doc_block_len(flines, s) > 12
        long_pure_doc_e = not overlapping and _doc_block_len(flines, e) > 12
        if s > 1 and not long_pure_doc_s and _doc_sentence_continues(flines[s - 2], flines[s - 1]):
            probs.append(f"starts mid-sentence in doc comment at line {s} (continues from line {s - 1})")
        if e < len(flines) and not long_pure_doc_e and _doc_sentence_continues(flines[e - 1], flines[e]):
            probs.append(f"ends mid-sentence in doc comment at line {e} (continues on line {e + 1})")

    # If the trailing line e is a doc-comment line, resolve the single declaration attached directly
    # after the contiguous doc-comment block (never jumping over blank lines or another declaration).
    attached: list[dict[str, Any]] = []
    if _is_doc_comment_line(flines[e - 1]):
        j = e + 1
        while j <= len(flines) and _is_doc_comment_line(flines[j - 1]):
            j += 1
        if j <= len(flines):
            attached = [d for d in decls if int(d["start_line"]) == j]

    if attached and not class_only and not any(_is_mentioned(d["short_name"]) for d in attached):
        got = sorted({d["short_name"] for d in attached})
        probs.append(
            f"doc comment attaches to {', '.join(got)}, not to {', '.join(sorted(mentioned_symbols))}"
        )

    owned = overlapping + attached
    if owned and not class_only and not any(_is_mentioned(d["short_name"]) for d in owned):
        got = sorted({d["short_name"] for d in owned})
        probs.append(
            f"lands on {', '.join(got)}, not on {', '.join(sorted(mentioned_symbols))}"
        )
    return probs


def _entry_prose_excluding_sweep_and_evidence(entry_lines: list[str]) -> str:
    """Return entry heading + Anti-Pattern / Verified Rule / Principle / Applies To (excluding Sweep/Source Evidence)."""
    out: list[str] = []
    skip = False
    for ln in entry_lines:
        if ln.startswith("- **Sweep") or ln.startswith("- **Source Evidence"):
            skip = True
            continue
        if ln.startswith("- **"):
            skip = False
        if not skip:
            out.append(ln)
    return "\n".join(out)


def _prose_backtick_identifiers(prose: str) -> set[str]:
    out: set[str] = set()
    for bt in BACKTICK_TOKEN_RE.findall(prose):
        if bt.startswith(("nscad/", "audits/", "actions/", "wiki/", "scripts/", "grep ", "python3 ")):
            continue
        for m in re.finditer(r"(?:[A-Za-z_][A-Za-z0-9_]*::)*([A-Za-z_][A-Za-z0-9_]*)", bt):
            short = m.group(1)
            if len(short) >= 3 and short.lower() not in _TRIVIAL_IDENTIFIERS:
                out.add(short)
    return out


def _lessons_source_commit_problem(root: Path, lines: list[str], head: str | None = None) -> list[str]:
    """Require lessons.md frontmatter source_commit == nscad HEAD when root is a git repo."""
    if head is None:
        if not ((root / ".git").exists() and lib.is_git_root(root)):
            return []
        head = lib.nscad_head(root)
    if not lines or lines[0].strip() != "---":
        return ["lessons.md:1: missing YAML frontmatter (cannot verify source_commit)"]
    sc_val: str | None = None
    sc_lno = 1
    for idx in range(1, len(lines)):
        if lines[idx].strip() == "---":
            break
        m = re.match(r'^source_commit:\s*"?([^"\s]+)"?\s*$', lines[idx].strip())
        if m:
            sc_val = m.group(1)
            sc_lno = idx + 1
            break
    if not sc_val:
        return ["lessons.md:1: missing frontmatter 'source_commit'"]
    if not lib.same_commit(sc_val, head):
        return [
            f"lessons.md:{sc_lno}: frontmatter source_commit {sc_val!r} != nscad HEAD {head!r} "
            "(refresh live refs with scripts/refresh_live_refs.py)"
        ]
    return []


def _entry_named_symbols(entry_text: str) -> set[str]:
    """Collect candidate C++ function/method short names explicitly mentioned in a LES entry or claim."""
    names: set[str] = set()
    # Backticked tokens: `foo`, `Cls::foo`, `foo()`, `Cls::foo(int)`, `operator/`, `operator/=`
    for bt in BACKTICK_TOKEN_RE.findall(entry_text):
        for mop in re.finditer(r"operator\s*(?:/=|/|==|!=|<=|>=|\[\]|\(\)|[+\-*]=?)", bt):
            op = mop.group(0).replace(" ", "")
            names.add(op)
        for m in re.finditer(r"(?:[A-Za-z_][A-Za-z0-9_]*::)*([A-Za-z_][A-Za-z0-9_]*)", bt):
            short = m.group(1)
            if len(short) >= 3:
                names.add(short)
    # Also bare snake_case words in the entry heading line (e.g. "Bulge_kind classifies..." or "normalize_angle")
    first_line = entry_text.splitlines()[0] if entry_text else ""
    for m in re.finditer(r"\b([A-Za-z_][A-Za-z0-9_]*_[A-Za-z0-9_]+)\b", first_line):
        names.add(m.group(1))
        names.add(m.group(1).lower())
    return names


def _lessons_source_content_problems(
    root: Path,
    les: str,
    entry_lines: list[str],
    field_at: int,
    field_end: int,
    ctx: Ctx,
    cpp_cache: dict[tuple[str, bool], list[dict[str, Any]]],
) -> list[str]:
    """Verify live nscad/<path>:<line> citations in a LES-* Source Evidence block match live code."""
    probs: list[str] = []
    entry_text = "\n".join(entry_lines)
    named = _entry_named_symbols(entry_text)
    named_lower = {n.lower() for n in named}

    for k in range(field_at, field_end):
        line = entry_lines[k]
        lineno = k  # caller passes 1-based offset via wrapper
        for rm in NSCAD_REF_WITH_RANGE_RE.finditer(line):
            rel = "nscad/" + rm.group(1)
            if rel.startswith("nscad/tests/"):
                continue
            s = int(rm.group(2))
            e = int(rm.group(3)) if rm.group(3) else s
            flines = ctx.lines_of(root / rel)
            if not flines or s < 1 or e < s or e > len(flines):
                continue
            slice_text = "\n".join(flines[s - 1 : e])
            tail_after = line[rm.end() : rm.end() + 45]

            # 1. Parenthesized cue check, e.g. "(step clamp)", "(documented cap)", "(no angular floor now)"
            m_cue = re.match(r"`?\s*\(([^)]+)\)", tail_after)
            if m_cue:
                cue_low = m_cue.group(1).lower()
                for cue_key, want_any in _CUE_TOKEN_RULES:
                    if cue_key in cue_low:
                        if not any(tok in slice_text.lower() for tok in want_any):
                            probs.append(
                                f"lessons.md:{lineno}: {les} live ref {rel}:{s}"
                                + (f"-{e}" if e != s else "")
                                + f" ({m_cue.group(1)}) does not contain any of {want_any}"
                            )

            # 2. Enclosing AST/parsed function + intra-function slice-relevance check for nscad/src/
            if rel.startswith("nscad/src/") and rel.endswith((".cpp", ".cc", ".c", ".hpp", ".h")):
                funcs = _cpp_funcs_for(root, rel, include_decls=False, cache=cpp_cache)
                file_fn_names = {f["short_name"] for f in funcs}
                mentioned_in_file = {
                    fn for fn in file_fn_names if fn in named or fn.lower() in named_lower
                }
                overlapping = [
                    f for f in funcs if int(f["start_line"]) <= e and s <= int(f["end_line"])
                ]
                if mentioned_in_file:
                    if overlapping and not any(f["short_name"] in mentioned_in_file for f in overlapping):
                        got_names = sorted({f["short_name"] for f in overlapping})
                        probs.append(
                            f"lessons.md:{lineno}: {les} live ref {rel}:{s}"
                            + (f"-{e}" if e != s else "")
                            + f" falls in {', '.join(got_names)}, not in entry functions "
                            + f"{', '.join(sorted(mentioned_in_file))}"
                        )
                # General intra-function sub-slice relevance check (when ref cites a narrow sub-slice
                # strictly smaller than one enclosing function body and carries no explicit cue).
                if not m_cue and len(overlapping) == 1:
                    fn = overlapping[0]
                    fn_s, fn_e = int(fn["start_line"]), int(fn["end_line"])
                    if s > fn_s and (e - s + 1) < (fn_e - fn_s + 1):
                        fn_body = "\n".join(flines[fn_s - 1 : fn_e])
                        prose = _entry_prose_excluding_sweep_and_evidence(entry_lines)
                        prose_low = prose.lower()
                        fn_name = fn["short_name"]
                        # Union of (a) named identifiers/helpers from entry prose present in fn_body
                        # and (b) domain operation-class tokens stated in prose present in fn_body.
                        expected_toks: set[str] = {
                            tok
                            for tok in _prose_backtick_identifiers(prose)
                            if tok != fn_name
                            and tok.lower() != fn_name.lower()
                            and _slice_contains_token(fn_body, tok)
                        }
                        for prose_keys, op_toks in _PROSE_OP_RULES:
                            if any(pk in prose_low for pk in prose_keys):
                                for ot in op_toks:
                                    if _slice_contains_token(fn_body, ot):
                                        expected_toks.add(ot)
                        if expected_toks and not any(
                            _slice_contains_token(slice_text, tok) for tok in expected_toks
                        ):
                            probs.append(
                                f"lessons.md:{lineno}: {les} live ref {rel}:{s}"
                                + (f"-{e}" if e != s else "")
                                + f" inside {fn_name} does not show the claimed code/operation "
                                + f"(expected one of {', '.join(sorted(expected_toks))})"
                            )

            # 3. Header declaration/doc-comment check for nscad/include/ files (on the slice itself)
            if rel.startswith("nscad/include/") and rel.endswith((".hpp", ".h")):
                decls = _cpp_funcs_for(root, rel, include_decls=True, cache=cpp_cache)
                hdr_fn_names = {f["short_name"] for f in decls}
                mentioned_in_hdr = {
                    fn for fn in hdr_fn_names if fn in named or fn.lower() in named_lower
                }
                if mentioned_in_hdr:
                    hprobs = header_slice_bleed_problems(
                        flines,
                        decls,
                        s,
                        e,
                        mentioned_in_hdr,
                        has_subclause_cue=bool(m_cue),
                    )
                    for hp in hprobs:
                        probs.append(
                            f"lessons.md:{lineno}: {les} live header ref {rel}:{s}"
                            + (f"-{e}" if e != s else "")
                            + f" {hp}"
                        )
    return probs


def _evidence_stem_key(fname: str) -> str:
    """Normalize -O0.txt / -O2.txt pair to one probe stem so identical -O0/-O2 pairs need one citation."""
    if fname.endswith("-O0.txt"):
        return fname[:-7]
    if fname.endswith("-O2.txt"):
        return fname[:-7]
    return fname


def _lessons_measured_coverage_problems(
    root: Path,
    les: str,
    field_start_lineno: int,
    field_lines: list[str],
    tags: list[Tag],
    ctx: Ctx,
) -> list[str]:
    """Verify every EV:MEASURED range of every cited verdict.md Item N is covered (no zero-overlap gaps)."""
    probs: list[str] = []
    # Group lesson EV:MEASURED covered line numbers by (archive_rel_dir, normalized_probe_stem)
    covered: dict[tuple[str, str], set[int]] = {}
    for t in tags:
        if t.kind != "MEASURED" or not t.target.startswith("audits/"):
            continue
        p = Path(t.target)
        if p.parent.name != "evidence":
            continue
        arch_dir = p.parent.parent.as_posix()
        key = (arch_dir, _evidence_stem_key(p.name))
        covered.setdefault(key, set()).update(range(t.start, t.end + 1))

    # Collect verdict.md item numbers cited in Source Evidence
    verdict_items_cited: dict[str, list[int]] = {}
    for line in field_lines:
        for m in MD_ANCHOR_LINK_RE.finditer(line):
            label, rel_target = m.group(1), m.group(2)
            if not rel_target.endswith("/verdict.md"):
                continue
            nums = _label_verdict_item_nums(label, line[: m.start()])
            if nums:
                bucket = verdict_items_cited.setdefault(rel_target, [])
                for n in nums:
                    if n not in bucket:
                        bucket.append(n)

    for rel_verdict, item_nums in verdict_items_cited.items():
        vlines = ctx.lines_of(root / rel_verdict)
        if not vlines:
            continue
        arch_dir = Path(rel_verdict).parent.as_posix()
        sections = _parse_verdict_items(vlines)
        for num in item_nums:
            sec = sections.get(num)
            if not sec:
                continue
            # Deduplicate identical (stem_key, vs, ve) pairs across -O0/-O2 in the verdict item
            seen_ranges: dict[tuple[str, int, int], str] = {}
            for sln in sec:
                for tm in FILE_TAG_RE.finditer(sln):
                    if tm.group(1) != "MEASURED":
                        continue
                    targ = tm.group(2)
                    if not targ.startswith("evidence/"):
                        continue
                    fname = Path(targ).name
                    stem_key = _evidence_stem_key(fname)
                    vs = int(tm.group(3))
                    ve = int(tm.group(4)) if tm.group(4) else vs
                    rkey = (stem_key, vs, ve)
                    if rkey not in seen_ranges or fname.endswith("-O0.txt"):
                        seen_ranges[rkey] = fname
            for (stem_key, vs, ve), display_fname in seen_ranges.items():
                cov = covered.get((arch_dir, stem_key), set())
                rng = set(range(vs, ve + 1))
                missing = sorted(rng - cov)
                if missing:
                    rdesc = f"{vs}-{ve}" if vs != ve else str(vs)
                    probs.append(
                        f"lessons.md:{field_start_lineno}: {les} EV:MEASURED misses verdict.md "
                        f"Item {num} {display_fname}:{rdesc} "
                        f"(missing line(s): {', '.join(str(x) for x in missing)})"
                    )
    return probs


# Header doc tokens that mark a keep-class beside a failure class. A Phase 5
# Tree branch, Verified Rule, or card Synthesis bullet that names such a
# function must repeat every keep token the header documents.
_HEADER_KEEP_TOKENS = (
    "short-chord Degenerate",
    "Straight",
    "chord box",
    "arc box",
)
_HEADER_FAIL_TOKENS = (
    "quiet NaN",
    "quiet_NaN",
    "empty",
)
_TREE_CLOSED_RE = re.compile(
    r"Closed, unit `#(\d+)` `([a-z0-9][a-z0-9_-]*)`"
)
_TREE_GROUP_RANGE_RE = re.compile(
    r"units `#(\d+)`\.\.`#(\d+)`|\(`#(\d+)`\.\.`#(\d+)`\)"
)
_TREE_PENDING_RANGE_RE = re.compile(
    r"\(`#(\d+)`\.\.`#(\d+)`\)\s*--\s*pending"
)


def _token_in_text(text: str, tok: str) -> bool:
    if tok == "Straight":
        return bool(re.search(r"(?<![A-Za-z0-9_])Straight(?![A-Za-z0-9_])", text))
    return tok in text


def _header_doc_above(flines: list[str], decl_line: int) -> tuple[str, int]:
    if decl_line < 2 or decl_line > len(flines):
        return "", 0
    i = decl_line - 1
    while i > 0 and not flines[i - 1].strip():
        i -= 1
    if i < 1 or not _is_doc_comment_line(flines[i - 1]):
        return "", 0
    hi = i
    lo = i
    while lo > 1 and _is_doc_comment_line(flines[lo - 2]):
        lo -= 1
    text = " ".join(_doc_comment_body(flines[k]) for k in range(lo - 1, hi))
    return text, lo


def _header_docs_by_short_name(root: Path) -> dict[str, list[dict[str, Any]]]:
    docs: dict[str, list[dict[str, Any]]] = {}
    include_root = root / "nscad" / "include"
    if not include_root.is_dir():
        return docs
    for path in sorted(include_root.rglob("*.hpp")):
        rel = path.relative_to(root).as_posix()
        flines = lib.read_text(path).splitlines()
        for fn in lib.parse_cpp_functions("\n".join(flines), include_decls=True):
            short = str(fn.get("short_name") or "")
            start = int(fn.get("start_line") or 0)
            if not short or start < 1:
                continue
            doc, doc_lo = _header_doc_above(flines, start)
            if not doc or doc_lo < 1:
                continue
            docs.setdefault(short, []).append(
                {"rel": rel, "doc": doc, "doc_lo": doc_lo, "decl": start}
            )
    return docs


def _multi_class_keep_tokens(doc: str) -> list[str]:
    keep = [tok for tok in _HEADER_KEEP_TOKENS if _token_in_text(doc, tok)]
    fail = any(tok in doc for tok in _HEADER_FAIL_TOKENS)
    if keep and fail:
        return keep
    return []


def _load_units(root: Path) -> list[dict[str, Any]]:
    path = root / "audits" / "units.json"
    if not path.is_file():
        return []
    data = json.loads(lib.read_text(path))
    units = data.get("vertical_units") or data.get("units") or []
    return [u for u in units if isinstance(u, dict)]


def _unit_public_short_names(unit: dict[str, Any]) -> list[str]:
    names: list[str] = []
    for raw in unit.get("functions") or []:
        text = str(raw)
        if "(anon)" in text:
            continue
        short = text.split("::")[-1]
        if short and short not in names:
            names.append(short)
    return names


def _closed_tree_branches(lines: list[str]) -> list[tuple[int, int, str, str]]:
    """Return (lineno, unit_no, unit_id, branch_text) for Closed Tree branches."""
    out: list[tuple[int, int, str, str]] = []
    in_tree = False
    i = 0
    while i < len(lines):
        line = lines[i]
        if line.startswith("## "):
            in_tree = line.strip() == "## Kernel Design Tree"
            i += 1
            continue
        if in_tree:
            m = _TREE_CLOSED_RE.search(line)
            if m:
                text = line
                j = i + 1
                while j < len(lines) and lines[j].startswith("      - Helper:"):
                    text += "\n" + lines[j]
                    j += 1
                out.append((i + 1, int(m.group(1)), m.group(2), text))
                i = j
                continue
        i += 1
    return out


def _function_clause_text(text: str, short: str, known: set[str]) -> str:
    """Text of the clause that names `short`, plus following clauses until another function is named."""
    parts = [part.strip() for part in re.split(r"[;\n]", text) if part.strip()]
    name_re = {
        name: re.compile(rf"(?<![A-Za-z0-9_]){re.escape(name)}(?![A-Za-z0-9_])")
        for name in known
    }
    chunks: list[str] = []
    active = False
    for part in parts:
        named = [name for name, pat in name_re.items() if pat.search(part)]
        if named:
            if short in named:
                active = True
                chunks.append(part)
            elif active:
                break
            else:
                active = False
        elif active:
            chunks.append(part)
    return " ".join(chunks)


def _lessons_tree_contract_problems(root: Path, lines: list[str]) -> list[str]:
    """Fail when a Closed Tree branch names a multi-class function and drops a header keep token."""
    probs: list[str] = []
    docs = _header_docs_by_short_name(root)
    branches = _closed_tree_branches(lines)
    closed_nos = {no for _, no, _, _ in branches}
    for lineno, _no, unit_id, text in branches:
        for short, entries in docs.items():
            keep = [tok for ent in entries for tok in _multi_class_keep_tokens(ent["doc"])]
            keep = list(dict.fromkeys(keep))
            if not keep:
                continue
            clause = _function_clause_text(text, short, set(docs))
            if not clause:
                continue
            missing = [tok for tok in keep if not _token_in_text(clause, tok)]
            if missing:
                probs.append(
                    f"lessons.md:{lineno}: Tree branch for `{unit_id}` names `{short}` "
                    f"but drops header keep token(s): {', '.join(missing)}"
                )
    in_tree = False
    for idx, line in enumerate(lines, start=1):
        if line.startswith("## "):
            in_tree = line.strip() == "## Kernel Design Tree"
            continue
        if not in_tree:
            continue
        pm = _TREE_PENDING_RANGE_RE.search(line)
        if pm:
            a, b = int(pm.group(1)), int(pm.group(2))
            overlap = [no for no in sorted(closed_nos) if a <= no <= b]
            if overlap:
                probs.append(
                    f"lessons.md:{idx}: pending Tree group range #{a}..#{b} still includes "
                    f"closed unit number(s): {', '.join('#' + str(n) for n in overlap)}"
                )
    # Group header ranges must cover Closed child unit numbers that follow them.
    group_line = None
    group_range: tuple[int, int] | None = None
    in_tree = False
    for idx, line in enumerate(lines, start=1):
        if line.startswith("## "):
            in_tree = line.strip() == "## Kernel Design Tree"
            group_line = None
            group_range = None
            continue
        if not in_tree:
            continue
        gm = _TREE_GROUP_RANGE_RE.search(line)
        if gm and "Closed, unit" not in line and "-- pending" not in line:
            group_line = idx
            group_range = (int(gm.group(1) or gm.group(3)), int(gm.group(2) or gm.group(4)))
            continue
        cm = _TREE_CLOSED_RE.search(line)
        if cm and group_range is not None and group_line is not None:
            no = int(cm.group(1))
            a, b = group_range
            if no < a or no > b:
                probs.append(
                    f"lessons.md:{group_line}: Tree group range #{a}..#{b} does not include "
                    f"closed unit #{no} `{cm.group(2)}`"
                )
    return probs


def _lessons_verified_rule_contract_problems(root: Path, lines: list[str]) -> list[str]:
    """Fail when a Verified Rule cites a multi-class header and drops a keep token."""
    probs: list[str] = []
    docs = _header_docs_by_short_name(root)
    i = 0
    while i < len(lines):
        m = re.match(r"^### (LES-[A-Z]+-[0-9]{3})\b", lines[i])
        if not m:
            i += 1
            continue
        les = m.group(1)
        j = i + 1
        while j < len(lines) and not lines[j].startswith(("### ", "## ")):
            j += 1
        block = lines[i:j]
        rule = next((ln for ln in block if ln.startswith("- **Verified Rule**:")), "")
        src = "\n".join(block)
        if les in LEGACY_LESSONS or not rule:
            i = j
            continue
        cited: list[tuple[str, int, int]] = []
        for sm in re.finditer(
            r"nscad/(include/[A-Za-z0-9_./-]+\.(?:hpp|h)):(\d+)(?:-(\d+))?",
            src,
        ):
            s = int(sm.group(2))
            e = int(sm.group(3) or sm.group(2))
            cited.append(("nscad/" + sm.group(1), s, e))
        for short, entries in docs.items():
            keep: list[str] = []
            hit = False
            for ent in entries:
                tokens = _multi_class_keep_tokens(ent["doc"])
                if not tokens:
                    continue
                for rel, s, e in cited:
                    if rel == ent["rel"] and not (e < ent["doc_lo"] or s > ent["decl"]):
                        hit = True
                        for tok in tokens:
                            if tok not in keep:
                                keep.append(tok)
            if not hit:
                continue
            missing = [tok for tok in keep if not _token_in_text(rule, tok)]
            if missing:
                probs.append(
                    f"lessons.md:{i + 1}: {les} Verified Rule cites `{short}` header "
                    f"but drops header keep token(s): {', '.join(missing)}"
                )
        i = j
    return probs


def wiki_card_contract_problems(root: Path) -> list[str]:
    """Fail when a module-card Synthesis bullet names a multi-class function and drops a keep token."""
    probs: list[str] = []
    docs = _header_docs_by_short_name(root)
    sources = root / "wiki" / "sources"
    if not sources.is_dir():
        return probs
    for path in sorted(sources.glob("mod-*.md")):
        rel = path.relative_to(root).as_posix()
        lines = lib.read_text(path).splitlines()
        in_synth = False
        for idx, line in enumerate(lines, start=1):
            if line.startswith("## "):
                in_synth = line.strip() == "## Synthesis"
                continue
            if not in_synth or not line.startswith("- "):
                continue
            for short, entries in docs.items():
                keep = [tok for ent in entries for tok in _multi_class_keep_tokens(ent["doc"])]
                keep = list(dict.fromkeys(keep))
                if not keep:
                    continue
                if not re.search(rf"(?<![A-Za-z0-9_]){re.escape(short)}(?![A-Za-z0-9_])", line):
                    continue
                missing = [tok for tok in keep if not _token_in_text(line, tok)]
                if missing:
                    probs.append(
                        f"{rel}:{idx}: Synthesis names `{short}` but drops header keep "
                        f"token(s): {', '.join(missing)}"
                    )
    return probs


def phase5_close_problems(root: Path, unit_id: str) -> list[str]:
    """post-p5: the closing unit must have a Closed Tree branch that names every multi-class function."""
    probs: list[str] = []
    lessons = root / "lessons.md"
    if not lessons.is_file():
        return [f"lessons.md missing"]
    lines = lib.read_text(lessons).splitlines()
    branches = [b for b in _closed_tree_branches(lines) if b[2] == unit_id]
    if not branches:
        probs.append(f"lessons.md: Kernel Design Tree has no Closed branch for unit `{unit_id}`")
        return probs
    _lineno, unit_no, _uid, text = branches[0]
    docs = _header_docs_by_short_name(root)
    unit = next((u for u in _load_units(root) if u.get("id") == unit_id), None)
    if unit is None:
        probs.append(f"audits/units.json has no unit `{unit_id}`")
        return probs
    card_rel = str(unit.get("card") or "")
    card_text = ""
    if card_rel:
        card_path = root / card_rel
        if card_path.is_file():
            card_text = lib.read_text(card_path)
    for short in _unit_public_short_names(unit):
        keep = [
            tok
            for ent in docs.get(short, [])
            for tok in _multi_class_keep_tokens(ent["doc"])
        ]
        keep = list(dict.fromkeys(keep))
        if not keep:
            continue
        clause = _function_clause_text(text, short, set(docs))
        if not clause:
            probs.append(
                f"lessons.md:{_lineno}: Tree branch for `{unit_id}` does not name "
                f"multi-class function `{short}`"
            )
            continue
        missing = [tok for tok in keep if not _token_in_text(clause, tok)]
        if missing:
            probs.append(
                f"lessons.md:{_lineno}: Tree branch for `{unit_id}` names `{short}` "
                f"but drops header keep token(s): {', '.join(missing)}"
            )
        if card_text and not re.search(
            rf"(?<![A-Za-z0-9_]){re.escape(short)}(?![A-Za-z0-9_])", card_text
        ):
            probs.append(
                f"{card_rel}: Synthesis does not name multi-class function `{short}`"
            )
        elif card_text:
            # Require the keep tokens on at least one Synthesis bullet that names the function.
            synth_ok = False
            in_synth = False
            for line in card_text.splitlines():
                if line.startswith("## "):
                    in_synth = line.strip() == "## Synthesis"
                    continue
                if not in_synth or not line.startswith("- "):
                    continue
                if not re.search(rf"(?<![A-Za-z0-9_]){re.escape(short)}(?![A-Za-z0-9_])", line):
                    continue
                if all(_token_in_text(line, tok) for tok in keep):
                    synth_ok = True
                    break
            if not synth_ok:
                probs.append(
                    f"{card_rel}: Synthesis bullet for `{short}` drops header keep token(s): "
                    f"{', '.join(keep)}"
                )
    # Group range must include this closed unit number.
    in_tree = False
    group_range: tuple[int, int] | None = None
    saw_unit = False
    for line in lines:
        if line.startswith("## "):
            in_tree = line.strip() == "## Kernel Design Tree"
            continue
        if not in_tree:
            continue
        gm = _TREE_GROUP_RANGE_RE.search(line)
        if gm and "Closed, unit" not in line and "-- pending" not in line:
            group_range = (int(gm.group(1) or gm.group(3)), int(gm.group(2) or gm.group(4)))
            continue
        cm = _TREE_CLOSED_RE.search(line)
        if cm and cm.group(2) == unit_id:
            saw_unit = True
            if group_range is not None:
                a, b = group_range
                if unit_no < a or unit_no > b:
                    probs.append(
                        f"lessons.md: Tree group range #{a}..#{b} does not include "
                        f"closed unit #{unit_no} `{unit_id}`"
                    )
    if not saw_unit:
        probs.append(f"lessons.md: Kernel Design Tree has no Closed branch for unit `{unit_id}`")
    return probs


def lessons_problems(root: Path, expected_head: str | None = None) -> list[str]:
    path = root / "lessons.md"
    if not path.is_file():
        return []
    lines = lib.read_text(path).splitlines()
    ctx = Ctx(root, root, repo_evidence=True)
    cpp_cache: dict[tuple[str, bool], list[dict[str, Any]]] = {}
    probs: list[str] = []
    probs.extend(_lessons_source_commit_problem(root, lines, head=expected_head))
    probs.extend(_lessons_anchor_problems(root, lines, ctx))
    probs.extend(_lessons_tree_helper_problems(root, lines, ctx, cpp_cache))
    probs.extend(_lessons_tree_contract_problems(root, lines))
    probs.extend(_lessons_verified_rule_contract_problems(root, lines))
    i = 0
    while i < len(lines):
        m = re.match(r"^### (LES-[A-Z]+-[0-9]{3})\b", lines[i])
        if not m:
            i += 1
            continue
        les = m.group(1)
        j = i + 1
        while j < len(lines) and not lines[j].startswith(("### ", "## ")):
            j += 1
        field_at = next((k for k in range(i, j) if lines[k].startswith("- **Source Evidence")), None)
        if field_at is not None:
            end = next((k for k in range(field_at + 1, j) if lines[k].startswith("- **")), j)
            # Live nscad/<path>:<line> content/function check runs on ALL entries (including legacy)
            # because lessons.md states all live nscad line numbers are at current source_commit.
            entry_slice = lines[i:j]
            raw_content_probs = _lessons_source_content_problems(
                root, les, entry_slice, field_at - i, end - i, ctx, cpp_cache
            )
            for p in raw_content_probs:
                # Adjust relative offset k (0-based inside entry_slice) -> 1-based line in lessons.md
                probs.append(
                    re.sub(
                        r"^lessons\.md:(\d+):",
                        lambda mm: f"lessons.md:{i + int(mm.group(1)) + 1}:",
                        p,
                    )
                )
        if les not in LEGACY_LESSONS:
            if field_at is None:
                probs.append(f"lessons.md:{i + 1}: {les} has no '- **Source Evidence**' field")
            else:
                end = next((k for k in range(field_at + 1, j) if lines[k].startswith("- **")), j)
                tags: list[Tag] = []
                for k in range(field_at, end):
                    t, p = parse_tags(lines[k], k + 1)
                    probs.extend(f"lessons.md:{x[5:]}" for x in p)
                    tags.extend(t)
                if not tags:
                    probs.append(f"lessons.md:{field_at + 1}: {les} Source Evidence has no evidence tag")
                for t in tags:
                    if t.kind == "MEASURED" and t.target.startswith("audits/"):
                        hdr = ctx.lines_of(root / t.target)
                        ctx.base_commit = (header_value(hdr, "commit") or header_value(hdr, "base_commit")) if hdr else None
                    probs.extend(check_tag(ctx, t, "lessons.md"))
                    ctx.base_commit = None
                probs.extend(
                    _lessons_measured_coverage_problems(
                        root, les, field_at + 1, lines[field_at:end], tags, ctx
                    )
                )
        i = j
    return probs


# ---------------------------------------------------------------------------
# Command line
# ---------------------------------------------------------------------------

def check_plan_cli(
    ctx: Ctx,
    text: str,
    label: str,
    prep_file: Path | None = None,
) -> tuple[list[Tag], list[str], int]:
    """check_plan plus the PROPOSED:ACT- placement rule (gate_phase.py runs that one separately)."""
    tags, probs, claims = check_plan(ctx, text, label, prep_file=prep_file)
    return tags, probs + proposed_problems(text, label), claims


CHECKS = {"internal": check_internal, "verify": check_verify, "verdict": check_verdict,
          "plan": check_plan_cli, "review": check_review}


def main() -> int:
    ap = argparse.ArgumentParser(description="Read-only AGENTS.md Section 9 evidence checks.")
    ap.add_argument("--kind", choices=sorted(CHECKS), help="Report kind of FILE")
    ap.add_argument("file", nargs="?", help="Report file (its folder holds evidence/)")
    ap.add_argument("--base-commit", metavar="SHA", help="Commit the evidence headers must name")
    ap.add_argument("--source-commit", metavar="SHA", help="Commit for EV:SOURCE nscad lines (default working tree)")
    ap.add_argument("--prep-file", metavar="PATH", help="Optional plan-prep JSON file for --kind plan (plan-v2-schema)")
    ap.add_argument("--archive", metavar="DIR", help="Check one archived audits/<dir>/<sha> folder")
    ap.add_argument("--lessons", action="store_true", help="Check non-legacy lessons.md entries")
    ap.add_argument("--root", metavar="DIR", help="Repository root (default: parent of scripts/)")
    a = ap.parse_args()
    root = Path(a.root).resolve() if a.root else lib.DEFAULT_ROOT
    probs: list[str] = []
    if a.archive:
        rel_dir = a.archive.rstrip("/")
        if not (root / rel_dir).is_dir():
            print(f"Error: {rel_dir} is not a folder under {root}", file=sys.stderr)
            return 2
        probs = check_archive(root, rel_dir)
        print(f"evidence_check archive {rel_dir}" + (" (LEGACY, exempt in lint)" if is_legacy_archive(rel_dir) else ""))
    elif a.lessons:
        probs = lessons_problems(root)
        print("evidence_check lessons.md (non-legacy entries)")
    elif a.kind and a.file:
        f = Path(a.file).resolve()
        if not f.is_file():
            print(f"Error: {f} not found", file=sys.stderr)
            return 2
        ctx = Ctx(root, f.parent, base_commit=a.base_commit, source_commit=a.source_commit)
        if a.kind == "plan":
            prep_path = Path(a.prep_file).resolve() if a.prep_file else None
            _, probs, claims = check_plan_cli(ctx, lib.read_text(f), f.name, prep_file=prep_path)
        else:
            _, probs, claims = CHECKS[a.kind](ctx, lib.read_text(f), f.name)
        print(f"evidence_check {a.kind} {f}: {claims} claim block(s)")
    else:
        ap.print_usage(sys.stderr)
        return 2
    for p in probs:
        print("  " + p)
    print(f"Problems: {len(probs)}")
    return 1 if probs else 0


if __name__ == "__main__":
    sys.exit(main())
