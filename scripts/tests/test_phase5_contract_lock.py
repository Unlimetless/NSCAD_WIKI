#!/usr/bin/env python3
"""Phase 5 lock: Tree, Verified Rule, and card Synthesis keep header keep-classes."""

from __future__ import annotations

import re
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SCRIPTS = ROOT / "scripts"
sys.path.insert(0, str(SCRIPTS))

import evidence_check as evc  # noqa: E402
import gate_phase  # noqa: E402


BAD_TREE = (
    "    - **4.1.5 Closed, unit `#9` `ga-tessellate-curves` (audited at `6f68c58`):** "
    "`tessellate_polyline` and `tessellate_bulge` return empty on invalid input and scan "
    "the full bulges span; finite Straight and finite short-chord Degenerate keep finite "
    "chord or vertex output; `arc_segment_bounds` returns an arc box or empty like bulge "
    "metrics; circle and line-arc intersections preserve distinct out-parameters on failure "
    "and reject aliased `out_i1`/`out_i2`; reach tests call `detail::length_reaches` "
    "(`LES-GEOMETRY-023`, `LES-GEOMETRY-024`, `LES-GEOMETRY-025`, `LES-GEOMETRY-026`).\n"
    "      - Helper: `finite_pt` (`nscad/src/geometry/Geometry.cpp:25`).\n"
)

GOOD_TREE = (
    "    - **4.1.5 Closed, unit `#9` `ga-tessellate-curves` (audited at `6f68c58`):** "
    "`tessellate_polyline` and `tessellate_bulge` return empty on invalid input; finite "
    "Straight and finite short-chord Degenerate keep finite chord or vertex output; "
    "`arc_segment_bounds` returns an arc box for a valid Arc, the finite chord box for "
    "finite Straight and finite short-chord Degenerate, and empty Bounds2D on invalid "
    "input (`LES-GEOMETRY-023`, `LES-GEOMETRY-024`).\n"
    "      - Helper: `finite_pt` (`nscad/src/geometry/Geometry.cpp:25`).\n"
)


def _with_tree_branch(text: str, branch: str, group_hi: str = "9", pending_lo: str = "10") -> str:
    text = re.sub(
        r"  - \*\*4\.1 Primitive & Curve Geometry\*\* \(units `#5`\.\.`#\d+`; the contracts are under 4\.1\.1\)",
        f"  - **4.1 Primitive & Curve Geometry** (units `#5`..`#{group_hi}`; the contracts are under 4.1.1)",
        text,
        count=1,
    )
    text = re.sub(
        r"  - \*\*4\.2 Polygon, Offset & Boolean Topology\*\* \(`#\d+`\.\.`#12`\) -- pending",
        f"  - **4.2 Polygon, Offset & Boolean Topology** (`#{pending_lo}`..`#12`) -- pending",
        text,
        count=1,
    )
    pat_415 = re.compile(
        r"^    - \*\*4\.1\.5 Closed, unit `#9` `ga-tessellate-curves`.*?(?=^  - \*\*4\.2 )",
        re.M | re.S,
    )
    if pat_415.search(text):
        return pat_415.sub(branch, text, count=1)
    pat_414_helper = re.compile(r"^(      - Helper: `bulge_kind`[^\n]*\n)", re.M)
    if not pat_414_helper.search(text):
        raise AssertionError("4.1.4 helper line not found")
    return pat_414_helper.sub(r"\1" + branch, text, count=1)


