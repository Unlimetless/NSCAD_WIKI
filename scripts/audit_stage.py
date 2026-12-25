#!/usr/bin/env python3
"""
Deterministic staging for the staged internal audit (0 model tokens).

--tables --unit <topic>
    Reads packs/nscad/pack.json, packs/nscad/classes.json, packs/nscad/passes.json,
    audits/units.json, wiki/_generated/codebase_index.json and lessons.md, and writes
    into --out (default /tmp/nscad-audit/<topic>/tables/). Existing files are never
    overwritten.
      cells.tsv        cell_id, function, location, param, class, status, rule
      batches.tsv      batch, functions (comma list), active_cells  (probe-matrix)
      lists.tsv        list, id, ref, detail   (HELPER, LESSONS, SIBLINGS, ORACLE,
                       TESTS, CALLER)
      passes/<id>.json input manifest of every pass; "empty": true when it has no input

Cell ids: F<nn>.<param>.C<k> (argument table, classes 1-7) and F<nn>.C<k> (function
table, classes 8-13). F<nn> numbers the unit's functions in file and line order.

--summary --unit <topic>
    Writes <audit-dir>/wave1-summary.md from the wave 1 pass outputs: findings,
    NA_JUSTIFIED cells, and per-function CONTRACT values with their evidence.
--sweep <patterns.txt> --unit <topic>
    Searches nscad/src and nscad/include for each pattern (one regular expression
    per line, '#' lines ignored), with comments and string literals removed, maps
    every match to the function that contains it and writes
    <audit-dir>/passes/copy-sweep/sweep.tsv with one row per candidate function.
    A copy of patterns.txt is saved next to it.
--merge --unit <topic>
    Writes <audit-dir>/internal.md, reproduce.md and na-justified.md from the pass
    outputs. Deterministic: the gate recomputes them and compares byte for byte.

Usage:
  python3 scripts/audit_stage.py --tables --unit <topic> [--root DIR] [--out DIR]
  python3 scripts/audit_stage.py --summary --unit <topic> [--root DIR] [--audit-dir DIR]
  python3 scripts/audit_stage.py --sweep FILE --unit <topic> [--root DIR] [--audit-dir DIR]
  python3 scripts/audit_stage.py --merge --unit <topic> [--root DIR] [--audit-dir DIR]

Exit codes: 0 ok, 1 refused (for example an output file exists), 2 usage or input error.
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path
from typing import Any

sys.path.insert(0, str(Path(__file__).resolve().parent))
import nscad_type_leaves as tl  # noqa: E402
import nscad_wiki_lib as lib  # noqa: E402

ARG_CLASSES = (1, 2, 3, 4, 5, 6, 7)
FUNC_CLASSES = (8, 9, 10, 11, 12, 13)
ACTIVE = "ACTIVE"
NA = "NA_SCRIPT"


class Refused(Exception):
    pass


class InputError(Exception):
    pass


def load_json(path: Path) -> Any:
    if not path.is_file():
        raise InputError(f"{path} not found")
    return json.loads(path.read_text(encoding="utf-8"))


def write_new(path: Path, text: str) -> None:
    if path.exists():
        raise Refused(f"refusing to overwrite {path}")
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


def tsv(rows: list[list[str]], header: list[str]) -> str:
    def clean(v: str) -> str:
        return str(v).replace("\t", " ").replace("\n", " ")
    return "\n".join("\t".join(clean(c) for c in r) for r in [header] + rows) + "\n"


# ---------------------------------------------------------------------------
# Types
# ---------------------------------------------------------------------------

def norm(t: str) -> str:
    return re.sub(r"\s+", " ", t.strip())


def is_ref(t: str) -> bool:
    return norm(t).endswith("&")


def is_ptr(t: str) -> bool:
    s = norm(t)
    return s.endswith("*") or s.endswith("* const")


def is_const(t: str) -> bool:
    s = norm(t)
    if s.startswith("const "):
        return True
    # "Point2D * const" is a const pointer; "const Point2D *" is a pointer to const.
    return bool(re.search(r"\*\s*const$", s)) and not s.startswith("const")


def base_type(t: str) -> str:
    s = norm(t)
    s = re.sub(r"\bconst\b", " ", s)
    s = re.sub(r"\bvolatile\b", " ", s)
    s = s.replace("&", " ").replace("*", " ")
    s = re.sub(r"\s+", " ", s).strip()
    s = re.sub(r"\s*<", "<", s)
    s = re.sub(r"\s*,\s*", ", ", s)
    return s


def short_name(b: str) -> str:
    s = re.sub(r"<.*>", "", b)
    return s.split("::")[-1].strip()


class Types:
    def __init__(self, index: dict[str, Any], classes: dict[str, Any]) -> None:
        self.enums = {str(t.get("name", "")) for t in index.get("types", []) if t.get("kind") == "enum"}
        self.enums |= {str(t.get("qualified_name", "")) for t in index.get("types", []) if t.get("kind") == "enum"}
        self.geometry = set(classes.get("geometry_structs", []))
        self.containers = list(classes.get("container_templates", []))
        self.floats = set(classes.get("floating_types", []))
        self.signed = set(classes.get("signed_integer_types", []))
        self.unsigned = set(classes.get("unsigned_integer_types", []))
        self.leaves = tl.Solver(index.get("types", []), classes)

    def kind(self, t: str) -> str:
        b = base_type(t)
        s = short_name(b)
        if b == "bool":
            return "bool"
        if b in self.enums or s in self.enums:
            return "enum"
        if b in self.floats:
            return "float"
        if b in self.unsigned or b.startswith("unsigned"):
            return "unsigned"
        if b in self.signed:
            return "signed"
        if any(b.startswith(c + "<") for c in self.containers):
            return "container"
        if s in self.geometry:
            return "geometry"
        return "other"

    def numeric(self, t: str) -> bool:
        return self.kind(t) in ("float", "signed", "unsigned")


def is_out(t: str) -> bool:
    """Non-const reference or non-const pointer parameter."""
    s = norm(t)
    if is_ref(s):
        return not s.startswith("const ")
    if is_ptr(s):
        return not s.startswith("const ")
    return False


def is_input(t: str) -> bool:
    return not is_out(t)


def param_label(name: str, i: int) -> str:
    lab = re.sub(r"[^A-Za-z0-9_]", "", name or "")
    return lab or f"p{i + 1}"


def implicit_this(fn: dict[str, Any]) -> tuple[str, str] | None:
    """Implicit object parameter of a non-static member function (CXXMethodDecl)."""
    if fn.get("kind") != "CXXMethodDecl" or fn.get("is_static_method") is not False:
        return None
    owner = str(fn.get("owner_type") or "")
    if not owner:
        return None
    return ("this", owner)


def func_params(fn: dict[str, Any]) -> list[tuple[str, str]]:
    this = implicit_this(fn)
    head = [this] if this else []
    if isinstance(fn.get("params"), list):
        return head + [(param_label(str(p.get("name", "")), i), str(p.get("type", "")))
                       for i, p in enumerate(fn["params"])]
    sig = str(fn.get("signature", ""))
    m = re.search(r"\((.*)\)", sig)
    if not m or not m.group(1).strip() or m.group(1).strip() == "void":
        return head
    parts, depth, cur = [], 0, ""
    for ch in m.group(1):
        if ch == "<":
            depth += 1
        elif ch == ">":
            depth -= 1
        if ch == "," and depth == 0:
            parts.append(cur)
            cur = ""
        else:
            cur += ch
    parts.append(cur)
    return head + [(f"p{i + 1}", norm(p)) for i, p in enumerate(parts)]


# ---------------------------------------------------------------------------
# Class rules
# ---------------------------------------------------------------------------

def arg_status(k: int, ptype: str, params: list[tuple[str, str]], ty: Types) -> tuple[str, str]:
    kind = ty.kind(ptype)
    if k in (1, 2):
        shape = ty.leaves.resolve(ptype)
        sk = shape["kind"]
        if sk == "opaque_context":
            return NA, f"C{k}: context object (opaque_context_types)"
        if sk == "no_floating":
            return NA, f"C{k}: no floating leaf in parameter type"
        if kind in ("bool", "enum", "signed", "unsigned"):
            return NA, f"C{k}: bool, integer or enum parameter"
        if sk == "unknown":
            return ACTIVE, f"C{k}: floating leaves not resolved from the index; NA_JUSTIFIED needs EV:SOURCE"
        return ACTIVE, f"C{k}: floating leaves ({sk})"
    if k in (3, 5):
        if kind in ("bool", "enum", "signed", "unsigned"):
            return NA, f"C{k}: bool, integer or enum parameter"
        return ACTIVE, f"C{k}: non-integral parameter"
    if k == 4:
        if kind in ("bool", "enum", "unsigned"):
            return NA, "C4: bool, enum or unsigned integer"
        return ACTIVE, "C4: signed, floating or other parameter"
    if k == 6:
        if kind == "container":
            return ACTIVE, "C6: container parameter"
        if is_ptr(ptype) and any(ty.numeric(t) for _, t in params if t != ptype):
            return ACTIVE, "C6: pointer+count"
        return NA, "C6: not a container or pointer+count"
    if k == 7:
        if is_ptr(ptype):
            return ACTIVE, "C7: pointer parameter"
        return NA, "C7: not a pointer"
    raise ValueError(k)


THRESHOLD_TOKEN_RE = re.compile(
    r"\b(?:is_zero|nearly_equal|GEOMETRIC_EPS|ANGLE_EPS|ANGLE_ABS|DENOM_EPS|MIN_LEN_SQ|DET_EPS|PARALLEL_REL_TOL)\b"
)


def _is_container_input(t: str, ty: Types) -> bool:
    return ty.kind(t) == "container" or short_name(base_type(t)) == "Polygon2D"


def function_thresholds(root: Path, fn: dict[str, Any], index: dict[str, Any]) -> list[str]:
    """Return sorted tolerance constants/predicates/helpers referenced inside fn's body range."""
    rel_file = str(fn.get("file", ""))
    start_line = int(fn.get("line", 0))
    if not rel_file or start_line <= 0:
        return []
    end_line = 10**9
    for other in index.get("functions", []):
        if other.get("file") != rel_file or not other.get("is_definition"):
            continue
        ol = int(other.get("line", 0))
        if ol <= start_line:
            continue
        oqn = str(other.get("qualified_name", ""))
        oname = str(other.get("name", ""))
        if "lambda" in oqn.lower() or "lambda" in oname.lower():
            continue
        if ol < end_line:
            end_line = ol
    hits: set[str] = set()
    for section in ("tolerance_usage", "tolerance_helper_usage"):
        table = index.get(section, {})
        if not isinstance(table, dict):
            continue
        for name, entries in table.items():
            for entry in entries or []:
                if entry.get("file") == rel_file and start_line <= int(entry.get("line", 0)) < end_line:
                    hits.add(str(name))
                    break
    src_path = root / "nscad" / rel_file
    if src_path.is_file():
        sys.path.insert(0, str(Path(__file__).resolve().parent))
        import build_index  # noqa: E402
        cleaned = build_index.strip_cpp_comments_and_strings(src_path.read_text(encoding="utf-8", errors="replace"))
        lines = cleaned.splitlines()
        snippet = "\n".join(lines[start_line - 1:min(end_line - 1, len(lines))])
        hits.update(THRESHOLD_TOKEN_RE.findall(snippet))
    return sorted(hits)


