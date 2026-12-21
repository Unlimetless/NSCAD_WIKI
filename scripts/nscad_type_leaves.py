"""
Shared recursive C++ type / floating-leaf solver for the staged internal audit.

Used by scripts/audit_stage.py (C1/C2 applicability in tables/cells.tsv) and by
scripts/gate_phase.py (mechanical C1/C2 checks of the probe-matrix CELL lines).

Input: a C++ parameter type string, the "types" list of
wiki/_generated/codebase_index.json (CXXRecordDecl entries carry "fields",
TypeAliasDecl / TypedefDecl entries carry "underlying") and packs/nscad/classes.json.

A resolved shape is a dict:
  fixed    canonical names of floating leaves with a fixed position
  dyn      dynamic parts [{"path": <field path>, "elem": <shape>}], expanded with
           in_n=<N> from the CELL line as i0..i{N-1}
  alts     variant alternatives {alternative name: <shape>} or None
  unknown  field descriptions whose type could not be resolved
Leaf names are the AST field names joined with "_"; an index written after a
name that ends with "_" does not double the underscore (m_ -> m_0).

Result kinds (resolve()):
  scalar          one floating scalar (double / float); key prefix "val"
  leaves          fixed floating leaves
  container       floating content reached through std::span / std::vector
  variant         struct with std::variant field(s): "leaves" are the mandatory
                  direct floating leaves, "alternatives" the per-alternative shapes
  opaque_context  type (or pointer/reference) listed in opaque_context_types
  no_floating     no floating leaf reachable (std::string, integers, enums, ...)
  unknown         type cannot be resolved from the index
"""

from __future__ import annotations

import re
from typing import Any

FLOATS = {"double", "float", "long double"}
NON_FLOAT_BUILTINS = {
    "bool", "char", "signed char", "unsigned char", "wchar_t", "char8_t", "char16_t", "char32_t",
    "short", "unsigned short", "int", "unsigned int", "unsigned", "long", "unsigned long",
    "long long", "unsigned long long", "void", "std::nullptr_t",
    "int8_t", "int16_t", "int32_t", "int64_t", "uint8_t", "uint16_t", "uint32_t", "uint64_t",
    "std::int8_t", "std::int16_t", "std::int32_t", "std::int64_t",
    "std::uint8_t", "std::uint16_t", "std::uint32_t", "std::uint64_t",
    "size_t", "std::size_t", "ptrdiff_t", "std::ptrdiff_t", "intptr_t", "uintptr_t",
}
STRING_LIKE = {
    "std::string", "std::string_view", "std::wstring", "std::u8string", "std::u16string",
    "std::u32string", "std::filesystem::path", "std::basic_string", "std::basic_string_view",
}
DYNAMIC_CONTAINERS = ("std::vector", "std::span")
OPAQUE_TEMPLATE_PREFIXES = ("std::unordered_map", "std::map", "std::set", "std::unordered_set",
                            "std::function", "std::deque", "std::list")


def norm(t: str) -> str:
    s = t.replace("std::__1::", "std::").replace("std::__ndk1::", "std::")
    s = re.sub(r"\s+", " ", s.strip())
    s = re.sub(r"\s*<", "<", s)
    s = re.sub(r"\s*,\s*", ",", s)
    s = re.sub(r"\s*>", ">", s)
    s = re.sub(r"\s*\*\s*", " * ", s)
    s = re.sub(r"\s*&\s*", " & ", s)
    return re.sub(r"\s+", " ", s).strip()


def split_args(inner: str) -> list[str]:
    parts: list[str] = []
    depth = 0
    cur = ""
    for ch in inner:
        if ch in "<([":
            depth += 1
        elif ch in ">)]":
            depth -= 1
        if ch == "," and depth == 0:
            parts.append(cur.strip())
            cur = ""
        else:
            cur += ch
    if cur.strip():
        parts.append(cur.strip())
    return parts


def template_parts(t: str) -> tuple[str, list[str]] | None:
    s = t.strip()
    i = s.find("<")
    if i < 0 or not s.endswith(">"):
        return None
    depth = 0
    for j in range(i, len(s)):
        if s[j] == "<":
            depth += 1
        elif s[j] == ">":
            depth -= 1
            if depth == 0 and j != len(s) - 1:
                return None
    return s[:i].strip(), split_args(s[i + 1:-1])


def strip_cv_ref(t: str) -> str:
    s = norm(t)
    changed = True
    while changed:
        changed = False
        for suf in (" &&", " &"):
            if s.endswith(suf):
                s = s[: -len(suf)].strip()
                changed = True
        for kw in ("const ", "volatile "):
            if s.startswith(kw):
                s = s[len(kw):].strip()
                changed = True
        for kw in (" const", " volatile"):
            if s.endswith(kw) and not s.endswith("* const") and not s.endswith("* volatile"):
                s = s[: -len(kw)].strip()
                changed = True
    return s


