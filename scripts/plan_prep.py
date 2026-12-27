#!/usr/bin/env python3
"""
Read-only deterministic Phase 3 plan prep generator (0 tokens).

Produces plan-prep.json and plan-prep.md inside --out-dir without editing
nscad/, actions/, audits/, wiki/, or any existing plan folder.

Four separate coverage lists (per Phase 3 v2 contract):
  1. callers: AST direct callers + owner-aware text call sites in nscad/src
     and nscad/include (changed functions only) -> Q1 list.
  2. existing_tests: ALWAYS ON (independent of LES-POLICY-011), combining AST
     direct_tests and owner-aware call refs in nscad/tests/ (changed functions
     only) -> Q3 list.
  3. policy_constants vs helper_symbols:
     - policy constants (policy::* constants in codebase_index.json): tolerance
       usage count + src/include ref list (query_index.py --tolerance <CONST>)
       and separate nscad/tests/ grep -> summary count sentence ONLY (never
       dumped into verdict_hits).
     - helper symbols (e.g. policy::is_zero, detail::*): comment/string-stripped
       grep over nscad/src, nscad/include, nscad/tests -> verdict_hits.
  4. lesson_sweeps (exact 5 + 5 category partition from lessons.md):
     - Selected strictly from batch ACT rows and matched verdict.md ## Item N
       blocks (never passes/lessons APPLIES=YES).
     - Unknown or missing lesson category raises Refused (exit 1).
     - Sweep hits ALWAYS scan nscad/src, nscad/include, and nscad/tests ->
       verdict_hits.

Every hit in verdict_hits is annotated with owning_unit (using scoped
functions lists in audits/units.json for shared files such as Geometry.cpp)
and existing_open_acts from actions/backlog.md.

Usage:
  python3 scripts/plan_prep.py --unit <slug> --batch <N> --out-dir <dir>
      [--root DIR] [--act-ids ID1,ID2,...]

Exit codes: 0 ok, 1 refused, 2 usage or catalog error.
"""

from __future__ import annotations

import argparse
import json
import re
import shlex
import sys
from pathlib import Path
from typing import Any

sys.path.insert(0, str(Path(__file__).resolve().parent))

import audit_stage  # noqa: E402
import build_index  # noqa: E402
import evidence_check as evc  # noqa: E402
import nscad_wiki_lib as lib  # noqa: E402
import plan_batches  # noqa: E402

SWEEP_CATEGORIES: frozenset[str] = frozenset({
    "API_CONTRACT",
    "TRIG_REDUCTION",
    "NUMERIC_POLICY",
    "CALLSITE_SWEEP",
    "CPP_BOUNDARY",
})

REF_ONLY_CATEGORIES: frozenset[str] = frozenset({
    "DETERMINISM",
    "AUDIT_PROCESS",
    "TEST_HYGIENE",
    "DOC_ACCURACY",
    "HEADER_HYGIENE",
})

ALL_CATEGORIES: frozenset[str] = SWEEP_CATEGORIES | REF_ONLY_CATEGORIES

SCAN_TREES: tuple[str, ...] = ("nscad/src", "nscad/include", "nscad/tests")
CODE_EXTS: frozenset[str] = frozenset({".cpp", ".hpp", ".h", ".c", ".cc"})
PROXIMITY_LINES = 30

ITEM_HEADING_RE = re.compile(r"^##\s+Item\s+(\d+)\b(?:\s*-\s*(.*))?\s*$")
ITEM_VERDICT_RE = re.compile(r"^\*\*Verdict:\*\*\s*([A-Z_]+)\b")
LES_ID_RE = re.compile(r"\bLES-[A-Z]+-[0-9]+\b")
LESSON_CAT_RE = re.compile(r"^-\s*\*\*Category\*\*:\s*`([^`]+)`")
LESSON_ANTI_RE = re.compile(r"^-\s*\*\*Anti-Pattern\*\*:\s*(.*)$")
LESSON_RULE_RE = re.compile(r"^-\s*\*\*Verified Rule\*\*:\s*(.*)$")
LESSON_PRINCIPLE_RE = re.compile(r"^-\s*\*\*Principle\*\*:\s*(.*)$")
LESSON_SWEEP_RE = re.compile(r"^-\s*\*\*Sweep\*\*:\s*(.*)$")
LESSON_APPLIES_RE = re.compile(r"^-\s*\*\*Applies To\*\*:\s*(.*)$")
LESSON_ANY_FIELD_RE = re.compile(r"^-\s*\*\*[^*]+\*\*:")
DECISION_RE = re.compile(r"\bDecision:\s*(.+)$")
BACKTICK_RE = re.compile(r"`([^`]+)`")
QUAL_HELPER_RE = re.compile(r"\b(policy|detail)::([A-Za-z_][A-Za-z0-9_]*)\b")
TARGET_SPAN_RE = re.compile(
    r"(nscad/[A-Za-z0-9_./+-]+\.(?:hpp|h|cpp|c|cc)):(\d+)(?:-(\d+))?"
)


class Refused(Exception):
    pass


# ---------------------------------------------------------------------------
# Verdict parsing
# ---------------------------------------------------------------------------

def parse_verdict_items(text: str) -> dict[int, dict[str, Any]]:
    """Parse ## Item N sections from verdict.md."""
    items: dict[int, dict[str, Any]] = {}
    cur_num: int | None = None
    cur_title = ""
    cur_lines: list[str] = []

    def flush() -> None:
        nonlocal cur_num, cur_title, cur_lines
        if cur_num is None:
            return
        body = "\n".join(cur_lines)
        verdict = ""
        for ln in cur_lines:
            vm = ITEM_VERDICT_RE.match(ln.strip())
            if vm:
                verdict = vm.group(1)
                break
        les_ids = sorted(set(LES_ID_RE.findall(body)))
        items[cur_num] = {
            "number": cur_num,
            "title": cur_title.strip(),
            "verdict": verdict,
            "body": body,
            "has_undocumented_contract": "undocumented contract" in body.lower(),
            "les_ids": les_ids,
        }
        cur_num = None
        cur_title = ""
        cur_lines = []

    for ln in text.splitlines():
        if ln.startswith("## "):
            flush()
            hm = ITEM_HEADING_RE.match(ln)
            if hm:
                cur_num = int(hm.group(1))
                cur_title = hm.group(2) or ""
                cur_lines = []
            continue
        if cur_num is not None:
            cur_lines.append(ln)
    flush()
    return items


# ---------------------------------------------------------------------------
# Lessons parsing (strict 5 + 5 partition)
# ---------------------------------------------------------------------------

def parse_lessons(lessons_text: str) -> dict[str, dict[str, Any]]:
    """Parse every ### LES-* record and validate its Category against ALL_CATEGORIES."""
    records: dict[str, dict[str, Any]] = {}
    for lid, body in audit_stage.lesson_blocks(lessons_text):
        lines = body.splitlines()
        title = lines[0].lstrip("#").strip() if lines else lid
        if " - " in title:
            title = title.split(" - ", 1)[1].strip()
        category = ""
        anti_pattern = ""
        verified_rule = ""
        principle = ""
        sweep = ""
        applies_to = ""
        fields = {
            "anti_pattern": [],
            "verified_rule": [],
            "principle": [],
            "sweep": [],
            "applies_to": [],
        }
        cur_field: str | None = None
        for ln in lines[1:]:
            s = ln.strip()
            cm = LESSON_CAT_RE.match(s)
            if cm:
                category = cm.group(1).strip()
                cur_field = None
                continue
            am = LESSON_ANTI_RE.match(s)
            if am:
                cur_field = "anti_pattern"
                if am.group(1).strip():
                    fields[cur_field].append(am.group(1).strip())
                continue
            rm = LESSON_RULE_RE.match(s)
            if rm:
                cur_field = "verified_rule"
                if rm.group(1).strip():
                    fields[cur_field].append(rm.group(1).strip())
                continue
            pm = LESSON_PRINCIPLE_RE.match(s)
            if pm:
                cur_field = "principle"
                if pm.group(1).strip():
                    fields[cur_field].append(pm.group(1).strip())
                continue
            sm = LESSON_SWEEP_RE.match(s)
            if sm:
                cur_field = "sweep"
                if sm.group(1).strip():
                    fields[cur_field].append(sm.group(1).strip())
                continue
            apm = LESSON_APPLIES_RE.match(s)
            if apm:
                cur_field = "applies_to"
                if apm.group(1).strip():
                    fields[cur_field].append(apm.group(1).strip())
                continue
            if LESSON_ANY_FIELD_RE.match(s):
                cur_field = None
                continue
            if cur_field and s:
                fields[cur_field].append(s)
        anti_pattern = " ".join(fields["anti_pattern"]).strip()
        verified_rule = " ".join(fields["verified_rule"]).strip()
        principle = " ".join(fields["principle"]).strip()
        sweep = " ".join(fields["sweep"]).strip()
        applies_to = " ".join(fields["applies_to"]).strip()
        if not category:
            raise Refused(f"lessons.md: {lid} is missing a Category field")
        if category not in ALL_CATEGORIES:
            raise Refused(
                f"lessons.md: {lid} has unknown Category {category!r}; "
                f"expected one of {sorted(ALL_CATEGORIES)}"
            )
        records[lid] = {
            "id": lid,
            "title": title,
            "category": category,
            "anti_pattern": anti_pattern,
            "verified_rule": verified_rule,
            "principle": principle,
            "sweep": sweep,
            "applies_to": applies_to,
        }
    return records


def bre_to_ere(pattern: str) -> str:
    """Convert POSIX BRE grep patterns to Python ERE regex syntax."""
    out: list[str] = []
    i = 0
    n = len(pattern)
    in_class = False
    while i < n:
        ch = pattern[i]
        if in_class:
            out.append(ch)
            if ch == "\\" and i + 1 < n:
                out.append(pattern[i + 1])
                i += 2
                continue
            if ch == "]":
                in_class = False
            i += 1
            continue
        if ch == "[":
            in_class = True
            out.append(ch)
            i += 1
            if i < n and pattern[i] == "^":
                out.append("^")
                i += 1
            if i < n and pattern[i] == "]":
                out.append("]")
                i += 1
            continue
        if ch == "\\" and i + 1 < n:
            nxt = pattern[i + 1]
            if nxt in ("(", ")", "|", "+", "?", "{", "}"):
                out.append(nxt)
            else:
                out.append("\\")
                out.append(nxt)
            i += 2
            continue
        if ch in ("(", ")", "|", "+", "?", "{", "}"):
            out.append("\\")
            out.append(ch)
            i += 1
            continue
        out.append(ch)
        i += 1
    return "".join(out)


def extract_grep_specs(sweep_text: str) -> list[dict[str, Any]]:
    """Extract backticked grep regex specs from a lesson Sweep field."""
    specs: list[dict[str, Any]] = []
    for raw_cmd in BACKTICK_RE.findall(sweep_text):
        cmd = raw_cmd.strip()
        if not cmd.startswith("grep "):
            continue
        try:
            tokens = shlex.split(cmd)
        except ValueError:
            continue
        if len(tokens) < 3 or tokens[0] != "grep":
            continue
        flags = ""
        idx = 1
        while idx < len(tokens) and tokens[idx].startswith("-") and tokens[idx] != "--":
            flags += tokens[idx][1:]
            idx += 1
        if idx < len(tokens) and tokens[idx] == "--":
            idx += 1
        if idx >= len(tokens):
            continue
        pattern = tokens[idx]
        if not pattern:
            continue
        is_fixed = "F" in flags
        is_ere = "E" in flags
        is_icase = "i" in flags
        specs.append({
            "original_cmd": cmd,
            "pattern": pattern,
            "fixed": is_fixed,
            "ere": is_ere,
            "icase": is_icase,
        })
    return specs


def compile_grep_spec(spec: dict[str, Any]) -> re.Pattern[str]:
    flags = re.IGNORECASE if spec.get("icase") else 0
    pat = spec["pattern"]
    if spec.get("fixed"):
        return re.compile(re.escape(pat), flags)
    if not spec.get("ere"):
        pat = bre_to_ere(pat)
    return re.compile(pat, flags)


def format_grep_cmd(spec: dict[str, Any], trees: tuple[str, ...] = SCAN_TREES) -> str:
    opt = "-Fn" if spec.get("fixed") else "-En"
    if spec.get("icase"):
        opt = opt + "i"
    pat = spec["pattern"] if spec.get("fixed") or spec.get("ere") else bre_to_ere(spec["pattern"])
    return f"grep {opt} {shlex.quote(pat)} " + " ".join(trees)


def iter_tree_files(root: Path, trees: tuple[str, ...] = SCAN_TREES) -> list[tuple[str, Path]]:
    out: list[tuple[str, Path]] = []
    for tree in trees:
        base = root / tree
        if not base.is_dir():
            continue
        for p in sorted(base.rglob("*")):
            if not p.is_file() or p.suffix not in CODE_EXTS:
                continue
            rel = "nscad/" + p.relative_to(root / "nscad").as_posix()
            out.append((rel, p))
    return out


# ---------------------------------------------------------------------------
# Symbol / owning-unit / OPEN ACT helpers
# ---------------------------------------------------------------------------

def canonical_defs(index_data: dict[str, Any]) -> dict[str, dict[str, Any]]:
    """Map plan_batches symbol_id -> preferred definition dict in src/include."""
    best: dict[str, dict[str, Any]] = {}
    for f in index_data.get("functions", []):
        if f.get("layer") not in ("src", "include"):
            continue
        sid = plan_batches.symbol_id(f)
        cur = best.get(sid)
        if cur is None:
            best[sid] = f
            continue
        if f.get("is_definition") and not cur.get("is_definition"):
            best[sid] = f
        elif bool(f.get("is_definition")) == bool(cur.get("is_definition")):
            if (str(f.get("layer")), str(f.get("file")), int(f.get("line", 0))) < (
                str(cur.get("layer")), str(cur.get("file")), int(cur.get("line", 0))
            ):
                best[sid] = f
    return best


def function_call_pattern(fn: dict[str, Any]) -> re.Pattern[str] | None:
    name = str(fn.get("name", ""))
    if len(name) < 3 or name.startswith(("~", "operator")):
        return None
    esc = re.escape(name)
    kind = fn.get("kind")
    is_static = fn.get("is_static_method")
    owner = str(fn.get("owner_type") or "")
    owner_short = owner.split("::")[-1] if owner else ""
    if kind == "CXXMethodDecl" and is_static is True and owner_short:
        pat = rf"(?:(?<![A-Za-z0-9_]){re.escape(owner_short)}\s*::\s*|(?<![A-Za-z0-9_.>:])){esc}\s*\("
    elif kind == "CXXMethodDecl" and is_static is False and owner_short:
        pat = rf"(?:(?:\.|->)\s*|{re.escape(owner_short)}\s*::\s*){esc}\s*\("
    else:
        qn = str(fn.get("qualified_name", "") or "")
        ns_parts = [p for p in qn.split("::")[:-1] if p and p != "(anon)"]
        if ns_parts:
            suffixes = [r"\s*::\s*".join(re.escape(p) for p in ns_parts[i:]) for i in range(len(ns_parts))]
            pat = (
                rf"(?:(?<![A-Za-z0-9_.>:])|"
                rf"(?<![A-Za-z0-9_])(?:{'|'.join(suffixes)})\s*::\s*){esc}\s*\("
            )
        else:
            pat = rf"(?<![A-Za-z0-9_.>:]){esc}\s*\("
    return re.compile(pat)


_HEADER_DECLS_CACHE: dict[str, tuple[set[tuple[str, str]], set[tuple[str, str]], set[str], set[str]]] = {}


