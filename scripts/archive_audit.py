#!/usr/bin/env python3
"""
Deterministic archivist for the NSCAD_WIKI audit pipeline (0 tokens). It replaces the
former nscad-arsivci LLM role. It never touches nscad/, never commits, and writes only
audits/<unit archive_dir>/<sha>/, the unit's wiki module card, actions/backlog.md,
actions/plan-<unit>-<N>.md and actions/plan-<unit>-<N>-history/.

Mode p12 (after Phase 2, post-p2 gate passed; no human gate):
  1. Reads /tmp/nscad-audit/<unit>/ (override: --tmp-dir). internal.md, research.md,
     reproduce.md, verify.md and verdict.md must exist and be non-empty. Any compiled
     binary (ELF, Mach-O, archive, NUL bytes, invalid UTF-8) or symlink aborts the run
     before anything is copied or deleted. Every .md file must be pure ASCII.
  2. Copies every file to audits/<archive_dir>/<sha>/ (never overwrites: if the folder
     exists with different content it uses <sha>-2, <sha>-3, ...; identical content is
     reused, so a re-run is a no-op). In .md files /tmp/nscad-audit/<unit> is rewritten
     to the repo-relative archive path; remaining /tmp/nscad-audit hits are listed.
  3. Appends the archive link line under "Approved Audits" of the unit card (once).
  4. Appends the verdict Action Items to actions/backlog.md (new section + Summary row,
     skipping ids that already exist; a clashing id with another kind or target aborts):
       - DEFECT / TEST_GAP whose source targets are all unit files -> APPROVED
       - any target outside the unit (mixed or foreign only)       -> OPEN, deferred to
         its owning unit (named in the summary when one exists)
       - in-unit DESIGN_DECISION -> status/decision from --decisions-file; without an
         entry the run aborts unless --auto-decide, which records it as OPEN with the
         note "no autonomous decision recorded" (the script never invents a decision)
       - test-only or path-less targets count as in-unit only when the target or summary
         names a unit file; otherwise they are OPEN and reported as UNCLASSIFIED
     --decisions-file is JSON: {"ACT-X-001": {"status": "APPROVED", "decision": "text"}}
     (status OPEN, APPROVED or WONTFIX; a bare string value is a decision, status APPROVED).
  5. Deletes /tmp/nscad-audit/<unit>/ only after every written file was read back and
     compared (skipped with --keep-tmp).

Mode plan (after the plan gate, before pre-p4):
  Needs --batch N. Reads the versioned plan folder /tmp/nscad-plan/<unit>-<N>/
  (plan-v1.md [, plan-v2.md [, plan-v3.md]] with matching plan-review-vN.md;
  evidence_check.plan_versions re-verifies every review's PLAN-FILE / PLAN-SHA256
  binding and that only the last review is VERDICT: PASS).
  When the approved plan declares `plan-v2-schema`, plan_schema.validate_plan_dir_whitelist
  runs before copying or deleting anything, refusing unauthorized top-level, dryrun/, or
  evidence/ entries.
  The latest plan-vN.md is verified (pure ASCII, Files Permitted section, ACT ids in
  backlog, relative links resolve from actions/) and written to actions/plan-<unit>-<N>.md with
  its Plan Status set to APPROVED and a "## Plan History" section linking every file of
  actions/plan-<unit>-<N>-history/, an unchanged byte copy of the whole folder (all plan
  versions, all reviews, verdicts-vN.json, review-fixes-vN.json, prep files, dryrun/,
  evidence/), so the hash binding stays checkable and nothing is an artifact-orphan. /tmp/nscad-plan/<unit>-<N> is rewritten to plan-<unit>-<N>-history in the
  archived plan. The included ACT rows go OPEN -> APPROVED (included = scope-table rows
  with Included? Yes, or --included ids). /tmp/nscad-plan/<unit>-<N>/ is deleted only after
  the plan and every history file were read back and compared.
  Every scope-table row whose ID is PROPOSED:ACT-... with Included? No becomes a new OPEN
  backlog row (kind, target, the row's Edit text as summary, source = link to the archived
  plan line) in a new section of the unit's module, with the Summary counts recomputed; an
  id that already exists in backlog.md (other than this plan's own earlier conversion) or
  repeats in the plan aborts the run before anything is written. After the write,
  evidence_check.plan_versions is re-run on actions/plan-<unit>-<N>-history/.

Common: --dry-run prints what would change and writes nothing; --root DIR points at
another repository root (for sandbox tests). Exit codes: 0 done, 1 refused (nothing
changed), 2 usage or catalog error.
"""

from __future__ import annotations

import argparse
import json
import re
import shutil
import sys
from pathlib import Path
from typing import Any

sys.path.insert(0, str(Path(__file__).resolve().parent))

import evidence_check as evc  # noqa: E402
import nscad_wiki_lib as lib  # noqa: E402
import plan_schema  # noqa: E402

BT = lib.BT
REQUIRED = ("internal.md", "research.md", "reproduce.md", "verify.md", "verdict.md")
CARD_PARTS = ("internal.md", "research.md", "reproduce.md", "verify.md", "verdict.md")
BINARY_MAGICS = (b"\x7fELF", b"\xcf\xfa\xed\xfe", b"\xfe\xed\xfa\xcf", b"\xce\xfa\xed\xfe",
                 b"\xfe\xed\xfa\xce", b"\xca\xfe\xba\xbe", b"!<arch>\n")