def func_status(k: int, params: list[tuple[str, str]], ty: Types) -> tuple[str, str]:
    inputs = [t for _, t in params if is_input(t)]
    outs = [t for _, t in params if is_out(t)]
    kinds_in = [ty.kind(t) for t in inputs]
    has_container = "container" in kinds_in
    n_containers = sum(1 for t in inputs if _is_container_input(t, ty))
    has_ptr_count = any(is_ptr(t) for t in inputs) and any(ty.numeric(t) for t in inputs)
    has_geom = "geometry" in kinds_in
    counts: dict[str, int] = {}
    for t in inputs:
        counts[base_type(t)] = counts.get(base_type(t), 0) + 1
    same_type2 = any(n >= 2 for n in counts.values())
    if k in (8, 10):
        if same_type2 or has_container or has_geom:
            return ACTIVE, f"C{k}: same-type inputs, container or geometry struct"
        return NA, f"C{k}: no same-type input pair, container or geometry struct"
    if k == 9:
        if "float" in kinds_in or has_geom or has_container:
            return ACTIVE, "C9: floating input or struct with floating fields"
        return NA, "C9: no floating input"
    if k == 11:
        if n_containers >= 2:
            return ACTIVE, "C11: parallel_containers (excess-element NaN/Inf required)"
        numeric = sum(1 for t in inputs if ty.numeric(t))
        if has_container or has_ptr_count or has_geom or numeric >= 2:
            return ACTIVE, "C11: container, pointer+count, container struct or >= 2 numeric inputs"
        return NA, "C11: no cross-argument bound possible by type"
    if k == 12:
        if outs:
            return ACTIVE, "C12: non-const reference or pointer parameter"
        return NA, "C12: no output parameter"
    if k == 13:
        in_bases = {base_type(t) for t in inputs}
        if any(base_type(t) in in_bases for t in outs):
            return ACTIVE, "C13: output type matches an input type"
        return NA, "C13: no compatible input/output types"
    raise ValueError(k)


