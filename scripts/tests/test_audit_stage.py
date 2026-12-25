"""
Tests for scripts/audit_stage.py --tables (13-class tables, batches, lists, pass manifests).

The script under test is taken from NSCAD_SCRIPTS_DIR (default: the parent of this folder):
  NSCAD_SCRIPTS_DIR=/path/to/scripts python3 -m unittest discover -s scripts/tests -v

Fixture functions (file src/demo/Demo.cpp unless noted), in line order:
  F01 f_scalar    double (double, double)                        lines 10
  F02 f_int       int (int, unsigned int, bool, Mode)            Mode is an enum
  F03 f_ptr       void (const Point2D *, std::size_t)
  F04 f_vec       double (const std::vector<Point2D> &)
  F05 f_out       bool (const Point2D &, const Point2D &, Point2D &)
  F06 f_alias_bad bool (const Point2D &, double &)
  F07 A::m1       double (double)                                struct A
  F08 A::m2       double (double)                                struct A
  F09 B::n1       double (double)                                struct B
  F10 g_other     double (double)                                file src/demo/Other.cpp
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
SCRIPT = SCRIPTS / "audit_stage.py"
ROOT = SCRIPTS.parent

INTERNAL = ["angle_reduce.hpp", "ascii_utils.hpp", "attribute_ids.hpp", "attribute_persistence.hpp",
            "block_resolve.hpp", "edit_guards.hpp", "edit_internal.hpp", "exact_crossing.hpp",
            "exact_orient.hpp", "json_dom.hpp", "layer_rules.hpp", "loop_width.hpp", "name_checks.hpp",
            "offset_construction.hpp", "partial_bulge.hpp", "persistence_entities.hpp",
            "polygon_boolean_internal.hpp", "polygon_internal.hpp", "refint.hpp", "reserve.hpp",
            "semantic_check.hpp", "semantic_persistence.hpp", "text_angle.hpp", "tolerance.hpp"]


def write(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


def fn(name, line, params, file="src/demo/Demo.cpp", qn=None, callees=None, callers=None, tests=None):
    sig_types = ", ".join(t for _, t in params)
    return {"key": "k_" + name, "qualified_name": qn or ("nscad::kernel::" + name), "name": name,
            "signature": f"void ({sig_types})", "file": file, "line": line, "is_definition": True,
            "layer": "src", "module": "demo", "params": [{"name": n, "type": t} for n, t in params],
            "callees": callees or [], "callers": callers or [], "direct_tests": tests or []}


def fixture_functions():
    return [
        fn("f_scalar", 10, [("a", "double"), ("b", "double")]),
        fn("f_int", 20, [("i", "int"), ("u", "unsigned int"), ("flag", "bool"), ("m", "Mode")]),
        fn("f_ptr", 30, [("pts", "const Point2D *"), ("count", "std::size_t")]),
        fn("f_vec", 40, [("poly", "const std::vector<Point2D> &")], tests=["tests/demo/vec.cpp"]),
        fn("f_out", 50, [("p", "const Point2D &"), ("q", "const Point2D &"), ("out", "Point2D &")]),
        fn("f_alias_bad", 60, [("p", "const Point2D &"), ("len", "double &")]),
        fn("m1", 70, [("x", "double")], qn="nscad::kernel::A::m1"),
        fn("m2", 80, [("x", "double")], qn="nscad::kernel::A::m2"),
        fn("n1", 90, [("x", "double")], qn="nscad::kernel::B::n1"),
        fn("g_other", 10, [("x", "double")], file="src/demo/Other.cpp",
           callers=["k_outside"]),
    ]


class StageCase(unittest.TestCase):
    def setUp(self):
        self.root = Path(tempfile.mkdtemp(prefix="audit-stage-"))
        funcs = fixture_functions()
        funcs.append({"key": "k_outside", "qualified_name": "nscad::kernel::outside", "name": "outside",
                      "signature": "void ()", "file": "src/other/Outside.cpp", "line": 5,
                      "is_definition": True, "layer": "src", "module": "other", "params": [],
                      "callees": ["k_g_other"], "callers": []})
        funcs.append({"key": "k_help", "qualified_name": "nscad::kernel::detail::tol_eq", "name": "tol_eq",
                      "signature": "bool (double, double)", "file": "src/internal/tolerance.hpp", "line": 12,
                      "is_definition": True, "layer": "src", "module": "internal", "params": []})
        funcs.append({"key": "k_ang", "qualified_name": "nscad::kernel::detail::reduce_large_angle", "name": "reduce_large_angle",
                      "signature": "double (double)", "file": "src/internal/angle_reduce.hpp", "line": 33,
                      "is_definition": True, "layer": "src", "module": "internal", "params": []})
        funcs.append({"key": "k_fin", "qualified_name": "nscad::kernel::internal::all_finite", "name": "all_finite",
                      "signature": "bool (double)", "file": "src/internal/polygon_internal.hpp", "line": 17,
                      "is_definition": True, "layer": "src", "module": "internal", "params": []})
        funcs.append({"key": "k_json", "qualified_name": "nscad::kernel::detail::json_parse", "name": "json_parse",
                      "signature": "bool ()", "file": "src/internal/json_dom.hpp", "line": 40,
                      "is_definition": True, "layer": "src", "module": "internal", "params": []})
        files = [{"path": "src/internal/" + n, "layer": "src", "lines": 10, "module": "internal"} for n in INTERNAL]
        write(self.root / "nscad" / "src" / "demo" / "Demo.cpp",
              '#include "internal/tolerance.hpp"\n// #include "internal/refint.hpp"\nvoid f_vec() {}\n')
        write(self.root / "nscad" / "src" / "demo" / "Other.cpp",
              'void g_other() {}\n')
        index = {"schema_version": "1.1", "source_commit": "abc1234", "functions": funcs, "files": files,
                 "types": [{"qualified_name": "nscad::kernel::Mode", "name": "Mode", "kind": "enum",
                            "file": "include/nscad/demo.hpp", "line": 9, "module": "demo"}]}
        write(self.root / "wiki" / "_generated" / "codebase_index.json", json.dumps(index))
        units = {"vertical_units": [
            {"id": "demo", "archive_dir": "audits/demo", "card": "wiki/sources/mod-demo.md",
             "status": "PENDING", "files": ["nscad/src/demo/Demo.cpp", "nscad/src/demo/Other.cpp"]},
            {"id": "demo-empty", "archive_dir": "audits/demo-empty", "card": "wiki/sources/mod-demo.md",
             "status": "PENDING", "files": ["nscad/src/demo/Demo.cpp"], "functions": []}],
            "horizontal_units": []}
        write(self.root / "audits" / "units.json", json.dumps(units))
        write(self.root / "lessons.md", "\n".join([
            "# lessons", "",
            "## Kernel Design Tree", "",
            "- **1. Numeric Foundation**",
            "  - **1.4 Trig**",
            "    - Helper: `detail::reduce_large_angle` (`nscad/src/internal/angle_reduce.hpp:33`).",
            "- **2. Failure Channels**",
            "  - **2.1 NaN Rejection**",
            "    - Helper: `all_finite` (`nscad/src/internal/polygon_internal.hpp:17`).",
            "- **4. Unit-Group Layers**",
            "  - **4.4 Persistence**",
            "    - Helper: `json_parse` (`nscad/src/internal/json_dom.hpp:40`).",
            "",
            "## Records", "",
            "### LES-DEMO-001 demo lesson", "",
            "- Mentions nscad/src/demo/Demo.cpp:10.", "",
            "### LES-DEMO-002 other lesson", "",
            "- Mentions nothing relevant.", "",
            "### LES-DEMO-003 by name", "",
            "- Mentions f_vec behaviour.", ""]))
        shutil.copytree(ROOT / "packs", self.root / "packs")
        self.out = self.root / "out"

    def tearDown(self):
        shutil.rmtree(self.root, ignore_errors=True)

    def run_tables(self, unit="demo", out=None):
        return subprocess.run([sys.executable, str(SCRIPT), "--tables", "--unit", unit,
                               "--root", str(self.root), "--out", str(out or self.out)],
                              capture_output=True, text=True)

    def cells(self):
        lines = (self.out / "cells.tsv").read_text(encoding="utf-8").splitlines()
        head = lines[0].split("\t")
        return [dict(zip(head, ln.split("\t"))) for ln in lines[1:]]

    def status(self, cell_id):
        hits = [c["status"] for c in self.cells() if c["cell_id"] == cell_id]
        self.assertEqual(len(hits), 1, cell_id)
        return hits[0]

    def test_runs(self):
        p = self.run_tables()
        self.assertEqual(p.returncode, 0, p.stderr)
        for name in ("cells.tsv", "batches.tsv", "lists.tsv"):
            self.assertTrue((self.out / name).is_file(), name)

    def test_scalar_double_classes(self):
        self.assertEqual(self.run_tables().returncode, 0)
        for k in (1, 2, 3, 4, 5):
            self.assertEqual(self.status(f"F01.a.C{k}"), "ACTIVE")
        # Class 6 is NA_SCRIPT on a scalar double; class 11 is ACTIVE (two numeric params).
        self.assertEqual(self.status("F01.a.C6"), "NA_SCRIPT")
        self.assertEqual(self.status("F01.b.C6"), "NA_SCRIPT")
        self.assertEqual(self.status("F01.C11"), "ACTIVE")
        self.assertEqual(self.status("F01.a.C7"), "NA_SCRIPT")
        # two same-type inputs
        self.assertEqual(self.status("F01.C8"), "ACTIVE")
        self.assertEqual(self.status("F01.C9"), "ACTIVE")
        self.assertEqual(self.status("F01.C10"), "ACTIVE")
        # no out param
        self.assertEqual(self.status("F01.C12"), "NA_SCRIPT")
        self.assertEqual(self.status("F01.C13"), "NA_SCRIPT")

    def test_integer_bool_enum(self):
        self.assertEqual(self.run_tables().returncode, 0)
        for k in (1, 2, 3, 5):
            self.assertEqual(self.status(f"F02.i.C{k}"), "NA_SCRIPT")
            self.assertEqual(self.status(f"F02.flag.C{k}"), "NA_SCRIPT")
            self.assertEqual(self.status(f"F02.m.C{k}"), "NA_SCRIPT")
        self.assertEqual(self.status("F02.i.C4"), "ACTIVE")       # signed int
        self.assertEqual(self.status("F02.u.C4"), "NA_SCRIPT")    # unsigned int
        self.assertEqual(self.status("F02.flag.C4"), "NA_SCRIPT")
        self.assertEqual(self.status("F02.m.C4"), "NA_SCRIPT")
        self.assertEqual(self.status("F02.C9"), "NA_SCRIPT")      # no float input

    def test_pointer_count_and_container(self):
        self.assertEqual(self.run_tables().returncode, 0)
        self.assertEqual(self.status("F03.pts.C7"), "ACTIVE")
        self.assertEqual(self.status("F03.pts.C6"), "ACTIVE")     # pointer+count
        self.assertEqual(self.status("F03.count.C7"), "NA_SCRIPT")
        self.assertEqual(self.status("F03.C11"), "ACTIVE")
        self.assertEqual(self.status("F04.poly.C6"), "ACTIVE")
        self.assertEqual(self.status("F04.poly.C7"), "NA_SCRIPT")  # reference, not pointer
        self.assertEqual(self.status("F04.C8"), "ACTIVE")          # container
        self.assertEqual(self.status("F04.C10"), "ACTIVE")

    def test_out_param_and_aliasing(self):
        self.assertEqual(self.run_tables().returncode, 0)
        self.assertEqual(self.status("F05.C12"), "ACTIVE")
        self.assertEqual(self.status("F05.C13"), "ACTIVE")         # out Point2D& vs input Point2D
        self.assertEqual(self.status("F05.out.C1"), "ACTIVE")      # non-const ref is still a row
        self.assertEqual(self.status("F06.C12"), "ACTIVE")
        self.assertEqual(self.status("F06.C13"), "NA_SCRIPT")      # out double& vs input Point2D

    def test_helpers_narrowed_five_sources(self):
        self.assertEqual(self.run_tables().returncode, 0)
        rows = [ln.split("\t") for ln in (self.out / "lists.tsv").read_text(encoding="utf-8").splitlines()[1:]]
        helper_files = {r[2] for r in rows if r[0] == "HELPER"}
        self.assertEqual(helper_files, {
            "nscad/src/internal/tolerance.hpp",
            "nscad/src/internal/angle_reduce.hpp",
            "nscad/src/internal/polygon_internal.hpp",
        })
        self.assertNotIn("nscad/src/internal/json_dom.hpp", helper_files)
        self.assertNotIn("nscad/src/internal/refint.hpp", helper_files)

    def test_existing_tests_text_fallback(self):
        write(self.root / "nscad" / "tests" / "demo" / "fallback.cpp", "void t() { f_scalar(1.0, 2.0); }\n")
        write(self.root / "nscad" / "tests" / "demo" / "comment_only.cpp", "// f_scalar(1.0, 2.0);\n")
        self.assertEqual(self.run_tables().returncode, 0)
        rows = [ln.split("\t") for ln in (self.out / "lists.tsv").read_text(encoding="utf-8").splitlines()[1:]]
        tests = {r[2]: r[3] for r in rows if r[0] == "TESTS"}
        self.assertEqual(tests.get("nscad/tests/demo/vec.cpp"), "direct AST test")
        self.assertEqual(tests.get("nscad/tests/demo/fallback.cpp"), "text ref in nscad/tests")
        self.assertNotIn("nscad/tests/demo/comment_only.cpp", tests)
        self.assertFalse(self.manifest("existing-tests")["empty"])

    def test_existing_tests_static_method_requires_owner_qualification(self):
        idx_path = self.root / "wiki" / "_generated" / "codebase_index.json"
        index = json.loads(idx_path.read_text(encoding="utf-8"))
        sa = fn("signed_area", 99, [("pts", "const Point2D &")], file="src/demo/Demo.cpp")
        sa["kind"] = "CXXMethodDecl"
        sa["is_static_method"] = True
        sa["owner_type"] = "nscad::kernel::Geometry"
        index["functions"] = [sa]
        write(idx_path, json.dumps(index))
        write(self.root / "nscad" / "tests" / "demo" / "geom_hit.cpp", "void t() { Geometry::signed_area(p); }\n")
        write(self.root / "nscad" / "tests" / "demo" / "member_miss.cpp", "void t() { loop.signed_area(); }\n")
        write(self.root / "nscad" / "tests" / "demo" / "other_owner.cpp", "void t() { Polygon2D::signed_area(); }\n")
        write(self.root / "nscad" / "tests" / "demo" / "free_miss.cpp", "void t() { signed_area(region); }\n")
        self.assertEqual(self.run_tables().returncode, 0)
        rows = [ln.split("\t") for ln in (self.out / "lists.tsv").read_text(encoding="utf-8").splitlines()[1:]]
        tests = {r[2] for r in rows if r[0] == "TESTS"}
        self.assertIn("nscad/tests/demo/geom_hit.cpp", tests)
        self.assertNotIn("nscad/tests/demo/member_miss.cpp", tests)
        self.assertNotIn("nscad/tests/demo/other_owner.cpp", tests)
        self.assertNotIn("nscad/tests/demo/free_miss.cpp", tests)

    def test_parallel_containers_c11_and_threshold_straddle_c10_rules(self):
        idx_path = self.root / "wiki" / "_generated" / "codebase_index.json"
        index = json.loads(idx_path.read_text(encoding="utf-8"))
        f_par = fn("par_fn", 1, [("poly", "const std::vector<Point2D> &"), ("insets", "std::span<const double>")],
                   file="src/demo/Rules.cpp")
        f_thr = fn("thr_fn", 4, [("dx", "double")], file="src/demo/Rules.cpp")
        index["functions"] = [f_par, f_thr]
        write(idx_path, json.dumps(index))
        write(self.root / "nscad" / "src" / "demo" / "Rules.cpp", "\n".join([
            "void par_fn(const std::vector<Point2D>&, std::span<const double>) {",
            "}",
            "",
            "bool thr_fn(double dx) {",
            "    return policy::is_zero(dx);",
            "}",
        ]) + "\n")
        units = json.loads((self.root / "audits" / "units.json").read_text(encoding="utf-8"))
        units["vertical_units"][0]["files"] = ["nscad/src/demo/Rules.cpp"]
        write(self.root / "audits" / "units.json", json.dumps(units))
        self.assertEqual(self.run_tables().returncode, 0)
        by_id = {c["cell_id"]: c for c in self.cells()}
        self.assertEqual(by_id["F01.C11"]["status"], "ACTIVE")
        self.assertIn("parallel_containers", by_id["F01.C11"]["rule"])
        self.assertEqual(by_id["F02.C10"]["status"], "ACTIVE")
        self.assertIn("threshold_straddle:is_zero", by_id["F02.C10"]["rule"])

    def test_lists(self):
        self.assertEqual(self.run_tables().returncode, 0)
        rows = [ln.split("\t") for ln in (self.out / "lists.tsv").read_text(encoding="utf-8").splitlines()[1:]]
        lessons = sorted(r[1] for r in rows if r[0] == "LESSONS")
        self.assertEqual(lessons, ["LES-DEMO-001", "LES-DEMO-003"])
        tests = [r for r in rows if r[0] == "TESTS"]
        self.assertEqual([r[2] for r in tests], ["nscad/tests/demo/vec.cpp"])
        callers = [r for r in rows if r[0] == "CALLER"]
        self.assertEqual([r[2] for r in callers], ["nscad::kernel::outside"])

    def batches(self):
        lines = (self.out / "batches.tsv").read_text(encoding="utf-8").splitlines()[1:]
        return [ln.split("\t") for ln in lines]

    def test_budget_50_and_grouping(self):
        self.assertEqual(self.run_tables().returncode, 0)
        b = self.batches()
        # Hand count of ACTIVE cells per function (see module docstring order):
        # F01 2*5 + 4 = 14; F02 (i: C4) + (u: none) ... computed by the script and checked by sum.
        total = sum(int(r[2]) for r in b)
        active = sum(1 for c in self.cells() if c["status"] == "ACTIVE")
        self.assertEqual(total, active)
        for r in b[:-1]:
            self.assertLessEqual(int(r[2]), 50)
        where = {}
        for r in b:
            for f in r[3].split(","):
                where[f] = r[0]
        self.assertEqual(where["nscad::kernel::A::m1"], where["nscad::kernel::A::m2"])

    def test_budget_splits(self):
        cj = self.root / "packs" / "nscad" / "classes.json"
        data = json.loads(cj.read_text(encoding="utf-8"))
        data["cell_budget"] = 12
        cj.write_text(json.dumps(data), encoding="utf-8")
        self.assertEqual(self.run_tables().returncode, 0)
        b = self.batches()
        self.assertGreater(len(b), 1)
        where = {}
        for r in b:
            for f in r[3].split(","):
                where[f] = r[0]
        self.assertEqual(where["nscad::kernel::A::m1"], where["nscad::kernel::A::m2"])

    def manifest(self, pid):
        return json.loads((self.out / "passes" / f"{pid}.json").read_text(encoding="utf-8"))

    def test_pass_manifests(self):
        self.assertEqual(self.run_tables().returncode, 0)
        ids = ["probe-matrix", "oracle-math", "siblings", "helpers", "lessons",
               "copy-sweep", "caller-impact", "existing-tests"]
        for pid in ids:
            m = self.manifest(pid)
            self.assertEqual(m["pass"], pid)
            self.assertIn("empty", m)
        self.assertFalse(self.manifest("helpers")["empty"])
        self.assertFalse(self.manifest("lessons")["empty"])
        # copy-sweep input is the findings, known only after wave 1: not decided here
        self.assertFalse(self.manifest("copy-sweep")["empty"])

    def test_no_overwrite(self):
        self.assertEqual(self.run_tables().returncode, 0)
        before = (self.out / "cells.tsv").read_bytes()
        p = self.run_tables()
        self.assertNotEqual(p.returncode, 0)
        self.assertEqual((self.out / "cells.tsv").read_bytes(), before)

    def test_deterministic(self):
        self.assertEqual(self.run_tables().returncode, 0)
        other = self.root / "out2"
        self.assertEqual(self.run_tables(out=other).returncode, 0)
        for name in ("cells.tsv", "batches.tsv", "lists.tsv"):
            self.assertEqual((self.out / name).read_bytes(), (other / name).read_bytes())

    def test_merge_links_pass_artifacts_in_scope(self):
        import audit_stage
        adir = self.root / "audit_merge"
        (adir / "passes" / "helpers").mkdir(parents=True)
        (adir / "passes" / "helpers" / "report.md").write_text(
            "- helper checked FINDING F-1 USED_BY=none CONTRACT=WRONG EV:SOURCE nscad/src/demo.cpp:1\n",
            encoding="utf-8",
        )
        (adir / "passes" / "siblings").mkdir(parents=True)
        (adir / "passes" / "siblings" / "report.md").write_text(
            "- sibling body text FINDING F-1 CONTRACT=WRONG EV:SOURCE nscad/src/demo.cpp:2\n",
            encoding="utf-8",
        )
        (adir / "wave1-summary.md").write_text("# Wave 1\n", encoding="utf-8")
        out = audit_stage.merge_outputs(self.root, "demo", adir)
        internal = out["internal.md"]
        scope = internal.split("## Scope", 1)[1].split("## Findings", 1)[0]
        self.assertIn("Format: staged-index-v2", scope)
        self.assertIn("### Pass index", scope)
        self.assertIn("### NA_JUSTIFIED", scope)
        self.assertIn("[wave1-summary.md](wave1-summary.md)", scope)
        self.assertIn("[na-justified.md](na-justified.md)", scope)
        self.assertIn("[passes/helpers/report.md](passes/helpers/report.md)", scope)
        self.assertIn("helpers:F-1", internal)
        self.assertIn("siblings:F-1", internal)
        self.assertNotIn("sibling body text FINDING F-1", internal)
        self.assertEqual(internal.count("EV:SOURCE nscad/src/demo.cpp:1"), 1)

    def test_merge_refreshes_derived_files_in_place(self):
        import audit_stage
        adir = self.root / "audit_merge_refresh"
        h_rep = adir / "passes" / "helpers" / "report.md"
        h_rep.parent.mkdir(parents=True)
        h_rep.write_text("- first FINDING F-1 USED_BY=none CONTRACT=WRONG EV:SOURCE nscad/src/demo.cpp:1\n",
                         encoding="utf-8")
        self.assertEqual(audit_stage.run_merge(self.root, "demo", adir), 0)
        self.assertIn("first", (adir / "internal.md").read_text(encoding="utf-8"))
        self.assertIn("helpers:F-1", (adir / "internal.md").read_text(encoding="utf-8"))
        h_rep.write_text("- updated FINDING F-1 USED_BY=none CONTRACT=WRONG EV:SOURCE nscad/src/demo.cpp:2\n",
                         encoding="utf-8")
        self.assertEqual(audit_stage.run_merge(self.root, "demo", adir), 0)
        merged = (adir / "internal.md").read_text(encoding="utf-8")
        self.assertIn("updated", merged)
        self.assertNotIn("first", merged)
        self.assertTrue(h_rep.is_file())

    def test_evidence_check_exempts_only_sole_none_placeholder(self):
        import evidence_check
        ctx = evidence_check.Ctx(self.root, self.root / "audit_none")
        write(self.root / "nscad" / "src" / "demo" / "Demo.cpp", "int f() { return 0; }\n")
        ok_doc = (
            "# Internal audit: demo\n\n"
            "## Scope\n\nUnit demo.\n\n"
            "## Tests inspected\n\n- none\n\n"
            "## Findings\n\n- FINDING F-1 EV:SOURCE nscad/src/demo/Demo.cpp:1\n"
        )
        _, probs_ok, _ = evidence_check.check_internal(ctx, ok_doc)
        self.assertEqual(probs_ok, [])
        bad_doc = (
            "# Internal audit: demo\n\n"
            "## Scope\n\nUnit demo.\n\n"
            "## Findings\n\n"
            "- FINDING F-1 EV:SOURCE nscad/src/demo/Demo.cpp:1\n"
            "- none\n"
        )
        _, probs_bad, _ = evidence_check.check_internal(ctx, bad_doc)
        self.assertTrue(any("has no evidence tag" in p for p in probs_bad), probs_bad)


LEAF_TYPES = {
    "Point2D": [("x", "double"), ("y", "double")],
    "Bounds2D": [("min_pt", "Point2D"), ("max_pt", "Point2D"), ("empty", "bool")],
    "Transform2D": [("m_", "std::array<double, 6>")],
    "CadEntity": [("id", "uint64_t"), ("layer", "std::string"), ("line_weight", "double"),
                  ("payload", "Payload")],
    "LineData": [("start_pt", "Point2D"), ("end_pt", "Point2D")],
    "HatchKernel": [("pattern_id", "std::string"), ("scale", "double"), ("angle_rad", "double"),
                    ("boundary_loops", "std::vector<Region>")],
    "Region": [("outer", "Polygon2D"), ("holes", "std::vector<Polygon2D>")],
    "Polygon2D": [("vertices", "std::vector<Point2D>")],
    "CadDatabase": [("entities_", "std::vector<CadEntity>"), ("cached_bounds_", "Bounds2D")],
    "CadBlock": [("entities", "std::vector<CadEntity>"), ("cached_bounds_", "Bounds2D")],
    "UndoStack": [("max_bytes_", "std::size_t")],
    "Plain": [("name", "std::string"), ("count", "int")],
}
LEAF_ALIASES = {"Payload": "std::variant<LineData, HatchKernel>"}


def method(name, line, params, owner, static, file="src/demo/Demo.cpp"):
    f = fn(name, line, params, file=file, qn="nscad::kernel::" + name)
    f["kind"] = "CXXMethodDecl"
    f["is_static_method"] = static
    f["owner_type"] = "nscad::kernel::" + owner
    return f


class LeafSolverCase(StageCase):
    """C1/C2 applicability from the shared recursive leaf solver, and implicit this."""

    def build(self, funcs, unit_files=("nscad/src/demo/Demo.cpp",)):
        types = [{"qualified_name": "nscad::kernel::" + n, "name": n, "kind": "struct",
                  "file": "include/nscad/demo.hpp", "line": 1, "module": "demo",
                  "fields": [{"name": a, "type": b} for a, b in fl]} for n, fl in LEAF_TYPES.items()]
        types += [{"qualified_name": "nscad::kernel::" + n, "name": n, "kind": "using",
                   "file": "include/nscad/demo.hpp", "line": 1, "module": "demo", "underlying": u}
                  for n, u in LEAF_ALIASES.items()]
        idx_path = self.root / "wiki" / "_generated" / "codebase_index.json"
        index = json.loads(idx_path.read_text(encoding="utf-8"))
        index["functions"] = funcs
        index["types"] = types
        write(idx_path, json.dumps(index))
        units = json.loads((self.root / "audits" / "units.json").read_text(encoding="utf-8"))
        units["vertical_units"][0]["files"] = list(unit_files)
        write(self.root / "audits" / "units.json", json.dumps(units))
        if self.out.exists():
            shutil.rmtree(self.out)
        p = self.run_tables()
        self.assertEqual(p.returncode, 0, p.stderr)

    def params_of(self, fid):
        out = []
        for c in self.cells():
            if c["cell_id"].startswith(fid + ".") and c["param"] != "-" and c["class"] == "1":
                out.append(c["param"])
        return out

    def test_string_and_plain_are_na_script(self):
        self.build([fn("f_str", 10, [("s", "const std::string &"), ("p", "const Plain &")])])
        for pid in ("s", "p"):
            self.assertEqual(self.status(f"F01.{pid}.C1"), "NA_SCRIPT")
            self.assertEqual(self.status(f"F01.{pid}.C2"), "NA_SCRIPT")

    def test_optional_point_is_active(self):
        self.build([fn("f_opt", 10, [("p", "const std::optional<Point2D> &")])])
        self.assertEqual(self.status("F01.p.C1"), "ACTIVE")
        self.assertEqual(self.status("F01.p.C2"), "ACTIVE")

    def test_opaque_context_types_are_na_script(self):
        self.build([fn("f_ctx", 10, [("db", "const CadDatabase *"), ("b", "const CadBlock &"),
                                     ("u", "UndoStack *")])])
        for pid in ("db", "b", "u"):
            self.assertEqual(self.status(f"F01.{pid}.C1"), "NA_SCRIPT", pid)
            self.assertEqual(self.status(f"F01.{pid}.C2"), "NA_SCRIPT", pid)
        rule = [c["rule"] for c in self.cells() if c["cell_id"] == "F01.db.C1"][0]
        self.assertIn("context object", rule)

    def test_hatch_kernel_and_entity_stay_active(self):
        self.build([fn("f_h", 10, [("h", "const HatchKernel &"), ("e", "const CadEntity &")])])
        for pid in ("h", "e"):
            self.assertEqual(self.status(f"F01.{pid}.C1"), "ACTIVE", pid)
            self.assertEqual(self.status(f"F01.{pid}.C2"), "ACTIVE", pid)

    def test_implicit_this(self):
        self.build([
            method("bounds", 10, [], "Polygon2D", False),
            method("area", 20, [], "Polygon2D", True),
            method("ent_bounds", 30, [("db", "const CadDatabase *")], "CadEntity", False),
            fn("free_fn", 40, [("x", "double")]),
        ])
        self.assertEqual(self.params_of("F01"), ["this: nscad::kernel::Polygon2D"])
        self.assertEqual(self.status("F01.this.C1"), "ACTIVE")
        self.assertEqual(self.params_of("F02"), [])
        self.assertEqual(self.params_of("F03"), ["this: nscad::kernel::CadEntity", "db: const CadDatabase *"])
        self.assertEqual(self.status("F03.db.C1"), "NA_SCRIPT")
        self.assertEqual(self.params_of("F04"), ["x: double"])

    def test_real_polygon_core_slice_this_and_budget(self):
        repo = ROOT
        units = json.loads((repo / "audits" / "units.json").read_text(encoding="utf-8"))
        ids = [u.get("id") for k in ("vertical_units", "horizontal_units") for u in units.get(k, [])]
        if "polygon-core-slice" not in ids:
            self.skipTest("polygon-core-slice not in this root")
        out = self.root / "pcs"
        p = subprocess.run([sys.executable, str(SCRIPT), "--tables", "--unit", "polygon-core-slice",
                            "--root", str(repo), "--out", str(out)], capture_output=True, text=True)
        self.assertEqual(p.returncode, 0, p.stderr)
        lines = (out / "cells.tsv").read_text(encoding="utf-8").splitlines()
        head = lines[0].split("\t")
        cells = [dict(zip(head, ln.split("\t"))) for ln in lines[1:]]
        self.assertTrue(any(".this." in c["cell_id"] and "Polygon2D" in c["param"] for c in cells))
        budget = json.loads((repo / "packs" / "nscad" / "classes.json").read_text(encoding="utf-8"))["cell_budget"]
        blines = (out / "batches.tsv").read_text(encoding="utf-8").splitlines()[1:]
        self.assertGreater(len(blines), 1)
        for ln in blines:
            self.assertLessEqual(int(ln.split("\t")[2]), budget, ln)

    def test_files_for_unit_owner_typed_short_names_operators_and_namespaces(self):
        sys.path.insert(0, str(SCRIPTS))
        import audit_stage  # noqa: E402

        tdir = self.root / "nscad" / "tests"
        shutil.rmtree(tdir, ignore_errors=True)
        write(tdir / "attr_ok.cpp", "TEST_CASE(A) { attribute_ops::explode_attributes_to_text(a, b); }\n")
        write(tdir / "attr_other.cpp", "TEST_CASE(B) { OtherClass::explode_attributes_to_text(a, b); }\n")
        write(tdir / "vec_at_noise.cpp", "TEST_CASE(C) { std::vector<int> v{1}; return v.at(0) == 1; }\n")
        write(tdir / "chord_at_ok.cpp", "TEST_CASE(D) { ChordFrame f{}; auto p = f.at(0.5); (void)p; }\n")
        write(tdir / "bounds_area_noise.cpp", "TEST_CASE(E) { Polygon2D unused; Bounds2D b; return b.area() == 0; }\n")
        write(tdir / "poly_area_ok.cpp", "TEST_CASE(F) { Polygon2D poly; return poly.area() == 0; }\n")
        write(tdir / "vec_index_noise.cpp", "TEST_CASE(G) { Polygon2D unused; auto x = trap.vertices[0]; (void)x; (void)unused; }\n")
        write(tdir / "poly_index_ok.cpp", "TEST_CASE(H) { Polygon2D poly; auto x = poly[0]; (void)x; }\n")

        # 1) qualified_name namespace suffix (attribute_ops::)
        fn_attr = {
            "name": "explode_attributes_to_text",
            "qualified_name": "nscad::kernel::attribute_ops::explode_attributes_to_text",
            "kind": "FunctionDecl",
            "direct_tests": [],
        }
        got_attr = [f for f, _ in audit_stage.test_files_for_unit(self.root, [fn_attr])]
        self.assertEqual(got_attr, ["nscad/tests/attr_ok.cpp"])

        # 2) short (<3 char) member method ChordFrame::at: rejects std::vector::at noise
        fn_at = {
            "name": "at",
            "qualified_name": "nscad::kernel::(anon)::ChordFrame::at",
            "kind": "CXXMethodDecl",
            "is_static_method": False,
            "owner_type": "nscad::kernel::(anon)::ChordFrame",
            "direct_tests": [],
        }
        got_at = [f for f, _ in audit_stage.test_files_for_unit(self.root, [fn_at])]
        self.assertEqual(got_at, ["nscad/tests/chord_at_ok.cpp"])

        # 3) non-static member method Polygon2D::area: rejects Bounds2D::area noise
        fn_area = {
            "name": "area",
            "qualified_name": "nscad::kernel::Polygon2D::area",
            "kind": "CXXMethodDecl",
            "is_static_method": False,
            "owner_type": "nscad::kernel::Polygon2D",
            "direct_tests": [],
        }
        got_area = [f for f, _ in audit_stage.test_files_for_unit(self.root, [fn_area])]
        self.assertEqual(got_area, ["nscad/tests/poly_area_ok.cpp"])

        # 4) member operator Polygon2D::operator[]: rejects trap.vertices[0] noise
        fn_idx = {
            "name": "operator[]",
            "qualified_name": "nscad::kernel::Polygon2D::operator[]",
            "kind": "CXXMethodDecl",
            "is_static_method": False,
            "owner_type": "nscad::kernel::Polygon2D",
            "direct_tests": [],
        }
        got_idx = [f for f, _ in audit_stage.test_files_for_unit(self.root, [fn_idx])]
        self.assertEqual(got_idx, ["nscad/tests/poly_index_ok.cpp"])

        # 5) Live repo checks: attribute_ops::explode_attributes_to_text, ChordFrame::at, Transform2D::tx
        idx_path = ROOT / "wiki" / "_generated" / "codebase_index.json"
        if idx_path.is_file():
            idx = json.loads(idx_path.read_text(encoding="utf-8"))
            def find_live(qn: str) -> dict:
                return next(f for f in idx["functions"] if f.get("qualified_name") == qn and f.get("is_definition"))

            live_attr = [f for f, _ in audit_stage.test_files_for_unit(ROOT, [find_live("nscad::kernel::attribute_ops::explode_attributes_to_text")])]
            self.assertTrue(any("attribute" in f for f in live_attr), live_attr)

            live_at = [f for f, _ in audit_stage.test_files_for_unit(ROOT, [find_live("nscad::kernel::(anon)::ChordFrame::at")])]
            self.assertEqual(live_at, [])

            live_tx = [f for f, _ in audit_stage.test_files_for_unit(ROOT, [find_live("nscad::kernel::Transform2D::tx")])]
            self.assertGreater(len(live_tx), 0)

    def test_helper_rows_handles_short_and_operator_internal_methods(self):
        sys.path.insert(0, str(SCRIPTS))
        import audit_stage  # noqa: E402

        write(self.root / "nscad" / "src" / "internal" / "mini.hpp", "struct Mini { int at(int i) const { return i; } };\n")
        write(self.root / "nscad" / "src" / "demo" / "use_mini.cpp", "void f() { Mini m; (void)m.at(1); }\n")
        write(self.root / "nscad" / "src" / "demo" / "use_vec.cpp", "void g() { std::vector<int> v; (void)v.at(1); }\n")
        idx = {
            "files": [{"path": "src/internal/mini.hpp"}],
            "functions": [{
                "key": "mini::at",
                "qualified_name": "nscad::kernel::Mini::at",
                "name": "at",
                "signature": "int (int) const",
                "file": "src/internal/mini.hpp",
                "line": 1,
                "is_definition": True,
                "kind": "CXXMethodDecl",
                "is_static_method": False,
                "owner_type": "nscad::kernel::Mini",
                "callees": [],
            }],
        }
        rows_hit = audit_stage.helper_rows(
            self.root, idx, "nscad/src/internal",
            {"files": ["nscad/src/demo/use_mini.cpp"]}, [], "lessons.md",
        )
        self.assertEqual([r[1] for r in rows_hit], ["nscad::kernel::Mini::at"])
        rows_miss = audit_stage.helper_rows(
            self.root, idx, "nscad/src/internal",
            {"files": ["nscad/src/demo/use_vec.cpp"]}, [], "lessons.md",
        )
        self.assertEqual(rows_miss, [])


if __name__ == "__main__":
    unittest.main()