class Refused(Exception):
    pass


def is_binary(path: Path) -> bool:
    raw = path.read_bytes()
    head = raw[:8192]
    if any(head.startswith(m) for m in BINARY_MAGICS) or b"\0" in head:
        return True
    try:
        raw.decode("utf-8")
    except UnicodeDecodeError:
        return True
    return False


def collect_sources(tmp_dir: Path) -> dict[str, bytes]:
    files: dict[str, bytes] = {}
    bad: list[str] = []
    for p in sorted(tmp_dir.rglob("*")):
        rel = p.relative_to(tmp_dir).as_posix()
        if p.name == ".DS_Store" or (p.is_dir() and not p.is_symlink()):
            continue
        if p.is_symlink():
            bad.append(rel + " (symlink)")
        elif not p.is_file():
            bad.append(rel + " (not a regular file)")
        elif is_binary(p):
            bad.append(rel + " (binary or non-UTF-8)")
        else:
            files[rel] = p.read_bytes()
    if bad:
        raise Refused("refusing to archive; nothing copied or deleted. Not plain text: " + lib.summarize(bad))
    return files


def rewrite(text: str, prefixes: list[str], replacement: str) -> str:
    for pre in sorted(set(prefixes), key=len, reverse=True):
        text = re.sub(re.escape(pre) + r"(?![A-Za-z0-9_-])", lambda m: replacement, text)
    return text


def tmp_hits(files: dict[str, bytes], needle: str) -> list[str]:
    hits: list[str] = []
    for rel, data in sorted(files.items()):
        for n, line in enumerate(data.decode("utf-8").split("\n"), start=1):
            if needle in line:
                hits.append(f"{rel}:{n}")
    return hits


def dir_files(path: Path) -> dict[str, bytes]:
    return {p.relative_to(path).as_posix(): p.read_bytes() for p in sorted(path.rglob("*")) if p.is_file()}


def safe_remove_tree(path: Path, root: Path) -> None:
    rp, rr = path.resolve(), root.resolve()
    if rp == Path("/") or rp == Path.home().resolve() or rp == rr or rp in rr.parents or rr in rp.parents:
        raise Refused(f"refusing to delete {path}")
    shutil.rmtree(path)


def load_decisions(path: str | None) -> dict[str, dict[str, str]]:
    if not path:
        return {}
    data = json.loads(lib.read_text(Path(path)))
    if not isinstance(data, dict):
        raise Refused("decisions file must be a JSON object keyed by ACT id")
    out: dict[str, dict[str, str]] = {}
    for key, val in data.items():
        if not lib.ACT_ID_RE.fullmatch(key):
            raise Refused(f"decisions file: bad ACT id {key!r}")
        entry = {"decision": val} if isinstance(val, str) else dict(val)
        extra = set(entry) - {"status", "decision"}
        if extra:
            raise Refused(f"decisions file: {key} has unknown field(s) {sorted(extra)}")
        if "status" in entry and entry["status"] not in ("OPEN", "APPROVED", "WONTFIX"):
            raise Refused(f"decisions file: {key} status must be OPEN, APPROVED or WONTFIX")
        if "decision" in entry:
            if lib.ascii_problems(entry["decision"].encode("utf-8"), key) or "\n" in entry["decision"]:
                raise Refused(f"decisions file: {key} decision must be one line of pure ASCII")
            entry.setdefault("status", "APPROVED")
        out[key] = entry
    return out


# ---------------------------------------------------------------------------
# Backlog rows
# ---------------------------------------------------------------------------

def fmt_target(target: str) -> str:
    t = target.strip()
    if BT in t:
        return t
    parts = [p.strip() for p in t.split(",")]
    if all(p and " " not in p for p in parts):
        return ", ".join(BT + p + BT for p in parts)
    return BT + t + BT


def fmt_source(source: str, rel_archive: str, verdict_line: int) -> str:
    base = "../" + rel_archive
    refs: dict[str, str] = {}
    desc: list[str] = []
    for tok in [t.strip() for t in source.split(",") if t.strip()]:
        m = re.fullmatch(r"(internal|verify|research|verdict)\.md:(\d+)(?:-(\d+))?", tok)
        if m:
            frag = f"L{m.group(2)}" + (f"-L{m.group(3)}" if m.group(3) else "")
            refs.setdefault(m.group(1), frag)
        else:
            desc.append(tok)
    text = ", ".join(desc)
    if text.startswith("Item"):
        text = "item" + text[4:]
    parts = [f"[verdict.md]({base}/verdict.md#L{verdict_line})" + (f" ({text})" if text else "")]
    for name in ("internal", "verify"):
        if name in refs:
            parts.append(f"[{name}.md]({base}/{name}.md#{refs[name]})")
    return ", ".join(parts)


