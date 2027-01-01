#!/usr/bin/env python3
"""
Deterministic pure-Python orchestrator for the NSCAD_WIKI audit pipeline.

Replaces the LLM manager (nscad-orkestrator) so orchestration never suffers context
compaction, never improvises around a failing gate, and can never edit repo files.

Invariants:
  - Never edits nscad/, scripts/, packs/, AGENTS.md, audits/, actions/, wiki/,
    or /tmp/nscad-plan/* directly.
  - Writes only its own state JSON under --state-dir (default /tmp/nscad-run/).
  - Never runs git commit, git push, git reset, or forbidden commands (AGENTS.md Section 5).
  - Drives workers strictly through Herdr CLI (hc run --bg / hc wait / hc read / hc kill / hc rm).
  - Stops cleanly at human checkpoints (gate1, checkpoint1, batch-meta-checkpoint, checkpoint2)
    and on any gate/script refusal or exhausted revision round.

Usage:
  python3 scripts/run_unit.py --list-steps
  python3 scripts/run_unit.py --unit <topic> [--batch N] [--from <step>] [--until <step>]
                              [--decisions-file FILE] [--approve-gate1]
                              [--ctest P/T] [--kernel-tests P/T]
                              [--space SPACE_ID] [--herdr-app-bin PATH] [--hidden] [--launch-tab]
                              [--root DIR] [--hc-bin PATH] [--state-dir DIR] [--dry-run]
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path
from typing import Any

sys.path.insert(0, str(Path(__file__).resolve().parent))

import evidence_check as evc  # noqa: E402
import nscad_wiki_lib as lib  # noqa: E402
import plan_schema  # noqa: E402

MAX_P3_DRYRUN_ATTEMPTS = 3

STEPS: tuple[str, ...] = (
    "pre-p1",
    "p1-tables",
    "p1-wave1",
    "p1-summary",
    "p1-wave2",
    "p1-merge",
    "p1-web",
    "post-p1",
    "p2-verify",
    "p2-verdict",
    "post-p2",
    "p12-archive",
    "p3-plan",
    "post-p3",
    "gate1",
    "archive-plan",
    "p4-implement",
    "post-p4",
    "checkpoint1",
    "p4b-index",
    "p4b-meta",
    "p5-close",
    "post-p5",
    "checkpoint2",
)

QUOTA_FALLBACKS: dict[str, dict[str, str]] = {
    "nscad-dogrulayici": {
        "kind": "minimax",
        "tool": "grok",
        "model": "composer-2.5",
        "template": "nscad-dogrulayici",
    },
    "nscad-web-arastirmaci": {
        "kind": "minimax",
        "tool": "grok",
        "model": "composer-2.5",
        "template": "nscad-web-arastirmaci",
    },
    "nscad-karsilastirici": {
        "kind": "minimax",
        "tool": "grok",
        "model": "grok-4.7",
        "template": "nscad-karsilastirici",
    },
    "nscad-plan-inceleyici": {
        "kind": "minimax",
        "tool": "grok",
        "model": "grok-4.7",
        "template": "nscad-plan-inceleyici",
    },
}

TEMPLATES_DIR = Path.home() / ".config" / "herdr-core" / "templates"
DEFAULT_STATE_DIR = Path("/tmp/nscad-run")
DEFAULT_HC_BIN = "/Users/ibrahim/.local/bin/hc"
DEFAULT_HERDR_APP_BIN = "/Users/ibrahim/.local/bin/herdr-app"
GROK_BIN = "/Users/ibrahim/.local/bin/grok"
AGY_BIN = "/Users/ibrahim/.local/bin/agy"
WAIT_CAP_RETRIES = 40
UNIT_NAME_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._-]*$")


class PipelineStop(Exception):
    """Controlled pipeline stop (gate fail, refusal, missing prerequisite, or blocked worker)."""


class HumanStop(Exception):
    """Clean exit-0 pause for a human approval or commit checkpoint."""


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def run_cmd(
    args: list[str],
    cwd: Path,
    timeout: int | None = None,
    dry_run: bool = False,
) -> tuple[int, str]:
    if dry_run:
        print(f"[DRY-RUN] cwd={cwd} cmd={' '.join(args)}")
        return 0, ""
    proc = subprocess.run(
        args,
        cwd=str(cwd),
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
        errors="replace",
        timeout=timeout,
    )
    return proc.returncode, proc.stdout


def detect_quota_error(template: str, screen_text: str) -> str | None:
    """Return the matched quota error label for the template's own quota kind, or None."""
    spec = QUOTA_FALLBACKS.get(template)
    if spec is None:
        return None
    if spec["kind"] == "minimax":
        if "42212" in screen_text:
            return "42212"
        if "usage limit reached" in screen_text.lower():
            return "Usage limit reached"
        return None
    if spec["kind"] == "agy":
        for pat in (
            "NON_RETRYABLE_QUOTA_EXCEEDED",
            "quota exceeded",
            "Quota exhausted",
            "quota limit reached",
            "quota limit",
        ):
            if pat.lower() in screen_text.lower():
                return pat
        return None
    return None


def is_verified_research(path: Path) -> bool:
    if not path.is_file():
        return False
    try:
        raw = path.read_bytes()
    except OSError:
        return False
    if len(raw) < 200:
        return False
    if any(b > 0x7E or (b < 0x20 and b not in (9, 10, 13)) for b in raw):
        return False
    text = raw.decode("ascii")
    has_heading = bool(re.search(r"(?m)^#\s+\S", text))
    has_url = ("https://" in text) or ("http://" in text)
    has_date = bool(re.search(r"\b20\d\d-\d\d-\d\d\b", text))
    has_quote = (">" in text) or ('"' in text)
    return has_heading and has_url and has_date and has_quote


def safe_worker_name(name: str, max_len: int = 29) -> str:
    """Ensure a Herdr worker name fits within max_len (default 29, leaving room for -fb <= 32)."""
    if len(name) <= max_len:
        return name
    digest = hashlib.sha256(name.encode("utf-8")).hexdigest()[:6]
    prefix = name[: max_len - 7].rstrip("-_.")
    if not prefix:
        prefix = "w"
    return f"{prefix}-{digest}"


def fallback_worker_name(name: str) -> str:
    """Build a valid Herdr terminal name (<= 32 chars) for a quota fallback worker."""
    if len(name) + 3 <= 32:
        return f"{name}-fb"
    return f"{safe_worker_name(name, 29)}-fb"


ANSI_RE = re.compile(r"\x1b\[[0-9;?]*[A-Za-z]")


def parse_p4_counts(text: str) -> dict[str, str | None]:
    """Parse ctest and kernel_tests P/T counts from post-p4 or worker output."""
    clean = ANSI_RE.sub("", text)
    ctest_pt: str | None = None
    kernel_pt: str | None = None

    m = re.search(r"(\d+)\s+tests?\s+failed\s+out\s+of\s+(\d+)", clean, re.IGNORECASE)
    if m:
        failed, total = int(m.group(1)), int(m.group(2))
        if total > 0:
            ctest_pt = f"{total - failed}/{total}"
    if ctest_pt is None:
        m = re.search(r"\bctest[^0-9\n]*(\d+/\d+)\b", clean, re.IGNORECASE)
        if m:
            ctest_pt = m.group(1)

    m = re.search(r"Total Tests:\s*(\d+)\s*\|\s*Passed:\s*(\d+)\s*\|\s*Failed:\s*(\d+)", clean)
    if m:
        total, passed, failed = int(m.group(1)), int(m.group(2)), int(m.group(3))
        if total > 0 and failed == 0:
            kernel_pt = f"{passed}/{total}"
    if kernel_pt is None:
        m = re.search(r"\bkernel_tests[^0-9\n]*(\d+/\d+)\b", clean, re.IGNORECASE)
        if m:
            kernel_pt = m.group(1)
    if kernel_pt is None:
        m = re.search(r"(\d+)\s+passed,\s*(\d+)\s+failed", clean, re.IGNORECASE)
        if m:
            passed, failed = int(m.group(1)), int(m.group(2))
            kernel_pt = f"{passed}/{passed + failed}"
    return {"ctest": ctest_pt, "kernel_tests": kernel_pt}


def parse_batch_numbers(output: str) -> tuple[list[str], int]:
    """Parse plan_batches.py --next output into (batch_ids, remaining_approved)."""
    next_ids: list[str] = []
    remaining = 0
    for ln in output.splitlines():
        s = ln.strip()
        if s.startswith("Next batch:"):
            rest = s.split(":", 1)[1].strip()
            if rest.lower() != "none":
                next_ids = [tok.strip() for tok in rest.split(",") if tok.strip()]
        elif s.startswith("Remaining APPROVED:"):
            m = re.search(r"(\d+)", s)
            if m:
                remaining = int(m.group(1))
    return next_ids, remaining


def parse_git_status_paths(status_output: str) -> list[str]:
    """Extract repo-relative file paths from `git status --short -uall` output."""
    paths: list[str] = []
    for ln in status_output.splitlines():
        if len(ln) < 4:
            continue
        entry = ln[3:].strip()
        if " -> " in entry:
            entry = entry.split(" -> ", 1)[1].strip()
        if entry.startswith('"') and entry.endswith('"'):
            entry = entry[1:-1]
        if entry:
            paths.append(entry)
    return sorted(set(paths))


def load_pack_passes(root: Path) -> list[dict[str, Any]]:
    pack_path = root / "packs" / "nscad" / "pack.json"
    pack = json.loads(pack_path.read_text(encoding="utf-8"))
    passes_path = root / pack["paths"]["passes"]
    return json.loads(passes_path.read_text(encoding="utf-8"))


def project_rules_text() -> str:
    return (
        "Project rules: never use python3 -c, python3 -, heredoc/here-string to python, "
        "node -e, sed -i, perl -i, or --no-verify; never git commit/push/reset; "
        "never download/read GPL/LGPL/AGPL source code; stay pure 2D geometric CAD kernel; "
        "write pure ASCII English into repo files; "
        "in plan-vN.md never write relative .md markdown links (use backticked repo-root paths instead); "
        "no subagents."
    )


NO_HC_SEND_NOTE = (
    "Do not call hc send; write your output file and stop "
    "(run_unit.py polls completion directly). No subagents."
)


