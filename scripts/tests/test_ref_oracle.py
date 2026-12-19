"""
Tests for scripts/ref_oracle.py (stdlib unittest, no network, no git, no compiler).

The script under test is run from NSCAD_SCRIPTS_DIR (default: the parent of this
folder), so the same tests can be run against an original and a changed copy:
  NSCAD_SCRIPTS_DIR=/path/to/scripts python3 -m unittest discover -s scripts/tests -v
"""

from __future__ import annotations

import importlib.util
import json
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPTS = Path(os.environ.get("NSCAD_SCRIPTS_DIR", str(Path(__file__).resolve().parent.parent))).resolve()
sys.path.insert(0, str(SCRIPTS))

import evidence_check as evc  # noqa: E402

ORACLE = SCRIPTS / "ref_oracle.py"
HAS_MPMATH = importlib.util.find_spec("mpmath") is not None


def ref_of(text: str, case: int, field: str) -> str:
    """The reference double (repr) printed for one field of one case."""
    head = f"case {case} {field} "
    for ln in text.splitlines():
        if ln.startswith(head):
            return ln.split(" ref ", 1)[1].split(" ", 1)[0]
    raise AssertionError(f"no line for case {case} field {field}")


def line_of(text: str, case: int, field: str) -> str:
    head = f"case {case} {field} "
    for ln in text.splitlines():
        if ln.startswith(head):
            return ln
    raise AssertionError(f"no line for case {case} field {field}")


class OracleBase(unittest.TestCase):
    def setUp(self) -> None:
        self.assertTrue(ORACLE.is_file(), f"{ORACLE} does not exist")
        self._tmp = tempfile.TemporaryDirectory()
        self.tmp = Path(self._tmp.name)
        self.ev = self.tmp / "rep" / "evidence"

    def tearDown(self) -> None:
        self._tmp.cleanup()

    def run_spec(self, spec: object | str, name: str = "t", ev: Path | None = None) -> tuple[int, str, str]:
        """Run the oracle; returns (exit code, .ref.txt text or "", stderr)."""
        ev = ev or self.ev
        text = spec if isinstance(spec, str) else json.dumps(spec)
        sp = self.tmp / f"{name}.json"
        sp.write_text(text, encoding="ascii")
        p = subprocess.run([sys.executable, str(ORACLE), "--spec", str(sp), "--evidence-dir", str(ev),
                            "--root", str(self.tmp)], capture_output=True, text=True, timeout=120)
        out = ""
        refs = sorted(ev.glob(f"{name}*.ref.txt")) if ev.is_dir() else []
        if refs:
            out = refs[-1].read_text(encoding="ascii")
        return p.returncode, out, p.stderr


class SegmentTests(OracleBase):
    def test_intersection_exact_and_ulp_verdict(self) -> None:
        case = {"op": "segment_intersection", "p1": [0, 0], "p2": [3, 1], "p3": [0, 1], "p4": [1, 0],
                "measured": {"x": "0.75", "y": "0.25", "class": "intersect"}, "tol": {"ulp": 0}}
        rc, out, err = self.run_spec({"cases": [case]})
        self.assertEqual(rc, 0, err)
        self.assertIn("ref 0.75 ~ 7.5", line_of(out, 1, "x"))
        self.assertIn("(exact)", line_of(out, 1, "x"))
        self.assertIn("-> WITHIN", line_of(out, 1, "x"))
        self.assertIn("-> MATCH", line_of(out, 1, "class"))
        self.assertEqual(ref_of(out, 1, "t"), "0.25")
        case["measured"] = {"x": "0.7500000000000001"}
        rc, out, err = self.run_spec({"cases": [case]}, name="u")
        self.assertEqual(rc, 1, err)
        self.assertIn("ulp 1 ", line_of(out, 1, "x"))
        self.assertIn("-> OUTSIDE", line_of(out, 1, "x"))

    def test_symmetry_swapped_segments_same_point(self) -> None:
        a = {"op": "segment_intersection", "p1": ["0.1", "0.2"], "p2": ["3.3", "1.7"], "p3": ["0.3", "1.9"],
             "p4": ["2.9", "0.05"]}
        b = dict(a, p1=a["p3"], p2=a["p4"], p3=a["p1"], p4=a["p2"])
        rc, out, err = self.run_spec({"cases": [a, b]})
        self.assertEqual(rc, 0, err)
        for f in ("x", "y"):
            self.assertEqual(ref_of(out, 1, f), ref_of(out, 2, f))
        self.assertEqual(ref_of(out, 1, "t"), ref_of(out, 2, "u"))

    def test_overlap_collinear_exact(self) -> None:
        case = {"op": "segments_overlap", "p1": [0, 0], "p2": [4, 0], "p3": [3, 0], "p4": [6, 0]}
        rc, out, err = self.run_spec({"cases": [case]})
        self.assertEqual(rc, 0, err)
        self.assertIn("ref true", line_of(out, 1, "collinear"))
        self.assertIn("ref true", line_of(out, 1, "overlap"))
        self.assertEqual(ref_of(out, 1, "overlap_length"), "1.0")


