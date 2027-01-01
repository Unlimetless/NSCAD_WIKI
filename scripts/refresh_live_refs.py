#!/usr/bin/env python3
"""
Deterministic live nscad/<path>:<line>[-<end>] reference refresher (0 tokens).

Updates shifted live nscad line references in hand-written markdown sections after a
nscad/ commit advances, using exact `git diff -U0 <from_sha>..<to_sha>` hunk mapping
plus byte-for-byte line-content verification.

Scope (manual sections only; never touches nscad/, audits/, or actions/):
  - lessons.md: body outside frontmatter and fenced code blocks, plus frontmatter
    `source_commit` updated from its recorded value to --to-sha.
  - wiki/sources/mod-*.md: lines strictly after `<!-- AUTO-GENERATED:END -->`,
    skipping `## Approved Audits` and fenced code blocks.
  - wiki/entities/*.md: lines strictly after `<!-- AUTO-GENERATED:END -->` (never
    frontmatter description or AUTO-GENERATED blocks), skipping fenced code blocks.
  - wiki/concepts/*.md: body lines after frontmatter, skipping any AUTO-GENERATED
    block and fenced code blocks.

Pages whose YAML frontmatter declares `human_approved: true` are never modified.

Fail-closed slice rule:
  - A reference [start, end] is shifted only when it does not overlap any edited hunk
    (and has no insertion strictly inside [start, end]) AND the exact lines at
    <from_sha>:[start..end] equal <to_sha>:[new_start..new_end] byte-for-byte.
  - Any overlap or byte mismatch aborts the run (exit 1) without writing any file.

--from-sha policy:
  - lessons.md always uses its own frontmatter `source_commit` as its base commit
    (so skipped refreshes are caught automatically).
  - wiki/ files always use the explicit --from-sha batch commit (never reading
    concept frontmatter `source_commit`).

Usage:
  python3 scripts/refresh_live_refs.py --from-sha <old> [--to-sha <new>]
      [--root DIR] [--dry-run] [--check]

Exit codes: 0 ok, 1 refused (conflict or --check drift), 2 usage error.
"""

from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
from pathlib import Path
from typing import Any

sys.path.insert(0, str(Path(__file__).resolve().parent))

import nscad_wiki_lib as lib  # noqa: E402


AUTO_START = "<!-- AUTO-GENERATED:START -->"
AUTO_END = "<!-- AUTO-GENERATED:END -->"
LIVE_REFS_COMMIT_RE = re.compile(r"^<!-- LIVE-REFS-COMMIT:\s*([0-9a-f]{7,40})\s*-->$")
NSCAD_REF_RE = re.compile(
    r"\bnscad/([A-Za-z0-9_./-]+\.(?:hpp|h|cpp|c|cc|txt|md|cmake|sh)):(\d+)(?:-(\d+))?\b"
)
EXACT_NSCAD_REF_RE = re.compile(
    r"^nscad/([A-Za-z0-9_./-]+\.(?:hpp|h|cpp|c|cc|txt|md|cmake|sh)):(\d+)(?:-(\d+))?$"
)
PINNED_OVERRIDE_PAIR: tuple[str, str] = ("6f68c58", "002b303")
HUNK_RE = re.compile(r"^@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@")
SOURCE_COMMIT_FM_RE = re.compile(r'^(source_commit:\s*")([^"]*)(")\s*$')
HUMAN_APPROVED_TRUE_RE = re.compile(r"^human_approved:\s*true\s*$", re.I)


class Refused(Exception):
    pass


def _git(root: Path, *args: str) -> tuple[int, str]:
    proc = subprocess.run(
        ["git", "-C", str(root), *args],
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
        errors="replace",
    )
    return proc.returncode, proc.stdout


def _resolve_short_sha(root: Path, ref: str) -> str:
    rc, out = _git(root, "rev-parse", "--short", ref)
    if rc != 0 or not out.strip():
        raise Refused(f"cannot resolve git commit {ref!r}")
    return out.strip()


def _parse_frontmatter(lines: list[str]) -> tuple[int, dict[str, str]]:
    """Return (body_start_idx_0based, key->raw_val_stripped) for YAML frontmatter."""
    if not lines or lines[0].strip() != "---":
        return 0, {}
    for i in range(1, len(lines)):
        if lines[i].strip() == "---":
            fm: dict[str, str] = {}
            for ln in lines[1:i]:
                if ":" in ln and not ln.lstrip().startswith("#"):
                    k, v = ln.split(":", 1)
                    fm[k.strip()] = v.strip().strip('"').strip("'")
            return i + 1, fm
    raise Refused("unclosed YAML frontmatter")