def _flush_tty_stdin() -> None:
    """Best-effort defense-in-depth: discard any queued TTY stdin bytes before returning to zsh."""
    try:
        if not sys.stdin or not sys.stdin.isatty():
            return
        import termios  # POSIX only

        termios.tcflush(sys.stdin.fileno(), termios.TCIFLUSH)
    except Exception:
        pass


def _report_end_status(root: Path) -> list[str]:
    """Read-only end-of-run git status summary (never edits files or makes decisions)."""
    if not lib.is_git_root(root):
        return []
    rc, out = lib.git(root, "status", "--short")
    if rc != 0:
        print(f"[summary] git status: unavailable (exit {rc})", flush=True)
        return []
    lines = [ln for ln in out.splitlines() if ln.strip()]
    if not lines:
        print("[summary] git status: clean", flush=True)
    else:
        preview = ", ".join(lines[:10])
        suffix = f" (+{len(lines) - 10} more)" if len(lines) > 10 else ""
        print(f"[summary] git status ({len(lines)} entries): {preview}{suffix}", flush=True)
    return lines


def evidence_brief(manager_id: str, evidence_dir: str, extra: str = "") -> str:
    _ = manager_id
    parts = [
        "Read /Users/ibrahim/NSCAD_WIKI/AGENTS.md Section 9 (Evidence Rule) in full and tag every claim.",
        f"Evidence folder: {evidence_dir}.",
        "Read /Users/ibrahim/NSCAD_WIKI/lessons.md in full (pending Tree branches carry no contract).",
    ]
    if extra:
        parts.append(extra)
    parts.append(project_rules_text())
    parts.append(NO_HC_SEND_NOTE)
    return " ".join(parts)


def round1_plan_brief(manager_id: str, evidence_dir: str, extra: str = "") -> str:
    _ = manager_id
    parts = [
        "Read /Users/ibrahim/NSCAD_WIKI/AGENTS.md Section 9 (Evidence Rule) in full and tag every claim.",
        f"Evidence folder: {evidence_dir}.",
        "Read plan-prep.md as the primary context bundle (contains batch ACTs, verdict item texts, "
        "selected 5+5 lessons, callers, existing + FrozenBits tests, policy constants, compact verdict hits, "
        "and for pure TEST_GAP batches a TEST_GAP Live Inventory with remaining_gaps).",
        "Measure base values with run_probe.py (no --plan) and post-fix values with run_probe.py --plan plan-v1.md "
        "calling the patched kernel functions (local Q5 copies are forbidden). "
        "On a pure TEST_GAP batch (test_gap_mode=true, nscad/tests/ edits only), close every row in "
        "remaining_gaps and verify new and REWRITE-TEST cases with run_red_test.py --expect-green "
        "(all GREEN on base at -O0 and -O2; NO-OP is allowed only when remaining_gaps is empty).",
        "Do not read full lessons.md, verify.md, verdict.md, or actions/backlog.md; "
        "pending Tree branches carry no contract.",
    ]
    if extra:
        parts.append(extra)
    parts.append(project_rules_text())
    parts.append(NO_HC_SEND_NOTE)
    return " ".join(parts)


def fix_brief(manager_id: str, evidence_dir: str, extra: str = "") -> str:
    _ = manager_id
    parts = [
        f"Pre-review fix turn only (not a new plan). Evidence folder: {evidence_dir}.",
        "Read only the gate failure below, the current plan-vN.md, verdicts-vN.json, plan-prep-q5-vN.md if named, "
        "and named nscad/ lines.",
        "If Q5 changed, re-run post-fix probes with run_probe.py --plan plan-vN.md (no local Q5 copies).",
        "Do not run hc --skill, and do not re-read AGENTS.md Section 9, lessons.md, verdict.md, verify.md, or backlog.",
        "Do not delete scratch or run rm -rf.",
    ]
    if extra:
        parts.append(extra)
    parts.append(project_rules_text())
    parts.append(NO_HC_SEND_NOTE)
    return " ".join(parts)


def rev_brief(manager_id: str, evidence_dir: str, extra: str = "") -> str:
    _ = manager_id
    parts = [
        f"Revision turn only (do not restart Round 1 reads). Evidence folder: {evidence_dir}.",
        "If Q5 changed, re-run post-fix probes with run_probe.py --plan plan-vN.md (no local Q5 copies).",
        "Do not run hc --skill, and do not re-read AGENTS.md Section 9, full lessons.md, verdict.md, verify.md, or full backlog.",
        "Do not delete scratch or run rm -rf.",
    ]
    if extra:
        parts.append(extra)
    parts.append(project_rules_text())
    parts.append(NO_HC_SEND_NOTE)
    return " ".join(parts)


def review_brief(manager_id: str, evidence_dir: str, extra: str = "") -> str:
    _ = manager_id
    parts = [
        f"Independent plan review. Evidence folder: {evidence_dir}.",
        "Judge the plan for engineering correctness and run independent Q5-tree post-fix checks "
        "(run_probe.py --plan plan-vN.md calling the patched kernel functions, and ref_oracle.py with measured_from "
        "on Q5-tree zrev-vN- probe lines; local Q5 copies are forbidden).",
        "Do not rebuild red-test overlays, re-measure base-commit values, re-read dryrun text or archived verdict.md, "
        "grep all of nscad/, re-count schema-locked checks, or run evidence_check.py --kind review "
        "(run_unit.py runs it).",
        "Do not delete scratch or run rm -rf.",
    ]
    if extra:
        parts.append(extra)
    parts.append(project_rules_text())
    parts.append(NO_HC_SEND_NOTE)
    return " ".join(parts)


def clean_scratch_dir(scratch_root: Path, unit_id: str, batch: int, role: str) -> bool:
    """Delete only <scratch_root>/<unit_id>-<batch>-<role> where role is 'pln' or 'rev'."""
    if role not in ("pln", "rev"):
        raise ValueError(f"invalid scratch role: {role!r}")
    root_resolved = scratch_root.resolve()
    target = scratch_root / f"{unit_id}-{batch}-{role}"
    if target.is_symlink():
        if target.parent.resolve() != root_resolved:
            raise ValueError(f"refusing to delete scratch path outside {scratch_root}: {target}")
        target.unlink()
        return True
    if not target.exists():
        return False
    if target.resolve().parent != root_resolved:
        raise ValueError(f"refusing to delete scratch path outside {scratch_root}: {target}")
    shutil.rmtree(target)
    return True


class StateStore:
    def __init__(self, path: Path) -> None:
        self.path = path
        self.data: dict[str, Any] = {}
        if path.is_file():
            self.data = json.loads(path.read_text(encoding="utf-8"))

    def save(self, dry_run: bool = False) -> None:
        if dry_run:
            return
        self.path.parent.mkdir(parents=True, exist_ok=True)
        self.path.write_text(json.dumps(self.data, indent=2, sort_keys=True) + "\n", encoding="utf-8")

    def batch_dict(self, batch: int) -> dict[str, Any]:
        batches = self.data.setdefault("batches", {})
        return batches.setdefault(str(batch), {})


def discover_herdr_space(herdr_app_bin: str, root: Path, dry_run: bool = False) -> str | None:
    """Return the Herdr space ID matching root's folder (or the active space), or None."""
    if not Path(herdr_app_bin).exists():
        return None
    proc = subprocess.run(
        [herdr_app_bin, "ls"],
        cwd=str(root),
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
        errors="replace",
        timeout=15,
    )
    if proc.returncode != 0:
        return None
    try:
        data = json.loads(proc.stdout)
    except json.JSONDecodeError:
        return None
    spaces = data.get("spaces")
    if not isinstance(spaces, list) or not spaces:
        return None
    root_resolved = str(root.resolve())
    for sp in spaces:
        folder = sp.get("folder")
        if folder and str(Path(folder).resolve()) == root_resolved and sp.get("id"):
            return str(sp["id"])
    for sp in spaces:
        if sp.get("active") and sp.get("id"):
            return str(sp["id"])
    return None


def launch_manager_tab(herdr_app_bin: str, space_id: str, unit: str, root: Path, argv: list[str], dry_run: bool) -> None:
    """Open this run_unit.py invocation inside a new visible Herdr tab named ork-<unit>."""
    child_argv = [sys.executable, str(Path(__file__).resolve())]
    for tok in argv:
        if tok == "--launch-tab":
            continue
        child_argv.append(tok)
    cmd = [
        herdr_app_bin, "do", "tab.new",
        "--space", space_id,
        "--name", f"ork-{unit}",
        "--folder", str(root),
        "--argv", json.dumps(child_argv),
    ]
    if dry_run:
        print(f"[DRY-RUN] cwd={root} cmd={' '.join(cmd)}", flush=True)
        return
    rc, out = run_cmd(cmd, cwd=root, timeout=30, dry_run=False)
    if rc != 0:
        raise PipelineStop(f"herdr-app tab.new failed (exit {rc}): {out.strip()}")
    print(f"[herdr] opened manager tab ork-{unit} in space {space_id}: {out.strip()}", flush=True)


def hc_status_state(info: dict[str, Any]) -> str:
    """Normalize worker state from `hc get` JSON (handles both nested status dict and plain string)."""
    top = str(info.get("state") or "").lower()
    if top in ("exited", "finished", "dead", "stopped"):
        ec = info.get("exit_code")
        if isinstance(ec, int) and ec != 0:
            return "error"
        return top
    raw = info.get("status")
    if isinstance(raw, dict):
        val = raw.get("state")
        if val:
            return str(val).lower()
    elif isinstance(raw, str) and raw:
        return raw.lower()
    return top


def is_transient_signin_screen(screen_text: str) -> bool:
    """Return True when agy is mid-handshake on its transient 'Signing in...' screen."""
    return "signing in..." in screen_text.lower()


def is_permission_prompt_screen(screen_text: str) -> bool:
    """Return True when mcode is paused on its live Bash permission approval prompt."""
    low = screen_text.lower()
    if "approval required" not in low:
        return False
    return any(
        tok in low
        for tok in (
            "allow for this conversation",
            "always allow matching actions",
            "run this command?",
        )
    )


def is_working_screen(screen_text: str) -> bool:
    """Return True when a worker screen still shows active work despite a transient idle flash.

    Note: `[stop]` alone is NOT treated as a working or finished signal.
    """
    low = screen_text.lower()
    if "[hc] only its screen: it is working" in low:
        return True
    if re.search(r"(?:^|\s)(?:thinking|loading)(?:\.{1,3}|\s+\d)", low):
        return True
    if re.search(r"\b(?:running\s+code|running\s+command|exploring)\b", low):
        return True
    return False


