#!/usr/bin/env python3
"""
Opt-in Phase 3 v2 plan schema validator (read-only, pure ASCII, stdlib).

Activated only for plans declaring `- **Plan Format:** `plan-v2-schema`` in the
first 40 lines. Legacy plans and archived histories without that marker are never
touched by these checks.

Responsibilities:
  1. Strict 4-op Q5 parser and static validator:
       - `#### OP: REPLACE`       (FILE, LINES, REPLACEMENT; optional CURRENT)
       - `#### OP: INSERT_AFTER`  (FILE, ANCHOR, CONTENT; optional LINES check)
       - `#### OP: APPEND`        (FILE, CONTENT)
       - `#### OP: CREATE`        (FILE, CONTENT; refuses existing files)
     Plus duplicate `#include` hygiene, `Files Permitted` completeness, and
     `nscad/CMakeLists.txt` registration for newly created test `.cpp` files.
  2. `post_edit_q5_code(text)` returning only replacement/content blocks so
     overlay TEST_CASE matching ignores `CURRENT`/`ANCHOR` blocks.
  3. Four-list `plan-prep.json` / `plan-prep-frozen.json` coverage gate:
       - List 1: Callers -> Q1 (changed functions and caller files)
       - List 2: Existing tests -> Q3 or `## Existing Tests` (test files)
       - List 3: Policy constants -> summary count sentence ONLY
       - List 4: Verdict hits -> companion `verdicts-vN.json` (`plan-verdicts-v1`,
         no `snippet`, exact `VALID_VERDICT_TOKENS`, ACT target overlap)
     Plus `Undocumented contract: DOCUMENT|CHANGE` checks in Q2 for every
     `batch_required` item.
  4. Strict plan folder whitelist (`dryrun/` and `evidence/` set-membership,
     including `<name>-2`/`<name>-3` repeated tool output sets).
  5. `## Residue grep` re-verification against the plan text outside that section.
"""

from __future__ import annotations

import hashlib
import json
import re
from dataclasses import dataclass
from pathlib import Path
from typing import Any

import nscad_wiki_lib as lib

BT = lib.BT

PLAN_V2_FORMAT = "plan-v2-schema"
PLAN_FORMAT_RE = re.compile(
    r"^\s*-\s+\*\*Plan Format:\*\*\s+" + BT + re.escape(PLAN_V2_FORMAT) + BT + r"(?:\s|$)"
)
PLAN_V2_NAME_RE = re.compile(r"^plan-v([2-9]|[1-9]\d+)\.md$")

VALID_OP_KINDS = ("REPLACE", "INSERT_AFTER", "APPEND", "CREATE")
OP_HEAD_RE = re.compile(r"^####\s+OP:\s*([A-Za-z_]+)\s*$")
Q5_HEAD_RE = re.compile(r"^###\s+Q5[.\s]")
Q_HEAD_RE = re.compile(r"^###\s+(Q[1-5])[.\s]")
FENCE_OPEN_RE = re.compile(r"^\s*(" + BT + r"{3,})")
FIELD_LINE_RE = re.compile(r"^\s*-\s+\*\*([A-Za-z0-9_-]+):\*\*\s*(.*)$")
LINES_VAL_RE = re.compile(r"^" + BT + r"?(\d+)(?:-(\d+))?" + BT + r"?$")
PATH_VAL_RE = re.compile(r"^" + BT + r"?([^\s" + BT + r"]+)" + BT + r"?$")
PERMITTED_BULLET_RE = re.compile(
    r"^\s*(?:[-*]|\d+\.)\s+" + BT + r"(nscad/[^" + BT + r"\s]+)" + BT
)
INCLUDE_RE = re.compile(r"^\s*#\s*include\s+([<\"][^>\"]+[>\"])")

UNDOC_DECISION_RE = re.compile(
    r"Undocumented contract:\s*(?:" + BT + r"|\*\*)?(DOCUMENT|CHANGE)(?:" + BT + r"|\*\*)?\b"
)

EXACT_NSCAD_LINE_RE = re.compile(
    r"(?<![A-Za-z0-9_./-])(nscad/[A-Za-z0-9_./-]+\.(?:hpp|h|cpp|c|cc)):(\d+)(?!\s*-\s*\d)(?![0-9])"
)

VALID_VERDICT_TOKENS = (
    "INCLUDED",
    "FIXED_IN_BATCH",
    "NOT_SAME_PATTERN",
    "NOT THE SAME PATTERN",
    "DEFERRED",
    "ALREADY_AUDITED",
    "ALREADY_FIXED",
    "ALREADY_TRACKED",
    "TEST_ONLY",
    "TEST_FILE",
    "DECLARATION",
    "DEFINITION",
    "OUT_OF_SCOPE",
)
INCLUDE_VERDICT_TOKENS = ("INCLUDED", "FIXED_IN_BATCH")

ALLOWED_PREP_SCHEMAS = ("plan-prep-v1", "plan-prep-frozen-v1")
VERDICTS_SCHEMA = "plan-verdicts-v1"
REVIEW_FIXES_SCHEMA = "plan-review-fixes-v1"
PLAN_NUM_RE = re.compile(r"^plan-v([1-9][0-9]*)\.md$")
REVIEW_NUM_RE = re.compile(r"^plan-review-v([1-9][0-9]*)\.md$")
FIX_ID_RE = re.compile(r"^F[1-9][0-9]*$")
TEST_IDENT_RE = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")

REVIEW_FIXES_TOP_KEYS: frozenset[str] = frozenset({
    "schema",
    "review_file",
    "plan_file",
    "fixes",
})
REVIEW_FIX_KINDS: frozenset[str] = frozenset({
    "verdict",
    "q5_edit",
    "q4_test",
    "plan_text",
    "residue",
})
REVIEW_FIX_KEYS: frozenset[str] = frozenset({
    "id",
    "kind",
    "target",
    "required_action",
    "accepted_verdicts",
    "required_citations",
    "forbidden_strings",
    "residue_patterns",
    "required_test_names",
})
DISPUTE_KEYS: frozenset[str] = frozenset({"id", "evidence", "reason"})

# Frozen set of the 9 pre-existing historical plan-*-history folders that carry
# depth-2 relative .md links after the B1 migration (scripts/fix_plan_history_links.py).
# Never extend this set: all active plans and all future archived plan-*-history
# folders must have 0 relative .md links outside fenced/inline code.
LEGACY_RELATIVE_MD_LINK_HISTORY_DIRS: frozenset[str] = frozenset({
    "plan-ga-angle-clip-offset-1-history",
    "plan-ga-angle-clip-offset-2-history",
    "plan-ga-bulge-arc-1-history",
    "plan-ga-bulge-arc-2-history",
    "plan-ga-distance-intersect-1-history",
    "plan-ga-distance-intersect-2-history",
    "plan-ga-tessellate-curves-1-history",
    "plan-ga-tessellate-curves-2-history",
    "plan-ga-tessellate-curves-3-history",
})

_REL_MD_LINK_RE = re.compile(r"(?<!!)\[[^\]]+\]\(([^)\n]+)\)")
_MD_FENCE_RE = re.compile(r"^\s*(`{3,}|~{3,})")

ALLOWED_PLAN_TOP_FILES: frozenset[str] = frozenset({
    "plan-prep.json",
    "plan-prep.md",
    "plan-prep-frozen.json",
    "plan-prep-frozen.md",
    "plan-prep-q5-v1.json",
    "plan-prep-q5-v1.md",
    "plan-prep-q5-v2.json",
    "plan-prep-q5-v2.md",
    "plan-prep-q5-v3.json",
    "plan-prep-q5-v3.md",
    "plan-v1.md",
    "plan-v2.md",
    "plan-v3.md",
    "verdicts-v1.json",
    "verdicts-v2.json",
    "verdicts-v3.json",
    "plan-review-v1.md",
    "plan-review-v2.md",
    "plan-review-v3.md",
    "review-fixes-v1.json",
    "review-fixes-v2.json",
    "review-fixes-v3.json",
})
Q5_SCAN_SCHEMA = "plan-prep-q5-v1"
ALLOWED_PLAN_TOP_DIRS: frozenset[str] = frozenset({"evidence", "dryrun"})
DRYRUN_FILE_RE = re.compile(
    r"^plan-v[123]\.dryrun(?:\.txt|\.json|-cmds\.txt|-O0\.txt|-O2\.txt)$"
)
EVIDENCE_STEM_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._-]*$")

VERDICT_TOP_KEYS: frozenset[str] = frozenset({
    "schema",
    "plan_file",
    "prep_file",
    "entries",
    "disputes",
})
VERDICT_ENTRY_KEYS: frozenset[str] = frozenset({"file", "line", "verdict", "reason", "ref"})
PLACEHOLDER_REASONS: frozenset[str] = frozenset({
    "",
    "tbd",
    "todo",
    "n/a",
    "na",
    "-",
    "--",
    "...",
    "placeholder",
    "none",
    "tba",
})
TARGET_TOKEN_RE = re.compile(
    r"(?P<file>nscad/[A-Za-z0-9_./+-]+\.(?:hpp|h|cpp|c|cc)):(?P<lo>\d+)(?:-(?P<hi>\d+))?"
    r"|(?P<short>:(?P<slo>\d+)(?:-(?P<shi>\d+))?)"
)


@dataclass
class Q5Op:
    kind: str
    file: str
    lines: tuple[int, int] | None
    current: str | None
    replacement: str | None
    anchor: str | None
    content: str | None
    line_no: int
    section_h2: str


# ---------------------------------------------------------------------------
# Format marker & Files Permitted helpers
# ---------------------------------------------------------------------------

def is_plan_v2_schema(text: str) -> bool:
    """True when the plan declares `- **Plan Format:** `plan-v2-schema`` in the header."""
    for ln in text.splitlines()[:40]:
        if PLAN_FORMAT_RE.match(ln):
            return True
    return False


def is_revision_plan(label: str) -> bool:
    """True for plan-v2.md, plan-v3.md, etc."""
    return bool(PLAN_V2_NAME_RE.match(Path(label).name))


def _h2_section_lines(text: str, heading_prefix: str) -> list[str] | None:
    lines = text.splitlines()
    start: int | None = None
    low = heading_prefix.lower()
    for i, ln in enumerate(lines):
        if ln.startswith("## ") and ln[3:].strip().lower().startswith(low):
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


def permitted_files_from_plan(text: str) -> list[str] | None:
    """Parse `## Files Permitted to Edit...` bulleted `nscad/...` paths."""
    sec = _h2_section_lines(text, "Files Permitted to Edit")
    if sec is None:
        return None
    out: list[str] = []
    for ln in sec:
        m = PERMITTED_BULLET_RE.match(ln)
        if m:
            out.append(m.group(1).rstrip(".,;:"))
    return out


def under_permitted(path: str, permitted: list[str]) -> bool:
    for p in permitted:
        if p.endswith("/"):
            if path.startswith(p):
                return True
        elif path == p:
            return True
    return False


def _strip_cell(cell: str) -> str:
    return cell.strip().strip(BT + "*").strip()


def _is_sep_row(line: str) -> bool:
    return bool(re.fullmatch(r"\|[\s\-|:]+\|?", line.strip()))


def _iter_unfenced_lines(text: str) -> list[tuple[int, str]]:
    out: list[tuple[int, str]] = []
    fence_len = 0
    for lno, ln in enumerate(text.splitlines(), start=1):
        fm = FENCE_OPEN_RE.match(ln)
        if fm:
            flen = len(fm.group(1))
            if fence_len == 0:
                fence_len = flen
                continue
            if flen >= fence_len and ln.strip() == BT * flen:
                fence_len = 0
                continue
        if fence_len == 0:
            out.append((lno, ln))
    return out


def _q_sections_with_h2(text: str, q: str) -> list[tuple[str, int, str]]:
    """Return (parent_h2, heading_line, raw_body) for every `### <q>.` / `### <q> ` block."""
    lines = text.splitlines()
    out: list[tuple[str, int, str]] = []
    h2 = ""
    fence_len = 0
    i = 0
    while i < len(lines):
        ln = lines[i]
        fm = FENCE_OPEN_RE.match(ln)
        if fm:
            flen = len(fm.group(1))
            if fence_len == 0:
                fence_len = flen
            elif flen >= fence_len and ln.strip() == BT * flen:
                fence_len = 0
            i += 1
            continue
        if fence_len:
            i += 1
            continue
        if ln.startswith("## "):
            h2 = ln[3:].strip()
            i += 1
            continue
        qm = Q_HEAD_RE.match(ln)
        if qm and qm.group(1) == q:
            j = i + 1
            inner_fence = 0
            while j < len(lines):
                jln = lines[j]
                jfm = FENCE_OPEN_RE.match(jln)
                if jfm:
                    jlen = len(jfm.group(1))
                    if inner_fence == 0:
                        inner_fence = jlen
                    elif jlen >= inner_fence and jln.strip() == BT * jlen:
                        inner_fence = 0
                    j += 1
                    continue
                if inner_fence == 0 and (jln.startswith("## ") or jln.startswith("### ")):
                    break
                j += 1
            out.append((h2, i + 1, "\n".join(lines[i + 1:j])))
            i = j
            continue
        i += 1
    return out


def _unfenced_text(text: str) -> str:
    return "\n".join(ln for _, ln in _iter_unfenced_lines(text))


# ---------------------------------------------------------------------------
# Strict 4-op Q5 parser and validator
# ---------------------------------------------------------------------------

def _read_fence(lines: list[str], start_idx: int) -> tuple[str | None, int, bool]:
    """Read a fenced code block starting at `start_idx` (skipping blank lines).

    Returns (content_or_None, next_idx, closed_ok).
    """
    n = len(lines)
    i = start_idx
    while i < n and not lines[i].strip():
        i += 1
    if i >= n:
        return None, i, False
    fm = FENCE_OPEN_RE.match(lines[i])
    if not fm:
        return None, i, False
    fence_len = len(fm.group(1))
    i += 1
    buf: list[str] = []
    while i < n:
        ln = lines[i]
        if ln.strip().startswith(BT * fence_len) and ln.strip() == BT * len(ln.strip()):
            return "\n".join(buf), i + 1, True
        buf.append(ln)
        i += 1
    return None, n, False


def _parse_single_op(
    kind: str,
    op_lno: int,
    h2: str,
    lines: list[str],
    start_idx: int,
    end_idx: int,
    label: str,
) -> tuple[Q5Op | None, list[str]]:
    probs: list[str] = []
    if kind not in VALID_OP_KINDS:
        probs.append(
            f"{label}:{op_lno}: unknown Q5 OP kind {kind!r}; expected one of "
            + ", ".join(VALID_OP_KINDS)
        )
        return None, probs

    fields: dict[str, Any] = {}
    i = start_idx
    while i < end_idx:
        ln = lines[i]
        s = ln.strip()
        if not s:
            i += 1
            continue
        fm = FENCE_OPEN_RE.match(ln)
        if fm:
            probs.append(
                f"{label}:{i + 1}: stray fenced code block inside OP: {kind} "
                "(must follow a CURRENT, REPLACEMENT, ANCHOR or CONTENT field)"
            )
            flen = len(fm.group(1))
            i += 1
            while i < end_idx:
                if lines[i].strip().startswith(BT * flen) and lines[i].strip() == BT * len(lines[i].strip()):
                    i += 1
                    break
                i += 1
            continue
        fld = FIELD_LINE_RE.match(ln)
        if not fld:
            i += 1
            continue
        key = fld.group(1).upper()
        val = fld.group(2).strip()
        if key in ("FILE", "LINES"):
            if key in fields:
                probs.append(f"{label}:{i + 1}: duplicate {key} field in OP: {kind}")
            elif key == "FILE":
                pm = PATH_VAL_RE.match(val)
                if not pm:
                    probs.append(f"{label}:{i + 1}: malformed FILE field in OP: {kind}")
                else:
                    fields["FILE"] = pm.group(1)
            else:
                lm = LINES_VAL_RE.match(val)
                if not lm:
                    probs.append(f"{label}:{i + 1}: malformed LINES field in OP: {kind} (expected N or N-M)")
                else:
                    s_ln = int(lm.group(1))
                    e_ln = int(lm.group(2)) if lm.group(2) else s_ln
                    fields["LINES"] = (s_ln, e_ln)
            i += 1
            continue
        if key in ("CURRENT", "REPLACEMENT", "ANCHOR", "CONTENT"):
            if key in fields:
                probs.append(f"{label}:{i + 1}: duplicate {key} field in OP: {kind}")
            if val:
                probs.append(f"{label}:{i + 1}: {key} field must be followed by a fenced code block on the next line")
                i += 1
                continue
            code, next_i, ok = _read_fence(lines, i + 1)
            if not ok or code is None:
                probs.append(f"{label}:{i + 1}: {key} field in OP: {kind} is missing a closed fenced code block")
                i = min(next_i, end_idx)
                continue
            if next_i > end_idx:
                probs.append(f"{label}:{i + 1}: {key} fenced code block in OP: {kind} runs past section boundary")
                i = end_idx
                continue
            fields[key] = code
            i = next_i
            continue
        probs.append(f"{label}:{i + 1}: unknown field {key!r} inside OP: {kind}")
        i += 1

    if "FILE" not in fields:
        probs.append(f"{label}:{op_lno}: OP: {kind} is missing required FILE field")
        return None, probs
    op = Q5Op(
        kind=kind,
        file=str(fields["FILE"]),
        lines=fields.get("LINES"),
        current=fields.get("CURRENT"),
        replacement=fields.get("REPLACEMENT"),
        anchor=fields.get("ANCHOR"),
        content=fields.get("CONTENT"),
        line_no=op_lno,
        section_h2=h2,
    )
    return op, probs