def _parse_hunks(diff_text: str) -> list[tuple[int, int, int, int]]:
    hunks: list[tuple[int, int, int, int]] = []
    for ln in diff_text.splitlines():
        m = HUNK_RE.match(ln)
        if not m:
            continue
        old_s = int(m.group(1))
        old_c = int(m.group(2)) if m.group(2) is not None else 1
        new_s = int(m.group(3))
        new_c = int(m.group(4)) if m.group(4) is not None else 1
        hunks.append((old_s, old_c, new_s, new_c))
    return hunks


class DiffMapper:
    def __init__(self, root: Path) -> None:
        self.root = root
        self._hunk_cache: dict[tuple[str, str, str], list[tuple[int, int, int, int]]] = {}
        self._file_cache: dict[tuple[str, str], list[str] | None] = {}

    def file_lines(self, sha: str, rel_nscad: str) -> list[str] | None:
        key = (sha, rel_nscad)
        if key not in self._file_cache:
            rc, out = _git(self.root, "show", f"{sha}:{rel_nscad}")
            self._file_cache[key] = out.splitlines() if rc == 0 else None
        return self._file_cache[key]

    def hunks(self, from_sha: str, to_sha: str, rel_nscad: str) -> list[tuple[int, int, int, int]]:
        key = (from_sha, to_sha, rel_nscad)
        if key not in self._hunk_cache:
            if lib.same_commit(from_sha, to_sha):
                self._hunk_cache[key] = []
            else:
                rc, out = _git(self.root, "diff", "-U0", f"{from_sha}..{to_sha}", "--", rel_nscad)
                if rc != 0:
                    raise Refused(f"git diff {from_sha}..{to_sha} -- {rel_nscad} failed")
                self._hunk_cache[key] = _parse_hunks(out)
        return self._hunk_cache[key]

    def map_slice(
        self, from_sha: str, to_sha: str, rel_nscad: str, start: int, end: int
    ) -> tuple[int, int] | str:
        """Map [start, end] from from_sha to to_sha. Returns (new_s, new_e) or an error reason."""
        if lib.same_commit(from_sha, to_sha):
            return (start, end)
        hunks = self.hunks(from_sha, to_sha, rel_nscad)
        if not hunks:
            return (start, end)
        old_lines = self.file_lines(from_sha, rel_nscad)
        new_lines = self.file_lines(to_sha, rel_nscad)
        if old_lines is None:
            return f"missing in {from_sha}"
        if new_lines is None:
            return f"missing in {to_sha}"
        if start < 1 or end < start or end > len(old_lines):
            return f"out of range in {from_sha} (1..{len(old_lines)})"

        delta = 0
        for old_s, old_c, new_s, new_c in hunks:
            if old_c == 0:
                # Pure insertion after old_s (or before line 1 if old_s == 0)
                if start > old_s:
                    delta += new_c
                elif end <= old_s:
                    continue
                else:
                    return (
                        f"insertion hunk @@ -{old_s},0 +{new_s},{new_c} @@ falls strictly inside "
                        f"{rel_nscad}:{start}-{end}"
                    )
            else:
                h_start = old_s
                h_end = old_s + old_c - 1
                if end < h_start:
                    continue
                if start > h_end:
                    delta += new_c - old_c
                else:
                    return (
                        f"overlaps edited hunk @@ -{old_s},{old_c} +{new_s},{new_c} @@ "
                        f"at {rel_nscad}:{start}" + (f"-{end}" if end != start else "")
                    )

        new_start = start + delta
        new_end = end + delta
        if new_start < 1 or new_end > len(new_lines):
            return f"mapped range {new_start}-{new_end} out of bounds in {to_sha} (1..{len(new_lines)})"
        if old_lines[start - 1 : end] != new_lines[new_start - 1 : new_end]:
            return (
                f"byte-identity check failed between {from_sha}:{start}-{end} "
                f"and {to_sha}:{new_start}-{new_end}"
            )
        return (new_start, new_end)


