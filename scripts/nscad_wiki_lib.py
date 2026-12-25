#!/usr/bin/env python3
"""
Shared helpers for the deterministic NSCAD_WIKI audit scripts
(unit_backlog.py, archive_audit.py, close_audit_meta.py, gate_phase.py, evidence_check.py).

This module is a library, not a command. It only reads and parses
audits/units.json, actions/backlog.md, actions/plan-<unit>-<N>.md and git state, and it
offers small text-edit helpers that return new text; the callers decide what to write.
Everything here is pure ASCII.
"""

from __future__ import annotations

import json
import posixpath
import re
import subprocess
from dataclasses import dataclass
from pathlib import Path
from typing import Any

BT = chr(96)
DEFAULT_ROOT = Path(__file__).resolve().parent.parent

UNIT_ID_RE = re.compile(r"^[a-z0-9][a-z0-9_-]{0,25}$")
SHA_RE = re.compile(r"^[0-9a-f]{7,40}$")
# One ACT id pattern for every script. A "PROPOSED:" prefix marks an id the plan only proposes
# (not in the backlog yet); the lookbehind keeps such ids out of every ACT_ID_RE match.
ACT_ID_RE = re.compile(r"(?<!PROPOSED:)ACT-[A-Z0-9]+(?:-[A-Z0-9]+)*-[0-9]+(?![0-9\[])")
PROPOSED_ACT_RE = re.compile(r"PROPOSED:(ACT-[A-Z0-9]+(?:-[A-Z0-9]+)*-[0-9]+(?![0-9\[]))")
KINDS = ("DEFECT", "DESIGN_DECISION", "TEST_GAP")
STATUS_WORDS = ("OPEN", "APPROVED", "FIXED", "WONTFIX")
CARD_HEADING = "## Approved Audits"
FILE_REF_RE = re.compile(r"[A-Za-z0-9_][A-Za-z0-9_./+-]*\.(?:hpp|h|cpp|c|cc|txt|cmake|md|json)\b")
SECTION_RE = re.compile(r"^### " + BT + r"([^" + BT + r"]+)" + BT + r"(?: \((.*)\))?\s*$")
PLAN_STATUS_LINE_RE = re.compile(r"^- \*\*Plan Status:\*\*.*$", re.M)
PLAN_STATUS_RE = re.compile(r"Plan Status:\W*(DRAFT|APPROVED|COMPLETED)\b")


# ---------------------------------------------------------------------------
# Files and text
# ---------------------------------------------------------------------------

def read_text(path: Path) -> str:
    with open(path, "r", encoding="utf-8", newline="") as fh:
        return fh.read()


def write_text(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="") as fh:
        fh.write(text)


def ascii_problems(raw: bytes, label: str) -> list[str]:
    """Same rule as gate_phase.ascii_problems: no byte above 0x7E, no control byte except TAB."""
    problems: list[str] = []
    for lineno, line in enumerate(raw.splitlines(), start=1):
        for b in line:
            if b < 0x20 and b != 0x09:
                problems.append(f"{label}:{lineno}: control byte 0x{b:02x}")
                break
            if b > 0x7E:
                problems.append(f"{label}:{lineno}: non-ASCII byte 0x{b:02x}")
                break
    return problems


def summarize(items: list[str], limit: int = 8) -> str:
    if len(items) <= limit:
        return "; ".join(items)
    return "; ".join(items[:limit]) + f"; (+{len(items) - limit} more)"


def split_cells(line: str) -> list[str]:
    s = line.strip()
    if s.startswith("|"):
        s = s[1:]
    if s.endswith("|") and not s.endswith("\\|"):
        s = s[:-1]
    return [c.strip() for c in re.split(r"(?<!\\)\|", s)]


def join_cells(cells: list[str]) -> str:
    return "| " + " | ".join(cells) + " |"


def unbt(cell: str) -> str:
    return cell.strip().strip(BT + "*").strip()


def escape_pipes(text: str) -> str:
    return re.sub(r"(?<!\\)\|", r"\\|", text)


# ---------------------------------------------------------------------------
# Git
# ---------------------------------------------------------------------------

def git(root: Path, *args: str) -> tuple[int, str]:
    try:
        proc = subprocess.run(["git", *args], cwd=str(root), stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT, text=True, errors="replace")
    except OSError as exc:
        return 127, f"cannot run git: {exc}"
    return proc.returncode, proc.stdout


def is_git_root(root: Path) -> bool:
    rc, out = git(root, "rev-parse", "--show-toplevel")
    return rc == 0 and Path(out.strip()).resolve() == root.resolve()


def nscad_head(root: Path) -> str | None:
    rc, out = git(root, "log", "-1", "--format=%h", "--", "nscad")
    out = out.strip()
    return out if rc == 0 and out else None


def nscad_dirty(root: Path) -> list[str]:
    rc, out = git(root, "status", "--short", "nscad")
    return [ln for ln in out.splitlines() if ln.strip()] if rc == 0 else []


def same_commit(a: str | None, b: str | None) -> bool:
    if not a or not b:
        return False
    return a.startswith(b) or b.startswith(a)


# ---------------------------------------------------------------------------
# audits/units.json
# ---------------------------------------------------------------------------

def load_units(root: Path) -> dict[str, Any]:
    path = root / "audits" / "units.json"
    return json.loads(read_text(path))


def find_unit(units: dict[str, Any], unit_id: str) -> dict[str, Any] | None:
    for key in ("vertical_units", "horizontal_units"):
        for u in units.get(key, []):
            if u.get("id") == unit_id:
                return u
    return None


def all_units(units: dict[str, Any]) -> list[dict[str, Any]]:
    out: list[dict[str, Any]] = []
    for key in ("vertical_units", "horizontal_units"):
        out.extend(units.get(key, []))
    return out


# ---------------------------------------------------------------------------
# File reference matching
# ---------------------------------------------------------------------------

def file_refs(text: str) -> list[str]:
    """Every file-like token in a backlog Target cell, without the :line suffix."""
    seen: list[str] = []
    for m in FILE_REF_RE.finditer(text.replace(BT, " ")):
        ref = m.group(0)
        if ref.startswith("./"):
            ref = ref[2:]
        if ref not in seen:
            seen.append(ref)
    return seen


def ref_matches(ref: str, unit_file: str) -> bool:
    """A full path matches on equality or on a path-boundary suffix; a bare name matches the basename."""
    if ref == unit_file:
        return True
    if "/" in ref:
        return unit_file.endswith("/" + ref)
    return unit_file.rsplit("/", 1)[-1] == ref


def matched_unit_files(refs: list[str], unit_files: list[str]) -> list[str]:
    out: list[str] = []
    for uf in unit_files:
        if any(ref_matches(r, uf) for r in refs) and uf not in out:
            out.append(uf)
    return out