def join(prefix: str, name: str) -> str:
    if not prefix:
        return name
    if not name:
        return prefix
    if prefix.endswith("_"):
        return prefix + name
    return prefix + "_" + name


def short(name: str) -> str:
    return name.split("::")[-1].strip()


def empty_shape() -> dict[str, Any]:
    return {"fixed": [], "dyn": [], "alts": None, "unknown": [], "stop": None}


def has_float(shape: dict[str, Any]) -> bool:
    if shape["fixed"] or shape["dyn"]:
        return True
    if shape["alts"]:
        return any(has_float(a) for a in shape["alts"].values())
    return False


class Solver:
    def __init__(self, types: list[dict[str, Any]], classes: dict[str, Any]) -> None:
        self.records: dict[str, dict[str, Any]] = {}
        self.aliases: dict[str, str] = {}
        self.enums: set[str] = set()
        for t in types:
            qn = norm(str(t.get("qualified_name", "")))
            nm = str(t.get("name", ""))
            kind = t.get("kind")
            if kind in ("struct", "class", "union"):
                for key in (qn, nm):
                    if key and (key not in self.records or ("fields" in t and "fields" not in self.records[key])):
                        self.records[key] = t
            elif kind == "using":
                und = t.get("underlying")
                if und:
                    for key in (qn, nm):
                        self.aliases.setdefault(key, str(und))
            elif kind == "enum":
                self.enums.add(qn)
                self.enums.add(nm)
        self.opaque = set(classes.get("opaque_context_types", []))
        self.floats = set(classes.get("floating_types", [])) | FLOATS
        self.containers = tuple(classes.get("container_templates", list(DYNAMIC_CONTAINERS))) + DYNAMIC_CONTAINERS

    def _lookup(self, table: dict[str, Any], name: str) -> Any:
        s = name.strip()
        cands = [s]
        if s.startswith("nscad::kernel::"):
            cands.append(s[len("nscad::kernel::"):])
        elif "::" not in s:
            cands.append("nscad::kernel::" + s)
        for c in cands:
            if c in table:
                return table[c]
        return None

    def is_opaque(self, name: str) -> bool:
        s = strip_cv_ref(name)
        return s in self.opaque or short(s) in self.opaque

    # -- public -----------------------------------------------------------
    def resolve(self, ptype: str) -> dict[str, Any]:
        sh = self._shape(ptype, frozenset())
        if sh["stop"] == "opaque_context":
            return {"kind": "opaque_context", "type": ptype}
        if sh["stop"] == "unknown" and not has_float(sh):
            return {"kind": "unknown", "type": ptype}
        if not has_float(sh):
            if sh["unknown"]:
                return {"kind": "unknown", "type": ptype, "detail": sh["unknown"]}
            return {"kind": "no_floating", "type": ptype}
        base = {"leaves": sh["fixed"], "dyn": sh["dyn"], "unknown_fields": sh["unknown"]}
        if sh["alts"] is not None:
            base["kind"] = "variant"
            base["alternatives"] = sh["alts"]
        elif sh["dyn"]:
            base["kind"] = "container"
        elif strip_cv_ref(ptype).replace(" *", "").strip() in self.floats or self._is_scalar(ptype):
            base["kind"] = "scalar"
        else:
            base["kind"] = "leaves"
        return base

    def _is_scalar(self, ptype: str) -> bool:
        s = strip_cv_ref(ptype)
        while s.endswith("*") or s.endswith("* const"):
            s = strip_cv_ref(re.sub(r"\*\s*(const)?$", "", s))
        for _ in range(8):
            und = self._lookup(self.aliases, s)
            tp = template_parts(s)
            if und is not None:
                s = strip_cv_ref(und)
            elif tp is not None and tp[0] == "std::optional" and tp[1]:
                s = strip_cv_ref(tp[1][0])
            else:
                break
        return s in self.floats

    # -- recursion --------------------------------------------------------
    def _shape(self, ptype: str, visited: frozenset[str]) -> dict[str, Any]:
        out = empty_shape()
        s = strip_cv_ref(ptype)
        # pointers: strip every pointer level, stop on opaque context or char/void
        while True:
            m = re.match(r"^(.*?)\s*\*\s*(const|volatile)?$", s)
            if not m or not m.group(1).strip():
                break
            s = strip_cv_ref(m.group(1))
            if self.is_opaque(s):
                out["stop"] = "opaque_context"
                return out
            if s in ("char", "void"):
                return out
        if self.is_opaque(s):
            out["stop"] = "opaque_context"
            return out
        for _ in range(8):
            und = self._lookup(self.aliases, s)
            if und is None:
                break
            s = strip_cv_ref(und)
        if s in self.floats:
            out["fixed"] = ["val"]
            out["scalar"] = True
            return out
        if s in NON_FLOAT_BUILTINS or s in STRING_LIKE or s in self.enums or short(s) in self.enums:
            return out
        tp = template_parts(s)
        if tp is not None:
            head, args = tp
            if head == "std::optional" and args:
                return self._shape(args[0], visited)
            if head == "std::array":
                if len(args) < 2 or not re.fullmatch(r"[0-9]+", args[1]):
                    out["unknown"].append(s)
                    return out
                for i in range(int(args[1])):
                    sub = self._shape(args[0], visited)
                    if sub["stop"] == "opaque_context":
                        continue
                    out["fixed"] += [join(str(i), x) if x != "val" else str(i) for x in sub["fixed"]]
                    for d in sub["dyn"]:
                        out["dyn"].append({"path": join(str(i), d["path"]), "elem": d["elem"]})
                    out["unknown"] += sub["unknown"]
                return out
            if head in self.containers and args:
                elem = self._shape(args[0], visited)
                if elem["stop"] == "opaque_context":
                    return out
                if has_float(elem) or elem["unknown"]:
                    out["dyn"].append({"path": "", "elem": elem})
                    out["unknown"] += elem["unknown"]
                return out
            if head == "std::variant":
                alts: dict[str, Any] = {}
                for a in args:
                    alts[short(strip_cv_ref(a))] = self._shape(a, visited)
                out["alts"] = alts
                return out
            if head.startswith(OPAQUE_TEMPLATE_PREFIXES) or head == "std::pair":
                if head == "std::pair":
                    for i, a in enumerate(args):
                        sub = self._shape(a, visited)
                        nm = ("first", "second")[i] if i < 2 else str(i)
                        out["fixed"] += [join(nm, x) if x != "val" else nm for x in sub["fixed"]]
                        for d in sub["dyn"]:
                            out["dyn"].append({"path": join(nm, d["path"]), "elem": d["elem"]})
                    return out
                out["unknown"].append(s)
                return out
            out["unknown"].append(s)
            return out
        rec = self._lookup(self.records, s)
        if rec is None:
            out["unknown"].append(s)
            return out
        qn = str(rec.get("qualified_name", s))
        if qn in visited:
            return out
        vis = visited | {qn}
        for f in rec.get("fields", []) or []:
            fname = str(f.get("name", ""))
            sub = self._shape(str(f.get("type", "")), vis)
            if sub["stop"] == "opaque_context":
                continue
            for x in sub["fixed"]:
                out["fixed"].append(join(fname, x) if x != "val" else fname)
            for d in sub["dyn"]:
                out["dyn"].append({"path": join(fname, d["path"]), "elem": d["elem"]})
            if sub["alts"] is not None:
                if out["alts"] is None:
                    out["alts"] = {}
                for an, ash in sub["alts"].items():
                    out["alts"][an] = ash
            out["unknown"] += [fname + ": " + u for u in sub["unknown"]]
        return out


