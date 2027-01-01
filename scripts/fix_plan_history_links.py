#!/usr/bin/env python3
"""
Deterministic one-shot B1 migration for the 9 pinned historical
actions/plan-*-history/ folders (14 plan-v*.md files, 71 depth-1 relative
Markdown links -> depth-2 links resolvable directly in Obsidian and lint_wiki).

Pure ASCII. Never touches nscad/, audits/, or published plan body links.
Updates only:
  1. Depth-1 relative .md links outside fenced/inline code in the 14 pinned
     actions/plan-*-history/plan-v*.md files.
  2. Matching line-3 PLAN-SHA256 bindings in actions/plan-*-history/plan-review-v*.md.
  3. Matching ## Plan History sha256 tokens in actions/plan-<unit>-<N>.md.
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import evidence_check as evc  # noqa: E402
import nscad_wiki_lib as lib  # noqa: E402


class Refused(Exception):
    pass


# Frozen 9 historical plan-*-history folders and their 14 plan-v*.md files.
# Never extend this list; future plan-v2-schema plans forbid relative .md links.
PINNED_HISTORY_PLANS: dict[str, tuple[str, tuple[str, ...]]] = {
    "plan-ga-angle-clip-offset-1-history": (
        "plan-ga-angle-clip-offset-1.md",
        ("plan-v1.md",),
    ),
    "plan-ga-angle-clip-offset-2-history": (
        "plan-ga-angle-clip-offset-2.md",
        ("plan-v1.md",),
    ),
    "plan-ga-bulge-arc-1-history": (
        "plan-ga-bulge-arc-1.md",
        ("plan-v1.md", "plan-v2.md", "plan-v3.md"),
    ),
    "plan-ga-bulge-arc-2-history": (
        "plan-ga-bulge-arc-2.md",
        ("plan-v1.md",),
    ),
    "plan-ga-distance-intersect-1-history": (
        "plan-ga-distance-intersect-1.md",
        ("plan-v1.md", "plan-v2.md"),
    ),
    "plan-ga-distance-intersect-2-history": (
        "plan-ga-distance-intersect-2.md",
        ("plan-v1.md", "plan-v2.md"),
    ),
    "plan-ga-tessellate-curves-1-history": (
        "plan-ga-tessellate-curves-1.md",
        ("plan-v1.md",),
    ),
    "plan-ga-tessellate-curves-2-history": (
        "plan-ga-tessellate-curves-2.md",
        ("plan-v1.md", "plan-v2.md"),
    ),
    "plan-ga-tessellate-curves-3-history": (
        "plan-ga-tessellate-curves-3.md",
        ("plan-v1.md",),
    ),
}

MD_LINK_RE = re.compile(r"(?<!!)\[([^\]]+)\]\(([^)\n]+)\)")
FENCE_RE = re.compile(r"^\s*(`{3,}|~{3,})")


def _rewrite_target(raw_target: str) -> tuple[str, str | None]:
    """Rewrite one of the 5 depth-1 link patterns to depth-2.

    Returns (new_raw_target, pattern_kind_or_None).
    """
    stripped = raw_target.strip()
    if stripped.startswith(("http://", "https://", "mailto:", "#")):
        return raw_target, None
    if "#" in stripped:
        path_part, anchor = stripped.split("#", 1)
        anchor_suffix = "#" + anchor
    else:
        path_part, anchor_suffix = stripped, ""

    if path_part.startswith("../audits/"):
        return "../../audits/" + path_part[len("../audits/"):] + anchor_suffix, "../audits/"
    if path_part == "backlog.md":
        return "../backlog.md" + anchor_suffix, "backlog.md"
    if path_part.startswith("../wiki/"):
        return "../../wiki/" + path_part[len("../wiki/"):] + anchor_suffix, "../wiki/"
    if path_part == "../actions/backlog.md":
        return "../backlog.md" + anchor_suffix, "../actions/backlog.md"
    if path_part == "../lessons.md":
        return "../../lessons.md" + anchor_suffix, "../lessons.md"
    return raw_target, None


def _rewrite_line_outside_inline_code(
    line: str,
    plan_dir: Path,
    rel_label: str,
    lno: int,
    counts: dict[str, int],
) -> str:
    """Rewrite Markdown links in `line`, skipping inline backtick spans."""
    out_parts: list[str] = []
    pos = 0
    n = len(line)

    def _process_segment(seg: str) -> str:
        def _repl(m: re.Match[str]) -> str:
            label_txt = m.group(1)
            raw_tgt = m.group(2)
            new_tgt, kind = _rewrite_target(raw_tgt)
            check_tgt = new_tgt.strip()
            if not check_tgt.startswith(("http://", "https://", "mailto:", "#")):
                path_part = check_tgt.split("#", 1)[0].strip()
                if path_part.endswith(".md"):
                    resolved = (plan_dir / path_part).resolve()
                    if not resolved.is_file():
                        raise Refused(
                            f"{rel_label}:{lno}: link target {new_tgt!r} does not resolve from {plan_dir}"
                        )
            if kind is not None:
                counts[kind] = counts.get(kind, 0) + 1
                return f"[{label_txt}]({new_tgt})"
            return m.group(0)

        return MD_LINK_RE.sub(_repl, seg)

    while pos < n:
        bt_idx = line.find("`", pos)
        if bt_idx == -1:
            out_parts.append(_process_segment(line[pos:]))
            break
        # Process plain text before inline code span.
        if bt_idx > pos:
            out_parts.append(_process_segment(line[pos:bt_idx]))
        # Count opening backticks.
        tick_end = bt_idx
        while tick_end < n and line[tick_end] == "`":
            tick_end += 1
        ticks = line[bt_idx:tick_end]
        close_idx = line.find(ticks, tick_end)
        if close_idx == -1:
            # Unclosed backtick on this line: leave rest untouched to be safe.
            out_parts.append(line[bt_idx:])
            break
        span_end = close_idx + len(ticks)
        out_parts.append(line[bt_idx:span_end])
        pos = span_end

    return "".join(out_parts)


def rewrite_plan_text(
    text: str,
    plan_dir: Path,
    rel_label: str,
) -> tuple[str, dict[str, int]]:
    """Rewrite depth-1 relative .md links outside fenced/inline code blocks."""
    lines = text.splitlines(keepends=True)
    out_lines: list[str] = []
    counts: dict[str, int] = {}
    fence_char: str | None = None
    fence_len = 0

    for lno, raw_line in enumerate(lines, start=1):
        stripped_nl = raw_line.rstrip("\r\n")
        nl = raw_line[len(stripped_nl):]
        fm = FENCE_RE.match(stripped_nl)
        if fence_char is None:
            if fm:
                fence_char = fm.group(1)[0]
                fence_len = len(fm.group(1))
                out_lines.append(raw_line)
                continue
            new_body = _rewrite_line_outside_inline_code(
                stripped_nl, plan_dir, rel_label, lno, counts
            )
            out_lines.append(new_body + nl)
        else:
            if fm and fm.group(1)[0] == fence_char and len(fm.group(1)) >= fence_len:
                if stripped_nl.strip() == fm.group(1):
                    fence_char = None
                    fence_len = 0
            out_lines.append(raw_line)

    return "".join(out_lines), counts


def _update_review_sha(review_path: Path, plan_name: str, old_sha: str, new_sha: str) -> str:
    text = review_path.read_text(encoding="utf-8")
    lines = text.splitlines(keepends=True)
    non_empty_indices = [idx for idx, ln in enumerate(lines) if ln.strip()]
    if len(non_empty_indices) < 3:
        raise Refused(f"{review_path}: fewer than 3 non-empty header lines")
    pf_idx = non_empty_indices[1]
    sha_idx = non_empty_indices[2]
    pf_val = lines[pf_idx].strip()
    sha_val = lines[sha_idx].strip()
    if pf_val != f"PLAN-FILE: {plan_name}":
        raise Refused(f"{review_path}: expected 'PLAN-FILE: {plan_name}', got {pf_val!r}")
    if sha_val != f"PLAN-SHA256: {old_sha}":
        raise Refused(
            f"{review_path}: expected 'PLAN-SHA256: {old_sha}', got {sha_val!r}"
        )
    nl = lines[sha_idx][len(lines[sha_idx].rstrip("\r\n")):]
    lines[sha_idx] = f"PLAN-SHA256: {new_sha}{nl}"
    return "".join(lines)


def _update_published_plan_history_sha(
    pub_text: str,
    pub_label: str,
    hist_dir_name: str,
    plan_name: str,
    old_sha: str,
    new_sha: str,
) -> str:
    marker = "## Plan History"
    idx = pub_text.find(marker)
    if idx == -1:
        raise Refused(f"{pub_label}: missing '## Plan History' section")
    head = pub_text[:idx]
    tail = pub_text[idx:]
    old_token = f"[{plan_name}]({hist_dir_name}/{plan_name}) sha256 `{old_sha}`"
    new_token = f"[{plan_name}]({hist_dir_name}/{plan_name}) sha256 `{new_sha}`"
    hits = tail.count(old_token)
    if hits != 1:
        raise Refused(
            f"{pub_label}: expected 1 match for {old_token!r} under ## Plan History, found {hits}"
        )
    return head + tail.replace(old_token, new_token, 1)


def fix_plan_history_links(
    root: Path,
    dry_run: bool = False,
    require_all_pinned: bool = True,
) -> dict[str, object]:
    actions_dir = root / "actions"
    if not actions_dir.is_dir():
        raise Refused(f"{actions_dir} not found")

    found_dirs = sorted(
        p.name for p in actions_dir.iterdir()
        if p.is_dir() and p.name.startswith("plan-") and p.name.endswith("-history")
    )
    unexpected = [d for d in found_dirs if d not in PINNED_HISTORY_PLANS]
    if unexpected:
        raise Refused(
            "unexpected non-pinned history dir(s): " + ", ".join(unexpected)
        )
    if require_all_pinned:
        missing = [d for d in sorted(PINNED_HISTORY_PLANS) if d not in found_dirs]
        if missing:
            raise Refused("missing pinned history dir(s): " + ", ".join(missing))
    if not found_dirs:
        raise Refused("no pinned plan-*-history directories found")

    staged_writes: dict[Path, bytes] = {}
    total_counts: dict[str, int] = {}
    plans_changed = 0
    reviews_changed = 0
    published_changed = 0

    for hist_name in found_dirs:
        pub_name, expected_plans = PINNED_HISTORY_PLANS[hist_name]
        hist_dir = actions_dir / hist_name
        pub_path = actions_dir / pub_name
        if not pub_path.is_file():
            raise Refused(f"published plan actions/{pub_name} not found")

        actual_plans = tuple(
            sorted(p.name for p in hist_dir.iterdir() if p.is_file() and evc.PLAN_V_RE.match(p.name))
        )
        if require_all_pinned and actual_plans != expected_plans:
            raise Refused(
                f"actions/{hist_name}: expected plans {expected_plans}, found {actual_plans}"
            )
        if not actual_plans:
            raise Refused(f"actions/{hist_name}: no plan-vN.md files found")

        pub_text_orig = pub_path.read_text(encoding="utf-8")
        pub_text_curr = pub_text_orig
        pub_dirty = False

        for plan_name in actual_plans:
            m = evc.PLAN_V_RE.match(plan_name)
            assert m is not None
            ver = int(m.group(1))
            plan_path = hist_dir / plan_name
            review_path = hist_dir / f"plan-review-v{ver}.md"
            if not review_path.is_file():
                raise Refused(f"actions/{hist_name}/{review_path.name} not found")

            old_bytes = plan_path.read_bytes()
            old_sha = evc.sha256_bytes(old_bytes)
            old_text = old_bytes.decode("utf-8")
            rel_label = f"actions/{hist_name}/{plan_name}"

            new_text, file_counts = rewrite_plan_text(old_text, hist_dir, rel_label)
            if new_text == old_text:
                # Verify existing SHA still matches on idempotent re-run.
                _, _, rev_sha = evc.review_header(review_path)
                if rev_sha != old_sha:
                    raise Refused(
                        f"actions/{hist_name}/{review_path.name}: PLAN-SHA256 mismatch on unchanged {plan_name}"
                    )
                continue

            new_bytes = new_text.encode("utf-8")
            probs = lib.ascii_problems(new_bytes, rel_label)
            if probs:
                raise Refused("non-ASCII output: " + lib.summarize(probs))
            new_sha = evc.sha256_bytes(new_bytes)

            new_review_text = _update_review_sha(review_path, plan_name, old_sha, new_sha)
            new_review_bytes = new_review_text.encode("utf-8")
            rprobs = lib.ascii_problems(new_review_bytes, f"actions/{hist_name}/{review_path.name}")
            if rprobs:
                raise Refused("non-ASCII review output: " + lib.summarize(rprobs))

            pub_text_curr = _update_published_plan_history_sha(
                pub_text_curr, f"actions/{pub_name}", hist_name, plan_name, old_sha, new_sha
            )
            pub_dirty = True

            staged_writes[plan_path] = new_bytes
            staged_writes[review_path] = new_review_bytes
            plans_changed += 1
            reviews_changed += 1
            for k, v in file_counts.items():
                total_counts[k] = total_counts.get(k, 0) + v

        if pub_dirty:
            pub_bytes = pub_text_curr.encode("utf-8")
            pprobs = lib.ascii_problems(pub_bytes, f"actions/{pub_name}")
            if pprobs:
                raise Refused("non-ASCII published plan output: " + lib.summarize(pprobs))
            staged_writes[pub_path] = pub_bytes
            published_changed += 1

    total_links = sum(total_counts.values())
    if not dry_run and staged_writes:
        for path, data in staged_writes.items():
            path.write_bytes(data)
        # Post-write verification of PLAN-SHA256 across every touched history dir.
        for hist_name in found_dirs:
            _, vprobs = evc.plan_versions(actions_dir / hist_name)
            if vprobs:
                raise Refused(
                    f"post-write plan_versions failed on actions/{hist_name}: "
                    + lib.summarize(vprobs)
                )

    return {
        "dirs_checked": len(found_dirs),
        "plans_changed": plans_changed,
        "reviews_changed": reviews_changed,
        "published_changed": published_changed,
        "links_rewritten": total_links,
        "by_pattern": total_counts,
        "dry_run": dry_run,
    }


def main() -> int:
    ap = argparse.ArgumentParser(
        description="One-shot B1 migration: rewrite depth-1 relative .md links in the 9 pinned plan-*-history folders."
    )
    ap.add_argument("--root", metavar="DIR", help="Repository root (default: parent of scripts/)")
    ap.add_argument("--dry-run", action="store_true", help="Report planned rewrites without writing files")
    args = ap.parse_args()

    root = Path(args.root).resolve() if args.root else lib.DEFAULT_ROOT
    try:
        res = fix_plan_history_links(root, dry_run=args.dry_run, require_all_pinned=True)
    except Refused as exc:
        print(f"REFUSED: {exc}", file=sys.stderr)
        return 1
    except (OSError, ValueError) as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 2

    prefix = "DRY RUN: " if args.dry_run else ("UPDATED: " if res["links_rewritten"] else "UNCHANGED: ")
    by_pat = res["by_pattern"]
    detail = ", ".join(f"{k}={by_pat[k]}" for k in sorted(by_pat)) if by_pat else "none"
    print(
        f"{prefix}{res['links_rewritten']} link(s) across {res['plans_changed']} plan(s), "
        f"{res['reviews_changed']} review(s), {res['published_changed']} published plan(s) "
        f"({res['dirs_checked']} history dir(s); {detail})"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