class _RowView:
    """Attribute view of a verdict.md Action Items row for lib.row_families."""

    def __init__(self, it: dict[str, Any], source: str | None = None, section: str = "") -> None:
        self.act_id = str(it.get("id", ""))
        self.target = str(it.get("target", ""))
        self.summary = str(it.get("summary", ""))
        self.source = str(it.get("source", "")) if source is None else source
        self.section = section or str(it.get("section", ""))


def classify(items: list[dict[str, Any]], unit: dict[str, Any], units: dict[str, Any],
             decisions: dict[str, dict[str, str]], auto_decide: bool,
             root: Path | None = None, rel_archive: str = "",
             section: str = "") -> tuple[list[dict[str, Any]], list[str]]:
    files = list(unit["files"])
    scoped = lib.is_scoped(unit)
    scoped_ids = {str(u.get("id")) for u in lib.vertical_units(units) if lib.is_scoped(u)}
    basenames = [f.rsplit("/", 1)[-1] for f in files]
    others = [u for u in lib.all_units(units) if u.get("id") != unit.get("id")]
    out: list[dict[str, Any]] = []
    missing: list[str] = []
    for it in items:
        refs = lib.file_refs(it["target"])
        src_refs = [r for r in refs if not lib.is_test_ref(r)]
        if src_refs:
            inn = [r for r in src_refs if lib.matched_unit_files([r], files)]
            scope = "in" if len(inn) == len(src_refs) else ("mixed" if inn else "out")
        else:
            blob = it["target"] + " " + it["summary"]
            scope = "in" if any(b in blob for b in basenames) else "unknown"
        owners = [str(u.get("id")) for u in others
                  if lib.matched_unit_files(src_refs or refs, list(u.get("files", [])))]
        if scoped or (scoped_ids & set(owners)):
            row_src = fmt_source(it["source"], rel_archive, it["line"]) if rel_archive else None
            fams = lib.row_families(_RowView(it, source=row_src, section=section), units,
                                    root if root is not None else lib.DEFAULT_ROOT)
            if fams is not None:
                uid = str(unit.get("id"))
                if scoped:
                    scope = "in" if uid in fams else "out"
                elif uid not in fams and fams:
                    scope = "out" if scope == "in" else scope
                owners = sorted((set(owners) - scoped_ids) | (fams - {uid}))
        ov = decisions.get(it["id"], {})
        reason = ""
        status = "OPEN"
        if ov.get("status"):
            status, reason = ov["status"], "decisions file"
        elif scope == "in" and it["kind"] in ("DEFECT", "TEST_GAP"):
            status, reason = "APPROVED", "in-unit " + it["kind"]
        elif scope == "in":
            if auto_decide:
                status, reason = "OPEN", "in-unit DESIGN_DECISION, no decision recorded (--auto-decide)"
            else:
                missing.append(it["id"])
                reason = "needs decision"
        elif scope == "unknown":
            reason = "UNCLASSIFIED target (no unit file named); kept OPEN"
        else:
            reason = ("mixed target (also outside unit)" if scope == "mixed" else "out-of-unit target") + "; deferred" + (" to " + ", ".join(owners) if owners else "")
        summary = lib.escape_pipes(it["summary"].strip())
        notes: list[str] = []
        if ov.get("decision"):
            notes.append("Decision: " + lib.escape_pipes(ov["decision"].strip()))
        elif reason.startswith("in-unit DESIGN_DECISION, no decision"):
            notes.append("(no autonomous decision recorded)")
        if status == "OPEN" and scope in ("out", "mixed") and owners:
            notes.append("(deferred to " + ", ".join(BT + o + BT for o in owners) + " audit unit; out of scope here)")
        if notes:
            if summary and summary[-1] not in ".!?)":
                summary += "."
            summary += " " + " ".join(notes)
        out.append({**it, "scope": scope, "status": status, "reason": reason, "summary_out": summary})
    return out, missing


# ---------------------------------------------------------------------------
# Mode p12
# ---------------------------------------------------------------------------

def card_text(text: str, rel_archive: str, name: str) -> tuple[str, bool]:
    if f"(../../{rel_archive}/internal.md)" in text:
        return text, False
    line = f"- {BT}{name}{BT} (Phase 1 + Phase 2): " + " | ".join(f"[{p}](../../{rel_archive}/{p})" for p in CARD_PARTS)
    lines = text.split("\n")
    idx = next((i for i, ln in enumerate(lines) if ln.strip() == lib.CARD_HEADING), None)
    if idx is None:
        return text.rstrip("\n") + "\n\n" + lib.CARD_HEADING + "\n\n" + line + "\n", True
    at = idx + 1
    while at < len(lines) and lines[at].strip() == "":
        at += 1
    lines.insert(at, line)
    if at + 1 < len(lines) and lines[at + 1].strip() and not lines[at + 1].startswith("- "):
        lines.insert(at + 1, "")
    return "\n".join(lines), True