class HerdrClient:
    def __init__(
        self,
        hc_bin: str,
        cwd: Path,
        dry_run: bool = False,
        space_id: str | None = None,
        signin_poll_sec: float = 2.0,
        max_signin_retries: int = 15,
        permission_poll_sec: float = 5.0,
        quota_settle_polls: int = 5,
        quota_settle_poll_sec: float = 1.5,
        idle_poll_sec: float = 2.0,
        idle_confirm_checks: int = 3,
    ) -> None:
        self.hc_bin = hc_bin
        self.cwd = cwd
        self.dry_run = dry_run
        self.space_id = space_id
        self.signin_poll_sec = signin_poll_sec
        self.max_signin_retries = max_signin_retries
        self.permission_poll_sec = permission_poll_sec
        self.quota_settle_polls = quota_settle_polls
        self.quota_settle_poll_sec = quota_settle_poll_sec
        self.idle_poll_sec = idle_poll_sec
        self.idle_confirm_checks = idle_confirm_checks

    def _space_args(self) -> list[str]:
        if self.space_id:
            return ["--label", f"herdr.space={self.space_id}"]
        return []

    def _run(self, args: list[str], timeout: int = 240) -> tuple[int, str]:
        return run_cmd([self.hc_bin, *args], cwd=self.cwd, timeout=timeout, dry_run=self.dry_run)

    def get(self, name: str) -> dict[str, Any]:
        rc, out = self._run(["get", name], timeout=30)
        if self.dry_run:
            return {"status": "idle", "first_message": {"sent": True}}
        if rc != 0:
            raise PipelineStop(f"hc get {name} failed (exit {rc}): {out.strip()}")
        try:
            return json.loads(out)
        except json.JSONDecodeError as exc:
            raise PipelineStop(f"hc get {name} returned non-JSON: {out[:200]}") from exc

    def read(self, name: str, lines: int = 60) -> str:
        rc, out = self._run(["read", name, "--lines", str(lines)], timeout=30)
        if self.dry_run:
            return ""
        return out if rc == 0 else f"(hc read failed exit {rc}: {out.strip()})"

    def launch(self, name: str, template: str, task: str) -> None:
        if not UNIT_NAME_RE.match(name) or len(name) > 32:
            raise PipelineStop(f"invalid terminal name: {name!r}")
        space_tag = f" (space={self.space_id})" if self.space_id else " (hidden)"
        print(f"[hc] launching {name} ({template}){space_tag}", flush=True)
        rc, out = self._run(
            ["run", "--bg", "--name", name, "--cwd", str(self.cwd), *self._space_args(), template, task],
            timeout=90,
        )
        if self.dry_run:
            return
        if rc != 0:
            raise PipelineStop(f"hc run {name} ({template}) failed (exit {rc}): {out.strip()}")
        info = self.get(name)
        fm = info.get("first_message") or {}
        if fm.get("sent") is False:
            screen = self.read(name, 60)
            raise PipelineStop(
                f"hc run {name}: first_message.sent is false (reason={fm.get('reason')}); "
                f"not resending blindly.\n{screen}"
            )

    def launch_fallback(self, name: str, template: str, task: str) -> dict[str, str]:
        spec = QUOTA_FALLBACKS.get(template)
        if spec is None:
            raise PipelineStop(f"no quota fallback configured for template {template!r}")
        if spec["tool"] == "agy":
            rc, out = run_cmd([AGY_BIN, "usage"], cwd=self.cwd, timeout=30, dry_run=self.dry_run)
            if rc != 0:
                raise PipelineStop(f"agy usage failed before fallback launch (exit {rc}): {out.strip()}")
        tpl_path = TEMPLATES_DIR / f"{spec['template']}.md"
        wrapped = (
            f"First read {tpl_path} in full (ignore its frontmatter command line) and follow it as "
            f"your role instructions. Task: {task} Overwrite any partial output file."
        )
        if spec["tool"] == "grok":
            cmd = [GROK_BIN, "-m", spec["model"], "--always-approve", wrapped]
        else:
            cmd = [AGY_BIN, "--model", spec["model"], "--dangerously-skip-permissions", "-i", wrapped]
        space_tag = f" (space={self.space_id})" if self.space_id else " (hidden)"
        print(f"[hc] launching fallback {name} ({spec['model']}){space_tag}", flush=True)
        rc, out = self._run(
            ["run", "--bg", "--name", name, "--cwd", str(self.cwd), *self._space_args(), "--", *cmd],
            timeout=90,
        )
        if rc != 0:
            raise PipelineStop(f"fallback hc run {name} failed (exit {rc}): {out.strip()}")
        return {"role": template, "model": spec["model"], "name": name}

    def wait_done(
        self,
        names: list[str],
        templates: dict[str, str] | None = None,
        expected_outputs: dict[str, Path] | None = None,
        pre_launch_sigs: dict[str, str | None] | None = None,
    ) -> dict[str, dict[str, Any]]:
        if not names:
            return {}
        print(f"[hc] waiting on {', '.join(names)}...", flush=True)
        if self.dry_run:
            return {n: {"status": "idle"} for n in names}
        pending = list(names)
        results: dict[str, dict[str, Any]] = {}
        retries = 0
        signin_retries: dict[str, int] = {}
        perm_polls: dict[str, int] = {}
        idle_checks: dict[str, int] = {}
        tmpl_map = templates or {}
        exp_map = expected_outputs or {}
        pre_sigs: dict[str, str | None] = {}
        for n, ep in exp_map.items():
            if pre_launch_sigs is not None and n in pre_launch_sigs:
                pre_sigs[n] = pre_launch_sigs[n]
            else:
                pre_sigs[n] = sha256_file(ep) if ep.is_file() else None
        while pending:
            if retries >= WAIT_CAP_RETRIES:
                quota_hits: dict[str, dict[str, Any]] = {}
                for n in pending:
                    tmpl = tmpl_map.get(n)
                    if tmpl and tmpl in QUOTA_FALLBACKS:
                        screen = self.read(n, 25)
                        qerr = detect_quota_error(tmpl, screen)
                        if qerr is not None:
                            quota_hits[n] = {"status": "blocked", "quota_error": qerr}
                if len(quota_hits) == len(pending):
                    results.update(quota_hits)
                    return results
                raise PipelineStop(f"hc wait retry cap exceeded for: {', '.join(pending)}")
            if len(pending) == 1:
                rc, out = self._run(["wait", pending[0]], timeout=210)
            else:
                rc, out = self._run(["wait", "--children", "all"], timeout=210)
            still: list[str] = []
            saw_transient = False
            sleep_sec = 0.0
            for n in pending:
                info = self.get(n)
                st = hc_status_state(info)
                tmpl = tmpl_map.get(n)
                if st in ("working", "running", "starting", "live"):
                    idle_checks[n] = 0
                    if tmpl and tmpl in QUOTA_FALLBACKS:
                        screen = self.read(n, 25)
                        qerr = detect_quota_error(tmpl, screen)
                        if qerr is not None:
                            print(
                                f"[hc] {n} hit quota error ({qerr}) while {st}; stopping wait for fallback.",
                                flush=True,
                            )
                            results[n] = {"status": "blocked", "quota_error": qerr, "raw": info}
                            continue
                    still.append(n)
                elif st == "blocked":
                    idle_checks[n] = 0
                    screen = self.read(n, 25)
                    if tmpl and tmpl in QUOTA_FALLBACKS and detect_quota_error(tmpl, screen) is not None:
                        results[n] = info
                    elif is_permission_prompt_screen(screen):
                        perm_polls[n] = perm_polls.get(n, 0) + 1
                        if perm_polls[n] == 1 or perm_polls[n] % 12 == 0:
                            print(
                                f"[hc] {n} is waiting for permission approval in Herdr "
                                f"(poll {perm_polls[n]}); waiting...",
                                flush=True,
                            )
                        saw_transient = True
                        sleep_sec = max(sleep_sec, self.permission_poll_sec)
                        still.append(n)
                    elif (
                        is_transient_signin_screen(screen)
                        and signin_retries.get(n, 0) < self.max_signin_retries
                    ):
                        signin_retries[n] = signin_retries.get(n, 0) + 1
                        print(
                            f"[hc] {n} is signing in ({signin_retries[n]}/{self.max_signin_retries}); waiting...",
                            flush=True,
                        )
                        saw_transient = True
                        sleep_sec = max(sleep_sec, self.signin_poll_sec)
                        still.append(n)
                    else:
                        results[n] = info
                elif st == "idle" and n in exp_map:
                    screen = self.read(n, 25)
                    if tmpl and tmpl in QUOTA_FALLBACKS:
                        qerr = detect_quota_error(tmpl, screen)
                        if qerr is not None:
                            results[n] = {"status": "blocked", "quota_error": qerr, "raw": info}
                            continue
                    if is_working_screen(screen):
                        idle_checks[n] = 0
                        saw_transient = True
                        sleep_sec = max(sleep_sec, self.idle_poll_sec)
                        still.append(n)
                    else:
                        ep = exp_map[n]
                        cur_sig = sha256_file(ep) if ep.is_file() else None
                        if cur_sig is not None and cur_sig != pre_sigs.get(n):
                            results[n] = info
                        else:
                            idle_checks[n] = idle_checks.get(n, 0) + 1
                            if idle_checks[n] < self.idle_confirm_checks:
                                saw_transient = True
                                sleep_sec = max(sleep_sec, self.idle_poll_sec)
                                still.append(n)
                            else:
                                results[n] = info
                elif st == "idle":
                    screen = self.read(n, 25)
                    if tmpl and tmpl in QUOTA_FALLBACKS:
                        qerr = detect_quota_error(tmpl, screen)
                        if qerr is not None:
                            results[n] = {"status": "blocked", "quota_error": qerr, "raw": info}
                            continue
                    if is_working_screen(screen):
                        idle_checks[n] = 0
                        saw_transient = True
                        sleep_sec = max(sleep_sec, self.idle_poll_sec)
                        still.append(n)
                    else:
                        results[n] = info
                else:
                    results[n] = info
            if saw_transient:
                if sleep_sec > 0:
                    time.sleep(sleep_sec)
            else:
                retries += 1
            if still and rc == 0 and "timeout" in out.lower():
                pending = still
                continue
            pending = still
        return results

    def cleanup(self, name: str) -> None:
        self._run(["kill", name], timeout=30)
        self._run(["rm", name], timeout=30)


