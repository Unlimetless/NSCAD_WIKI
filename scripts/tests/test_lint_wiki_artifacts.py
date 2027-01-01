"""
Tests for artifact graph/link checks in scripts/lint_wiki.py.

Pure ASCII. Never touches repository files; builds temp fixture trees.
"""

from __future__ import annotations

import hashlib
import json
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPTS = Path(__file__).resolve().parent.parent
LINT = SCRIPTS / "lint_wiki.py"
ARCHIVE = SCRIPTS / "archive_audit.py"
BT = chr(96)
FENCE = BT * 3


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def write(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


class LintWikiArtifactsTest(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp(prefix="lint-art-"))
        # Copy lint_wiki.py and its imported sibling scripts into tmp/scripts
        sdir = self.tmp / "scripts"
        sdir.mkdir(parents=True)
        for name in ("lint_wiki.py", "evidence_check.py", "plan_schema.py", "nscad_wiki_lib.py", "evidence_lib.py"):
            shutil.copy2(SCRIPTS / name, sdir / name)
        write(self.tmp / "index.md", "\n".join([
            "---",
            "type: index",
            'title: "Index"',
            'description: "Test index."',
            'authored_by: "test"',
            'updated: "2026-12-21"',
            "human_approved: false",
            "---",
            "",
            "- [audit](audits/demo/abc1234/internal.md)",
            "- [plan](actions/plan-demo-1.md)",
            "- [backlog](actions/backlog.md)",
            "",
        ]))
        write(self.tmp / "actions" / "backlog.md", "# Backlog\n")
        write(self.tmp / "actions" / "plan-demo-1.md",
              "# Plan\n\nSee [backlog.md](backlog.md) and [history](plan-demo-1-history/plan-v1.md).\n")
        write(self.tmp / "actions" / "plan-demo-1-history" / "plan-v1.md",
              "# Plan v1\n\nSee [backlog.md](../backlog.md).\n")

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def run_lint(self):
        return subprocess.run(
            [sys.executable, str(self.tmp / "scripts" / "lint_wiki.py"), "--strict"],
            capture_output=True,
            text=True,
        )

    def test_unlinked_audit_subartifact_flagged_and_linked_clears(self):
        write(self.tmp / "audits" / "demo" / "abc1234" / "internal.md",
              "# Internal\n\n## Scope\n\nOld format.\n")
        write(self.tmp / "audits" / "demo" / "abc1234" / "passes" / "helpers" / "report.md",
              "# Helpers\n")
        p = self.run_lint()
        self.assertIn("[artifact-orphan]", p.stdout, p.stdout)
        self.assertIn("passes/helpers/report.md", p.stdout, p.stdout)

        # Linking the sub-artifact from a connected file clears [artifact-orphan].
        write(self.tmp / "audits" / "demo" / "abc1234" / "internal.md",
              "# Internal\n\n## Scope\n\nSee [helpers](passes/helpers/report.md).\n")
        p2 = self.run_lint()
        self.assertNotIn("[artifact-orphan]", p2.stdout, p2.stdout)

    def test_new_audit_with_pass_artifacts_flags_unlinked_pass(self):
        write(self.tmp / "audits" / "demo" / "abc1234" / "internal.md",
              "# Internal\n\n## Scope\n\nPass artifacts: [na-justified.md](na-justified.md).\n")
        write(self.tmp / "audits" / "demo" / "abc1234" / "na-justified.md", "# NA\n")
        write(self.tmp / "audits" / "demo" / "abc1234" / "passes" / "helpers" / "report.md",
              "# Helpers\n")
        p = self.run_lint()
        self.assertIn("[artifact-orphan]", p.stdout, p.stdout)
        self.assertIn("passes/helpers/report.md", p.stdout, p.stdout)

    def test_broken_link_in_audits_and_shallow_plan_history_link_flagged(self):
        write(self.tmp / "audits" / "demo" / "abc1234" / "internal.md",
              "# Internal\n\nSee [missing](no-such-file.md).\n")
        write(self.tmp / "actions" / "plan-demo-1-history" / "plan-v1.md",
              "# Plan v1\n\nSee [backlog.md](backlog.md) and [internal](../audits/demo/abc1234/internal.md).\n")
        p = self.run_lint()
        self.assertIn("[broken-links]", p.stdout, p.stdout)
        self.assertIn("no-such-file.md", p.stdout, p.stdout)
        self.assertIn("plan-demo-1-history/plan-v1.md", p.stdout, p.stdout)


    def test_plan_history_prep_and_frozen_links_are_not_orphans(self):
        write(self.tmp / "audits" / "demo" / "abc1234" / "internal.md", "# Internal\n")
        write(
            self.tmp / "actions" / "plan-demo-1.md",
            "\n".join([
                "# Plan",
                "",
                "See [backlog.md](backlog.md), [history](plan-demo-1-history/plan-v1.md), "
                "[plan-prep.md](plan-demo-1-history/plan-prep.md), and "
                "[plan-prep-frozen.md](plan-demo-1-history/plan-prep-frozen.md).",
                "",
            ]),
        )
        write(self.tmp / "actions" / "plan-demo-1-history" / "plan-prep.md", "# Prep\n")
        write(self.tmp / "actions" / "plan-demo-1-history" / "plan-prep-frozen.md", "# Frozen\n")
        p = self.run_lint()
        self.assertNotIn("[artifact-orphan]", p.stdout, p.stdout)
        self.assertNotIn("[broken-links]", p.stdout, p.stdout)

    def _build_clean_v2_three_version_fixture(self) -> Path:
        root = self.tmp
        shutil.rmtree(root / "actions" / "plan-demo-1-history", ignore_errors=True)
        (root / "actions" / "plan-demo-1.md").unlink(missing_ok=True)
        write(
            root / "audits" / "units.json",
            json.dumps({
                "vertical_units": [{
                    "id": "demo",
                    "archive_dir": "audits/demo",
                    "card": "wiki/sources/mod-demo.md",
                    "status": "PENDING",
                    "files": ["nscad/src/demo.cpp"],
                }],
                "horizontal_units": [],
            }),
        )
        write(
            root / "wiki" / "sources" / "mod-demo.md",
            "\n".join([
                "---",
                "type: source",
                'title: "mod-demo"',
                'description: "Demo card."',
                'resource: "nscad/src/demo.cpp"',
                "tags: [demo]",
                'authored_by: "test"',
                'created: "2026-12-23"',
                'updated: "2026-12-23"',
                'source_commit: "abc1234"',
                "human_approved: false",
                "---",
                "",
                "# mod-demo",
                "",
            ]),
        )
        write(root / "audits" / "demo" / "abc1234" / "internal.md", "# Internal\n")
        write(
            root / "actions" / "backlog.md",
            "\n".join([
                "# Backlog",
                "",
                "## Summary",
                "",
                "| Module | Source Commit | DEFECT | DESIGN_DECISION | TEST_GAP | Card | Verdict |",
                "|---|---|---|---|---|---|---|",
                "| `mod-demo` | `abc1234` | 1 | 0 | 0 | [mod-demo.md](../wiki/sources/mod-demo.md) | [verdict.md](../audits/demo/abc1234/verdict.md) |",
                "",
                "## Items",
                "",
                "### `mod-demo` (`abc1234`)",
                "",
                "| ID | Kind | Target | Summary | Source | Status |",
                "|---|---|---|---|---|---|",
                "| `ACT-DEMO-001` | `DEFECT` | `nscad/src/demo.cpp:1` | fix demo_fn | Item 1 | `APPROVED` |",
                "",
            ]),
        )
        write(root / "nscad" / "src" / "demo.cpp", "double demo_fn(double x) {\n    return x + 1.0;\n}\n")
        write(root / "nscad" / "src" / "caller.cpp", "double demo_fn(double x);\ndouble c(double x) { return demo_fn(x); }\n")
        write(root / "nscad" / "src" / "other.cpp", "double a = x / len;\n")
        write(root / "nscad" / "tests" / "test_demo.cpp", "TEST_CASE(DemoOld) {\n    ASSERT_TRUE(true);\n}\n")
        write(root / "nscad" / "CMakeLists.txt", "add_executable(kernel_tests\n    tests/test_demo.cpp\n)\n")

        tmp_plan = Path(tempfile.mkdtemp(prefix="plan-v2-clean-"))
        self.addCleanup(lambda: shutil.rmtree(tmp_plan, ignore_errors=True))

        # Evidence: valid red-test set + valid repeated probe-2 set
        ev = tmp_plan / "evidence"
        ov_text = "TEST_CASE(DemoOld) {\n    ASSERT_TRUE(demo_fn(1.0) > 1.5);\n}\n"
        write(ev / "src" / "red_demo" / "nscad" / "tests" / "test_demo.cpp", ov_text)
        write(
            ev / "red_demo.result.txt",
            "\n".join([
                "tool: scripts/run_red_test.py",
                "base_commit: abc1234",
                "overlay: nscad/tests/test_demo.cpp",
                "",
                "| Test | base -O0 | base -O2 |",
                "|---|---|---|",
                "| DemoOld | RED | RED |",
                "",
                "verdict: RED",
            ]) + "\n",
        )
        for lv in ("O0", "O2"):
            write(
                ev / f"red_demo.base-{lv}.txt",
                "\n".join([
                    "tool: scripts/run_red_test.py",
                    "commit: abc1234",
                    f"input: overlay nscad/tests/test_demo.cpp sha256={sha256_bytes(ov_text.encode('utf-8'))}",
                    "run: red-demo",
                    "status: EXIT 1",
                ]) + "\n",
            )
        write(ev / "red_demo.commands.txt", "run_red_test.py\n")

        drv_text = "int main() { return 0; }\n"
        drv_sha = sha256_bytes(drv_text.encode("utf-8"))
        write(ev / "src" / "probe-2.cpp", drv_text)
        for lv in ("O0", "O2"):
            write(
                ev / f"probe-2-{lv}.txt",
                "\n".join([
                    "tool: scripts/run_probe.py",
                    "commit: abc1234",
                    f"input: driver src/probe-2.cpp sha256={drv_sha}",
                    "run: probe-2",
                    "status: EXIT 0",
                    "VAL=1",
                ]) + "\n",
            )
        write(ev / "probe-2.compare.txt", "compare: probe-2-O0.txt vs probe-2-O2.txt\nresult: IDENTICAL\n")
        write(ev / "probe-2.commands.txt", "run_probe.py\n")

        # Prep files
        prep = {
            "schema": "plan-prep-v1",
            "unit": "demo",
            "batch": 1,
            "base_commit": "abc1234",
            "batch_act_ids": ["ACT-DEMO-001"],
            "callers": {
                "functions": [{"name": "demo_fn", "direct_callers": [{"file": "nscad/src/caller.cpp", "line": 2}]}],
                "src_call_sites": [{"file": "nscad/src/caller.cpp", "line": 2, "functions": ["demo_fn"]}],
            },
            "existing_tests": {
                "files": [{"file": "nscad/tests/test_demo.cpp", "origin": "direct AST test"}],
                "call_sites": [{"file": "nscad/tests/test_demo.cpp", "line": 1, "functions": ["demo_fn"]}],
            },
            "policy_constants": [],
            "verdict_hits": [
                {"source": "LES-DEMO-001", "sources": ["LES-DEMO-001"], "file": "nscad/src/other.cpp", "line": 1, "snippet": "double a = x / len;"},
            ],
            "undocumented_contracts": {"batch_items": [], "related_correct_items": []},
        }
        frozen = dict(prep)
        frozen["schema"] = "plan-prep-frozen-v1"
        write(tmp_plan / "plan-prep.json", json.dumps(prep, indent=2) + "\n")
        write(tmp_plan / "plan-prep.md", "# Prep\n")
        write(tmp_plan / "plan-prep-frozen.json", json.dumps(frozen, indent=2) + "\n")
        write(tmp_plan / "plan-prep-frozen.md", "# Frozen Prep\n")

        def make_plan_text(ver: int) -> str:
            lines = [
                f"# Fix Plan - demo batch 1 (ACT-DEMO-001)",
                "",
                f"- **Plan Format:** {BT}plan-v2-schema{BT}",
                f"- **Plan Status:** {BT}DRAFT{BT}",
                "",
                "## Scope",
                "",
                "| ID | Kind | Target | Included? | Edit |",
                "|---|---|---|---|---|",
                "| `ACT-DEMO-001` | `DEFECT` | `nscad/src/demo.cpp:1` | Yes | Fix demo_fn |",
                "",
                "## Files Permitted to Edit in Phase 4",
                "",
                f"- {BT}nscad/src/demo.cpp{BT}",
                f"- {BT}nscad/tests/test_demo.cpp{BT}",
                "",
                "## 1. ACT-DEMO-001 - fix demo_fn",
                "",
                "### Q1. Impact map",
                "",
                "- `demo_fn` called from `nscad/src/caller.cpp`. EV:SOURCE nscad/src/caller.cpp:2",
                "",
                "### Q2. Breakage and contract risk",
                "",
                "- No undocumented contract change. EV:SOURCE nscad/src/demo.cpp:1",
                "",
                "### Q3. Existing tests",
                "",
                "- `nscad/tests/test_demo.cpp`. EV:SOURCE nscad/tests/test_demo.cpp:1",
                "",
                "### Q4. New tests",
                "",
                "- REWRITE-TEST: `DemoOld`. EV:MEASURED evidence/red_demo.result.txt:7",
                "",
                "### Q5. Edit specification",
                "",
                "#### OP: REPLACE",
                f"- **FILE:** {BT}nscad/src/demo.cpp{BT}",
                f"- **LINES:** {BT}1-3{BT}",
                "- **REPLACEMENT:**",
                f"{FENCE}cpp",
                "double demo_fn(double x) {",
                "    return x + 2.0;",
                "}",
                FENCE,
                "",
                "#### OP: REPLACE",
                f"- **FILE:** {BT}nscad/tests/test_demo.cpp{BT}",
                f"- **LINES:** {BT}1-3{BT}",
                "- **REPLACEMENT:**",
                f"{FENCE}cpp",
                "TEST_CASE(DemoOld) {",
                "    ASSERT_TRUE(demo_fn(1.0) > 1.5);",
                "}",
                FENCE,
            ]
            if ver >= 2:
                lines.extend([
                    "",
                    "## Residue grep",
                    "",
                    f"{FENCE}text",
                    "grep -En 'OLD_STALE_TOKEN' plan-v2.md",
                    FENCE,
                ])
            return "\n".join(lines) + "\n"

        for ver in (1, 2, 3):
            ptxt = make_plan_text(ver)
            write(tmp_plan / f"plan-v{ver}.md", ptxt)
            psha = sha256_bytes(ptxt.encode("utf-8"))
            write(
                tmp_plan / f"verdicts-v{ver}.json",
                json.dumps({
                    "schema": "plan-verdicts-v1",
                    "plan_file": f"plan-v{ver}.md",
                    "prep_file": "plan-prep.json" if ver == 1 else "plan-prep-frozen.json",
                    "entries": [{
                        "file": "nscad/src/other.cpp",
                        "line": 1,
                        "verdict": "NOT_SAME_PATTERN",
                        "reason": "Unrelated division cited at nscad/src/demo.cpp:1.",
                        "ref": "",
                    }],
                }, indent=2) + "\n",
            )
            write(tmp_plan / "dryrun" / f"plan-v{ver}.dryrun.txt", "verdict: PASS\n")
            if ver in (1, 2):
                write(
                    tmp_plan / f"plan-review-v{ver}.md",
                    "\n".join([
                        "VERDICT: REVISE",
                        f"PLAN-FILE: plan-v{ver}.md",
                        f"PLAN-SHA256: {psha}",
                        "",
                        "- Check nscad/src/other.cpp:1. EV:SOURCE nscad/src/other.cpp:1",
                    ]) + "\n",
                )
                write(
                    tmp_plan / f"review-fixes-v{ver}.json",
                    json.dumps({
                        "schema": "plan-review-fixes-v1",
                        "review_file": f"plan-review-v{ver}.md",
                        "plan_file": f"plan-v{ver}.md",
                        "fixes": [{
                            "id": "F1",
                            "kind": "verdict",
                            "target": {"file": "nscad/src/other.cpp", "line": 1},
                            "required_action": "Cite demo.cpp:1.",
                            "accepted_verdicts": ["NOT_SAME_PATTERN"],
                            "required_citations": ["nscad/src/demo.cpp:1"],
                        }],
                    }, indent=2) + "\n",
                )
            else:
                zdrv_text = "int main() { return 2; }\n"
                zdrv_sha = sha256_bytes(zdrv_text.encode("utf-8"))
                write(ev / "src" / "zrev-v3-post.cpp", zdrv_text)
                for lv in ("O0", "O2"):
                    write(
                        ev / f"zrev-v3-post-{lv}.txt",
                        "\n".join([
                            "tool: scripts/run_probe.py",
                            "commit: abc1234",
                            f"input: driver src/zrev-v3-post.cpp sha256={zdrv_sha}",
                            "run: zrev-v3-post",
                            "status: EXIT 0",
                            "POST=2",
                        ]) + "\n",
                    )
                write(ev / "zrev-v3-post.compare.txt", "compare: zrev-v3-post-O0.txt vs zrev-v3-post-O2.txt\nresult: IDENTICAL\n")
                write(ev / "zrev-v3-post.commands.txt", "run_probe.py\n")
                write(
                    tmp_plan / f"plan-review-v{ver}.md",
                    "\n".join([
                        "VERDICT: PASS",
                        f"PLAN-FILE: plan-v{ver}.md",
                        f"PLAN-SHA256: {psha}",
                        "",
                        "- Verified post-fix probe for DemoOld. EV:MEASURED evidence/zrev-v3-post-O0.txt:6",
                    ]) + "\n",
                )
        return tmp_plan

    def test_archive_plan_v2_three_versions_clean_and_passes_lint(self):
        tmp_plan = self._build_clean_v2_three_version_fixture()
        for name in ("plan_prep.py", "audit_stage.py", "build_index.py", "plan_batches.py"):
            shutil.copy2(SCRIPTS / name, self.tmp / "scripts" / name)
        res = subprocess.run(
            [
                sys.executable,
                str(ARCHIVE),
                "--mode", "plan",
                "--unit", "demo",
                "--batch", "1",
                "--tmp-dir", str(tmp_plan),
                "--root", str(self.tmp),
                "--keep-tmp",
            ],
            capture_output=True,
            text=True,
        )
        self.assertEqual(res.returncode, 0, msg=res.stdout + res.stderr)
        archived_plan = (self.tmp / "actions" / "plan-demo-1.md").read_text(encoding="utf-8")
        for needle in (
            "plan-demo-1-history/plan-v1.md",
            "plan-demo-1-history/plan-v2.md",
            "plan-demo-1-history/plan-v3.md",
            "plan-demo-1-history/plan-review-v1.md",
            "plan-demo-1-history/plan-review-v2.md",
            "plan-demo-1-history/plan-review-v3.md",
            "plan-demo-1-history/plan-prep.md",
            "plan-demo-1-history/plan-prep-frozen.md",
            "verdicts:",
            "(3 file(s))",
            "review-fixes:",
            "(2 file(s))",
            "dry-run: `plan-demo-1-history/dryrun/` (3 file(s))",
            "- references: [backlog.md](backlog.md), [mod-demo.md](../wiki/sources/mod-demo.md)",
        ):
            self.assertIn(needle, archived_plan)

        # Clean 3-version archived history passes lint_wiki.py --strict
        p = self.run_lint()
        self.assertNotIn("[artifact-orphan]", p.stdout, p.stdout)
        self.assertNotIn("[broken-links]", p.stdout, p.stdout)
        self.assertNotIn("[evidence-plan-history]", p.stdout, p.stdout)

    def test_archive_plan_v2_rejects_relative_md_links_before_copy(self):
        tmp_plan = self._build_clean_v2_three_version_fixture()
        p3 = tmp_plan / "plan-v3.md"
        txt = p3.read_text(encoding="utf-8") + "\n- Bad link: [internal](../audits/demo/abc1234/internal.md)\n"
        p3.write_text(txt, encoding="utf-8")
        # Keep review SHA synchronized so the relative-.md-link gate triggers cleanly.
        r3 = tmp_plan / "plan-review-v3.md"
        r3_lines = r3.read_text(encoding="utf-8").splitlines()
        r3_lines[2] = f"PLAN-SHA256: {sha256_bytes(txt.encode('utf-8'))}"
        r3.write_text("\n".join(r3_lines) + "\n", encoding="utf-8")

        res = subprocess.run(
            [
                sys.executable,
                str(ARCHIVE),
                "--mode", "plan",
                "--unit", "demo",
                "--batch", "1",
                "--tmp-dir", str(tmp_plan),
                "--root", str(self.tmp),
            ],
            capture_output=True,
            text=True,
        )
        self.assertEqual(res.returncode, 1, msg=res.stdout + res.stderr)
        self.assertIn("contains forbidden relative .md link(s)", res.stderr)
        self.assertFalse((self.tmp / "actions" / "plan-demo-1-history").exists())
        self.assertTrue(tmp_plan.is_dir())

    def test_archive_plan_v2_rejects_unauthorized_files_before_copy(self):
        tmp_plan = self._build_clean_v2_three_version_fixture()
        write(tmp_plan / "drivers" / "tmp.cpp", "int main(){}\n")
        write(tmp_plan / "verdict-table.txt", "stray\n")
        write(tmp_plan / "dryrun" / "plan-v2-2.dryrun.txt", "bad\n")
        write(tmp_plan / "evidence" / "stray.txt", "bad\n")

        res = subprocess.run(
            [
                sys.executable,
                str(ARCHIVE),
                "--mode", "plan",
                "--unit", "demo",
                "--batch", "1",
                "--tmp-dir", str(tmp_plan),
                "--root", str(self.tmp),
            ],
            capture_output=True,
            text=True,
        )
        self.assertEqual(res.returncode, 1, msg=res.stdout + res.stderr)
        self.assertIn("plan folder whitelist failed", res.stderr)
        self.assertFalse((self.tmp / "actions" / "plan-demo-1-history").exists())
        self.assertTrue(tmp_plan.is_dir())


if __name__ == "__main__":
    unittest.main()