def run_p12(root: Path, a: argparse.Namespace) -> int:
    units = lib.load_units(root)
    unit = lib.find_unit(units, a.unit)
    if unit is None:
        raise ValueError(f"unit {a.unit!r} not found in audits/units.json")
    for key in ("archive_dir", "card", "files"):
        if not unit.get(key):
            raise ValueError(f"unit {a.unit!r} has no {key!r} in audits/units.json")
    if not a.sha or not lib.SHA_RE.match(a.sha):
        raise ValueError("--sha <source commit short hash> is required for --mode p12")
    if (root / ".git").exists() and lib.is_git_root(root) and not a.skip_git_check:
        head = lib.nscad_head(root)
        if not lib.same_commit(head, a.sha):
            raise Refused(f"--sha {a.sha} does not match nscad HEAD {head} (use --skip-git-check to override)")
    tmp_dir = Path(a.tmp_dir) if a.tmp_dir else Path("/tmp/nscad-audit") / a.unit
    if not tmp_dir.is_dir():
        raise Refused(f"input folder {tmp_dir} does not exist")
    missing = [n for n in REQUIRED if not (tmp_dir / n).is_file() or not (tmp_dir / n).read_bytes().strip()]
    if missing:
        raise Refused("missing or empty: " + ", ".join(missing))
    sources = collect_sources(tmp_dir)
    probs: list[str] = []
    for rel, data in sources.items():
        if rel.endswith(".md"):
            probs.extend(lib.ascii_problems(data, rel))
    if probs:
        raise Refused("non-ASCII in archived reports: " + lib.summarize(probs))
    decisions = load_decisions(a.decisions_file)

    archive_dir = str(unit["archive_dir"]).rstrip("/")
    prefixes = [f"/tmp/nscad-audit/{a.unit}", str(tmp_dir)]
    chosen = ""
    expected: dict[str, bytes] = {}
    reuse = False
    for n in range(1, 30):
        name = a.sha if n == 1 else f"{a.sha}-{n}"
        rel_archive = f"{archive_dir}/{name}"
        cand = {rel: (rewrite(data.decode("utf-8"), prefixes, rel_archive).encode("utf-8") if rel.endswith(".md") else data)
                for rel, data in sources.items()}
        dest = root / rel_archive
        if not dest.exists():
            chosen, expected = name, cand
            break
        if dir_files(dest) == cand:
            chosen, expected, reuse = name, cand, True
            break
    if not chosen:
        raise Refused("no free archive folder name up to -29")
    rel_archive = f"{archive_dir}/{chosen}"

    verdict_text = expected["verdict.md"].decode("utf-8")
    items, aprobs = lib.parse_action_items(verdict_text)
    if aprobs:
        raise Refused("verdict.md Action Items: " + lib.summarize(aprobs))
    module = Path(str(unit["card"])).stem
    section_hdr = f"### {BT}{module}{BT} ({BT}{chosen}{BT})"
    classified, undecided = classify(items, unit, units, decisions, a.auto_decide, root,
                                     rel_archive=rel_archive, section=section_hdr)
    unknown_keys = [k for k in decisions if k not in {i["id"] for i in items}]
    if unknown_keys:
        raise Refused("decisions file names ids not in verdict.md: " + ", ".join(unknown_keys))
    bl = lib.Backlog(lib.read_text(root / "actions" / "backlog.md"))
    undecided = [i for i in undecided if bl.find(i) is None]
    if undecided:
        raise Refused("in-unit DESIGN_DECISION without a decision (write a decisions file or pass --auto-decide): "
                      + ", ".join(undecided))

    backlog_path = root / "actions" / "backlog.md"
    new_rows: list[dict[str, Any]] = []
    existing_ids: list[str] = []
    for c in classified:
        ex = bl.find(c["id"])
        if ex is None:
            new_rows.append(c)
        elif ex.kind == c["kind"] and lib.file_refs(ex.target) == lib.file_refs(c["target"]):
            existing_ids.append(c["id"])
            c["status"], c["reason"] = ex.status, "already in backlog"
        else:
            raise Refused(f"{c['id']} already exists in backlog.md with a different kind or target; "
                          "ask the comparator to renumber (see unit_backlog.py 'Next free ACT id')")
    if new_rows:
        row_lines = [lib.join_cells([
            BT + c["id"] + BT, BT + c["kind"] + BT, fmt_target(c["target"]), c["summary_out"],
            fmt_source(c["source"], rel_archive, c["line"]), BT + c["status"] + BT]) for c in new_rows]
        header = f"### {BT}{module}{BT} ({BT}{chosen}{BT})"
        bl.add_section(module, header, row_lines)
        rows = bl.summary_rows()
        verdict_link = f"[verdict.md](../{rel_archive}/verdict.md)"
        if module in rows:
            cells = lib.split_cells(bl.lines[rows[module]])
            if len(cells) != 7:
                raise Refused("backlog.md Summary row has an unexpected cell count")
            m = re.search(BT + r"([^" + BT + r"]+)" + BT, cells[1])
            old = m.group(1) if m else ""
            if old != chosen:
                cells[1] = f"{BT}{chosen}{BT} (prev {BT}{old}{BT})"
                relabeled = re.sub(r"\[verdict\.md\]\((\.\./[^)]*/([^/)]+)/verdict\.md)\)", r"[\2](\1)", cells[6])
                cells[6] = verdict_link + ", " + relabeled
                bl.lines[rows[module]] = lib.join_cells(cells)
        else:
            bl.add_summary_row([BT + module + BT, BT + chosen + BT, "0", "0", "0",
                                f"[{module}.md](../{unit['card']})", verdict_link])
        bl.recompute_summary(module)
    new_backlog = bl.text()
    check_items = lib.Backlog(new_backlog).items()
    if len({i.act_id for i in check_items}) != len(check_items):
        raise Refused("internal error: duplicate ACT ids after edit")

    card_path = root / str(unit["card"])
    if not card_path.is_file():
        raise Refused(f"module card {unit['card']} not found")
    new_card, card_changed = card_text(lib.read_text(card_path), rel_archive, chosen)

    print(f"archive_audit p12: unit {a.unit}, archive {rel_archive}/ ({'reused identical' if reuse else 'new'}), "
          f"{len(sources)} file(s)")
    for c in classified:
        tag = "exists" if c["id"] in existing_ids else "add"
        print(f"  {tag:6} {c['id']:20} {c['kind']:16} -> {c['status']:8} ({c['reason']})")
    if not classified:
        print("  verdict.md Action Items: NONE (no backlog rows)")
    hits = tmp_hits(expected, "/tmp/nscad-audit")
    print(f"  remaining /tmp/nscad-audit mentions: {len(hits)}" + (" -> " + lib.summarize(hits, 6) if hits else ""))
    print(f"  card {unit['card']}: " + ("link line added" if card_changed else "link already present"))

    if a.dry_run:
        print("DRY RUN: nothing written, nothing deleted.")
        return 0

    dest = root / rel_archive
    if not reuse:
        for rel, data in expected.items():
            target = dest / rel
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(data)
    if card_changed:
        lib.write_text(card_path, new_card)
    if new_rows:
        lib.write_text(backlog_path, new_backlog)

    bad = [rel for rel, data in expected.items() if not (dest / rel).is_file() or (dest / rel).read_bytes() != data]
    if bad:
        raise Refused("read-back mismatch, temp folder kept: " + lib.summarize(bad))
    if f"(../../{rel_archive}/verdict.md)" not in lib.read_text(card_path):
        raise Refused("card link missing after write, temp folder kept")
    after = lib.Backlog(lib.read_text(backlog_path))
    lost = [c["id"] for c in classified if after.find(c["id"]) is None]
    if lost:
        raise Refused("backlog rows missing after write, temp folder kept: " + ", ".join(lost))
    if a.keep_tmp:
        print(f"  kept {tmp_dir} (--keep-tmp)")
    else:
        safe_remove_tree(tmp_dir, root)
        print(f"  removed {tmp_dir}")
    print(f"DONE: archive {rel_archive}/, {len(new_rows)} backlog row(s) added, {len(existing_ids)} already present.")
    return 0