def parse_q5_ops(text: str, label: str = "plan.md") -> tuple[list[Q5Op], list[str]]:
    """Parse every `#### OP: <KIND>` block under every `### Q5.` subsection."""
    lines = text.splitlines()
    ops: list[Q5Op] = []
    probs: list[str] = []
    h2 = ""
    fence_len = 0
    i = 0
    while i < len(lines):
        ln = lines[i]
        fm = FENCE_OPEN_RE.match(ln)
        if fm:
            flen = len(fm.group(1))
            if fence_len == 0:
                fence_len = flen
            elif flen >= fence_len and ln.strip() == BT * flen:
                fence_len = 0
            i += 1
            continue
        if fence_len:
            i += 1
            continue
        if ln.startswith("## "):
            h2 = ln[3:].strip()
            i += 1
            continue
        if Q5_HEAD_RE.match(ln):
            q5_lno = i + 1
            j = i + 1
            inner_fence = 0
            while j < len(lines):
                jln = lines[j]
                jfm = FENCE_OPEN_RE.match(jln)
                if jfm:
                    jlen = len(jfm.group(1))
                    if inner_fence == 0:
                        inner_fence = jlen
                    elif jlen >= inner_fence and jln.strip() == BT * jlen:
                        inner_fence = 0
                    j += 1
                    continue
                if inner_fence == 0 and (jln.startswith("## ") or jln.startswith("### ")):
                    break
                j += 1

            # Collect OP heading positions inside [i+1, j) (outside fences)
            op_starts: list[tuple[int, str]] = []
            k = i + 1
            kfence = 0
            while k < j:
                kln = lines[k]
                kfm = FENCE_OPEN_RE.match(kln)
                if kfm:
                    klen = len(kfm.group(1))
                    if kfence == 0:
                        kfence = klen
                    elif klen >= kfence and kln.strip() == BT * klen:
                        kfence = 0
                    k += 1
                    continue
                if kfence == 0:
                    om = OP_HEAD_RE.match(kln)
                    if om:
                        op_starts.append((k, om.group(1)))
                k += 1

            if not op_starts:
                has_noop = False
                for k in range(i + 1, j):
                    nm = FIELD_LINE_RE.match(lines[k])
                    if nm and nm.group(1).upper() == "NO-OP" and nm.group(2).strip():
                        has_noop = True
                        break
                if not has_noop:
                    probs.append(
                        f"{label}:{q5_lno}: ### Q5. section has no '#### OP:' block and no "
                        "'- **NO-OP:** <reason>' declaration"
                    )
                else:
                    # Reject stray fenced code blocks even under NO-OP
                    for k in range(i + 1, j):
                        if FENCE_OPEN_RE.match(lines[k]):
                            probs.append(
                                f"{label}:{k + 1}: stray fenced code block in ### Q5. NO-OP section"
                            )
                            break
                i = j
                continue

            # Reject any stray fenced code block before the first OP heading
            first_op_idx = op_starts[0][0]
            for k in range(i + 1, first_op_idx):
                if FENCE_OPEN_RE.match(lines[k]):
                    probs.append(
                        f"{label}:{k + 1}: stray fenced code block in ### Q5. outside any '#### OP:' block"
                    )
                    break

            for idx, (op_idx, op_kind) in enumerate(op_starts):
                op_end = op_starts[idx + 1][0] if idx + 1 < len(op_starts) else j
                op, oprobs = _parse_single_op(op_kind, op_idx + 1, h2, lines, op_idx + 1, op_end, label)
                probs.extend(oprobs)
                if op is not None:
                    ops.append(op)
            i = j
            continue
        i += 1
    return ops, probs


def post_edit_q5_code(text: str) -> str:
    """Return ONLY post-edit code (`REPLACEMENT` and `CONTENT`) from Q5 OP blocks."""
    ops, _ = parse_q5_ops(text)
    chunks: list[str] = []
    for op in ops:
        if op.kind == "REPLACE" and op.replacement is not None:
            chunks.append(op.replacement)
        elif op.kind in ("INSERT_AFTER", "APPEND", "CREATE") and op.content is not None:
            chunks.append(op.content)
    return "\n".join(chunks)


def q5_non_test_ops(text: str, label: str = "plan.md") -> list[Q5Op]:
    """Return all Q5 OP blocks targeting non-test files (outside `nscad/tests/`), in plan order."""
    ops, _ = parse_q5_ops(text, label)
    return [op for op in ops if not op.file.startswith("nscad/tests/")]


def q5_production_sha256(text: str, label: str = "plan.md") -> str:
    """Canonical SHA256 of non-test Q5 ops (empty string when plan has no non-test Q5 ops).

    Adding or editing EV:MEASURED prose or nscad/tests/ ops does not change this hash;
    any edit to a non-test Q5 op (src/, include/, CMakeLists.txt, cmake/) changes it.
    """
    prod_ops = q5_non_test_ops(text, label)
    if not prod_ops:
        return ""
    payload = [
        {
            "kind": op.kind,
            "file": op.file,
            "lines": list(op.lines) if op.lines is not None else None,
            "anchor": op.anchor,
            "replacement": op.replacement,
            "content": op.content,
        }
        for op in prod_ops
    ]
    raw = json.dumps(payload, sort_keys=True, separators=(",", ":"), ensure_ascii=True).encode("utf-8")
    return hashlib.sha256(raw).hexdigest()


def q5_scan_file_for_plan(plan_dir: Path, label: str) -> Path:
    return plan_dir / f"plan-prep-q5-v{plan_version_number(label)}.json"


def _extract_includes(text: str) -> list[str]:
    out: list[str] = []
    for ln in text.splitlines():
        m = INCLUDE_RE.match(ln)
        if m:
            out.append(m.group(1))
    return out


def _anchor_match_spans(base_lines: list[str], anchor_lines: list[str]) -> list[tuple[int, int]]:
    """Return 1-based inclusive (start, end) spans where anchor_lines matches base_lines."""
    m = len(anchor_lines)
    if m == 0 or m > len(base_lines):
        return []
    spans: list[tuple[int, int]] = []
    for i in range(0, len(base_lines) - m + 1):
        if base_lines[i:i + m] == anchor_lines:
            spans.append((i + 1, i + m))
    return spans


_TEST_CASE_DEF_RE = re.compile(r"\bTEST_CASE\(\s*([A-Za-z_][A-Za-z0-9_]*)\s*\)")
_REWRITE_TEST_DECL_RE = re.compile(r"REWRITE-TEST:\s*" + BT + r"?([A-Za-z_][A-Za-z0-9_]*)")


def test_case_spans(text: str) -> list[tuple[str, int, int]]:
    """Return (name, start_line_1based, end_line_1based) for every TEST_CASE(...) block."""
    out: list[tuple[str, int, int]] = []
    n = len(text)
    for m in _TEST_CASE_DEF_RE.finditer(text):
        i = text.find("{", m.end())
        if i < 0:
            continue
        # Ensure nothing except whitespace/comments lies between ')' and '{'
        between = text[m.end():i].strip()
        if between and not between.startswith("//") and not between.startswith("/*"):
            continue
        depth = 0
        k = i
        end_pos = -1
        while k < n:
            c = text[k]
            if c in "\"'":
                q = c
                k += 1
                while k < n and text[k] != q:
                    k += 2 if text[k] == "\\" else 1
            elif text.startswith("//", k):
                nl = text.find("\n", k)
                if nl < 0:
                    break
                k = nl
            elif text.startswith("/*", k):
                end_c = text.find("*/", k + 2)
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
        if end_pos >= 0:
            start_lno = text.count("\n", 0, m.start()) + 1
            end_lno = text.count("\n", 0, end_pos) + 1
            out.append((m.group(1), start_lno, end_lno))
    return out


def enclosing_test_cases(base_lines: list[str], start_line: int, end_line: int) -> list[str]:
    """Return every TEST_CASE name whose [start, end] line span overlaps [start_line, end_line]."""
    names: list[str] = []
    for name, s, e in test_case_spans("\n".join(base_lines)):
        if not (e < start_line or s > end_line):
            if name not in names:
                names.append(name)
    return names


def _split_op_lines(code: str | None) -> list[str]:
    if not code:
        return []
    return code.splitlines()


def apply_q5_test_files(ctx: Any, text: str, label: str = "plan.md") -> dict[str, str]:
    """Reconstruct post-Q5 text in memory for every touched nscad/tests/ file."""
    ops, _ = parse_q5_ops(text, label)
    by_file: dict[str, list[Q5Op]] = {}
    for op in ops:
        if op.file.startswith("nscad/tests/"):
            by_file.setdefault(op.file, []).append(op)

    reconstructed: dict[str, str] = {}
    for rel_file, fops in sorted(by_file.items()):
        if len(fops) == 1 and fops[0].kind == "CREATE":
            content = fops[0].content or ""
            reconstructed[rel_file] = (content + "\n") if content else ""
            continue
        if any(o.kind == "CREATE" for o in fops):
            continue
        sub = rel_file[len("nscad/"):]
        base_lines = ctx.source_lines(sub)
        if base_lines is None:
            continue
        edits: list[tuple[int, int, list[str]]] = []
        appends: list[Q5Op] = []
        ok = True
        for op in fops:
            if op.kind == "REPLACE":
                if op.lines is None or op.replacement is None:
                    ok = False
                    break
                s, e = op.lines
                if s < 1 or e < s or e > len(base_lines):
                    ok = False
                    break
                if op.current is not None and op.current != "":
                    if base_lines[s - 1:e] != op.current.splitlines():
                        ok = False
                        break
                edits.append((s - 1, e, _split_op_lines(op.replacement)))
            elif op.kind == "INSERT_AFTER":
                if not op.anchor or op.content is None:
                    ok = False
                    break
                spans = _anchor_match_spans(base_lines, op.anchor.splitlines())
                if len(spans) != 1:
                    ok = False
                    break
                _, e = spans[0]
                edits.append((e, e, _split_op_lines(op.content)))
            elif op.kind == "APPEND":
                appends.append(op)
        if not ok:
            continue
        edits.sort(key=lambda item: (item[0], item[1]))
        # Check non-overlap
        overlap = False
        for i in range(1, len(edits)):
            if edits[i][0] < edits[i - 1][1]:
                overlap = True
                break
        if overlap:
            continue
        out_lines: list[str] = []
        cursor = 0
        for s0, e0, new_lines in edits:
            out_lines.extend(base_lines[cursor:s0])
            out_lines.extend(new_lines)
            cursor = e0
        out_lines.extend(base_lines[cursor:])
        for app in appends:
            out_lines.extend(_split_op_lines(app.content))
        reconstructed[rel_file] = ("\n".join(out_lines) + "\n") if out_lines else ""
    return reconstructed


def validate_q5_ops(
    ctx: Any,
    text: str,
    label: str,
    permitted: list[str] | None = None,
) -> tuple[list[Q5Op], list[str]]:
    """Validate all Q5 4-op edit blocks against base source, includes, and Files Permitted."""
    ops, probs = parse_q5_ops(text, label)
    if permitted is None:
        permitted = permitted_files_from_plan(text)

    if permitted and not ops:
        probs.append(f"{label}: Files Permitted lists {len(permitted)} path(s) but Q5 has no OP blocks")

    used_files: set[str] = set()
    cmake_added_text: list[str] = []
    created_test_cpps: list[Q5Op] = []
    edited_existing_tests: list[tuple[int, str, str, str]] = []

    for op in ops:
        where = f"{label}:{op.line_no} (OP: {op.kind} {op.file})"
        if not op.file.startswith("nscad/") or ".." in op.file.split("/"):
            probs.append(f"{where}: FILE must start with nscad/ and contain no '..'")
            continue
        used_files.add(op.file)
        if permitted is not None and not under_permitted(op.file, permitted):
            probs.append(f"{where}: FILE is not listed in Files Permitted to Edit")

        sub = op.file[len("nscad/"):]
        base_lines = ctx.source_lines(sub)

        if op.kind == "REPLACE":
            if op.anchor is not None:
                probs.append(f"{where}: ANCHOR is forbidden in OP: REPLACE")
            if op.content is not None:
                probs.append(f"{where}: CONTENT is forbidden in OP: REPLACE")
            if op.lines is None:
                probs.append(f"{where}: missing required LINES field")
            if op.current is not None and op.current == "":
                probs.append(
                    f"{where}: CURRENT field is empty; omit CURRENT or provide exact base lines"
                )
            if op.replacement is None:
                probs.append(f"{where}: missing required REPLACEMENT field")
            lines_ok = False
            if base_lines is None:
                probs.append(f"{where}: target file not found")
            elif op.lines is not None:
                start, end = op.lines
                if start < 1 or end < start or end > len(base_lines):
                    probs.append(
                        f"{where}: LINES {start}-{end} out of range (file has {len(base_lines)} lines)"
                    )
                else:
                    lines_ok = True
                    if op.current is not None and op.current != "":
                        actual = base_lines[start - 1:end]
                        expected = op.current.splitlines()
                        if actual != expected:
                            probs.append(
                                f"{where}: CURRENT snippet does not match base lines {start}-{end} "
                                f"(base {len(actual)} line(s) vs CURRENT {len(expected)} line(s))"
                            )
            if base_lines is not None and op.replacement is not None:
                existing = set(_extract_includes("\n".join(base_lines)))
                if lines_ok and op.lines is not None:
                    start, end = op.lines
                    replaced_slice = (
                        op.current
                        if op.current is not None
                        else "\n".join(base_lines[start - 1:end])
                    )
                else:
                    replaced_slice = op.current or ""
                removed = set(_extract_includes(replaced_slice))
                kept = existing - removed
                for inc in _extract_includes(op.replacement):
                    if inc in kept:
                        probs.append(f"{where}: duplicate #include {inc} already exists in {op.file}")
            if op.file == "nscad/CMakeLists.txt" and op.replacement is not None:
                cmake_added_text.append(op.replacement)
            if op.file.startswith("nscad/tests/") and base_lines is not None and lines_ok and op.lines is not None:
                for tc_name in enclosing_test_cases(base_lines, op.lines[0], op.lines[1]):
                    edited_existing_tests.append((op.line_no, op.kind, op.file, tc_name))

        elif op.kind == "INSERT_AFTER":
            if op.current is not None:
                probs.append(f"{where}: CURRENT is forbidden in OP: INSERT_AFTER")
            if op.replacement is not None:
                probs.append(f"{where}: REPLACEMENT is forbidden in OP: INSERT_AFTER")
            if op.anchor is None or op.anchor == "":
                probs.append(f"{where}: missing required non-empty ANCHOR field")
            if op.content is None or op.content == "":
                probs.append(f"{where}: missing required non-empty CONTENT field")
            if base_lines is None:
                probs.append(f"{where}: target file not found")
            elif op.anchor is not None and op.anchor != "":
                anchor_lines = op.anchor.splitlines()
                spans = _anchor_match_spans(base_lines, anchor_lines)
                if not spans:
                    probs.append(f"{where}: ANCHOR snippet not found in {op.file}")
                elif len(spans) > 1:
                    probs.append(
                        f"{where}: ANCHOR snippet is ambiguous ({len(spans)} matches in {op.file})"
                    )
                elif op.lines is not None and op.lines != spans[0]:
                    probs.append(
                        f"{where}: LINES {op.lines[0]}-{op.lines[1]} does not match unique ANCHOR "
                        f"at {spans[0][0]}-{spans[0][1]}"
                    )
            if base_lines is not None and op.content is not None:
                existing = set(_extract_includes("\n".join(base_lines)))
                for inc in _extract_includes(op.content):
                    if inc in existing:
                        probs.append(f"{where}: duplicate #include {inc} already exists in {op.file}")
            if op.file == "nscad/CMakeLists.txt" and op.content is not None:
                cmake_added_text.append(op.content)
            if op.file.startswith("nscad/tests/") and base_lines is not None and op.anchor:
                spans_t = _anchor_match_spans(base_lines, op.anchor.splitlines())
                if len(spans_t) == 1:
                    for tc_name in enclosing_test_cases(base_lines, spans_t[0][0], spans_t[0][1]):
                        edited_existing_tests.append((op.line_no, op.kind, op.file, tc_name))

        elif op.kind == "APPEND":
            if op.current is not None:
                probs.append(f"{where}: CURRENT is forbidden in OP: APPEND")
            if op.replacement is not None:
                probs.append(f"{where}: REPLACEMENT is forbidden in OP: APPEND")
            if op.anchor is not None:
                probs.append(f"{where}: ANCHOR is forbidden in OP: APPEND")
            if op.lines is not None:
                probs.append(f"{where}: LINES is forbidden in OP: APPEND")
            if op.content is None or op.content == "":
                probs.append(f"{where}: missing required non-empty CONTENT field")
            if base_lines is None:
                probs.append(f"{where}: target file not found")
            elif op.content is not None:
                existing = set(_extract_includes("\n".join(base_lines)))
                for inc in _extract_includes(op.content):
                    if inc in existing:
                        probs.append(f"{where}: duplicate #include {inc} already exists in {op.file}")
            if op.file == "nscad/CMakeLists.txt" and op.content is not None:
                cmake_added_text.append(op.content)
            if op.file.startswith("nscad/tests/") and base_lines is not None and op.anchor:
                spans_t = _anchor_match_spans(base_lines, op.anchor.splitlines())
                if len(spans_t) == 1:
                    for tc_name in enclosing_test_cases(base_lines, spans_t[0][0], spans_t[0][1]):
                        edited_existing_tests.append((op.line_no, op.kind, op.file, tc_name))

        elif op.kind == "CREATE":
            if op.current is not None:
                probs.append(f"{where}: CURRENT is forbidden in OP: CREATE")
            if op.replacement is not None:
                probs.append(f"{where}: REPLACEMENT is forbidden in OP: CREATE")
            if op.anchor is not None:
                probs.append(f"{where}: ANCHOR is forbidden in OP: CREATE")
            if op.lines is not None:
                probs.append(f"{where}: LINES is forbidden in OP: CREATE")
            if op.content is None or op.content == "":
                probs.append(f"{where}: missing required non-empty CONTENT field")
            if base_lines is not None:
                probs.append(f"{where}: CREATE target already exists (refusing to overwrite)")
            if op.file.startswith("nscad/tests/") and op.file.endswith(".cpp"):
                created_test_cpps.append(op)

    # Every concrete file in Files Permitted must be touched by at least one OP
    if permitted is not None:
        for p in permitted:
            if p.endswith("/"):
                continue
            if p not in used_files:
                probs.append(f"{label}: Files Permitted entry {p} has no Q5 OP block")

    # Every newly CREATEd nscad/tests/*.cpp must be registered in nscad/CMakeLists.txt
    cmake_blob = "\n".join(cmake_added_text)
    for op in created_test_cpps:
        rel_test = op.file[len("nscad/"):]
        if rel_test not in cmake_blob:
            probs.append(
                f"{label}:{op.line_no}: CREATE {op.file} has no nscad/CMakeLists.txt OP "
                f"referencing {rel_test}"
            )

    # Every Q5 edit touching an existing TEST_CASE(...) in nscad/tests/ requires REWRITE-TEST: <name>
    if edited_existing_tests:
        declared_rewrites = set(_REWRITE_TEST_DECL_RE.findall(text))
        seen_missing: set[tuple[str, str]] = set()
        for op_lno, op_kind, op_file, tc_name in edited_existing_tests:
            if tc_name not in declared_rewrites and (op_file, tc_name) not in seen_missing:
                seen_missing.add((op_file, tc_name))
                probs.append(
                    f"{label}:{op_lno}: Q5 {op_kind} edits existing TEST_CASE({tc_name}) "
                    f"in {op_file} without 'REWRITE-TEST: {tc_name}'"
                )

    return ops, probs


