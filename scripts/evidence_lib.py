#!/usr/bin/env python3
"""
Shared helpers for the NSCAD_WIKI evidence scripts (run_probe.py, run_red_test.py),
AGENTS.md Section 9 (Evidence Rule).

This module is a library, not a command. It:
  - resolves the base commit (default: git log -1 --format=%h -- nscad) to a full sha;
  - materializes that commit once with "git archive <sha> nscad | tar -x" into
    /tmp/nscad-evidence/<sha>/src (cached; never touches the working tree);
  - configures and builds only the kernel library (cmake -G Ninja, NSCAD_BUILD_TESTS=OFF,
    CMAKE_CXX_FLAGS=-O0 or -O2, target kernel) in /tmp/nscad-evidence/<sha>/build-O0|O2;
  - returns the kernel compile flags from compile_commands.json, so a driver or test is
    compiled exactly like the kernel at the same -O level;
  - writes deterministic, pure ASCII evidence text (no wall-clock time) and never
    overwrites evidence (name, name-2, name-3, ...).
Every compiled binary stays under /tmp/nscad-evidence/. Everything here is pure ASCII.
"""

from __future__ import annotations

import hashlib
import json
import os
import re
import shlex
import shutil
import subprocess
import sys
from dataclasses import dataclass, field
from pathlib import Path

from nscad_wiki_lib import DEFAULT_ROOT, SHA_RE, git, nscad_head, write_text

CACHE_ROOT = Path("/tmp/nscad-evidence")
LEVELS = ("-O0", "-O2")
NAME_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9_.-]{0,63}$")
ANSI_RE = re.compile(r"\x1b\[[0-9;]*[A-Za-z]")
LIB_NAME = "libnscad_kernel.a"
DROP_WITH_VALUE = ("-o", "-MT", "-MF", "-MQ")
DROP_ALONE = ("-c", "-MD", "-MMD")

# Exit codes shared by the evidence scripts.
EXIT_OK = 0
EXIT_FAIL = 1
EXIT_USAGE = 2
EXIT_BUILD = 3


class EvidenceError(Exception):
    """Raised for a usage problem (exit 2) or a kernel build problem (exit 3)."""

    def __init__(self, message: str, code: int) -> None:
        super().__init__(message)
        self.code = code


@dataclass
class Kernel:
    commit: str
    level: str
    src_dir: Path
    build_dir: Path
    lib: Path
    cxx: str
    compiler: str
    flags: list[str] = field(default_factory=list)

    @property
    def ndebug(self) -> str:
        return "defined" if any(f == "-DNDEBUG" or f.startswith("-DNDEBUG=") for f in self.flags) else "not defined"


# ---------------------------------------------------------------------------
# Small helpers
# ---------------------------------------------------------------------------

def level_tag(level: str) -> str:
    return level.lstrip("-")


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def ascii_text(text: str) -> str:
    """Strip ANSI color codes; escape every other control or non-ASCII character as \\xNN or \\uNNNN."""
    text = ANSI_RE.sub("", text.replace("\r\n", "\n"))
    out: list[str] = []
    for ch in text:
        o = ord(ch)
        if ch in ("\n", "\t") or 0x20 <= o <= 0x7E:
            out.append(ch)
        elif o <= 0xFF:
            out.append(f"\\x{o:02x}")
        else:
            out.append(f"\\u{o:04x}")
    return "".join(out)


def run_cmd(cmd: list[str], cwd: Path | None = None, timeout: float | None = None) -> tuple[int | None, str, str, bool]:
    """Run cmd; returns (returncode, stdout, stderr, timed_out). returncode < 0 is a signal."""
    try:
        proc = subprocess.run(cmd, cwd=str(cwd) if cwd else None, stdout=subprocess.PIPE,
                              stderr=subprocess.PIPE, timeout=timeout)
    except subprocess.TimeoutExpired as exc:
        out = (exc.stdout or b"").decode("utf-8", errors="replace")
        err = (exc.stderr or b"").decode("utf-8", errors="replace")
        return None, out, err, True
    except OSError as exc:
        return 127, "", f"cannot run {cmd[0]}: {exc}", False
    return (proc.returncode, proc.stdout.decode("utf-8", errors="replace"),
            proc.stderr.decode("utf-8", errors="replace"), False)


def tail(text: str, n: int = 40) -> str:
    lines = [ln for ln in text.splitlines() if ln.strip()]
    return "\n".join(lines[-n:])


