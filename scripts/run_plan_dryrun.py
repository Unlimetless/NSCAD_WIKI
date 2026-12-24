#!/usr/bin/env python3
"""
Isolated dry-run gate for `plan-v2-schema` fix plans (pure ASCII, stdlib).

Materializes the base commit via `git archive` into a temporary directory under
/tmp (the repository's `nscad/` working tree is never edited), applies every
4-op Q5 block (`REPLACE`, `INSERT_AFTER`, `APPEND`, `CREATE`), builds at the
requested optimization levels (default `-O0,-O2`) with `NSCAD_BUILD_TESTS=ON`,
requires 0 compiler warnings, runs `kernel_tests` verifying every Q4 new or
rewritten test runs and is `GREEN` (never `ABSENT`/`RED`/`CRASH`), and when
`--ctest` is active (the default) runs the full `ctest --output-on-failure`.

Usage:
  python3 scripts/run_plan_dryrun.py --plan FILE --out-dir DIR
      [--commit SHA] [--levels -O0,-O2] [--ctest | --no-ctest]
      [--name NAME] [--timeout SEC] [--ctest-timeout SEC] [--jobs N]
      [--keep-work] [--root DIR]

Outputs written into --out-dir (never overwritten; taken names become <name>-2, ...;
never writes `*.commands.txt` so evidence_check.evidence_sets() stays unaffected):
  <stem>.dryrun.txt
  <stem>.dryrun.json
  <stem>.dryrun-cmds.txt
  <stem>.dryrun-O0.txt / <stem>.dryrun-O2.txt

Exit codes:
  0 = clean patch, 0 warnings, kernel_tests pass, all Q4 tests GREEN, ctest pass (if enabled)
  1 = warnings > 0, kernel_tests failed, any Q4 test not GREEN, or ctest failed
  2 = usage error (bad args, missing plan, no plan-v2-schema marker, bad --out-dir)
  3 = Q5 validation or patch conflict error
  4 = CMake configure or C++ build failed
"""

from __future__ import annotations

import argparse
import json
import os
import re
import shlex
import shutil
import subprocess
import sys
import tempfile
from collections import defaultdict
from dataclasses import dataclass
from pathlib import Path
from typing import Any

sys.path.insert(0, str(Path(__file__).resolve().parent))

import evidence_check as evc  # noqa: E402
import evidence_lib as evl  # noqa: E402
import nscad_wiki_lib as lib  # noqa: E402
import plan_schema  # noqa: E402
import run_red_test  # noqa: E402

EXIT_OK = 0
EXIT_FAIL = 1
EXIT_USAGE = 2
EXIT_PATCH = 3
EXIT_BUILD = 4

WARNING_RE = re.compile(r":\d+:\d+:\s*warning:")
GENERIC_WARNING_RE = re.compile(r"(?<!CMake ):\s*warning:\s*", re.I)


@dataclass
class _ResolvedEdit:
    s0: int           # 0-based start in base_lines
    e0: int           # 0-based exclusive end in base_lines
    new_lines: list[str]
    anchor_s0: int
    anchor_e0: int
    kind: str
    line_no: int
    order_idx: int


# ---------------------------------------------------------------------------
# Isolated source extraction
# ---------------------------------------------------------------------------

def extract_nscad(root: Path, commit: str, dest_dir: Path) -> Path:
    """Extract `nscad/` at commit into dest_dir using git archive (never edits repo)."""
    dest_dir.mkdir(parents=True, exist_ok=True)
    archive = subprocess.Popen(
        ["git", "archive", commit, "nscad"],
        cwd=str(root),
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )
    untar = subprocess.Popen(
        ["tar", "-x", "-f", "-", "-C", str(dest_dir)],
        stdin=archive.stdout,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )
    assert archive.stdout is not None
    archive.stdout.close()
    _, tar_err = untar.communicate()
    _, git_err = archive.communicate()
    if archive.returncode != 0 or untar.returncode != 0:
        msg = (git_err + tar_err).decode("utf-8", errors="replace").strip()
        raise evl.EvidenceError(
            f"git archive {commit[:12]} nscad | tar -x failed: {msg}",
            EXIT_BUILD,
        )
    nscad_dir = dest_dir / "nscad"
    if not (nscad_dir / "CMakeLists.txt").is_file():
        raise evl.EvidenceError(
            f"extracted {nscad_dir} has no CMakeLists.txt",
            EXIT_BUILD,
        )
    return nscad_dir