# ---------------------------------------------------------------------------
# plan-prep.json / plan-prep-frozen.json coverage gate
# ---------------------------------------------------------------------------

def load_prep_json(
    ctx: Any,
    label: str,
    prep_file: Path | None = None,
) -> tuple[dict[str, Any] | None, Path | None, list[str]]:
    """Load plan-prep-frozen.json (required for plan-v2+) or plan-prep.json (plan-v1)."""
    if prep_file is not None:
        path = Path(prep_file)
    elif is_revision_plan(label):
        path = ctx.report_dir / "plan-prep-frozen.json"
    else:
        path = ctx.report_dir / "plan-prep.json"
    if not path.is_file():
        return None, path, [f"{label}: required prep file {path.name} not found in {path.parent}"]
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, ValueError) as exc:
        return None, path, [f"{label}: failed to read {path.name}: {exc}"]
    if not isinstance(data, dict):
        return None, path, [f"{label}: {path.name} is not a JSON object"]
    got_schema = data.get("schema")
    if prep_file is not None:
        if got_schema not in ALLOWED_PREP_SCHEMAS:
            return None, path, [
                f"{label}: {path.name} schema {got_schema!r} not in {ALLOWED_PREP_SCHEMAS}"
            ]
    elif is_revision_plan(label):
        if got_schema != "plan-prep-frozen-v1":
            return None, path, [
                f"{label}: {path.name} schema must be 'plan-prep-frozen-v1', got {got_schema!r}"
            ]
    elif got_schema != "plan-prep-v1":
        return None, path, [
            f"{label}: {path.name} schema must be 'plan-prep-v1', got {got_schema!r}"
        ]
    return data, path, []


def _parse_verdict_table_rows(text: str) -> list[tuple[int, str, str, str]]:
    """Return (line_no, raw_row, verdict_cell, included_cell) for every table with a verdict column."""
    rows: list[tuple[int, str, str, str]] = []
    header: list[str] | None = None
    sep_seen = False
    for lno, ln in _iter_unfenced_lines(text):
        s = ln.strip()
        if not s.startswith("|"):
            header = None
            sep_seen = False
            continue
        if header is None:
            header = [_strip_cell(c).lower() for c in lib.split_cells(s)]
            sep_seen = False
            continue
        if not sep_seen and _is_sep_row(s):
            sep_seen = True
            continue
        v_idx = next(
            (
                i for i, h in enumerate(header)
                if h.startswith(("verdict", "disposition", "decision"))
            ),
            None,
        )
        inc_idx = next((i for i, h in enumerate(header) if h.startswith("included")), None)
        if v_idx is None and inc_idx is None:
            continue
        cells = lib.split_cells(s)
        v_cell = _strip_cell(cells[v_idx]) if v_idx is not None and v_idx < len(cells) else ""
        i_cell = _strip_cell(cells[inc_idx]) if inc_idx is not None and inc_idx < len(cells) else ""
        rows.append((lno, s, v_cell, i_cell))
    return rows


def _match_verdict_token(text_up: str) -> str | None:
    norm = re.sub(r"\s+", " ", text_up).strip()
    for tok in VALID_VERDICT_TOKENS:
        if tok in INCLUDE_VERDICT_TOKENS:
            pat = rf"(?<![A-Z0-9_])(?<!NOT )(?<!NOT_){re.escape(tok)}(?![A-Z0-9_])"
        else:
            pat = rf"(?<![A-Z0-9_]){re.escape(tok)}(?![A-Z0-9_])"
        if re.search(pat, norm):
            return tok
    return None


def _classify_verdict_cell(v_cell: str, i_cell: str) -> str | None:
    """Return canonical uppercase verdict token or None if invalid/missing/TBD."""
    combined = f"{v_cell} {i_cell}".upper()
    if re.search(r"\b(TBD|TODO)\b", combined):
        return None
    v_up = v_cell.upper()
    if v_up:
        tok = _match_verdict_token(v_up)
        if tok is not None:
            return tok
    i_up = i_cell.upper().strip()
    if re.match(r"^YES\b", i_up):
        return "INCLUDED"
    if re.match(r"^NO\b", i_up):
        return _match_verdict_token(i_up)
    return None


def _text_blocks_for_constants(text: str) -> list[tuple[int, str]]:
    """Paragraph/bullet/row chunks from unfenced text for constant summary checks."""
    out: list[tuple[int, str]] = []
    cur_lno = 0
    buf: list[str] = []

    def flush() -> None:
        nonlocal cur_lno, buf
        if buf:
            out.append((cur_lno, " ".join(buf)))
            buf = []

    for lno, ln in _iter_unfenced_lines(text):
        s = ln.strip()
        if not s or s.startswith("#"):
            flush()
            continue
        if s.startswith("|"):
            flush()
            out.append((lno, s))
            continue
        if re.match(r"^\s*(?:[-*+]|\d+\.)\s+", ln):
            flush()
            cur_lno = lno
            buf = [s]
            continue
        if not buf:
            cur_lno = lno
        buf.append(s)
    flush()
    return out


def _check_policy_constant_refs(
    text: str,
    name: str,
    want: int,
    label: str,
) -> list[str]:
    probs: list[str] = []
    name_re = re.compile(rf"(?<![A-Za-z0-9_]){re.escape(name)}(?![A-Za-z0-9_])")
    want_re = re.compile(rf"(?<![0-9]){want}(?![0-9])")
    has_summary = False
    for _, chunk in _text_blocks_for_constants(text):
        if name_re.search(chunk) and want_re.search(chunk):
            has_summary = True
            break
    if not has_summary:
        probs.append(
            f"{label}: policy constant {name} summary count {want} not stated in plan"
        )

    # Catch wrong `<num> ref(s)` claims near the constant name (e.g. 159 refs vs 158)
    refs_re = re.compile(r"\b(\d+)\s+refs?\b", re.I)
    for lno, ln in _iter_unfenced_lines(text):
        for nm in name_re.finditer(ln):
            lo = max(0, nm.start() - 60)
            hi = min(len(ln), nm.end() + 60)
            window = ln[lo:hi]
            for rm in refs_re.finditer(window):
                # Skip test-grep phrasing like "161 test refs" when checking tolerance_refs_count
                after_start = lo + rm.start()
                seg = ln[max(0, after_start - 10):min(len(ln), lo + rm.end() + 10)].lower()
                if "test" in seg:
                    continue
                claimed = int(rm.group(1))
                if claimed != want:
                    probs.append(
                        f"{label}:{lno}: policy constant {name} claims {claimed} ref(s), "
                        f"expected {want}"
                    )
    return probs


def verdicts_file_for_plan(plan_dir: Path, label: str) -> Path:
    """Map plan-vN.md -> plan_dir/verdicts-vN.json (fallback verdicts-v1.json)."""
    m = PLAN_NUM_RE.match(Path(label).name)
    num = int(m.group(1)) if m else 1
    return plan_dir / f"verdicts-v{num}.json"


def _parse_target_spans(target_text: str) -> list[tuple[str, int, int]]:
    """Parse full `nscad/...:lo[-hi]` and shorthand `:lo[-hi]` spans from a Target cell."""
    spans: list[tuple[str, int, int]] = []
    last_file: str | None = None
    last_end = 0
    for m in TARGET_TOKEN_RE.finditer(target_text):
        f = m.group("file")
        if f:
            lo = int(m.group("lo"))
            hi = int(m.group("hi")) if m.group("hi") else lo
            if hi < lo:
                lo, hi = hi, lo
            spans.append((f, lo, hi))
            last_file = f
            last_end = m.end()
        elif last_file is not None:
            between = target_text[last_end:m.start()]
            if re.fullmatch(r"[\s,;`*and]+", between):
                lo = int(m.group("slo"))
                hi = int(m.group("shi")) if m.group("shi") else lo
                if hi < lo:
                    lo, hi = hi, lo
                spans.append((last_file, lo, hi))
                last_end = m.end()
    return spans


def _load_backlog_map(root: Path) -> dict[str, tuple[str, list[tuple[str, int, int]]]]:
    """Return {act_id: (status, target_spans)} from actions/backlog.md (empty if absent)."""
    bpath = root / "actions" / "backlog.md"
    if not bpath.is_file():
        return {}
    backlog = lib.Backlog(lib.read_text(bpath))
    return {it.act_id: (it.status, _parse_target_spans(it.target)) for it in backlog.items()}


def _load_backlog_items(root: Path) -> dict[str, Any]:
    """Return {act_id: BacklogItem} from actions/backlog.md (empty if absent)."""
    bpath = root / "actions" / "backlog.md"
    if not bpath.is_file():
        return {}
    backlog = lib.Backlog(lib.read_text(bpath))
    return {it.act_id: it for it in backlog.items()}


def _funcs_at_commit(
    root: Path,
    sha: str,
    rel_file: str,
    cache: dict[tuple[str, str], list[dict[str, Any]]],
) -> list[dict[str, Any]]:
    key = (sha, rel_file)
    if key not in cache:
        src = lib._git_show_file(root, sha, rel_file)
        cache[key] = lib.parse_cpp_functions(src, include_decls=False) if src is not None else []
    return cache[key]


def _target_overlaps_entry(
    ctx: Any,
    item: Any,
    spans: list[tuple[str, int, int]],
    ef: str,
    el: int,
    fn_cache: dict[tuple[str, str], list[dict[str, Any]]],
) -> bool:
    """True when backlog target spans overlap ef:el directly or via same function across refreshed commits."""
    if any(sf == ef and lo <= el <= hi for sf, lo, hi in spans):
        return True
    if item is None:
        return False
    plan_sha = str(getattr(ctx, "source_commit", None) or getattr(ctx, "base_commit", None) or "").strip()
    if not plan_sha:
        return False
    row_sha = str(lib.resolve_row_commit(item, ctx.root) or "").strip()
    if not row_sha or row_sha.startswith(plan_sha) or plan_sha.startswith(row_sha):
        return False
    same_file_spans = [(lo, hi) for sf, lo, hi in spans if sf == ef]
    if not same_file_spans:
        return False
    plan_funcs = _funcs_at_commit(ctx.root, plan_sha, ef, fn_cache)
    row_funcs = _funcs_at_commit(ctx.root, row_sha, ef, fn_cache)
    if not plan_funcs or not row_funcs:
        return False
    plan_keys = {
        (str(f.get("owner_qual", "")), str(f.get("short_name", "")))
        for f in plan_funcs
        if int(f["start_line"]) <= el <= int(f["end_line"])
    }
    row_keys = {
        (str(f.get("owner_qual", "")), str(f.get("short_name", "")))
        for lo, hi in same_file_spans
        for f in row_funcs
        if int(f["start_line"]) <= hi and lo <= int(f["end_line"])
    }
    return bool(plan_keys and row_keys and (plan_keys & row_keys))


def _proposed_acts_declared_in_plan(text: str) -> set[str]:
    """Collect PROPOSED:ACT- ids declared in Included? = No rows or ## Proposed Backlog Additions."""
    declared: set[str] = set()
    h2 = ""
    header: list[str] | None = None
    for _, ln in _iter_unfenced_lines(text):
        if ln.startswith("## "):
            h2 = ln[3:].strip()
        s = ln.strip()
        if not s.startswith("|"):
            header = None
        elif header is None:
            header = [_strip_cell(c) for c in lib.split_cells(s)]
            continue
        ids = [m.group(0) for m in lib.PROPOSED_ACT_RE.finditer(ln)]
        if not ids:
            continue
        if h2.lower().startswith("proposed backlog additions"):
            declared.update(ids)
            continue
        if header is not None and s.startswith("|"):
            inc = next((k for k, c in enumerate(header) if c.startswith("Included")), None)
            cells = lib.split_cells(s)
            if inc is not None and inc < len(cells) and _strip_cell(cells[inc]).lower().startswith("no"):
                declared.update(ids)
    return declared


def _norm_verdict_token(raw: str) -> str:
    return re.sub(r"\s+", " ", raw.strip()).upper()


def _is_placeholder_reason(reason: str) -> bool:
    low = reason.strip().lower()
    if low in PLACEHOLDER_REASONS:
        return True
    if re.search(r"\b(?:tbd|todo)\b", low):
        return True
    return False


