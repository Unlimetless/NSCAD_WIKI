#!/usr/bin/env python3
"""Regression tests for deterministic lessons.md and post-p5 verification gates."""

from __future__ import annotations

import re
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
import nscad_wiki_lib as lib  # noqa: E402


def _sub_once(pattern: str, repl, text: str) -> str:
    out, count = re.subn(pattern, repl, text, count=1, flags=re.MULTILINE)
    if count != 1:
        raise AssertionError(f"Expected 1 match for {pattern!r}, got {count}")
    return out


def _shift_match(delta: int):
    def _repl(m: re.Match[str]) -> str:
        s = int(m.group("s")) + delta
        e = int(m.group("e")) + delta
        return f"{m.group('pre')}{s}-{e}{m.group('post')}"

    return _repl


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
        # Exact failure #5 from ga-bulge-arc Phase 5 & Batch 1/2 drift: stale 6cc6630 lines must fail.
        def _mutate(t: str) -> str:
            t = _sub_once(
                r"`nscad/src/geometry/Geometry\.cpp:\d+-\d+` \(no angular floor now\), "
                r"`nscad/src/geometry/Geometry\.cpp:\d+-\d+` \(step clamp\), "
                r"`nscad/include/nscad/geometry\.hpp:\d+-\d+` \(documented cap\)",
                "`nscad/src/geometry/Geometry.cpp:749-755` (no angular floor now), "
                "`nscad/src/geometry/Geometry.cpp:765-766` (step clamp), "
                "`nscad/include/nscad/geometry.hpp:616-617` (documented cap)",
                t,
            )
            return t

        probs = self._clone_lessons_sandbox(_mutate)
        joined = "\n".join(probs)
        self.assertIn("Geometry.cpp:749-755", joined)
        self.assertIn("Geometry.cpp:765-766", joined)
        self.assertIn("geometry.hpp:616-617", joined)

    def test_rejects_drifted_les_policy_007_and_009_lines(self):
        # Both cross-function drift (623-625 / 698-702) and intra-function drift (-15 lines) must FAIL.
        pat_007 = r"`(?P<pre>nscad/src/geometry/Geometry\.cpp:)(?P<s>\d+)-(?P<e>\d+)(?P<post>`, `nscad/include/nscad/policy\.hpp:117-118`)"
        pat_009 = r"(?P<pre>`nscad/src/hatch/HatchEngine\.cpp:296`, `nscad/src/geometry/Geometry\.cpp:)(?P<s>\d+)-(?P<e>\d+)(?P<post>`)"

        probs_cross = self._clone_lessons_sandbox(
            lambda t: _sub_once(
                pat_009,
                r"\g<pre>698-702\g<post>",
                _sub_once(pat_007, r"`\g<pre>623-625\g<post>", t),
            )
        )
        joined_cross = "\n".join(probs_cross)
        self.assertIn("LES-POLICY-007 live ref nscad/src/geometry/Geometry.cpp:623-625", joined_cross)
        self.assertIn("bulge_segment_area", joined_cross)
        self.assertIn("LES-POLICY-009 live ref nscad/src/geometry/Geometry.cpp:698-702", joined_cross)
        self.assertIn("tessellate_polyline", joined_cross)

        live_text = (ROOT / "lessons.md").read_text(encoding="utf-8")
        m007 = re.search(pat_007, live_text)
        m009 = re.search(pat_009, live_text)
        self.assertIsNotNone(m007)
        self.assertIsNotNone(m009)
        s7, e7 = int(m007.group("s")) - 15, int(m007.group("e")) - 15
        s9, e9 = int(m009.group("s")) - 15, int(m009.group("e")) - 15

        probs_intra = self._clone_lessons_sandbox(
            lambda t: _sub_once(
                pat_009,
                rf"\g<pre>{s9}-{e9}\g<post>",
                _sub_once(pat_007, rf"`\g<pre>{s7}-{e7}\g<post>", t),
            )
        )
        joined_intra = "\n".join(probs_intra)
        self.assertIn(f"LES-POLICY-007 live ref nscad/src/geometry/Geometry.cpp:{s7}-{e7}", joined_intra)
        self.assertIn("does not show the claimed code/operation", joined_intra)
        self.assertIn(f"LES-POLICY-009 live ref nscad/src/geometry/Geometry.cpp:{s9}-{e9}", joined_intra)
        self.assertIn("checked_ceil_to_size", joined_intra)

    def test_rejects_header_bleed_in_les_geometry_019_to_022(self):
        # Shifting each live bulge header slice back by -2 bleeds into the preceding declaration
        # and must FAIL without +6 masking, regardless of current nscad/ HEAD line offsets.
        pats = [
            (
                "LES-GEOMETRY-019",
                r"(?P<pre>EV:SOURCE nscad/src/geometry/Geometry\.cpp:548-589\n  - EV:SOURCE nscad/include/nscad/geometry\.hpp:)(?P<s>\d+)-(?P<e>\d+)(?P<post>)",
            ),
            (
                "LES-GEOMETRY-020",
                r"(?P<pre>EV:SOURCE nscad/src/geometry/Geometry\.cpp:592-625\n  - EV:SOURCE nscad/include/nscad/geometry\.hpp:)(?P<s>\d+)-(?P<e>\d+)(?P<post>)",
            ),
            (
                "LES-GEOMETRY-021",
                r"(?P<pre>EV:SOURCE nscad/src/geometry/Geometry\.cpp:628-659\n  - EV:SOURCE nscad/include/nscad/geometry\.hpp:)(?P<s>\d+)-(?P<e>\d+)(?P<post>)",
            ),
            (
                "LES-GEOMETRY-022",
                r"(?P<pre>EV:SOURCE nscad/include/nscad/geometry\.hpp:416-422\n  - EV:SOURCE nscad/include/nscad/geometry\.hpp:)(?P<s>\d+)-(?P<e>\d+)(?P<post>)",
            ),
        ]
        live_text = (ROOT / "lessons.md").read_text(encoding="utf-8")
        expected: list[tuple[str, str]] = []
        for les_id, pat in pats:
            m = re.search(pat, live_text)
            self.assertIsNotNone(m, les_id)
            expected.append((les_id, f"{int(m.group('s')) - 2}-{int(m.group('e')) - 2}"))

        def _mutate(t: str) -> str:
            for _, pat in pats:
                t = _sub_once(pat, _shift_match(-2), t)
            return t

        probs = self._clone_lessons_sandbox(_mutate)
        joined = "\n".join(probs)
        for les_id, span in expected:
            self.assertIn(f"{les_id} live header ref nscad/include/nscad/geometry.hpp:{span}", joined)
        self.assertIn("is_angle_on_arc", joined)

    def test_lessons_problems_rejects_stale_source_commit_against_head(self):
        head = lib.nscad_head(ROOT)
        self.assertIsNotNone(head)
        stale_sha = "6cc6630" if head != "6cc6630" else "5fbfe27"
        with tempfile.TemporaryDirectory() as td:
            tmp_root = Path(td)
            for name in ("nscad", "audits", "actions", "wiki"):
                (tmp_root / name).symlink_to(ROOT / name)
            text = (ROOT / "lessons.md").read_text(encoding="utf-8")
            stale = _sub_once(r'^source_commit:\s*"[^"]+"', f'source_commit: "{stale_sha}"', text)
            self.assertNotEqual(stale, text)
            (tmp_root / "lessons.md").write_text(stale, encoding="utf-8")
            probs = evc.lessons_problems(tmp_root, expected_head=head)
            self.assertTrue(
                any(f"frontmatter source_commit '{stale_sha}' != nscad HEAD '{head}'" in p for p in probs),
                probs,
            )

    def test_lint_wiki_strict_rejects_wiki_synthesis_and_entity_header_bleed(self):
        # End-to-end lint_wiki.py --strict check on mod-geometry.md Synthesis, bulge-kind.md,
        # bulge-arc.md, and stale lessons.md source_commit against live git HEAD.
        head = lib.nscad_head(ROOT)
        self.assertIsNotNone(head)
        stale_sha = "6cc6630" if head != "6cc6630" else "5fbfe27"
        with tempfile.TemporaryDirectory() as td:
            tmp_root = Path(td)
            for name in (".git", "nscad", "audits", "actions", "raw", "index.md", "overview.md", "log.md", "open-questions.md", "AGENTS.md"):
                src = ROOT / name
                if src.exists():
                    (tmp_root / name).symlink_to(src)
            shutil.copytree(ROOT / "wiki", tmp_root / "wiki")
            # Copy lessons.md with stale source_commit
            les_text = (ROOT / "lessons.md").read_text(encoding="utf-8")
            (tmp_root / "lessons.md").write_text(
                _sub_once(r'^source_commit:\s*"[^"]+"', f'source_commit: "{stale_sha}"', les_text),
                encoding="utf-8",
            )
            # Inject -2 header bleed into Synthesis and entity Main Claims (commit-independent)
            mod_g = tmp_root / "wiki" / "sources" / "mod-geometry.md"
            mg_text = mod_g.read_text(encoding="utf-8")
            mg_text = _sub_once(
                r"(?P<pre>nscad/include/nscad/geometry\.hpp:416-422`, `nscad/include/nscad/geometry\.hpp:)(?P<s>\d+)-(?P<e>\d+)(?P<post>`)",
                _shift_match(-2),
                mg_text,
            )
            mg_text = _sub_once(
                r"(?P<pre>nscad/src/geometry/Geometry\.cpp:491-492`, `nscad/include/nscad/geometry\.hpp:)(?P<s>\d+)-(?P<e>\d+)(?P<post>`)",
                _shift_match(-2),
                mg_text,
            )
            mg_text = _sub_once(
                r"(?P<pre>nscad/src/geometry/Geometry\.cpp:548-589`, `nscad/include/nscad/geometry\.hpp:)(?P<s>\d+)-(?P<e>\d+)(?P<post>`)",
                _shift_match(-2),
                mg_text,
            )
            mod_g.write_text(mg_text, encoding="utf-8")

            bk = tmp_root / "wiki" / "entities" / "bulge-kind.md"
            bk.write_text(
                _sub_once(
                    r"(?P<pre>nscad/include/nscad/geometry\.hpp:416-422`, `nscad/include/nscad/geometry\.hpp:)(?P<s>\d+)-(?P<e>\d+)(?P<post>`)",
                    _shift_match(-2),
                    bk.read_text(encoding="utf-8"),
                ),
                encoding="utf-8",
            )

            ba = tmp_root / "wiki" / "entities" / "bulge-arc.md"
            ba_text = ba.read_text(encoding="utf-8")
            ba_text = _sub_once(
                r"(?P<pre>nscad/include/nscad/geometry\.hpp:403-414`, `nscad/include/nscad/geometry\.hpp:)(?P<s>\d+)-(?P<e>\d+)(?P<post>`)",
                _shift_match(-2),
                ba_text,
            )
            ba_text = _sub_once(
                r"(?P<pre>nscad/src/geometry/Geometry\.cpp:548-625`, `nscad/include/nscad/geometry\.hpp:)(?P<s>\d+)-(?P<e>\d+)(?P<post>`)",
                _shift_match(-2),
                ba_text,
            )
            ba.write_text(ba_text, encoding="utf-8")

            proc = subprocess.run(
                [sys.executable, str(SCRIPTS / "lint_wiki.py"), "--strict", "--root", str(tmp_root)],
                stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT,
                text=True,
            )
            self.assertEqual(proc.returncode, 1, proc.stdout)
            self.assertIn(f"[evidence-lessons] lessons.md:10: frontmatter source_commit '{stale_sha}' != nscad HEAD", proc.stdout)
            self.assertIn("[wiki-stale-ref] wiki/sources/mod-geometry.md:", proc.stdout)
            self.assertIn("[wiki-stale-ref] wiki/entities/bulge-kind.md:", proc.stdout)
            self.assertIn("[wiki-stale-ref] wiki/entities/bulge-arc.md:", proc.stdout)

    def test_gate_post_p5_fails_on_stale_lessons_source_commit(self):
        # Verify gate_post_p5 enforces lessons.md frontmatter source_commit == nscad HEAD
        with tempfile.TemporaryDirectory() as td:
            fake_lessons = Path(td) / "lessons.md"
            text = (ROOT / "lessons.md").read_text(encoding="utf-8")
            stale = _sub_once(r'^source_commit:\s*"[^"]+"', 'source_commit: "5fbfe27"', text)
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
