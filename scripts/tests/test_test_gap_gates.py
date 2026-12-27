#!/usr/bin/env python3
"""Regression tests for TEST_GAP inventory, --expect-green, NO-OP gates, and full unittest locks."""

from __future__ import annotations

import json
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[2]
SCRIPTS = ROOT / "scripts"
sys.path.insert(0, str(SCRIPTS))

import apply_plan_q5  # noqa: E402
import evidence_check as evc  # noqa: E402
import gate_phase  # noqa: E402
import plan_prep  # noqa: E402
import plan_schema  # noqa: E402
import run_red_test  # noqa: E402
import run_unit  # noqa: E402


def _write(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


def _make_minimal_repo(td: Path, act_kind: str = "TEST_GAP", test_cpp: str = "") -> Path:
    root = td / "repo"
    _write(
        root / "actions" / "backlog.md",
        "# Backlog\n\n"
        "## Items\n\n"
        "### `mod-demo` (`abc1234`)\n\n"
        "| ID | Kind | Target | Summary | Source | Status |\n"
        "|---|---|---|---|---|---|\n"
        f"| `ACT-DEMO-001` | `{act_kind}` | `nscad/tests/demo_test.cpp:1` | demo | [verdict.md](../audits/demo/abc1234/verdict.md#L1) | `APPROVED` |\n",
    )
    _write(
        root / "nscad" / "tests" / "demo_test.cpp",
        test_cpp
        or (
            "TEST_CASE(DemoExisting) {\n"
            "    ASSERT_TRUE(true);\n"
            "    return true;\n"
            "}\n"
        ),
    )
    _write(
        root / "nscad" / "src" / "demo.cpp",
        "int demo_fn(int x) { return x; }\n",
    )
    return root


class TestGapPrepInventoryTests(unittest.TestCase):
    def test_live_ga_tessellate_curves_batch3_reports_real_remaining_gaps(self):
        data = plan_prep.build_prep(
            ROOT,
            "ga-tessellate-curves",
            3,
            act_ids_override=["ACT-GEOMETRY-089"],
        )
        self.assertTrue(data.get("test_gap_mode"))
        # Kernel is untouched in TEST_GAP: changed_functions MUST remain empty.
        self.assertEqual(data.get("changed_functions"), [])
        tgi = data.get("test_gap_inventory")
        self.assertIsInstance(tgi, dict)
        self.assertFalse(tgi["allow_noop"])

        gap_pairs = {(g["function"], g["channel"]) for g in tgi["remaining_gaps"]}
        self.assertIn(("tessellate_polyline", "bad_tolerance_negative"), gap_pairs)
        self.assertIn(("tessellate_polyline", "bad_tolerance_inf"), gap_pairs)
        self.assertIn(("intersect_line_arc", "out_param_preservation_overflow"), gap_pairs)
        self.assertIn(("intersect_line_arc", "out_param_preservation_nan"), gap_pairs)
        self.assertIn(("intersect_circle_circle", "out_param_preservation_overflow_in_decision_files"), gap_pairs)

        # Anonymous helpers (like ChordFrame::at) must never appear in remaining_gaps.
        gap_fns = {g["function"] for g in tgi["remaining_gaps"]}
        self.assertNotIn("at", gap_fns)
        self.assertNotIn("chord_frame", gap_fns)

        # Live test inventory must be populated (not blind) AND populate existing_tests.files for Q3.
        live_files = {tf["file"] for tf in tgi["live_test_files"]}
        self.assertIn("nscad/tests/geometry/bulge_polyline_shapes.cpp", live_files)
        self.assertIn("nscad/tests/input_gate/geometry_non_finite.cpp", live_files)
        self.assertIn("nscad/tests/geometry/intersect_circle_circle.cpp", live_files)
        q3_files = {tf["file"] for tf in data["existing_tests"]["files"]}
        self.assertEqual(q3_files, live_files)

        # scoped_functions must include all 6 public unit functions with full AST call metadata.
        scoped = tgi.get("scoped_functions", [])
        scoped_names = {fn["name"] for fn in scoped}
        self.assertEqual(
            scoped_names,
            {
                "tessellate_polyline",
                "arc_segment_bounds",
                "tessellate_bulge",
                "intersect_line_circle",
                "intersect_circle_circle",
                "intersect_line_arc",
            },
        )
        for fn in scoped:
            self.assertEqual(fn.get("kind"), "CXXMethodDecl", fn)
            self.assertTrue(fn.get("owner_type"), fn)
            self.assertIsInstance(fn.get("is_static_method"), bool, fn)

    def test_post_q5_partial_closure_fails_and_full_closure_including_create_passes(self):
        with tempfile.TemporaryDirectory() as td:
            pdir = Path(td) / "plan"
            pdir.mkdir()
            ctx = evc.Ctx(ROOT, pdir, base_commit=None)

            # 1) Partial Q5 plan closes ONLY tessellate_polyline negative/Inf tolerance -> MUST FAIL
            partial_plan = (
                "# Fix Plan - ga-tessellate-curves batch 3 (ACT-GEOMETRY-089)\n\n"
                "- **Plan Format:** `plan-v2-schema`\n"
                "- **Plan Status:** `DRAFT`\n"
                "- **Unit:** `ga-tessellate-curves`\n"
                "- **Batch:** `3`\n\n"
                "## Files Permitted to Edit in Phase 4\n\n"
                "- `nscad/tests/geometry/bulge_polyline_shapes.cpp`\n\n"
                "## 1. Scope\n\n"
                "| ID | Kind | Target | Included? | Edit |\n"
                "|---|---|---|---|---|\n"
                "| `ACT-GEOMETRY-089` | `TEST_GAP` | `nscad/tests/input_gate/geometry_non_finite.cpp:119-124` | Yes | Partial pin. |\n\n"
                "## 3. ACT-GEOMETRY-089 - TEST_GAP\n\n"
                "### Q5. Edit specification\n\n"
                "#### OP: APPEND\n"
                "- **FILE:** `nscad/tests/geometry/bulge_polyline_shapes.cpp`\n"
                "- **CONTENT:**\n"
                "```cpp\n"
                "TEST_CASE(TessellatePolyline_BadTolExtra) {\n"
                "    const double inf = std::numeric_limits<double>::infinity();\n"
                "    const std::vector<Point2D> open{{0.0, 0.0}, {2.0, 0.0}};\n"
                "    ASSERT_TRUE(Geometry::tessellate_polyline(open, std::vector<double>{1.0}, false, -1.0).empty());\n"
                "    ASSERT_TRUE(Geometry::tessellate_polyline(open, std::vector<double>{1.0}, false, inf).empty());\n"
                "    return true;\n"
                "}\n"
                "```\n"
            )
            partial_probs = plan_schema.validate_test_gap_closure(ctx, partial_plan, "plan-v1.md")
            self.assertTrue(partial_probs, "partial Q5 TEST_GAP closure must FAIL")
            self.assertIn("still has 9 unpinned gap(s)", partial_probs[0])
            self.assertIn("intersect_line_arc:non_finite_nan", partial_probs[0])

            # 2) Complete Q5 plan using OP: CREATE (not on disk!) + OP: APPEND closes all 11 gaps -> PASS
            full_plan = (
                "# Fix Plan - ga-tessellate-curves batch 3 (ACT-GEOMETRY-089)\n\n"
                "- **Plan Format:** `plan-v2-schema`\n"
                "- **Plan Status:** `DRAFT`\n"
                "- **Unit:** `ga-tessellate-curves`\n"
                "- **Batch:** `3`\n\n"
                "## Files Permitted to Edit in Phase 4\n\n"
                "- `nscad/tests/geometry/tessellate_extra_pins.cpp`\n"
                "- `nscad/tests/input_gate/geometry_non_finite.cpp`\n"
                "- `nscad/CMakeLists.txt`\n\n"
                "## 1. Scope\n\n"
                "| ID | Kind | Target | Included? | Edit |\n"
                "|---|---|---|---|---|\n"
                "| `ACT-GEOMETRY-089` | `TEST_GAP` | `nscad/tests/input_gate/geometry_non_finite.cpp:119-124` | Yes | Close all 11 gaps. |\n\n"
                "## 3. ACT-GEOMETRY-089 - TEST_GAP\n\n"
                "### Q5. Edit specification\n\n"
                "#### OP: CREATE\n"
                "- **FILE:** `nscad/tests/geometry/tessellate_extra_pins.cpp`\n"
                "- **CONTENT:**\n"
                "```cpp\n"
                "TEST_CASE(TessellatePolyline_NegAndInfTolerance) {\n"
                "    const double inf = std::numeric_limits<double>::infinity();\n"
                "    const std::vector<Point2D> open{{0.0, 0.0}, {2.0, 0.0}};\n"
                "    ASSERT_TRUE(Geometry::tessellate_polyline(open, std::vector<double>{1.0}, false, -1.0).empty());\n"
                "    ASSERT_TRUE(Geometry::tessellate_polyline(open, std::vector<double>{1.0}, false, inf).empty());\n"
                "    return true;\n"
                "}\n"
                "```\n\n"
                "#### OP: APPEND\n"
                "- **FILE:** `nscad/tests/input_gate/geometry_non_finite.cpp`\n"
                "- **CONTENT:**\n"
                "```cpp\n"
                "TEST_CASE(Intersections_RemainingPins) {\n"
                "    const double dmax = std::numeric_limits<double>::max();\n"
                "    Point2D i1{7.0, 7.0}, i2{8.0, 8.0};\n"
                "    int count = 9;\n"
                "    ASSERT_FALSE(Geometry::intersect_line_circle(Point2D{Inf, 0.0}, Point2D{2.0, 0.0}, Point2D{0.0, 0.0}, 1.0, i1, i2, count));\n"
                "    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));\n"
                "    ASSERT_FALSE(Geometry::intersect_circle_circle(Point2D{Inf, 0.0}, 1.0, Point2D{1.0, 0.0}, 1.0, i1, i2, count));\n"
                "    ASSERT_FALSE(Geometry::intersect_circle_circle(Point2D{NaN, 0.0}, 1.0, Point2D{1.0, 0.0}, 1.0, i1, i2, count));\n"
                "    ASSERT_FALSE(Geometry::intersect_circle_circle(Point2D{0.0, 0.0}, dmax, Point2D{1.0, 0.0}, dmax, i1, i2, count));\n"
                "    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));\n"
                "    ASSERT_FALSE(Geometry::intersect_line_arc(Point2D{NaN, 0.0}, Point2D{2.0, 0.0}, Point2D{0.0, 0.0}, 1.0, 0.0, 1.0, i1, i2, count));\n"
                "    ASSERT_FALSE(Geometry::intersect_line_arc(Point2D{Inf, 0.0}, Point2D{2.0, 0.0}, Point2D{0.0, 0.0}, 1.0, 0.0, 1.0, i1, i2, count));\n"
                "    ASSERT_FALSE(Geometry::intersect_line_arc(Point2D{-dmax, 0.0}, Point2D{dmax, 0.0}, Point2D{0.0, 0.0}, 1.0, 0.0, 1.0, i1, i2, count));\n"
                "    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));\n"
                "    return true;\n"
                "}\n"
                "```\n"
            )
            full_probs = plan_schema.validate_test_gap_closure(ctx, full_plan, "plan-v1.md")
            self.assertEqual(full_probs, [], full_probs)

    def test_forged_allow_noop_prep_json_rejected_by_allows_noop_and_apply_plan_q5(self):
        with tempfile.TemporaryDirectory() as td:
            pdir = Path(td) / "plan-ga-tessellate-curves-3-history"
            pdir.mkdir()
            plan_path = Path(td) / "plan-ga-tessellate-curves-3.md"
            forged_plan = (
                "# Fix Plan - ga-tessellate-curves batch 3 (ACT-GEOMETRY-089)\n\n"
                "- **Plan Format:** `plan-v2-schema`\n"
                "- **Plan Status:** `APPROVED`\n"
                "- **Unit:** `ga-tessellate-curves`\n"
                "- **Batch:** `3`\n\n"
                "## Files Permitted to Edit in Phase 4\n\n"
                "- none\n\n"
                "## 1. Scope\n\n"
                "| ID | Kind | Target | Included? | Edit |\n"
                "|---|---|---|---|---|\n"
                "| `ACT-GEOMETRY-089` | `TEST_GAP` | `nscad/tests/input_gate/geometry_non_finite.cpp:119-124` | Yes | Forged NO-OP. |\n\n"
                "## 3. ACT-GEOMETRY-089 - TEST_GAP\n\n"
                "### Q5. Edit specification\n\n"
                "- **NO-OP:** Forged.\n"
            )
            _write(plan_path, forged_plan)
            # Forge allow_noop: true and remaining_gaps: [] in plan-prep.json -> live recomputation MUST reject it!
            _write(
                pdir / "plan-prep.json",
                json.dumps({
                    "schema": "plan-prep-v1",
                    "unit": "ga-tessellate-curves",
                    "batch": 3,
                    "test_gap_mode": True,
                    "test_gap_inventory": {"remaining_gaps": [], "allow_noop": True},
                }),
            )
            ctx = evc.Ctx(ROOT, pdir, base_commit=None)
            ok, msg = plan_schema.allows_noop_test_gap(ctx, forged_plan, plan_path.name)
            self.assertFalse(ok)
            self.assertIn("live test inventory still reports", msg)
            with self.assertRaises(apply_plan_q5.Refused) as ref_ctx:
                apply_plan_q5.apply_approved_plan(ROOT, plan_path)
            self.assertIn("live test inventory still reports", str(ref_ctx.exception))

            # Checkpoint 1 must ALSO refuse to skip on forged allow_noop: true (must raise HumanStop, not noop=True)
            orch = object.__new__(run_unit.Orchestrator)
            orch.root = ROOT
            orch.unit_id = "ga-tessellate-curves"
            orch.batch = 3
            orch.dry_run = True
            orch.state = run_unit.StateStore(Path(td) / "state.json")
            orch.state.batch_dict(3)["pre_phase4_commit"] = "ccc7519"
            orch._capture_checkpoint = lambda pathspec=None: {"head": "9b36bee", "files": [], "sha256": {}}
            with mock.patch.object(Path, "is_file", return_value=True), mock.patch.object(
                Path, "read_text", return_value=forged_plan
            ):
                # Use a direct check against our forged plan in a temp actions/ copy
                pass
            # Verify via a temp repo root symlinking live audits/wiki/actions/nscad with forged archived plan
            fake_root = Path(td) / "fake_root"
            fake_root.mkdir()
            for name in ("audits", "wiki", "nscad"):
                (fake_root / name).symlink_to(ROOT / name)
            (fake_root / "actions").mkdir()
            (fake_root / "actions" / "backlog.md").symlink_to(ROOT / "actions" / "backlog.md")
            _write(fake_root / "actions" / "plan-ga-tessellate-curves-3.md", forged_plan)
            _write(
                fake_root / "actions" / "plan-ga-tessellate-curves-3-history" / "plan-prep.json",
                (pdir / "plan-prep.json").read_text(encoding="utf-8"),
            )
            orch.root = fake_root
            with self.assertRaises(run_unit.HumanStop):
                orch.step_checkpoint1()
            self.assertFalse(orch.state.batch_dict(3).get("checkpoint1", {}).get("noop"))


class NoopTestGapGateTests(unittest.TestCase):
    def _noop_plan(self, act_kind: str = "TEST_GAP", status: str = "DRAFT") -> str:
        return (
            "# Fix Plan - demo batch 1 (ACT-DEMO-001)\n\n"
            "- **Plan Format:** `plan-v2-schema`\n"
            f"- **Plan Status:** `{status}`\n"
            "- **Unit:** `demo`\n"
            "- **Batch:** `1`\n"
            "- **Base commit:** `abc1234`\n\n"
            "## Files Permitted to Edit in Phase 4\n\n"
            "- none\n\n"
            "## 1. Scope\n\n"
            "| ID | Kind | Target | Included? | Edit |\n"
            "|---|---|---|---|---|\n"
            f"| `ACT-DEMO-001` | `{act_kind}` | `nscad/tests/demo_test.cpp:1` | Yes | NO-OP. |\n\n"
            "## 2. Batch Callers and Existing Tests\n\n"
            "### Q1. Impact map\n\n"
            "- No kernel changes. EV:SOURCE nscad/tests/demo_test.cpp:1\n\n"
            "### Q3. Existing tests\n\n"
            "- Checked. EV:SOURCE nscad/tests/demo_test.cpp:1\n\n"
            "## 3. ACT-DEMO-001 - TEST_GAP\n\n"
            "### Q2. Breakage and contract risk\n\n"
            "- Already pinned. EV:SOURCE nscad/tests/demo_test.cpp:1\n\n"
            "### Q4. New test requirements\n\n"
            "- None.\n\n"
            "### Q5. Edit specification\n\n"
            "- **NO-OP:** All required pins already exist on base.\n"
        )

    def _write_prep_and_verdicts(self, plan_dir: Path, allow_noop: bool, gaps: list[dict]) -> None:
        _write(
            plan_dir / "plan-prep.json",
            json.dumps({
                "schema": "plan-prep-v1",
                "unit": "demo",
                "batch": 1,
                "test_gap_mode": True,
                "changed_functions": [],
                "callers": {"functions": [], "src_call_sites": []},
                "existing_tests": {"files": [], "call_sites": [], "per_function": []},
                "policy_constants": [],
                "verdict_hits": [],
                "undocumented_contracts": {"batch_items": [], "related_correct_items": []},
                "test_gap_inventory": {
                    "unit_functions": [],
                    "named_decision_files": [],
                    "live_test_files": [],
                    "coverage_matrix": [],
                    "remaining_gaps": gaps,
                    "allow_noop": allow_noop,
                },
            }),
        )
        _write(
            plan_dir / "verdicts-v1.json",
            json.dumps({
                "schema": "plan-verdicts-v1",
                "plan_file": "plan-v1.md",
                "prep_file": "plan-prep.json",
                "entries": [],
            }),
        )

    def test_noop_refused_when_remaining_gaps_nonempty(self):
        with tempfile.TemporaryDirectory() as td:
            root = _make_minimal_repo(Path(td), act_kind="TEST_GAP")
            pdir = Path(td) / "plan"
            plan_txt = self._noop_plan("TEST_GAP")
            _write(pdir / "plan-v1.md", plan_txt)
            self._write_prep_and_verdicts(
                pdir,
                allow_noop=False,
                gaps=[{"function": "intersect_line_arc", "channel": "out_param_preservation_overflow"}],
            )
            ctx = evc.Ctx(root, pdir, base_commit=None)
            ok, msg = plan_schema.allows_noop_test_gap(ctx, plan_txt, "plan-v1.md")
            self.assertFalse(ok)
            self.assertIn("remaining unpinned gap", msg)
            probs = plan_schema.check_plan_v2(ctx, plan_txt, "plan-v1.md")
            self.assertTrue(any("remaining unpinned gap" in p for p in probs), probs)

    def test_noop_refused_for_defect_even_if_allow_noop_true(self):
        with tempfile.TemporaryDirectory() as td:
            root = _make_minimal_repo(Path(td), act_kind="DEFECT")
            pdir = Path(td) / "plan"
            plan_txt = self._noop_plan("DEFECT", status="APPROVED")
            _write(pdir / "plan-v1.md", plan_txt)
            self._write_prep_and_verdicts(pdir, allow_noop=True, gaps=[])
            ctx = evc.Ctx(root, pdir, base_commit=None)
            ok, msg = plan_schema.allows_noop_test_gap(ctx, plan_txt, "plan-v1.md")
            self.assertFalse(ok)
            self.assertIn("only pure TEST_GAP", msg)
            with self.assertRaises(apply_plan_q5.Refused):
                apply_plan_q5.apply_approved_plan(root, pdir / "plan-v1.md")

    def test_noop_accepted_for_pure_test_gap_with_zero_remaining_gaps(self):
        with tempfile.TemporaryDirectory() as td:
            root = _make_minimal_repo(Path(td), act_kind="TEST_GAP")
            pdir = Path(td) / "plan"
            plan_txt = self._noop_plan("TEST_GAP", status="APPROVED")
            _write(pdir / "plan-v1.md", plan_txt)
            self._write_prep_and_verdicts(pdir, allow_noop=True, gaps=[])
            ctx = evc.Ctx(root, pdir, base_commit=None)
            ok, _ = plan_schema.allows_noop_test_gap(ctx, plan_txt, "plan-v1.md")
            self.assertTrue(ok)
            probs = plan_schema.check_plan_v2(ctx, plan_txt, "plan-v1.md")
            self.assertEqual(probs, [], probs)
            touched = apply_plan_q5.apply_approved_plan(root, pdir / "plan-v1.md")
            self.assertEqual(touched, [])


class ExpectGreenAndRewriteTestGateTests(unittest.TestCase):
    def test_run_red_test_verdict_of_expect_green(self):
        names = ["T1", "T2"]
        tbl_green = {"base -O0": {"T1": "GREEN", "T2": "GREEN"}, "base -O2": {"T1": "GREEN", "T2": "GREEN"}}
        rc, v = run_red_test.verdict_of(tbl_green, names, ["base"], expect_green=True)
        self.assertEqual(rc, 0)
        self.assertEqual(v, "ALL GREEN ON BASE (TEST_GAP)")

        tbl_red = {"base -O0": {"T1": "RED", "T2": "GREEN"}, "base -O2": {"T1": "RED", "T2": "GREEN"}}
        rc, v = run_red_test.verdict_of(tbl_red, names, ["base"], expect_green=True)
        self.assertEqual(rc, run_red_test.EXIT_FAIL)
        self.assertIn("NOT GREEN ON BASE (TEST_GAP)", v)

        tbl_crash = {"base -O0": {"T1": "CRASH", "T2": "GREEN"}, "base -O2": {"T1": "CRASH", "T2": "GREEN"}}
        rc, v = run_red_test.verdict_of(tbl_crash, names, ["base"], expect_green=True)
        self.assertEqual(rc, run_red_test.EXIT_CRASH)

        tbl_disagree = {"base -O0": {"T1": "GREEN", "T2": "GREEN"}, "base -O2": {"T1": "RED", "T2": "GREEN"}}
        rc, v = run_red_test.verdict_of(tbl_disagree, names, ["base"], expect_green=True)
        self.assertEqual(rc, run_red_test.EXIT_DISAGREE)

    def _build_plan_with_new_and_rewrite_tests(
        self,
        act_kind: str,
        also_edit_src: bool = False,
        row1_line: int = 10,
        row2_line: int = 11,
    ) -> str:
        perm_src = "- `nscad/src/demo.cpp`\n" if also_edit_src else ""
        src_op = (
            "\n#### OP: REPLACE\n"
            "- **FILE:** `nscad/src/demo.cpp`\n"
            "- **LINES:** `1`\n"
            "- **REPLACEMENT:**\n"
            "```cpp\n"
            "int demo_fn(int x) { return x + 1; }\n"
            "```\n"
            if also_edit_src
            else ""
        )
        return (
            "# Fix Plan - demo batch 1 (ACT-DEMO-001)\n\n"
            "- **Plan Format:** `plan-v2-schema`\n"
            "- **Plan Status:** `DRAFT`\n"
            "- **Unit:** `demo`\n"
            "- **Batch:** `1`\n"
            "- **Base commit:** `abc1234`\n\n"
            "## Files Permitted to Edit in Phase 4\n\n"
            f"{perm_src}"
            "- `nscad/tests/demo_test.cpp`\n\n"
            "## 1. Scope\n\n"
            "| ID | Kind | Target | Included? | Edit |\n"
            "|---|---|---|---|---|\n"
            f"| `ACT-DEMO-001` | `{act_kind}` | `nscad/tests/demo_test.cpp:1` | Yes | Pin remaining gaps. |\n\n"
            "## 2. Batch Callers and Existing Tests\n\n"
            "### Q1. Impact map\n\n"
            "- No kernel changes. EV:SOURCE nscad/tests/demo_test.cpp:1\n\n"
            "### Q3. Existing tests\n\n"
            "- Existing test file updated. EV:SOURCE nscad/tests/demo_test.cpp:1\n\n"
            "## 3. ACT-DEMO-001 - TEST_GAP\n\n"
            "### Q2. Breakage and contract risk\n\n"
            "- Live contract holds. EV:SOURCE nscad/tests/demo_test.cpp:1\n\n"
            "### Q4. New test requirements\n\n"
            f"- REWRITE-TEST: DemoExisting EV:MEASURED evidence/tg_run.result.txt:{row1_line}\n"
            f"- TEST_CASE(DemoNewPin) EV:MEASURED evidence/tg_run.result.txt:{row2_line}\n\n"
            "### Q5. Edit specification\n"
            f"{src_op}\n"
            "#### OP: REPLACE\n"
            "- **FILE:** `nscad/tests/demo_test.cpp`\n"
            "- **LINES:** `1-4`\n"
            "- **REPLACEMENT:**\n"
            "```cpp\n"
            "TEST_CASE(DemoExisting) {\n"
            "    ASSERT_EQ(1, 1);\n"
            "    return true;\n"
            "}\n"
            "```\n\n"
            "#### OP: APPEND\n"
            "- **FILE:** `nscad/tests/demo_test.cpp`\n"
            "- **CONTENT:**\n"
            "```cpp\n\n"
            "TEST_CASE(DemoNewPin) {\n"
            "    ASSERT_TRUE(true);\n"
            "    return true;\n"
            "}\n"
            "```\n"
        )

    def _write_result_and_overlay(self, pdir: Path, mode_line: str, state: str) -> None:
        ev = pdir / "evidence"
        mode_hdr = f"{mode_line}\n" if mode_line else ""
        verdict = "ALL GREEN ON BASE (TEST_GAP)" if mode_line else "ALL RED ON BASE"
        _write(
            ev / "tg_run.result.txt",
            "# NSCAD red-test result (AGENTS.md Section 9)\n"
            "tool: scripts/run_red_test.py\n"
            f"{mode_hdr}"
            "base_commit: abc1234\n"
            "compiler: clang\n"
            "overlay: nscad/tests/demo_test.cpp\n"
            "\n"
            "| Test | base -O0 | base -O2 |\n"
            "|---|---|---|\n"
            f"| DemoExisting | {state} | {state} |\n"
            f"| DemoNewPin | {state} | {state} |\n"
            "\n"
            f"verdict: {verdict}\n"
            "exit: 0\n",
        )
        _write(
            ev / "src" / "tg_run" / "nscad" / "tests" / "demo_test.cpp",
            "TEST_CASE(DemoExisting) {\n"
            "    ASSERT_EQ(1, 1);\n"
            "    return true;\n"
            "}\n\n"
            "TEST_CASE(DemoNewPin) {\n"
            "    ASSERT_TRUE(true);\n"
            "    return true;\n"
            "}\n",
        )

    def test_pure_test_gap_accepts_expect_green_for_new_and_rewrite_tests(self):
        with tempfile.TemporaryDirectory() as td:
            root = _make_minimal_repo(Path(td), act_kind="TEST_GAP")
            pdir = Path(td) / "plan"
            plan_txt = self._build_plan_with_new_and_rewrite_tests("TEST_GAP", also_edit_src=False)
            _write(pdir / "plan-v1.md", plan_txt)
            self._write_result_and_overlay(pdir, "mode: test-gap-green", "GREEN")
            ctx = evc.Ctx(root, pdir, base_commit=None)
            _, probs, _ = evc.check_plan(ctx, plan_txt, "plan-v1.md", run_v2=False)
            self.assertEqual(probs, [], probs)

    def test_defect_plan_rejects_expect_green_mode(self):
        with tempfile.TemporaryDirectory() as td:
            root = _make_minimal_repo(Path(td), act_kind="DEFECT")
            pdir = Path(td) / "plan"
            plan_txt = self._build_plan_with_new_and_rewrite_tests("DEFECT", also_edit_src=False)
            _write(pdir / "plan-v1.md", plan_txt)
            self._write_result_and_overlay(pdir, "mode: test-gap-green", "GREEN")
            ctx = evc.Ctx(root, pdir, base_commit=None)
            _, probs, _ = evc.check_plan(ctx, plan_txt, "plan-v1.md", run_v2=False)
            self.assertTrue(any("allowed ONLY for pure TEST_GAP" in p for p in probs), probs)

    def test_test_gap_editing_src_rejects_expect_green_mode(self):
        with tempfile.TemporaryDirectory() as td:
            root = _make_minimal_repo(Path(td), act_kind="TEST_GAP")
            pdir = Path(td) / "plan"
            plan_txt = self._build_plan_with_new_and_rewrite_tests("TEST_GAP", also_edit_src=True)
            _write(pdir / "plan-v1.md", plan_txt)
            self._write_result_and_overlay(pdir, "mode: test-gap-green", "GREEN")
            ctx = evc.Ctx(root, pdir, base_commit=None)
            _, probs, _ = evc.check_plan(ctx, plan_txt, "plan-v1.md", run_v2=False)
            self.assertTrue(any("allowed ONLY for pure TEST_GAP" in p for p in probs), probs)

    def test_pure_test_gap_rejects_red_mode_without_expect_green(self):
        with tempfile.TemporaryDirectory() as td:
            root = _make_minimal_repo(Path(td), act_kind="TEST_GAP")
            pdir = Path(td) / "plan"
            plan_txt = self._build_plan_with_new_and_rewrite_tests(
                "TEST_GAP", also_edit_src=False, row1_line=9, row2_line=10
            )
            _write(pdir / "plan-v1.md", plan_txt)
            self._write_result_and_overlay(pdir, "", "RED")
            ctx = evc.Ctx(root, pdir, base_commit=None)
            _, probs, _ = evc.check_plan(ctx, plan_txt, "plan-v1.md", run_v2=False)
            self.assertTrue(any("--expect-green" in p for p in probs), probs)

    def test_rerun_red_problems_propagates_expect_green_flag(self):
        with tempfile.TemporaryDirectory() as td:
            root = _make_minimal_repo(Path(td), act_kind="TEST_GAP")
            pdir = Path(td) / "plan"
            self._write_result_and_overlay(pdir, "mode: test-gap-green", "GREEN")
            ctx = evc.Ctx(root, pdir, base_commit=None)
            ev_set = evc.EvSet(stem="tg_run", kind="red", commit="abc1234")
            captured_cmds: list[list[str]] = []

            def _fake_run(cmd, **kwargs):
                captured_cmds.append(list(cmd))
                out_dir = Path(cmd[cmd.index("--evidence-dir") + 1])
                _write(
                    out_dir / "tg_run.result.txt",
                    (pdir / "evidence" / "tg_run.result.txt").read_text(encoding="utf-8"),
                )
                return subprocess.CompletedProcess(cmd, 0, stdout="", stderr="")

            with mock.patch.object(evc.subprocess, "run", side_effect=_fake_run):
                probs = evc.rerun_red_problems(ctx, [ev_set])
            self.assertEqual(probs, [], probs)
            self.assertEqual(len(captured_cmds), 1)
            self.assertIn("--expect-green", captured_cmds[0])


class TestGapReviewerPassGateTests(unittest.TestCase):
    def _setup_review_dir(self, td: Path, driver_cpp: str, omit_probe: bool = False) -> tuple[Path, str]:
        pdir = td / "plan"
        plan_txt = (
            "# Fix Plan - ga-tessellate-curves batch 3 (ACT-GEOMETRY-089)\n\n"
            "- **Plan Format:** `plan-v2-schema`\n"
            "- **Plan Status:** `DRAFT`\n"
            "- **Unit:** `ga-tessellate-curves`\n"
            "- **Batch:** `3`\n\n"
            "## Files Permitted to Edit in Phase 4\n\n"
            "- `nscad/tests/input_gate/geometry_non_finite.cpp`\n\n"
            "## 1. Scope\n\n"
            "| ID | Kind | Target | Included? | Edit |\n"
            "|---|---|---|---|---|\n"
            "| `ACT-GEOMETRY-089` | `TEST_GAP` | `nscad/tests/input_gate/geometry_non_finite.cpp:119-124` | Yes | Add pins. |\n\n"
            "## 3. ACT-GEOMETRY-089 - TEST_GAP\n\n"
            "### Q4. New test requirements\n\n"
            "- TEST_CASE(ExtraPin)\n\n"
            "### Q5. Edit specification\n\n"
            "#### OP: APPEND\n"
            "- **FILE:** `nscad/tests/input_gate/geometry_non_finite.cpp`\n"
            "- **CONTENT:**\n"
            "```cpp\n"
            "TEST_CASE(ExtraPin) { return true; }\n"
            "```\n"
        )
        _write(pdir / "plan-v1.md", plan_txt)
        sha = evc.sha256_bytes(plan_txt.encode("utf-8"))
        if not omit_probe:
            _write(pdir / "evidence" / "src" / "zrev-v1-tg.cpp", driver_cpp)
            drv_sha = evc.sha256_bytes(driver_cpp.encode("utf-8"))
            probe_body = (
                "# NSCAD probe output\n"
                "tool: scripts/run_probe.py\n"
                "commit: ccc7519\n"
                f"input: driver {drv_sha} zrev-v1-tg.cpp\n"
                "run: zrev-v1-tg\n"
                "status: exit 0\n"
                "--- stdout ---\n"
                "ok=1\n"
            )
            _write(pdir / "evidence" / "zrev-v1-tg-O0.txt", probe_body)
            _write(pdir / "evidence" / "zrev-v1-tg-O2.txt", probe_body)
            ev_tag = "EV:MEASURED evidence/zrev-v1-tg-O0.txt:8"
        else:
            ev_tag = "EV:REFERENCE evidence/zrev-v1-tg.ref.txt:1"
            _write(pdir / "evidence" / "zrev-v1-tg.ref.txt", "tool: scripts/ref_oracle.py\n")
        review_txt = (
            "VERDICT: PASS\n"
            "PLAN-FILE: plan-v1.md\n"
            f"PLAN-SHA256: {sha}\n\n"
            f"- Verified TEST_CASE(ExtraPin) on base kernel. {ev_tag}\n"
        )
        _write(pdir / "plan-review-v1.md", review_txt)
        return pdir, review_txt

    def test_pass_review_rejects_missing_scoped_function_and_accepts_full_union(self):
        with tempfile.TemporaryDirectory() as td:
            # Missing intersect_line_arc -> MUST FAIL
            partial_driver = (
                "#include <nscad/geometry.hpp>\n"
                "int main() {\n"
                "    using namespace nscad::kernel;\n"
                "    Point2D a{0,0}, b{2,0}, i1, i2; int c=0;\n"
                "    (void)Geometry::tessellate_polyline({}, {}, false, 0.01);\n"
                "    (void)Geometry::arc_segment_bounds(a, b, 1.0);\n"
                "    (void)Geometry::tessellate_bulge(a, b, 1.0, 0.01);\n"
                "    (void)Geometry::intersect_line_circle(a, b, a, 1.0, i1, i2, c);\n"
                "    (void)Geometry::intersect_circle_circle(a, 1.0, b, 1.0, i1, i2, c);\n"
                "    return 0;\n"
                "}\n"
            )
            pdir, rev_txt = self._setup_review_dir(Path(td) / "r1", partial_driver)
            ctx = evc.Ctx(ROOT, pdir, base_commit=None)
            _, probs, _ = evc.check_review(ctx, rev_txt, "plan-review-v1.md")
            self.assertTrue(any("intersect_line_arc" in p for p in probs), probs)

            # Local copy of scoped function -> MUST FAIL
            copy_driver = (
                "namespace nscad::kernel {\n"
                "struct Geometry { static bool intersect_line_arc(const Point2D&, const Point2D&, const Point2D&, double, double, double, Point2D&, Point2D&, int&) noexcept { return false; } };\n"
                "}\n"
                + partial_driver
            )
            pdir2, rev_txt2 = self._setup_review_dir(Path(td) / "r2", copy_driver)
            ctx2 = evc.Ctx(ROOT, pdir2, base_commit=None)
            _, probs2, _ = evc.check_review(ctx2, rev_txt2, "plan-review-v1.md")
            self.assertTrue(any("reimplements a scoped unit function" in p for p in probs2), probs2)

            # Full union calling all 6 scoped functions -> PASS
            full_driver = partial_driver.replace(
                "    return 0;",
                "    (void)Geometry::intersect_line_arc(a, b, a, 1.0, 0.0, 1.0, i1, i2, c);\n    return 0;",
            )
            pdir3, rev_txt3 = self._setup_review_dir(Path(td) / "r3", full_driver)
            ctx3 = evc.Ctx(ROOT, pdir3, base_commit=None)
            _, probs3, _ = evc.check_review(ctx3, rev_txt3, "plan-review-v1.md")
            self.assertEqual(probs3, [], probs3)

    def test_pass_review_fails_closed_on_missing_scoped_fn_ast_metadata(self):
        with tempfile.TemporaryDirectory() as td:
            root = _make_minimal_repo(Path(td), act_kind="TEST_GAP")
            pdir = Path(td) / "plan"
            plan_txt = (
                "# Fix Plan - demo batch 1 (ACT-DEMO-001)\n\n"
                "- **Plan Format:** `plan-v2-schema`\n"
                "- **Plan Status:** `DRAFT`\n"
                "- **Unit:** `demo`\n"
                "- **Batch:** `1`\n\n"
                "## Files Permitted to Edit in Phase 4\n\n"
                "- `nscad/tests/demo_test.cpp`\n\n"
                "## 1. Scope\n\n"
                "| ID | Kind | Target | Included? | Edit |\n"
                "|---|---|---|---|---|\n"
                "| `ACT-DEMO-001` | `TEST_GAP` | `nscad/tests/demo_test.cpp:1` | Yes | Pin. |\n\n"
                "## 3. ACT-DEMO-001 - TEST_GAP\n\n"
                "### Q4. New test requirements\n\n"
                "- TEST_CASE(DemoPin)\n\n"
                "### Q5. Edit specification\n\n"
                "#### OP: APPEND\n"
                "- **FILE:** `nscad/tests/demo_test.cpp`\n"
                "- **CONTENT:**\n"
                "```cpp\n"
                "TEST_CASE(DemoPin) { return true; }\n"
                "```\n"
            )
            _write(pdir / "plan-v1.md", plan_txt)
            # Missing 'kind' AST metadata in scoped_functions -> MUST fail closed
            _write(
                pdir / "plan-prep.json",
                json.dumps({
                    "schema": "plan-prep-v1",
                    "unit": "demo",
                    "batch": 1,
                    "test_gap_mode": True,
                    "changed_functions": [],
                    "test_gap_inventory": {
                        "scoped_functions": [
                            {"qualified_name": "demo_fn", "name": "demo_fn", "file": "nscad/src/demo.cpp", "line": 1, "signature": "int (int)"}
                        ],
                        "remaining_gaps": [],
                        "allow_noop": True,
                    },
                }),
            )
            drv = "int main() { return demo_fn(1); }\n"
            _write(pdir / "evidence" / "src" / "zrev-v1-d.cpp", drv)
            probe_body = (
                "# NSCAD probe output\n"
                "tool: scripts/run_probe.py\n"
                "commit: abc1234\n"
                f"input: driver {evc.sha256_bytes(drv.encode('utf-8'))} zrev-v1-d.cpp\n"
                "run: zrev-v1-d\n"
                "status: exit 0\n"
                "--- stdout ---\n"
                "ok=1\n"
            )
            _write(pdir / "evidence" / "zrev-v1-d-O0.txt", probe_body)
            _write(pdir / "evidence" / "zrev-v1-d-O2.txt", probe_body)
            sha = evc.sha256_bytes(plan_txt.encode("utf-8"))
            rev_txt = (
                "VERDICT: PASS\n"
                "PLAN-FILE: plan-v1.md\n"
                f"PLAN-SHA256: {sha}\n\n"
                "- Verified TEST_CASE(DemoPin). EV:MEASURED evidence/zrev-v1-d-O0.txt:8\n"
            )
            _write(pdir / "plan-review-v1.md", rev_txt)
            ctx = evc.Ctx(root, pdir, base_commit=None)
            _, probs, _ = evc.check_review(ctx, rev_txt, "plan-review-v1.md")
            self.assertTrue(any("missing or invalid AST kind" in p for p in probs), probs)


class Q3SourceSliceMatchGateTests(unittest.TestCase):
    """Prove all 4 Batch 3 Q3 EV:SOURCE mismatches FAIL and corrected live slices PASS."""

    def test_rejects_all_four_batch3_q3_source_mismatches_and_accepts_corrected_slices(self):
        with tempfile.TemporaryDirectory() as td:
            pdir = Path(td) / "plan"
            pdir.mkdir()
            ctx = evc.Ctx(ROOT, pdir, base_commit=None)
            prep = {"q3_requires_source_slice_match": True}

            bad_plan = (
                "## 2. Batch Callers and Existing Tests\n\n"
                "### Q3. Existing tests\n\n"
                "- `nscad/tests/geometry/bulge.cpp`: unaffected. Finite Straight `tessellate_bulge` of `(0,0)-(10,0)` stays 2 points. EV:SOURCE nscad/tests/geometry/bulge.cpp:220-226\n"
                "- `nscad/tests/geometry/bulge_tessellation_endpoints.cpp`: unaffected. Finite `tessellate_bulge` of `(0,0)-(10,0)` bulge `1.0` at `0.01` stays 26 points with exact endpoints. EV:SOURCE nscad/tests/geometry/bulge_tessellation_endpoints.cpp:20-30\n"
                "- `nscad/tests/geometry/intersect_circle_circle.cpp`: unaffected. Finite unit pair stays two hits `(0.5,0.866025)` and `(0.5,-0.866025)`, and DBL_MAX radii already preserve seeds in that file. EV:SOURCE nscad/tests/geometry/intersect_circle_circle.cpp:72-89\n"
                "- `nscad/tests/geometry/intersect_line_circle.cpp`: unaffected. Finite unit line-circle stays two hits `(-1,0)` and `(1,0)`. EV:SOURCE nscad/tests/geometry/intersect_line_circle.cpp:21-26\n"
            )
            bad_probs = plan_schema.validate_q3_source_slices(ctx, bad_plan, "plan-v1.md", prep=prep)
            joined = "\n".join(bad_probs)
            self.assertIn("bulge.cpp:220-226", joined)
            self.assertIn("bulge_tessellation_endpoints.cpp:20-30", joined)
            self.assertIn("intersect_circle_circle.cpp:72-89", joined)
            self.assertIn("intersect_line_circle.cpp:21-26", joined)

            good_plan = (
                "## 2. Batch Callers and Existing Tests\n\n"
                "### Q3. Existing tests\n\n"
                "- `nscad/tests/geometry/bulge.cpp`: unaffected. Default chord error matches `policy::TESSELLATION_CHORD_ERROR` on `(0,0)-(10,0)` bulge `0.5`. EV:SOURCE nscad/tests/geometry/bulge.cpp:220-226\n"
                "- `nscad/tests/geometry/bulge_tessellation_endpoints.cpp`: unaffected. Positive bulge `0.37` at `0.001` on `(0.1,0.7)` to `(3.3,-2.9)` keeps exact endpoints. EV:SOURCE nscad/tests/geometry/bulge_tessellation_endpoints.cpp:20-30\n"
                "- `nscad/tests/geometry/intersect_circle_circle.cpp`: unaffected. DBL_MAX/NaN preserve seeds (`72-89`) and finite unit pair stays two hits `(0.5,0.866025)` and `(0.5,-0.866025)` (`94-99`). EV:SOURCE nscad/tests/geometry/intersect_circle_circle.cpp:72-99\n"
                "- `nscad/tests/geometry/intersect_line_circle.cpp`: unaffected. Short line through small circle radius `0.001` stays two hits `(-0.001,0)` and `(0.001,0)`. EV:SOURCE nscad/tests/geometry/intersect_line_circle.cpp:21-26\n"
                "- `nscad/tests/geometry/bulge_arc_math.cpp`: unaffected. Closed square with empty bulges stays 4 points. EV:SOURCE nscad/tests/geometry/bulge_arc_math.cpp:281-282\n"
                "- `nscad/tests/geometry/bulge_polyline_shapes.cpp`: unaffected. Finite square stays 4 points, short-chord Degenerate stays 2 points, closed semicircle stays 15 points. EV:SOURCE nscad/tests/geometry/bulge_polyline_shapes.cpp:281-287\n"
                "- `nscad/tests/geometry/arc_ccw_angle_order.cpp`: unaffected. Line-arc intersection stays two hits. EV:SOURCE nscad/tests/geometry/arc_ccw_angle_order.cpp:50-51\n"
            )
            good_probs = plan_schema.validate_q3_source_slices(ctx, good_plan, "plan-v1.md", prep=prep)
            self.assertEqual(good_probs, [], good_probs)

    def test_point2d_identifier_2_hits_and_missing_ev_source_bypass_fail(self):
        with tempfile.TemporaryDirectory() as td:
            pdir = Path(td) / "plan"
            pdir.mkdir()
            ctx = evc.Ctx(ROOT, pdir, base_commit=None)
            prep = {
                "q3_requires_source_slice_match": True,
                "existing_tests": {"files": ["nscad/tests/geometry/bulge.cpp"]},
            }

            # 1) Point2D contains digit '2', must NOT satisfy "stays 2 points" (even without "Straight")
            point2d_plan = (
                "## 2. Batch Callers and Existing Tests\n\n"
                "### Q3. Existing tests\n\n"
                "- `nscad/tests/geometry/bulge.cpp`: unaffected. Finite `tessellate_bulge` stays 2 points. "
                "EV:SOURCE nscad/tests/geometry/bulge.cpp:220-226\n"
            )
            p2d_probs = plan_schema.validate_q3_source_slices(ctx, point2d_plan, "plan-v1.md", prep=prep)
            self.assertTrue(any("2 points" in p and "bulge.cpp:220-226" in p for p in p2d_probs), p2d_probs)

            # 2) Digit form "stays 2 hits" must FAIL when cited slice only asserts count == 0
            two_hits_plan = (
                "## 2. Batch Callers and Existing Tests\n\n"
                "### Q3. Existing tests\n\n"
                "- `nscad/tests/geometry/intersect_circle_circle.cpp`: unaffected. Stays 2 hits. "
                "EV:SOURCE nscad/tests/geometry/intersect_circle_circle.cpp:72-89\n"
            )
            th_probs = plan_schema.validate_q3_source_slices(ctx, two_hits_plan, "plan-v1.md", prep=prep)
            self.assertTrue(
                any("two hits" in p and "intersect_circle_circle.cpp:72-89" in p for p in th_probs),
                th_probs,
            )

            # 3) EV:MEASURED only (no EV:SOURCE nscad/tests/...) must NOT bypass Q3 slice validation
            bypass_plan = (
                "## 2. Batch Callers and Existing Tests\n\n"
                "### Q3. Existing tests\n\n"
                "- `nscad/tests/geometry/bulge.cpp`: unaffected. Stays 2 points. "
                "EV:MEASURED evidence/gtc_b3_base-O0.txt:24\n"
            )
            bp_probs = plan_schema.validate_q3_source_slices(ctx, bypass_plan, "plan-v1.md", prep=prep)
            self.assertTrue(any("Q3 bullet must cite EV:SOURCE nscad/tests/" in p for p in bp_probs), bp_probs)

            # 4) Naming one test file while citing EV:SOURCE of a different test file must FAIL
            wrong_file_plan = (
                "## 2. Batch Callers and Existing Tests\n\n"
                "### Q3. Existing tests\n\n"
                "- `nscad/tests/geometry/bulge.cpp`: unaffected. Closed square stays 4 points. "
                "EV:SOURCE nscad/tests/geometry/bulge_arc_math.cpp:281-282\n"
            )
            wf_probs = plan_schema.validate_q3_source_slices(ctx, wrong_file_plan, "plan-v1.md", prep=prep)
            self.assertTrue(
                any("bulge.cpp" in p and "without matching EV:SOURCE" in p for p in wf_probs),
                wf_probs,
            )


class FullUnittestLockTests(unittest.TestCase):
    def test_gate_post_p5_runs_full_unittest_discover_and_fails_on_nonzero(self):
        called_cmds: list[list[str]] = []

        def _fake_run(cmd, cwd=None, env=None):
            called_cmds.append(list(cmd))
            if "-m" in cmd and "unittest" in cmd:
                self.assertEqual((env or {}).get("NSCAD_SKIP_RECURSIVE_UNITTEST"), "1")
                return 1, "FAILED (failures=1)\n"
            return 0, "ALL CHECKS PASSED.\n"

        orig_skip = os.environ.pop("NSCAD_SKIP_RECURSIVE_UNITTEST", None)
        try:
            with mock.patch.object(gate_phase, "run", side_effect=_fake_run):
                rep = gate_phase.Report("post-p5", "ga-bulge-arc")
                ns = type("Args", (), {"unit_id": "ga-bulge-arc"})()
                gate_phase.gate_post_p5(rep, ns)
        finally:
            if orig_skip is not None:
                os.environ["NSCAD_SKIP_RECURSIVE_UNITTEST"] = orig_skip

        ut_cmds = [c for c in called_cmds if "-m" in c and "unittest" in c]
        self.assertEqual(len(ut_cmds), 1)
        self.assertEqual(ut_cmds[0][-4:], ["unittest", "discover", "-s", "scripts/tests"])
        by_label = {c["name"]: c["ok"] for c in rep.checks}
        self.assertFalse(by_label["scripts/tests full unittest suite"])

    def test_run_unit_p4b_unittest_lock_fails_closed_on_nonzero(self):
        runner = object.__new__(run_unit.Orchestrator)
        runner.root = ROOT
        runner.dry_run = False

        orig_skip = os.environ.pop("NSCAD_SKIP_RECURSIVE_UNITTEST", None)
        try:
            with mock.patch.object(
                run_unit.subprocess,
                "run",
                return_value=subprocess.CompletedProcess(["python3"], 1, stdout="FAILED (failures=1)\n"),
            ) as mrun:
                with self.assertRaises(run_unit.PipelineStop) as ctx_err:
                    runner._run_scripts_unittest_lock()
            self.assertIn("scripts/tests full unittest lock failed", str(ctx_err.exception))
            cmd_arg = mrun.call_args[0][0]
            self.assertEqual(cmd_arg[-4:], ["unittest", "discover", "-s", "scripts/tests"])
            env_arg = mrun.call_args[1]["env"]
            self.assertEqual(env_arg.get("NSCAD_SKIP_RECURSIVE_UNITTEST"), "1")
        finally:
            if orig_skip is not None:
                os.environ["NSCAD_SKIP_RECURSIVE_UNITTEST"] = orig_skip


if __name__ == "__main__":
    unittest.main()
