"""
Tests for the pre-unit-6 script fixes (stdlib unittest, no network, no git, no compiler).

The scripts under test are imported from NSCAD_SCRIPTS_DIR (default: the parent of this
folder), so the same tests can be run against an original and a fixed copy:
  NSCAD_SCRIPTS_DIR=/path/to/scripts python3 -m unittest discover -s scripts/tests -v
"""

from __future__ import annotations

import contextlib
import hashlib
import io
import json
import os
import subprocess
import sys
import tempfile
import types
import unittest
from pathlib import Path

SCRIPTS = Path(os.environ.get("NSCAD_SCRIPTS_DIR", str(Path(__file__).resolve().parent.parent))).resolve()
sys.path.insert(0, str(SCRIPTS))

import evidence_check as evc  # noqa: E402
import gate_phase  # noqa: E402
import run_red_test as rrt  # noqa: E402

BT = chr(96)


def write(path: Path, text: str) -> Path:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")
    return path


def bt(text: str) -> str:
    """Backticks are written as ~B~ in this file's table fixtures."""
    return text.replace("~B~", BT)


def result_text(rows: list[tuple[str, str, str]], verdict: str = "ALL RED ON BASE", exit_code: int = 0,
                dest: str = "nscad/tests/t.cpp") -> str:
    """A run_red_test.py result file; the first table row is line 9."""
    lines = ["# NSCAD red-test result (AGENTS.md Section 9)", "tool: scripts/run_red_test.py",
             "base_commit: abc1234", "compiler: fake", f"overlay: {dest}", "",
             "| Test | base -O0 | base -O2 |", "|---|---|---|"]
    lines += [f"| {n} | {a} | {b} |" for n, a, b in rows]
    lines += ["", f"verdict: {verdict}", f"exit: {exit_code}"]
    return "\n".join(lines) + "\n"


def plan_text(cited: str) -> str:
    """Q4 names the new test (in its fenced code) and cites one red-run row."""
    return ("# Plan\n\n### Q4. Tests\n\nNew test T1. EV:MEASURED " + cited + "\n\n"
            + BT * 3 + "cpp\nTEST_CASE(T1) { CHECK(1 == 2); }\n" + BT * 3 + "\n")


class Fix1CrashCountsAsRed(unittest.TestCase):
    """Fix 1: a test that crashes on the base commit shows the defect (red), not an error."""

    def test_classify_not_reached_is_not_crash(self) -> None:
        out = rrt.classify(["A", "B"], -11, False, "[ RUN      ] A\n")
        self.assertEqual(out, {"A": "CRASH", "B": "NOT_REACHED"})

    def run_main(self, states: dict[str, dict[str, str]], fixed: bool = False) -> tuple[int, str]:
        tmp = Path(tempfile.mkdtemp(prefix="scriptfix-rrt-"))
        src = write(tmp / "t.cpp", "TEST_CASE(A) { CHECK(1); }\nTEST_CASE(B) { CHECK(1); }\n")
        ev = tmp / "ev"
        ev.mkdir()
        saved = {k: getattr(rrt, k) for k in ("build_kernel", "kernel_commands", "make_tree", "run_level",
                                               "resolve_commit")}
        rrt.resolve_commit = lambda root, arg: arg or "aaaaaaa"
        rrt.build_kernel = lambda root, commit, level, log: types.SimpleNamespace(
            src_dir=tmp, compiler="fake-cxx", level=level, commit=commit)
        rrt.kernel_commands = lambda kernel: ["# fake kernel", "# fake build"]
        rrt.make_tree = lambda commit, base, overlays: tmp
        rrt.run_level = lambda tag, kernel, tree, overlays, names, stem, timeout, commands: (
            dict(states[f"{tag} {kernel.level}"]), f"fake {tag} {kernel.level}\n")
        argv = ["run_red_test.py", "--overlay", f"nscad/tests/t.cpp={src}", "--evidence-dir", str(ev),
                "--root", str(tmp), "--commit", "aaaaaaa"]
        if fixed:
            argv += ["--fixed", "bbbbbbb"]
        old_argv = sys.argv
        out, err = io.StringIO(), io.StringIO()
        try:
            sys.argv = argv
            with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
                code = rrt.main()
        finally:
            sys.argv = old_argv
            for k, v in saved.items():
                setattr(rrt, k, v)
        return code, out.getvalue()

    def test_crash_on_base_is_red(self) -> None:
        both = {"A": "RED", "B": "CRASH"}
        code, out = self.run_main({"base -O0": both, "base -O2": both})
        self.assertEqual(code, 0, out)
        self.assertIn("verdict: ALL RED ON BASE", out)

    def test_red_and_crash_levels_agree_on_base(self) -> None:
        code, out = self.run_main({"base -O0": {"A": "RED", "B": "RED"}, "base -O2": {"A": "CRASH", "B": "RED"}})
        self.assertEqual(code, 0, out)

    def test_crash_on_fixed_still_fails(self) -> None:
        red = {"A": "RED", "B": "RED"}
        bad = {"A": "GREEN", "B": "CRASH"}
        code, out = self.run_main({"base -O0": red, "base -O2": red, "fixed -O0": bad, "fixed -O2": bad},
                                  fixed=True)
        self.assertEqual(code, 5, out)

    def test_check_plan_accepts_crash_row(self) -> None:
        tmp = Path(tempfile.mkdtemp(prefix="scriptfix-cp-"))
        rep = tmp / "report"
        write(rep / "evidence" / "t.result.txt", result_text([("T1", "CRASH", "CRASH")]))
        write(rep / "evidence" / "src" / "t" / "nscad" / "tests" / "t.cpp", "TEST_CASE(T1) { CHECK(1 == 2); }\n")
        ctx = evc.Ctx(root=tmp, report_dir=rep)
        _, probs, _ = evc.check_plan(ctx, plan_text("evidence/t.result.txt:9"), "plan.md")
        self.assertEqual([p for p in probs if "new test" in p], [])


