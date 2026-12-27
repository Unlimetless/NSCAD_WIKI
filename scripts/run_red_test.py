#!/usr/bin/env python3
"""
Show that new or rewritten NSCAD tests fail on the base commit (AGENTS.md Section 9:
"every new or rewritten test cites an EV:MEASURED run against the base commit that shows
the test failing there"). 0 tokens. It never edits the repository.

The given test file(s) are overlaid only at destinations under nscad/tests/ in a scratch
copy of the base commit (/tmp/nscad-evidence/<sha>/runs/<key>/nscad; tests/ copied, every
other top-level entry linked to the cached base copy). Destinations outside nscad/tests/,
paths with "..", and the framework files tests/test_main.cpp and tests/test_framework.h
are refused. For -O0 and -O2 the kernel is built at that level (scripts/evidence_lib.py)
and a mini binary is linked from tests/test_main.cpp + the overlaid .cpp files + the
kernel library, with the kernel's own compile flags plus -I tests (as kernel_tests).

The run output is parsed with the markers printed by nscad/tests/test_framework.h
("[ RUN      ]", "[       OK ]", "[  FAILED  ]", ANSI colors stripped). Each test named
by TEST_CASE(...) in the overlaid .cpp files (or each --test NAME) is classified:
  RED            "[  FAILED  ]" printed
  GREEN          "[       OK ]" printed
  CRASH          "[ RUN      ]" without a result (the test crashed or hung inside itself)
  NOT_REACHED    never started because an earlier test ended the binary (signal/timeout)
  ABSENT         never run although the binary ended normally
A CRASH on the base commit shows the defect, so it counts as red like RED (and RED and
CRASH at -O0/-O2 on the base commit agree). On --fixed a CRASH is a failure.
  COMPILE_ERROR  the mini binary did not compile or link
With --fixed SHA the same overlay is run on that commit too and every test must be GREEN.

Written into --evidence-dir (pure ASCII text only, never overwritten: a taken name
becomes <name>-2, <name>-3, ...):
  <name>.base-O0.txt / <name>.base-O2.txt     header + compiler or run output
  <name>.fixed-O0.txt / <name>.fixed-O2.txt   the same for --fixed (only with --fixed)
  <name>.result.txt                           per-test classification table and verdict
  <name>.commands.txt                         every command used
  src/<name>/<destination>                    copy of each overlaid file

Usage:
  python3 scripts/run_red_test.py --overlay nscad/tests/PATH[=FILE] [--overlay ...]
                                  --evidence-dir DIR [--test NAME ...] [--name NAME]
                                  [--commit SHA] [--fixed SHA] [--timeout SEC] [--root DIR]
  Without =FILE the overlay content is read from the working-tree file at PATH.

Exit codes (first match wins): 2 = usage error, 3 = kernel build failed,
4 = compile error, 6 = -O0 and -O2 disagree, 5 = absent or not-reached test (or a crash
on --fixed), 1 = a test is GREEN on the base commit (or not GREEN on --fixed), 0 = every
test RED or CRASH on the base commit (and GREEN on --fixed).
"""

from __future__ import annotations

import argparse
import hashlib
import posixpath
import re
import shlex
import shutil
import sys
from pathlib import Path

from evidence_lib import (EXIT_FAIL, EXIT_OK, EXIT_USAGE, LEVELS, EvidenceError, Kernel, ascii_text,
                          build_kernel, check_name, check_utf8_text, commit_dir, free_name, header,
                          kernel_commands, level_tag, resolve_commit, run_block, run_cmd, write_new)
from nscad_wiki_lib import DEFAULT_ROOT, read_text

EXIT_COMPILE = 4
EXIT_CRASH = 5
EXIT_DISAGREE = 6
RED_STATES = ("RED", "CRASH")         # base-commit states that show the defect
MISSING_STATES = ("ABSENT", "NOT_REACHED")

TESTS_PREFIX = "nscad/tests/"
FRAMEWORK_FILES = ("nscad/tests/test_main.cpp", "nscad/tests/test_framework.h")
ALLOWED_SUFFIXES = (".cpp", ".h", ".hpp", ".inc")
TEST_CASE_RE = re.compile(r"^\s*TEST_CASE\(\s*([A-Za-z_][A-Za-z0-9_]*)\s*\)", re.M)
RUN_RE = re.compile(r"^\[ RUN {6}\] (\S+)\s*$")
OK_RE = re.compile(r"^\[ {7}OK \] (\S+)\s*$")
FAILED_RE = re.compile(r"^\[  FAILED  \] (\S+)\s*$")
STATES = ("RED", "GREEN", "CRASH", "NOT_REACHED", "ABSENT", "COMPILE_ERROR")