def clean_version_dryrun_files(plan_dir: Path, ver: int) -> list[str]:
    """Delete all plan-v<ver>.dryrun* and plan-v<ver>-<k>.dryrun* files, preserving other versions."""
    dryrun_dir = plan_dir / "dryrun"
    if not dryrun_dir.is_dir():
        return []
    pat = re.compile(rf"^plan-v{ver}(?:-[0-9]+)?\.dryrun(?:\..*|-.*)$")
    removed: list[str] = []
    for p in sorted(dryrun_dir.iterdir(), key=lambda x: x.name):
        if (p.is_file() or p.is_symlink()) and pat.fullmatch(p.name):
            p.unlink()
            removed.append(p.name)
    return removed


class Orchestrator:
    def __init__(self, args: argparse.Namespace) -> None:
        self.args = args
        self.root = Path(args.root).resolve() if args.root else lib.DEFAULT_ROOT
        self.unit_id: str = args.unit
        self.batch: int = args.batch or 1
        self.dry_run: bool = bool(args.dry_run)
        self.manager_id = os.environ.get("HC_TERMINAL_ID", "none")
        state_dir = Path(args.state_dir) if args.state_dir else DEFAULT_STATE_DIR
        self.state = StateStore(state_dir / f"{self.unit_id}.state.json")
        if getattr(args, "hidden", False):
            self.space_id: str | None = None
        elif getattr(args, "space", None):
            self.space_id = args.space
        else:
            self.space_id = discover_herdr_space(
                getattr(args, "herdr_app_bin", DEFAULT_HERDR_APP_BIN),
                self.root,
                dry_run=self.dry_run,
            )
        self.hc = HerdrClient(args.hc_bin, self.root, dry_run=self.dry_run, space_id=self.space_id)
        self.units = lib.load_units(self.root)
        self.unit = lib.find_unit(self.units, self.unit_id)
        if self.unit is None:
            raise PipelineStop(f"unit {self.unit_id!r} not found in audits/units.json")
        self.scripts = self.root / "scripts"
        self.audit_dir = Path("/tmp/nscad-audit") / self.unit_id
        self.plan_dir = Path("/tmp/nscad-plan") / f"{self.unit_id}-{self.batch}"
        self.scratch_root = Path("/tmp/nscad-scratch")

    def _py(self, script_name: str, *extra: str, timeout: int | None = None) -> tuple[int, str]:
        return run_cmd(
            [sys.executable, str(self.scripts / script_name), *extra],
            cwd=self.root,
            timeout=timeout,
            dry_run=self.dry_run,
        )

    def _must_py(self, script_name: str, *extra: str, timeout: int | None = None) -> str:
        rc, out = self._py(script_name, *extra, timeout=timeout)
        if rc != 0:
            raise PipelineStop(f"{script_name} {' '.join(extra)} failed (exit {rc}):\n{out}")
        return out

    def _git(self, *extra: str) -> tuple[int, str]:
        return run_cmd(["git", *extra], cwd=self.root, timeout=60, dry_run=self.dry_run)

    def _nscad_head(self) -> str:
        rc, out = self._git("log", "-1", "--format=%h", "--", "nscad")
        if self.dry_run:
            return "dryrun0"
        if rc != 0 or not out.strip():
            raise PipelineStop(f"failed to read nscad HEAD commit: {out}")
        return out.strip()

    def _record_fallback(self, info: dict[str, str]) -> None:
        fbs = self.state.data.setdefault("fallbacks", [])
        fbs.append(info)
        self.state.save(self.dry_run)

    def _run_worker_with_fallback(
        self,
        name: str,
        template: str,
        task: str,
        expected_output: Path | None = None,
        cleanup_on_success: bool = True,
    ) -> str:
        name = safe_worker_name(name)
        pre_sig = (
            sha256_file(expected_output)
            if (expected_output is not None and not self.dry_run and expected_output.is_file())
            else None
        )
        self.hc.launch(name, template, task)
        exp_map = {name: expected_output} if expected_output is not None else None
        sig_map = {name: pre_sig} if expected_output is not None else None
        res = self.hc.wait_done(
            [name], templates={name: template}, expected_outputs=exp_map, pre_launch_sigs=sig_map
        )[name]
        st = hc_status_state(res)
        missing = expected_output is not None and not self.dry_run and not expected_output.is_file()
        if st in ("error", "blocked") or missing or res.get("quota_error"):
            screen = self.hc.read(name, 60)
            qerr = res.get("quota_error") or detect_quota_error(template, screen)
            if qerr is None and template in QUOTA_FALLBACKS and not self.dry_run:
                for _ in range(self.hc.quota_settle_polls):
                    if self.hc.quota_settle_poll_sec > 0:
                        time.sleep(self.hc.quota_settle_poll_sec)
                    screen = self.hc.read(name, 60)
                    qerr = detect_quota_error(template, screen)
                    if qerr is not None:
                        break
            if qerr is not None:
                self.hc.cleanup(name)
                fb_name = fallback_worker_name(name)
                fb_pre_sig = (
                    sha256_file(expected_output)
                    if (expected_output is not None and not self.dry_run and expected_output.is_file())
                    else None
                )
                fb_info = self.hc.launch_fallback(fb_name, template, task)
                self._record_fallback(fb_info)
                fb_exp = {fb_name: expected_output} if expected_output is not None else None
                fb_sig = {fb_name: fb_pre_sig} if expected_output is not None else None
                fb_res = self.hc.wait_done(
                    [fb_name], expected_outputs=fb_exp, pre_launch_sigs=fb_sig
                )[fb_name]
                fb_st = hc_status_state(fb_res)
                fb_missing = expected_output is not None and not self.dry_run and not expected_output.is_file()
                fb_screen = self.hc.read(fb_name, 40)
                if fb_screen.strip():
                    print(f"--- worker {fb_name} report (last 40 lines) ---\n{fb_screen}\n--- end {fb_name} ---", flush=True)
                if fb_st in ("error", "blocked") or fb_missing:
                    raise PipelineStop(
                        f"fallback worker {fb_name} failed (status={fb_st}, missing={fb_missing}); "
                        f"leaving tab open for inspection."
                    )
                if cleanup_on_success:
                    self.hc.cleanup(fb_name)
                return fb_name
            raise PipelineStop(
                f"worker {name} stopped with status={st}, missing_output={missing}; "
                f"leaving tab open for inspection.\n{screen}"
            )
        report = self.hc.read(name, 40)
        if report.strip():
            print(f"--- worker {name} report (last 40 lines) ---\n{report}\n--- end {name} ---", flush=True)
        if cleanup_on_success:
            self.hc.cleanup(name)
        return name

    def _capture_checkpoint(self, pathspec: list[str] | None = None) -> dict[str, Any]:
        rc, head = self._git("rev-parse", "--short", "HEAD")
        head_sha = head.strip() if rc == 0 else ""
        cmd = ["status", "--short", "-uall"]
        if pathspec:
            cmd += ["--", *pathspec]
        rc, status_out = self._git(*cmd)
        if not self.dry_run and rc != 0:
            raise PipelineStop(f"git status failed (exit {rc}): {status_out}")
        paths = parse_git_status_paths(status_out)
        hashes: dict[str, str | None] = {}
        for rel in paths:
            p = self.root / rel
            hashes[rel] = sha256_file(p) if p.is_file() else None
        return {"head": head_sha, "files": paths, "sha256": hashes}

    def _verify_checkpoint_commit(self, label: str, recorded: dict[str, Any], pathspec: list[str] | None = None) -> None:
        if self.dry_run:
            return
        cmd = ["status", "--short"]
        if pathspec:
            cmd += ["--", *pathspec]
        _, st_out = self._git(*cmd)
        if st_out.strip():
            raise PipelineStop(f"{label}: working tree is not clean:\n{st_out}")
        base_ref = recorded.get("base_commit") or recorded.get("head")
        if not base_ref:
            raise PipelineStop(f"{label}: missing base_commit/head in recorded checkpoint")
        diff_cmd = ["diff", "--name-only", base_ref, "HEAD"]
        if pathspec:
            diff_cmd += ["--", *pathspec]
        rc, diff_out = self._git(*diff_cmd)
        if rc != 0:
            raise PipelineStop(f"{label}: git diff failed: {diff_out}")
        committed = sorted(ln.strip() for ln in diff_out.splitlines() if ln.strip())
        expected = sorted(recorded.get("files", []))
        if committed != expected:
            raise PipelineStop(
                f"{label}: committed file list differs from checkpoint.\n"
                f"  expected:  {expected}\n  committed: {committed}"
            )
        mismatches: list[str] = []
        for rel, want_sha in sorted((recorded.get("sha256") or {}).items()):
            p = self.root / rel
            if want_sha is None:
                if p.exists():
                    mismatches.append(f"{rel} (expected deleted, still exists)")
            elif not p.is_file() or sha256_file(p) != want_sha:
                mismatches.append(f"{rel} (sha256 mismatch)")
        if mismatches:
            raise PipelineStop(f"{label}: file contents changed after gate: {', '.join(mismatches)}")

    def step_pre_p1(self) -> None:
        self._must_py("gate_phase.py", "pre-p1", self.unit_id)
        carry_links = self._must_py("unit_backlog.py", "--unit", self.unit_id)
        carry_nolinks = self._must_py("unit_backlog.py", "--unit", self.unit_id, "--no-links")
        self.state.data["carry_over_links"] = carry_links
        self.state.data["carry_over_nolinks"] = carry_nolinks
        self.state.save(self.dry_run)

    def step_p1_tables(self) -> None:
        self._must_py("audit_stage.py", "--tables", "--unit", self.unit_id)

    def _run_wave(self, wave: int) -> None:
        passes = [p for p in load_pack_passes(self.root) if int(p.get("wave", 0)) == wave]
        for p in passes:
            pid = p["id"]
            manifest_path = self.audit_dir / "tables" / "passes" / f"{pid}.json"
            if manifest_path.is_file() and json.loads(manifest_path.read_text(encoding="utf-8")).get("empty"):
                print(f"[SKIP] pass {pid} (empty manifest)")
                continue
            if p.get("batched"):
                batches_tsv = self.audit_dir / "tables" / "batches.tsv"
                if not batches_tsv.is_file():
                    if self.dry_run:
                        continue
                    raise PipelineStop(f"missing {batches_tsv}")
                lines = batches_tsv.read_text(encoding="utf-8").splitlines()[1:]
                for ln in lines:
                    if not ln.strip():
                        continue
                    k = ln.split("\t")[0]
                    pass_out = self.audit_dir / "passes" / pid / f"b{k}" / "cells.md"
                    if not self.dry_run and pass_out.is_file():
                        rc, _ = self._py("gate_phase.py", "post-p1-pass", self.unit_id, "--pass", pid, "--batch", k)
                        if rc == 0:
                            print(f"[resume] reusing verified pass {pid} batch {k}: {pass_out}")
                            continue
                    wname = f"p{wave}-{pid}-{self.unit_id}-b{k}"
                    task = (
                        f"Unit: {self.unit_id}. Pass: {pid}. Batch: {k}. "
                        f"Files: {', '.join(self.unit.get('files', []))}. "
                        f"Carry-over (unverified): {self.state.data.get('carry_over_nolinks', 'None')}. "
                        + evidence_brief(self.manager_id, str(self.audit_dir / "evidence"))
                    )
                    self._run_worker_with_fallback(wname, p["template"], task)
                    self._must_py("gate_phase.py", "post-p1-pass", self.unit_id, "--pass", pid, "--batch", k)
            else:
                pass_out = self.audit_dir / "passes" / pid / "report.md"
                if not self.dry_run and pass_out.is_file():
                    rc, _ = self._py("gate_phase.py", "post-p1-pass", self.unit_id, "--pass", pid)
                    if rc == 0:
                        print(f"[resume] reusing verified pass {pid}: {pass_out}")
                        continue
                wname = f"p{wave}-{pid}-{self.unit_id}"
                extra = "Read wave1-summary.md first." if wave == 2 else ""
                task = (
                    f"Unit: {self.unit_id}. Pass: {pid}. "
                    f"Files: {', '.join(self.unit.get('files', []))}. "
                    f"Carry-over (unverified): {self.state.data.get('carry_over_nolinks', 'None')}. "
                    + evidence_brief(self.manager_id, str(self.audit_dir / "evidence"), extra=extra)
                )
                self._run_worker_with_fallback(wname, p["template"], task)
                self._must_py("gate_phase.py", "post-p1-pass", self.unit_id, "--pass", pid)

    def step_p1_wave1(self) -> None:
        self._run_wave(1)

    def step_p1_summary(self) -> None:
        self._must_py("audit_stage.py", "--summary", "--unit", self.unit_id)

    def step_p1_wave2(self) -> None:
        self._run_wave(2)

    def step_p1_merge(self) -> None:
        self._must_py("audit_stage.py", "--merge", "--unit", self.unit_id)

    def step_p1_web(self) -> None:
        funcs = ", ".join(self.unit.get("functions", []))
        focus = self.unit.get("focus", "")
        out_file = self.audit_dir / "research.md"
        if not self.dry_run and is_verified_research(out_file):
            print(f"[resume] reusing verified {out_file}")
            return
        task = (
            f"Unit: {self.unit_id}. Function family / concepts: {funcs or focus}. "
            f"Output: {out_file}. Strictly blind web research: do not read nscad/, lessons.md, or audits/. "
            f"{project_rules_text()} {NO_HC_SEND_NOTE}"
        )
        self._run_worker_with_fallback(f"web-{self.unit_id}", "nscad-web-arastirmaci", task, expected_output=out_file)

    def step_post_p1(self) -> None:
        self._must_py("gate_phase.py", "post-p1", self.unit_id)

    def step_p2_verify(self) -> None:
        out_file = self.audit_dir / "verify.md"
        task = (
            f"Unit: {self.unit_id}. Input dir: {self.audit_dir}. Output: {out_file}. "
            "Read internal.md (index) and passes/<id>/report.md + passes/probe-matrix/b*/cells.md; "
            "also independently verify concrete Wave 2 (caller-impact, copy-sweep) FINDING rows. "
            + evidence_brief(self.manager_id, str(self.audit_dir / "evidence"))
        )
        self._run_worker_with_fallback(f"dog-{self.unit_id}", "nscad-dogrulayici", task, expected_output=out_file)

    def step_p2_verdict(self) -> None:
        fresh_ub = self._must_py("unit_backlog.py", "--unit", self.unit_id, "--no-links")
        next_line = fresh_ub.strip().splitlines()[-1] if fresh_ub.strip() else ""
        out_file = self.audit_dir / "verdict.md"
        task = (
            f"Unit: {self.unit_id}. Input dir: {self.audit_dir} "
            "(internal.md, passes/, research.md, verify.md, na-justified.md). "
            f"Output: {out_file}. {next_line}. "
            + evidence_brief(self.manager_id, str(self.audit_dir / "evidence"))
        )
        self._run_worker_with_fallback(f"kar-{self.unit_id}", "nscad-karsilastirici", task, expected_output=out_file)

    def step_post_p2(self) -> None:
        self._must_py("gate_phase.py", "post-p2", self.unit_id)

    def step_p12_archive(self) -> None:
        sha = self._nscad_head()
        base_args = ["--mode", "p12", "--unit", self.unit_id, "--sha", sha]
        if self.args.decisions_file:
            base_args += ["--decisions-file", self.args.decisions_file]
            self._must_py("archive_audit.py", *base_args, "--dry-run")
            self._must_py("archive_audit.py", *base_args)
            self._must_py("lint_wiki.py", "--strict")
            return
        rc, out = self._py("archive_audit.py", *base_args, "--dry-run")
        if rc != 0:
            if "in-unit DESIGN_DECISION without a decision" in out:
                raise HumanStop(
                    f"DESIGN DECISIONS REQUIRED - {self.unit_id} has undecided in-unit DESIGN_DECISION item(s) in "
                    f"{self.audit_dir / 'verdict.md'}.\n"
                    f"{out.strip()}\n"
                    f"Write a JSON decisions file and resume with:\n"
                    f"  python3 scripts/run_unit.py --unit {self.unit_id} --from p12-archive "
                    f"--decisions-file <path/to/decisions.json>"
                )
            raise PipelineStop(f"archive_audit.py {' '.join(base_args)} --dry-run failed (exit {rc}):\n{out}")
        self._must_py("archive_audit.py", *base_args)
        self._must_py("lint_wiki.py", "--strict")

    def _run_p3_prereview_gate(self, plan_file: Path, base_sha: str, ver: int) -> tuple[bool, str]:
        clean_version_dryrun_files(self.plan_dir, ver)
        if not plan_file.is_file():
            return False, f"{plan_file.name} was not written"
        text = plan_file.read_text(encoding="utf-8", errors="replace")
        if not plan_schema.is_plan_v2_schema(text):
            return False, f"{plan_file.name} is missing '- **Plan Format:** `plan-v2-schema`' header"
        active_prep = self.plan_dir / ("plan-prep-frozen.json" if ver >= 2 else "plan-prep.json")
        if not active_prep.is_file():
            active_prep = self.plan_dir / "plan-prep.json"
        if (self.root / "scripts" / "plan_prep.py").is_file() and active_prep.is_file():
            q5_rc, q5_out = self._py(
                "plan_prep.py",
                "--q5-scan",
                "--plan", str(plan_file),
                "--prep", str(active_prep),
                "--out-dir", str(self.plan_dir),
            )
            if q5_rc != 0:
                tail = "\n".join(q5_out.strip().splitlines()[-20:])
                return False, f"plan_prep.py --q5-scan failed (exit {q5_rc}):\n{tail}"
        ec_rc, ec_out = self._py(
            "evidence_check.py", "--kind", "plan", "--base-commit", base_sha, str(plan_file)
        )
        if ec_rc != 0:
            tail = "\n".join(ec_out.strip().splitlines()[-30:])
            return False, f"evidence_check.py --kind plan failed (exit {ec_rc}):\n{tail}"
        if (self.root / "scripts" / "run_plan_dryrun.py").is_file():
            dry_rc, dry_out = self._py(
                "run_plan_dryrun.py",
                "--plan", str(plan_file),
                "--out-dir", str(self.plan_dir / "dryrun"),
                "--commit", base_sha,
                "--ctest",
                "--name", f"plan-v{ver}",
                timeout=1800,
            )
            if dry_rc != 0:
                tail = "\n".join(dry_out.strip().splitlines()[-60:])
                return False, f"run_plan_dryrun.py --ctest failed (exit {dry_rc}):\n{tail}"
        return True, "ok"

    def step_p3_plan(self) -> None:
        next_out = self._must_py("plan_batches.py", "--unit", self.unit_id, "--next")
        ids, remaining = parse_batch_numbers(next_out)
        if not ids and not self.dry_run:
            raise HumanStop(f"No remaining APPROVED rows for unit {self.unit_id}.")
        start_out = self._must_py("plan_batches.py", "--unit", self.unit_id, "--start", str(self.batch))
        bstate = self.state.batch_dict(self.batch)
        bstate["act_ids"] = ids
        bstate["remaining_approved"] = remaining
        base_sha = self._nscad_head()
        bstate["base_commit"] = base_sha
        self.state.save(self.dry_run)

        ev_dir = str(self.plan_dir / "evidence")
        ub_out = self._must_py("unit_backlog.py", "--unit", self.unit_id, "--no-links")
        next_act_line = ub_out.strip().splitlines()[-1] if ub_out.strip() else ""

        pln_scratch = self.scratch_root / f"{self.unit_id}-{self.batch}-pln"
        rev_scratch = self.scratch_root / f"{self.unit_id}-{self.batch}-rev"
        draft_verdicts = pln_scratch / "verdicts-draft.json"
        draft_skeleton = pln_scratch / "plan-skeleton.md"

        has_prep_script = (self.root / "scripts" / "plan_prep.py").is_file()
        prep_json = self.plan_dir / "plan-prep.json"
        prep_md = self.plan_dir / "plan-prep.md"
        if has_prep_script and not self.dry_run:
            need_prep = (not prep_json.is_file()) or (not prep_md.is_file())
            need_drafts = (not (self.plan_dir / "plan-v1.md").is_file()) and (
                (not draft_verdicts.is_file()) or (not draft_skeleton.is_file())
            )
            if need_prep or need_drafts:
                self._must_py(
                    "plan_prep.py",
                    "--unit", self.unit_id,
                    "--batch", str(self.batch),
                    "--out-dir", str(self.plan_dir),
                    "--draft-dir", str(pln_scratch),
                )
        v2_mode = has_prep_script or prep_json.is_file()

        for ver in (1, 2, 3):
            plan_file = self.plan_dir / f"plan-v{ver}.md"
            verdicts_file = self.plan_dir / f"verdicts-v{ver}.json"
            review_file = self.plan_dir / f"plan-review-v{ver}.md"
            fixes_file = self.plan_dir / f"review-fixes-v{ver}.json"
            frozen_json = self.plan_dir / "plan-prep-frozen.json"
            frozen_md = self.plan_dir / "plan-prep-frozen.md"
            suffix = "" if ver == 1 else f"-r{ver}"
            if ver >= 2 and v2_mode and not self.dry_run:
                if (
                    not frozen_json.is_file()
                    and has_prep_script
                    and prep_json.is_file()
                    and (self.plan_dir / "plan-review-v1.md").is_file()
                ):
                    self._must_py(
                        "plan_prep.py",
                        "--freeze",
                        "--prep", str(prep_json),
                        "--review", str(self.plan_dir / "plan-review-v1.md"),
                        "--out-dir", str(self.plan_dir),
                    )

            pln_extra_parts: list[str] = []
            inc_extra_parts: list[str] = []
            if ver == 2:
                pln_extra_parts.append(
                    f"Revision round 2: read {self.plan_dir / 'plan-v1.md'}, "
                    f"{self.plan_dir / 'verdicts-v1.json'}, "
                    f"{self.plan_dir / 'plan-review-v1.md'}, and {self.plan_dir / 'review-fixes-v1.json'}. "
                    f"Copy unchanged verdict rows, apply every fix (or record EV:MEASURED dispute in {verdicts_file}), "
                    f"and judge newly frozen hits."
                )
                inc_extra_parts.append(
                    f"Revision round 2: read {self.plan_dir / 'plan-v1.md'}, "
                    f"{self.plan_dir / 'plan-review-v1.md'}, {self.plan_dir / 'review-fixes-v1.json'}, "
                    f"and diff -u {self.plan_dir / 'plan-v1.md'} {plan_file}. "
                    f"Do not open new sweep regex classes, but NEVER give VERDICT: PASS if any technical "
                    f"defect remains anywhere in {plan_file} (wrong Q2 outcome, missing caller function, "
                    f"or missing test class is still VERDICT: REVISE)."
                )
            elif ver == 3:
                pln_extra_parts.append(
                    f"Bounded close-out round 3: read {self.plan_dir / 'plan-v2.md'}, "
                    f"{self.plan_dir / 'verdicts-v2.json'}, "
                    f"{self.plan_dir / 'plan-review-v2.md'}, and {self.plan_dir / 'review-fixes-v2.json'}. "
                    f"Write {plan_file} and {verdicts_file} closing every open item from review-fixes-v2.json "
                    f"without modifying plan-v2.md or opening new sweep classes."
                )
                inc_extra_parts.append(
                    f"Final review 3: verify every open item from "
                    f"{self.plan_dir / 'review-fixes-v2.json'} and the v2 -> v3 diff "
                    f"({plan_file} + {verdicts_file}). Do not open new sweep regex classes, "
                    f"and NEVER give VERDICT: PASS if any technical defect still remains anywhere "
                    f"in {plan_file} (wrong Q2 outcome, missing caller function, or missing test class "
                    f"stays VERDICT: REVISE and stops the pipeline)."
                )
            if v2_mode:
                active_md = frozen_md if ver >= 2 else prep_md
                active_json = frozen_json if ver >= 2 else prep_json
                draft_note = (
                    f" Starting drafts in scratch: {draft_skeleton} and {draft_verdicts} "
                    f"(replace every TODO and write final {plan_file} and {verdicts_file})."
                    if ver == 1
                    else ""
                )
                pln_extra_parts.append(
                    f"Plan Format: plan-v2-schema (short plan, CURRENT optional in REPLACE, "
                    f"single Q3, no '## Verdict hits' table). Companion verdicts: {verdicts_file}. "
                    f"Prep context: {active_md} (full JSON: {active_json}).{draft_note} "
                    f"Dry-run dir: {self.plan_dir / 'dryrun'}. "
                    f"Keep plan folder strictly whitelisted; put temporary files ONLY under {pln_scratch}. "
                    f"Do not delete {pln_scratch} and do not run rm -rf (run_unit.py cleans it)."
                )
                q5_scan_md = self.plan_dir / f"plan-prep-q5-v{ver}.md"
                inc_extra_parts.append(
                    f"Review {plan_file} and {verdicts_file}. "
                    f"If VERDICT: REVISE, also write {fixes_file} (schema: plan-review-fixes-v1). "
                    f"Run independent post-fix probes with run_probe.py --plan {plan_file} "
                    f"(zrev-v{ver}- calling the patched kernel; Q5 copies forbidden; distinct driver sha256; "
                    f"reuse zrev-v<k>- only when non-test Q5 ops did not change) and cite measured_from on "
                    f"Q5-tree zrev-v{ver}- probe lines in any ref_oracle.py spec. "
                    f"Do not run evidence_check.py --kind review (run_unit.py runs it). "
                    f"Keep plan folder strictly whitelisted; put temporary files ONLY under {rev_scratch}. "
                    f"Do not delete {rev_scratch} and do not run rm -rf (run_unit.py cleans it)."
                )
                if ver == 1:
                    inc_extra_parts.append(
                        f"Read ONLY '## Batch Verdict Item Texts' and the compact hit table in {prep_md} "
                        f"(plus {q5_scan_md} if present), not the whole prep file and not archived verdict.md. "
                        "Judge the prep hits, then run at most 1-2 targeted semantic greps for unnamed twins; "
                        "put any truly NEW extra grep commands under '## Additional Sweep Commands' or "
                        "'ROUND1-SWEEP: grep ...' lines so Round 1 freeze locks them."
                    )
                elif ver == 2:
                    inc_extra_parts.append(
                        f"Sweep scope is frozen to {frozen_md} (plus {q5_scan_md} if present); inspect open fixes, "
                        "newly frozen hits, and v1 -> v2 diff; do not open new sweep regex classes."
                    )
            pln_extra = " ".join(pln_extra_parts)
            inc_extra = " ".join(inc_extra_parts)

            pln_template = "nscad-planlayici" if ver == 1 else "nscad-planlayici-rev"
            pln_brief_fn = (round1_plan_brief if v2_mode else evidence_brief) if ver == 1 else rev_brief
            pln_task = (
                f"Unit: {self.unit_id}. Batch: {self.batch}. Plan version: {ver}. "
                f"Base commit: {base_sha}. ACT ids: {', '.join(ids)}. "
                f"Later batches: {start_out.strip()}. {next_act_line}. "
                f"Output: {plan_file}. "
                + pln_brief_fn(self.manager_id, ev_dir, extra=pln_extra)
            )
            inc_task = (
                f"Unit: {self.unit_id}. Batch: {self.batch}. Plan version: {ver}. "
                f"Base commit: {base_sha}. ACT ids: {', '.join(ids)}. "
                f"Review {plan_file} and write {review_file}. "
                + review_brief(self.manager_id, ev_dir, extra=inc_extra)
            )
            reuse_round = False
            if not self.dry_run and plan_file.is_file() and review_file.is_file():
                first_existing, pfile_existing, psha_existing = evc.review_header(review_file)
                if (
                    pfile_existing == plan_file.name
                    and psha_existing == sha256_file(plan_file)
                    and (first_existing.startswith("VERDICT: PASS") or first_existing.startswith("VERDICT: REVISE"))
                ):
                    p_rc, _ = self._py(
                        "evidence_check.py", "--kind", "plan", "--base-commit", base_sha, str(plan_file)
                    )
                    r_rc, _ = self._py(
                        "evidence_check.py", "--kind", "review", "--base-commit", base_sha, str(review_file)
                    )
                    if p_rc == 0 and r_rc == 0:
                        print(
                            f"[resume] reusing verified existing {plan_file.name} and {review_file.name} "
                            f"({first_existing}); skipping round {ver}.",
                            flush=True,
                        )
                        reuse_round = True
            if not reuse_round:
                reuse_plan = False
                if not self.dry_run and plan_file.is_file() and not review_file.is_file():
                    if v2_mode:
                        ok, _ = self._run_p3_prereview_gate(plan_file, base_sha, ver)
                        ec_rc = 0 if ok else 1
                    else:
                        ec_rc, _ = self._py(
                            "evidence_check.py", "--kind", "plan", "--base-commit", base_sha, str(plan_file)
                        )
                    if ec_rc == 0:
                        print(
                            f"[resume] reusing verified existing {plan_file.name} "
                            f"({'pre-review gate PASS' if v2_mode else 'evidence_check exit 0'}); "
                            f"skipping planner and launching reviewer.",
                            flush=True,
                        )
                        reuse_plan = True
                if not reuse_plan:
                    self._run_worker_with_fallback(
                        f"pln-{self.unit_id}-b{self.batch}{suffix}",
                        pln_template,
                        pln_task,
                        expected_output=plan_file,
                    )
                    if not self.dry_run:
                        clean_scratch_dir(self.scratch_root, self.unit_id, self.batch, "pln")
                        plan_text_now = (
                            plan_file.read_text(encoding="utf-8", errors="replace")
                            if plan_file.is_file()
                            else ""
                        )
                        if v2_mode or plan_schema.is_plan_v2_schema(plan_text_now):
                            for attempt in range(1, MAX_P3_DRYRUN_ATTEMPTS + 1):
                                ok, fail_msg = self._run_p3_prereview_gate(plan_file, base_sha, ver)
                                bstate.setdefault("dryrun_attempts", {})[f"v{ver}"] = attempt
                                self.state.save(self.dry_run)
                                if ok:
                                    break
                                if attempt >= MAX_P3_DRYRUN_ATTEMPTS:
                                    raise PipelineStop(
                                        f"{plan_file.name} failed pre-review gate "
                                        f"{MAX_P3_DRYRUN_ATTEMPTS} time(s) (1 initial + 2 fixes); "
                                        f"leaving {self.plan_dir} intact for inspection.\n{fail_msg}"
                                    )
                                fix_extra = (
                                    f"Edit {plan_file} and {verdicts_file} in place (do not increment N). "
                                    f"Compact dry-run summary: {self.plan_dir / 'dryrun' / f'plan-v{ver}.dryrun.txt'} "
                                    f"(do not open full dryrun-O0.txt/O2.txt unless the excerpt is insufficient). "
                                    f"Read plan-prep*.json only if the failure names a missing prep hit, "
                                    f"caller file, function name, or existing test file. "
                                    f"Put temporary files ONLY under {pln_scratch}."
                                )
                                fix_task = (
                                    f"Unit: {self.unit_id}. Batch: {self.batch}. Plan version: {ver}. "
                                    f"Base commit: {base_sha}. "
                                    f"Pre-review fix attempt {attempt}/{MAX_P3_DRYRUN_ATTEMPTS - 1}. "
                                    f"Resolve every failure below in place, then re-verify with evidence_check.py --kind plan.\n"
                                    f"{fail_msg}\n"
                                    + fix_brief(self.manager_id, ev_dir, extra=fix_extra)
                                )
                                self._run_worker_with_fallback(
                                    f"pln-{self.unit_id}-b{self.batch}{suffix}-f{attempt}",
                                    "nscad-planlayici-fix",
                                    fix_task,
                                    expected_output=plan_file,
                                )
                                clean_scratch_dir(self.scratch_root, self.unit_id, self.batch, "pln")
                self._run_worker_with_fallback(
                    f"inc-{self.unit_id}-b{self.batch}{suffix}",
                    "nscad-plan-inceleyici",
                    inc_task,
                    expected_output=review_file,
                )
            if self.dry_run:
                return
            first, _, _ = evc.review_header(review_file)
            if not reuse_round and (first.startswith("VERDICT: PASS") or first.startswith("VERDICT: REVISE")):
                plan_text_cur = (
                    plan_file.read_text(encoding="utf-8", errors="replace")
                    if plan_file.is_file()
                    else ""
                )
                if v2_mode or plan_schema.is_plan_v2_schema(plan_text_cur):
                    rev_text_cur = review_file.read_text(encoding="utf-8", errors="replace")
                    _, rf_probs = plan_schema.validate_review_fixes_json(
                        self.plan_dir, rev_text_cur, review_file.name
                    )
                    if rf_probs:
                        rf_msg = "\n".join(rf_probs)
                        rf_task = (
                            f"Unit: {self.unit_id}. Batch: {self.batch}. Plan version: {ver}. "
                            f"Reviewer completion turn 1/1: fix {fixes_file} "
                            f"(schema: plan-review-fixes-v1) for {review_file} without changing the verdict "
                            f"or opening new scope.\nErrors:\n{rf_msg}\n"
                            + review_brief(self.manager_id, ev_dir, extra=inc_extra)
                        )
                        self._run_worker_with_fallback(
                            f"inc-{self.unit_id}-b{self.batch}{suffix}-rf1",
                            "nscad-plan-inceleyici",
                            rf_task,
                            expected_output=fixes_file if first.startswith("VERDICT: REVISE") else review_file,
                        )
                        rev_text_cur = review_file.read_text(encoding="utf-8", errors="replace")
                        _, rf_probs = plan_schema.validate_review_fixes_json(
                            self.plan_dir, rev_text_cur, review_file.name
                        )
                        if rf_probs:
                            raise PipelineStop(
                                f"{review_file.name}: review-fixes-v{ver}.json invalid after completion turn:\n"
                                + "\n".join(rf_probs)
                            )
                    # Authoritative evidence_check --kind review with at most 1 targeted fix turn (inc-*-f1)
                    rev_ec_rc, rev_ec_out = self._py(
                        "evidence_check.py", "--kind", "review", "--base-commit", base_sha, str(review_file)
                    )
                    if rev_ec_rc != 0:
                        rev_tail = "\n".join(rev_ec_out.strip().splitlines()[-40:])
                        rev_fix_task = (
                            f"Unit: {self.unit_id}. Batch: {self.batch}. Plan version: {ver}. "
                            f"Base commit: {base_sha}. "
                            f"Reviewer gate fix turn 1/1: edit ONLY {review_file}, {fixes_file}, and any needed "
                            f"new zrev-v{ver}- evidence (using run_probe.py --plan {plan_file}) to resolve "
                            f"the evidence_check.py --kind review failures below. Do not edit {plan_file} or "
                            f"verdicts-v{ver}.json.\nErrors:\n{rev_tail}\n"
                            + review_brief(self.manager_id, ev_dir, extra=inc_extra)
                        )
                        self._run_worker_with_fallback(
                            f"inc-{self.unit_id}-b{self.batch}{suffix}-f1",
                            "nscad-plan-inceleyici",
                            rev_fix_task,
                            expected_output=review_file,
                        )
                        rev_ec_rc, rev_ec_out = self._py(
                            "evidence_check.py", "--kind", "review", "--base-commit", base_sha, str(review_file)
                        )
                        if rev_ec_rc != 0:
                            rev_tail = "\n".join(rev_ec_out.strip().splitlines()[-40:])
                            raise PipelineStop(
                                f"{review_file.name}: evidence_check.py --kind review failed after fix turn "
                                f"(leaving {rev_scratch} intact for inspection):\n{rev_tail}"
                            )
                        first, _, _ = evc.review_header(review_file)
                clean_scratch_dir(self.scratch_root, self.unit_id, self.batch, "rev")
            elif not reuse_round:
                clean_scratch_dir(self.scratch_root, self.unit_id, self.batch, "rev")
            if first.startswith("VERDICT: PASS"):
                bstate["approved_plan"] = plan_file.name
                self.state.save(self.dry_run)
                return
            if not first.startswith("VERDICT: REVISE"):
                raise PipelineStop(f"{review_file.name}: invalid first line {first!r}")
            if ver == 1 and v2_mode and has_prep_script and prep_json.is_file() and not frozen_json.is_file():
                self._must_py(
                    "plan_prep.py",
                    "--freeze",
                    "--prep", str(prep_json),
                    "--review", str(review_file),
                    "--out-dir", str(self.plan_dir),
                )
            if ver == 3:
                raise PipelineStop(
                    f"plan-review-v3.md is still REVISE; max 3 plan versions "
                    f"(1 revision + 1 bounded close-out round) exhausted. Inspect {review_file}."
                )

    def step_post_p3(self) -> None:
        self._must_py("gate_phase.py", "post-p3", self.unit_id, "--batch", str(self.batch))

    def step_gate1(self) -> None:
        if self.args.approve_gate1:
            return
        bstate = self.state.batch_dict(self.batch)
        raise HumanStop(
            f"GATE 1 - plan approval required for {self.unit_id} batch {self.batch}.\n"
            f"  ACT ids: {', '.join(bstate.get('act_ids', []))}\n"
            f"  Remaining APPROVED: {bstate.get('remaining_approved', 'unknown')}\n"
            f"  Plan folder: {self.plan_dir}\n"
            f"  Fallbacks used: {self.state.data.get('fallbacks', [])}\n"
            f"To approve and continue:\n"
            f"  python3 scripts/run_unit.py --unit {self.unit_id} --batch {self.batch} "
            f"--from archive-plan --approve-gate1"
        )

    def step_archive_plan(self) -> None:
        if not self.args.approve_gate1:
            raise PipelineStop("archive-plan requires --approve-gate1 (explicit owner Gate 1 approval)")
        self._must_py("archive_audit.py", "--mode", "plan", "--unit", self.unit_id, "--batch", str(self.batch), "--dry-run")
        self._must_py("archive_audit.py", "--mode", "plan", "--unit", self.unit_id, "--batch", str(self.batch))
        pre_sha = self._nscad_head()
        bstate = self.state.batch_dict(self.batch)
        bstate["pre_phase4_commit"] = pre_sha
        self.state.save(self.dry_run)
        self._must_py("gate_phase.py", "pre-p4", self.unit_id, "--batch", str(self.batch))

    def step_p4_implement(self) -> None:
        plan_rel = f"actions/plan-{self.unit_id}-{self.batch}.md"
        plan_path = self.root / plan_rel
        plan_text = plan_path.read_text(encoding="utf-8", errors="replace") if plan_path.is_file() else ""
        if plan_schema.is_plan_v2_schema(plan_text):
            self._must_py("apply_plan_q5.py", "--plan", str(plan_path))
            return
        ev_rel = f"actions/plan-{self.unit_id}-{self.batch}-history/evidence/"
        task = (
            f"Unit: {self.unit_id}. Batch: {self.batch}. "
            f"Apply ONLY the APPROVED plan {plan_rel} to NSCAD_WIKI/nscad/. "
            f"Read-only evidence folder: {ev_rel}. "
            + evidence_brief(self.manager_id, ev_rel)
        )
        worker_name = self._run_worker_with_fallback(
            f"uyg-{self.unit_id}-b{self.batch}",
            "nscad-uygulayici",
            task,
            cleanup_on_success=False,
        )
        if not self.dry_run:
            _, st_out = self._git("status", "--short", "--", "nscad")
            perm = lib.plan_permitted_files(plan_path.read_text(encoding="utf-8")) if plan_path.is_file() else []
            if not st_out.strip() and perm:
                raise PipelineStop(
                    f"nscad-uygulayici ({worker_name}) left 0 changed nscad/ files; "
                    f"leaving tab open for inspection."
                )
        self.hc.cleanup(worker_name)

    def step_post_p4(self) -> None:
        out = self._must_py("gate_phase.py", "post-p4", self.unit_id, "--batch", str(self.batch), timeout=600)
        parsed = parse_p4_counts(out)
        bstate = self.state.batch_dict(self.batch)
        if self.args.ctest:
            bstate["ctest"] = self.args.ctest
        elif parsed["ctest"]:
            bstate["ctest"] = parsed["ctest"]
        if self.args.kernel_tests:
            bstate["kernel_tests"] = self.args.kernel_tests
        elif parsed["kernel_tests"]:
            bstate["kernel_tests"] = parsed["kernel_tests"]
        self.state.save(self.dry_run)

    def step_checkpoint1(self) -> None:
        bstate = self.state.batch_dict(self.batch)
        cp = self._capture_checkpoint(["nscad"])
        cp["base_commit"] = bstate.get("pre_phase4_commit") or cp["head"]
        plan_path = self.root / f"actions/plan-{self.unit_id}-{self.batch}.md"
        plan_text = plan_path.read_text(encoding="utf-8", errors="replace") if plan_path.is_file() else ""
        if not cp["files"] and plan_text:
            import evidence_check as evc  # noqa: E402

            hist_dir = plan_path.parent / f"{plan_path.stem}-history"
            report_dir = hist_dir if hist_dir.is_dir() else plan_path.parent
            noop_ctx = evc.Ctx(self.root, report_dir, base_commit=cp["base_commit"])
            noop_ok, _ = plan_schema.allows_noop_test_gap(noop_ctx, plan_text, plan_path.name)
            if noop_ok:
                cp["noop"] = True
                bstate["checkpoint1"] = cp
                self.state.save(self.dry_run)
                print(f"[noop] verified TEST_GAP NO-OP plan for {self.unit_id} batch {self.batch}; skipping Checkpoint 1.")
                return
        bstate["checkpoint1"] = cp
        self.state.save(self.dry_run)
        raise HumanStop(
            f"COMMIT CHECKPOINT 1 - commit and push nscad/ for {self.unit_id} batch {self.batch} in GitHub Desktop.\n"
            f"  Files recorded ({len(cp['files'])}): {', '.join(cp['files'])}\n"
            f"  ctest: {bstate.get('ctest', 'not parsed')}, kernel_tests: {bstate.get('kernel_tests', 'not parsed')}\n"
            f"After pushing, resume with:\n"
            f"  python3 scripts/run_unit.py --unit {self.unit_id} --batch {self.batch} --from p4b-index"
        )

    def step_p4b_index(self) -> None:
        bstate = self.state.batch_dict(self.batch)
        cp = bstate.get("checkpoint1")
        if not cp:
            raise PipelineStop("missing checkpoint1 state; run checkpoint1 first")
        self._verify_checkpoint_commit("checkpoint1", cp, pathspec=["nscad"])
        new_sha = self._nscad_head()
        if not self.dry_run and not cp.get("noop") and new_sha == cp.get("base_commit"):
            raise PipelineStop(f"nscad HEAD ({new_sha}) did not advance past pre-Phase-4 commit")
        bstate["post_phase4_commit"] = new_sha
        self.state.save(self.dry_run)
        self._must_py("build_index.py", "--workers", "6", timeout=900)

    def _run_scripts_unittest_lock(self) -> None:
        """Run full scripts/tests unittest suite as a deterministic Phase 4b lock."""
        if self.dry_run or os.environ.get("NSCAD_SKIP_RECURSIVE_UNITTEST") == "1":
            return
        tests_dir = self.root / "scripts" / "tests"
        if not tests_dir.is_dir():
            return
        ut_env = dict(os.environ)
        ut_env["NSCAD_SKIP_RECURSIVE_UNITTEST"] = "1"
        proc = subprocess.run(
            [sys.executable, "-m", "unittest", "discover", "-s", "scripts/tests"],
            cwd=str(self.root),
            env=ut_env,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            errors="replace",
            timeout=900,
        )
        if proc.returncode != 0:
            tail = "\n".join(proc.stdout.strip().splitlines()[-30:])
            raise PipelineStop(f"scripts/tests full unittest lock failed (exit {proc.returncode}):\n{tail}")

    def step_p4b_meta(self) -> None:
        bstate = self.state.batch_dict(self.batch)
        cp = bstate.get("checkpoint1") or {}
        from_sha = cp.get("base_commit") or bstate.get("pre_phase4_commit") or bstate.get("base_commit")
        new_sha = bstate.get("post_phase4_commit") or self._nscad_head()
        ctest = self.args.ctest or bstate.get("ctest")
        ktests = self.args.kernel_tests or bstate.get("kernel_tests")
        if not ctest or not ktests:
            raise PipelineStop("p4b-meta requires recorded or CLI --ctest P/T and --kernel-tests P/T")
        if from_sha and not lib.same_commit(from_sha, new_sha):
            ref_cmd = ["--from-sha", from_sha, "--to-sha", new_sha]
            if self.dry_run:
                ref_cmd.append("--dry-run")
            self._must_py("refresh_live_refs.py", *ref_cmd)
        rc, added_out = self._git("show", "--diff-filter=A", "--name-only", "--format=", new_sha, "--", "nscad/include", "nscad/src")
        added = [ln.strip() for ln in added_out.splitlines() if ln.strip()] if rc == 0 else []
        cmd = [
            "--unit", self.unit_id, "--batch", str(self.batch), "--sha", new_sha,
            "--ctest", ctest, "--kernel-tests", ktests,
        ]
        for f in added:
            cmd += ["--add-file", f]
        self._must_py("close_audit_meta.py", *cmd, "--dry-run")
        out = self._must_py("close_audit_meta.py", *cmd)
        self._run_scripts_unittest_lock()
        if "NOTE: APPROVED rows remain for this unit:" in out:
            cp = self._capture_checkpoint()
            bstate["batch_meta_checkpoint"] = cp
            self.state.save(self.dry_run)
            raise HumanStop(
                f"BATCH META CHECKPOINT - commit and push actions/, wiki/, audits/units.json, lessons.md for batch {self.batch}.\n"
                f"  Remaining APPROVED rows noted by close_audit_meta.py.\n"
                f"After pushing, run next batch:\n"
                f"  python3 scripts/run_unit.py --unit {self.unit_id} --batch {self.batch + 1} --from p3-plan"
            )

    def step_p5_close(self) -> None:
        bstate = self.state.batch_dict(self.batch)
        sha = bstate.get("post_phase4_commit") or self._nscad_head()
        task = (
            f"Unit: {self.unit_id}. Last batch: {self.batch}. Commit: {sha}. "
            + evidence_brief(self.manager_id, str(self.root / str(self.unit.get("archive_dir", ""))))
        )
        self._run_worker_with_fallback(f"kap-{self.unit_id}", "nscad-kapanis", task)

    def step_post_p5(self) -> None:
        self._must_py("gate_phase.py", "post-p5", self.unit_id)

    def step_checkpoint2(self) -> None:
        cp = self._capture_checkpoint()
        self.state.data["checkpoint2"] = cp
        self.state.save(self.dry_run)
        raise HumanStop(
            f"COMMIT CHECKPOINT 2 - commit and push final wiki/meta files for {self.unit_id} in GitHub Desktop.\n"
            f"  Files recorded ({len(cp['files'])}): {', '.join(cp['files'])}"
        )

    def run_range(self, start_step: str, end_step: str) -> None:
        i0 = STEPS.index(start_step)
        i1 = STEPS.index(end_step)
        if i0 > i1:
            raise PipelineStop(f"--from {start_step} is after --until {end_step}")
        for step in STEPS[i0 : i1 + 1]:
            print(f"=== STEP: {step} ===")
            fn = getattr(self, "step_" + step.replace("-", "_"))
            fn()
        if not self.dry_run:
            _report_end_status(self.root)