class Fix2GateRerunsRedSets(unittest.TestCase):
    """Fix 2: the gate re-runs every red-test set instead of trusting the recorded result."""

    def setUp(self) -> None:
        self.tmp = Path(tempfile.mkdtemp(prefix="scriptfix-rerun-"))
        self.rep = self.tmp / "report"
        write(self.rep / "evidence" / "t.result.txt", result_text([("T1", "RED", "RED")]))
        write(self.rep / "evidence" / "src" / "t" / "nscad" / "tests" / "t.cpp", "TEST_CASE(T1) { CHECK(1 == 2); }\n")
        self.args_file = self.tmp / "args.json"
        self.canned = self.tmp / "canned.result.txt"
        self.script = write(self.tmp / "fake_run_red_test.py", "\n".join([
            "import json, os, shutil, sys",
            "args = sys.argv[1:]",
            "json.dump(args, open(os.environ['SCRIPTFIX_ARGS'], 'w'))",
            "ev = args[args.index('--evidence-dir') + 1]",
            "name = args[args.index('--name') + 1]",
            "shutil.copyfile(os.environ['SCRIPTFIX_CANNED'], os.path.join(ev, name + '.result.txt'))",
            ""]))
        os.environ["SCRIPTFIX_ARGS"] = str(self.args_file)
        os.environ["SCRIPTFIX_CANNED"] = str(self.canned)

    def problems(self) -> list[str]:
        ctx = evc.Ctx(root=self.tmp, report_dir=self.rep)
        return evc.rerun_red_problems(ctx, [evc.EvSet("t", "red", "abc1234")], timeout=60, script=self.script)

    def test_identical_rerun_passes_and_uses_recorded_inputs(self) -> None:
        write(self.canned, result_text([("T1", "RED", "RED")]))
        self.assertEqual(self.problems(), [])
        args = json.loads(self.args_file.read_text())
        overlay = args[args.index("--overlay") + 1]
        self.assertEqual(overlay, "nscad/tests/t.cpp=" + str(self.rep / "evidence" / "src" / "t" / "nscad/tests/t.cpp"))
        self.assertEqual(args[args.index("--commit") + 1], "abc1234")
        self.assertEqual(args[args.index("--test") + 1], "T1")

    def test_different_rerun_is_a_problem(self) -> None:
        write(self.canned, result_text([("T1", "GREEN", "GREEN")], verdict="GREEN ON BASE: T1", exit_code=1))
        probs = self.problems()
        self.assertEqual(len(probs), 1)
        self.assertIn("differs", probs[0])

    def test_gate_check_rerun_reports_red_rerun_problems(self) -> None:
        saved_probe = evc.rerun_probe_problems
        saved_red = getattr(evc, "rerun_red_problems", None)
        evc.rerun_probe_problems = lambda ctx, sets, timeout=600.0: []
        evc.rerun_red_problems = lambda ctx, sets, timeout=3600.0, script=None: ["evidence/t.result.txt: differs"]
        try:
            rep = gate_phase.Report("post-p1", "demo")
            gate_phase.check_rerun(rep, evc.Ctx(root=self.tmp, report_dir=self.rep), [evc.EvSet("t", "red", "abc1234")])
        finally:
            evc.rerun_probe_problems = saved_probe
            if saved_red is None:
                del evc.rerun_red_problems
            else:
                evc.rerun_red_problems = saved_red
        self.assertFalse(rep.passed, rep.checks)