# ---------------------------------------------------------------------------
# Unit functions
# ---------------------------------------------------------------------------

def find_unit(units: dict[str, Any], uid: str) -> dict[str, Any] | None:
    for key in ("vertical_units", "horizontal_units"):
        for u in units.get(key, []):
            if u.get("id") == uid:
                return u
    return None


def unit_functions(unit: dict[str, Any], index: dict[str, Any]) -> list[dict[str, Any]]:
    files = set(unit.get("files", []))
    fl = unit.get("functions")
    in_files = [
        f for f in index.get("functions", [])
        if f.get("layer") in ("include", "src") and "nscad/" + str(f.get("file", "")) in files
    ]
    if isinstance(fl, list):
        for entry in fl:
            entry_s = str(entry)
            sids = {lib.symbol_id(f) for f in in_files if lib.unit_entry_matches_func(f, entry_s)}
            if len(sids) > 1:
                raise ValueError(
                    f"Unit {unit.get('id')}: ambiguous functions entry {entry_s!r} matches "
                    f"{len(sids)} overloads in {sorted(files)}; use mangled key"
                )
        out = [f for f in in_files if any(lib.unit_entry_matches_func(f, str(e)) for e in fl)]
    else:
        out = list(in_files)
    out.sort(key=lambda f: (str(f.get("file", "")), int(f.get("line", 0)), str(f.get("qualified_name", ""))))
    return out


def owner_group(fn: dict[str, Any]) -> tuple[str, str]:
    qn = str(fn.get("qualified_name", ""))
    parts = qn.split("::")
    owner = "::".join(parts[:-1]) if len(parts) > 1 else ""
    # Only members of a struct or class (owner component starts uppercase) form a group;
    # free functions, also those in an anonymous namespace, are single-function groups.
    if len(parts) < 2 or not parts[-2][:1].isupper():
        owner = qn
    return (str(fn.get("file", "")), owner)


# ---------------------------------------------------------------------------
# Lists
# ---------------------------------------------------------------------------

def strip_cpp_comments_keep_strings(source: str) -> str:
    """Strip C++ // and /* */ comments while keeping string literals intact."""
    out: list[str] = []
    i = 0
    n = len(source)
    state = "code"
    while i < n:
        ch = source[i]
        nxt = source[i + 1] if i + 1 < n else ""
        if state == "code":
            if ch == "/" and nxt == "/":
                out.append("  ")
                i += 2
                state = "line_comment"
            elif ch == "/" and nxt == "*":
                out.append("  ")
                i += 2
                state = "block_comment"
            elif ch == '"':
                out.append(ch)
                i += 1
                state = "string"
            elif ch == "'":
                out.append(ch)
                i += 1
                state = "char"
            else:
                out.append(ch)
                i += 1
        elif state == "line_comment":
            if ch == "\n":
                out.append("\n")
                state = "code"
            else:
                out.append(" ")
            i += 1
        elif state == "block_comment":
            if ch == "*" and nxt == "/":
                out.append("  ")
                i += 2
                state = "code"
            else:
                out.append("\n" if ch == "\n" else " ")
                i += 1
        elif state == "string":
            out.append(ch)
            if ch == "\\" and i + 1 < n:
                out.append(source[i + 1])
                i += 2
                continue
            if ch == '"':
                state = "code"
            i += 1
        elif state == "char":
            out.append(ch)
            if ch == "\\" and i + 1 < n:
                out.append(source[i + 1])
                i += 2
                continue
            if ch == "'":
                state = "code"
            i += 1
    return "".join(out)


def tree_core_helper_files(root: Path, lessons_rel: str, prefix: str) -> set[str]:
    """Return nscad/<prefix>*.{hpp,h} files named on Helper: lines in Tree branches 1-3 only."""
    path = root / lessons_rel
    if not path.is_file():
        return set()
    lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
    in_tree = False
    branch: int | None = None
    found: set[str] = set()
    pat = re.compile(r"\bnscad/" + re.escape(prefix) + r"[A-Za-z0-9_./-]+\.(?:hpp|h)\b")
    for ln in lines:
        if ln.startswith("## "):
            if in_tree:
                break
            in_tree = ln.strip().lower() == "## kernel design tree"
            branch = None
            continue
        if not in_tree:
            continue
        bm = re.match(r"^-\s*\*\*(\d+)\.", ln)
        if bm:
            branch = int(bm.group(1))
            continue
        if branch not in (1, 2, 3):
            continue
        if re.match(r"^\s*-\s*Helper:", ln):
            found.update(pat.findall(ln))
    return found