class Phase5ContractLockTests(unittest.TestCase):
    def test_live_repo_lessons_and_cards_pass_contract_lock(self):
        self.assertEqual(evc.lessons_problems(ROOT), [])
        self.assertEqual(evc.wiki_card_contract_problems(ROOT), [])

    def test_bad_tree_dropping_arc_segment_bounds_keep_classes_fails(self):
        live = (ROOT / "lessons.md").read_text(encoding="utf-8")
        mutated = _with_tree_branch(live, BAD_TREE)
        with tempfile.TemporaryDirectory() as td:
            tmp = Path(td)
            for name in ("nscad", "audits", "actions", "wiki"):
                (tmp / name).symlink_to(ROOT / name)
            (tmp / "lessons.md").write_text(mutated, encoding="utf-8")
            probs = evc.lessons_problems(tmp)
        joined = "\n".join(probs)
        self.assertIn("arc_segment_bounds", joined)
        self.assertIn("Straight", joined)
        self.assertIn("short-chord Degenerate", joined)
        self.assertIn("chord box", joined)

    def test_good_tree_keeps_header_keep_classes(self):
        live = (ROOT / "lessons.md").read_text(encoding="utf-8")
        mutated = _with_tree_branch(live, GOOD_TREE)
        with tempfile.TemporaryDirectory() as td:
            tmp = Path(td)
            for name in ("nscad", "audits", "actions", "wiki"):
                (tmp / name).symlink_to(ROOT / name)
            (tmp / "lessons.md").write_text(mutated, encoding="utf-8")
            tree_probs = [
                p for p in evc.lessons_problems(tmp)
                if "keep token" in p or "does not name" in p or "does not include" in p
            ]
        self.assertEqual(tree_probs, [])

    def test_phase5_close_requires_tree_branch_for_closing_unit(self):
        live = (ROOT / "lessons.md").read_text(encoding="utf-8")
        mutated = _with_tree_branch(live, "", group_hi="8", pending_lo="9")
        with tempfile.TemporaryDirectory() as td:
            tmp = Path(td)
            for name in ("nscad", "audits", "actions", "wiki"):
                (tmp / name).symlink_to(ROOT / name)
            (tmp / "lessons.md").write_text(mutated, encoding="utf-8")
            probs = evc.phase5_close_problems(tmp, "ga-tessellate-curves")
        self.assertTrue(
            any("no Closed branch for unit `ga-tessellate-curves`" in p for p in probs),
            probs,
        )

    def test_phase5_close_rejects_bad_tree_keep_class_drop(self):
        live = (ROOT / "lessons.md").read_text(encoding="utf-8")
        mutated = _with_tree_branch(live, BAD_TREE)
        with tempfile.TemporaryDirectory() as td:
            tmp = Path(td)
            for name in ("nscad", "audits", "actions", "wiki"):
                (tmp / name).symlink_to(ROOT / name)
            (tmp / "lessons.md").write_text(mutated, encoding="utf-8")
            probs = evc.phase5_close_problems(tmp, "ga-tessellate-curves")
        joined = "\n".join(probs)
        self.assertIn("arc_segment_bounds", joined)
        self.assertTrue("chord box" in joined or "Straight" in joined, joined)

    def test_group_range_must_include_new_closed_unit(self):
        live = (ROOT / "lessons.md").read_text(encoding="utf-8")
        mutated = _with_tree_branch(live, GOOD_TREE, group_hi="8", pending_lo="10")
        with tempfile.TemporaryDirectory() as td:
            tmp = Path(td)
            for name in ("nscad", "audits", "actions", "wiki"):
                (tmp / name).symlink_to(ROOT / name)
            (tmp / "lessons.md").write_text(mutated, encoding="utf-8")
            probs = evc.lessons_problems(tmp)
        joined = "\n".join(probs)
        self.assertIn("does not include closed unit #9", joined)

    def test_gate_post_p5_fails_without_tessellate_tree_branch(self):
        live = (ROOT / "lessons.md").read_text(encoding="utf-8")
        mutated = _with_tree_branch(live, "", group_hi="8", pending_lo="9")
        with tempfile.TemporaryDirectory() as td:
            tmp = Path(td)
            for name in (".git", "nscad", "audits", "actions", "wiki", "scripts"):
                (tmp / name).symlink_to(ROOT / name)
            (tmp / "lessons.md").write_text(mutated, encoding="utf-8")
            orig_root = gate_phase.ROOT_DIR
            orig_lessons = gate_phase.LESSONS_MD
            orig_skip = __import__("os").environ.get("NSCAD_SKIP_RECURSIVE_UNITTEST")
            try:
                __import__("os").environ["NSCAD_SKIP_RECURSIVE_UNITTEST"] = "1"
                gate_phase.ROOT_DIR = tmp
                gate_phase.LESSONS_MD = tmp / "lessons.md"
                rep = gate_phase.Report("post-p5", "ga-tessellate-curves")
                ns = type("Args", (), {"unit_id": "ga-tessellate-curves"})()
                gate_phase.gate_post_p5(rep, ns)
            finally:
                gate_phase.ROOT_DIR = orig_root
                gate_phase.LESSONS_MD = orig_lessons
                if orig_skip is None:
                    __import__("os").environ.pop("NSCAD_SKIP_RECURSIVE_UNITTEST", None)
                else:
                    __import__("os").environ["NSCAD_SKIP_RECURSIVE_UNITTEST"] = orig_skip
        by_label = {c["name"]: (c["ok"], c["detail"]) for c in rep.checks}
        self.assertIn("Phase 5 Tree/card preserve closed header keep classes", by_label)
        self.assertFalse(by_label["Phase 5 Tree/card preserve closed header keep classes"][0])
        self.assertIn("ga-tessellate-curves", by_label["Phase 5 Tree/card preserve closed header keep classes"][1])


if __name__ == "__main__":
    unittest.main()