# ---------------------------------------------------------------------------
# 4-op Q5 patch application engine
# ---------------------------------------------------------------------------

def _split_content_lines(text: str | None) -> list[str]:
    if not text:
        return []
    return text.splitlines()


def apply_q5_ops(
    work_root: Path,
    plan_text: str,
    label: str = "plan.md",
) -> tuple[list[str], list[str]]:
    """Validate and apply all Q5 4-op blocks into work_root/nscad/.

    Returns (sorted_touched_rel_paths, problems). Leaves files unmodified when
    validation or conflict checks fail for any file.
    """
    ctx = evc.Ctx(work_root, work_root)
    ops, probs = plan_schema.validate_q5_ops(ctx, plan_text, label)
    if probs:
        return [], probs

    by_file: dict[str, list[plan_schema.Q5Op]] = defaultdict(list)
    for op in ops:
        by_file[op.file].append(op)

    staged: list[tuple[str, Path, str]] = []
    conflicts: list[str] = []

    for rel_file in sorted(by_file):
        file_ops = by_file[rel_file]
        target = work_root / rel_file
        create_ops = [op for op in file_ops if op.kind == "CREATE"]
        if create_ops:
            if len(file_ops) > 1:
                conflicts.append(
                    f"{label}:{create_ops[0].line_no}: CREATE {rel_file} cannot be combined "
                    f"with other OP blocks on the same file ({len(file_ops)} total)"
                )
                continue
            if target.exists():
                conflicts.append(
                    f"{label}:{create_ops[0].line_no}: CREATE {rel_file} target already exists"
                )
                continue
            content = create_ops[0].content or ""
            final_text = (content + "\n") if content and not content.endswith("\n") else content
            ap = lib.ascii_problems(final_text.encode("utf-8"), rel_file)
            if ap:
                conflicts.append(f"{label}:{create_ops[0].line_no}: CREATE {rel_file} non-ASCII: " + lib.summarize(ap))
                continue
            staged.append((rel_file, target, final_text))
            continue

        if not target.is_file():
            conflicts.append(f"{label}: target file {rel_file} not found in work copy")
            continue
        base_lines = target.read_text(encoding="utf-8").splitlines()
        existing_incs = plan_schema._extract_includes("\n".join(base_lines))
        removed_incs: set[str] = set()
        added_incs: list[str] = []

        edits: list[_ResolvedEdit] = []
        append_ops: list[plan_schema.Q5Op] = []
        file_ok = True

        for order_idx, op in enumerate(file_ops):
            if op.kind == "REPLACE":
                assert op.lines is not None and op.replacement is not None
                s0 = op.lines[0] - 1
                e0 = op.lines[1]
                edits.append(
                    _ResolvedEdit(
                        s0=s0,
                        e0=e0,
                        new_lines=_split_content_lines(op.replacement),
                        anchor_s0=s0,
                        anchor_e0=e0,
                        kind="REPLACE",
                        line_no=op.line_no,
                        order_idx=order_idx,
                    )
                )
                removed_slice = (
                    op.current if op.current is not None else "\n".join(base_lines[s0:e0])
                )
                removed_incs.update(plan_schema._extract_includes(removed_slice))
                added_incs.extend(plan_schema._extract_includes(op.replacement))
            elif op.kind == "INSERT_AFTER":
                assert op.anchor is not None and op.content is not None
                spans = plan_schema._anchor_match_spans(base_lines, op.anchor.splitlines())
                if len(spans) != 1:
                    conflicts.append(
                        f"{label}:{op.line_no}: INSERT_AFTER {rel_file} anchor matched {len(spans)} time(s)"
                    )
                    file_ok = False
                    continue
                a_start, a_end = spans[0]
                edits.append(
                    _ResolvedEdit(
                        s0=a_end,
                        e0=a_end,
                        new_lines=_split_content_lines(op.content),
                        anchor_s0=a_start - 1,
                        anchor_e0=a_end,
                        kind="INSERT_AFTER",
                        line_no=op.line_no,
                        order_idx=order_idx,
                    )
                )
                added_incs.extend(plan_schema._extract_includes(op.content))
            elif op.kind == "APPEND":
                assert op.content is not None
                append_ops.append(op)
                added_incs.extend(plan_schema._extract_includes(op.content))

        if not file_ok:
            continue

        # Cross-op duplicate #include check
        kept_incs = set(existing_incs) - removed_incs
        seen_added: set[str] = set()
        for inc in added_incs:
            if inc in kept_incs:
                conflicts.append(f"{label}: duplicate #include {inc} already exists in {rel_file}")
                file_ok = False
            elif inc in seen_added:
                conflicts.append(f"{label}: duplicate #include {inc} added more than once to {rel_file}")
                file_ok = False
            seen_added.add(inc)

        # Conflict check between REPLACE spans
        replace_edits = sorted(
            [e for e in edits if e.kind == "REPLACE"],
            key=lambda e: (e.s0, e.e0, e.order_idx),
        )
        for i in range(len(replace_edits) - 1):
            a, b = replace_edits[i], replace_edits[i + 1]
            if b.s0 < a.e0:
                conflicts.append(
                    f"{label}: overlapping REPLACE ops on {rel_file}: "
                    f"lines {a.s0 + 1}-{a.e0} (line {a.line_no}) and "
                    f"lines {b.s0 + 1}-{b.e0} (line {b.line_no})"
                )
                file_ok = False

        # Conflict check between INSERT_AFTER anchors and REPLACE spans
        insert_edits = [e for e in edits if e.kind == "INSERT_AFTER"]
        for ins in insert_edits:
            for rep in replace_edits:
                if max(ins.anchor_s0, rep.s0) < min(ins.anchor_e0, rep.e0) or (
                    rep.s0 < ins.anchor_e0 < rep.e0
                ):
                    conflicts.append(
                        f"{label}: INSERT_AFTER anchor on {rel_file} (lines {ins.anchor_s0 + 1}-{ins.anchor_e0}, "
                        f"plan line {ins.line_no}) overlaps REPLACE (lines {rep.s0 + 1}-{rep.e0}, "
                        f"plan line {rep.line_no})"
                    )
                    file_ok = False

        if not file_ok:
            continue

        # Forward cursor assembly in base-line coordinates
        sorted_edits = sorted(edits, key=lambda e: (e.s0, e.e0, e.order_idx))
        out_lines: list[str] = []
        cursor = 0
        for ed in sorted_edits:
            out_lines.extend(base_lines[cursor:ed.s0])
            out_lines.extend(ed.new_lines)
            cursor = ed.e0
        out_lines.extend(base_lines[cursor:])
        for app in append_ops:
            out_lines.extend(_split_content_lines(app.content))

        final_text = ("\n".join(out_lines) + "\n") if out_lines else ""
        ap = lib.ascii_problems(final_text.encode("utf-8"), rel_file)
        if ap:
            conflicts.append(f"{label}: final {rel_file} non-ASCII: " + lib.summarize(ap))
            continue
        staged.append((rel_file, target, final_text))

    if conflicts:
        return [], conflicts

    touched: list[str] = []
    for rel_file, target, final_text in staged:
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_text(final_text, encoding="utf-8")
        touched.append(rel_file)
    return sorted(touched), []