def helper_rows(root: Path, index: dict[str, Any], helpers_dir: str,
                unit: dict[str, Any], funcs: list[dict[str, Any]],
                lessons_rel: str) -> list[list[str]]:
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    import build_index  # noqa: E402

    prefix = (helpers_dir[len("nscad/"):] if helpers_dir.startswith("nscad/") else helpers_dir).rstrip("/") + "/"
    all_helper_files = {
        "nscad/" + str(f.get("path"))
        for f in index.get("files", [])
        if str(f.get("path", "")).startswith(prefix)
    }
    by_key = key_index(index)
    unit_files = set(unit.get("files", []))
    candidates: set[str] = set()

    # 1. Unit AST callees pointing into helpers_dir
    for f in funcs:
        for c in f.get("callees", []):
            g = by_key.get(str(c))
            if g and str(g.get("file", "")).startswith(prefix):
                candidates.add("nscad/" + str(g["file"]))

    # 2. Same-file sibling AST callees pointing into helpers_dir
    for s in index.get("functions", []):
        if "nscad/" + str(s.get("file", "")) not in unit_files:
            continue
        for c in s.get("callees", []):
            g = by_key.get(str(c))
            if g and str(g.get("file", "")).startswith(prefix):
                candidates.add("nscad/" + str(g["file"]))

    # 3. Direct #include of internal/ headers & 4. identifier/owner-typed mentions in unit source files
    import evidence_check as evc  # noqa: E402

    inc_re = re.compile(r'#\s*include\s*["<](?:[^">]*/)?internal/([^">]+)[">]')
    ident_tokens: set[str] = set()
    cleaned_unit_texts: list[str] = []
    for rel in sorted(unit_files):
        fpath = root / rel
        if not fpath.is_file():
            continue
        raw = fpath.read_text(encoding="utf-8", errors="replace")
        no_comments = strip_cpp_comments_keep_strings(raw)
        for m in inc_re.finditer(no_comments):
            candidates.add("nscad/" + prefix + m.group(1))
        cleaned = build_index.strip_cpp_comments_and_strings(raw)
        cleaned_unit_texts.append(cleaned)
        ident_tokens.update(re.findall(r"[A-Za-z_][A-Za-z0-9_]*", cleaned))

    if ident_tokens:
        for h in index.get("functions", []):
            if not h.get("is_definition"):
                continue
            hfile = str(h.get("file", ""))
            if not hfile.startswith(prefix):
                continue
            hname = str(h.get("name", ""))
            if len(hname) >= 3 and not hname.startswith(("~", "operator")) and hname in ident_tokens:
                candidates.add("nscad/" + hfile)
                continue
            if h.get("kind") == "CXXMethodDecl" and (len(hname) < 3 or hname.startswith("operator")):
                ow = evc._resolve_fn_owner_short(h)
                if ow and ow in ident_tokens:
                    for ctxt in cleaned_unit_texts:
                        if ow not in ctxt:
                            continue
                        if h.get("is_static_method") is True:
                            if re.search(rf"(?<![A-Za-z0-9_]){re.escape(ow)}\s*::\s*{re.escape(hname)}\s*\(", ctxt):
                                candidates.add("nscad/" + hfile)
                                break
                        elif evc._member_call_matches_owner(ctxt, ow, hname):
                            candidates.add("nscad/" + hfile)
                            break

    # 5. Core Kernel Design Tree branches 1-3 Helper: files only (Tree 4 excluded)
    candidates.update(tree_core_helper_files(root, lessons_rel, prefix))

    files = sorted(candidates & all_helper_files)
    rows = []
    for rel in files:
        defs = [f for f in index.get("functions", [])
                if "nscad/" + str(f.get("file", "")) == rel and f.get("is_definition")]
        defs.sort(key=lambda f: (int(f.get("line", 0)), str(f.get("qualified_name", ""))))
        if not defs:
            rows.append(["HELPER", rel, rel, "file (no function definition in index)"])
        for f in defs:
            rows.append(["HELPER", str(f.get("qualified_name")), rel,
                         f"{rel}:{f.get('line')} {f.get('signature', '')}"])
    return rows


def test_files_for_unit(root: Path, funcs: list[dict[str, Any]]) -> list[tuple[str, str]]:
    """Return sorted (nscad/tests/... path, origin) combining AST direct_tests and owner-aware text call refs."""
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    import build_index  # noqa: E402
    import evidence_check as evc  # noqa: E402

    ast_set = {"nscad/" + str(t) for f in funcs for t in f.get("direct_tests", [])}
    all_tests = set(ast_set)
    fast_patterns: list[str] = []
    seen_pats: set[str] = set()
    typed_member_fns: list[tuple[str, str]] = []  # (owner_short, fname)
    seen_typed: set[tuple[str, str]] = set()
    special_fns: list[dict[str, Any]] = []  # ctors, dtors, conversions, free operators

    for f in funcs:
        name = str(f.get("name", ""))
        if not name:
            continue
        kind = str(f.get("kind", "") or "")
        is_static = f.get("is_static_method")
        owner_short = evc._resolve_fn_owner_short(f)
        esc = re.escape(name)

        if kind == "CXXMethodDecl" and is_static is True and owner_short:
            pat_s = rf"(?<![A-Za-z0-9_]){re.escape(owner_short)}\s*::\s*{esc}\s*\("
            if pat_s not in seen_pats:
                seen_pats.add(pat_s)
                fast_patterns.append(pat_s)
        elif kind == "CXXMethodDecl" and is_static is False and owner_short:
            key_t = (owner_short, name)
            if key_t not in seen_typed:
                seen_typed.add(key_t)
                typed_member_fns.append(key_t)
        elif kind in ("CXXConstructorDecl", "CXXDestructorDecl", "CXXConversionDecl") and owner_short:
            special_fns.append(f)
        elif name.startswith("operator"):
            special_fns.append(f)
        elif name.startswith("~"):
            continue
        else:
            if len(name) < 3:
                continue
            qn = str(f.get("qualified_name", "") or "")
            ns_parts = [p for p in qn.split("::")[:-1] if p and p != "(anon)"]
            if ns_parts:
                suffixes = [r"\s*::\s*".join(re.escape(p) for p in ns_parts[i:]) for i in range(len(ns_parts))]
                pat_s = (
                    rf"(?:(?<![A-Za-z0-9_.>:])|"
                    rf"(?<![A-Za-z0-9_])(?:{'|'.join(suffixes)})\s*::\s*){esc}\s*\("
                )
            else:
                pat_s = rf"(?<![A-Za-z0-9_.>:]){esc}\s*\("
            if pat_s not in seen_pats:
                seen_pats.add(pat_s)
                fast_patterns.append(pat_s)

    tests_dir = root / "nscad" / "tests"
    if (fast_patterns or typed_member_fns or special_fns) and tests_dir.is_dir():
        fast_rx = re.compile("|".join(f"(?:{p})" for p in fast_patterns)) if fast_patterns else None
        for p in sorted(tests_dir.rglob("*")):
            if not p.is_file() or p.suffix not in (".cpp", ".hpp", ".h", ".c", ".cc"):
                continue
            rel = "nscad/" + p.relative_to(root / "nscad").as_posix()
            if rel in all_tests:
                continue
            raw = p.read_text(encoding="utf-8", errors="replace")
            cleaned = build_index.strip_cpp_comments_and_strings(raw)
            if fast_rx is not None and fast_rx.search(cleaned):
                all_tests.add(rel)
                continue
            matched = False
            if typed_member_fns:
                active_typed = [
                    (ow, nm)
                    for ow, nm in typed_member_fns
                    if ow in raw
                    or (
                        nm.startswith("operator")
                        and (
                            f"operator{nm[len('operator'):].strip()}" in raw
                            or f"operator {nm[len('operator'):].strip()}" in raw
                        )
                    )
                ]
                if active_typed:
                    blocks = evc._top_level_code_blocks(cleaned)
                    for ow, nm in active_typed:
                        for _, _, btxt in blocks:
                            if ow not in btxt and not nm.startswith("operator"):
                                continue
                            direct, smart, seq = evc._collect_owner_typed_vars(btxt, ow)
                            if evc._line_invokes_member_fn(btxt, ow, nm, direct, smart, seq):
                                matched = True
                                break
                        if matched:
                            break
            if not matched and special_fns:
                for sf in special_fns:
                    skind = str(sf.get("kind", "") or "")
                    sname = str(sf.get("name", ""))
                    sow = evc._resolve_fn_owner_short(sf)
                    if skind == "CXXConstructorDecl" and sow and sow in raw:
                        if evc._has_owner_construction(cleaned, sow):
                            matched = True
                            break
                    elif skind == "CXXDestructorDecl" and sow and sow in raw:
                        if evc._has_owner_construction(cleaned, sow) or re.search(rf"~\s*{re.escape(sow)}\s*\(", cleaned):
                            matched = True
                            break
                    elif skind == "CXXConversionDecl" and sow and sow in raw:
                        if evc._conversion_matches_owner(cleaned, sow, sname):
                            matched = True
                            break
                    elif skind == "FunctionDecl" and sname.startswith("operator"):
                        if evc._free_fn_call_matches(cleaned, sf):
                            matched = True
                            break
            if matched:
                all_tests.add(rel)
    return [(t, "direct AST test" if t in ast_set else "text ref in nscad/tests") for t in sorted(all_tests)]


