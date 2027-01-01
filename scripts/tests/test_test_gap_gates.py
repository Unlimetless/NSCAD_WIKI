#!/usr/bin/env python3
"""Regression tests for TEST_GAP inventory, --expect-green, NO-OP gates, and full unittest locks."""

from __future__ import annotations

import ast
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


def _make_frozen_test_gap_repo(td: Path) -> tuple[Path, str]:
    """Create a self-contained, clean temp git repo with a frozen pre-fix TEST_GAP state.

    Exercises the full live-index code path (audits/units.json, codebase_index.json,
    actions/backlog.md, verdict.md, nscad/tests/, clean .git) with ZERO dependency on
    live ROOT files or historical commit hashes, so tests stay green both before and
    after any unit batch is applied.
    """
    root = td / "frozen_repo"
    _write(
        root / "audits" / "units.json",
        json.dumps(
            {
                "schema_version": "1.0",
                "source_commit": "abc1234",
                "vertical_units": [
                    {
                        "id": "ga-tessellate-curves",
                        "archive_dir": "audits/ga-tessellate-curves",
                        "card": "wiki/sources/mod-geometry.md",
                        "status": "PENDING",
                        "focus": "Tessellation, arc bounds, and circle/arc intersections.",
                        "files": ["nscad/src/geometry/Geometry.cpp"],
                        "functions": [
                            "nscad::kernel::(anon)::ChordFrame::at",
                            "nscad::kernel::(anon)::chord_frame",
                            "nscad::kernel::tessellate_polyline",
                            "nscad::kernel::arc_segment_bounds",
                            "nscad::kernel::tessellate_bulge",
                            "nscad::kernel::is_angle_on_arc",
                            "nscad::kernel::intersect_line_circle",
                            "nscad::kernel::intersect_circle_circle",
                            "nscad::kernel::intersect_line_arc",
                        ],
                    }
                ],
                "horizontal_units": [],
            },
            indent=2,
        )
        + "\n",
    )

    fn_specs = [
        (
            "tessellate_polyline",
            "std::vector<Point2D> (std::span<const Point2D>, std::span<const double>, bool, double)",
            "std::vector<Point2D> Geometry::tessellate_polyline(std::span<const Point2D> pts, std::span<const double> bulges, bool closed, double max_chord_error) { return {}; }",
        ),
        (
            "arc_segment_bounds",
            "Bounds2D (Point2D, Point2D, double)",
            "Bounds2D Geometry::arc_segment_bounds(Point2D p1, Point2D p2, double bulge) { return {}; }",
        ),
        (
            "tessellate_bulge",
            "std::vector<Point2D> (Point2D, Point2D, double, double)",
            "std::vector<Point2D> Geometry::tessellate_bulge(Point2D p1, Point2D p2, double bulge, double max_chord_error) { return {}; }",
        ),
        (
            "is_angle_on_arc",
            "bool (double, double, double)",
            "bool Geometry::is_angle_on_arc(double angle, double start_angle, double end_angle) { return false; }",
        ),
        (
            "intersect_line_circle",
            "bool (Point2D, Point2D, Point2D, double, Point2D &, Point2D &, int &)",
            "bool Geometry::intersect_line_circle(Point2D p1, Point2D p2, Point2D center, double radius, Point2D& out_i1, Point2D& out_i2, int& out_count) { return false; }",
        ),
        (
            "intersect_circle_circle",
            "bool (Point2D, double, Point2D, double, Point2D &, Point2D &, int &)",
            "bool Geometry::intersect_circle_circle(Point2D c1, double r1, Point2D c2, double r2, Point2D& out_i1, Point2D& out_i2, int& out_count) { return false; }",
        ),
        (
            "intersect_line_arc",
            "bool (Point2D, Point2D, Point2D, double, double, double, Point2D &, Point2D &, int &)",
            "bool Geometry::intersect_line_arc(Point2D p1, Point2D p2, Point2D center, double radius, double start_angle, double end_angle, Point2D& out_i1, Point2D& out_i2, int& out_count) { return false; }",
        ),
    ]

    geom_lines = [
        "// frozen geometry source",
        "namespace { struct ChordFrame { Point2D at(double t) const { return {}; } }; }",
        "namespace { ChordFrame chord_frame(Point2D p1, Point2D p2) { return {}; } }",
    ]
    pub_entries = []
    for name, sig, decl_line in fn_specs:
        lno = len(geom_lines) + 1
        geom_lines.append(decl_line)
        pub_entries.append({
            "key": f"nscad::kernel::{name}",
            "name": name,
            "qualified_name": f"nscad::kernel::{name}",
            "signature": sig,
            "kind": "CXXMethodDecl",
            "owner_type": "nscad::kernel::Geometry",
            "is_static_method": True,
            "file": "src/geometry/Geometry.cpp",
            "line": lno,
            "end_line": lno,
            "layer": "src",
            "is_definition": True,
        })

    _write(
        root / "wiki" / "_generated" / "codebase_index.json",
        json.dumps(
            {
                "source_commit": "abc1234",
                "files": [],
                "calls": [],
                "tolerance_refs": [],
                "functions": [
                    {
                        "key": "anon::ChordFrame::at",
                        "name": "at",
                        "qualified_name": "nscad::kernel::(anon)::ChordFrame::at",
                        "signature": "Point2D (double) const",
                        "kind": "CXXMethodDecl",
                        "owner_type": "nscad::kernel::(anon)::ChordFrame",
                        "is_static_method": False,
                        "internal_linkage": True,
                        "file": "src/geometry/Geometry.cpp",
                        "line": 2,
                        "end_line": 2,
                        "layer": "src",
                        "is_definition": True,
                    },
                    {
                        "key": "anon::chord_frame",
                        "name": "chord_frame",
                        "qualified_name": "nscad::kernel::(anon)::chord_frame",
                        "signature": "ChordFrame (Point2D, Point2D)",
                        "kind": "FunctionDecl",
                        "internal_linkage": True,
                        "file": "src/geometry/Geometry.cpp",
                        "line": 3,
                        "end_line": 3,
                        "layer": "src",
                        "is_definition": True,
                    },
                    *pub_entries,
                ],
            },
            indent=2,
        )
        + "\n",
    )
    _write(
        root / "actions" / "backlog.md",
        "# Backlog\n\n"
        "## Items\n\n"
        "### `mod-geometry` (`abc1234`)\n\n"
        "| ID | Kind | Target | Summary | Source | Status |\n"
        "|---|---|---|---|---|---|\n"
        "| `ACT-GEOMETRY-089` | `TEST_GAP` | `nscad/tests/input_gate/geometry_non_finite.cpp:1-8` | "
        "Add missing regression pins for tessellate_polyline, arc_segment_bounds, tessellate_bulge, "
        "intersect_line_circle, intersect_circle_circle and intersect_line_arc (negative and Inf tolerance, "
        "NaN/Inf/overflow inputs, and out-parameter preservation on failure). "
        "Owner decision (2026-12-27): pin remaining channels in geometry_non_finite.cpp and bulge_polyline_shapes.cpp. | "
        "[verdict.md](../audits/ga-tessellate-curves/abc1234/verdict.md#L1) | `APPROVED` |\n",
    )
    _write(
        root / "audits" / "ga-tessellate-curves" / "abc1234" / "verdict.md",
        "# Verdict - ga-tessellate-curves\n\n"
        "## Item 19 - Missing non-finite, bad-tolerance, overflow and preservation tests\n\n"
        "- No test drives tessellate_polyline with negative or Inf max_chord_error, "
        "arc_segment_bounds/tessellate_bulge with non-finite/overflow inputs, "
        "or intersect_line_circle, intersect_circle_circle, and intersect_line_arc "
        "with NaN, Inf, DBL_MAX overflow, and out-parameter preservation on failure.\n\n"
        "## Action Items\n\n"
        "| ID | Kind | Target | Summary | Source |\n"
        "|---|---|---|---|---|\n"
        "| `ACT-GEOMETRY-089` | `TEST_GAP` | `nscad/tests/input_gate/geometry_non_finite.cpp:1-8` | Pin remaining failure channels. | Item 19 |\n",
    )
    _write(
        root / "lessons.md",
        "---\n"
        "type: note\n"
        "title: \"Lessons\"\n"
        "source_commit: \"abc1234\"\n"
        "---\n\n"
        "### LES-POLICY-011 - Pin fixed contracts\n"
        "- **Category**: `TEST_HYGIENE`\n"
        "- **Applies To**: all\n"
        "- **Anti-Pattern**: Missing regression tests.\n"
        "- **Verified Rule**: Pin every failure channel.\n"
        "- **Principle**: Every failure channel needs a regression test.\n",
    )
    _write(root / "nscad" / "CMakeLists.txt", "cmake_minimum_required(VERSION 3.20)\n")
    _write(root / "nscad" / "include" / "nscad" / "geometry.hpp", "// geometry header\n")
    _write(
        root / "nscad" / "src" / "geometry" / "Geometry.cpp",
        "\n".join(geom_lines) + "\n",
    )
    # Pre-fix test files: intentionally leave the exact 11 channels unpinned:
    # - tessellate_polyline: negative tolerance, Inf tolerance (2)
    # - intersect_line_circle: Inf input (1)
    # - intersect_circle_circle: Inf input + overflow/NaN preservation in decision files (3)
    # - intersect_line_arc: NaN, Inf, overflow, overflow/NaN preservation (5)
    _write(
        root / "nscad" / "tests" / "geometry" / "bulge_polyline_shapes.cpp",
        "TEST_CASE(TessellatePolyline_InvalidInputsReturnEmpty) {\n"
        "    const double nan = std::numeric_limits<double>::quiet_NaN();\n"
        "    const double inf = std::numeric_limits<double>::infinity();\n"
        "    const double dmax = std::numeric_limits<double>::max();\n"
        "    const std::vector<Point2D> open{{0.0, 0.0}, {2.0, 0.0}};\n"
        "    ASSERT_TRUE(Geometry::tessellate_polyline(std::vector<Point2D>{{nan, 0.0}, {2.0, 0.0}}, std::vector<double>{1.0}, false, 0.01).empty());\n"
        "    ASSERT_TRUE(Geometry::tessellate_polyline(std::vector<Point2D>{{inf, 0.0}, {2.0, 0.0}}, std::vector<double>{1.0}, false, 0.01).empty());\n"
        "    ASSERT_TRUE(Geometry::tessellate_polyline(open, std::vector<double>{nan}, false, 0.01).empty());\n"
        "    ASSERT_TRUE(Geometry::tessellate_polyline(open, std::vector<double>{1.0}, false, 0.0).empty());\n"
        "    ASSERT_TRUE(Geometry::tessellate_polyline(open, std::vector<double>{1.0}, false, nan).empty());\n"
        "    ASSERT_TRUE(Geometry::tessellate_polyline(std::vector<Point2D>{{0.0, 0.0}, {dmax, 0.0}}, std::vector<double>{1.0}, false, 0.01).empty());\n"
        "    ASSERT_TRUE(Geometry::tessellate_bulge({nan, 0.0}, {2.0, 0.0}, 1.0, 0.01).empty());\n"
        "    ASSERT_TRUE(Geometry::tessellate_bulge({inf, 0.0}, {2.0, 0.0}, 1.0, 0.01).empty());\n"
        "    ASSERT_TRUE(Geometry::tessellate_bulge({0.0, 0.0}, {dmax, 0.0}, 1.0, 0.01).empty());\n"
        "    ASSERT_TRUE(Geometry::tessellate_bulge({0.0, 0.0}, {2.0, 0.0}, 1.0, -1.0).empty());\n"
        "    ASSERT_TRUE(Geometry::tessellate_bulge({0.0, 0.0}, {2.0, 0.0}, 1.0, 0.0).empty());\n"
        "    ASSERT_TRUE(Geometry::tessellate_bulge({0.0, 0.0}, {2.0, 0.0}, 1.0, nan).empty());\n"
        "    ASSERT_TRUE(Geometry::tessellate_bulge({0.0, 0.0}, {2.0, 0.0}, 1.0, inf).empty());\n"
        "    ASSERT_TRUE(Geometry::arc_segment_bounds({nan, 0.0}, {2.0, 0.0}, 1.0).empty());\n"
        "    ASSERT_TRUE(Geometry::arc_segment_bounds({inf, 0.0}, {2.0, 0.0}, 1.0).empty());\n"
        "    ASSERT_TRUE(Geometry::arc_segment_bounds({0.0, 0.0}, {dmax, 0.0}, 1.0).empty());\n"
        "    return true;\n"
        "}\n",
    )
    _write(
        root / "nscad" / "tests" / "geometry" / "intersect_circle_circle.cpp",
        "TEST_CASE(IntersectCircleCircle_PreserveOutputsOnFailure) {\n"
        "    const double dmax = std::numeric_limits<double>::max();\n"
        "    const double nan = std::numeric_limits<double>::quiet_NaN();\n"
        "    Point2D i1{7.0, 7.0}, i2{8.0, 8.0};\n"
        "    int count = 9;\n"
        "    ASSERT_FALSE(Geometry::intersect_circle_circle({0.0, 0.0}, dmax, {1.0, 0.0}, dmax, i1, i2, count));\n"
        "    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));\n"
        "    ASSERT_FALSE(Geometry::intersect_circle_circle({nan, 0.0}, 1.0, {1.0, 0.0}, 1.0, i1, i2, count));\n"
        "    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));\n"
        "    return true;\n"
        "}\n",
    )
    _write(
        root / "nscad" / "tests" / "input_gate" / "geometry_non_finite.cpp",
        "TEST_CASE(IntersectLineCircle_PreserveOutputsAliasAndReach) {\n"
        "    const double dmax = std::numeric_limits<double>::max();\n"
        "    Point2D i1{7.0, 7.0}, i2{8.0, 8.0};\n"
        "    int count = 9;\n"
        "    ASSERT_FALSE(Geometry::intersect_line_circle({NaN, 0.0}, {2.0, 0.0}, {0.0, 0.0}, 1.0, i1, i2, count));\n"
        "    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));\n"
        "    ASSERT_FALSE(Geometry::intersect_line_circle({-dmax, 0.0}, {dmax, 0.0}, {0.0, 0.0}, 1.0, i1, i2, count));\n"
        "    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));\n"
        "    ASSERT_FALSE(Geometry::intersect_line_circle({-2.0, 0.0}, {2.0, 0.0}, {0.0, 0.0}, 1.0, i1, i1, count));\n"
        "    return true;\n"
        "}\n\n"
        "TEST_CASE(IntersectCircleCircle_AliasRejected) {\n"
        "    Point2D alias{7.0, 7.0};\n"
        "    int count = 9;\n"
        "    ASSERT_FALSE(Geometry::intersect_circle_circle({0.0, 0.0}, 1.0, {1.0, 0.0}, 1.0, alias, alias, count));\n"
        "    return true;\n"
        "}\n\n"
        "TEST_CASE(IntersectLineArc_AliasRejected) {\n"
        "    Point2D alias{7.0, 7.0};\n"
        "    int count = 9;\n"
        "    ASSERT_FALSE(Geometry::intersect_line_arc({-2.0, -0.5}, {2.0, -0.5}, {0.0, 0.0}, 1.0, 1.5, 0.0, alias, alias, count));\n"
        "    return true;\n"
        "}\n",
    )

    subprocess.run(["git", "init", "-q"], cwd=root, check=True)
    subprocess.run(["git", "config", "user.email", "test@example.com"], cwd=root, check=True)
    subprocess.run(["git", "config", "user.name", "Test User"], cwd=root, check=True)
    subprocess.run(["git", "add", "."], cwd=root, check=True)
    subprocess.run(["git", "commit", "-q", "-m", "frozen pre-fix base"], cwd=root, check=True)
    head_sha = subprocess.check_output(
        ["git", "rev-parse", "--short=7", "HEAD"], cwd=root, text=True
    ).strip()
    return root, head_sha


