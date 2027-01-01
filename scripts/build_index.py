#!/usr/bin/env python3
"""
Deterministic Clang AST + Numerical Codebase Indexer for NSCAD LLM Wiki.

Reads `nscad/` strictly read-only, runs an isolated CMake configure in
`/tmp/nscad-index-build` with all source-expanding options fixed, extracts a
normalized Clang JSON AST across all compiled TUs (`src/`, `tests/`, `tools/`),
and generates:
  - wiki/_generated/codebase_index.json
  - wiki/index/codebase-inventory.md
  - wiki/index/symbol-index.md
  - wiki/index/dependency-graph.md
  - wiki/index/call-graph.md
  - wiki/index/tolerance-map.md
  - wiki/index/math-callsites.md
  - wiki/index/test-coverage-map.md
  - wiki/sources/mod-<module>.md
"""

from __future__ import annotations

import argparse
import concurrent.futures
import hashlib
import json
import os
import re
import shlex
import subprocess
import sys
from collections import defaultdict, deque
from pathlib import Path
from typing import Any


ROOT_DIR = Path(__file__).resolve().parent.parent
NSCAD_DIR = (ROOT_DIR / "nscad").resolve()
BUILD_DIR = Path("/tmp/nscad-index-build")
WIKI_DIR = ROOT_DIR / "wiki"
GENERATED_DIR = WIKI_DIR / "_generated"
INDEX_DIR = WIKI_DIR / "index"
SOURCES_DIR = WIKI_DIR / "sources"
ENTITIES_DIR = WIKI_DIR / "entities"
CONCEPTS_DIR = WIKI_DIR / "concepts"

AUTO_START = "<!-- AUTO-GENERATED:START -->"
AUTO_END = "<!-- AUTO-GENERATED:END -->"
AUTO_ENTITIES_START = "<!-- AUTO-ENTITIES:START -->"
AUTO_ENTITIES_END = "<!-- AUTO-ENTITIES:END -->"

HEADER_TO_MODULE: dict[str, str] = {
    "include/kernel.h": "policy",
    "include/nscad/policy.hpp": "policy",
    "include/nscad/precision.hpp": "policy",
    "include/nscad/checked_cast.hpp": "policy",
    "include/nscad/limits.hpp": "policy",
    "include/nscad/math.hpp": "math",
    "include/nscad/geometry.hpp": "geometry",
    "include/nscad/transform2d.hpp": "geometry",
    "include/nscad/region.hpp": "polygon",
    "include/nscad/polygon_offset.hpp": "polygon",
    "include/nscad/offset_rings.hpp": "polygon",
    "include/nscad/polygon_slice.hpp": "polygon",
    "include/nscad/simplify.hpp": "polygon",
    "include/nscad/polygon_boolean.hpp": "boolean",
    "include/nscad/grip.hpp": "edit",
    "include/nscad/constraint.hpp": "constraint",
    "include/nscad/hatch.hpp": "hatch",
    "include/nscad/snap_engine.hpp": "snap",
    "include/nscad/selection.hpp": "selection",
    "include/nscad/spatial_index.hpp": "selection",
    "include/nscad/dimensions.hpp": "dimension",
    "include/nscad/attribute.hpp": "block",
    "include/nscad/leader.hpp": "text",
    "include/nscad/mtext.hpp": "text",
    "include/nscad/database.hpp": "database",
    "include/nscad/entities.hpp": "database",
    "include/nscad/semantic.hpp": "database",
    "include/nscad/styles.hpp": "tables",
    "include/nscad/transaction.hpp": "undo",
    "include/nscad/undo_stack.hpp": "undo",
    "include/nscad/persistence.hpp": "format",
}

MODULE_DESCRIPTIONS: dict[str, tuple[str, str]] = {
    "policy": ("Policy & Kernel Umbrella", "Central numeric tolerances (`precision.hpp`), checked conversions (`checked_cast.hpp`), resource caps (`limits.hpp`), `policy.hpp` umbrella and `kernel.h`."),
    "math": ("Deterministic Math (fdlibm)", "Platform-independent, `<= 1 ULP` deterministic trigonometry and `hypot` engine."),
    "geometry": ("Geometry Primitives & Transform2D", "`Point2D`, `Bounds2D`, analytic geometry helpers, `KernelError` and `Transform2D`."),
    "polygon": ("Polygon2D, Region, Offset & Simplify", "`Polygon2D` measurement/validation, single/multi-ring offset, slicing, `Region` and `Simplify`."),
    "boolean": ("Polygon Boolean (2D CSG)", "On a planar arrangement of `Union`, `Intersection`, `Difference` and `Xor`."),
    "edit": ("CAD Editing (Trim, Offset, Fillet, Grip)", "`Line`/`Polyline`/`Arc`/`Circle` on Trim, Extend, Offset, Fillet, Chamfer and Grip."),
    "constraint": ("Closed-Form Geometric Constraint Solver", "Closed-form 2D geometric constraint solver."),
    "hatch": ("Hatch Boundary & Pattern Engine", "Hatch boundary loops and scanline fill generation."),
    "snap": ("Object Snap Engine", "Object snap (`SnapEngine`), orthogonal/polar/grid and intersection pair limit."),
    "selection": ("SelectionSet & SpatialIndex (R-Tree)", "Selection sets, batch transformations and Guttman quadratic R-Tree index."),
    "dimension": ("Dimensioning Engine", "Aligned, radius, diameter, angular and ordinate dimension geometry."),
    "block": ("Blocks, Insert & Attributes", "Block definitions, hierarchical resolution (`BlockResolve`), transformation and attributes."),
    "text": ("Leader & MText Layout", "Arrow/line/note (`Leader`) and multi-line text wrapping (`MText`)."),
    "database": ("CadDatabase, Entities & Layers", "Main database CRUD, layer rules, draw order, validation and semantic fields."),
    "tables": ("Style Tables", "Linetype, text style and dimension style symbol tables."),
    "undo": ("Transactions & Undo/Redo Stack", "Inverse-delta transaction journal and bounded undo stack (`UndoStack`)."),
    "format": ("Native .nscad JSON Persistence", "Streaming `.nscad` JSON save/load and schema validation."),
    "internal": ("Internal Kernel Helpers & Exact Predicates", "Shewchuk `exact_orient`/`exact_crossing`, scaled tolerances, `angle_reduce` and internal helpers."),
}

MODULE_CONCEPT_LINKS: dict[str, list[str]] = {
    "policy": ["architecture-overview", "tolerance-policy"],
    "math": ["deterministic-math", "tolerance-policy"],
    "geometry": ["architecture-overview", "tolerance-policy", "deterministic-math"],
    "polygon": ["polygon-offset-and-rings", "polygon-boolean-csg", "exact-predicates", "tolerance-policy"],
    "boolean": ["polygon-boolean-csg", "exact-predicates", "tolerance-policy"],
    "edit": ["cad-editing-and-spatial", "tolerance-policy", "deterministic-math"],
    "constraint": ["constraint-solver", "tolerance-policy"],
    "hatch": ["cad-editing-and-spatial", "polygon-boolean-csg", "tolerance-policy"],
    "snap": ["cad-editing-and-spatial", "tolerance-policy"],
    "selection": ["cad-editing-and-spatial", "architecture-overview"],
    "dimension": ["deterministic-math", "tolerance-policy"],
    "block": ["architecture-overview", "deterministic-math"],
    "text": ["architecture-overview", "tolerance-policy"],
    "database": ["architecture-overview", "tolerance-policy", "cad-editing-and-spatial"],
    "tables": ["architecture-overview"],
    "undo": ["cad-editing-and-spatial", "architecture-overview"],
    "format": ["architecture-overview", "tolerance-policy"],
    "internal": ["exact-predicates", "tolerance-policy", "deterministic-math"],
}

DETERMINISTIC_MATH_FUNCS = (
    "sin", "cos", "sincos",
    "sin_deg", "cos_deg", "sincos_deg",
    "tan", "atan", "atan2", "asin", "acos", "hypot",
)
STD_TRIG_ALERT_FUNCS = ("sin", "cos", "tan", "atan", "atan2", "asin", "acos", "hypot")
STD_OTHER_MATH_FUNCS = ("sqrt", "fma", "fmod", "pow", "abs", "fabs", "floor", "ceil", "round")
EXACT_PREDICATE_SYMBOLS = (
    "orient_sign", "two_sum", "two_prod", "grow",
    "exact_range_ok", "proper_crossing", "exact_crossing",
    "exact_proper_crossing", "segments_meet", "on_closed_segment",
    "reduce_large_angle",
)
TOLERANCE_HELPERS = (
    "param_inside", "param_before_start", "param_after_end",
    "param_on_segment", "same_param", "arc_angle_tol", "length_reaches",
    "clearance_slack", "is_degenerate_length_sq", "segment_parallel_tol",
    "angle_on_arc",
)

POLICY_CONSTANT_SOURCES: tuple[tuple[str, str, set[str] | None], ...] = (
    ("include/nscad/precision.hpp", "policy", None),
    ("include/nscad/checked_cast.hpp", "policy", None),
    ("include/nscad/limits.hpp", "policy", None),
    ("include/nscad/policy.hpp", "policy", None),
    ("include/nscad/mtext.hpp", "MText", {"TEXT_WIDTH_FACTOR"}),
    ("include/nscad/spatial_index.hpp", "SpatialIndex", {"AREA_EPS"}),
    ("include/nscad/dimensions.hpp", "nscad::kernel", {"MAX_DIM_PRECISION", "DIM_CHAIN_MERGE_DIST", "INV_SQRT_2"}),
    ("src/internal/tolerance.hpp", "detail", None),
    ("src/internal/arc_angle.hpp", "detail", None),
)

POLICY_THRESHOLD_EXEMPT_FILES: frozenset[str] = frozenset({
    "include/nscad/policy.hpp",
    "include/nscad/precision.hpp",
    "include/nscad/checked_cast.hpp",
    "include/nscad/limits.hpp",
    "src/internal/tolerance.hpp",
    "src/internal/arc_angle.hpp",
})

HELPER_DEF_FILES: frozenset[str] = frozenset({
    "src/internal/tolerance.hpp",
    "src/internal/arc_angle.hpp",
})


def get_nscad_git_info() -> tuple[str, str, str]:
    commit = subprocess.check_output(
        ["git", "-C", str(ROOT_DIR), "log", "-1", "--format=%h", "--", "nscad"],
        text=True,
    ).strip()
    date_iso = subprocess.check_output(
        ["git", "-C", str(ROOT_DIR), "log", "-1", "--format=%cs", "--", "nscad"],
        text=True,
    ).strip()
    clang_ver = subprocess.check_output(["clang++", "--version"], text=True).splitlines()[0].strip()
    return commit, date_iso, clang_ver


def run_cmake_configure() -> list[dict[str, Any]]:
    cmd = [
        "cmake",
        "-G", "Ninja",
        "-S", str(NSCAD_DIR),
        "-B", str(BUILD_DIR),
        "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON",
        "-DNSCAD_BUILD_TESTS=ON",
        "-DNSCAD_BUILD_BENCH=ON",
        "-DNSCAD_BUILD_FUZZ=ON",
        "-DNSCAD_BUILD_UB_CHARACTERIZATION=ON",
        "-DNSCAD_BUILD_CONSUMER_PROBE=ON",
        "-DNSCAD_BUILD_LIBFUZZER=OFF",
    ]
    proc = subprocess.run(cmd, capture_output=True, text=True)
    combined = (proc.stdout or "") + "\n" + (proc.stderr or "")
    if "Manually-specified variables were not used" in combined:
        raise RuntimeError(f"CMake reported unused -D options:\n{combined}")
    if proc.returncode != 0:
        raise RuntimeError(f"CMake configure failed ({proc.returncode}):\n{combined}")
    cc_path = BUILD_DIR / "compile_commands.json"
    if not cc_path.exists():
        raise RuntimeError(f"Missing compile_commands.json at {cc_path}")
    return json.loads(cc_path.read_text(encoding="utf-8"))