class RejectTests(OracleBase):
    def test_non_finite_inputs_rejected_nothing_written(self) -> None:
        specs = ['{"cases": [{"op": "distance", "a": [NaN, 0], "b": [0, 0]}]}',
                 '{"cases": [{"op": "distance", "a": [Infinity, 0], "b": [0, 0]}]}',
                 '{"cases": [{"op": "distance", "a": [1e400, 0], "b": [0, 0]}]}',
                 '{"cases": [{"op": "segments_overlap", "p1": [0, 0], "p2": [1, 0], "p3": [0, 0], "p4": ["nan", 0]}]}',
                 '{"cases": [{"op": "bulge_arc", "p1": [0, 0], "p2": [1, 0], "bulge": "nan"}]}',
                 '{"cases": [{"op": "normalize_angle", "x": "-inf"}]}']
        for i, s in enumerate(specs):
            rc, out, err = self.run_spec(s, name=f"n{i}")
            self.assertEqual(rc, 2, s)
            self.assertEqual(out, "", s)
            self.assertTrue("rejected" in err or "not a number" in err or "non-finite" in err, err)
        self.assertFalse(self.ev.exists())

    def test_offset_distance_count_must_equal_n(self) -> None:
        sq = [[0, 0], [4, 0], [4, 4], [0, 4]]
        rc, out, err = self.run_spec({"cases": [{"op": "offset_edges_miter", "points": sq, "distances": [1] * 5}]})
        self.assertEqual(rc, 2)
        self.assertIn("exactly n = 4", err)
        self.assertEqual(out, "")

    def test_bad_spec_rejected(self) -> None:
        for i, s in enumerate(['{"cases": []}', '{"cases": [{"op": "nope"}]}',
                               '{"cases": [{"op": "distance", "a": [0, 0]}]}',
                               '{"cases": [{"op": "distance", "a": [0, 0], "b": [1, 0], "measured": {"zz": "1"}}]}',
                               '{"cases": [{"op": "circle_circle", "c1": [0, 0], "r1": -1, "c2": [1, 0], "r2": 1}]}']):
            rc, out, err = self.run_spec(s, name=f"b{i}")
            self.assertEqual(rc, 2, s)
            self.assertEqual(out, "", s)


class CircleTests(OracleBase):
    def test_tangent_h2_zero_and_near_tangent_two_points(self) -> None:
        cases = [{"op": "circle_circle", "c1": [0, 0], "r1": 1, "c2": [2, 0], "r2": 1,
                  "measured": {"count": "1"}},
                 {"op": "circle_circle", "c1": [0, 0], "r1": "1.0000005", "c2": [2, 0], "r2": "1.0000005",
                  "measured": {"count": "1"}}]
        rc, out, err = self.run_spec({"cases": cases})
        self.assertEqual(rc, 1, err)
        self.assertIn("ref 0.0 ", line_of(out, 1, "h2"))
        self.assertIn("-> MATCH", line_of(out, 1, "count"))
        self.assertIn("ref 2 | measured 1 -> MISMATCH", line_of(out, 2, "count"))

    def test_symmetry_swapped_circles_swap_left_right(self) -> None:
        a = {"op": "circle_circle", "c1": ["0.1", "0.3"], "r1": "1.7", "c2": ["2.2", "0.9"], "r2": "1.3"}
        b = dict(a, c1=a["c2"], r1=a["r2"], c2=a["c1"], r2=a["r1"])
        rc, out, err = self.run_spec({"cases": [a, b]})
        self.assertEqual(rc, 0, err)
        for f, g in (("left_x", "right_x"), ("left_y", "right_y")):
            self.assertEqual(ref_of(out, 1, f), ref_of(out, 2, g))