def main() -> int:
    ap = argparse.ArgumentParser(description="Deterministic pure-Python NSCAD_WIKI pipeline orchestrator.")
    ap.add_argument("--list-steps", action="store_true", help="Print ordered pipeline steps and exit")
    ap.add_argument("--unit", help="Audit unit id from audits/units.json")
    ap.add_argument("--batch", type=int, default=1, help="Batch number N (default: 1)")
    ap.add_argument("--from", dest="from_step", choices=STEPS, default=STEPS[0], help="Start step")
    ap.add_argument("--until", dest="until_step", choices=STEPS, default=STEPS[-1], help="End step")
    ap.add_argument("--decisions-file", help="JSON decisions file required for p12-archive")
    ap.add_argument("--approve-gate1", action="store_true", help="Explicit owner approval for Gate 1 / archive-plan")
    ap.add_argument("--ctest", help="Override recorded ctest P/T count for p4b-meta")
    ap.add_argument("--kernel-tests", dest="kernel_tests", help="Override recorded kernel_tests P/T count for p4b-meta")
    ap.add_argument("--root", help="Repository root (default: parent of scripts/)")
    ap.add_argument("--hc-bin", default=DEFAULT_HC_BIN, help="Path to hc binary")
    ap.add_argument("--herdr-app-bin", default=DEFAULT_HERDR_APP_BIN, help="Path to herdr-app binary")
    ap.add_argument("--space", help="Explicit Herdr space ID for visible worker tabs (default: auto-discover)")
    ap.add_argument("--hidden", action="store_true", help="Do not attach workers to a visible Herdr space tab")
    ap.add_argument("--launch-tab", action="store_true", help="Open this run_unit.py run inside a new visible Herdr tab")
    ap.add_argument("--state-dir", help="State directory (default: /tmp/nscad-run)")
    ap.add_argument("--dry-run", action="store_true", help="Print commands without launching workers or saving state")
    args = ap.parse_args()

    if args.list_steps:
        for s in STEPS:
            print(s)
        return 0
    if not args.unit:
        print("Error: --unit is required unless --list-steps is given", file=sys.stderr)
        return 2
    if args.batch < 1:
        print("Error: --batch must be >= 1", file=sys.stderr)
        return 2

    try:
        if args.launch_tab:
            root = Path(args.root).resolve() if args.root else lib.DEFAULT_ROOT
            space_id = args.space or discover_herdr_space(args.herdr_app_bin, root, dry_run=args.dry_run)
            if not space_id:
                raise PipelineStop("could not discover a Herdr space for --launch-tab; pass --space <id>")
            launch_manager_tab(args.herdr_app_bin, space_id, args.unit, root, sys.argv[1:], dry_run=args.dry_run)
            return 0
        orch = Orchestrator(args)
        orch.run_range(args.from_step, args.until_step)
        return 0
    except HumanStop as exc:
        print(f"HUMAN_STOP:\n{exc}")
        return 0
    except PipelineStop as exc:
        print(f"PIPELINE_STOP: {exc}", file=sys.stderr)
        return 1
    finally:
        _flush_tty_stdin()


if __name__ == "__main__":
    sys.exit(main())