def is_test_ref(ref: str) -> bool:
    return ref.startswith("nscad/tests/") or ref.startswith("tests/") or "/tests/" in ref


HREF_RE = re.compile(r"\]\(([^)]+)\)")


def source_links_unit(source: str, archive_dir: str) -> bool:
    """True if a backlog Source cell links ../<archive_dir>/<sha>/verdict.md of this unit."""
    pat = re.compile(r"^\.\./" + re.escape(archive_dir) + r"/[^/]+/verdict\.md(?:#.*)?$")
    return any(pat.match(h.strip()) for h in HREF_RE.findall(source))


def unit_rows(bl: Backlog, archive_dir: str, unit_files: list[str]) -> list[Item]:
    """Unit membership: rows whose Source links this unit's archived verdict.md or whose Target names a unit file."""
    out = []
    for it in bl.items():
        by_source = source_links_unit(it.source, archive_dir)
        by_target = bool(matched_unit_files(file_refs(it.target), unit_files))
        if by_source or by_target:
            out.append(it)
    return out


# ---------------------------------------------------------------------------
# Function-family units (optional "functions" list)
# ---------------------------------------------------------------------------

class UnitScopeError(ValueError):
    """A backlog row of a shared file cannot be assigned to a function family."""


TARGET_LINE_RE = re.compile(
    r"(nscad/[A-Za-z0-9_./+-]+\.(?:hpp|h|cpp|c|cc))(?::(\d+)(?:-(\d+))?)?")
HEADER_SUFFIXES = (".hpp", ".h")


def is_scoped(unit: dict[str, Any]) -> bool:
    return isinstance(unit.get("functions"), list)


def vertical_units(units: dict[str, Any]) -> list[dict[str, Any]]:
    return list(units.get("vertical_units", []))


def shared_files(units: dict[str, Any]) -> set[str]:
    """Files listed by more than one vertical unit."""
    count: dict[str, int] = {}
    for u in vertical_units(units):
        for f in set(u.get("files", [])):
            count[f] = count.get(f, 0) + 1
    return {f for f, n in count.items() if n > 1}


def _index_functions(root: Path) -> list[dict[str, Any]]:
    path = root / "wiki" / "_generated" / "codebase_index.json"
    if not path.is_file():
        raise UnitScopeError(f"{path} not found; function-family matching needs the index")
    data = json.loads(read_text(path))
    return [f for f in data.get("functions", []) if f.get("layer") in ("include", "src")]


def _file_functions(funcs: list[dict[str, Any]], rel: str) -> list[dict[str, Any]]:
    out = [f for f in funcs if "nscad/" + str(f.get("file", "")) == rel]
    out.sort(key=lambda f: int(f.get("line", 0)))
    return out


def _target_refs(target: str) -> list[tuple[str, int | None, int | None]]:
    refs = []
    for m in TARGET_LINE_RE.finditer(target.replace(BT, " ")):
        path = m.group(1)
        if path.startswith("./"):
            path = path[2:]
        refs.append((path, int(m.group(2)) if m.group(2) else None,
                     int(m.group(3)) if m.group(3) else None))
    return refs


def _funcs_in_span(ffuncs: list[dict[str, Any]], start: int, end: int) -> list[dict[str, Any]] | None:
    """Index function dicts covering [start, end]; None if start is before the first function."""
    owner = None
    for f in ffuncs:
        if int(f.get("line", 0)) <= start:
            owner = f
        else:
            break
    if owner is None:
        return None
    out = [owner]
    seen = {str(owner.get("key", ""))}
    for f in ffuncs:
        if start < int(f.get("line", 0)) <= end:
            k = str(f.get("key", ""))
            if k not in seen:
                seen.add(k)
                out.append(f)
    return out


def _names_in_span(ffuncs: list[dict[str, Any]], start: int, end: int) -> set[str] | None:
    """qualified_names of the functions covering [start, end]; None if start is before the first function."""
    got = _funcs_in_span(ffuncs, start, end)
    if got is None:
        return None
    return {str(f.get("qualified_name", "")) for f in got}


_GIT_ROOT_CACHE: dict[str, bool] = {}
_GIT_COMMIT_CACHE: dict[tuple[str, str], bool] = {}
_GIT_SHOW_CACHE: dict[tuple[str, str, str], str | None] = {}
_CPP_FUNCS_CACHE: dict[tuple[str, str, str, bool], list[dict[str, Any]]] = {}

_VERDICT_HREF_RE = re.compile(r"(?:^|/)audits/[^/]+/([^/]+)/verdict\.md$")
_PLAN_HREF_RE = re.compile(r"(?:^|/)((?:actions/)?plan-[A-Za-z0-9_.-]+\.md)$")
_PLAN_COMMIT_PATTERNS = (
    re.compile(r"^\s*-\s*\*\*Base commit:\*\*.*?([0-9a-f]{7,40})\b", re.I),
    re.compile(r"^\s*-\s*\*\*Planned Against:\*\*.*?([0-9a-f]{7,40})\b", re.I),
    re.compile(r"^\s*-\s*\*\*Audited Kernel Commit:\*\*.*?([0-9a-f]{7,40})\b", re.I),
)
_CPP_SKIP_NAMES = frozenset({
    "if", "for", "while", "switch", "catch", "return", "sizeof", "alignof",
    "decltype", "noexcept", "static_assert", "using", "typedef", "friend",
    "delete", "new", "co_await", "co_return", "co_yield", "requires",
    "else", "do", "try", "throw", "case", "default", "goto", "break", "continue",
})
_CPP_PRE_PAREN_SKIP = frozenset({
    "decltype", "alignas", "noexcept", "requires", "sizeof", "alignof",
    "static_assert", "if", "for", "while", "switch", "catch", "attribute",
    "__attribute__",
})
_CPP_OP_RE = re.compile(
    r"(?:([A-Za-z_][A-Za-z0-9_]*(?:::[A-Za-z_][A-Za-z0-9_]*)*)::)?(operator\s*(?:\(\)|\[\]|[+\-*/%^&|~!=<>]+))\s*$"
)
_CPP_ID_RE = re.compile(
    r"(?:([A-Za-z_][A-Za-z0-9_]*(?:::[A-Za-z_][A-Za-z0-9_]*)*)::)?(~?[A-Za-z_][A-Za-z0-9_]*)\s*$"
)


def _cached_is_git_root(root: Path) -> bool:
    key = str(root.resolve())
    if key not in _GIT_ROOT_CACHE:
        _GIT_ROOT_CACHE[key] = (root / ".git").exists() and is_git_root(root)
    return _GIT_ROOT_CACHE[key]


def _is_valid_commit(root: Path, sha: str) -> bool:
    if not SHA_RE.fullmatch(sha):
        return False
    key = (str(root.resolve()), sha)
    if key not in _GIT_COMMIT_CACHE:
        rc, _ = git(root, "cat-file", "-e", f"{sha}^{{commit}}")
        _GIT_COMMIT_CACHE[key] = (rc == 0)
    return _GIT_COMMIT_CACHE[key]


