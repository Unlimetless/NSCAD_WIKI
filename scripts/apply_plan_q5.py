#!/usr/bin/env python3
"""
Deterministic Phase 4 Q5 applier for approved `plan-v2-schema` plans (0 tokens).

Reuses `run_plan_dryrun.apply_q5_ops()` to validate and apply all 4-op Q5 blocks
from an APPROVED plan into the local twin `NSCAD_WIKI/nscad/`.

Fail-closed guarantees:
  - Refuses when the plan is missing, non-ASCII, not `plan-v2-schema`, or not `APPROVED`.
  - Refuses when `git status --short -- nscad` is not empty.
  - Stages every edit into a temporary copy of the target files first; refuses on any
    mismatch (`CURRENT`, `ANCHOR`, `LINES` out of range, existing `CREATE` target,
    unpermitted file, duplicate `#include`, or non-ASCII result) leaving `nscad/`
    completely untouched.
"""

from __future__ import annotations

import argparse
import shutil
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import nscad_wiki_lib as lib
import plan_schema
import run_plan_dryrun


class Refused(Exception):
    pass


def apply_approved_plan(
    root: Path,
    plan_path: Path,
    dry_run: bool = False,
) -> list[str]:
    """Validate and apply an APPROVED plan-v2-schema plan to root/nscad/. Returns touched paths."""
    if not plan_path.is_file():
        raise Refused(f"approved plan not found: {plan_path}")
    raw = plan_path.read_bytes()
    ap = lib.ascii_problems(raw, plan_path.name)
    if ap:
        raise Refused(f"{plan_path.name} is not pure ASCII: " + lib.summarize(ap))
    plan_text = raw.decode("utf-8")

    if not plan_schema.is_plan_v2_schema(plan_text):
        raise Refused(f"{plan_path.name} does not declare Plan Format: plan-v2-schema")

    status = lib.plan_status(plan_text)
    if status != "APPROVED":
        raise Refused(
            f"{plan_path.name} Plan Status is {status!r}; expected 'APPROVED' "
            "(explicit owner Gate 1 approval required)"
        )

    if (root / ".git").exists() and lib.is_git_root(root):
        rc, out = lib.git(root, "status", "--short", "--", "nscad")
        if rc != 0:
            raise Refused(f"git status --short -- nscad failed (exit {rc})")
        dirty = [ln for ln in out.splitlines() if ln.strip()]
        if dirty:
            raise Refused(
                "nscad/ working tree is not clean (refusing to apply over dirty tree): "
                + lib.summarize(dirty)
            )

    ops, parse_probs = plan_schema.parse_q5_ops(plan_text, plan_path.name)
    if parse_probs:
        raise Refused("Q5 parse failed: " + lib.summarize(parse_probs))
    if not ops:
        import evidence_check as evc  # noqa: E402

        hist_dir = plan_path.parent / f"{plan_path.stem}-history"
        report_dir = hist_dir if hist_dir.is_dir() else plan_path.parent
        noop_ctx = evc.Ctx(root, report_dir, base_commit=lib.nscad_head(root))
        noop_ok, noop_msg = plan_schema.allows_noop_test_gap(noop_ctx, plan_text, plan_path.name)
        if noop_ok:
            return []
        raise Refused(noop_msg)

    # Stage inside an isolated temp work_root containing only the needed base files from root/nscad/
    tmp = Path(tempfile.mkdtemp(prefix="nscad-apply-q5-", dir="/tmp"))
    try:
        target_files = sorted({op.file for op in ops})
        for rel in target_files:
            if not rel.startswith("nscad/"):
                raise Refused(f"Q5 OP target outside nscad/: {rel!r}")
            src = root / rel
            dst = tmp / rel
            if src.is_file():
                dst.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy2(src, dst)
        # Also copy nscad/CMakeLists.txt if any CREATE targets a test file
        cmake_src = root / "nscad" / "CMakeLists.txt"
        cmake_dst = tmp / "nscad" / "CMakeLists.txt"
        if cmake_src.is_file() and not cmake_dst.exists():
            cmake_dst.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(cmake_src, cmake_dst)

        touched, probs = run_plan_dryrun.apply_q5_ops(tmp, plan_text, label=plan_path.name)
        if probs:
            raise Refused(
                "Q5 apply validation failed (nscad/ left untouched):\n" + "\n".join(probs)
            )

        # Verify every CREATE target does not already exist in root/nscad/
        for op in ops:
            if op.kind == "CREATE" and (root / op.file).exists():
                raise Refused(f"CREATE target already exists in nscad/: {op.file}")

        if not dry_run:
            for rel in touched:
                src_staged = tmp / rel
                dst_real = root / rel
                dst_real.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(src_staged, dst_real)
        return touched
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def main() -> int:
    ap = argparse.ArgumentParser(
        description="Deterministically apply an APPROVED plan-v2-schema plan's Q5 ops to nscad/."
    )
    ap.add_argument("--plan", required=True, metavar="FILE", help="Approved plan markdown file")
    ap.add_argument("--root", metavar="DIR", help="Repository root (default: parent of scripts/)")
    ap.add_argument("--dry-run", action="store_true", help="Validate without modifying nscad/")
    args = ap.parse_args()

    root = Path(args.root).resolve() if args.root else lib.DEFAULT_ROOT
    plan_path = Path(args.plan)
    if not plan_path.is_absolute():
        plan_path = (root / plan_path).resolve()
    try:
        touched = apply_approved_plan(root, plan_path, dry_run=args.dry_run)
    except Refused as exc:
        print(f"REFUSED: {exc}", file=sys.stderr)
        return 1
    mode = "dry-run" if args.dry_run else "applied"
    print(f"apply_plan_q5 ({mode}): {len(touched)} file(s): " + ", ".join(touched))
    return 0


if __name__ == "__main__":
    sys.exit(main())