def header_symbol_sets(
    root: Path,
    index_data: dict[str, Any],
) -> tuple[set[tuple[str, str]], set[tuple[str, str]], set[str], set[str]]:
    """Return (all_hdr_methods, pub_inc_methods, all_hdr_qnames, pub_inc_qnames) declared in .hpp/.h headers."""
    cache_key = str(root.resolve())
    if cache_key in _HEADER_DECLS_CACHE:
        return _HEADER_DECLS_CACHE[cache_key]

    all_methods: set[tuple[str, str]] = set()
    pub_methods: set[tuple[str, str]] = set()
    all_qnames: set[str] = set()
    pub_qnames: set[str] = set()

    for tree, is_pub in (("nscad/include", True), ("nscad/src", False)):
        base = root / tree
        if not base.is_dir():
            continue
        for p in sorted(base.rglob("*")):
            if not p.is_file() or p.suffix not in (".hpp", ".h"):
                continue
            try:
                src = p.read_text(encoding="utf-8", errors="replace")
            except OSError:
                continue
            for pf in lib.parse_cpp_functions(src, include_decls=True):
                short = str(pf.get("short_name", "") or "")
                if not short:
                    continue
                cls_parts = list(pf.get("class_parts", []))
                owner_qual = str(pf.get("owner_qual", "") or "")
                owner_short = (
                    cls_parts[-1]
                    if cls_parts
                    else (owner_qual.rsplit("::", 1)[-1] if owner_qual else "")
                )
                if owner_short:
                    all_methods.add((owner_short, short))
                    if is_pub:
                        pub_methods.add((owner_short, short))
                for qcand in lib._candidate_qualified_names(pf):
                    all_qnames.add(qcand)
                    if is_pub:
                        pub_qnames.add(qcand)

    # Also include any header-defined symbol directly from codebase_index.json
    for f in index_data.get("functions", []):
        rel = str(f.get("file", ""))
        if not rel.endswith((".hpp", ".h")):
            continue
        is_pub = rel.startswith("include/")
        qn = str(f.get("qualified_name", "") or "")
        if qn and "(anon)" not in qn:
            all_qnames.add(qn)
            if is_pub:
                pub_qnames.add(qn)
        ow = evc._resolve_fn_owner_short(f)
        nm = str(f.get("name", "") or "")
        if ow and nm:
            all_methods.add((ow, nm))
            if is_pub:
                pub_methods.add((ow, nm))

    res = (all_methods, pub_methods, all_qnames, pub_qnames)
    _HEADER_DECLS_CACHE[cache_key] = res
    return res


def _fn_in_header_set(
    fn: dict[str, Any],
    methods: set[tuple[str, str]],
    qnames: set[str],
) -> bool:
    qn = str(fn.get("qualified_name", "") or "")
    if qn in qnames:
        return True
    ow = evc._resolve_fn_owner_short(fn)
    nm = str(fn.get("name", "") or "")
    if ow and nm and (ow, nm) in methods:
        return True
    return False


def is_probe_callable_fn(
    fn: dict[str, Any],
    hdr_sets: tuple[set[tuple[str, str]], set[tuple[str, str]], set[str], set[str]],
) -> bool:
    """True when a probe driver can directly declare/call `fn` without internal-linkage hacks."""
    qn = str(fn.get("qualified_name", "") or "")
    owner = str(fn.get("owner_type", "") or "")
    if "(anon)" in qn or "(anon)" in owner:
        return False
    rel = str(fn.get("file", ""))
    if rel.endswith((".hpp", ".h")):
        return True
    all_methods, _, all_qnames, _ = hdr_sets
    if not all_methods and not all_qnames:
        # Minimal synthetic test repo with zero header declarations
        return True
    return _fn_in_header_set(fn, all_methods, all_qnames)


def _compact_entry_fn(fn: dict[str, Any]) -> dict[str, Any]:
    return {
        "qualified_name": str(fn.get("qualified_name", "")),
        "name": str(fn.get("name", "")),
        "file": "nscad/" + str(fn.get("file", "")),
        "line": int(fn.get("line", 0)),
        "signature": str(fn.get("signature", "")),
        "kind": str(fn.get("kind", "") or ""),
        "is_static_method": bool(fn.get("is_static_method", False)),
        "owner_type": str(fn.get("owner_type", "") or ""),
    }


def resolve_probe_entry_functions(
    fn: dict[str, Any],
    kmap: dict[str, dict[str, Any]],
    hdr_sets: tuple[set[tuple[str, str]], set[tuple[str, str]], set[str], set[str]],
) -> tuple[bool, list[dict[str, Any]]]:
    """Return (internal_linkage, probe_entry_functions) via upward AST caller BFS; fail-closed if empty."""
    if is_probe_callable_fn(fn, hdr_sets):
        return False, []
    _, pub_methods, _, pub_qnames = hdr_sets
    visited: set[str] = {str(fn.get("key", ""))}
    queue: list[str] = [str(ck) for ck in fn.get("callers", [])]
    entries_by_key: dict[str, dict[str, Any]] = {}
    while queue:
        ck = queue.pop(0)
        if not ck or ck in visited:
            continue
        visited.add(ck)
        cf = kmap.get(ck)
        if cf is None:
            continue
        if is_probe_callable_fn(cf, hdr_sets):
            ent = _compact_entry_fn(cf)
            if evc._changed_fn_call_metadata_problem(ent) is None:
                entries_by_key[ck] = ent
            rel = str(cf.get("file", ""))
            is_public_inc = rel.startswith("include/") or _fn_in_header_set(cf, pub_methods, pub_qnames)
            if is_public_inc:
                continue
        for up in cf.get("callers", []):
            ups = str(up)
            if ups and ups not in visited:
                queue.append(ups)
    entries = sorted(
        entries_by_key.values(),
        key=lambda e: (e["file"], int(e["line"]), e["qualified_name"]),
    )
    if not entries:
        raise Refused(
            f"internal/headerless changed function {fn.get('qualified_name')!r} at "
            f"nscad/{fn.get('file')}:{fn.get('line')} has no reachable probe-callable entry "
            "function in AST callers"
        )
    return True, entries


def enclosing_function_at(
    index_data: dict[str, Any],
    file_rel: str,
    line: int,
) -> dict[str, Any] | None:
    best: dict[str, Any] | None = None
    for f in index_data.get("functions", []):
        if f.get("layer") not in ("src", "include"):
            continue
        if "nscad/" + str(f.get("file", "")) != file_rel:
            continue
        fl = int(f.get("line", 0))
        if fl <= line and (
            best is None
            or fl > int(best.get("line", 0))
            or (fl == int(best.get("line", 0)) and f.get("is_definition") and not best.get("is_definition"))
        ):
            best = f
    return best


def _fn_matches_unit_entry(fn: dict[str, Any], entry: str) -> bool:
    return lib.unit_entry_matches_func(fn, entry)


def owning_unit_for(
    file_rel: str,
    line: int,
    units: dict[str, Any],
    index_data: dict[str, Any],
) -> dict[str, Any]:
    if file_rel.startswith("nscad/tests/"):
        return {"unit": "tests", "status": "TEST"}
    candidates = [
        u for u in lib.all_units(units)
        if file_rel in list(u.get("files", []))
    ]
    if not candidates:
        return {"unit": "unassigned", "status": "UNKNOWN"}
    if len(candidates) == 1:
        u = candidates[0]
        return {"unit": str(u.get("id")), "status": str(u.get("status", "UNKNOWN"))}
    fn = enclosing_function_at(index_data, file_rel, line)
    if fn is not None:
        file_funcs = [
            f for f in index_data.get("functions", [])
            if f.get("layer") in ("src", "include") and "nscad/" + str(f.get("file", "")) == file_rel
        ]
        matched: list[dict[str, Any]] = []
        ambiguous = False
        for u in candidates:
            fl = u.get("functions")
            if not isinstance(fl, list):
                continue
            for entry in fl:
                entry_s = str(entry)
                if not _fn_matches_unit_entry(fn, entry_s):
                    continue
                sids = {lib.symbol_id(f) for f in file_funcs if _fn_matches_unit_entry(f, entry_s)}
                if len(sids) > 1:
                    ambiguous = True
                    break
                if u not in matched:
                    matched.append(u)
            if ambiguous:
                break
        if not ambiguous and len(matched) == 1:
            u = matched[0]
            return {
                "unit": str(u.get("id")),
                "status": str(u.get("status", "UNKNOWN")),
                "enclosing_function": str(fn.get("qualified_name", "")),
            }
    return {
        "unit": ",".join(str(u.get("id")) for u in candidates),
        "status": "AMBIGUOUS",
        "enclosing_function": str(fn.get("qualified_name", "")) if fn else "",
    }


def open_acts_for_hit(
    file_rel: str,
    line: int,
    open_rows: list[lib.Item],
    index_data: dict[str, Any],
) -> list[str]:
    hit_fn = enclosing_function_at(index_data, file_rel, line)
    hit_sid = lib.symbol_id(hit_fn) if hit_fn else ""
    matched: list[str] = []
    for row in open_rows:
        t = row.target.replace(lib.BT, " ")
        span_matches = [m for m in TARGET_SPAN_RE.finditer(t) if m.group(1) == file_rel]
        if span_matches:
            for m in span_matches:
                start = int(m.group(2))
                end = int(m.group(3)) if m.group(3) else start
                if start - PROXIMITY_LINES <= line <= end + PROXIMITY_LINES:
                    if row.act_id not in matched:
                        matched.append(row.act_id)
                    break
                if hit_sid:
                    row_fn = enclosing_function_at(index_data, file_rel, start)
                    if row_fn and lib.symbol_id(row_fn) == hit_sid:
                        if row.act_id not in matched:
                            matched.append(row.act_id)
                        break
        elif file_rel in lib.file_refs(row.target):
            if row.act_id not in matched:
                matched.append(row.act_id)
    return sorted(matched)


def extract_decision(summary: str) -> str:
    m = DECISION_RE.search(summary)
    return m.group(1).strip() if m else ""


def act_prefix_for_unit(card: str, batch_ids: list[str]) -> str:
    for aid in batch_ids:
        m = re.match(r"^(ACT-[A-Z0-9]+(?:-[A-Z0-9]+)*)-\d+$", aid)
        if m:
            return m.group(1)
    stem = Path(card).stem
    mod = (stem[4:] if stem.startswith("mod-") else stem).upper().replace("_", "-")
    return f"ACT-{mod}"


def next_proposed_for_prefix(items: list[lib.Item], prefix: str) -> str:
    pat = re.compile(r"^" + re.escape(prefix) + r"-(\d+)$")
    top = 0
    for it in items:
        m = pat.match(it.act_id)
        if m:
            top = max(top, int(m.group(1)))
    return f"PROPOSED:{prefix}-{top + 1:03d}"


# ---------------------------------------------------------------------------
# Scanning helpers
# ---------------------------------------------------------------------------

def _scan_owner_typed_call_sites(
    root: Path,
    typed_fns: list[dict[str, Any]],
    trees: tuple[str, ...],
    def_locs: set[tuple[str, int]],
    exclude_defs: bool,
    kmap: dict[str, dict[str, Any]] | None = None,
) -> list[dict[str, Any]]:
    """Scan src/include/tests for member operators and short-named (<3 char) member methods
    using AST callers + per-block Owner-typed receivers (avoids std::vector::at / [] noise)."""
    entries: list[tuple[dict[str, Any], str, str, set[str] | None]] = []
    for fn in typed_fns:
        fname = str(fn.get("name", ""))
        owner_short = evc._resolve_fn_owner_short(fn)
        if not owner_short or not fname:
            continue
        caller_files: set[str] | None = None
        if kmap is not None and fn.get("callers"):
            caller_files = {
                "nscad/" + str(kmap[str(ck)].get("file", ""))
                for ck in fn.get("callers", [])
                if str(ck) in kmap and kmap[str(ck)].get("file")
            }
        entries.append((fn, owner_short, fname, caller_files))
    if not entries:
        return []

    sites: list[dict[str, Any]] = []
    for rel, path in iter_tree_files(root, trees):
        is_test = rel.startswith("nscad/tests/")
        active = [
            (fn, owner_short, fname)
            for fn, owner_short, fname, cfiles in entries
            if is_test or cfiles is None or rel in cfiles
        ]
        if not active:
            continue
        raw = path.read_text(encoding="utf-8", errors="replace")
        # Quick pre-filter: file must mention owner_short (or explicit operator token)
        active = [
            (fn, owner_short, fname)
            for fn, owner_short, fname in active
            if owner_short in raw
            or (
                fname.startswith("operator")
                and (
                    f"operator{fname[len('operator'):].strip()}" in raw
                    or f"operator {fname[len('operator'):].strip()}" in raw
                )
            )
        ]
        if not active:
            continue
        raw_lines = raw.splitlines()
        clean = build_index.strip_cpp_comments_and_strings(raw)
        clean_lines = clean.splitlines()
        blocks = evc._top_level_code_blocks(clean)
        line_matches: dict[int, set[str]] = {}
        for fn, owner_short, fname in active:
            qn = str(fn.get("qualified_name", ""))
            is_op = fname.startswith("operator")
            op_sym = fname[len("operator"):].strip() if is_op else ""
            for s_ln, e_ln, btxt in blocks:
                if owner_short not in btxt and not (
                    is_op and (f"operator{op_sym}" in btxt or f"operator {op_sym}" in btxt)
                ):
                    continue
                direct, smart, seq = evc._collect_owner_typed_vars(btxt, owner_short)
                for lno in range(s_ln, min(e_ln, len(clean_lines)) + 1):
                    if exclude_defs and (rel, lno) in def_locs:
                        continue
                    cln = clean_lines[lno - 1]
                    if evc._line_invokes_member_fn(cln, owner_short, fname, direct, smart, seq):
                        line_matches.setdefault(lno, set()).add(qn)
        for lno in sorted(line_matches):
            snippet = raw_lines[lno - 1].strip() if lno - 1 < len(raw_lines) else clean_lines[lno - 1].strip()
            sites.append({
                "file": rel,
                "line": lno,
                "functions": sorted(line_matches[lno]),
                "snippet": snippet,
            })
    return sites


def scan_call_sites(
    root: Path,
    changed_fns: list[dict[str, Any]],
    trees: tuple[str, ...],
    exclude_defs: bool = True,
    kmap: dict[str, dict[str, Any]] | None = None,
) -> list[dict[str, Any]]:
    compiled: list[tuple[dict[str, Any], re.Pattern[str]]] = []
    owner_typed_fns: list[dict[str, Any]] = []
    for fn in changed_fns:
        fname = str(fn.get("name", ""))
        if fname.startswith("operator") or (
            len(fname) < 3
            and fn.get("kind") == "CXXMethodDecl"
            and fn.get("is_static_method") is False
            and evc._resolve_fn_owner_short(fn)
        ):
            owner_typed_fns.append(fn)
            continue
        pat = function_call_pattern(fn)
        if pat is not None:
            compiled.append((fn, pat))
    if not compiled and not owner_typed_fns:
        return []
    def_locs = {
        ("nscad/" + str(fn.get("file", "")), int(fn.get("line", 0)))
        for fn in changed_fns
    }
    by_loc: dict[tuple[str, int], dict[str, Any]] = {}
    if compiled:
        for rel, path in iter_tree_files(root, trees):
            raw = path.read_text(encoding="utf-8", errors="replace")
            raw_lines = raw.splitlines()
            clean_lines = build_index.strip_cpp_comments_and_strings(raw).splitlines()
            for lno, cln in enumerate(clean_lines, start=1):
                if exclude_defs and (rel, lno) in def_locs:
                    continue
                matched_names = sorted({
                    str(fn.get("qualified_name", ""))
                    for fn, pat in compiled
                    if pat.search(cln)
                })
                if matched_names:
                    snippet = raw_lines[lno - 1].strip() if lno - 1 < len(raw_lines) else cln.strip()
                    by_loc[(rel, lno)] = {
                        "file": rel,
                        "line": lno,
                        "functions": matched_names,
                        "snippet": snippet,
                    }
    if owner_typed_fns:
        for s in _scan_owner_typed_call_sites(root, owner_typed_fns, trees, def_locs, exclude_defs, kmap=kmap):
            loc = (s["file"], int(s["line"]))
            if loc in by_loc:
                by_loc[loc]["functions"] = sorted(set(by_loc[loc]["functions"]) | set(s["functions"]))
            else:
                by_loc[loc] = s
    return [by_loc[k] for k in sorted(by_loc)]


