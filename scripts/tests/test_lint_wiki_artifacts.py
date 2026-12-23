"""
Tests for artifact graph/link checks in scripts/lint_wiki.py.

Pure ASCII. Never touches repository files; builds temp fixture trees.
"""

from __future__ import annotations

import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPTS = Path(__file__).resolve().parent.parent
LINT = SCRIPTS / "lint_wiki.py"


def write(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


class LintWikiArtifactsTest(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp(prefix="lint-art-"))
        # Copy lint_wiki.py and its imported sibling scripts into tmp/scripts
        sdir = self.tmp / "scripts"
        sdir.mkdir(parents=True)
        for name in ("lint_wiki.py", "evidence_check.py", "plan_schema.py", "nscad_wiki_lib.py", "evidence_lib.py"):
            shutil.copy2(SCRIPTS / name, sdir / name)
        write(self.tmp / "index.md", "\n".join([
            "---",
            "type: index",
            'title: "Index"',
            'description: "Test index."',
            'authored_by: "test"',
            'updated: "2026-12-21"',
            "human_approved: false",
            "---",
            "",
            "- [audit](audits/demo/abc1234/internal.md)",
            "- [plan](actions/plan-demo-1.md)",
            "- [backlog](actions/backlog.md)",
            "",
        ]))
        write(self.tmp / "actions" / "backlog.md", "# Backlog\n")
        write(self.tmp / "actions" / "plan-demo-1.md",
              "# Plan\n\nSee [backlog.md](backlog.md) and [history](plan-demo-1-history/plan-v1.md).\n")
        write(self.tmp / "actions" / "plan-demo-1-history" / "plan-v1.md",
              "# Plan v1\n\nSee [backlog.md](backlog.md).\n")

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def run_lint(self):
        return subprocess.run(
            [sys.executable, str(self.tmp / "scripts" / "lint_wiki.py"), "--strict"],
            capture_output=True,
            text=True,
        )

    def test_old_audit_without_pass_artifacts_exempts_subartifacts(self):
        write(self.tmp / "audits" / "demo" / "abc1234" / "internal.md",
              "# Internal\n\n## Scope\n\nOld format.\n")
        write(self.tmp / "audits" / "demo" / "abc1234" / "passes" / "helpers" / "report.md",
              "# Helpers\n")
        p = self.run_lint()
        self.assertNotIn("[artifact-orphan]", p.stdout, p.stdout)

    def test_new_audit_with_pass_artifacts_flags_unlinked_pass(self):
        write(self.tmp / "audits" / "demo" / "abc1234" / "internal.md",
              "# Internal\n\n## Scope\n\nPass artifacts: [na-justified.md](na-justified.md).\n")
        write(self.tmp / "audits" / "demo" / "abc1234" / "na-justified.md", "# NA\n")
        write(self.tmp / "audits" / "demo" / "abc1234" / "passes" / "helpers" / "report.md",
              "# Helpers\n")
        p = self.run_lint()
        self.assertIn("[artifact-orphan]", p.stdout, p.stdout)
        self.assertIn("passes/helpers/report.md", p.stdout, p.stdout)

    def test_broken_link_in_audits_flagged_and_plan_history_resolves_against_actions(self):
        write(self.tmp / "audits" / "demo" / "abc1234" / "internal.md",
              "# Internal\n\nSee [missing](no-such-file.md).\n")
        p = self.run_lint()
        self.assertIn("[broken-links]", p.stdout, p.stdout)
        self.assertIn("no-such-file.md", p.stdout, p.stdout)
        self.assertNotIn("plan-demo-1-history/plan-v1.md", p.stdout, p.stdout)


    def test_plan_history_prep_and_frozen_links_are_not_orphans(self):
        write(self.tmp / "audits" / "demo" / "abc1234" / "internal.md", "# Internal\n")
        write(
            self.tmp / "actions" / "plan-demo-1.md",
            "\n".join([
                "# Plan",
                "",
                "See [backlog.md](backlog.md), [history](plan-demo-1-history/plan-v1.md), "
                "[plan-prep.md](plan-demo-1-history/plan-prep.md), and "
                "[plan-prep-frozen.md](plan-demo-1-history/plan-prep-frozen.md).",
                "",
            ]),
        )
        write(self.tmp / "actions" / "plan-demo-1-history" / "plan-prep.md", "# Prep\n")
        write(self.tmp / "actions" / "plan-demo-1-history" / "plan-prep-frozen.md", "# Frozen\n")
        p = self.run_lint()
        self.assertNotIn("[artifact-orphan]", p.stdout, p.stdout)
        self.assertNotIn("[broken-links]", p.stdout, p.stdout)


if __name__ == "__main__":
    unittest.main()
