"""
Tests for EV:CELL tags, the CONTRACT= cell-row rule and the ref_oracle rerun in
scripts/evidence_check.py (stdlib unittest, no network, no git, no compiler).

  NSCAD_SCRIPTS_DIR=/path/to/scripts python3 -m unittest discover -s scripts/tests -v
"""

from __future__ import annotations

import os
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPTS = Path(os.environ.get("NSCAD_SCRIPTS_DIR", str(Path(__file__).resolve().parent.parent))).resolve()
sys.path.insert(0, str(SCRIPTS))

import evidence_check as evc  # noqa: E402

COMMIT = "0730f1edb77cc13ee421e13155bc304918eae9c5"


def probe_file(level: str, body: list[str], commit: str = COMMIT) -> str:
    head = ["# NSCAD evidence (AGENTS.md Section 9)", "tool: scripts/run_probe.py", f"commit: {commit}",
            f"opt_level: {level}", "run: probe", "status: exit 0", "--- stdout ---"]
    return "\n".join(head + body + ["--- end ---"]) + "\n"


class CellTagCase(unittest.TestCase):
    def setUp(self) -> None:
        self.tmp = Path(tempfile.mkdtemp(prefix="evcell-"))
        self.ev = self.tmp / "evidence"
        self.ev.mkdir()

    def tearDown(self) -> None:
        import shutil
        shutil.rmtree(self.tmp, ignore_errors=True)

    def put(self, o0: list[str] | None, o2: list[str] | None, c0: str = COMMIT, c2: str = COMMIT) -> None:
        if o0 is not None:
            (self.ev / "p-O0.txt").write_text(probe_file("-O0", o0, c0), encoding="utf-8")
        if o2 is not None:
            (self.ev / "p-O2.txt").write_text(probe_file("-O2", o2, c2), encoding="utf-8")

    def check(self, line: str) -> list[str]:
        ctx = evc.Ctx(root=self.tmp, report_dir=self.tmp, base_commit="0730f1e")
        tags, probs = evc.parse_tags(line, 1)
        for t in tags:
            probs += evc.check_tag(ctx, t, "cells.md")
        return probs

    def test_single_cell_ok(self) -> None:
        self.put(["CELL F01.a.C1 value=1"], ["CELL F01.a.C1 value=1"])
        self.assertEqual(self.check("row EV:CELL F01.a.C1 evidence/p"), [])

    def test_missing_cell_id(self) -> None:
        self.put(["CELL F01.a.C2 value=1"], ["CELL F01.a.C2 value=1"])
        probs = self.check("row EV:CELL F01.a.C1 evidence/p")
        self.assertTrue(any("not found" in p for p in probs), probs)

    def test_duplicate_cell_id(self) -> None:
        self.put(["CELL F01.a.C1 value=1", "CELL F01.a.C1 value=2"],
                 ["CELL F01.a.C1 value=1", "CELL F01.a.C1 value=2"])
        probs = self.check("row EV:CELL F01.a.C1 evidence/p")
        self.assertTrue(any("more than once" in p for p in probs), probs)

    def test_missing_level(self) -> None:
        self.put(["CELL F01.a.C1 value=1"], None)
        probs = self.check("row EV:CELL F01.a.C1 evidence/p")
        self.assertTrue(any("O2" in p for p in probs), probs)

    def test_levels_differ_need_both_values(self) -> None:
        self.put(["CELL F01.a.C1 value=1"], ["CELL F01.a.C1 value=2"])
        probs = self.check("row EV:CELL F01.a.C1 evidence/p value=1")
        self.assertTrue(any("differ" in p for p in probs), probs)
        self.assertEqual(self.check("row EV:CELL F01.a.C1 evidence/p O0 value=1 O2 value=2"), [])

    def test_wrong_commit_header(self) -> None:
        self.put(["CELL F01.a.C1 value=1"], ["CELL F01.a.C1 value=1"], c0="1234567", c2="1234567")
        probs = self.check("row EV:CELL F01.a.C1 evidence/p")
        self.assertTrue(any("commit" in p for p in probs), probs)

    def test_prefix_is_not_a_match(self) -> None:
        # F01.a.C1 must not match a line for F01.a.C10
        self.put(["CELL F01.a.C10 value=1"], ["CELL F01.a.C10 value=1"])
        self.assertNotEqual(self.check("row EV:CELL F01.a.C1 evidence/p"), [])


class ContractCase(unittest.TestCase):
    def probs(self, line: str) -> list[str]:
        return evc.contract_row_problems(line, "cells.md", 1)

    def test_valid_values(self) -> None:
        for v in ("OK", "REJECT", "CLAMP"):
            self.assertEqual(self.probs(f"| F01.a.C1 | ACTIVE | CONTRACT={v} |"), [], v)

    def test_silent_drop_and_wrong_need_finding(self) -> None:
        for v in ("SILENT_DROP", "WRONG"):
            self.assertNotEqual(self.probs(f"| F01.C11 | ACTIVE | CONTRACT={v} |"), [], v)
            self.assertEqual(self.probs(f"| F01.C11 | ACTIVE | CONTRACT={v} | FINDING F-3 |"), [], v)

    def test_na_only_on_na_cells(self) -> None:
        self.assertEqual(self.probs("| F01.a.C6 | NA_SCRIPT | CONTRACT=NA |"), [])
        self.assertEqual(self.probs("| F01.a.C6 | NA_JUSTIFIED (guard) | CONTRACT=NA |"), [])
        self.assertNotEqual(self.probs("| F01.a.C6 | ACTIVE | CONTRACT=NA |"), [])

    def test_invalid_or_missing(self) -> None:
        self.assertNotEqual(self.probs("| F01.a.C1 | ACTIVE | CONTRACT=MAYBE |"), [])
        self.assertNotEqual(self.probs("| F01.a.C1 | ACTIVE |"), [])


if __name__ == "__main__":
    unittest.main()