def scan_constant_in_tests(root: Path, const_name: str) -> list[dict[str, Any]]:
    pat = re.compile(rf"(?<![A-Za-z0-9_]){re.escape(const_name)}(?![A-Za-z0-9_])")
    hits: list[dict[str, Any]] = []
    for rel, path in iter_tree_files(root, ("nscad/tests",)):
        raw = path.read_text(encoding="utf-8", errors="replace")
        raw_lines = raw.splitlines()
        clean_lines = build_index.strip_cpp_comments_and_strings(raw).splitlines()
        for lno, cln in enumerate(clean_lines, start=1):
            if pat.search(cln):
                snippet = raw_lines[lno - 1].strip() if lno - 1 < len(raw_lines) else cln.strip()
                hits.append({"file": rel, "line": lno, "snippet": snippet})
    return hits


def scan_helper_symbol(root: Path, name: str) -> list[dict[str, Any]]:
    pat = re.compile(rf"(?<![A-Za-z0-9_]){re.escape(name)}\s*\(")
    hits: list[dict[str, Any]] = []
    for rel, path in iter_tree_files(root, SCAN_TREES):
        raw = path.read_text(encoding="utf-8", errors="replace")
        raw_lines = raw.splitlines()
        clean_lines = build_index.strip_cpp_comments_and_strings(raw).splitlines()
        for lno, cln in enumerate(clean_lines, start=1):
            if pat.search(cln):
                snippet = raw_lines[lno - 1].strip() if lno - 1 < len(raw_lines) else cln.strip()
                hits.append({"file": rel, "line": lno, "snippet": snippet})
    return hits


def scan_grep_spec(root: Path, spec: dict[str, Any]) -> list[dict[str, Any]]:
    rx = compile_grep_spec(spec)
    hits: list[dict[str, Any]] = []
    for rel, path in iter_tree_files(root, SCAN_TREES):
        raw = path.read_text(encoding="utf-8", errors="replace")
        raw_lines = raw.splitlines()
        clean_lines = build_index.strip_cpp_comments_and_strings(raw).splitlines()
        for lno, cln in enumerate(clean_lines, start=1):
            if rx.search(cln):
                snippet = raw_lines[lno - 1].strip() if lno - 1 < len(raw_lines) else cln.strip()
                hits.append({"file": rel, "line": lno, "snippet": snippet})
    return hits


def scan_transitive_frozen_bits_tests(
    root: Path,
    changed_fns: list[dict[str, Any]],
    already_files: set[str],
) -> list[tuple[str, str]]:
    """Find transitive test files whose code references literal 'FrozenBits'."""
    candidates: set[str] = set()
    for fn in changed_fns:
        for t in fn.get("transitive_tests", []):
            rel = str(t).strip()
            if not rel:
                continue
            if not rel.startswith("nscad/"):
                rel = "nscad/" + rel.lstrip("/")
            if rel not in already_files:
                candidates.add(rel)
    added: list[tuple[str, str]] = []
    for rel in sorted(candidates):
        path = root / rel
        if not path.is_file():
            continue
        raw = path.read_text(encoding="utf-8", errors="replace")
        clean = build_index.strip_cpp_comments_and_strings(raw)
        if "FrozenBits" in clean:
            added.append((rel, "transitive FrozenBits pin"))
    return added


def deduplicate_verdict_hits(hits: list[dict[str, Any]]) -> list[dict[str, Any]]:
    """Merge verdict_hits sharing the same (file, line), preserving all sources and commands."""
    grouped: dict[tuple[str, int], dict[str, Any]] = {}
    for h in hits:
        file_rel = str(h["file"])
        line = int(h["line"])
        key = (file_rel, line)

        sources: list[str] = []
        raw_sources = h.get("sources")
        if isinstance(raw_sources, list):
            sources.extend(str(s) for s in raw_sources if s)
        single_source = h.get("source")
        if single_source:
            sources.append(str(single_source))

        commands: list[str] = []
        raw_commands = h.get("commands")
        if isinstance(raw_commands, list):
            commands.extend(str(c) for c in raw_commands if c)
        single_command = h.get("command")
        if single_command:
            commands.append(str(single_command))

        open_acts = [str(a) for a in h.get("existing_open_acts", []) if a]
        owner = dict(h.get("owning_unit") or {"unit": "unknown", "status": "UNKNOWN"})
        snippet = str(h.get("snippet", ""))

        existing = grouped.get(key)
        if existing is None:
            grouped[key] = {
                "sources": set(sources),
                "commands": set(commands),
                "existing_open_acts": set(open_acts),
                "owning_unit": owner,
                "snippet": snippet,
            }
        else:
            existing["sources"].update(sources)
            existing["commands"].update(commands)
            existing["existing_open_acts"].update(open_acts)
            if (
                existing["owning_unit"].get("unit") == "unknown"
                and owner.get("unit") != "unknown"
            ):
                existing["owning_unit"] = owner
            if not existing["snippet"] and snippet:
                existing["snippet"] = snippet

    out: list[dict[str, Any]] = []
    for file_rel, line in sorted(grouped):
        g = grouped[(file_rel, line)]
        sources_sorted = sorted(g["sources"])
        commands_sorted = sorted(g["commands"])
        out.append({
            "source": sources_sorted[0] if sources_sorted else "",
            "sources": sources_sorted,
            "command": commands_sorted[0] if commands_sorted else "",
            "commands": commands_sorted,
            "file": file_rel,
            "line": line,
            "owning_unit": g["owning_unit"],
            "existing_open_acts": sorted(g["existing_open_acts"]),
            "snippet": g["snippet"],
        })
    return out


# ---------------------------------------------------------------------------
# Main builder
# ---------------------------------------------------------------------------

def _resolve_function_span(
    root: Path,
    rel: str,
    start: int,
    parsed_cache: dict[str, list[dict[str, Any]]],
) -> tuple[int, int] | None:
    """Return (start_line, end_line) of the narrowest C++ definition covering rel:start, or None."""
    if start <= 0:
        return None
    if rel not in parsed_cache:
        fpath = root / rel
        parsed_cache[rel] = lib.parse_cpp_functions(lib.read_text(fpath)) if fpath.is_file() else []
    matches = [
        f for f in parsed_cache[rel]
        if f.get("is_definition") and int(f["start_line"]) <= start <= int(f["end_line"])
    ]
    if not matches:
        return None
    matches.sort(
        key=lambda f: (int(f["end_line"]) - int(f["start_line"]), abs(int(f["start_line"]) - start))
    )
    best = matches[0]
    return int(best["start_line"]), int(best["end_line"])


def _resolve_function_end_line(
    root: Path,
    fn: dict[str, Any],
    parsed_cache: dict[str, list[dict[str, Any]]],
) -> int:
    """Return the 1-based closing '}' line of fn in the current tree; fail closed if unresolvable."""
    rel = "nscad/" + str(fn.get("file", ""))
    start = int(fn.get("line", 0))
    qn = str(fn.get("qualified_name") or fn.get("name") or "<unknown>")
    span = _resolve_function_span(root, rel, start, parsed_cache)
    if span is None or span[1] < start:
        raise Refused(
            f"could not resolve end_line for changed function {qn} at {rel}:{start}"
        )
    return span[1]


def _resolve_direct_caller_call_sites(
    root: Path,
    cf_qn: str,
    cf_file: str,
    cf_line: int,
    fn_qn: str,
    fn_sites_by_file: dict[str, list[int]],
    parsed_cache: dict[str, list[dict[str, Any]]],
) -> tuple[int, list[int]]:
    """Resolve (end_line, call_site_lines) for a direct caller; fail closed if unresolvable."""
    cf_span = _resolve_function_span(root, cf_file, cf_line, parsed_cache)
    if cf_span is None or cf_span[1] < cf_line:
        raise Refused(
            f"could not resolve span for direct caller {cf_qn} at {cf_file}:{cf_line}"
        )
    c_lo, c_hi = cf_span
    call_lines = sorted({
        ln for ln in fn_sites_by_file.get(cf_file, [])
        if c_lo <= ln <= c_hi
    })
    if not call_lines:
        raise Refused(
            f"could not resolve call_site_lines for direct caller {cf_qn} "
            f"({cf_file}:{c_lo}-{c_hi}) calling {fn_qn}"
        )
    return c_hi, call_lines


def _format_fn_loc(fn: dict[str, Any]) -> str:
    sline = int(fn.get("line", 0))
    eline = int(fn.get("end_line", 0))
    if eline > sline > 0:
        return f"{fn['file']}:{sline}-{eline}"
    return f"{fn['file']}:{sline}"


# ---------------------------------------------------------------------------
# TEST_GAP live test inventory and deterministic remaining-gap calculator
# ---------------------------------------------------------------------------

_NAN_TOK_RE = re.compile(r"\b(?:NaN|nan|quiet_NaN)\b")
_INF_TOK_RE = re.compile(r"\b(?:Inf|inf|ninf|pinf|infinity)\b")
_OVF_TOK_RE = re.compile(r"\b(?:dmax|1e300|1\.0e300|1e308|1\.0e308)\b|numeric_limits\s*<\s*double\s*>::max")
_TOL_PARAM_RE = re.compile(r"\b(?:max_chord_error|chord_error|tolerance|tol)\b", re.I)
_BULGE_PARAM_RE = re.compile(r"\bbulge(?:s)?\b", re.I)
_CPP_FILE_BASENAME_RE = re.compile(r"(?<![A-Za-z0-9_./-])([A-Za-z0-9_]+\.cpp)\b")
_INIT_ARRAY_RE = re.compile(
    r"\b([A-Za-z_][A-Za-z0-9_]*)\s*\[[^\]]*\]\s*=\s*\{([^}]*)\}",
    re.S,
)
_ALIAS_PAIR_RE = re.compile(r",\s*([A-Za-z_][A-Za-z0-9_]*)\s*,\s*\1\s*(?:,|\))")
_PRESERVE_ASSERT_RE = re.compile(r"\b(?:exact_equal|ASSERT_NEAR)\b")


def _read_fn_header_text(root: Path, fn: dict[str, Any]) -> str:
    """Read the C++ function signature header from source so parameter names are visible."""
    rel = "nscad/" + str(fn.get("file", ""))
    line = int(fn.get("line", 0))
    p = root / rel
    if not p.is_file() or line <= 0:
        return str(fn.get("signature", ""))
    lines = p.read_text(encoding="utf-8", errors="replace").splitlines()
    chunk = "\n".join(lines[line - 1:min(len(lines), line + 8)])
    brace = chunk.find("{")
    if brace >= 0:
        chunk = chunk[:brace]
    return " ".join(chunk.split())


def _is_callable_public_fn(fn: dict[str, Any]) -> bool:
    """Return True if fn is a non-anonymous function callable from tests."""
    qn = str(fn.get("qualified_name", ""))
    if "(anon)" in qn or "(anonymous" in qn:
        return False
    if str(fn.get("storage_class", "")) == "static" and str(fn.get("kind", "")) != "CXXMethodDecl":
        return False
    return True


def _extract_fn_calls_in_code(code: str, fn_name: str) -> list[str]:
    """Return balanced argument substrings for every `<fn_name>(...)` call in stripped C++ code."""
    out: list[str] = []
    rx = re.compile(rf"(?<![A-Za-z0-9_]){re.escape(fn_name)}\s*\(")
    for m in rx.finditer(code):
        i = m.end()
        depth = 1
        while i < len(code) and depth > 0:
            ch = code[i]
            if ch == "(":
                depth += 1
            elif ch == ")":
                depth -= 1
            i += 1
        if depth == 0:
            out.append(code[m.end():i - 1])
    return out


def _split_top_level_args(arg_blob: str) -> list[str]:
    """Split a C++ call argument list on top-level commas."""
    parts: list[str] = []
    cur: list[str] = []
    depth_p = 0
    depth_b = 0
    depth_a = 0
    for ch in arg_blob:
        if ch == "(":
            depth_p += 1
        elif ch == ")" and depth_p > 0:
            depth_p -= 1
        elif ch == "{":
            depth_b += 1
        elif ch == "}" and depth_b > 0:
            depth_b -= 1
        elif ch == "<":
            depth_a += 1
        elif ch == ">" and depth_a > 0:
            depth_a -= 1
        elif ch == "," and depth_p == 0 and depth_b == 0 and depth_a == 0:
            parts.append("".join(cur).strip())
            cur = []
            continue
        cur.append(ch)
    tail = "".join(cur).strip()
    if tail:
        parts.append(tail)
    return parts


def _sig_out_ref_info(signature: str) -> tuple[int, bool]:
    """Return (nonconst_nonint_ref_count, has_same_type_aliasable_pair) from a C++ signature."""
    lp = signature.find("(")
    rp = signature.rfind(")")
    if lp < 0 or rp <= lp:
        return 0, False
    params = _split_top_level_args(signature[lp + 1:rp])
    out_types: list[str] = []
    for p in params:
        ps = " ".join(p.split())
        if "&" not in ps or re.search(r"\bconst\b", ps):
            continue
        # Strip parameter name if present after '&'
        tpart = ps.split("&", 1)[0].strip()
        if tpart in ("int", "size_t", "std::size_t", "bool"):
            continue
        out_types.append(tpart)
    has_pair = any(out_types.count(t) >= 2 for t in set(out_types))
    return len(out_types), has_pair


def _sig_param_index(signature: str, pat: re.Pattern[str]) -> int | None:
    lp = signature.find("(")
    rp = signature.rfind(")")
    if lp < 0 or rp <= lp:
        return None
    params = _split_top_level_args(signature[lp + 1:rp])
    for idx, p in enumerate(params):
        if pat.search(p):
            return idx
    return None


def _resolve_named_test_files(root: Path, text: str) -> list[str]:
    """Resolve explicit nscad/tests/... paths and bare <stem>.cpp basenames in text to repo-relative test files."""
    tests_root = root / "nscad" / "tests"
    if not tests_root.is_dir():
        return []
    all_tests: dict[str, list[str]] = {}
    for p in sorted(tests_root.rglob("*.cpp")):
        rel = "nscad/" + p.relative_to(root / "nscad").as_posix()
        all_tests.setdefault(p.name, []).append(rel)

    found: list[str] = []
    for rel in lib.file_refs(text):
        if rel.startswith("nscad/tests/") and (root / rel).is_file() and rel not in found:
            found.append(rel)
    for m in _CPP_FILE_BASENAME_RE.finditer(text):
        bname = m.group(1)
        cands = all_tests.get(bname, [])
        if len(cands) == 1 and cands[0] not in found:
            found.append(cands[0])
    return sorted(found)


def _expand_loop_array_expr(expr: str, body_arrays: dict[str, str], body: str) -> str:
    """If expr is a range-for loop variable iterating over a local array, return that array's initializer."""
    tok = expr.strip()
    if not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", tok):
        return tok
    m = re.search(
        rf"for\s*\([^:)]*\b{re.escape(tok)}\s*:\s*([A-Za-z_][A-Za-z0-9_]*)\s*\)",
        body,
    )
    if m and m.group(1) in body_arrays:
        return body_arrays[m.group(1)]
    return tok


def _format_unit_fn_record(fn: dict[str, Any]) -> dict[str, Any]:
    """Build a unit/scoped function record with full AST call metadata (fail-closed)."""
    fkind = str(fn.get("kind", "") or "")
    if not fkind:
        raise Refused(
            f"unit function {fn.get('qualified_name')!r} at nscad/{fn.get('file')}:{fn.get('line')} "
            "is missing AST 'kind' in codebase_index.json"
        )
    owner_type = str(fn.get("owner_type", "") or "")
    is_static = fn.get("is_static_method")
    if fkind == "CXXMethodDecl":
        if not owner_type.strip():
            raise Refused(
                f"unit method {fn.get('qualified_name')!r} at nscad/{fn.get('file')}:{fn.get('line')} "
                "is missing AST 'owner_type' in codebase_index.json"
            )
        if not isinstance(is_static, bool):
            raise Refused(
                f"unit method {fn.get('qualified_name')!r} at nscad/{fn.get('file')}:{fn.get('line')} "
                "is missing boolean AST 'is_static_method' in codebase_index.json"
            )
    return {
        "qualified_name": str(fn.get("qualified_name", "")),
        "name": str(fn.get("name", "")),
        "file": "nscad/" + str(fn.get("file", "")),
        "line": int(fn.get("line", 0)),
        "signature": str(fn.get("signature", "")),
        "kind": fkind,
        "owner_type": owner_type,
        "is_static_method": bool(is_static) if isinstance(is_static, bool) else False,
    }