def lesson_blocks(text: str) -> list[tuple[str, str]]:
    blocks: list[tuple[str, list[str]]] = []
    cur: tuple[str, list[str]] | None = None
    for ln in text.splitlines():
        m = re.match(r"^### (LES-[A-Z]+-[0-9]+)\b", ln)
        if m:
            cur = (m.group(1), [ln])
            blocks.append(cur)
            continue
        if ln.startswith("#"):
            cur = None
            continue
        if cur is not None:
            cur[1].append(ln)
    return [(lid, "\n".join(lines)) for lid, lines in blocks]


def lesson_rows(root: Path, lessons_rel: str, unit: dict[str, Any], funcs: list[dict[str, Any]]) -> list[list[str]]:
    path = root / lessons_rel
    if not path.is_file():
        return []
    needles = set(unit.get("files", []))
    for f in funcs:
        needles.add(str(f.get("name", "")))
    rows = []
    for lid, body in lesson_blocks(path.read_text(encoding="utf-8")):
        hit = sorted(n for n in needles if n and re.search(r"(?<![A-Za-z0-9_])" + re.escape(n) + r"(?![A-Za-z0-9_])", body))
        if hit:
            rows.append(["LESSONS", lid, lid, "mentions " + ", ".join(hit)])
    return rows


def key_index(index: dict[str, Any]) -> dict[str, dict[str, Any]]:
    return {str(f.get("key")): f for f in index.get("functions", [])}


def callee_name(k: str, by_key: dict[str, dict[str, Any]]) -> str:
    f = by_key.get(k)
    if f is not None:
        return str(f.get("qualified_name"))
    return k.split("|", 1)[0]


# ---------------------------------------------------------------------------
# Tables
# ---------------------------------------------------------------------------

