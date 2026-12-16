"""
Tests for scripts/gate_phase.py batch paths (stdlib unittest, no network, no git, no compiler).

The script under test is taken from NSCAD_SCRIPTS_DIR (default: the parent of this folder):
  NSCAD_SCRIPTS_DIR=/path/to/scripts python3 -m unittest discover -s scripts/tests -v
"""

from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPTS = Path(os.environ.get("NSCAD_SCRIPTS_DIR", str(Path(__file__).resolve().parent.parent))).resolve()
sys.path.insert(0, str(SCRIPTS))

import gate_phase  # noqa: E402

BT = chr(96)


def write(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


class GatePhaseBatchTest(unittest.TestCase):

    def setUp(self) -> None:
        self.tmp = Path(tempfile.mkdtemp(prefix="gate-batch-"))
        self.saved = (gate_phase.ACTIONS_DIR, gate_phase.git)
        gate_phase.ACTIONS_DIR = self.tmp / "actions"
        gate_phase.git = lambda *args: (0, "")

    def tearDown(self) -> None:
        gate_phase.ACTIONS_DIR, gate_phase.git = self.saved
        shutil.rmtree(self.tmp, ignore_errors=True)

    def plan(self, name: str) -> Path:
        p = self.tmp / "actions" / name
        write(p, "# Plan demo\n\n- **Plan Status:** " + BT + "APPROVED" + BT + "\n")
        return p

    def check(self, rep: gate_phase.Report, name: str) -> dict:
        return next(c for c in rep.checks if c["name"] == name)

    def test_pre_p4_batch_1_finds_numbered_plan(self) -> None:
        # Hand derivation: --batch 1 -> default plan actions/plan-demo-1.md; it exists and is
        # APPROVED, git status nscad is empty (stub) -> every check passes.
        p = self.plan("plan-demo-1.md")
        rep = gate_phase.Report("pre-p4", "demo")
        gate_phase.gate_pre_p4(rep, argparse.Namespace(unit_id="demo", batch=1, plan_file=None))
        self.assertTrue(self.check(rep, "plan file exists")["ok"], rep.checks)
        self.assertEqual(self.check(rep, "plan file exists")["detail"], str(p))
        self.assertTrue(rep.passed, rep.checks)

    def test_pre_p4_batch_2_does_not_use_batch_1_plan(self) -> None:
        # Hand derivation: only plan-demo-1.md exists; --batch 2 looks for plan-demo-2.md -> missing -> FAIL.
        self.plan("plan-demo-1.md")
        rep = gate_phase.Report("pre-p4", "demo")
        gate_phase.gate_pre_p4(rep, argparse.Namespace(unit_id="demo", batch=2, plan_file=None))
        self.assertFalse(self.check(rep, "plan file exists")["ok"], rep.checks)
        self.assertEqual(self.check(rep, "plan file exists")["detail"], str(self.tmp / "actions" / "plan-demo-2.md"))
        self.assertFalse(rep.passed)

    def run_main(self, *args: str) -> subprocess.CompletedProcess:
        return subprocess.run([sys.executable, str(SCRIPTS / "gate_phase.py"), *args],
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)

    def test_batch_phase_without_batch_is_refused(self) -> None:
        # Hand derivation: post-p3, pre-p4 and post-p4 need --batch; usage error, exit 2, before any gate runs.
        for phase in ("post-p3", "pre-p4", "post-p4"):
            p = self.run_main(phase, "demo")
            self.assertEqual(p.returncode, 2, p.stdout)
            self.assertIn(f"Error: --batch N is required for {phase}", p.stdout)
            self.assertNotIn("NSCAD gate", p.stdout)

    def test_batch_on_other_phase_is_refused(self) -> None:
        # Hand derivation: pre-p1, post-p1, post-p2, post-p5 are not batch phases; --batch is refused, exit 2.
        for phase in ("pre-p1", "post-p1", "post-p2", "post-p5"):
            p = self.run_main(phase, "demo", "--batch", "1")
            self.assertEqual(p.returncode, 2, p.stdout)
            self.assertIn("Error: --batch is only valid with post-p3, pre-p4 and post-p4", p.stdout)
            self.assertNotIn("NSCAD gate", p.stdout)


if __name__ == "__main__":
    unittest.main()