def build_test_gap_inventory(
    root: Path,
    unit: dict[str, Any],
    index_data: dict[str, Any],
    def_map: dict[str, dict[str, Any]],
    batch_rows: list[lib.Item],
    act_to_items: dict[str, list[dict[str, Any]]],
    combined_text: str,
    file_overrides: dict[str, str] | None = None,
) -> dict[str, Any]:
    """Build live test inventory and deterministic remaining_gaps for a pure TEST_GAP batch.

    Never populates changed_functions (kernel code is untouched). When `file_overrides`
    is supplied (e.g. from apply_q5_test_files(), including newly CREATEd test files not
    yet on disk), those contents replace or augment the live nscad/tests/ files before
    computing remaining_gaps. Sets allow_noop=True ONLY when remaining_gaps is empty.
    """
    import plan_schema

    overrides = dict(file_overrides or {})

    raw_unit_fns = audit_stage.unit_functions(unit, index_data)
    seen_sids: set[str] = set()
    unit_fns: list[dict[str, Any]] = []
    for f in raw_unit_fns:
        sid = lib.symbol_id(f)
        if sid in seen_sids:
            continue
        seen_sids.add(sid)
        canon = def_map.get(sid) or f
        unit_fns.append(canon)
    unit_fns.sort(key=lambda f: ("nscad/" + str(f.get("file", "")), int(f.get("line", 0)), str(f.get("qualified_name", ""))))

    # Collect live test files (AST + text call refs + files named in target/decision/verdict + overrides)
    tf_pairs = list(audit_stage.test_files_for_unit(root, unit_fns))
    tf_map: dict[str, str] = {f: orig for f, orig in tf_pairs}
    decision_blob = "\n".join(
        [r.target + "\n" + extract_decision(r.summary) for r in batch_rows]
    )
    named_decision_files = _resolve_named_test_files(root, decision_blob)
    for nf in _resolve_named_test_files(root, decision_blob + "\n" + combined_text):
        tf_map.setdefault(nf, "named-in-act")
    for ov_rel in sorted(overrides):
        if ov_rel.startswith("nscad/tests/"):
            tf_map.setdefault(ov_rel, "q5-created")

    unit_fn_names = [str(f.get("name", "")) for f in unit_fns if f.get("name")]

    # Parse every TEST_CASE in every live or Q5-overridden/CREATEd test file
    live_test_files: list[dict[str, Any]] = []
    parsed_cases: list[dict[str, Any]] = []
    for tf_rel in sorted(tf_map):
        if tf_rel in overrides:
            raw = overrides[tf_rel]
        else:
            p = root / tf_rel
            if not p.is_file():
                continue
            raw = p.read_text(encoding="utf-8", errors="replace")
        raw_lines = raw.splitlines()
        spans = plan_schema.test_case_spans(raw)
        file_cases: list[dict[str, Any]] = []
        for tc_name, s_ln, e_ln in spans:
            body_raw = "\n".join(raw_lines[s_ln - 1:e_ln])
            body_clean = lib._strip_cpp_for_scan(body_raw)
            called = [
                nm for nm in unit_fn_names
                if re.search(rf"(?<![A-Za-z0-9_]){re.escape(nm)}\s*\(", body_clean)
            ]
            rec = {
                "file": tf_rel,
                "name": tc_name,
                "start_line": s_ln,
                "end_line": e_ln,
                "calls": sorted(dict.fromkeys(called)),
            }
            file_cases.append(rec)
            parsed_cases.append({
                **rec,
                "body_clean": body_clean,
                "arrays": {m.group(1): m.group(2) for m in _INIT_ARRAY_RE.finditer(body_clean)},
            })
        live_test_files.append({
            "file": tf_rel,
            "origin": tf_map[tf_rel],
            "named_in_decision": tf_rel in named_decision_files,
            "test_cases": file_cases,
        })

    # Determine which public unit functions are referenced by the TEST_GAP batch text
    public_unit_fns = [fn for fn in unit_fns if _is_callable_public_fn(fn)]
    named_unit_fns = [
        fn for fn in public_unit_fns
        if fn.get("name") and re.search(rf"(?<![A-Za-z0-9_]){re.escape(str(fn['name']))}(?![A-Za-z0-9_])", combined_text)
    ]
    scoped_fns = named_unit_fns if named_unit_fns else public_unit_fns

    text_lo = combined_text.lower()
    ask_non_finite = any(k in text_lo for k in ("non-finite", "nonfinite", "nan", "inf"))
    ask_overflow = any(k in text_lo for k in ("overflow", "dbl_max", "1e300"))
    ask_bad_tol = any(k in text_lo for k in ("bad-tolerance", "bad tolerance", "tolerance", "chord_error"))
    ask_excess = "excess" in text_lo
    ask_preserve = any(k in text_lo for k in ("preservation", "preserve", "seeded", "out-param"))
    ask_alias = "alias" in text_lo
    ask_chord_pins = ("straight" in text_lo) and ("degenerate" in text_lo or "short-chord" in text_lo)

    coverage_matrix: list[dict[str, Any]] = []
    remaining_gaps: list[dict[str, Any]] = []

    default_suggest = named_decision_files[0] if named_decision_files else (
        sorted(tf_map)[0] if tf_map else "nscad/tests/"
    )

    for fn in scoped_fns:
        fname = str(fn.get("name", ""))
        sig = str(fn.get("signature", ""))
        hdr_sig = _read_fn_header_text(root, fn)
        if not fname:
            continue
        out_ref_cnt, has_alias_pair = _sig_out_ref_info(hdr_sig if "(" in hdr_sig else sig)
        tol_idx = _sig_param_index(hdr_sig, _TOL_PARAM_RE)
        has_bulge = bool(_BULGE_PARAM_RE.search(hdr_sig))
        has_parallel_spans = sig.count("std::span<") >= 2 or hdr_sig.count("std::span<") >= 2
        has_float_or_pt = bool(re.search(r"\b(?:double|Point2D|Bounds2D|Transform2D|span<)\b", sig))

        fn_cases = [c for c in parsed_cases if fname in c["calls"]]
        # Pre-extract calls to `fname` in each test case
        case_calls: list[tuple[dict[str, Any], list[str]]] = [
            (c, _extract_fn_calls_in_code(c["body_clean"], fname))
            for c in fn_cases
        ]

        # Suggest the best live file for this function (preferring named_decision_files that already call it)
        fn_files_named = sorted({c["file"] for c in fn_cases if c["file"] in named_decision_files})
        suggest_file = fn_files_named[0] if fn_files_named else default_suggest

        channels: dict[str, dict[str, Any]] = {}

        def record(ch: str, pinned_by: list[str], reason_if_missing: str, req_named_file: bool = False) -> None:
            pinned_uniq = sorted(dict.fromkeys(pinned_by))
            in_named = [x for x in pinned_uniq if x.split(":", 1)[0] in named_decision_files]
            if not pinned_uniq:
                channels[ch] = {"status": "MISSING", "pinned_by": []}
                remaining_gaps.append({
                    "function": fname,
                    "channel": ch,
                    "reason": reason_if_missing,
                    "suggested_file": suggest_file,
                })
            elif req_named_file and named_decision_files and not in_named:
                channels[ch] = {"status": "OUTSIDE_DECISION_FILES", "pinned_by": pinned_uniq}
                remaining_gaps.append({
                    "function": fname,
                    "channel": f"{ch}_in_decision_files",
                    "reason": (
                        f"{fname} {ch} is pinned only in {', '.join(pinned_uniq)}, not in the "
                        f"ACT decision's named test files ({', '.join(named_decision_files)})."
                    ),
                    "suggested_file": suggest_file,
                })
            else:
                channels[ch] = {"status": "PINNED", "pinned_by": pinned_uniq}

        # 1) Non-finite NaN / Inf inputs
        if ask_non_finite and has_float_or_pt:
            nan_hits: list[str] = []
            inf_hits: list[str] = []
            for c, calls in case_calls:
                for ab in calls:
                    expanded = " ".join(
                        _expand_loop_array_expr(a, c["arrays"], c["body_clean"])
                        for a in _split_top_level_args(ab)
                    )
                    if _NAN_TOK_RE.search(expanded):
                        nan_hits.append(f"{c['file']}:{c['name']}")
                    if _INF_TOK_RE.search(expanded):
                        inf_hits.append(f"{c['file']}:{c['name']}")
            record(
                "non_finite_nan",
                nan_hits,
                f"No live TEST_CASE drives {fname} with a NaN input.",
            )
            record(
                "non_finite_inf",
                inf_hits,
                f"No live TEST_CASE drives {fname} with an Inf/-Inf input.",
            )

        # 2) Overflow inputs
        if ask_overflow and has_float_or_pt:
            ovf_hits: list[str] = []
            for c, calls in case_calls:
                for ab in calls:
                    expanded = " ".join(
                        _expand_loop_array_expr(a, c["arrays"], c["body_clean"])
                        for a in _split_top_level_args(ab)
                    )
                    if _OVF_TOK_RE.search(expanded):
                        ovf_hits.append(f"{c['file']}:{c['name']}")
            record(
                "overflow_input",
                ovf_hits,
                f"No live TEST_CASE drives {fname} with a DBL_MAX/1e300 overflow input.",
            )

        # 3) Bad tolerance channels (zero, negative, NaN, Inf)
        if ask_bad_tol and tol_idx is not None:
            tol_zero: list[str] = []
            tol_neg: list[str] = []
            tol_nan: list[str] = []
            tol_inf: list[str] = []
            for c, calls in case_calls:
                for ab in calls:
                    args = _split_top_level_args(ab)
                    if len(args) <= tol_idx:
                        continue
                    t_expr = _expand_loop_array_expr(args[tol_idx], c["arrays"], c["body_clean"])
                    if re.search(r"(?<![0-9.])0(?:\.0+)?(?![0-9.])", t_expr):
                        tol_zero.append(f"{c['file']}:{c['name']}")
                    if re.search(r"(?<![A-Za-z0-9_.])-\s*[0-9]+(?:\.[0-9]+)?(?:[eE][+-]?[0-9]+)?", t_expr):
                        tol_neg.append(f"{c['file']}:{c['name']}")
                    if _NAN_TOK_RE.search(t_expr):
                        tol_nan.append(f"{c['file']}:{c['name']}")
                    if _INF_TOK_RE.search(t_expr):
                        tol_inf.append(f"{c['file']}:{c['name']}")
            record("bad_tolerance_zero", tol_zero, f"No live TEST_CASE drives {fname} with zero tolerance (0.0).")
            record("bad_tolerance_negative", tol_neg, f"No live TEST_CASE drives {fname} with negative tolerance (< 0).")
            record("bad_tolerance_nan", tol_nan, f"No live TEST_CASE drives {fname} with NaN tolerance.")
            record("bad_tolerance_inf", tol_inf, f"No live TEST_CASE drives {fname} with +/-Inf tolerance.")

        # 4) Excess parallel span (e.g. bulges longer than pts with NaN/Inf)
        if ask_excess and has_parallel_spans:
            exc_hits: list[str] = []
            for c, calls in case_calls:
                for ab in calls:
                    args = _split_top_level_args(ab)
                    if len(args) >= 2:
                        second = args[1]
                        if (_NAN_TOK_RE.search(second) or _INF_TOK_RE.search(second)) and second.count(",") >= 2:
                            exc_hits.append(f"{c['file']}:{c['name']}")
            record(
                "excess_span_non_finite",
                exc_hits,
                f"No live TEST_CASE drives {fname} with an excess non-finite entry past the vertex count.",
            )

        # 5) Out-parameter preservation on failure (overflow and NaN, excluding alias calls)
        if ask_preserve and out_ref_cnt >= 2:
            pres_ovf: list[str] = []
            pres_nan: list[str] = []
            for c, calls in case_calls:
                if not _PRESERVE_ASSERT_RE.search(c["body_clean"]):
                    continue
                for ab in calls:
                    if _ALIAS_PAIR_RE.search(ab):
                        continue
                    # Must check non-trivial preservation in the same test case
                    if _OVF_TOK_RE.search(ab):
                        pres_ovf.append(f"{c['file']}:{c['name']}")
                    if _NAN_TOK_RE.search(ab):
                        pres_nan.append(f"{c['file']}:{c['name']}")
            record(
                "out_param_preservation_overflow",
                pres_ovf,
                f"No live TEST_CASE drives {fname} with DBL_MAX/overflow and asserts seeded out-parameter preservation.",
                req_named_file=True,
            )
            record(
                "out_param_preservation_nan",
                pres_nan,
                f"No live TEST_CASE drives {fname} with NaN input and asserts seeded out-parameter preservation.",
                req_named_file=True,
            )

        # 6) Alias rejection on same-type out-parameter pair
        if ask_alias and has_alias_pair:
            alias_hits: list[str] = []
            for c, calls in case_calls:
                if not _PRESERVE_ASSERT_RE.search(c["body_clean"]):
                    continue
                for ab in calls:
                    if _ALIAS_PAIR_RE.search(ab):
                        alias_hits.append(f"{c['file']}:{c['name']}")
            record(
                "alias_rejection",
                alias_hits,
                f"No live TEST_CASE drives {fname} with aliased out-parameters (&out_i1 == &out_i2) and asserts preservation.",
            )

        # 7) Finite Straight and short-chord Degenerate chord pins
        if ask_chord_pins and has_bulge:
            straight_hits: list[str] = []
            short_deg_hits: list[str] = []
            for c, calls in case_calls:
                for ab in calls:
                    args = _split_top_level_args(ab)
                    joined = " ".join(args)
                    if re.search(r"(?:^|,|\s)0\.0\b|\{\s*\}", joined) and not _NAN_TOK_RE.search(joined) and not _INF_TOK_RE.search(joined):
                        straight_hits.append(f"{c['file']}:{c['name']}")
                    if re.search(r"1e-6|1\.0e-6|5e-7", joined):
                        short_deg_hits.append(f"{c['file']}:{c['name']}")
            record(
                "finite_straight_chord",
                straight_hits,
                f"No live TEST_CASE pins finite Straight chord behavior for {fname}.",
            )
            record(
                "finite_short_chord_degenerate",
                short_deg_hits,
                f"No live TEST_CASE pins finite short-chord Degenerate behavior for {fname}.",
            )

        coverage_matrix.append({
            "qualified_name": str(fn.get("qualified_name", "")),
            "name": fname,
            "file": "nscad/" + str(fn.get("file", "")),
            "line": int(fn.get("line", 0)),
            "signature": sig,
            "calling_test_cases": [f"{c['file']}:{c['name']}" for c in fn_cases],
            "channels": channels,
        })

    return {
        "unit_functions": [_format_unit_fn_record(fn) for fn in unit_fns],
        "scoped_functions": [_format_unit_fn_record(fn) for fn in scoped_fns],
        "named_decision_files": named_decision_files,
        "live_test_files": live_test_files,
        "coverage_matrix": coverage_matrix,
        "remaining_gaps": remaining_gaps,
        "allow_noop": len(remaining_gaps) == 0,
    }


