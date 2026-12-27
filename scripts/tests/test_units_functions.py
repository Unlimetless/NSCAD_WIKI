"""
Tests for function-family audit units (optional "functions" list in audits/units.json).

The scripts under test are taken from NSCAD_SCRIPTS_DIR (default: the parent of this folder):
  NSCAD_SCRIPTS_DIR=/path/to/scripts python3 -m unittest discover -s scripts/tests -v
"""

from __future__ import annotations

import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPTS = Path(os.environ.get("NSCAD_SCRIPTS_DIR", str(Path(__file__).resolve().parent.parent))).resolve()
sys.path.insert(0, str(SCRIPTS))

import nscad_wiki_lib as lib  # noqa: E402
import verify_audit_units as vau  # noqa: E402

BT = chr(96)
CPP = "nscad/src/geometry/Geometry.cpp"
HPP = "nscad/include/nscad/geometry.hpp"
FAM_HPP = "nscad/include/nscad/geometry_family.hpp"

# Geometry.cpp fixture: first function starts at line 18 (lines 1-17 hold constants).
FUNCS = [("fa1", 18), ("fa2", 30), ("fb1", 50), ("fb2", 60), ("fc1", 80), ("fc2", 90)]
FAM_A = ["nscad::kernel::fa1", "nscad::kernel::fa2"]
FAM_B = ["nscad::kernel::fb1", "nscad::kernel::fb2"]
FAM_C = ["nscad::kernel::fc1", "nscad::kernel::fc2"]


def q(name):
    return BT + name + BT


def family(uid, funcs, files=(CPP,)):
    u = {"id": uid, "archive_dir": "audits/" + uid, "card": "wiki/sources/mod-geometry.md",
         "status": "PENDING", "focus": uid, "files": list(files)}
    if funcs is not None:
        u["functions"] = list(funcs)
    return u


def units_doc(families):
    return {"schema_version": "1.0", "source_commit": "abc1234",
            "vertical_units": [
                {"id": "geometry-primitives", "archive_dir": "audits/geometry-primitives",
                 "card": "wiki/sources/mod-geometry.md", "status": "AUDITED (abc1234)",
                 "focus": "prims", "files": [HPP]}] + families,
            "horizontal_units": []}


def index_doc():
    funcs = [{"key": "k_" + n, "qualified_name": "nscad::kernel::" + n, "name": n,
              "file": "src/geometry/Geometry.cpp", "line": ln, "layer": "src", "is_definition": True,
              "module": "geometry",
              "signature": "void ()"} for n, ln in FUNCS]
    funcs.append({"key": "k_pt", "qualified_name": "nscad::kernel::Point2D::x", "name": "x",
                  "file": "include/nscad/geometry.hpp", "line": 300, "layer": "include",
                  "is_definition": True, "module": "geometry",
                  "signature": "void ()"})
    files = [{"path": "src/geometry/Geometry.cpp", "layer": "src", "lines": 100, "module": "geometry"},
             {"path": "include/nscad/geometry.hpp", "layer": "include", "lines": 600, "module": "geometry"}]
    return {"source_commit": "abc1234", "functions": funcs, "files": files}


def four():
    return [family("fam-a", FAM_A), family("fam-b", FAM_B), family("fam-c", FAM_C)]


class CatalogCase(unittest.TestCase):
    def setUp(self):
        self.root = Path(tempfile.mkdtemp(prefix="units-functions-"))
        (self.root / "wiki" / "sources").mkdir(parents=True)
        (self.root / "wiki" / "sources" / "mod-geometry.md").write_text("# card\n", encoding="utf-8")

    def tearDown(self):
        shutil.rmtree(self.root, ignore_errors=True)

    def validate(self, units):
        (self.root / "audits").mkdir(parents=True, exist_ok=True)
        (self.root / "audits" / "units.json").write_text(json.dumps(units), encoding="utf-8")
        old_units, old_root = vau.UNITS_JSON, vau.ROOT_DIR
        vau.UNITS_JSON = self.root / "audits" / "units.json"
        vau.ROOT_DIR = self.root
        try:
            return vau.validate_catalog(units, index_doc())[0]
        finally:
            vau.UNITS_JSON, vau.ROOT_DIR = old_units, old_root

    def test_valid_split_passes(self):
        self.assertEqual(self.validate(units_doc(four())), [])

    def test_overlap_fails(self):
        fams = [family("fam-a", FAM_A + ["nscad::kernel::fb1"]), family("fam-b", FAM_B), family("fam-c", FAM_C)]
        errs = self.validate(units_doc(fams))
        self.assertTrue(any("overlap" in e and "fb1" in e for e in errs), errs)

    def test_gap_fails(self):
        fams = [family("fam-a", FAM_A), family("fam-b", FAM_B), family("fam-c", ["nscad::kernel::fc1"])]
        errs = self.validate(units_doc(fams))
        self.assertTrue(any("gap" in e and "fc2" in e for e in errs), errs)

    def test_unknown_name_fails(self):
        fams = [family("fam-a", FAM_A), family("fam-b", FAM_B),
                family("fam-c", FAM_C + ["nscad::kernel::nope"])]
        errs = self.validate(units_doc(fams))
        self.assertTrue(any("unknown" in e and "nope" in e for e in errs), errs)

    def test_shared_file_without_functions_fails(self):
        fams = [family("fam-a", FAM_A), family("fam-b", None), family("fam-c", FAM_C)]
        errs = self.validate(units_doc(fams))
        self.assertTrue(any("multiple units" in e and "functions" in e for e in errs), errs)

    def test_single_owner_with_partial_functions_fails(self):
        errs = self.validate(units_doc([family("solo", FAM_A)]))
        self.assertTrue(any("gap" in e for e in errs), errs)

    def test_unit_details_filters_core_functions(self):
        core_files, by_file = vau.build_core_maps(index_doc())
        d = vau.unit_details(family("fam-b", FAM_B), core_files, by_file, is_horizontal=False)
        self.assertEqual([f["qualified_name"] for f in d["core_functions"]], FAM_B)
        d2 = vau.unit_details(family("solo", None), core_files, by_file, is_horizontal=False)
        self.assertEqual(len(d2["core_functions"]), 6)


