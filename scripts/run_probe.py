#!/usr/bin/env python3
"""
Build and run one probe driver against the NSCAD kernel of a named commit at -O0 and -O2
(AGENTS.md Section 9, EV:MEASURED). 0 tokens. It never edits the repository.

For each level the kernel library is built at that level (scripts/evidence_lib.py, cached
under /tmp/nscad-evidence/<sha>/), the driver is compiled with the kernel's own compile
flags (same -O level, same warnings, include/ + generated include/ + src/) and linked
against libnscad_kernel.a; the binary stays under /tmp/nscad-evidence/<sha>/bin/.

Written into --evidence-dir (pure ASCII text only, never overwritten: a taken name
becomes <name>-2, <name>-3, ...):
  <name>-O0.txt        header + exit status + stdout + stderr of the -O0 run
  <name>-O2.txt        the same for -O2
  <name>.compare.txt   IDENTICAL or the first differing lines (header excluded)
  <name>.commands.txt  every command used (archive, configure, build, compile, run)
  src/<name>.cpp       copy of the driver

Usage:
  python3 scripts/run_probe.py --driver FILE.cpp --evidence-dir DIR
                               [--name NAME] [--commit SHA] [--timeout SEC] [--root DIR]

Exit codes: 0 = both levels ran and printed identical output, 1 = outputs differ,
2 = usage error, 3 = kernel or driver build failed, 4 = crash, timeout or non-zero exit.
"""

from __future__ import annotations

import argparse
import shlex
import shutil
import sys
from pathlib import Path

from evidence_lib import (EXIT_BUILD, EXIT_FAIL, EXIT_OK, EXIT_USAGE, LEVELS, EvidenceError, ascii_text,
                          build_kernel, build_patched_kernel, check_name, check_utf8_text, commit_dir, free_name,
                          header, kernel_commands, level_tag, patched_commit_dir, resolve_commit, run_block,
                          run_cmd, tail, write_new)
from nscad_wiki_lib import DEFAULT_ROOT

EXIT_CRASH = 4


def body(text: str) -> list[str]:
    """Lines after the header (the header differs between levels by design)."""
    lines = text.splitlines()
    for i, ln in enumerate(lines):
        if ln.startswith("run: "):
            return lines[i + 1:]
    return lines


def compare(name: str, a: str, b: str) -> tuple[bool, str]:
    la, lb = body(a), body(b)
    if la == lb:
        return True, f"compare: {name}-O0.txt vs {name}-O2.txt (header excluded)\nresult: IDENTICAL\n"
    out = [f"compare: {name}-O0.txt vs {name}-O2.txt (header excluded)", "result: DIFFERENT"]
    shown = 0
    for i in range(max(len(la), len(lb))):
        x = la[i] if i < len(la) else "<missing>"
        y = lb[i] if i < len(lb) else "<missing>"
        if x != y:
            out += [f"body line {i + 1}:", f"  -O0: {x}", f"  -O2: {y}"]
            shown += 1
            if shown == 20:
                out.append("(further differences not shown)")
                break
    return False, "\n".join(out) + "\n"


