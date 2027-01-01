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
    def test_bre_to_ere_and_all_live_lessons_compile(self) -> None:
        self.assertEqual(plan_prep.bre_to_ere(r"\.expand("), r"\.expand\(")
        self.assertEqual(plan_prep.bre_to_ere(r"assert("), r"assert\(")
        self.assertEqual(plan_prep.bre_to_ere(r"a\|b"), r"a|b")
        self.assertEqual(plan_prep.bre_to_ere(r"\(foo\)\+"), r"(foo)+")
        lessons_path = ROOT / "lessons.md"
        if lessons_path.is_file():
            records = plan_prep.parse_lessons(lib.read_text(lessons_path))
            for lid, rec in records.items():
                for sp in plan_prep.extract_grep_specs(rec["sweep"]):
                    with self.subTest(lesson=lid, pat=sp["pattern"]):
                        rx = plan_prep.compile_grep_spec(sp)
                        self.assertIsNotNone(rx)

    def test_live_ga_angle_clip_offset_batch1(self) -> None:
        b1_ids = "ACT-GEOMETRY-044,ACT-GEOMETRY-045,ACT-GEOMETRY-046,ACT-GEOMETRY-047,ACT-GEOMETRY-051"
        with tempfile.TemporaryDirectory() as td1, tempfile.TemporaryDirectory() as td2, tempfile.TemporaryDirectory() as td_draft:
            r1 = run_cli(
                "--unit", "ga-angle-clip-offset", "--batch", "1",
                "--act-ids", b1_ids,
                "--out-dir", td1, "--draft-dir", td_draft,
            )
            self.assertEqual(r1.returncode, 0, msg=r1.stderr)
            r2 = run_cli(
                "--unit", "ga-angle-clip-offset", "--batch", "1",
                "--act-ids", b1_ids,
                "--out-dir", td2,
            )
            self.assertEqual(r2.returncode, 0, msg=r2.stderr)

            # --draft-dir inside --out-dir must be refused
            r_bad_draft = run_cli(
                "--unit", "ga-angle-clip-offset", "--batch", "1",
                "--act-ids", b1_ids,
                "--out-dir", td1, "--draft-dir", str(Path(td1) / "sub"),
            )
            self.assertEqual(r_bad_draft.returncode, 2)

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

            # Deduplicated verdict hits: unique (file, line), sorted sources and commands
            vhits = data["verdict_hits"]
            locs = [(h["file"], h["line"]) for h in vhits]
            self.assertGreater(len(vhits), 100)
            self.assertEqual(len(locs), len(set(locs)))
            for h in vhits:
                self.assertEqual(h["source"], h["sources"][0])
                self.assertEqual(h["sources"], sorted(set(h["sources"])))
                self.assertGreaterEqual(len(h["commands"]), 1)
                self.assertEqual(h["commands"], sorted(set(h["commands"])))

            # Known overlapping site keeps both sources and commands in one entry
            overlap_hits = [
                h for h in vhits
                if h["file"] == "nscad/src/internal/angle_reduce.hpp"
                and "LES-MATH-001" in h["sources"]
                and "helper:detail::reduce_large_angle" in h["sources"]
            ]
            self.assertGreaterEqual(len(overlap_hits), 1)
            self.assertGreaterEqual(len(overlap_hits[0]["commands"]), 2)

            # Enriched context-bundle markdown (pure ASCII, self-contained, references plan-prep.json)
            md_text = m1.decode("utf-8")
            self.assertLess(len(m1), 75_000)
            self.assertIn("## Batch Verdict Item Texts", md_text)
            self.assertIn("### Compact Verdict Hit List", md_text)
            self.assertIn("**Verified Rule:**", md_text)
            self.assertIn(f"Total unique `(file, line)` verdict hits:** {len(vhits)}", md_text)
            self.assertIn("| Source | Unique Hits |", md_text)
            self.assertIn("plan-prep.json", md_text)

            # Sweep commands always scan nscad/tests too
            les1_hits_in_tests = [
                h for h in vhits
                if "LES-MATH-001" in h["sources"] and h["file"].startswith("nscad/tests/")
            ]
            self.assertTrue(les1_hits_in_tests, "expected LES-MATH-001 hits under nscad/tests/")

            # Existing tests ALWAYS ON + 3 narrow FrozenBits transitive pin files
            self.assertNotIn("LES-POLICY-011", sweep_ids | ref_ids)
            test_files = {t["file"] for t in data["existing_tests"]["files"]}
            self.assertIn("nscad/tests/geometry/trim_span.cpp", test_files)
            self.assertIn("nscad/tests/geometry/block_transform_shapes.cpp", test_files)
            self.assertIn("nscad/tests/geometry/normalize_angle_range.cpp", test_files)
            self.assertIn("nscad/tests/test_math_migration_annotation.cpp", test_files)
            self.assertIn("nscad/tests/test_math_migration_edit.cpp", test_files)
            self.assertIn("nscad/tests/test_math_migration_geometry.cpp", test_files)
            origins = {t["file"]: t["origin"] for t in data["existing_tests"]["files"]}
            self.assertEqual(origins["nscad/tests/test_math_migration_annotation.cpp"], "transitive FrozenBits pin")
            self.assertEqual(origins["nscad/tests/test_math_migration_edit.cpp"], "transitive FrozenBits pin")
            self.assertEqual(origins["nscad/tests/test_math_migration_geometry.cpp"], "transitive FrozenBits pin")

            # Draft files written strictly to --draft-dir (never inside --out-dir)
            self.assertFalse((Path(td1) / "verdicts-draft.json").exists())
            self.assertFalse((Path(td1) / "plan-skeleton.md").exists())
            vd_path = Path(td_draft) / "verdicts-draft.json"
            sk_path = Path(td_draft) / "plan-skeleton.md"
            self.assertTrue(vd_path.is_file())
            self.assertTrue(sk_path.is_file())
            self.assertEqual(lib.ascii_problems(vd_path.read_bytes(), "verdicts-draft.json"), [])
            self.assertEqual(lib.ascii_problems(sk_path.read_bytes(), "plan-skeleton.md"), [])

            vd = json.loads(vd_path.read_text(encoding="utf-8"))
            self.assertEqual(vd["schema"], "plan-verdicts-v1")
            self.assertEqual(len(vd["entries"]), len(vhits))
            by_file: dict[str, set[str]] = {}
            for e in vd["entries"]:
                by_file.setdefault(e["file"], set()).add(e["verdict"])
            # Shared headers, direct callers, current unit, verdict-cited files, and existing/pin tests stay TODO
            for todo_file in (
                "nscad/include/nscad/geometry.hpp",
                "nscad/include/nscad/policy.hpp",
                "nscad/src/internal/angle_reduce.hpp",
                "nscad/src/geometry/Geometry.cpp",
                "nscad/src/geometry/Bounds.cpp",
                "nscad/src/geometry/Point.cpp",
                "nscad/tests/geometry/geometry_primitives.cpp",
            ):
                if todo_file in by_file:
                    self.assertEqual(by_file[todo_file], {"TODO"}, todo_file)
            # Truly external non-cited closed units are ALREADY_AUDITED; PENDING units stay TODO
            units_data = json.loads((ROOT / "audits" / "units.json").read_text(encoding="utf-8"))
            math_status = next(
                str(u.get("status", ""))
                for u in units_data.get("vertical_units", [])
                if u.get("id") == "math"
            )
            if "nscad/src/math/TrigSinCos.cpp" in by_file:
                want_math = {"ALREADY_AUDITED"} if math_status.startswith("AUDITED") else {"TODO"}
                self.assertEqual(by_file["nscad/src/math/TrigSinCos.cpp"], want_math)
            if "nscad/tests/geometry/bulge_arc_math.cpp" in by_file:
                self.assertEqual(by_file["nscad/tests/geometry/bulge_arc_math.cpp"], {"TEST_FILE"})

            sk_text = sk_path.read_text(encoding="utf-8")
            self.assertIn("- **Plan Format:** `plan-v2-schema`", sk_text)
            self.assertIn("`GEOMETRIC_EPS` has ", sk_text)
            self.assertIn("`nscad/tests/test_math_migration_annotation.cpp`", sk_text)
            self.assertIn("Undocumented contract: TODO", sk_text)
            self.assertNotIn("#### OP:", sk_text)

            # Policy constants: summary count ONLY (NOT in verdict_hits)
            consts = {c["name"]: c for c in data["policy_constants"]}
            self.assertIn("GEOMETRIC_EPS", consts)
            self.assertGreater(consts["GEOMETRIC_EPS"]["tolerance_refs_count"], 100)
            self.assertGreater(consts["GEOMETRIC_EPS"]["test_grep_count"], 0)
            self.assertFalse(
                any("GEOMETRIC_EPS" in s for h in vhits for s in h["sources"]),
                "policy constants must not be dumped into verdict_hits",
            )

            # Helper symbol policy::is_zero IS in verdict_hits (line-level, not grouped)
            is_zero_files = {
                h["file"]
                for h in vhits
                if "helper:policy::is_zero" in h["sources"]
            }
            self.assertIn("nscad/src/geometry/Geometry.cpp", is_zero_files)
            self.assertIn("nscad/src/database/DatabaseValidation.cpp", is_zero_files)
            self.assertIn("nscad/src/geometry/Entity.cpp", is_zero_files)
            self.assertIn("nscad/src/edit/Grip.cpp", is_zero_files)

            # Lesson sweep strips comments/strings while keeping real code hits
            les8_files = {
                h["file"]
                for h in vhits
                if "LES-GEOMETRY-008" in h["sources"]
            }
            self.assertIn("nscad/src/geometry/Geometry.cpp", les8_files)

            # Owning unit disambiguation for scoped Geometry.cpp functions (looked up from live index)
            units = lib.load_units(ROOT)
            index_data = json.loads((ROOT / "wiki" / "_generated" / "codebase_index.json").read_text(encoding="utf-8"))
            geo_lines = {
                f["qualified_name"]: int(f["line"])
                for f in index_data.get("functions", [])
                if f.get("file") == "src/geometry/Geometry.cpp" and f.get("is_definition")
            }
            self.assertEqual(
                plan_prep.owning_unit_for("nscad/src/geometry/Geometry.cpp", geo_lines["nscad::kernel::(anon)::chord_frame"], units, index_data)["unit"],
                "ga-tessellate-curves",
            )
            self.assertEqual(
                plan_prep.owning_unit_for("nscad/src/geometry/Geometry.cpp", geo_lines["nscad::kernel::distance"], units, index_data)["unit"],
                "ga-distance-intersect",
            )
            self.assertEqual(
                plan_prep.owning_unit_for("nscad/src/geometry/Geometry.cpp", geo_lines["nscad::kernel::(anon)::add_chunk"], units, index_data)["unit"],
                "ga-angle-clip-offset",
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
            self.assertTrue(frozen.get("review_requires_q5_probe"))
            self.assertEqual(frozen["frozen_from_review"], "plan-review-v1.md")
            self.assertIn("internal_linkage", frozen["changed_functions"][0])
            self.assertIn("probe_entry_functions", frozen["changed_functions"][0])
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
            self.assertLess(len(fm), 20_000)

    def test_transitive_frozen_bits_filter_is_narrow(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            tests_dir = root / "nscad" / "tests"
            tests_dir.mkdir(parents=True)
            (tests_dir / "has_frozen.cpp").write_text(
                "TEST_CASE(FooFrozenBits) { return 0x40143eee03e1961bULL != 0; }\n",
                encoding="utf-8",
            )
            (tests_dir / "only_hex.cpp").write_text(
                "TEST_CASE(HexOnly) { auto x = std::bit_cast<uint64_t>(1.0); return x == 0x3ff0000000000000ULL; }\n",
                encoding="utf-8",
            )
            (tests_dir / "comment_only.cpp").write_text(
                "// FrozenBits mentioned only in a comment\nTEST_CASE(Normal) {}\n",
                encoding="utf-8",
            )
            changed_fns = [{
                "transitive_tests": [
                    "tests/has_frozen.cpp",
                    "tests/only_hex.cpp",
                    "tests/comment_only.cpp",
                ],
            }]
            added = plan_prep.scan_transitive_frozen_bits_tests(root, changed_fns, set())
            self.assertEqual(added, [("nscad/tests/has_frozen.cpp", "transitive FrozenBits pin")])

    def test_live_ga_angle_clip_offset_batch2_signed_area_binding(self) -> None:
        import evidence_check as evc
        import nscad_wiki_lib as lib
        import plan_schema

        with tempfile.TemporaryDirectory() as sim_td, tempfile.TemporaryDirectory() as td, tempfile.TemporaryDirectory() as draft_td:
            sim_root = Path(sim_td)
            for name in (".git", "nscad", "audits", "wiki", "lessons.md"):
                (sim_root / name).symlink_to(ROOT / name)
            (sim_root / "actions").mkdir()
            for p in (ROOT / "actions").iterdir():
                if p.name != "backlog.md":
                    (sim_root / "actions" / p.name).symlink_to(p)
            bl = lib.Backlog(lib.read_text(ROOT / "actions" / "backlog.md"))
            for act_id in ("ACT-GEOMETRY-048", "ACT-GEOMETRY-049", "ACT-GEOMETRY-050", "ACT-GEOMETRY-053"):
                bl.set_status(act_id, "APPROVED")
            (sim_root / "actions" / "backlog.md").write_text(bl.text(), encoding="utf-8")

            out = Path(td)
            draft_out = Path(draft_td)
            res = run_cli(
                "--unit", "ga-angle-clip-offset", "--batch", "2",
                "--root", str(sim_root),
                "--out-dir", str(out),
                "--draft-dir", str(draft_out),
            )
            self.assertEqual(res.returncode, 0, msg=res.stderr)
            prep = json.loads((out / "plan-prep.json").read_text(encoding="utf-8"))
            self.assertEqual(
                prep["batch_act_ids"],
                ["ACT-GEOMETRY-048", "ACT-GEOMETRY-049", "ACT-GEOMETRY-050", "ACT-GEOMETRY-053"],
            )

            # Changed functions must bind current Geometry.cpp start-end lines despite stale 8fc33c5 backlog Targets
            by_name = {f["name"]: f for f in prep["changed_functions"]}
            self.assertEqual(sorted(by_name), ["angle", "offset_polygon_variable", "signed_area"])
            for fn_name in ("signed_area", "angle", "offset_polygon_variable"):
                fn_rec = by_name[fn_name]
                self.assertEqual(fn_rec["file"], "nscad/src/geometry/Geometry.cpp")
                self.assertGreater(fn_rec["end_line"], fn_rec["line"])
                self.assertEqual(fn_rec["kind"], "CXXMethodDecl")
                self.assertTrue(fn_rec["is_static_method"])
                self.assertEqual(fn_rec["owner_type"], "nscad::kernel::Geometry")
            sa_span = f"nscad/src/geometry/Geometry.cpp:{by_name['signed_area']['line']}-{by_name['signed_area']['end_line']}"
            ang_span = f"nscad/src/geometry/Geometry.cpp:{by_name['angle']['line']}-{by_name['angle']['end_line']}"
            ov_span = f"nscad/src/geometry/Geometry.cpp:{by_name['offset_polygon_variable']['line']}-{by_name['offset_polygon_variable']['end_line']}"

            # New prep sets q1_requires_caller_functions and lists start-end + all 7 caller names
            self.assertTrue(prep.get("q1_requires_caller_functions"))
            md_text = (out / "plan-prep.md").read_text(encoding="utf-8")
            self.assertIn(sa_span, md_text)
            self.assertIn(ang_span, md_text)
            self.assertIn(ov_span, md_text)

            # Skeleton Q1 must give each direct caller in PolygonBoolean.cpp its own bullet
            skel_lines = (draft_out / "plan-skeleton.md").read_text(encoding="utf-8").splitlines()
            pb_bullets = [ln for ln in skel_lines if "PolygonBoolean.cpp" in ln and ln.startswith("- ")]
            self.assertEqual(len(pb_bullets), 3, pb_bullets)
            self.assertTrue(any("`trace_loops`" in ln and "`loops_to_result`" not in ln for ln in pb_bullets), pb_bullets)
            self.assertTrue(any("`as_clockwise`" in ln and "`trace_loops`" not in ln for ln in pb_bullets), pb_bullets)
            self.assertTrue(any("`loops_to_result`" in ln and "`trace_loops`" not in ln for ln in pb_bullets), pb_bullets)
            expected_callers = [
                "bulge_ring_signed_area",
                "normalize_ccw",
                "split_repeated_vertices",
                "chain_loops",
                "trace_loops",
                "as_clockwise",
                "loops_to_result",
            ]
            cf_by_name = {f["name"]: f for f in prep["callers"]["functions"]}
            sa_callers = cf_by_name["signed_area"]["direct_callers"]
            self.assertEqual(len(sa_callers), 7, sa_callers)
            sa_short_names = sorted(c["qualified_name"].rsplit("::", 1)[-1] for c in sa_callers)
            self.assertEqual(sa_short_names, sorted(expected_callers))
            for cname in expected_callers:
                self.assertIn(cname, md_text)
            caller_files = {c["file"] for c in sa_callers}
            self.assertIn("nscad/src/boolean/PolygonBoolean.cpp", caller_files)
            self.assertIn("nscad/src/internal/polygon_boolean_internal.hpp", caller_files)
            self.assertIn("nscad/src/geometry/Geometry.cpp", caller_files)

            # Verify exact call_site_lines per direct caller and resolved batch_items spans
            self.assertTrue(prep.get("q1_requires_caller_bullets"))
            self.assertTrue(prep.get("changed_functions_require_end_line"))
            self.assertTrue(prep.get("review_requires_q5_probe"))
            cs_by_short = {
                c["qualified_name"].rsplit("::", 1)[-1]: c.get("call_site_lines", [])
                for c in sa_callers
            }
            self.assertEqual(cs_by_short["trace_loops"], [1668])
            self.assertEqual(cs_by_short["as_clockwise"], [1682])
            self.assertEqual(cs_by_short["loops_to_result"], [1770, 1796])
            self.assertEqual(len(cs_by_short["bulge_ring_signed_area"]), 1)
            bulge_sa_line = cs_by_short["bulge_ring_signed_area"][0]
            geom_lines = (ROOT / "nscad" / "src" / "geometry" / "Geometry.cpp").read_text(encoding="utf-8").splitlines()
            self.assertIn("signed_area(", geom_lines[bulge_sa_line - 1])
            self.assertEqual(cs_by_short["normalize_ccw"], [26])
            self.assertEqual(cs_by_short["split_repeated_vertices"], [133, 158])
            self.assertEqual(cs_by_short["chain_loops"], [241])

            # Changed-function call sites must also appear in verdict_hits
            vh_locs = {(h["file"], h["line"]) for h in prep["verdict_hits"]}
            for expected_loc in (
                ("nscad/src/boolean/PolygonBoolean.cpp", 1668),
                ("nscad/src/boolean/PolygonBoolean.cpp", 1682),
                ("nscad/src/boolean/PolygonBoolean.cpp", 1770),
                ("nscad/src/boolean/PolygonBoolean.cpp", 1796),
                ("nscad/src/internal/polygon_boolean_internal.hpp", 26),
                ("nscad/src/internal/polygon_boolean_internal.hpp", 133),
                ("nscad/src/internal/polygon_boolean_internal.hpp", 158),
                ("nscad/src/internal/polygon_boolean_internal.hpp", 241),
                ("nscad/src/geometry/Geometry.cpp", bulge_sa_line),
            ):
                self.assertIn(expected_loc, vh_locs, f"missing changed-function call site in verdict_hits: {expected_loc}")

            bi_spans = {bi["id"]: bi.get("changed_function_spans", []) for bi in prep["batch_items"]}
            self.assertEqual(bi_spans["ACT-GEOMETRY-048"], [ang_span])
            self.assertEqual(bi_spans["ACT-GEOMETRY-049"], [ov_span])
            self.assertEqual(bi_spans["ACT-GEOMETRY-050"], [sa_span])
            self.assertEqual(bi_spans["ACT-GEOMETRY-053"], [])
            # plan-prep.md ACT table must print resolved spans, not stale 8fc33c5 backlog lines
            act_table_block = md_text.split("## Batch ACT Rows and Verdict Item Mapping", 1)[1].split(
                "## Batch Verdict Item Texts", 1
            )[0]
            self.assertIn(f"`{ang_span}`", act_table_block)
            self.assertIn(f"`{ov_span}`", act_table_block)
            self.assertIn(f"`{sa_span}`", act_table_block)
            self.assertNotIn("Geometry.cpp:256-257", act_table_block)
            self.assertNotIn("Geometry.cpp:335-341", act_table_block)
            self.assertNotIn("Geometry.cpp:239-253", act_table_block)

            skel_text = (draft_out / "plan-skeleton.md").read_text(encoding="utf-8")
            self.assertIn(f"`{ov_span}`", skel_text)
            self.assertNotIn("Geometry.cpp:335-341", skel_text)

            # Static-method call-site scan must find Geometry::signed_area( sites in boolean files
            sa_sites = [
                cs for cs in prep["callers"]["src_call_sites"]
                if "nscad::kernel::signed_area" in cs.get("functions", [])
            ]
            sa_site_files = {cs["file"] for cs in sa_sites}
            self.assertIn("nscad/src/boolean/PolygonBoolean.cpp", sa_site_files)
            self.assertIn("nscad/src/internal/polygon_boolean_internal.hpp", sa_site_files)
            self.assertTrue(
                any("Geometry::signed_area(" in cs.get("snippet", "") for cs in sa_sites),
                sa_sites,
            )

            # Existing Q1 caller-file gate must reject a plan that omits boolean caller files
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
            (out / "verdicts-v1.json").write_text(
                json.dumps({
                    "schema": "plan-verdicts-v1",
                    "plan_file": "plan-v1.md",
                    "prep_file": "plan-prep.json",
                    "entries": verdict_entries,
                }),
                encoding="utf-8",
            )
            all_test_files = [t["file"] for t in prep["existing_tests"]["files"]]
            const_lines = [
                f"- `{c['name']}` has {c['tolerance_refs_count']} refs (`{c['test_grep_count']}` test hits)."
                for c in prep["policy_constants"]
            ]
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

            sa_line = by_name["signed_area"]["line"]
            act_sections = []
            undoc_ids = {u["act_id"] for u in prep["undocumented_contracts"]["batch_items"]}
            for idx_i, bi in enumerate(prep["batch_items"], start=3):
                spans = bi.get("changed_function_spans") or []
                hdr_tgt = ", ".join(f"`{s}`" for s in spans) if spans else bi["target"]
                act_sections.extend([
                    f"## {idx_i}. {bi['id']} - {bi['kind']} ({hdr_tgt})",
                    "",
                    "### Q2. Breakage and contract risk",
                    "",
                    (
                        f"- Undocumented contract: CHANGE. EV:SOURCE nscad/src/geometry/Geometry.cpp:{sa_line}"
                        if bi["id"] in undoc_ids
                        else f"- Covered. EV:SOURCE nscad/src/geometry/Geometry.cpp:{sa_line}"
                    ),
                    "",
                ])
            summary_q1_line = (
                f"- Changed functions: `signed_area` (`{sa_span}`), "
                f"`angle` (`{ang_span}`), "
                f"`offset_polygon_variable` (`{ov_span}`)."
            )
            plan_missing_bool = "\n".join([
                "# Synthetic Batch 2 plan missing boolean callers",
                "",
                "- **Plan Format:** `plan-v2-schema`",
                "",
                "## Files Permitted to Edit in Phase 4",
                "",
                "- `nscad/src/geometry/Geometry.cpp`",
                "",
                *scope_rows,
                "",
                "## Constants",
                "",
                *const_lines,
                "",
                "### Q1. Impact map",
                "",
                summary_q1_line,
                "- `nscad/src/geometry/Geometry.cpp`",
                "",
                "### Q3. Existing tests",
                "",
                *[f"- `{tf}`" for tf in all_test_files],
                "",
                *act_sections,
                "## Proposed Backlog Additions",
                "",
                "| ID | Target | Summary |",
                "|---|---|---|",
                "| `PROPOSED:ACT-GEOMETRY-999` | `nscad/src/geometry/Geometry.cpp:1` | synthetic future |",
            ]) + "\n"
            ctx = evc.Ctx(sim_root, out)
            _, probs = plan_schema.validate_prep_coverage(
                ctx, plan_missing_bool, "plan-v1.md", permitted=["nscad/src/geometry/Geometry.cpp"]
            )
            self.assertTrue(
                any("Q1 missing caller file nscad/src/boolean/PolygonBoolean.cpp" in p for p in probs),
                probs,
            )
            self.assertTrue(
                any("Q1 missing caller file nscad/src/internal/polygon_boolean_internal.hpp" in p for p in probs),
                probs,
            )

            # Naming both boolean files while merging callers on one line must fail
            all_src_files = sorted({
                c["file"] for c in sa_callers if c.get("file")
            } | {
                cs["file"] for cs in prep["callers"]["src_call_sites"] if cs["file"].startswith("nscad/src/")
            })
            caller_files_with_dc = {c["file"] for c in sa_callers}
            extra_src_files = [cf for cf in all_src_files if cf not in caller_files_with_dc]
            per_caller_bullets = []
            for c in sa_callers:
                short = c["qualified_name"].rsplit("::", 1)[-1]
                req_lns = c.get("call_site_lines") or [c["line"]]
                ev_str = " ".join(f"EV:SOURCE {c['file']}:{ln}" for ln in req_lns)
                per_caller_bullets.append(f"- `{c['file']}:{req_lns[0]}` (`{short}`): branch outcome. {ev_str}")

            q1_six = "\n".join([
                summary_q1_line,
                *[f"- `{cf}`: unaffected." for cf in extra_src_files],
                *[b for b in per_caller_bullets if "`as_clockwise`" not in b],
            ])
            old_q1_block = summary_q1_line + "\n- `nscad/src/geometry/Geometry.cpp`"
            plan_missing_one_fn = plan_missing_bool.replace(old_q1_block, q1_six)
            _, probs_fn = plan_schema.validate_prep_coverage(
                ctx, plan_missing_one_fn, "plan-v1.md", permitted=["nscad/src/geometry/Geometry.cpp"]
            )
            self.assertTrue(
                any("Q1 missing direct caller function" in p and "as_clockwise" in p for p in probs_fn),
                probs_fn,
            )

            # Adding all 7 dedicated per-caller bullets with exact file:line citations passes
            q1_seven = "\n".join([
                summary_q1_line,
                *[f"- `{cf}`: unaffected." for cf in extra_src_files],
                *per_caller_bullets,
            ])
            plan_all_seven = plan_missing_bool.replace(old_q1_block, q1_seven)
            _, probs_ok = plan_schema.validate_prep_coverage(
                ctx, plan_all_seven, "plan-v1.md", permitted=["nscad/src/geometry/Geometry.cpp"]
            )
            self.assertEqual(probs_ok, [])

    def test_resolve_function_end_line_fail_closed_and_single_line(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            cpp = root / "nscad" / "src" / "demo.cpp"
            cpp.parent.mkdir(parents=True)
            cpp.write_text(
                "namespace nscad::kernel {\n"
                "double one_liner(double x) { return x; }\n"
                "double multi(double x) {\n"
                "    return x + 1.0;\n"
                "}\n"
                "} // namespace\n",
                encoding="utf-8",
            )
            cache: dict = {}
            self.assertEqual(
                plan_prep._resolve_function_end_line(
                    root, {"file": "src/demo.cpp", "line": 2, "qualified_name": "nscad::kernel::one_liner"}, cache
                ),
                2,
            )
            self.assertEqual(
                plan_prep._resolve_function_end_line(
                    root, {"file": "src/demo.cpp", "line": 3, "qualified_name": "nscad::kernel::multi"}, cache
                ),
                5,
            )
            # Unresolvable line or missing file must fail closed with Refused
            with self.assertRaises(plan_prep.Refused):
                plan_prep._resolve_function_end_line(
                    root, {"file": "src/demo.cpp", "line": 99, "qualified_name": "nscad::kernel::missing"}, cache
                )
            with self.assertRaises(plan_prep.Refused):
                plan_prep._resolve_function_end_line(
                    root, {"file": "src/nope.cpp", "line": 1, "qualified_name": "nscad::kernel::nope"}, cache
                )
            # Direct caller span and call_site_lines resolution must also fail closed
            self.assertEqual(
                plan_prep._resolve_direct_caller_call_sites(
                    root, "nscad::kernel::multi", "nscad/src/demo.cpp", 3,
                    "nscad::kernel::callee", {"nscad/src/demo.cpp": [4]}, cache,
                ),
                (5, [4]),
            )
            with self.assertRaises(plan_prep.Refused):
                plan_prep._resolve_direct_caller_call_sites(
                    root, "nscad::kernel::missing", "nscad/src/demo.cpp", 99,
                    "nscad::kernel::callee", {"nscad/src/demo.cpp": [4]}, cache,
                )
            with self.assertRaises(plan_prep.Refused):
                plan_prep._resolve_direct_caller_call_sites(
                    root, "nscad::kernel::multi", "nscad/src/demo.cpp", 3,
                    "nscad::kernel::callee", {"nscad/src/demo.cpp": []}, cache,
                )

    def test_open_acts_for_hit_distinguishes_same_file_overloads(self) -> None:
        idx = {
            "functions": [
                {
                    "key": "__ZN5nscad6kernel11grip_pointsERKNS0_9CadEntityE",
                    "qualified_name": "nscad::kernel::grip_points",
                    "name": "grip_points",
                    "file": "src/edit/Grip.cpp",
                    "line": 18,
                    "layer": "src",
                    "is_definition": True,
                },
                {
                    "key": "__ZN5nscad6kernel11grip_pointsERKNS0_11CadDatabaseEy",
                    "qualified_name": "nscad::kernel::grip_points",
                    "name": "grip_points",
                    "file": "src/edit/Grip.cpp",
                    "line": 147,
                    "layer": "src",
                    "is_definition": True,
                },
            ]
        }
        row = lib.Item(
            1, "ACT-EDIT-001", "DEFECT", "`nscad/src/edit/Grip.cpp:25`",
            "entity overload", "src", "`OPEN`", "mod-edit", "",
        )
        # Line 155 is in the 2nd overload (different mangled key, > PROXIMITY_LINES from 25)
        self.assertEqual(plan_prep.open_acts_for_hit("nscad/src/edit/Grip.cpp", 155, [row], idx), [])
        # Line 40 is in the 1st overload (same mangled key)
        self.assertEqual(plan_prep.open_acts_for_hit("nscad/src/edit/Grip.cpp", 40, [row], idx), ["ACT-EDIT-001"])

    def test_q5_scan_writes_sidecar_without_mutating_prep(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            repo = Path(td) / "repo"
            out = Path(td) / "out"
            make_synthetic_repo(repo, "API_CONTRACT")
            (repo / "nscad" / "src" / "other.cpp").write_text(
                "// fresh_q5_guard comment ignored\n"
                "bool ok = fresh_q5_guard(1.0);\n",
                encoding="utf-8",
            )
            r1 = run_cli("--unit", "demo", "--batch", "1", "--root", str(repo), "--out-dir", str(out))
            self.assertEqual(r1.returncode, 0, msg=r1.stderr)
            prep_before = (out / "plan-prep.json").read_bytes()

            plan_path = out / "plan-v1.md"
            plan_path.write_text(
                "\n".join([
                    "# Plan v1",
                    "",
                    "- **Plan Format:** `plan-v2-schema`",
                    "",
                    "### Q5. Exact code change",
                    "",
                    "#### OP: REPLACE",
                    "- **FILE:** `nscad/src/demo.cpp`",
                    "- **LINES:** `1-1`",
                    "- **REPLACEMENT:**",
                    "```cpp",
                    "bool fresh_q5_guard(double x) { return x == x; }",
                    "int foo_bar(int x) { return fresh_q5_guard(x) ? x : 0; }",
                    "```",
                ]) + "\n",
                encoding="utf-8",
            )
            rq = run_cli(
                "--q5-scan",
                "--plan", str(plan_path),
                "--prep", str(out / "plan-prep.json"),
                "--root", str(repo),
                "--out-dir", str(out),
            )
            self.assertEqual(rq.returncode, 0, msg=rq.stderr)
            # plan-prep.json must remain byte-identical
            self.assertEqual((out / "plan-prep.json").read_bytes(), prep_before)
            sj = (out / "plan-prep-q5-v1.json").read_bytes()
            sm = (out / "plan-prep-q5-v1.md").read_bytes()
            self.assertEqual(lib.ascii_problems(sj, "plan-prep-q5-v1.json"), [])
            self.assertEqual(lib.ascii_problems(sm, "plan-prep-q5-v1.md"), [])
            sidecar = json.loads(sj.decode("utf-8"))
            self.assertEqual(sidecar["schema"], "plan-prep-q5-v1")
            self.assertEqual(sidecar["plan_file"], "plan-v1.md")
            self.assertIn("fresh_q5_guard", sidecar["new_helper_names"])
            self.assertEqual(
                [(h["file"], h["line"]) for h in sidecar["verdict_hits"]],
                [("nscad/src/other.cpp", 2)],
            )
            self.assertIn("fresh_q5_guard", sm.decode("utf-8"))

    def test_live_namespace_operator_scan_and_internal_linkage_bfs(self) -> None:
        index_data = json.loads(
            (ROOT / "wiki" / "_generated" / "codebase_index.json").read_text(encoding="utf-8")
        )
        kmap = {str(f["key"]): f for f in index_data.get("functions", []) if f.get("key")}
        hdr_sets = plan_prep.header_symbol_sets(ROOT, index_data)

        # 1) attribute_ops::explode_attributes_to_text found in BlockResolve.cpp:91 and tests
        explode_fn = next(
            f for f in index_data["functions"]
            if f.get("name") == "explode_attributes_to_text" and f.get("is_definition")
        )
        src_hits = plan_prep.scan_call_sites(
            ROOT, [explode_fn], ("nscad/src", "nscad/include"), exclude_defs=True, kmap=kmap
        )
        self.assertIn(("nscad/src/block/BlockResolve.cpp", 91), {(h["file"], h["line"]) for h in src_hits})
        test_hits = plan_prep.scan_call_sites(
            ROOT, [explode_fn], ("nscad/tests",), exclude_defs=False, kmap=kmap
        )
        self.assertTrue(
            any("attribute_ops::explode_attributes_to_text" in h["snippet"] for h in test_hits),
            test_hits,
        )

        # 2) Polygon2D::operator[] scanned across src/include/tests with Owner receiver typing
        op_idx_fns = [
            f for f in index_data["functions"]
            if f.get("qualified_name") == "nscad::kernel::Polygon2D::operator[]" and f.get("is_definition")
        ]
        self.assertGreaterEqual(len(op_idx_fns), 2)
        op_src_hits = plan_prep.scan_call_sites(
            ROOT, op_idx_fns, ("nscad/src", "nscad/include"), exclude_defs=True, kmap=kmap
        )
        op_src_locs = {(h["file"], h["line"]) for h in op_src_hits}
        # HatchLoops.cpp:54 has given[...], want[i] on Polygon2D; line 63 has want[j] on std::vector<T>
        self.assertIn(("nscad/src/hatch/HatchLoops.cpp", 54), op_src_locs)
        self.assertNotIn(("nscad/src/hatch/HatchLoops.cpp", 63), op_src_locs)
        op_src_files = {h["file"] for h in op_src_hits}
        self.assertIn("nscad/src/polygon/OffsetRings.cpp", op_src_files)
        self.assertIn("nscad/src/polygon/PolygonOffset.cpp", op_src_files)
        self.assertIn("nscad/src/polygon/Region.cpp", op_src_files)

        op_test_hits = plan_prep.scan_call_sites(
            ROOT, op_idx_fns, ("nscad/tests",), exclude_defs=False, kmap=kmap
        )
        self.assertFalse(
            any(".vertices[" in h["snippet"] for h in op_test_hits),
            [h for h in op_test_hits if ".vertices[" in h["snippet"]][:5],
        )

        # 3) Internal linkage BFS for (anon) AND headerless src/ detail::offset_lines
        def find_def(qname: str, file_suffix: str = "") -> dict:
            for f in index_data["functions"]:
                if f.get("qualified_name") == qname and f.get("is_definition"):
                    if not file_suffix or str(f.get("file", "")).endswith(file_suffix):
                        return f
            raise AssertionError(f"missing {qname}")

        add_chunk = find_def("nscad::kernel::(anon)::add_chunk", "Geometry.cpp")
        il_ac, ent_ac = plan_prep.resolve_probe_entry_functions(add_chunk, kmap, hdr_sets)
        self.assertTrue(il_ac)
        self.assertIn("nscad::kernel::normalize_angle", [e["qualified_name"] for e in ent_ac])

        chord_frame = find_def("nscad::kernel::(anon)::chord_frame", "Geometry.cpp")
        il_cf, ent_cf = plan_prep.resolve_probe_entry_functions(chord_frame, kmap, hdr_sets)
        self.assertTrue(il_cf)
        cf_names = {e["qualified_name"] for e in ent_cf}
        self.assertIn("nscad::kernel::tessellate_bulge", cf_names)
        self.assertIn("nscad::kernel::arc_segment_bounds", cf_names)

        chord_at = find_def("nscad::kernel::(anon)::ChordFrame::at", "Geometry.cpp")
        il_at, ent_at = plan_prep.resolve_probe_entry_functions(chord_at, kmap, hdr_sets)
        self.assertTrue(il_at)
        self.assertTrue({"nscad::kernel::tessellate_bulge", "nscad::kernel::arc_segment_bounds"} & {e["qualified_name"] for e in ent_at})

        # Short (<3 char) member method ChordFrame::at finds both f.at(...) sites in Geometry.cpp without std::vector::at noise
        at_src_hits = plan_prep.scan_call_sites(
            ROOT, [chord_at], ("nscad/src", "nscad/include"), exclude_defs=True, kmap=kmap
        )
        at_src_locs = {(h["file"], h["line"]) for h in at_src_hits}
        geom_lines = (ROOT / "nscad" / "src" / "geometry" / "Geometry.cpp").read_text(encoding="utf-8").splitlines()
        expected_at_locs = {
            ("nscad/src/geometry/Geometry.cpp", idx)
            for idx, ln in enumerate(geom_lines, start=1)
            if "f.at(" in ln
        }
        self.assertEqual(len(expected_at_locs), 2, expected_at_locs)
        self.assertEqual(at_src_locs, expected_at_locs)
        at_test_hits = plan_prep.scan_call_sites(
            ROOT, [chord_at], ("nscad/tests",), exclude_defs=False, kmap=kmap
        )
        self.assertEqual(at_test_hits, [])

        # Short (<3 char) member method Transform2D::tx is scanned on Transform2D receivers only
        tx_fn = find_def("nscad::kernel::Transform2D::tx", "transform2d.hpp")
        tx_test_hits = plan_prep.scan_call_sites(
            ROOT, [tx_fn], ("nscad/tests",), exclude_defs=False, kmap=kmap
        )
        self.assertTrue(any(".tx()" in h["snippet"] for h in tx_test_hits), tx_test_hits)

        offset_lines = find_def("nscad::kernel::detail::offset_lines", "OffsetRings.cpp")
        il_ol, ent_ol = plan_prep.resolve_probe_entry_functions(offset_lines, kmap, hdr_sets)
        self.assertTrue(il_ol)
        ol_names = {e["qualified_name"] for e in ent_ol}
        self.assertIn("nscad::kernel::detail::offset_rings_by_boolean", ol_names)
        self.assertIn("nscad::kernel::offset_rings", ol_names)

        # Public Geometry::signed_area is directly probe-callable
        sa = find_def("nscad::kernel::signed_area", "Geometry.cpp")
        il_sa, ent_sa = plan_prep.resolve_probe_entry_functions(sa, kmap, hdr_sets)
        self.assertFalse(il_sa)
        self.assertEqual(ent_sa, [])

        # Fail-closed when an internal/headerless function has no reachable probe-callable entry
        orphan_anon = {
            "key": "orphan::anon::helper",
            "qualified_name": "nscad::kernel::(anon)::dead_helper",
            "name": "dead_helper",
            "file": "src/geometry/Geometry.cpp",
            "line": 1,
            "kind": "FunctionDecl",
            "callers": [],
        }
        with self.assertRaises(plan_prep.Refused):
            plan_prep.resolve_probe_entry_functions(orphan_anon, kmap, hdr_sets)

        # render_markdown includes probe entry list for internal_linkage symbols
        md_preview = plan_prep.render_markdown({
            "schema": "plan-prep-v1",
            "unit": "demo",
            "batch": 1,
            "card": "wiki/sources/mod-geometry.md",
            "base_commit": "be05970",
            "batch_act_ids": [],
            "remaining_approved": 0,
            "next_proposed_act": "PROPOSED:ACT-GEOMETRY-999",
            "batch_items": [],
            "later_batches": [],
            "open_unit_rows": [],
            "changed_functions": [{
                "qualified_name": "nscad::kernel::(anon)::add_chunk",
                "name": "add_chunk",
                "file": "nscad/src/geometry/Geometry.cpp",
                "line": 25,
                "end_line": 31,
                "signature": "void (double, double &, double &) noexcept",
                "internal_linkage": True,
                "probe_entry_functions": ent_ac,
            }],
            "undocumented_contracts": {"batch_items": [], "related_correct_items": []},
            "callers": {"functions": [], "src_call_sites": []},
            "existing_tests": {"files": [], "call_sites": [], "per_function": []},
            "policy_constants": [],
            "helper_symbols": [],
            "sweep_lessons": [],
            "reference_lessons": [],
            "verdict_hits": [],
            "internal_helper_files": [],
            "internal_helpers_count": 0,
        })
        self.assertIn("internal linkage; probe entry: `nscad::kernel::normalize_angle`", md_preview)

    def test_cli_validation(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            r_bad_unit = run_cli("--unit", "BAD UNIT!", "--batch", "1", "--out-dir", td)
            self.assertEqual(r_bad_unit.returncode, 2)
            r_bad_batch = run_cli("--unit", "ga-angle-clip-offset", "--batch", "0", "--out-dir", td)
            self.assertEqual(r_bad_batch.returncode, 2)


if __name__ == "__main__":
    unittest.main()