class Fix3RunOrder(unittest.TestCase):
    """Fix 3: <name>-2 must not shadow <name>; the cited run decides and the latest run is <name>-N."""

    def make(self, stems: list[str]) -> evc.Ctx:
        tmp = Path(tempfile.mkdtemp(prefix="scriptfix-order-"))
        rep = tmp / "report"
        for s in stems:
            write(rep / "evidence" / f"{s}.result.txt", result_text([("T1", "RED", "RED")]))
            write(rep / "evidence" / "src" / s / "nscad" / "tests" / "t.cpp", "TEST_CASE(T1) { CHECK(1 == 2); }\n")
        return evc.Ctx(root=tmp, report_dir=rep)

    def test_cited_first_run_is_accepted(self) -> None:
        ctx = self.make(["t", "t-2"])
        _, probs, _ = evc.check_plan(ctx, plan_text("evidence/t.result.txt:9"), "plan.md")
        self.assertEqual([p for p in probs if "new test" in p], [])

    def test_latest_run_is_highest_suffix(self) -> None:
        ctx = self.make(["t", "t-2", "t-3"])
        self.assertEqual(evc.red_rows(ctx)["T1"][3], "t-3")

    def test_check_plan_names_the_test(self) -> None:
        # guard: the fixture really exercises the new-test checks
        ctx = self.make(["t"])
        _, probs, _ = evc.check_plan(ctx, plan_text("evidence/t.result.txt:8"), "plan.md")
        self.assertIn("plan.md: new test T1: plan cites no EV:MEASURED evidence/t.result.txt:9", probs)