def _strip_reaudit_suffix(folder: str) -> str:
    return re.sub(r"-\d+$", "", folder.strip())


def _plan_file_commit(plan_path: Path) -> str | None:
    """Extract base commit from a plan header: Base commit -> Planned Against -> Audited Kernel Commit.

    COMPLETED (<sha>) is never used because target line numbers were recorded before the fix commit.
    """
    if not plan_path.is_file():
        return None
    lines = read_text(plan_path).splitlines()[:40]
    for pat in _PLAN_COMMIT_PATTERNS:
        for ln in lines:
            if "Plan Status" in ln or "COMPLETED" in ln:
                continue
            m = pat.match(ln)
            if m:
                return m.group(1).lower()
    return None


_REFRESHED_COMMIT_RE = re.compile(r"\(refreshed\s+([0-9a-fA-F]{7,40})\)")


def resolve_row_commit(it: Any, root: Path) -> str | None:
    """Resolve the git commit where a backlog row's Target line numbers were recorded.

    Priority:
      0. Explicit `(refreshed <sha>)` stamp in Source (from refresh_backlog_targets.py)
      1. Source Markdown href to audits/<unit>/<sha>[-N]/verdict.md (stripping -N suffix)
      2. Source Markdown href to plan-<...>.md (Base commit -> Planned Against -> Audited Kernel Commit)
      3. Section heading ### `<mod>` (`<sha>[-N]`) only when it resolves to a real git commit
    """
    source = str(getattr(it, "source", "") or "")
    rm = _REFRESHED_COMMIT_RE.search(source)
    if rm:
        cand = rm.group(1).lower()
        if _is_valid_commit(root, cand):
            return cand
        raise UnitScopeError(
            f"{getattr(it, 'act_id', '') or '(row)'}: invalid refreshed commit {cand!r} in Source"
        )
    hrefs = [h.strip().split("#", 1)[0] for h in HREF_RE.findall(source)]

    for href in hrefs:
        m = _VERDICT_HREF_RE.search(href)
        if m:
            cand = _strip_reaudit_suffix(m.group(1))
            if _is_valid_commit(root, cand):
                return cand

    for href in hrefs:
        m = _PLAN_HREF_RE.search(href)
        if m:
            rel = m.group(1)
            plan_path = root / rel if rel.startswith("actions/") else root / "actions" / rel
            cand = _plan_file_commit(plan_path)
            if cand and _is_valid_commit(root, cand):
                return cand

    section = str(getattr(it, "section", "") or "")
    sm = SECTION_RE.match(section.strip())
    if sm and sm.group(2):
        raw_paren = unbt(sm.group(2))
        first_tok = raw_paren.split(" ", 1)[0]
        cand = _strip_reaudit_suffix(first_tok)
        if _is_valid_commit(root, cand):
            return cand

    return None


def _git_show_file(root: Path, sha: str, rel: str) -> str | None:
    key = (str(root.resolve()), sha, rel)
    if key not in _GIT_SHOW_CACHE:
        rc, out = git(root, "show", f"{sha}:{rel}")
        _GIT_SHOW_CACHE[key] = out if rc == 0 else None
    return _GIT_SHOW_CACHE[key]


def _strip_cpp_for_scan(src: str) -> str:
    """Replace comments, string/char literals, and preprocessor lines with spaces, preserving newlines."""
    n = len(src)
    out: list[str] = []
    i = 0
    at_line_start = True
    while i < n:
        ch = src[i]
        if ch == "\n":
            out.append("\n")
            i += 1
            at_line_start = True
            continue
        if at_line_start and ch in (" ", "\t", "\r"):
            out.append(ch)
            i += 1
            continue
        if at_line_start and ch == "#":
            while i < n:
                if src[i] == "\\" and i + 1 < n and src[i + 1] == "\n":
                    out.append(" \n")
                    i += 2
                    continue
                if src[i] == "\n":
                    out.append("\n")
                    i += 1
                    break
                out.append(" ")
                i += 1
            at_line_start = True
            continue
        at_line_start = False
        if ch == "/" and i + 1 < n and src[i + 1] == "/":
            while i < n and src[i] != "\n":
                out.append(" ")
                i += 1
            continue
        if ch == "/" and i + 1 < n and src[i + 1] == "*":
            out.append("  ")
            i += 2
            while i < n:
                if src[i] == "*" and i + 1 < n and src[i + 1] == "/":
                    out.append("  ")
                    i += 2
                    break
                out.append("\n" if src[i] == "\n" else " ")
                i += 1
            continue
        if ch == "R" and i + 1 < n and src[i + 1] == '"':
            j = i + 2
            while j < n and src[j] not in ("(", "\n", " ", "\t") and j - (i + 2) <= 16:
                j += 1
            if j < n and src[j] == "(":
                delim = ")" + src[i + 2:j] + '"'
                out.append(" " * (j - i + 1))
                i = j + 1
                end_pos = src.find(delim, i)
                if end_pos == -1:
                    end_pos = n
                else:
                    end_pos += len(delim)
                while i < end_pos:
                    out.append("\n" if src[i] == "\n" else " ")
                    i += 1
                continue
        if ch in ('"', "'"):
            q = ch
            out.append(" ")
            i += 1
            while i < n:
                c = src[i]
                if c == "\\" and i + 1 < n:
                    out.append(" ")
                    out.append("\n" if src[i + 1] == "\n" else " ")
                    i += 2
                    continue
                if c == q:
                    out.append(" ")
                    i += 1
                    break
                out.append("\n" if c == "\n" else " ")
                i += 1
            continue
        out.append(ch)
        i += 1
    return "".join(out)


def _strip_leading_templates_and_attrs(header: str) -> str:
    s = header.strip()
    while True:
        changed = False
        while s.startswith("[["):
            end = s.find("]]")
            if end == -1:
                break
            s = s[end + 2:].strip()
            changed = True
        if re.match(r"^template\b", s):
            lt = s.find("<")
            if lt != -1:
                depth = 0
                j = lt
                while j < len(s):
                    if s[j] == "<":
                        depth += 1
                    elif s[j] == ">":
                        depth -= 1
                        if depth == 0:
                            s = s[j + 1:].strip()
                            changed = True
                            break
                    j += 1
        if not changed:
            break
    return s


def symbol_id(fn: dict[str, Any]) -> str:
    """Mangled symbol identifier from a codebase_index.json function dict."""
    key = str(fn.get("key", ""))
    if "::" in key:
        key = key.split("::", 1)[1]
    return key.split("|", 1)[0]


def unit_entry_matches_func(fn: dict[str, Any], entry: str) -> bool:
    """True when a unit catalog functions entry matches fn by mangled key, symbol_id, or qualified_name."""
    e = str(entry).strip()
    if not e:
        return False
    key = str(fn.get("key", ""))
    sid = symbol_id(fn)
    qn = str(fn.get("qualified_name", ""))
    return e == key or e == sid or e == qn


