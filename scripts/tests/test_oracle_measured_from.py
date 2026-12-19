"""
Tests for measured_from specs in evidence_check.rerun_oracle_problems.

The scripts under test come from NSCAD_SCRIPTS_DIR (default: the parent of this folder).
"""

from __future__ import annotations

import hashlib
import json
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPTS = Path(os.environ.get("NSCAD_SCRIPTS_DIR", str(Path(__file__).resolve().parent.parent))).resolve()
sys.path.insert(0, str(SCRIPTS))
ORACLE = SCRIPTS / "ref_oracle.py"

import evidence_check as evc  # noqa: E402


def snapshot(d: Path) -> dict:
    out = {}
    for p in sorted(d.rglob("*")):
        if p.is_file():
            st = p.stat()
            out[p.relative_to(d).as_posix()] = (hashlib.sha256(p.read_bytes()).hexdigest(), st.st_mtime_ns)
    return out


class OracleMeasuredFromCase(unittest.TestCase):
    def setUp(self):
        self._tmp = tempfile.TemporaryDirectory()
        self.tmp = Path(self._tmp.name)
        self.rep = self.tmp / "rep"
        self.ev = self.rep / "evidence"
        self.ev.mkdir(parents=True)
        (self.ev / "probe-O0.txt").write_text("run: x\nCELL F01.a.C1 d=5\n", encoding="utf-8")
        spec = {"cases": [{"op": "distance", "a": [0, 0], "b": [3, 4], "measured": {"d": "5"},
                           "measured_from": "evidence/probe-O0.txt:2"}]}
        sp = self.tmp / "m.json"
        sp.write_text(json.dumps(spec), encoding="ascii")
        p = subprocess.run([sys.executable, str(ORACLE), "--spec", str(sp), "--evidence-dir", str(self.ev),
                            "--name", "m", "--root", str(self.tmp)], capture_output=True, text=True)
        self.assertEqual(p.returncode, 0, p.stdout + p.stderr)
        self.assertTrue((self.ev / "m.ref.txt").is_file())
        self.ctx = evc.Ctx(root=self.tmp, report_dir=self.rep)

    def tearDown(self):
        self._tmp.cleanup()

    def test_measured_from_rerun_succeeds_and_leaves_evidence_untouched(self):
        before = snapshot(self.ev)
        self.assertEqual(evc.rerun_oracle_problems(self.ctx), [])
        self.assertEqual(snapshot(self.ev), before)

    def test_measured_from_in_subdir(self):
        (self.ev / "sub").mkdir()
        (self.ev / "sub" / "p.txt").write_text("d=5\n", encoding="utf-8")
        spec_path = self.ev / "src" / "m.ref.json"
        spec = json.loads(spec_path.read_text(encoding="utf-8"))
        spec["cases"][0]["measured_from"] = "evidence/sub/p.txt:1"
        spec_path.write_text(json.dumps(spec), encoding="ascii")
        # regenerate the saved output with the new spec
        (self.ev / "m.ref.txt").unlink()
        (spec_path).unlink()
        sp = self.tmp / "m2.json"
        sp.write_text(json.dumps(spec), encoding="ascii")
        p = subprocess.run([sys.executable, str(ORACLE), "--spec", str(sp), "--evidence-dir", str(self.ev),
                            "--name", "m", "--root", str(self.tmp)], capture_output=True, text=True)
        self.assertEqual(p.returncode, 0, p.stdout + p.stderr)
        before = snapshot(self.ev)
        self.assertEqual(evc.rerun_oracle_problems(self.ctx), [])
        self.assertEqual(snapshot(self.ev), before)

    def test_mismatch_still_fails(self):
        ref = self.ev / "m.ref.txt"
        ref.write_text(ref.read_text(encoding="utf-8").replace("ref 5.0 ", "ref 5.5 "), encoding="utf-8")
        probs = evc.rerun_oracle_problems(self.ctx)
        self.assertTrue(any("differs" in p for p in probs), probs)

    def test_missing_measured_from_file_fails(self):
        (self.ev / "probe-O0.txt").unlink()
        probs = evc.rerun_oracle_problems(self.ctx)
        self.assertNotEqual(probs, [])


if __name__ == "__main__":
    unittest.main()
