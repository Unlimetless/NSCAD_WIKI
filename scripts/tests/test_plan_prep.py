#!/usr/bin/env python3
"""Unit tests for scripts/plan_prep.py.

All outputs go strictly into tempfile.TemporaryDirectory(); nscad/ and
/tmp/nscad-plan/ga-angle-clip-offset-1/ are never modified.
"""

from __future__ import annotations

import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
SCRIPT = ROOT / "scripts" / "plan_prep.py"

sys.path.insert(0, str(ROOT / "scripts"))
import nscad_wiki_lib as lib  # noqa: E402
import plan_prep  # noqa: E402


def run_cli(*args: str) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        [sys.executable, str(SCRIPT), *args],
        cwd=str(ROOT),
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
    )


def make_synthetic_repo(base: Path, lesson_category: str, sweep_line: str = "Search: `grep -rn 'foo_bar' nscad/src`.") -> None:
    (base / "audits" / "units.json").parent.mkdir(parents=True, exist_ok=True)
    (base / "actions").mkdir(parents=True, exist_ok=True)
    (base / "wiki" / "_generated").mkdir(parents=True, exist_ok=True)
    (base / "audits" / "demo" / "abc1234").mkdir(parents=True, exist_ok=True)
    (base / "nscad" / "src").mkdir(parents=True, exist_ok=True)
    (base / "nscad" / "include").mkdir(parents=True, exist_ok=True)
    (base / "nscad" / "tests").mkdir(parents=True, exist_ok=True)

    (base / "nscad" / "src" / "demo.cpp").write_text(
        "int foo_bar(int x) {\n    return x;\n}\n", encoding="utf-8"
    )
    (base / "nscad" / "tests" / "test_demo.cpp").write_text(
        "int t() {\n    return foo_bar(1);\n}\n", encoding="utf-8"
    )
    (base / "audits" / "units.json").write_text(
        json.dumps({
            "vertical_units": [{
                "id": "demo",
                "archive_dir": "audits/demo",
                "card": "wiki/sources/mod-demo.md",
                "status": "PENDING",
                "files": ["nscad/src/demo.cpp"],
            }],
            "horizontal_units": [],
        }),
        encoding="utf-8",
    )
    (base / "actions" / "backlog.md").write_text(
        "\n".join([
            "# Backlog",
            "",
            "## Summary",
            "",
            "| Module | Source Commit | DEFECT | DESIGN_DECISION | TEST_GAP | Card | Verdict |",
            "|---|---|---|---|---|---|---|",
            "| `mod-demo` | `abc1234` | 1 | 0 | 0 | [mod-demo.md](../wiki/sources/mod-demo.md) | [verdict.md](../audits/demo/abc1234/verdict.md) |",
            "",
            "## Items",
            "",
            "### `mod-demo` (`abc1234`)",
            "",
            "| ID | Kind | Target | Summary | Source | Status |",
            "|---|---|---|---|---|---|",
            "| `ACT-DEMO-001` | `DEFECT` | `nscad/src/demo.cpp:1` | fix foo_bar | [verdict.md](../audits/demo/abc1234/verdict.md#L1) (item 1) | `APPROVED` |",
            "",
        ]),
        encoding="utf-8",
    )
    (base / "audits" / "demo" / "abc1234" / "verdict.md").write_text(
        "\n".join([
            "# Verdict: demo",
            "",
            "## Item 1 - foo_bar bug",
            "",
            "**Verdict:** DEFECT",
            "",
            "See LES-DEMO-001.",
            "",
            "## Action Items",
            "",
            "| ID | Kind | Target | Summary | Source |",
            "|---|---|---|---|---|",
            "| ACT-DEMO-001 | DEFECT | nscad/src/demo.cpp:1 | fix foo_bar | Item 1 |",
            "",
        ]),
        encoding="utf-8",
    )
    (base / "wiki" / "_generated" / "codebase_index.json").write_text(
        json.dumps({
            "files": [{"path": "src/demo.cpp"}],
            "functions": [{
                "key": "src/demo.cpp::foo_bar|int(int)",
                "name": "foo_bar",
                "qualified_name": "foo_bar",
                "signature": "int (int)",
                "kind": "FunctionDecl",
                "layer": "src",
                "file": "src/demo.cpp",
                "line": 1,
                "is_definition": True,
                "module": "demo",
                "callers": [],
                "callees": [],
                "transitive_callers": [],
                "affected_modules": [],
                "direct_tests": [],
                "transitive_tests": [],
            }],
            "policy_constants": [],
            "tolerance_usage": {},
            "tolerance_helper_usage": {},
        }),
        encoding="utf-8",
    )
    (base / "lessons.md").write_text(
        "\n".join([
            "# Lessons",
            "",
            "### LES-DEMO-001 - Demo lesson",
            "",
            f"- **Category**: `{lesson_category}`",
            f"- **Sweep**: {sweep_line}",
            "",
        ]),
        encoding="utf-8",
    )