def _split_top_level_commas(text: str) -> list[str]:
    parts: list[str] = []
    buf: list[str] = []
    p_d = a_d = b_d = c_d = 0
    for ch in text:
        if ch == "(":
            p_d += 1
        elif ch == ")" and p_d > 0:
            p_d -= 1
        elif ch == "<":
            a_d += 1
        elif ch == ">" and a_d > 0:
            a_d -= 1
        elif ch == "[":
            b_d += 1
        elif ch == "]" and b_d > 0:
            b_d -= 1
        elif ch == "{":
            c_d += 1
        elif ch == "}" and c_d > 0:
            c_d -= 1
        elif ch == "," and p_d == 0 and a_d == 0 and b_d == 0 and c_d == 0:
            part = "".join(buf).strip()
            if part:
                parts.append(part)
            buf = []
            continue
        buf.append(ch)
    tail = "".join(buf).strip()
    if tail:
        parts.append(tail)
    return parts


_CPP_TYPE_KEYWORDS = frozenset({
    "const", "volatile", "unsigned", "signed", "long", "short", "int", "double",
    "float", "bool", "char", "wchar_t", "char8_t", "char16_t", "char32_t", "void",
    "auto", "struct", "class", "enum", "typename", "size_t", "ptrdiff_t",
    "int8_t", "int16_t", "int32_t", "int64_t", "uint8_t", "uint16_t", "uint32_t", "uint64_t",
})


def _strip_param_default_and_name(param: str) -> str:
    # Remove top-level default value `= ...`
    p_d = a_d = b_d = c_d = 0
    eq_pos = -1
    for i, ch in enumerate(param):
        if ch == "(":
            p_d += 1
        elif ch == ")" and p_d > 0:
            p_d -= 1
        elif ch == "<":
            a_d += 1
        elif ch == ">" and a_d > 0:
            a_d -= 1
        elif ch == "[":
            b_d += 1
        elif ch == "]" and b_d > 0:
            b_d -= 1
        elif ch == "{":
            c_d += 1
        elif ch == "}" and c_d > 0:
            c_d -= 1
        elif ch == "=" and p_d == 0 and a_d == 0 and b_d == 0 and c_d == 0:
            eq_pos = i
            break
    s = param[:eq_pos].strip() if eq_pos != -1 else param.strip()
    if not s or s == "...":
        return s
    # Strip trailing parameter identifier when preceded by whitespace, '&', '*', or '>'
    m = re.match(r"^(.*?[\s&*>])([A-Za-z_][A-Za-z0-9_]*)\s*$", s)
    if m:
        head = m.group(1).strip()
        tail = m.group(2)
        if head and not head.endswith("::") and tail not in _CPP_TYPE_KEYWORDS:
            prev_word_m = re.search(r"([A-Za-z_][A-Za-z0-9_]*)\s*$", head)
            if not (prev_word_m and prev_word_m.group(1) in (
                "const", "volatile", "unsigned", "signed", "long", "short",
                "struct", "class", "enum", "typename",
            )):
                s = head
    return s


def _norm_cpp_type(t: str) -> str:
    s = re.sub(r"\b(?:nscad::kernel|nscad|kernel|std|detail|internal)::", "", t.strip())
    s = re.sub(r"\s+", " ", s)
    s = re.sub(r"\s*([*&<>,])\s*", r"\1", s)
    return s


def _parse_cpp_param_types(params_raw: str) -> list[str]:
    raw = params_raw.strip()
    if not raw or raw == "void":
        return []
    return [_norm_cpp_type(_strip_param_default_and_name(p)) for p in _split_top_level_commas(raw)]


def _index_func_is_const(fn: dict[str, Any]) -> bool:
    sig = str(fn.get("signature", ""))
    return bool(re.search(r"\)\s*(?:const\b)", sig))


def _index_func_param_types(fn: dict[str, Any]) -> list[str] | None:
    params = fn.get("params")
    if isinstance(params, list):
        return [_norm_cpp_type(str(p.get("type", ""))) for p in params]
    sig = str(fn.get("signature", ""))
    lp = sig.find("(")
    if lp == -1:
        return None
    depth = 0
    rp = -1
    for j in range(lp, len(sig)):
        if sig[j] == "(":
            depth += 1
        elif sig[j] == ")":
            depth -= 1
            if depth == 0:
                rp = j
                break
    if rp == -1:
        return None
    return _parse_cpp_param_types(sig[lp + 1:rp])


def _extract_cpp_func_info(header: str) -> dict[str, Any] | None:
    """Return {owner_qual, short_name, is_const, param_types} for a C++ function header, or None."""
    s = _strip_leading_templates_and_attrs(header)
    if not s:
        return None
    first = re.match(r"^([A-Za-z_][A-Za-z0-9_]*)\b", s)
    if first and first.group(1) in ("using", "typedef", "friend", "namespace", "enum", "static_assert"):
        return None
    # Strip trailing access specifiers that might precede the declaration.
    s = re.sub(r"^(?:public|private|protected)\s*:\s*", "", s)
    s = _strip_leading_templates_and_attrs(s)
    if not s:
        return None

    # Locate the parameter list '(' at top level (paren_depth == 0, angle_depth == 0).
    p_depth = 0
    a_depth = 0
    b_depth = 0
    param_lparen = -1
    i = 0
    n = len(s)
    while i < n:
        ch = s[i]
        if ch == "[":
            b_depth += 1
        elif ch == "]":
            if b_depth > 0:
                b_depth -= 1
        elif ch == "<" and p_depth == 0 and b_depth == 0:
            # Avoid treating operator< / operator<= as template angle bracket.
            if not re.search(r"\boperator\s*$", s[:i]):
                a_depth += 1
        elif ch == ">" and p_depth == 0 and b_depth == 0 and a_depth > 0:
            a_depth -= 1
        elif ch == "=" and p_depth == 0 and a_depth == 0 and b_depth == 0:
            if not re.search(r"\boperator\s*[+\-*/%^&|~!=<>]*$", s[:i]):
                return None
        elif ch == "(" and p_depth == 0 and a_depth == 0 and b_depth == 0:
            prefix = s[:i]
            # Handle operator()
            if re.search(r"\boperator\s*$", prefix) and i + 1 < n and s[i + 1] == ")":
                i += 2
                continue
            pm = re.search(r"([A-Za-z_][A-Za-z0-9_]*)\s*$", prefix)
            if pm and pm.group(1) in _CPP_PRE_PAREN_SKIP:
                p_depth += 1
                i += 1
                continue
            param_lparen = i
            break
        elif ch == "(":
            p_depth += 1
        elif ch == ")":
            if p_depth > 0:
                p_depth -= 1
        i += 1

    if param_lparen == -1:
        return None
    # Verify matching ')' exists for the parameter list.
    depth = 0
    matched_rparen = -1
    for j in range(param_lparen, n):
        if s[j] == "(":
            depth += 1
        elif s[j] == ")":
            depth -= 1
            if depth == 0:
                matched_rparen = j
                break
    if matched_rparen == -1:
        return None

    prefix = s[:param_lparen].strip()
    if not prefix:
        return None
    owner = ""
    short = ""
    om = _CPP_OP_RE.search(prefix)
    if om:
        owner = om.group(1) or ""
        short = re.sub(r"\s+", "", om.group(2))
    else:
        im = _CPP_ID_RE.search(prefix)
        if not im:
            return None
        owner = im.group(1) or ""
        short = im.group(2)
        if short in _CPP_SKIP_NAMES:
            return None

    params_raw = s[param_lparen + 1:matched_rparen]
    trailing = s[matched_rparen + 1:]
    # Stop trailing qualifier scan before constructor member initializer ':'
    colon_pos = trailing.find(":")
    if colon_pos != -1 and (colon_pos + 1 >= len(trailing) or trailing[colon_pos + 1] != ":"):
        trailing = trailing[:colon_pos]
    is_const = bool(re.search(r"\bconst\b", trailing))
    param_types = _parse_cpp_param_types(params_raw)
    return {
        "owner_qual": owner,
        "short_name": short,
        "is_const": is_const,
        "param_types": param_types,
    }