def backlog(rows):
    out = ["# backlog", "", "## Items", "", "### " + q("mod-geometry") + " (" + q("abc1234") + ")", "",
           "| ID | Kind | Target | Summary | Source | Status |", "|---|---|---|---|---|---|"]
    out += rows
    return "\n".join(out) + "\n"


def row(act, kind, target, summary, source, status):
    return f"| {q(act)} | {q(kind)} | {target} | {summary} | {source} | {q(status)} |"


class BacklogCase(unittest.TestCase):
    def setUp(self):
        self.root = Path(tempfile.mkdtemp(prefix="units-functions-bl-"))
        w = lambda p, s: ((self.root / p).parent.mkdir(parents=True, exist_ok=True),
                          (self.root / p).write_text(s, encoding="utf-8"))
        w("wiki/sources/mod-geometry.md", "# card\n")
        w("wiki/_generated/codebase_index.json", json.dumps(index_doc()))
        doc = units_doc(four())
        for u in doc["vertical_units"]:
            if u["id"] == "fam-b":
                u["files"] = [CPP, FAM_HPP]
        w("audits/units.json", json.dumps(doc, indent=2) + "\n")
        w("nscad/src/geometry/Geometry.cpp", "// fixture\n")
        verdict = ("# verdict\n\n## Action Items\n\n| ID | Kind | Target | Summary | Source |\n"
                   "|---|---|---|---|---|\n")
        for fid in ("fam-a", "fam-b", "fam-c"):
            w(f"audits/{fid}/abc1234/verdict.md", verdict)
        w("actions/plan-fam-b-1.md", "# plan\n")
        src_b = "[verdict.md](../audits/fam-b/abc1234/verdict.md)"
        src_p = "[verdict.md](../audits/geometry-primitives/abc1234/verdict.md)"
        self.rows_ok = [
            # fb1 starts at 50: line 55 belongs to fb1 (fam-b)
            row("ACT-GEOMETRY-101", "DEFECT", q(CPP + ":55"), "b row", src_b, "APPROVED"),
            # fa2 starts at 30: line 31 belongs to fa2 (fam-a)
            row("ACT-GEOMETRY-102", "DEFECT", q(CPP + ":31"), "a row", src_b, "APPROVED"),
            # carried over from fam-b verdict but targets fc1 (fam-c): belongs to fam-c only
            row("ACT-GEOMETRY-103", "DEFECT", q(CPP + ":85"), "c row", src_b, "APPROVED"),
            # TEST_GAP on a test file, linked by Source to fam-b
            row("ACT-GEOMETRY-104", "TEST_GAP", q("nscad/tests/geometry/t.cpp:5"), "t row", src_b, "APPROVED"),
            # before the first function, explicit unit id fam-c in Summary
            row("ACT-GEOMETRY-105", "DEFECT", q(CPP + ":5"), "constant, unit " + q("fam-c"), src_b, "APPROVED"),
            # header, Source links fam-b verdict: explicit
            row("ACT-GEOMETRY-106", "DEFECT", q(HPP + ":310"), "header row", src_b, "APPROVED"),
        ]
        self.row_bad_const = row("ACT-GEOMETRY-107", "DEFECT", q(CPP + ":5"), "constant", src_p, "APPROVED")
        self.row_bad_header = row("ACT-GEOMETRY-108", "DEFECT", q(FAM_HPP + ":12"), "header", src_p, "APPROVED")
        w("actions/backlog.md", backlog(self.rows_ok))

    def tearDown(self):
        shutil.rmtree(self.root, ignore_errors=True)

    def rows_for(self, uid):
        units = lib.load_units(self.root)
        unit = lib.find_unit(units, uid)
        bl = lib.Backlog(lib.read_text(self.root / "actions" / "backlog.md"))
        return sorted(it.act_id for it in lib.unit_rows_for(bl, unit, units, self.root))

    def test_function_rows_belong_to_their_family_only(self):
        self.assertEqual(self.rows_for("fam-a"), ["ACT-GEOMETRY-102"])
        self.assertEqual(self.rows_for("fam-b"),
                         ["ACT-GEOMETRY-101", "ACT-GEOMETRY-104", "ACT-GEOMETRY-106"])
        self.assertEqual(self.rows_for("fam-c"), ["ACT-GEOMETRY-103", "ACT-GEOMETRY-105"])

    def test_unscoped_unit_keeps_file_matching(self):
        self.assertEqual(self.rows_for("geometry-primitives"), ["ACT-GEOMETRY-106"])

    def set_rows(self, extra):
        (self.root / "actions" / "backlog.md").write_text(backlog(self.rows_ok + extra), encoding="utf-8")

    def test_constant_line_without_unit_id_raises(self):
        self.set_rows([self.row_bad_const])
        with self.assertRaises(lib.UnitScopeError) as cm:
            self.rows_for("fam-a")
        self.assertIn("ACT-GEOMETRY-107", str(cm.exception))

    def test_header_without_unit_id_raises(self):
        self.set_rows([self.row_bad_header])
        with self.assertRaises(lib.UnitScopeError) as cm:
            self.rows_for("fam-b")
        self.assertIn("ACT-GEOMETRY-108", str(cm.exception))

    def scope_error(self, act, target, summary, source):
        self.set_rows([row(act, "DEFECT", target, summary, source, "APPROVED")])
        try:
            self.rows_for("fam-a")
        except lib.UnitScopeError as exc:
            return str(exc)
        return None

    def test_unrelated_header_row_does_not_raise(self):
        err = self.scope_error("ACT-POLICY-001", q("nscad/include/nscad/policy.hpp:27"), "policy row",
                               "[verdict.md](../audits/mod-policy/8b747d5-2/verdict.md)")
        self.assertIsNone(err)

    def test_same_card_non_family_header_rows_do_not_raise(self):
        src_p = "[verdict.md](../audits/geometry-primitives/abc1234/verdict.md)"
        cases = [
            ("ACT-GEOMETRY-002", q("nscad/include/nscad/policy.hpp:35") + " and "
             + q("nscad/include/nscad/transform2d.hpp:108-109")),
            ("ACT-GEOMETRY-012", q(HPP + ":302-319")),
            ("ACT-POLICY-005", q(CPP + ":515-521") + ", " + q("nscad/include/nscad/policy.hpp:42") + ", "
             + q(HPP + ":522-523")),
        ]
        for act, target in cases:
            with self.subTest(act=act):
                self.assertIsNone(self.scope_error(act, target, "header row", src_p))

    def test_family_listed_header_without_unit_id_raises(self):
        src_p = "[verdict.md](../audits/geometry-primitives/abc1234/verdict.md)"
        err = self.scope_error("ACT-GEOMETRY-109", q(FAM_HPP + ":20"), "family header", src_p)
        self.assertIsNotNone(err)
        self.assertIn("ACT-GEOMETRY-109", err)
        self.assertIsNone(self.scope_error("ACT-GEOMETRY-110", q(FAM_HPP + ":20"),
                                           "family header, unit " + q("fam-b"), src_p))

    def run_script(self, name, *args):
        return subprocess.run([sys.executable, str(SCRIPTS / name), *args, "--root", str(self.root)],
                              capture_output=True, text=True)

    def test_plan_batches_reports_error(self):
        self.set_rows([self.row_bad_const])
        p = self.run_script("plan_batches.py", "--unit", "fam-a", "--next")
        self.assertNotEqual(p.returncode, 0, p.stdout)
        self.assertIn("ACT-GEOMETRY-107", p.stderr)

    def test_plan_batches_family_scope(self):
        p = self.run_script("plan_batches.py", "--unit", "fam-b", "--next")
        self.assertEqual(p.returncode, 0, p.stderr)
        # fam-b APPROVED rows: 101, 104, 106
        self.assertIn("Remaining APPROVED: 3", p.stdout)

    def test_close_audit_meta_reports_error(self):
        self.set_rows([self.row_bad_header])
        p = self.run_script("close_audit_meta.py", "--unit", "fam-b", "--batch", "1", "--sha", "abc1234",
                            "--ctest", "1/1", "--kernel-tests", "1/1", "--skip-git-check", "--dry-run",
                            "--fixed", "ACT-GEOMETRY-101")
        self.assertNotEqual(p.returncode, 0, p.stdout)
        self.assertIn("ACT-GEOMETRY-108", p.stderr)

    def test_archive_classify_uses_function_scope(self):
        sys.path.insert(0, str(SCRIPTS))
        import archive_audit as aa
        units = lib.load_units(self.root)
        items = [{"id": "ACT-GEOMETRY-201", "kind": "DEFECT", "target": q(CPP + ":55"), "summary": "s",
                  "source": "Item 1"},
                 {"id": "ACT-GEOMETRY-202", "kind": "DEFECT", "target": q(CPP + ":85"), "summary": "s",
                  "source": "Item 2"},
                 {"id": "ACT-GEOMETRY-203", "kind": "DEFECT", "target": q(CPP + ":5"),
                  "summary": "constant, unit " + q("fam-a"), "source": "Item 3"}]
        out, _ = aa.classify(items, lib.find_unit(units, "fam-b"), units, {}, True, self.root)
        scope = {c["id"]: c["scope"] for c in out}
        self.assertEqual(scope, {"ACT-GEOMETRY-201": "in", "ACT-GEOMETRY-202": "out", "ACT-GEOMETRY-203": "out"})
        owners = {c["id"]: c["reason"] for c in out}
        self.assertIn("fam-c", owners["ACT-GEOMETRY-202"])
        self.assertIn("fam-a", owners["ACT-GEOMETRY-203"])
        bad = [{"id": "ACT-GEOMETRY-204", "kind": "DEFECT", "target": q(CPP + ":5"), "summary": "s",
                "source": "Item 4"}]
        with self.assertRaises(lib.UnitScopeError):
            aa.classify(bad, lib.find_unit(units, "fam-b"), units, {}, True, self.root)