def find_ninja() -> str | None:
    found = shutil.which("ninja")
    if found:
        return found
    cand = Path(sys.executable).resolve().parent / "ninja"
    if cand.is_file():
        return str(cand)
    cand = Path(sys.executable).parent / "ninja"
    return str(cand) if cand.is_file() else None


def check_utf8_text(path: Path) -> None:
    """Evidence copies must be UTF-8 text without NUL bytes (archive_audit.py rejects binaries)."""
    raw = path.read_bytes()
    try:
        raw.decode("utf-8")
    except UnicodeDecodeError:
        raise EvidenceError(f"{path} is not valid UTF-8 text", EXIT_USAGE) from None
    if b"\x00" in raw:
        raise EvidenceError(f"{path} contains NUL bytes", EXIT_USAGE)


def check_name(name: str) -> None:
    if not NAME_RE.match(name):
        raise EvidenceError(f"invalid evidence name {name!r} (must match {NAME_RE.pattern})", EXIT_USAGE)


def check_level(level: str) -> None:
    if level not in LEVELS:
        raise EvidenceError(f"invalid optimization level {level!r} (expected one of {LEVELS})", EXIT_USAGE)


# ---------------------------------------------------------------------------
# Commit and source copy
# ---------------------------------------------------------------------------

def resolve_commit(root: Path = DEFAULT_ROOT, commit: str | None = None) -> str:
    """Full sha of commit (default: the last commit that touched nscad/)."""
    ref = commit or nscad_head(root)
    if not ref:
        raise EvidenceError("cannot determine the nscad base commit (git log -1 -- nscad failed)", EXIT_USAGE)
    if not SHA_RE.match(ref):
        raise EvidenceError(f"commit must be a hex sha (7-40 chars), got {ref!r}", EXIT_USAGE)
    rc, out = git(root, "rev-parse", "--verify", "--quiet", ref + "^{commit}")
    full = out.strip()
    if rc != 0 or not re.fullmatch(r"[0-9a-f]{40}", full):
        raise EvidenceError(f"commit {ref!r} not found in {root}", EXIT_USAGE)
    rc, out = git(root, "cat-file", "-e", full + ":nscad/CMakeLists.txt")
    if rc != 0:
        raise EvidenceError(f"commit {full[:12]} has no nscad/CMakeLists.txt", EXIT_USAGE)
    return full


def commit_dir(commit: str) -> Path:
    return CACHE_ROOT / commit


def patched_commit_dir(commit: str, q5_sha: str) -> Path:
    return CACHE_ROOT / f"{commit}-plan-{q5_sha[:12]}"