def _extract_cpp_func_name(header: str) -> tuple[str, str] | None:
    """Return (owner_qual, short_name) for a C++ function header, or None."""
    info = _extract_cpp_func_info(header)
    if info is None:
        return None
    return str(info["owner_qual"]), str(info["short_name"])


def parse_cpp_functions(src: str, include_decls: bool = False) -> list[dict[str, Any]]:
    """Parse C++ function definitions (and optionally declarations) with enclosing namespaces/classes."""
    clean = _strip_cpp_for_scan(src)
    funcs: list[dict[str, Any]] = []
    # Stack entries: (kind, parts_or_fn_index)
    # kind in {"ns", "type", "enum", "fn", "other"}
    stack: list[tuple[str, Any]] = []
    buf: list[str] = []
    stmt_start_line: int | None = None
    line = 1
    in_fn_depth = 0
    in_enum_depth = 0

    def cur_ns() -> list[str]:
        out: list[str] = []
        for k, v in stack:
            if k == "ns":
                out.extend(v)
        return out

    def cur_cls() -> list[str]:
        out: list[str] = []
        for k, v in stack:
            if k == "type":
                out.extend(v)
        return out

    for ch in clean:
        if ch == "\n":
            line += 1
            if in_fn_depth == 0 and in_enum_depth == 0:
                buf.append("\n")
            continue

        if in_fn_depth > 0:
            if ch == "{":
                in_fn_depth += 1
            elif ch == "}":
                in_fn_depth -= 1
                if in_fn_depth == 0:
                    kind, fn_idx = stack.pop()
                    if kind == "fn" and isinstance(fn_idx, int):
                        funcs[fn_idx]["end_line"] = line
            continue

        if in_enum_depth > 0:
            if ch == "{":
                in_enum_depth += 1
            elif ch == "}":
                in_enum_depth -= 1
                if in_enum_depth == 0:
                    stack.pop()
            continue

        if ch == "{":
            header = "".join(buf).strip()
            sline = stmt_start_line or line
            buf = []
            stmt_start_line = None
            h_clean = _strip_leading_templates_and_attrs(header)
            h_clean = re.sub(r"^(?:public|private|protected)\s*:\s*", "", h_clean)
            h_clean = _strip_leading_templates_and_attrs(h_clean)

            ns_m = re.match(r"^(?:inline\s+)?namespace(?:\s+([A-Za-z_][A-Za-z0-9_:]*(?:::[A-Za-z_][A-Za-z0-9_]*)*))?\s*$", h_clean)
            if ns_m:
                if ns_m.group(1):
                    stack.append(("ns", [p for p in ns_m.group(1).split("::") if p]))
                else:
                    stack.append(("ns", ["(anon)"]))
                continue
            if re.match(r"^enum\b", h_clean):
                stack.append(("enum", []))
                in_enum_depth = 1
                continue
            if re.match(r"^extern\s*$", h_clean):
                stack.append(("other", []))
                continue
            # Type definition: struct/class/union without a top-level '(' (i.e. not a function returning struct T)
            type_m = re.match(r"^(?:struct|class|union)\b", h_clean)
            if type_m and "(" not in h_clean:
                head_before_base = h_clean.split(":", 1)[0]
                head_before_base = re.sub(r"\bfinal\b", "", head_before_base).strip()
                tids = re.findall(r"[A-Za-z_][A-Za-z0-9_]*", head_before_base)
                tname = [tids[-1]] if len(tids) >= 2 else []
                stack.append(("type", tname))
                continue

            fn_info = _extract_cpp_func_info(header)
            if fn_info is not None:
                fn_idx = len(funcs)
                funcs.append({
                    "start_line": sline,
                    "end_line": line,
                    "ns_parts": cur_ns(),
                    "class_parts": cur_cls(),
                    "owner_qual": fn_info["owner_qual"],
                    "short_name": fn_info["short_name"],
                    "is_const": fn_info["is_const"],
                    "param_types": fn_info["param_types"],
                    "is_definition": True,
                })
                stack.append(("fn", fn_idx))
                in_fn_depth = 1
            else:
                stack.append(("other", []))
            continue

        if ch == "}":
            buf = []
            stmt_start_line = None
            if stack:
                stack.pop()
            continue

        if ch == ";":
            if include_decls:
                header = "".join(buf).strip()
                sline = stmt_start_line or line
                fn_info = _extract_cpp_func_info(header)
                if fn_info is not None:
                    funcs.append({
                        "start_line": sline,
                        "end_line": line,
                        "ns_parts": cur_ns(),
                        "class_parts": cur_cls(),
                        "owner_qual": fn_info["owner_qual"],
                        "short_name": fn_info["short_name"],
                        "is_const": fn_info["is_const"],
                        "param_types": fn_info["param_types"],
                        "is_definition": False,
                    })
            buf = []
            stmt_start_line = None
            continue

        if not ch.isspace() and stmt_start_line is None:
            stmt_start_line = line
        buf.append(ch)
        if ch == ":":
            cur = "".join(buf).strip()
            if cur in ("public:", "private:", "protected:"):
                buf = []
                stmt_start_line = None

    funcs.sort(key=lambda f: (int(f["start_line"]), int(f["end_line"])))
    return funcs