def main() -> int:
    parser = argparse.ArgumentParser(description="Run one NSCAD probe driver at -O0 and -O2 (Section 9 evidence).")
    parser.add_argument("--driver", required=True, metavar="FILE", help="Probe driver .cpp (one file, has main)")
    parser.add_argument("--evidence-dir", required=True, metavar="DIR", help="Where the evidence text files go")
    parser.add_argument("--name", help="Evidence base name (default: driver file stem)")
    parser.add_argument("--commit", help="Kernel commit (default: git log -1 --format=%%h -- nscad)")
    parser.add_argument("--plan", metavar="PLAN.md",
                        help="Apply Q5 ops from plan-vN.md to the base archive before building the kernel")
    parser.add_argument("--timeout", type=float, default=60.0, help="Seconds per run (default 60)")
    parser.add_argument("--root", default=str(DEFAULT_ROOT), help="Repository root (default: this repo)")
    args = parser.parse_args()

    root = Path(args.root).resolve()
    driver = Path(args.driver).resolve()
    evidence_dir = Path(args.evidence_dir).resolve()
    plan_path = Path(args.plan).resolve() if args.plan else None
    try:
        if not driver.is_file() or driver.suffix != ".cpp":
            raise EvidenceError(f"driver {driver} is not an existing .cpp file", EXIT_USAGE)
        if plan_path is not None and not plan_path.is_file():
            raise EvidenceError(f"plan {plan_path} is not an existing file", EXIT_USAGE)
        if evidence_dir == root / "nscad" or root / "nscad" in evidence_dir.parents:
            raise EvidenceError("the evidence dir must not be inside nscad/", EXIT_USAGE)
        if args.timeout <= 0:
            raise EvidenceError("--timeout must be positive", EXIT_USAGE)
        name = args.name or driver.stem
        check_name(name)
        commit = resolve_commit(root, args.commit)
        check_utf8_text(driver)
        stem = free_name(evidence_dir, name, ["{stem}-O0.txt", "{stem}-O2.txt", "{stem}.compare.txt",
                                              "{stem}.commands.txt", "src/{stem}.cpp"])

        def log(msg: str) -> None:
            print(msg, file=sys.stderr)

        texts: dict[str, str] = {}
        commands: list[str] = []
        crashed = False
        q5_sha: str | None = None
        for level in LEVELS:
            if plan_path is not None:
                kernel, q5_sha = build_patched_kernel(root, commit, plan_path, level, log)
                bin_dir = patched_commit_dir(commit, q5_sha) / "bin"
                extra_headers = [("plan", plan_path.name), ("q5_sha256", q5_sha)]
            else:
                kernel = build_kernel(root, commit, level, log)
                bin_dir = commit_dir(commit) / "bin"
                extra_headers = None
            if not commands:
                commands.append(kernel_commands(kernel)[0])
                if plan_path is not None and q5_sha is not None:
                    commands.append(f"# apply Q5 ops from {plan_path.name} (q5_sha256={q5_sha})")
            commands += kernel_commands(kernel)[1:]
            bin_dir.mkdir(parents=True, exist_ok=True)
            exe = bin_dir / f"probe-{stem}-{level_tag(level)}"
            compile_cmd = [kernel.cxx, *kernel.flags, str(driver), str(kernel.lib), "-o", str(exe)]
            commands.append(shlex.join(compile_cmd))
            rc, out, err, _ = run_cmd(compile_cmd)
            if rc != 0:
                raise EvidenceError(f"driver build failed at {level} (exit {rc}):\n{tail(out + err)}", EXIT_BUILD)
            commands.append(f"{shlex.quote(str(exe))}  # timeout {args.timeout:g}s")
            rc, out, err, timed_out = run_cmd([str(exe)], timeout=args.timeout)
            if timed_out or rc != 0:
                crashed = True
            texts[level] = header(
                "run_probe.py", kernel, [(f"driver {driver.name}", driver)], extra_headers=extra_headers
            ) + run_block(f"{exe.name}", rc, timed_out, ascii_text(out), ascii_text(err))
    except EvidenceError as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return exc.code

    same, cmp_text = compare(stem, texts["-O0"], texts["-O2"])
    try:
        write_new(evidence_dir / f"{stem}-O0.txt", texts["-O0"])
        write_new(evidence_dir / f"{stem}-O2.txt", texts["-O2"])
        write_new(evidence_dir / f"{stem}.compare.txt", cmp_text)
        write_new(evidence_dir / f"{stem}.commands.txt", "\n".join(commands) + "\n")
        dst = evidence_dir / "src" / f"{stem}.cpp"
        if dst.exists():
            raise EvidenceError(f"refusing to overwrite {dst}", EXIT_USAGE)
        dst.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(driver, dst)
    except EvidenceError as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return exc.code

    print(f"commit {commit[:12]}; evidence {evidence_dir}/{stem}-O0.txt, {stem}-O2.txt, "
          f"{stem}.compare.txt, {stem}.commands.txt, src/{stem}.cpp")
    if crashed:
        print("RESULT: CRASH, TIMEOUT OR NON-ZERO EXIT (exit 4)")
        return EXIT_CRASH
    print("RESULT: IDENTICAL at -O0 and -O2" if same else "RESULT: DIFFERENT between -O0 and -O2")
    return EXIT_OK if same else EXIT_FAIL


if __name__ == "__main__":
    sys.exit(main())