class PlanPrepTests(unittest.TestCase):
    def test_live_ga_angle_clip_offset_batch1(self) -> None:
        with tempfile.TemporaryDirectory() as td1, tempfile.TemporaryDirectory() as td2:
            r1 = run_cli("--unit", "ga-angle-clip-offset", "--batch", "1", "--out-dir", td1)
            self.assertEqual(r1.returncode, 0, msg=r1.stderr)
            r2 = run_cli("--unit", "ga-angle-clip-offset", "--batch", "1", "--out-dir", td2)
            self.assertEqual(r2.returncode, 0, msg=r2.stderr)

            j1 = (Path(td1) / "plan-prep.json").read_bytes()
            j2 = (Path(td2) / "plan-prep.json").read_bytes()
            m1 = (Path(td1) / "plan-prep.md").read_bytes()
            m2 = (Path(td2) / "plan-prep.md").read_bytes()

            # Determinism and pure ASCII
            self.assertEqual(j1, j2)
            self.assertEqual(m1, m2)
            self.assertEqual(lib.ascii_problems(j1, "plan-prep.json"), [])
            self.assertEqual(lib.ascii_problems(m1, "plan-prep.md"), [])

            data = json.loads(j1.decode("utf-8"))
            self.assertEqual(
                data["batch_act_ids"],
                [
                    "ACT-GEOMETRY-044",
                    "ACT-GEOMETRY-045",
                    "ACT-GEOMETRY-046",
                    "ACT-GEOMETRY-047",
                    "ACT-GEOMETRY-051",
                ],
            )
            self.assertEqual(
                data["later_batches"],
                [{
                    "batch": 2,
                    "act_ids": [
                        "ACT-GEOMETRY-048",
                        "ACT-GEOMETRY-049",
                        "ACT-GEOMETRY-050",
                        "ACT-GEOMETRY-053",
                    ],
                }],
            )

            # Changed functions: ONLY the 3 functions touched by Batch 1
            changed_names = [f["name"] for f in data["changed_functions"]]
            self.assertEqual(
                sorted(changed_names),
                ["clip_line_to_box", "extend_segment", "normalize_angle"],
            )

            # ACT-GEOMETRY-047 -> Item 5 -> LES-GEOMETRY-008
            by_act = {bi["id"]: bi for bi in data["batch_items"]}
            self.assertEqual([x["number"] for x in by_act["ACT-GEOMETRY-047"]["verdict_items"]], [5])
            self.assertIn("LES-GEOMETRY-008", by_act["ACT-GEOMETRY-047"]["verdict_items"][0]["les_ids"])
            self.assertEqual([x["number"] for x in by_act["ACT-GEOMETRY-051"]["verdict_items"]], [7])

            sweep_ids = {rec["id"] for rec in data["sweep_lessons"]}
            ref_ids = {rec["id"] for rec in data["reference_lessons"]}
            self.assertIn("LES-MATH-001", sweep_ids)
            self.assertIn("LES-GEOMETRY-007", sweep_ids)
            self.assertIn("LES-GEOMETRY-008", sweep_ids)
            self.assertIn("LES-MATH-009", ref_ids)
            self.assertNotIn("LES-MATH-009", sweep_ids)

            # Deduplicated verdict hits: 168 raw -> 160 unique (file, line)
            vhits = data["verdict_hits"]
            locs = [(h["file"], h["line"]) for h in vhits]
            self.assertEqual(len(vhits), 160)
            self.assertEqual(len(locs), len(set(locs)))
            for h in vhits:
                self.assertEqual(h["source"], h["sources"][0])
                self.assertEqual(h["sources"], sorted(set(h["sources"])))
                self.assertGreaterEqual(len(h["commands"]), 1)
                self.assertEqual(h["commands"], sorted(set(h["commands"])))

            # Known overlapping site keeps both sources and commands in one entry
            overlap_hits = [
                h for h in vhits
                if h["file"] == "nscad/src/internal/angle_reduce.hpp" and h["line"] == 33
            ]
            self.assertEqual(len(overlap_hits), 1)
            self.assertIn("LES-MATH-001", overlap_hits[0]["sources"])
            self.assertIn("helper:detail::reduce_large_angle", overlap_hits[0]["sources"])
            self.assertGreaterEqual(len(overlap_hits[0]["commands"]), 2)

            # Slim markdown summary (compact, pure ASCII, references plan-prep.json)
            md_text = m1.decode("utf-8")
            self.assertLess(len(m1), 15_000)
            self.assertIn("Total unique `(file, line)` verdict hits:** 160", md_text)
            self.assertIn("| Source | Unique Hits |", md_text)
            self.assertIn("plan-prep.json", md_text)
            self.assertNotIn("| Source | Location | Owning Unit |", md_text)

            # Sweep commands always scan nscad/tests too
            les1_hits_in_tests = [
                h for h in vhits
                if "LES-MATH-001" in h["sources"] and h["file"].startswith("nscad/tests/")
            ]
            self.assertTrue(les1_hits_in_tests, "expected LES-MATH-001 hits under nscad/tests/")

            # Existing tests ALWAYS ON even though LES-POLICY-011 is absent from Batch 1 items
            self.assertNotIn("LES-POLICY-011", sweep_ids | ref_ids)
            test_files = {t["file"] for t in data["existing_tests"]["files"]}
            self.assertIn("nscad/tests/geometry/trim_span.cpp", test_files)
            self.assertIn("nscad/tests/geometry/block_transform_shapes.cpp", test_files)
            self.assertIn("nscad/tests/geometry/normalize_angle_range.cpp", test_files)

            # Policy constants: summary count ONLY (NOT in verdict_hits)
            consts = {c["name"]: c for c in data["policy_constants"]}
            self.assertIn("GEOMETRIC_EPS", consts)
            self.assertEqual(consts["GEOMETRIC_EPS"]["tolerance_refs_count"], 158)
            self.assertGreater(consts["GEOMETRIC_EPS"]["test_grep_count"], 0)
            self.assertFalse(
                any("GEOMETRIC_EPS" in s for h in vhits for s in h["sources"]),
                "policy constants must not be dumped into verdict_hits",
            )

            # Helper symbol policy::is_zero IS in verdict_hits (line-level, not grouped)
            is_zero_locs = {
                f"{h['file']}:{h['line']}"
                for h in vhits
                if "helper:policy::is_zero" in h["sources"]
            }
            self.assertIn("nscad/src/geometry/Geometry.cpp:324", is_zero_locs)
            self.assertIn("nscad/src/database/DatabaseValidation.cpp:618", is_zero_locs)
            self.assertIn("nscad/src/geometry/Entity.cpp:181", is_zero_locs)
            self.assertIn("nscad/src/edit/Grip.cpp:410", is_zero_locs)
            self.assertIn("nscad/src/edit/Grip.cpp:417", is_zero_locs)

            # Lesson sweep strips comments/strings while keeping real code hits
            les8_locs = {
                f"{h['file']}:{h['line']}"
                for h in vhits
                if "LES-GEOMETRY-008" in h["sources"]
            }
            self.assertNotIn("nscad/include/nscad/geometry.hpp:499", les8_locs)
            self.assertNotIn("nscad/src/geometry/Geometry.cpp:633", les8_locs)
            self.assertIn("nscad/src/geometry/Geometry.cpp:327", les8_locs)

            # Owning unit disambiguation for scoped Geometry.cpp functions
            units = lib.load_units(ROOT)
            index_data = json.loads((ROOT / "wiki" / "_generated" / "codebase_index.json").read_text(encoding="utf-8"))
            self.assertEqual(
                plan_prep.owning_unit_for("nscad/src/geometry/Geometry.cpp", 52, units, index_data)["unit"],
                "ga-tessellate-curves",
            )
            self.assertEqual(
                plan_prep.owning_unit_for("nscad/src/geometry/Geometry.cpp", 85, units, index_data)["unit"],
                "ga-distance-intersect",
            )

            # Undocumented contracts: batch required Items 5 and 7; related CORRECT Items 4 and 6
            req_nums = {u["item"] for u in data["undocumented_contracts"]["batch_items"]}
            rel_nums = {u["item"] for u in data["undocumented_contracts"]["related_correct_items"]}
            self.assertTrue({5, 7}.issubset(req_nums))
            self.assertTrue({4, 6}.issubset(rel_nums))

    def test_unknown_lesson_category_refused(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            repo = Path(td) / "repo"
            out = Path(td) / "out"
            make_synthetic_repo(repo, "NOT_A_REAL_CATEGORY")
            res = run_cli("--unit", "demo", "--batch", "1", "--root", str(repo), "--out-dir", str(out))
            self.assertEqual(res.returncode, 1, msg=res.stderr)
            self.assertIn("unknown Category", res.stderr)

    def test_header_hygiene_excluded_from_sweep(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            repo = Path(td) / "repo"
            out = Path(td) / "out"
            make_synthetic_repo(repo, "HEADER_HYGIENE")
            res = run_cli("--unit", "demo", "--batch", "1", "--root", str(repo), "--out-dir", str(out))
            self.assertEqual(res.returncode, 0, msg=res.stderr)
            data = json.loads((out / "plan-prep.json").read_text(encoding="utf-8"))
            self.assertEqual(data["sweep_lessons"], [])
            self.assertEqual([r["id"] for r in data["reference_lessons"]], ["LES-DEMO-001"])
            self.assertEqual(data["verdict_hits"], [])

    def test_scan_grep_spec_strips_comments_and_strings(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            src = root / "nscad" / "src"
            src.mkdir(parents=True)
            (src / "sample.cpp").write_text(
                "\n".join([
                    "// x / len in line comment",
                    "/* block comment",
                    "   x / len inside block comment */",
                    'const char* msg = "x / len in string";',
                    "double a = x / len; // keep code line with comment",
                    "double b = y / len;",
                ]) + "\n",
                encoding="utf-8",
            )
            spec = {
                "original_cmd": "grep -rnE '/ *(len|length)( |;|\\))' nscad/src nscad/include nscad/tests",
                "pattern": r"/ *(len|length)( |;|\))",
                "fixed": False,
                "ere": True,
                "icase": False,
            }
            hits = plan_prep.scan_grep_spec(root, spec)
            self.assertEqual([(h["file"], h["line"]) for h in hits], [
                ("nscad/src/sample.cpp", 5),
                ("nscad/src/sample.cpp", 6),
            ])
            self.assertIn("// keep code line with comment", hits[0]["snippet"])

    def test_deduplicate_verdict_hits_merges_sources_and_commands(self) -> None:
        raw = [
            {
                "source": "LES-B",
                "command": "grep -n B nscad/src",
                "file": "nscad/src/a.cpp",
                "line": 10,
                "owning_unit": {"unit": "unknown", "status": "UNKNOWN"},
                "existing_open_acts": ["ACT-A-002"],
                "snippet": "foo();",
            },
            {
                "source": "LES-A",
                "command": "grep -n A nscad/src",
                "file": "nscad/src/a.cpp",
                "line": 10,
                "owning_unit": {"unit": "demo", "status": "PENDING"},
                "existing_open_acts": ["ACT-A-001", "ACT-A-002"],
                "snippet": "foo();",
            },
            {
                "source": "LES-C",
                "command": "grep -n C nscad/src",
                "file": "nscad/src/b.cpp",
                "line": 3,
                "owning_unit": {"unit": "demo", "status": "PENDING"},
                "existing_open_acts": [],
                "snippet": "bar();",
            },
        ]
        deduped = plan_prep.deduplicate_verdict_hits(raw)
        self.assertEqual([(h["file"], h["line"]) for h in deduped], [
            ("nscad/src/a.cpp", 10),
            ("nscad/src/b.cpp", 3),
        ])
        first = deduped[0]
        self.assertEqual(first["source"], "LES-A")
        self.assertEqual(first["sources"], ["LES-A", "LES-B"])
        self.assertEqual(first["command"], "grep -n A nscad/src")
        self.assertEqual(first["commands"], ["grep -n A nscad/src", "grep -n B nscad/src"])
        self.assertEqual(first["existing_open_acts"], ["ACT-A-001", "ACT-A-002"])
        self.assertEqual(first["owning_unit"], {"unit": "demo", "status": "PENDING"})

    def test_freeze_adds_round1_extra_sweeps_and_sets_frozen_schema(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            repo = Path(td) / "repo"
            out = Path(td) / "out"
            make_synthetic_repo(repo, "API_CONTRACT")
            (repo / "nscad" / "src" / "extra.cpp").write_text(
                "\n".join([
                    "// c1 / c2 comment ignored",
                    "double q = c1 / c2;",
                    "double r = a / b;",
                ]) + "\n",
                encoding="utf-8",
            )
            r1 = run_cli("--unit", "demo", "--batch", "1", "--root", str(repo), "--out-dir", str(out))
            self.assertEqual(r1.returncode, 0, msg=r1.stderr)
            review = out / "plan-review-v1.md"
            review.write_text(
                "\n".join([
                    "VERDICT: REVISE",
                    "PLAN-FILE: plan-v1.md",
                    "PLAN-SHA256: " + "0" * 64,
                    "",
                    "## Additional Sweep Commands",
                    "",
                    "- `grep -rnE 'c1 / c2' nscad/src nscad/include nscad/tests`",
                    "- `grep -rnE 'int foo_bar' nscad/src nscad/include nscad/tests`",
                    "",
                    "- ROUND1-SWEEP: `grep -rnE 'a / b' nscad/src nscad/include nscad/tests`",
                ]) + "\n",
                encoding="utf-8",
            )
            rf = run_cli(
                "--freeze",
                "--prep", str(out / "plan-prep.json"),
                "--review", str(review),
                "--root", str(repo),
                "--out-dir", str(out),
            )
            self.assertEqual(rf.returncode, 0, msg=rf.stderr)
            fj = (out / "plan-prep-frozen.json").read_bytes()
            fm = (out / "plan-prep-frozen.md").read_bytes()
            self.assertEqual(lib.ascii_problems(fj, "plan-prep-frozen.json"), [])
            self.assertEqual(lib.ascii_problems(fm, "plan-prep-frozen.md"), [])
            frozen = json.loads(fj.decode("utf-8"))
            self.assertEqual(frozen["schema"], "plan-prep-frozen-v1")
            self.assertEqual(frozen["frozen_from_review"], "plan-review-v1.md")
            self.assertEqual(frozen["round1_extra_hits_count"], 2)
            self.assertGreaterEqual(frozen["round1_merged_hits_count"], 1)

            vhits = frozen["verdict_hits"]
            locs = [(h["file"], h["line"]) for h in vhits]
            self.assertEqual(len(locs), len(set(locs)))

            demo_hit = next(h for h in vhits if h["file"] == "nscad/src/demo.cpp" and h["line"] == 1)
            self.assertIn("LES-DEMO-001", demo_hit["sources"])
            self.assertIn("round1-review", demo_hit["sources"])
            self.assertGreaterEqual(len(demo_hit["commands"]), 2)

            r1_new_locs = sorted(
                f"{h['file']}:{h['line']}"
                for h in vhits
                if h["sources"] == ["round1-review"]
            )
            self.assertEqual(r1_new_locs, ["nscad/src/extra.cpp:2", "nscad/src/extra.cpp:3"])
            fm_text = fm.decode("utf-8")
            self.assertIn("## Round 1 Frozen Sweep Additions", fm_text)
            self.assertIn("Added new unique verdict hits:** 2", fm_text)
            self.assertIn("Merged into existing verdict hits:**", fm_text)
            self.assertIn("plan-prep-frozen.json", fm_text)
            self.assertLess(len(fm), 15_000)

    def test_cli_validation(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            r_bad_unit = run_cli("--unit", "BAD UNIT!", "--batch", "1", "--out-dir", td)
            self.assertEqual(r_bad_unit.returncode, 2)
            r_bad_batch = run_cli("--unit", "ga-angle-clip-offset", "--batch", "0", "--out-dir", td)
            self.assertEqual(r_bad_batch.returncode, 2)


if __name__ == "__main__":
    unittest.main()
