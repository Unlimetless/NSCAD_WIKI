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
ACT_ID_RE = re.compile(r"(?<!PROPOSED:)ACT-[A-Z0-9]+(?:-[A-Z0-9]+)*-[0-9]+")
PROPOSED_ACT_RE = re.compile(r"PROPOSED:(ACT-[A-Z0-9]+(?:-[A-Z0-9]+)*-[0-9]+)")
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


def _names_in_span(ffuncs: list[dict[str, Any]], start: int, end: int) -> set[str] | None:
    """qualified_names of the functions covering [start, end]; None if start is before the first function."""
    owner = None
    for f in ffuncs:
        if int(f.get("line", 0)) <= start:
            owner = f
        else:
            break
    if owner is None:
        return None
    names = {str(owner.get("qualified_name", ""))}
    for f in ffuncs:
        if start < int(f.get("line", 0)) <= end:
            names.add(str(f.get("qualified_name", "")))
    return names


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
    or a header) names no explicit family unit id.
    """
    shared = shared_files(units)
    if not shared:
        return None
    refs = _target_refs(it.target)
    if not refs:
        return None
    fam_units = [u for u in vertical_units(units) if is_scoped(u)]
    fam_ids = [str(u.get("id")) for u in fam_units]
    family_cards = {str(u.get("card", "")) for u in fam_units}
    headers = {f for u in vertical_units(units) if str(u.get("card", "")) in family_cards
               for f in u.get("files", []) if str(f).endswith(HEADER_SUFFIXES)}
    touched = False
    names_by_file: dict[str, set[str]] = {}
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
            got = _names_in_span(_file_functions(funcs, rel), start, end or start)
            if got is None:
                unresolved.append(f"{rel}:{start}")
            else:
                names_by_file.setdefault(rel, set()).update(got)
        elif path.endswith(HEADER_SUFFIXES) or any(ref_matches(path, h) for h in headers):
            touched = True
            unresolved.append(path)
    if not touched:
        return None
    owners: set[str] = set()
    for rel, names in names_by_file.items():
        for u in fam_units:
            if rel in u.get("files", []) and names & set(u.get("functions", [])):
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
            if inc is not None and "ID" in header:
                j = i + 2
                while j < len(lines) and lines[j].strip().startswith("|"):
                    cells = split_cells(lines[j])
                    if (len(cells) == len(header) and unbt(cells[inc]).lower().startswith("yes")
                            and not PROPOSED_ACT_RE.search(cells[header.index("ID")])):
                        m = ACT_ID_RE.search(cells[header.index("ID")])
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