def build_tables(root: Path, topic: str) -> dict[str, str]:
    pack = load_json(root / "packs" / "nscad" / "pack.json")
    paths = pack["paths"]
    classes = load_json(root / paths["classes"])
    passes = load_json(root / paths["passes"])
    units = load_json(root / paths["units"])
    index = load_json(root / paths["index"])
    unit = find_unit(units, topic)
    if unit is None:
        raise InputError(f"unit {topic!r} not found in {paths['units']}")
    ty = Types(index, classes)
    funcs = unit_functions(unit, index)
    by_key = key_index(index)
    budget = int(classes.get("cell_budget", 50))

    cell_rows: list[list[str]] = []
    active_by_fn: list[int] = []
    ids: list[str] = []
    for n, f in enumerate(funcs, start=1):
        fid = f"F{n:02d}"
        ids.append(fid)
        qn = str(f.get("qualified_name"))
        loc = f"nscad/{f.get('file')}:{f.get('line')}"
        params = func_params(f)
        active = 0
        for pname, ptype in params:
            for k in ARG_CLASSES:
                st, rule = arg_status(k, ptype, params, ty)
                active += st == ACTIVE
                cell_rows.append([f"{fid}.{pname}.C{k}", qn, loc, f"{pname}: {norm(ptype)}", str(k), st, rule])
        for k in FUNC_CLASSES:
            st, rule = func_status(k, params, ty)
            if k == 10:
                th = function_thresholds(root, f, index)
                if th:
                    st = ACTIVE
                    marker = "threshold_straddle:" + ",".join(th)
                    rule = f"C10: {marker}" if rule.startswith("C10: no ") else f"{rule}; {marker}"
            active += st == ACTIVE
            cell_rows.append([f"{fid}.C{k}", qn, loc, "-", str(k), st, rule])
        active_by_fn.append(active)

    # Groups: same file and same owner (struct/class/namespace prefix), in order.
    groups: list[dict[str, Any]] = []
    for f, fid, act in zip(funcs, ids, active_by_fn):
        g = owner_group(f)
        if groups and groups[-1]["key"] == g:
            groups[-1]["ids"].append(fid)
            groups[-1]["names"].append(str(f.get("qualified_name")))
            groups[-1]["active"] += act
        else:
            groups.append({"key": g, "ids": [fid], "names": [str(f.get("qualified_name"))], "active": act})
    batches: list[dict[str, Any]] = []
    for g in groups:
        if batches and batches[-1]["active"] + g["active"] <= budget:
            batches[-1]["ids"] += g["ids"]
            batches[-1]["names"] += g["names"]
            batches[-1]["active"] += g["active"]
        else:
            batches.append({"ids": list(g["ids"]), "names": list(g["names"]), "active": g["active"]})
    batch_rows = [[str(i), ",".join(b["ids"]), str(b["active"]), ",".join(b["names"])]
                  for i, b in enumerate(batches, start=1)]

    unit_keys = {str(f.get("key")) for f in funcs}
    lists: list[list[str]] = []
    helpers = helper_rows(root, index, str(paths.get("helpers_dir", "nscad/src/internal")),
                          unit, funcs, str(paths.get("lessons", "lessons.md")))
    lists += helpers
    lessons = lesson_rows(root, str(paths.get("lessons", "lessons.md")), unit, funcs)
    lists += lessons
    siblings: list[list[str]] = []
    oracle: list[list[str]] = []
    for f, fid in zip(funcs, ids):
        qn = str(f.get("qualified_name"))
        callees = sorted({callee_name(str(c), by_key) for c in f.get("callees", [])})
        siblings.append(["SIBLINGS", fid, qn, "callees: " + (", ".join(callees) if callees else "none")])
        oracle.append(["ORACLE", fid, qn, str(f.get("signature", ""))])
    lists += siblings + oracle
    test_rows = [["TESTS", t, t, detail] for t, detail in test_files_for_unit(root, funcs)]
    lists += test_rows
    caller_keys = sorted({str(c) for f in funcs for c in f.get("callers", [])} - unit_keys)
    caller_rows = []
    for c in caller_keys:
        g = by_key.get(c)
        ref = callee_name(c, by_key)
        where = f"nscad/{g.get('file')}:{g.get('line')}" if g is not None else c
        caller_rows.append(["CALLER", callee_name(c, by_key), ref, "caller outside the unit at " + where])
    lists += caller_rows

    out: dict[str, str] = {
        "cells.tsv": tsv(cell_rows, ["cell_id", "function", "location", "param", "class", "status", "rule"]),
        "batches.tsv": tsv(batch_rows, ["batch", "function_ids", "active_cells", "functions"]),
        "lists.tsv": tsv(lists, ["list", "id", "ref", "detail"]),
    }
    inputs = {
        "probe-matrix": [b["ids"] for b in batches],
        "oracle-math": [r[1] for r in oracle],
        "siblings": [r[1] for r in siblings],
        "helpers": [r[1] + " @ " + r[2] for r in helpers],
        "lessons": [r[1] for r in lessons],
        "copy-sweep": [str(f.get("qualified_name")) for f in funcs],
        "caller-impact": [r[1] for r in caller_rows],
        "existing-tests": [r[1] for r in test_rows],
    }
    for p in passes:
        pid = str(p["id"])
        items = inputs.get(pid, [])
        manifest = {"pass": pid, "wave": p.get("wave"), "unit": topic, "batched": bool(p.get("batched")),
                    "skip_if_empty": bool(p.get("skip_if_empty")), "empty": len(items) == 0,
                    "inputs": items}
        out[f"passes/{pid}.json"] = json.dumps(manifest, indent=2, ensure_ascii=True) + "\n"
    return out


def run_tables(root: Path, topic: str, out_dir: Path) -> int:
    files = build_tables(root, topic)
    taken = [n for n in files if (out_dir / n).exists()]
    if taken:
        raise Refused(f"refusing to overwrite existing output in {out_dir}: " + ", ".join(taken))
    for name, text in files.items():
        write_new(out_dir / name, text)
    print(f"tables for {topic}: {len(files)} file(s) written to {out_dir}")
    return 0


# ---------------------------------------------------------------------------
# Shared readers
# ---------------------------------------------------------------------------

def read_tsv(path: Path) -> list[dict[str, str]]:
    if not path.is_file():
        raise InputError(f"{path} not found")
    lines = path.read_text(encoding="utf-8").splitlines()
    head = lines[0].split("\t")
    return [dict(zip(head, ln.split("\t"))) for ln in lines[1:] if ln.strip()]


def audit_dir_of(topic: str, given: str | None) -> Path:
    return Path(given).resolve() if given else Path("/tmp/nscad-audit") / topic


def pass_output_files(adir: Path, pid: str) -> list[Path]:
    if pid == "probe-matrix":
        return sorted((adir / "passes" / "probe-matrix").glob("b*/cells.md"),
                      key=lambda p: int(re.sub(r"\D", "", p.parent.name) or 0))
    f = adir / "passes" / pid / "report.md"
    return [f] if f.is_file() else []


def manifest_of(adir: Path, pid: str) -> dict[str, Any]:
    return load_json(adir / "tables" / "passes" / f"{pid}.json")


STAGED_INDEX_FORMAT = "Format: staged-index-v2"
FINDING_LINE_RE = re.compile(r"\bFINDING (F-[0-9]+)\b")
CELL_TOKEN_RE = re.compile(r"(?<![A-Za-z0-9_.])(F[0-9]+(?:\.[A-Za-z0-9_]+)?\.C[0-9]+)(?![A-Za-z0-9_])")
EV_TAG_RE = re.compile(r"EV:(?:CELL\s+[^\s|]+\s+[^\s|]+|[A-Z]+\s+[^\s|]+)")
EV_TOKEN_RE = EV_TAG_RE


def _unique_evs(line: str) -> str:
    seen: list[str] = []
    for tok in EV_TAG_RE.findall(line):
        norm_tok = re.sub(r"\s+", " ", tok.strip())
        if norm_tok not in seen:
            seen.append(norm_tok)
    return " ".join(seen)