def _cached_cpp_functions(root: Path, sha: str, rel: str, src: str, include_decls: bool) -> list[dict[str, Any]]:
    key = (str(root.resolve()), sha, rel, include_decls)
    if key not in _CPP_FUNCS_CACHE:
        _CPP_FUNCS_CACHE[key] = parse_cpp_functions(src, include_decls=include_decls)
    return _CPP_FUNCS_CACHE[key]


def _candidate_qualified_names(pf: dict[str, Any]) -> list[str]:
    """Build index-compatible qualified_name candidates for a parsed C++ function.

    ns_parts includes '(anon)' for anonymous namespaces, covering:
      - ns::owner::name / ns::(anon)::owner::name
      - ns::name / ns::(anon)::name
    """
    ns_parts: list[str] = list(pf["ns_parts"])
    cls_parts: list[str] = list(pf["class_parts"])
    owner_qual: str = str(pf["owner_qual"])
    short: str = str(pf["short_name"])
    cands: list[str] = []

    def add(parts: list[str]) -> None:
        q = "::".join(p for p in parts if p)
        if q and q not in cands:
            cands.append(q)

    if cls_parts:
        add(ns_parts + cls_parts + [short])
    if owner_qual:
        owner_parts = [p for p in owner_qual.split("::") if p]
        add(ns_parts + owner_parts + [short])
    add(ns_parts + [short])
    return cands


def _match_index_function(
    pf: dict[str, Any],
    ffuncs: list[dict[str, Any]],
    where: str = "",
) -> list[dict[str, Any]]:
    """Match a parsed old-commit function to one current index symbol in the same file.

    Matches (file, qualified_name), then narrows same-file overloads by owner class,
    const qualifier, arity, and normalized parameter types against signature/params.
    Fails closed with UnitScopeError if >1 distinct mangled symbol_id still matches.
    """
    owner_qual = str(pf["owner_qual"])
    owner_tail = owner_qual.rsplit("::", 1)[-1] if owner_qual else ""
    pf_const = bool(pf.get("is_const", False))
    pf_params: list[str] = list(pf.get("param_types", []))
    pf_arity = len(pf_params)

    for cand in _candidate_qualified_names(pf):
        hits = [f for f in ffuncs if str(f.get("qualified_name", "")) == cand]
        if not hits:
            continue

        def distinct_sids(rows: list[dict[str, Any]]) -> set[str]:
            return {symbol_id(r) for r in rows}

        if len(distinct_sids(hits)) > 1 and owner_tail:
            tag = f"{len(owner_tail)}{owner_tail}"
            narrowed = [f for f in hits if tag in str(f.get("key", ""))]
            if narrowed:
                hits = narrowed

        if len(distinct_sids(hits)) > 1:
            narrowed = [f for f in hits if _index_func_is_const(f) == pf_const]
            if narrowed:
                hits = narrowed

        if len(distinct_sids(hits)) > 1:
            narrowed = []
            for f in hits:
                ipt = _index_func_param_types(f)
                if ipt is not None and len(ipt) == pf_arity:
                    narrowed.append(f)
            if narrowed:
                hits = narrowed

        if len(distinct_sids(hits)) > 1 and pf_params:
            narrowed = []
            for f in hits:
                ipt = _index_func_param_types(f)
                if ipt is not None and ipt == pf_params:
                    narrowed.append(f)
            if narrowed:
                hits = narrowed

        sids = distinct_sids(hits)
        if len(sids) > 1:
            keys_s = ", ".join(sorted(sids))
            prefix = f"{where}: " if where else ""
            raise UnitScopeError(
                f"{prefix}ambiguous overload match for {cand} "
                f"(const={pf_const}, params={pf_params}): matches {keys_s}"
            )
        return hits
    return []


def _covered_old_functions(old_fns: list[dict[str, Any]], start: int, end: int) -> list[dict[str, Any]] | None:
    """Old-commit parsed functions covering [start, end]; None if start precedes the first function."""
    inside = [f for f in old_fns if int(f["start_line"]) <= start <= int(f["end_line"])]
    if inside:
        # Innermost/latest enclosing function
        owner = max(inside, key=lambda f: (int(f["start_line"]), -int(f["end_line"])))
    else:
        owner = None
        for f in old_fns:
            if int(f["start_line"]) <= start:
                owner = f
            else:
                break
    if owner is None:
        return None
    out = [owner]
    for f in old_fns:
        if f is owner:
            continue
        if start < int(f["start_line"]) <= end:
            out.append(f)
    return out


def resolve_target_functions(
    it: Any,
    rel: str,
    start: int,
    end: int,
    funcs: list[dict[str, Any]],
    root: Path,
    include_decls: bool = False,
) -> list[dict[str, Any]] | None:
    """Resolve a backlog row Target file:start-end to current index function dicts in the same file.

    In a real git repository, Target line numbers are resolved against the historical file at the
    commit where the row was recorded (Source verdict.md -> Source plan header -> valid git section),
    then matched in current codebase_index.json by (file, qualified_name). Missing commits or
    deleted/renamed functions fail closed with UnitScopeError (never silently falling back to
    drifted live lines). Synthetic non-git test directories use the current index directly.
    """
    ffuncs = _file_functions(funcs, rel)
    if not _cached_is_git_root(root):
        return _funcs_in_span(ffuncs, start, end)

    act_id = str(getattr(it, "act_id", "") or "(row)")
    sha = resolve_row_commit(it, root)
    if sha is None:
        raise UnitScopeError(
            f"{act_id}: cannot resolve commit for {rel}:{start}-{end} from Source or section heading"
        )
    src = _git_show_file(root, sha, rel)
    if src is None:
        raise UnitScopeError(f"{act_id}: git show {sha}:{rel} failed")
    total_lines = len(src.splitlines())
    if start < 1 or end < start or end > total_lines:
        raise UnitScopeError(
            f"{act_id}: target line range {rel}:{start}-{end} out of range in commit {sha} "
            f"(1..{total_lines}); refresh_backlog_targets.py must stamp (refreshed <nscad_sha>) in Source"
        )
    old_fns = _cached_cpp_functions(root, sha, rel, src, include_decls)
    covered = _covered_old_functions(old_fns, start, end)
    if covered is None:
        return None
    matched: list[dict[str, Any]] = []
    seen_keys: set[str] = set()
    for pf in covered:
        hits = _match_index_function(pf, ffuncs, where=f"{act_id} ({rel}:{start}-{end} @ {sha})")
        if not hits:
            cands = ", ".join(_candidate_qualified_names(pf))
            raise UnitScopeError(
                f"{act_id}: function at {rel}:{start}-{end} in commit {sha} "
                f"(candidates: {cands}) not found in current codebase_index.json for {rel}"
            )
        for h in hits:
            k = str(h.get("key", ""))
            if k not in seen_keys:
                seen_keys.add(k)
                matched.append(h)
    return matched


def explicit_unit_ids(text: str, candidates: list[str]) -> list[str]:
    found = []
    for uid in candidates:
        if re.search(r"(?<![A-Za-z0-9_-])" + re.escape(uid) + r"(?![A-Za-z0-9_-])", text.replace(BT, " ")):
            found.append(uid)
    return found