# ---------------------------------------------------------------------------
# Mode plan
# ---------------------------------------------------------------------------

def proposed_rows(text: str) -> tuple[list[dict[str, Any]], list[str]]:
    """Scope-table rows whose ID cell is PROPOSED:ACT-... and whose Included? cell starts with No:
    id, kind, target, summary (the Edit cell) and 1-based line, plus problems."""
    rows: list[dict[str, Any]] = []
    probs: list[str] = []
    lines = text.split("\n")
    i = 0
    while i < len(lines):
        ln = lines[i]
        if ln.strip().startswith("|"):
            header = [lib.unbt(c) for c in lib.split_cells(ln)]
            inc = next((k for k, c in enumerate(header) if c.startswith("Included")), None)
            id_col = next((k for k, c in enumerate(header) if c in ("ID", "ACT ID")), None)
            if inc is not None and id_col is not None:
                j = i + 2
                while j < len(lines) and lines[j].strip().startswith("|"):
                    cells = lib.split_cells(lines[j])
                    m = lib.PROPOSED_ACT_RE.search(cells[id_col]) if len(cells) == len(header) else None
                    if m and lib.unbt(cells[inc]).lower().startswith("no"):
                        where = f"plan line {j + 1} ({m.group(1)})"
                        get = {h: cells[k].strip() for k, h in enumerate(header)}
                        kind = lib.unbt(get.get("Kind", ""))
                        target_col = next((h for h in header if h == "Target" or h.startswith("Target ")), "Target")
                        target = get.get(target_col, "")
                        summary = get.get("Edit", "")
                        if kind not in lib.KINDS:
                            probs.append(f"{where}: Kind must be one of {', '.join(lib.KINDS)}")
                        elif not lib.unbt(target):
                            probs.append(f"{where}: empty Target")
                        elif not summary:
                            probs.append(f"{where}: empty Edit cell (used as the backlog summary)")
                        else:
                            rows.append({"id": m.group(1), "kind": kind, "target": target,
                                         "summary": summary, "line": j + 1})
                    elif len(cells) != len(header) and lib.PROPOSED_ACT_RE.search(lines[j]):
                        probs.append(f"plan line {j + 1}: PROPOSED:ACT- row has {len(cells)} cells, header {len(header)}")
                    j += 1
                i = j
                continue
        i += 1
    return rows, probs