def validate_plan_dir_whitelist(plan_dir: Path, label: str = "plan dir") -> list[str]:
    """Enforce strict folder whitelist on top-level, dryrun/, and evidence/ set membership."""
    probs: list[str] = []
    if not plan_dir.is_dir():
        return probs

    for p in sorted(plan_dir.iterdir(), key=lambda x: x.name):
        if p.is_symlink():
            probs.append(f"{label}: unauthorized symlink in plan folder: {p.name}")
        elif p.is_dir():
            if p.name not in ALLOWED_PLAN_TOP_DIRS:
                probs.append(f"{label}: unauthorized directory in plan folder: {p.name}/")
        elif p.is_file():
            if p.name not in ALLOWED_PLAN_TOP_FILES:
                probs.append(f"{label}: unauthorized file in plan folder: {p.name}")
        else:
            probs.append(f"{label}: unauthorized non-regular entry in plan folder: {p.name}")

    dryrun_dir = plan_dir / "dryrun"
    if dryrun_dir.is_dir() and not dryrun_dir.is_symlink():
        for p in sorted(dryrun_dir.iterdir(), key=lambda x: x.name):
            if p.is_symlink():
                probs.append(f"{label}: unauthorized symlink in dryrun/: {p.name}")
            elif p.is_dir():
                probs.append(f"{label}: unauthorized subdirectory in dryrun/: {p.name}/")
            elif not p.is_file():
                probs.append(f"{label}: unauthorized non-regular entry in dryrun/: {p.name}")
            elif not DRYRUN_FILE_RE.fullmatch(p.name):
                probs.append(f"{label}: unauthorized file in dryrun/: {p.name}")

    ev_dir = plan_dir / "evidence"
    if ev_dir.is_dir() and not ev_dir.is_symlink():
        allowed_ev_files: set[str] = set()
        allowed_src_files: set[str] = set()
        allowed_src_dirs: set[str] = set()

        for p in sorted(ev_dir.iterdir(), key=lambda x: x.name):
            if p.is_symlink() or not p.is_file():
                continue
            if p.name.endswith(".commands.txt"):
                stem = p.name[:-len(".commands.txt")]
                if not EVIDENCE_STEM_RE.fullmatch(stem):
                    continue
                if (ev_dir / f"{stem}-O0.txt").is_file() or (ev_dir / f"{stem}-O2.txt").is_file():
                    allowed_ev_files.update({
                        f"{stem}.commands.txt",
                        f"{stem}-O0.txt",
                        f"{stem}-O2.txt",
                        f"{stem}.compare.txt",
                    })
                    allowed_src_files.add(f"{stem}.cpp")
                elif (ev_dir / f"{stem}.result.txt").is_file():
                    allowed_ev_files.update({
                        f"{stem}.commands.txt",
                        f"{stem}.result.txt",
                        f"{stem}.base-O0.txt",
                        f"{stem}.base-O2.txt",
                        f"{stem}.fixed-O0.txt",
                        f"{stem}.fixed-O2.txt",
                    })
                    allowed_src_dirs.add(stem)
            elif p.name.endswith(".ref.txt"):
                stem = p.name[:-len(".ref.txt")]
                if not EVIDENCE_STEM_RE.fullmatch(stem):
                    continue
                allowed_ev_files.add(f"{stem}.ref.txt")
                allowed_src_files.add(f"{stem}.ref.json")

        for p in sorted(ev_dir.iterdir(), key=lambda x: x.name):
            if p.is_symlink():
                probs.append(f"{label}: unauthorized symlink in evidence/: {p.name}")
            elif p.is_dir():
                if p.name != "src":
                    probs.append(f"{label}: unauthorized subdirectory in evidence/: {p.name}/")
            elif p.is_file():
                if p.name not in allowed_ev_files:
                    probs.append(f"{label}: orphan or unauthorized file in evidence/: {p.name}")
            else:
                probs.append(f"{label}: unauthorized non-regular entry in evidence/: {p.name}")

        src_dir = ev_dir / "src"
        if src_dir.is_dir() and not src_dir.is_symlink():
            for p in sorted(src_dir.iterdir(), key=lambda x: x.name):
                if p.is_symlink():
                    probs.append(f"{label}: unauthorized symlink in evidence/src/: {p.name}")
                elif p.is_file():
                    if p.name not in allowed_src_files:
                        probs.append(f"{label}: orphan or unauthorized file in evidence/src/: {p.name}")
                elif p.is_dir():
                    if p.name not in allowed_src_dirs:
                        probs.append(f"{label}: orphan or unauthorized directory in evidence/src/: {p.name}/")
                        continue
                    for sub in sorted(p.rglob("*"), key=lambda x: x.as_posix()):
                        rel_sub = sub.relative_to(p).as_posix()
                        if sub.is_symlink():
                            probs.append(
                                f"{label}: unauthorized symlink in evidence/src/{p.name}/: {rel_sub}"
                            )
                        elif sub.is_file():
                            if not rel_sub.startswith("nscad/tests/"):
                                probs.append(
                                    f"{label}: red-test overlay outside nscad/tests/ in "
                                    f"evidence/src/{p.name}/: {rel_sub}"
                                )
                        elif not sub.is_dir():
                            probs.append(
                                f"{label}: unauthorized non-regular entry in "
                                f"evidence/src/{p.name}/: {rel_sub}"
                            )
                else:
                    probs.append(f"{label}: unauthorized non-regular entry in evidence/src/: {p.name}")

    return probs


def validate_verdicts_json(
    ctx: Any,
    plan_text: str,
    label: str,
    prep: dict[str, Any],
    prep_path: Path,
    permitted: list[str] | None = None,
    verdicts_file: Path | None = None,
) -> tuple[int, list[str]]:
    """Validate companion verdicts-vN.json against prep verdict_hits, base lines, and backlog."""
    vpath = Path(verdicts_file) if verdicts_file is not None else verdicts_file_for_plan(ctx.report_dir, label)
    if not vpath.is_file():
        return 0, [f"{label}: required verdict file {vpath.name} not found in {vpath.parent}"]

    raw = vpath.read_bytes()
    probs = lib.ascii_problems(raw, vpath.name)
    if probs:
        return 0, [f"{label}: {p}" for p in probs]

    try:
        data = json.loads(raw.decode("utf-8"))
    except ValueError as exc:
        return 0, [f"{label}: failed to parse {vpath.name}: {exc}"]
    if not isinstance(data, dict):
        return 0, [f"{label}: {vpath.name} must be a JSON object"]

    extra_top = sorted(set(data) - VERDICT_TOP_KEYS)
    if extra_top:
        probs.append(f"{label}: {vpath.name} has unknown top-level key(s): {', '.join(extra_top)}")
    if data.get("schema") != VERDICTS_SCHEMA:
        probs.append(
            f"{label}: {vpath.name} schema must be {VERDICTS_SCHEMA!r}, got {data.get('schema')!r}"
        )
    if data.get("plan_file") != Path(label).name:
        probs.append(
            f"{label}: {vpath.name} plan_file must be {Path(label).name!r}, "
            f"got {data.get('plan_file')!r}"
        )
    if data.get("prep_file") != prep_path.name:
        probs.append(
            f"{label}: {vpath.name} prep_file must be {prep_path.name!r}, "
            f"got {data.get('prep_file')!r}"
        )
    disputes = data.get("disputes")
    if disputes is not None and (
        not isinstance(disputes, list) or not all(isinstance(d, dict) for d in disputes)
    ):
        probs.append(f"{label}: {vpath.name} disputes must be a list of objects")

    entries = data.get("entries")
    if not isinstance(entries, list):
        probs.append(f"{label}: {vpath.name} entries must be a list")
        return 0, probs

    prep_hits: dict[tuple[str, int], dict[str, Any]] = {}
    for h in prep.get("verdict_hits", []):
        hf = str(h.get("file", ""))
        hl = int(h.get("line", 0))
        if hf and hl > 0 and (hf, hl) not in prep_hits:
            prep_hits[(hf, hl)] = h

    q5_scan_path = q5_scan_file_for_plan(ctx.report_dir, label)
    if q5_scan_path.is_file():
        q5_raw = q5_scan_path.read_bytes()
        q5_ap = lib.ascii_problems(q5_raw, q5_scan_path.name)
        if q5_ap:
            probs.extend(f"{label}: {p}" for p in q5_ap)
        else:
            try:
                q5_data = json.loads(q5_raw.decode("utf-8"))
            except ValueError as exc:
                probs.append(f"{label}: failed to parse {q5_scan_path.name}: {exc}")
                q5_data = None
            if isinstance(q5_data, dict):
                if q5_data.get("schema") != Q5_SCAN_SCHEMA:
                    probs.append(
                        f"{label}: {q5_scan_path.name} schema must be {Q5_SCAN_SCHEMA!r}, "
                        f"got {q5_data.get('schema')!r}"
                    )
                for h in q5_data.get("verdict_hits", []):
                    hf = str(h.get("file", ""))
                    hl = int(h.get("line", 0))
                    if hf and hl > 0 and (hf, hl) not in prep_hits:
                        prep_hits[(hf, hl)] = h
            elif q5_data is not None:
                probs.append(f"{label}: {q5_scan_path.name} must be a JSON object")

    backlog_map = _load_backlog_map(ctx.root)
    backlog_items = _load_backlog_items(ctx.root)
    fn_commit_cache: dict[tuple[str, str], list[dict[str, Any]]] = {}
    declared_proposed = _proposed_acts_declared_in_plan(plan_text)
    seen_entries: dict[tuple[str, int], dict[str, Any]] = {}

    for idx, entry in enumerate(entries):
        where = f"{label}: {vpath.name} entries[{idx}]"
        if not isinstance(entry, dict):
            probs.append(f"{where} must be an object")
            continue
        extra_keys = sorted(set(entry) - VERDICT_ENTRY_KEYS)
        if extra_keys:
            if "snippet" in extra_keys:
                probs.append(
                    f"{where}: forbidden 'snippet' key (script checks snippets from prep/base)"
                )
            other_extra = [k for k in extra_keys if k != "snippet"]
            if other_extra:
                probs.append(f"{where}: unknown key(s): {', '.join(other_extra)}")

        ef = entry.get("file")
        el = entry.get("line")
        ev = entry.get("verdict")
        er = entry.get("reason")
        eref = entry.get("ref", "")

        if not isinstance(ef, str) or not ef.startswith("nscad/"):
            probs.append(f"{where}: 'file' must be a string starting with 'nscad/'")
            continue
        if isinstance(el, bool) or not isinstance(el, int) or el < 1:
            probs.append(f"{where}: 'line' must be an integer >= 1")
            continue
        key = (ef, el)
        loc = f"{ef}:{el}"
        if key in seen_entries:
            probs.append(f"{where}: duplicate verdict entry for {loc}")
            continue
        seen_entries[key] = entry

        if not isinstance(ev, str):
            probs.append(f"{where} ({loc}): 'verdict' must be a string")
            tok = None
        else:
            norm_v = _norm_verdict_token(ev)
            if norm_v not in VALID_VERDICT_TOKENS:
                probs.append(
                    f"{where} ({loc}): invalid verdict token {ev!r} "
                    "(must be in VALID_VERDICT_TOKENS)"
                )
                tok = None
            else:
                tok = norm_v

        if not isinstance(er, str) or _is_placeholder_reason(er):
            probs.append(f"{where} ({loc}): 'reason' must be a non-empty, non-placeholder string")

        if not isinstance(eref, str):
            probs.append(f"{where} ({loc}): 'ref' must be a string")
            ref_s = ""
        else:
            ref_s = eref.strip()

        if tok in INCLUDE_VERDICT_TOKENS and permitted is not None:
            if not under_permitted(ef, permitted):
                probs.append(
                    f"{where} ({loc}): marked {tok} but {ef} is not in Files Permitted to Edit"
                )
        elif tok == "ALREADY_TRACKED":
            if not lib.ACT_ID_RE.fullmatch(ref_s):
                probs.append(f"{where} ({loc}): ALREADY_TRACKED requires an ACT-... id in 'ref'")
            elif ref_s not in backlog_map:
                probs.append(f"{where} ({loc}): ALREADY_TRACKED ref {ref_s} not found in actions/backlog.md")
            else:
                _, spans = backlog_map[ref_s]
                if not _target_overlaps_entry(ctx, backlog_items.get(ref_s), spans, ef, el, fn_commit_cache):
                    probs.append(
                        f"{where} ({loc}): ALREADY_TRACKED ref {ref_s} target does not overlap {loc}"
                    )
        elif tok == "DEFERRED":
            if not ref_s:
                probs.append(
                    f"{where} ({loc}): DEFERRED requires an OPEN ACT-... or declared PROPOSED:ACT-... in 'ref'"
                )
            elif lib.ACT_ID_RE.fullmatch(ref_s):
                if ref_s not in backlog_map:
                    probs.append(f"{where} ({loc}): DEFERRED ref {ref_s} not found in actions/backlog.md")
                else:
                    status, spans = backlog_map[ref_s]
                    try:
                        _rel_hist = ctx.report_dir.resolve().relative_to((ctx.root / "actions").resolve())
                        _is_archived_hist = (
                            len(_rel_hist.parts) == 1
                            and _rel_hist.name.startswith("plan-")
                            and _rel_hist.name.endswith("-history")
                        )
                    except ValueError:
                        _is_archived_hist = False
                    if not _is_archived_hist and status != "OPEN":
                        probs.append(
                            f"{where} ({loc}): DEFERRED ref {ref_s} status is {status!r}, expected 'OPEN'"
                        )
                    elif not _target_overlaps_entry(ctx, backlog_items.get(ref_s), spans, ef, el, fn_commit_cache):
                        probs.append(
                            f"{where} ({loc}): DEFERRED ref {ref_s} target does not overlap {loc}"
                        )
            elif lib.PROPOSED_ACT_RE.fullmatch(ref_s):
                if ref_s not in declared_proposed:
                    probs.append(
                        f"{where} ({loc}): DEFERRED ref {ref_s} is not declared as "
                        "Included? = No or under ## Proposed Backlog Additions in plan"
                    )
            else:
                probs.append(
                    f"{where} ({loc}): DEFERRED ref {ref_s!r} must be an ACT-... or PROPOSED:ACT-... id"
                )

    for key in sorted(prep_hits):
        if key not in seen_entries:
            probs.append(f"{label}: {vpath.name} missing verdict hit {key[0]}:{key[1]}")
    for key in sorted(seen_entries):
        if key not in prep_hits:
            probs.append(f"{label}: {vpath.name} contains unknown location {key[0]}:{key[1]} not in {prep_path.name}")

    # Verify prep snippet against base source line (script-side, never copied by LLM)
    for key in sorted(set(prep_hits) & set(seen_entries)):
        hf, hl = key
        snip = str(prep_hits[key].get("snippet", "")).strip()
        if not snip:
            continue
        base_lines = ctx.source_lines(hf[len("nscad/"):])
        if base_lines is None:
            continue
        if hl < 1 or hl > len(base_lines):
            probs.append(
                f"{label}: prep hit {hf}:{hl} out of range in base source ({len(base_lines)} lines)"
            )
        elif base_lines[hl - 1].strip() != snip:
            probs.append(
                f"{label}: prep snippet for {hf}:{hl} does not match base source line"
            )

    return len(prep_hits), probs


