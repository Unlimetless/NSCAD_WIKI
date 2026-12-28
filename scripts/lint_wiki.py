#!/usr/bin/env python3
"""
Deterministic Google OKF + Graph + Mechanical Source Citation Linter.

Never silently fixes wiki pages; reports ERRORS and WARNINGS only.
Optionally updates the bounded `<!-- LINT-REPORT:START/END -->` block in
`open-questions.md` when invoked with `--sync-open-questions`.
"""

from __future__ import annotations

import argparse
import datetime
import hashlib
import json
import os
import re
import sys
from collections import defaultdict, deque
from pathlib import Path
from typing import Any

sys.path.insert(0, str(Path(__file__).resolve().parent))

import evidence_check as evc  # noqa: E402


ROOT_DIR = Path(__file__).resolve().parent.parent
NSCAD_DIR = (ROOT_DIR / "nscad").resolve()
WIKI_DIR = ROOT_DIR / "wiki"
INDEX_JSON = WIKI_DIR / "_generated" / "codebase_index.json"
OPEN_Q_PATH = ROOT_DIR / "open-questions.md"

REPORT_START = "<!-- LINT-REPORT:START -->"
REPORT_END = "<!-- LINT-REPORT:END -->"

REQUIRED_OKF_KEYS = ("type", "title", "description", "authored_by", "updated", "human_approved")


def collect_markdown_files(root: Path = ROOT_DIR) -> list[Path]:
    md_files: list[Path] = []
    for name in ("index.md", "overview.md", "log.md", "open-questions.md", "AGENTS.md", "lessons.md"):
        p = root / name
        if p.exists():
            md_files.append(p)
    for sub in ("wiki", "raw"):
        base = root / sub
        if not base.exists():
            continue
        for r, dirs, files in os.walk(base):
            dirs[:] = [d for d in sorted(dirs) if d != "_generated"]
            for f in sorted(files):
                if f.endswith(".md"):
                    md_files.append(Path(r) / f)
    return sorted(set(md_files))


def parse_yaml_frontmatter(text: str) -> tuple[dict[str, Any] | None, str | None]:
    """Parse minimal OKF YAML frontmatter. Returns (dict, parse_error)."""
    if not text.startswith("---"):
        return None, None
    lines = text.splitlines()
    end_idx = None
    for idx in range(1, len(lines)):
        if lines[idx].strip() == "---":
            end_idx = idx
            break
    if end_idx is None:
        return None, "Unclosed YAML frontmatter (missing closing '---')"

    fm: dict[str, Any] = {}
    for line in lines[1:end_idx]:
        s = line.strip()
        if not s or s.startswith("#"):
            continue
        if ":" not in line:
            return None, f"Invalid YAML line in frontmatter: {line!r}"
        k, v = line.split(":", 1)
        key = k.strip()
        val = v.strip()
        if val.startswith("[") and val.endswith("]"):
            inner = val[1:-1].strip()
            if not inner:
                fm[key] = []
            else:
                fm[key] = [x.strip().strip('"').strip("'") for x in inner.split(",") if x.strip()]
        elif val in ("true", "True"):
            fm[key] = True
        elif val in ("false", "False"):
            fm[key] = False
        else:
            fm[key] = val.strip('"').strip("'")
    return fm, None


def strip_fenced_and_inline_code(text: str, keep_inline: bool = False) -> str:
    def _blank(m: re.Match[str]) -> str:
        return "\n" * m.group(0).count("\n")

    cleaned = re.sub(r'```[\s\S]*?```', _blank, text)
    if not keep_inline:
        cleaned = re.sub(r'`[^`\n]+`', '', cleaned)
    return cleaned


def extract_links(rel_file: str, text: str) -> list[tuple[int, str, str]]:
    """Return list of (line_no, kind['md'|'wiki'], raw_target)."""
    cleaned = strip_fenced_and_inline_code(text, keep_inline=False)
    results: list[tuple[int, str, str]] = []
    md_re = re.compile(r'(?<!!)\[[^\]]+\]\(([^)\n]+)\)')
    wiki_re = re.compile(r'\[\[([^\[\]\n]+?)\]\]')

    for idx, line in enumerate(cleaned.splitlines(), start=1):
        for m in md_re.finditer(line):
            raw = m.group(1).strip()
            if raw.startswith(("http://", "https://", "mailto:", "#")):
                continue
            target = raw.split("#", 1)[0].strip()
            if target:
                results.append((idx, "md", target))
        for m in wiki_re.finditer(line):
            raw = m.group(1).strip()
            target = re.split(r'\\?\|', raw, maxsplit=1)[0].strip()
            target = target.split("#", 1)[0].strip()
            if target:
                results.append((idx, "wiki", target))
    return results


