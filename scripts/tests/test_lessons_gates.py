#!/usr/bin/env python3
"""Regression tests for deterministic lessons.md and post-p5 verification gates."""

from __future__ import annotations

import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SCRIPTS = ROOT / "scripts"
sys.path.insert(0, str(SCRIPTS))

import evidence_check as evc  # noqa: E402
import gate_phase  # noqa: E402


class LessonsDeterministicGateTests(unittest.TestCase):
    """Prove all 7 ga-bulge-arc Phase 5 failure modes fail deterministically."""

    def _clone_lessons_sandbox(self, mutator) -> list[str]:
        """Copy lessons.md into a temp root symlinked to real repo dirs, mutate it, and run lessons_problems."""
        with tempfile.TemporaryDirectory() as td:
            tmp_root = Path(td)
            for name in ("nscad", "audits", "actions", "wiki"):
                (tmp_root / name).symlink_to(ROOT / name)
            text = (ROOT / "lessons.md").read_text(encoding="utf-8")
            mutated = mutator(text)
            self.assertNotEqual(mutated, text, "mutator must actually change lessons.md")
            (tmp_root / "lessons.md").write_text(mutated, encoding="utf-8")
            return evc.lessons_problems(tmp_root)

    def test_live_repo_lessons_passes_cleanly(self):
        probs = evc.lessons_problems(ROOT)
        self.assertEqual(probs, [], "\n".join(probs))

    def test_rejects_wrong_verdict_item_anchor_item7_and_item8(self):
        # Exact failure #1 & #2 from ga-bulge-arc Phase 5: #L175 / #L193 instead of #L148 / #L168
        probs = self._clone_lessons_sandbox(
            lambda t: t.replace(
                "[verdict.md item 7](audits/ga-bulge-arc/5fbfe27/verdict.md#L148) (Item 7), "
                "[item 8](audits/ga-bulge-arc/5fbfe27/verdict.md#L168) (Item 8)",
                "[verdict.md item 7](audits/ga-bulge-arc/5fbfe27/verdict.md#L175) (Item 7), "
                "[item 8](audits/ga-bulge-arc/5fbfe27/verdict.md#L193) (Item 8)",
                1,
            )
        )
        joined = "\n".join(probs)
        self.assertIn("must land on '## Item 7' heading", joined)
        self.assertIn("must land on '## Item 8' heading", joined)

    def test_rejects_wrong_backlog_act_anchor(self):
        probs = self._clone_lessons_sandbox(
            lambda t: t.replace(
                "[ACT-GEOMETRY-060](actions/backlog.md#L175)",
                "[ACT-GEOMETRY-060](actions/backlog.md#L176)",
                1,
            )
        )
        self.assertTrue(
            any("does not land on ACT-GEOMETRY-060" in p for p in probs),
            probs,
        )

    def test_rejects_truncated_multi_item_ev_measured_range(self):
        # Exact failure #3 from ga-bulge-arc Phase 5: :13-15 truncates Item 8's 15-16 (misses line 16)
        probs = self._clone_lessons_sandbox(
            lambda t: t.replace(
                "EV:MEASURED audits/ga-bulge-arc/5fbfe27/evidence/vf_gba_w1-O0.txt:13-16",
                "EV:MEASURED audits/ga-bulge-arc/5fbfe27/evidence/vf_gba_w1-O0.txt:13-15",
                1,
            )
        )
        self.assertTrue(
            any("misses verdict.md Item 8 vf_gba_w1-O0.txt:15-16" in p and "16" in p for p in probs),
            probs,
        )

    def test_rejects_multi_item_lesson_omitting_second_item_measured_lines(self):
        probs = self._clone_lessons_sandbox(
            lambda t: t.replace(
                "EV:MEASURED audits/ga-bulge-arc/5fbfe27/evidence/vf_gba_w1-O0.txt:13-16",
                "EV:MEASURED audits/ga-bulge-arc/5fbfe27/evidence/vf_gba_w1-O0.txt:13-14",
                1,
            )
        )
        self.assertTrue(
            any("misses verdict.md Item 8 vf_gba_w1-O0.txt:15-16" in p and "15, 16" in p for p in probs),
            probs,
        )

    def test_rejects_action_items_table_anchor_when_verdict_has_item_headings(self):
        probs = self._clone_lessons_sandbox(
            lambda t: t.replace(
                "[verdict.md item 1](audits/ga-angle-clip-offset/8fc33c5/verdict.md#L18)",
                "[verdict.md item 1](audits/ga-angle-clip-offset/8fc33c5/verdict.md#L379)",
                1,
            ).replace(
                "[verdict.md item 2](audits/geometry-primitives/3a57002/verdict.md#L63)",
                "[verdict.md item 2](audits/geometry-primitives/3a57002/verdict.md#L486)",
                1,
            )
        )
        joined = "\n".join(probs)
        self.assertIn("must land on '## Item 1' heading", joined)
        self.assertIn("must land on '## Item 2' heading", joined)

    def test_legacy_table_archive_fallback_still_rejects_wrong_row(self):
        # exact-predicates/9b40265 has no '## Item N' headings (table-only legacy archive):
        # live #L460 passes, wrong #L461 fails.
        probs = self._clone_lessons_sandbox(
            lambda t: t.replace(
                "[verdict.md item 5](audits/exact-predicates/9b40265/verdict.md#L460)",
                "[verdict.md item 5](audits/exact-predicates/9b40265/verdict.md#L461)",
                1,
            )
        )
        self.assertTrue(
            any("does not land on Item 5" in p for p in probs),
            probs,
        )

    def test_rejects_items_and_list_raw_line_label_and_les_internal_002_drift(self):
        # 1) Legacy 9b40265 LES-INTERNAL-002 item 12 / item 18 wrong rows must FAIL
        probs_drift = self._clone_lessons_sandbox(
            lambda t: t.replace(
                "[verdict.md item 12](audits/exact-predicates/9b40265/verdict.md#L467) and "
                "[item 18](audits/exact-predicates/9b40265/verdict.md#L473)",
                "[verdict.md item 12](audits/exact-predicates/9b40265/verdict.md#L468) and "
                "[item 18](audits/exact-predicates/9b40265/verdict.md#L474)",
                1,
            )
        )
        joined_drift = "\n".join(probs_drift)
        self.assertIn("does not land on Item 12", joined_drift)
        self.assertIn("does not land on Item 18", joined_drift)

        # 2) 'items 12 and 18' on one line and raw '[L473]' label must both FAIL
        probs_raw = self._clone_lessons_sandbox(
            lambda t: t.replace(
                "[verdict.md item 12](audits/exact-predicates/9b40265/verdict.md#L467) and "
                "[item 18](audits/exact-predicates/9b40265/verdict.md#L473)",
                "[verdict.md items 12 and 18](audits/exact-predicates/9b40265/verdict.md#L467) and "
                "[L473](audits/exact-predicates/9b40265/verdict.md#L473)",
                1,
            )
        )
        joined_raw = "\n".join(probs_raw)
        self.assertIn("does not land on Item 18", joined_raw)
        self.assertIn("raw line label", joined_raw)

    def test_rejects_zero_overlap_missing_ev_measured_ranges(self):
        # Single-item zero-overlap gap (LES-GEOMETRY-010 missing 13-14),
        # multi-item zero-overlap gap (LES-GEOMETRY-012 missing 21-24 and LES-GEOMETRY-022 missing 13-14).
        probs = self._clone_lessons_sandbox(
            lambda t: t.replace(
                "  - EV:MEASURED audits/ga-distance-intersect/0730f1e/evidence/vf_gadi_window-O0.txt:13-14\n",
                "",
                1,
            ).replace(
                "EV:MEASURED audits/ga-distance-intersect/0730f1e/evidence/vf_gadi_inf_cells-O0.txt:13-24",
                "EV:MEASURED audits/ga-distance-intersect/0730f1e/evidence/vf_gadi_inf_cells-O0.txt:13-20",
                1,
            ).replace(
                "  - EV:MEASURED audits/ga-bulge-arc/5fbfe27/evidence/vf_gba_w1-O0.txt:13-14\n",
                "",
                1,
            )
        )
        joined = "\n".join(probs)
        self.assertIn("LES-GEOMETRY-010 EV:MEASURED misses verdict.md Item 13 vf_gadi_window-O0.txt:13-14", joined)
        self.assertIn("LES-GEOMETRY-012 EV:MEASURED misses verdict.md Item 4 vf_gadi_inf_cells-O0.txt:21-24", joined)
        self.assertIn("LES-GEOMETRY-022 EV:MEASURED misses verdict.md Item 1 vf_gba_w1-O0.txt:13-14", joined)

    def test_rejects_wrong_probe_file_choice_on_cited_verdict_item(self):
        # LES-GEOMETRY-016 citing only gaco_b1_matrix-O0.txt while Item 13 cites vf_gaco_area2-O0.txt:14
        probs = self._clone_lessons_sandbox(
            lambda t: t.replace(
                "  - EV:MEASURED audits/ga-angle-clip-offset/8fc33c5/evidence/vf_gaco_area2-O0.txt:14\n",
                "",
                1,
            )
        )
        self.assertTrue(
            any("LES-GEOMETRY-016 EV:MEASURED misses verdict.md Item 13 vf_gaco_area2-O0.txt:14" in p for p in probs),
            probs,
        )

    def test_rejects_tree_2_1_off_by_one_bulge_kind_finite_pt_and_isfinite_bulge(self):
        # Exact failure #4 from ga-bulge-arc Phase 5: Geometry.cpp:475 / :476 instead of :474
        probs = self._clone_lessons_sandbox(
            lambda t: t.replace(
                "`nscad/src/geometry/Geometry.cpp:456`, `nscad/src/geometry/Geometry.cpp:474`, "
                "`nscad/src/geometry/Geometry.cpp:550`, `nscad/src/geometry/Geometry.cpp:576`, "
                "`nscad/src/geometry/Geometry.cpp:594`, `nscad/src/geometry/Geometry.cpp:631-637`). "
                "`std::isfinite(bulge)` is checked inline beside `finite_pt` on bulge metrics "
                "(`nscad/src/geometry/Geometry.cpp:474`, `nscad/src/geometry/Geometry.cpp:550`, "
                "`nscad/src/geometry/Geometry.cpp:576`, `nscad/src/geometry/Geometry.cpp:594`).",
                "`nscad/src/geometry/Geometry.cpp:456`, `nscad/src/geometry/Geometry.cpp:475`, "
                "`nscad/src/geometry/Geometry.cpp:550`, `nscad/src/geometry/Geometry.cpp:576`, "
                "`nscad/src/geometry/Geometry.cpp:594`, `nscad/src/geometry/Geometry.cpp:631-637`). "
                "`std::isfinite(bulge)` is checked inline beside `finite_pt` on bulge metrics "
                "(`nscad/src/geometry/Geometry.cpp:476`, `nscad/src/geometry/Geometry.cpp:550`).",
                1,
            )
        )
        joined = "\n".join(probs)
        self.assertIn("Geometry.cpp:475 does not contain 'finite_pt'", joined)
        self.assertIn("Geometry.cpp:476 does not contain isfinite, bulge", joined)

    def test_rejects_drifted_les_policy_006_lines(self):
        # Exact failure #5 from ga-bulge-arc Phase 5: pre-6cc6630 lines 687-693, 703-704, geometry.hpp:601-602
        probs = self._clone_lessons_sandbox(
            lambda t: t.replace(
                "`nscad/src/geometry/Geometry.cpp:749-755` (no angular floor now), "
                "`nscad/src/geometry/Geometry.cpp:765-766` (step clamp), "
                "`nscad/include/nscad/geometry.hpp:616-617` (documented cap)",
                "`nscad/src/geometry/Geometry.cpp:687-693` (no angular floor now), "
                "`nscad/src/geometry/Geometry.cpp:703-704` (step clamp), "
                "`nscad/include/nscad/geometry.hpp:601-602` (documented cap)",
                1,
            )
        )
        joined = "\n".join(probs)
        self.assertIn("Geometry.cpp:687-693", joined)
        self.assertIn("Geometry.cpp:703-704", joined)
        self.assertIn("geometry.hpp:601-602", joined)

    def test_rejects_drifted_les_policy_007_and_009_lines(self):
        # Exact failures #6 & #7 from ga-bulge-arc Phase 5: 623-625 (in bulge_segment_area) & 698-702 (in arc_segment_bounds)
        probs = self._clone_lessons_sandbox(
            lambda t: t.replace(
                "`nscad/src/geometry/Geometry.cpp:685-687`, `nscad/include/nscad/policy.hpp:117-118`",
                "`nscad/src/geometry/Geometry.cpp:623-625`, `nscad/include/nscad/policy.hpp:117-118`",
                1,
            ).replace(
                "`nscad/src/geometry/Geometry.cpp:760-764`",
                "`nscad/src/geometry/Geometry.cpp:698-702`",
                1,
            )
        )
        joined = "\n".join(probs)
        self.assertIn("LES-POLICY-007 live ref nscad/src/geometry/Geometry.cpp:623-625", joined)
        self.assertIn("bulge_segment_area", joined)
        self.assertIn("LES-POLICY-009 live ref nscad/src/geometry/Geometry.cpp:698-702", joined)
        self.assertIn("arc_segment_bounds", joined)

    def test_gate_post_p5_fails_on_stale_lessons_source_commit(self):
        # Verify gate_post_p5 enforces lessons.md frontmatter source_commit == nscad HEAD
        with tempfile.TemporaryDirectory() as td:
            fake_lessons = Path(td) / "lessons.md"
            text = (ROOT / "lessons.md").read_text(encoding="utf-8")
            stale = text.replace('source_commit: "6cc6630"', 'source_commit: "5fbfe27"', 1)
            self.assertNotEqual(stale, text)
            fake_lessons.write_text(stale, encoding="utf-8")

            orig_lessons = gate_phase.LESSONS_MD
            try:
                gate_phase.LESSONS_MD = fake_lessons
                rep = gate_phase.Report("post-p5", "ga-bulge-arc")
                ns = type("Args", (), {"unit_id": "ga-bulge-arc"})()
                gate_phase.gate_post_p5(rep, ns)
            finally:
                gate_phase.LESSONS_MD = orig_lessons

            by_label = {c["name"]: (c["ok"], c["detail"]) for c in rep.checks}
            self.assertIn("lessons.md source_commit == nscad HEAD", by_label)
            self.assertFalse(by_label["lessons.md source_commit == nscad HEAD"][0])
            self.assertIn("5fbfe27", by_label["lessons.md source_commit == nscad HEAD"][1])
            self.assertIn("evidence_check.py --lessons", by_label)

    def test_plan_schema_commit_aware_backlog_overlap_for_refreshed_open_rows(self):
        import plan_schema

        bl_map = plan_schema._load_backlog_map(ROOT)
        bl_items = plan_schema._load_backlog_items(ROOT)
        ctx = evc.Ctx(ROOT, ROOT / "actions" / "plan-ga-bulge-arc-1-history", base_commit="5fbfe27", source_commit="5fbfe27")
        cache: dict[tuple[str, str], list[dict]] = {}

        # Geometry.cpp:611 at 5fbfe27 is inside tessellate_polyline -> matches refreshed ACT-GEOMETRY-072 (6cc6630)
        _, spans72 = bl_map["ACT-GEOMETRY-072"]
        self.assertTrue(
            plan_schema._target_overlaps_entry(
                ctx, bl_items["ACT-GEOMETRY-072"], spans72, "nscad/src/geometry/Geometry.cpp", 611, cache
            )
        )
        # Same line 611 at 5fbfe27 does NOT match ACT-GEOMETRY-070 (arc_segment_bounds at 6cc6630)
        _, spans70 = bl_map["ACT-GEOMETRY-070"]
        self.assertFalse(
            plan_schema._target_overlaps_entry(
                ctx, bl_items["ACT-GEOMETRY-070"], spans70, "nscad/src/geometry/Geometry.cpp", 611, cache
            )
        )


if __name__ == "__main__":
    unittest.main()
