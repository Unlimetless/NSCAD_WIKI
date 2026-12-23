#!/usr/bin/env python3
"""
Opt-in Phase 3 v2 plan schema validator (read-only, pure ASCII, stdlib).

Activated only for plans declaring `- **Plan Format:** `plan-v2-schema`` in the
first 40 lines. Legacy plans and archived histories without that marker are never
touched by these checks.

Responsibilities:
  1. Strict 4-op Q5 parser and static validator:
       - `#### OP: REPLACE`       (FILE, LINES, CURRENT, REPLACEMENT)
       - `#### OP: INSERT_AFTER`  (FILE, ANCHOR, CONTENT; optional LINES check)
       - `#### OP: APPEND`        (FILE, CONTENT)
       - `#### OP: CREATE`        (FILE, CONTENT; refuses existing files)
     Plus duplicate `#include` hygiene, `Files Permitted` completeness, and
     `nscad/CMakeLists.txt` registration for newly created test `.cpp` files.
  2. `post_edit_q5_code(text)` returning only replacement/content blocks so
     overlay TEST_CASE matching ignores `CURRENT`/`ANCHOR` blocks.
  3. Four-list `plan-prep.json` / `plan-prep-frozen.json` coverage gate:
       - List 1: Callers -> Q1
       - List 2: Existing tests -> Q3
       - List 3: Policy constants -> summary count sentence ONLY
       - List 4: Verdict hits -> line-level verdict table row (exact file:line)
     Plus `Undocumented contract: DOCUMENT|CHANGE` checks in Q2 for every
     `batch_required` item.
  4. `## Residue grep` re-verification against the plan text outside that section.
"""

from __future__ import annotations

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
            if op.current is None or op.current == "":
                probs.append(f"{where}: missing required non-empty CURRENT field")
            if op.replacement is None:
                probs.append(f"{where}: missing required REPLACEMENT field")
            if base_lines is None:
                probs.append(f"{where}: target file not found")
            elif op.lines is not None and op.current is not None and op.current != "":
                start, end = op.lines
                if start < 1 or end < start or end > len(base_lines):
                    probs.append(
                        f"{where}: LINES {start}-{end} out of range (file has {len(base_lines)} lines)"
                    )
                else:
                    actual = base_lines[start - 1:end]
                    expected = op.current.splitlines()
                    if actual != expected:
                        probs.append(
                            f"{where}: CURRENT snippet does not match base lines {start}-{end} "
                            f"(base {len(actual)} line(s) vs CURRENT {len(expected)} line(s))"
                        )
            if base_lines is not None and op.replacement is not None:
                existing = set(_extract_includes("\n".join(base_lines)))
                removed = set(_extract_includes(op.current or ""))
                kept = existing - removed
                for inc in _extract_includes(op.replacement):
                    if inc in kept:
                        probs.append(f"{where}: duplicate #include {inc} already exists in {op.file}")
            if op.file == "nscad/CMakeLists.txt" and op.replacement is not None:
                cmake_added_text.append(op.replacement)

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


