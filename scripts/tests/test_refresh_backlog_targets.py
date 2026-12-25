#!/usr/bin/env python3
"""Unit tests for scripts/refresh_backlog_targets.py."""

from __future__ import annotations

import sys
import tempfile
import unittest
from pathlib import Path

SCRIPTS_DIR = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(SCRIPTS_DIR))

import refresh_backlog_targets as rbt  # noqa: E402


SAMPLE_BACKLOG = """# NSCAD Kernel Action Backlog

## Summary

| Module | Source Commit | DEFECT | DESIGN_DECISION | TEST_GAP | Card | Verdict |
|---|---|---|---|---|---|---|
| `mod-geometry` | `5fbfe27` | 1 | 0 | 0 | [mod-geometry.md](../wiki/sources/mod-geometry.md) | [verdict.md](../audits/ga-distance-intersect/0730f1e/verdict.md) |

## Items

### `mod-geometry` (`5fbfe27`)

| ID | Kind | Target | Summary | Source | Status |
|---|---|---|---|---|---|
| `ACT-GEOMETRY-042` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:10`, `nscad/src/geometry/Geometry.cpp:12-13` | Future unit `ga-tessellate-curves`. Check at `:14-15` and `demo_test.cpp:3-4`. | [plan.md](plan.md#L10) | `OPEN` |
| `ACT-GEOMETRY-044` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:10` | Already fixed item. | [plan.md](plan.md#L11) | `FIXED (5fbfe27)` |
| `ACT-GEOMETRY-045` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:10` | Approved item. | [plan.md](plan.md#L12) | `APPROVED` |
"""


def _make_repo(tmp: Path) -> Path:
    (tmp / "actions").mkdir(parents=True)
    (tmp / "actions" / "backlog.md").write_text(SAMPLE_BACKLOG, encoding="utf-8")
    geom = tmp / "nscad" / "src" / "geometry" / "Geometry.cpp"
    geom.parent.mkdir(parents=True)
    geom.write_text("\n".join(f"// line {i}" for i in range(1, 51)) + "\n", encoding="utf-8")
    tst = tmp / "nscad" / "tests" / "geometry" / "demo_test.cpp"
    tst.parent.mkdir(parents=True)
    tst.write_text("\n".join(f"// test {i}" for i in range(1, 21)) + "\n", encoding="utf-8")
    return tmp


class RefreshBacklogTargetsTests(unittest.TestCase):
    def test_updates_open_target_and_summary_and_is_idempotent(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            root = _make_repo(Path(td))
            changed, msg = rbt.refresh_backlog_target(
                root,
                "ACT-GEOMETRY-042",
                new_target="`nscad/src/geometry/Geometry.cpp:20`, `nscad/src/geometry/Geometry.cpp:22-23`",
                summary_replaces=[("`:14-15`", "`:24-25`"), ("demo_test.cpp:3-4", "demo_test.cpp:8-9")],
            )
            self.assertTrue(changed)
            self.assertIn("ACT-GEOMETRY-042", msg)
            text = (root / "actions" / "backlog.md").read_text(encoding="utf-8")
            self.assertIn("`nscad/src/geometry/Geometry.cpp:20`, `nscad/src/geometry/Geometry.cpp:22-23`", text)
            self.assertIn("`:24-25`", text)
            self.assertIn("demo_test.cpp:8-9", text)
            self.assertIn("`OPEN`", text)

            changed2, _ = rbt.refresh_backlog_target(
                root,
                "ACT-GEOMETRY-042",
                new_target="`nscad/src/geometry/Geometry.cpp:20`, `nscad/src/geometry/Geometry.cpp:22-23`",
                summary_replaces=[("`:14-15`", "`:24-25`"), ("demo_test.cpp:3-4", "demo_test.cpp:8-9")],
            )
            self.assertFalse(changed2)

    def test_stamps_and_updates_refreshed_commit_in_source(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            root = _make_repo(Path(td))
            changed1, msg1 = rbt.refresh_backlog_target(
                root,
                "ACT-GEOMETRY-042",
                new_target="`nscad/src/geometry/Geometry.cpp:20`, `nscad/src/geometry/Geometry.cpp:22-23`",
                commit="5fbfe27",
            )
            self.assertTrue(changed1)
            self.assertIn("refreshed 5fbfe27", msg1)
            text1 = (root / "actions" / "backlog.md").read_text(encoding="utf-8")
            self.assertIn("[plan.md](plan.md#L10) (refreshed 5fbfe27)", text1)

            # Re-refreshing updates the existing stamp in place rather than duplicating it
            changed2, _ = rbt.refresh_backlog_target(
                root,
                "ACT-GEOMETRY-042",
                new_target="`nscad/src/geometry/Geometry.cpp:25`, `nscad/src/geometry/Geometry.cpp:26-27`",
                commit="abcdef1",
            )
            self.assertTrue(changed2)
            text2 = (root / "actions" / "backlog.md").read_text(encoding="utf-8")
            self.assertIn("[plan.md](plan.md#L10) (refreshed abcdef1)", text2)
            self.assertNotIn("(refreshed 5fbfe27)", text2)
            self.assertEqual(text2.count("(refreshed "), 1)

    def test_refuses_non_open_rows(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            root = _make_repo(Path(td))
            for act_id in ("ACT-GEOMETRY-044", "ACT-GEOMETRY-045"):
                with self.assertRaises(rbt.Refused):
                    rbt.refresh_backlog_target(
                        root,
                        act_id,
                        new_target="`nscad/src/geometry/Geometry.cpp:20`",
                    )

    def test_refuses_changing_target_file_set(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            root = _make_repo(Path(td))
            with self.assertRaises(rbt.Refused):
                rbt.refresh_backlog_target(
                    root,
                    "ACT-GEOMETRY-042",
                    new_target="`nscad/tests/geometry/demo_test.cpp:10`",
                )

    def test_refuses_out_of_range_target_or_summary_line(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            root = _make_repo(Path(td))
            with self.assertRaises(rbt.Refused):
                rbt.refresh_backlog_target(
                    root,
                    "ACT-GEOMETRY-042",
                    new_target="`nscad/src/geometry/Geometry.cpp:999`",
                )
            with self.assertRaises(rbt.Refused):
                rbt.refresh_backlog_target(
                    root,
                    "ACT-GEOMETRY-042",
                    summary_replaces=[("demo_test.cpp:3-4", "demo_test.cpp:19-25")],
                )

    def test_dry_run_does_not_write(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            root = _make_repo(Path(td))
            before = (root / "actions" / "backlog.md").read_text(encoding="utf-8")
            changed, _ = rbt.refresh_backlog_target(
                root,
                "ACT-GEOMETRY-042",
                new_target="`nscad/src/geometry/Geometry.cpp:20`, `nscad/src/geometry/Geometry.cpp:22-23`",
                dry_run=True,
            )
            self.assertTrue(changed)
            after = (root / "actions" / "backlog.md").read_text(encoding="utf-8")
            self.assertEqual(before, after)


if __name__ == "__main__":
    unittest.main()
