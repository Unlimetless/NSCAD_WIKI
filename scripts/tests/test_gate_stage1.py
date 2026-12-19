"""
Tests for the staged internal audit gates (Adim 5):
  scripts/gate_phase.py post-p1-pass <topic> --pass <id> [--batch K]
  scripts/gate_phase.py post-p1 and post-p2 with the staged pass outputs

The scripts under test come from NSCAD_SCRIPTS_DIR (default: the parent of this folder):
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
GATE = SCRIPTS / "gate_phase.py"
STAGE = SCRIPTS / "audit_stage.py"
ROOT = SCRIPTS.parent

INTERNAL = ["angle_reduce.hpp", "ascii_utils.hpp", "attribute_ids.hpp", "attribute_persistence.hpp",
            "block_resolve.hpp", "edit_guards.hpp", "edit_internal.hpp", "exact_crossing.hpp",
            "exact_orient.hpp", "json_dom.hpp", "layer_rules.hpp", "loop_width.hpp", "name_checks.hpp",
            "offset_construction.hpp", "partial_bulge.hpp", "persistence_entities.hpp",
            "polygon_boolean_internal.hpp", "polygon_internal.hpp", "refint.hpp", "reserve.hpp",
            "semantic_check.hpp", "semantic_persistence.hpp", "text_angle.hpp", "tolerance.hpp"]

SRC_A = """namespace nscad::kernel {
double f_a(double a, double b) {
    double s = a + b;
    if (s < 0.0) {
        return 0.0;
    }
    return s;
}

double f_b(double x) {
    // s < 0.0 only in a comment
    const char *t = "s < 0.0";
    return x * 2.0;
}
}
"""

SRC_B = """namespace nscad::kernel {
double f_c(double x) {
    double s = x;
    if (s < 0.0) {
        return -s;
    }
    return s;
}
}
"""


def write(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


def fn(name, line, params, file, callers=None, tests=None):
    sig = ", ".join(t for _, t in params)
    return {"key": "k_" + name, "qualified_name": "nscad::kernel::" + name, "name": name,
            "signature": f"double ({sig})", "file": file, "line": line, "is_definition": True,
            "layer": "src", "module": "demo", "params": [{"name": n, "type": t} for n, t in params],
            "callees": [], "callers": callers or [], "direct_tests": tests or []}


class Stage1Case(unittest.TestCase):
    def setUp(self):
        self.root = Path(tempfile.mkdtemp(prefix="gate-stage1-"))
        write(self.root / "nscad" / "src" / "demo" / "A.cpp", SRC_A)
        write(self.root / "nscad" / "src" / "demo" / "B.cpp", SRC_B)
        funcs = [
            fn("f_a", 2, [("a", "double"), ("b", "double")], "src/demo/A.cpp",
               callers=["k_out"], tests=["tests/demo/a.cpp"]),
            fn("f_b", 11, [("x", "double")], "src/demo/A.cpp"),
            fn("f_c", 2, [("x", "double")], "src/demo/B.cpp"),
            {"key": "k_out", "qualified_name": "nscad::kernel::outside", "name": "outside",
             "signature": "void ()", "file": "src/other/Outside.cpp", "line": 3, "is_definition": True,
             "layer": "src", "module": "other", "params": [], "callees": ["k_f_a"], "callers": []},
        ]
        files = [{"path": "src/internal/" + n, "layer": "src", "lines": 10, "module": "internal"} for n in INTERNAL]
        index = {"schema_version": "1.1", "source_commit": "abc1234", "functions": funcs, "files": files, "types": []}
        write(self.root / "wiki" / "_generated" / "codebase_index.json", json.dumps(index))
        units = {"vertical_units": [
            {"id": "demo", "archive_dir": "audits/demo", "card": "wiki/sources/mod-demo.md",
             "status": "PENDING", "files": ["nscad/src/demo/A.cpp", "nscad/src/demo/B.cpp"]},
            {"id": "demo-empty", "archive_dir": "audits/demo-empty", "card": "wiki/sources/mod-demo.md",
             "status": "PENDING", "files": ["nscad/src/demo/A.cpp"], "functions": []}],
            "horizontal_units": []}
        write(self.root / "audits" / "units.json", json.dumps(units))
        write(self.root / "lessons.md", "# lessons\n\n### LES-DEMO-001 demo\n\n- Mentions f_a.\n")
        shutil.copytree(ROOT / "packs", self.root / "packs")
        self.audit = self.root / "audit"
        self.tables = self.audit / "tables"
        (self.audit / "evidence").mkdir(parents=True)
        p = self.stage("demo", "--tables", "--out", str(self.tables))
        self.assertEqual(p.returncode, 0, p.stderr)
        self.build_probe_outputs()

    def tearDown(self):
        shutil.rmtree(self.root, ignore_errors=True)

    def stage(self, unit, *args):
        return subprocess.run([sys.executable, str(STAGE), *args, "--unit", unit,
                               "--root", str(self.root), "--audit-dir", str(self.audit)],
                              capture_output=True, text=True)

    def gate(self, *args, unit="demo"):
        return subprocess.run([sys.executable, str(GATE), *args[:1], unit, *args[1:],
                               "--root", str(self.root), "--audit-dir", str(self.audit)],
                              capture_output=True, text=True)

    def tsv(self, name):
        lines = (self.tables / name).read_text(encoding="utf-8").splitlines()
        head = lines[0].split("\t")
        return [dict(zip(head, ln.split("\t"))) for ln in lines[1:]]

    def build_probe_outputs(self):
        cells = self.tsv("cells.tsv")
        batches = self.tsv("batches.tsv")
        self.batches = batches
        for b in batches:
            ids = set(b["function_ids"].split(","))
            rows = ["| cell_id | status | contract | evidence |", "|---|---|---|---|"]
            for c in cells:
                if c["cell_id"].split(".")[0] not in ids:
                    continue
                if c["status"] == "NA_SCRIPT":
                    rows.append(f"| {c['cell_id']} | NA_SCRIPT | CONTRACT=NA | - |")
                else:
                    rows.append(f"| {c['cell_id']} | ACTIVE | CONTRACT=OK | EV:SOURCE nscad/src/demo/A.cpp:2 |")
            k = b["batch"]
            write(self.audit / "passes" / "probe-matrix" / f"b{k}" / "cells.md", "\n".join(rows) + "\n")

    def cell_file(self, k=1):
        return self.audit / "passes" / "probe-matrix" / f"b{k}" / "cells.md"

    def edit_cell(self, cell_id, new_line, k=1):
        f = self.cell_file(k)
        lines = f.read_text(encoding="utf-8").splitlines()
        hits = [i for i, ln in enumerate(lines) if ln.startswith(f"| {cell_id} |")]
        self.assertEqual(len(hits), 1, cell_id)
        if new_line is None:
            del lines[hits[0]]
        else:
            lines[hits[0]] = new_line
        f.write_text("\n".join(lines) + "\n", encoding="utf-8")

    def active_cell(self, k=1):
        ids = set(self.batches[k - 1]["function_ids"].split(","))
        for c in self.tsv("cells.tsv"):
            if c["status"] == "ACTIVE" and c["cell_id"].split(".")[0] in ids and ".C" in c["cell_id"]:
                return c["cell_id"]
        raise AssertionError("no active cell")

    def probe(self, k=1):
        return self.gate("post-p1-pass", "--pass", "probe-matrix", "--batch", str(k))

    def assert_pass(self, p):
        self.assertEqual(p.returncode, 0, p.stdout + p.stderr)
        self.assertIn("GATE PASSED", p.stdout)

    def assert_fail(self, p):
        self.assertNotEqual(p.returncode, 0, p.stdout + p.stderr)
        self.assertIn("GATE FAILED", p.stdout)

    def test_probe_batches_pass(self):
        for b in self.batches:
            self.assert_pass(self.probe(int(b["batch"])))

    def test_missing_cell(self):
        self.edit_cell(self.active_cell(), None)
        self.assert_fail(self.probe())

    def test_duplicate_cell(self):
        f = self.cell_file()
        cid = self.active_cell()
        line = [ln for ln in f.read_text(encoding="utf-8").splitlines() if ln.startswith(f"| {cid} |")][0]
        f.write_text(f.read_text(encoding="utf-8") + line + "\n", encoding="utf-8")
        self.assert_fail(self.probe())

    def test_changed_na_script(self):
        cid = [c["cell_id"] for c in self.tsv("cells.tsv")
               if c["status"] == "NA_SCRIPT" and c["cell_id"].split(".")[0]
               in self.batches[0]["function_ids"].split(",")][0]
        self.edit_cell(cid, f"| {cid} | ACTIVE | CONTRACT=OK | EV:SOURCE nscad/src/demo/A.cpp:2 |")
        self.assert_fail(self.probe())

    def test_active_without_evidence(self):
        cid = self.active_cell()
        self.edit_cell(cid, f"| {cid} | ACTIVE | CONTRACT=OK | - |")
        self.assert_fail(self.probe())

    def test_na_justified_needs_reason_and_source(self):
        cid = self.active_cell()
        self.edit_cell(cid, f"| {cid} | NA_JUSTIFIED | CONTRACT=NA | - |")
        self.assert_fail(self.probe())
        self.edit_cell(cid, f"| {cid} | NA_JUSTIFIED (input is clamped upstream) | CONTRACT=NA | "
                            "EV:SOURCE nscad/src/demo/A.cpp:2 |")
        self.assert_pass(self.probe())

    def test_silent_drop_needs_finding(self):
        cid = self.active_cell()
        self.edit_cell(cid, f"| {cid} | ACTIVE | CONTRACT=SILENT_DROP | EV:SOURCE nscad/src/demo/A.cpp:2 |")
        self.assert_fail(self.probe())
        self.edit_cell(cid, f"| {cid} | ACTIVE | CONTRACT=SILENT_DROP | EV:SOURCE nscad/src/demo/A.cpp:2 | FINDING F-1 |")
        self.assert_pass(self.probe())

    def test_wrong_needs_finding(self):
        cid = self.active_cell()
        self.edit_cell(cid, f"| {cid} | ACTIVE | CONTRACT=WRONG | EV:SOURCE nscad/src/demo/A.cpp:2 |")
        self.assert_fail(self.probe())

    def test_invalid_contract(self):
        cid = self.active_cell()
        self.edit_cell(cid, f"| {cid} | ACTIVE | CONTRACT=MAYBE | EV:SOURCE nscad/src/demo/A.cpp:2 |")
        self.assert_fail(self.probe())
        self.edit_cell(cid, f"| {cid} | ACTIVE | ok | EV:SOURCE nscad/src/demo/A.cpp:2 |")
        self.assert_fail(self.probe())

    def test_na_contract_on_active(self):
        cid = self.active_cell()
        self.edit_cell(cid, f"| {cid} | ACTIVE | CONTRACT=NA | EV:SOURCE nscad/src/demo/A.cpp:2 |")
        self.assert_fail(self.probe())

    def test_class_12_13_only_function_rows(self):
        f = self.cell_file()
        f.write_text(f.read_text(encoding="utf-8") + "| F01.a.C12 | ACTIVE | CONTRACT=OK | EV:SOURCE nscad/src/demo/A.cpp:2 |\n",
                     encoding="utf-8")
        self.assert_fail(self.probe())

    def test_previous_batch_blocks(self):
        if len(self.batches) < 2:
            # force two batches by splitting the batch table
            lines = (self.tables / "batches.tsv").read_text(encoding="utf-8").splitlines()
            ids = lines[1].split("\t")[1].split(",")
            names = lines[1].split("\t")[3].split(",")
            self.assertGreater(len(ids), 1)
            new = [lines[0], "\t".join(["1", ids[0], "1", names[0]]),
                   "\t".join(["2", ",".join(ids[1:]), "1", ",".join(names[1:])])]
            (self.tables / "batches.tsv").write_text("\n".join(new) + "\n", encoding="utf-8")
            shutil.rmtree(self.audit / "passes" / "probe-matrix")
            self.batches = self.tsv("batches.tsv")
            self.build_probe_outputs()
        cid = self.active_cell(1)
        self.edit_cell(cid, None, 1)
        self.assert_fail(self.probe(2))

    def write_report(self, pid, lines):
        write(self.audit / "passes" / pid / "report.md", "\n".join(lines) + "\n")

    def test_empty_manifest_skips(self):
        p = self.stage("demo-empty", "--tables", "--out", str(self.root / "e" / "tables"))
        self.assertEqual(p.returncode, 0, p.stderr)
        p = subprocess.run([sys.executable, str(GATE), "post-p1-pass", "demo-empty", "--pass", "lessons", "--root", str(self.root),
                            "--audit-dir", str(self.root / "e")],
                           capture_output=True, text=True)
        self.assertEqual(p.returncode, 0, p.stdout + p.stderr)
        self.assertIn("SKIP", p.stdout)

    def list_lines(self, kind):
        return [r for r in self.tsv("lists.tsv") if r["list"] == kind]

    def test_list_passes(self):
        for pid, kind in (("helpers", "HELPER"), ("lessons", "LESSONS"), ("siblings", "SIBLINGS"),
                          ("existing-tests", "TESTS"), ("caller-impact", "CALLER")):
            rows = self.list_lines(kind)
            if not rows:
                continue
            self.write_report(pid, [f"- {r['id']} {r['ref']} checked EV:SOURCE nscad/src/demo/A.cpp:2" for r in rows])
            self.assert_pass(self.gate("post-p1-pass", "--pass", pid))
            self.write_report(pid, [f"- {r['id']} {r['ref']} checked EV:SOURCE nscad/src/demo/A.cpp:2" for r in rows[1:]])
            self.assert_fail(self.gate("post-p1-pass", "--pass", pid))
            self.write_report(pid, [f"- {r['id']} {r['ref']} checked" for r in rows])
            self.assert_fail(self.gate("post-p1-pass", "--pass", pid))

    def test_caller_impact_finding_needs_cell(self):
        rows = self.list_lines("CALLER")
        self.assertTrue(rows)
        base = [f"- {r['id']} {r['ref']} checked EV:SOURCE nscad/src/demo/A.cpp:2" for r in rows]
        self.write_report("caller-impact", base + ["- FINDING F-1 caller sees wrong value"])
        self.assert_fail(self.gate("post-p1-pass", "--pass", "caller-impact"))

    def test_oracle_math(self):
        rows = self.list_lines("ORACLE")
        self.assertTrue(rows)
        self.write_report("oracle-math", [f"- {r['id']} {r['ref']} closed form EV:SOURCE nscad/src/demo/A.cpp:2"
                                          for r in rows])
        self.assert_fail(self.gate("post-p1-pass", "--pass", "oracle-math"))

    def run_sweep(self):
        pats = self.root / "patterns.txt"
        write(pats, "# clamp pattern\ns < 0\\.0\n")
        p = self.stage("demo", "--sweep", str(pats))
        self.assertEqual(p.returncode, 0, p.stderr)
        return (self.audit / "passes" / "copy-sweep" / "sweep.tsv").read_text(encoding="utf-8")

    def test_sweep_strips_comments_and_dedups(self):
        text = self.run_sweep()
        self.assertIn("f_a", text)
        self.assertIn("f_c", text)
        self.assertNotIn("f_b", text)
        rows = [ln for ln in text.splitlines()[1:] if "f_a" in ln]
        self.assertEqual(len(rows), 1, text)
        self.assertEqual(rows[0].split("\t")[2].count(":"), 1, text)

    def test_copy_sweep_gate(self):
        text = self.run_sweep()
        names = [ln.split("\t")[0] for ln in text.splitlines()[1:]]
        self.write_report("copy-sweep", [f"- {n} same pattern, checked EV:SOURCE nscad/src/demo/A.cpp:2" for n in names])
        self.assert_pass(self.gate("post-p1-pass", "--pass", "copy-sweep"))
        self.write_report("copy-sweep", [f"- {n} same pattern, checked EV:SOURCE nscad/src/demo/A.cpp:2" for n in names[1:]])
        self.assert_fail(self.gate("post-p1-pass", "--pass", "copy-sweep"))
        self.write_report("copy-sweep", [f"- {n} same pattern, checked EV:SOURCE nscad/src/demo/A.cpp:2" for n in names])
        sw = self.audit / "passes" / "copy-sweep" / "sweep.tsv"
        sw.write_text(text + "nscad::kernel::fake\tnscad/src/demo/A.cpp\tnscad/src/demo/A.cpp:1\t1\n", encoding="utf-8")
        self.assert_fail(self.gate("post-p1-pass", "--pass", "copy-sweep"))

    def make_oracle(self):
        spec = self.root / "o.ref.json"
        write(spec, json.dumps({"cases": [{"op": "distance", "a": [0, 0], "b": [3, 4]}]}))
        p = subprocess.run([sys.executable, str(SCRIPTS / "ref_oracle.py"), "--spec", str(spec),
                            "--evidence-dir", str(self.audit / "evidence"), "--name", "o",
                            "--root", str(self.root)], capture_output=True, text=True)
        self.assertTrue((self.audit / "evidence" / "o.ref.txt").is_file(), p.stdout + p.stderr)

    def finish_passes(self):
        for pid, kind in (("helpers", "HELPER"), ("lessons", "LESSONS"), ("siblings", "SIBLINGS"),
                          ("existing-tests", "TESTS"), ("caller-impact", "CALLER"), ("oracle-math", "ORACLE")):
            rows = self.list_lines(kind)
            tag = "EV:REFERENCE evidence/o.ref.txt:1" if pid == "oracle-math" else "EV:SOURCE nscad/src/demo/A.cpp:2"
            self.write_report(pid, [f"- {r['id']} {r['ref']} checked {tag}" for r in rows]
                              or ["- nothing to check"])
        text = self.run_sweep()
        names = [ln.split("\t")[0] for ln in text.splitlines()[1:]]
        self.write_report("copy-sweep", [f"- {n} checked EV:SOURCE nscad/src/demo/A.cpp:2" for n in names])

    def test_summary(self):
        p = self.stage("demo", "--summary")
        self.assertEqual(p.returncode, 0, p.stderr)
        s = (self.audit / "wave1-summary.md").read_text(encoding="utf-8")
        self.assertIn("## Findings", s)
        self.assertIn("## NA_JUSTIFIED cells", s)
        self.assertIn("passes/probe-matrix/b1/cells.md", s)

    def merged(self):
        self.make_oracle()
        self.finish_passes()
        p = self.stage("demo", "--merge")
        self.assertEqual(p.returncode, 0, p.stderr)
        for n in ("internal.md", "reproduce.md", "na-justified.md"):
            self.assertTrue((self.audit / n).is_file(), n)
        write(self.audit / "research.md", "# research\n")

    def test_merge_lists_na_justified(self):
        cid = self.active_cell()
        self.edit_cell(cid, f"| {cid} | NA_JUSTIFIED (clamped upstream) | CONTRACT=NA | EV:SOURCE nscad/src/demo/A.cpp:2 |")
        self.merged()
        self.assertIn(cid, (self.audit / "na-justified.md").read_text(encoding="utf-8"))

    def test_post_p1_staged(self):
        self.merged()
        p = self.gate("post-p1")
        self.assert_pass(p)
        f = self.audit / "internal.md"
        f.write_text(f.read_text(encoding="utf-8") + "hand edit\n", encoding="utf-8")
        self.assert_fail(self.gate("post-p1"))

    def test_post_p1_edited_reproduce(self):
        self.merged()
        f = self.audit / "reproduce.md"
        f.write_text(f.read_text(encoding="utf-8") + "hand edit\n", encoding="utf-8")
        self.assert_fail(self.gate("post-p1"))

    def test_post_p1_missing_na_justified(self):
        self.merged()
        (self.audit / "na-justified.md").unlink()
        self.assert_fail(self.gate("post-p1"))

    def test_post_p1_failed_pass(self):
        self.merged()
        self.edit_cell(self.active_cell(), None)
        self.assert_fail(self.gate("post-p1"))

    def test_post_p2_na_justified_rows(self):
        cid = self.active_cell()
        self.edit_cell(cid, f"| {cid} | NA_JUSTIFIED (clamped upstream) | CONTRACT=NA | EV:SOURCE nscad/src/demo/A.cpp:2 |")
        self.merged()
        write(self.audit / "verify.md", "# verify\n\nVERIFIED\n")
        write(self.audit / "verdict.md", "# verdict\n")
        self.assert_fail(self.gate("post-p2"))
        write(self.audit / "verify.md", f"# verify\n\nVERIFIED\n\n| {cid} | NA_JUSTIFIED accepted | ACCEPTED |\n")
        p = self.gate("post-p2")
        self.assertFalse(any("NA_JUSTIFIED" in ln and "[FAIL]" in ln for ln in p.stdout.splitlines()), p.stdout)
