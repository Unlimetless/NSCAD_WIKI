"""
Tests for scripts/close_audit_meta.py batch closing (stdlib unittest, no network, no git, no compiler).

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
SCRIPT = SCRIPTS / "close_audit_meta.py"

BT = chr(96)
SHA1 = "abc1111"
SHA2 = "abc2222"


def bt(text: str) -> str:
    return text.replace("~B~", BT)


def write(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


def row(act: str, kind: str, target: str, folder: str, status: str) -> str:
    src = f"[verdict.md](../audits/{folder}/aaa0000/verdict.md#L10)"
    return bt(f"| ~B~{act}~B~ | ~B~{kind}~B~ | ~B~{target}~B~ | Summary. | {src} | ~B~{status}~B~ |")


def plan(included: list[str]) -> str:
    lines = ["# Plan demo", "", "- **Plan Status:** " + BT + "APPROVED" + BT, "", "## Scope", "",
             "| ID | Kind | Target | Included? | Edit |", "|---|---|---|---|---|"]
    for act in included:
        lines.append(bt(f"| ~B~{act}~B~ | ~B~DEFECT~B~ | ~B~nscad/src/demo.cpp:10~B~ | Yes | Fix. |"))
    lines += ["", "## Files Permitted to Edit", "", bt("- ~B~nscad/src/demo.cpp~B~"), ""]
    return "\n".join(lines)


class CloseBatchTest(unittest.TestCase):
    """Unit 'demo' (archive_dir audits/demo, file nscad/src/demo.cpp), status PENDING.

    Rows: ACT-DEMO-001 and ACT-DEMO-002 APPROVED, Source audits/demo, Target demo.cpp.
    Batch 1 plan plan-demo-1.md includes 001; batch 2 plan plan-demo-2.md includes 002.
    """

    def setUp(self) -> None:
        self.root = Path(tempfile.mkdtemp(prefix="close-batch-"))
        write(self.root / "audits" / "units.json", json.dumps({
            "source_commit": "aaa0000",
            "vertical_units": [
                {"id": "demo", "archive_dir": "audits/demo", "card": "wiki/sources/mod-demo.md",
                 "files": ["nscad/src/demo.cpp"], "status": "PENDING"},
                {"id": "other", "archive_dir": "audits/other", "card": "wiki/sources/mod-other.md",
                 "files": ["nscad/src/other.cpp"], "status": "AUDITED (aaa0000)"}],
            "horizontal_units": []}, indent=2) + "\n")
        self.rows = [
            row("ACT-DEMO-001", "DEFECT", "nscad/src/demo.cpp:10", "demo", "APPROVED"),
            row("ACT-DEMO-002", "DEFECT", "nscad/src/demo.cpp:20", "demo", "APPROVED"),
        ]
        self.write_backlog()
        write(self.root / "actions" / "plan-demo-1.md", plan(["ACT-DEMO-001"]))
        write(self.root / "actions" / "plan-demo-2.md", plan(["ACT-DEMO-002"]))

    def tearDown(self) -> None:
        shutil.rmtree(self.root, ignore_errors=True)

    def write_backlog(self) -> None:
        text = bt("\n".join(["# Backlog", "", "## Summary", "",
                             "| Module | Audit | DEFECT | DESIGN_DECISION | TEST_GAP | Card | Verdict |",
                             "|---|---|---|---|---|---|---|",
                             "| ~B~mod-demo~B~ | ~B~aaa0000~B~ | 2 | 0 | 0 | [mod-demo.md](../wiki/sources/mod-demo.md) | [verdict.md](x) |",
                             "", "## Items", "", "### ~B~mod-demo~B~ (~B~aaa0000~B~)", "",
                             "| ID | Kind | Target | Summary | Source | Status |",
                             "|---|---|---|---|---|---|"] + self.rows + [""]))
        write(self.root / "actions" / "backlog.md", text)

    def close(self, batch: str | None, sha: str) -> subprocess.CompletedProcess:
        cmd = [sys.executable, str(SCRIPT), "--root", str(self.root), "--unit", "demo", "--sha", sha,
               "--ctest", "10/10", "--kernel-tests", "100/100", "--skip-git-check"]
        if batch is not None:
            cmd += ["--batch", batch]
        return subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)

    def unit_status(self) -> str:
        data = json.loads((self.root / "audits" / "units.json").read_text())
        return next(u["status"] for u in data["vertical_units"] if u["id"] == "demo")

    def source_commit(self) -> str:
        return json.loads((self.root / "audits" / "units.json").read_text())["source_commit"]

    def backlog(self) -> str:
        return (self.root / "actions" / "backlog.md").read_text()

    def snapshot(self) -> dict[str, bytes]:
        return {p.relative_to(self.root).as_posix(): p.read_bytes()
                for p in sorted(self.root.rglob("*")) if p.is_file()}

    def test_two_batches_audited_only_after_last(self) -> None:
        # Hand derivation, batch 1 (sha abc1111): 001 (Included? Yes) -> FIXED (abc1111).
        # Remaining APPROVED unit rows: 002 -> pending not empty -> status stays PENDING,
        # only source_commit becomes abc1111; NOTE lists ACT-DEMO-002.
        p1 = self.close("1", SHA1)
        self.assertEqual(p1.returncode, 0, p1.stdout)
        self.assertIn(bt("~B~ACT-DEMO-001~B~ | ~B~DEFECT~B~ | ~B~nscad/src/demo.cpp:10~B~ | Summary. | "
                         "[verdict.md](../audits/demo/aaa0000/verdict.md#L10) | ~B~FIXED (abc1111)~B~ |"), self.backlog())
        self.assertIn("COMPLETED (abc1111)", (self.root / "actions" / "plan-demo-1.md").read_text())
        self.assertEqual(self.unit_status(), "PENDING")
        self.assertEqual(self.source_commit(), SHA1)
        self.assertIn("NOTE: APPROVED rows remain for this unit: ACT-DEMO-002", p1.stdout)
        # Hand derivation, batch 2 (sha abc2222): 002 -> FIXED (abc2222). No APPROVED unit row
        # remains -> pending empty -> status AUDITED (abc2222), no NOTE.
        p2 = self.close("2", SHA2)
        self.assertEqual(p2.returncode, 0, p2.stdout)
        self.assertIn(bt("| ~B~FIXED (abc2222)~B~ |"), self.backlog())
        self.assertIn("COMPLETED (abc2222)", (self.root / "actions" / "plan-demo-2.md").read_text())
        self.assertEqual(self.unit_status(), "AUDITED (abc2222)")
        self.assertEqual(self.source_commit(), SHA2)
        self.assertNotIn("NOTE: APPROVED rows remain", p2.stdout)

    def test_carried_over_approved_row_blocks_audited(self) -> None:
        # ACT-OTHER-050: APPROVED, Source of audits/other, Target demo.cpp (a demo unit file).
        self.rows.append(row("ACT-OTHER-050", "DEFECT", "nscad/src/demo.cpp:30", "other", "APPROVED"))
        self.write_backlog()
        self.assertEqual(self.close("1", SHA1).returncode, 0)
        p2 = self.close("2", SHA2)
        self.assertEqual(p2.returncode, 0, p2.stdout)
        # Hand derivation: after batch 2, 001 and 002 are FIXED; ACT-OTHER-050 is still APPROVED
        # and is a unit row through its Target -> pending = [ACT-OTHER-050] -> status stays PENDING.
        self.assertEqual(self.unit_status(), "PENDING")
        self.assertIn("NOTE: APPROVED rows remain for this unit: ACT-OTHER-050", p2.stdout)

    def test_test_gap_row_blocks_audited(self) -> None:
        # ACT-DEMO-003: TEST_GAP, APPROVED, Source of audits/demo, Target in nscad/tests/.
        self.rows.append(row("ACT-DEMO-003", "TEST_GAP", "nscad/tests/demo_test.cpp:5", "demo", "APPROVED"))
        self.write_backlog()
        self.assertEqual(self.close("1", SHA1).returncode, 0)
        p2 = self.close("2", SHA2)
        self.assertEqual(p2.returncode, 0, p2.stdout)
        # Hand derivation: ACT-DEMO-003 is still APPROVED and is a unit row through its Source
        # -> pending = [ACT-DEMO-003] -> status stays PENDING.
        self.assertEqual(self.unit_status(), "PENDING")
        self.assertIn("NOTE: APPROVED rows remain for this unit: ACT-DEMO-003", p2.stdout)

    def test_missing_batch_is_refused(self) -> None:
        before = self.snapshot()
        p = self.close(None, SHA1)
        # Hand derivation: --batch is mandatory; usage error, exit 2, nothing written.
        self.assertEqual(p.returncode, 2, p.stdout)
        self.assertIn("--batch", p.stdout)
        self.assertEqual(self.snapshot(), before)

    def test_pre_write_lint_failure_refuses_without_writing_completed(self) -> None:
        # When index.md exists and lint_wiki.py --strict fails (e.g. broken index or non-ASCII lessons.md),
        # close_audit_meta.py must refuse BEFORE stamping 'COMPLETED ... verified via lint_wiki.py --strict'.
        write(self.root / "index.md", "# Broken index without frontmatter\n")
        write(self.root / "lessons.md", "# Non-ASCII \u00e9\n")
        before_plan = (self.root / "actions" / "plan-demo-1.md").read_text(encoding="utf-8")
        before_backlog = self.backlog()
        before_units = (self.root / "audits" / "units.json").read_text(encoding="utf-8")

        p = self.close("1", SHA1)
        self.assertEqual(p.returncode, 1, p.stdout)
        self.assertIn("pre-write lint_wiki.py --strict failed", p.stdout)
        self.assertEqual((self.root / "actions" / "plan-demo-1.md").read_text(encoding="utf-8"), before_plan)
        self.assertEqual(self.backlog(), before_backlog)
        self.assertEqual((self.root / "audits" / "units.json").read_text(encoding="utf-8"), before_units)

    def test_direct_record_relaxes_phase4b_flags_and_rejects_unpinned_path(self) -> None:
        write(self.root / "actions" / "direct-other.md", "# Other direct record\n")
        before = self.snapshot()
        p = subprocess.run(
            [sys.executable, str(SCRIPT), "--root", str(self.root), "--direct-record", "actions/direct-other.md"],
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
        )
        # Reaches pinned-path check (exit 1), not argparse missing --unit/--batch (exit 2).
        self.assertEqual(p.returncode, 1, p.stdout)
        self.assertIn("pinned to", p.stdout)
        self.assertEqual(self.snapshot(), before)

    def test_direct_record_forbids_skip_flags(self) -> None:
        write(self.root / "actions" / "direct-policy-closure-002b303.md", "# Record\n")
        before = self.snapshot()
        for flag in ("--skip-git-check", "--skip-lint-check"):
            p = subprocess.run(
                [sys.executable, str(SCRIPT), "--root", str(self.root),
                 "--direct-record", "actions/direct-policy-closure-002b303.md", flag],
                stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT,
                text=True,
            )
            self.assertEqual(p.returncode, 1, p.stdout)
            self.assertIn("forbids --skip-git-check and --skip-lint-check", p.stdout)
            self.assertEqual(self.snapshot(), before)

    def test_direct_record_rejects_wrong_sha_and_non_git_root(self) -> None:
        write(self.root / "actions" / "direct-policy-closure-002b303.md", "# Record\n")
        before = self.snapshot()
        p_sha = subprocess.run(
            [sys.executable, str(SCRIPT), "--root", str(self.root),
             "--direct-record", "actions/direct-policy-closure-002b303.md", "--sha", "deadbee"],
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
        )
        self.assertEqual(p_sha.returncode, 1, p_sha.stdout)
        self.assertIn("pinned to commit", p_sha.stdout)

        p_git = subprocess.run(
            [sys.executable, str(SCRIPT), "--root", str(self.root),
             "--direct-record", "actions/direct-policy-closure-002b303.md"],
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
        )
        self.assertEqual(p_git.returncode, 1, p_git.stdout)
        self.assertIn("requires a git repository", p_git.stdout)
        self.assertEqual(self.snapshot(), before)


if __name__ == "__main__":
    unittest.main()