def _manual_line_mask(rel: str, lines: list[str], body_start: int) -> list[bool]:
    """Return per-line bool mask of lines eligible for live-ref refresh (manual sections only)."""
    n = len(lines)
    mask = [False] * n
    is_lessons = rel == "lessons.md"
    is_source_card = rel.startswith("wiki/sources/")
    is_entity = rel.startswith("wiki/entities/")
    is_concept = rel.startswith("wiki/concepts/")

    if not (is_lessons or is_source_card or is_entity or is_concept):
        return mask

    has_auto_end = any(ln.strip() == AUTO_END for ln in lines)
    if (is_source_card or is_entity) and not has_auto_end:
        # Generated cards/entities without AUTO-GENERATED:END have no separated manual tail.
        return mask

    in_fence = False
    in_auto = False
    seen_auto_end = not (is_source_card or is_entity)
    in_approved_audits = False

    for idx in range(body_start, n):
        s = lines[idx].strip()
        if s.startswith("```"):
            in_fence = not in_fence
            continue
        if in_fence:
            continue
        if s == AUTO_START:
            in_auto = True
            continue
        if s == AUTO_END:
            in_auto = False
            seen_auto_end = True
            continue
        if in_auto or not seen_auto_end:
            continue
        if is_source_card and s.startswith("## "):
            in_approved_audits = s == lib.CARD_HEADING
            continue
        if in_approved_audits:
            continue
        mask[idx] = True
    return mask


def collect_target_files(root: Path) -> list[Path]:
    targets: list[Path] = []
    lessons = root / "lessons.md"
    if lessons.is_file():
        targets.append(lessons)
    for sub in ("wiki/sources", "wiki/entities", "wiki/concepts"):
        d = root / sub
        if not d.is_dir():
            continue
        for p in sorted(d.glob("*.md")):
            if p.name == "index.md":
                continue
            targets.append(p)
    return targets


def _find_live_refs_marker(lines: list[str], body_start: int) -> tuple[int | None, str | None]:
    """Return (0-based line index, sha) of an existing <!-- LIVE-REFS-COMMIT: <sha> --> marker."""
    for idx in range(body_start, len(lines)):
        m = LIVE_REFS_COMMIT_RE.match(lines[idx].strip())
        if m:
            return idx, m.group(1)
    return None, None


def _upsert_live_refs_marker(lines: list[str], body_start: int, to_short: str) -> list[str]:
    """Update existing <!-- LIVE-REFS-COMMIT: ... --> marker or insert it right after AUTO-GENERATED:END / frontmatter."""
    marker_line = f"<!-- LIVE-REFS-COMMIT: {to_short} -->"
    marker_idx, _ = _find_live_refs_marker(lines, body_start)
    out = list(lines)
    if marker_idx is not None:
        out[marker_idx] = marker_line
        return out
    auto_end_idx = next((i for i in range(body_start, len(out)) if out[i].strip() == AUTO_END), None)
    if auto_end_idx is not None:
        insert_at = auto_end_idx + 1
        while insert_at < len(out) and out[insert_at].strip() == "":
            insert_at += 1
        out.insert(insert_at, marker_line)
        return out
    insert_at = body_start
    while insert_at < len(out) and out[insert_at].strip() == "":
        insert_at += 1
    out.insert(insert_at, marker_line)
    return out


def _load_override_map(
    root: Path,
    override_path: Path,
    from_short: str,
    to_short: str,
) -> dict[str, list[str]]:
    """Load and validate a pair-pinned conflict override map (fail-closed)."""
    pin_from, pin_to = PINNED_OVERRIDE_PAIR
    if not (lib.same_commit(from_short, pin_from) and lib.same_commit(to_short, pin_to)):
        raise Refused(
            f"--override-map is pinned to {pin_from}..{pin_to}, got {from_short}..{to_short}"
        )
    if not override_path.is_file():
        raise Refused(f"override map not found: {override_path}")
    raw = json.loads(override_path.read_text(encoding="utf-8"))
    if not isinstance(raw, dict):
        raise Refused("override map must be a JSON object")
    m_from = str(raw.get("from_sha", "")).strip()
    m_to = str(raw.get("to_sha", "")).strip()
    if not (lib.same_commit(m_from, from_short) and lib.same_commit(m_to, to_short)):
        raise Refused(
            f"override map commit pair {m_from!r}..{m_to!r} does not match {from_short}..{to_short}"
        )
    raw_entries = raw.get("overrides")
    if not isinstance(raw_entries, dict) or not raw_entries:
        raise Refused("override map 'overrides' must be a non-empty JSON object")
    line_counts: dict[str, int] = {}
    out: dict[str, list[str]] = {}
    for old_ref, new_val in raw_entries.items():
        if not isinstance(old_ref, str) or not EXACT_NSCAD_REF_RE.match(old_ref):
            raise Refused(f"invalid override key: {old_ref!r}")
        if isinstance(new_val, str):
            targets = [new_val]
        elif isinstance(new_val, list) and new_val and all(isinstance(x, str) for x in new_val):
            targets = list(new_val)
        else:
            raise Refused(f"override value for {old_ref!r} must be a ref string or non-empty list of ref strings")
        for tgt in targets:
            tm = EXACT_NSCAD_REF_RE.match(tgt)
            if not tm:
                raise Refused(f"invalid override target {tgt!r} for {old_ref!r}")
            rel_nscad = "nscad/" + tm.group(1)
            s = int(tm.group(2))
            e = int(tm.group(3)) if tm.group(3) else s
            if rel_nscad not in line_counts:
                fp = root / rel_nscad
                if not fp.is_file():
                    raise Refused(f"override target file not found on disk: {rel_nscad}")
                line_counts[rel_nscad] = len(fp.read_text(encoding="utf-8", errors="replace").splitlines())
            total = line_counts[rel_nscad]
            if s < 1 or e < s or e > total:
                raise Refused(f"override target {tgt!r} out of range on disk (1..{total})")
        out[old_ref] = targets
    return out