def plan_history_problems(root: Path, rel_dir: str) -> list[str]:
    """Static post-p3 checks (gate_phase.py) of one archived actions/plan-<unit>-<N>-history/ folder.

    Same rules as the gate: plan-vN.md / plan-review-vN.md versions and PLAN-SHA256 binding, evidence
    sets, Q1-Q3 evidence tags, new tests RED on base with Q5 code equal to the red-run overlay,
    PROPOSED:ACT- placement, review tags. No probe re-run (the gate did that before archiving).
    EV:SOURCE lines are checked at the commit named in the evidence headers (working tree if none)."""
    hdir = root / rel_dir
    versions, probs = evc.plan_versions(hdir)
    if not (hdir / "evidence").is_dir():
        probs.append("evidence/ folder missing")
    if versions:
        _, plan, review = versions[-1]
        ctx = evc.Ctx(root, hdir, prefixes=(rel_dir,))
        found, _ = evc.evidence_sets(ctx)
        commit = next((s.commit for s in found if s.commit), None)
        ctx = evc.Ctx(root, hdir, base_commit=commit, source_commit=commit, prefixes=(rel_dir,))
        _, set_probs = evc.evidence_sets(ctx)
        probs.extend(set_probs)
        text = plan.read_text(encoding="utf-8", errors="replace")
        probs.extend(evc.check_plan(ctx, text, plan.name)[1])
        probs.extend(evc.proposed_problems(text, plan.name))
        probs.extend(evc.check_review(ctx, review.read_text(encoding="utf-8", errors="replace"), review.name)[1])
        if evc.plan_schema.is_plan_v2_schema(text):
            for _, _, prev_rv in versions[:-1]:
                _, rfp = evc.plan_schema.validate_review_fixes_json(
                    hdir,
                    prev_rv.read_text(encoding="utf-8", errors="replace"),
                    prev_rv.name,
                )
                probs.extend(rfp)
    return [f"{rel_dir}: {x}" for x in probs]


def wiki_manual_claim_problems(root: Path, contents: dict[str, str]) -> list[str]:
    """Check manual ## Synthesis / ## Main Claims header citations outside AUTO-GENERATED blocks.

    Catches drifted header ranges in wiki/sources/, wiki/entities/, and wiki/concepts/
    that bleed into unrelated declarations or split doc comments mid-sentence.
    """
    probs: list[str] = []
    ctx = evc.Ctx(root, root, repo_evidence=True)
    cpp_cache: dict[tuple[str, bool], list[dict[str, Any]]] = {}
    auto_start = "<!-- AUTO-GENERATED:START -->"
    auto_end = "<!-- AUTO-GENERATED:END -->"
    hdr_ref_re = re.compile(r"\bnscad/(include/[A-Za-z0-9_./-]+\.(?:hpp|h)):(\d+)(?:-(\d+))?\b")

    for rel, text in sorted(contents.items()):
        if not rel.startswith(("wiki/sources/", "wiki/entities/", "wiki/concepts/")):
            continue
        lines = text.splitlines()
        has_auto_end = any(ln.strip() == auto_end for ln in lines)
        require_after_auto = rel.startswith(("wiki/sources/", "wiki/entities/")) and has_auto_end
        seen_auto_end = not require_after_auto
        in_auto = False
        in_fence = False
        in_approved_audits = False
        body_start = 0
        if lines and lines[0].strip() == "---":
            for i in range(1, len(lines)):
                if lines[i].strip() == "---":
                    body_start = i + 1
                    break

        for idx in range(body_start, len(lines)):
            ln = lines[idx]
            s = ln.strip()
            if s.startswith("```"):
                in_fence = not in_fence
                continue
            if in_fence:
                continue
            if s == auto_start:
                in_auto = True
                continue
            if s == auto_end:
                in_auto = False
                seen_auto_end = True
                continue
            if in_auto or not seen_auto_end:
                continue
            if rel.startswith("wiki/sources/") and s.startswith("## "):
                in_approved_audits = s == "## Approved Audits"
                continue
            if in_approved_audits or not s.startswith("- "):
                continue

            matches = list(hdr_ref_re.finditer(ln))
            if not matches:
                continue
            named = evc._entry_named_symbols(ln)
            named_low = {n.lower() for n in named}
            for m in matches:
                rel_nscad = "nscad/" + m.group(1)
                s_ln = int(m.group(2))
                e_ln = int(m.group(3)) if m.group(3) else s_ln
                flines = ctx.lines_of(root / rel_nscad)
                if not flines or s_ln < 1 or e_ln < s_ln or e_ln > len(flines):
                    continue
                decls = evc._cpp_funcs_for(root, rel_nscad, include_decls=True, cache=cpp_cache)
                hdr_fn_names = {d["short_name"] for d in decls}
                mentioned = {
                    fn
                    for fn in hdr_fn_names
                    if fn in named
                    or fn.lower() in named_low
                    or fn.replace(" ", "") in named
                    or fn.replace(" ", "").lower() in named_low
                }
                if not mentioned:
                    continue
                for hp in evc.header_slice_bleed_problems(flines, decls, s_ln, e_ln, mentioned):
                    disp = f"{rel_nscad}:{s_ln}" + (f"-{e_ln}" if e_ln != s_ln else "")
                    probs.append(f"{rel}:{idx + 1}: manual claim ref {disp} {hp}")
    return probs