def compute_live_test_gap_inventory(
    root: Path,
    unit_id: str,
    act_ids: list[str],
    file_overrides: dict[str, str] | None = None,
) -> dict[str, Any]:
    """Recompute live TEST_GAP inventory straight from repo files (never trusting plan-prep.json)."""
    units = lib.load_units(root)
    unit = lib.find_unit(units, unit_id)
    if unit is None:
        raise Refused(f"unit {unit_id!r} not found in audits/units.json")
    archive_dir = str(unit.get("archive_dir", "")).rstrip("/")
    backlog_path = root / "actions" / "backlog.md"
    index_path = root / "wiki" / "_generated" / "codebase_index.json"
    if not backlog_path.is_file() or not index_path.is_file():
        raise Refused("actions/backlog.md or wiki/_generated/codebase_index.json missing")
    backlog = lib.Backlog(lib.read_text(backlog_path))
    by_id = {it.act_id: it for it in backlog.items()}
    missing_ids = [aid for aid in act_ids if aid not in by_id]
    if missing_ids:
        raise Refused("unknown ACT id(s): " + ", ".join(missing_ids))
    batch_rows = [by_id[aid] for aid in act_ids]
    index_data = json.loads(lib.read_text(index_path))
    def_map = canonical_defs(index_data)

    act_to_items: dict[str, list[dict[str, Any]]] = {aid: [] for aid in act_ids}
    if archive_dir:
        folders, _ = plan_batches.verdict_folders(batch_rows, archive_dir, root)
        for folder in folders:
            vrel = f"{archive_dir}/{folder}/verdict.md"
            vpath = root / vrel
            if not vpath.is_file():
                continue
            vtext = lib.read_text(vpath)
            item_map = plan_batches.item_links(vtext)
            parsed_items = parse_verdict_items(vtext)
            for aid in act_ids:
                for num in sorted(item_map.get(aid, set())):
                    if num in parsed_items:
                        info = dict(parsed_items[num])
                        info["verdict_file"] = vrel
                        act_to_items[aid].append(info)

    combined_chunks: list[str] = [r.summary for r in batch_rows]
    for aid in act_ids:
        for it in act_to_items[aid]:
            combined_chunks.append(it["title"])
            combined_chunks.append(it["body"])
    combined_text = "\n".join(combined_chunks)
    return build_test_gap_inventory(
        root,
        unit,
        index_data,
        def_map,
        batch_rows,
        act_to_items,
        combined_text,
        file_overrides=file_overrides,
    )


def build_prep(
    root: Path,
    unit_id: str,
    batch: int,
    act_ids_override: list[str] | None = None,
) -> dict[str, Any]:
    units = lib.load_units(root)
    unit = lib.find_unit(units, unit_id)
    if unit is None:
        raise ValueError(f"unit {unit_id!r} not found in audits/units.json")
    archive_dir = str(unit.get("archive_dir", "")).rstrip("/")
    card = str(unit.get("card", ""))
    if not archive_dir:
        raise Refused(f"unit {unit_id!r} has no archive_dir in audits/units.json")

    backlog_path = root / "actions" / "backlog.md"
    if not backlog_path.is_file():
        raise Refused(f"{backlog_path} not found")
    backlog = lib.Backlog(lib.read_text(backlog_path))
    all_backlog_items = backlog.items()
    open_all_rows = [it for it in all_backlog_items if it.status == "OPEN"]
    unit_rows = lib.unit_rows_for(backlog, unit, units, root)
    open_unit_rows = [it for it in unit_rows if it.status == "OPEN"]

    batches, remaining_approved = plan_batches.compute_batches(root, unit_id)
    if act_ids_override:
        batch_ids = list(act_ids_override)
        by_id = {it.act_id: it for it in all_backlog_items}
        missing_ids = [aid for aid in batch_ids if aid not in by_id]
        if missing_ids:
            raise Refused("unknown ACT id(s) in --act-ids: " + ", ".join(missing_ids))
        batch_rows = [by_id[aid] for aid in batch_ids]
        later_batches = []
        k = 1
        bset = set(batch_ids)
        for b in batches:
            rem = [x for x in b if x not in bset]
            if rem:
                later_batches.append({"batch": batch + k, "act_ids": rem})
                k += 1
    else:
        if not batches:
            raise Refused(f"unit {unit_id!r} has no remaining APPROVED rows")
        batch_ids = list(batches[0])
        by_id = {it.act_id: it for it in all_backlog_items}
        batch_rows = [by_id[aid] for aid in batch_ids]
        later_batches = [
            {"batch": batch + 1 + k, "act_ids": list(b)}
            for k, b in enumerate(batches[1:])
        ]

    index_path = root / "wiki" / "_generated" / "codebase_index.json"
    if not index_path.is_file():
        raise Refused(f"{index_path} not found")
    index_data = json.loads(lib.read_text(index_path))
    idx = plan_batches.Index(index_data)
    def_map = canonical_defs(index_data)
    kmap = {str(f.get("key")): f for f in index_data.get("functions", [])}

    # Verdict mapping (Action Items Source -> ## Item N)
    folders, linked = plan_batches.verdict_folders(batch_rows, archive_dir, root)
    if not linked and len(folders) > 1:
        raise Refused(f"unit {unit_id!r} has multiple verdict folders: " + ", ".join(folders))

    act_to_items: dict[str, list[dict[str, Any]]] = {aid: [] for aid in batch_ids}
    all_verdict_items: list[dict[str, Any]] = []
    verdict_paths: list[str] = []
    for folder in folders:
        vrel = f"{archive_dir}/{folder}/verdict.md"
        vpath = root / vrel
        if not vpath.is_file():
            raise Refused(f"{vpath} not found")
        verdict_paths.append(vrel)
        vtext = lib.read_text(vpath)
        item_map = plan_batches.item_links(vtext)
        parsed_items = parse_verdict_items(vtext)
        for num in sorted(parsed_items):
            info = dict(parsed_items[num])
            info["verdict_file"] = vrel
            all_verdict_items.append(info)
        for aid in batch_ids:
            for num in sorted(item_map.get(aid, set())):
                if num in parsed_items:
                    info = dict(parsed_items[num])
                    info["verdict_file"] = vrel
                    act_to_items[aid].append(info)

    # Changed functions ONLY (this batch's non-TEST_GAP ACT rows)
    changed_sids: set[str] = set()
    row_sids: dict[str, list[str]] = {}
    for row in batch_rows:
        sids = sorted(plan_batches.row_symbols(row, idx, root))
        row_sids[row.act_id] = sids
        changed_sids.update(sids)
    changed_fns: list[dict[str, Any]] = []
    for sid in sorted(changed_sids):
        fn = def_map.get(sid)
        if fn is not None:
            changed_fns.append(fn)
    changed_fns.sort(key=lambda f: ("nscad/" + str(f.get("file", "")), int(f.get("line", 0)), str(f.get("qualified_name", ""))))
    for fn in changed_fns:
        fkind = str(fn.get("kind", "") or "")
        if not fkind:
            raise Refused(
                f"changed function {fn.get('qualified_name')!r} at nscad/{fn.get('file')}:{fn.get('line')} "
                "is missing AST 'kind' in codebase_index.json"
            )
        if fkind == "CXXMethodDecl":
            if not str(fn.get("owner_type", "") or "").strip():
                raise Refused(
                    f"changed method {fn.get('qualified_name')!r} at nscad/{fn.get('file')}:{fn.get('line')} "
                    "is missing AST 'owner_type' in codebase_index.json"
                )
            if not isinstance(fn.get("is_static_method"), bool):
                raise Refused(
                    f"changed method {fn.get('qualified_name')!r} at nscad/{fn.get('file')}:{fn.get('line')} "
                    "is missing boolean AST 'is_static_method' in codebase_index.json"
                )
    changed_short_names = sorted({str(f.get("name", "")) for f in changed_fns if f.get("name")})

    # Undocumented contract items
    matched_item_keys = {
        (it["verdict_file"], int(it["number"]))
        for items_list in act_to_items.values()
        for it in items_list
    }
    undoc_batch: list[dict[str, Any]] = []
    for aid in batch_ids:
        for it in act_to_items[aid]:
            if it["has_undocumented_contract"]:
                undoc_batch.append({
                    "act_id": aid,
                    "item": int(it["number"]),
                    "title": it["title"],
                    "verdict": it["verdict"],
                    "verdict_file": it["verdict_file"],
                    "batch_required": True,
                })
    undoc_related: list[dict[str, Any]] = []
    for it in all_verdict_items:
        key = (it["verdict_file"], int(it["number"]))
        if key in matched_item_keys:
            continue
        if it["verdict"] != "CORRECT":
            continue
        if not it["has_undocumented_contract"]:
            continue
        blob = it["title"] + "\n" + it["body"]
        hit_fns = [
            nm for nm in changed_short_names
            if re.search(rf"(?<![A-Za-z0-9_]){re.escape(nm)}(?![A-Za-z0-9_])", blob)
        ]
        if hit_fns:
            undoc_related.append({
                "item": int(it["number"]),
                "title": it["title"],
                "verdict": it["verdict"],
                "verdict_file": it["verdict_file"],
                "mentions": hit_fns,
                "batch_required": False,
            })

    # List 1: Callers (Q1 required list)
    hdr_sets = header_symbol_sets(root, index_data)
    fn_probe_entries: dict[int, tuple[bool, list[dict[str, Any]]]] = {
        id(fn): resolve_probe_entry_functions(fn, kmap, hdr_sets)
        for fn in changed_fns
    }
    parsed_fn_cache: dict[str, list[dict[str, Any]]] = {}
    fn_end_lines: dict[int, int] = {
        id(fn): _resolve_function_end_line(root, fn, parsed_fn_cache)
        for fn in changed_fns
    }
    callers_by_fn: list[dict[str, Any]] = []
    src_call_sites = scan_call_sites(
        root, changed_fns, ("nscad/src", "nscad/include"), exclude_defs=True, kmap=kmap
    )
    for fn in changed_fns:
        fn_qn = str(fn.get("qualified_name", ""))
        fn_sites_by_file: dict[str, list[int]] = {}
        for cs in src_call_sites:
            if fn_qn in cs.get("functions", []):
                fn_sites_by_file.setdefault(str(cs.get("file", "")), []).append(int(cs.get("line", 0)))
        direct_callers = []
        for ck in fn.get("callers", []):
            cf = kmap.get(str(ck))
            if cf is not None:
                cf_qn = str(cf.get("qualified_name", ""))
                cf_file = "nscad/" + str(cf.get("file", ""))
                cf_line = int(cf.get("line", 0))
                cf_end, call_lines = _resolve_direct_caller_call_sites(
                    root, cf_qn, cf_file, cf_line, fn_qn, fn_sites_by_file, parsed_fn_cache
                )
                direct_callers.append({
                    "qualified_name": cf_qn,
                    "file": cf_file,
                    "line": cf_line,
                    "end_line": cf_end,
                    "call_site_lines": call_lines,
                    "module": str(cf.get("module", "")),
                })
        direct_callers.sort(key=lambda c: (c["file"], c["line"], c["qualified_name"]))
        affected_mods = sorted(str(m) for m in fn.get("affected_modules", []))
        callers_by_fn.append({
            "qualified_name": str(fn.get("qualified_name", "")),
            "name": str(fn.get("name", "")),
            "file": "nscad/" + str(fn.get("file", "")),
            "line": int(fn.get("line", 0)),
            "end_line": fn_end_lines[id(fn)],
            "signature": str(fn.get("signature", "")),
            "direct_callers_count": len(direct_callers),
            "direct_callers": direct_callers,
            "callees_count": len(fn.get("callees", [])),
            "affected_modules_count": len(affected_mods),
            "affected_modules": affected_mods,
            "transitive_blast_radius_count": len(fn.get("transitive_callers", [])),
        })

    # List 2: Existing tests (Q3 required list, ALWAYS ON + narrow FrozenBits transitive pins)
    test_file_pairs = list(audit_stage.test_files_for_unit(root, changed_fns))
    already_test_files = {f for f, _ in test_file_pairs}
    test_file_pairs.extend(
        scan_transitive_frozen_bits_tests(root, changed_fns, already_test_files)
    )
    test_call_sites = scan_call_sites(root, changed_fns, ("nscad/tests",), exclude_defs=False, kmap=kmap)
    existing_tests = {
        "files": [{"file": f, "origin": orig} for f, orig in test_file_pairs],
        "call_sites": test_call_sites,
        "per_function": [
            {
                "qualified_name": str(fn.get("qualified_name", "")),
                "direct_tests": sorted("nscad/" + str(t) for t in fn.get("direct_tests", [])),
                "transitive_tests_count": len(fn.get("transitive_tests", [])),
            }
            for fn in changed_fns
        ],
    }

    # Combine text from batch ACT rows + matched ## Item N bodies ONLY
    combined_chunks: list[str] = []
    for row in batch_rows:
        combined_chunks.append(row.summary)
    for aid in batch_ids:
        for it in act_to_items[aid]:
            combined_chunks.append(it["title"])
            combined_chunks.append(it["body"])
    combined_text = "\n".join(combined_chunks)

    # List 3: Policy constants (summary count ONLY) vs helper symbols (verdict_hits)
    known_consts = {str(c.get("name", "")) for c in index_data.get("policy_constants", []) if c.get("name")}
    policy_constants_out: list[dict[str, Any]] = []
    for const_name in sorted(known_consts):
        if re.search(rf"(?<![A-Za-z0-9_]){re.escape(const_name)}(?![A-Za-z0-9_])", combined_text):
            refs = list(index_data.get("tolerance_usage", {}).get(const_name, []))
            test_hits = scan_constant_in_tests(root, const_name)
            policy_constants_out.append({
                "name": const_name,
                "command": f"python3 scripts/query_index.py --tolerance {const_name}",
                "tolerance_refs_count": len(refs),
                "tolerance_refs": [
                    {
                        "file": "nscad/" + str(r.get("file", "")),
                        "line": int(r.get("line", 0)),
                        "module": str(r.get("module", "")),
                        "snippet": str(r.get("snippet", "")).strip(),
                    }
                    for r in refs
                ],
                "test_grep_command": f"grep -En '\\b{const_name}\\b' nscad/tests",
                "test_grep_count": len(test_hits),
                "test_grep_files": sorted({h["file"] for h in test_hits}),
            })

    helper_symbols: list[str] = []
    seen_helpers: set[str] = set()
    for hm in QUAL_HELPER_RE.finditer(combined_text):
        ns, sym = hm.group(1), hm.group(2)
        if ns == "policy" and sym in known_consts:
            continue
        qual = f"{ns}::{sym}"
        if qual not in seen_helpers:
            seen_helpers.add(qual)
            helper_symbols.append(qual)
    helper_symbols.sort()

    # List 4: Lessons (strict 5 + 5 partition)
    lessons_path = root / "lessons.md"
    if not lessons_path.is_file():
        raise Refused(f"{lessons_path} not found")
    all_lessons = parse_lessons(lib.read_text(lessons_path))

    selected_les_ids: set[str] = set()
    for row in batch_rows:
        selected_les_ids.update(LES_ID_RE.findall(row.summary))
        selected_les_ids.update(LES_ID_RE.findall(row.source))
    for aid in batch_ids:
        for it in act_to_items[aid]:
            selected_les_ids.update(it["les_ids"])

    sweep_lessons: list[dict[str, Any]] = []
    reference_lessons: list[dict[str, Any]] = []
    for lid in sorted(selected_les_ids):
        rec = all_lessons.get(lid)
        if rec is None:
            raise Refused(f"referenced lesson {lid} not found in lessons.md")
        is_not_code = rec["sweep"].lower().startswith("not a code search")
        if rec["category"] in SWEEP_CATEGORIES and not is_not_code:
            specs = extract_grep_specs(rec["sweep"])
            entry = dict(rec)
            entry["commands"] = [format_grep_cmd(sp) for sp in specs]
            entry["_specs"] = specs
            sweep_lessons.append(entry)
        else:
            reference_lessons.append(dict(rec))

    # Build verdict_hits (helpers + sweep_lessons across src + include + tests)
    verdict_hits: list[dict[str, Any]] = []
    seen_verdict_keys: set[tuple[str, str, int]] = set()

    def add_verdict_hit(source: str, command: str, file_rel: str, line: int, snippet: str) -> None:
        key = (source, file_rel, line)
        if key in seen_verdict_keys:
            return
        seen_verdict_keys.add(key)
        owner = owning_unit_for(file_rel, line, units, index_data)
        open_acts = open_acts_for_hit(file_rel, line, open_all_rows, index_data)
        verdict_hits.append({
            "source": source,
            "command": command,
            "file": file_rel,
            "line": line,
            "owning_unit": owner,
            "existing_open_acts": open_acts,
            "snippet": snippet,
        })

    for qual in helper_symbols:
        sym = qual.split("::", 1)[1]
        cmd = f"grep -En '(?<![A-Za-z0-9_]){sym}\\s*\\(' nscad/src nscad/include nscad/tests"
        for h in scan_helper_symbol(root, sym):
            add_verdict_hit(f"helper:{qual}", cmd, h["file"], h["line"], h["snippet"])

    for cs in src_call_sites:
        cs_fns = sorted(str(f) for f in cs.get("functions", []) if f)
        for qn in cs_fns:
            short = qn.rsplit("::", 1)[-1]
            cmd = f"grep -En '(?<![A-Za-z0-9_]){short}\\s*\\(' nscad/src nscad/include"
            add_verdict_hit(f"changed-fn:{qn}", cmd, cs["file"], int(cs["line"]), cs["snippet"])

    for entry in sweep_lessons:
        lid = entry["id"]
        for sp in entry.pop("_specs"):
            cmd = format_grep_cmd(sp)
            for h in scan_grep_spec(root, sp):
                add_verdict_hit(lid, cmd, h["file"], h["line"], h["snippet"])

    verdict_hits = deduplicate_verdict_hits(verdict_hits)

    # Relevant internal helpers (compact reference)
    rel_helpers = audit_stage.helper_rows(
        root, index_data, "nscad/src/internal", unit, changed_fns, "lessons.md"
    )
    helper_files = sorted({r[2] for r in rel_helpers if len(r) >= 3})

    act_prefix = act_prefix_for_unit(card, batch_ids)
    next_proposed = next_proposed_for_prefix(all_backlog_items, act_prefix)

    is_pure_test_gap = bool(batch_rows) and all(r.kind == "TEST_GAP" for r in batch_rows)
    test_gap_inventory: dict[str, Any] | None = None
    if is_pure_test_gap:
        test_gap_inventory = build_test_gap_inventory(
            root, unit, index_data, def_map, batch_rows, act_to_items, combined_text
        )
        # Keep changed_functions == [], but populate existing_tests.files so Q3 must cover live tests.
        existing_tests = {
            "files": [
                {"file": tf["file"], "origin": tf["origin"]}
                for tf in test_gap_inventory["live_test_files"]
            ],
            "call_sites": existing_tests["call_sites"],
            "per_function": existing_tests["per_function"],
        }

    out_prep: dict[str, Any] = {
        "schema": "plan-prep-v1",
        "unit": unit_id,
        "batch": batch,
        "archive_dir": archive_dir,
        "card": card,
        "unit_files": sorted(str(f) for f in unit.get("files", [])),
        "base_commit": lib.nscad_head(root) or "",
        "batch_act_ids": batch_ids,
        "remaining_approved": remaining_approved,
        "later_batches": later_batches,
        "next_proposed_act": next_proposed,
        "verdict_files": sorted(verdict_paths),
        "test_gap_mode": is_pure_test_gap,
        "batch_items": [
            {
                "id": row.act_id,
                "kind": row.kind,
                "target": row.target,
                "changed_function_spans": sorted(dict.fromkeys(
                    _format_fn_loc({
                        "file": "nscad/" + str(def_map[sid].get("file", "")),
                        "line": int(def_map[sid].get("line", 0)),
                        "end_line": fn_end_lines[id(def_map[sid])],
                    })
                    for sid in row_sids.get(row.act_id, [])
                    if sid in def_map and id(def_map[sid]) in fn_end_lines
                )),
                "status": row.status,
                "decision": extract_decision(row.summary),
                "summary": row.summary,
                "verdict_items": [
                    {
                        "number": int(it["number"]),
                        "title": it["title"],
                        "verdict": it["verdict"],
                        "verdict_file": it["verdict_file"],
                        "has_undocumented_contract": bool(it["has_undocumented_contract"]),
                        "les_ids": list(it["les_ids"]),
                        "body": str(it["body"]).strip(),
                    }
                    for it in act_to_items[row.act_id]
                ],
            }
            for row in batch_rows
        ],
        "open_unit_rows": [
            {"id": r.act_id, "kind": r.kind, "target": r.target, "summary": r.summary}
            for r in open_unit_rows
        ],
        "changed_functions": [
            {
                "qualified_name": str(fn.get("qualified_name", "")),
                "name": str(fn.get("name", "")),
                "file": "nscad/" + str(fn.get("file", "")),
                "line": int(fn.get("line", 0)),
                "end_line": fn_end_lines[id(fn)],
                "signature": str(fn.get("signature", "")),
                "kind": str(fn.get("kind", "") or ""),
                "is_static_method": bool(fn.get("is_static_method", False)),
                "owner_type": str(fn.get("owner_type", "") or ""),
                "internal_linkage": fn_probe_entries[id(fn)][0],
                "probe_entry_functions": fn_probe_entries[id(fn)][1],
            }
            for fn in changed_fns
        ],
        "undocumented_contracts": {
            "batch_items": undoc_batch,
            "related_correct_items": undoc_related,
        },
        "q1_requires_caller_functions": True,
        "q1_requires_caller_bullets": True,
        "changed_functions_require_end_line": True,
        "review_requires_q5_probe": True,
        "q3_requires_source_slice_match": True,
        "callers": {
            "functions": callers_by_fn,
            "src_call_sites": src_call_sites,
        },
        "existing_tests": existing_tests,
        "policy_constants": policy_constants_out,
        "helper_symbols": helper_symbols,
        "sweep_lessons": sweep_lessons,
        "reference_lessons": reference_lessons,
        "verdict_hits": verdict_hits,
        "internal_helper_files": helper_files,
        "internal_helpers_count": len(rel_helpers),
    }
    if test_gap_inventory is not None:
        out_prep["test_gap_inventory"] = test_gap_inventory
    return out_prep