def detect_disabled_by_option_files() -> dict[str, str]:
    """Scan nscad/CMakeLists.txt for .cpp files inside `if(NSCAD_BUILD_LIBFUZZER)`."""
    disabled: dict[str, str] = {}
    cmake_file = NSCAD_DIR / "CMakeLists.txt"
    if not cmake_file.exists():
        return disabled
    lines = cmake_file.read_text(encoding="utf-8", errors="replace").splitlines()
    in_libfuzzer = False
    depth = 0
    block_lines: list[str] = []
    for ln in lines:
        s = ln.strip()
        if not in_libfuzzer:
            if re.match(r'^if\s*\(\s*NSCAD_BUILD_LIBFUZZER\s*\)', s):
                in_libfuzzer = True
                depth = 1
            continue
        if re.match(r'^if\s*\(', s):
            depth += 1
        elif re.match(r'^endif\s*\(', s):
            depth -= 1
            if depth == 0:
                break
        block_lines.append(ln)
    block = "\n".join(block_lines)
    for cpp_m in re.finditer(r'([A-Za-z0-9_./-]+\.cpp)\b', block):
        rel = cpp_m.group(1)
        if (NSCAD_DIR / rel).exists():
            disabled[rel] = "NSCAD_BUILD_LIBFUZZER=OFF"
    return disabled


def classify_file(rel_path: str) -> tuple[str, str]:
    if rel_path in HEADER_TO_MODULE:
        return "include", HEADER_TO_MODULE[rel_path]
    if rel_path.startswith("include/"):
        return "include", "policy"
    if rel_path.startswith("src/"):
        parts = rel_path.split("/")
        return "src", (parts[1] if len(parts) >= 2 else "internal")
    if rel_path.startswith("tests/"):
        return "tests", "tests"
    if rel_path.startswith("tools/"):
        return "tools", "tools"
    if rel_path.startswith("cmake/"):
        return "cmake", "build"
    return "root", "build"


def transform_compile_command(raw_cmd: str, src_file: str) -> list[str]:
    tokens = shlex.split(raw_cmd)
    out: list[str] = ["clang++"]
    i = 1  # skip original compiler binary
    skip_next = False
    while i < len(tokens):
        tok = tokens[i]
        if skip_next:
            skip_next = False
            i += 1
            continue
        if tok in ("-o", "-MF", "-MT", "-MQ"):
            skip_next = True
            i += 1
            continue
        if tok in ("-c", "-MD", "-MMD", "-Werror"):
            i += 1
            continue
        if tok == src_file:
            i += 1
            continue
        out.append(tok)
        i += 1
    out.extend(["-w", "-Xclang", "-ast-dump=json", "-fsyntax-only", src_file])
    return out


def stream_nscad_ast_items(cmd: list[str], nscad_str: str) -> list[dict[str, Any]]:
    """Stream clang++ -ast-dump=json in bounded 8 MB chunks, retaining only nscad/ blocks."""
    proc = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
    assert proc.stdout is not None
    nscad_bytes = nscad_str.encode("utf-8")
    # Also match /private/var or /tmp/nscad-index-build/include/nscad/version.hpp
    inner_marker = b'  "inner": [\n'
    sep = b"\n    },\n"
    end_marker = b"\n    }\n  ]\n"

    buf = b""
    in_inner = False
    cur_file = b""
    items: list[dict[str, Any]] = []

    while True:
        chunk = proc.stdout.read(8 * 1024 * 1024)
        if not chunk:
            break
        buf += chunk
        if not in_inner:
            idx = buf.find(inner_marker)
            if idx == -1:
                buf = buf[-64:]
                continue
            buf = buf[idx + len(inner_marker):]
            in_inner = True

        pos = 0
        while True:
            nxt = buf.find(sep, pos)
            is_last = False
            if nxt == -1:
                nxt = buf.find(end_marker, pos)
                if nxt == -1:
                    break
                is_last = True
            block = buf[pos:nxt + 6]
            pos = nxt + len(sep)
            head = block[:600]
            fpos = head.find(b'"file": "')
            if fpos != -1:
                fend = head.find(b'"', fpos + 9)
                if fend != -1:
                    cur_file = head[fpos + 9:fend]
            if nscad_bytes in cur_file or nscad_bytes in block:
                items.append((cur_file.decode("utf-8", "replace"), json.loads(block)))
            if is_last:
                pos = len(buf)
                break
        buf = buf[pos:]

    rc = proc.wait()
    if rc != 0:
        raise RuntimeError(f"clang++ AST dump failed ({rc}) for {cmd[-1]}")
    return items


def to_nscad_rel(raw_path: str, nscad_real: Path) -> str | None:
    if not raw_path:
        return None
    if raw_path.startswith(str(NSCAD_DIR) + "/"):
        return raw_path[len(str(NSCAD_DIR)) + 1:]
    try:
        p = Path(raw_path).resolve()
        return p.relative_to(nscad_real).as_posix()
    except Exception:
        return None


def normalize_repo_paths(text: str) -> str:
    """Strip runtime repo-root and build-dir absolute prefixes (e.g. inside Clang lambda types)."""
    if not text:
        return text
    prefixes = [
        (str(NSCAD_DIR) + "/", "nscad/"),
        (str(NSCAD_DIR.resolve()) + "/", "nscad/"),
        (str(ROOT_DIR) + "/", ""),
        (str(ROOT_DIR.resolve()) + "/", ""),
        (str(BUILD_DIR) + "/", "<build>/"),
        (str(BUILD_DIR.resolve()) + "/", "<build>/"),
    ]
    seen_p: set[str] = set()
    for pfx, repl in prefixes:
        if pfx in seen_p:
            continue
        seen_p.add(pfx)
        text = text.replace(pfx, repl)
    return text


def merge_function_record(prev: dict[str, Any] | None, cur: dict[str, Any]) -> dict[str, Any]:
    """Merge two records of one function (declaration and definition, any order).

    The definition wins for file, line, signature and body. For CXXMethodDecl the
    merged record keeps is_static_method = prev OR cur (a class static member
    function carries storageClass "static" on its in-class declaration, often not
    on its out-of-line definition) and keeps a non-empty owner_type.
    """
    if prev is None:
        return cur
    if cur.get("is_definition") and not prev.get("is_definition"):
        keep, other = dict(cur), prev
    else:
        keep, other = dict(prev), cur
    if prev.get("kind") == "CXXMethodDecl" or cur.get("kind") == "CXXMethodDecl":
        keep["kind"] = "CXXMethodDecl"
        keep["is_static_method"] = bool(prev.get("is_static_method")) or bool(cur.get("is_static_method"))
        keep["owner_type"] = keep.get("owner_type") or other.get("owner_type") or ""
    return keep