def validate_prep_coverage(
    ctx: Any,
    text: str,
    label: str,
    permitted: list[str] | None = None,
    prep_file: Path | None = None,
    verdicts_file: Path | None = None,
) -> tuple[dict[str, int], list[str]]:
    """Validate coverage of all 4 plan-prep lists and required undocumented contracts."""
    stats = {
        "callers": 0,
        "tests": 0,
        "test_call_sites": 0,
        "constants": 0,
        "verdict_hits": 0,
        "undoc": 0,
    }
    prep, prep_path, lprobs = load_prep_json(ctx, label, prep_file=prep_file)
    if prep is None or prep_path is None:
        return stats, lprobs

    if permitted is None:
        permitted = permitted_files_from_plan(text)

    probs: list[str] = []
    q1_sections = _q_sections_with_h2(text, "Q1")
    q2_sections = _q_sections_with_h2(text, "Q2")
    q3_sections = _q_sections_with_h2(text, "Q3")

    q1_text = "\n".join(_unfenced_text(body) for _, _, body in q1_sections)
    q3_chunks = [_unfenced_text(body) for _, _, body in q3_sections]
    existing_tests_h2 = _h2_section_lines(text, "Existing Tests")
    if existing_tests_h2 is not None:
        q3_chunks.append(_unfenced_text("\n".join(existing_tests_h2)))
    q3_text = "\n".join(q3_chunks)

    # List 1: Callers -> Q1 (changed functions + caller files + direct caller function names on new prep)
    callers_block = prep.get("callers", {})
    req_caller_names: set[str] = set()
    req_caller_files: set[str] = set()
    req_direct_callers: set[str] = set()
    for fn in callers_block.get("functions", []):
        if fn.get("name"):
            req_caller_names.add(str(fn["name"]))
        for c in fn.get("direct_callers", []):
            if c.get("file"):
                req_caller_files.add(str(c["file"]))
            if c.get("qualified_name"):
                req_direct_callers.add(str(c["qualified_name"]))
    for cs in callers_block.get("src_call_sites", []):
        cf = str(cs.get("file", ""))
        if cf.startswith("nscad/src/"):
            req_caller_files.add(cf)
    stats["callers"] = len(req_caller_files)
    for fn_name in sorted(req_caller_names):
        if fn_name not in q1_text:
            probs.append(f"{label}: Q1 missing changed function name {fn_name!r} from plan-prep callers")
    for cfile in sorted(req_caller_files):
        if cfile not in q1_text:
            probs.append(f"{label}: Q1 missing caller file {cfile} from plan-prep callers")
    if prep.get("q1_requires_caller_functions"):
        stats["direct_caller_functions"] = len(req_direct_callers)
        for qn in sorted(req_direct_callers):
            short = qn.rsplit("::", 1)[-1]
            has_full = qn in q1_text
            has_short = bool(
                short and re.search(rf"(?<![A-Za-z0-9_]){re.escape(short)}(?![A-Za-z0-9_])", q1_text)
            )
            if not (has_full or has_short):
                probs.append(
                    f"{label}: Q1 missing direct caller function {qn!r} ({short!r}) from plan-prep callers"
                )

    # List 2: Existing Tests -> single Q3 / ## Existing Tests (file names only; call sites proven by --ctest)
    req_test_files = sorted({
        str(tf["file"])
        for tf in prep.get("existing_tests", {}).get("files", [])
        if tf.get("file")
    })
    stats["tests"] = len(req_test_files)
    for tfile in req_test_files:
        if tfile not in q3_text:
            probs.append(f"{label}: Q3 missing existing test file {tfile} from plan-prep")
    stats["test_call_sites"] = len({
        (str(cs["file"]), int(cs["line"]))
        for cs in prep.get("existing_tests", {}).get("call_sites", [])
        if cs.get("file") and int(cs.get("line", 0)) > 0
    })

    # List 3: Policy Constants -> count summary ONLY
    consts = list(prep.get("policy_constants", []))
    stats["constants"] = len(consts)
    for pc in consts:
        cname = str(pc.get("name", ""))
        if not cname:
            continue
        want = int(pc.get("tolerance_refs_count", 0))
        probs.extend(_check_policy_constant_refs(text, cname, want, label))

    # List 4: Verdict Hits -> companion verdicts-vN.json (forbid Markdown dump table in plan)
    vpath = Path(verdicts_file) if verdicts_file is not None else verdicts_file_for_plan(ctx.report_dir, label)
    for lno, ln in _iter_unfenced_lines(text):
        if ln.startswith("## ") and ln[3:].strip().lower().startswith("verdict hits"):
            probs.append(
                f"{label}:{lno}: '## Verdict hits' Markdown table is forbidden in plan-v2-schema; "
                f"put verdict entries in {vpath.name}"
            )
    vcount, vprobs = validate_verdicts_json(
        ctx, text, label, prep, prep_path, permitted=permitted, verdicts_file=vpath
    )
    stats["verdict_hits"] = vcount
    probs.extend(vprobs)

    # Undocumented contracts: batch_required items must declare DOCUMENT|CHANGE in Q2
    batch_undoc = list(prep.get("undocumented_contracts", {}).get("batch_items", []))
    stats["undoc"] = len(batch_undoc)
    for u in batch_undoc:
        aid = str(u.get("act_id", ""))
        item_no = u.get("item")
        item_re = re.compile(rf"\bItem\s+{item_no}\b", re.I) if item_no is not None else None
        candidates = [
            (h2, lno, _unfenced_text(body))
            for h2, lno, body in q2_sections
            if aid and aid in h2
        ]
        if not candidates:
            candidates = [
                (h2, lno, _unfenced_text(body))
                for h2, lno, body in q2_sections
                if (aid and aid in body) or (item_re and item_re.search(body))
            ]
        if not candidates:
            probs.append(
                f"{label}: undocumented contract item {aid} (Item {item_no}) has no matching ### Q2. section"
            )
            continue
        if not any(UNDOC_DECISION_RE.search(body) for _, _, body in candidates):
            probs.append(
                f"{label}:{candidates[0][1]}: ### Q2. for {aid} (Item {item_no}) must declare "
                "'Undocumented contract: DOCUMENT' or 'Undocumented contract: CHANGE'"
            )

    # Q1 per-caller dedicated bullets + exact file:line call-site citations (new prep)
    if prep.get("q1_requires_caller_bullets"):
        probs.extend(validate_q1_caller_bullets(text, label, prep))

    # Changed function and Q5 OP: REPLACE line-range consistency (new prep with end_line)
    probs.extend(validate_changed_function_ranges(text, label, prep))

    return stats, probs


# ---------------------------------------------------------------------------
# Residue grep re-verification
# ---------------------------------------------------------------------------

def _split_residue_section(text: str) -> tuple[bool, str, str]:
    """Return (found, outside_text_with_blanked_residue, residue_section_text)."""
    lines = text.splitlines()
    start: int | None = None
    for i, ln in enumerate(lines):
        if ln.startswith("## ") and ln[3:].strip().lower().startswith("residue grep"):
            start = i
            break
    if start is None:
        return False, text, ""
    end = len(lines)
    for j in range(start + 1, len(lines)):
        if lines[j].startswith("## "):
            end = j
            break
    outside_lines = list(lines)
    for k in range(start, end):
        outside_lines[k] = ""
    return True, "\n".join(outside_lines), "\n".join(lines[start + 1:end])


def _extract_residue_grep_lines(residue_text: str) -> list[str]:
    """Extract grep command lines from fenced code blocks inside `## Residue grep`."""
    out: list[str] = []
    fence_len = 0
    for ln in residue_text.splitlines():
        fm = FENCE_OPEN_RE.match(ln)
        if fm:
            flen = len(fm.group(1))
            if fence_len == 0:
                fence_len = flen
                continue
            if flen >= fence_len and ln.strip() == BT * flen:
                fence_len = 0
                continue
        if fence_len:
            s = ln.strip()
            if s.startswith("grep "):
                out.append(s)
    return out


def validate_residue_grep(text: str, label: str) -> tuple[int, list[str]]:
    """Re-run every grep pattern in `## Residue grep` against the rest of the plan."""
    is_rev = is_revision_plan(label)
    found, outside_text, residue_text = _split_residue_section(text)
    if not found:
        if is_rev:
            return 0, [f"{label}: revision plan is missing '## Residue grep' section"]
        return 0, []

    grep_lines = _extract_residue_grep_lines(residue_text)
    if not grep_lines:
        if is_rev:
            return 0, [f"{label}: '## Residue grep' section contains no grep command"]
        return 0, []

    import plan_prep

    specs = plan_prep.extract_grep_specs("\n".join(f"{BT}{g}{BT}" for g in grep_lines))
    probs: list[str] = []
    if len(specs) != len(grep_lines):
        probs.append(
            f"{label}: ## Residue grep: {len(grep_lines) - len(specs)} grep command(s) could not be parsed"
        )

    outside_lines = outside_text.splitlines()
    for sp in specs:
        try:
            rx = plan_prep.compile_grep_spec(sp)
        except re.error as exc:
            probs.append(f"{label}: ## Residue grep invalid regex {sp['pattern']!r}: {exc}")
            continue
        hits = [lno for lno, ln in enumerate(outside_lines, start=1) if rx.search(ln)]
        if hits:
            probs.append(
                f"{label}:{hits[0]}: stale residue match for {sp['pattern']!r} "
                f"({len(hits)} hit(s) outside ## Residue grep)"
            )
    return len(specs), probs


# ---------------------------------------------------------------------------
# Review fixes schema (review-fixes-vN.json) and application check
# ---------------------------------------------------------------------------

def plan_version_number(label: str) -> int:
    m = PLAN_NUM_RE.match(Path(label).name)
    return int(m.group(1)) if m else 1


def review_fixes_file_for_review(plan_dir: Path, review_label: str) -> Path:
    m = REVIEW_NUM_RE.match(Path(review_label).name)
    num = int(m.group(1)) if m else 1
    return plan_dir / f"review-fixes-v{num}.json"


def review_plan_name(review_label: str) -> str:
    m = REVIEW_NUM_RE.match(Path(review_label).name)
    num = int(m.group(1)) if m else 1
    return f"plan-v{num}.md"


def _validate_str_list(
    fx: dict[str, Any],
    key: str,
    where: str,
    probs: list[str],
) -> list[str]:
    if key not in fx:
        return []
    val = fx[key]
    if not isinstance(val, list) or not all(isinstance(x, str) and x.strip() for x in val):
        probs.append(f"{where}: '{key}' must be a list of non-empty strings")
        return []
    return list(val)


def validate_review_fixes_json(
    plan_dir: Path,
    review_text: str,
    review_label: str,
    fixes_file: Path | None = None,
) -> tuple[dict[str, Any] | None, list[str]]:
    """Validate companion review-fixes-vN.json for a plan-review-vN.md."""
    first = next((ln.strip() for ln in review_text.splitlines() if ln.strip()), "")
    is_revise = first.startswith("VERDICT: REVISE")
    is_pass = first.startswith("VERDICT: PASS")
    if not is_revise and not is_pass:
        return None, []

    fpath = (
        Path(fixes_file)
        if fixes_file is not None
        else review_fixes_file_for_review(plan_dir, review_label)
    )
    if is_pass and not fpath.is_file():
        return None, []
    if is_revise and not fpath.is_file():
        return None, [f"{review_label}: VERDICT: REVISE requires {fpath.name}"]

    raw = fpath.read_bytes()
    probs = [f"{review_label}: {p}" for p in lib.ascii_problems(raw, fpath.name)]
    if probs:
        return None, probs
    try:
        data = json.loads(raw.decode("utf-8"))
    except ValueError as exc:
        return None, [f"{review_label}: failed to parse {fpath.name}: {exc}"]
    if not isinstance(data, dict):
        return None, [f"{review_label}: {fpath.name} must be a JSON object"]

    extra_top = sorted(set(data) - REVIEW_FIXES_TOP_KEYS)
    if extra_top:
        probs.append(
            f"{review_label}: {fpath.name} has unknown top-level key(s): {', '.join(extra_top)}"
        )
    if data.get("schema") != REVIEW_FIXES_SCHEMA:
        probs.append(
            f"{review_label}: {fpath.name} schema must be {REVIEW_FIXES_SCHEMA!r}, "
            f"got {data.get('schema')!r}"
        )
    want_rev = Path(review_label).name
    if data.get("review_file") != want_rev:
        probs.append(
            f"{review_label}: {fpath.name} review_file must be {want_rev!r}, "
            f"got {data.get('review_file')!r}"
        )
    want_plan = review_plan_name(review_label)
    if data.get("plan_file") != want_plan:
        probs.append(
            f"{review_label}: {fpath.name} plan_file must be {want_plan!r}, "
            f"got {data.get('plan_file')!r}"
        )
    fixes = data.get("fixes")
    if not isinstance(fixes, list):
        probs.append(f"{review_label}: {fpath.name} 'fixes' must be a list")
        return None, probs
    if is_pass and fixes:
        probs.append(f"{review_label}: PASS review cannot have open fixes in {fpath.name}")
        return data, probs
    if is_revise and not fixes:
        probs.append(f"{review_label}: VERDICT: REVISE requires at least one entry in {fpath.name} 'fixes'")
        return data, probs

    seen_ids: set[str] = set()
    for idx, fx in enumerate(fixes):
        where = f"{review_label}: {fpath.name} fixes[{idx}]"
        if not isinstance(fx, dict):
            probs.append(f"{where} must be an object")
            continue
        extra_keys = sorted(set(fx) - REVIEW_FIX_KEYS)
        if extra_keys:
            probs.append(f"{where}: unknown key(s): {', '.join(extra_keys)}")

        fid = fx.get("id")
        if not isinstance(fid, str) or not FIX_ID_RE.fullmatch(fid):
            probs.append(f"{where}: 'id' must match F<N> (e.g. F1)")
        elif fid in seen_ids:
            probs.append(f"{where}: duplicate fix id {fid!r}")
        else:
            seen_ids.add(fid)

        kind = fx.get("kind")
        if not isinstance(kind, str) or kind not in REVIEW_FIX_KINDS:
            probs.append(
                f"{where}: 'kind' must be one of {', '.join(sorted(REVIEW_FIX_KINDS))}"
            )
            kind = ""

        req_action = fx.get("required_action")
        if not isinstance(req_action, str) or _is_placeholder_reason(req_action):
            probs.append(f"{where}: 'required_action' must be a non-empty, non-placeholder string")

        target = fx.get("target")
        if not isinstance(target, dict) or not target:
            probs.append(f"{where}: 'target' must be a non-empty object")
            target = {}
        elif kind == "verdict":
            tf = target.get("file")
            tl = target.get("line")
            if not isinstance(tf, str) or not tf.startswith("nscad/"):
                probs.append(f"{where}: target.file must start with 'nscad/' for kind 'verdict'")
            if isinstance(tl, bool) or not isinstance(tl, int) or tl < 1:
                probs.append(f"{where}: target.line must be an integer >= 1 for kind 'verdict'")
        elif kind == "q5_edit":
            tf = target.get("file")
            if not isinstance(tf, str) or not tf.startswith("nscad/"):
                probs.append(f"{where}: target.file must start with 'nscad/' for kind 'q5_edit'")
        else:
            if not any(
                isinstance(target.get(k), str) and str(target.get(k)).strip()
                for k in ("file", "section", "test")
            ):
                probs.append(f"{where}: target must name at least one non-empty 'file', 'section', or 'test'")

        acc_verdicts = _validate_str_list(fx, "accepted_verdicts", where, probs)
        for av in acc_verdicts:
            if _norm_verdict_token(av) not in VALID_VERDICT_TOKENS:
                probs.append(f"{where}: accepted_verdicts token {av!r} is not in VALID_VERDICT_TOKENS")
        req_cits = _validate_str_list(fx, "required_citations", where, probs)
        forb_strs = _validate_str_list(fx, "forbidden_strings", where, probs)
        res_pats = _validate_str_list(fx, "residue_patterns", where, probs)
        for rp in res_pats:
            try:
                re.compile(rp)
            except re.error as exc:
                probs.append(f"{where}: invalid regex in residue_patterns {rp!r}: {exc}")
        req_tests = _validate_str_list(fx, "required_test_names", where, probs)
        for tn in req_tests:
            if not TEST_IDENT_RE.fullmatch(tn):
                probs.append(f"{where}: invalid test identifier in required_test_names: {tn!r}")

        # Kind-based mandatory mechanical fields (no prose-only loopholes)
        if kind == "verdict":
            if not acc_verdicts:
                probs.append(f"{where}: kind 'verdict' requires non-empty 'accepted_verdicts'")
            if not req_cits and not forb_strs:
                probs.append(
                    f"{where}: kind 'verdict' requires at least one of "
                    "'required_citations' or 'forbidden_strings'"
                )
        elif kind == "q5_edit":
            if not req_cits and not forb_strs:
                probs.append(
                    f"{where}: kind 'q5_edit' requires at least one of "
                    "'required_citations' or 'forbidden_strings'"
                )
        elif kind == "q4_test":
            if not req_tests:
                probs.append(f"{where}: kind 'q4_test' requires non-empty 'required_test_names'")
        elif kind in ("plan_text", "residue"):
            if not req_cits and not forb_strs and not res_pats:
                probs.append(
                    f"{where}: kind '{kind}' requires at least one of "
                    "'required_citations', 'forbidden_strings', or 'residue_patterns'"
                )

    return data, probs