class BulgeTests(OracleBase):
    def test_bulge_direction_center_and_mid(self) -> None:
        cases = [{"op": "bulge_arc", "p1": [0, 0], "p2": [2, 0], "bulge": 1},
                 {"op": "bulge_arc", "p1": [0, 0], "p2": [2, 0], "bulge": -1},
                 {"op": "bulge_arc", "p1": [0, 0], "p2": [4, 0], "bulge": 0.5},
                 {"op": "bulge_arc", "p1": [0, 0], "p2": [4, 0], "bulge": 0}]
        rc, out, err = self.run_spec({"cases": cases})
        self.assertEqual(rc, 0, err)
        want = {1: ("ccw", "1.0", "0.0", "1.0", "-1.0", "1.0"), 2: ("cw", "1.0", "0.0", "1.0", "1.0", "1.0"),
                3: ("ccw", "2.0", "1.5", "2.0", "-1.0", "2.5")}
        for k, (d, cx, cy, mx, my, r) in want.items():
            self.assertIn(f"ref {d}", line_of(out, k, "direction"))
            got = [ref_of(out, k, f) for f in ("center_x", "center_y", "arc_mid_x", "arc_mid_y", "radius")]
            self.assertEqual(got, [cx, cy, mx, my, r], k)
        self.assertIn("ref straight", line_of(out, 4, "class"))

    @unittest.skipUnless(HAS_MPMATH, "mpmath not installed")
    def test_bulge_angles_semicircle(self) -> None:
        rc, out, err = self.run_spec({"cases": [{"op": "bulge_angles", "p1": [0, 0], "p2": [2, 0], "bulge": 1}]})
        self.assertEqual(rc, 0, err)
        self.assertIn("~ 3.141592653589793238462643383279502884197e+0", line_of(out, 1, "sweep"))
        self.assertIn("~ 3.141592653589793238462643383279502884197e+0", line_of(out, 1, "start_angle"))
        self.assertIn("mpmath", out)

    @unittest.skipIf(HAS_MPMATH, "mpmath installed")
    def test_bulge_angles_without_mpmath_exit_3(self) -> None:
        rc, out, err = self.run_spec({"cases": [{"op": "bulge_angles", "p1": [0, 0], "p2": [2, 0], "bulge": 1}]})
        self.assertEqual(rc, 3)
        self.assertIn("mpmath", err)
        self.assertEqual(out, "")


class AngleAreaTests(OracleBase):
    def test_normalize_angle_true_and_double_two_pi(self) -> None:
        cases = [{"op": "normalize_angle", "x": 7}, {"op": "normalize_angle", "x": -1}]
        rc, out, err = self.run_spec({"cases": cases})
        self.assertEqual(rc, 0, err)
        self.assertIn("~ 7.168146928204135230747132334", line_of(out, 1, "mod_2pi"))
        self.assertIn("~ 7.16814692820413768004073062", line_of(out, 1, "mod_double_2pi"))
        self.assertIn("~ 5.283185307179586476925286766", line_of(out, 2, "mod_2pi"))

    def test_signed_area_and_orient2d(self) -> None:
        cases = [{"op": "signed_area", "points": [[0, 0], [4, 0], [4, 3]]},
                 {"op": "signed_area", "points": [[0, 0], [4, 3], [4, 0]]},
                 {"op": "orient2d", "a": [0, 0], "b": [1, 0], "c": [0, 1]}]
        rc, out, err = self.run_spec({"cases": cases})
        self.assertEqual(rc, 0, err)
        self.assertEqual(ref_of(out, 1, "area"), "6.0")
        self.assertEqual(ref_of(out, 2, "area"), "-6.0")
        self.assertIn("ref 1", line_of(out, 3, "sign"))

    def test_offset_square_both_windings(self) -> None:
        ccw = [[0, 0], [4, 0], [4, 4], [0, 4]]
        cw = [[0, 0], [0, 4], [4, 4], [4, 0]]
        rc, out, err = self.run_spec({"cases": [{"op": "offset_edges_miter", "points": ccw, "distances": [1] * 4},
                                                {"op": "offset_edges_miter", "points": cw, "distances": [1] * 4}]})
        self.assertEqual(rc, 0, err)
        want = {1: ["1.0", "1.0", "3.0", "1.0", "3.0", "3.0", "1.0", "3.0"],
                2: ["1.0", "1.0", "1.0", "3.0", "3.0", "3.0", "3.0", "1.0"]}
        for k, w in want.items():
            got = [ref_of(out, k, f"v{i}_{a}") for i in range(4) for a in ("x", "y")]
            self.assertEqual(got, w, k)