def refresh_repo(
    root: Path,
    from_sha: str,
    to_sha: str,
    dry_run: bool = False,
    check_only: bool = False,
    override_map_path: Path | None = None,
) -> tuple[list[str], list[str], list[str]]:
    """Refresh manual live nscad/ refs. Returns (changes, conflicts, skipped_human)."""
    from_short = _resolve_short_sha(root, from_sha)
    to_short = _resolve_short_sha(root, to_sha)
    overrides: dict[str, list[str]] | None = None
    used_overrides: set[str] = set()
    if override_map_path is not None:
        overrides = _load_override_map(root, override_map_path, from_short, to_short)
    mapper = DiffMapper(root)

    pending_writes: dict[Path, str] = {}
    changes: list[str] = []
    conflicts: list[str] = []
    skipped_human: list[str] = []

    for path in collect_target_files(root):
        rel = path.relative_to(root).as_posix()
        orig_text = path.read_text(encoding="utf-8")
        trailing_nl = orig_text.endswith("\n")
        lines = orig_text.splitlines()
        body_start, fm = _parse_frontmatter(lines)

        if str(fm.get("human_approved", "")).lower() == "true":
            skipped_human.append(rel)
            continue

        marker_idx: int | None = None
        marker_sha: str | None = None
        if rel == "lessons.md":
            les_from = fm.get("source_commit", "").strip()
            if not les_from:
                conflicts.append("lessons.md: missing frontmatter 'source_commit'")
                continue
            file_from = _resolve_short_sha(root, les_from)
        else:
            marker_idx, marker_sha = _find_live_refs_marker(lines, body_start)
            file_from = _resolve_short_sha(root, marker_sha) if marker_sha else from_short

        if lib.same_commit(file_from, to_short):
            continue

        mask = _manual_line_mask(rel, lines, body_start)
        new_lines = list(lines)
        file_changed = False
        ref_shifted = False

        # Update lessons.md frontmatter source_commit when advancing
        if rel == "lessons.md" and not lib.same_commit(file_from, to_short):
            for idx in range(1, body_start - 1):
                m_sc = SOURCE_COMMIT_FM_RE.match(new_lines[idx])
                if m_sc:
                    old_sc = m_sc.group(2)
                    if old_sc != to_short:
                        new_lines[idx] = f"{m_sc.group(1)}{to_short}{m_sc.group(3)}"
                        changes.append(f"{rel}:{idx + 1}: source_commit {old_sc} -> {to_short}")
                        file_changed = True
                    break

        for idx, eligible in enumerate(mask):
            if not eligible:
                continue
            line = new_lines[idx]
            matches = list(NSCAD_REF_RE.finditer(line))
            if not matches:
                continue
            out_parts: list[str] = []
            pos = 0
            line_changed = False
            for m in matches:
                rel_nscad = "nscad/" + m.group(1)
                s = int(m.group(2))
                e = int(m.group(3)) if m.group(3) else s
                res = mapper.map_slice(file_from, to_short, rel_nscad, s, e)
                if isinstance(res, str):
                    old_ref = m.group(0)
                    if overrides is not None and old_ref in overrides:
                        used_overrides.add(old_ref)
                        targets = overrides[old_ref]
                        in_backticks = (
                            m.start() > 0
                            and m.end() < len(line)
                            and line[m.start() - 1] == "`"
                            and line[m.end()] == "`"
                        )
                        sep = "`, `" if in_backticks else ", "
                        repl = sep.join(targets)
                        changes.append(f"{rel}:{idx + 1}: {old_ref} -> {repl} (override)")
                        out_parts.append(line[pos : m.start()])
                        out_parts.append(repl)
                        pos = m.end()
                        line_changed = True
                        ref_shifted = True
                        continue
                    conflicts.append(
                        f"{rel}:{idx + 1}: {m.group(0)} ({file_from}..{to_short}): {res}"
                    )
                    out_parts.append(line[pos : m.end()])
                    pos = m.end()
                    continue
                ns, ne = res
                if (ns, ne) != (s, e):
                    repl = f"{rel_nscad}:{ns}" + (f"-{ne}" if m.group(3) is not None or ns != ne else "")
                    changes.append(f"{rel}:{idx + 1}: {m.group(0)} -> {repl}")
                    out_parts.append(line[pos : m.start()])
                    out_parts.append(repl)
                    pos = m.end()
                    line_changed = True
                    ref_shifted = True
                else:
                    out_parts.append(line[pos : m.end()])
                    pos = m.end()
            if line_changed:
                out_parts.append(line[pos:])
                new_lines[idx] = "".join(out_parts)
                file_changed = True

        # Record LIVE-REFS-COMMIT marker on wiki files whose manual refs shifted (or already carry a marker)
        # so re-running refresh_live_refs with the same --from-sha..--to-sha is strictly idempotent.
        if rel != "lessons.md" and (ref_shifted or marker_idx is not None):
            new_lines = _upsert_live_refs_marker(new_lines, body_start, to_short)
            file_changed = True

        if file_changed:
            new_text = "\n".join(new_lines) + ("\n" if trailing_nl else "")
            pending_writes[path] = new_text

    if conflicts:
        return changes, conflicts, skipped_human

    if overrides is not None:
        unused = sorted(set(overrides.keys()) - used_overrides)
        if unused:
            raise Refused(
                f"unused override-map entries ({len(unused)}): " + ", ".join(unused[:10])
            )

    if not dry_run and not check_only:
        for path, new_text in pending_writes.items():
            path.write_text(new_text, encoding="utf-8")

    return changes, conflicts, skipped_human