def _expand_dyn(dyn: list[dict[str, Any]], counts: dict[str, int], default_n: int | None,
                problems: list[str], where: str) -> list[str]:
    leaves: list[str] = []
    multi = len(dyn) > 1
    for d in dyn:
        path = d["path"]
        n = None
        if path and (path + "_in_n") in counts:
            n = counts[path + "_in_n"]
        elif not multi and "in_n" in counts:
            n = counts["in_n"]
        elif default_n is not None and not multi:
            n = default_n
        if n is None:
            key = (path + "_in_n") if (multi and path) else "in_n"
            problems.append(f"{where}: missing {key}=<N> (N >= 1) for dynamic container {path or '<parameter>'}")
            continue
        for i in range(n):
            base = join(path, f"i{i}")
            leaves += canonical_leaves(d["elem"], counts, problems, where, prefix=base)
    return leaves


def canonical_leaves(shape: dict[str, Any], counts: dict[str, int], problems: list[str], where: str,
                     prefix: str = "") -> list[str]:
    """Fixed leaves plus expanded dynamic parts of a shape, prefixed."""
    out: list[str] = []
    for x in shape["fixed"]:
        if prefix:
            out.append(prefix if x == "val" else join(prefix, x))
        else:
            out.append(x)
    out += _expand_dyn(shape["dyn"], counts, None, problems, where)
    if prefix:
        # dynamic leaves of nested elements already carry their own path; prefix them
        k = len(shape["fixed"])
        out = out[:k] + [join(prefix, y) for y in out[k:]]
    return out