def extract_tu_ast(task: tuple[str, str, str]) -> dict[str, Any]:
    rel_src, raw_cmd, abs_file = task
    nscad_real = NSCAD_DIR.resolve()
    nscad_str = str(NSCAD_DIR)
    cmd = transform_compile_command(raw_cmd, abs_file)
    items = stream_nscad_ast_items(cmd, nscad_str)

    # Pass 1: collect declarations inside nscad/ and build ephemeral id -> symbol key map
    id_to_sym: dict[str, dict[str, Any]] = {}
    id_to_type: dict[str, str] = {}
    functions: dict[str, dict[str, Any]] = {}
    types_found: dict[str, dict[str, Any]] = {}
    record_ids: dict[str, str] = {}
    # Keep references to definition AST nodes for pass 2
    func_defs: list[tuple[str, dict[str, Any]]] = []

    def resolve_loc(node: dict[str, Any], cur_file: str) -> tuple[str, int | None]:
        loc = node.get("loc")
        if not isinstance(loc, dict):
            return cur_file, None
        new_file = cur_file
        if "file" in loc:
            new_file = loc["file"]
        elif isinstance(loc.get("expansionLoc"), dict) and "file" in loc["expansionLoc"]:
            new_file = loc["expansionLoc"]["file"]
        elif isinstance(loc.get("spellingLoc"), dict) and "file" in loc["spellingLoc"]:
            new_file = loc["spellingLoc"]["file"]
        line = loc.get("line")
        if line is None and isinstance(loc.get("expansionLoc"), dict):
            line = loc["expansionLoc"].get("line")
        if line is None and isinstance(loc.get("spellingLoc"), dict):
            line = loc["spellingLoc"].get("line")
        return new_file, line

    def pass1(node: dict[str, Any], cur_file: str, scope: list[str], in_anon: bool) -> None:
        cur_file, line = resolve_loc(node, cur_file)
        kind = node.get("kind", "")
        name = node.get("name", "")
        rel = to_nscad_rel(cur_file, nscad_real)

        next_scope = scope
        next_anon = in_anon
        if kind == "NamespaceDecl":
            if name:
                next_scope = scope + [name]
            else:
                next_scope = scope + ["(anon)"]
                next_anon = True
        elif kind in ("CXXRecordDecl", "EnumDecl") and name:
            # Skip injected-class-name inside class definition
            if not node.get("isImplicit", False):
                next_scope = scope + [name]

        if rel is not None:
            if kind in ("CXXRecordDecl", "ClassTemplateSpecializationDecl") and name and "id" in node:
                record_ids[node["id"]] = "::".join(scope + [name])
            if kind in ("CXXRecordDecl", "EnumDecl", "TypeAliasDecl", "TypedefDecl") and name and not node.get("isImplicit", False):
                is_enum_def = kind == "EnumDecl" and any(ch.get("kind") == "EnumConstantDecl" for ch in node.get("inner", []))
                is_def = bool(node.get("completeDefinition", False)) or is_enum_def or kind in ("TypeAliasDecl", "TypedefDecl")
                if is_def and line is not None:
                    qname = "::".join(scope + [name])
                    _, mod = classify_file(rel)
                    tkey = f"{qname}@{rel}"
                    if kind == "EnumDecl":
                        tag_used = "enum"
                    elif kind == "CXXRecordDecl":
                        tag_used = node.get("tagUsed", "struct")
                    else:
                        tag_used = "using"
                    types_found[tkey] = {
                        "qualified_name": qname,
                        "name": name,
                        "kind": tag_used,
                        "file": rel,
                        "line": line,
                        "module": mod,
                    }
                    if kind == "CXXRecordDecl":
                        fields: list[dict[str, str]] = []
                        for ch in node.get("inner", []):
                            if ch.get("kind") != "FieldDecl" or ch.get("isImplicit", False):
                                continue
                            f_name = ch.get("name", "")
                            if not f_name:
                                continue
                            fields.append({
                                "name": f_name,
                                "type": normalize_repo_paths((ch.get("type") or {}).get("qualType", "")),
                            })
                        types_found[tkey]["fields"] = fields
                    elif kind in ("TypeAliasDecl", "TypedefDecl"):
                        types_found[tkey]["underlying"] = normalize_repo_paths(
                            (node.get("type") or {}).get("qualType", ""))
                    id_to_type[node["id"]] = qname

            elif kind in ("FunctionDecl", "CXXMethodDecl", "CXXConstructorDecl", "CXXDestructorDecl", "CXXConversionDecl"):
                if name and line is not None and not node.get("isImplicit", False):
                    qname = normalize_repo_paths("::".join(scope + [name]))
                    qual_type = normalize_repo_paths((node.get("type") or {}).get("qualType", ""))
                    mangled = normalize_repo_paths(node.get("mangledName") or "")
                    # Only file-local static free functions are file-scoped; a class static
                    # member function (CXXMethodDecl) merges declaration and definition on mangled.
                    is_file_static = (kind == "FunctionDecl") and (node.get("storageClass") == "static")
                    if in_anon or is_file_static or not mangled:
                        canon_key = f"{rel}::{mangled or qname}|{qual_type}"
                    else:
                        canon_key = mangled
                    layer, mod = classify_file(rel)
                    has_body = any(ch.get("kind") == "CompoundStmt" for ch in node.get("inner", []))
                    # Only record definitions or header declarations in include/ or src/
                    sym_info = {
                        "key": canon_key,
                        "qualified_name": qname,
                        "name": name,
                        "signature": qual_type,
                        "file": rel,
                        "line": line,
                        "is_definition": has_body,
                        "layer": layer,
                        "module": mod,
                        "params": param_list(node),
                        "kind": kind,
                    }
                    if kind == "CXXMethodDecl":
                        # In-class declaration: the enclosing scope ends with the owner class.
                        # Out-of-line definition: the owner comes from parentDeclContextId.
                        owner = record_ids.get(str(node.get("parentDeclContextId", "")), "")
                        if not owner and scope:
                            owner = "::".join(scope)
                        sym_info["is_static_method"] = node.get("storageClass") == "static"
                        sym_info["owner_type"] = owner
                    id_to_sym[node["id"]] = sym_info
                    functions[canon_key] = merge_function_record(functions.get(canon_key), sym_info)
                    if has_body:
                        func_defs.append((canon_key, node))
                    return  # do not treat local types inside func body as top-level

        for ch in node.get("inner", []):
            pass1(ch, cur_file, next_scope, next_anon)

    for inherited_file, it in items:
        pass1(it, inherited_file, [], False)

    # Pass 2: walk function bodies to extract direct calls, indirect calls, and type references
    call_edges: dict[str, set[str]] = defaultdict(set)
    indirect_funcs: set[str] = set()
    type_refs_by_tu_module: set[str] = set()

    def scan_body(node: dict[str, Any], caller_key: str, collect_type_refs: bool) -> None:
        kind = node.get("kind", "")
        if kind in ("CallExpr", "CXXMemberCallExpr", "CXXOperatorCallExpr"):
            target_id: str | None = None
            ref_kind: str = ""
            # Only inspect inner[0] (the callee expression), NEVER inner[1:] (arguments!)
            inner_list = node.get("inner", [])
            stack = list(inner_list[:1])
            while stack:
                sub = stack.pop(0)
                sk = sub.get("kind", "")
                if "referencedDecl" in sub:
                    rd = sub["referencedDecl"]
                    target_id = rd.get("id")
                    ref_kind = rd.get("kind", "")
                    break
                if "referencedMemberDecl" in sub:
                    target_id = sub["referencedMemberDecl"]
                    ref_kind = "CXXMethodDecl"
                    break
                if sk in ("ImplicitCastExpr", "ParenExpr", "UnaryOperator", "ExprWithCleanups", "MaterializeTemporaryExpr", "CXXBindTemporaryExpr"):
                    stack.extend(sub.get("inner", [])[:1])
            if target_id and target_id in id_to_sym:
                callee = id_to_sym[target_id]["key"]
                if callee != caller_key:
                    call_edges[caller_key].add(callee)
            elif ref_kind in ("VarDecl", "ParmVarDecl", "FieldDecl"):
                indirect_funcs.add(caller_key)

        elif kind in ("UnresolvedLookupExpr", "CXXDependentScopeMemberExpr"):
            indirect_funcs.add(caller_key)

        # Record nscad type usage from QualType strings ONLY for definitions inside rel_src
        if collect_type_refs:
            tinfo = node.get("type")
            if isinstance(tinfo, dict):
                qt = tinfo.get("desugaredQualType") or tinfo.get("qualType") or ""
                for m in re.finditer(r'nscad::kernel::([A-Za-z_][A-Za-z0-9_]*)', qt):
                    type_refs_by_tu_module.add(f"nscad::kernel::{m.group(1)}")

        for ch in node.get("inner", []):
            scan_body(ch, caller_key, collect_type_refs)

    for caller_key, fnode in func_defs:
        in_own_tu = functions.get(caller_key, {}).get("file") == rel_src
        if in_own_tu:
            sig = functions[caller_key].get("signature", "")
            for m in re.finditer(r'nscad::kernel::([A-Za-z_][A-Za-z0-9_]*)', sig):
                type_refs_by_tu_module.add(f"nscad::kernel::{m.group(1)}")
        for ch in fnode.get("inner", []):
            if ch.get("kind") == "CompoundStmt":
                scan_body(ch, caller_key, in_own_tu)

    # Discard raw AST items immediately
    items.clear()

    _, tu_mod = classify_file(rel_src)
    return {
        "rel_src": rel_src,
        "tu_module": tu_mod,
        "functions": functions,
        "types": types_found,
        "call_edges": {k: sorted(v) for k, v in call_edges.items()},
        "indirect_funcs": sorted(indirect_funcs),
        "type_refs": sorted(type_refs_by_tu_module),
    }


def param_list(node: dict[str, Any]) -> list[dict[str, str]]:
    """Parameters of a function AST node, in order: [{"name": ..., "type": ...}].

    Only direct ParmVarDecl children count. An unnamed parameter gets "name": "".
    The type is the declared qualType, or the desugared type when qualType is absent.
    """
    params: list[dict[str, str]] = []
    for ch in node.get("inner", []) or []:
        if not isinstance(ch, dict) or ch.get("kind") != "ParmVarDecl":
            continue
        tinfo = ch.get("type") or {}
        ptype = tinfo.get("qualType") or tinfo.get("desugaredQualType") or ""
        params.append({"name": ch.get("name") or "", "type": normalize_repo_paths(ptype)})
    return params


def strip_cpp_comments_and_strings(source: str) -> str:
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
                out.append(" ")
                i += 1
                state = "string"
            elif ch == "'":
                prev = source[i - 1] if i > 0 else ""
                if prev.isdigit() and nxt.isdigit():
                    out.append(ch)
                    i += 1
                else:
                    out.append(" ")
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
            elif ch == "\n":
                out.append("\n")
                i += 1
            else:
                out.append(" ")
                i += 1
        elif state == "string":
            if ch == "\\" and i + 1 < n:
                out.append("\n" if nxt == "\n" else "  ")
                i += 2
            elif ch == '"':
                out.append(" ")
                i += 1
                state = "code"
            elif ch == "\n":
                out.append("\n")
                i += 1
                state = "code"
            else:
                out.append(" ")
                i += 1
        elif state == "char":
            if ch == "\\" and i + 1 < n:
                out.append("  ")
                i += 2
            elif ch == "'":
                out.append(" ")
                i += 1
                state = "code"
            elif ch == "\n":
                out.append("\n")
                i += 1
                state = "code"
            else:
                out.append(" ")
                i += 1
    return "".join(out)


def extract_includes(raw_text: str, rel_path: str, all_rel_set: set[str]) -> list[dict[str, Any]]:
    no_comments = []
    i = 0
    n = len(raw_text)
    while i < n:
        if raw_text[i:i + 2] == "//":
            while i < n and raw_text[i] != "\n":
                no_comments.append(" ")
                i += 1
        elif raw_text[i:i + 2] == "/*":
            no_comments.append("  ")
            i += 2
            while i < n and raw_text[i:i + 2] != "*/":
                no_comments.append("\n" if raw_text[i] == "\n" else " ")
                i += 1
            if i < n:
                no_comments.append("  ")
                i += 2
        else:
            no_comments.append(raw_text[i])
            i += 1
    cleaned = "".join(no_comments)

    includes: list[dict[str, Any]] = []
    for m in re.finditer(r'^\s*#\s*include\s*([<"])([^>"]+)[>"]', cleaned, re.MULTILINE):
        line_no = cleaned.count("\n", 0, m.start()) + 1
        is_sys = m.group(1) == "<"
        raw_inc = m.group(2).strip()
        resolved = raw_inc
        internal = False
        if is_sys:
            if f"include/{raw_inc}" in all_rel_set:
                resolved, internal = f"include/{raw_inc}", True
        else:
            candidates = [f"include/nscad/{raw_inc}", f"include/{raw_inc}", f"src/{raw_inc}"]
            parent_dir = str(Path(rel_path).parent)
            if parent_dir != ".":
                candidates.insert(0, os.path.normpath(os.path.join(parent_dir, raw_inc)).replace("\\", "/"))
            for c in candidates:
                if c in all_rel_set:
                    resolved, internal = c, True
                    break
            if not internal and raw_inc == "nscad/version.hpp":
                resolved, internal = "include/nscad/version.hpp (generated)", True
        includes.append({"line": line_no, "raw": raw_inc, "resolved": resolved, "internal": internal})
    return includes


def extract_policy_constants(
    raw_text: str,
    stripped_text: str,
    rel_path: str,
    qualifier: str = "policy",
    only_names: set[str] | None = None,
) -> list[dict[str, Any]]:
    raw_lines = raw_text.splitlines()
    lines = stripped_text.splitlines()
    const_re = re.compile(
        r'^\s*(?:(?:inline|static)\s+)*constexpr\s+([^=;]+?)\s+([A-Za-z_][A-Za-z0-9_]*)\s*=\s*(.*)$'
    )
    out: list[dict[str, Any]] = []
    for idx, line in enumerate(lines):
        m = const_re.match(line)
        if not m:
            continue
        name = m.group(2)
        if only_names is not None and name not in only_names:
            continue
        val_part = m.group(3)
        k = idx
        while ";" not in val_part and k + 1 < len(lines):
            k += 1
            val_part += " " + lines[k]
        if ";" not in val_part:
            continue
        val_str = " ".join(val_part.split(";", 1)[0].split())
        docs: list[str] = []
        j = idx - 1
        while j >= 0 and raw_lines[j].strip().startswith("//"):
            txt = raw_lines[j].strip().lstrip("/").strip()
            if txt:
                docs.append(txt)
            j -= 1
        docs.reverse()
        doc_str = " ".join(docs)
        if len(doc_str) > 200:
            doc_str = doc_str[:197] + "..."
        out.append({
            "name": name,
            "qualified_name": f"{qualifier}::{name}",
            "type": " ".join(m.group(1).split()),
            "value": val_str,
            "line": idx + 1,
            "defined_in": rel_path,
            "doc": doc_str,
        })
    return out