def run_lint(max_age_days: int = 60, root: Path | None = None) -> dict[str, Any]:
    root_dir = root.resolve() if root is not None else ROOT_DIR
    nscad_dir = (root_dir / "nscad").resolve()
    wiki_dir = root_dir / "wiki"
    index_json = wiki_dir / "_generated" / "codebase_index.json"

    md_files = collect_markdown_files(root_dir)
    rel_map = {p.relative_to(root_dir).as_posix(): p for p in md_files}
    errors: list[str] = []
    warnings: list[str] = []

    frontmatters: dict[str, dict[str, Any] | None] = {}
    contents: dict[str, str] = {}
    stem_lookup: dict[str, list[str]] = defaultdict(list)

    for rel, path in sorted(rel_map.items()):
        text = path.read_text(encoding="utf-8", errors="replace")
        contents[rel] = text
        fm, parse_err = parse_yaml_frontmatter(text)
        frontmatters[rel] = fm
        stem_lookup[path.stem].append(rel)

        # 1. Reserved files rules
        if rel == "index.md":
            if parse_err:
                errors.append(f"[frontmatter-parseable] {rel}: {parse_err}")
            elif fm is None or not fm.get("okf_version"):
                errors.append("[root-index-okf-version] Root index.md must declare 'okf_version' in YAML frontmatter.")
            continue

        if rel.endswith("/index.md"):
            if fm is not None:
                errors.append(f"[sub-index-frontmatter] Subdirectory index '{rel}' must NOT carry YAML frontmatter.")
            continue

        if rel == "log.md":
            if fm is not None:
                errors.append("[log-reserved-format] Reserved file 'log.md' must NOT carry YAML frontmatter.")
            for lno, ln in enumerate(text.splitlines(), start=1):
                if ln.startswith("## ") and not re.match(r'^## \d{4}-\d{2}-\d{2}$', ln.strip()):
                    errors.append(f"[log-reserved-format] log.md:{lno} heading must be ISO 8601 '## YYYY-MM-DD' (got {ln.strip()!r}).")
            continue

        # 2. Non-reserved frontmatter validation
        if parse_err:
            errors.append(f"[frontmatter-parseable] {rel}: {parse_err}")
            continue
        if fm is None:
            errors.append(f"[frontmatter-present] Missing YAML frontmatter in {rel}")
            continue

        for req in REQUIRED_OKF_KEYS:
            if req not in fm:
                errors.append(f"[okf-required-fields] Missing '{req}' in {rel}")
            elif req == "human_approved":
                if not isinstance(fm[req], bool):
                    errors.append(f"[okf-required-fields] 'human_approved' must be boolean true/false in {rel}")
            elif not str(fm[req]).strip():
                errors.append(f"[okf-required-fields] Empty '{req}' in {rel}")

        if rel.startswith(("wiki/sources/", "wiki/entities/")):
            if not str(fm.get("resource", "")).strip():
                warnings.append(f"[missing-resource] Missing 'resource' field in {rel}")

    # 3. Links, orphans, reachability from index.md
    outbound: dict[str, set[str]] = defaultdict(set)
    inbound: dict[str, set[str]] = defaultdict(set)
    for rel, text in sorted(contents.items()):
        src_dir = (root_dir / rel).parent
        for lno, lkind, tgt in extract_links(rel, text):
            resolved_rel: str | None = None
            if lkind == "md":
                cand = (src_dir / tgt).resolve()
                try:
                    c_rel = cand.relative_to(root_dir.resolve()).as_posix()
                except ValueError:
                    c_rel = ""
                if c_rel and cand.exists():
                    # Directory links like ../sources/ resolve cleanly if dir exists
                    resolved_rel = c_rel
                else:
                    errors.append(f"[broken-links] Broken markdown link '({tgt})' at {rel}:{lno}")
            else:
                matches = stem_lookup.get(tgt, [])
                if not matches:
                    errors.append(f"[broken-links] Broken wikilink '[[{tgt}]]' at {rel}:{lno}")
                else:
                    resolved_rel = matches[0]

            if resolved_rel and resolved_rel in rel_map and resolved_rel != rel:
                outbound[rel].add(resolved_rel)
                inbound[resolved_rel].add(rel)

    wiki_pages = sorted(r for r in rel_map if r.startswith("wiki/"))
    orphans: list[str] = []
    for rel in wiki_pages:
        if len(inbound[rel]) == 0:
            orphans.append(rel)
            errors.append(f"[orphan-pages] Orphan wiki page (0 inbound links): {rel}")

    reachable: set[str] = set()
    if "index.md" in rel_map:
        q: deque[str] = deque(["index.md"])
        reachable.add("index.md")
        while q:
            cur = q.popleft()
            for nxt in outbound.get(cur, set()):
                if nxt not in reachable:
                    reachable.add(nxt)
                    q.append(nxt)
        for rel in wiki_pages:
            if rel not in reachable:
                errors.append(f"[index-reachability] Unreachable from index.md: {rel}")

    # 3b. Mechanical Obsidian graph connectivity check for audits/, actions/ and lessons.md markdown files
    artifact_mds: dict[str, Path] = {}
    for sub in ("audits", "actions"):
        base = root_dir / sub
        if not base.exists():
            continue
        for r, dirs, files in os.walk(base):
            dirs[:] = [d for d in sorted(dirs) if not d.startswith(".")]
            for f in sorted(files):
                if f.endswith(".md"):
                    ap = Path(r) / f
                    artifact_mds[ap.relative_to(root_dir).as_posix()] = ap

    lessons_path = root_dir / "lessons.md"
    if lessons_path.exists():
        artifact_mds["lessons.md"] = lessons_path

    if artifact_mds and "index.md" in rel_map:
        all_nodes = set(rel_map.keys()) | set(artifact_mds.keys())
        undirected: dict[str, set[str]] = defaultdict(set)
        for src_rel, targets in outbound.items():
            for dst_rel in targets:
                undirected[src_rel].add(dst_rel)
                undirected[dst_rel].add(src_rel)
        # Also collect edges from wiki/root files into audits/actions and between audits/actions
        for src_rel, text_src in sorted(contents.items()):
            src_dir = (root_dir / src_rel).parent
            for _, lkind, tgt in extract_links(src_rel, text_src):
                if lkind != "md":
                    continue
                cand = (src_dir / tgt).resolve()
                try:
                    c_rel = cand.relative_to(root_dir.resolve()).as_posix()
                except ValueError:
                    continue
                if c_rel in all_nodes and c_rel != src_rel:
                    undirected[src_rel].add(c_rel)
                    undirected[c_rel].add(src_rel)
        for art_rel, art_path in sorted(artifact_mds.items()):
            art_text = art_path.read_text(encoding="utf-8", errors="replace")
            art_dir = art_path.parent
            parts = art_rel.split("/")
            in_plan_history = (
                len(parts) >= 3
                and parts[0] == "actions"
                and parts[1].startswith("plan-")
                and parts[1].endswith("-history")
            )
            for lno, lkind, tgt in extract_links(art_rel, art_text):
                if lkind != "md":
                    continue
                cand = (art_dir / tgt).resolve()
                resolved = cand if cand.exists() else None
                if resolved is None and in_plan_history:
                    alt = (root_dir / "actions" / tgt).resolve()
                    if alt.exists():
                        resolved = alt
                try:
                    c_rel = resolved.relative_to(root_dir.resolve()).as_posix() if resolved is not None else ""
                except ValueError:
                    c_rel = ""
                if not c_rel:
                    if art_rel != "lessons.md":
                        errors.append(f"[broken-links] Broken markdown link '({tgt})' at {art_rel}:{lno}")
                    continue
                if c_rel in all_nodes and c_rel != art_rel:
                    undirected[art_rel].add(c_rel)
                    undirected[c_rel].add(art_rel)

        connected: set[str] = {"index.md"}
        aq: deque[str] = deque(["index.md"])
        while aq:
            cur = aq.popleft()
            for nxt in undirected.get(cur, set()):
                if nxt not in connected:
                    connected.add(nxt)
                    aq.append(nxt)
        def v2_audit_subartifact_owner(art_rel: str) -> str | None:
            parts = art_rel.split("/")
            if len(parts) < 4 or parts[0] != "audits":
                return None
            sub = parts[3:]
            if sub == ["na-justified.md"] or sub == ["wave1-summary.md"] or (len(sub) >= 2 and sub[0] == "passes"):
                owner = "/".join(parts[:3] + ["internal.md"])
                owner_path = root_dir / owner
                if owner_path.is_file():
                    owner_text = owner_path.read_text(encoding="utf-8", errors="replace")
                    if "Pass artifacts:" in owner_text:
                        return None
                return owner
            return None

        for art_rel in sorted(artifact_mds.keys()):
            if art_rel not in connected:
                owner = v2_audit_subartifact_owner(art_rel)
                if owner and owner in connected:
                    continue
                errors.append(
                    f"[artifact-orphan] Unconnected audits/actions file (floating in Obsidian graph): {art_rel}"
                )

    # 3c. lessons.md is the AI training corpus file and must be pure ASCII (0 bytes above 0x7F).
    # Link validity ([broken-links]) and nscad line references ([invalid-source-ref]) are checked
    # in sections 3 and 4 because lessons.md is part of collect_markdown_files().
    if lessons_path.exists():
        for lno, raw_line in enumerate(lessons_path.read_bytes().split(b"\n"), start=1):
            non_ascii = sum(1 for b in raw_line if b > 0x7F)
            if non_ascii:
                errors.append(f"[lessons-non-ascii] lessons.md:{lno} contains {non_ascii} non-ASCII byte(s)")

    # 4. Mechanical verification of source citations (nscad/<path>:<line[-end]>, scripts/..., AGENTS.md:...)
    line_count_cache: dict[Path, int] = {}
    cited_files_by_page: dict[str, set[str]] = defaultdict(set)
    nscad_ref_re = re.compile(r'\bnscad/([A-Za-z0-9_./-]+\.(?:hpp|h|cpp|c|cc|txt|md|cmake|sh)):(\d+)(?:-(\d+))?\b')
    repo_ref_re = re.compile(r'\b(scripts/[A-Za-z0-9_./-]+\.py|AGENTS\.md):(\d+)(?:-(\d+))?\b')

    def check_line_ref(target_file: Path, disp: str, s_ln: int, e_ln: int | None, src_rel: str, src_lno: int) -> bool:
        if not target_file.exists():
            errors.append(f"[invalid-source-ref] Missing file '{disp}' cited at {src_rel}:{src_lno}")
            return False
        if target_file not in line_count_cache:
            line_count_cache[target_file] = len(target_file.read_text(encoding="utf-8", errors="replace").splitlines())
        max_ln = line_count_cache[target_file]
        end_val = e_ln if e_ln is not None else s_ln
        if s_ln < 1 or end_val < s_ln or end_val > max_ln:
            errors.append(f"[invalid-source-ref] Out-of-range line '{disp}' (max {max_ln}) cited at {src_rel}:{src_lno}")
            return False
        return True

    for rel, text in sorted(contents.items()):
        no_fenced = strip_fenced_and_inline_code(text, keep_inline=True)
        for lno, line in enumerate(no_fenced.splitlines(), start=1):
            for m in nscad_ref_re.finditer(line):
                sub_path = m.group(1)
                s_ln = int(m.group(2))
                e_ln = int(m.group(3)) if m.group(3) else None
                disp = f"nscad/{sub_path}:{s_ln}" + (f"-{e_ln}" if e_ln is not None else "")
                if check_line_ref(nscad_dir / sub_path, disp, s_ln, e_ln, rel, lno):
                    cited_files_by_page[sub_path].add(rel)
            for m in repo_ref_re.finditer(line):
                sub_path = m.group(1)
                s_ln = int(m.group(2))
                e_ln = int(m.group(3)) if m.group(3) else None
                disp = f"{sub_path}:{s_ln}" + (f"-{e_ln}" if e_ln is not None else "")
                check_line_ref(root_dir / sub_path, disp, s_ln, e_ln, rel, lno)

    # 5. Uncited claims check in ## Main Claims / ## Synthesis sections and invariants-and-contracts.md table
    for rel, text in sorted(contents.items()):
        if rel == "wiki/index/invariants-and-contracts.md":
            seen_sep = False
            for lno, line in enumerate(text.splitlines(), start=1):
                s = line.strip()
                if not s.startswith("|"):
                    continue
                if re.match(r'^\|[\s\-|:]+\|$', s):
                    seen_sep = True
                    continue
                if seen_sep:
                    has_ref = bool(nscad_ref_re.search(s)) or bool(re.search(r'\[\^[^\]]+\]', s))
                    if not has_ref:
                        warnings.append(f"[uncited-claims] Invariant table row lacks 'nscad/<path>:<line>' or footnote at {rel}:{lno}")
            continue

        if not rel.startswith(("wiki/concepts/", "wiki/entities/", "wiki/sources/")):
            continue
        section_name = ""
        for lno, line in enumerate(text.splitlines(), start=1):
            s = line.strip()
            if s.startswith("## "):
                if s.startswith("## Main Claims"):
                    section_name = "Main Claims"
                elif s.startswith("## Synthesis"):
                    section_name = "Synthesis"
                else:
                    section_name = ""
                continue
            if section_name and s.startswith("- "):
                has_ref = bool(nscad_ref_re.search(s)) or bool(re.search(r'\[\^[^\]]+\]', s))
                if not has_ref:
                    warnings.append(
                        f"[uncited-claims] {section_name} bullet lacks 'nscad/<path>:<line>' or footnote at {rel}:{lno}"
                    )

    # 6. Codebase index checks: unknown-symbol-ref + codebase-drift
    idx_data: dict[str, Any] | None = None
    if index_json.exists():
        idx_data = json.loads(index_json.read_text(encoding="utf-8"))
        known_symbols: set[str] = set()
        for t in idx_data.get("types", []):
            known_symbols.add(t["name"])
            known_symbols.add(t["qualified_name"])
        for f in idx_data.get("functions", []):
            known_symbols.add(f["name"])
            known_symbols.add(f["qualified_name"])

        for rel, fm in sorted(frontmatters.items()):
            if rel.startswith("wiki/entities/") and fm:
                # Check symbol backticks in H1 or title
                text = contents[rel]
                h1 = next((ln for ln in text.splitlines() if ln.startswith("# ")), "")
                for sym_m in re.finditer(r'`([A-Za-z_][A-Za-z0-9_:]*)`', h1):
                    sym = sym_m.group(1)
                    if sym not in known_symbols:
                        warnings.append(f"[unknown-symbol-ref] Entity symbol `{sym}` in {rel} not found in codebase_index.json")

        # Drift check across ALL tracked nscad/ files (include, src, tests, tools, cmake, root CMakeLists.txt)
        recorded = {
            r["path"]: r["sha256"]
            for r in idx_data.get("files", [])
        }
        current: dict[str, str] = {}
        for r, dirs, files in os.walk(nscad_dir):
            dirs[:] = [d for d in sorted(dirs) if d not in (".git", "build", ".cache")]
            for fname in sorted(files):
                if fname == ".DS_Store":
                    continue
                p = Path(r) / fname
                rel_p = p.relative_to(nscad_dir).as_posix()
                current[rel_p] = hashlib.sha256(p.read_bytes()).hexdigest()

        drifted_files: list[str] = []
        for rp, sha in sorted(current.items()):
            if rp not in recorded:
                warnings.append(f"[codebase-drift] New nscad file not in codebase_index.json: nscad/{rp}")
                drifted_files.append(rp)
            elif recorded[rp] != sha:
                warnings.append(f"[codebase-drift] Modified nscad file (hash drift): nscad/{rp}")
                drifted_files.append(rp)
        for rp in sorted(recorded.keys()):
            if rp not in current:
                warnings.append(f"[codebase-drift] Deleted nscad file still in codebase_index.json: nscad/{rp}")
                drifted_files.append(rp)

        for df in drifted_files:
            impacted_pages = sorted(cited_files_by_page.get(df, set()))
            if impacted_pages:
                warnings.append(f"[codebase-drift] Pages citing modified 'nscad/{df}' need review: {', '.join(impacted_pages)}")
    else:
        warnings.append("[codebase-drift] Missing wiki/_generated/codebase_index.json - run `python3 scripts/build_index.py`.")

    # 8. Evidence rule (AGENTS.md Section 9) for archived audits/<dir>/<sha>/ folders; the frozen
    # evidence_check.LEGACY_ARCHIVES list predates the rule and is exempt. Static checks only
    # (gate_phase.py re-runs the probes before archiving).
    audits_dir = root_dir / "audits"
    if audits_dir.is_dir():
        for unit_dir in sorted(p for p in audits_dir.iterdir() if p.is_dir()):
            for arch in sorted(p for p in unit_dir.iterdir() if p.is_dir()):
                rel_a = arch.relative_to(root_dir).as_posix()
                if evc.is_legacy_archive(rel_a):
                    continue
                for prob in evc.check_archive(root_dir, rel_a):
                    errors.append(f"[evidence-archive] {prob}")

    # 9. Every lessons.md entry outside the frozen evidence_check.LEGACY_LESSONS list carries at
    # least one valid evidence tag in its Source Evidence field, plus live source_commit and slice checks.
    for prob in evc.lessons_problems(root_dir):
        errors.append(f"[evidence-lessons] {prob}")
    for prob in evc.wiki_card_contract_problems(root_dir):
        errors.append(f"[wiki-stale-ref] {prob}")

    # 9b. Manual wiki Synthesis / Main Claims header citations outside AUTO-GENERATED blocks.
    for prob in wiki_manual_claim_problems(root_dir, contents):
        errors.append(f"[wiki-stale-ref] {prob}")

    # 10. Evidence rule for archived plan history folders actions/plan-<unit>-<N>-history/ (written by
    # archive_audit.py --mode plan). Static checks only; no exemption list (none existed before the rule).
    actions_dir = root_dir / "actions"
    if actions_dir.is_dir():
        for hist in sorted(p for p in actions_dir.iterdir()
                           if p.is_dir() and p.name.startswith("plan-") and p.name.endswith("-history")):
            for prob in plan_history_problems(root_dir, hist.relative_to(root_dir).as_posix()):
                errors.append(f"[evidence-plan-history] {prob}")

    # 11. Every case-insensitive 'future unit `<id>`' reference in actions/backlog.md must name a
    # real unit id from audits/units.json.
    backlog_path = root_dir / "actions" / "backlog.md"
    units_path = root_dir / "audits" / "units.json"
    if backlog_path.is_file() and units_path.is_file():
        units_data = json.loads(units_path.read_text(encoding="utf-8"))
        valid_unit_ids = {
            str(u.get("id", ""))
            for sec in ("vertical_units", "horizontal_units")
            for u in units_data.get(sec, [])
            if u.get("id")
        }
        future_unit_re = re.compile(r"\bfuture\s+unit\s+`([^`\s]+)`", re.I)
        for lno, ln in enumerate(backlog_path.read_text(encoding="utf-8", errors="replace").splitlines(), start=1):
            for m in future_unit_re.finditer(ln):
                uid = m.group(1)
                if uid not in valid_unit_ids:
                    errors.append(
                        f"[backlog-unknown-future-unit] actions/backlog.md:{lno} names unknown "
                        f"future unit {uid!r} (not an id in audits/units.json)"
                    )

    # 7. Stale pages (> max_age_days) ONLY for human/LLM interpretive pages (strictly by authored_by)
    today = datetime.date.today()
    for rel, fm in sorted(frontmatters.items()):
        if not fm:
            continue
        is_auto = (
            fm.get("authored_by") == "build_index.py"
            or rel in ("index.md", "log.md", "AGENTS.md", "raw/README.md", "wiki/notes/README.md")
        )
        if is_auto:
            continue
        upd = str(fm.get("updated", "")).strip()
        try:
            upd_date = datetime.date.fromisoformat(upd)
            age = (today - upd_date).days
            if age > max_age_days:
                warnings.append(f"[stale-pages] Interpretive page '{rel}' updated {age} days ago (>{max_age_days}d).")
        except ValueError:
            errors.append(f"[okf-required-fields] Invalid ISO date 'updated: {upd}' in {rel}")

    return {
        "pages_checked": len(rel_map),
        "wiki_pages": len(wiki_pages),
        "errors": errors,
        "warnings": warnings,
        "orphans": orphans,
        "unreachable_from_index": [r for r in wiki_pages if r not in reachable],
    }