def render_markdown(data: dict[str, Any]) -> str:
    json_name = (
        "plan-prep-frozen.json"
        if data.get("schema") == "plan-prep-frozen-v1"
        else "plan-prep.json"
    )
    lines: list[str] = [
        f"# Plan Prep: {data['unit']} batch {data['batch']}",
        "",
        f"- **Schema:** `{data['schema']}`",
        f"- **Unit:** `{data['unit']}` (`{data['card']}`)",
        f"- **Batch:** `{data['batch']}`",
        f"- **Base commit:** `{data['base_commit']}`",
        f"- **Batch ACT IDs:** {', '.join(f'`{i}`' for i in data['batch_act_ids'])}",
        f"- **Remaining APPROVED:** {data['remaining_approved']}",
        f"- **Next proposed ACT ID:** `{data['next_proposed_act']}`",
        "",
        "## Batch ACT Rows and Verdict Item Mapping",
        "",
        "| ACT ID | Kind | Target | Verdict Items | Decision |",
        "|---|---|---|---|---|",
    ]
    for bi in data["batch_items"]:
        vitems = ", ".join(f"Item {x['number']}" for x in bi["verdict_items"]) or "none"
        dec = bi["decision"] or "(none)"
        spans = bi.get("changed_function_spans") or []
        tgt_disp = ", ".join(f"`{s}`" for s in spans) if spans else bi["target"]
        lines.append(
            f"| `{bi['id']}` | `{bi['kind']}` | {tgt_disp} | {vitems} | {lib.escape_pipes(dec)} |"
        )

    lines.extend(["", "## Batch Verdict Item Texts", ""])
    item_entries: dict[tuple[str, int], dict[str, Any]] = {}
    item_acts: dict[tuple[str, int], list[str]] = {}
    for bi in data["batch_items"]:
        for vi in bi["verdict_items"]:
            key = (str(vi.get("verdict_file", "")), int(vi["number"]))
            item_entries.setdefault(key, vi)
            if bi["id"] not in item_acts.setdefault(key, []):
                item_acts[key].append(bi["id"])
    if item_entries:
        for key in sorted(item_entries):
            vi = item_entries[key]
            acts_s = ", ".join(item_acts[key])
            lines.append(
                f"### Item {vi['number']} - {vi['title']} ({vi['verdict']}; {acts_s})"
            )
            lines.append("")
            body_txt = str(vi.get("body", "")).strip()
            if body_txt:
                lines.append(body_txt)
                lines.append("")
    else:
        lines.append("- (none)")

    lines.extend(["", "## Later Batches (APPROVED, not deferred)", ""])
    if data["later_batches"]:
        for lb in data["later_batches"]:
            lines.append(f"- Batch {lb['batch']}: " + ", ".join(f"`{i}`" for i in lb["act_ids"]))
    else:
        lines.append("- (none)")

    lines.extend(["", "## Existing OPEN Rows in This Unit", ""])
    if data["open_unit_rows"]:
        for r in data["open_unit_rows"]:
            lines.append(f"- `{r['id']}` (`{r['kind']}`) {r['target']}")
    else:
        lines.append("- (none)")

    lines.extend(["", "## Changed Functions (this batch only)", ""])
    for fn in data["changed_functions"]:
        extra = ""
        if fn.get("internal_linkage"):
            entries = ", ".join(
                f"`{e['qualified_name']}`" for e in fn.get("probe_entry_functions", [])
            ) or "(none)"
            extra = f" (internal linkage; probe entry: {entries})"
        lines.append(f"- `{fn['qualified_name']}` @ `{_format_fn_loc(fn)}` `{fn['signature']}`{extra}")

    if data.get("test_gap_mode") and isinstance(data.get("test_gap_inventory"), dict):
        tgi = data["test_gap_inventory"]
        lines.extend([
            "",
            "## TEST_GAP Live Inventory (read-only kernel; test-only Q5)",
            "",
            f"- **Pure TEST_GAP mode:** `true` (use `scripts/run_red_test.py --expect-green` for new and `REWRITE-TEST` cases; kernel `nscad/src/` and `nscad/include/` must stay untouched)",
            f"- **NO-OP allowed:** `{str(bool(tgi.get('allow_noop'))).lower()}` (`remaining_gaps`: {len(tgi.get('remaining_gaps', []))})",
            "- **Named decision test files:** " + (
                ", ".join(f"`{f}`" for f in tgi.get("named_decision_files", [])) or "(none)"
            ),
            "",
            "### Unit Functions (for TEST_GAP coverage only; NOT changed_functions)",
            "",
        ])
        for ufn in tgi.get("unit_functions", []):
            lines.append(f"- `{ufn['qualified_name']}` @ `{ufn['file']}:{ufn['line']}` `{ufn['signature']}`")
        lines.extend(["", "### Scoped Public Functions (reviewer zrev-v<k>- probe union must call all)", ""])
        for sfn in tgi.get("scoped_functions", []):
            lines.append(f"- `{sfn['qualified_name']}` @ `{sfn['file']}:{sfn['line']}` `{sfn['signature']}`")
        lines.extend(["", "### Live Test Files and TEST_CASE Inventory", ""])
        for tf in tgi.get("live_test_files", []):
            tcs = ", ".join(f"`{c['name']}` ({c['start_line']}-{c['end_line']})" for c in tf.get("test_cases", [])) or "(none)"
            dec_flag = "; named-in-decision" if tf.get("named_in_decision") else ""
            lines.append(f"- `{tf['file']}` ({tf['origin']}{dec_flag}): {tcs}")
        lines.extend(["", "### Remaining Unpinned Gaps (must be closed in Q5 when non-empty)", ""])
        if tgi.get("remaining_gaps"):
            lines.append("| Function | Channel | Suggested File | Reason |")
            lines.append("|---|---|---|---|")
            for g in tgi["remaining_gaps"]:
                lines.append(
                    f"| `{g['function']}` | `{g['channel']}` | `{g['suggested_file']}` | "
                    f"{lib.escape_pipes(str(g['reason']))} |"
                )
        else:
            lines.append("- (none - all checked channels are pinned on base; verified NO-OP is permitted)")

    lines.extend(["", "## Undocumented Contracts", ""])
    lines.append("### Required (batch items - Q2 must carry DOCUMENT or CHANGE)")
    lines.append("")
    if data["undocumented_contracts"]["batch_items"]:
        for u in data["undocumented_contracts"]["batch_items"]:
            lines.append(f"- `{u['act_id']}` -> Item {u['item']} ({u['verdict']}): {u['title']}")
    else:
        lines.append("- (none)")
    lines.append("")
    lines.append("### Related CORRECT items (informational)")
    lines.append("")
    if data["undocumented_contracts"]["related_correct_items"]:
        for u in data["undocumented_contracts"]["related_correct_items"]:
            lines.append(
                f"- Item {u['item']} ({u['verdict']}, mentions {', '.join(u['mentions'])}): {u['title']}"
            )
    else:
        lines.append("- (none)")

    lines.extend(["", "## Coverage List 1: Callers (Q1 required)", ""])
    for fn in data["callers"]["functions"]:
        lines.append(
            f"- `{fn['qualified_name']}`: direct_callers={fn['direct_callers_count']}, "
            f"affected_modules={fn['affected_modules_count']}, "
            f"transitive_blast_radius={fn['transitive_blast_radius_count']}, "
            f"callees={fn['callees_count']}"
        )
        for dc in fn.get("direct_callers", []):
            qn = str(dc.get("qualified_name", ""))
            short = qn.rsplit("::", 1)[-1] if qn else ""
            if qn:
                cfile = str(dc.get("file", ""))
                cs_lines = [int(x) for x in dc.get("call_site_lines", []) if int(x) > 0]
                cs_part = (
                    " (call sites: " + ", ".join(f"`{cfile}:{ln}`" for ln in cs_lines) + ")"
                    if cs_lines
                    else ""
                )
                lines.append(
                    f"  - direct caller: `{qn}` (short: `{short}`) @ `{cfile}:{dc.get('line', 0)}`{cs_part}"
                )
    lines.append("")
    unique_caller_files = sorted(
        {str(cs["file"]) for cs in data["callers"]["src_call_sites"] if cs.get("file")}
        | {
            str(c["file"])
            for fn in data["callers"]["functions"]
            for c in fn.get("direct_callers", [])
            if c.get("file")
        }
    )
    lines.append(
        f"Source/include caller files (direct + call sites): {len(unique_caller_files)} files, "
        f"{len(data['callers']['src_call_sites'])} call sites (full list in `{json_name}`)"
    )
    for cf in unique_caller_files:
        lines.append(f"- `{cf}`")

    lines.extend(["", "## Coverage List 2: Existing Tests (Q3 required, always on)", ""])
    lines.append(f"Test files: {len(data['existing_tests']['files'])}")
    for tf in data["existing_tests"]["files"]:
        lines.append(f"- `{tf['file']}` ({tf['origin']})")
    lines.append("")
    lines.append(
        f"Test call sites: {len(data['existing_tests']['call_sites'])} (full list in `{json_name}`)"
    )

    lines.extend(["", "## Coverage List 3: Policy Constants (count summary ONLY)", ""])
    if data["policy_constants"]:
        lines.append("| Constant | Tolerance Refs (`src+include`) | Test Grep Hits | Command |")
        lines.append("|---|---:|---:|---|")
        for pc in data["policy_constants"]:
            lines.append(
                f"| `{pc['name']}` | {pc['tolerance_refs_count']} | {pc['test_grep_count']} | `{pc['command']}` |"
            )
    else:
        lines.append("- (none)")

    lines.extend(["", "## Selected Lessons (5 + 5 partition)", ""])
    lines.append("### Sweep Lessons")
    if data["sweep_lessons"]:
        for rec in data["sweep_lessons"]:
            lines.append(f"- `{rec['id']}` (`{rec['category']}`): {rec['title']}")
            if rec.get("anti_pattern"):
                lines.append(f"  - **Anti-Pattern:** {rec['anti_pattern']}")
            if rec.get("verified_rule"):
                lines.append(f"  - **Verified Rule:** {rec['verified_rule']}")
            if rec.get("principle"):
                lines.append(f"  - **Principle:** {rec['principle']}")
            if rec.get("sweep"):
                lines.append(f"  - **Sweep:** {rec['sweep']}")
            for cmd in rec.get("commands", []):
                lines.append(f"  - **Command:** `{cmd}`")
            if rec.get("applies_to"):
                lines.append(f"  - **Applies To:** {rec['applies_to']}")
    else:
        lines.append("- (none)")
    lines.append("")
    lines.append("### Reference-Only Lessons (no verdict table rows)")
    if data["reference_lessons"]:
        for rec in data["reference_lessons"]:
            lines.append(f"- `{rec['id']}` (`{rec['category']}`): {rec['title']}")
            if rec.get("anti_pattern"):
                lines.append(f"  - **Anti-Pattern:** {rec['anti_pattern']}")
            if rec.get("verified_rule"):
                lines.append(f"  - **Verified Rule:** {rec['verified_rule']}")
            if rec.get("principle"):
                lines.append(f"  - **Principle:** {rec['principle']}")
            if rec.get("applies_to"):
                lines.append(f"  - **Applies To:** {rec['applies_to']}")
    else:
        lines.append("- (none)")

    vhits = data["verdict_hits"]
    source_counts: dict[str, int] = {}
    multi_source_count = 0
    for h in vhits:
        srcs = h.get("sources") or ([h["source"]] if h.get("source") else [])
        uniq_srcs = sorted({str(s) for s in srcs if s})
        if len(uniq_srcs) > 1:
            multi_source_count += 1
        for src in uniq_srcs:
            source_counts[src] = source_counts.get(src, 0) + 1

    lines.extend([
        "",
        "## Coverage List 4: Verdict Hits (helpers + sweep lessons)",
        "",
        f"- **Total unique `(file, line)` verdict hits:** {len(vhits)} (full list in `{json_name}`)",
        f"- **Multi-source merged locations:** {multi_source_count}",
        "",
        "| Source | Unique Hits |",
        "|---|---:|",
    ])
    if source_counts:
        for src in sorted(source_counts):
            lines.append(f"| `{src}` | {source_counts[src]} |")
    else:
        lines.append("| (none) | 0 |")

    lines.extend([
        "",
        "### Compact Verdict Hit List",
        "",
        "| File:Line | Unit (Status) | Open ACTs | Sources | Snippet |",
        "|---|---|---|---|---|",
    ])
    if vhits:
        for h in vhits:
            loc = f"`{h['file']}:{h['line']}`"
            ow = h.get("owning_unit") or {}
            unit_s = f"{ow.get('unit', 'unknown')} ({ow.get('status', 'UNKNOWN')})"
            oacts = ", ".join(h.get("existing_open_acts", [])) or "-"
            srcs_l = h.get("sources") or ([h["source"]] if h.get("source") else [])
            srcs_s = ", ".join(str(s) for s in srcs_l)
            snip_raw = " ".join(str(h.get("snippet", "")).split())
            if len(snip_raw) > 120:
                snip_raw = snip_raw[:117] + "..."
            snip_s = lib.escape_pipes(snip_raw)
            lines.append(
                f"| {loc} | {lib.escape_pipes(unit_s)} | {lib.escape_pipes(oacts)} | "
                f"{lib.escape_pipes(srcs_s)} | `{snip_s}` |"
            )
    else:
        lines.append("| (none) | - | - | - | - |")

    lines.extend([
        "",
        f"## Relevant Internal Helpers ({data['internal_helpers_count']} defs in {len(data['internal_helper_files'])} files)",
        "",
    ])
    for hf in data["internal_helper_files"]:
        lines.append(f"- `{hf}`")
    lines.append("")
    return "\n".join(lines)