def extract_numerical_and_math_details(
    raw_text: str,
    stripped_text: str,
    rel_path: str,
    policy_names: list[str],
) -> dict[str, Any]:
    raw_lines = raw_text.splitlines()
    slines = stripped_text.splitlines()
    _, mod = classify_file(rel_path)

    # 1. Policy constants usage
    tol_refs: list[dict[str, Any]] = []
    if policy_names:
        pol_re = re.compile(
            r'\b(policy::|MText::|SpatialIndex::|nscad::kernel::)?('
            + "|".join(re.escape(n) for n in policy_names)
            + r')\b'
        )
        for idx, sl in enumerate(slines):
            seen: set[str] = set()
            for m in pol_re.finditer(sl):
                name = m.group(2)
                if name in seen:
                    continue
                seen.add(name)
                qual = bool(m.group(1))
                tol_refs.append({
                    "constant": name,
                    "file": rel_path,
                    "module": mod,
                    "line": idx + 1,
                    "qualified": qual,
                    "snippet": raw_lines[idx].strip()[:140],
                })

    # 2. Scale-aware tolerance.hpp and arc_angle.hpp helpers
    helper_re = re.compile(r'\b(?:detail::)?(' + "|".join(TOLERANCE_HELPERS) + r')\s*\(')
    tol_helper_refs: list[dict[str, Any]] = []
    if rel_path not in HELPER_DEF_FILES:
        for idx, sl in enumerate(slines):
            for m in helper_re.finditer(sl):
                tol_helper_refs.append({
                    "helper": m.group(1),
                    "file": rel_path,
                    "module": mod,
                    "line": idx + 1,
                    "snippet": raw_lines[idx].strip()[:140],
                })

    # 3. Local numeric thresholds outside policy headers (kUnit, kSlack, epsilon(), local constexpr double eps)
    local_thresholds: list[dict[str, Any]] = []
    if rel_path not in POLICY_THRESHOLD_EXEMPT_FILES and not rel_path.startswith("src/math/"):
        thresh_re = re.compile(r'(?:kUnit|kSlack|ccwerrbound|exact_range_ok|numeric_limits<double>::epsilon|1e-(?:9|12|15|18|300)\b|1048576\.0)')
        for idx, sl in enumerate(slines):
            if thresh_re.search(sl):
                local_thresholds.append({
                    "file": rel_path,
                    "module": mod,
                    "line": idx + 1,
                    "snippet": raw_lines[idx].strip()[:140],
                })

    # 4. Math & Exact callsites + risks
    det_re = re.compile(r'\b(?:nscad::kernel::)?math::(' + "|".join(DETERMINISTIC_MATH_FUNCS) + r')\s*\(')
    std_trig_re = re.compile(r'\bstd::(' + "|".join(STD_TRIG_ALERT_FUNCS) + r')\s*\(')
    std_other_re = re.compile(r'\bstd::(' + "|".join(STD_OTHER_MATH_FUNCS) + r')\s*\(')
    exact_re = re.compile(r'\b(?:detail::exact::|exact::|detail::)?(' + "|".join(EXACT_PREDICATE_SYMBOLS) + r')\s*\(')
    raw_cast_re = re.compile(r'\bstatic_cast<\s*(?:int|int64_t|std::int64_t|uint64_t|std::uint64_t|size_t|std::size_t)\s*>\s*\(')

    det_calls: list[dict[str, Any]] = []
    unreduced_trig: list[dict[str, Any]] = []
    domain_acos_asin: list[dict[str, Any]] = []
    std_trig: list[dict[str, Any]] = []
    std_other: list[dict[str, Any]] = []
    exact_calls: list[dict[str, Any]] = []
    raw_casts: list[dict[str, Any]] = []

    is_math_impl = rel_path.startswith("src/math/")
    for idx, sl in enumerate(slines):
        ln = idx + 1
        snip = raw_lines[idx].strip()[:140]
        for m in det_re.finditer(sl):
            fn = m.group(1)
            entry = {"func": f"math::{fn}", "file": rel_path, "module": mod, "line": ln, "snippet": snip}
            det_calls.append(entry)
            if fn in ("sin", "cos", "sincos", "tan") and "reduce_large_angle" not in sl and not is_math_impl:
                unreduced_trig.append(entry)
            if fn in ("acos", "asin") and not is_math_impl:
                domain_acos_asin.append(entry)
        for m in std_trig_re.finditer(sl):
            std_trig.append({
                "func": f"std::{m.group(1)}",
                "file": rel_path,
                "module": mod,
                "line": ln,
                "outside_math_module": not is_math_impl,
                "snippet": snip,
            })
        for m in std_other_re.finditer(sl):
            std_other.append({"func": f"std::{m.group(1)}", "file": rel_path, "module": mod, "line": ln, "snippet": snip})
        for m in exact_re.finditer(sl):
            sym = m.group(1)
            if re.search(r'\b(?:inline|int|void|bool|double|std::size_t)\s+' + re.escape(sym) + r'\s*\(', sl):
                continue
            exact_calls.append({"func": sym, "file": rel_path, "module": mod, "line": ln, "snippet": snip})
        if rel_path not in ("include/nscad/policy.hpp", "include/nscad/checked_cast.hpp") and raw_cast_re.search(sl):
            raw_casts.append({"file": rel_path, "module": mod, "line": ln, "snippet": snip})

    return {
        "tol_refs": tol_refs,
        "tol_helper_refs": tol_helper_refs,
        "local_thresholds": local_thresholds,
        "det_calls": det_calls,
        "unreduced_trig": unreduced_trig,
        "domain_acos_asin": domain_acos_asin,
        "std_trig": std_trig,
        "std_other": std_other,
        "exact_calls": exact_calls,
        "raw_casts": raw_casts,
    }


def make_okf_frontmatter(
    ftype: str,
    title: str,
    description: str,
    resource: str,
    tags: list[str],
    date_iso: str,
    commit: str,
    authored_by: str = "build_index.py",
) -> str:
    return (
        "---\n"
        f"type: {ftype}\n"
        f"title: {json.dumps(title, ensure_ascii=False)}\n"
        f"description: {json.dumps(description, ensure_ascii=False)}\n"
        f"resource: {json.dumps(resource, ensure_ascii=False)}\n"
        f"tags: [{', '.join(tags)}]\n"
        f"authored_by: {json.dumps(authored_by, ensure_ascii=False)}\n"
        f"created: {json.dumps(date_iso)}\n"
        f"updated: {json.dumps(date_iso)}\n"
        f"source_commit: {json.dumps(commit)}\n"
        "human_approved: false\n"
        "---\n"
    )


def is_human_approved(path: Path) -> bool:
    if not path.exists():
        return False
    text = path.read_text(encoding="utf-8", errors="replace")
    if text.startswith("---"):
        parts = text.split("---", 2)
        if len(parts) >= 3 and re.search(r'^\s*human_approved:\s*true\s*$', parts[1], re.MULTILINE):
            return True
    return False


def entity_slug(name: str) -> str:
    return re.sub(r'([a-z])([A-Z])', r'\1-\2', name).lower()


def preserve_manual_tail(path: Path) -> str | None:
    if not path.exists():
        return None
    text = path.read_text(encoding="utf-8", errors="replace")
    if AUTO_END in text:
        tail = text.split(AUTO_END, 1)[1].strip()
        if tail:
            return tail
    return None