class CommitAwareTargetResolutionTests(unittest.TestCase):
    """Real-git tests for commit-aware Target resolution plus live-repo invariants."""

    def setUp(self) -> None:
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        subprocess.run(["git", "init", "-q"], cwd=str(self.root), check=True)
        subprocess.run(["git", "config", "user.email", "test@example.com"], cwd=str(self.root), check=True)
        subprocess.run(["git", "config", "user.name", "Test"], cwd=str(self.root), check=True)

        # Commit 1: original line layout
        cpp_v1 = "\n".join([
            "namespace nscad::kernel {",
            "namespace {",
            "void add_chunk(double& a) {",
            "    a += 1.0;",
            "}",
            "struct ChordFrame {",
            "    double at(double p) const {",
            "        return p;",
            "    }",
            "};",
            "} // namespace",
            "double Geometry::signed_area(int n) {",
            "    return n * 1.0;",
            "}",
            "double Geometry::angle(double a) {",
            "    return a;",
            "}",
            "bool Geometry::intersect_line_circle(double x) {",
            "    return x > 0.0;",
            "}",
            "bool Geometry::legacy_only(double x) {",
            "    return x < 0.0;",
            "}",
            "} // namespace nscad::kernel",
            "",
        ])
        poly_v1 = "\n".join([
            "namespace nscad::kernel {",
            "double Polygon2D::signed_area() {",
            "    return 0.0;",
            "}",
            "} // namespace",
            "",
        ])
        (self.root / "nscad" / "src" / "geometry").mkdir(parents=True)
        (self.root / "nscad" / "src" / "polygon").mkdir(parents=True)
        (self.root / "nscad" / "src" / "geometry" / "Geometry.cpp").write_text(cpp_v1, encoding="utf-8")
        (self.root / "nscad" / "src" / "polygon" / "Polygon.cpp").write_text(poly_v1, encoding="utf-8")
        subprocess.run(["git", "add", "."], cwd=str(self.root), check=True)
        subprocess.run(["git", "commit", "-q", "-m", "v1"], cwd=str(self.root), check=True)
        self.sha1 = subprocess.run(
            ["git", "rev-parse", "--short", "HEAD"], cwd=str(self.root),
            capture_output=True, text=True, check=True,
        ).stdout.strip()

        # Commit 2: shift lines down by 20 lines and remove legacy_only
        pad = ["// padding line"] * 20
        cpp_v2 = "\n".join(pad + [
            "namespace nscad::kernel {",
            "namespace {",
            "void add_chunk(double& a) {",
            "    a += 1.0;",
            "}",
            "struct ChordFrame {",
            "    double at(double p) const {",
            "        return p;",
            "    }",
            "};",
            "} // namespace",
            "double Geometry::signed_area(int n) {",
            "    return n * 1.0;",
            "}",
            "double Geometry::angle(double a) {",
            "    return a;",
            "}",
            "bool Geometry::intersect_line_circle(double x) {",
            "    return x > 0.0;",
            "}",
            "} // namespace nscad::kernel",
            "",
        ])
        (self.root / "nscad" / "src" / "geometry" / "Geometry.cpp").write_text(cpp_v2, encoding="utf-8")
        subprocess.run(["git", "add", "."], cwd=str(self.root), check=True)
        subprocess.run(["git", "commit", "-q", "-m", "v2"], cwd=str(self.root), check=True)
        self.sha2 = subprocess.run(
            ["git", "rev-parse", "--short", "HEAD"], cwd=str(self.root),
            capture_output=True, text=True, check=True,
        ).stdout.strip()

        # Current index at sha2 (lines shifted +20; legacy_only deleted)
        idx = {
            "source_commit": self.sha2,
            "functions": [
                {"key": "k_add", "qualified_name": "nscad::kernel::(anon)::add_chunk", "name": "add_chunk",
                 "file": "src/geometry/Geometry.cpp", "line": 23, "layer": "src", "is_definition": True,
                 "callers": [], "callees": []},
                {"key": "k_cf_at", "qualified_name": "nscad::kernel::(anon)::ChordFrame::at", "name": "at",
                 "file": "src/geometry/Geometry.cpp", "line": 27, "layer": "src", "is_definition": True,
                 "callers": [], "callees": []},
                {"key": "k_sa_geo", "qualified_name": "nscad::kernel::signed_area", "name": "signed_area",
                 "file": "src/geometry/Geometry.cpp", "line": 32, "layer": "src", "is_definition": True,
                 "callers": [], "callees": []},
                {"key": "k_ang", "qualified_name": "nscad::kernel::angle", "name": "angle",
                 "file": "src/geometry/Geometry.cpp", "line": 35, "layer": "src", "is_definition": True,
                 "callers": [], "callees": []},
                {"key": "k_ilc", "qualified_name": "nscad::kernel::intersect_line_circle", "name": "intersect_line_circle",
                 "file": "src/geometry/Geometry.cpp", "line": 38, "layer": "src", "is_definition": True,
                 "callers": [], "callees": []},
                {"key": "k_sa_poly", "qualified_name": "nscad::kernel::signed_area", "name": "signed_area",
                 "file": "src/polygon/Polygon.cpp", "line": 2, "layer": "src", "is_definition": True,
                 "callers": [], "callees": []},
            ],
        }
        (self.root / "wiki" / "_generated").mkdir(parents=True)
        (self.root / "wiki" / "_generated" / "codebase_index.json").write_text(json.dumps(idx), encoding="utf-8")
        self.units = {
            "source_commit": self.sha2,
            "vertical_units": [
                {"id": "fam-angle", "archive_dir": "audits/fam-angle", "card": "wiki/sources/mod-geometry.md",
                 "status": "PENDING", "files": ["nscad/src/geometry/Geometry.cpp"],
                 "functions": ["nscad::kernel::(anon)::add_chunk", "nscad::kernel::signed_area", "nscad::kernel::angle"]},
                {"id": "fam-curve", "archive_dir": "audits/fam-curve", "card": "wiki/sources/mod-geometry.md",
                 "status": "PENDING", "files": ["nscad/src/geometry/Geometry.cpp"],
                 "functions": ["nscad::kernel::(anon)::ChordFrame::at", "nscad::kernel::intersect_line_circle"]},
                {"id": "poly-unit", "archive_dir": "audits/poly-unit", "card": "wiki/sources/mod-polygon.md",
                 "status": "PENDING", "files": ["nscad/src/polygon/Polygon.cpp"]},
            ],
            "horizontal_units": [],
        }
        (self.root / "audits").mkdir(parents=True)
        (self.root / "audits" / "units.json").write_text(json.dumps(self.units), encoding="utf-8")
        (self.root / "actions").mkdir(parents=True)
        # Old-style proposed plan without "Base commit:", using Planned Against + Audited Kernel Commit + COMPLETED (sha2)
        (self.root / "actions" / "plan-old-2.md").write_text(
            f"# Fix Plan\n"
            f"- **Audited Kernel Commit:** {BT}{self.sha1}{BT}\n"
            f"- **Planned Against:** {BT}nscad/{BT} commit {BT}{self.sha1}{BT}\n"
            f"- **Plan Status:** {BT}COMPLETED ({self.sha2}){BT}\n",
            encoding="utf-8",
        )
        # New-style proposed plan with "Base commit:"
        (self.root / "actions" / "plan-new-1.md").write_text(
            f"# Fix Plan\n"
            f"- **Base commit:** {BT}{self.sha1}{BT}\n"
            f"- **Plan Status:** {BT}COMPLETED ({self.sha2}){BT}\n",
            encoding="utf-8",
        )
        # Plan with ONLY COMPLETED -> must NOT be used!
        (self.root / "actions" / "plan-completed-only.md").write_text(
            f"# Fix Plan\n"
            f"- **Plan Status:** {BT}COMPLETED ({self.sha2}){BT}\n",
            encoding="utf-8",
        )
        self.funcs = lib._index_functions(self.root)

    def tearDown(self) -> None:
        self.tmp.cleanup()

    def _item(self, act_id: str, target: str, source: str, section: str = "") -> lib.Item:
        return lib.Item(1, act_id, "DEFECT", q(target), "summary", source, q("APPROVED"), "mod-geometry", section)

    def test_drifted_lines_resolve_via_verdict_href_and_reaudit_suffix(self):
        # At sha1: line 4 is add_chunk (anon free), line 8 is ChordFrame::at (anon struct),
        # line 13 is Geometry::signed_area, line 16 is Geometry::angle.
        # At sha2: lines 4..16 are ALL padding comments before the first function!
        src = f"[verdict.md](../audits/fam-angle/{self.sha1}-2/verdict.md#L10)"
        self.assertEqual(lib.row_families(self._item("ACT-G-1", "nscad/src/geometry/Geometry.cpp:4", src),
                                          self.units, self.root, self.funcs), {"fam-angle"})
        self.assertEqual(lib.row_families(self._item("ACT-G-2", "nscad/src/geometry/Geometry.cpp:8", src),
                                          self.units, self.root, self.funcs), {"fam-curve"})
        self.assertEqual(lib.row_families(self._item("ACT-G-3", "nscad/src/geometry/Geometry.cpp:13", src),
                                          self.units, self.root, self.funcs), {"fam-angle"})
        self.assertEqual(lib.row_families(self._item("ACT-G-4", "nscad/src/geometry/Geometry.cpp:16", src),
                                          self.units, self.root, self.funcs), {"fam-angle"})

    def test_proposed_plan_priority_and_completed_never_used(self):
        # Old plan: Planned Against / Audited Kernel Commit = sha1 (NOT COMPLETED sha2)
        it_old = self._item("ACT-G-42", "nscad/src/geometry/Geometry.cpp:19",
                            "[plan-old-2.md](plan-old-2.md#L71)",
                            section=f"### {BT}mod-geometry{BT} ({BT}plan-old-2{BT} proposed)")
        self.assertEqual(lib.resolve_row_commit(it_old, self.root), self.sha1)
        self.assertEqual(lib.row_families(it_old, self.units, self.root, self.funcs), {"fam-curve"})

        # New plan: Base commit = sha1
        it_new = self._item("ACT-G-43", "nscad/src/geometry/Geometry.cpp:16",
                            "[plan-new-1.md](plan-new-1.md#L42)",
                            section=f"### {BT}mod-geometry{BT} ({BT}plan-new-1{BT} proposed)")
        self.assertEqual(lib.resolve_row_commit(it_new, self.root), self.sha1)
        self.assertEqual(lib.row_families(it_new, self.units, self.root, self.funcs), {"fam-angle"})

        # Plan with only COMPLETED and non-commit section -> fail closed UnitScopeError
        it_bad = self._item("ACT-G-44", "nscad/src/geometry/Geometry.cpp:19",
                            "[plan-completed-only.md](plan-completed-only.md#L10)",
                            section=f"### {BT}mod-geometry{BT} ({BT}plan-completed-only{BT} proposed)")
        self.assertIsNone(lib.resolve_row_commit(it_bad, self.root))
        with self.assertRaises(lib.UnitScopeError):
            lib.row_families(it_bad, self.units, self.root, self.funcs)

    def test_deleted_function_fails_closed(self):
        # Line 22 at sha1 is legacy_only, which was removed in sha2 -> must raise UnitScopeError
        src = f"[verdict.md](../audits/fam-angle/{self.sha1}/verdict.md#L22)"
        it = self._item("ACT-G-50", "nscad/src/geometry/Geometry.cpp:22", src)
        with self.assertRaises(lib.UnitScopeError):
            lib.row_families(it, self.units, self.root, self.funcs)

    def test_row_symbols_and_archive_rowview_use_commit_resolution(self):
        sys.path.insert(0, str(SCRIPTS))
        import archive_audit as aa
        import plan_batches as pb

        idx = pb.Index(json.loads((self.root / "wiki" / "_generated" / "codebase_index.json").read_text(encoding="utf-8")))
        src = f"[verdict.md](../audits/fam-angle/{self.sha1}/verdict.md#L10)"
        it = self._item("ACT-G-60", "nscad/src/geometry/Geometry.cpp:16", src)
        self.assertEqual(pb.row_symbols(it, idx, self.root), {"k_ang"})

        # _RowView carries section fallback when source has no Markdown href
        rv = aa._RowView(
            {"id": "ACT-G-61", "target": q("nscad/src/geometry/Geometry.cpp:19"), "summary": "s", "source": "Item 1"},
            section=f"### {BT}mod-geometry{BT} ({BT}{self.sha1}-2{BT})",
        )
        self.assertEqual(lib.row_families(rv, self.units, self.root, self.funcs), {"fam-curve"})

    def test_live_repo_backlog_resolution_invariants(self):
        sys.path.insert(0, str(SCRIPTS))
        import plan_batches as pb
        import unit_backlog as ub

        root = lib.DEFAULT_ROOT
        if not (root / "actions" / "backlog.md").is_file():
            self.skipTest("live repo backlog missing")
        units = lib.load_units(root)
        funcs = lib._index_functions(root)
        bl = lib.Backlog(lib.read_text(root / "actions" / "backlog.md"))

        row42 = bl.find("ACT-GEOMETRY-042")
        row43 = bl.find("ACT-GEOMETRY-043")
        row70 = bl.find("ACT-GEOMETRY-070")
        row72 = bl.find("ACT-GEOMETRY-072")
        self.assertIsNotNone(row42)
        self.assertIsNotNone(row43)
        self.assertIsNotNone(row70)
        self.assertIsNotNone(row72)
        self.assertEqual(lib.resolve_row_commit(row42, root), "1627967")
        self.assertEqual(lib.resolve_row_commit(row43, root), "6cc6630")
        self.assertEqual(lib.resolve_row_commit(row70, root), "1627967")
        self.assertEqual(lib.resolve_row_commit(row72, root), "6cc6630")

        # Resolve current refreshed Targets directly to their exact functions, not just family set
        fns42 = lib.resolve_target_functions(row42, "nscad/src/geometry/Geometry.cpp", 835, 835, funcs, root)
        fns43 = lib.resolve_target_functions(row43, "nscad/src/geometry/Geometry.cpp", 867, 867, funcs, root)
        fns70 = lib.resolve_target_functions(row70, "nscad/src/geometry/Geometry.cpp", 707, 719, funcs, root)
        fns72 = lib.resolve_target_functions(row72, "nscad/src/geometry/Geometry.cpp", 672, 683, funcs, root)
        self.assertEqual([f["qualified_name"] for f in fns42], ["nscad::kernel::intersect_line_circle"])
        self.assertEqual([f["qualified_name"] for f in fns43], ["nscad::kernel::intersect_circle_circle"])
        self.assertEqual([f["qualified_name"] for f in fns70], ["nscad::kernel::arc_segment_bounds"])
        self.assertEqual([f["qualified_name"] for f in fns72], ["nscad::kernel::tessellate_polyline"])
        self.assertEqual(lib.row_families(row42, units, root, funcs), {"ga-tessellate-curves"})
        self.assertEqual(lib.row_families(row43, units, root, funcs), {"ga-tessellate-curves"})
        self.assertEqual(lib.row_families(row70, units, root, funcs), {"ga-tessellate-curves"})
        self.assertEqual(lib.row_families(row72, units, root, funcs), {"ga-tessellate-curves"})

        # Out-of-range lines on an unstamped historical commit (335f131 has 694 lines) must fail closed, never clamp
        unstamped = self._item(
            "ACT-GEOMETRY-942",
            "`nscad/src/geometry/Geometry.cpp:758`",
            "[plan-ga-distance-intersect-2.md](plan-ga-distance-intersect-2.md#L71)",
        )
        self.assertEqual(lib.resolve_row_commit(unstamped, root), "335f131")
        with self.assertRaises(lib.UnitScopeError):
            lib.resolve_target_functions(unstamped, "nscad/src/geometry/Geometry.cpp", 758, 758, funcs, root)

        # unit_backlog.py must filter function-family units by row_families()
        ub_bulge = ub.build(root, "ga-bulge-arc", ["OPEN"])
        self.assertEqual(ub_bulge["count"], 0, ub_bulge["items"])
        ub_tess = ub.build(root, "ga-tessellate-curves", ["OPEN"])
        closed_carry_overs = (row42, row43, row70, row72)
        for row in closed_carry_overs:
            self.assertEqual(row.status, "FIXED")
        tess_open_ids = {it["id"] for it in ub_tess["items"]}
        for row in closed_carry_overs:
            self.assertNotIn(row.act_id, tess_open_ids)
        for it in ub_tess["items"]:
            live_row = bl.find(it["id"])
            self.assertIsNotNone(live_row)
            self.assertIn("ga-tessellate-curves", lib.row_families(live_row, units, root, funcs))

        batches_gaco, rem_gaco = pb.compute_batches(root, "ga-angle-clip-offset")
        self.assertEqual(batches_gaco, [])
        self.assertEqual(rem_gaco, 0)

        batches_gadi, rem_gadi = pb.compute_batches(root, "ga-distance-intersect")
        self.assertEqual(batches_gadi, [])
        self.assertEqual(rem_gadi, 0)

    def test_live_grip_points_overloads_stay_distinct(self):
        root = lib.DEFAULT_ROOT
        if not (root / "wiki" / "_generated" / "codebase_index.json").is_file():
            self.skipTest("live index missing")
        funcs = lib._index_functions(root)
        head = lib.nscad_head(root)
        self.assertIsNotNone(head)
        src = f"[verdict.md](../audits/edit-grip/{head}/verdict.md#L1)"
        it18 = self._item("ACT-EDIT-1", "nscad/src/edit/Grip.cpp:18", src)
        it147 = self._item("ACT-EDIT-2", "nscad/src/edit/Grip.cpp:147", src)
        f18 = lib.resolve_target_functions(it18, "nscad/src/edit/Grip.cpp", 18, 18, funcs, root)
        f147 = lib.resolve_target_functions(it147, "nscad/src/edit/Grip.cpp", 147, 147, funcs, root)
        self.assertEqual(len(f18), 1)
        self.assertEqual(len(f147), 1)
        self.assertEqual(f18[0]["line"], 18)
        self.assertEqual(f147[0]["line"], 147)
        self.assertNotEqual(f18[0]["key"], f147[0]["key"])

    def test_ambiguous_same_file_overloads_fail_closed_everywhere(self):
        sys.path.insert(0, str(SCRIPTS))
        import audit_stage
        import verify_audit_units as vau

        # 1) _match_index_function narrows by const and arity, and fails closed when still ambiguous
        ffuncs = [
            {
                "key": "__ZN1A3fooEi",
                "qualified_name": "A::foo",
                "name": "foo",
                "signature": "void (int)",
                "params": [{"name": "x", "type": "int"}],
                "file": "src/a.cpp",
                "line": 10,
                "layer": "src",
                "is_definition": True,
            },
            {
                "key": "__ZNK1A3fooEi",
                "qualified_name": "A::foo",
                "name": "foo",
                "signature": "void (int) const",
                "params": [{"name": "x", "type": "int"}],
                "file": "src/a.cpp",
                "line": 20,
                "layer": "src",
                "is_definition": True,
            },
        ]
        pf_const = {
            "ns_parts": [],
            "class_parts": ["A"],
            "owner_qual": "",
            "short_name": "foo",
            "is_const": True,
            "param_types": ["int"],
        }
        got = lib._match_index_function(pf_const, ffuncs)
        self.assertEqual([g["key"] for g in got], ["__ZNK1A3fooEi"])

        # Two unnarrowable overloads with identical const/params (different mangled keys) -> fail closed
        ambig_ffuncs = [
            {
                "key": "__ZN1A3barEl",
                "qualified_name": "A::bar",
                "name": "bar",
                "signature": "void (long)",
                "file": "src/a.cpp",
                "line": 30,
                "layer": "src",
                "is_definition": True,
            },
            {
                "key": "__ZN1A3barEx",
                "qualified_name": "A::bar",
                "name": "bar",
                "signature": "void (long)",
                "file": "src/a.cpp",
                "line": 40,
                "layer": "src",
                "is_definition": True,
            },
        ]
        pf_ambig = {
            "ns_parts": [],
            "class_parts": ["A"],
            "owner_qual": "",
            "short_name": "bar",
            "is_const": False,
            "param_types": ["long"],
        }
        with self.assertRaises(lib.UnitScopeError):
            lib._match_index_function(pf_ambig, ambig_ffuncs)

        # 2) audit_stage.unit_functions fails closed on ambiguous qualified_name, succeeds with mangled key
        idx_data = {"functions": ffuncs}
        bad_unit = {"id": "u1", "files": ["nscad/src/a.cpp"], "functions": ["A::foo"]}
        with self.assertRaises(ValueError):
            audit_stage.unit_functions(bad_unit, idx_data)
        good_unit = {"id": "u1", "files": ["nscad/src/a.cpp"], "functions": ["__ZNK1A3fooEi"]}
        got_u = audit_stage.unit_functions(good_unit, idx_data)
        self.assertEqual([g["key"] for g in got_u], ["__ZNK1A3fooEi"])

        # 3) verify_audit_units rejects ambiguous qualified_name in functions list, accepts mangled keys
        with tempfile.TemporaryDirectory() as td:
            tr = Path(td)
            (tr / "wiki" / "sources").mkdir(parents=True)
            (tr / "wiki" / "sources" / "mod-a.md").write_text("# card\n", encoding="utf-8")
            old_root = vau.ROOT_DIR
            try:
                vau.ROOT_DIR = tr
                idx_full = {
                    "source_commit": "abc1234",
                    "files": [{"path": "src/a.cpp", "layer": "src", "lines": 50}],
                    "functions": ffuncs,
                }
                units_ambig = {
                    "source_commit": "abc1234",
                    "vertical_units": [
                        {"id": "u-a", "card": "wiki/sources/mod-a.md", "files": ["nscad/src/a.cpp"],
                         "functions": ["A::foo"]},
                        {"id": "u-b", "card": "wiki/sources/mod-a.md", "files": ["nscad/src/a.cpp"],
                         "functions": ["__ZNK1A3fooEi"]},
                    ],
                    "horizontal_units": [],
                }
                errs_bad, _ = vau.validate_catalog(units_ambig, idx_full)
                self.assertTrue(any("ambiguous function" in e for e in errs_bad), errs_bad)

                units_ok = {
                    "source_commit": "abc1234",
                    "vertical_units": [
                        {"id": "u-a", "card": "wiki/sources/mod-a.md", "files": ["nscad/src/a.cpp"],
                         "functions": ["__ZN1A3fooEi"]},
                        {"id": "u-b", "card": "wiki/sources/mod-a.md", "files": ["nscad/src/a.cpp"],
                         "functions": ["__ZNK1A3fooEi"]},
                    ],
                    "horizontal_units": [],
                }
                errs_ok, _ = vau.validate_catalog(units_ok, idx_full)
                self.assertEqual(errs_ok, [])
            finally:
                vau.ROOT_DIR = old_root


if __name__ == "__main__":
    unittest.main()
