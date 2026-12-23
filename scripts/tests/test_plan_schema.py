#!/usr/bin/env python3
"""Unit tests for scripts/plan_schema.py and its evidence_check/gate_phase hooks.

All synthetic repos, plans, and live Batch 1 plan_prep previews are written
strictly inside tempfile.TemporaryDirectory(). nscad/ and
/tmp/nscad-plan/ga-angle-clip-offset-1/ are never modified.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
SCRIPTS = ROOT / "scripts"
sys.path.insert(0, str(SCRIPTS))

import evidence_check as evc  # noqa: E402
import gate_phase  # noqa: E402
import nscad_wiki_lib as lib  # noqa: E402
import plan_schema  # noqa: E402

BT = chr(96)
FENCE = BT * 3


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def write(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


def build_synthetic_fixture(base: Path) -> tuple[Path, Path, dict]:
    """Create a synthetic repo, plan dir, red-run evidence, and matching prep JSON."""
    repo = base / "repo"
    plan_dir = base / "plan"
    ev_dir = plan_dir / "evidence"
    ev_dir.mkdir(parents=True, exist_ok=True)

    # Synthetic nscad/ files
    write(
        repo / "nscad" / "src" / "demo.cpp",
        "\n".join([
            "#include <cmath>",
            "int helper_dup(int x) {",
            "    return x;",
            "}",
            "int helper_dup2(int x) {",
            "    return x;",
            "}",
            "double target_fn(double x) {",
            "    return x + 1.0;",
            "}",
            "void tail_fn() {}",
        ]) + "\n",
    )
    write(
        repo / "nscad" / "src" / "caller.cpp",
        "\n".join([
            "double target_fn(double x);",
            "double call_it(double x) { return target_fn(x); }",
        ]) + "\n",
    )
    write(
        repo / "nscad" / "src" / "other.cpp",
        "\n".join([
            "// Line 1",
            "double a = x / len;",
            "double b = y / len;",
        ]) + "\n",
    )
    write(
        repo / "nscad" / "tests" / "test_demo.cpp",
        "\n".join([
            "TEST_CASE(DemoOld) {",
            "    ASSERT_TRUE(true);",
            "}",
        ]) + "\n",
    )
    write(
        repo / "nscad" / "CMakeLists.txt",
        "\n".join([
            "add_executable(kernel_tests",
            "    tests/test_demo.cpp",
            ")",
        ]) + "\n",
    )

    # Synthetic backlog for gate_post_p3
    write(
        repo / "actions" / "backlog.md",
        "\n".join([
            "| ID | Kind | Target | Summary | Source | Status |",
            "|---|---|---|---|---|---|",
            "| `ACT-DEMO-001` | `DEFECT` | `nscad/src/demo.cpp:8` | fix target_fn | Item 1 | `APPROVED` |",
        ]) + "\n",
    )

    # Red-run evidence matching the rewritten TEST_CASE(DemoOld) and new TEST_CASE(DemoNew)
    new_overlay_old = "\n".join([
        "TEST_CASE(DemoOld) {",
        "    ASSERT_TRUE(target_fn(1.0) > 1.5);",
        "}",
    ]) + "\n"
    new_overlay_new = "\n".join([
        "TEST_CASE(DemoNew) {",
        "    ASSERT_TRUE(target_fn(2.0) > 2.5);",
        "}",
    ]) + "\n"
    ov_dir = ev_dir / "src" / "red_demo" / "nscad" / "tests"
    write(ov_dir / "test_demo.cpp", new_overlay_old)
    write(ov_dir / "test_demo_extra.cpp", new_overlay_new)
    write(
        ev_dir / "red_demo.result.txt",
        "\n".join([
            "tool: scripts/run_red_test.py",
            "base_commit: abc1234",
            "overlay: nscad/tests/test_demo.cpp",
            "overlay: nscad/tests/test_demo_extra.cpp",
            "",
            "| Test | base -O0 | base -O2 |",
            "|---|---|---|",
            "| DemoOld | RED | RED |",
            "| DemoNew | RED | RED |",
            "",
            "verdict: RED",
        ]) + "\n",
    )
    for lv in ("O0", "O2"):
        write(
            ev_dir / f"red_demo.base-{lv}.txt",
            "\n".join([
                "tool: scripts/run_red_test.py",
                "commit: abc1234",
                f"input: overlay nscad/tests/test_demo.cpp sha256={sha256_bytes(new_overlay_old.encode('utf-8'))}",
                f"input: overlay nscad/tests/test_demo_extra.cpp sha256={sha256_bytes(new_overlay_new.encode('utf-8'))}",
                "run: red-demo",
                "status: EXIT 1",
                "--- end ---",
            ]) + "\n",
        )
    write(ev_dir / "red_demo.commands.txt", "run_red_test.py\n")

    prep = {
        "schema": "plan-prep-v1",
        "unit": "demo",
        "batch": 1,
        "base_commit": "abc1234",
        "batch_act_ids": ["ACT-DEMO-001"],
        "callers": {
            "functions": [{
                "name": "target_fn",
                "qualified_name": "target_fn",
                "direct_callers": [{"file": "nscad/src/caller.cpp", "line": 2}],
            }],
            "src_call_sites": [
                {"file": "nscad/src/caller.cpp", "line": 2, "functions": ["target_fn"]},
            ],
        },
        "existing_tests": {
            "files": [{"file": "nscad/tests/test_demo.cpp", "origin": "direct AST test"}],
            "call_sites": [{"file": "nscad/tests/test_demo.cpp", "line": 1, "functions": ["target_fn"]}],
        },
        "policy_constants": [{
            "name": "GEOMETRIC_EPS",
            "tolerance_refs_count": 158,
            "test_grep_count": 161,
        }],
        "verdict_hits": [
            {"source": "LES-DEMO-001", "file": "nscad/src/other.cpp", "line": 2},
            {"source": "LES-DEMO-001", "file": "nscad/src/other.cpp", "line": 3},
        ],
        "undocumented_contracts": {
            "batch_items": [{
                "act_id": "ACT-DEMO-001",
                "item": 1,
                "title": "target_fn adds 1.0",
                "verdict": "DEFECT",
                "batch_required": True,
            }],
            "related_correct_items": [],
        },
    }
    write(plan_dir / "plan-prep.json", json.dumps(prep, indent=2) + "\n")
    return repo, plan_dir, prep


def valid_v2_plan_text(version: int = 1, include_residue: bool = False) -> str:
    lines = [
        f"# Fix Plan - demo batch 1 (ACT-DEMO-001)",
        "",
        f"- **Plan Format:** {BT}plan-v2-schema{BT}",
        f"- **Plan Status:** {BT}DRAFT{BT}",
        "",
        "## Files Permitted to Edit in Phase 4",
        "",
        f"- {BT}nscad/src/demo.cpp{BT}",
        f"- {BT}nscad/tests/test_demo.cpp{BT}",
        f"- {BT}nscad/tests/test_demo_extra.cpp{BT}",
        f"- {BT}nscad/CMakeLists.txt{BT}",
        "",
        "## 1. Scope",
        "",
        "Summary: `GEOMETRIC_EPS` has 158 refs across src and include.",
        "",
        "| Site | Verdict | Included? | Note |",
        "|---|---|---|---|",
        "| `nscad/src/other.cpp:2` | `NOT_SAME_PATTERN` | No | unrelated division |",
        "| `nscad/src/other.cpp:3` | `DEFERRED` | No | separate unit |",
        "",
        "## 2. ACT-DEMO-001 - fix target_fn",
        "",
        "### Q1. Impact map",
        "",
        "- `target_fn` is called from `nscad/src/caller.cpp`. EV:SOURCE nscad/src/caller.cpp:2",
        "",
        "### Q2. Breakage and contract risk",
        "",
        "- Undocumented contract: DOCUMENT. Keeps existing finite behavior. EV:SOURCE nscad/src/demo.cpp:8",
        "",
        "### Q3. Existing tests",
        "",
        "- `nscad/tests/test_demo.cpp` exercises `target_fn`. EV:SOURCE nscad/tests/test_demo.cpp:1",
        "",
        "### Q4. New test requirements",
        "",
        "- REWRITE-TEST: `DemoOld` fails on base. EV:MEASURED evidence/red_demo.result.txt:8",
        "- `TEST_CASE(DemoNew)` fails on base. EV:MEASURED evidence/red_demo.result.txt:9",
        "",
        "### Q5. Edit specification",
        "",
        "#### OP: REPLACE",
        f"- **FILE:** {BT}nscad/src/demo.cpp{BT}",
        f"- **LINES:** {BT}8-10{BT}",
        "- **CURRENT:**",
        f"{FENCE}cpp",
        "double target_fn(double x) {",
        "    return x + 1.0;",
        "}",
        FENCE,
        "- **REPLACEMENT:**",
        f"{FENCE}cpp",
        "double target_fn(double x) {",
        "    return x + 2.0;",
        "}",
        FENCE,
        "",
        "#### OP: INSERT_AFTER",
        f"- **FILE:** {BT}nscad/src/demo.cpp{BT}",
        "- **ANCHOR:**",
        f"{FENCE}cpp",
        "void tail_fn() {}",
        FENCE,
        "- **CONTENT:**",
        f"{FENCE}cpp",
        "void extra_fn() {}",
        FENCE,
        "",
        "#### OP: APPEND",
        f"- **FILE:** {BT}nscad/src/demo.cpp{BT}",
        "- **CONTENT:**",
        f"{FENCE}cpp",
        "// appended comment",
        FENCE,
        "",
        "#### OP: REPLACE",
        f"- **FILE:** {BT}nscad/tests/test_demo.cpp{BT}",
        f"- **LINES:** {BT}1-3{BT}",
        "- **CURRENT:**",
        f"{FENCE}cpp",
        "TEST_CASE(DemoOld) {",
        "    ASSERT_TRUE(true);",
        "}",
        FENCE,
        "- **REPLACEMENT:**",
        f"{FENCE}cpp",
        "TEST_CASE(DemoOld) {",
        "    ASSERT_TRUE(target_fn(1.0) > 1.5);",
        "}",
        FENCE,
        "",
        "#### OP: CREATE",
        f"- **FILE:** {BT}nscad/tests/test_demo_extra.cpp{BT}",
        "- **CONTENT:**",
        f"{FENCE}cpp",
        "TEST_CASE(DemoNew) {",
        "    ASSERT_TRUE(target_fn(2.0) > 2.5);",
        "}",
        FENCE,
        "",
        "#### OP: REPLACE",
        f"- **FILE:** {BT}nscad/CMakeLists.txt{BT}",
        f"- **LINES:** {BT}1-3{BT}",
        "- **CURRENT:**",
        f"{FENCE}cmake",
        "add_executable(kernel_tests",
        "    tests/test_demo.cpp",
        ")",
        FENCE,
        "- **REPLACEMENT:**",
        f"{FENCE}cmake",
        "add_executable(kernel_tests",
        "    tests/test_demo.cpp",
        "    tests/test_demo_extra.cpp",
        ")",
        FENCE,
    ]
    if include_residue or version >= 2:
        lines.extend([
            "",
            "## Residue grep",
            "",
            f"{FENCE}text",
            "grep -En 'STALE_TOKEN_XYZ' plan-v2.md",
            "# 0 stale hits",
            FENCE,
        ])
    return "\n".join(lines) + "\n"


def write_pass_review(plan_dir: Path, plan_name: str, plan_text: str) -> None:
    sha = sha256_bytes(plan_text.encode("utf-8"))
    write(
        plan_dir / plan_name.replace("plan-", "plan-review-"),
        "\n".join([
            "VERDICT: PASS",
            f"PLAN-FILE: {plan_name}",
            f"PLAN-SHA256: {sha}",
            "",
            "- Verified `DemoOld` red row. EV:MEASURED evidence/red_demo.result.txt:8",
        ]) + "\n",
    )


class PlanSchemaTests(unittest.TestCase):
    def test_legacy_plan_bypasses_v2_checks(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            base = Path(td)
            repo = base / "repo"
            plan_dir = base / "plan"
            write(repo / "nscad" / "src" / "a.cpp", "int a() { return 1; }\n")
            legacy = "\n".join([
                "# Legacy plan",
                "",
                "- **Plan Status:** `DRAFT`",
                "",
                "### Q1. Impact",
                "- touches a. EV:SOURCE nscad/src/a.cpp:1",
                "",
                "### Q5. Edit specification",
                "Prose only edit, no OP blocks.",
            ]) + "\n"
            write(plan_dir / "plan-v1.md", legacy)
            ctx = evc.Ctx(repo, plan_dir)
            self.assertFalse(plan_schema.is_plan_v2_schema(legacy))
            _, probs, claims = evc.check_plan(ctx, legacy, "plan-v1.md")
            self.assertEqual(probs, [])
            self.assertEqual(claims, 1)

    def test_valid_v2_plan_passes_evidence_check_and_gate_post_p3(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            base = Path(td)
            repo, plan_dir, _ = build_synthetic_fixture(base)
            text = valid_v2_plan_text(version=1)
            write(plan_dir / "plan-v1.md", text)
            write_pass_review(plan_dir, "plan-v1.md", text)

            ctx = evc.Ctx(repo, plan_dir, base_commit="abc1234")
            _, probs, _ = evc.check_plan(ctx, text, "plan-v1.md")
            self.assertEqual(probs, [])

            # Also verify gate_phase.gate_post_p3 runs the v2 checks
            saved = (
                gate_phase.ROOT_DIR,
                gate_phase.NSCAD_DIR,
                gate_phase.BACKLOG_MD,
                gate_phase.head_nscad_commit,
                gate_phase.check_rerun,
            )
            gate_phase.ROOT_DIR = repo
            gate_phase.NSCAD_DIR = repo / "nscad"
            gate_phase.BACKLOG_MD = repo / "actions" / "backlog.md"
            gate_phase.head_nscad_commit = lambda: "abc1234"
            gate_phase.check_rerun = lambda rep, ctx_, sets: None
            try:
                rep = gate_phase.Report("post-p3", "demo")
                ns = argparse.Namespace(
                    unit_id="demo",
                    batch=1,
                    plan_dir=str(plan_dir),
                    plan_file=None,
                )
                gate_phase.gate_post_p3(rep, ns)
            finally:
                (
                    gate_phase.ROOT_DIR,
                    gate_phase.NSCAD_DIR,
                    gate_phase.BACKLOG_MD,
                    gate_phase.head_nscad_commit,
                    gate_phase.check_rerun,
                ) = saved
            self.assertTrue(rep.passed, msg=repr([c for c in rep.checks if not c["ok"]]))
            names = [c["name"] for c in rep.checks]
            self.assertTrue(any("plan-v2-schema Q5 4-op edit blocks" in n for n in names))
            self.assertTrue(any("plan-prep coverage" in n for n in names))

    def test_q5_negative_cases(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            base = Path(td)
            repo, plan_dir, _ = build_synthetic_fixture(base)
            ctx = evc.Ctx(repo, plan_dir)
            base_plan = valid_v2_plan_text(version=1)

            # 1. Off-by-one LINES mismatch in REPLACE
            bad_lines = base_plan.replace(f"- **LINES:** {BT}8-10{BT}", f"- **LINES:** {BT}8-9{BT}", 1)
            _, probs = plan_schema.validate_q5_ops(ctx, bad_lines, "plan-v1.md")
            self.assertTrue(any("does not match base lines 8-9" in p for p in probs), probs)

            # 2. Ambiguous INSERT_AFTER anchor (appears twice: "    return x;")
            amb = base_plan.replace("void tail_fn() {}", "    return x;")
            _, probs = plan_schema.validate_q5_ops(ctx, amb, "plan-v1.md")
            self.assertTrue(any("ambiguous" in p for p in probs), probs)

            # 3. Missing INSERT_AFTER anchor
            miss = base_plan.replace("void tail_fn() {}", "void does_not_exist() {}")
            _, probs = plan_schema.validate_q5_ops(ctx, miss, "plan-v1.md")
            self.assertTrue(any("ANCHOR snippet not found" in p for p in probs), probs)

            # 4. CREATE on existing file
            dup_create = base_plan.replace(
                f"#### OP: CREATE\n- **FILE:** {BT}nscad/tests/test_demo_extra.cpp{BT}",
                f"#### OP: CREATE\n- **FILE:** {BT}nscad/src/demo.cpp{BT}",
            )
            _, probs = plan_schema.validate_q5_ops(ctx, dup_create, "plan-v1.md")
            self.assertTrue(any("already exists" in p for p in probs), probs)

            # 5. CREATE outside Files Permitted
            out_create = base_plan.replace(
                f"- {BT}nscad/tests/test_demo_extra.cpp{BT}\n", "", 1
            )
            _, probs = plan_schema.validate_q5_ops(ctx, out_create, "plan-v1.md")
            self.assertTrue(any("not listed in Files Permitted" in p for p in probs), probs)

            # 6. CREATE test .cpp without CMakeLists.txt reference
            no_cmake = base_plan.replace("    tests/test_demo_extra.cpp\n", "", 1)
            _, probs = plan_schema.validate_q5_ops(ctx, no_cmake, "plan-v1.md")
            self.assertTrue(any("CMakeLists.txt OP referencing tests/test_demo_extra.cpp" in p for p in probs), probs)

            # 7. Duplicate #include already in base file
            dup_inc = base_plan.replace("void extra_fn() {}", "#include <cmath>\nvoid extra_fn() {}")
            _, probs = plan_schema.validate_q5_ops(ctx, dup_inc, "plan-v1.md")
            self.assertTrue(any("duplicate #include <cmath>" in p for p in probs), probs)

            # 8. Stray fenced code block outside OP block inside ### Q5.
            stray = base_plan.replace(
                "### Q5. Edit specification\n\n#### OP: REPLACE",
                f"### Q5. Edit specification\n\n{FENCE}cpp\nint stray = 1;\n{FENCE}\n\n#### OP: REPLACE",
            )
            _, probs = plan_schema.validate_q5_ops(ctx, stray, "plan-v1.md")
            self.assertTrue(any("stray fenced code block" in p for p in probs), probs)

            # 9. Unused file listed in Files Permitted
            unused = base_plan.replace(
                f"- {BT}nscad/CMakeLists.txt{BT}\n",
                f"- {BT}nscad/CMakeLists.txt{BT}\n- {BT}nscad/src/unused.cpp{BT}\n",
                1,
            )
            _, probs = plan_schema.validate_q5_ops(ctx, unused, "plan-v1.md")
            self.assertTrue(any("unused.cpp has no Q5 OP block" in p for p in probs), probs)

    def test_prep_coverage_negative_and_frozen_cases(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            base = Path(td)
            repo, plan_dir, prep = build_synthetic_fixture(base)
            ctx = evc.Ctx(repo, plan_dir)
            base_plan = valid_v2_plan_text(version=1)

            # Missing verdict hit (exact line granularity: line 2 does NOT cover line 3)
            miss_hit = base_plan.replace("| `nscad/src/other.cpp:3` | `DEFERRED` | No | separate unit |\n", "")
            _, probs = plan_schema.validate_prep_coverage(ctx, miss_hit, "plan-v1.md")
            self.assertTrue(any("nscad/src/other.cpp:3" in p for p in probs), probs)

            # INCLUDED on a file not in Files Permitted
            bad_inc = base_plan.replace(
                "| `nscad/src/other.cpp:2` | `NOT_SAME_PATTERN` | No | unrelated division |",
                "| `nscad/src/other.cpp:2` | `INCLUDED` | Yes | oops |",
            )
            _, probs = plan_schema.validate_prep_coverage(ctx, bad_inc, "plan-v1.md")
            self.assertTrue(any("not in Files Permitted" in p for p in probs), probs)

            # NOT INCLUDED / NOT_INCLUDED must NOT match INCLUDED
            for bad_tok in ("NOT INCLUDED", "NOT_INCLUDED"):
                neg_inc = base_plan.replace(
                    "| `nscad/src/other.cpp:2` | `NOT_SAME_PATTERN` | No | unrelated division |",
                    f"| `nscad/src/other.cpp:2` | `{bad_tok}` | No | negated token |",
                )
                _, probs = plan_schema.validate_prep_coverage(ctx, neg_inc, "plan-v1.md")
                self.assertTrue(
                    any("lack a valid verdict token" in p and "nscad/src/other.cpp:2" in p for p in probs),
                    (bad_tok, probs),
                )

            # Missing existing test file in Q3 (remove both mention and EV:SOURCE tag)
            miss_q3 = base_plan.replace(
                "- `nscad/tests/test_demo.cpp` exercises `target_fn`. EV:SOURCE nscad/tests/test_demo.cpp:1",
                "- something else. EV:SOURCE nscad/src/demo.cpp:8",
            )
            _, probs = plan_schema.validate_prep_coverage(ctx, miss_q3, "plan-v1.md")
            self.assertTrue(any("Q3 missing existing test file nscad/tests/test_demo.cpp" in p for p in probs), probs)

            # Keeping test file name in Q3 without exact call-site line must fail
            miss_q3_line = base_plan.replace(
                "EV:SOURCE nscad/tests/test_demo.cpp:1",
                "EV:SOURCE nscad/tests/test_demo.cpp:99",
            )
            _, probs = plan_schema.validate_prep_coverage(ctx, miss_q3_line, "plan-v1.md")
            self.assertTrue(
                any("Q3 missing existing test call site nscad/tests/test_demo.cpp:1" in p for p in probs),
                probs,
            )

            # Missing caller file in Q1 (remove both mention and EV:SOURCE tag)
            miss_q1 = base_plan.replace(
                "- `target_fn` is called from `nscad/src/caller.cpp`. EV:SOURCE nscad/src/caller.cpp:2",
                "- `target_fn` called. EV:SOURCE nscad/src/demo.cpp:8",
            )
            _, probs = plan_schema.validate_prep_coverage(ctx, miss_q1, "plan-v1.md")
            self.assertTrue(any("Q1 missing caller file nscad/src/caller.cpp" in p for p in probs), probs)

            # Wrong policy constant ref count (159 refs instead of 158)
            bad_const = base_plan.replace("158 refs", "159 refs")
            _, probs = plan_schema.validate_prep_coverage(ctx, bad_const, "plan-v1.md")
            self.assertTrue(any("claims 159 ref(s), expected 158" in p for p in probs), probs)

            # Missing Undocumented contract: DOCUMENT|CHANGE in Q2
            miss_undoc = base_plan.replace("Undocumented contract: DOCUMENT.", "Some note.")
            _, probs = plan_schema.validate_prep_coverage(ctx, miss_undoc, "plan-v1.md")
            self.assertTrue(any("Undocumented contract: DOCUMENT" in p for p in probs), probs)

            # plan-v2.md REQUIRES plan-prep-frozen.json (no silent fallback to plan-prep.json)
            v2_plan = valid_v2_plan_text(version=2, include_residue=True)
            _, probs_missing_frozen = plan_schema.validate_prep_coverage(ctx, v2_plan, "plan-v2.md")
            self.assertTrue(
                any("plan-prep-frozen.json not found" in p for p in probs_missing_frozen),
                probs_missing_frozen,
            )

            # plan-prep-frozen.json with wrong schema ('plan-prep-v1') must be rejected for plan-v2.md
            bad_frozen = dict(prep)
            bad_frozen["schema"] = "plan-prep-v1"
            write(plan_dir / "plan-prep-frozen.json", json.dumps(bad_frozen, indent=2) + "\n")
            _, probs_bad_schema = plan_schema.validate_prep_coverage(ctx, v2_plan, "plan-v2.md")
            self.assertTrue(
                any("schema must be 'plan-prep-frozen-v1'" in p for p in probs_bad_schema),
                probs_bad_schema,
            )

            # Once plan-prep-frozen.json has schema 'plan-prep-frozen-v1', plan-v2.md enforces extra Round 1 hit
            frozen = dict(prep)
            frozen["schema"] = "plan-prep-frozen-v1"
            frozen["verdict_hits"] = list(prep["verdict_hits"]) + [
                {"source": "round1", "file": "nscad/src/caller.cpp", "line": 2},
            ]
            write(plan_dir / "plan-prep-frozen.json", json.dumps(frozen, indent=2) + "\n")
            _, probs = plan_schema.validate_prep_coverage(ctx, v2_plan, "plan-v2.md")
            self.assertTrue(any("nscad/src/caller.cpp:2" in p for p in probs), probs)

    def test_residue_grep_checks(self) -> None:
        # Missing ## Residue grep in plan-v2.md fails
        no_res = valid_v2_plan_text(version=1, include_residue=False)
        _, probs = plan_schema.validate_residue_grep(no_res, "plan-v2.md")
        self.assertTrue(any("missing '## Residue grep'" in p for p in probs), probs)

        # Clean plan-v2.md with 0 stale hits passes
        clean = valid_v2_plan_text(version=2, include_residue=True)
        count, probs = plan_schema.validate_residue_grep(clean, "plan-v2.md")
        self.assertEqual(count, 1)
        self.assertEqual(probs, [])

        # Stale hit outside ## Residue grep fails
        dirty = clean.replace("Summary: `GEOMETRIC_EPS`", "Summary: STALE_TOKEN_XYZ `GEOMETRIC_EPS`")
        _, probs = plan_schema.validate_residue_grep(dirty, "plan-v2.md")
        self.assertTrue(any("stale residue match" in p for p in probs), probs)

    def test_live_batch1_prep_coverage_integration(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            out = Path(td)
            res = subprocess.run(
                [
                    sys.executable,
                    str(SCRIPTS / "plan_prep.py"),
                    "--unit", "ga-angle-clip-offset",
                    "--batch", "1",
                    "--out-dir", str(out),
                ],
                cwd=str(ROOT),
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
                text=True,
            )
            self.assertEqual(res.returncode, 0, msg=res.stderr)
            prep = json.loads((out / "plan-prep.json").read_text(encoding="utf-8"))
            self.assertEqual(len(prep["verdict_hits"]), 168)

            # Build a minimal complete synthetic plan covering every live prep item
            caller_files = sorted({
                c["file"]
                for fn in prep["callers"]["functions"]
                for c in fn.get("direct_callers", [])
            } | {
                cs["file"]
                for cs in prep["callers"]["src_call_sites"]
                if cs["file"].startswith("nscad/src/")
            })
            changed_names = [fn["name"] for fn in prep["callers"]["functions"]]
            test_files = [tf["file"] for tf in prep["existing_tests"]["files"]]
            test_call_sites = sorted({
                f"{cs['file']}:{cs['line']}"
                for cs in prep["existing_tests"]["call_sites"]
            })
            const_lines = [
                f"- `{c['name']}` has {c['tolerance_refs_count']} refs (`{c['test_grep_count']}` test hits)."
                for c in prep["policy_constants"]
            ]
            hit_rows = [
                f"| `{h['file']}:{h['line']}` | `DEFERRED` | No | synthetic check |"
                for h in prep["verdict_hits"]
            ]
            undoc_sections = []
            for u in prep["undocumented_contracts"]["batch_items"]:
                undoc_sections.extend([
                    f"## Section {u['act_id']}",
                    "",
                    "### Q2. Breakage and contract risk",
                    "",
                    "- Undocumented contract: DOCUMENT. EV:SOURCE nscad/src/geometry/Geometry.cpp:320",
                    "",
                ])
            syn_plan = "\n".join([
                "# Synthetic live prep coverage check",
                "",
                f"- **Plan Format:** {BT}plan-v2-schema{BT}",
                "",
                "## Files Permitted to Edit in Phase 4",
                "",
                f"- {BT}nscad/src/geometry/Geometry.cpp{BT}",
                "",
                "## Constants",
                "",
                *const_lines,
                "",
                "## Verdict Table",
                "",
                "| Location | Verdict | Included? | Note |",
                "|---|---|---|---|",
                *hit_rows,
                "",
                "## Callers and Tests",
                "",
                "### Q1. Impact map",
                "",
                "- Changed: " + ", ".join(f"`{n}`" for n in changed_names),
                *[f"- `{cf}`" for cf in caller_files],
                "",
                "### Q3. Existing tests",
                "",
                *[f"- `{tf}`" for tf in test_files],
                *[f"- `{tcs}`" for tcs in test_call_sites],
                "",
                *undoc_sections,
            ]) + "\n"

            ctx = evc.Ctx(ROOT, out)
            stats, probs = plan_schema.validate_prep_coverage(
                ctx, syn_plan, "plan-v1.md", permitted=["nscad/src/geometry/Geometry.cpp"]
            )
            self.assertEqual(probs, [])
            # 168 source-hit rows share 8 exact locations between LES-MATH-001 and
            # helper:detail::reduce_large_angle -> 160 unique (file, line) verdict rows.
            self.assertEqual(stats["verdict_hits"], 160)
            self.assertEqual(stats["tests"], 5)
            self.assertEqual(stats["test_call_sites"], 21)
            self.assertEqual(stats["undoc"], 2)

            # Dropping a single test call site (trim_span.cpp:74) while keeping file name must fail
            dropped_q3 = syn_plan.replace("- `nscad/tests/geometry/trim_span.cpp:74`\n", "")
            _, q3_probs = plan_schema.validate_prep_coverage(
                ctx, dropped_q3, "plan-v1.md", permitted=["nscad/src/geometry/Geometry.cpp"]
            )
            self.assertTrue(
                any("Q3 missing existing test call site nscad/tests/geometry/trim_span.cpp:74" in p for p in q3_probs),
                q3_probs,
            )

            # Dropping a single Grip.cpp:417 row must fail (Grip.cpp:410 alone does not cover it)
            dropped = syn_plan.replace(
                "| `nscad/src/edit/Grip.cpp:417` | `DEFERRED` | No | synthetic check |\n", ""
            )
            _, dprobs = plan_schema.validate_prep_coverage(
                ctx, dropped, "plan-v1.md", permitted=["nscad/src/geometry/Geometry.cpp"]
            )
            self.assertTrue(any("nscad/src/edit/Grip.cpp:417" in p for p in dprobs), dprobs)


if __name__ == "__main__":
    unittest.main()