def build_all(max_workers: int = 2) -> dict[str, Any]:
    commit, source_date, clang_ver = get_nscad_git_info()
    cc_entries = run_cmake_configure()
    disabled_by_opt = detect_disabled_by_option_files()

    # Collect all tracked/present files under nscad/
    all_files: list[Path] = []
    for r, dirs, files in os.walk(NSCAD_DIR):
        dirs[:] = [d for d in sorted(dirs) if d not in (".git", "build", ".cache")]
        for f in sorted(files):
            if f != ".DS_Store":
                all_files.append(Path(r) / f)

    nscad_real = NSCAD_DIR.resolve()
    rel_paths = [p.resolve().relative_to(nscad_real).as_posix() for p in all_files]
    all_rel_set = set(rel_paths)

    # Deduplicate compile_commands deterministically by (rel_path, command)
    cc_tasks_map: dict[tuple[str, str], str] = {}
    compiled_cpp_set: set[str] = set()
    for ent in cc_entries:
        abs_file = str(Path(ent["file"]).resolve())
        rel = to_nscad_rel(abs_file, nscad_real)
        if rel is None:
            continue
        compiled_cpp_set.add(rel)
        cmd_str = ent["command"]
        cc_tasks_map[(rel, cmd_str)] = abs_file

    ast_tasks = [(rel, cmd_str, cc_tasks_map[(rel, cmd_str)]) for (rel, cmd_str) in sorted(cc_tasks_map.keys())]

    # Extract AST in parallel (bounded 8 MB streaming per worker; default max_workers=2)
    tu_results: list[dict[str, Any]] = []
    total_tus = len(ast_tasks)
    with concurrent.futures.ProcessPoolExecutor(max_workers=max_workers) as pool:
        for idx, res in enumerate(pool.map(extract_tu_ast, ast_tasks), start=1):
            tu_results.append(res)
            if idx % 50 == 0 or idx == total_tus:
                print(f"AST progress: {idx}/{total_tus}", flush=True)

    # Merge AST results deterministically
    merged_funcs: dict[str, dict[str, Any]] = {}
    merged_types: dict[str, dict[str, Any]] = {}
    all_call_edges: dict[str, set[str]] = defaultdict(set)
    all_indirect: set[str] = set()
    type_mod_refs: dict[str, set[str]] = defaultdict(set)

    for tu in tu_results:
        for k, f in tu["functions"].items():
            merged_funcs[k] = merge_function_record(merged_funcs.get(k), f)
        for k, t in tu["types"].items():
            prev_t = merged_types.get(k)
            if prev_t is None:
                merged_types[k] = t
            elif "fields" not in prev_t and "fields" in t:
                merged_types[k] = t
        for caller, callees in tu["call_edges"].items():
            all_call_edges[caller].update(callees)
        all_indirect.update(tu["indirect_funcs"])
        if tu["tu_module"] not in ("tests", "tools", "build", "policy"):
            for tref in tu["type_refs"]:
                type_mod_refs[tref].add(tu["tu_module"])

    # Separate core call graph (include/ + src/) vs test/tool callers
    core_keys = {k for k, v in merged_funcs.items() if v["layer"] in ("include", "src")}
    test_tool_keys = {k for k, v in merged_funcs.items() if v["layer"] in ("tests", "tools")}

    core_callees: dict[str, list[str]] = {}
    core_callers: dict[str, set[str]] = defaultdict(set)
    for caller in sorted(core_keys):
        callees = sorted(c for c in all_call_edges.get(caller, set()) if c in core_keys)
        if callees:
            core_callees[caller] = callees
        for c in callees:
            core_callers[c].add(caller)

    # Transitive blast radius (BFS upstream over core_callers)
    blast_radius: dict[str, list[str]] = {}
    for k in sorted(core_keys):
        seen: set[str] = set()
        q: deque[str] = deque(core_callers.get(k, set()))
        while q:
            cur = q.popleft()
            if cur in seen or cur == k:
                continue
            seen.add(cur)
            for nxt in core_callers.get(cur, set()):
                if nxt not in seen:
                    q.append(nxt)
        blast_radius[k] = sorted(seen)

    # AST-backed Public/Core Symbol -> Tests & Fuzzers (direct + transitive via test helpers)
    symbol_direct_tests: dict[str, set[str]] = defaultdict(set)
    test_helper_callees: dict[str, set[str]] = defaultdict(set)
    for tk in test_tool_keys:
        tfile = merged_funcs[tk]["file"]
        for c in all_call_edges.get(tk, set()):
            if c in core_keys:
                symbol_direct_tests[c].add(tfile)
            elif c in test_tool_keys:
                test_helper_callees[tk].add(c)

    # Propagate through 1+ test helper hops (BFS in test_tool_keys)
    symbol_all_tests: dict[str, set[str]] = {k: set(v) for k, v in symbol_direct_tests.items()}
    for tk in test_tool_keys:
        tfile = merged_funcs[tk]["file"]
        visited_t: set[str] = {tk}
        q_t: deque[str] = deque([tk])
        while q_t:
            cur = q_t.popleft()
            for c in all_call_edges.get(cur, set()):
                if c in core_keys:
                    symbol_all_tests.setdefault(c, set()).add(tfile)
                elif c in test_tool_keys and c not in visited_t:
                    visited_t.add(c)
                    q_t.append(c)

    # Also propagate upstream: if test calls caller_fn and caller_fn calls target_fn, test exercises target_fn transitively
    symbol_transitive_tests: dict[str, set[str]] = {k: set(v) for k, v in symbol_all_tests.items()}
    for k in core_keys:
        tset = set(symbol_all_tests.get(k, set()))
        for up in blast_radius.get(k, []):
            tset.update(symbol_all_tests.get(up, set()))
        if tset:
            symbol_transitive_tests[k] = tset

    # Cross-module public types for dynamic entity discovery
    public_types_by_qname: dict[str, dict[str, Any]] = {}
    for t in merged_types.values():
        if t["file"].startswith("include/"):
            public_types_by_qname.setdefault(t["qualified_name"], t)
    cross_module_types: list[dict[str, Any]] = []
    for qname, mods in sorted(type_mod_refs.items()):
        if len(mods) >= 2 and qname in public_types_by_qname:
            tinfo = public_types_by_qname[qname]
            cross_module_types.append({
                "qualified_name": qname,
                "name": tinfo["name"],
                "kind": tinfo["kind"],
                "file": tinfo["file"],
                "line": tinfo["line"],
                "referenced_by_modules": sorted(mods),
            })
    cross_module_types.sort(key=lambda x: (-len(x["referenced_by_modules"]), x["qualified_name"]))

    # Source-level pass: file inventory, includes, policy constants, math/tolerance details
    policy_constants: list[dict[str, Any]] = []
    for pol_rel, pol_qual, pol_only in POLICY_CONSTANT_SOURCES:
        p = NSCAD_DIR / pol_rel
        if p.exists():
            raw = p.read_text(encoding="utf-8", errors="replace")
            policy_constants.extend(
                extract_policy_constants(
                    raw, strip_cpp_comments_and_strings(raw), pol_rel, pol_qual, pol_only
                )
            )
    policy_names = sorted({c["name"] for c in policy_constants})

    file_records: list[dict[str, Any]] = []
    module_deps: dict[str, set[str]] = defaultdict(set)
    header_fan_in: dict[str, list[str]] = defaultdict(list)

    tol_usage: dict[str, list[dict[str, Any]]] = defaultdict(list)
    tol_helper_usage: dict[str, list[dict[str, Any]]] = defaultdict(list)
    local_thresholds: list[dict[str, Any]] = []
    math_calls: dict[str, list[dict[str, Any]]] = defaultdict(list)
    unreduced_trig: list[dict[str, Any]] = []
    domain_acos_asin: list[dict[str, Any]] = []
    std_trig_calls: list[dict[str, Any]] = []
    std_other_calls: list[dict[str, Any]] = []
    exact_calls: dict[str, list[dict[str, Any]]] = defaultdict(list)
    raw_casts: list[dict[str, Any]] = []

    for p, rel in zip(all_files, rel_paths):
        raw_bytes = p.read_bytes()
        raw = raw_bytes.decode("utf-8", errors="replace")
        line_count = len(raw.splitlines())
        byte_size = p.stat().st_size
        sha256 = hashlib.sha256(raw_bytes).hexdigest()
        layer, mod = classify_file(rel)

        compile_status = "n/a"
        if rel.endswith(".cpp"):
            if rel in compiled_cpp_set:
                compile_status = "compiled"
            elif rel in disabled_by_opt:
                compile_status = "disabled_by_option"
            else:
                compile_status = "uncompiled"

        rec: dict[str, Any] = {
            "path": rel,
            "layer": layer,
            "module": mod,
            "lines": line_count,
            "bytes": byte_size,
            "sha256": sha256,
            "compile_status": compile_status,
        }
        if rel in disabled_by_opt:
            rec["disabled_reason"] = disabled_by_opt[rel]

        if rel.endswith((".hpp", ".h", ".cpp", ".c", ".cc")) and layer in ("include", "src", "tests", "tools"):
            includes = extract_includes(raw, rel, all_rel_set)
            rec["includes"] = includes
            if layer in ("include", "src"):
                for inc in includes:
                    if inc["internal"]:
                        tgt = inc["resolved"]
                        header_fan_in[tgt].append(rel)
                        if tgt in all_rel_set and rel != "include/kernel.h":
                            to_mod = classify_file(tgt)[1]
                            if to_mod != mod:
                                module_deps[mod].add(to_mod)
                stripped = strip_cpp_comments_and_strings(raw)
                details = extract_numerical_and_math_details(raw, stripped, rel, policy_names)
                for tr in details["tol_refs"]:
                    tol_usage[tr["constant"]].append(tr)
                for th in details["tol_helper_refs"]:
                    tol_helper_usage[th["helper"]].append(th)
                local_thresholds.extend(details["local_thresholds"])
                for dc in details["det_calls"]:
                    math_calls[dc["func"]].append(dc)
                unreduced_trig.extend(details["unreduced_trig"])
                domain_acos_asin.extend(details["domain_acos_asin"])
                std_trig_calls.extend(details["std_trig"])
                std_other_calls.extend(details["std_other"])
                for ec in details["exact_calls"]:
                    exact_calls[ec["func"]].append(ec)
                raw_casts.extend(details["raw_casts"])

        file_records.append(rec)

    # Dynamic module list discovered from src/* + policy
    discovered_mods = sorted({r["module"] for r in file_records if r["layer"] in ("include", "src")})
    modules_meta = []
    for mid in discovered_mods:
        title, desc = MODULE_DESCRIPTIONS.get(mid, (mid.capitalize(), f"`nscad/src/{mid}/` module."))
        modules_meta.append({"id": mid, "title": title, "desc": desc})

    # Attach call graph & test coverage onto normalized function list
    norm_functions: list[dict[str, Any]] = []
    for k in sorted(merged_funcs.keys()):
        f = dict(merged_funcs[k])
        if k in core_keys:
            f["callees"] = core_callees.get(k, [])
            f["callers"] = sorted(core_callers.get(k, set()))
            f["transitive_callers"] = blast_radius.get(k, [])
            f["affected_modules"] = sorted({merged_funcs[ck]["module"] for ck in f["transitive_callers"] if ck in merged_funcs})
            f["direct_tests"] = sorted(symbol_direct_tests.get(k, set()))
            f["transitive_tests"] = sorted(symbol_transitive_tests.get(k, set()))
            f["has_indirect_calls"] = k in all_indirect
        else:
            f["callees"] = sorted(c for c in all_call_edges.get(k, set()) if c in core_keys)
        norm_functions.append(f)

    # Extension breakdown for transparency
    ext_counts: dict[str, int] = defaultdict(int)
    for r in file_records:
        ext = Path(r["path"]).suffix or "(no_ext)"
        ext_counts[ext] += 1

    data: dict[str, Any] = {
        "schema_version": "1.1",
        "source_commit": commit,
        "source_date": source_date,
        "compiler_version": clang_ver,
        "static_analysis_note": "Call graph and blast radius are static AST lower bounds ('at least these are affected'); virtual calls, function pointers, std::function/callbacks, and uninstantiated templates may add runtime callers.",
        "totals": {
            "all_files": len(file_records),
            "by_extension": dict(sorted(ext_counts.items())),
            "include_files": sum(1 for r in file_records if r["layer"] == "include"),
            "src_files": sum(1 for r in file_records if r["layer"] == "src"),
            "test_files": sum(1 for r in file_records if r["layer"] == "tests"),
            "tool_files": sum(1 for r in file_records if r["layer"] == "tools"),
            "compiled_cpp": sum(1 for r in file_records if r["compile_status"] == "compiled"),
            "disabled_by_option_cpp": sum(1 for r in file_records if r["compile_status"] == "disabled_by_option"),
            "uncompiled_cpp": sum(1 for r in file_records if r["compile_status"] == "uncompiled"),
            "core_loc": sum(r["lines"] for r in file_records if r["layer"] in ("include", "src")),
            "test_loc": sum(r["lines"] for r in file_records if r["layer"] == "tests"),
            "ast_functions": len(norm_functions),
            "core_ast_functions": len(core_keys),
            "ast_types": len(merged_types),
        },
        "modules": modules_meta,
        "cross_module_types": cross_module_types,
        "policy_constants": policy_constants,
        "tolerance_usage": {k: sorted(v, key=lambda x: (x["file"], x["line"])) for k, v in sorted(tol_usage.items())},
        "tolerance_helper_usage": {k: sorted(v, key=lambda x: (x["file"], x["line"])) for k, v in sorted(tol_helper_usage.items())},
        "local_thresholds": sorted(local_thresholds, key=lambda x: (x["file"], x["line"])),
        "math_callsites": {k: sorted(v, key=lambda x: (x["file"], x["line"])) for k, v in sorted(math_calls.items())},
        "unreduced_trig": sorted(unreduced_trig, key=lambda x: (x["file"], x["line"])),
        "domain_acos_asin": sorted(domain_acos_asin, key=lambda x: (x["file"], x["line"])),
        "std_trig_calls": sorted(std_trig_calls, key=lambda x: (x["file"], x["line"])),
        "std_other_calls": sorted(std_other_calls, key=lambda x: (x["file"], x["line"])),
        "exact_predicate_calls": {k: sorted(v, key=lambda x: (x["file"], x["line"])) for k, v in sorted(exact_calls.items())},
        "raw_float_to_int_casts": sorted(raw_casts, key=lambda x: (x["file"], x["line"])),
        "module_dependencies": {k: sorted(v) for k, v in sorted(module_deps.items())},
        "header_fan_in": {k: sorted(v) for k, v in sorted(header_fan_in.items())},
        "types": [merged_types[k] for k in sorted(merged_types.keys())],
        "functions": norm_functions,
        "files": file_records,
    }

    GENERATED_DIR.mkdir(parents=True, exist_ok=True)
    INDEX_DIR.mkdir(parents=True, exist_ok=True)
    SOURCES_DIR.mkdir(parents=True, exist_ok=True)
    ENTITIES_DIR.mkdir(parents=True, exist_ok=True)

    (GENERATED_DIR / "codebase_index.json").write_text(
        json.dumps(data, indent=2, ensure_ascii=False) + "\n",
        encoding="utf-8",
    )

    write_inventory_md(data)
    write_symbol_index_md(data)
    write_dependency_graph_md(data)
    write_call_graph_md(data)
    write_tolerance_map_md(data)
    write_math_callsites_md(data)
    write_test_coverage_map_md(data)
    write_entity_cards_md(data)
    write_module_cards_md(data)
    update_index_entities_section(data)

    return data


def write_if_unlocked(path: Path, content: str) -> None:
    if is_human_approved(path):
        return
    path.write_text(content, encoding="utf-8")