def validate_fixes_applied(
    ctx: Any,
    plan_text: str,
    label: str,
    prev_fixes_file: Path | None = None,
    verdicts_file: Path | None = None,
) -> tuple[int, list[str]]:
    """Verify a revision plan applies every fix from review-fixes-v{N-1}.json (or disputes with EV:MEASURED)."""
    ver = plan_version_number(label)
    if ver < 2 and prev_fixes_file is None:
        return 0, []

    prev_ver = max(1, ver - 1)
    fpath = (
        Path(prev_fixes_file)
        if prev_fixes_file is not None
        else (ctx.report_dir / f"review-fixes-v{prev_ver}.json")
    )
    prev_review = ctx.report_dir / f"plan-review-v{prev_ver}.md"
    if not fpath.is_file():
        if prev_fixes_file is not None:
            return 0, [f"{label}: required fixes file {fpath.name} not found"]
        if prev_review.is_file():
            first = next(
                (ln.strip() for ln in lib.read_text(prev_review).splitlines() if ln.strip()),
                "",
            )
            if first.startswith("VERDICT: REVISE"):
                return 0, [f"{label}: prior REVISE review {prev_review.name} is missing {fpath.name}"]
        return 0, []

    prev_rev_text = (
        lib.read_text(prev_review)
        if prev_review.is_file()
        else f"VERDICT: REVISE\nPLAN-FILE: plan-v{prev_ver}.md\n"
    )
    fixes_data, rf_probs = validate_review_fixes_json(
        ctx.report_dir,
        prev_rev_text,
        f"plan-review-v{prev_ver}.md",
        fixes_file=fpath,
    )
    if rf_probs or fixes_data is None:
        return 0, rf_probs
    fixes = fixes_data.get("fixes", [])
    if not fixes:
        return 0, []

    vpath = (
        Path(verdicts_file)
        if verdicts_file is not None
        else verdicts_file_for_plan(ctx.report_dir, label)
    )
    entries: list[dict[str, Any]] = []
    disputes_raw: list[dict[str, Any]] = []
    if vpath.is_file():
        try:
            vdata = json.loads(vpath.read_text(encoding="utf-8"))
            if isinstance(vdata, dict):
                if isinstance(vdata.get("entries"), list):
                    entries = [e for e in vdata["entries"] if isinstance(e, dict)]
                if isinstance(vdata.get("disputes"), list):
                    disputes_raw = [d for d in vdata["disputes"] if isinstance(d, dict)]
        except (OSError, ValueError):
            pass

    verdict_by_loc: dict[tuple[str, int], dict[str, Any]] = {}
    for e in entries:
        ef, el = e.get("file"), e.get("line")
        if isinstance(ef, str) and not isinstance(el, bool) and isinstance(el, int):
            verdict_by_loc[(ef, el)] = e

    import evidence_check as evc

    probs: list[str] = []
    fix_ids = {str(fx["id"]) for fx in fixes}
    valid_disputes: set[str] = set()
    for idx, d in enumerate(disputes_raw):
        dwhere = f"{label}: {vpath.name} disputes[{idx}]"
        extra_dk = sorted(set(d) - DISPUTE_KEYS)
        if extra_dk:
            probs.append(f"{dwhere}: unknown key(s): {', '.join(extra_dk)}")
            continue
        did = d.get("id")
        if not isinstance(did, str) or did not in fix_ids:
            probs.append(f"{dwhere}: unknown fix id {did!r}")
            continue
        dreason = d.get("reason")
        if not isinstance(dreason, str) or _is_placeholder_reason(dreason):
            probs.append(f"{dwhere} ({did}): 'reason' must be non-empty and non-placeholder")
            continue
        dev = d.get("evidence")
        if not isinstance(dev, str) or not dev.strip():
            probs.append(f"{dwhere} ({did}): 'evidence' must contain an EV:MEASURED tag")
            continue
        tags, tprobs = evc.parse_tags(dev, 1)
        if tprobs:
            probs.append(f"{dwhere} ({did}): invalid evidence tag: {'; '.join(tprobs)}")
            continue
        measured = [t for t in tags if t.kind == "MEASURED"]
        if not measured:
            probs.append(f"{dwhere} ({did}): dispute requires at least one EV:MEASURED tag")
            continue
        tag_errs: list[str] = []
        for t in measured:
            tag_errs.extend(evc.check_tag(ctx, t, vpath.name))
        if tag_errs:
            probs.append(f"{dwhere} ({did}): invalid EV:MEASURED tag: {'; '.join(tag_errs)}")
            continue
        valid_disputes.add(did)

    ops, _ = parse_q5_ops(plan_text, label)
    q5_files = {op.file for op in ops}
    _, outside_plan, residue_sec = _split_residue_section(plan_text)
    residue_greps = _extract_residue_grep_lines(residue_sec)
    q4_test_names = set(evc.new_test_names(plan_text))
    post_code = post_edit_q5_code(plan_text)
    all_verdict_text = "\n".join(
        f"{e.get('reason', '')} {e.get('ref', '')}" for e in entries
    )

    for fx in fixes:
        fid = str(fx["id"])
        if fid in valid_disputes:
            continue
        kind = str(fx["kind"])
        target = fx["target"]
        where = f"{label}: fix {fid} ({kind})"

        if kind == "verdict":
            tfile = str(target["file"])
            tline = int(target["line"])
            entry = verdict_by_loc.get((tfile, tline))
            if entry is None:
                probs.append(f"{where}: missing verdict entry for {tfile}:{tline} in {vpath.name}")
            else:
                norm_v = _norm_verdict_token(str(entry.get("verdict", "")))
                acc = {_norm_verdict_token(v) for v in fx.get("accepted_verdicts", [])}
                if acc and norm_v not in acc:
                    probs.append(
                        f"{where}: {tfile}:{tline} verdict {norm_v!r} not in accepted_verdicts "
                        f"{sorted(acc)}"
                    )
                if norm_v in INCLUDE_VERDICT_TOKENS:
                    if tfile not in q5_files:
                        probs.append(
                            f"{where}: {tfile}:{tline} marked {norm_v} but no Q5 OP touches {tfile}"
                        )
                else:
                    reason_text = str(entry.get("reason", ""))
                    for cit in fx.get("required_citations", []):
                        if cit not in reason_text and cit not in outside_plan:
                            probs.append(
                                f"{where}: missing required citation {cit!r} for {tfile}:{tline}"
                            )
        elif kind == "q5_edit":
            tfile = str(target["file"])
            if tfile not in q5_files:
                probs.append(f"{where}: no Q5 OP touches {tfile}")
            for cit in fx.get("required_citations", []):
                if cit not in outside_plan and cit not in all_verdict_text:
                    probs.append(f"{where}: missing required citation {cit!r}")
        elif kind == "q4_test":
            for tname in fx.get("required_test_names", []):
                if tname not in q4_test_names:
                    probs.append(f"{where}: required test {tname!r} missing from Q4/REWRITE-TEST")
                elif evc.balanced_case(post_code, tname) is None:
                    probs.append(f"{where}: required TEST_CASE({tname}) missing from Q5 code")
        elif kind in ("plan_text", "residue"):
            for cit in fx.get("required_citations", []):
                if cit not in outside_plan and cit not in all_verdict_text:
                    probs.append(f"{where}: missing required citation {cit!r}")

        for forb in fx.get("forbidden_strings", []):
            if forb in outside_plan or forb in all_verdict_text:
                probs.append(f"{where}: forbidden string still present: {forb!r}")

        for pat in fx.get("residue_patterns", []):
            if not any(pat in g for g in residue_greps):
                probs.append(f"{where}: residue pattern {pat!r} missing from ## Residue grep")
            rx = re.compile(pat)
            if rx.search(outside_plan) or rx.search(all_verdict_text):
                probs.append(f"{where}: stale residue match for {pat!r}")

    return len(fixes), probs


_FILE_RANGE_RE = re.compile(r"(nscad/[A-Za-z0-9_./-]+):(\d+)-(\d+)\b")
_Q1_BULLET_RE = re.compile(r"^\s*[-*]\s+(.*)$")


def _has_exact_file_loc(text: str, loc: str) -> bool:
    """True when text contains exact `nscad/...:N` or `nscad/...:N-M` (not prefix of another number/range)."""
    return bool(re.search(rf"(?<![A-Za-z0-9_./-]){re.escape(loc)}(?![-\d])", text))


def _q1_bullet_blocks(text: str) -> list[tuple[int, str]]:
    """Return (start_line_1based, full_bullet_text) for every bullet under any `### Q1.` section."""
    bullets: list[tuple[int, str]] = []
    for _, heading_lno, body in _q_sections_with_h2(text, "Q1"):
        fence_len = 0
        cur_lno: int | None = None
        cur_lines: list[str] = []

        def flush() -> None:
            nonlocal cur_lno, cur_lines
            if cur_lno is not None and cur_lines:
                bullets.append((cur_lno, "\n".join(cur_lines)))
            cur_lno = None
            cur_lines = []

        for offset, ln in enumerate(body.splitlines(), start=1):
            lno = heading_lno + offset
            fm = FENCE_OPEN_RE.match(ln)
            if fm:
                flen = len(fm.group(1))
                if fence_len == 0:
                    fence_len = flen
                elif flen >= fence_len and ln.strip() == BT * flen:
                    fence_len = 0
                continue
            if fence_len:
                continue
            bm = _Q1_BULLET_RE.match(ln)
            if bm:
                flush()
                cur_lno = lno
                cur_lines = [bm.group(1)]
            elif cur_lno is not None:
                if not ln.strip():
                    flush()
                else:
                    cur_lines.append(ln.strip())
        flush()
    return bullets


def _caller_matches_text(dc: dict[str, Any], text: str) -> bool:
    qn = str(dc["qualified_name"])
    short = str(dc["short"])
    if qn and qn in text:
        return True
    if short and re.search(rf"(?<![A-Za-z0-9_]){re.escape(short)}(?![A-Za-z0-9_])", text):
        return True
    return False


def validate_q1_caller_bullets(
    text: str,
    label: str,
    prep: dict[str, Any],
) -> list[str]:
    """Enforce 1-per-bullet direct-caller isolation and exact `file:line` call-site citations in Q1.

    Activated when prep sets `q1_requires_caller_bullets: true`. Changed-function summary bullets
    (which name changed functions rather than direct callers) are unaffected. Reachability notes
    mentioning an upstream caller in a bullet body after `:` are allowed as long as each direct
    caller has its own dedicated bullet whose subject names ONLY that caller.
    """
    callers_by_key: dict[tuple[str, str], dict[str, Any]] = {}
    for fn in prep.get("callers", {}).get("functions", []):
        for c in fn.get("direct_callers", []):
            qn = str(c.get("qualified_name", ""))
            cfile = str(c.get("file", ""))
            if not qn or not cfile:
                continue
            short = qn.rsplit("::", 1)[-1]
            key = (cfile, qn)
            rec = callers_by_key.setdefault(
                key,
                {
                    "qualified_name": qn,
                    "short": short,
                    "file": cfile,
                    "line": int(c.get("line", 0)),
                    "call_site_lines": set(),
                },
            )
            for ln in c.get("call_site_lines", []):
                if int(ln) > 0:
                    rec["call_site_lines"].add(int(ln))
    if not callers_by_key:
        return []

    bullets = _q1_bullet_blocks(text)
    probs: list[str] = []
    dedicated: dict[tuple[str, str], list[tuple[int, str]]] = {}

    for lno, btext in bullets:
        first_line = btext.splitlines()[0]
        parts = re.split(r":\s+", first_line, maxsplit=1)
        subject = parts[0] if len(parts) == 2 else btext
        # Strip file paths so directory/file segments like `nscad/src/snap/...` never match short function names like `snap`.
        subject_no_paths = re.sub(r"nscad/[A-Za-z0-9_./-]+(?::\d+(?:-\d+)?)?", " ", subject)

        matched: list[tuple[str, str]] = []
        for key, dc in callers_by_key.items():
            if _caller_matches_text(dc, subject_no_paths):
                matched.append(key)

        # If two callers in different files share a short name and subject names one file, narrow.
        if len(matched) > 1:
            files_in_subj = {f for f, _ in matched if f in subject}
            if files_in_subj:
                narrowed = [k for k in matched if k[0] in files_in_subj]
                if narrowed:
                    matched = narrowed

        if len(matched) > 1:
            names = ", ".join(sorted(f"{callers_by_key[k]['short']} ({k[0]})" for k in matched))
            probs.append(
                f"{label}:{lno}: Q1 bullet merges multiple direct callers ({names}); "
                "each direct caller must have its own Q1 bullet"
            )
        elif len(matched) == 1:
            dedicated.setdefault(matched[0], []).append((lno, btext))

    for key in sorted(callers_by_key):
        dc = callers_by_key[key]
        req_lines = sorted(dc["call_site_lines"])
        if not req_lines:
            probs.append(
                f"{label}: prep direct caller {dc['qualified_name']!r} ({dc['file']}:{dc['line']}) "
                "is missing call_site_lines"
            )
            continue
        entries = dedicated.get(key, [])
        if not entries:
            probs.append(
                f"{label}: Q1 direct caller {dc['qualified_name']!r} ({dc['short']!r}) "
                "has no dedicated single-caller bullet"
            )
            continue
        combined = "\n".join(btext for _, btext in entries)
        first_lno = entries[0][0]
        for rline in req_lines:
            loc = f"{dc['file']}:{rline}"
            if not re.search(rf"\bEV:SOURCE\s+{re.escape(loc)}(?![-\d])", combined):
                probs.append(
                    f"{label}:{first_lno}: Q1 bullet for direct caller {dc['short']!r} "
                    f"missing exact EV:SOURCE call-site citation {loc}"
                )
    return probs