def _short_summary(line: str, limit: int = 160) -> str:
    s = line.strip()
    if s.startswith("|") and s.endswith("|"):
        s = " ".join(c.strip() for c in s[1:-1].split("|") if c.strip())
    s = re.sub(r"^\s*(?:[-*+]|\d+\.)\s+", "", s)
    s = EV_TAG_RE.sub("", s)
    s = re.sub(r"\bFINDING F-[0-9]+\b\.?", "", s)
    s = re.sub(r"\b(?:CONTRACT|USED_BY|STATUS|APPLIES)=[^\s|]+\.?", "", s)
    s = s.replace("|", " ")
    s = re.sub(r"\s+", " ", s).strip(" .-")
    if not s:
        return "(see pass report)"
    dot = s.find(". ")
    if 0 < dot <= limit:
        s = s[:dot + 1]
    elif len(s) > limit:
        s = s[:limit - 3].rstrip() + "..."
    return s


def _format_finding_line(pid: str, fid: str, rel: str, lno: int, raw_line: str, link: bool = False) -> str:
    short = _short_summary(raw_line)
    evs = _unique_evs(raw_line)
    loc = f"[{rel}:{lno}]({rel}#L{lno})" if link else f"{rel}:{lno}"
    parts = [f"- {pid}:{fid}", loc, short]
    if evs:
        parts.append(evs)
    return " | ".join(parts)


def table_rows(text: str) -> list[list[str]]:
    rows = []
    for ln in text.splitlines():
        s = ln.strip()
        if s.startswith("|") and s.endswith("|"):
            cells = [c.strip() for c in s[1:-1].split("|")]
            if all(re.fullmatch(r":?-{3,}:?", c) for c in cells if c):
                continue
            rows.append(cells)
    return rows


# ---------------------------------------------------------------------------
# --summary
# ---------------------------------------------------------------------------

def summary_text(root: Path, topic: str, adir: Path) -> str:
    passes = load_json(root / "packs" / "nscad" / "passes.json")
    out = [f"# Wave 1 summary for {topic}", ""]
    findings: list[str] = []
    seen_f: set[tuple[str, str, str, int]] = set()
    naj: list[str] = []
    per_fn: dict[str, list[str]] = {}
    for p in passes:
        if int(p.get("wave", 0)) != 1:
            continue
        pid = str(p["id"])
        for f in pass_output_files(adir, pid):
            rel = f.relative_to(adir).as_posix()
            for lno, ln in enumerate(f.read_text(encoding="utf-8").splitlines(), start=1):
                for fid in FINDING_LINE_RE.findall(ln):
                    key = (pid, fid, rel, lno)
                    if key not in seen_f:
                        seen_f.add(key)
                        findings.append(_format_finding_line(pid, fid, rel, lno, ln, link=False))
                if "NA_JUSTIFIED" in ln:
                    for cid in CELL_TOKEN_RE.findall(ln)[:1]:
                        evs = _unique_evs(ln)
                        short = _short_summary(ln)
                        parts = [f"- {cid} ({pid})", f"{rel}:{lno}", short]
                        if evs:
                            parts.append(evs)
                        naj.append(" | ".join(parts))
                m = re.search(r"CONTRACT=([A-Z_]+)", ln)
                ids = CELL_TOKEN_RE.findall(ln)
                if m and ids:
                    fn = ids[0].split(".")[0]
                    per_fn.setdefault(fn, []).append(f"- {ids[0]} CONTRACT={m.group(1)} | {rel}:{lno}")
    out += ["## Findings", ""] + (findings or ["- none"]) + [""]
    out += ["## NA_JUSTIFIED cells", ""] + (naj or ["- none"]) + [""]
    out += ["## Per-function contract summary", ""]
    for fn in sorted(per_fn):
        out += [f"### {fn}", ""] + per_fn[fn] + [""]
    if not per_fn:
        out += ["- none", ""]
    return "\n".join(out).rstrip("\n") + "\n"


def run_summary(root: Path, topic: str, adir: Path) -> int:
    text = summary_text(root, topic, adir)
    path = adir / "wave1-summary.md"
    if path.exists():
        raise Refused(f"refusing to overwrite {path}")
    path.write_text(text, encoding="utf-8")
    print(f"summary written: {path}")
    return 0


# ---------------------------------------------------------------------------
# --sweep
# ---------------------------------------------------------------------------

def sweep_rows(root: Path, patterns_text: str) -> list[list[str]]:
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    import build_index  # noqa: E402
    pats = []
    for ln in patterns_text.splitlines():
        if ln.strip() and not ln.lstrip().startswith("#"):
            pats.append(ln.rstrip("\n"))
    index = load_json(root / "wiki" / "_generated" / "codebase_index.json")
    by_file: dict[str, list[dict[str, Any]]] = {}
    for f in index.get("functions", []):
        if f.get("layer") in ("src", "include"):
            by_file.setdefault("nscad/" + str(f.get("file", "")), []).append(f)
    hits: dict[str, dict[str, Any]] = {}
    for sub in ("src", "include"):
        base = root / "nscad" / sub
        if not base.is_dir():
            continue
        for path in sorted(base.rglob("*")):
            if not path.is_file() or path.suffix not in (".hpp", ".h", ".cpp", ".c", ".cc"):
                continue
            rel = "nscad/" + path.relative_to(root / "nscad").as_posix()
            text = build_index.strip_cpp_comments_and_strings(path.read_text(encoding="utf-8", errors="replace"))
            for lno, ln in enumerate(text.splitlines(), start=1):
                for pi, pat in enumerate(pats, start=1):
                    if not re.search(pat, ln):
                        continue
                    owner = None
                    for f in by_file.get(rel, []):
                        if int(f.get("line", 0)) <= lno and (owner is None or int(f.get("line", 0)) >= int(owner.get("line", 0))):
                            owner = f
                    name = str(owner.get("qualified_name")) if owner else f"{rel} (file scope)"
                    h = hits.setdefault(name, {"file": rel, "lines": [], "patterns": set()})
                    h["lines"].append(f"{rel}:{lno}")
                    h["patterns"].add(str(pi))
    rows = []
    for name in sorted(hits):
        h = hits[name]
        rows.append([name, h["file"], ",".join(h["lines"]), ",".join(sorted(h["patterns"], key=int))])
    return rows


def sweep_text(root: Path, patterns_text: str) -> str:
    return tsv(sweep_rows(root, patterns_text), ["function", "file", "matches", "patterns"])