# ---------------------------------------------------------------------------
# Build & test execution
# ---------------------------------------------------------------------------

def _compiler_warnings(text: str) -> list[str]:
    out: list[str] = []
    for ln in evl.ascii_text(text).splitlines():
        s = ln.strip()
        if not s or s.startswith("CMake Warning"):
            continue
        if WARNING_RE.search(s) or (GENERIC_WARNING_RE.search(s) and "warning:" in s.lower()):
            out.append(s)
    return out


def _find_kernel_tests_exe(build_dir: Path) -> Path | None:
    direct = build_dir / "kernel_tests"
    if direct.is_file() and os.access(direct, os.X_OK):
        return direct
    for cand in sorted(build_dir.rglob("kernel_tests")):
        if cand.is_file() and os.access(cand, os.X_OK):
            return cand
    return None


def _failed_test_names(stdout: str) -> list[str]:
    out: list[str] = []
    for ln in evl.ascii_text(stdout).splitlines():
        m = run_red_test.FAILED_RE.match(ln)
        if m and m.group(1) not in out:
            out.append(m.group(1))
    return out


def _extract_failure_excerpt(
    status: str,
    out: str,
    err: str,
    max_lines: int = 40,
) -> list[str]:
    """Extract compact diagnostic lines from a failed configure/build/test step."""
    out_lines = [ln.rstrip() for ln in evl.ascii_text(out).splitlines()]
    err_lines = [ln.rstrip() for ln in evl.ascii_text(err).splitlines()]
    excerpt: list[str] = []

    def push(ln: str) -> None:
        if len(excerpt) < max_lines:
            excerpt.append(ln)

    if status in ("KERNEL_TESTS_FAILED", "Q4_NOT_GREEN"):
        seen_idx: set[int] = set()
        for idx, ln in enumerate(out_lines):
            if run_red_test.FAILED_RE.match(ln):
                start = max(0, idx - 4)
                # Trim back to after previous OK line if any
                for j in range(idx - 1, start - 1, -1):
                    if out_lines[j].startswith("[       OK ]"):
                        start = j + 1
                        break
                for j in range(start, idx + 1):
                    if j not in seen_idx and out_lines[j].strip():
                        seen_idx.add(j)
                        push(out_lines[j])
        if err_lines:
            non_empty_err = [ln for ln in err_lines if ln.strip()]
            for ln in non_empty_err[:10]:
                push("stderr: " + ln)
        if not excerpt:
            tail = [ln for ln in (out_lines + err_lines) if ln.strip()][-15:]
            for ln in tail:
                push(ln)
        return excerpt

    if status == "BUILD_ERROR":
        combined = out_lines + err_lines
        picked: set[int] = set()
        for idx, ln in enumerate(combined):
            if "error:" in ln.lower() or "fatal error:" in ln.lower() or "undefined symbol" in ln.lower():
                for j in range(idx, min(len(combined), idx + 3)):
                    if j not in picked and combined[j].strip():
                        picked.add(j)
                        push(combined[j])
        if not excerpt:
            tail = [ln for ln in combined if ln.strip()][-20:]
            for ln in tail:
                push(ln)
        return excerpt

    if status == "CTEST_FAILED":
        combined = out_lines + err_lines
        for ln in combined:
            s = ln.strip()
            if not s:
                continue
            if (
                "***Failed" in s
                or "The following tests FAILED:" in s
                or "tests failed out of" in s
                or re.match(r"^\d+\s*-\s*\S+\s+\(Failed\)", s)
                or "FAILED" in s
                or "ASSERT" in s
            ):
                push(ln)
        if not excerpt:
            for ln in [x for x in combined if x.strip()][-20:]:
                push(ln)
        return excerpt

    # CONFIGURE_ERROR or fallback
    combined = [ln for ln in (out_lines + err_lines) if ln.strip()]
    for ln in combined[-20:]:
        push(ln)
    return excerpt