def sync_open_questions(report: dict[str, Any], root: Path | None = None) -> None:
    open_q_path = (root.resolve() if root is not None else ROOT_DIR) / "open-questions.md"
    if not open_q_path.exists():
        return
    text = open_q_path.read_text(encoding="utf-8", errors="replace")
    if REPORT_START not in text or REPORT_END not in text:
        return
    before, rest = text.split(REPORT_START, 1)
    _, after = rest.split(REPORT_END, 1)

    lines = [
        REPORT_START,
        f"- Files scanned: {report['pages_checked']} | Errors: {len(report['errors'])} | Warnings: {len(report['warnings'])}",
    ]
    if not report["errors"] and not report["warnings"]:
        lines.append("- All OKF, link, source reference and drift checks clean (`0 ERROR`, `0 WARNING`).")
    else:
        for e in report["errors"]:
            lines.append(f"- **ERROR**: {e}")
        for w in report["warnings"]:
            lines.append(f"- **WARNING**: {w}")
    lines.append(REPORT_END)

    new_text = before + "\n".join(lines) + after
    open_q_path.write_text(new_text, encoding="utf-8")


def main() -> int:
    parser = argparse.ArgumentParser(description="Lint NSCAD OKF LLM Wiki")
    parser.add_argument("--strict", action="store_true", help="Exit 1 on warnings too")
    parser.add_argument("--json", action="store_true", help="Print JSON output")
    parser.add_argument("--sync-open-questions", action="store_true", help="Write report block into open-questions.md")
    parser.add_argument("--max-age-days", type=int, default=60, help="Staleness threshold for interpretive pages")
    parser.add_argument("--root", metavar="DIR", help="Repository root (default: parent of scripts/)")
    args = parser.parse_args()

    root_dir = Path(args.root).resolve() if args.root else ROOT_DIR
    report = run_lint(max_age_days=args.max_age_days, root=root_dir)
    if args.sync_open_questions:
        sync_open_questions(report, root=root_dir)

    if args.json:
        print(json.dumps(report, indent=2, ensure_ascii=False))
    else:
        print(f"NSCAD OKF Lint - {report['pages_checked']} markdown files ({report['wiki_pages']} under wiki/)")
        print(f"Errors: {len(report['errors'])} | Warnings: {len(report['warnings'])}")
        for e in report["errors"]:
            print(f"  [ERROR] {e}")
        for w in report["warnings"]:
            print(f"  [WARN]  {w}")
        if not report["errors"] and not report["warnings"]:
            print("ALL CHECKS PASSED.")

    if report["errors"]:
        return 1
    if args.strict and report["warnings"]:
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