def run_sweep(root: Path, topic: str, adir: Path, patterns: Path) -> int:
    if not patterns.is_file():
        raise InputError(f"{patterns} not found")
    ptext = patterns.read_text(encoding="utf-8")
    text = sweep_text(root, ptext)
    d = adir / "passes" / "copy-sweep"
    for name in ("sweep.tsv", "patterns.txt"):
        if (d / name).exists():
            raise Refused(f"refusing to overwrite {d / name}")
    d.mkdir(parents=True, exist_ok=True)
    (d / "sweep.tsv").write_text(text, encoding="utf-8")
    (d / "patterns.txt").write_text(ptext, encoding="utf-8")
    print(f"sweep written: {d / 'sweep.tsv'}")
    return 0


# ---------------------------------------------------------------------------
# --merge
# ---------------------------------------------------------------------------

def merge_outputs(root: Path, topic: str, adir: Path) -> dict[str, str]:
    passes = load_json(root / "packs" / "nscad" / "passes.json")
    findings: list[str] = []
    seen_f: set[tuple[str, str, str, int]] = set()
    naj: list[str] = []
    pass_links: list[str] = []
    pass_index_rows: list[str] = []
    for p in passes:
        pid = str(p["id"])
        for f in pass_output_files(adir, pid):
            rel = f.relative_to(adir).as_posix()
            pass_links.append(rel)
            body = f.read_text(encoding="utf-8").rstrip("\n").splitlines()
            fcount = 0
            for lno, ln in enumerate(body, start=1):
                if "NA_JUSTIFIED" in ln:
                    ids = CELL_TOKEN_RE.findall(ln)
                    if ids:
                        naj.append(f"| {ids[0]} | {pid} | {rel} |")
                for fid in FINDING_LINE_RE.findall(ln):
                    key = (pid, fid, rel, lno)
                    if key not in seen_f:
                        seen_f.add(key)
                        fcount += 1
                        findings.append(_format_finding_line(pid, fid, rel, lno, ln, link=True))
            pass_index_rows.append(f"| {pid} | [{rel}]({rel}) | {fcount} |")
    artifact_rels = (
        (["wave1-summary.md"] if (adir / "wave1-summary.md").is_file() else [])
        + ["na-justified.md"]
        + sorted(set(pass_links))
    )
    scope_links = ", ".join(f"[{rel}]({rel})" for rel in artifact_rels)
    naj_rows = sorted(set(naj))
    internal = [
        f"# Internal audit: {topic}",
        "",
        "## Scope",
        "",
        f"Unit {topic}; tables generated by scripts/audit_stage.py --tables.",
        STAGED_INDEX_FORMAT,
        "",
        f"Pass artifacts: {scope_links}.",
        "",
        "### Pass index",
        "",
        "| pass | file | findings |",
        "|---|---|---|",
    ]
    internal += pass_index_rows or ["| - | - | 0 |"]
    internal += ["", "### NA_JUSTIFIED", ""]
    if naj_rows:
        internal += ["See [na-justified.md](na-justified.md).", "", "| cell_id | pass | file |", "|---|---|---|"] + naj_rows
    else:
        internal += ["- none"]
    internal += ["", "## Findings", ""] + (findings or ["- none"]) + [""]
    ev = adir / "evidence"
    stems: list[str] = []
    if ev.is_dir():
        for c in sorted(ev.glob("*.commands.txt")):
            stems.append(c.name[:-len(".commands.txt")])
        for c in sorted(ev.glob("*.ref.txt")):
            stems.append(c.name[:-len(".ref.txt")])
    repro = [f"# Reproduce: {topic}", "", "Evidence sets:", ""]
    repro += [f"- {s}" for s in stems] or ["- none"]
    repro += ["", "Probe command: python3 scripts/run_probe.py --driver <file.cpp> --evidence-dir <dir>",
              "Oracle command: python3 scripts/ref_oracle.py --spec <file.json> --evidence-dir <dir>", ""]
    naj_text = ["# NA_JUSTIFIED cells: " + topic, "", "| cell_id | pass | file |", "|---|---|---|"] + naj_rows
    return {"internal.md": "\n".join(internal).rstrip("\n") + "\n",
            "reproduce.md": "\n".join(repro).rstrip("\n") + "\n",
            "na-justified.md": "\n".join(naj_text).rstrip("\n") + "\n"}


def run_merge(root: Path, topic: str, adir: Path) -> int:
    files = merge_outputs(root, topic, adir)
    for n, text in files.items():
        (adir / n).write_text(text, encoding="utf-8")
    print(f"merge written: internal.md, reproduce.md, na-justified.md in {adir}")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description="Deterministic staging for the staged internal audit.")
    mode = ap.add_mutually_exclusive_group(required=True)
    mode.add_argument("--tables", action="store_true", help="Write the 13-class tables, batches, lists and manifests")
    mode.add_argument("--summary", action="store_true", help="Write wave1-summary.md from the wave 1 outputs")
    mode.add_argument("--sweep", metavar="FILE", help="Write passes/copy-sweep/sweep.tsv for the patterns in FILE")
    mode.add_argument("--merge", action="store_true", help="Write internal.md, reproduce.md and na-justified.md")
    ap.add_argument("--unit", required=True, help="Audit unit id from audits/units.json")
    ap.add_argument("--root", metavar="DIR", help="Repository root (default: parent of scripts/)")
    ap.add_argument("--out", metavar="DIR", help="--tables output folder (default /tmp/nscad-audit/<unit>/tables)")
    ap.add_argument("--audit-dir", metavar="DIR", help="Audit folder (default /tmp/nscad-audit/<unit>)")
    a = ap.parse_args()
    root = Path(a.root).resolve() if a.root else Path(__file__).resolve().parent.parent
    out_dir = Path(a.out).resolve() if a.out else Path("/tmp/nscad-audit") / a.unit / "tables"
    adir = audit_dir_of(a.unit, a.audit_dir)
    try:
        if a.tables:
            return run_tables(root, a.unit, out_dir)
        if a.summary:
            return run_summary(root, a.unit, adir)
        if a.sweep:
            return run_sweep(root, a.unit, adir, Path(a.sweep).resolve())
        if a.merge:
            return run_merge(root, a.unit, adir)
    except Refused as exc:
        print(f"REFUSED: {exc}", file=sys.stderr)
        return 1
    except (InputError, OSError, ValueError, KeyError, re.error) as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 2
    return 2


if __name__ == "__main__":
    sys.exit(main())
