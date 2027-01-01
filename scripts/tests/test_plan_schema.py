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
import re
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

    # Synthetic backlog for gate_post_p3 and ACT target-overlap tests
    write(
        repo / "actions" / "backlog.md",
        "\n".join([
            "# Backlog",
            "",
            "## Items",
            "",
            "### `mod-demo` (`abc1234`)",
            "",
            "| ID | Kind | Target | Summary | Source | Status |",
            "|---|---|---|---|---|---|",
            "| `ACT-DEMO-001` | `DEFECT` | `nscad/src/demo.cpp:8` | fix target_fn | Item 1 | `APPROVED` |",
            "| `ACT-DEMO-002` | `DEFECT` | `nscad/src/other.cpp:2-3` | future range | Item 2 | `OPEN` |",
            "| `ACT-DEMO-003` | `DESIGN_DECISION` | `nscad/src/other.cpp:10-12` | non-overlapping | Item 3 | `OPEN` |",
            "| `ACT-DEMO-004` | `DEFECT` | `nscad/src/other.cpp:2`, `:3` | shorthand multi-span | Item 4 | `OPEN` |",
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
            {
                "source": "LES-DEMO-001",
                "sources": ["LES-DEMO-001"],
                "file": "nscad/src/other.cpp",
                "line": 2,
                "snippet": "double a = x / len;",
            },
            {
                "source": "LES-DEMO-001",
                "sources": ["LES-DEMO-001"],
                "file": "nscad/src/other.cpp",
                "line": 3,
                "snippet": "double b = y / len;",
            },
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
    write_verdicts_json(
        plan_dir,
        plan_file="plan-v1.md",
        prep_file="plan-prep.json",
        entries=[
            {
                "file": "nscad/src/other.cpp",
                "line": 2,
                "verdict": "NOT_SAME_PATTERN",
                "reason": "Unrelated division outside target_fn.",
                "ref": "",
            },
            {
                "file": "nscad/src/other.cpp",
                "line": 3,
                "verdict": "DEFERRED",
                "reason": "Tracked in future unit backlog row.",
                "ref": "PROPOSED:ACT-DEMO-005",
            },
        ],
    )
    return repo, plan_dir, prep


def write_verdicts_json(
    plan_dir: Path,
    plan_file: str = "plan-v1.md",
    prep_file: str = "plan-prep.json",
    entries: list[dict] | None = None,
    name: str | None = None,
) -> Path:
    out_name = name or plan_file.replace("plan-", "verdicts-").replace(".md", ".json")
    path = plan_dir / out_name
    data = {
        "schema": "plan-verdicts-v1",
        "plan_file": plan_file,
        "prep_file": prep_file,
        "entries": entries if entries is not None else [],
    }
    write(path, json.dumps(data, indent=2) + "\n")
    return path


def valid_v2_plan_text(version: int = 1, include_residue: bool = False, omit_current: bool = True) -> str:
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
    ]
    if not omit_current:
        lines.extend([
            "- **CURRENT:**",
            f"{FENCE}cpp",
            "double target_fn(double x) {",
            "    return x + 1.0;",
            "}",
            FENCE,
        ])
    lines.extend([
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
    ])
    if not omit_current:
        lines.extend([
            "- **CURRENT:**",
            f"{FENCE}cpp",
            "TEST_CASE(DemoOld) {",
            "    ASSERT_TRUE(true);",
            "}",
            FENCE,
        ])
    lines.extend([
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
    ])
    if not omit_current:
        lines.extend([
            "- **CURRENT:**",
            f"{FENCE}cmake",
            "add_executable(kernel_tests",
            "    tests/test_demo.cpp",
            ")",
            FENCE,
        ])
    lines.extend([
        "- **REPLACEMENT:**",
        f"{FENCE}cmake",
        "add_executable(kernel_tests",
        "    tests/test_demo.cpp",
        "    tests/test_demo_extra.cpp",
        ")",
        FENCE,
        "",
        "## Proposed Backlog Additions",
        "",
        "| ID | Target | Summary |",
        "|---|---|---|",
        "| `PROPOSED:ACT-DEMO-005` | `nscad/src/other.cpp:3` | future unit division |",
    ])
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


def write_zrev_probe(ev_dir: Path, stem: str, driver_body: str = "int main() { return 42; }\n") -> None:
    drv_sha = sha256_bytes(driver_body.encode("utf-8"))
    write(ev_dir / "src" / f"{stem}.cpp", driver_body)
    for lv in ("O0", "O2"):
        write(
            ev_dir / f"{stem}-{lv}.txt",
            "\n".join([
                "tool: scripts/run_probe.py",
                "commit: abc1234",
                f"input: driver src/{stem}.cpp sha256={drv_sha}",
                f"run: {stem}",
                "status: EXIT 0",
                "POST=42",
            ]) + "\n",
        )
    write(ev_dir / f"{stem}.compare.txt", f"compare: {stem}-O0.txt vs {stem}-O2.txt\nresult: IDENTICAL\n")
    write(ev_dir / f"{stem}.commands.txt", "run_probe.py\n")


def write_zrev_oracle(ev_dir: Path, stem: str) -> None:
    spec = '{"cases": []}\n'
    write(ev_dir / "src" / f"{stem}.ref.json", spec)
    write(
        ev_dir / f"{stem}.ref.txt",
        "\n".join([
            "tool: scripts/ref_oracle.py",
            f"input: spec src/{stem}.ref.json sha256={sha256_bytes(spec.encode('utf-8'))}",
            "case 0: OK",
        ]) + "\n",
    )


def write_pass_review(plan_dir: Path, plan_name: str, plan_text: str) -> None:
    sha = sha256_bytes(plan_text.encode("utf-8"))
    m = re.match(r"^plan-v([0-9]+)\.md$", plan_name)
    ver = int(m.group(1)) if m else 1
    stem = f"zrev-v{ver}-post"
    write_zrev_probe(plan_dir / "evidence", stem, f"int main() {{ return {10 + ver}; }}\n")
    tests_s = ", ".join(evc.new_test_names(plan_text))
    note = f"Verified post-fix output ({tests_s})." if tests_s else "Verified post-fix output."
    write(
        plan_dir / plan_name.replace("plan-", "plan-review-"),
        "\n".join([
            "VERDICT: PASS",
            f"PLAN-FILE: {plan_name}",
            f"PLAN-SHA256: {sha}",
            "",
            f"- {note} EV:MEASURED evidence/{stem}-O0.txt:6",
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
            self.assertTrue(any("plan folder whitelist" in n for n in names))
            self.assertTrue(any("plan-v2-schema Q5 4-op edit blocks" in n for n in names))
            self.assertTrue(any("plan-prep coverage" in n for n in names))

    def test_q5_negative_cases(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            base = Path(td)
            repo, plan_dir, _ = build_synthetic_fixture(base)
            ctx = evc.Ctx(repo, plan_dir)
            base_plan = valid_v2_plan_text(version=1, omit_current=False)
            short_plan = valid_v2_plan_text(version=1, omit_current=True)

            # 0a. Short REPLACE without CURRENT passes
            _, probs = plan_schema.validate_q5_ops(ctx, short_plan, "plan-v1.md")
            self.assertEqual(probs, [])

            # 0b. Out-of-range LINES without CURRENT fails
            oob = short_plan.replace(f"- **LINES:** {BT}8-10{BT}", f"- **LINES:** {BT}8-999{BT}", 1)
            _, probs = plan_schema.validate_q5_ops(ctx, oob, "plan-v1.md")
            self.assertTrue(any("out of range" in p for p in probs), probs)

            # 0c. Empty CURRENT fails
            empty_cur = short_plan.replace(
                f"- **LINES:** {BT}8-10{BT}\n- **REPLACEMENT:**",
                f"- **LINES:** {BT}8-10{BT}\n- **CURRENT:**\n{FENCE}cpp\n{FENCE}\n- **REPLACEMENT:**",
                1,
            )
            _, probs = plan_schema.validate_q5_ops(ctx, empty_cur, "plan-v1.md")
            self.assertTrue(any("CURRENT field is empty" in p for p in probs), probs)

            # 0d. Duplicate #include check uses base lines when CURRENT omitted
            dup_inc_rep = short_plan.replace(
                "double target_fn(double x) {\n    return x + 2.0;",
                "#include <cmath>\ndouble target_fn(double x) {\n    return x + 2.0;",
                1,
            )
            _, probs = plan_schema.validate_q5_ops(ctx, dup_inc_rep, "plan-v1.md")
            self.assertTrue(any("duplicate #include <cmath>" in p for p in probs), probs)

            # 0e. Replacing the line holding #include <cmath> without CURRENT is allowed
            replace_inc = short_plan.replace(
                f"- **LINES:** {BT}8-10{BT}\n- **REPLACEMENT:**\n{FENCE}cpp\ndouble target_fn(double x) {{\n    return x + 2.0;\n}}\n{FENCE}",
                f"- **LINES:** {BT}1-1{BT}\n- **REPLACEMENT:**\n{FENCE}cpp\n#include <cmath>\n{FENCE}",
                1,
            )
            _, probs = plan_schema.validate_q5_ops(ctx, replace_inc, "plan-v1.md")
            self.assertFalse(any("duplicate #include <cmath>" in p for p in probs), probs)

            # 1. Off-by-one LINES mismatch in REPLACE (when CURRENT provided)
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

            # ## Verdict hits Markdown table inside plan-vN.md is forbidden
            md_table = base_plan + "\n## Verdict hits\n\n| Loc | Verdict |\n|---|---|\n"
            _, probs = plan_schema.validate_prep_coverage(ctx, md_table, "plan-v1.md")
            self.assertTrue(any("'## Verdict hits' Markdown table is forbidden" in p for p in probs), probs)

            # Missing verdicts-v1.json fails
            (plan_dir / "verdicts-v1.json").unlink()
            _, probs = plan_schema.validate_prep_coverage(ctx, base_plan, "plan-v1.md")
            self.assertTrue(any("verdicts-v1.json not found" in p for p in probs), probs)

            # Forbidden 'snippet' key inside verdicts-v1.json entry
            write_verdicts_json(
                plan_dir,
                entries=[
                    {
                        "file": "nscad/src/other.cpp",
                        "line": 2,
                        "verdict": "NOT_SAME_PATTERN",
                        "reason": "Unrelated division.",
                        "snippet": "double a = x / len;",
                    },
                    {
                        "file": "nscad/src/other.cpp",
                        "line": 3,
                        "verdict": "DEFERRED",
                        "reason": "Future unit.",
                        "ref": "PROPOSED:ACT-DEMO-005",
                    },
                ],
            )
            _, probs = plan_schema.validate_prep_coverage(ctx, base_plan, "plan-v1.md")
            self.assertTrue(any("forbidden 'snippet' key" in p for p in probs), probs)

            # Missing verdict hit (exact line granularity: line 2 does NOT cover line 3)
            write_verdicts_json(
                plan_dir,
                entries=[
                    {
                        "file": "nscad/src/other.cpp",
                        "line": 2,
                        "verdict": "NOT_SAME_PATTERN",
                        "reason": "Unrelated division.",
                    },
                ],
            )
            _, probs = plan_schema.validate_prep_coverage(ctx, base_plan, "plan-v1.md")
            self.assertTrue(any("missing verdict hit nscad/src/other.cpp:3" in p for p in probs), probs)

            # Duplicate and extra entries fail
            write_verdicts_json(
                plan_dir,
                entries=[
                    {"file": "nscad/src/other.cpp", "line": 2, "verdict": "NOT_SAME_PATTERN", "reason": "ok"},
                    {"file": "nscad/src/other.cpp", "line": 2, "verdict": "NOT_SAME_PATTERN", "reason": "dup"},
                    {"file": "nscad/src/other.cpp", "line": 3, "verdict": "DEFERRED", "reason": "ok", "ref": "PROPOSED:ACT-DEMO-005"},
                    {"file": "nscad/src/caller.cpp", "line": 2, "verdict": "OUT_OF_SCOPE", "reason": "extra"},
                ],
            )
            _, probs = plan_schema.validate_prep_coverage(ctx, base_plan, "plan-v1.md")
            self.assertTrue(any("duplicate verdict entry" in p for p in probs), probs)
            self.assertTrue(any("unknown location nscad/src/caller.cpp:2" in p for p in probs), probs)

            # INCLUDED on a file not in Files Permitted
            write_verdicts_json(
                plan_dir,
                entries=[
                    {"file": "nscad/src/other.cpp", "line": 2, "verdict": "INCLUDED", "reason": "oops"},
                    {"file": "nscad/src/other.cpp", "line": 3, "verdict": "DEFERRED", "reason": "ok", "ref": "PROPOSED:ACT-DEMO-005"},
                ],
            )
            _, probs = plan_schema.validate_prep_coverage(ctx, base_plan, "plan-v1.md")
            self.assertTrue(any("not in Files Permitted" in p for p in probs), probs)

            # NOT INCLUDED / NOT_INCLUDED / invented token (SAFE) rejected
            for bad_tok in ("NOT INCLUDED", "NOT_INCLUDED", "SAFE"):
                write_verdicts_json(
                    plan_dir,
                    entries=[
                        {"file": "nscad/src/other.cpp", "line": 2, "verdict": bad_tok, "reason": "bad token"},
                        {"file": "nscad/src/other.cpp", "line": 3, "verdict": "DEFERRED", "reason": "ok", "ref": "PROPOSED:ACT-DEMO-005"},
                    ],
                )
                _, probs = plan_schema.validate_prep_coverage(ctx, base_plan, "plan-v1.md")
                self.assertTrue(
                    any("invalid verdict token" in p and "nscad/src/other.cpp:2" in p for p in probs),
                    (bad_tok, probs),
                )

            # Placeholder / empty reason rejected
            for bad_reason in ("", "TBD", "placeholder"):
                write_verdicts_json(
                    plan_dir,
                    entries=[
                        {"file": "nscad/src/other.cpp", "line": 2, "verdict": "NOT_SAME_PATTERN", "reason": bad_reason},
                        {"file": "nscad/src/other.cpp", "line": 3, "verdict": "DEFERRED", "reason": "ok", "ref": "PROPOSED:ACT-DEMO-005"},
                    ],
                )
                _, probs = plan_schema.validate_prep_coverage(ctx, base_plan, "plan-v1.md")
                self.assertTrue(any("non-placeholder" in p for p in probs), (bad_reason, probs))

            # ALREADY_TRACKED target overlap checks (range match passes, non-overlapping fails)
            write_verdicts_json(
                plan_dir,
                entries=[
                    {"file": "nscad/src/other.cpp", "line": 2, "verdict": "ALREADY_TRACKED", "reason": "matches range", "ref": "ACT-DEMO-002"},
                    {"file": "nscad/src/other.cpp", "line": 3, "verdict": "ALREADY_TRACKED", "reason": "bad target", "ref": "ACT-DEMO-003"},
                ],
            )
            _, probs = plan_schema.validate_prep_coverage(ctx, base_plan, "plan-v1.md")
            self.assertFalse(any("nscad/src/other.cpp:2" in p for p in probs), probs)
            self.assertTrue(any("nscad/src/other.cpp:3" in p and "does not overlap" in p for p in probs), probs)

            # DEFERRED accepts overlapping OPEN ACT-, shorthand multi-span, and declared PROPOSED:ACT-;
            # rejects undeclared PROPOSED:ACT- and non-overlapping OPEN ACT-
            write_verdicts_json(
                plan_dir,
                entries=[
                    {"file": "nscad/src/other.cpp", "line": 2, "verdict": "DEFERRED", "reason": "shorthand span", "ref": "ACT-DEMO-004"},
                    {"file": "nscad/src/other.cpp", "line": 3, "verdict": "DEFERRED", "reason": "declared prop", "ref": "PROPOSED:ACT-DEMO-005"},
                ],
            )
            _, probs = plan_schema.validate_prep_coverage(ctx, base_plan, "plan-v1.md")
            self.assertEqual(probs, [])

            write_verdicts_json(
                plan_dir,
                entries=[
                    {"file": "nscad/src/other.cpp", "line": 2, "verdict": "DEFERRED", "reason": "undeclared", "ref": "PROPOSED:ACT-DEMO-999"},
                    {"file": "nscad/src/other.cpp", "line": 3, "verdict": "DEFERRED", "reason": "declared prop", "ref": "PROPOSED:ACT-DEMO-005"},
                ],
            )
            _, probs = plan_schema.validate_prep_coverage(ctx, base_plan, "plan-v1.md")
            self.assertTrue(any("PROPOSED:ACT-DEMO-999 is not declared" in p for p in probs), probs)

            # Restore valid verdicts-v1.json for Q1/Q2/Q3 checks
            write_verdicts_json(
                plan_dir,
                entries=[
                    {"file": "nscad/src/other.cpp", "line": 2, "verdict": "NOT_SAME_PATTERN", "reason": "unrelated"},
                    {"file": "nscad/src/other.cpp", "line": 3, "verdict": "DEFERRED", "reason": "ok", "ref": "PROPOSED:ACT-DEMO-005"},
                ],
            )

            # Missing existing test file in Q3 fails
            miss_q3 = base_plan.replace(
                "- `nscad/tests/test_demo.cpp` exercises `target_fn`. EV:SOURCE nscad/tests/test_demo.cpp:1",
                "- something else. EV:SOURCE nscad/src/demo.cpp:8",
            )
            _, probs = plan_schema.validate_prep_coverage(ctx, miss_q3, "plan-v1.md")
            self.assertTrue(any("Q3 missing existing test file nscad/tests/test_demo.cpp" in p for p in probs), probs)

            # Keeping test file name in Q3 without exact call-site line PASSES (proven by --ctest)
            no_q3_line = base_plan.replace(
                "EV:SOURCE nscad/tests/test_demo.cpp:1",
                "EV:SOURCE nscad/src/demo.cpp:8",
            )
            _, probs = plan_schema.validate_prep_coverage(ctx, no_q3_line, "plan-v1.md")
            self.assertEqual(probs, [])

            # Top-level ## Existing Tests section satisfies Q3 file check
            top_h2_q3 = base_plan.replace(
                "### Q3. Existing tests\n\n- `nscad/tests/test_demo.cpp` exercises `target_fn`. EV:SOURCE nscad/tests/test_demo.cpp:1",
                "### Q3. Existing tests\n\n- See top-level Existing Tests section. EV:SOURCE nscad/src/demo.cpp:8",
            ) + "\n## Existing Tests\n\n- `nscad/tests/test_demo.cpp`\n"
            _, probs = plan_schema.validate_prep_coverage(ctx, top_h2_q3, "plan-v1.md")
            self.assertEqual(probs, [])

            # Missing caller file in Q1 fails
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

            # Once plan-prep-frozen.json has schema 'plan-prep-frozen-v1', plan-v2.md requires verdicts-v2.json
            frozen = dict(prep)
            frozen["schema"] = "plan-prep-frozen-v1"
            frozen["verdict_hits"] = list(prep["verdict_hits"]) + [
                {"source": "round1-review", "file": "nscad/src/caller.cpp", "line": 2, "snippet": "double call_it(double x) { return target_fn(x); }"},
            ]
            write(plan_dir / "plan-prep-frozen.json", json.dumps(frozen, indent=2) + "\n")
            _, probs_no_v2 = plan_schema.validate_prep_coverage(ctx, v2_plan, "plan-v2.md")
            self.assertTrue(any("verdicts-v2.json not found" in p for p in probs_no_v2), probs_no_v2)

            write_verdicts_json(
                plan_dir,
                plan_file="plan-v2.md",
                prep_file="plan-prep-frozen.json",
                entries=[
                    {"file": "nscad/src/other.cpp", "line": 2, "verdict": "NOT_SAME_PATTERN", "reason": "unrelated"},
                    {"file": "nscad/src/other.cpp", "line": 3, "verdict": "DEFERRED", "reason": "ok", "ref": "PROPOSED:ACT-DEMO-005"},
                ],
            )
            _, probs = plan_schema.validate_prep_coverage(ctx, v2_plan, "plan-v2.md")
            self.assertTrue(any("missing verdict hit nscad/src/caller.cpp:2" in p for p in probs), probs)

    def test_plan_dir_whitelist_and_evidence_sets(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            base = Path(td)
            _, plan_dir, _ = build_synthetic_fixture(base)
            write(plan_dir / "plan-v1.md", valid_v2_plan_text(version=1))
            write(plan_dir / "dryrun" / "plan-v1.dryrun.txt", "ok\n")
            write(plan_dir / "dryrun" / "plan-v1.dryrun.json", "{}\n")
            write(plan_dir / "dryrun" / "plan-v1.dryrun-cmds.txt", "cmds\n")
            write(plan_dir / "dryrun" / "plan-v1.dryrun-O0.txt", "o0\n")
            write(plan_dir / "dryrun" / "plan-v1.dryrun-O2.txt", "o2\n")

            # Valid repeated probe (-2), red-test (-2), and oracle (-2) sets
            ev = plan_dir / "evidence"
            write(ev / "probe-2.commands.txt", "cmd\n")
            write(ev / "probe-2-O0.txt", "o0\n")
            write(ev / "probe-2-O2.txt", "o2\n")
            write(ev / "probe-2.compare.txt", "IDENTICAL\n")
            write(ev / "src" / "probe-2.cpp", "int main(){}\n")

            write(ev / "red-2.commands.txt", "cmd\n")
            write(ev / "red-2.result.txt", "verdict: RED\n")
            write(ev / "red-2.base-O0.txt", "o0\n")
            write(ev / "red-2.base-O2.txt", "o2\n")
            write(ev / "red-2.fixed-O0.txt", "o0\n")
            write(ev / "red-2.fixed-O2.txt", "o2\n")
            write(ev / "src" / "red-2" / "nscad" / "tests" / "t.cpp", "TEST_CASE(X){}\n")

            write(ev / "oracle-2.ref.txt", "ref\n")
            write(ev / "src" / "oracle-2.ref.json", "{}\n")

            self.assertEqual(plan_schema.validate_plan_dir_whitelist(plan_dir), [])

            # Inject unauthorized files/dirs across top-level, dryrun/, and evidence/
            write(plan_dir / "drivers" / "tmp.cpp", "int main(){}\n")
            write(plan_dir / "verdict-table.txt", "stray\n")
            write(plan_dir / "dryrun" / "plan-v2-2.dryrun.txt", "bad\n")
            write(ev / "verdict-table.txt", "stray\n")
            write(ev / "foo-O0.txt", "orphan\n")
            write(ev / "drivers" / "bad.cpp", "bad\n")
            write(ev / "src" / "scratch.cpp", "orphan\n")
            write(ev / "src" / "red-2" / "nscad" / "src" / "bad.cpp", "outside tests\n")

            probs = plan_schema.validate_plan_dir_whitelist(plan_dir)
            joined = "\n".join(probs)
            self.assertIn("unauthorized directory in plan folder: drivers/", joined)
            self.assertIn("unauthorized file in plan folder: verdict-table.txt", joined)
            self.assertIn("unauthorized file in dryrun/: plan-v2-2.dryrun.txt", joined)
            self.assertIn("orphan or unauthorized file in evidence/: verdict-table.txt", joined)
            self.assertIn("orphan or unauthorized file in evidence/: foo-O0.txt", joined)
            self.assertIn("unauthorized subdirectory in evidence/: drivers/", joined)
            self.assertIn("orphan or unauthorized file in evidence/src/: scratch.cpp", joined)
            self.assertIn("red-test overlay outside nscad/tests/", joined)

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
                    "--act-ids", "ACT-GEOMETRY-044,ACT-GEOMETRY-045,ACT-GEOMETRY-046,ACT-GEOMETRY-047,ACT-GEOMETRY-051",
                    "--out-dir", str(out),
                ],
                cwd=str(ROOT),
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
                text=True,
            )
            self.assertEqual(res.returncode, 0, msg=res.stderr)
            prep = json.loads((out / "plan-prep.json").read_text(encoding="utf-8"))
            self.assertGreater(len(prep["verdict_hits"]), 100)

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
            changed_fn_parts = [
                (
                    f"`{fn['name']}` (`{fn['file']}:{fn['line']}-{fn['end_line']}`)"
                    if int(fn.get("end_line", 0)) > int(fn.get("line", 0))
                    else f"`{fn['name']}` (`{fn['file']}:{fn['line']}`)"
                )
                for fn in prep["changed_functions"]
            ]
            dc_dedup: dict[tuple[str, str], dict] = {}
            for fn in prep["callers"]["functions"]:
                for c in fn.get("direct_callers", []):
                    key = (c["file"], c["qualified_name"])
                    rec = dc_dedup.setdefault(
                        key,
                        {"file": c["file"], "qn": c["qualified_name"], "line": c["line"], "cs": set()},
                    )
                    for ln in c.get("call_site_lines", []):
                        rec["cs"].add(int(ln))
            dc_bullets = []
            dc_files = set()
            for (cfile, qn), rec in sorted(dc_dedup.items()):
                dc_files.add(cfile)
                short = qn.rsplit("::", 1)[-1]
                req_lns = sorted(rec["cs"]) if rec["cs"] else [rec["line"]]
                ev_str = " ".join(f"EV:SOURCE {cfile}:{ln}" for ln in req_lns)
                dc_bullets.append(f"- `{cfile}:{req_lns[0]}` (`{short}`): impact note. {ev_str}")
            extra_caller_files = [cf for cf in caller_files if cf not in dc_files]

            test_files = [tf["file"] for tf in prep["existing_tests"]["files"]]
            const_lines = [
                f"- `{c['name']}` has {c['tolerance_refs_count']} refs (`{c['test_grep_count']}` test hits)."
                for c in prep["policy_constants"]
            ]
            verdict_entries = [
                {
                    "file": h["file"],
                    "line": h["line"],
                    "verdict": "DEFERRED",
                    "reason": "synthetic check",
                    "ref": "PROPOSED:ACT-GEOMETRY-999",
                }
                for h in prep["verdict_hits"]
            ]
            write_verdicts_json(
                out,
                plan_file="plan-v1.md",
                prep_file="plan-prep.json",
                entries=verdict_entries,
            )
            scope_rows = [
                "## 1. Scope",
                "",
                "| ID | Kind | Target | Included? | Edit |",
                "|---|---|---|---|---|",
            ]
            for bi in prep["batch_items"]:
                spans = bi.get("changed_function_spans") or []
                tgt = ", ".join(f"`{s}`" for s in spans) if spans else bi["target"]
                scope_rows.append(f"| `{bi['id']}` | `{bi['kind']}` | {tgt} | Yes | fix |")

            undoc_ids = {u["act_id"] for u in prep["undocumented_contracts"]["batch_items"]}
            act_sections = []
            for idx_i, bi in enumerate(prep["batch_items"], start=3):
                spans = bi.get("changed_function_spans") or []
                hdr_tgt = ", ".join(f"`{s}`" for s in spans) if spans else bi["target"]
                act_sections.extend([
                    f"## {idx_i}. {bi['id']} - {bi['kind']} ({hdr_tgt})",
                    "",
                    "### Q2. Breakage and contract risk",
                    "",
                    (
                        "- Undocumented contract: DOCUMENT. EV:SOURCE nscad/src/geometry/Geometry.cpp:320"
                        if bi["id"] in undoc_ids
                        else "- Covered. EV:SOURCE nscad/src/geometry/Geometry.cpp:320"
                    ),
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
                *scope_rows,
                "",
                "## Constants",
                "",
                *const_lines,
                "",
                "## Callers and Tests",
                "",
                "### Q1. Impact map",
                "",
                "- Changed functions: " + ", ".join(changed_fn_parts),
                *dc_bullets,
                *[f"- `{cf}`: unaffected." for cf in extra_caller_files],
                "",
                "### Q3. Existing tests",
                "",
                *[f"- `{tf}`" for tf in test_files],
                "",
                *act_sections,
                "## Proposed Backlog Additions",
                "",
                "| ID | Target | Summary |",
                "|---|---|---|",
                "| `PROPOSED:ACT-GEOMETRY-999` | `nscad/src/geometry/Geometry.cpp:1` | synthetic future |",
            ]) + "\n"

            ctx = evc.Ctx(ROOT, out)
            stats, probs = plan_schema.validate_prep_coverage(
                ctx, syn_plan, "plan-v1.md", permitted=["nscad/src/geometry/Geometry.cpp"]
            )
            self.assertEqual(probs, [])
            self.assertEqual(stats["verdict_hits"], len(prep["verdict_hits"]))
            self.assertEqual(stats["tests"], len(test_files))
            self.assertEqual(stats["undoc"], 2)
            self.assertIn("nscad/tests/test_math_migration_annotation.cpp", test_files)
            self.assertIn("nscad/tests/test_math_migration_edit.cpp", test_files)
            self.assertIn("nscad/tests/test_math_migration_geometry.cpp", test_files)

            # Dropping a single test file from Q3 must fail
            dropped_q3 = syn_plan.replace("- `nscad/tests/geometry/trim_span.cpp`\n", "")
            _, q3_probs = plan_schema.validate_prep_coverage(
                ctx, dropped_q3, "plan-v1.md", permitted=["nscad/src/geometry/Geometry.cpp"]
            )
            self.assertTrue(
                any("Q3 missing existing test file nscad/tests/geometry/trim_span.cpp" in p for p in q3_probs),
                q3_probs,
            )

            # Dropping a single Grip.cpp entry from verdicts-v1.json must fail
            grip_entry = next(e for e in verdict_entries if e["file"] == "nscad/src/edit/Grip.cpp")
            dropped_entries = [
                e for e in verdict_entries
                if not (e["file"] == grip_entry["file"] and e["line"] == grip_entry["line"])
            ]
            write_verdicts_json(
                out,
                plan_file="plan-v1.md",
                prep_file="plan-prep.json",
                entries=dropped_entries,
            )
            _, dprobs = plan_schema.validate_prep_coverage(
                ctx, syn_plan, "plan-v1.md", permitted=["nscad/src/geometry/Geometry.cpp"]
            )
            self.assertTrue(
                any(f"{grip_entry['file']}:{grip_entry['line']}" in p for p in dprobs),
                dprobs,
            )

            # Live ACT-GEOMETRY-039 (:192-193) must NOT match Entity.cpp:261
            bad_tracked = list(verdict_entries)
            replaced = False
            for idx_e, e in enumerate(bad_tracked):
                if e["file"] == "nscad/src/geometry/Entity.cpp" and e["line"] == 261:
                    bad_tracked[idx_e] = {
                        "file": "nscad/src/geometry/Entity.cpp",
                        "line": 261,
                        "verdict": "ALREADY_TRACKED",
                        "reason": "wrong line target",
                        "ref": "ACT-GEOMETRY-039",
                    }
                    replaced = True
                    break
            if replaced:
                write_verdicts_json(
                    out,
                    plan_file="plan-v1.md",
                    prep_file="plan-prep.json",
                    entries=bad_tracked,
                )
                _, tprobs = plan_schema.validate_prep_coverage(
                    ctx, syn_plan, "plan-v1.md", permitted=["nscad/src/geometry/Geometry.cpp"]
                )
                self.assertTrue(
                    any("ACT-GEOMETRY-039 target does not overlap" in p for p in tprobs),
                    tprobs,
                )

    def test_review_fixes_schema_validation(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            base = Path(td)
            repo, plan_dir, _ = build_synthetic_fixture(base)
            v1_text = valid_v2_plan_text(version=1)
            write(plan_dir / "plan-v1.md", v1_text)
            sha1 = sha256_bytes(v1_text.encode("utf-8"))
            revise_text = "\n".join([
                "VERDICT: REVISE",
                "PLAN-FILE: plan-v1.md",
                f"PLAN-SHA256: {sha1}",
                "",
                "- Fix invalid rationale. EV:SOURCE nscad/src/other.cpp:2",
            ]) + "\n"
            pass_text = "\n".join([
                "VERDICT: PASS",
                "PLAN-FILE: plan-v1.md",
                f"PLAN-SHA256: {sha1}",
                "",
                "- Verified red row. EV:MEASURED evidence/red_demo.result.txt:8",
            ]) + "\n"
            ctx = evc.Ctx(repo, plan_dir, base_commit="abc1234")

            # REVISE missing review-fixes-v1.json fails in both validator and evc.check_review
            _, probs = plan_schema.validate_review_fixes_json(plan_dir, revise_text, "plan-review-v1.md")
            self.assertTrue(any("requires review-fixes-v1.json" in p for p in probs), probs)
            _, rprobs, _ = evc.check_review(ctx, revise_text, "plan-review-v1.md")
            self.assertTrue(any("requires review-fixes-v1.json" in p for p in rprobs), rprobs)

            # PASS without review-fixes-v1.json passes
            _, probs = plan_schema.validate_review_fixes_json(plan_dir, pass_text, "plan-review-v1.md")
            self.assertEqual(probs, [])

            # PASS with non-empty fixes fails
            def write_rf(fixes: list[dict]) -> None:
                write(
                    plan_dir / "review-fixes-v1.json",
                    json.dumps({
                        "schema": "plan-review-fixes-v1",
                        "review_file": "plan-review-v1.md",
                        "plan_file": "plan-v1.md",
                        "fixes": fixes,
                    }, indent=2) + "\n",
                )

            write_rf([{
                "id": "F1",
                "kind": "plan_text",
                "target": {"section": "Q2"},
                "required_action": "Add citation",
                "required_citations": ["nscad/src/demo.cpp:8"],
            }])
            _, probs = plan_schema.validate_review_fixes_json(plan_dir, pass_text, "plan-review-v1.md")
            self.assertTrue(any("PASS review cannot have open fixes" in p for p in probs), probs)

            # REVISE with empty fixes list fails
            write_rf([])
            _, probs = plan_schema.validate_review_fixes_json(plan_dir, revise_text, "plan-review-v1.md")
            self.assertTrue(any("at least one entry" in p for p in probs), probs)

            # Kind-based mandatory mechanical fields
            # 1) verdict without accepted_verdicts
            write_rf([{
                "id": "F1",
                "kind": "verdict",
                "target": {"file": "nscad/src/other.cpp", "line": 2},
                "required_action": "Fix rationale",
                "forbidden_strings": ["bad reason"],
            }])
            _, probs = plan_schema.validate_review_fixes_json(plan_dir, revise_text, "plan-review-v1.md")
            self.assertTrue(any("requires non-empty 'accepted_verdicts'" in p for p in probs), probs)

            # 2) verdict with accepted_verdicts but neither required_citations nor forbidden_strings
            write_rf([{
                "id": "F1",
                "kind": "verdict",
                "target": {"file": "nscad/src/other.cpp", "line": 2},
                "required_action": "Fix rationale",
                "accepted_verdicts": ["NOT_SAME_PATTERN"],
            }])
            _, probs = plan_schema.validate_review_fixes_json(plan_dir, revise_text, "plan-review-v1.md")
            self.assertTrue(any("required_citations" in p and "forbidden_strings" in p for p in probs), probs)

            # 3) verdict with invented token in accepted_verdicts
            write_rf([{
                "id": "F1",
                "kind": "verdict",
                "target": {"file": "nscad/src/other.cpp", "line": 2},
                "required_action": "Fix rationale",
                "accepted_verdicts": ["SAFE"],
                "forbidden_strings": ["bad reason"],
            }])
            _, probs = plan_schema.validate_review_fixes_json(plan_dir, revise_text, "plan-review-v1.md")
            self.assertTrue(any("not in VALID_VERDICT_TOKENS" in p for p in probs), probs)

            # 4) q5_edit without citations or forbidden_strings
            write_rf([{
                "id": "F1",
                "kind": "q5_edit",
                "target": {"file": "nscad/src/demo.cpp"},
                "required_action": "Fix code",
            }])
            _, probs = plan_schema.validate_review_fixes_json(plan_dir, revise_text, "plan-review-v1.md")
            self.assertTrue(any("kind 'q5_edit' requires at least one" in p for p in probs), probs)

            # 5) q4_test without required_test_names
            write_rf([{
                "id": "F1",
                "kind": "q4_test",
                "target": {"section": "Q4"},
                "required_action": "Add test",
            }])
            _, probs = plan_schema.validate_review_fixes_json(plan_dir, revise_text, "plan-review-v1.md")
            self.assertTrue(any("requires non-empty 'required_test_names'" in p for p in probs), probs)

            # 6) plan_text and residue with no mechanical field, and invalid regex
            write_rf([
                {
                    "id": "F1",
                    "kind": "plan_text",
                    "target": {"section": "Q2"},
                    "required_action": "Clarify text",
                },
                {
                    "id": "F2",
                    "kind": "residue",
                    "target": {"section": "Residue grep"},
                    "required_action": "Track pattern",
                    "residue_patterns": ["[unclosed"],
                },
                {
                    "id": "F2",
                    "kind": "residue",
                    "target": {"section": "Residue grep"},
                    "required_action": "Duplicate id",
                    "residue_patterns": ["abc"],
                },
            ])
            _, probs = plan_schema.validate_review_fixes_json(plan_dir, revise_text, "plan-review-v1.md")
            joined = "\n".join(probs)
            self.assertIn("kind 'plan_text' requires at least one", joined)
            self.assertIn("invalid regex in residue_patterns", joined)
            self.assertIn("duplicate fix id 'F2'", joined)

            # Legacy review (without plan-v2-schema on reviewed plan) is untouched
            legacy_dir = base / "legacy_plan"
            write(legacy_dir / "plan-v1.md", "# Legacy plan\n\nNo schema header.\n")
            lctx = evc.Ctx(repo, legacy_dir, base_commit="abc1234")
            lrev = "VERDICT: REVISE\nPLAN-FILE: plan-v1.md\nPLAN-SHA256: " + "0" * 64 + "\n"
            _, lprobs, _ = evc.check_review(lctx, lrev, "plan-review-v1.md")
            self.assertEqual(lprobs, [])

    def test_check_review_v2_postfix_and_legacy_compat(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            base = Path(td)
            repo, plan_dir, _ = build_synthetic_fixture(base)
            ev = plan_dir / "evidence"
            planner_drv = "int main() { return 7; }\n"
            write_zrev_probe(ev, "planner_post", planner_drv)
            write_zrev_probe(ev, "zrev-v1-post", "int main() { return 99; }\n")
            write_zrev_probe(ev, "zrev-v1-dup", planner_drv)
            write_zrev_probe(ev, "zrev-v3-future", "int main() { return 55; }\n")
            write_zrev_oracle(ev, "zrev-v1-oracle")

            v1_text = valid_v2_plan_text(version=1)
            v2_text = valid_v2_plan_text(version=2, include_residue=True)
            write(plan_dir / "plan-v1.md", v1_text)
            write(plan_dir / "plan-v2.md", v2_text)
            sha1 = sha256_bytes(v1_text.encode("utf-8"))
            sha2 = sha256_bytes(v2_text.encode("utf-8"))
            ctx = evc.Ctx(repo, plan_dir, base_commit="abc1234")

            # 1) plan-v2-schema PASS citing only planner EV:MEASURED fails
            only_planner = "\n".join([
                "VERDICT: PASS",
                "PLAN-FILE: plan-v1.md",
                f"PLAN-SHA256: {sha1}",
                "",
                "- Planner output only. EV:MEASURED evidence/planner_post-O0.txt:6",
            ]) + "\n"
            _, probs, _ = evc.check_review(ctx, only_planner, "plan-review-v1.md")
            self.assertTrue(any("zrev-v<k>-" in p for p in probs), probs)

            # 2) plan-v2-schema PASS citing reviewer zrev-v1- EV:MEASURED or EV:REFERENCE passes
            rev_meas = "\n".join([
                "VERDICT: PASS",
                "PLAN-FILE: plan-v1.md",
                f"PLAN-SHA256: {sha1}",
                "",
                "- Post-fix probe covers DemoOld and DemoNew. EV:MEASURED evidence/zrev-v1-post-O0.txt:6",
            ]) + "\n"
            _, probs, _ = evc.check_review(ctx, rev_meas, "plan-review-v1.md")
            self.assertEqual(probs, [])

            rev_ref = "\n".join([
                "VERDICT: PASS",
                "PLAN-FILE: plan-v1.md",
                f"PLAN-SHA256: {sha1}",
                "",
                "- Post-fix oracle covers DemoOld and DemoNew. EV:REFERENCE evidence/zrev-v1-oracle.ref.txt:3",
            ]) + "\n"
            _, probs, _ = evc.check_review(ctx, rev_ref, "plan-review-v1.md")
            self.assertEqual(probs, [])

            # 3) plan-v2.md PASS citing reused zrev-v1- passes; zrev-v3- fails (k > N)
            v2_reuse = "\n".join([
                "VERDICT: PASS",
                "PLAN-FILE: plan-v2.md",
                f"PLAN-SHA256: {sha2}",
                "",
                "- Reused v1 post-fix probe for DemoOld and DemoNew. EV:MEASURED evidence/zrev-v1-post-O0.txt:6",
            ]) + "\n"
            _, probs, _ = evc.check_review(ctx, v2_reuse, "plan-review-v2.md")
            self.assertEqual(probs, [])

            v2_future = "\n".join([
                "VERDICT: PASS",
                "PLAN-FILE: plan-v2.md",
                f"PLAN-SHA256: {sha2}",
                "",
                "- Future tag. EV:MEASURED evidence/zrev-v3-future-O0.txt:6",
            ]) + "\n"
            _, probs, _ = evc.check_review(ctx, v2_future, "plan-review-v2.md")
            self.assertTrue(any("1 <= k <= 2" in p for p in probs), probs)

            # 4) Reviewer zrev-v1- probe with same driver sha256 as planner fails
            dup_drv = "\n".join([
                "VERDICT: PASS",
                "PLAN-FILE: plan-v1.md",
                f"PLAN-SHA256: {sha1}",
                "",
                "- Copied driver. EV:MEASURED evidence/zrev-v1-dup-O0.txt:6",
            ]) + "\n"
            _, probs, _ = evc.check_review(ctx, dup_drv, "plan-review-v1.md")
            self.assertTrue(any("matches a planner probe driver" in p for p in probs), probs)

            # 5) Pre-v2 plan (no plan-v2-schema header) keeps legacy rule (any EV:MEASURED passes)
            leg_dir = base / "pre_v2"
            write(leg_dir / "plan-v1.md", "# Legacy plan\n")
            write_zrev_probe(leg_dir / "evidence", "planner_post", planner_drv)
            leg_ctx = evc.Ctx(repo, leg_dir, base_commit="abc1234")
            leg_pass = "\n".join([
                "VERDICT: PASS",
                "PLAN-FILE: plan-v1.md",
                "PLAN-SHA256: " + "0" * 64,
                "",
                "- Legacy check. EV:MEASURED evidence/planner_post-O0.txt:6",
            ]) + "\n"
            _, probs, _ = evc.check_review(leg_ctx, leg_pass, "plan-review-v1.md")
            self.assertEqual(probs, [])

    def test_validate_fixes_applied_and_disputes(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            base = Path(td)
            repo, plan_dir, prep = build_synthetic_fixture(base)

            # Prepare Round 1 plan + REVISE review + review-fixes-v1.json (EditTrim.cpp:99-style)
            v1_text = valid_v2_plan_text(version=1)
            write(plan_dir / "plan-v1.md", v1_text)
            sha1 = sha256_bytes(v1_text.encode("utf-8"))
            rev1_text = "\n".join([
                "VERDICT: REVISE",
                "PLAN-FILE: plan-v1.md",
                f"PLAN-SHA256: {sha1}",
                "",
                "- F1: invalid rationale at nscad/src/other.cpp:2. EV:SOURCE nscad/src/other.cpp:2",
            ]) + "\n"
            write(plan_dir / "plan-review-v1.md", rev1_text)
            write(
                plan_dir / "review-fixes-v1.json",
                json.dumps({
                    "schema": "plan-review-fixes-v1",
                    "review_file": "plan-review-v1.md",
                    "plan_file": "plan-v1.md",
                    "fixes": [
                        {
                            "id": "F1",
                            "kind": "verdict",
                            "target": {"file": "nscad/src/other.cpp", "line": 2},
                            "required_action": "Replace invalid rationale with envelope proof or include fix.",
                            "accepted_verdicts": ["NOT_SAME_PATTERN", "INCLUDED"],
                            "required_citations": ["nscad/src/demo.cpp:8"],
                            "forbidden_strings": ["divisor is length_sq"],
                            "residue_patterns": ["divisor is length_sq"],
                        },
                        {
                            "id": "F2",
                            "kind": "q5_edit",
                            "target": {"file": "nscad/src/demo.cpp"},
                            "required_action": "Ensure demo.cpp Q5 edit cites line 8.",
                            "required_citations": ["nscad/src/demo.cpp:8"],
                        },
                        {
                            "id": "F3",
                            "kind": "q4_test",
                            "target": {"section": "Q4"},
                            "required_action": "Pin DemoNew in Q4 and Q5.",
                            "required_test_names": ["DemoNew"],
                        },
                    ],
                }, indent=2) + "\n",
            )

            # Frozen prep for Round 2
            frozen = dict(prep)
            frozen["schema"] = "plan-prep-frozen-v1"
            write(plan_dir / "plan-prep-frozen.json", json.dumps(frozen, indent=2) + "\n")

            v2_text = valid_v2_plan_text(version=2, include_residue=True).replace(
                "STALE_TOKEN_XYZ", "divisor is length_sq"
            )
            write(plan_dir / "plan-v2.md", v2_text)
            ctx = evc.Ctx(repo, plan_dir, base_commit="abc1234")

            # 1) Fails when forbidden string still present and citation missing
            write_verdicts_json(
                plan_dir,
                plan_file="plan-v2.md",
                prep_file="plan-prep-frozen.json",
                entries=[
                    {"file": "nscad/src/other.cpp", "line": 2, "verdict": "NOT_SAME_PATTERN", "reason": "divisor is length_sq"},
                    {"file": "nscad/src/other.cpp", "line": 3, "verdict": "DEFERRED", "reason": "future unit", "ref": "PROPOSED:ACT-DEMO-005"},
                ],
            )
            _, probs = plan_schema.validate_fixes_applied(ctx, v2_text, "plan-v2.md")
            self.assertTrue(any("forbidden string still present" in p for p in probs), probs)
            self.assertTrue(any("stale residue match" in p for p in probs), probs)

            # 2) Fails when residue pattern missing from ## Residue grep
            write_verdicts_json(
                plan_dir,
                plan_file="plan-v2.md",
                prep_file="plan-prep-frozen.json",
                entries=[
                    {"file": "nscad/src/other.cpp", "line": 2, "verdict": "NOT_SAME_PATTERN", "reason": "Envelope gated at nscad/src/demo.cpp:8."},
                    {"file": "nscad/src/other.cpp", "line": 3, "verdict": "DEFERRED", "reason": "future unit", "ref": "PROPOSED:ACT-DEMO-005"},
                ],
            )
            v2_no_res_pat = v2_text.replace("divisor is length_sq", "OTHER_TOKEN")
            _, probs = plan_schema.validate_fixes_applied(ctx, v2_no_res_pat, "plan-v2.md")
            self.assertTrue(any("missing from ## Residue grep" in p for p in probs), probs)

            # 3) Fails when NOT_SAME_PATTERN chosen without required citation (when not in plan either)
            v2_no_cit = v2_text.replace("nscad/src/demo.cpp:8", "nscad/src/demo.cpp:1")
            write_verdicts_json(
                plan_dir,
                plan_file="plan-v2.md",
                prep_file="plan-prep-frozen.json",
                entries=[
                    {"file": "nscad/src/other.cpp", "line": 2, "verdict": "NOT_SAME_PATTERN", "reason": "Updated rationale without exact ref."},
                    {"file": "nscad/src/other.cpp", "line": 3, "verdict": "DEFERRED", "reason": "future unit", "ref": "PROPOSED:ACT-DEMO-005"},
                ],
            )
            _, probs = plan_schema.validate_fixes_applied(ctx, v2_no_cit, "plan-v2.md")
            self.assertTrue(any("missing required citation 'nscad/src/demo.cpp:8'" in p for p in probs), probs)

            # 4) Fails when q4_test DemoNew is removed from Q4
            v2_no_q4 = v2_text.replace("`TEST_CASE(DemoNew)`", "other note")
            write_verdicts_json(
                plan_dir,
                plan_file="plan-v2.md",
                prep_file="plan-prep-frozen.json",
                entries=[
                    {"file": "nscad/src/other.cpp", "line": 2, "verdict": "NOT_SAME_PATTERN", "reason": "Envelope gated at nscad/src/demo.cpp:8."},
                    {"file": "nscad/src/other.cpp", "line": 3, "verdict": "DEFERRED", "reason": "future unit", "ref": "PROPOSED:ACT-DEMO-005"},
                ],
            )
            _, probs = plan_schema.validate_fixes_applied(ctx, v2_no_q4, "plan-v2.md")
            self.assertTrue(any("required test 'DemoNew' missing from Q4" in p for p in probs), probs)

            # 5) PASSES when NOT_SAME_PATTERN + citation + clean residue
            count, probs = plan_schema.validate_fixes_applied(ctx, v2_text, "plan-v2.md")
            self.assertEqual(count, 3)
            self.assertEqual(probs, [])

            # 6) PASSES when alternate accepted verdict INCLUDED is chosen with a Q5 edit on other.cpp
            v2_inc = v2_text.replace(
                f"- {BT}nscad/CMakeLists.txt{BT}\n",
                f"- {BT}nscad/CMakeLists.txt{BT}\n- {BT}nscad/src/other.cpp{BT}\n",
                1,
            ).replace(
                "\n\n## Proposed Backlog Additions",
                "\n\n#### OP: REPLACE\n"
                f"- **FILE:** {BT}nscad/src/other.cpp{BT}\n"
                f"- **LINES:** {BT}2-2{BT}\n"
                "- **REPLACEMENT:**\n"
                f"{FENCE}cpp\n"
                "double a = len ? x / len : 0.0;\n"
                f"{FENCE}\n\n## Proposed Backlog Additions",
                1,
            )
            write_verdicts_json(
                plan_dir,
                plan_file="plan-v2.md",
                prep_file="plan-prep-frozen.json",
                entries=[
                    {"file": "nscad/src/other.cpp", "line": 2, "verdict": "INCLUDED", "reason": "Fixed directly in Q5."},
                    {"file": "nscad/src/other.cpp", "line": 3, "verdict": "DEFERRED", "reason": "future unit", "ref": "PROPOSED:ACT-DEMO-005"},
                ],
            )
            _, probs = plan_schema.validate_fixes_applied(ctx, v2_inc, "plan-v2.md")
            self.assertEqual(probs, [])

            # 7) Disputes: EV:SOURCE-only rejected; valid EV:MEASURED waives F1
            def write_v2_dispute(ev_tag: str) -> None:
                write(
                    plan_dir / "verdicts-v2.json",
                    json.dumps({
                        "schema": "plan-verdicts-v1",
                        "plan_file": "plan-v2.md",
                        "prep_file": "plan-prep-frozen.json",
                        "entries": [
                            {"file": "nscad/src/other.cpp", "line": 2, "verdict": "NOT_SAME_PATTERN", "reason": "divisor is length_sq"},
                            {"file": "nscad/src/other.cpp", "line": 3, "verdict": "DEFERRED", "reason": "future unit", "ref": "PROPOSED:ACT-DEMO-005"},
                        ],
                        "disputes": [
                            {"id": "F1", "evidence": ev_tag, "reason": "Measured counterexample."},
                        ],
                    }, indent=2) + "\n",
                )

            write_v2_dispute("EV:SOURCE nscad/src/other.cpp:2")
            _, probs = plan_schema.validate_fixes_applied(ctx, v2_text, "plan-v2.md")
            self.assertTrue(any("dispute requires at least one EV:MEASURED tag" in p for p in probs), probs)
            self.assertTrue(any("forbidden string still present" in p for p in probs), probs)

            write_v2_dispute("EV:MEASURED evidence/red_demo.result.txt:8")
            _, probs = plan_schema.validate_fixes_applied(ctx, v2_text, "plan-v2.md")
            self.assertEqual(probs, [])

            # 8) End-to-end gate_post_p3 on 2-version folder (plan-v1 REVISE + review-fixes-v1 -> plan-v2 PASS)
            write_verdicts_json(
                plan_dir,
                plan_file="plan-v2.md",
                prep_file="plan-prep-frozen.json",
                entries=[
                    {"file": "nscad/src/other.cpp", "line": 2, "verdict": "NOT_SAME_PATTERN", "reason": "Envelope gated at nscad/src/demo.cpp:8."},
                    {"file": "nscad/src/other.cpp", "line": 3, "verdict": "DEFERRED", "reason": "future unit", "ref": "PROPOSED:ACT-DEMO-005"},
                ],
            )
            write_pass_review(plan_dir, "plan-v2.md", v2_text)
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
            self.assertTrue(any("prior review-fixes applied" in n for n in names))
            self.assertTrue(any("review-fixes-vN.json schema" in n for n in names))

    def test_q5_one_line_test_replace_requires_rewrite_test_and_matches_overlay(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            base = Path(td)
            repo, plan_dir, _ = build_synthetic_fixture(base)
            write(
                repo / "nscad" / "tests" / "test_frozen.cpp",
                "\n".join([
                    "TEST_CASE(FrozenPinTest) {",
                    "    uint64_t bits = 0x1111111111111111ULL;",
                    "    ASSERT_EQ(bits, 0x1111111111111111ULL);",
                    "}",
                ]) + "\n",
            )
            ov_frozen = "\n".join([
                "TEST_CASE(FrozenPinTest) {",
                "    uint64_t bits = 0x1111111111111111ULL;",
                "    ASSERT_EQ(bits, 0x3fce3779b97f4a78ULL);",
                "}",
            ]) + "\n"
            ev = plan_dir / "evidence"
            write(ev / "src" / "red_frozen" / "nscad" / "tests" / "test_frozen.cpp", ov_frozen)
            write(
                ev / "red_frozen.result.txt",
                "\n".join([
                    "tool: scripts/run_red_test.py",
                    "base_commit: abc1234",
                    "overlay: nscad/tests/test_frozen.cpp",
                    "",
                    "| Test | base -O0 | base -O2 |",
                    "|---|---|---|",
                    "| FrozenPinTest | RED | RED |",
                    "",
                    "verdict: RED",
                ]) + "\n",
            )
            for lv in ("O0", "O2"):
                write(
                    ev / f"red_frozen.base-{lv}.txt",
                    "\n".join([
                        "tool: scripts/run_red_test.py",
                        "commit: abc1234",
                        f"input: overlay nscad/tests/test_frozen.cpp sha256={sha256_bytes(ov_frozen.encode('utf-8'))}",
                        "run: red-frozen",
                        "status: EXIT 1",
                    ]) + "\n",
                )
            write(ev / "red_frozen.commands.txt", "run_red_test.py\n")

            one_line_op = "\n".join([
                "",
                "#### OP: REPLACE",
                f"- **FILE:** {BT}nscad/tests/test_frozen.cpp{BT}",
                f"- **LINES:** {BT}3-3{BT}",
                "- **REPLACEMENT:**",
                f"{FENCE}cpp",
                "    ASSERT_EQ(bits, 0x3fce3779b97f4a78ULL);",
                FENCE,
            ])
            base_plan = valid_v2_plan_text(version=1).replace(
                f"- {BT}nscad/CMakeLists.txt{BT}\n",
                f"- {BT}nscad/CMakeLists.txt{BT}\n- {BT}nscad/tests/test_frozen.cpp{BT}\n",
                1,
            ).replace(
                "\n\n## Proposed Backlog Additions",
                one_line_op + "\n\n## Proposed Backlog Additions",
                1,
            )
            ctx = evc.Ctx(repo, plan_dir, base_commit="abc1234")

            # 1) Missing REWRITE-TEST: FrozenPinTest -> rejected
            _, probs, _ = evc.check_plan(ctx, base_plan, "plan-v1.md")
            self.assertTrue(
                any("edits existing TEST_CASE(FrozenPinTest)" in p and "REWRITE-TEST: FrozenPinTest" in p for p in probs),
                probs,
            )

            # 2) With REWRITE-TEST: FrozenPinTest -> 1-line REPLACE reconstructs full TEST_CASE and matches overlay
            with_rw = base_plan.replace(
                "- `TEST_CASE(DemoNew)` fails on base. EV:MEASURED evidence/red_demo.result.txt:9\n",
                "- `TEST_CASE(DemoNew)` fails on base. EV:MEASURED evidence/red_demo.result.txt:9\n"
                "- REWRITE-TEST: `FrozenPinTest` fails on base. EV:MEASURED evidence/red_frozen.result.txt:7\n",
                1,
            )
            _, probs, _ = evc.check_plan(ctx, with_rw, "plan-v1.md")
            self.assertEqual(probs, [])

            # 3) Mismatched 1-line pin vs overlay -> rejected
            wrong_pin = with_rw.replace("0x3fce3779b97f4a78ULL", "0x4000000000000000ULL", 1)
            _, probs, _ = evc.check_plan(ctx, wrong_pin, "plan-v1.md")
            self.assertTrue(any("Q5 code differs from the red-run overlay" in p for p in probs), probs)

    def test_pass_gate_test_names_and_bit_exact_pins(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            base = Path(td)
            repo, plan_dir, _ = build_synthetic_fixture(base)
            ev = plan_dir / "evidence"
            # Plan with hex pin 0x3fce3779b97f4a78, literal ASSERT_NEAR, and local constexpr ASSERT_NEAR
            plan_txt = valid_v2_plan_text(version=1).replace(
                "    ASSERT_TRUE(target_fn(2.0) > 2.5);",
                "    ASSERT_EQ(bits, 0x3fce3779b97f4a78ULL);\n"
                "    constexpr double exp_const = 2.4492935982947064e-16;\n"
                "    ASSERT_NEAR(target_fn(0.0), exp_const, 0.0);\n"
                "    ASSERT_NEAR(target_fn(1e7), 2.707543636322236, 0.0);\n"
                "    ASSERT_NEAR(target_fn(2.0), 1.5, 1e-6);",
            )
            write(plan_dir / "plan-v1.md", plan_txt)
            sha1 = sha256_bytes(plan_txt.encode("utf-8"))
            ctx = evc.Ctx(repo, plan_dir, base_commit="abc1234")

            def write_probe(stem: str, body_lines: list[str], drv: str) -> None:
                drv_sha = sha256_bytes(drv.encode("utf-8"))
                write(ev / "src" / f"{stem}.cpp", drv)
                for lv in ("O0", "O2"):
                    write(
                        ev / f"{stem}-{lv}.txt",
                        "\n".join([
                            "tool: scripts/run_probe.py",
                            "commit: abc1234",
                            f"input: driver src/{stem}.cpp sha256={drv_sha}",
                            f"run: {stem}",
                            "status: EXIT 0",
                            *body_lines,
                        ]) + "\n",
                    )
                write(ev / f"{stem}.compare.txt", "result: IDENTICAL\n")
                write(ev / f"{stem}.commands.txt", "run_probe.py\n")

            # 1) Test name DemoNew only in an untagged bullet + missing hex pin + missing local constexpr pin + 1 ULP off float
            write_probe(
                "zrev-v1-bad",
                [
                    "angle_bits=0x400e47df3d0dd4d1",
                    "na_1e7=2.7075436363222365",
                    "approx=1.5000005",
                ],
                "int main() { return 1; }\n",
            )
            rev_bad = "\n".join([
                "VERDICT: PASS",
                "PLAN-FILE: plan-v1.md",
                f"PLAN-SHA256: {sha1}",
                "",
                "- DemoNew mentioned here without evidence tag.",
                "- Checked DemoOld only. EV:MEASURED evidence/zrev-v1-bad-O0.txt:6-8",
            ]) + "\n"
            _, probs, _ = evc.check_review(ctx, rev_bad, "plan-review-v1.md")
            joined = "\n".join(probs)
            self.assertIn("does not bind Q4/rewritten test DemoNew", joined)
            self.assertIn("verifying hex pin 0x3fce3779b97f4a78", joined)
            self.assertIn("bit-exact (0 ULP)", joined)
            self.assertIn("exp_const", joined)
            self.assertIn("2.707543636322236", joined)
            self.assertNotIn("1e-6", joined)  # tolerance arg must never be treated as a pin

            # 2) All test names bound to zrev block + exact hex pin + bit-exact 0-ULP floats (literal + local const) + within tol
            write_probe(
                "zrev-v1-good",
                [
                    "bulge_bits=0x3fce3779b97f4a78",
                    "na_neg2pi=2.4492935982947064e-16",
                    "na_1e7=2.707543636322236",
                    "approx=1.5000005",
                ],
                "int main() { return 2; }\n",
            )
            rev_good = "\n".join([
                "VERDICT: PASS",
                "PLAN-FILE: plan-v1.md",
                f"PLAN-SHA256: {sha1}",
                "",
                "- Checked DemoOld and DemoNew pins. EV:MEASURED evidence/zrev-v1-good-O0.txt:6-9",
            ]) + "\n"
            _, probs, _ = evc.check_review(ctx, rev_good, "plan-review-v1.md")
            self.assertEqual(probs, [])

    def test_pass_gate_oracle_and_non_oracle_output_body_checks(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            base = Path(td)
            repo, plan_dir, prep = build_synthetic_fixture(base)
            ev = plan_dir / "evidence"
            # Base function body using policy::is_zero so 1e-6 straddle gate activates
            write(
                repo / "nscad" / "src" / "demo.cpp",
                "\n".join([
                    "#include <cmath>",
                    "double normalize_angle(double x) { return x; }",
                    "bool extend_segment(double len) {",
                    "    if (policy::is_zero(len)) return false;",
                    "    return true;",
                    "}",
                    "void tail_fn() {}",
                    "double target_fn(double x) {",
                    "    return x + 1.0;",
                    "}",
                ]) + "\n",
            )
            prep["changed_functions"] = [
                {
                    "qualified_name": "Geometry::normalize_angle",
                    "name": "normalize_angle",
                    "file": "nscad/src/demo.cpp",
                    "line": 2,
                    "signature": "double (double)",
                },
                {
                    "qualified_name": "Geometry::extend_segment",
                    "name": "extend_segment",
                    "file": "nscad/src/demo.cpp",
                    "line": 3,
                    "signature": "bool (double)",
                },
            ]
            write(plan_dir / "plan-prep.json", json.dumps(prep, indent=2) + "\n")
            plan_txt = valid_v2_plan_text(version=1)
            write(plan_dir / "plan-v1.md", plan_txt)
            sha1 = sha256_bytes(plan_txt.encode("utf-8"))
            ctx = evc.Ctx(repo, plan_dir, base_commit="abc1234")

            def write_probe(stem: str, body_lines: list[str], drv: str) -> None:
                drv_sha = sha256_bytes(drv.encode("utf-8"))
                write(ev / "src" / f"{stem}.cpp", drv)
                for lv in ("O0", "O2"):
                    write(
                        ev / f"{stem}-{lv}.txt",
                        "\n".join([
                            "tool: scripts/run_probe.py",
                            "commit: abc1234",
                            f"input: driver src/{stem}.cpp sha256={drv_sha}",
                            f"run: {stem}",
                            "status: EXIT 0",
                            *body_lines,
                        ]) + "\n",
                    )
                write(ev / f"{stem}.compare.txt", "result: IDENTICAL\n")
                write(ev / f"{stem}.commands.txt", "run_probe.py\n")

            def write_oracle(stem: str, cases: list[dict], ref_lines: list[str]) -> None:
                spec_txt = json.dumps({"cases": cases}, indent=2) + "\n"
                write(ev / "src" / f"{stem}.ref.json", spec_txt)
                write(
                    ev / f"{stem}.ref.txt",
                    "\n".join([
                        "tool: scripts/ref_oracle.py",
                        f"input: spec src/{stem}.ref.json sha256={sha256_bytes(spec_txt.encode('utf-8'))}",
                        *ref_lines,
                    ]) + "\n",
                )

            # 1) Live-bug traps: identifier huge_1e9/huge_neg1e9, first_nan=0, na_minustwopi 2.449e-16,
            #    driver-only DBL_MAX/1e8, oracle missing -1e8 -> all must be REJECTED
            write_probe(
                "zrev-v1-traps",
                [
                    "huge_1e9 val=0.57739542350138517 finite=1",
                    "huge_neg1e9 val=5.7057898836782011 finite=1",
                    "ext_ok first_nan=0 is_inf=0",
                    "na_minustwopi val=2.4492935982947064e-16",
                ],
                "// driver mentions DBL_MAX 1e8 -1e8 NaN Inf\nint main() { return 0; }\n",
            )
            write_oracle(
                "zrev-v1-or1",
                [{"id": "pos1e7", "op": "normalize_angle", "x": "1e7"}],
                [
                    "case 1 id=pos1e7 op=normalize_angle input: x=10000000.0",
                    "case 1 mod_2pi [angle]: ref 2.707543636322236 | measured 2.707543636322236 | ulp 0 -> WITHIN",
                ],
            )
            rev_traps = "\n".join([
                "VERDICT: PASS",
                "PLAN-FILE: plan-v1.md",
                f"PLAN-SHA256: {sha1}",
                "",
                "- Checked DemoOld and DemoNew. EV:MEASURED evidence/zrev-v1-traps-O0.txt:6-9 EV:REFERENCE evidence/zrev-v1-or1.ref.txt:4",
            ]) + "\n"
            _, probs, _ = evc.check_review(ctx, rev_traps, "plan-review-v1.md")
            joined = "\n".join(probs)
            self.assertIn("large negative input (x <= -1e8)", joined)
            self.assertIn("missing DBL_MAX / overflow", joined)
            self.assertIn("missing NaN check", joined)
            self.assertIn("missing Inf check", joined)
            self.assertIn("missing CAD envelope +-1e8", joined)
            self.assertIn("missing 1e-6 threshold straddle", joined)

            # 2) Failing oracle OUTSIDE on -1e8 even when uncited -> REJECTED
            write_oracle(
                "zrev-v1-or2",
                [
                    {"id": "pos1e7", "op": "normalize_angle", "x": "1e7"},
                    {"id": "neg1e8", "op": "normalize_angle", "x": "-1e8"},
                ],
                [
                    "case 1 id=pos1e7 op=normalize_angle input: x=10000000.0",
                    "case 1 mod_2pi [angle]: ref 2.707543636322236 | measured 2.707543636322236 | ulp 0 -> WITHIN",
                    "case 2 id=neg1e8 op=normalize_angle input: x=-100000000.0",
                    "case 2 mod_2pi [angle]: ref 0.6317 | measured 0.6318 | ulp 1 -> OUTSIDE",
                ],
            )
            write_probe(
                "zrev-v1-full",
                [
                    "clip_nan_minx hit=0",
                    "clip_pinf_minx hit=0",
                    "ext_dblmax val=1.7976931348623157e+308",
                    "cad_pos x=1e8 cad_neg x=-1e8",
                    "ext_short len=1e-12 ret=(0,0)",
                    "ext_above len=2e-6 ret=(-1,0)",
                ],
                "int main() { return 3; }\n",
            )
            rev_outside = "\n".join([
                "VERDICT: PASS",
                "PLAN-FILE: plan-v1.md",
                f"PLAN-SHA256: {sha1}",
                "",
                "- Checked DemoOld and DemoNew. EV:MEASURED evidence/zrev-v1-full-O0.txt:6-11 EV:REFERENCE evidence/zrev-v1-or2.ref.txt:4",
            ]) + "\n"
            _, probs, _ = evc.check_review(ctx, rev_outside, "plan-review-v1.md")
            self.assertTrue(any("failing post-fix verdict" in p for p in probs), probs)

            # 3) ulp 1 with WITHIN (tol ulp<=1) on -1e8, 10.0, and -TWO_PI MUST be rejected!
            write_oracle(
                "zrev-v1-or-ulp1",
                [
                    {"id": "pos1e7", "op": "normalize_angle", "x": "1e7"},
                    {"id": "neg1e8", "op": "normalize_angle", "x": "-1e8"},
                    {"id": "ten", "op": "normalize_angle", "x": 10.0},
                    {"id": "neg_twopi", "op": "normalize_angle", "x": "-0x1.921fb54442d18p+2"},
                    {"id": "bad_twopi", "op": "normalize_angle", "x": "0x1.921fb54442d18p+2"},
                ],
                [
                    "case 1 id=pos1e7 op=normalize_angle input: x=10000000.0",
                    "case 1 mod_2pi [angle]: ref 2.707543636322236 | measured 2.707543636322236 | abs 1.0e-17 | rel 3.7e-18 | ulp 0 | tol angle<=1.00000e-15, ulp<=1 -> WITHIN",
                    "case 2 id=neg1e8 op=normalize_angle input: x=-100000000.0",
                    "case 2 mod_2pi [angle]: ref 4.340490172675572 | measured 4.3404901726755725 | abs 4.49781e-16 | rel 1.03624e-16 | ulp 1 | tol angle<=1.00000e-15, ulp<=1 -> WITHIN",
                    "case 3 id=ten op=normalize_angle input: x=10.0",
                    "case 3 mod_2pi [angle]: ref 3.7168146928204138 | measured 3.716814692820414 | abs 4.44e-16 | rel 1.19e-16 | ulp 1 | tol angle<=1.00000e-15, ulp<=1 -> WITHIN",
                    "case 4 id=neg_twopi op=normalize_angle input: x=-6.283185307179586",
                    "case 4 mod_2pi [angle]: ref 2.4492935982947064e-16 | measured 2.4492935982947069e-16 | abs 5.0e-32 | rel 2.0e-16 | ulp 1 | tol angle<=1.00000e-15, ulp<=1 -> WITHIN",
                    "case 5 id=bad_twopi op=normalize_angle input: x=6.283185307179586",
                    "case 5 mod_2pi [angle]: ref 6.283185307179586 | measured 1.23 | abs 5.05 | rel 0.8 | ulp 999 -> OUTSIDE",
                ],
            )
            rev_ulp1 = "\n".join([
                "VERDICT: PASS",
                "PLAN-FILE: plan-v1.md",
                f"PLAN-SHA256: {sha1}",
                "",
                "- Checked DemoOld and DemoNew. EV:MEASURED evidence/zrev-v1-full-O0.txt:6-11 EV:REFERENCE evidence/zrev-v1-or-ulp1.ref.txt:4-12",
            ]) + "\n"
            _, probs, _ = evc.check_review(ctx, rev_ulp1, "plan-review-v1.md")
            ulp_joined = "\n".join(probs)
            self.assertIn("requires ulp 0 for |x| >= TWO_PI; x=-100000000.0", ulp_joined)
            self.assertIn("requires ulp 0 for |x| >= TWO_PI; x=10.0", ulp_joined)
            self.assertIn("requires ulp 0 for |x| >= TWO_PI; x=-6.283185307179586", ulp_joined)
            self.assertIn("cites failing oracle line zrev-v1-or-ulp1.ref.txt:12", ulp_joined)

            # 4) Clean PASS: |x| >= TWO_PI all ulp 0 (including -TWO_PI, 10.0, 1e7, -1e8);
            #    -PI (|x| < TWO_PI) allowed with ulp 1; TWO_PI -> 0 and 2*TWO_PI -> 0 OUTSIDE exempt -> PASSES
            write_oracle(
                "zrev-v1-or3",
                [
                    {"id": "pos1e7", "op": "normalize_angle", "x": "1e7"},
                    {"id": "neg1e8", "op": "normalize_angle", "x": "-1e8"},
                    {"id": "ten", "op": "normalize_angle", "x": 10.0},
                    {"id": "neg_twopi", "op": "normalize_angle", "x": "-0x1.921fb54442d18p+2"},
                    {"id": "neg_pi", "op": "normalize_angle", "x": "-0x1.921fb54442d18p+1"},
                    {"id": "twopi_wrap", "op": "normalize_angle", "x": "0x1.921fb54442d18p+2"},
                    {"id": "fourpi_wrap", "op": "normalize_angle", "x": "0x1.921fb54442d18p+3"},
                ],
                [
                    "case 1 id=pos1e7 op=normalize_angle input: x=10000000.0",
                    "case 1 mod_2pi [angle]: ref 2.707543636322236 | measured 2.707543636322236 | ulp 0 | tol ulp<=0 -> WITHIN",
                    "case 2 id=neg1e8 op=normalize_angle input: x=-100000000.0",
                    "case 2 mod_2pi [angle]: ref 4.340490172675572 | measured 4.340490172675572 | ulp 0 | tol ulp<=0 -> WITHIN",
                    "case 3 id=ten op=normalize_angle input: x=10.0",
                    "case 3 mod_2pi [angle]: ref 3.7168146928204138 | measured 3.7168146928204138 | ulp 0 | tol ulp<=0 -> WITHIN",
                    "case 4 id=neg_twopi op=normalize_angle input: x=-6.283185307179586",
                    "case 4 mod_2pi [angle]: ref 2.4492935982947064e-16 | measured 2.4492935982947064e-16 | ulp 0 | tol ulp<=0 -> WITHIN",
                    "case 5 id=neg_pi op=normalize_angle input: x=-3.141592653589793",
                    "case 5 mod_2pi [angle]: ref 3.1415926535897936 | measured 3.1415926535897931 | ulp 1 | tol ulp<=1 -> WITHIN",
                    "case 6 id=twopi_wrap op=normalize_angle input: x=6.283185307179586",
                    "case 6 mod_2pi [angle]: ref 6.283185307179586 | measured 0 | abs 6.28319 | rel 1.0 | ulp 4618760256179416344 | tol angle<=1e-12 -> OUTSIDE",
                    "case 7 id=fourpi_wrap op=normalize_angle input: x=12.566370614359172",
                    "case 7 mod_2pi [angle]: ref 12.566370614359172 | measured 0 | abs 12.5664 | rel 1.0 | ulp 4623263855806786840 | tol angle<=1e-12 -> OUTSIDE",
                ],
            )
            rev_clean = "\n".join([
                "VERDICT: PASS",
                "PLAN-FILE: plan-v1.md",
                f"PLAN-SHA256: {sha1}",
                "",
                "- Checked DemoOld and DemoNew. EV:MEASURED evidence/zrev-v1-full-O0.txt:6-11 EV:REFERENCE evidence/zrev-v1-or3.ref.txt:4-16",
            ]) + "\n"
            _, probs, _ = evc.check_review(ctx, rev_clean, "plan-review-v1.md")
            self.assertEqual(probs, [])

    def test_validate_scope_kinds_checks_included_yes_only(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / "actions").mkdir()
            (root / "actions" / "backlog.md").write_text(
                "# Backlog\n\n## Items\n\n### `mod-geometry` (`8fc33c5`)\n\n"
                "| ID | Kind | Target | Summary | Source | Status |\n"
                "|---|---|---|---|---|---|\n"
                "| `ACT-GEOMETRY-048` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:256` | s | x | `APPROVED` |\n"
                "| `ACT-GEOMETRY-050` | `DESIGN_DECISION` | `nscad/src/geometry/Geometry.cpp:239` | s | x | `APPROVED` |\n"
                "| `ACT-GEOMETRY-053` | `TEST_GAP` | `nscad/tests/a.cpp:1` | s | x | `APPROVED` |\n",
                encoding="utf-8",
            )
            plan_dir = root / "plan"
            plan_dir.mkdir()
            ctx = evc.Ctx(root, plan_dir)

            # Included? = Yes mismatch fails; Included? = No mismatch and PROPOSED:ACT-* are allowed
            bad_plan = "\n".join([
                "## 1. Scope",
                "",
                "| ACT ID | Kind | Target | Included? | Edit |",
                "|---|---|---|---|---|",
                "| `ACT-GEOMETRY-048` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:256` | Yes | fix |",
                "| `ACT-GEOMETRY-050` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:239` | Yes | wrong kind |",
                "| `ACT-GEOMETRY-053` | `DEFECT` | batch 2 | No | `APPROVED (batch 2)` |",
                "| `PROPOSED:ACT-GEOMETRY-099` | `DEFECT` | `nscad/src/a.cpp:1` | No | future |",
            ]) + "\n"
            probs = plan_schema.validate_scope_kinds(ctx, bad_plan, "plan-v1.md")
            self.assertEqual(len(probs), 1, probs)
            self.assertIn("ACT-GEOMETRY-050", probs[0])
            self.assertIn("DESIGN_DECISION", probs[0])

            good_plan = bad_plan.replace(
                "| `ACT-GEOMETRY-050` | `DEFECT` |",
                "| `ACT-GEOMETRY-050` | `DESIGN_DECISION` |",
            )
            self.assertEqual(plan_schema.validate_scope_kinds(ctx, good_plan, "plan-v1.md"), [])

    def test_validate_future_units_and_backlog_fixer(self):
        import fix_backlog_future_units as fbfu

        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / "audits").mkdir()
            (root / "audits" / "units.json").write_text(
                json.dumps({
                    "vertical_units": [{"id": "polygon-core-slice"}],
                    "horizontal_units": [],
                }),
                encoding="utf-8",
            )
            (root / "actions").mkdir()
            (root / "actions" / "backlog.md").write_text(
                "# Backlog\n\n## Items\n\n### `mod-geometry` (`plan-1` proposed)\n\n"
                "| ID | Kind | Target | Summary | Source | Status |\n"
                "|---|---|---|---|---|---|\n"
                "| `ACT-GEOMETRY-041` | `DEFECT` | `nscad/src/polygon/PolygonValidate.cpp:36-37` | "
                "Future unit `polygon-validate`. Stale comment. | [p.md](p.md#L1) | `OPEN` |\n",
                encoding="utf-8",
            )
            plan_dir = root / "plan"
            plan_dir.mkdir()
            ctx = evc.Ctx(root, plan_dir)

            bad_text = (
                "- Future unit `polygon-validate`.\n"
                "- Defer to future unit `nonexistent-unit`.\n"
                "- Valid future unit `polygon-core-slice`.\n"
            )
            probs = plan_schema.validate_future_units(ctx, bad_text, "plan-v1.md")
            self.assertEqual(len(probs), 2, probs)
            self.assertIn("polygon-validate", probs[0])
            self.assertIn("nonexistent-unit", probs[1])

            # Deterministic script rewrites only ACT-GEOMETRY-041
            with self.assertRaises(fbfu.Refused):
                fbfu.rewrite_future_unit(root, "ACT-GEOMETRY-041", "polygon-validate", "not-in-catalog")
            changed, _ = fbfu.rewrite_future_unit(root, "ACT-GEOMETRY-041", "polygon-validate", "polygon-core-slice")
            self.assertTrue(changed)
            self.assertIn("Future unit `polygon-core-slice`.", (root / "actions" / "backlog.md").read_text(encoding="utf-8"))
            # Idempotent rerun
            changed2, _ = fbfu.rewrite_future_unit(root, "ACT-GEOMETRY-041", "polygon-validate", "polygon-core-slice")
            self.assertFalse(changed2)

    def test_validate_changed_function_ranges(self):
        prep_with_end = {
            "changed_functions": [
                {
                    "qualified_name": "nscad::kernel::signed_area",
                    "name": "signed_area",
                    "file": "nscad/src/geometry/Geometry.cpp",
                    "line": 276,
                    "end_line": 291,
                },
                {
                    "qualified_name": "nscad::kernel::angle",
                    "name": "angle",
                    "file": "nscad/src/geometry/Geometry.cpp",
                    "line": 293,
                    "end_line": 295,
                },
                {
                    "qualified_name": "nscad::kernel::offset_polygon_variable",
                    "name": "offset_polygon_variable",
                    "file": "nscad/src/geometry/Geometry.cpp",
                    "line": 434,
                    "end_line": 458,
                },
            ]
        }

        bad_plan = "\n".join([
            "## 1. Scope",
            "",
            "| ID | Kind | Target | Included? | Edit |",
            "|---|---|---|---|---|",
            "| `ACT-GEOMETRY-048` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:293-295` | Yes | ok |",
            "| `ACT-GEOMETRY-049` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:434-457` | Yes | off by one |",
            "| `ACT-GEOMETRY-050` | `DESIGN_DECISION` | `nscad/src/geometry/Geometry.cpp:276-291` | Yes | ok |",
            "",
            "## 2. Batch Callers and Existing Tests",
            "",
            "### Q1. Impact map",
            "",
            "- Changed: `signed_area`, `angle`, `offset_polygon_variable`. "
            "EV:SOURCE nscad/src/geometry/Geometry.cpp:276-295 "
            "EV:SOURCE nscad/src/geometry/Geometry.cpp:434-457",
            "",
            "## 4. ACT-GEOMETRY-049 - DEFECT (`nscad/src/geometry/Geometry.cpp:434-457`)",
            "",
            "### Q2. Breakage and contract risk",
            "",
            "- Interior loop EV:SOURCE nscad/src/geometry/Geometry.cpp:441-448",
            "",
            "### Q5. Edit specification",
            "",
            "#### OP: REPLACE",
            "- **FILE:** `nscad/src/geometry/Geometry.cpp`",
            "- **LINES:** `434-458`",
            "- **REPLACEMENT:**",
            "```cpp",
            "// ok",
            "```",
        ]) + "\n"

        # Catches all three 434-457 leftovers (Scope, Q1, Section heading) while allowing Q1 276-295
        probs = plan_schema.validate_changed_function_ranges(bad_plan, "plan-v1.md", prep_with_end)
        self.assertEqual(len(probs), 3, probs)
        self.assertTrue(all("434-457" in p and "434-458" in p for p in probs), probs)

        # Fixing 434-457 -> 434-458 clears all errors (276-295 multi-function Q1 span still allowed)
        good_plan = bad_plan.replace("434-457", "434-458")
        self.assertEqual(
            plan_schema.validate_changed_function_ranges(good_plan, "plan-v1.md", prep_with_end),
            [],
        )

        # Off-by-one start (435-458) and Q1 bad multi-function end (276-294) are rejected
        bad_start = good_plan.replace(
            "| `ACT-GEOMETRY-049` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:434-458` |",
            "| `ACT-GEOMETRY-049` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:435-458` |",
        ).replace("Geometry.cpp:276-295", "Geometry.cpp:276-294")
        probs_bs = plan_schema.validate_changed_function_ranges(bad_start, "plan-v1.md", prep_with_end)
        self.assertEqual(len(probs_bs), 2, probs_bs)

        # Interior sub-range mismatch against section's own Q5 OP: REPLACE is rejected
        sub_mismatch = good_plan.replace(
            "| `ACT-GEOMETRY-049` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:434-458` |",
            "| `ACT-GEOMETRY-049` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:441-447` |",
        ).replace("- **LINES:** `434-458`", "- **LINES:** `441-448`")
        probs_sub = plan_schema.validate_changed_function_ranges(sub_mismatch, "plan-v1.md", prep_with_end)
        self.assertEqual(len(probs_sub), 1, probs_sub)
        self.assertIn("441-447", probs_sub[0])
        self.assertIn("441-448", probs_sub[0])

        # Archived pre-end_line prep (no end_line field and no strict flag) is skipped so Batch 1 stays lint-clean
        prep_legacy = {
            "changed_functions": [
                {
                    "qualified_name": "nscad::kernel::offset_polygon_variable",
                    "name": "offset_polygon_variable",
                    "file": "nscad/src/geometry/Geometry.cpp",
                    "line": 434,
                }
            ]
        }
        self.assertEqual(
            plan_schema.validate_changed_function_ranges(bad_plan, "plan-v1.md", prep_legacy),
            [],
        )

        # Fail-closed: new prep with changed_functions_require_end_line=True rejects missing end_line
        prep_strict_missing_end = {
            "changed_functions_require_end_line": True,
            "changed_functions": [
                {
                    "qualified_name": "nscad::kernel::offset_polygon_variable",
                    "name": "offset_polygon_variable",
                    "file": "nscad/src/geometry/Geometry.cpp",
                    "line": 434,
                }
            ],
        }
        probs_no_end = plan_schema.validate_changed_function_ranges(good_plan, "plan-v1.md", prep_strict_missing_end)
        self.assertTrue(any("missing a valid end_line" in p for p in probs_no_end), probs_no_end)

        # Strict mode requires full file:start-end separately in Scope, ACT heading, and Q1 (:434 alone fails;
        # merged 276-295 without separate 276-291 and 293-295 fails; 1-line end_line==line passes)
        prep_strict = {
            "changed_functions_require_end_line": True,
            "changed_functions": [
                *prep_with_end["changed_functions"],
                {
                    "qualified_name": "nscad::kernel::tiny_helper",
                    "name": "tiny_helper",
                    "file": "nscad/src/geometry/Geometry.cpp",
                    "line": 20,
                    "end_line": 20,
                },
            ],
            "batch_items": [
                {"id": "ACT-GEOMETRY-048", "changed_function_spans": ["nscad/src/geometry/Geometry.cpp:293-295"]},
                {"id": "ACT-GEOMETRY-049", "changed_function_spans": ["nscad/src/geometry/Geometry.cpp:434-458"]},
                {"id": "ACT-GEOMETRY-050", "changed_function_spans": ["nscad/src/geometry/Geometry.cpp:276-291"]},
                {"id": "ACT-GEOMETRY-053", "changed_function_spans": []},
            ],
        }
        strict_good = "\n".join([
            "## 1. Scope",
            "",
            "| ID | Kind | Target | Included? | Edit |",
            "|---|---|---|---|---|",
            "| `ACT-GEOMETRY-048` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:293-295` | Yes | ok |",
            "| `ACT-GEOMETRY-049` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:434-458` | Yes | ok |",
            "| `ACT-GEOMETRY-050` | `DESIGN_DECISION` | `nscad/src/geometry/Geometry.cpp:276-291` | Yes | ok |",
            "| `ACT-GEOMETRY-053` | `TEST_GAP` | `nscad/tests/input_gate/geometry_non_finite.cpp:169-183` | Yes | ok |",
            "",
            "## 2. Batch Callers",
            "",
            "### Q1. Impact map",
            "",
            "- Changed functions: `signed_area` (`nscad/src/geometry/Geometry.cpp:276-291`), "
            "`angle` (`nscad/src/geometry/Geometry.cpp:293-295`), "
            "`offset_polygon_variable` (`nscad/src/geometry/Geometry.cpp:434-458`), "
            "`tiny_helper` (`nscad/src/geometry/Geometry.cpp:20`).",
            "",
            "## 3. ACT-GEOMETRY-048 - DEFECT (`nscad/src/geometry/Geometry.cpp:293-295`)",
            "## 4. ACT-GEOMETRY-049 - DEFECT (`nscad/src/geometry/Geometry.cpp:434-458`)",
            "## 5. ACT-GEOMETRY-050 - DESIGN_DECISION (`nscad/src/geometry/Geometry.cpp:276-291`)",
            "## 6. ACT-GEOMETRY-053 - TEST_GAP (`nscad/tests/input_gate/geometry_non_finite.cpp:169-183`)",
        ]) + "\n"
        self.assertEqual(
            plan_schema.validate_changed_function_ranges(strict_good, "plan-v1.md", prep_strict),
            [],
        )

        # Bare :434 in Scope/heading/Q1 must fail even though 434 is the start line
        bare_434 = strict_good.replace("Geometry.cpp:434-458", "Geometry.cpp:434")
        probs_bare = plan_schema.validate_changed_function_ranges(bare_434, "plan-v1.md", prep_strict)
        self.assertEqual(len(probs_bare), 3, probs_bare)
        self.assertTrue(all("434-458" in p for p in probs_bare), probs_bare)

        # Merged 276-295 in Q1 without separate 276-291 and 293-295 fails
        merged_q1 = strict_good.replace(
            "`signed_area` (`nscad/src/geometry/Geometry.cpp:276-291`), "
            "`angle` (`nscad/src/geometry/Geometry.cpp:293-295`)",
            "`signed_area`, `angle` (`nscad/src/geometry/Geometry.cpp:276-295`)",
        )
        probs_mq1 = plan_schema.validate_changed_function_ranges(merged_q1, "plan-v1.md", prep_strict)
        self.assertEqual(len(probs_mq1), 2, probs_mq1)

    def test_validate_q1_caller_bullets(self):
        prep = {
            "q1_requires_caller_bullets": True,
            "callers": {
                "functions": [
                    {
                        "qualified_name": "nscad::kernel::signed_area",
                        "name": "signed_area",
                        "direct_callers": [
                            {
                                "qualified_name": "nscad::kernel::(anon)::trace_loops",
                                "file": "nscad/src/boolean/PolygonBoolean.cpp",
                                "line": 1621,
                                "call_site_lines": [1668],
                            },
                            {
                                "qualified_name": "nscad::kernel::(anon)::as_clockwise",
                                "file": "nscad/src/boolean/PolygonBoolean.cpp",
                                "line": 1680,
                                "call_site_lines": [1682],
                            },
                            {
                                "qualified_name": "nscad::kernel::(anon)::loops_to_result",
                                "file": "nscad/src/boolean/PolygonBoolean.cpp",
                                "line": 1757,
                                "call_site_lines": [1770, 1796],
                            },
                            {
                                "qualified_name": "nscad::kernel::bulge_ring_signed_area",
                                "file": "nscad/src/geometry/Geometry.cpp",
                                "line": 577,
                                "call_site_lines": [583],
                            },
                            {
                                "qualified_name": "nscad::kernel::internal::normalize_ccw",
                                "file": "nscad/src/internal/polygon_boolean_internal.hpp",
                                "line": 23,
                                "call_site_lines": [25],
                            },
                            {
                                "qualified_name": "nscad::kernel::internal::split_repeated_vertices",
                                "file": "nscad/src/internal/polygon_boolean_internal.hpp",
                                "line": 130,
                                "call_site_lines": [133, 159],
                            },
                            {
                                "qualified_name": "nscad::kernel::internal::chain_loops",
                                "file": "nscad/src/internal/polygon_boolean_internal.hpp",
                                "line": 187,
                                "call_site_lines": [242],
                            },
                        ],
                    }
                ]
            },
        }

        # Live plan-v1.md:58-60 failure modes: same-file merge (58 & 60) + range instead of exact line (59)
        merged_plan = "\n".join([
            "## 2. Batch Callers",
            "### Q1. Impact map",
            "",
            "- Changed functions: `signed_area`, `angle`, `offset_polygon_variable`.",
            "- `nscad/src/boolean/PolygonBoolean.cpp` (`trace_loops`, `as_clockwise`, `loops_to_result`): "
            "dropped or left unreversed. EV:SOURCE nscad/src/boolean/PolygonBoolean.cpp:1668 "
            "EV:SOURCE nscad/src/boolean/PolygonBoolean.cpp:1682 "
            "EV:SOURCE nscad/src/boolean/PolygonBoolean.cpp:1770 "
            "EV:SOURCE nscad/src/boolean/PolygonBoolean.cpp:1796",
            "- `nscad/src/geometry/Geometry.cpp` (`bulge_ring_signed_area`): returns NaN. "
            "EV:SOURCE nscad/src/geometry/Geometry.cpp:577-587",
            "- `nscad/src/internal/polygon_boolean_internal.hpp` (`normalize_ccw`, `split_repeated_vertices`, `chain_loops`): "
            "false on NaN. EV:SOURCE nscad/src/internal/polygon_boolean_internal.hpp:25 "
            "EV:SOURCE nscad/src/internal/polygon_boolean_internal.hpp:133 "
            "EV:SOURCE nscad/src/internal/polygon_boolean_internal.hpp:159 "
            "EV:SOURCE nscad/src/internal/polygon_boolean_internal.hpp:242",
        ]) + "\n"
        probs_m = plan_schema.validate_q1_caller_bullets(merged_plan, "plan-v1.md", prep)
        self.assertTrue(any("merges multiple direct callers" in p and "trace_loops" in p for p in probs_m), probs_m)
        self.assertTrue(any("merges multiple direct callers" in p and "normalize_ccw" in p for p in probs_m), probs_m)
        self.assertTrue(any("missing exact EV:SOURCE call-site citation nscad/src/geometry/Geometry.cpp:583" in p for p in probs_m), probs_m)

        # Prose :583 with range EV:SOURCE ...:577-587 must still fail (exact EV:SOURCE required)
        prose_only_exact = "\n".join([
            "## 2. Batch Callers",
            "### Q1. Impact map",
            "",
            "- `nscad/src/geometry/Geometry.cpp:583` (`bulge_ring_signed_area`): returns NaN. "
            "EV:SOURCE nscad/src/geometry/Geometry.cpp:577-587",
        ]) + "\n"
        probs_poe = plan_schema.validate_q1_caller_bullets(prose_only_exact, "plan-v1.md", prep)
        self.assertTrue(
            any("missing exact EV:SOURCE call-site citation nscad/src/geometry/Geometry.cpp:583" in p for p in probs_poe),
            probs_poe,
        )

        # Clean separated bullets: changed-function summary allowed; reachability note mentioning trace_loops
        # inside loops_to_result body after ':' is allowed; exact file:line citations pass.
        clean_plan = "\n".join([
            "## 2. Batch Callers",
            "### Q1. Impact map",
            "",
            "- Changed functions: `signed_area`, `angle`, `offset_polygon_variable`.",
            "- `nscad/src/boolean/PolygonBoolean.cpp:1668` (`trace_loops`): drops NaN loop. EV:SOURCE nscad/src/boolean/PolygonBoolean.cpp:1668",
            "- `nscad/src/boolean/PolygonBoolean.cpp:1682` (`as_clockwise`): leaves NaN loop unreversed. EV:SOURCE nscad/src/boolean/PolygonBoolean.cpp:1682",
            "- `nscad/src/boolean/PolygonBoolean.cpp:1770` (`loops_to_result`): surviving NaN loop takes else/hole branch at nscad/src/boolean/PolygonBoolean.cpp:1770 and outer area check at nscad/src/boolean/PolygonBoolean.cpp:1796; live trace_loops drops it earlier. EV:SOURCE nscad/src/boolean/PolygonBoolean.cpp:1770 EV:SOURCE nscad/src/boolean/PolygonBoolean.cpp:1796",
            "- `nscad/src/geometry/Geometry.cpp:583` (`bulge_ring_signed_area`): propagates NaN. EV:SOURCE nscad/src/geometry/Geometry.cpp:583",
            "- `nscad/src/internal/polygon_boolean_internal.hpp:25` (`normalize_ccw`): leaves unreversed. EV:SOURCE nscad/src/internal/polygon_boolean_internal.hpp:25",
            "- `nscad/src/internal/polygon_boolean_internal.hpp:133` (`split_repeated_vertices`): drops NaN loop at both sites. EV:SOURCE nscad/src/internal/polygon_boolean_internal.hpp:133 EV:SOURCE nscad/src/internal/polygon_boolean_internal.hpp:159",
            "- `nscad/src/internal/polygon_boolean_internal.hpp:242` (`chain_loops`): drops NaN loop. EV:SOURCE nscad/src/internal/polygon_boolean_internal.hpp:242",
        ]) + "\n"
        self.assertEqual(plan_schema.validate_q1_caller_bullets(clean_plan, "plan-v1.md", prep), [])

        # Cross-file merge of two callers in one bullet must fail
        cross_merge = clean_plan.replace(
            "- `nscad/src/boolean/PolygonBoolean.cpp:1668` (`trace_loops`): drops NaN loop. EV:SOURCE nscad/src/boolean/PolygonBoolean.cpp:1668\n"
            "- `nscad/src/boolean/PolygonBoolean.cpp:1682` (`as_clockwise`): leaves NaN loop unreversed. EV:SOURCE nscad/src/boolean/PolygonBoolean.cpp:1682\n",
            "",
        ).replace(
            "- `nscad/src/geometry/Geometry.cpp:583` (`bulge_ring_signed_area`): propagates NaN. EV:SOURCE nscad/src/geometry/Geometry.cpp:583",
            "- `bulge_ring_signed_area` and `trace_loops` and `as_clockwise`: combined. EV:SOURCE nscad/src/geometry/Geometry.cpp:583 EV:SOURCE nscad/src/boolean/PolygonBoolean.cpp:1668 EV:SOURCE nscad/src/boolean/PolygonBoolean.cpp:1682",
        )
        probs_cross = plan_schema.validate_q1_caller_bullets(cross_merge, "plan-v1.md", prep)
        self.assertTrue(any("merges multiple direct callers" in p for p in probs_cross), probs_cross)

        # Bare :1668 without full file path must fail
        bare_line = clean_plan.replace(
            "nscad/src/boolean/PolygonBoolean.cpp:1668",
            ":1668",
        )
        probs_bl = plan_schema.validate_q1_caller_bullets(bare_line, "plan-v1.md", prep)
        self.assertTrue(
            any("missing exact EV:SOURCE call-site citation nscad/src/boolean/PolygonBoolean.cpp:1668" in p for p in probs_bl),
            probs_bl,
        )

        # Fail-closed: empty call_site_lines in prep must fail rather than falling back to definition line
        prep_empty_cs = json.loads(json.dumps(prep))
        prep_empty_cs["callers"]["functions"][0]["direct_callers"][0]["call_site_lines"] = []
        probs_empty_cs = plan_schema.validate_q1_caller_bullets(clean_plan, "plan-v1.md", prep_empty_cs)
        self.assertTrue(
            any("missing call_site_lines" in p and "trace_loops" in p for p in probs_empty_cs),
            probs_empty_cs,
        )

    def test_validate_forbidden_paths_and_q5_sha256_and_sidecar_verdicts(self) -> None:
        # Forbidden paths gate
        bad_unlim = "Do not edit Unlimetless/nscad/src/geometry/Geometry.cpp\n"
        probs_u = plan_schema.validate_forbidden_paths(bad_unlim, "plan-v1.md")
        self.assertTrue(any("Unlimetless/nscad" in p for p in probs_u), probs_u)

        bad_build = "Build in nscad/build/release\n"
        probs_b = plan_schema.validate_forbidden_paths(bad_build, "plan-v1.md")
        self.assertTrue(any("nscad/build/" in p for p in probs_b), probs_b)

        ok_text = "Build in /tmp/nscad-build and edit nscad/src/geometry/Geometry.cpp\n"
        self.assertEqual(plan_schema.validate_forbidden_paths(ok_text, "plan-v1.md"), [])

        # check_plan_v2 gates forbidden-path check behind review_requires_q5_probe
        with tempfile.TemporaryDirectory() as td:
            pdir = Path(td)
            plan_forbid = "# Plan\n\n- **Plan Format:** `plan-v2-schema`\n\nSee Unlimetless/nscad/src/a.cpp\n"
            (pdir / "plan-v1.md").write_text(plan_forbid, encoding="utf-8")
            (pdir / "plan-prep.json").write_text(json.dumps({"schema": "plan-prep-v1"}), encoding="utf-8")
            ctx_legacy = evc.Ctx(ROOT, pdir)
            probs_legacy = plan_schema.check_plan_v2(ctx_legacy, plan_forbid, "plan-v1.md")
            self.assertFalse(any("forbidden path 'Unlimetless/nscad'" in p for p in probs_legacy), probs_legacy)
            (pdir / "plan-prep.json").write_text(
                json.dumps({"schema": "plan-prep-v1", "review_requires_q5_probe": True}),
                encoding="utf-8",
            )
            probs_flagged = plan_schema.check_plan_v2(ctx_legacy, plan_forbid, "plan-v1.md")
            self.assertTrue(any("forbidden path 'Unlimetless/nscad'" in p for p in probs_flagged), probs_flagged)

        # Whitelist accepts plan-prep-q5-v{1,2,3}.{json,md}
        with tempfile.TemporaryDirectory() as td:
            pdir = Path(td)
            (pdir / "plan-v1.md").write_text("# plan\n", encoding="utf-8")
            (pdir / "plan-prep-q5-v1.json").write_text("{}\n", encoding="utf-8")
            (pdir / "plan-prep-q5-v1.md").write_text("# q5\n", encoding="utf-8")
            (pdir / "plan-prep-q5-v2.json").write_text("{}\n", encoding="utf-8")
            (pdir / "plan-prep-q5-v3.md").write_text("# q5\n", encoding="utf-8")
            self.assertEqual(plan_schema.validate_plan_dir_whitelist(pdir), [])

        # q5_production_sha256: prose and test ops do not change hash; production op edit changes hash
        q5_base = "\n".join([
            "# Plan",
            "",
            "### Q5. Exact code change",
            "",
            "#### OP: REPLACE",
            "- **FILE:** `nscad/src/geometry/Geometry.cpp`",
            "- **LINES:** `10-11`",
            "- **REPLACEMENT:**",
            "```cpp",
            "double angle(double x) { return x; }",
            "```",
            "",
            "#### OP: APPEND",
            "- **FILE:** `nscad/tests/geometry/geometry_primitives.cpp`",
            "- **CONTENT:**",
            "```cpp",
            "TEST_CASE(T1) {}",
            "```",
        ]) + "\n"
        sha1 = plan_schema.q5_production_sha256(q5_base, "plan-v1.md")
        self.assertEqual(len(sha1), 64)
        q5_prose_and_test_change = q5_base.replace("# Plan", "# Plan\n- EV:MEASURED evidence/p-O0.txt:10").replace(
            "TEST_CASE(T1) {}", "TEST_CASE(T1) { REQUIRE(true); }"
        )
        self.assertEqual(plan_schema.q5_production_sha256(q5_prose_and_test_change, "plan-v1.md"), sha1)
        q5_prod_change = q5_base.replace("return x;", "return x + 1.0;")
        self.assertNotEqual(plan_schema.q5_production_sha256(q5_prod_change, "plan-v1.md"), sha1)
        q5_test_only = "\n".join([
            "### Q5. Exact code change",
            "",
            "#### OP: APPEND",
            "- **FILE:** `nscad/tests/geometry/geometry_primitives.cpp`",
            "- **CONTENT:**",
            "```cpp",
            "TEST_CASE(T1) {}",
            "```",
        ]) + "\n"
        self.assertEqual(plan_schema.q5_production_sha256(q5_test_only, "plan-v1.md"), "")

        # Sidecar plan-prep-q5-v1.json hits union into verdicts-v1.json bijection
        with tempfile.TemporaryDirectory() as td:
            pdir = Path(td)
            prep = {
                "schema": "plan-prep-v1",
                "verdict_hits": [{"file": "nscad/src/a.cpp", "line": 10, "sources": ["LES-A"]}],
            }
            (pdir / "plan-prep.json").write_text(json.dumps(prep), encoding="utf-8")
            q5_sidecar = {
                "schema": "plan-prep-q5-v1",
                "plan_file": "plan-v1.md",
                "verdict_hits": [{"file": "nscad/src/b.cpp", "line": 20, "sources": ["q5-helper:foo"]}],
            }
            (pdir / "plan-prep-q5-v1.json").write_text(json.dumps(q5_sidecar), encoding="utf-8")
            verdicts_missing = {
                "schema": "plan-verdicts-v1",
                "plan_file": "plan-v1.md",
                "prep_file": "plan-prep.json",
                "entries": [
                    {"file": "nscad/src/a.cpp", "line": 10, "verdict": "NOT_SAME_PATTERN", "reason": "ok", "ref": ""},
                ],
            }
            (pdir / "verdicts-v1.json").write_text(json.dumps(verdicts_missing), encoding="utf-8")
            ctx = evc.Ctx(ROOT, pdir)
            _, probs_miss = plan_schema.validate_verdicts_json(ctx, "# Plan\n", "plan-v1.md", prep, pdir / "plan-prep.json", [])
            self.assertTrue(any("nscad/src/b.cpp:20" in p for p in probs_miss), probs_miss)

            verdicts_complete = json.loads(json.dumps(verdicts_missing))
            verdicts_complete["entries"].append(
                {"file": "nscad/src/b.cpp", "line": 20, "verdict": "NOT_SAME_PATTERN", "reason": "helper twin", "ref": ""}
            )
            (pdir / "verdicts-v1.json").write_text(json.dumps(verdicts_complete), encoding="utf-8")
            _, probs_ok = plan_schema.validate_verdicts_json(ctx, "# Plan\n", "plan-v1.md", prep, pdir / "plan-prep.json", [])
            self.assertEqual(probs_ok, [])

    def test_deferred_fixed_ref_rejected_on_active_plan_allowed_on_archived_history(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / "nscad" / "src").mkdir(parents=True)
            (root / "nscad" / "src" / "a.cpp").write_text("line1\nline2\nline3\n", encoding="utf-8")
            (root / "actions").mkdir(parents=True)
            (root / "actions" / "backlog.md").write_text(
                "# Backlog\n\n## Items\n\n### `mod-demo` (`aaa1111`)\n\n"
                "| ID | Kind | Target | Summary | Source | Status |\n"
                "|---|---|---|---|---|---|\n"
                "| `ACT-DEMO-001` | `DEFECT` | `nscad/src/a.cpp:2` | Fixed later. | [v](x) | `FIXED (bbb2222)` |\n",
                encoding="utf-8",
            )
            prep = {
                "schema": "plan-prep-v1",
                "verdict_hits": [{"file": "nscad/src/a.cpp", "line": 2, "sources": ["LES-A"]}],
            }
            verdicts = {
                "schema": "plan-verdicts-v1",
                "plan_file": "plan-v1.md",
                "prep_file": "plan-prep.json",
                "entries": [
                    {"file": "nscad/src/a.cpp", "line": 2, "verdict": "DEFERRED", "reason": "Future unit.", "ref": "ACT-DEMO-001"},
                ],
            }

            # 1) Active plan directory (not under actions/plan-*-history): FIXED ref must be rejected.
            active_dir = root / "tmp-plan"
            active_dir.mkdir()
            (active_dir / "plan-prep.json").write_text(json.dumps(prep), encoding="utf-8")
            (active_dir / "verdicts-v1.json").write_text(json.dumps(verdicts), encoding="utf-8")
            ctx_active = evc.Ctx(root, active_dir)
            _, probs_active = plan_schema.validate_verdicts_json(
                ctx_active, "# Plan\n", "plan-v1.md", prep, active_dir / "plan-prep.json", []
            )
            self.assertTrue(any("status is 'FIXED', expected 'OPEN'" in p for p in probs_active), probs_active)

            # 2) Archived actions/plan-demo-1-history: FIXED ref with overlapping target is accepted.
            hist_dir = root / "actions" / "plan-demo-1-history"
            hist_dir.mkdir()
            (hist_dir / "plan-prep.json").write_text(json.dumps(prep), encoding="utf-8")
            (hist_dir / "verdicts-v1.json").write_text(json.dumps(verdicts), encoding="utf-8")
            ctx_hist = evc.Ctx(root, hist_dir)
            _, probs_hist = plan_schema.validate_verdicts_json(
                ctx_hist, "# Plan\n", "plan-v1.md", prep, hist_dir / "plan-prep.json", []
            )
            self.assertEqual(probs_hist, [], probs_hist)

    def test_validate_no_relative_md_links_and_frozen_legacy_exemption(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            plan_with_rel = (
                "# Plan v1\n\n"
                "- Source: [verdict.md](../audits/demo/abc1234/verdict.md)\n"
                "- Backticked ok: `audits/demo/abc1234/verdict.md`\n"
                "- Inline ok: `[backlog.md](backlog.md)`\n"
                "```cpp\n"
                "auto fn = [&](int x) { return x; }; // [backlog.md](backlog.md)\n"
                "```\n"
            )
            plan_clean = (
                "# Plan v1\n\n"
                "- Source: `audits/demo/abc1234/verdict.md`\n"
                "- Inline ok: `[backlog.md](backlog.md)`\n"
                "- Anchor ok: [Section](#scope)\n"
                "- Web ok: [Spec](https://example.com/spec.md)\n"
                "```cpp\n"
                "auto fn = [&](int x) { return x; }; // [backlog.md](backlog.md)\n"
                "```\n"
            )

            # 1) Active plan in /tmp-style dir: relative .md link is rejected.
            active_dir = root / "tmp-plan"
            active_dir.mkdir()
            ctx_active = evc.Ctx(root, active_dir)
            probs_active = plan_schema.validate_no_relative_md_links(ctx_active, plan_with_rel, "plan-v1.md")
            self.assertEqual(len(probs_active), 1, probs_active)
            self.assertIn("../audits/demo/abc1234/verdict.md", probs_active[0])

            # 2) Clean plan with backticks, inline code, anchor, web link, and C++ lambda: accepted.
            self.assertEqual(plan_schema.validate_no_relative_md_links(ctx_active, plan_clean, "plan-v1.md"), [])

            # 3) New archived history folder NOT in frozen 9-dir set: still rejected!
            new_hist = root / "actions" / "plan-policy-1-history"
            new_hist.mkdir(parents=True)
            ctx_new_hist = evc.Ctx(root, new_hist)
            probs_new_hist = plan_schema.validate_no_relative_md_links(ctx_new_hist, plan_with_rel, "plan-v1.md")
            self.assertEqual(len(probs_new_hist), 1, probs_new_hist)

            # 4) Frozen legacy history folder in LEGACY_RELATIVE_MD_LINK_HISTORY_DIRS: exempted.
            legacy_hist = root / "actions" / "plan-ga-tessellate-curves-3-history"
            legacy_hist.mkdir(parents=True)
            ctx_legacy = evc.Ctx(root, legacy_hist)
            self.assertEqual(plan_schema.validate_no_relative_md_links(ctx_legacy, plan_with_rel, "plan-v1.md"), [])


if __name__ == "__main__":
    unittest.main()