class EvidenceTests(OracleBase):
    def test_measured_from_found_and_missing(self) -> None:
        probe = self.ev / "probe-O0.txt"
        probe.parent.mkdir(parents=True)
        probe.write_text("x=0.75 y=0.25\n", encoding="ascii")
        case = {"op": "segment_intersection", "p1": [0, 0], "p2": [3, 1], "p3": [0, 1], "p4": [1, 0],
                "measured": {"x": "0.75"}, "measured_from": "evidence/probe-O0.txt:1"}
        rc, out, err = self.run_spec({"cases": [case]})
        self.assertEqual(rc, 0, err)
        self.assertIn("measured_from: evidence/probe-O0.txt:1", out)
        case["measured"] = {"x": "0.7"}
        rc, out, err = self.run_spec({"cases": [case]}, name="m")
        self.assertEqual(rc, 2)
        self.assertIn("does not appear", err)
        self.assertEqual(out, "")

    def test_deterministic_and_new_name(self) -> None:
        spec = {"cases": [{"op": "circle_circle", "c1": [0, 0], "r1": "1.5", "c2": [2, 0], "r2": "1.5"},
                          {"op": "normalize_angle", "x": "1e6"}]}
        rc1, out1, _ = self.run_spec(spec, ev=self.tmp / "e1")
        rc2, out2, _ = self.run_spec(spec, ev=self.tmp / "e2")
        self.assertEqual((rc1, rc2), (0, 0))
        self.assertEqual(out1, out2)
        rc3, _, _ = self.run_spec(spec, ev=self.tmp / "e1")
        self.assertEqual(rc3, 0)
        self.assertTrue((self.tmp / "e1" / "t-2.ref.txt").is_file())
        self.assertTrue((self.tmp / "e1" / "src" / "t-2.ref.json").is_file())
        self.assertTrue(out1.isascii())

    def test_evidence_check_accepts_reference_tag(self) -> None:
        rc, out, err = self.run_spec({"cases": [{"op": "distance", "a": [0, 0], "b": [3, 4]}]})
        self.assertEqual(rc, 0, err)
        n = len(out.splitlines())
        ctx = evc.Ctx(root=self.tmp, report_dir=self.tmp / "rep")
        tags, probs = evc.parse_tags(f"Distance is 5. EV:REFERENCE evidence/t.ref.txt:7-{n}", 1)
        self.assertEqual(probs, [])
        self.assertEqual(evc.check_tag(ctx, tags[0], "report.md"), [])
        tags, _ = evc.parse_tags(f"EV:REFERENCE evidence/t.ref.txt:{n + 1}", 2)
        self.assertNotEqual(evc.check_tag(ctx, tags[0], "report.md"), [])
        sets, probs = evc.evidence_sets(ctx)
        self.assertEqual((sets, probs), ([], []))
        self.assertEqual(ref_of(out, 1, "d"), "5.0")


class OracleEvidenceCase(OracleBase):
    def oracle_ctx(self):
        return evc.Ctx(root=self.tmp, report_dir=self.tmp / "rep")

    def test_tampered_ref_output_rejected_by_rerun(self) -> None:
        rc, out, err = self.run_spec({"cases": [{"op": "distance", "a": [0, 0], "b": [3, 4]}]})
        self.assertEqual(rc, 0, err)
        ctx = self.oracle_ctx()
        self.assertEqual(evc.rerun_oracle_problems(ctx), [])
        ref = self.ev / "t.ref.txt"
        ref.write_text(ref.read_text(encoding="utf-8").replace("ref 5.0 ", "ref 5.5 "), encoding="utf-8")
        probs = evc.rerun_oracle_problems(ctx)
        self.assertTrue(any("differs" in p for p in probs), probs)

    def test_reference_tag_must_cite_ref_oracle_output(self) -> None:
        rc, out, err = self.run_spec({"cases": [{"op": "distance", "a": [0, 0], "b": [3, 4]}]})
        self.assertEqual(rc, 0, err)
        (self.ev / "hand.notes.txt").write_text("tool: hand written\nvalue 5\n", encoding="utf-8")
        ctx = self.oracle_ctx()
        tags, probs = evc.parse_tags("EV:REFERENCE evidence/hand.notes.txt:2", 1)
        self.assertEqual(probs, [])
        self.assertNotEqual(evc.check_tag(ctx, tags[0], "report.md"), [])
        tags, _ = evc.parse_tags("EV:REFERENCE evidence/t.ref.txt:8", 2)
        self.assertEqual(evc.check_tag(ctx, tags[0], "report.md"), [])


if __name__ == "__main__":
    unittest.main()