def parse_overlays(root: Path, values: list[str]) -> list[tuple[str, Path]]:
    out: list[tuple[str, Path]] = []
    for v in values:
        dest, sep, src = v.partition("=")
        dest = dest.strip()
        if dest.startswith("./"):
            dest = dest[2:]
        norm = posixpath.normpath(dest)
        if ".." in dest.split("/") or norm != dest or not norm.startswith(TESTS_PREFIX):
            raise EvidenceError(f"overlay destination {dest!r} is not a plain path under {TESTS_PREFIX}", EXIT_USAGE)
        if norm in FRAMEWORK_FILES:
            raise EvidenceError(f"overlay destination {dest!r} is a test framework file (refused)", EXIT_USAGE)
        if not norm.endswith(ALLOWED_SUFFIXES):
            raise EvidenceError(f"overlay destination {dest!r} must end with one of {ALLOWED_SUFFIXES}", EXIT_USAGE)
        path = Path(src).resolve() if sep else (root / norm)
        if not path.is_file():
            raise EvidenceError(f"overlay source {path} does not exist", EXIT_USAGE)
        check_utf8_text(path)
        if any(d == norm for d, _ in out):
            raise EvidenceError(f"overlay destination {dest!r} given twice", EXIT_USAGE)
        out.append((norm, path))
    if not any(d.endswith(".cpp") for d, _ in out):
        raise EvidenceError("at least one overlay must be a .cpp test file", EXIT_USAGE)
    return out


def make_tree(commit: str, base_nscad: Path, overlays: list[tuple[str, Path]]) -> Path:
    """Scratch nscad/ tree: tests/ copied from the base copy plus the overlays; other entries linked."""
    h = hashlib.sha256()
    for dest, src in overlays:
        h.update(dest.encode("ascii") + b"\0" + src.read_bytes() + b"\0")
    run_dir = commit_dir(commit) / "runs" / h.hexdigest()[:16]
    if run_dir.exists():
        shutil.rmtree(run_dir)
    tree = run_dir / "nscad"
    tree.mkdir(parents=True)
    for entry in sorted(base_nscad.iterdir()):
        if entry.name == "tests":
            shutil.copytree(entry, tree / "tests", symlinks=True)
        else:
            (tree / entry.name).symlink_to(entry)
    for dest, src in overlays:
        target = tree / dest[len("nscad/"):]
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(src, target)
    return tree


def classify(names: list[str], rc: int | None, timed_out: bool, stdout: str) -> dict[str, str]:
    seen_run: set[str] = set()
    result: dict[str, str] = {}
    for ln in ascii_text(stdout).splitlines():
        m = RUN_RE.match(ln)
        if m:
            seen_run.add(m.group(1))
            continue
        m = OK_RE.match(ln)
        if m:
            result.setdefault(m.group(1), "GREEN")
            continue
        m = FAILED_RE.match(ln)
        if m:
            result.setdefault(m.group(1), "RED")
    abnormal = timed_out or (rc is not None and rc < 0) or rc not in (0, 1)
    out: dict[str, str] = {}
    for n in names:
        if n in result:
            out[n] = result[n]
        elif n in seen_run:
            out[n] = "CRASH"
        elif abnormal:
            out[n] = "NOT_REACHED"
        else:
            out[n] = "ABSENT"
    return out