# ---------------------------------------------------------------------------
# Draft generators (--draft-dir, strictly outside plan folder)
# ---------------------------------------------------------------------------

def build_verdicts_draft(data: dict[str, Any]) -> dict[str, Any]:
    """Generate verdicts-draft.json with safe mechanical pre-fills and TODO elsewhere."""
    existing_test_files = {str(t["file"]) for t in data["existing_tests"]["files"]}
    direct_caller_files = (
        {
            str(c["file"])
            for fn in data["callers"]["functions"]
            for c in fn.get("direct_callers", [])
            if c.get("file")
        }
        | {
            str(cs["file"])
            for cs in data["callers"]["src_call_sites"]
            if cs.get("file")
        }
    )
    unit_files = set(str(f) for f in data.get("unit_files", []))
    cur_unit = str(data.get("unit", ""))
    verdict_cited_files: set[str] = set()
    for bi in data.get("batch_items", []):
        for vi in bi.get("verdict_items", []):
            verdict_cited_files.update(lib.file_refs(str(vi.get("body", ""))))

    entries: list[dict[str, Any]] = []
    for h in data["verdict_hits"]:
        f = str(h["file"])
        line = int(h["line"])
        owner = h.get("owning_unit") or {}
        owner_status = str(owner.get("status", ""))
        owner_unit = str(owner.get("unit", ""))
        if f.startswith("nscad/tests/") and f not in existing_test_files:
            verdict = "TEST_FILE"
            reason = "Test file outside batch existing_tests and FrozenBits pin files."
        elif (
            owner_status.startswith("AUDITED")
            and not f.startswith("nscad/tests/")
            and not f.startswith("nscad/include/")
            and not f.startswith("nscad/src/internal/")
            and f not in direct_caller_files
            and f not in unit_files
            and f not in verdict_cited_files
            and owner_unit != cur_unit
        ):
            verdict = "ALREADY_AUDITED"
            reason = (
                f"Closed external non-caller unit {owner_unit} "
                "(not a shared header or direct caller)."
            )
        else:
            verdict = "TODO"
            reason = "TODO"
        entries.append({
            "file": f,
            "line": line,
            "verdict": verdict,
            "reason": reason,
            "ref": "",
        })
    return {
        "schema": "plan-verdicts-v1",
        "plan_file": "plan-v1.md",
        "prep_file": "plan-prep.json",
        "entries": entries,
    }


def build_plan_skeleton(data: dict[str, Any]) -> str:
    """Generate mechanical plan-skeleton.md boilerplate (no Q5 code or measurements)."""
    act_list = ", ".join(data["batch_act_ids"])
    verdict_files = ", ".join(f"`{p}`" for p in data.get("verdict_files", [])) or "(none)"
    lines: list[str] = [
        f"# Fix Plan - {data['unit']} batch {data['batch']} ({act_list})",
        "",
        "- **Plan Format:** `plan-v2-schema`",
        "- **Plan Status:** `DRAFT`",
        f"- **Unit:** `{data['unit']}` (`{data['card']}`)",
        f"- **Batch:** `{data['batch']}`",
        f"- **Base commit:** `{data['base_commit']}`",
        f"- **Verdict source:** {verdict_files}",
        "",
        "## Files Permitted to Edit in Phase 4",
        "",
        "- TODO: list every nscad/ file modified in Q5.",
        "",
        "## 1. Scope",
        "",
        "| ID | Kind | Target | Included? | Edit |",
        "|---|---|---|---|---|",
    ]
    for bi in data["batch_items"]:
        dec = bi["decision"] or "(none)"
        spans = bi.get("changed_function_spans") or []
        tgt_disp = ", ".join(f"`{s}`" for s in spans) if spans else bi["target"]
        lines.append(
            f"| `{bi['id']}` | `{bi['kind']}` | {tgt_disp} | Yes | TODO ({lib.escape_pipes(dec)}) |"
        )

    lines.extend(["", "### Later Batches (APPROVED, not deferred)", ""])
    if data["later_batches"]:
        for lb in data["later_batches"]:
            for aid in lb["act_ids"]:
                lines.append(f"- `{aid}`: `APPROVED (batch {lb['batch']})`")
    else:
        lines.append("- (none)")

    lines.extend(["", "### Existing OPEN Rows in This Unit", ""])
    if data["open_unit_rows"]:
        for r in data["open_unit_rows"]:
            lines.append(f"- `{r['id']}` (`{r['kind']}`) {r['target']} (`OPEN`)")
    else:
        lines.append("- (none)")

    if data["policy_constants"]:
        lines.extend(["", "### Policy Constants Summary", ""])
        for pc in data["policy_constants"]:
            lines.append(
                f"- `{pc['name']}` has {pc['tolerance_refs_count']} refs across src and include "
                f"({pc['test_grep_count']} test hits)."
            )

    caller_files = sorted(
        {str(cs["file"]) for cs in data["callers"]["src_call_sites"] if cs.get("file")}
        | {
            str(c["file"])
            for fn in data["callers"]["functions"]
            for c in fn.get("direct_callers", [])
            if c.get("file")
        }
    )
    changed_names = [str(fn["name"]) for fn in data["changed_functions"]]

    direct_callers_by_file: dict[str, dict[tuple[int, str], list[int]]] = {}
    for fn in data["callers"]["functions"]:
        for dc in fn.get("direct_callers", []):
            cf = str(dc.get("file", ""))
            qn = str(dc.get("qualified_name", ""))
            dline = int(dc.get("line", 0))
            short = qn.rsplit("::", 1)[-1] if qn else ""
            cs_lines = [int(x) for x in dc.get("call_site_lines", []) if int(x) > 0]
            if cf and short:
                bucket = direct_callers_by_file.setdefault(cf, {}).setdefault((dline, short), [])
                for ln in cs_lines:
                    if ln not in bucket:
                        bucket.append(ln)
                bucket.sort()

    lines.extend(["", "## 2. Batch Callers and Existing Tests", ""])
    lines.append("### Q1. Impact map")
    lines.append("")
    if data["changed_functions"]:
        fn_parts = [f"`{fn['name']}` (`{_format_fn_loc(fn)}`)" for fn in data["changed_functions"]]
        ev_parts = [f"EV:SOURCE {_format_fn_loc(fn)}" for fn in data["changed_functions"]]
        lines.append("- Changed functions: " + ", ".join(fn_parts) + ". " + " ".join(ev_parts))
    elif changed_names:
        lines.append("- Changed functions: " + ", ".join(f"`{n}`" for n in changed_names))
    if caller_files:
        for cf in caller_files:
            dc_map = direct_callers_by_file.get(cf, {})
            if dc_map:
                for (dline, short), cs_lines in sorted(dc_map.items()):
                    req_lines = cs_lines if cs_lines else ([dline] if dline > 0 else [])
                    head_loc = f"`{cf}:{req_lines[0]}`" if req_lines else f"`{cf}`"
                    ev_tags = " ".join(f"EV:SOURCE {cf}:{ln}" for ln in req_lines)
                    ev_suffix = f" {ev_tags}" if ev_tags else ""
                    lines.append(
                        f"- {head_loc} (`{short}`): TODO state exact branch outcome at each call site "
                        f"(one bullet per direct caller; cite exact `file:line`).{ev_suffix}"
                    )
            else:
                lines.append(f"- `{cf}`: TODO caller/declaration impact note.")
    else:
        lines.append("- No external caller files found.")
    lines.append("")
    lines.append("### Q3. Existing tests")
    lines.append("")
    if data["existing_tests"]["files"]:
        for tf in data["existing_tests"]["files"]:
            lines.append(f"- `{tf['file']}` ({tf['origin']})")
    else:
        lines.append("- (none)")

    undoc_by_act: dict[str, list[dict[str, Any]]] = {}
    for u in data["undocumented_contracts"]["batch_items"]:
        undoc_by_act.setdefault(str(u["act_id"]), []).append(u)

    for idx_i, bi in enumerate(data["batch_items"], start=3):
        aid = bi["id"]
        spans = bi.get("changed_function_spans") or []
        hdr_tgt = ", ".join(f"`{s}`" for s in spans) if spans else bi["target"]
        lines.extend([
            "",
            f"## {idx_i}. {aid} - {bi['kind']} ({hdr_tgt})",
            "",
            "### Q2. Breakage and contract risk",
            "",
        ])
        if aid in undoc_by_act:
            for u in undoc_by_act[aid]:
                lines.append(
                    f"- Undocumented contract: TODO (choose DOCUMENT or CHANGE) for Item {u['item']} ({u['title']})."
                )
        else:
            lines.append("- TODO: contract and breakage notes.")
        lines.extend([
            "",
            "### Q4. New test requirements",
            "",
            (
                "- TODO: list new `TEST_CASE(...)` and `REWRITE-TEST: <name>` with "
                "`run_red_test.py --expect-green` `EV:MEASURED` citations (all GREEN on base at -O0 and -O2)."
                if data.get("test_gap_mode")
                else "- TODO: list new `TEST_CASE(...)` and `REWRITE-TEST: <name>` with `EV:MEASURED` red-run citations."
            ),
            "",
            "### Q5. Edit specification",
            "",
            (
                "- TODO: add strict 4-op blocks targeting ONLY `nscad/tests/` to close every row in `Remaining Unpinned Gaps` "
                "(or `- **NO-OP:** <reason>` ONLY when `remaining_gaps` is empty and `allow_noop` is true)."
                if data.get("test_gap_mode")
                else "- TODO: add strict 4-op blocks (`OP: REPLACE`, `OP: INSERT_AFTER`, `OP: APPEND`, `OP: CREATE`) or `- **NO-OP:** <reason>`."
            ),
        ])

    lines.extend([
        "",
        "## Proposed Backlog Additions",
        "",
        f"Next free proposed ACT ID: `{data['next_proposed_act']}`.",
        "",
        "| ID | Target | Summary |",
        "|---|---|---|",
        "| TODO | TODO | TODO |",
        "",
    ])
    return "\n".join(lines)


def write_drafts(data: dict[str, Any], draft_dir: Path) -> tuple[Path, Path]:
    """Write verdicts-draft.json and plan-skeleton.md into draft_dir."""
    draft_verdicts = build_verdicts_draft(data)
    verdicts_text = json.dumps(draft_verdicts, indent=2, sort_keys=False, ensure_ascii=True) + "\n"
    skeleton_text = build_plan_skeleton(data)
    for label, text in (("verdicts-draft.json", verdicts_text), ("plan-skeleton.md", skeleton_text)):
        probs = lib.ascii_problems(text.encode("utf-8"), label)
        if probs:
            raise Refused(f"non-ASCII output in {label}: " + lib.summarize(probs))
    draft_dir.mkdir(parents=True, exist_ok=True)
    vpath = draft_dir / "verdicts-draft.json"
    spath = draft_dir / "plan-skeleton.md"
    lib.write_text(vpath, verdicts_text)
    lib.write_text(spath, skeleton_text)
    return vpath, spath


# ---------------------------------------------------------------------------
# Round 1 review freeze (--freeze)
# ---------------------------------------------------------------------------

ROUND1_SWEEP_LINE_RE = re.compile(
    r"^\s*(?:[-*]\s+)?(?:\*\*)?ROUND1-SWEEP(?:\*\*)?:\s*(.+)$",
    re.I,
)
ADDITIONAL_SWEEP_HEAD_RE = re.compile(r"^#{2,3}\s+Additional Sweep Commands\b", re.I)


def extract_round1_extra_grep_specs(review_text: str) -> list[dict[str, Any]]:
    """Extract extra grep sweep commands declared in plan-review-v1.md."""
    lines = review_text.splitlines()
    raw_cmds: list[str] = []
    seen_cmds: set[str] = set()

    def push_cmd(cmd: str) -> None:
        c = cmd.strip()
        if c.startswith("grep ") and c not in seen_cmds:
            seen_cmds.add(c)
            raw_cmds.append(c)

    in_add_sec = False
    add_sec_level = 0
    fence_len = 0
    for ln in lines:
        s = ln.strip()
        fm = re.match(r"^\s*(" + lib.BT + r"{3,})", ln)
        if fm:
            flen = len(fm.group(1))
            if fence_len == 0:
                fence_len = flen
                continue
            if flen >= fence_len and s == lib.BT * flen:
                fence_len = 0
                continue
        if fence_len:
            if in_add_sec and s.startswith("grep "):
                push_cmd(s)
            continue

        hm = re.match(r"^(#{1,6})\s+(.*)$", ln)
        if hm:
            lvl = len(hm.group(1))
            if ADDITIONAL_SWEEP_HEAD_RE.match(ln):
                in_add_sec = True
                add_sec_level = lvl
            elif in_add_sec and lvl <= add_sec_level:
                in_add_sec = False
            continue

        if in_add_sec:
            for bt_cmd in BACKTICK_RE.findall(ln):
                if bt_cmd.strip().startswith("grep "):
                    push_cmd(bt_cmd)
            continue

        rm = ROUND1_SWEEP_LINE_RE.match(ln)
        if rm:
            payload = rm.group(1).strip()
            bt_hits = [b.strip() for b in BACKTICK_RE.findall(payload) if b.strip().startswith("grep ")]
            if bt_hits:
                for b in bt_hits:
                    push_cmd(b)
            elif payload.startswith("grep "):
                push_cmd(payload)

    if not raw_cmds:
        return []
    return extract_grep_specs("\n".join(f"{lib.BT}{c}{lib.BT}" for c in raw_cmds))