def validate_prep_coverage(
    ctx: Any,
    text: str,
    label: str,
    permitted: list[str] | None = None,
    prep_file: Path | None = None,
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
    prep, _, lprobs = load_prep_json(ctx, label, prep_file=prep_file)
    if prep is None:
        return stats, lprobs

    if permitted is None:
        permitted = permitted_files_from_plan(text)

    probs: list[str] = []
    q1_sections = _q_sections_with_h2(text, "Q1")
    q2_sections = _q_sections_with_h2(text, "Q2")
    q3_sections = _q_sections_with_h2(text, "Q3")

    q1_text = "\n".join(_unfenced_text(body) for _, _, body in q1_sections)
    q3_text = "\n".join(_unfenced_text(body) for _, _, body in q3_sections)

    # List 1: Callers -> Q1
    callers_block = prep.get("callers", {})
    req_caller_names: set[str] = set()
    req_caller_files: set[str] = set()
    for fn in callers_block.get("functions", []):
        if fn.get("name"):
            req_caller_names.add(str(fn["name"]))
        for c in fn.get("direct_callers", []):
            if c.get("file"):
                req_caller_files.add(str(c["file"]))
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

    # List 2: Existing Tests -> Q3 (file names + exact call-site file:line)
    req_test_files = sorted({
        str(tf["file"])
        for tf in prep.get("existing_tests", {}).get("files", [])
        if tf.get("file")
    })
    stats["tests"] = len(req_test_files)
    for tfile in req_test_files:
        if tfile not in q3_text:
            probs.append(f"{label}: Q3 missing existing test file {tfile} from plan-prep")
    req_test_call_sites = sorted({
        (str(cs["file"]), int(cs["line"]))
        for cs in prep.get("existing_tests", {}).get("call_sites", [])
        if cs.get("file") and int(cs.get("line", 0)) > 0
    })
    stats["test_call_sites"] = len(req_test_call_sites)
    for cf, cl in req_test_call_sites:
        loc = f"{cf}:{cl}"
        if not re.search(rf"{re.escape(loc)}(?![0-9])", q3_text):
            probs.append(f"{label}: Q3 missing existing test call site {loc} from plan-prep")

    # List 3: Policy Constants -> count summary ONLY
    consts = list(prep.get("policy_constants", []))
    stats["constants"] = len(consts)
    for pc in consts:
        cname = str(pc.get("name", ""))
        if not cname:
            continue
        want = int(pc.get("tolerance_refs_count", 0))
        probs.extend(_check_policy_constant_refs(text, cname, want, label))

    # List 4: Verdict Hits -> exact line-level verdict table row
    verdict_rows = _parse_verdict_table_rows(text)
    loc_rows: dict[str, list[tuple[int, str, str]]] = {}
    for lno, raw_row, v_cell, i_cell in verdict_rows:
        for m in EXACT_NSCAD_LINE_RE.finditer(raw_row):
            loc = f"{m.group(1)}:{m.group(2)}"
            loc_rows.setdefault(loc, []).append((lno, v_cell, i_cell))

    seen_locs: set[tuple[str, int]] = set()
    for h in prep.get("verdict_hits", []):
        hf = str(h.get("file", ""))
        hl = int(h.get("line", 0))
        if hf and hl > 0:
            seen_locs.add((hf, hl))
    stats["verdict_hits"] = len(seen_locs)
    for hf, hl in sorted(seen_locs):
        loc = f"{hf}:{hl}"
        matches = loc_rows.get(loc)
        if not matches:
            probs.append(f"{label}: verdict hit {loc} has no exact line-level verdict table row")
            continue
        classified: list[tuple[int, str]] = []
        for lno, v_cell, i_cell in matches:
            tok = _classify_verdict_cell(v_cell, i_cell)
            if tok is not None:
                classified.append((lno, tok))
        if not classified:
            probs.append(
                f"{label}: verdict hit {loc} row(s) lack a valid verdict token "
                f"(line {matches[0][0]})"
            )
            continue
        if permitted is not None:
            for lno, tok in classified:
                if tok in INCLUDE_VERDICT_TOKENS and not under_permitted(hf, permitted):
                    probs.append(
                        f"{label}:{lno}: verdict hit {loc} marked {tok} but {hf} "
                        "is not in Files Permitted to Edit"
                    )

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
# Aggregator for evidence_check.py
# ---------------------------------------------------------------------------

def check_plan_v2(
    ctx: Any,
    text: str,
    label: str,
    permitted: list[str] | None = None,
    prep_file: Path | None = None,
) -> list[str]:
    """Run all opt-in `plan-v2-schema` checks on a plan."""
    probs: list[str] = []
    _, q5_probs = validate_q5_ops(ctx, text, label, permitted=permitted)
    probs.extend(q5_probs)
    _, cov_probs = validate_prep_coverage(
        ctx, text, label, permitted=permitted, prep_file=prep_file
    )
    probs.extend(cov_probs)
    if is_revision_plan(label) or any(
        ln.startswith("## ") and ln[3:].strip().lower().startswith("residue grep")
        for ln in text.splitlines()
    ):
        _, r_probs = validate_residue_grep(text, label)
        probs.extend(r_probs)
    return probs