def run_level_dryrun(
    work_nscad: Path,
    build_dir: Path,
    level: str,
    q4_tests: list[str],
    run_ctest: bool,
    timeout: float,
    ctest_timeout: float,
    jobs: int,
    commands: list[str],
) -> tuple[dict[str, Any], str]:
    """Configure, build, run kernel_tests (and optional ctest) for one -O level."""
    ninja = evl.find_ninja()
    cxx_flags_release = f"{level} -DNDEBUG"
    cfg_cmd = ["cmake", "-S", str(work_nscad), "-B", str(build_dir)]
    if ninja:
        cfg_cmd += ["-G", "Ninja", f"-DCMAKE_MAKE_PROGRAM={ninja}"]
    cfg_cmd += [
        "-DNSCAD_BUILD_TESTS=ON",
        "-DCMAKE_BUILD_TYPE=Release",
        f"-DCMAKE_CXX_FLAGS_RELEASE={cxx_flags_release}",
    ]

    build_cmd = ["cmake", "--build", str(build_dir)]
    if not run_ctest:
        build_cmd += ["--target", "kernel_tests"]
    build_cmd += ["-j", str(jobs)]

    sections: list[str] = [
        "# NSCAD plan dry-run level log",
        "build_type: Release",
        f"opt_level: {level}",
        f"cxx_flags_release: {cxx_flags_release}",
        f"mode: {'ctest' if run_ctest else 'no-ctest'}",
    ]
    info: dict[str, Any] = {
        "level": level,
        "build_type": "Release",
        "cxx_flags_release": cxx_flags_release,
        "configure_rc": None,
        "build_rc": None,
        "warnings_count": 0,
        "warnings": [],
        "kernel_tests_rc": None,
        "kernel_tests_timed_out": False,
        "failed_tests": [],
        "q4_states": {},
        "ctest_rc": None,
        "ctest_timed_out": False,
        "failure_excerpt": [],
        "status": "OK",
        "ok": False,
    }

    if build_dir.exists():
        shutil.rmtree(build_dir)

    commands.append(shlex.join(cfg_cmd))
    rc, out, err, timed_out = evl.run_cmd(cfg_cmd, timeout=timeout)
    info["configure_rc"] = rc
    sections.append(evl.run_block("configure", rc, timed_out, evl.ascii_text(out), evl.ascii_text(err)))
    if timed_out or rc != 0:
        info["status"] = "CONFIGURE_ERROR"
        info["failure_excerpt"] = _extract_failure_excerpt("CONFIGURE_ERROR", out, err)
        return info, "\n".join(sections) + "\n"

    commands.append(shlex.join(build_cmd))
    rc, out, err, timed_out = evl.run_cmd(build_cmd, timeout=max(timeout, 600.0))
    info["build_rc"] = rc
    sections.append(evl.run_block("build", rc, timed_out, evl.ascii_text(out), evl.ascii_text(err)))
    if timed_out or rc != 0:
        info["status"] = "BUILD_ERROR"
        info["failure_excerpt"] = _extract_failure_excerpt("BUILD_ERROR", out, err)
        return info, "\n".join(sections) + "\n"

    warns = _compiler_warnings(out + "\n" + err)
    info["warnings_count"] = len(warns)
    info["warnings"] = warns[:20]

    exe = _find_kernel_tests_exe(build_dir)
    if exe is None:
        info["status"] = "MISSING_KERNEL_TESTS"
        info["failure_excerpt"] = ["kernel_tests executable not found under build dir"]
        sections.append("error: kernel_tests executable not found under build dir\n")
        return info, "\n".join(sections) + "\n"

    commands.append(f"{shlex.quote(str(exe))}  # timeout {timeout:g}s")
    kt_rc, kt_out, kt_err, kt_timed_out = evl.run_cmd([str(exe)], timeout=timeout)
    info["kernel_tests_rc"] = kt_rc
    info["kernel_tests_timed_out"] = kt_timed_out
    sections.append(evl.run_block("kernel_tests", kt_rc, kt_timed_out, evl.ascii_text(kt_out), evl.ascii_text(kt_err)))
    info["failed_tests"] = _failed_test_names(kt_out)
    info["q4_states"] = run_red_test.classify(q4_tests, kt_rc, kt_timed_out, kt_out) if q4_tests else {}

    q4_bad = {n: s for n, s in info["q4_states"].items() if s != "GREEN"}
    kt_ok = (not kt_timed_out) and kt_rc == 0 and not info["failed_tests"] and not q4_bad

    ctest_ok = True
    ct_out = ""
    ct_err = ""
    if run_ctest and kt_ok:
        ctest_cmd = ["ctest", "--output-on-failure"]
        commands.append(f"(cd {shlex.quote(str(build_dir))} && {shlex.join(ctest_cmd)})")
        rc, ct_out, ct_err, timed_out = evl.run_cmd(ctest_cmd, cwd=build_dir, timeout=ctest_timeout)
        info["ctest_rc"] = rc
        info["ctest_timed_out"] = timed_out
        sections.append(evl.run_block("ctest", rc, timed_out, evl.ascii_text(ct_out), evl.ascii_text(ct_err)))
        ctest_ok = (not timed_out) and rc == 0

    if warns:
        info["status"] = "WARNINGS"
        info["failure_excerpt"] = list(info["warnings"])
    elif q4_bad:
        info["status"] = "Q4_NOT_GREEN"
        info["failure_excerpt"] = _extract_failure_excerpt("Q4_NOT_GREEN", kt_out, kt_err)
    elif not kt_ok:
        info["status"] = "KERNEL_TESTS_FAILED"
        info["failure_excerpt"] = _extract_failure_excerpt("KERNEL_TESTS_FAILED", kt_out, kt_err)
    elif run_ctest and not ctest_ok:
        info["status"] = "CTEST_FAILED"
        info["failure_excerpt"] = _extract_failure_excerpt("CTEST_FAILED", ct_out, ct_err)
    else:
        info["status"] = "PASS"
        info["ok"] = True
    return info, "\n".join(sections) + "\n"


