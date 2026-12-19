"""
Regression tests for archive_audit.proposed_rows Target header matching and
evidence_check.plan_versions SHA-256 tamper rejection.

The scripts under test come from NSCAD_SCRIPTS_DIR (default: the parent of this folder).
"""

from __future__ import annotations

import hashlib
import os
import shutil
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPTS = Path(os.environ.get("NSCAD_SCRIPTS_DIR", str(Path(__file__).resolve().parent.parent))).resolve()
if str(SCRIPTS) not in sys.path:
    sys.path.insert(0, str(SCRIPTS))

import archive_audit  # noqa: E402
import evidence_check  # noqa: E402


class ArchiveAuditTargetHeaderTests(unittest.TestCase):
    def test_proposed_rows_plain_target_header(self):
        text = "\n".join([
            "# Plan",
            "",
            "| ID | Kind | Target | Included? | Edit |",
            "|---|---|---|---|---|",
            "| `PROPOSED:ACT-GEOMETRY-034` | `DEFECT` | `nscad/src/polygon/Simplify.cpp:29` | No (deferred) | Scale chord distance |",
            "| `ACT-GEOMETRY-019` | `DESIGN_DECISION` | `nscad/src/geometry/Geometry.cpp:58` | Yes | Use math::hypot |",
        ])
        rows, probs = archive_audit.proposed_rows(text)
        self.assertEqual(probs, [])
        self.assertEqual(len(rows), 1)
        self.assertEqual(rows[0]["id"], "ACT-GEOMETRY-034")
        self.assertEqual(rows[0]["kind"], "DEFECT")
        self.assertIn("Simplify.cpp:29", rows[0]["target"])
        self.assertEqual(rows[0]["summary"], "Scale chord distance")

    def test_proposed_rows_target_at_sha_header(self):
        text = "\n".join([
            "# Plan",
            "",
            "| ID | Kind | Target at `0730f1e` | Included? | Edit |",
            "|---|---|---|---|---|",
            "| `PROPOSED:ACT-GEOMETRY-035` | `DEFECT` | `nscad/src/polygon/OffsetRingsCheck.cpp:58` | No (offset-rings) | Guard underflow |",
        ])
        rows, probs = archive_audit.proposed_rows(text)
        self.assertEqual(probs, [])
        self.assertEqual(len(rows), 1)
        self.assertEqual(rows[0]["id"], "ACT-GEOMETRY-035")
        self.assertEqual(rows[0]["kind"], "DEFECT")
        self.assertIn("OffsetRingsCheck.cpp:58", rows[0]["target"])
        self.assertEqual(rows[0]["summary"], "Guard underflow")

    def test_proposed_rows_empty_target_still_fails(self):
        text = "\n".join([
            "# Plan",
            "",
            "| ID | Kind | Target at `0730f1e` | Included? | Edit |",
            "|---|---|---|---|---|",
            "| `PROPOSED:ACT-GEOMETRY-036` | `DEFECT` |  | No | Missing target |",
        ])
        rows, probs = archive_audit.proposed_rows(text)
        self.assertEqual(rows, [])
        self.assertEqual(len(probs), 1)
        self.assertIn("empty Target", probs[0])

    def test_plan_versions_rejects_mutated_plan_after_review(self):
        tmp = Path(tempfile.mkdtemp(prefix="plan-sha-"))
        try:
            plan = tmp / "plan-v1.md"
            review = tmp / "plan-review-v1.md"
            original = b"# Plan v1\n| ID | Kind | Target at `0730f1e` | Included? | Edit |\n"
            plan.write_bytes(original)
            digest = hashlib.sha256(original).hexdigest()
            review.write_text(
                f"VERDICT: PASS\nPLAN-FILE: plan-v1.md\nPLAN-SHA256: {digest}\n",
                encoding="utf-8",
            )
            versions, probs = evidence_check.plan_versions(tmp)
            self.assertEqual(probs, [])
            self.assertEqual(len(versions), 1)

            mutated = original.replace(b"Target at `0730f1e`", b"Target")
            plan.write_bytes(mutated)
            _, bad_probs = evidence_check.plan_versions(tmp)
            self.assertTrue(any("PLAN-SHA256" in p and "does not match" in p for p in bad_probs), bad_probs)
        finally:
            shutil.rmtree(tmp, ignore_errors=True)


if __name__ == "__main__":
    unittest.main()