def write_inventory_md(data: dict[str, Any]) -> None:
    t = data["totals"]
    d, c = data["source_date"], data["source_commit"]
    lines = [
        make_okf_frontmatter(
            "index",
            "Codebase Inventory (nscad/)",
            "nscad/ file inventory, line counts, SHA-256 digests and compile statuses.",
            "nscad/",
            ["index", "inventory", "nscad"],
            d, c,
        ),
        "# Codebase Inventory (`nscad/`)\n",
        f"Parent: [Main Index](../../index.md) | Overview: [overview.md](../../overview.md) | Commit: `{c}` (`{d}`)\n",
        "## Summary Metrics\n",
        "| Metric | Value |",
        "|---|---|",
        f"| Total files (`nscad/`) | {t['all_files']} |",
        f"| `include/` (Public Headers) | {t['include_files']} |",
        f"| `src/` (Implementation) | {t['src_files']} |",
        f"| `tests/` | {t['test_files']} |",
        f"| `tools/` | {t['tool_files']} |",
        f"| Core Line Count (`include` + `src`) | {t['core_loc']} |",
        f"| Test Line Count (`tests/`) | {t['test_loc']} |",
        f"| Compiled `.cpp` (`compiled`) | {t['compiled_cpp']} |",
        f"| Build-disabled `.cpp` (`disabled_by_option`) | {t['disabled_by_option_cpp']} |",
        f"| Uncompiled `.cpp` (`uncompiled`) | {t['uncompiled_cpp']} |\n",
        "## Module Summary\n",
        "| Module | Source Card | Header | Impl | Core LOC | Description |",
        "|---|---|---|---|---|---|",
    ]
    for mod in data["modules"]:
        mid = mod["id"]
        inc_f = [r for r in data["files"] if r["module"] == mid and r["layer"] == "include"]
        src_f = [r for r in data["files"] if r["module"] == mid and r["layer"] == "src"]
        loc = sum(r["lines"] for r in inc_f + src_f)
        lines.append(f"| `{mid}` | [mod-{mid}](../sources/mod-{mid}.md) | {len(inc_f)} | {len(src_f)} | {loc} | {mod['desc']} |")

    lines.append("\n## Uncompiled or Build-Disabled `.cpp` Files\n")
    lines.append("| Status | File | Description |")
    lines.append("|---|---|---|")
    for r in data["files"]:
        if r["compile_status"] in ("disabled_by_option", "uncompiled"):
            reason = r.get("disabled_reason", "Not included in the main CMake targets (fixture / install consumer)")
            lines.append(f"| `{r['compile_status']}` | `nscad/{r['path']}` | {reason} |")

    lines.append("\n## All Core Files (`include/` and `src/`)\n")
    lines.append("| Module | File Path | Status | Lines | SHA-256 |")
    lines.append("|---|---|---|---|---|")
    for r in data["files"]:
        if r["layer"] in ("include", "src"):
            lines.append(f"| [{r['module']}](../sources/mod-{r['module']}.md) | `nscad/{r['path']}` | `{r['compile_status']}` | {r['lines']} | `{r['sha256']}` |")

    write_if_unlocked(INDEX_DIR / "codebase-inventory.md", "\n".join(lines) + "\n")


def write_symbol_index_md(data: dict[str, Any]) -> None:
    d, c = data["source_date"], data["source_commit"]
    lines = [
        make_okf_frontmatter(
            "index",
            "AST C++ Symbol Index",
            "Types, policy constants and function/method declarations extracted with Clang AST.",
            "nscad/include/",
            ["index", "symbols", "ast"],
            d, c,
        ),
        "# AST C++ Symbol Index (`nscad/`)\n",
        "Parent: [Main Index](../../index.md) | Related: [Call Graph](call-graph.md), [Inventory](codebase-inventory.md)\n",
        f"> Compiler: `{data['compiler_version']}` | Total AST types: **{data['totals']['ast_types']}** | Total AST functions/methods: **{data['totals']['ast_functions']}** (full machine-readable catalog: `wiki/_generated/codebase_index.json`).\n",
    ]

    for mod in data["modules"]:
        mid = mod["id"]
        m_types = [t for t in data["types"] if t["module"] == mid]
        m_funcs = [f for f in data["functions"] if f["module"] == mid and f["layer"] in ("include", "src")]
        if not (m_types or m_funcs):
            continue
        lines.append(f"## Module: `{mid}` ([mod-{mid}](../sources/mod-{mid}.md))\n")
        if m_types:
            lines.append("### Types\n")
            for t in m_types[:60]:
                lines.append(f"- `{t['kind']}` `{t['qualified_name']}` (`nscad/{t['file']}:{t['line']}`)")
            if len(m_types) > 60:
                lines.append(f"- *(+{len(m_types) - 60} more types; full list in `codebase_index.json`)*")
            lines.append("")
        if m_funcs:
            lines.append("### Functions & Methods (First 60)\n")
            for f in m_funcs[:60]:
                tag = "definition" if f["is_definition"] else "declaration"
                lines.append(f"- `{f['qualified_name']}` (`{f['signature']}`) - {tag} (`nscad/{f['file']}:{f['line']}`)")
            if len(m_funcs) > 60:
                lines.append(f"- *(+{len(m_funcs) - 60} more functions; to query `python3 scripts/query_index.py --symbol ...`)*")
            lines.append("")

    write_if_unlocked(INDEX_DIR / "symbol-index.md", "\n".join(lines) + "\n")


def write_dependency_graph_md(data: dict[str, Any]) -> None:
    d, c = data["source_date"], data["source_commit"]
    lines = [
        make_okf_frontmatter(
            "index",
            "Include & Module Dependency Graph",
            "Inter-module #include dependencies, fan-out table and header fan-in ranking.",
            "nscad/include/kernel.h",
            ["index", "dependencies", "dag"],
            d, c,
        ),
        "# Dependency Graph (`include/` & `src/`)\n",
        "Parent: [Main Index](../../index.md) | Architecture: [architecture-overview](../concepts/architecture-overview.md)\n",
        "## Inter-Module Dependency Diagram\n",
        "```mermaid",
        "flowchart LR",
    ]
    mod_deps = data["module_dependencies"]
    for src_mod in sorted(mod_deps.keys()):
        for dst_mod in mod_deps[src_mod]:
            lines.append(f"    {src_mod} --> {dst_mod}")
    lines.append("```\n")

    lines.append("## Module Fan-Out Table\n")
    lines.append("| Module | Depends On Modules |")
    lines.append("|---|---|")
    for mod in data["modules"]:
        mid = mod["id"]
        deps = mod_deps.get(mid, [])
        dep_links = ", ".join(f"[{d_m}](../sources/mod-{d_m}.md)" for d_m in deps) if deps else "*(none - leaf module)*"
        lines.append(f"| [{mid}](../sources/mod-{mid}.md) | {dep_links} |")

    lines.append("\n## Header Fan-In Ranking\n")
    lines.append("| Header File | Fan-In | Sample Includers |")
    lines.append("|---|---|---|")
    for hdr, callers in sorted(data["header_fan_in"].items(), key=lambda x: (-len(x[1]), x[0])):
        sample = ", ".join(f"`{x}`" for x in callers[:5])
        if len(callers) > 5:
            sample += f" *(+{len(callers) - 5})*"
        lines.append(f"| `nscad/{hdr}` | {len(callers)} | {sample} |")

    write_if_unlocked(INDEX_DIR / "dependency-graph.md", "\n".join(lines) + "\n")


def write_call_graph_md(data: dict[str, Any]) -> None:
    d, c = data["source_date"], data["source_commit"]
    core_funcs = [f for f in data["functions"] if f["layer"] in ("include", "src")]
    top_blast = sorted(
        core_funcs,
        key=lambda f: (-len(f.get("transitive_callers", [])), -len(f.get("callers", [])), f["qualified_name"]),
    )[:50]
    indirect = [f for f in core_funcs if f.get("has_indirect_calls")]

    lines = [
        make_okf_frontmatter(
            "index",
            "AST Function Call Graph and Blast Radius",
            "Clang AST based call graph summary and function change blast radius.",
            "nscad/src/",
            ["index", "call-graph", "ast", "blast-radius"],
            d, c,
        ),
        "# AST Function Call Graph & Blast Radius\n",
        "Parent: [Main Index](../../index.md) | Symbol Index: [symbol-index.md](symbol-index.md)\n",
        f"> [!important] Static Analysis Limit (Lower Bound Rule)\n> {data['static_analysis_note']} For detailed impact queries use `python3 scripts/query_index.py --impact <symbol>`.\n",
        "## Core Functions With the Largest Blast Radius (Top 50)\n",
        "| Function | Module | Location | Direct Callers | Total Impact (N-Hop) | Covering Tests | Indirect Calls |",
        "|---|---|---|---|---|---|---|",
    ]
    for f in top_blast:
        ind = "yes" if f.get("has_indirect_calls") else "no"
        lines.append(
            f"| `{f['qualified_name']}` | [{f['module']}](../sources/mod-{f['module']}.md) | `nscad/{f['file']}:{f['line']}` | "
            f"{len(f.get('callers', []))} | {len(f.get('transitive_callers', []))} | {len(f.get('transitive_tests', []))} | {ind} |"
        )

    lines.append(f"\n## Core Functions Containing Indirect Calls (`has_indirect_calls: true` - {len(indirect)} items)\n")
    for f in indirect[:40]:
        lines.append(f"- `{f['qualified_name']}` (`nscad/{f['file']}:{f['line']}`)")
    if len(indirect) > 40:
        lines.append(f"- *(+{len(indirect) - 40} more functions; full list in `codebase_index.json`)*")

    write_if_unlocked(INDEX_DIR / "call-graph.md", "\n".join(lines) + "\n")


def write_tolerance_map_md(data: dict[str, Any]) -> None:
    d, c = data["source_date"], data["source_commit"]
    lines = [
        make_okf_frontmatter(
            "index",
            "3-Layer Tolerance and Numeric Policy Map",
            "Map of precision.hpp, checked_cast.hpp, limits.hpp and domain constants, internal/tolerance.hpp and arc_angle.hpp scaled helpers, and local numeric thresholds.",
            "nscad/include/nscad/precision.hpp",
            ["index", "tolerance", "policy", "math"],
            d, c,
        ),
        "# 3-Layer Tolerance and Numeric Policy Map\n",
        "Parent: [Main Index](../../index.md) | Concept: [tolerance-policy](../concepts/tolerance-policy.md) | Module: [mod-policy](../sources/mod-policy.md)\n",
        "## Layer 1 - Central Policy (`precision.hpp`, `checked_cast.hpp`, `limits.hpp`) & Domain Constants\n",
        "| Constant | Type | Value | Defined At | Usage | Description |",
        "|---|---|---|---|---|---|",
    ]
    usage = data["tolerance_usage"]
    for pc in data["policy_constants"]:
        name = pc["name"]
        qname = pc.get("qualified_name", f"policy::{name}")
        ucnt = len(usage.get(name, []))
        val = pc["value"].replace("|", "\\|")
        doc = pc["doc"].replace("|", "\\|")
        lines.append(f"| `{qname}` | `{pc['type']}` | `{val}` | `nscad/{pc['defined_in']}:{pc['line']}` | {ucnt} | {doc} |")

    lines.append("\n## Layer 2 - Scale-Sensitive Tolerance Helpers (`src/internal/tolerance.hpp`, `src/internal/arc_angle.hpp`)\n")
    husage = data["tolerance_helper_usage"]
    lines.append("| Helper Function | Call Count | Sample Call Sites |")
    lines.append("|---|---|---|")
    for hname in TOLERANCE_HELPERS:
        refs = husage.get(hname, [])
        sample = ", ".join(f"`nscad/{r['file']}:{r['line']}`" for r in refs[:4])
        if len(refs) > 4:
            sample += f" *(+{len(refs) - 4})*"
        lines.append(f"| `detail::{hname}` | {len(refs)} | {sample or '*(none)*'} |")

    lines.append("\n## Layer 3 - Local Numeric Thresholds & Error Bounds Outside Policy Headers\n")
    for lt in data["local_thresholds"][:60]:
        lines.append(f"- `nscad/{lt['file']}:{lt['line']}` ([{lt['module']}](../sources/mod-{lt['module']}.md)): `{lt['snippet']}`")
    if len(data["local_thresholds"]) > 60:
        lines.append(f"- *(+{len(data['local_thresholds']) - 60} more rows in `codebase_index.json`)*")

    lines.append("\n## All References by Constant\n")
    for pc in data["policy_constants"]:
        name = pc["name"]
        qname = pc.get("qualified_name", f"policy::{name}")
        refs = usage.get(name, [])
        lines.append(f"### `{qname}` (`{pc['value']}`) - {len(refs)} references\n")
        for ref in refs:
            qual = "" if ref["qualified"] else " *(unqualified/local)*"
            lines.append(f"- `nscad/{ref['file']}:{ref['line']}` ([{ref['module']}](../sources/mod-{ref['module']}.md)){qual}: `{ref['snippet']}`")
        lines.append("")

    write_if_unlocked(INDEX_DIR / "tolerance-map.md", "\n".join(lines) + "\n")