def freeze_prep(
    root: Path,
    prep_path: Path,
    review_path: Path,
    out_dir: Path,
) -> dict[str, Any]:
    """Produce plan-prep-frozen.{json,md} from plan-prep.json and plan-review-v1.md."""
    if not prep_path.is_file():
        raise Refused(f"prep file {prep_path} not found")
    if not review_path.is_file():
        raise Refused(f"review file {review_path} not found")
    data = json.loads(lib.read_text(prep_path))
    if not isinstance(data, dict) or data.get("schema") != "plan-prep-v1":
        raise Refused(
            f"{prep_path} must have schema 'plan-prep-v1', got "
            f"{data.get('schema') if isinstance(data, dict) else None!r}"
        )
    review_text = lib.read_text(review_path)
    extra_specs = extract_round1_extra_grep_specs(review_text)

    verdict_hits = deduplicate_verdict_hits(list(data.get("verdict_hits", [])))
    existing_locs = {(str(h["file"]), int(h["line"])) for h in verdict_hits}
    new_locs: set[tuple[str, int]] = set()
    merged_locs: set[tuple[str, int]] = set()
    extra_cmds = [format_grep_cmd(sp) for sp in extra_specs]

    if extra_specs:
        units_path = root / "audits" / "units.json"
        index_path = root / "wiki" / "_generated" / "codebase_index.json"
        backlog_path = root / "actions" / "backlog.md"
        units = lib.load_units(root) if units_path.is_file() else None
        index_data = json.loads(lib.read_text(index_path)) if index_path.is_file() else None
        open_all_rows = (
            [it for it in lib.Backlog(lib.read_text(backlog_path)).items() if it.status == "OPEN"]
            if backlog_path.is_file()
            else []
        )
        for sp, cmd in zip(extra_specs, extra_cmds):
            for h in scan_grep_spec(root, sp):
                loc = (h["file"], int(h["line"]))
                if loc in existing_locs:
                    merged_locs.add(loc)
                else:
                    new_locs.add(loc)
                if units is not None and index_data is not None:
                    owner = owning_unit_for(h["file"], h["line"], units, index_data)
                    open_acts = open_acts_for_hit(h["file"], h["line"], open_all_rows, index_data)
                else:
                    owner = {"unit": "unknown", "status": "UNKNOWN"}
                    open_acts = []
                verdict_hits.append({
                    "source": "round1-review",
                    "command": cmd,
                    "file": h["file"],
                    "line": h["line"],
                    "owning_unit": owner,
                    "existing_open_acts": open_acts,
                    "snippet": h["snippet"],
                })
        verdict_hits = deduplicate_verdict_hits(verdict_hits)

    added_count = len(new_locs)
    merged_count = len(merged_locs)

    frozen = dict(data)
    frozen["schema"] = "plan-prep-frozen-v1"
    frozen["q1_requires_caller_functions"] = True
    frozen["q1_requires_caller_bullets"] = True
    frozen["changed_functions_require_end_line"] = True
    frozen["review_requires_q5_probe"] = True
    frozen["q3_requires_source_slice_match"] = True
    frozen["frozen_from_review"] = review_path.name
    frozen["round1_extra_commands"] = extra_cmds
    frozen["round1_extra_hits_count"] = added_count
    frozen["round1_merged_hits_count"] = merged_count
    frozen["verdict_hits"] = verdict_hits

    json_text = json.dumps(frozen, indent=2, sort_keys=False, ensure_ascii=True) + "\n"
    md_text = render_markdown(frozen)
    if extra_cmds:
        add_lines = [
            "",
            "## Round 1 Frozen Sweep Additions",
            "",
            f"- **Source review:** `{review_path.name}`",
            f"- **Added new unique verdict hits:** {added_count}",
            f"- **Merged into existing verdict hits:** {merged_count}",
            "",
        ]
        for cmd in extra_cmds:
            add_lines.append(f"- `{cmd}`")
        add_lines.append("")
        md_text = md_text.rstrip("\n") + "\n" + "\n".join(add_lines)

    for label, text in (("plan-prep-frozen.json", json_text), ("plan-prep-frozen.md", md_text)):
        probs = lib.ascii_problems(text.encode("utf-8"), label)
        if probs:
            raise Refused(f"non-ASCII output in {label}: " + lib.summarize(probs))

    out_dir.mkdir(parents=True, exist_ok=True)
    lib.write_text(out_dir / "plan-prep-frozen.json", json_text)
    lib.write_text(out_dir / "plan-prep-frozen.md", md_text)
    return frozen


# ---------------------------------------------------------------------------
# Pre-review Q5 newly introduced helper scan (--q5-scan)
# ---------------------------------------------------------------------------

def q5_helper_scan(
    root: Path,
    plan_path: Path,
    prep_path: Path,
    out_dir: Path,
) -> dict[str, Any]:
    """Scan Q5 non-test ops for newly introduced helper names and write plan-prep-q5-vN.{json,md}.

    Leaves plan-prep.json and plan-prep.md untouched.
    """
    import plan_schema

    if not plan_path.is_file():
        raise Refused(f"plan file {plan_path} not found")
    if not prep_path.is_file():
        raise Refused(f"prep file {prep_path} not found")
    prep = json.loads(lib.read_text(prep_path))
    if not isinstance(prep, dict):
        raise Refused(f"{prep_path} must be a JSON object")

    plan_text = lib.read_text(plan_path)
    ver = plan_schema.plan_version_number(plan_path.name)
    changed_names = {
        str(fn.get("name", ""))
        for fn in prep.get("changed_functions", [])
        if isinstance(fn, dict) and fn.get("name")
    }
    prod_ops = plan_schema.q5_non_test_ops(plan_text, plan_path.name)

    new_helpers: set[str] = set()
    for op in prod_ops:
        code = op.replacement if op.kind == "REPLACE" else op.content
        if not code:
            continue
        post_defs = {
            str(f.get("short_name", ""))
            for f in lib.parse_cpp_functions(code)
            if f.get("is_definition") and f.get("short_name")
        }
        base_defs: set[str] = set()
        if op.kind == "REPLACE" and op.lines is not None:
            bpath = root / op.file
            if bpath.is_file():
                blines = lib.read_text(bpath).splitlines()
                s0 = max(0, op.lines[0] - 1)
                e0 = min(len(blines), op.lines[1])
                base_slice = "\n".join(blines[s0:e0])
                base_defs = {
                    str(f.get("short_name", ""))
                    for f in lib.parse_cpp_functions(base_slice)
                    if f.get("is_definition") and f.get("short_name")
                }
        for name in post_defs - base_defs - changed_names:
            if name and not name.startswith("~") and not name.startswith("operator"):
                new_helpers.add(name)

    units_path = root / "audits" / "units.json"
    index_path = root / "wiki" / "_generated" / "codebase_index.json"
    backlog_path = root / "actions" / "backlog.md"
    units = lib.load_units(root) if units_path.is_file() else None
    index_data = json.loads(lib.read_text(index_path)) if index_path.is_file() else None
    open_all_rows = (
        [it for it in lib.Backlog(lib.read_text(backlog_path)).items() if it.status == "OPEN"]
        if backlog_path.is_file()
        else []
    )

    existing_locs = {
        (str(h.get("file", "")), int(h.get("line", 0)))
        for h in prep.get("verdict_hits", [])
        if h.get("file") and int(h.get("line", 0)) > 0
    }
    raw_hits: list[dict[str, Any]] = []
    for hname in sorted(new_helpers):
        cmd = f"grep -En '(?<![A-Za-z0-9_]){hname}\\s*\\(' nscad/src nscad/include nscad/tests"
        for h in scan_helper_symbol(root, hname):
            loc = (h["file"], int(h["line"]))
            if loc in existing_locs:
                continue
            if units is not None and index_data is not None:
                owner = owning_unit_for(h["file"], h["line"], units, index_data)
                open_acts = open_acts_for_hit(h["file"], h["line"], open_all_rows, index_data)
            else:
                owner = {"unit": "unknown", "status": "UNKNOWN"}
                open_acts = []
            raw_hits.append({
                "source": f"q5-helper:{hname}",
                "command": cmd,
                "file": h["file"],
                "line": h["line"],
                "owning_unit": owner,
                "existing_open_acts": open_acts,
                "snippet": h["snippet"],
            })
    verdict_hits = deduplicate_verdict_hits(raw_hits)

    out_data: dict[str, Any] = {
        "schema": "plan-prep-q5-v1",
        "unit": str(prep.get("unit", "")),
        "batch": int(prep.get("batch", 0)),
        "plan_file": plan_path.name,
        "prep_file": prep_path.name,
        "new_helper_names": sorted(new_helpers),
        "verdict_hits": verdict_hits,
    }
    jname = f"plan-prep-q5-v{ver}.json"
    mname = f"plan-prep-q5-v{ver}.md"
    json_text = json.dumps(out_data, indent=2, sort_keys=False, ensure_ascii=True) + "\n"

    md_lines = [
        f"# Plan Prep Q5 Helper Scan: {out_data['unit']} batch {out_data['batch']} ({plan_path.name})",
        "",
        f"- **Schema:** `plan-prep-q5-v1`",
        f"- **Plan:** `{plan_path.name}`",
        f"- **Base Prep:** `{prep_path.name}`",
        f"- **Newly introduced Q5 helpers:** "
        + (", ".join(f"`{n}`" for n in out_data["new_helper_names"]) or "(none)"),
        f"- **New unique verdict hits:** {len(verdict_hits)}",
        "",
    ]
    if verdict_hits:
        md_lines.append("| File:Line | Owner | Open ACTs | Sources | Snippet |")
        md_lines.append("|---|---|---|---|---|")
        for h in verdict_hits:
            ow = h["owning_unit"]
            ow_s = f"{ow['unit']} ({ow['status']})"
            acts_s = ", ".join(h["existing_open_acts"]) or "-"
            srcs_s = ", ".join(h["sources"])
            snip = lib.escape_pipes(str(h["snippet"]))[:120]
            md_lines.append(
                f"| `{h['file']}:{h['line']}` | {lib.escape_pipes(ow_s)} | "
                f"{lib.escape_pipes(acts_s)} | {lib.escape_pipes(srcs_s)} | `{snip}` |"
            )
    else:
        md_lines.append("- No additional verdict hits outside the base prep.")
    md_text = "\n".join(md_lines) + "\n"

    for label, text in ((jname, json_text), (mname, md_text)):
        probs = lib.ascii_problems(text.encode("utf-8"), label)
        if probs:
            raise Refused(f"non-ASCII output in {label}: " + lib.summarize(probs))

    out_dir.mkdir(parents=True, exist_ok=True)
    lib.write_text(out_dir / jname, json_text)
    lib.write_text(out_dir / mname, md_text)
    return out_data


def main() -> int:
    ap = argparse.ArgumentParser(
        description="Generate deterministic Phase 3 plan-prep.{json,md}, --q5-scan sidecar, or --freeze."
    )
    ap.add_argument("--freeze", action="store_true",
                    help="Freeze plan-prep.json + plan-review-v1.md into plan-prep-frozen.{json,md}")
    ap.add_argument("--q5-scan", action="store_true",
                    help="Scan newly introduced Q5 helper names into plan-prep-q5-vN.{json,md}")
    ap.add_argument("--prep", metavar="FILE", help="Input plan-prep*.json (for --freeze or --q5-scan)")
    ap.add_argument("--review", metavar="FILE", help="Input plan-review-v1.md (for --freeze)")
    ap.add_argument("--plan", metavar="FILE", help="Input plan-vN.md (for --q5-scan)")
    ap.add_argument("--unit", help="Audit unit id from audits/units.json")
    ap.add_argument("--batch", type=int, help="Batch number N (>= 1)")
    ap.add_argument("--out-dir", required=True, metavar="DIR", help="Output directory")
    ap.add_argument("--draft-dir", metavar="DIR",
                    help="Optional scratch dir for verdicts-draft.json and plan-skeleton.md (must be outside --out-dir)")
    ap.add_argument("--root", metavar="DIR", help="Repository root (default: parent of scripts/)")
    ap.add_argument("--act-ids", metavar="IDS", help="Optional comma-separated ACT id override")
    args = ap.parse_args()

    root = Path(args.root).resolve() if args.root else lib.DEFAULT_ROOT
    out_dir = Path(args.out_dir)

    if args.q5_scan:
        if not args.prep or not args.plan:
            print("Error: --q5-scan requires --prep and --plan", file=sys.stderr)
            return 2
        try:
            q5_out = q5_helper_scan(root, Path(args.plan), Path(args.prep), out_dir)
        except Refused as exc:
            print(f"REFUSED: {exc}", file=sys.stderr)
            return 1
        except (ValueError, OSError, json.JSONDecodeError) as exc:
            print(f"Error: {exc}", file=sys.stderr)
            return 2
        print(
            f"plan_prep_q5_scan: plan={q5_out['plan_file']} "
            f"helpers={len(q5_out['new_helper_names'])} "
            f"new_hits={len(q5_out['verdict_hits'])} out={out_dir}"
        )
        return 0

    if args.freeze:
        if not args.prep or not args.review:
            print("Error: --freeze requires --prep and --review", file=sys.stderr)
            return 2
        try:
            frozen = freeze_prep(root, Path(args.prep), Path(args.review), out_dir)
        except Refused as exc:
            print(f"REFUSED: {exc}", file=sys.stderr)
            return 1
        except (ValueError, OSError, json.JSONDecodeError) as exc:
            print(f"Error: {exc}", file=sys.stderr)
            return 2
        print(
            f"plan_prep_freeze: unit={frozen.get('unit')} batch={frozen.get('batch')} "
            f"extra_cmds={len(frozen['round1_extra_commands'])} "
            f"extra_hits={frozen['round1_extra_hits_count']} "
            f"merged_hits={frozen['round1_merged_hits_count']} "
            f"verdict_hits={len(frozen['verdict_hits'])} out={out_dir}"
        )
        return 0

    if not args.unit or args.batch is None:
        print("Error: --unit and --batch are required (unless --freeze is used)", file=sys.stderr)
        return 2
    if not lib.UNIT_ID_RE.match(args.unit):
        print(f"Error: invalid unit id {args.unit!r}", file=sys.stderr)
        return 2
    if args.batch < 1:
        print("Error: --batch must be >= 1", file=sys.stderr)
        return 2
    draft_dir = Path(args.draft_dir) if args.draft_dir else None
    if draft_dir is not None:
        out_res = out_dir.resolve()
        draft_res = draft_dir.resolve()
        if draft_res == out_res or out_res in draft_res.parents:
            print("Error: --draft-dir must be outside --out-dir", file=sys.stderr)
            return 2
    act_override = [s.strip() for s in args.act_ids.split(",") if s.strip()] if args.act_ids else None

    try:
        data = build_prep(root, args.unit, args.batch, act_ids_override=act_override)
    except Refused as exc:
        print(f"REFUSED: {exc}", file=sys.stderr)
        return 1
    except lib.UnitScopeError as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        return 1
    except (ValueError, OSError, json.JSONDecodeError) as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 2

    json_text = json.dumps(data, indent=2, sort_keys=False, ensure_ascii=True) + "\n"
    md_text = render_markdown(data)
    for label, text in (("plan-prep.json", json_text), ("plan-prep.md", md_text)):
        probs = lib.ascii_problems(text.encode("utf-8"), label)
        if probs:
            print("REFUSED: non-ASCII output: " + lib.summarize(probs), file=sys.stderr)
            return 1

    out_dir.mkdir(parents=True, exist_ok=True)
    lib.write_text(out_dir / "plan-prep.json", json_text)
    lib.write_text(out_dir / "plan-prep.md", md_text)
    draft_note = ""
    if draft_dir is not None:
        try:
            write_drafts(data, draft_dir)
        except Refused as exc:
            print(f"REFUSED: {exc}", file=sys.stderr)
            return 1
        draft_note = f" draft_dir={draft_dir}"
    print(
        f"plan_prep: unit={data['unit']} batch={data['batch']} "
        f"acts={len(data['batch_act_ids'])} changed_fns={len(data['changed_functions'])} "
        f"sweep_lessons={len(data['sweep_lessons'])} ref_lessons={len(data['reference_lessons'])} "
        f"verdict_hits={len(data['verdict_hits'])} out={out_dir}{draft_note}"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