def run_plan(root: Path, a: argparse.Namespace) -> int:
    units = lib.load_units(root)
    unit = lib.find_unit(units, a.unit)
    if unit is None:
        raise ValueError(f"unit {a.unit!r} not found in audits/units.json")
    tmp_dir = Path(a.tmp_dir) if a.tmp_dir else Path("/tmp/nscad-plan") / f"{a.unit}-{a.batch}"
    if not tmp_dir.is_dir():
        raise Refused(f"input folder {tmp_dir} does not exist")
    versions, vprobs = evc.plan_versions(tmp_dir)
    if vprobs or not versions:
        raise Refused("plan versions: " + lib.summarize(vprobs or ["no plan-v1.md"]))
    _, src, _ = versions[-1]
    if not src.read_bytes().strip():
        raise Refused(f"{src} is empty")
    raw_src_text = src.read_bytes().decode("utf-8", errors="replace")
    is_v2 = plan_schema.is_plan_v2_schema(raw_src_text)
    if is_v2:
        wl_probs = plan_schema.validate_plan_dir_whitelist(tmp_dir, label=src.name)
        if wl_probs:
            raise Refused(
                "plan folder whitelist failed (nothing copied or deleted): " + lib.summarize(wl_probs)
            )
        rel_md_probs = []
        for _, v_plan, _ in versions:
            v_text = v_plan.read_bytes().decode("utf-8", errors="replace")
            for lno, raw in plan_schema.find_relative_md_links(v_text):
                rel_md_probs.append(f"{v_plan.name}:{lno}: ({raw})")
        if rel_md_probs:
            raise Refused(
                "plan-v2-schema folder contains forbidden relative .md link(s) "
                "(use backticked repo-root paths; archive_audit writes depth-1 links in ## Plan History): "
                + lib.summarize(rel_md_probs)
            )
    history = collect_sources(tmp_dir)
    probs = []
    for rel, data in history.items():
        if rel.endswith(".md") or (is_v2 and rel.endswith(".json")):
            probs.extend(lib.ascii_problems(data, rel))
    if probs:
        raise Refused("plan folder is not pure ASCII: " + lib.summarize(probs))
    text = src.read_bytes().decode("utf-8")
    stem = f"plan-{a.unit}-{a.batch}"
    hist_rel = f"{stem}-history"
    text = rewrite(text, [f"/tmp/nscad-plan/{a.unit}-{a.batch}/{src.name}", str(src)], f"{stem}.md")
    text = rewrite(text, [f"/tmp/nscad-plan/{a.unit}-{a.batch}", str(tmp_dir)], hist_rel)
    status = lib.plan_status(text)
    if status is None:
        raise Refused(f"{src.name} has no 'Plan Status:' line with DRAFT, APPROVED or COMPLETED")
    if status == "COMPLETED":
        raise Refused(f"{src.name} is already COMPLETED")
    if status == "DRAFT":
        approved = ("- **Plan Status:** " + BT + "APPROVED" + BT +
                    " (approved by Ibrahim at the plan gate; nothing modified in " + BT + "nscad/" + BT + " yet)")
        lines_hit = lib.PLAN_STATUS_LINE_RE.findall(text)
        if len(lines_hit) != 1:
            raise Refused(f"expected exactly one '- **Plan Status:**' line in {src.name}")
        text = lib.PLAN_STATUS_LINE_RE.sub(lambda m: approved, text, count=1)
    permitted = lib.plan_permitted_files(text)
    if not permitted:
        raise Refused(f"{src.name} has no '## Files Permitted to Edit' section with backticked nscad/ bullets")
    link_probs, nlinks = lib.md_link_problems(text, root / "actions")
    if link_probs:
        raise Refused(f"{src.name} links do not resolve from actions/: " + lib.summarize(link_probs))
    valid_unit_ids = {str(u.get("id", "")) for u in lib.all_units(units) if u.get("id")}
    fu_probs = []
    for lno, ln in enumerate(text.splitlines(), start=1):
        for fm in plan_schema.FUTURE_UNIT_RE.finditer(ln):
            if fm.group(1) not in valid_unit_ids:
                fu_probs.append(f"{src.name}:{lno}: unknown future unit {fm.group(1)!r}")
    if fu_probs:
        raise Refused("unknown future unit id(s) in plan: " + lib.summarize(fu_probs))
    if "## Plan History" in text:
        raise Refused(f"{src.name} already has a '## Plan History' section")
    hist_lines = ["", "## Plan History", "",
                  f"{BT}actions/{hist_rel}/{BT} is an unchanged copy of the Phase 3 plan folder (plan versions, "
                  "reviews, evidence); each review binds its plan by PLAN-SHA256.", ""]
    for n, p, r in versions:
        verdict = evc.review_header(r)[0].split()[1] if len(evc.review_header(r)[0].split()) > 1 else "?"
        hist_lines.append(f"- [{p.name}]({hist_rel}/{p.name}) sha256 {BT}{evc.sha256_bytes(p.read_bytes())}{BT}, "
                          f"review [{r.name}]({hist_rel}/{r.name}) ({BT}{verdict}{BT})")
    nev = sum(1 for rel in history if rel.startswith("evidence/"))
    hist_lines.append(f"- evidence: {BT}{hist_rel}/evidence/{BT} ({nev} file(s))")
    for prep_md in ("plan-prep.md", "plan-prep-frozen.md"):
        if prep_md in history:
            hist_lines.append(f"- prep: [{prep_md}]({hist_rel}/{prep_md})")
    q5_mds = sorted(rel for rel in history if re.fullmatch(r"plan-prep-q5-v[1-9][0-9]*\.md", rel))
    for q5_md in q5_mds:
        hist_lines.append(f"- q5-scan: [{q5_md}]({hist_rel}/{q5_md})")
    verdict_files = sorted(rel for rel in history if re.fullmatch(r"verdicts-v[1-9][0-9]*\.json", rel))
    if verdict_files:
        v_list = ", ".join(f"{BT}{hist_rel}/{vf}{BT}" for vf in verdict_files)
        hist_lines.append(f"- verdicts: {v_list} ({len(verdict_files)} file(s))")
    fix_files = sorted(rel for rel in history if re.fullmatch(r"review-fixes-v[1-9][0-9]*\.json", rel))
    if fix_files:
        f_list = ", ".join(f"{BT}{hist_rel}/{ff}{BT}" for ff in fix_files)
        hist_lines.append(f"- review-fixes: {f_list} ({len(fix_files)} file(s))")
    ndry = sum(1 for rel in history if rel.startswith("dryrun/"))
    if ndry:
        hist_lines.append(f"- dry-run: {BT}{hist_rel}/dryrun/{BT} ({ndry} file(s))")
    ref_links = ["[backlog.md](backlog.md)"]
    card_rel = str(unit.get("card", "")).strip()
    if card_rel and (root / card_rel).is_file():
        ref_links.append(f"[{Path(card_rel).name}](../{card_rel})")
    hist_lines.append("- references: " + ", ".join(ref_links))
    text = text.rstrip("\n") + "\n" + "\n".join(hist_lines) + "\n"
    included = a.included if a.included else lib.plan_included_ids(text)
    if not included:
        raise Refused("no included ACT ids: the scope table has no 'Included?' Yes rows; pass --included")
    backlog_path = root / "actions" / "backlog.md"
    bl = lib.Backlog(lib.read_text(backlog_path))
    changed: list[str] = []
    for act in included:
        it = bl.find(act)
        if it is None:
            raise Refused(f"{act} is not in actions/backlog.md")
        if it.status == "OPEN":
            bl.set_status(act, "APPROVED")
            changed.append(act)
        elif it.status != "APPROVED":
            raise Refused(f"{act} has status {it.status}; only OPEN or APPROVED items can be planned")
    proposed, pprobs = proposed_rows(text)
    if pprobs:
        raise Refused("PROPOSED:ACT- scope rows: " + lib.summarize(pprobs))
    plan_link = f"{stem}.md"
    new_proposed: list[dict[str, Any]] = []
    present_proposed: list[str] = []
    clash: list[str] = []
    seen: set[str] = set()
    for p in proposed:
        ex = bl.find(p["id"])
        if p["id"] in seen:
            clash.append(f"{p['id']} (repeated in the plan)")
        elif ex is None:
            new_proposed.append(p)
        elif (ex.kind == p["kind"] and lib.file_refs(ex.target) == lib.file_refs(p["target"])
              and f"]({plan_link}#L" in ex.source):
            present_proposed.append(p["id"])
        else:
            clash.append(f"{p['id']} (already in backlog.md as {ex.kind} {ex.status_cell})")
        seen.add(p["id"])
    if clash:
        raise Refused("PROPOSED:ACT- id clash, nothing written: " + lib.summarize(clash))
    module = Path(str(unit["card"])).stem
    if new_proposed:
        row_lines = [lib.join_cells([
            BT + p["id"] + BT, BT + p["kind"] + BT, fmt_target(p["target"]), p["summary"],
            f"[{plan_link}]({plan_link}#L{p['line']})", BT + "OPEN" + BT]) for p in new_proposed]
        bl.add_section(module, f"### {BT}{module}{BT} ({BT}{stem}{BT} proposed)", row_lines)
        if not bl.recompute_summary(module):
            raise Refused(f"backlog.md has no Summary row for {module}; run --mode p12 first")
        check_items = lib.Backlog(bl.text()).items()
        if len({i.act_id for i in check_items}) != len(check_items):
            raise Refused("duplicate ACT ids in backlog.md after adding PROPOSED rows")
    dest = root / "actions" / f"{stem}.md"
    same = dest.is_file() and lib.read_text(dest) == text
    if dest.exists() and not same:
        raise Refused(f"{dest.relative_to(root)} already exists with different content")
    hist_dir = root / "actions" / hist_rel
    hist_same = hist_dir.is_dir() and dir_files(hist_dir) == history
    if hist_dir.exists() and not hist_same:
        raise Refused(f"actions/{hist_rel}/ already exists with different content")
    hits = tmp_hits({f"{stem}.md": text.encode("utf-8")}, "/tmp/nscad-plan")
    print(f"archive_audit plan: unit {a.unit}, batch {a.batch}, {src.name} -> actions/{stem}.md ({'already present' if same else 'new'})")
    print(f"  history: {len(versions)} plan version(s) + review(s), {nev} evidence file(s), "
          f"{len(verdict_files)} verdicts file(s), {len(fix_files)} review-fixes file(s), "
          f"{ndry} dry-run file(s) -> actions/{hist_rel}/ "
          f"({'already present' if hist_same else 'new'}); PLAN-SHA256 bindings verified")
    print(f"  status {status} -> APPROVED; {len(permitted)} permitted file(s); {nlinks} relative link(s) ok")
    print(f"  included ids ({len(included)}): " + ", ".join(included))
    print("  backlog OPEN -> APPROVED: " + (", ".join(changed) if changed else "none (already APPROVED)"))
    print("  PROPOSED:ACT- rows -> new OPEN backlog rows: "
          + (", ".join(p["id"] for p in new_proposed) if new_proposed else "none")
          + (f" (already present: {', '.join(present_proposed)})" if present_proposed else ""))
    print(f"  remaining /tmp/nscad-plan mentions: {len(hits)}" + (" -> " + lib.summarize(hits) if hits else ""))
    if a.dry_run:
        print("DRY RUN: nothing written, nothing deleted.")
        return 0
    if not hist_same:
        for rel, data in history.items():
            target = hist_dir / rel
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(data)
    if not same:
        lib.write_text(dest, text)
    if changed or new_proposed:
        lib.write_text(backlog_path, bl.text())
    if lib.read_text(dest) != text:
        raise Refused("plan read-back mismatch, temp folder kept")
    if dir_files(hist_dir) != history:
        raise Refused(f"actions/{hist_rel}/ read-back mismatch, temp folder kept")
    link_probs, _ = lib.md_link_problems(text, root / "actions")
    if link_probs:
        raise Refused("Plan History links do not resolve after write, temp folder kept: " + lib.summarize(link_probs))
    after = lib.Backlog(lib.read_text(backlog_path))
    if any(after.find(i) is None or after.find(i).status not in ("APPROVED",) for i in included):
        raise Refused("backlog status check failed after write, temp folder kept")
    if any(after.find(p["id"]) is None or after.find(p["id"]).status != "OPEN" for p in new_proposed):
        raise Refused("PROPOSED rows not OPEN in backlog.md after write, temp folder kept")
    hist_versions, hist_probs = evc.plan_versions(hist_dir)
    if hist_probs or len(hist_versions) != len(versions):
        raise Refused(f"plan_versions re-check of actions/{hist_rel}/ failed, temp folder kept: "
                      + lib.summarize(hist_probs or ["version count differs"]))
    print(f"  plan_versions re-check of actions/{hist_rel}/: {len(hist_versions)} version(s) ok")
    if a.keep_tmp:
        print(f"  kept {tmp_dir} (--keep-tmp)")
    else:
        safe_remove_tree(tmp_dir, root)
        print(f"  removed {tmp_dir}")
    print("DONE.")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description="Deterministic Phase 1+2 and Phase 3 archivist (replaces nscad-arsivci).")
    ap.add_argument("--mode", required=True, choices=("p12", "plan"))
    ap.add_argument("--unit", required=True, help="Audit unit id from audits/units.json")
    ap.add_argument("--sha", help="p12: nscad source commit short hash (archive folder name)")
    ap.add_argument("--decisions-file", metavar="FILE", help="p12: JSON decisions for in-unit DESIGN_DECISION items")
    ap.add_argument("--auto-decide", action="store_true",
                    help="p12: record in-unit DESIGN_DECISION items without a decision as OPEN instead of aborting")
    ap.add_argument("--included", nargs="+", metavar="ACT-ID", help="plan: included ACT ids (default: scope table)")
    ap.add_argument("--batch", type=int, metavar="N", help="plan: batch number N (required for --mode plan)")
    ap.add_argument("--tmp-dir", metavar="DIR", help="Input folder (default /tmp/nscad-audit/<unit> or /tmp/nscad-plan/<unit>-<N>)")
    ap.add_argument("--keep-tmp", action="store_true", help="Do not delete the input folder")
    ap.add_argument("--dry-run", action="store_true", help="Print the plan, write and delete nothing")
    ap.add_argument("--skip-git-check", action="store_true", help="p12: skip the --sha == nscad HEAD check")
    ap.add_argument("--root", metavar="DIR", help="Repository root (default: parent of scripts/)")
    a = ap.parse_args()
    if not lib.UNIT_ID_RE.match(a.unit):
        print(f"Error: invalid unit id {a.unit!r}", file=sys.stderr)
        return 2
    if a.mode == "p12" and a.batch is not None:
        print("Error: --batch is only valid with --mode plan", file=sys.stderr)
        return 2
    if a.mode == "plan" and a.batch is None:
        print("Error: --mode plan requires --batch N", file=sys.stderr)
        return 2
    if a.batch is not None and a.batch < 1:
        print("Error: --batch N must be 1 or greater", file=sys.stderr)
        return 2
    root = Path(a.root).resolve() if a.root else lib.DEFAULT_ROOT
    try:
        return run_p12(root, a) if a.mode == "p12" else run_plan(root, a)
    except Refused as exc:
        print(f"REFUSED: {exc}", file=sys.stderr)
        return 1
    except lib.UnitScopeError as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        return 1
    except (ValueError, OSError, json.JSONDecodeError) as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())