class TestGapPrepInventoryTests(unittest.TestCase):
    def test_frozen_pre_fix_test_gap_inventory_reports_real_remaining_gaps(self):
        with tempfile.TemporaryDirectory() as td:
            sim_root, _ = _make_frozen_test_gap_repo(Path(td))
            data = plan_prep.build_prep(
                sim_root,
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
            self.assertEqual(len(tgi["remaining_gaps"]), 11, tgi["remaining_gaps"])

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
            sim_root, _ = _make_frozen_test_gap_repo(Path(td))
            pdir = Path(td) / "plan"
            pdir.mkdir()
            ctx = evc.Ctx(sim_root, pdir, base_commit=None)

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
                "| `ACT-GEOMETRY-089` | `TEST_GAP` | `nscad/tests/input_gate/geometry_non_finite.cpp:1-8` | Yes | Partial pin. |\n\n"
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
                "| `ACT-GEOMETRY-089` | `TEST_GAP` | `nscad/tests/input_gate/geometry_non_finite.cpp:1-8` | Yes | Close all 11 gaps. |\n\n"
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
            sim_root, head_sha = _make_frozen_test_gap_repo(Path(td))
            pdir = sim_root / "actions" / "plan-ga-tessellate-curves-3-history"
            pdir.mkdir(parents=True)
            plan_path = sim_root / "actions" / "plan-ga-tessellate-curves-3.md"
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
                "| `ACT-GEOMETRY-089` | `TEST_GAP` | `nscad/tests/input_gate/geometry_non_finite.cpp:1-8` | Yes | Forged NO-OP. |\n\n"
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
            ctx = evc.Ctx(sim_root, pdir, base_commit=head_sha)
            ok, msg = plan_schema.allows_noop_test_gap(ctx, forged_plan, plan_path.name)
            self.assertFalse(ok)
            self.assertIn("live test inventory still reports", msg)

            # sim_root/nscad/ is a clean git tree, so apply_approved_plan reaches allows_noop_test_gap directly
            with self.assertRaises(apply_plan_q5.Refused) as ref_ctx:
                apply_plan_q5.apply_approved_plan(sim_root, plan_path)
            self.assertIn("live test inventory still reports", str(ref_ctx.exception))

            # Checkpoint 1 on the clean frozen repo must ALSO refuse to skip on forged allow_noop: true
            orch = object.__new__(run_unit.Orchestrator)
            orch.root = sim_root
            orch.unit_id = "ga-tessellate-curves"
            orch.batch = 3
            orch.dry_run = True
            orch.state = run_unit.StateStore(Path(td) / "state.json")
            orch.state.batch_dict(3)["pre_phase4_commit"] = head_sha
            orch._capture_checkpoint = lambda pathspec=None: {"head": head_sha, "files": [], "sha256": {}}
            with self.assertRaises(run_unit.HumanStop):
                orch.step_checkpoint1()
            self.assertFalse(orch.state.batch_dict(3).get("checkpoint1", {}).get("noop"))

    def test_live_repo_test_gap_inventory_invariant(self):
        """Live ROOT test asserts ONLY state-independent invariants (never transient pre/post-fix counts)."""
        tgi = plan_prep.compute_live_test_gap_inventory(
            ROOT, "ga-tessellate-curves", ["ACT-GEOMETRY-089"]
        )
        gaps = tgi.get("remaining_gaps")
        self.assertIsInstance(gaps, list)
        self.assertEqual(tgi["allow_noop"], len(gaps) == 0)
        live_files = [tf["file"] for tf in tgi.get("live_test_files", [])]
        self.assertTrue(live_files)
        self.assertTrue(all(f.startswith("nscad/tests/") for f in live_files))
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
        self.assertNotIn("at", scoped_names)
        self.assertNotIn("chord_frame", scoped_names)
        for fn in scoped:
            self.assertEqual(fn.get("kind"), "CXXMethodDecl", fn)
            self.assertTrue(fn.get("owner_type"), fn)
            self.assertIsInstance(fn.get("is_static_method"), bool, fn)

    def test_no_test_gap_gate_pins_transient_live_root_gap_counts(self):
        """System guard: no test in scripts/tests/ may assert transient TEST_GAP gap counts on live ROOT."""
        tg_callees = {
            "build_prep",
            "compute_live_test_gap_inventory",
            "allows_noop_test_gap",
            "validate_test_gap_closure",
            "apply_approved_plan",
        }
        violations: list[str] = []
        for path in sorted((ROOT / "scripts" / "tests").glob("test_*.py")):
            src = path.read_text(encoding="utf-8")
            tree = ast.parse(src, filename=str(path))
            for node in ast.walk(tree):
                if not isinstance(node, ast.FunctionDef) or not node.name.startswith("test_"):
                    continue
                if node.name == "test_no_test_gap_gate_pins_transient_live_root_gap_counts":
                    continue
                calls_tg_on_live_root = False
                for sub in ast.walk(node):
                    if not isinstance(sub, ast.Call):
                        continue
                    fn_name = (
                        sub.func.attr
                        if isinstance(sub.func, ast.Attribute)
                        else (sub.func.id if isinstance(sub.func, ast.Name) else "")
                    )
                    if fn_name in tg_callees or fn_name == "Ctx":
                        if any(isinstance(a, ast.Name) and a.id == "ROOT" for a in sub.args):
                            if fn_name in tg_callees:
                                calls_tg_on_live_root = True
                            else:
                                # Ctx(ROOT, ...) paired with a TEST_GAP gate call in the same test
                                seg_txt = ast.get_source_segment(src, node) or ""
                                if any(c in seg_txt for c in ("allows_noop_test_gap", "validate_test_gap_closure")):
                                    calls_tg_on_live_root = True
                if not calls_tg_on_live_root:
                    continue
                fn_src = ast.get_source_segment(src, node) or ""
                for pat in (
                    "assertFalse(tgi[\"allow_noop\"]",
                    "assertTrue(tgi[\"allow_noop\"]",
                    "assertFalse(tgi['allow_noop']",
                    "assertTrue(tgi['allow_noop']",
                    "still has ",
                    "live test inventory still reports",
                    "len(tgi[\"remaining_gaps\"])",
                    "len(tgi['remaining_gaps'])",
                    "len(tgi.get(\"remaining_gaps\"",
                    "len(tgi.get('remaining_gaps'",
                ):
                    if pat in fn_src:
                        violations.append(f"{path.name}:{node.lineno} {node.name} pins {pat!r} on live ROOT")
                if "remaining_gaps" in fn_src and (
                    "== 11" in fn_src or "== 9" in fn_src or "assertEqual(len(" in fn_src
                ):
                    if "len(gaps) == 0" not in fn_src:
                        violations.append(
                            f"{path.name}:{node.lineno} {node.name} pins a remaining_gaps count on live ROOT"
                        )
        self.assertEqual(violations, [], "\n".join(violations))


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
                "- `nscad/tests/geometry/intersect_circle_circle.cpp`: unaffected. DBL_MAX/NaN preserve seeds (`73-90`) and finite unit pair stays two hits `(0.5,0.866025)` and `(0.5,-0.866025)` (`95-100`). EV:SOURCE nscad/tests/geometry/intersect_circle_circle.cpp:73-100\n"
                "- `nscad/tests/geometry/intersect_line_circle.cpp`: unaffected. Short line through small circle radius `0.001` stays two hits `(-0.001,0)` and `(0.001,0)`. EV:SOURCE nscad/tests/geometry/intersect_line_circle.cpp:21-26\n"
                "- `nscad/tests/geometry/bulge_arc_math.cpp`: unaffected. Closed square with empty bulges stays 4 points. EV:SOURCE nscad/tests/geometry/bulge_arc_math.cpp:281-282\n"
                "- `nscad/tests/geometry/bulge_polyline_shapes.cpp`: unaffected. Finite square stays 4 points, short-chord Degenerate stays 2 points, closed semicircle stays 15 points. EV:SOURCE nscad/tests/geometry/bulge_polyline_shapes.cpp:281-287\n"
                "- `nscad/tests/geometry/arc_ccw_angle_order.cpp`: unaffected. Line-arc intersection stays two hits. EV:SOURCE nscad/tests/geometry/arc_ccw_angle_order.cpp:51-52\n"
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