def write_math_callsites_md(data: dict[str, Any]) -> None:
    d, c = data["source_date"], data["source_commit"]
    alerts = [x for x in data["std_trig_calls"] if x.get("outside_math_module")]
    lines = [
        make_okf_frontmatter(
            "index",
            "Math, Exact Predicate and Floating-Point Risk Map",
            "Deterministic math::*, detail::exact::*, std:: leaks and float->int conversion risk points.",
            "nscad/include/nscad/math.hpp",
            ["index", "math", "determinism", "exact-predicates"],
            d, c,
        ),
        "# Math, Exact Predicate and Floating-Point Risk Map\n",
        "Parent: [Main Index](../../index.md) | Concepts: [deterministic-math](../concepts/deterministic-math.md), [exact-predicates](../concepts/exact-predicates.md)\n",
        "## 1. `std::` Trigonometric / `hypot` Calls Outside `src/math/`\n",
    ]
    if alerts:
        lines.append(f"> [!warning] **{len(alerts)}** direct `std::` trig/`hypot` call(s) found outside `src/math/`.\n")
        for a in alerts:
            lines.append(f"- `nscad/{a['file']}:{a['line']}` ([{a['module']}](../sources/mod-{a['module']}.md)) - `{a['func']}`: `{a['snippet']}`")
    else:
        lines.append("> [!tip] Clean: no direct `std::sin/cos/tan/atan/atan2/asin/acos/hypot` calls outside `src/math/`.\n")

    lines.append("\n## 2. `math::sin/cos/sincos/tan` Calls Not Guarded by `reduce_large_angle`\n")
    for u in data["unreduced_trig"]:
        lines.append(f"- `nscad/{u['file']}:{u['line']}` ([{u['module']}](../sources/mod-{u['module']}.md)) - `{u['func']}`: `{u['snippet']}`")
    if not data["unreduced_trig"]:
        lines.append("*(None)*")

    lines.append("\n## 3. `math::acos` / `math::asin` Calls Sensitive to the `[-1, 1]` Domain\n")
    for da in data["domain_acos_asin"]:
        lines.append(f"- `nscad/{da['file']}:{da['line']}` ([{da['module']}](../sources/mod-{da['module']}.md)) - `{da['func']}`: `{da['snippet']}`")

    lines.append("\n## 4. Raw Integer `static_cast` Points Outside `policy::checked_*`\n")
    for rc in data["raw_float_to_int_casts"][:60]:
        lines.append(f"- `nscad/{rc['file']}:{rc['line']}` ([{rc['module']}](../sources/mod-{rc['module']}.md)): `{rc['snippet']}`")
    if len(data["raw_float_to_int_casts"]) > 60:
        lines.append(f"- *(+{len(data['raw_float_to_int_casts']) - 60} more rows in `codebase_index.json`)*")

    lines.append("\n## 5. All Deterministic `math::*` Calls\n")
    for fn, items in data["math_callsites"].items():
        lines.append(f"### `{fn}` ({len(items)} calls)\n")
        for it in items:
            lines.append(f"- `nscad/{it['file']}:{it['line']}` ([{it['module']}](../sources/mod-{it['module']}.md)): `{it['snippet']}`")
        lines.append("")

    lines.append("## 6. `detail::exact::*` & `reduce_large_angle` Calls\n")
    for fn, items in data["exact_predicate_calls"].items():
        lines.append(f"### `{fn}` ({len(items)} calls)\n")
        for it in items:
            lines.append(f"- `nscad/{it['file']}:{it['line']}` ([{it['module']}](../sources/mod-{it['module']}.md)): `{it['snippet']}`")
        lines.append("")

    write_if_unlocked(INDEX_DIR / "math-callsites.md", "\n".join(lines) + "\n")


def write_test_coverage_map_md(data: dict[str, Any]) -> None:
    d, c = data["source_date"], data["source_commit"]
    public_funcs = [
        f for f in data["functions"]
        if f["layer"] in ("include", "src") and (f["file"].startswith("include/") or f.get("direct_tests"))
    ]
    public_funcs.sort(key=lambda f: (-len(f.get("direct_tests", [])), -len(f.get("transitive_tests", [])), f["qualified_name"]))

    lines = [
        make_okf_frontmatter(
            "index",
            "AST-Based Test and Fuzz Coverage Map",
            "Direct and indirect test mapping of public/core C++ symbols through the AST call graph.",
            "nscad/tests/",
            ["index", "tests", "fuzz", "ast"],
            d, c,
        ),
        "# AST-Based Test, Fuzz and Benchmark Coverage Map\n",
        "Parent: [Main Index](../../index.md) | Inventory: [codebase-inventory.md](codebase-inventory.md)\n",
        "> This map is not based on file names; it is generated from the core symbols that test and fuzz files actually call in the `clang++` AST call graph (`python3 scripts/query_index.py --tests <symbol>`).\n",
        "## Most-Tested Core Symbols (Direct AST Calls - Top 60)\n",
        "| Symbol | Module | Direct Tests | Total Tests (Including Indirect) | Sample Tests |",
        "|---|---|---|---|---|",
    ]
    for f in public_funcs[:60]:
        dt = f.get("direct_tests", [])
        tt = f.get("transitive_tests", [])
        sample = ", ".join(f"`{x}`" for x in dt[:3])
        if len(dt) > 3:
            sample += f" *(+{len(dt) - 3})*"
        lines.append(
            f"| `{f['qualified_name']}` | [{f['module']}](../sources/mod-{f['module']}.md) | {len(dt)} | {len(tt)} | {sample or '*(indirect only)*'} |"
        )

    lines.append("\n## Build-Disabled or Uncompiled Test/Fuzz/Fixture Files\n")
    for r in data["files"]:
        if r["compile_status"] in ("disabled_by_option", "uncompiled"):
            reason = r.get("disabled_reason", "Outside the main CMake build")
            lines.append(f"- `{r['compile_status']}`: `nscad/{r['path']}` - {reason}")

    write_if_unlocked(INDEX_DIR / "test-coverage-map.md", "\n".join(lines) + "\n")


def is_policy_alias_snippet(snippet: str, cname: str) -> bool:
    """Return True only when a snippet is a standalone constexpr alias to policy::<cname>."""
    code_part = snippet.split("//", 1)[0].strip()
    return bool(re.match(
        rf'^(?:(?:inline|static)\s+)*constexpr\s+[^=;]+?\s+[A-Za-z_][A-Za-z0-9_]*\s*=\s*(?:[A-Za-z0-9_:]+::)?policy::{re.escape(cname)}\s*;$',
        code_part,
    ))