def row_families(it: "Item", units: dict[str, Any], root: Path,
                 funcs: list[dict[str, Any]] | None = None) -> set[str] | None:
    """Family unit ids that own a backlog row whose Target touches a shared file or a header.

    Returns None when the row does not touch any shared file or header (plain file matching applies).
    Raises UnitScopeError when a non-function Target (before the first function, without a line,
    or a header) names no explicit family unit id, or when commit-aware resolution fails.
    """
    shared = shared_files(units)
    if not shared:
        return None
    refs = _target_refs(it.target)
    if not refs:
        return None
    fam_units = [u for u in vertical_units(units) if is_scoped(u)]
    fam_ids = [str(u.get("id")) for u in fam_units]
    headers = {f for u in fam_units for f in u.get("files", []) if str(f).endswith(HEADER_SUFFIXES)}
    touched = False
    funcs_by_file: dict[str, list[dict[str, Any]]] = {}
    unresolved: list[str] = []
    if funcs is None:
        funcs = _index_functions(root)
    for path, start, end in refs:
        match = [s for s in shared if ref_matches(path, s)]
        if match:
            touched = True
            rel = match[0]
            if start is None:
                unresolved.append(rel)
                continue
            got_fns = resolve_target_functions(it, rel, start, end or start, funcs, root, include_decls=False)
            if got_fns is None:
                unresolved.append(f"{rel}:{start}")
            else:
                funcs_by_file.setdefault(rel, []).extend(got_fns)
        elif any(ref_matches(path, h) for h in headers):
            touched = True
            unresolved.append(path)
    if not touched:
        return None
    owners: set[str] = set()
    for rel, matched_fns in funcs_by_file.items():
        rel_all = _file_functions(funcs, rel)
        for u in fam_units:
            if rel not in u.get("files", []):
                continue
            fl = u.get("functions", [])
            for entry in fl:
                entry_s = str(entry)
                sids_in_file = {symbol_id(f) for f in rel_all if unit_entry_matches_func(f, entry_s)}
                if len(sids_in_file) > 1:
                    raise UnitScopeError(
                        f"Unit {u.get('id')}: ambiguous functions entry {entry_s!r} matches "
                        f"{len(sids_in_file)} overloads in {rel}; use mangled key"
                    )
                if any(unit_entry_matches_func(mf, entry_s) for mf in matched_fns):
                    owners.add(str(u.get("id")))
    if unresolved:
        # An explicit unit id in the Target or Summary cell wins over the Source link.
        explicit = explicit_unit_ids(" ".join([it.target, it.summary]), fam_ids)
        linked = [str(u.get("id")) for u in fam_units
                  if source_links_unit(it.source, str(u.get("archive_dir", "")).rstrip("/"))]
        chosen = sorted(set(explicit) if explicit else set(linked))
        if not chosen:
            raise UnitScopeError(
                f"{it.act_id}: Target {', '.join(unresolved)} is outside any function or in a header, "
                "and the row names no function-family unit id")
        owners.update(chosen)
    return owners


def unit_rows_for(bl: "Backlog", unit: dict[str, Any], units: dict[str, Any], root: Path) -> list["Item"]:
    """Backlog rows of one unit. Units without a functions list keep unit_rows().

    A function-family unit gets the rows whose Target functions are in its functions list,
    plus rows linked by Source or assigned by an explicit unit id.
    """
    archive_dir = str(unit.get("archive_dir", "")).rstrip("/")
    unit_files = list(unit.get("files", []))
    if not is_scoped(unit):
        return unit_rows(bl, archive_dir, unit_files)
    funcs = _index_functions(root)
    uid = str(unit.get("id"))
    out = []
    for it in bl.items():
        fams = row_families(it, units, root, funcs)
        if fams is None:
            if source_links_unit(it.source, archive_dir):
                out.append(it)
            continue
        if uid in fams:
            out.append(it)
    return out


# ---------------------------------------------------------------------------
# actions/backlog.md
# ---------------------------------------------------------------------------

@dataclass
class Item:
    line: int
    act_id: str
    kind: str
    target: str
    summary: str
    source: str
    status_cell: str
    module: str
    section: str

    @property
    def status(self) -> str:
        word = unbt(self.status_cell).split(" ", 1)[0]
        return word

    @property
    def resolution(self) -> str:
        m = re.search(r"\(([^)]*)\)", unbt(self.status_cell))
        return m.group(1) if m else ""


def count_text(open_n: int, fixed_n: int) -> str:
    return f"{open_n}" if fixed_n == 0 else f"{open_n} ({fixed_n} fixed)"


class Backlog:
    def __init__(self, text: str) -> None:
        self.lines = text.split("\n")

    def text(self) -> str:
        return "\n".join(self.lines)

    def items(self) -> list[Item]:
        out: list[Item] = []
        module = ""
        section = ""
        in_items = False
        for i, ln in enumerate(self.lines):
            if ln.startswith("## "):
                in_items = ln.strip() == "## Items"
                continue
            if not in_items:
                continue
            m = SECTION_RE.match(ln)
            if m:
                module, section = m.group(1), ln.strip()
                continue
            if ln.startswith("| " + BT + "ACT-"):
                cells = split_cells(ln)
                if len(cells) != 6:
                    raise ValueError(f"backlog.md:{i + 1}: expected 6 cells, found {len(cells)}")
                out.append(Item(i, unbt(cells[0]), unbt(cells[1]), cells[2],
                                cells[3], cells[4], cells[5], module, section))
        return out

    def find(self, act_id: str) -> Item | None:
        for it in self.items():
            if it.act_id == act_id:
                return it
        return None

    def summary_rows(self) -> dict[str, int]:
        """Map module name (for example mod-policy) to the line index of its Summary table row."""
        out: dict[str, int] = {}
        in_summary = False
        for i, ln in enumerate(self.lines):
            if ln.startswith("## "):
                in_summary = ln.strip() == "## Summary"
                continue
            if in_summary and ln.startswith("| " + BT + "mod-"):
                out[unbt(split_cells(ln)[0])] = i
        return out

    def set_status(self, act_id: str, new_status: str) -> None:
        it = self.find(act_id)
        if it is None:
            raise KeyError(act_id)
        cells = split_cells(self.lines[it.line])
        cells[5] = BT + new_status + BT
        self.lines[it.line] = join_cells(cells)

    def recompute_summary(self, module: str) -> bool:
        rows = self.summary_rows()
        if module not in rows:
            return False
        counts: dict[str, list[int]] = {k: [0, 0] for k in KINDS}
        for it in self.items():
            if it.module == module and it.kind in counts:
                counts[it.kind][1 if it.status == "FIXED" else 0] += 1
        cells = split_cells(self.lines[rows[module]])
        for col, kind in zip((2, 3, 4), KINDS):
            cells[col] = count_text(counts[kind][0], counts[kind][1])
        self.lines[rows[module]] = join_cells(cells)
        return True

    def add_summary_row(self, cells: list[str]) -> None:
        rows = self.summary_rows()
        if rows:
            at = max(rows.values()) + 1
        else:
            at = next((i for i, ln in enumerate(self.lines) if ln.strip() == "## Summary"), -1)
            if at < 0:
                raise ValueError("backlog.md has no '## Summary' section")
            at += 3
        self.lines.insert(at, join_cells(cells))

    def add_section(self, module: str, header: str, row_lines: list[str]) -> None:
        block = [header, "",
                 "| ID | Kind | Target | Summary | Source | Status |",
                 "|---|---|---|---|---|---|"] + row_lines
        mod_items = [it for it in self.items() if it.module == module]
        if mod_items:
            at = max(it.line for it in mod_items) + 1
            self.lines[at:at] = [""] + block
            return
        while self.lines and self.lines[-1].strip() == "":
            self.lines.pop()
        self.lines.extend([""] + block + [""])