def parse_levels(raw: str) -> list[str]:
    out: list[str] = []
    for part in raw.split(","):
        lv = part.strip()
        if not lv:
            continue
        if lv in ("O0", "O2"):
            lv = "-" + lv
        evl.check_level(lv)
        if lv not in out:
            out.append(lv)
    if not out:
        raise evl.EvidenceError("--levels must specify at least one of -O0, -O2", EXIT_USAGE)
    return out


def render_summary(result: dict[str, Any]) -> str:
    lines = [
        "# NSCAD plan dry-run summary",
        "schema: plan-dryrun-v1",
        f"commit: {result['commit']}",
        f"plan: {result['plan']}",
        f"mode: {result['mode']}",
        "levels: " + ", ".join(result["levels"]),
        "touched_files: " + (", ".join(result["touched_files"]) or "(none)"),
        "q4_tests: " + (", ".join(result["q4_tests"]) or "(none)"),
        "",
        "| Level | Status | Warnings | kernel_tests | Q4 non-GREEN | ctest |",
        "|---|---|---:|---|---|---|",
    ]
    for lv in result["level_results"]:
        bad_q4 = [f"{n}={s}" for n, s in sorted(lv["q4_states"].items()) if s != "GREEN"]
        kt_s = "TIMEOUT" if lv["kernel_tests_timed_out"] else str(lv["kernel_tests_rc"])
        ct_s = "skipped" if result["mode"] == "no-ctest" else (
            "TIMEOUT" if lv["ctest_timed_out"] else str(lv["ctest_rc"])
        )
        lines.append(
            f"| {lv['level']} | {lv['status']} | {lv['warnings_count']} | {kt_s} | "
            f"{', '.join(bad_q4) if bad_q4 else 'none'} | {ct_s} |"
        )
    if result["problems"]:
        lines.extend(["", "Problems:"])
        for p in result["problems"]:
            lines.append("- " + p)
    for lv in result["level_results"]:
        failed_names = lv.get("failed_tests") or []
        excerpt = lv.get("failure_excerpt") or []
        if failed_names:
            lines.extend(["", f"Failed tests ({lv['level']}): " + ", ".join(failed_names)])
        if excerpt:
            lines.extend(["", f"Failure excerpt ({lv['level']}):"])
            for ex_ln in excerpt:
                lines.append("  " + ex_ln)
    lines.extend(["", f"verdict: {result['verdict']}", f"exit: {result['exit_code']}", ""])
    return "\n".join(lines)