def verdict_of(
    table: dict[str, dict[str, str]],
    names: list[str],
    tags: list[str],
    expect_green: bool = False,
) -> tuple[int, str]:
    """Exit code and verdict line from the per-column states (first match wins)."""
    states = [table[c][n] for c in table for n in names]

    def agree(tag: str, a: str, b: str) -> bool:
        if expect_green:
            return a == b
        return a == b or (tag == "base" and a in RED_STATES and b in RED_STATES)

    disagree = [n for n in names for tag in tags
                if not agree(tag, table[f"{tag} {LEVELS[0]}"][n], table[f"{tag} {LEVELS[1]}"][n])]
    base_states = [table[f"base {lv}"][n] for lv in LEVELS for n in names]
    fixed_states = [table[f"fixed {lv}"][n] for lv in LEVELS for n in names] if "fixed" in tags else []
    if "COMPILE_ERROR" in states:
        return EXIT_COMPILE, "COMPILE ERROR"
    if disagree:
        return EXIT_DISAGREE, "-O0 AND -O2 DISAGREE: " + ", ".join(dict.fromkeys(disagree))
    if expect_green:
        if any(s in MISSING_STATES for s in states) or "CRASH" in base_states:
            return EXIT_CRASH, "ABSENT, NOT REACHED, OR CRASH ON BASE (TEST_GAP)"
        if any(s != "GREEN" for s in base_states):
            return EXIT_FAIL, "NOT GREEN ON BASE (TEST_GAP): " + ", ".join(
                n for n in names if any(table[f"base {lv}"][n] != "GREEN" for lv in LEVELS))
        return EXIT_OK, "ALL GREEN ON BASE (TEST_GAP)"
    if any(s in MISSING_STATES for s in states) or "CRASH" in fixed_states:
        return EXIT_CRASH, "ABSENT OR NOT REACHED TEST, OR CRASH ON FIXED"
    if "GREEN" in base_states:
        return EXIT_FAIL, "GREEN ON BASE: " + ", ".join(
            n for n in names if any(table[f"base {lv}"][n] == "GREEN" for lv in LEVELS))
    if fixed_states and any(s != "GREEN" for s in fixed_states):
        return EXIT_FAIL, "NOT GREEN ON FIXED"
    verdict = "ALL RED ON BASE" + (" (CRASH COUNTS AS RED)" if "CRASH" in base_states else "")
    return EXIT_OK, verdict + (" AND GREEN ON FIXED" if fixed_states else "")


def run_level(tag: str, kernel: Kernel, tree: Path, overlays: list[tuple[str, Path]], names: list[str],
              stem: str, timeout: float, commands: list[str]) -> tuple[dict[str, str], str]:
    bin_dir = commit_dir(kernel.commit) / "bin"
    bin_dir.mkdir(parents=True, exist_ok=True)
    exe = bin_dir / f"redtest-{stem}-{tag}-{level_tag(kernel.level)}"
    sources = [str(tree / "tests" / "test_main.cpp")]
    sources += [str(tree / d[len("nscad/"):]) for d, _ in overlays if d.endswith(".cpp")]
    cmd = [kernel.cxx, *kernel.flags, "-I", str(tree / "tests"), *sources, str(kernel.lib), "-o", str(exe)]
    commands.append(shlex.join(cmd))
    inputs = [(f"overlay {d}", s) for d, s in overlays]
    head = header("run_red_test.py", kernel, inputs) + f"phase: {tag}\n"
    rc, out, err, _ = run_cmd(cmd)
    if rc != 0:
        text = head + run_block("compile " + exe.name, rc, False, ascii_text(out), ascii_text(err))
        return {n: "COMPILE_ERROR" for n in names}, text
    commands.append(f"{shlex.quote(str(exe))}  # timeout {timeout:g}s")
    rc, out, err, timed_out = run_cmd([str(exe)], timeout=timeout)
    text = head + run_block(exe.name, rc, timed_out, ascii_text(out), ascii_text(err))
    return classify(names, rc, timed_out, out), text


