"""
Tests for scripts/plan_batches.py (stdlib unittest, no network, no git, no compiler).

The script under test is taken from NSCAD_SCRIPTS_DIR (default: the parent of this
folder):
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
SCRIPT = SCRIPTS / "plan_batches.py"
LIB = SCRIPTS / "nscad_wiki_lib.py"

BT = chr(96)


def bt(text: str) -> str:
    return text.replace("~B~", BT)


def write(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


def fn(name: str, file: str, line: int, layer: str = "src", callees: list[str] | None = None,
       callers: list[str] | None = None, qn: str | None = None, key: str | None = None) -> dict:
    return {"key": key or ("k_" + name), "qualified_name": qn or ("nscad::kernel::" + name),
            "name": name, "file": file, "line": line, "layer": layer, "is_definition": layer == "src",
            "callees": callees or [], "callers": callers or []}


def row(act: str, kind: str, target: str, folder: str, items: str, status: str, sha: str = "abc1234") -> str:
    src = f"[verdict.md](../audits/{folder}/{sha}/verdict.md#L10)"
    if items:
        src += f" ({items})"
    return bt(f"| ~B~{act}~B~ | ~B~{kind}~B~ | ~B~{target}~B~ | Summary. | {src} | ~B~{status}~B~ |")


def verdict(entries: list[tuple[str, str, str]]) -> str:
    v = ["## Action Items", "", "| ID | Kind | Target | Summary | Source |", "|---|---|---|---|---|"]
    for act, kind, item in entries:
        v.append(f"| {act} | {kind} | t | s | {item}, verify.md:1 |")
    return "\n".join(v) + "\n"


def backlog(rows: list[str]) -> str:
    return bt("\n".join(["# Backlog", "", "## Items", "", "### ~B~mod-demo~B~ (~B~abc1234~B~)", "",
                         "| ID | Kind | Target | Summary | Source | Status |",
                         "|---|---|---|---|---|---|"] + rows + [""]))


class PlanBatchesTest(unittest.TestCase):
    """Fixture unit 'demo' (file nscad/src/demo.cpp).

    Functions in demo.cpp: f1@10 (called by f2@20), f2@20, f3@30 ... f10@100, f11@110.
    Item links (verdict abc1234): 001 item 1; 002 item 2; 003 item 3; 004 item 2;
    005 item 4; 006 item 5; 007 item 6; 008 item 7; 009 item 1 (TEST_GAP).
    Symbols: 001 f1; 002 f2; 003 f3; 004 f4; 005 f5; 006 f6; 007 f7; 008 f8; 009 none.
    Carried-over row ACT-OTHER-050: Source of audits/other, Target demo.cpp:91 (f9),
    not in the demo verdict, so no Item link.
    Groups by hand:
      {001, 009}: 009 is TEST_GAP linked to Item 1 with 001.
      {002, 004}: same Item 2 (f2 also calls f1, which joins nothing new).
      {003}, {005}, {006}, {007}, {008}, {OTHER-050}: single rows, no shared Item,
      no shared symbol, no caller/callee edge.
      Order by smallest ACT: {001,009} {002,004} {003} {005} {006} {007} {008} {050}.
    """

    def setUp(self) -> None:
        self.root = Path(tempfile.mkdtemp(prefix="plan-batches-"))
        write(self.root / "audits" / "units.json", json.dumps({
            "source_commit": "abc1234",
            "vertical_units": [
                {"id": "demo", "archive_dir": "audits/demo", "card": "wiki/sources/mod-demo.md",
                 "files": ["nscad/src/demo.cpp"], "status": "PENDING"},
                {"id": "other", "archive_dir": "audits/other", "card": "wiki/sources/mod-other.md",
                 "files": ["nscad/src/other.cpp"], "status": "AUDITED (abc1234)"}],
            "horizontal_units": []}, indent=2) + "\n")
        funcs = [
            fn("f1", "src/demo.cpp", 10),
            fn("f2", "src/demo.cpp", 20, callees=["k_f1"]),
            fn("f3", "src/demo.cpp", 30),
            fn("f4", "src/demo.cpp", 40),
            fn("f5", "src/demo.cpp", 50),
            fn("f6", "src/demo.cpp", 60),
            fn("f7", "src/demo.cpp", 70),
            fn("f8", "src/demo.cpp", 80),
            fn("f9", "src/demo.cpp", 90),
            fn("f10", "src/demo.cpp", 100),
            fn("f11", "src/demo.cpp", 110),
        ]
        funcs[0]["callers"] = ["k_f2"]
        write(self.root / "wiki" / "_generated" / "codebase_index.json",
              json.dumps({"source_commit": "abc1234", "functions": funcs}))
        write(self.root / "audits" / "demo" / "abc1234" / "verdict.md", verdict(
            [("ACT-DEMO-001", "DEFECT", "Item 1"), ("ACT-DEMO-002", "DEFECT", "Item 2"),
             ("ACT-DEMO-003", "DEFECT", "Item 3"), ("ACT-DEMO-004", "DEFECT", "Item 2"),
             ("ACT-DEMO-005", "DEFECT", "Item 4"), ("ACT-DEMO-006", "DEFECT", "Item 5"),
             ("ACT-DEMO-007", "DEFECT", "Item 6"), ("ACT-DEMO-008", "DEFECT", "Item 7"),
             ("ACT-DEMO-009", "TEST_GAP", "Item 1")]))
        self.write_backlog({})

    def tearDown(self) -> None:
        shutil.rmtree(self.root, ignore_errors=True)

    def write_backlog(self, status: dict[str, str], extra: list[str] | None = None) -> None:
        def st(a: str) -> str:
            return status.get(a, "APPROVED")
        rows = [
            row("ACT-DEMO-001", "DEFECT", "nscad/src/demo.cpp:12", "demo", "item 1", st("ACT-DEMO-001")),
            row("ACT-DEMO-002", "DEFECT", "nscad/src/demo.cpp:21", "demo", "item 2", st("ACT-DEMO-002")),
            row("ACT-DEMO-003", "DEFECT", "nscad/src/demo.cpp:31", "demo", "item 3", st("ACT-DEMO-003")),
            row("ACT-DEMO-004", "DEFECT", "nscad/src/demo.cpp:41", "demo", "item 2", st("ACT-DEMO-004")),
            row("ACT-DEMO-005", "DEFECT", "nscad/src/demo.cpp:51", "demo", "item 4", st("ACT-DEMO-005")),
            row("ACT-DEMO-006", "DEFECT", "nscad/src/demo.cpp:61", "demo", "item 5", st("ACT-DEMO-006")),
            row("ACT-DEMO-007", "DEFECT", "nscad/src/demo.cpp:71", "demo", "item 6", st("ACT-DEMO-007")),
            row("ACT-DEMO-008", "DEFECT", "nscad/src/demo.cpp:81", "demo", "item 7", st("ACT-DEMO-008")),
            row("ACT-DEMO-009", "TEST_GAP", "nscad/tests/demo_test.cpp:5-9", "demo", "item 1", st("ACT-DEMO-009")),
            row("ACT-OTHER-050", "DEFECT", "nscad/src/demo.cpp:91", "other", "item 3", st("ACT-OTHER-050")),
            row("ACT-OTHER-051", "DEFECT", "nscad/src/other.cpp:3", "other", "item 4", "OPEN"),
        ]
        write(self.root / "actions" / "backlog.md", backlog(rows + (extra or [])))

    def run_script(self, *args: str) -> subprocess.CompletedProcess:
        return subprocess.run([sys.executable, str(SCRIPT), "--root", str(self.root), "--unit", "demo", *args],
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)

    def snapshot(self) -> dict[str, bytes]:
        return {p.relative_to(self.root).as_posix(): p.read_bytes()
                for p in sorted(self.root.rglob("*")) if p.is_file()}

    def batches(self, out: str) -> list[str]:
        return [ln for ln in out.splitlines() if ln.startswith("Batch ")]

    def test_listing_groups_and_packing(self) -> None:
        before = self.snapshot()
        p = self.run_script("--start", "1")
        self.assertEqual(p.returncode, 0, p.stdout)
        # Hand derivation (groups see class docstring):
        # Batch 1 starts with {001,009} (2). {002,004} -> 4. {003} -> 5. {005} -> 6.
        #   {006} -> 7. {007} -> 8. {008} would make 9 > 8, skip. {050} would make 9, skip.
        # Batch 2 starts with {008} (1). {050} -> 2. No more groups.
        # 10 APPROVED rows: 001..009 and OTHER-050.
        self.assertEqual(self.batches(p.stdout), [
            "Batch 1: ACT-DEMO-001, ACT-DEMO-002, ACT-DEMO-003, ACT-DEMO-004, ACT-DEMO-005, ACT-DEMO-006, ACT-DEMO-007, ACT-DEMO-009",
            "Batch 2: ACT-DEMO-008, ACT-OTHER-050",
        ])
        self.assertIn("Remaining APPROVED: 10", p.stdout)
        self.assertEqual(self.snapshot(), before, "plan_batches.py must not write files")

    def test_next(self) -> None:
        p = self.run_script("--next")
        self.assertEqual(p.returncode, 0, p.stdout)
        # Hand derivation: --next prints batch 1 of the listing above.
        self.assertEqual(p.stdout.splitlines()[0],
                         "Next batch: ACT-DEMO-001, ACT-DEMO-002, ACT-DEMO-003, ACT-DEMO-004, "
                         "ACT-DEMO-005, ACT-DEMO-006, ACT-DEMO-007, ACT-DEMO-009")
        self.assertIn("Remaining APPROVED: 10", p.stdout)

    def test_deterministic(self) -> None:
        a = self.run_script("--start", "1")
        b = self.run_script("--start", "1")
        self.assertEqual(a.returncode, 0, a.stdout)
        self.assertEqual((a.returncode, a.stdout), (b.returncode, b.stdout))
        # Hand derivation: same output as test_listing_groups_and_packing.
        self.assertEqual(self.batches(a.stdout), [
            "Batch 1: ACT-DEMO-001, ACT-DEMO-002, ACT-DEMO-003, ACT-DEMO-004, ACT-DEMO-005, ACT-DEMO-006, ACT-DEMO-007, ACT-DEMO-009",
            "Batch 2: ACT-DEMO-008, ACT-OTHER-050",
        ])

    def test_carried_over_row_is_grouped(self) -> None:
        p = self.run_script("--start", "1")
        self.assertEqual(p.returncode, 0, p.stdout)
        # Hand derivation: OTHER-050 is APPROVED and targets demo.cpp, so it is a unit
        # row and forms its own group {050}, packed into batch 2 (see listing).
        # OTHER-051 is OPEN and targets other.cpp, so it is not a unit row.
        self.assertEqual(self.batches(p.stdout)[1], "Batch 2: ACT-DEMO-008, ACT-OTHER-050")
        self.assertNotIn("ACT-OTHER-051", p.stdout)

    def eight_cap_rows(self) -> list[str]:
        # Seven extra single rows 010..016 on f10 (line 111), no Item link in the verdict.
        return [row(f"ACT-DEMO-{n:03d}", "DEFECT", "nscad/src/demo.cpp:111", "demo", "", "APPROVED")
                for n in range(10, 17)]

    def test_eight_cap(self) -> None:
        self.write_backlog({}, self.eight_cap_rows())
        p = self.run_script("--start", "1")
        self.assertEqual(p.returncode, 0, p.stdout)
        # Hand derivation: 010..016 all target f10, so they form one group
        # {010..016} of 7. Groups: {001,009}2 {002,004}2 {003}1 {005}1 {006}1 {007}1
        #   {008}1 {010..016}7 {050}1.
        # Batch 1: {001,009} 2 + {002,004} 4 + {003} 5 + {005} 6 + {006} 7 + {007} 8.
        #   {008} -> 9 > 8 skip; {010..016} -> 15 skip; {050} -> 9 skip. Exactly 8.
        # Batch 2: {008} 1 + {010..016} 8. {050} -> 9 skip.
        # Batch 3: {050}.
        got = self.batches(p.stdout)
        self.assertEqual(got, [
            "Batch 1: ACT-DEMO-001, ACT-DEMO-002, ACT-DEMO-003, ACT-DEMO-004, ACT-DEMO-005, ACT-DEMO-006, ACT-DEMO-007, ACT-DEMO-009",
            "Batch 2: ACT-DEMO-008, ACT-DEMO-010, ACT-DEMO-011, ACT-DEMO-012, ACT-DEMO-013, ACT-DEMO-014, ACT-DEMO-015, ACT-DEMO-016",
            "Batch 3: ACT-OTHER-050",
        ])
        self.assertEqual(len(got[0].split(": ", 1)[1].split(", ")), 8)
        self.assertIn("ACT-DEMO-008", got[1])

    def test_after_batch_one_fixed(self) -> None:
        self.write_backlog({}, self.eight_cap_rows())
        first = self.run_script("--start", "1")
        self.assertEqual(first.returncode, 0, first.stdout)
        # Hand derivation before FIXED (same as test_eight_cap), three batches:
        old = [
            "Batch 1: ACT-DEMO-001, ACT-DEMO-002, ACT-DEMO-003, ACT-DEMO-004, ACT-DEMO-005, ACT-DEMO-006, ACT-DEMO-007, ACT-DEMO-009",
            "Batch 2: ACT-DEMO-008, ACT-DEMO-010, ACT-DEMO-011, ACT-DEMO-012, ACT-DEMO-013, ACT-DEMO-014, ACT-DEMO-015, ACT-DEMO-016",
            "Batch 3: ACT-OTHER-050",
        ]
        self.assertEqual(self.batches(first.stdout), old)
        self.write_backlog({a: "FIXED (def5678)" for a in
                            ["ACT-DEMO-001", "ACT-DEMO-002", "ACT-DEMO-003", "ACT-DEMO-004",
                             "ACT-DEMO-005", "ACT-DEMO-006", "ACT-DEMO-007", "ACT-DEMO-009"]},
                           self.eight_cap_rows())
        # Hand derivation after batch 1 is FIXED: remaining groups {008}1 {010..016}7 {050}1.
        # First remaining batch: {008} + {010..016} = 8 = old batch 2. Then {050} = old batch 3.
        n = self.run_script("--next")
        self.assertEqual(n.returncode, 0, n.stdout)
        self.assertEqual(n.stdout.splitlines()[0], "Next batch: " + old[1].split(": ", 1)[1])
        self.assertIn("Remaining APPROVED: 9", n.stdout)
        s = self.run_script("--start", "2")
        self.assertEqual(s.returncode, 0, s.stdout)
        self.assertEqual(self.batches(s.stdout), [
            "Batch 2: " + old[1].split(": ", 1)[1],
            "Batch 3: " + old[2].split(": ", 1)[1],
        ])

    def test_oversize_group_is_its_own_batch(self) -> None:
        rows = [row(f"ACT-DEMO-{100 + i:03d}", "DEFECT", "nscad/src/demo.cpp:101", "demo", "item 9", "APPROVED")
                for i in range(9)]
        text = (self.root / "actions" / "backlog.md").read_text()
        write(self.root / "actions" / "backlog.md", text + "\n".join(rows) + "\n")
        p = self.run_script("--start", "1")
        self.assertEqual(p.returncode, 0, p.stdout)
        # Hand derivation: 100..108 all target f10 (line 101), one group of 9 > 8.
        # Batch 1 and batch 2 as in the base listing. Batch 3: the group of 9 alone.
        big = ", ".join(f"ACT-DEMO-{100 + i:03d}" for i in range(9))
        self.assertEqual(self.batches(p.stdout), [
            "Batch 1: ACT-DEMO-001, ACT-DEMO-002, ACT-DEMO-003, ACT-DEMO-004, ACT-DEMO-005, ACT-DEMO-006, ACT-DEMO-007, ACT-DEMO-009",
            "Batch 2: ACT-DEMO-008, ACT-OTHER-050",
            "Batch 3: " + big,
        ])

    def test_requires_exactly_one_mode(self) -> None:
        # A missing script exits 2 with "can't open file", so also require the
        # argparse usage line and the mode option names in the message.
        for args in [(), ("--next", "--start", "1")]:
            p = self.run_script(*args)
            self.assertEqual(p.returncode, 2, p.stdout)
            self.assertIn("usage: plan_batches.py", p.stdout)
            self.assertIn("--next", p.stdout)
            self.assertIn("--start", p.stdout)
            self.assertNotIn("can't open file", p.stdout)
        p = self.run_script()
        self.assertIn("one of the arguments --next --start is required", p.stdout)
        p = self.run_script("--next", "--start", "1")
        self.assertIn("not allowed with argument", p.stdout)

    def test_two_verdict_folders(self) -> None:
        # Case A: folder old0000 is referenced only by a FIXED row; APPROVED rows link abc1234.
        write(self.root / "audits" / "demo" / "old0000" / "verdict.md", verdict(
            [("ACT-DEMO-008", "DEFECT", "Item 1")]))
        fixed = row("ACT-DEMO-000", "DEFECT", "nscad/src/demo.cpp:5", "demo", "item 1",
                    "FIXED (aaa0000)", sha="old0000")
        text = (self.root / "actions" / "backlog.md").read_text()
        write(self.root / "actions" / "backlog.md", text + fixed + "\n")
        p = self.run_script("--start", "1")
        self.assertEqual(p.returncode, 0, p.stdout)
        # Hand derivation: only APPROVED links count, so only abc1234 is read; the
        # FIXED row is done. Same groups and batches as the base listing.
        self.assertEqual(self.batches(p.stdout), [
            "Batch 1: ACT-DEMO-001, ACT-DEMO-002, ACT-DEMO-003, ACT-DEMO-004, ACT-DEMO-005, ACT-DEMO-006, ACT-DEMO-007, ACT-DEMO-009",
            "Batch 2: ACT-DEMO-008, ACT-OTHER-050",
        ])

        # Case B: APPROVED rows link two folders. 020 links abc1234, 021 links bbb5678.
        # Neither ACT is in the abc1234 Action Items; bbb5678 links both to Item 30.
        write(self.root / "audits" / "demo" / "bbb5678" / "verdict.md", verdict(
            [("ACT-DEMO-020", "DEFECT", "Item 30"), ("ACT-DEMO-021", "DEFECT", "Item 30")]))
        self.write_backlog({"ACT-DEMO-001": "FIXED (x)", "ACT-DEMO-002": "FIXED (x)",
                            "ACT-DEMO-003": "FIXED (x)", "ACT-DEMO-004": "FIXED (x)",
                            "ACT-DEMO-009": "FIXED (x)"},
                           [row("ACT-DEMO-020", "DEFECT", "nscad/src/demo.cpp:101", "demo", "", "APPROVED"),
                            row("ACT-DEMO-021", "DEFECT", "nscad/src/demo.cpp:111", "demo", "", "APPROVED",
                                sha="bbb5678")]
                           + [row(f"ACT-DEMO-{n:03d}", "DEFECT", "nscad/src/demo.cpp:101", "demo", "", "APPROVED")
                              for n in range(22, 28)])
        p = self.run_script("--start", "1")
        self.assertEqual(p.returncode, 0, p.stdout)
        # Hand derivation: APPROVED rows: 005 f5, 006 f6, 007 f7, 008 f8, 050 f9,
        #   020 f10, 021 f11, 022..027 f10. No caller edges between these symbols.
        # Item links: 005 Item 4, 006 Item 5, 007 Item 6, 008 Item 7 (abc1234);
        #   020 and 021 Item 30 (bbb5678). So {020, 021} (2) only through the merge.
        #   022..027 share f10 with 020 -> same group {020, 021, 022..027} (8).
        # Groups: {005}1 {006}1 {007}1 {008}1 {020,021,022..027}8 {050}1.
        # Batch 1: {005} 1 + {006} 2 + {007} 3 + {008} 4. {020..} -> 12 skip. {050} -> 5.
        # Batch 2: {020, 021, 022..027} alone (8).
        # If bbb5678 were not read, 021 would be its own group and batch 1 would be
        # 005, 006, 007, 008, 021, 050. The exact list shows the merge.
        self.assertEqual(self.batches(p.stdout), [
            "Batch 1: ACT-DEMO-005, ACT-DEMO-006, ACT-DEMO-007, ACT-DEMO-008, ACT-OTHER-050",
            "Batch 2: ACT-DEMO-020, ACT-DEMO-021, ACT-DEMO-022, ACT-DEMO-023, ACT-DEMO-024, ACT-DEMO-025, ACT-DEMO-026, ACT-DEMO-027",
        ])

    def test_range_covers_second_function(self) -> None:
        # ACT ids 101..109 are not in the verdict, so there are no Item links.
        rows = [row(f"ACT-DEMO-{n:03d}", "DEFECT", "nscad/src/demo.cpp:101", "demo", "", "APPROVED")
                for n in range(101, 108)]
        # 108: range 75-95. Function containing 75 is f7@70; starts in (75, 95]: f8@80, f9@90.
        rows.append(row("ACT-DEMO-108", "DEFECT", "nscad/src/demo.cpp:75-95", "demo", "", "APPROVED"))
        # 109: targets f9@90 (line 92) only.
        rows.append(row("ACT-DEMO-109", "DEFECT", "nscad/src/demo.cpp:92", "demo", "", "APPROVED"))
        write(self.root / "actions" / "backlog.md", backlog(rows))
        p = self.run_script("--start", "1")
        self.assertEqual(p.returncode, 0, p.stdout)
        # Hand derivation: 101..107 share f10 -> group of 7. 108 symbols f7, f8, f9;
        # 109 symbol f9 -> group {108, 109} (2).
        # Batch 1: {101..107} 7. {108,109} -> 9 > 8 skip. Batch 2: {108, 109}.
        # Without the range rule 108 would only have f7, giving single groups {108}
        # and {109}: batch 1 = 101..108 (8 ids), batch 2 = 109.
        self.assertEqual(self.batches(p.stdout), [
            "Batch 1: ACT-DEMO-101, ACT-DEMO-102, ACT-DEMO-103, ACT-DEMO-104, ACT-DEMO-105, ACT-DEMO-106, ACT-DEMO-107",
            "Batch 2: ACT-DEMO-108, ACT-DEMO-109",
        ])

    def test_same_item_number_in_two_folders_does_not_join(self) -> None:
        # ACT ids 101..109 are not in the abc1234 Action Items.
        # 108 links folder abc1234 and is listed there with Item 5.
        # 109 links folder bbb5678 and is listed there with Item 5.
        write(self.root / "audits" / "demo" / "abc1234" / "verdict.md", verdict(
            [("ACT-DEMO-108", "DEFECT", "Item 5")]))
        write(self.root / "audits" / "demo" / "bbb5678" / "verdict.md", verdict(
            [("ACT-DEMO-109", "DEFECT", "Item 5")]))
        rows = [row(f"ACT-DEMO-{n:03d}", "DEFECT", "nscad/src/demo.cpp:101", "demo", "", "APPROVED")
                for n in range(101, 108)]
        rows.append(row("ACT-DEMO-108", "DEFECT", "nscad/src/demo.cpp:81", "demo", "", "APPROVED"))
        rows.append(row("ACT-DEMO-109", "DEFECT", "nscad/src/demo.cpp:111", "demo", "", "APPROVED",
                        sha="bbb5678"))
        write(self.root / "actions" / "backlog.md", backlog(rows))
        p = self.run_script("--start", "1")
        self.assertEqual(p.returncode, 0, p.stdout)
        # Hand derivation: 101..107 share f10 -> group of 7.
        # 108 targets f8, 109 targets f11. The index has only the f2 -> f1 edge,
        # so there is no caller/callee edge between f8 and f11.
        # 108 is linked to (abc1234, Item 5), 109 to (bbb5678, Item 5): different keys,
        # so {108} and {109} are separate groups.
        # Groups: {101..107}7 {108}1 {109}1.
        # Batch 1: {101..107} 7 + {108} 8. {109} -> 9 skip. Batch 2: {109}.
        # If Item numbers were merged across folders, {108, 109} would be one group of 2,
        # giving batch 1 = 101..107 and batch 2 = 108, 109.
        self.assertEqual(self.batches(p.stdout), [
            "Batch 1: ACT-DEMO-101, ACT-DEMO-102, ACT-DEMO-103, ACT-DEMO-104, ACT-DEMO-105, ACT-DEMO-106, ACT-DEMO-107, ACT-DEMO-108",
            "Batch 2: ACT-DEMO-109",
        ])


if __name__ == "__main__":
    unittest.main()
