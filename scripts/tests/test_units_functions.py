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


if __name__ == "__main__":
    unittest.main()
