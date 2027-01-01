"""
Unit tests for scripts/fix_plan_history_links.py (Obsidian Graph Plan B1).

Pure ASCII. Never touches repository files; builds temp fixture trees.
"""

from __future__ import annotations

import hashlib
import shutil
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPTS = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(SCRIPTS))
import fix_plan_history_links as fphl  # noqa: E402

BT = chr(96)
FENCE = BT * 3
TILDE = "~" * 3


def sha256_text(text: str) -> str:
    return hashlib.sha256(text.encode("utf-8")).hexdigest()


def write(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


class FixPlanHistoryLinksTest(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp(prefix="fix-plan-hist-"))
        self.hist_name = "plan-ga-tessellate-curves-3-history"
        self.pub_name = "plan-ga-tessellate-curves-3.md"
        # Create valid targets on disk
        write(self.tmp / "actions" / "backlog.md", "# Backlog\n")
        write(self.tmp / "lessons.md", "# Lessons\n")
        write(self.tmp / "audits" / "ga-tessellate-curves" / "abc1234" / "verdict.md", "# Verdict\n")
        write(self.tmp / "wiki" / "sources" / "mod-geometry.md", "# Mod Geometry\n")

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def _build_fixture(self, plan_text: str, review_sha_override: str | None = None) -> tuple[Path, Path, Path]:
        hist_dir = self.tmp / "actions" / self.hist_name
        plan_path = hist_dir / "plan-v1.md"
        review_path = hist_dir / "plan-review-v1.md"
        pub_path = self.tmp / "actions" / self.pub_name

        write(plan_path, plan_text)
        sha = review_sha_override or sha256_text(plan_text)
        write(
            review_path,
            "\n".join([
                "VERDICT: PASS",
                "PLAN-FILE: plan-v1.md",
                f"PLAN-SHA256: {sha}",
                "",
                "- Reviewed.",
                "",
            ]),
        )
        # Published plan has depth-1 links in its body (MUST remain untouched)
        # and a ## Plan History sha256 token (MUST be updated).
        write(
            pub_path,
            "\n".join([
                "# Fix Plan",
                "",
                "- Source: [verdict.md](../audits/ga-tessellate-curves/abc1234/verdict.md)",
                "- Backlog: [backlog.md](backlog.md)",
                "",
                "## Plan History",
                "",
                f"- v1: [plan-v1.md]({self.hist_name}/plan-v1.md) sha256 {BT}{sha256_text(plan_text)}{BT} -> "
                f"[plan-review-v1.md]({self.hist_name}/plan-review-v1.md) (`PASS`)",
                "",
            ]),
        )
        return plan_path, review_path, pub_path

    def test_rewrites_all_five_patterns_and_skips_fenced_and_inline_code(self):
        plan_text = "\n".join([
            "# Plan v1",
            "",
            "- Audit: [verdict.md](../audits/ga-tessellate-curves/abc1234/verdict.md)",
            "- Backlog1: [backlog.md](backlog.md)",
            "- Wiki: [mod-geometry.md](../wiki/sources/mod-geometry.md)",
            "- Backlog2: [actions/backlog.md](../actions/backlog.md)",
            "- Lessons: [lessons.md](../lessons.md)",
            f"- Inline code untouched: {BT}[backlog.md](backlog.md){BT} and {BT}[v](../audits/ga-tessellate-curves/abc1234/verdict.md){BT}",
            "",
            f"{FENCE}cpp",
            "auto fn = [&](int x) { return x + 1; };",
            "// [backlog.md](backlog.md) inside fenced code must stay untouched",
            FENCE,
            "",
            f"{TILDE}markdown",
            "See [lessons.md](../lessons.md) inside tilde fence",
            TILDE,
            "",
        ])
        plan_path, review_path, pub_path = self._build_fixture(plan_text)

        # 1) --dry-run modifies nothing
        dry = fphl.fix_plan_history_links(self.tmp, dry_run=True, require_all_pinned=False)
        self.assertEqual(dry["links_rewritten"], 5)
        self.assertEqual(plan_path.read_text(encoding="utf-8"), plan_text)

        # 2) Real run rewrites all 5 patterns and updates SHA in review + published Plan History
        res = fphl.fix_plan_history_links(self.tmp, dry_run=False, require_all_pinned=False)
        self.assertEqual(res["links_rewritten"], 5)
        self.assertEqual(res["plans_changed"], 1)
        self.assertEqual(res["reviews_changed"], 1)
        self.assertEqual(res["published_changed"], 1)
        self.assertEqual(
            res["by_pattern"],
            {
                "../actions/backlog.md": 1,
                "../audits/": 1,
                "../lessons.md": 1,
                "../wiki/": 1,
                "backlog.md": 1,
            },
        )

        new_plan = plan_path.read_text(encoding="utf-8")
        self.assertIn("[verdict.md](../../audits/ga-tessellate-curves/abc1234/verdict.md)", new_plan)
        self.assertIn("[backlog.md](../backlog.md)", new_plan)
        self.assertIn("[mod-geometry.md](../../wiki/sources/mod-geometry.md)", new_plan)
        self.assertIn("[actions/backlog.md](../backlog.md)", new_plan)
        self.assertIn("[lessons.md](../../lessons.md)", new_plan)
        # Inline code and fenced blocks untouched
        self.assertIn(f"{BT}[backlog.md](backlog.md){BT}", new_plan)
        self.assertIn("auto fn = [&](int x) { return x + 1; };", new_plan)
        self.assertIn("// [backlog.md](backlog.md) inside fenced code must stay untouched", new_plan)
        self.assertIn("See [lessons.md](../lessons.md) inside tilde fence", new_plan)

        new_sha = sha256_text(new_plan)
        review_text = review_path.read_text(encoding="utf-8")
        self.assertIn(f"PLAN-SHA256: {new_sha}", review_text)
        # No old-SHA comment added
        self.assertNotIn("old", review_text.lower())

        pub_text = pub_path.read_text(encoding="utf-8")
        # Published plan body links remain depth-1
        self.assertIn("[verdict.md](../audits/ga-tessellate-curves/abc1234/verdict.md)", pub_text)
        self.assertIn("[backlog.md](backlog.md)", pub_text)
        # ## Plan History sha256 updated to new_sha
        self.assertIn(f"[plan-v1.md]({self.hist_name}/plan-v1.md) sha256 {BT}{new_sha}{BT}", pub_text)

        # 3) Idempotent on second run
        res2 = fphl.fix_plan_history_links(self.tmp, dry_run=False, require_all_pinned=False)
        self.assertEqual(res2["links_rewritten"], 0)
        self.assertEqual(res2["plans_changed"], 0)
        self.assertEqual(res2["reviews_changed"], 0)
        self.assertEqual(res2["published_changed"], 0)

    def test_refuses_mismatched_review_sha(self):
        plan_text = "# Plan v1\n\nSee [backlog.md](backlog.md).\n"
        self._build_fixture(plan_text, review_sha_override="0" * 64)
        with self.assertRaises(fphl.Refused) as cm:
            fphl.fix_plan_history_links(self.tmp, dry_run=False, require_all_pinned=False)
        self.assertIn("PLAN-SHA256", str(cm.exception))

    def test_refuses_non_pinned_history_dir(self):
        plan_text = "# Plan v1\n\nSee [backlog.md](backlog.md).\n"
        self._build_fixture(plan_text)
        write(self.tmp / "actions" / "plan-new-unit-1-history" / "plan-v1.md", "# Plan\n")
        with self.assertRaises(fphl.Refused) as cm:
            fphl.fix_plan_history_links(self.tmp, dry_run=False, require_all_pinned=False)
        self.assertIn("unexpected non-pinned history dir", str(cm.exception))

    def test_refuses_unresolvable_target(self):
        plan_text = "# Plan v1\n\nSee [missing](../audits/does-not-exist/verdict.md).\n"
        self._build_fixture(plan_text)
        with self.assertRaises(fphl.Refused) as cm:
            fphl.fix_plan_history_links(self.tmp, dry_run=False, require_all_pinned=False)
        self.assertIn("does not resolve", str(cm.exception))


if __name__ == "__main__":
    unittest.main()
