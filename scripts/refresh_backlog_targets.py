#!/usr/bin/env python3
"""
Deterministic single-row Target/Summary line refresher for OPEN rows in actions/backlog.md (0 tokens).

Updates only OPEN rows without hand-editing actions/backlog.md:
- refuses non-OPEN rows (APPROVED, FIXED, WONTFIX)
- requires the new Target cell to reference the exact same file path set as the old Target cell
- validates every nscad/<path>:<start>[-<end>] citation is in range on disk
- supports exact-once --summary-replace OLD=NEW substitutions for stale line citations in Summary
- stamps (refreshed <nscad_sha>) in Source (updating an existing stamp in place)
- enforces pure ASCII output and preserves ID, Kind, Status, and existing Source links unchanged.
Pure ASCII.
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import nscad_wiki_lib as lib  # noqa: E402


class Refused(Exception):
    pass


NSCAD_LINE_RE = re.compile(
    r"(nscad/[A-Za-z0-9_./+-]+):(\d+)(?:-(\d+))?"
)
BARE_RANGE_RE = re.compile(r"(?<![A-Za-z0-9_./-]):(\d+)(?:-(\d+))?(?![0-9])")
REFRESHED_RE = re.compile(r"\(refreshed\s+[0-9a-fA-F]{7,40}\)")


def _stamp_source_commit(source: str, sha: str) -> str:
    stamp = f"(refreshed {sha})"
    if REFRESHED_RE.search(source):
        return REFRESHED_RE.sub(stamp, source, count=1)
    return f"{source.rstrip()} {stamp}" if source.strip() else stamp


def _line_count(path: Path) -> int:
    return len(path.read_text(encoding="utf-8", errors="replace").splitlines())


def _validate_nscad_refs(root: Path, text: str, label: str) -> list[Path]:
    paths: list[Path] = []
    for m in NSCAD_LINE_RE.finditer(text.replace(lib.BT, " ")):
        rel = m.group(1)
        start = int(m.group(2))
        end = int(m.group(3)) if m.group(3) else start
        fp = root / rel
        if not fp.is_file():
            raise Refused(f"{label}: referenced file not found: {rel}")
        total = _line_count(fp)
        if start < 1 or end < start or end > total:
            raise Refused(
                f"{label}: line range {rel}:{start}"
                + (f"-{end}" if m.group(3) else "")
                + f" out of range (1..{total})"
            )
        if fp not in paths:
            paths.append(fp)
    return paths


def _validate_bare_ranges(text: str, target_paths: list[Path], label: str) -> None:
    if not target_paths:
        return
    max_lines = max(_line_count(p) for p in target_paths)
    # Strip explicit file:line refs first so only bare :line / :start-end remain.
    stripped = NSCAD_LINE_RE.sub("", text.replace(lib.BT, " "))
    stripped = re.sub(r"[A-Za-z0-9_./+-]+\.(?:hpp|h|cpp|c|cc|md):\d+(?:-\d+)?", "", stripped)
    for m in BARE_RANGE_RE.finditer(stripped):
        start = int(m.group(1))
        end = int(m.group(2)) if m.group(2) else start
        if start < 1 or end < start or end > max_lines:
            raise Refused(
                f"{label}: bare line range :{start}"
                + (f"-{end}" if m.group(2) else "")
                + f" out of range (1..{max_lines})"
            )


def _validate_test_basename_refs(root: Path, text: str, label: str) -> None:
    pat = re.compile(r"(?<![A-Za-z0-9_./-])([A-Za-z0-9_+-]+\.(?:cpp|hpp|h)):(\d+)(?:-(\d+))?")
    for m in pat.finditer(text.replace(lib.BT, " ")):
        name = m.group(1)
        start = int(m.group(2))
        end = int(m.group(3)) if m.group(3) else start
        matches = sorted((root / "nscad").rglob(name)) if (root / "nscad").is_dir() else []
        if len(matches) != 1:
            continue
        total = _line_count(matches[0])
        if start < 1 or end < start or end > total:
            raise Refused(
                f"{label}: line range {name}:{start}"
                + (f"-{end}" if m.group(3) else "")
                + f" out of range (1..{total})"
            )


def refresh_backlog_target(
    root: Path,
    act_id: str,
    new_target: str | None = None,
    summary_replaces: list[tuple[str, str]] | None = None,
    commit: str | None = None,
    dry_run: bool = False,
) -> tuple[bool, str]:
    if new_target is None and not summary_replaces and commit is None:
        raise Refused("provide --new-target, --summary-replace OLD=NEW, and/or --commit")

    bpath = root / "actions" / "backlog.md"
    if not bpath.is_file():
        raise Refused(f"{bpath} not found")
    orig_text = lib.read_text(bpath)
    bl = lib.Backlog(orig_text)
    row = bl.find(act_id)
    if row is None:
        raise Refused(f"backlog row {act_id!r} not found in actions/backlog.md")
    if row.status != "OPEN":
        raise Refused(
            f"{act_id}: status is {row.status!r}; refresh_backlog_targets only edits OPEN rows"
        )

    cells = lib.split_cells(bl.lines[row.line])
    if len(cells) != 6:
        raise Refused(f"{act_id}: expected 6 table cells, found {len(cells)}")

    old_target = cells[2]
    old_summary = cells[3]
    old_source = cells[4]
    updated_target = old_target
    updated_summary = old_summary
    updated_source = old_source

    if new_target is not None:
        if "|" in new_target or "\n" in new_target or "\r" in new_target:
            raise Refused(f"{act_id}: new target contains forbidden pipe or newline")
        old_files = lib.file_refs(old_target)
        new_files = lib.file_refs(new_target)
        if not new_files:
            raise Refused(f"{act_id}: new target contains no file references")
        if old_files != new_files:
            raise Refused(
                f"{act_id}: target file set must not change (old={old_files}, new={new_files})"
            )
        target_paths = _validate_nscad_refs(root, new_target, f"{act_id} target")
        _validate_bare_ranges(new_target, target_paths, f"{act_id} target")
        updated_target = new_target.strip()
    else:
        target_paths = _validate_nscad_refs(root, old_target, f"{act_id} target")

    for old_sub, new_sub in summary_replaces or []:
        if not old_sub:
            raise Refused(f"{act_id}: empty OLD string in --summary-replace")
        if "|" in new_sub or "\n" in new_sub or "\r" in new_sub:
            raise Refused(f"{act_id}: summary replacement contains forbidden pipe or newline")
        count = updated_summary.count(old_sub)
        if count == 0:
            if new_sub in updated_summary:
                continue
            raise Refused(f"{act_id}: summary does not contain {old_sub!r}")
        if count > 1:
            raise Refused(f"{act_id}: summary matched {count} occurrences of {old_sub!r}")
        _validate_nscad_refs(root, new_sub, f"{act_id} summary")
        _validate_bare_ranges(new_sub, target_paths, f"{act_id} summary")
        _validate_test_basename_refs(root, new_sub, f"{act_id} summary")
        updated_summary = updated_summary.replace(old_sub, new_sub, 1)

    stamp_sha = commit
    if stamp_sha is None and lib.is_git_root(root):
        stamp_sha = lib.nscad_head(root)
        if not stamp_sha:
            raise Refused(f"{act_id}: cannot resolve nscad HEAD commit via git log -1 -- nscad")
    if stamp_sha is not None:
        if not re.fullmatch(r"[0-9a-fA-F]{7,40}", stamp_sha):
            raise Refused(f"{act_id}: invalid nscad commit hash {stamp_sha!r}")
        if lib.is_git_root(root):
            rc_v, _ = lib.git(root, "rev-parse", "--verify", f"{stamp_sha}^{{commit}}")
            if rc_v != 0:
                raise Refused(f"{act_id}: commit {stamp_sha!r} does not exist in git")
        updated_source = _stamp_source_commit(old_source, stamp_sha.lower())

    if updated_target == old_target and updated_summary == old_summary and updated_source == old_source:
        return False, f"{act_id}: already up to date (line {row.line + 1})"

    cells[2] = updated_target
    cells[3] = updated_summary
    cells[4] = updated_source
    bl.lines[row.line] = lib.join_cells(cells)
    new_text = bl.text()
    probs = lib.ascii_problems(new_text.encode("utf-8"), "actions/backlog.md")
    if probs:
        raise Refused("non-ASCII output: " + lib.summarize(probs))

    if not dry_run:
        lib.write_text(bpath, new_text)
    parts: list[str] = []
    if updated_target != old_target:
        parts.append(f"target {old_target} -> {updated_target}")
    if updated_summary != old_summary:
        parts.append("summary line refs updated")
    if updated_source != old_source:
        parts.append(f"source stamped (refreshed {stamp_sha.lower()})")
    return True, f"{act_id}: " + "; ".join(parts) + f" (line {row.line + 1})"


def _parse_replace(spec: str) -> tuple[str, str]:
    if "=" not in spec:
        raise Refused(f"invalid --summary-replace {spec!r}; expected OLD=NEW")
    old_sub, new_sub = spec.split("=", 1)
    return old_sub, new_sub


def main() -> int:
    ap = argparse.ArgumentParser(
        description="Deterministically refresh Target/Summary line numbers on one OPEN backlog row."
    )
    ap.add_argument("--act-id", required=True, help="Exact ACT-... id in actions/backlog.md")
    ap.add_argument("--new-target", help="Replacement Target cell text (same file set as existing row)")
    ap.add_argument(
        "--summary-replace",
        action="append",
        default=[],
        metavar="OLD=NEW",
        help="Repeatable exact-once replacement inside the Summary cell",
    )
    ap.add_argument(
        "--commit",
        help="Explicit nscad commit hash to stamp as (refreshed <sha>) in Source (default: git nscad HEAD)",
    )
    ap.add_argument("--root", metavar="DIR", help="Repository root (default: parent of scripts/)")
    ap.add_argument("--dry-run", action="store_true", help="Print change without writing")
    args = ap.parse_args()

    root = Path(args.root).resolve() if args.root else lib.DEFAULT_ROOT
    try:
        replaces = [_parse_replace(s) for s in args.summary_replace]
        changed, msg = refresh_backlog_target(
            root,
            args.act_id,
            new_target=args.new_target,
            summary_replaces=replaces,
            commit=args.commit,
            dry_run=args.dry_run,
        )
    except Refused as exc:
        print(f"REFUSED: {exc}", file=sys.stderr)
        return 1
    except (OSError, ValueError) as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 2
    prefix = "DRY RUN: " if args.dry_run else ("UPDATED: " if changed else "UNCHANGED: ")
    print(prefix + msg)
    return 0


if __name__ == "__main__":
    sys.exit(main())