def _extract_archive_to(root: Path, commit: str, dest: Path) -> None:
    archive = subprocess.Popen(["git", "archive", commit, "nscad"], cwd=str(root), stdout=subprocess.PIPE,
                               stderr=subprocess.PIPE)
    untar = subprocess.Popen(["tar", "-x", "-f", "-", "-C", str(dest)], stdin=archive.stdout,
                             stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    assert archive.stdout is not None
    archive.stdout.close()
    _, tar_err = untar.communicate()
    _, git_err = archive.communicate()
    if archive.returncode != 0 or untar.returncode != 0:
        msg = (git_err + tar_err).decode("utf-8", errors="replace").strip()
        raise EvidenceError(f"git archive {commit[:12]} nscad | tar -x failed: {msg}", EXIT_BUILD)


def materialize(root: Path, commit: str) -> Path:
    """Extract nscad/ of commit into /tmp/nscad-evidence/<sha>/src once; returns the nscad dir."""
    base = commit_dir(commit)
    src = base / "src"
    nscad = src / "nscad"
    stamp = base / "src.complete"
    if stamp.is_file() and (nscad / "CMakeLists.txt").is_file():
        return nscad
    if src.exists():
        shutil.rmtree(src)
    partial = base / "src.partial"
    if partial.exists():
        shutil.rmtree(partial)
    partial.mkdir(parents=True)
    try:
        _extract_archive_to(root, commit, partial)
    except EvidenceError:
        shutil.rmtree(partial, ignore_errors=True)
        raise
    partial.rename(src)
    write_text(stamp, commit + "\n")
    return nscad


def materialize_patched(root: Path, commit: str, plan_path: Path, q5_sha: str) -> Path:
    """Extract commit into /tmp/nscad-evidence/<sha>-plan-<q5_sha12>/src and apply Q5 ops once."""
    import run_plan_dryrun

    base = patched_commit_dir(commit, q5_sha)
    src = base / "src"
    nscad = src / "nscad"
    stamp = base / "src.complete"
    want_stamp = f"{commit} {q5_sha}\n"
    if (
        stamp.is_file()
        and (nscad / "CMakeLists.txt").is_file()
        and stamp.read_text(encoding="utf-8", errors="replace") == want_stamp
    ):
        return nscad
    if src.exists():
        shutil.rmtree(src)
    partial = base / "src.partial"
    if partial.exists():
        shutil.rmtree(partial)
    partial.mkdir(parents=True)
    try:
        _extract_archive_to(root, commit, partial)
        plan_text = plan_path.read_text(encoding="utf-8")
        _, probs = run_plan_dryrun.apply_q5_ops(partial, plan_text, label=plan_path.name)
        if probs:
            raise EvidenceError(
                f"failed to apply Q5 ops from {plan_path.name}:\n" + "\n".join(probs[:20]),
                EXIT_BUILD,
            )
    except EvidenceError:
        shutil.rmtree(partial, ignore_errors=True)
        raise
    partial.rename(src)
    write_text(stamp, want_stamp)
    return nscad


def archive_command(commit: str, src_root: Path | None = None) -> str:
    dest = src_root if src_root is not None else (commit_dir(commit) / "src")
    return f"git archive {commit} nscad | tar -x -f - -C {dest}"


# ---------------------------------------------------------------------------
# Kernel build
# ---------------------------------------------------------------------------

def cache_value(build_dir: Path, key: str) -> str:
    cache = build_dir / "CMakeCache.txt"
    if not cache.is_file():
        return ""
    for ln in cache.read_text(encoding="utf-8", errors="replace").splitlines():
        if ln.startswith(key + ":"):
            return ln.split("=", 1)[1] if "=" in ln else ""
    return ""


def configure_command(nscad: Path, build_dir: Path, level: str, ninja: str) -> list[str]:
    return ["cmake", "-S", str(nscad), "-B", str(build_dir), "-G", "Ninja",
            f"-DCMAKE_MAKE_PROGRAM={ninja}", "-DNSCAD_BUILD_TESTS=OFF", f"-DCMAKE_CXX_FLAGS={level}"]


def build_command(build_dir: Path) -> list[str]:
    return ["cmake", "--build", str(build_dir), "--target", "kernel"]


def kernel_flags(build_dir: Path, nscad: Path) -> list[str]:
    """Compile flags of one kernel source (compiler, -o, -c, dependency and source args removed)."""
    db = build_dir / "compile_commands.json"
    if not db.is_file():
        raise EvidenceError(f"{db} missing after configure", EXIT_BUILD)
    entries = json.loads(db.read_text(encoding="utf-8"))
    src_prefix = str((nscad / "src").resolve()) + os.sep
    for e in entries:
        f = str(Path(e.get("directory", "."), e["file"]).resolve())
        if not f.startswith(src_prefix) or not f.endswith(".cpp"):
            continue
        argv = e["arguments"] if "arguments" in e else shlex.split(e["command"])
        out: list[str] = []
        skip = False
        for a in argv[1:]:
            if skip:
                skip = False
                continue
            if a in DROP_WITH_VALUE:
                skip = True
                continue
            if a in DROP_ALONE or a == e["file"] or a == f:
                continue
            out.append(a)
        return out
    raise EvidenceError(f"no kernel source under {src_prefix} in {db}", EXIT_BUILD)


def _build_kernel_in(commit: str, nscad: Path, build_dir: Path, level: str, stamp_text: str, log=print) -> Kernel:
    stamp = build_dir / "kernel.complete"
    ninja = find_ninja()
    if ninja is None:
        raise EvidenceError("ninja not found (PATH or next to the running python3)", EXIT_BUILD)
    need_build = (
        not stamp.is_file()
        or stamp.read_text(encoding="utf-8", errors="replace") != stamp_text
    )
    if need_build:
        steps = (configure_command(nscad, build_dir, level, ninja), build_command(build_dir))
        build_log: list[str] = []
        for cmd in steps:
            log("$ " + shlex.join(cmd))
            rc, out, err, _ = run_cmd(cmd)
            build_log.append("$ " + shlex.join(cmd) + "\n" + out + err)
            write_text(build_dir / "evidence-build.log", ascii_text("\n".join(build_log)))
            if rc != 0:
                raise EvidenceError(f"kernel build failed at {level} (exit {rc}):\n{tail(out + err)}", EXIT_BUILD)
    libs = sorted(build_dir.rglob(LIB_NAME))
    if len(libs) != 1:
        raise EvidenceError(f"expected one {LIB_NAME} under {build_dir}, found {len(libs)}", EXIT_BUILD)
    if need_build:
        write_text(stamp, stamp_text)
    cxx = cache_value(build_dir, "CMAKE_CXX_COMPILER") or "c++"
    rc, out, err, _ = run_cmd([cxx, "--version"])
    compiler = (out.splitlines() or ["unknown"])[0].strip() if rc == 0 else "unknown"
    return Kernel(commit, level, nscad, build_dir, libs[0], cxx, compiler, kernel_flags(build_dir, nscad))


def build_kernel(root: Path, commit: str, level: str, log=print) -> Kernel:
    """Materialize commit and build the kernel library at level; cached per (commit, level)."""
    check_level(level)
    nscad = materialize(root, commit)
    build_dir = commit_dir(commit) / f"build-{level_tag(level)}"
    return _build_kernel_in(commit, nscad, build_dir, level, f"{commit} {level}\n", log=log)


def build_patched_kernel(root: Path, commit: str, plan_path: Path, level: str, log=print) -> tuple[Kernel, str]:
    """Materialize commit, apply non-test Q5 ops from plan_path, and build kernel; cached per (commit, q5_sha, level)."""
    import plan_schema

    check_level(level)
    if not plan_path.is_file():
        raise EvidenceError(f"plan file {plan_path} not found", EXIT_USAGE)
    check_utf8_text(plan_path)
    plan_text = plan_path.read_text(encoding="utf-8")
    q5_sha = plan_schema.q5_production_sha256(plan_text, plan_path.name)
    if not q5_sha:
        raise EvidenceError(
            f"plan {plan_path.name} has no non-test Q5 ops (cannot build Q5-patched kernel)",
            EXIT_USAGE,
        )
    nscad = materialize_patched(root, commit, plan_path, q5_sha)
    build_dir = patched_commit_dir(commit, q5_sha) / f"build-{level_tag(level)}"
    kernel = _build_kernel_in(commit, nscad, build_dir, level, f"{commit} {q5_sha} {level}\n", log=log)
    return kernel, q5_sha


def kernel_commands(kernel: Kernel) -> list[str]:
    """The commands that produce kernel.lib, for the .commands.txt evidence file."""
    ninja = find_ninja() or "ninja"
    return [archive_command(kernel.commit, kernel.src_dir.parent),
            shlex.join(configure_command(kernel.src_dir, kernel.build_dir, kernel.level, ninja)),
            shlex.join(build_command(kernel.build_dir))]


# ---------------------------------------------------------------------------
# Evidence text
# ---------------------------------------------------------------------------

def header(
    tool: str,
    kernel: Kernel,
    inputs: list[tuple[str, Path]],
    extra_headers: list[tuple[str, str]] | None = None,
) -> str:
    """Deterministic header: commit, compiler, flags, input sha256; no wall-clock time."""
    lines = [
        "# NSCAD evidence (AGENTS.md Section 9)",
        f"tool: scripts/{tool}",
        f"commit: {kernel.commit}",
    ]
    if extra_headers:
        for k, v in extra_headers:
            lines.append(f"{k}: {v}")
    lines += [
        f"compiler: {kernel.compiler}",
        f"opt_level: {kernel.level}",
        f"ndebug: {kernel.ndebug}",
        f"kernel_lib: {kernel.lib}",
        "flags: " + shlex.join(kernel.flags),
    ]
    for label, path in inputs:
        lines.append(f"input: {label} sha256={sha256_file(path)}")
    return ascii_text("\n".join(lines)) + "\n"


def free_name(evidence_dir: Path, name: str, patterns: list[str]) -> str:
    """name, name-2, name-3, ... : the first stem for which no evidence path exists yet.

    patterns are relative paths with a {stem} placeholder, for example "{stem}-O0.txt"."""
    k = 1
    while True:
        stem = name if k == 1 else f"{name}-{k}"
        if not any((evidence_dir / p.format(stem=stem)).exists() for p in patterns):
            return stem
        k += 1


def write_new(path: Path, text: str) -> None:
    """Write pure ASCII text to a file that must not exist yet."""
    if path.exists():
        raise EvidenceError(f"refusing to overwrite {path}", EXIT_USAGE)
    write_text(path, ascii_text(text))


def run_block(label: str, rc: int | None, timed_out: bool, out: str, err: str) -> str:
    if timed_out:
        status = "TIMEOUT"
    elif rc is not None and rc < 0:
        status = f"SIGNAL {-rc}"
    else:
        status = f"EXIT {rc}"
    return f"run: {label}\nstatus: {status}\n--- stdout ---\n{out}" + ("" if out.endswith("\n") or not out else "\n") + \
        f"--- stderr ---\n{err}" + ("" if err.endswith("\n") or not err else "\n") + "--- end ---\n"