def main() -> int:
    ap = argparse.ArgumentParser(
        description="Deterministically refresh shifted live nscad/ line references in lessons.md and manual wiki sections."
    )
    ap.add_argument("--from-sha", required=True, help="Previous nscad commit short hash for wiki manual refs")
    ap.add_argument("--to-sha", help="Target nscad commit short hash (default: current nscad HEAD)")
    ap.add_argument("--override-map", metavar="JSON", help="Pair-pinned JSON map applied only to conflicting refs")
    ap.add_argument("--root", metavar="DIR", help="Repository root (default: parent of scripts/)")
    ap.add_argument("--dry-run", action="store_true", help="Print planned changes without writing")
    ap.add_argument("--check", action="store_true", help="Exit 1 if any refresh or conflict is pending")
    a = ap.parse_args()

    root = Path(a.root).resolve() if a.root else lib.DEFAULT_ROOT
    override_path = Path(a.override_map).resolve() if a.override_map else None
    try:
        to_sha = a.to_sha or lib.nscad_head(root)
        changes, conflicts, skipped = refresh_repo(
            root,
            a.from_sha,
            to_sha,
            dry_run=a.dry_run,
            check_only=a.check,
            override_map_path=override_path,
        )
    except Refused as exc:
        print(f"REFUSED: {exc}", file=sys.stderr)
        return 1
    except (ValueError, OSError) as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 2

    if conflicts:
        print(f"REFUSED: {len(conflicts)} conflict(s); nothing written:", file=sys.stderr)
        for c in conflicts:
            print("  " + c, file=sys.stderr)
        return 1

    mode = "DRY RUN" if a.dry_run else ("CHECK" if a.check else "DONE")
    print(f"refresh_live_refs ({mode}): {len(changes)} change(s)" + (f", {len(skipped)} human_approved skipped" if skipped else ""))
    for ch in changes:
        print("  " + ch)
    if a.check and changes:
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