class Fix4ProposedRowsToBacklog(unittest.TestCase):
    """Fix 4: archive_audit --mode plan turns PROPOSED:ACT- Included? No rows into OPEN backlog rows."""

    BACKLOG = bt("\n".join([
        "# Backlog", "", "## Summary", "",
        "| Module | Audit | DEFECT | DESIGN_DECISION | TEST_GAP | Card | Verdict |",
        "|---|---|---|---|---|---|---|",
        "| ~B~mod-demo~B~ | ~B~abc1234~B~ | 1 | 0 | 0 | [mod-demo.md](../wiki/sources/mod-demo.md) | [verdict.md](x) |",
        "", "## Items", "", "### ~B~mod-demo~B~ (~B~abc1234~B~)", "",
        "| ID | Kind | Target | Summary | Source | Status |", "|---|---|---|---|---|---|",
        "| ~B~ACT-DEMO-001~B~ | ~B~DEFECT~B~ | ~B~nscad/src/demo.cpp:10~B~ | Bad compare. | [verdict.md](x) | ~B~OPEN~B~ |",
        "| ~B~ACT-DEMO-003~B~ | ~B~DEFECT~B~ | ~B~nscad/src/demo.cpp:20~B~ | Old fix. | [verdict.md](x) | ~B~FIXED (abc1234)~B~ |",
        ""]))

    def sandbox(self, proposed_id: str) -> tuple[Path, Path]:
        root = Path(tempfile.mkdtemp(prefix="scriptfix-plan-"))
        write(root / "audits" / "units.json", json.dumps({
            "source_commit": "abc1234",
            "vertical_units": [{"id": "demo", "card": "wiki/sources/mod-demo.md", "files": ["nscad/src/demo.cpp"],
                                "status": "PENDING", "archive_dir": "audits/demo"}],
            "horizontal_units": []}, indent=2) + "\n")
        write(root / "wiki" / "sources" / "mod-demo.md", "# mod-demo\n")
        write(root / "actions" / "backlog.md", self.BACKLOG)
        tmp = root / "plan-in"
        plan = bt("\n".join([
            "# Plan demo", "", "- **Plan Status:** ~B~DRAFT~B~", "", "## Scope", "",
            "| ID | Kind | Target | Included? | Edit |", "|---|---|---|---|---|",
            "| ~B~ACT-DEMO-001~B~ | ~B~DEFECT~B~ | ~B~nscad/src/demo.cpp:10~B~ | Yes | Fix the compare. |",
            f"| ~B~PROPOSED:{proposed_id}~B~ | ~B~DEFECT~B~ | ~B~nscad/src/other.cpp:5~B~ | No | Same strict compare in other.cpp; deferred, not in this unit. |",
            "", "## Files Permitted to Edit", "", "- ~B~nscad/src/demo.cpp~B~", ""]))
        p = write(tmp / "plan-v1.md", plan)
        sha = hashlib.sha256(p.read_bytes()).hexdigest()
        write(tmp / "plan-review-v1.md", f"VERDICT: PASS\nPLAN-FILE: plan-v1.md\nPLAN-SHA256: {sha}\n\nOk.\n")
        return root, tmp

    def run_plan(self, root: Path, tmp: Path, *extra: str) -> subprocess.CompletedProcess:
        return subprocess.run([sys.executable, str(SCRIPTS / "archive_audit.py"), "--mode", "plan", "--unit", "demo",
                               "--tmp-dir", str(tmp), "--root", str(root), "--keep-tmp", *extra],
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)

    def test_proposed_row_becomes_open_backlog_row(self) -> None:
        root, tmp = self.sandbox("ACT-DEMO-002")
        proc = self.run_plan(root, tmp, "--batch", "1")
        self.assertEqual(proc.returncode, 0, proc.stdout)
        backlog = (root / "actions" / "backlog.md").read_text()
        row = next((ln for ln in backlog.splitlines() if ln.startswith(bt("| ~B~ACT-DEMO-002~B~ |"))), None)
        self.assertIsNotNone(row, backlog)
        self.assertTrue(row.endswith(bt("| ~B~OPEN~B~ |")), row)
        self.assertIn(bt("~B~nscad/src/other.cpp:5~B~"), row)
        self.assertIn("](plan-demo-1.md#L", row)
        self.assertIn(bt("| ~B~mod-demo~B~ | ~B~abc1234~B~ | 2 (1 fixed) |"), backlog)
        self.assertIn(bt("| ~B~ACT-DEMO-001~B~ | ~B~DEFECT~B~ | ~B~nscad/src/demo.cpp:10~B~ | Bad compare. | "
                         "[verdict.md](x) | ~B~APPROVED~B~ |"), backlog)

    def test_id_clash_refuses_and_writes_nothing(self) -> None:
        root, tmp = self.sandbox("ACT-DEMO-003")
        proc = self.run_plan(root, tmp, "--batch", "1")
        self.assertEqual(proc.returncode, 1, proc.stdout)
        self.assertEqual((root / "actions" / "backlog.md").read_text(), self.BACKLOG)
        self.assertFalse((root / "actions" / "plan-demo-1.md").exists())
        self.assertFalse((root / "actions" / "plan-demo-1-history").exists())


    def test_two_batches_do_not_overwrite_each_other(self) -> None:
        # Batch 1 archives the sandbox plan as actions/plan-demo-1.md + plan-demo-1-history/.
        root, tmp1 = self.sandbox("ACT-DEMO-002")
        proc1 = self.run_plan(root, tmp1, "--batch", "1")
        self.assertEqual(proc1.returncode, 0, proc1.stdout)
        plan1 = root / "actions" / "plan-demo-1.md"
        self.assertTrue(plan1.is_file(), proc1.stdout)
        first = plan1.read_bytes()
        hist1 = root / "actions" / "plan-demo-1-history"
        self.assertTrue((hist1 / "plan-v1.md").is_file(), proc1.stdout)
        # Batch 2: a different plan folder (different Edit text) for the same unit.
        _, tmp2 = self.sandbox("ACT-DEMO-004")
        proc2 = self.run_plan(root, tmp2, "--batch", "2")
        self.assertEqual(proc2.returncode, 0, proc2.stdout)
        self.assertTrue((root / "actions" / "plan-demo-2.md").is_file(), proc2.stdout)
        self.assertTrue((root / "actions" / "plan-demo-2-history" / "plan-v1.md").is_file(), proc2.stdout)
        # Batch 1 is unchanged, and no unnumbered names are produced.
        self.assertEqual(plan1.read_bytes(), first)
        self.assertIn("](plan-demo-2.md#L", (root / "actions" / "backlog.md").read_text())
        self.assertFalse((root / "actions" / "plan-demo.md").exists())
        self.assertFalse((root / "actions" / "plan-demo-history").exists())

    def test_plan_without_batch_is_refused(self) -> None:
        root, tmp = self.sandbox("ACT-DEMO-002")
        proc = self.run_plan(root, tmp)
        self.assertNotEqual(proc.returncode, 0, proc.stdout)
        self.assertIn("--batch", proc.stdout)
        self.assertEqual((root / "actions" / "backlog.md").read_text(), self.BACKLOG)
        self.assertEqual(sorted(p.name for p in (root / "actions").iterdir()), ["backlog.md"])