def validate_changed_function_ranges(
    text: str,
    label: str,
    prep: dict[str, Any],
    ops: list[Q5Op] | None = None,
) -> list[str]:
    """Validate changed-function `file:start-end` spans across Scope, ACT headings, Q1, and Q5.

    - Fail-closed when `changed_functions_require_end_line: true`: missing/invalid `end_line`
      in prep is an error; exact `file:start-end` (or `file:line` when `end_line == line`) is
      required separately in Q1 for every changed function and in Scope + ACT headings for each
      batch item's `changed_function_spans`.
    - Supports single-line definitions (`end_line == line`).
    - Rejects off-by-one/truncated multi-line ranges against both `changed_functions` and
      per-ACT Q5 `OP: REPLACE` `LINES:`.
    - Backward-compatible with archived pre-end_line plans (where neither the flag nor
      `end_line` is present).
    """
    strict_end = bool(prep.get("changed_functions_require_end_line"))
    probs: list[str] = []
    changed_spans: dict[str, list[tuple[int, int, str]]] = {}
    for fn in prep.get("changed_functions", []):
        frel = str(fn.get("file", ""))
        sline = int(fn.get("line", 0))
        raw_end = fn.get("end_line")
        qn = str(fn.get("qualified_name") or fn.get("name") or "")
        valid_end = isinstance(raw_end, int) and not isinstance(raw_end, bool) and sline > 0 and raw_end >= sline
        if not valid_end:
            if strict_end:
                probs.append(
                    f"{label}: prep changed_functions entry {qn!r} ({frel}:{sline}) "
                    "is missing a valid end_line"
                )
            continue
        if frel:
            changed_spans.setdefault(frel, []).append((sline, raw_end, qn))
    if not changed_spans and not strict_end:
        return probs

    if ops is None:
        ops, _ = parse_q5_ops(text, label)

    q5_replace_by_act_file: dict[tuple[str, str], list[tuple[int, int]]] = {}
    for op in ops:
        if op.kind != "REPLACE" or op.lines is None:
            continue
        x, y = op.lines
        if y <= x:
            continue
        am = lib.ACT_ID_RE.search(op.section_h2)
        if am:
            q5_replace_by_act_file.setdefault((am.group(0), op.file), []).append((x, y))

    # Collect (line_no, act_id_or_None, file, start, end, allow_multi_fn)
    checks: list[tuple[int, str | None, str, int, int, bool]] = []
    scope_rows_by_act: dict[str, list[tuple[int, str]]] = {}
    headings_by_act: dict[str, list[tuple[int, str]]] = {}
    q1_lines: list[str] = []

    lines = text.splitlines()
    i = 0
    in_fence = False
    in_q1 = False
    while i < len(lines):
        ln = lines[i]
        if ln.strip().startswith("```"):
            in_fence = not in_fence
            i += 1
            continue
        if in_fence:
            i += 1
            continue

        if ln.startswith("## "):
            in_q1 = False
            am = lib.ACT_ID_RE.search(ln)
            if am:
                act_id = am.group(0)
                headings_by_act.setdefault(act_id, []).append((i + 1, ln))
                for m in _FILE_RANGE_RE.finditer(ln):
                    a, b = int(m.group(2)), int(m.group(3))
                    if b > a:
                        checks.append((i + 1, act_id, m.group(1), a, b, False))
            i += 1
            continue

        if ln.startswith("### "):
            in_q1 = bool(re.match(r"^###\s+Q1\b", ln))
            i += 1
            continue

        if in_q1:
            q1_lines.append(ln)
            for m in _FILE_RANGE_RE.finditer(ln):
                a, b = int(m.group(2)), int(m.group(3))
                if b > a:
                    checks.append((i + 1, None, m.group(1), a, b, True))
            i += 1
            continue

        if ln.strip().startswith("|"):
            header = [_strip_cell(c) for c in lib.split_cells(ln)]
            id_col = next((k for k, c in enumerate(header) if c in ("ID", "ACT ID")), None)
            tgt_col = next((k for k, c in enumerate(header) if c == "Target"), None)
            inc_col = next((k for k, c in enumerate(header) if c.startswith("Included")), None)
            if id_col is not None and tgt_col is not None and inc_col is not None:
                j = i + 2
                while j < len(lines) and lines[j].strip().startswith("|"):
                    cells = lib.split_cells(lines[j])
                    if len(cells) == len(header):
                        inc_val = _strip_cell(cells[inc_col]).lower()
                        id_cell = cells[id_col]
                        if inc_val.startswith("yes") and not lib.PROPOSED_ACT_RE.search(id_cell):
                            am = lib.ACT_ID_RE.search(id_cell)
                            if am:
                                act_id = am.group(0)
                                scope_rows_by_act.setdefault(act_id, []).append((j + 1, cells[tgt_col]))
                                for m in _FILE_RANGE_RE.finditer(cells[tgt_col]):
                                    a, b = int(m.group(2)), int(m.group(3))
                                    if b > a:
                                        checks.append((j + 1, act_id, m.group(1), a, b, False))
                    j += 1
                i = j
                continue
        i += 1

    # Strict exact-span presence checks (new prep with changed_functions_require_end_line)
    if strict_end:
        q1_blob = "\n".join(q1_lines)
        for frel, spans in sorted(changed_spans.items()):
            for sline, eline, qn in spans:
                span_tok = f"{frel}:{sline}-{eline}" if eline > sline else f"{frel}:{sline}"
                if not _has_exact_file_loc(q1_blob, span_tok):
                    probs.append(
                        f"{label}: Q1 missing exact changed function span {span_tok} for {qn}"
                    )
        for bi in prep.get("batch_items", []):
            aid = str(bi.get("id", ""))
            req_spans = [str(s) for s in bi.get("changed_function_spans", []) if s]
            if not aid or not req_spans:
                continue
            s_rows = scope_rows_by_act.get(aid, [])
            if not s_rows:
                probs.append(f"{label}: Scope table missing Included? = Yes row for {aid}")
            else:
                s_blob = "\n".join(cell for _, cell in s_rows)
                s_lno = s_rows[0][0]
                for sp in req_spans:
                    if not _has_exact_file_loc(s_blob, sp):
                        probs.append(
                            f"{label}:{s_lno}: Scope row {aid} missing exact function span {sp}"
                        )
            h_rows = headings_by_act.get(aid, [])
            if not h_rows:
                probs.append(f"{label}: plan missing ACT section heading for {aid}")
            else:
                h_blob = "\n".join(hl for _, hl in h_rows)
                h_lno = h_rows[0][0]
                for sp in req_spans:
                    if not _has_exact_file_loc(h_blob, sp):
                        probs.append(
                            f"{label}:{h_lno}: ACT heading {aid} missing exact function span {sp}"
                        )

    # Off-by-one / truncated range mismatch checks
    reported: set[tuple[int, str, int, int]] = set()
    for lno, act_id, frel, a, b, allow_multi_fn in checks:
        key = (lno, frel, a, b)
        if key in reported:
            continue
        spans = changed_spans.get(frel, [])
        valid_ends = {end for _, end, _ in spans}
        valid_starts = {start for start, _, _ in spans}

        bad = False
        for start, end, qn in spans:
            if a == start and b != end:
                if allow_multi_fn and b > end and b in valid_ends:
                    continue
                exp_tok = f"{frel}:{start}-{end}" if end > start else f"{frel}:{start}"
                probs.append(
                    f"{label}:{lno}: range {frel}:{a}-{b} mismatches changed function "
                    f"{qn} ({exp_tok})"
                )
                reported.add(key)
                bad = True
                break
            if b == end and a != start and start - 1 <= a <= start + 1:
                if allow_multi_fn and a < start and a in valid_starts:
                    continue
                exp_tok = f"{frel}:{start}-{end}" if end > start else f"{frel}:{start}"
                probs.append(
                    f"{label}:{lno}: range {frel}:{a}-{b} mismatches changed function "
                    f"{qn} ({exp_tok})"
                )
                reported.add(key)
                bad = True
                break
        if bad or act_id is None:
            continue

        for x, y in q5_replace_by_act_file.get((act_id, frel), []):
            if (a == x and b != y) or (b == y and a != x and x - 1 <= a <= x + 1):
                probs.append(
                    f"{label}:{lno}: {act_id} cites {frel}:{a}-{b} but its Q5 OP: REPLACE on "
                    f"{frel} targets {x}-{y}"
                )
                reported.add(key)
                break
    return probs


# ---------------------------------------------------------------------------
# Scope table Kind check (Included? = Yes existing ACT-* vs actions/backlog.md)
# ---------------------------------------------------------------------------

def validate_scope_kinds(ctx: Any, text: str, label: str) -> list[str]:
    """Require Included? = Yes existing ACT-* rows to match actions/backlog.md Kind."""
    bpath = ctx.root / "actions" / "backlog.md"
    if not bpath.is_file():
        return []
    backlog = lib.Backlog(lib.read_text(bpath))
    backlog_kinds = {it.act_id: it.kind for it in backlog.items()}
    if not backlog_kinds:
        return []

    probs: list[str] = []
    lines = text.splitlines()
    i = 0
    in_fence = False
    while i < len(lines):
        ln = lines[i]
        if ln.strip().startswith("```"):
            in_fence = not in_fence
            i += 1
            continue
        if in_fence or not ln.strip().startswith("|"):
            i += 1
            continue
        header = [_strip_cell(c) for c in lib.split_cells(ln)]
        id_col = next((k for k, c in enumerate(header) if c in ("ID", "ACT ID")), None)
        kind_col = next((k for k, c in enumerate(header) if c == "Kind"), None)
        inc_col = next((k for k, c in enumerate(header) if c.startswith("Included")), None)
        if id_col is None or kind_col is None or inc_col is None:
            i += 1
            continue
        j = i + 2
        while j < len(lines) and lines[j].strip().startswith("|"):
            cells = lib.split_cells(lines[j])
            if len(cells) == len(header):
                inc_val = _strip_cell(cells[inc_col]).lower()
                id_cell = cells[id_col]
                if inc_val.startswith("yes") and not lib.PROPOSED_ACT_RE.search(id_cell):
                    m = lib.ACT_ID_RE.search(id_cell)
                    if m:
                        act_id = m.group(0)
                        expected = backlog_kinds.get(act_id)
                        actual = _strip_cell(cells[kind_col])
                        if expected is not None and actual != expected:
                            probs.append(
                                f"{label}:{j + 1}: scope table row {act_id} has Kind {actual!r}, "
                                f"expected {expected!r} from actions/backlog.md"
                            )
            j += 1
        i = j
    return probs


FUTURE_UNIT_RE = re.compile(r"\bfuture\s+unit\s+" + BT + r"([^" + BT + r"\s]+)" + BT, re.I)


def validate_future_units(ctx: Any, text: str, label: str) -> list[str]:
    """Require every case-insensitive 'future unit `<id>`' mention in a plan to be a catalog unit id."""
    upath = ctx.root / "audits" / "units.json"
    if not upath.is_file():
        return []
    units = lib.load_units(ctx.root)
    valid_ids = {str(u.get("id", "")) for u in lib.all_units(units) if u.get("id")}
    if not valid_ids:
        return []
    probs: list[str] = []
    for lno, ln in _iter_unfenced_lines(text):
        for m in FUTURE_UNIT_RE.finditer(ln):
            uid = m.group(1)
            if uid not in valid_ids:
                probs.append(
                    f"{label}:{lno}: unknown future unit {uid!r} (not an id in audits/units.json)"
                )
    return probs


FORBIDDEN_PLAN_PATH_PATTERNS: tuple[tuple[str, re.Pattern[str]], ...] = (
    ("Unlimetless/nscad", re.compile(r"Unlimetless/nscad")),
    ("nscad/build/", re.compile(r"(?<![A-Za-z0-9_/-])nscad/build(?:/|\b)")),
)


def validate_forbidden_paths(text: str, label: str) -> list[str]:
    """Fail any plan-v2-schema plan that names forbidden target/build paths."""
    probs: list[str] = []
    for lno, ln in enumerate(text.splitlines(), start=1):
        for pname, rx in FORBIDDEN_PLAN_PATH_PATTERNS:
            if rx.search(ln):
                probs.append(
                    f"{label}:{lno}: forbidden path {pname!r} in plan (target local NSCAD_WIKI/nscad/ and out-of-tree /tmp/ builds only)"
                )
    return probs


def plan_included_scope_rows(text: str) -> list[tuple[str, str]]:
    """Return (act_id, kind) for every Included? = Yes non-PROPOSED Scope table row."""
    rows: list[tuple[str, str]] = []
    lines = text.splitlines()
    i = 0
    in_fence = False
    while i < len(lines):
        ln = lines[i]
        if ln.strip().startswith("```"):
            in_fence = not in_fence
            i += 1
            continue
        if in_fence or not ln.strip().startswith("|"):
            i += 1
            continue
        header = [_strip_cell(c) for c in lib.split_cells(ln)]
        id_col = next((k for k, c in enumerate(header) if c in ("ID", "ACT ID")), None)
        kind_col = next((k for k, c in enumerate(header) if c == "Kind"), None)
        inc_col = next((k for k, c in enumerate(header) if c.startswith("Included")), None)
        if id_col is None or kind_col is None or inc_col is None:
            i += 1
            continue
        j = i + 2
        while j < len(lines) and lines[j].strip().startswith("|"):
            cells = lib.split_cells(lines[j])
            if len(cells) == len(header):
                inc_val = _strip_cell(cells[inc_col]).lower()
                id_cell = cells[id_col]
                if inc_val.startswith("yes") and not lib.PROPOSED_ACT_RE.search(id_cell):
                    m = lib.ACT_ID_RE.search(id_cell)
                    if m:
                        rows.append((m.group(0), _strip_cell(cells[kind_col])))
            j += 1
        i = j
    return rows


def is_pure_test_gap_plan(root: Path, text: str, label: str = "plan.md") -> bool:
    """Return True iff the plan has >=1 Included? = Yes ACT rows and EVERY one is TEST_GAP
    both in the Scope table and in actions/backlog.md (if present)."""
    _ = label
    rows = plan_included_scope_rows(text)
    if not rows:
        return False
    if not all(kind == "TEST_GAP" for _, kind in rows):
        return False
    bpath = root / "actions" / "backlog.md"
    if bpath.is_file():
        backlog = lib.Backlog(lib.read_text(bpath))
        bkinds = {it.act_id: it.kind for it in backlog.items()}
        for act_id, _ in rows:
            if bkinds.get(act_id) != "TEST_GAP":
                return False
    return True


def is_test_only_q5(text: str, label: str = "plan.md") -> bool:
    """Return True iff every Q5 OP and Files Permitted entry targets only nscad/tests/
    (allowing nscad/CMakeLists.txt only when paired with a CREATE under nscad/tests/)."""
    ops, _ = parse_q5_ops(text, label)
    permitted = permitted_files_from_plan(text)
    has_created_test = any(op.kind == "CREATE" and op.file.startswith("nscad/tests/") for op in ops)

    def _allowed_test_path(p: str) -> bool:
        if p.startswith("nscad/tests/"):
            return True
        if p == "nscad/CMakeLists.txt" and has_created_test:
            return True
        return False

    if any(not _allowed_test_path(op.file) for op in ops):
        return False
    if permitted is not None and any(not _allowed_test_path(p) for p in permitted):
        return False
    return True


def has_q5_noop_marker(text: str) -> bool:
    """Return True if at least one ### Q5. section declares '- **NO-OP:**'."""
    for _, _, body in _q_sections_with_h2(text, "Q5"):
        if re.search(r"^\s*[-*]\s+\*\*NO-OP:\*\*", body, re.M):
            return True
    return False


PLAN_UNIT_RE = re.compile(r"^\s*[-*]\s+\*\*Unit:\*\*\s*" + BT + r"([a-z0-9][a-z0-9_-]*)" + BT, re.M)


def plan_unit_id(text: str) -> str | None:
    """Extract the unit slug from '- **Unit:** `<slug>`' in the plan header."""
    m = PLAN_UNIT_RE.search(text)
    return m.group(1) if m else None


def recompute_test_gap_inventory(
    ctx: Any,
    text: str,
    label: str,
    file_overrides: dict[str, str] | None = None,
    prep_file: Path | None = None,
) -> tuple[dict[str, Any] | None, str]:
    """Recompute TEST_GAP inventory straight from live repo + optional Q5 file_overrides.

    When audits/units.json and wiki/_generated/codebase_index.json exist under ctx.root,
    NEVER trusts plan-prep.json's allow_noop or remaining_gaps. Falls back to plan-prep.json
    only on minimal synthetic test roots lacking the catalog/index.
    """
    rows = plan_included_scope_rows(text)
    act_ids = [aid for aid, _ in rows]
    uid = plan_unit_id(text)
    has_live_index = (
        (ctx.root / "audits" / "units.json").is_file()
        and (ctx.root / "wiki" / "_generated" / "codebase_index.json").is_file()
    )
    if has_live_index:
        if not uid:
            return None, f"{label}: missing '- **Unit:** `<id>`' header required for live TEST_GAP verification"
        if not act_ids:
            return None, f"{label}: no Included? = Yes ACT rows found for live TEST_GAP verification"
        try:
            import plan_prep  # noqa: E402
            inv = plan_prep.compute_live_test_gap_inventory(
                ctx.root, uid, act_ids, file_overrides=file_overrides
            )
            return inv, ""
        except Exception as exc:
            return None, f"{label}: live TEST_GAP inventory check failed: {exc}"

    # Minimal synthetic test root fallback (no audits/units.json or codebase_index.json)
    prep, _, lprobs = load_prep_json(ctx, label, prep_file=prep_file)
    if prep is None:
        return None, f"{label}: TEST_GAP verification requires plan-prep.json (" + "; ".join(lprobs) + ")"
    if not prep.get("test_gap_mode"):
        return None, f"{label}: plan-prep.json does not declare test_gap_mode=true"
    tgi = prep.get("test_gap_inventory")
    if not isinstance(tgi, dict):
        return None, f"{label}: plan-prep.json missing test_gap_inventory"
    return tgi, ""


def allows_noop_test_gap(
    ctx: Any,
    text: str,
    label: str,
    prep_file: Path | None = None,
) -> tuple[bool, str]:
    """Return (True, detail) ONLY when a 0-op plan is a verified NO-OP pure TEST_GAP with 0 live remaining gaps."""
    if not is_pure_test_gap_plan(ctx.root, text, label):
        return False, f"{label}: NO-OP plan refused (only pure TEST_GAP plans with 0 remaining gaps may be NO-OP)"
    ops, _ = parse_q5_ops(text, label)
    if ops:
        return False, f"{label}: plan has {len(ops)} Q5 op(s), not a NO-OP plan"
    permitted = permitted_files_from_plan(text)
    if permitted is None:
        return False, f"{label}: Files Permitted to Edit section missing"
    if permitted:
        return False, f"{label}: NO-OP plan must list 0 nscad/ paths in Files Permitted to Edit"
    if not has_q5_noop_marker(text):
        return False, f"{label}: 0-op TEST_GAP plan must declare '- **NO-OP:** <reason>' under ### Q5."
    tgi, err = recompute_test_gap_inventory(ctx, text, label, file_overrides=None, prep_file=prep_file)
    if tgi is None:
        return False, err
    gaps = tgi.get("remaining_gaps")
    if not isinstance(gaps, list) or not tgi.get("allow_noop") or len(gaps) > 0:
        sample = ", ".join(f"{g.get('function')}:{g.get('channel')}" for g in (gaps or [])[:4])
        return False, (
            f"{label}: NO-OP TEST_GAP plan refused: live test inventory still reports "
            f"{len(gaps or [])} remaining unpinned gap(s) ({sample})"
        )
    return True, "verified TEST_GAP NO-OP (live remaining_gaps=0)"


