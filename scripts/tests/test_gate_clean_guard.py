"""
Tests for the clean-repo guard of scripts/gate_phase.py.

The scripts under test come from NSCAD_SCRIPTS_DIR (default: the parent of this folder).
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
ROOT = SCRIPTS.parent
GUARDED = ("post-p1", "post-p2", "post-p3", "post-p4", "post-p5")
CHECK = "scripts/, packs/ and AGENTS.md are clean in git"


class CleanGuardCase(unittest.TestCase):
    def setUp(self):
        self.root = Path(tempfile.mkdtemp(prefix="gate-clean-"))
        for d in ("scripts", "packs/nscad", "audits"):
            (self.root / d).mkdir(parents=True)
        for f in SCRIPTS.glob("*.py"):
            shutil.copy2(f, self.root / "scripts" / f.name)
        shutil.copytree(ROOT / "packs" / "nscad", self.root / "packs" / "nscad", dirs_exist_ok=True)
        (self.root / "AGENTS.md").write_text("# AGENTS\n", encoding="utf-8")
        (self.root / "audits" / "units.json").write_text(json.dumps({"vertical_units": [
            {"id": "demo", "archive_dir": "audits/demo", "card": "wiki/sources/mod-demo.md",
             "status": "PENDING", "files": []}], "horizontal_units": []}), encoding="utf-8")
        (self.root / "wiki" / "_generated").mkdir(parents=True)
        (self.root / "wiki" / "_generated" / "codebase_index.json").write_text(
            json.dumps({"schema_version": "1.1", "source_commit": "abc1234", "functions": [], "files": [], "types": []}),
            encoding="utf-8")
        (self.root / ".gitignore").write_text("__pycache__/\n", encoding="utf-8")
        self.git("init", "-q")
        self.git("add", "-A")
        self.git("-c", "user.email=t@t", "-c", "user.name=t", "commit", "-q", "-m", "init")

    def tearDown(self):
        shutil.rmtree(self.root, ignore_errors=True)

    def git(self, *args):
        p = subprocess.run(["git", *args], cwd=self.root, capture_output=True, text=True)
        self.assertEqual(p.returncode, 0, p.stderr)

    def gate(self, phase, root=None):
        args = [sys.executable, str(self.root / "scripts" / "gate_phase.py"), phase, "demo",
                "--root", str(root or self.root), "--audit-dir", str(self.root / "audit")]
        if phase in ("post-p3", "post-p4"):
            args += ["--batch", "1"]
        return subprocess.run(args, capture_output=True, text=True)

    def guard_line(self, p):
        hits = [ln for ln in p.stdout.splitlines() if CHECK in ln]
        self.assertEqual(len(hits), 1, p.stdout + p.stderr)
        return hits[0]

    def test_clean_repo_passes_guard(self):
        for phase in GUARDED:
            with self.subTest(phase=phase):
                self.assertIn("[PASS] " + CHECK, self.guard_line(self.gate(phase)))

    def test_dirty_scripts_fails(self):
        (self.root / "scripts" / "extra_change.py").write_text("# x\n", encoding="utf-8")
        for phase in GUARDED:
            with self.subTest(phase=phase):
                p = self.gate(phase)
                line = self.guard_line(p)
                self.assertIn("[FAIL]", line)
                self.assertIn("scripts/extra_change.py", line)
                self.assertNotEqual(p.returncode, 0)

    def test_modified_tracked_script_fails(self):
        f = self.root / "scripts" / "gate_phase.py"
        f.write_text(f.read_text(encoding="utf-8") + "# changed\n", encoding="utf-8")
        line = self.guard_line(self.gate("post-p1"))
        self.assertIn("[FAIL]", line)
        self.assertIn("scripts/gate_phase.py", line)

    def test_dirty_packs_fails(self):
        f = self.root / "packs" / "nscad" / "passes.json"
        f.write_text(f.read_text(encoding="utf-8") + "\n", encoding="utf-8")
        line = self.guard_line(self.gate("post-p2"))
        self.assertIn("[FAIL]", line)
        self.assertIn("packs/nscad/passes.json", line)

    def test_dirty_agents_fails(self):
        (self.root / "AGENTS.md").write_text("# AGENTS changed\n", encoding="utf-8")
        line = self.guard_line(self.gate("post-p5"))
        self.assertIn("[FAIL]", line)
        self.assertIn("AGENTS.md", line)

    def test_dirty_outside_guarded_paths_passes_guard(self):
        (self.root / "notes.txt").write_text("x\n", encoding="utf-8")
        self.assertIn("[PASS]", self.guard_line(self.gate("post-p1")))

    def test_non_git_root_skips_guard(self):
        other = Path(tempfile.mkdtemp(prefix="gate-nogit-"))
        try:
            p = self.gate("post-p1", root=other)
            self.assertFalse(any("[FAIL] " + CHECK in ln for ln in p.stdout.splitlines()), p.stdout)
        finally:
            shutil.rmtree(other, ignore_errors=True)


if __name__ == "__main__":
    unittest.main()