def main() -> int:
    ap = argparse.ArgumentParser(
        description="Apply plan-v2-schema Q5 ops in an isolated /tmp git archive copy and build/test."
    )
    ap.add_argument("--plan", required=True, metavar="FILE", help="Path to plan-vN.md")
    ap.add_argument("--out-dir", required=True, metavar="DIR", help="Output directory for dry-run artifacts")
    ap.add_argument("--commit", metavar="SHA", help="Base commit (default: git log -1 --format=%%h -- nscad)")
    ap.add_argument("--levels", default="-O0,-O2", help="Comma-separated optimization levels (default: -O0,-O2)")
    mode_group = ap.add_mutually_exclusive_group()
    mode_group.add_argument("--ctest", dest="run_ctest", action="store_true", default=True,
                            help="Run full ctest after kernel_tests (default)")
    mode_group.add_argument("--no-ctest", dest="run_ctest", action="store_false",
                            help="Build and run kernel_tests only (planner draft mode)")
    ap.add_argument("--name", help="Output stem name (default: <plan-stem>-dryrun)")
    ap.add_argument("--timeout", type=float, default=300.0, help="Seconds per configure/kernel_tests run (default 300)")
    ap.add_argument("--ctest-timeout", type=float, default=900.0, help="Seconds for ctest (default 900)")
    ap.add_argument("--jobs", type=int, default=8, help="Parallel build jobs (default 8)")
    ap.add_argument("--keep-work", action="store_true", help="Keep temporary work/build directory")
    ap.add_argument("--root", default=str(lib.DEFAULT_ROOT), help="Repository root (default: this repo)")
    args = ap.parse_args()

    root = Path(args.root).resolve()
    plan_path = Path(args.plan).resolve()
    out_dir = Path(args.out_dir).resolve()

    try:
        if not plan_path.is_file():
            raise evl.EvidenceError(f"plan file {plan_path} not found", EXIT_USAGE)
        if out_dir == root / "nscad" or root / "nscad" in out_dir.parents:
            raise evl.EvidenceError("--out-dir must not be inside nscad/", EXIT_USAGE)
        if args.timeout <= 0 or args.ctest_timeout <= 0:
            raise evl.EvidenceError("--timeout and --ctest-timeout must be positive", EXIT_USAGE)
        if args.jobs < 1:
            raise evl.EvidenceError("--jobs must be >= 1", EXIT_USAGE)
        levels = parse_levels(args.levels)
        plan_text = lib.read_text(plan_path)
        if not plan_schema.is_plan_v2_schema(plan_text):
            raise evl.EvidenceError(
                f"{plan_path.name} does not declare '- **Plan Format:** `plan-v2-schema`'",
                EXIT_USAGE,
            )
        name = args.name or f"{plan_path.stem}"
        evl.check_name(name)
        commit = evl.resolve_commit(root, args.commit)
    except evl.EvidenceError as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return exc.code

    q4_tests = evc.new_test_names(plan_text)
    patterns = ["{stem}.dryrun.txt", "{stem}.dryrun.json", "{stem}.dryrun-cmds.txt"]
    patterns += [f"{{stem}}.dryrun-{evl.level_tag(lv)}.txt" for lv in levels]
    stem = evl.free_name(out_dir, name, patterns)

    work_dir = Path(tempfile.mkdtemp(prefix=f"nscad-dryrun-{stem}-", dir="/tmp"))
    commands: list[str] = []
    level_results: list[dict[str, Any]] = []
    level_logs: dict[str, str] = {}
    touched: list[str] = []
    problems: list[str] = []
    exit_code = EXIT_OK
    verdict = "PASS"

    try:
        commands.append(f"git archive {commit} nscad | tar -x -f - -C {work_dir}")
        work_nscad = extract_nscad(root, commit, work_dir)
        touched, patch_probs = apply_q5_ops(work_root=work_dir, plan_text=plan_text, label=plan_path.name)
        if patch_probs:
            problems.extend(patch_probs)
            exit_code = EXIT_PATCH
            verdict = "PATCH_ERROR"
        else:
            for lv in levels:
                bdir = work_dir / f"build-{evl.level_tag(lv)}"
                info, log_text = run_level_dryrun(
                    work_nscad=work_nscad,
                    build_dir=bdir,
                    level=lv,
                    q4_tests=q4_tests,
                    run_ctest=args.run_ctest,
                    timeout=args.timeout,
                    ctest_timeout=args.ctest_timeout,
                    jobs=args.jobs,
                    commands=commands,
                )
                level_results.append(info)
                level_logs[evl.level_tag(lv)] = log_text
                if not info["ok"]:
                    if info["status"] in ("CONFIGURE_ERROR", "BUILD_ERROR", "MISSING_KERNEL_TESTS"):
                        problems.append(f"{lv}: {info['status']}")
                        if exit_code == EXIT_OK:
                            exit_code = EXIT_BUILD
                    else:
                        problems.append(f"{lv}: {info['status']}")
                        if exit_code == EXIT_OK:
                            exit_code = EXIT_FAIL
                    verdict = info["status"]
    except evl.EvidenceError as exc:
        problems.append(str(exc))
        exit_code = exc.code
        verdict = "ERROR"
    finally:
        if not args.keep_work:
            shutil.rmtree(work_dir, ignore_errors=True)

    result: dict[str, Any] = {
        "schema": "plan-dryrun-v1",
        "commit": commit,
        "plan": plan_path.name,
        "mode": "ctest" if args.run_ctest else "no-ctest",
        "levels": levels,
        "touched_files": touched,
        "q4_tests": q4_tests,
        "level_results": level_results,
        "problems": problems,
        "verdict": verdict,
        "exit_code": exit_code,
    }
    summary = render_summary(result)
    json_text = json.dumps(result, indent=2, sort_keys=False, ensure_ascii=True) + "\n"
    cmds_text = "\n".join(commands) + ("\n" if commands else "")

    try:
        out_dir.mkdir(parents=True, exist_ok=True)
        evl.write_new(out_dir / f"{stem}.dryrun.txt", summary)
        evl.write_new(out_dir / f"{stem}.dryrun.json", json_text)
        evl.write_new(out_dir / f"{stem}.dryrun-cmds.txt", cmds_text)
        for tag, ltxt in level_logs.items():
            evl.write_new(out_dir / f"{stem}.dryrun-{tag}.txt", ltxt)
    except evl.EvidenceError as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return EXIT_USAGE

    print(summary, end="")
    print(f"dryrun: {out_dir}/{stem}.dryrun.*")
    return exit_code


if __name__ == "__main__":
    sys.exit(main())