def parse_action_items(text: str) -> tuple[list[dict[str, Any]], list[str]]:
    """Parse the final '## Action Items' table of a verdict.md. Returns (items, problems)."""
    lines = text.split("\n")
    start = None
    for i, ln in enumerate(lines):
        if ln.startswith("## ") and ln[3:].strip().lower().startswith("action items"):
            start = i + 1
            break
    if start is None:
        return [], ["missing '## Action Items' section"]
    rows: list[tuple[int, str]] = []
    for j in range(start, len(lines)):
        if lines[j].startswith("## "):
            break
        if lines[j].strip().startswith("|"):
            rows.append((j + 1, lines[j]))
    if len(rows) < 2:
        return [], ["no Markdown table under '## Action Items'"]
    header = [unbt(c) for c in split_cells(rows[0][1])]
    want = ["ID", "Kind", "Target", "Summary", "Source"]
    if header != want:
        return [], ["Action Items header is " + " | ".join(header) + ", expected " + " | ".join(want)]
    items: list[dict[str, Any]] = []
    problems: list[str] = []
    for lineno, row in rows[2:]:
        cells = split_cells(row)
        if len(cells) != 5:
            problems.append(f"verdict.md:{lineno}: {len(cells)} cell(s), expected 5")
            continue
        vals = [unbt(c) if k in (0, 1) else c.strip() for k, c in enumerate(cells)]
        if vals[0].upper() == "NONE":
            continue
        if not re.fullmatch(ACT_ID_RE.pattern, vals[0]):
            problems.append(f"verdict.md:{lineno}: bad ACT id {vals[0]!r}")
            continue
        if vals[1] not in KINDS:
            problems.append(f"verdict.md:{lineno}: bad kind {vals[1]!r} for {vals[0]}")
            continue
        items.append({"id": vals[0], "kind": vals[1], "target": vals[2], "summary": vals[3],
                      "source": vals[4], "line": lineno})
    return items, problems


def next_act_id(items: list[Item], card: str) -> str:
    stem = Path(card).stem
    prefix = (stem[4:] if stem.startswith("mod-") else stem).upper().replace("_", "-")
    top = 0
    for it in items:
        m = re.fullmatch(r"ACT-" + re.escape(prefix) + r"-([0-9]+)", it.act_id)
        if m:
            top = max(top, int(m.group(1)))
    return f"ACT-{prefix}-{top + 1:03d}"


# ---------------------------------------------------------------------------
# actions/plan-<unit>-<N>.md
# ---------------------------------------------------------------------------

def plan_status(text: str) -> str | None:
    m = PLAN_STATUS_RE.search(text)
    return m.group(1) if m else None


def plan_included_ids(text: str) -> list[str]:
    """ACT ids whose 'Included?' cell starts with Yes in the plan scope table (PROPOSED: ids never count)."""
    ids: list[str] = []
    lines = text.split("\n")
    i = 0
    while i < len(lines):
        ln = lines[i]
        if ln.strip().startswith("|"):
            header = [unbt(c) for c in split_cells(ln)]
            inc = next((k for k, c in enumerate(header) if c.startswith("Included")), None)
            id_col = next((k for k, c in enumerate(header) if c in ("ID", "ACT ID")), None)
            if inc is not None and id_col is not None:
                j = i + 2
                while j < len(lines) and lines[j].strip().startswith("|"):
                    cells = split_cells(lines[j])
                    if (len(cells) == len(header) and unbt(cells[inc]).lower().startswith("yes")
                            and not PROPOSED_ACT_RE.search(cells[id_col])):
                        m = ACT_ID_RE.search(cells[id_col])
                        if m and m.group(0) not in ids:
                            ids.append(m.group(0))
                    j += 1
                i = j
                continue
        i += 1
    return ids


def plan_permitted_files(text: str) -> list[str]:
    lines = text.split("\n")
    start = None
    for i, ln in enumerate(lines):
        if ln.startswith("## ") and ln[3:].strip().lower().startswith("files permitted to edit"):
            start = i + 1
            break
    if start is None:
        return []
    out: list[str] = []
    bullet = re.compile(r"^\s*(?:[-*]|\d+\.)\s+" + BT + r"(nscad/[^" + BT + r"\s]+)" + BT)
    for j in range(start, len(lines)):
        if lines[j].startswith("## "):
            break
        m = bullet.match(lines[j])
        if m:
            out.append(m.group(1).rstrip(".,;:"))
    return out


def md_link_problems(text: str, base_dir: Path) -> tuple[list[str], int]:
    """Relative Markdown links outside code that do not resolve from base_dir."""
    cleaned = re.sub(BT * 3 + r"[\s\S]*?" + BT * 3, lambda m: "\n" * m.group(0).count("\n"), text)
    cleaned = re.sub(BT + r"[^" + BT + r"\n]+" + BT, "", cleaned)
    problems: list[str] = []
    n = 0
    link_re = re.compile(r"(?<!!)\[[^\]]+\]\(([^)\n]+)\)")
    for lno, line in enumerate(cleaned.splitlines(), start=1):
        for m in link_re.finditer(line):
            raw = m.group(1).strip()
            if raw.startswith(("http://", "https://", "mailto:", "#")):
                continue
            tgt = raw.split("#", 1)[0].strip()
            if not tgt:
                continue
            n += 1
            if not (base_dir / tgt).resolve().exists():
                problems.append(f"line {lno}: broken link ({tgt})")
    return problems, n


def href_to_repo_path(href: str) -> str:
    """Turn a backlog link such as ../audits/x/y/verdict.md#L5 into audits/x/y/verdict.md#L5."""
    path, _, frag = href.partition("#")
    norm = posixpath.normpath(posixpath.join("actions", path))
    return norm + ("#" + frag if frag else "")