_Q3_TEST_EV_SOURCE_RE = re.compile(
    r"EV:SOURCE[ \t]+(nscad/tests/[A-Za-z0-9_./-]+\.(?:hpp|h|cpp|c|cc)):(\d+)(?:-(\d+))?(?![0-9])"
)
_Q3_TEST_PATH_RE = re.compile(r"\b(nscad/tests/[A-Za-z0-9_./-]+\.(?:hpp|h|cpp|c|cc))\b")
_Q3_POINTS_RE = re.compile(r"\b(\d+)(?:\s+points?\b|-point\b)", re.I)
_Q3_TWO_HITS_RE = re.compile(
    r"\b(?:two[\s-]+hits?|2[\s-]+hits?|count\s*(?:=|is|of)?\s*2)\b",
    re.I,
)
_Q3_COORD_PAIR_RE = re.compile(
    r"\(\s*([+-]?(?:\d+(?:\.\d+)?|\.\d+)(?:[eE][+-]?\d+)?)\s*,\s*"
    r"([+-]?(?:\d+(?:\.\d+)?|\.\d+)(?:[eE][+-]?\d+)?)\s*\)"
)
_Q3_BULGE_VAL_RE = re.compile(
    r"\bbulge\s+" + BT + r"?([+-]?(?:\d+(?:\.\d+)?|\.\d+)(?:[eE][+-]?\d+)?)" + BT + r"?\b",
    re.I,
)
_Q3_TOL_AT_RE = re.compile(
    r"\bat\s+" + BT + r"?(\d+\.\d+(?:[eE][+-]?\d+)?)" + BT + r"?\b",
    re.I,
)
_CPP_NUM_RE = re.compile(r"(?<![A-Za-z0-9_])([+-]?(?:\d+(?:\.\d+)?|\.\d+)(?:[eE][+-]?\d+)?)(?![A-Za-z0-9_])")
_Q3_SIZE_EQ_VAR_RE = re.compile(r"ASSERT_EQ\s*\([^,]+,\s*([A-Za-z_][A-Za-z0-9_]*)\.size\(\)\s*\)")


def _q3_bullet_blocks(text: str) -> list[tuple[int, str]]:
    """Return (start_line, bullet_text) for every bullet under ### Q3."""
    out: list[tuple[int, str]] = []
    for _, q3_lno, body in _q_sections_with_h2(text, "Q3"):
        buf: list[str] = []
        b_start = 0

        def flush() -> None:
            nonlocal buf, b_start
            if buf:
                out.append((b_start, "\n".join(buf)))
                buf = []
                b_start = 0

        for idx, ln in enumerate(body.splitlines(), start=1):
            lno = q3_lno + idx
            if re.match(r"^\s*[-*]\s+", ln):
                flush()
                b_start = lno
                buf = [ln]
            elif buf and ln.strip():
                buf.append(ln)
            elif not ln.strip():
                flush()
        flush()
    return out


def _slice_numeric_values(code: str) -> list[float]:
    vals: list[float] = []
    for m in _CPP_NUM_RE.finditer(code):
        try:
            vals.append(float(m.group(1)))
        except ValueError:
            pass
    return vals


def _has_close_number(vals: list[float], target: float) -> bool:
    tol = max(1e-5, 1e-5 * abs(target))
    return any(abs(v - target) <= tol for v in vals)


def _leading_var_context(base_lines: list[str], start_line: int, slice_clean: str) -> str:
    """Return declarations of local vars defined earlier in the same TEST_CASE and referenced in slice."""
    full_text = "\n".join(base_lines)
    tc_start = 1
    for _, s_ln, e_ln in test_case_spans(full_text):
        if s_ln <= start_line <= e_ln:
            tc_start = s_ln
            break
    if tc_start >= start_line:
        return ""
    used_ids = set(re.findall(r"\b[A-Za-z_][A-Za-z0-9_]*\b", slice_clean))
    kept: list[str] = []
    for ln in base_lines[tc_start - 1:start_line - 1]:
        dm = re.search(r"\b([A-Za-z_][A-Za-z0-9_]*)\s*(?:\{|=)", ln)
        if dm and dm.group(1) in used_ids:
            kept.append(ln)
    return "\n".join(kept)


def validate_q3_source_slices(
    ctx: Any,
    text: str,
    label: str,
    prep: dict[str, Any] | None = None,
) -> list[str]:
    """Verify Q3 EV:SOURCE nscad/tests/...:L1-L2 slices actually contain the claimed test assertions."""
    if not (isinstance(prep, dict) and prep.get("q3_requires_source_slice_match")):
        return []
    probs: list[str] = []
    for b_lno, b_txt in _q3_bullet_blocks(text):
        # Match EV:SOURCE citations pointing to nscad/tests/ files in this Q3 bullet
        src_hits = list(_Q3_TEST_EV_SOURCE_RE.finditer(b_txt))
        prose_no_ev = re.sub(r"EV:[A-Z]+[ \t]+\S+", "", b_txt)
        named_test_paths = sorted(set(_Q3_TEST_PATH_RE.findall(prose_no_ev)))
        if not src_hits:
            prep_tests = (
                prep.get("existing_tests", {}).get("files", [])
                if isinstance(prep.get("existing_tests"), dict)
                else []
            )
            is_empty_none = (
                not prep_tests
                and not named_test_paths
                and bool(re.search(r"\b(?:none|no\s+existing\s+tests?)\b", prose_no_ev, re.I))
            )
            if not is_empty_none:
                probs.append(
                    f"{label}:{b_lno}: Q3 bullet must cite EV:SOURCE nscad/tests/<path>:<start>[-<end>]"
                )
            continue
        cited_test_paths = {m.group(1) for m in src_hits}
        missing_named = [p for p in named_test_paths if p not in cited_test_paths]
        if missing_named:
            probs.append(
                f"{label}:{b_lno}: Q3 bullet names {', '.join(missing_named)} "
                "without matching EV:SOURCE nscad/tests/<path>:<start>[-<end>]"
            )
        # Strip EV: tags and test file paths from prose before checking bullet claims
        prose = re.sub(r"nscad/tests/[A-Za-z0-9_./-]+(?::\d+(?:-\d+)?)?", "", prose_no_ev)

        # Combine cited slices (grouped per bullet; if bullet cites multiple slices of its test file, union them)
        slice_parts: list[str] = []
        leading_parts: list[str] = []
        cited_desc: list[str] = []
        for m in src_hits:
            rel_path = m.group(1)
            s1 = int(m.group(2))
            e1 = int(m.group(3)) if m.group(3) else s1
            sub = rel_path[len("nscad/"):]
            blines = ctx.source_lines(sub)
            if blines is None or s1 < 1 or e1 > len(blines) or e1 < s1:
                continue
            raw_slice = "\n".join(blines[s1 - 1:e1])
            clean_slice = lib._strip_cpp_for_scan(raw_slice)
            slice_parts.append(clean_slice)
            lead = _leading_var_context(blines, s1, clean_slice)
            if lead:
                leading_parts.append(lib._strip_cpp_for_scan(lead))
            cited_desc.append(f"{rel_path}:{s1}-{e1}" if e1 != s1 else f"{rel_path}:{s1}")

        if not slice_parts:
            continue
        combined_slice = "\n".join(slice_parts)
        combined_with_lead = combined_slice + ("\n" + "\n".join(leading_parts) if leading_parts else "")
        slice_nums = _slice_numeric_values(combined_with_lead)
        desc_s = ", ".join(cited_desc)

        # 1) Claimed point count ("N points" / "N-point", N >= 2)
        for pm in _Q3_POINTS_RE.finditer(prose):
            n_val = int(pm.group(1))
            if n_val < 2:
                continue
            has_n = bool(
                re.search(
                    rf"(?<![A-Za-z0-9_.]){n_val}(?:[uUlLzZ]*)(?![A-Za-z0-9_.])",
                    combined_slice,
                )
            )
            if not has_n:
                # Allow ASSERT_EQ(res.size(), var.size()) when `var` is initialized with N points in leading context
                for vm in _Q3_SIZE_EQ_VAR_RE.finditer(combined_slice):
                    vname = vm.group(1)
                    im = re.search(rf"\b{re.escape(vname)}\s*\{{\s*(\{{.*\}})\s*\}}", combined_with_lead, re.S)
                    if im and im.group(1).count("{") == n_val:
                        has_n = True
                        break
            if not has_n:
                probs.append(
                    f"{label}:{b_lno}: Q3 claims '{pm.group(0)}' but cited test slice ({desc_s}) "
                    f"does not assert or contain {n_val}"
                )

        # 2) Claimed "Straight" test
        if re.search(r"\bStraight\b", prose):
            has_straight = (
                bool(re.search(r"\bStraight\b", combined_slice, re.I))
                or bool(re.search(r"std::vector\s*<\s*double\s*>\s*\{\s*\}", combined_slice))
                or bool(re.search(r",\s*\{\s*\}\s*,", combined_slice))
                or bool(re.search(r"(?:tessellate_bulge|arc_segment_bounds|bulge_\w+)\s*\([^;]*,\s*0(?:\.0+)?\s*(?:,|\))", combined_slice))
            )
            if not has_straight:
                probs.append(
                    f"{label}:{b_lno}: Q3 claims 'Straight' but cited test slice ({desc_s}) "
                    "does not drive a zero-bulge/Straight test case"
                )

        # 3) Claimed "two hits" / "2-hit" / "count 2"
        if _Q3_TWO_HITS_RE.search(prose):
            has_two_hits = bool(
                re.search(
                    r"(?:ASSERT_EQ\s*\([^;]*,\s*2\s*\)|==\s*2\b|hits\s*\([^;]*\)\s*,\s*2\b)",
                    combined_slice,
                )
            )
            if not has_two_hits:
                probs.append(
                    f"{label}:{b_lno}: Q3 claims 'two hits' but cited test slice ({desc_s}) "
                    "does not assert a 2-hit count"
                )

        # 4) Claimed explicit (x, y) coordinate pairs (check non-zero coordinates against slice numbers)
        for cm in _Q3_COORD_PAIR_RE.finditer(prose):
            for coord_s in (cm.group(1), cm.group(2)):
                val = float(coord_s)
                if val == 0.0:
                    continue
                if not _has_close_number(slice_nums, val):
                    probs.append(
                        f"{label}:{b_lno}: Q3 claims coordinate {cm.group(0)} ({coord_s}) "
                        f"not found in cited test slice ({desc_s})"
                    )
                    break

        # 5) Claimed explicit "bulge <val>" or "at <tol>"
        for bm in _Q3_BULGE_VAL_RE.finditer(prose):
            bval = float(bm.group(1))
            if bval != 0.0 and not _has_close_number(slice_nums, bval):
                probs.append(
                    f"{label}:{b_lno}: Q3 claims 'bulge {bm.group(1)}' not found in cited test slice ({desc_s})"
                )
        for tm in _Q3_TOL_AT_RE.finditer(prose):
            tval = float(tm.group(1))
            if tval != 0.0 and not _has_close_number(slice_nums, tval):
                probs.append(
                    f"{label}:{b_lno}: Q3 claims tolerance '{tm.group(1)}' not found in cited test slice ({desc_s})"
                )
    return probs


def validate_test_gap_closure(
    ctx: Any,
    text: str,
    label: str,
    prep_file: Path | None = None,
) -> list[str]:
    """For any pure TEST_GAP plan, recompute remaining_gaps over live tests + Q5 test overrides
    (including OP: CREATE test files) and fail if any unpinned gap remains."""
    if not is_pure_test_gap_plan(ctx.root, text, label):
        return []
    if not is_test_only_q5(text, label):
        return []
    overrides = apply_q5_test_files(ctx, text, label)
    tgi, err = recompute_test_gap_inventory(
        ctx, text, label, file_overrides=overrides, prep_file=prep_file
    )
    if tgi is None:
        return [err]
    gaps = tgi.get("remaining_gaps")
    if not isinstance(gaps, list):
        return [f"{label}: TEST_GAP closure check failed (missing remaining_gaps list)"]
    if gaps:
        details = "; ".join(
            f"{g.get('function')}:{g.get('channel')} ({g.get('suggested_file', '')})"
            for g in gaps[:6]
        )
        more = f"; (+{len(gaps) - 6} more)" if len(gaps) > 6 else ""
        return [
            f"{label}: post-Q5 TEST_GAP check still has {len(gaps)} unpinned gap(s): "
            f"{details}{more}"
        ]
    return []


# ---------------------------------------------------------------------------
# Aggregator for evidence_check.py
# ---------------------------------------------------------------------------

def find_relative_md_links(text: str) -> list[tuple[int, str]]:
    """Return (line_no, raw_target) for relative .md Markdown links outside fenced/inline code."""
    hits: list[tuple[int, str]] = []
    fence_char: str | None = None
    fence_len = 0
    for lno, raw_line in enumerate(text.splitlines(), start=1):
        fm = _MD_FENCE_RE.match(raw_line)
        if fence_char is None:
            if fm:
                fence_char = fm.group(1)[0]
                fence_len = len(fm.group(1))
                continue
        else:
            if fm and fm.group(1)[0] == fence_char and len(fm.group(1)) >= fence_len:
                if raw_line.strip() == fm.group(1):
                    fence_char = None
                    fence_len = 0
            continue
        # Strip inline backtick spans on this line so code literals are ignored.
        pos = 0
        n = len(raw_line)
        plain_parts: list[str] = []
        while pos < n:
            bt = raw_line.find("`", pos)
            if bt == -1:
                plain_parts.append(raw_line[pos:])
                break
            if bt > pos:
                plain_parts.append(raw_line[pos:bt])
            te = bt
            while te < n and raw_line[te] == "`":
                te += 1
            ticks = raw_line[bt:te]
            cl = raw_line.find(ticks, te)
            if cl == -1:
                break
            pos = cl + len(ticks)
        plain = "".join(plain_parts)
        for m in _REL_MD_LINK_RE.finditer(plain):
            raw = m.group(1).strip()
            if raw.startswith(("http://", "https://", "mailto:", "#")):
                continue
            path_part = raw.split("#", 1)[0].strip()
            if path_part.endswith(".md"):
                hits.append((lno, raw))
    return hits


def validate_no_relative_md_links(ctx: Any, text: str, label: str) -> list[str]:
    """Reject relative .md Markdown links in active and new archived plan-v2-schema plans.

    Only the frozen 9 pre-existing historical plan-*-history folders
    (LEGACY_RELATIVE_MD_LINK_HISTORY_DIRS) are exempted.
    """
    try:
        rel_dir = ctx.report_dir.resolve().relative_to(ctx.root.resolve()).as_posix()
        parts = rel_dir.split("/")
        if len(parts) == 2 and parts[0] == "actions" and parts[1] in LEGACY_RELATIVE_MD_LINK_HISTORY_DIRS:
            return []
    except (AttributeError, OSError, ValueError):
        pass
    probs: list[str] = []
    for lno, raw in find_relative_md_links(text):
        probs.append(
            f"{label}:{lno}: relative .md Markdown link ({raw}) is forbidden in plan-vN.md "
            "(archived at both actions/ and actions/plan-*-history/); use backticked repo-root paths instead"
        )
    return probs


def check_plan_v2(
    ctx: Any,
    text: str,
    label: str,
    permitted: list[str] | None = None,
    prep_file: Path | None = None,
    verdicts_file: Path | None = None,
) -> list[str]:
    """Run all opt-in `plan-v2-schema` checks on a plan."""
    probs: list[str] = []
    probs.extend(validate_plan_dir_whitelist(ctx.report_dir, label=label))
    probs.extend(validate_no_relative_md_links(ctx, text, label))
    prep, _, _ = load_prep_json(ctx, label, prep_file=prep_file)
    if isinstance(prep, dict) and prep.get("review_requires_q5_probe"):
        probs.extend(validate_forbidden_paths(text, label))
    probs.extend(validate_scope_kinds(ctx, text, label))
    probs.extend(validate_future_units(ctx, text, label))
    ops, q5_probs = validate_q5_ops(ctx, text, label, permitted=permitted)
    probs.extend(q5_probs)
    if not ops:
        noop_ok, noop_msg = allows_noop_test_gap(ctx, text, label, prep_file=prep_file)
        if not noop_ok:
            probs.append(noop_msg)
    else:
        probs.extend(validate_test_gap_closure(ctx, text, label, prep_file=prep_file))
    _, cov_probs = validate_prep_coverage(
        ctx, text, label, permitted=permitted, prep_file=prep_file, verdicts_file=verdicts_file
    )
    probs.extend(cov_probs)
    probs.extend(validate_q3_source_slices(ctx, text, label, prep=prep))
    if is_revision_plan(label):
        _, fix_probs = validate_fixes_applied(ctx, text, label, verdicts_file=verdicts_file)
        probs.extend(fix_probs)
    if is_revision_plan(label) or any(
        ln.startswith("## ") and ln[3:].strip().lower().startswith("residue grep")
        for ln in text.splitlines()
    ):
        _, r_probs = validate_residue_grep(text, label)
        probs.extend(r_probs)
    return probs