def main() -> int:
    parser = argparse.ArgumentParser(description="Show new NSCAD tests RED on the base commit (Section 9 evidence).")
    parser.add_argument("--overlay", action="append", required=True, metavar="nscad/tests/PATH[=FILE]",
                        help="Test file to overlay (repeatable)")
    parser.add_argument("--evidence-dir", required=True, metavar="DIR", help="Where the evidence text files go")
    parser.add_argument("--test", action="append", default=[], metavar="NAME",
                        help="Classify only these TEST_CASE names (default: all in the overlaid .cpp files)")
    parser.add_argument("--name", help="Evidence base name (default: stem of the first overlaid .cpp)")
    parser.add_argument("--commit", help="Base commit (default: git log -1 --format=%%h -- nscad)")
    parser.add_argument("--fixed", metavar="SHA", help="Commit with the fix; every test must be GREEN there")
    parser.add_argument("--expect-green", action="store_true",
                        help="Pure TEST_GAP mode (already-fixed base commit): every test must be GREEN on base at -O0 and -O2")
    parser.add_argument("--timeout", type=float, default=120.0, help="Seconds per run (default 120)")
    parser.add_argument("--root", default=str(DEFAULT_ROOT), help="Repository root (default: this repo)")
    args = parser.parse_args()

    root = Path(args.root).resolve()
    evidence_dir = Path(args.evidence_dir).resolve()
    commands: list[str] = []
    texts: dict[str, str] = {}
    table: dict[str, dict[str, str]] = {}
    try:
        if evidence_dir == root / "nscad" or root / "nscad" in evidence_dir.parents:
            raise EvidenceError("the evidence dir must not be inside nscad/", EXIT_USAGE)
        if args.timeout <= 0:
            raise EvidenceError("--timeout must be positive", EXIT_USAGE)
        if args.expect_green and args.fixed:
            raise EvidenceError("--expect-green cannot be combined with --fixed", EXIT_USAGE)
        overlays = parse_overlays(root, args.overlay)
        found: list[str] = []
        for d, s in overlays:
            if d.endswith(".cpp"):
                for n in TEST_CASE_RE.findall(read_text(s)):
                    if n not in found:
                        found.append(n)
        names = list(dict.fromkeys(args.test)) or found
        if not names:
            raise EvidenceError("no TEST_CASE(...) found in the overlaid .cpp files and no --test given", EXIT_USAGE)
        first_cpp = next(d for d, _ in overlays if d.endswith(".cpp"))
        name = args.name or Path(first_cpp).stem
        check_name(name)
        base = resolve_commit(root, args.commit)
        phases = [("base", base)]
        if args.fixed:
            fixed = resolve_commit(root, args.fixed)
            if fixed == base:
                raise EvidenceError("--fixed is the same commit as the base", EXIT_USAGE)
            phases.append(("fixed", fixed))
        patterns = ["{stem}.result.txt", "{stem}.commands.txt", "src/{stem}"]
        patterns += [f"{{stem}}.{t}-{level_tag(lv)}.txt" for t in ("base", "fixed") for lv in LEVELS]
        stem = free_name(evidence_dir, name, patterns)

        def log(msg: str) -> None:
            print(msg, file=sys.stderr)

        compilers: list[str] = []
        for tag, commit in phases:
            tree = None
            for level in LEVELS:
                kernel = build_kernel(root, commit, level, log)
                kcmds = kernel_commands(kernel)
                commands.extend(kcmds if level == LEVELS[0] else kcmds[1:])
                if tree is None:
                    tree = make_tree(commit, kernel.src_dir, overlays)
                    commands.append(f"# overlay tree {tree}: tests/ copied, other entries linked, overlays: "
                                    + ", ".join(d for d, _ in overlays))
                col = f"{tag} {level}"
                table[col], texts[f"{tag}-{level_tag(level)}"] = run_level(
                    tag, kernel, tree, overlays, names, stem, args.timeout, commands)
                if kernel.compiler not in compilers:
                    compilers.append(kernel.compiler)
    except EvidenceError as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return exc.code

    cols = list(table)
    code, verdict = verdict_of(table, names, [tag for tag, _ in phases], expect_green=args.expect_green)

    lines = ["# NSCAD red-test result (AGENTS.md Section 9)", "tool: scripts/run_red_test.py"]
    if args.expect_green:
        lines.append("mode: test-gap-green")
    lines += [f"{tag}_commit: {commit}" for tag, commit in phases]
    lines += [f"compiler: {c}" for c in compilers]
    lines += [f"overlay: {d}" for d, _ in overlays]
    lines += ["", "| Test | " + " | ".join(cols) + " |", "|---|" + "---|" * len(cols)]
    lines += ["| " + n + " | " + " | ".join(table[c][n] for c in cols) + " |" for n in names]
    lines += ["", f"verdict: {verdict}", f"exit: {code}"]
    try:
        for key, text in texts.items():
            write_new(evidence_dir / f"{stem}.{key}.txt", text)
        write_new(evidence_dir / f"{stem}.result.txt", "\n".join(lines) + "\n")
        write_new(evidence_dir / f"{stem}.commands.txt", "\n".join(commands) + "\n")
        for d, s in overlays:
            dst = evidence_dir / "src" / stem / d
            if dst.exists():
                raise EvidenceError(f"refusing to overwrite {dst}", EXIT_USAGE)
            dst.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(s, dst)
    except EvidenceError as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return exc.code

    print("\n".join(lines[lines.index("") + 1:]))
    print(f"evidence: {evidence_dir}/{stem}.*")
    return code


if __name__ == "__main__":
    sys.exit(main())