class BatchOptionP12(unittest.TestCase):
    """--batch belongs to --mode plan only; --mode p12 with --batch is refused and writes nothing."""

    BACKLOG = Fix4ProposedRowsToBacklog.BACKLOG

    def snapshot(self, root: Path) -> dict[str, bytes]:
        return {q.relative_to(root).as_posix(): q.read_bytes() for q in sorted(root.rglob("*")) if q.is_file()}

    def test_p12_with_batch_is_refused(self) -> None:
        # Same sandbox layout as Fix4ProposedRowsToBacklog.sandbox, plus a complete p12 input folder,
        # so without the refusal the p12 run would succeed and write the archive, card and backlog.
        root = Path(tempfile.mkdtemp(prefix="scriptfix-p12-"))
        write(root / "audits" / "units.json", json.dumps({
            "source_commit": "abc1234",
            "vertical_units": [{"id": "demo", "card": "wiki/sources/mod-demo.md", "files": ["nscad/src/demo.cpp"],
                                "status": "PENDING", "archive_dir": "audits/demo"}],
            "horizontal_units": []}, indent=2) + "\n")
        write(root / "wiki" / "sources" / "mod-demo.md", "# mod-demo\n")
        write(root / "actions" / "backlog.md", self.BACKLOG)
        tmp = root / "audit-in"
        for name in ("internal.md", "research.md", "reproduce.md", "verify.md"):
            write(tmp / name, f"# {name}\n\nText.\n")
        write(tmp / "verdict.md", "\n".join([
            "# Verdict", "", "## Action Items", "",
            "| ID | Kind | Target | Summary | Source |", "|---|---|---|---|---|",
            "| ACT-DEMO-004 | DEFECT | nscad/src/demo.cpp:30 | New defect. | Item 1, verify.md:1 |", ""]))
        before = self.snapshot(root)
        for value in ("1", "0"):
            proc = subprocess.run([sys.executable, str(SCRIPTS / "archive_audit.py"), "--mode", "p12", "--unit", "demo",
                                   "--sha", "abc1234", "--skip-git-check", "--tmp-dir", str(tmp), "--root", str(root),
                                   "--keep-tmp", "--batch", value],
                                  stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
            self.assertEqual(proc.returncode, 2, proc.stdout)
            self.assertIn("Error: --batch is only valid with --mode plan", proc.stdout)
            self.assertEqual(self.snapshot(root), before)
            self.assertTrue(tmp.is_dir())


class ActIdRegexResidueGrep(unittest.TestCase):
    """Bracketed residue-grep patterns like ACT-GEOMETRY-03[4] must not match as ACT-GEOMETRY-03."""

    def test_bracketed_digit_not_matched(self) -> None:
        sys.path.insert(0, str(SCRIPTS))
        import nscad_wiki_lib as lib
        sample = (
            "grep -En 'ACT-GEOMETRY-03[4]' /tmp/plan-v2.md\n"
            "grep -En 'PROPOSED:ACT-GEOMETRY-03[4]' /tmp/plan-v2.md\n"
            "Real ids: ACT-GEOMETRY-019, ACT-GEOMETRY-031, PROPOSED:ACT-GEOMETRY-032.\n"
        )
        self.assertEqual(lib.ACT_ID_RE.findall(sample), ["ACT-GEOMETRY-019", "ACT-GEOMETRY-031"])
        self.assertEqual(lib.PROPOSED_ACT_RE.findall(sample), ["ACT-GEOMETRY-032"])


if __name__ == "__main__":
    unittest.main()