def write_module_cards_md(data: dict[str, Any]) -> None:
    d, c = data["source_date"], data["source_commit"]
    mod_deps = data["module_dependencies"]
    tol_usage = data["tolerance_usage"]
    policy_defs = {
        pc["name"]: (pc["defined_in"], pc["line"])
        for pc in data.get("policy_constants", [])
    }
    policy_qnames = {
        pc["name"]: pc.get("qualified_name", f"policy::{pc['name']}")
        for pc in data.get("policy_constants", [])
    }
    mcalls = data["math_callsites"]
    ecalls = data["exact_predicate_calls"]

    for mod in data["modules"]:
        mid = mod["id"]
        card_path = SOURCES_DIR / f"mod-{mid}.md"
        if is_human_approved(card_path):
            continue

        manual_tail = preserve_manual_tail(card_path)
        if manual_tail is None:
            manual_tail = "## Synthesis\n\n*(No manual synthesis note yet.)*"

        mod_files = [r for r in data["files"] if r["module"] == mid and r["layer"] in ("include", "src")]
        inc_files = [r for r in mod_files if r["layer"] == "include"]
        src_files = [r for r in mod_files if r["layer"] == "src"]
        total_loc = sum(r["lines"] for r in mod_files)
        deps = [f"[{dm}](mod-{dm}.md)" for dm in mod_deps.get(mid, [])]
        rev_deps = [f"[{sm}](mod-{sm}.md)" for sm, dsts in sorted(mod_deps.items()) if mid in dsts]

        # Existing concept & entity links (only link existing files to avoid broken links)
        concept_links = []
        for cid in MODULE_CONCEPT_LINKS.get(mid, ["architecture-overview"]):
            if (CONCEPTS_DIR / f"{cid}.md").exists():
                concept_links.append(f"[{cid}](../concepts/{cid}.md)")
        entity_pairs: dict[str, str] = {}
        for cmt in data["cross_module_types"]:
            if cmt["file"] in [r["path"] for r in inc_files] or mid in cmt["referenced_by_modules"]:
                slug = entity_slug(cmt["name"])
                if (ENTITIES_DIR / f"{slug}.md").exists():
                    entity_pairs[cmt["name"]] = f"[{cmt['name']}](../entities/{slug}.md)"
        entity_links = [entity_pairs[k] for k in sorted(entity_pairs.keys())]

        mod_funcs = [f for f in data["functions"] if f["module"] == mid and f["layer"] in ("include", "src")]
        mod_types = [t for t in data["types"] if t["module"] == mid]

        mod_tols: dict[str, list[dict[str, Any]]] = defaultdict(list)
        for cname, refs in tol_usage.items():
            for ref in refs:
                if ref["module"] == mid:
                    mod_tols[cname].append(ref)

        mod_math: dict[str, list[dict[str, Any]]] = defaultdict(list)
        for fn, refs in mcalls.items():
            for ref in refs:
                if ref["module"] == mid:
                    mod_math[fn].append(ref)

        mod_exact: dict[str, list[dict[str, Any]]] = defaultdict(list)
        for fn, refs in ecalls.items():
            for ref in refs:
                if ref["module"] == mid:
                    mod_exact[fn].append(ref)

        mod_tests = sorted({
            tf
            for f in mod_funcs
            for tf in f.get("direct_tests", [])
        })

        resource_path = f"nscad/{inc_files[0]['path']}" if inc_files else f"nscad/src/{mid}/"
        fm = make_okf_frontmatter(
            "source",
            f"Module: {mid} ({mod['title']})",
            f"{mod['desc']} ({len(mod_files)} files, {total_loc} LOC).",
            resource_path,
            ["module", mid, "nscad"],
            d, c,
        )

        body = [
            fm,
            AUTO_START,
            f"# Module Source Card: `{mid}` - {mod['title']}\n",
            f"Parent: [Main Index](../../index.md) | Inventory: [codebase-inventory.md](../index/codebase-inventory.md) | Call Graph: [call-graph.md](../index/call-graph.md)\n",
            "## Summary\n",
            f"{mod['desc']}\n",
            "## File & Symbol Inventory\n",
            f"- **Total Files**: {len(mod_files)} (`include/`: {len(inc_files)}, `src/`: {len(src_files)}), total **{total_loc}** LOC (`nscad/{inc_files[0]['path'] if inc_files else mod_files[0]['path']}:1`).",
            f"- **Depends On Modules**: {', '.join(deps) if deps else '*(none - leaf module)*'}",
            f"- **Used By Modules**: {', '.join(rev_deps) if rev_deps else '*(none)*'}\n",
            "| Layer | File | Lines | SHA-256 |",
            "|---|---|---|---|",
        ]
        for r in mod_files:
            body.append(f"| `{r['layer']}` | `nscad/{r['path']}` | {r['lines']} | `{r['sha256']}` |")

        body.append("\n## Main Claims\n")
        for t in mod_types[:15]:
            body.append(f"- `{t['kind']}` `{t['qualified_name']}` type is defined in this module (`nscad/{t['file']}:{t['line']}`).")
        for f in [x for x in mod_funcs if x["file"].startswith("include/")][:20]:
            direct_cnt = len(f.get("callers", []))
            trans_cnt = len(f.get("transitive_callers", []))
            body.append(
                f"- `{f['qualified_name']}` API entry (`nscad/{f['file']}:{f['line']}`) "
                f"{direct_cnt} direct callers / {trans_cnt} transitive (including direct) and {len(f.get('direct_tests', []))} direct tests."
            )
        if mid == "policy":
            for cname, (def_file, def_line) in sorted(policy_defs.items()):
                if classify_file(def_file)[1] != "policy":
                    continue
                qname = policy_qnames.get(cname, f"policy::{cname}")
                refs = [
                    r for r in tol_usage.get(cname, [])
                    if not (r["file"] == def_file and r["line"] == def_line)
                ]
                alias_refs = [r for r in refs if is_policy_alias_snippet(r.get("snippet", ""), cname)]
                direct_refs = [r for r in refs if not is_policy_alias_snippet(r.get("snippet", ""), cname)]
                if direct_refs and alias_refs:
                    u0, a0 = direct_refs[0], alias_refs[0]
                    body.append(
                        f"- The module defines the `{qname}` constant (`nscad/{def_file}:{def_line}`); "
                        f"with {len(direct_refs)} direct uses across the kernel (e.g. `nscad/{u0['file']}:{u0['line']}`) "
                        f"and {len(alias_refs)} aliases (e.g. `nscad/{a0['file']}:{a0['line']}`)."
                    )
                elif direct_refs:
                    u0 = direct_refs[0]
                    body.append(
                        f"- The module defines the `{qname}` constant (`nscad/{def_file}:{def_line}`); "
                        f"with {len(direct_refs)} direct uses across the kernel (e.g. `nscad/{u0['file']}:{u0['line']}`)."
                    )
                elif alias_refs:
                    a0 = alias_refs[0]
                    body.append(
                        f"- The module defines the `{qname}` constant (`nscad/{def_file}:{def_line}`); "
                        f"with 0 direct uses across the kernel and {len(alias_refs)} aliases (e.g. `nscad/{a0['file']}:{a0['line']}`)."
                    )
                else:
                    body.append(
                        f"- The module defines the `{qname}` constant (`nscad/{def_file}:{def_line}`); "
                        f"with 0 direct uses across the kernel."
                    )
        else:
            for cname, refs in sorted(mod_tols.items()):
                qname = policy_qnames.get(cname, f"policy::{cname}")
                def_info = policy_defs.get(cname)
                if def_info is not None and classify_file(def_info[0])[1] == mid:
                    def_file, def_line = def_info
                    all_refs = [
                        r for r in tol_usage.get(cname, [])
                        if not (r["file"] == def_file and r["line"] == def_line)
                    ]
                    if all_refs:
                        u0 = all_refs[0]
                        body.append(
                            f"- The module defines the `{qname}` constant (`nscad/{def_file}:{def_line}`); "
                            f"with {len(all_refs)} direct uses across the kernel (e.g. `nscad/{u0['file']}:{u0['line']}`)."
                        )
                    else:
                        body.append(
                            f"- The module defines the `{qname}` constant (`nscad/{def_file}:{def_line}`); "
                            f"with 0 direct uses across the kernel."
                        )
                    continue
                alias_refs = [r for r in refs if is_policy_alias_snippet(r.get("snippet", ""), cname)]
                direct_refs = [r for r in refs if not is_policy_alias_snippet(r.get("snippet", ""), cname)]
                if direct_refs and alias_refs:
                    u0, a0 = direct_refs[0], alias_refs[0]
                    body.append(
                        f"- The module uses the `{qname}` constant directly at {len(direct_refs)} points (e.g. `nscad/{u0['file']}:{u0['line']}`) "
                        f"and defines {len(alias_refs)} aliases (e.g. `nscad/{a0['file']}:{a0['line']}`)."
                    )
                elif direct_refs:
                    u0 = direct_refs[0]
                    body.append(f"- The module uses the `{qname}` constant at {len(direct_refs)} points (e.g. `nscad/{u0['file']}:{u0['line']}`).")
                elif alias_refs:
                    a0 = alias_refs[0]
                    body.append(f"- For the `{qname}` constant, the module defines {len(alias_refs)} aliases (e.g. `nscad/{a0['file']}:{a0['line']}`).")
        for fn, refs in sorted(mod_math.items()):
            r0 = refs[0]
            body.append(f"- Deterministic `{fn}` is called at {len(refs)} points (e.g. `nscad/{r0['file']}:{r0['line']}`).")
        for fn, refs in sorted(mod_exact.items()):
            r0 = refs[0]
            body.append(f"- Exact/angle helper `{fn}` is called at {len(refs)} points (e.g. `nscad/{r0['file']}:{r0['line']}`).")
        if mod_files and len(mod_types) == 0 and len(mod_funcs) == 0:
            r0 = mod_files[0]
            body.append(f"- The module file `nscad/{r0['path']}:1` is compiled.")

        body.append("\n## Direct AST Test Coverage\n")
        if mod_tests:
            for tf in mod_tests[:20]:
                body.append(f"- `nscad/{tf}`")
            if len(mod_tests) > 20:
                body.append(f"- *(+{len(mod_tests) - 20} more tests; full list in [test-coverage-map.md](../index/test-coverage-map.md))*")
        else:
            body.append("*(No direct AST test call matched this module; see [test-coverage-map.md](../index/test-coverage-map.md).)*")

        body.append("\n## Related Entities and Concepts\n")
        body.append(f"- **Concepts**: {', '.join(concept_links) if concept_links else '*(linked as concept pages are added)*'}")
        body.append(f"- **Entities**: {', '.join(entity_links) if entity_links else '*(linked as entity pages are added)*'}")

        body.append("\n" + AUTO_END + "\n")
        body.append(manual_tail.rstrip() + "\n")

        write_if_unlocked(card_path, "\n".join(body))


def write_entity_cards_md(data: dict[str, Any]) -> None:
    d, c = data["source_date"], data["source_commit"]
    header_fan_in = data.get("header_fan_in", {})
    all_cmts = data.get("cross_module_types", [])
    core_funcs = [f for f in data.get("functions", []) if f.get("layer") in ("include", "src")]

    for cmt in all_cmts:
        name = cmt["name"]
        qname = cmt["qualified_name"]
        kind = cmt["kind"]
        rel_file = cmt["file"]
        line_no = cmt["line"]
        slug = entity_slug(name)
        entity_path = ENTITIES_DIR / f"{slug}.md"
        if is_human_approved(entity_path):
            continue

        manual_tail = preserve_manual_tail(entity_path)
        if manual_tail is None:
            manual_tail = "## Synthesis\n\n*(No manual synthesis note yet.)*"

        src_mod = classify_file(rel_file)[1]
        mods = sorted(cmt["referenced_by_modules"])
        tags = list(dict.fromkeys(["entity", src_mod, slug, "core-type"]))

        fm = make_okf_frontmatter(
            "entity",
            f"Entity: {name}",
            f"{qname} ({kind}): referenced by {len(mods)} core modules, cross-module C++ type (nscad/{rel_file}:{line_no}).",
            f"nscad/{rel_file}",
            tags,
            d, c,
        )

        fan_in = len(header_fan_in.get(rel_file, []))
        methods = sorted(
            (f for f in core_funcs if f["qualified_name"].startswith(qname + "::")),
            key=lambda f: (f["file"], f["line"], f["qualified_name"]),
        )

        mod_links = [f"[mod-{m}](../sources/mod-{m}.md)" for m in mods]
        concept_links = sorted(
            f"[{cid}](../concepts/{cid}.md)"
            for cid in MODULE_CONCEPT_LINKS.get(src_mod, ["architecture-overview"])
            if (CONCEPTS_DIR / f"{cid}.md").exists()
        )
        same_header_links = sorted(
            f"[{other['name']}]({entity_slug(other['name'])}.md)"
            for other in all_cmts
            if other["file"] == rel_file and other["name"] != name
        )

        body = [
            fm,
            AUTO_START,
            f"# Entity: `{name}`\n",
            f"Parent: [Main Index](../../index.md) | Source Module: [mod-{src_mod}](../sources/mod-{src_mod}.md) | Symbol Index: [symbol-index.md](../index/symbol-index.md)\n",
            "## Summary\n",
            f"`{qname}` (`{kind}`) is a C++ entity defined at `nscad/{rel_file}:{line_no}` and referenced by `{len(mods)}` core modules.\n",
            "## Main Claims\n",
            f"- `{qname}` (`{kind}`) type is defined at `nscad/{rel_file}:{line_no}` and is referenced by `{len(mods)}` core modules.",
            f"- The defining header `nscad/{rel_file}:1` is `#include`d by `{fan_in}` core files in total.",
        ]
        for mf in methods[:15]:
            body.append(
                f"- `{mf['qualified_name']}` method (`nscad/{mf['file']}:{mf['line']}`) "
                f"has `{len(mf.get('callers', []))}` direct callers and `{len(mf.get('direct_tests', []))}` direct AST tests."
            )
        if len(methods) > 15:
            body.append(f"\n*(+{len(methods) - 15} more methods; full list in [symbol-index.md](../index/symbol-index.md).)*")

        body.append("\n## Used By Modules\n")
        body.append(", ".join(mod_links) if mod_links else "*(none)*")

        body.append("\n## Related Concepts and Entities\n")
        body.append(f"- **Concepts**: {', '.join(concept_links) if concept_links else '*(linked as concept pages are added)*'}")
        body.append(f"- **Entities in the Same Header**: {', '.join(same_header_links) if same_header_links else '*(none)*'}")

        body.append("\n" + AUTO_END + "\n")
        body.append(manual_tail.rstrip() + "\n")

        write_if_unlocked(entity_path, "\n".join(body))


def update_index_entities_section(data: dict[str, Any]) -> None:
    index_path = ROOT_DIR / "index.md"
    if not index_path.exists():
        return
    text = index_path.read_text(encoding="utf-8", errors="replace")
    if AUTO_ENTITIES_START not in text or AUTO_ENTITIES_END not in text:
        return
    before, rest = text.split(AUTO_ENTITIES_START, 1)
    _, after = rest.split(AUTO_ENTITIES_END, 1)

    sorted_cmts = sorted(
        data.get("cross_module_types", []),
        key=lambda cmt: (-len(cmt["referenced_by_modules"]), cmt["name"]),
    )
    lines = [AUTO_ENTITIES_START]
    for cmt in sorted_cmts:
        slug = entity_slug(cmt["name"])
        n_mods = len(cmt["referenced_by_modules"])
        lines.append(
            f"- [{slug}.md](wiki/entities/{slug}.md) - `{cmt['name']}` (`{cmt['kind']}`): "
            f"referenced in {n_mods} modules (`nscad/{cmt['file']}:{cmt['line']}`)."
        )
    lines.append(AUTO_ENTITIES_END)

    new_text = before + "\n".join(lines) + after
    index_path.write_text(new_text, encoding="utf-8")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Build NSCAD Clang AST codebase index and OKF wiki pages.")
    parser.add_argument(
        "--workers",
        type=int,
        default=2,
        help="Number of parallel clang++ AST worker processes (default: 2).",
    )
    args = parser.parse_args()
    if args.workers < 1:
        parser.error("--workers must be >= 1")
    res = build_all(max_workers=args.workers)
    t = res["totals"]
    print(
        f"Indexed nscad @ {res['source_commit']} ({res['source_date']}): "
        f"{t['all_files']} files, {t['compiled_cpp']} compiled / {t['disabled_by_option_cpp']} disabled_by_option / {t['uncompiled_cpp']} uncompiled .cpp, "
        f"{t['ast_functions']} AST functions ({t['core_ast_functions']} core), "
        f"{len(res['cross_module_types'])} cross-module types."
    )
