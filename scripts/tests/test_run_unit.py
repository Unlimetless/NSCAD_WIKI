"""
Unit and mock-integration tests for scripts/run_unit.py (deterministic Python orchestrator).

All Herdr (hc) and git calls run against a temporary mock hc executable and temp git repo.
The scripts under test come from NSCAD_SCRIPTS_DIR (default: the parent of this folder).
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import shutil
import stat
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPTS = Path(os.environ.get("NSCAD_SCRIPTS_DIR", str(Path(__file__).resolve().parent.parent))).resolve()
if str(SCRIPTS) not in sys.path:
    sys.path.insert(0, str(SCRIPTS))

import run_unit  # noqa: E402


def write_executable(path: Path, body: str) -> None:
    path.write_text(body, encoding="utf-8")
    path.chmod(path.stat().st_mode | stat.S_IEXEC)


class RunUnitTests(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp(prefix="run-unit-test-"))
        self.repo = self.tmp / "repo"
        self.state_dir = self.tmp / "state"
        self.log_file = self.tmp / "hc.log"
        self.repo.mkdir()
        (self.repo / "scripts").mkdir()
        (self.repo / "audits").mkdir()
        (self.repo / "nscad").mkdir()
        (self.repo / "actions").mkdir()
        (self.repo / "nscad" / "a.cpp").write_text("int f() { return 1; }\n", encoding="utf-8")
        (self.repo / "audits" / "units.json").write_text(json.dumps({
            "schema_version": "1.0",
            "source_commit": "init",
            "vertical_units": [{
                "id": "demo",
                "archive_dir": "audits/demo",
                "card": "wiki/sources/mod-demo.md",
                "status": "PENDING",
                "files": ["nscad/a.cpp"],
            }],
            "horizontal_units": [],
        }), encoding="utf-8")

        self.git("init", "-q")
        self.git("add", "-A")
        self.git("-c", "user.email=t@t", "-c", "user.name=t", "commit", "-q", "-m", "init")

        self.mock_hc = self.tmp / "mock_hc"
        write_executable(
            self.mock_hc,
            f"""#!/usr/bin/env python3
import json, sys
from pathlib import Path
log = Path({str(self.log_file)!r})
args = sys.argv[1:]
with log.open("a", encoding="utf-8") as f:
    f.write(json.dumps(args) + "\\n")
if args and args[0] == "get":
    print(json.dumps({{"status": "idle", "first_message": {{"sent": True}}}}))
elif args and args[0] == "wait":
    print("done")
elif args and args[0] in ("run", "read", "kill", "rm"):
    print("ok")
sys.exit(0)
""",
        )

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def git(self, *args: str) -> str:
        p = subprocess.run(["git", *args], cwd=self.repo, capture_output=True, text=True)
        self.assertEqual(p.returncode, 0, p.stderr)
        return p.stdout

    def hc_calls(self) -> list[list[str]]:
        if not self.log_file.is_file():
            return []
        return [json.loads(ln) for ln in self.log_file.read_text(encoding="utf-8").splitlines() if ln.strip()]

    def test_list_steps_order(self):
        p = subprocess.run(
            [sys.executable, str(SCRIPTS / "run_unit.py"), "--list-steps"],
            capture_output=True, text=True,
        )
        self.assertEqual(p.returncode, 0, p.stderr)
        lines = [ln.strip() for ln in p.stdout.splitlines() if ln.strip()]
        self.assertEqual(lines, list(run_unit.STEPS))
        self.assertIn("gate1", lines)
        self.assertIn("checkpoint1", lines)
        self.assertIn("checkpoint2", lines)
        self.assertLess(lines.index("p3-plan"), lines.index("post-p3"))
        self.assertLess(lines.index("post-p3"), lines.index("gate1"))
        self.assertLess(lines.index("gate1"), lines.index("archive-plan"))
        self.assertLess(lines.index("archive-plan"), lines.index("p4-implement"))
        self.assertLess(lines.index("p4-implement"), lines.index("post-p4"))
        self.assertLess(lines.index("post-p4"), lines.index("checkpoint1"))
        self.assertLess(lines.index("checkpoint1"), lines.index("p4b-index"))

    def test_parse_p4_counts(self):
        sample = (
            "[PASS] 0 compiler warnings: 0\n"
            "[PASS] ctest --output-on-failure: 100% tests passed, 0 tests failed out of 12\n"
            "kernel_tests: 1743/1743 passed\n"
        )
        got = run_unit.parse_p4_counts(sample)
        self.assertEqual(got["ctest"], "12/12")
        self.assertEqual(got["kernel_tests"], "1743/1743")

        sample2 = "ctest --output-on-failure: 9/10\n1700 passed, 2 failed\n"
        got2 = run_unit.parse_p4_counts(sample2)
        self.assertEqual(got2["ctest"], "9/10")
        self.assertEqual(got2["kernel_tests"], "1700/1702")

    def test_detect_quota_error(self):
        self.assertEqual(run_unit.detect_quota_error("nscad-dogrulayici", "err 42212 rate"), "42212")
        self.assertIsNone(run_unit.detect_quota_error("nscad-dogrulayici", "NON_RETRYABLE_QUOTA_EXCEEDED"))
        self.assertEqual(run_unit.detect_quota_error("nscad-plan-inceleyici", "err 42212 rate"), "42212")
        self.assertIsNone(run_unit.detect_quota_error("nscad-plan-inceleyici", "NON_RETRYABLE_QUOTA_EXCEEDED"))
        self.assertEqual(run_unit.detect_quota_error("nscad-karsilastirici", "err 42212 rate"), "42212")
        self.assertIsNone(run_unit.detect_quota_error("nscad-karsilastirici", "NON_RETRYABLE_QUOTA_EXCEEDED"))
        self.assertIsNone(run_unit.detect_quota_error("nscad-uygulayici", "42212 NON_RETRYABLE_QUOTA_EXCEEDED"))

    def test_fallback_worker_name_caps_at_32_chars(self):
        self.assertEqual(run_unit.fallback_worker_name("inc-demo-b1"), "inc-demo-b1-fb")
        got = run_unit.fallback_worker_name("inc-ga-distance-intersect-b1-r2")
        self.assertLessEqual(len(got), 32)
        self.assertTrue(got.endswith("-fb"))
        self.assertFalse(got.endswith("--fb"))

    def test_launch_fallback_passes_double_dash_before_command(self):
        client = run_unit.HerdrClient(str(self.mock_hc), self.repo)
        info = client.launch_fallback("w-fb", "nscad-dogrulayici", "task")
        self.assertEqual(info["name"], "w-fb")
        runs = [c for c in self.hc_calls() if c and c[0] == "run"]
        self.assertEqual(len(runs), 1, runs)
        cmd = runs[0]
        idx = cmd.index("--")
        self.assertEqual(cmd[idx + 1], run_unit.GROK_BIN)

    def test_archive_plan_to_checkpoint1_uses_worker_and_never_edits_repo(self):
        # Mock archive_audit.py and gate_phase.py in temp repo
        write_executable(
            self.repo / "scripts" / "archive_audit.py",
            "#!/usr/bin/env python3\nimport sys\nprint('archive ok', ' '.join(sys.argv[1:]))\n",
        )
        write_executable(
            self.repo / "scripts" / "gate_phase.py",
            "#!/usr/bin/env python3\n"
            "import sys\n"
            "if 'post-p4' in sys.argv:\n"
            "    print('[PASS] ctest --output-on-failure: 100% tests passed, 0 tests failed out of 10')\n"
            "    print('kernel_tests: 500/500 passed')\n"
            "else:\n"
            "    print('[PASS] pre-p4 ok')\n",
        )
        # Re-commit mocks so nscad/ and scripts/ start clean
        (self.repo / "actions" / "plan-demo-1.md").write_text(
            "# Plan\n- **Plan Status:** `APPROVED`\n\n## Files Permitted to Edit\n- `nscad/a.cpp`\n",
            encoding="utf-8",
        )
        self.git("add", "-A")
        self.git("-c", "user.email=t@t", "-c", "user.name=t", "commit", "-q", "-m", "add mocks")
        scripts_before = {
            p.name: p.read_bytes() for p in (self.repo / "scripts").glob("*.py")
        }
        # Mock hc simulates the worker editing nscad/a.cpp; run_unit.py itself never edits it
        sim_hc = self.tmp / "sim_edit_hc"
        write_executable(
            sim_hc,
            f"""#!/usr/bin/env python3
import json, sys
from pathlib import Path
log = Path({str(self.log_file)!r})
args = sys.argv[1:]
with log.open("a", encoding="utf-8") as f:
    f.write(json.dumps(args) + "\\n")
if args and args[0] == "run":
    Path({str(self.repo / "nscad" / "a.cpp")!r}).write_text("int f() {{ return 42; }}\\n", encoding="utf-8")
    print("ok")
elif args and args[0] == "get":
    print(json.dumps({{"status": "idle", "first_message": {{"sent": True}}}}))
elif args and args[0] == "wait":
    print("done")
elif args and args[0] == "read":
    print("worker finished cleanly")
elif args and args[0] in ("kill", "rm"):
    print("ok")
sys.exit(0)
""",
        )

        p = subprocess.run(
            [
                sys.executable, str(SCRIPTS / "run_unit.py"),
                "--unit", "demo", "--batch", "1",
                "--from", "archive-plan", "--until", "checkpoint1",
                "--approve-gate1", "--hidden",
                "--root", str(self.repo),
                "--hc-bin", str(sim_hc),
                "--state-dir", str(self.state_dir),
            ],
            capture_output=True, text=True,
        )
        self.assertEqual(p.returncode, 0, p.stdout + p.stderr)
        self.assertIn("HUMAN_STOP:", p.stdout)
        self.assertIn("COMMIT CHECKPOINT 1", p.stdout)
        self.assertIn("worker finished cleanly", p.stdout)

        # Verify nscad-uygulayici was launched via hc
        runs = [c for c in self.hc_calls() if c and c[0] == "run"]
        self.assertEqual(len(runs), 1, runs)
        self.assertIn("nscad-uygulayici", runs[0])
        self.assertIn("uyg-demo-b1", runs[0])

        # Verify orchestrator itself touched zero scripts/
        for name, data in scripts_before.items():
            self.assertEqual((self.repo / "scripts" / name).read_bytes(), data)

        # Verify recorded state JSON
        state = json.loads((self.state_dir / "demo.state.json").read_text(encoding="utf-8"))
        b1 = state["batches"]["1"]
        self.assertEqual(b1["ctest"], "10/10")
        self.assertEqual(b1["kernel_tests"], "500/500")
        self.assertIn("checkpoint1", b1)
        self.assertEqual(b1["checkpoint1"]["files"], ["nscad/a.cpp"])
        self.assertEqual(b1["checkpoint1"]["base_commit"], b1["pre_phase4_commit"])

    def test_visible_herdr_space_label_passed_to_hc(self):
        mock_app = self.tmp / "mock_herdr_app"
        write_executable(
            mock_app,
            f"""#!/usr/bin/env python3
import json
print(json.dumps({{"spaces": [{{"id": "spAUTO", "folder": {str(self.repo.resolve())!r}, "active": True}}]}}))
""",
        )
        (self.repo / "actions" / "plan-demo-1.md").write_text(
            "# Plan\n- **Plan Status:** `APPROVED`\n\n## Files Permitted to Edit\n- `nscad/a.cpp`\n",
            encoding="utf-8",
        )
        # Auto-discover space via mock herdr-app (dry-run skips empty-diff stop)
        p_auto = subprocess.run(
            [
                sys.executable, str(SCRIPTS / "run_unit.py"),
                "--unit", "demo", "--batch", "1",
                "--from", "p4-implement", "--until", "p4-implement",
                "--dry-run",
                "--root", str(self.repo),
                "--hc-bin", str(self.mock_hc),
                "--herdr-app-bin", str(mock_app),
                "--state-dir", str(self.state_dir),
            ],
            capture_output=True, text=True,
        )
        self.assertEqual(p_auto.returncode, 0, p_auto.stdout + p_auto.stderr)
        self.assertIn("--label herdr.space=spAUTO", p_auto.stdout)

        # Explicit --space overrides discovery
        p_exp = subprocess.run(
            [
                sys.executable, str(SCRIPTS / "run_unit.py"),
                "--unit", "demo", "--batch", "1",
                "--from", "p4-implement", "--until", "p4-implement",
                "--space", "spTEST123",
                "--dry-run",
                "--root", str(self.repo),
                "--hc-bin", str(self.mock_hc),
                "--herdr-app-bin", str(mock_app),
                "--state-dir", str(self.state_dir),
            ],
            capture_output=True, text=True,
        )
        self.assertEqual(p_exp.returncode, 0, p_exp.stdout + p_exp.stderr)
        self.assertIn("--label herdr.space=spTEST123", p_exp.stdout)

    def test_p4_implement_stops_when_worker_leaves_zero_nscad_changes(self):
        (self.repo / "actions" / "plan-demo-1.md").write_text(
            "# Plan\n- **Plan Status:** `APPROVED`\n\n## Files Permitted to Edit\n- `nscad/a.cpp`\n",
            encoding="utf-8",
        )
        p = subprocess.run(
            [
                sys.executable, str(SCRIPTS / "run_unit.py"),
                "--unit", "demo", "--batch", "1",
                "--from", "p4-implement", "--until", "post-p4",
                "--hidden",
                "--root", str(self.repo),
                "--hc-bin", str(self.mock_hc),
                "--state-dir", str(self.state_dir),
            ],
            capture_output=True, text=True,
        )
        self.assertNotEqual(p.returncode, 0)
        self.assertIn("left 0 changed nscad/ files", p.stderr)
        self.assertIn("leaving tab open for inspection", p.stderr)
        self.assertNotIn("STEP: post-p4", p.stdout)
        # Worker tab must remain open (no kill/rm cleanup called) on 0-diff stop
        cleanups = [c for c in self.hc_calls() if c and c[0] in ("kill", "rm")]
        self.assertEqual(cleanups, [], cleanups)

    def test_p4_implement_cleans_up_worker_when_nscad_changed(self):
        (self.repo / "actions" / "plan-demo-1.md").write_text(
            "# Plan\n- **Plan Status:** `APPROVED`\n\n## Files Permitted to Edit\n- `nscad/a.cpp`\n",
            encoding="utf-8",
        )
        sim_hc = self.tmp / "sim_p4_edit_hc"
        write_executable(
            sim_hc,
            f"""#!/usr/bin/env python3
import json, sys
from pathlib import Path
log = Path({str(self.log_file)!r})
args = sys.argv[1:]
with log.open("a", encoding="utf-8") as f:
    f.write(json.dumps(args) + "\\n")
if args and args[0] == "run":
    Path({str(self.repo / "nscad" / "a.cpp")!r}).write_text("int f() {{ return 99; }}\\n", encoding="utf-8")
    print("ok")
elif args and args[0] == "get":
    print(json.dumps({{"status": "idle", "first_message": {{"sent": True}}}}))
elif args and args[0] == "wait":
    print("done")
elif args and args[0] == "read":
    print("ok")
elif args and args[0] in ("kill", "rm"):
    print("ok")
sys.exit(0)
""",
        )
        p = subprocess.run(
            [
                sys.executable, str(SCRIPTS / "run_unit.py"),
                "--unit", "demo", "--batch", "1",
                "--from", "p4-implement", "--until", "p4-implement",
                "--hidden",
                "--root", str(self.repo),
                "--hc-bin", str(sim_hc),
                "--state-dir", str(self.state_dir),
            ],
            capture_output=True, text=True,
        )
        self.assertEqual(p.returncode, 0, p.stdout + p.stderr)
        kills = [c for c in self.hc_calls() if c and c[0] == "kill"]
        rms = [c for c in self.hc_calls() if c and c[0] == "rm"]
        self.assertEqual(len(kills), 1, kills)
        self.assertEqual(len(rms), 1, rms)
        self.assertIn("uyg-demo-b1", kills[0])
        self.assertIn("uyg-demo-b1", rms[0])

    def test_p4b_index_rejects_mismatched_checkpoint_commit(self):
        base_sha = self.git("rev-parse", "--short", "HEAD").strip()
        (self.repo / "nscad" / "a.cpp").write_text("int f() { return 2; }\n", encoding="utf-8")
        recorded_sha = hashlib.sha256((self.repo / "nscad" / "a.cpp").read_bytes()).hexdigest()
        # Mutate the file after gate before committing
        (self.repo / "nscad" / "a.cpp").write_text("int f() { return 999; }\n", encoding="utf-8")
        self.git("add", "nscad/a.cpp")
        self.git("-c", "user.email=t@t", "-c", "user.name=t", "commit", "-q", "-m", "tampered")

        self.state_dir.mkdir(parents=True, exist_ok=True)
        (self.state_dir / "demo.state.json").write_text(json.dumps({
            "batches": {
                "1": {
                    "checkpoint1": {
                        "base_commit": base_sha,
                        "head": base_sha,
                        "files": ["nscad/a.cpp"],
                        "sha256": {"nscad/a.cpp": recorded_sha},
                    }
                }
            }
        }), encoding="utf-8")

        p = subprocess.run(
            [
                sys.executable, str(SCRIPTS / "run_unit.py"),
                "--unit", "demo", "--batch", "1",
                "--from", "p4b-index", "--until", "p4b-index",
                "--root", str(self.repo),
                "--hc-bin", str(self.mock_hc),
                "--state-dir", str(self.state_dir),
            ],
            capture_output=True, text=True,
        )
        self.assertNotEqual(p.returncode, 0)
        self.assertIn("sha256 mismatch", p.stderr)

    def test_p3_plan_enforces_max_three_versions_and_bounded_v3(self):
        # Mock plan_batches.py and unit_backlog.py
        write_executable(
            self.repo / "scripts" / "plan_batches.py",
            "#!/usr/bin/env python3\n"
            "import sys\n"
            "if '--next' in sys.argv:\n"
            "    print('Next batch: ACT-DEMO-001')\n"
            "    print('Remaining APPROVED: 1')\n"
            "else:\n"
            "    print('Batch 1: ACT-DEMO-001')\n",
        )
        write_executable(
            self.repo / "scripts" / "unit_backlog.py",
            "#!/usr/bin/env python3\nprint('Next free ACT id for card mod-demo: ACT-DEMO-002')\n",
        )

        # Pre-populate three REVISE reviews in a scratch plan dir
        plan_dir = self.tmp / "plan-demo-1"
        plan_dir.mkdir()
        for v in (1, 2, 3):
            pfile = plan_dir / f"plan-v{v}.md"
            rfile = plan_dir / f"plan-review-v{v}.md"
            raw = f"# plan v{v}\n".encode("utf-8")
            pfile.write_bytes(raw)
            digest = hashlib.sha256(raw).hexdigest()
            rfile.write_text(
                f"VERDICT: REVISE\nPLAN-FILE: plan-v{v}.md\nPLAN-SHA256: {digest}\n",
                encoding="utf-8",
            )

        args = argparse.Namespace(
            unit="demo",
            batch=1,
            root=str(self.repo),
            hc_bin=str(self.mock_hc),
            herdr_app_bin="/nonexistent/herdr-app",
            space=None,
            hidden=True,
            launch_tab=False,
            state_dir=str(self.state_dir),
            dry_run=False,
            approve_gate1=False,
            decisions_file=None,
            ctest=None,
            kernel_tests=None,
        )
        orch = run_unit.Orchestrator(args)
        orch.plan_dir = plan_dir
        with self.assertRaises(run_unit.PipelineStop) as ctx:
            orch.step_p3_plan()
        self.assertIn("max 3 plan versions", str(ctx.exception))
        # Exactly 6 launches: pln v1, inc v1, pln v2, inc v2, pln v3, inc v3 (never round 4)
        runs = [c for c in self.hc_calls() if c and c[0] == "run"]
        self.assertEqual(len(runs), 6, runs)

        # Also verify evidence_check.plan_versions accepts 3 versions (ending PASS) and rejects v4
        import evidence_check as evc
        self.assertEqual(evc.MAX_PLAN_VERSIONS, 3)
        p3_raw = (plan_dir / "plan-v3.md").read_bytes()
        (plan_dir / "plan-review-v3.md").write_text(
            f"VERDICT: PASS\nPLAN-FILE: plan-v3.md\nPLAN-SHA256: {hashlib.sha256(p3_raw).hexdigest()}\n",
            encoding="utf-8",
        )
        vers, probs = evc.plan_versions(plan_dir)
        self.assertEqual(probs, [])
        self.assertEqual([v[0] for v in vers], [1, 2, 3])
        (plan_dir / "plan-v4.md").write_text("# plan v4\n", encoding="utf-8")
        _, probs4 = evc.plan_versions(plan_dir)
        self.assertTrue(any("at most 3 plan versions" in p for p in probs4), probs4)

    def test_hc_status_state_handles_dict_string_and_exit_code(self):
        self.assertEqual(
            run_unit.hc_status_state(
                {"state": "live", "status": {"app": "grok", "msg": "Thinking", "state": "working"}}
            ),
            "working",
        )
        self.assertEqual(
            run_unit.hc_status_state({"state": "live", "status": {"app": "grok", "state": "idle"}}),
            "idle",
        )
        self.assertEqual(run_unit.hc_status_state({"state": "live", "status": None}), "live")
        self.assertEqual(
            run_unit.hc_status_state({"state": "exited", "exit_code": 0, "status": None}),
            "exited",
        )
        self.assertEqual(
            run_unit.hc_status_state({"state": "exited", "exit_code": 1, "status": None}),
            "error",
        )
        self.assertEqual(run_unit.hc_status_state({"status": "idle"}), "idle")

    def test_wait_done_retries_when_hc_get_returns_nested_working_dict(self):
        count_file = self.tmp / "get_count.txt"
        count_file.write_text("0", encoding="utf-8")
        mock_hc = self.tmp / "nested_status_hc"
        write_executable(
            mock_hc,
            f"""#!/usr/bin/env python3
import json, sys
from pathlib import Path
log = Path({str(self.log_file)!r})
cnt_path = Path({str(count_file)!r})
args = sys.argv[1:]
with log.open("a", encoding="utf-8") as f:
    f.write(json.dumps(args) + "\\n")
if args and args[0] == "wait":
    print("timeout")
elif args and args[0] == "get":
    c = int(cnt_path.read_text(encoding="utf-8")) + 1
    cnt_path.write_text(str(c), encoding="utf-8")
    if c == 1:
        print(json.dumps({{"state": "live", "status": {{"app": "grok", "msg": "Thinking", "state": "working"}}}}))
    else:
        print(json.dumps({{"state": "live", "status": {{"app": "grok", "state": "idle"}}}}))
sys.exit(0)
""",
        )
        client = run_unit.HerdrClient(str(mock_hc), self.repo)
        res = client.wait_done(["w1"])
        waits = [c for c in self.hc_calls() if c and c[0] == "wait"]
        self.assertEqual(len(waits), 2, waits)
        self.assertEqual(run_unit.hc_status_state(res["w1"]), "idle")

    def test_wait_done_waits_through_transient_signing_in_blocked(self):
        count_file = self.tmp / "signin_get_count.txt"
        count_file.write_text("0", encoding="utf-8")
        mock_hc = self.tmp / "signin_hc"
        write_executable(
            mock_hc,
            f"""#!/usr/bin/env python3
import json, sys
from pathlib import Path
log = Path({str(self.log_file)!r})
cnt_path = Path({str(count_file)!r})
args = sys.argv[1:]
with log.open("a", encoding="utf-8") as f:
    f.write(json.dumps(args) + "\\n")
if args and args[0] == "wait":
    print("done")
elif args and args[0] == "read":
    print("Welcome to the Antigravity CLI.\\nSigning in...")
elif args and args[0] == "get":
    c = int(cnt_path.read_text(encoding="utf-8")) + 1
    cnt_path.write_text(str(c), encoding="utf-8")
    if c == 1:
        print(json.dumps({{"state": "live", "status": {{"app": "agy", "state": "blocked"}}}}))
    else:
        print(json.dumps({{"state": "live", "status": {{"app": "agy", "state": "idle"}}}}))
sys.exit(0)
""",
        )
        client = run_unit.HerdrClient(str(mock_hc), self.repo, signin_poll_sec=0.0)
        res = client.wait_done(["w1"])
        waits = [c for c in self.hc_calls() if c and c[0] == "wait"]
        self.assertEqual(len(waits), 2, waits)
        self.assertEqual(run_unit.hc_status_state(res["w1"]), "idle")

    def test_wait_done_stops_immediately_on_non_signin_blocked(self):
        mock_hc = self.tmp / "quota_blocked_hc"
        write_executable(
            mock_hc,
            f"""#!/usr/bin/env python3
import json, sys
from pathlib import Path
log = Path({str(self.log_file)!r})
args = sys.argv[1:]
with log.open("a", encoding="utf-8") as f:
    f.write(json.dumps(args) + "\\n")
if args and args[0] == "wait":
    print("done")
elif args and args[0] == "read":
    print("Quota limit reached (Google AI Pro)")
elif args and args[0] == "get":
    print(json.dumps({{"state": "live", "status": {{"app": "agy", "state": "blocked"}}}}))
sys.exit(0)
""",
        )
        client = run_unit.HerdrClient(str(mock_hc), self.repo, signin_poll_sec=0.0)
        res = client.wait_done(["w1"])
        waits = [c for c in self.hc_calls() if c and c[0] == "wait"]
        self.assertEqual(len(waits), 1, waits)
        self.assertEqual(run_unit.hc_status_state(res["w1"]), "blocked")

    def test_wait_done_waits_through_measured_mcode_permission_prompt_past_signin_cap(self):
        # Measured live mcode permission dialog text from Batch 2 (ref_oracle.py --list-ops)
        perm_screen = (
            "  Approval required                                               Bash\n"
            "  Run this command?\n"
            "    $ cd /Users/ibrahim/NSCAD_WIKI && python3 scripts/ref_oracle.py --list-ops\n"
            "    Why: Needs confirmation: permission classifier unavailable\n"
            "  > 1 Allow for this conversation    Ask again in a new conversation\n"
            "    2 Always allow matching actions  Review the saved scope next\n"
            "    3 Deny and guide MCode           Add guidance for MCode\n"
        )
        self.assertTrue(run_unit.is_permission_prompt_screen(perm_screen))
        self.assertFalse(run_unit.is_permission_prompt_screen("Quota limit reached (42212)"))
        self.assertFalse(run_unit.is_permission_prompt_screen("Unknown error screen"))

        count_file = self.tmp / "perm_count.txt"
        count_file.write_text("0", encoding="utf-8")
        mock_hc = self.tmp / "perm_wait_hc"
        write_executable(
            mock_hc,
            f"""#!/usr/bin/env python3
import json, sys
from pathlib import Path
log = Path({str(self.log_file)!r})
cnt_path = Path({str(count_file)!r})
args = sys.argv[1:]
with log.open("a", encoding="utf-8") as f:
    f.write(json.dumps(args) + "\\n")
if args and args[0] == "wait":
    print("done")
elif args and args[0] == "read":
    print({perm_screen!r})
elif args and args[0] == "get":
    c = int(cnt_path.read_text(encoding="utf-8")) + 1
    cnt_path.write_text(str(c), encoding="utf-8")
    # Stay blocked for 5 polls (strictly more than max_signin_retries=2), then finish idle
    if c <= 5:
        print(json.dumps({{"state": "live", "status": {{"app": "mcode", "state": "blocked"}}}}))
    else:
        print(json.dumps({{"state": "live", "status": {{"app": "mcode", "state": "idle"}}}}))
sys.exit(0)
""",
        )
        client = run_unit.HerdrClient(
            str(mock_hc),
            self.repo,
            signin_poll_sec=0.0,
            max_signin_retries=2,
            permission_poll_sec=0.0,
        )
        res = client.wait_done(["w1"], templates={"w1": "nscad-plan-inceleyici"})
        waits = [c for c in self.hc_calls() if c and c[0] == "wait"]
        self.assertEqual(len(waits), 6, waits)
        self.assertEqual(run_unit.hc_status_state(res["w1"]), "idle")

    def test_wait_done_stops_immediately_on_unknown_blocked_and_quota(self):
        for label, screen_text in (
            ("unknown", "Worker blocked on unknown dialog."),
            ("quota", "Error: Usage limit reached.\nCode: 42212"),
        ):
            with self.subTest(case=label):
                self.log_file.write_text("", encoding="utf-8")
                mock_hc = self.tmp / f"blocked_{label}_hc"
                write_executable(
                    mock_hc,
                    f"""#!/usr/bin/env python3
import json, sys
from pathlib import Path
log = Path({str(self.log_file)!r})
args = sys.argv[1:]
with log.open("a", encoding="utf-8") as f:
    f.write(json.dumps(args) + "\\n")
if args and args[0] == "wait":
    print("done")
elif args and args[0] == "read":
    print({screen_text!r})
elif args and args[0] == "get":
    print(json.dumps({{"state": "live", "status": {{"app": "mcode", "state": "blocked"}}}}))
sys.exit(0)
""",
                )
                client = run_unit.HerdrClient(
                    str(mock_hc),
                    self.repo,
                    signin_poll_sec=0.0,
                    max_signin_retries=2,
                    permission_poll_sec=0.0,
                )
                res = client.wait_done(["w1"], templates={"w1": "nscad-plan-inceleyici"})
                waits = [c for c in self.hc_calls() if c and c[0] == "wait"]
                self.assertEqual(len(waits), 1, waits)
                self.assertEqual(run_unit.hc_status_state(res["w1"]), "blocked")

    def test_p3_plan_reuses_verified_existing_plan_when_review_missing(self):
        write_executable(
            self.repo / "scripts" / "plan_batches.py",
            "#!/usr/bin/env python3\n"
            "import sys\n"
            "if '--next' in sys.argv:\n"
            "    print('Next batch: ACT-DEMO-001')\n"
            "    print('Remaining APPROVED: 1')\n"
            "else:\n"
            "    print('Batch 1: ACT-DEMO-001')\n",
        )
        write_executable(
            self.repo / "scripts" / "unit_backlog.py",
            "#!/usr/bin/env python3\nprint('Next free ACT id for card mod-demo: ACT-DEMO-002')\n",
        )
        write_executable(
            self.repo / "scripts" / "evidence_check.py",
            "#!/usr/bin/env python3\nimport sys\nprint('Problems: 0')\nsys.exit(0)\n",
        )
        plan_dir = self.tmp / "plan-demo-resume"
        plan_dir.mkdir()
        pfile = plan_dir / "plan-v1.md"
        raw = b"# plan v1\n"
        pfile.write_bytes(raw)
        digest = hashlib.sha256(raw).hexdigest()
        rfile = plan_dir / "plan-review-v1.md"

        review_hc = self.tmp / "review_pass_hc"
        write_executable(
            review_hc,
            f"""#!/usr/bin/env python3
import json, sys
from pathlib import Path
log = Path({str(self.log_file)!r})
args = sys.argv[1:]
with log.open("a", encoding="utf-8") as f:
    f.write(json.dumps(args) + "\\n")
if args and args[0] == "run":
    if "inc-demo-b1" in args:
        Path({str(rfile)!r}).write_text(
            "VERDICT: PASS\\nPLAN-FILE: plan-v1.md\\nPLAN-SHA256: {digest}\\n",
            encoding="utf-8",
        )
    print("ok")
elif args and args[0] == "get":
    print(json.dumps({{"state": "live", "status": {{"app": "agy", "state": "idle"}}, "first_message": {{"sent": True}}}}))
elif args and args[0] == "wait":
    print("done")
elif args and args[0] in ("read", "kill", "rm"):
    print("ok")
sys.exit(0)
""",
        )

        args = argparse.Namespace(
            unit="demo",
            batch=1,
            root=str(self.repo),
            hc_bin=str(review_hc),
            herdr_app_bin="/nonexistent/herdr-app",
            space=None,
            hidden=True,
            launch_tab=False,
            state_dir=str(self.state_dir),
            dry_run=False,
            approve_gate1=False,
            decisions_file=None,
            ctest=None,
            kernel_tests=None,
        )
        orch = run_unit.Orchestrator(args)
        orch.plan_dir = plan_dir
        orch.step_p3_plan()
        runs = [c for c in self.hc_calls() if c and c[0] == "run"]
        self.assertEqual(len(runs), 1, runs)
        self.assertIn("inc-demo-b1", runs[0])
        self.assertEqual(orch.state.batch_dict(1)["approved_plan"], "plan-v1.md")

    def test_p3_plan_reuses_verified_revise_round1_and_runs_round2(self):
        write_executable(
            self.repo / "scripts" / "plan_batches.py",
            "#!/usr/bin/env python3\n"
            "import sys\n"
            "if '--next' in sys.argv:\n"
            "    print('Next batch: ACT-DEMO-001')\n"
            "    print('Remaining APPROVED: 1')\n"
            "else:\n"
            "    print('Batch 1: ACT-DEMO-001')\n",
        )
        write_executable(
            self.repo / "scripts" / "unit_backlog.py",
            "#!/usr/bin/env python3\nprint('Next free ACT id for card mod-demo: ACT-DEMO-002')\n",
        )
        write_executable(
            self.repo / "scripts" / "evidence_check.py",
            "#!/usr/bin/env python3\nimport sys\nprint('Problems: 0')\nsys.exit(0)\n",
        )
        plan_dir = self.tmp / "plan-demo-round2"
        plan_dir.mkdir()
        p1 = plan_dir / "plan-v1.md"
        r1 = plan_dir / "plan-review-v1.md"
        p1_raw = b"# plan v1\n"
        p1.write_bytes(p1_raw)
        p1_sha = hashlib.sha256(p1_raw).hexdigest()
        r1.write_text(
            f"VERDICT: REVISE\nPLAN-FILE: plan-v1.md\nPLAN-SHA256: {p1_sha}\n",
            encoding="utf-8",
        )

        p2 = plan_dir / "plan-v2.md"
        r2 = plan_dir / "plan-review-v2.md"
        p2_raw = b"# plan v2\n"
        p2_sha = hashlib.sha256(p2_raw).hexdigest()

        r2_hc = self.tmp / "round2_hc"
        write_executable(
            r2_hc,
            f"""#!/usr/bin/env python3
import json, sys
from pathlib import Path
log = Path({str(self.log_file)!r})
args = sys.argv[1:]
with log.open("a", encoding="utf-8") as f:
    f.write(json.dumps(args) + "\\n")
if args and args[0] == "run":
    if "pln-demo-b1-r2" in args:
        Path({str(p2)!r}).write_bytes({p2_raw!r})
    elif "inc-demo-b1-r2" in args:
        Path({str(r2)!r}).write_text(
            "VERDICT: PASS\\nPLAN-FILE: plan-v2.md\\nPLAN-SHA256: {p2_sha}\\n",
            encoding="utf-8",
        )
    print("ok")
elif args and args[0] == "get":
    print(json.dumps({{"state": "live", "status": {{"app": "grok", "state": "idle"}}, "first_message": {{"sent": True}}}}))
elif args and args[0] == "wait":
    print("done")
elif args and args[0] in ("read", "kill", "rm"):
    print("ok")
sys.exit(0)
""",
        )

        args = argparse.Namespace(
            unit="demo",
            batch=1,
            root=str(self.repo),
            hc_bin=str(r2_hc),
            herdr_app_bin="/nonexistent/herdr-app",
            space=None,
            hidden=True,
            launch_tab=False,
            state_dir=str(self.state_dir),
            dry_run=False,
            approve_gate1=False,
            decisions_file=None,
            ctest=None,
            kernel_tests=None,
        )
        orch = run_unit.Orchestrator(args)
        orch.plan_dir = plan_dir
        orch.step_p3_plan()
        runs = [c for c in self.hc_calls() if c and c[0] == "run"]
        self.assertEqual(len(runs), 2, runs)
        self.assertIn("pln-demo-b1-r2", runs[0])
        self.assertIn("inc-demo-b1-r2", runs[1])
        self.assertEqual(orch.state.batch_dict(1)["approved_plan"], "plan-v2.md")

    def test_p12_archive_no_decisions_continues_and_undecided_raises_human_stop(self):
        args = argparse.Namespace(
            unit="demo", batch=1, root=str(self.repo), hc_bin=str(self.mock_hc),
            herdr_app_bin="/nonexistent/herdr-app", space=None, hidden=True,
            launch_tab=False, state_dir=str(self.state_dir), dry_run=False,
            approve_gate1=False, decisions_file=None, ctest=None, kernel_tests=None,
        )
        orch = run_unit.Orchestrator(args)
        calls = []
        orch._nscad_head = lambda: "abc1234"
        def fake_py(script, *extra, timeout=None):
            calls.append((script, extra))
            return 0, "ok"
        orch._py = fake_py
        orch.step_p12_archive()
        self.assertEqual([c[0] for c in calls], ["archive_audit.py", "archive_audit.py", "lint_wiki.py"])
        def fake_py_undecided(script, *extra, timeout=None):
            return 2, "Refused: in-unit DESIGN_DECISION without a decision: ACT-DEMO-001"
        orch._py = fake_py_undecided
        with self.assertRaises(run_unit.HumanStop) as ctx:
            orch.step_p12_archive()
        self.assertIn("ACT-DEMO-001", str(ctx.exception))

    def test_safe_worker_name_respects_32_char_limit_and_stays_unique(self):
        short = "pln-demo-b1-r2"
        self.assertEqual(run_unit.safe_worker_name(short), short)
        n1 = run_unit.safe_worker_name("p1-probe-matrix-ga-angle-clip-offset-b1")
        n2 = run_unit.safe_worker_name("p1-probe-matrix-ga-angle-clip-offset-b2")
        self.assertLessEqual(len(n1), 29)
        self.assertLessEqual(len(n2), 29)
        self.assertNotEqual(n1, n2)
        self.assertLessEqual(len(run_unit.fallback_worker_name(n1)), 32)
        self.assertRegex(n1, run_unit.UNIT_NAME_RE)

    def test_p1_web_reuses_verified_research_and_reruns_partial(self):
        args = argparse.Namespace(
            unit="demo",
            batch=1,
            from_step="p1-web",
            to_step="p1-web",
            root=str(self.repo),
            hc_bin=str(self.mock_hc),
            herdr_app_bin="/nonexistent/herdr-app",
            space=None,
            hidden=True,
            launch_tab=False,
            state_dir=str(self.state_dir),
            dry_run=False,
            approve_gate1=False,
            decisions_file=None,
            ctest=None,
            kernel_tests=None,
        )
        orch = run_unit.Orchestrator(args)
        orch.audit_dir = self.tmp / "audit-web-resume"
        orch.audit_dir.mkdir(parents=True)
        res = orch.audit_dir / "research.md"
        res.write_text(
            "# External Research Report - Unit demo\n\n"
            "Access date: 2026-12-20.\n"
            "Source: https://example.org/cad/docs\n"
            '> "Signed area returns positive for CCW polygons."\n'
            + ("Additional verified notes for CAD kernels.\n" * 4),
            encoding="utf-8",
        )
        self.assertTrue(run_unit.is_verified_research(res))
        orch.step_p1_web()
        runs = [c for c in self.hc_calls() if c and c[0] == "run"]
        self.assertEqual(runs, [])

        # Partial/truncated research.md must NOT be reused
        res.write_text("# Partial\n", encoding="utf-8")
        self.assertFalse(run_unit.is_verified_research(res))

    def test_p1_wave_reuses_gate_verified_pass_and_reruns_failed_pass(self):
        (self.repo / "packs" / "nscad").mkdir(parents=True, exist_ok=True)
        (self.repo / "packs" / "nscad" / "pack.json").write_text(
            json.dumps({"paths": {"passes": "packs/nscad/passes.json"}}),
            encoding="utf-8",
        )
        (self.repo / "packs" / "nscad" / "passes.json").write_text(
            json.dumps([
                {"id": "helpers", "wave": 1, "template": "nscad-pass-helpers", "batched": False},
            ]),
            encoding="utf-8",
        )
        write_executable(
            self.repo / "scripts" / "gate_phase.py",
            "#!/usr/bin/env python3\nimport sys\n"
            "from pathlib import Path\n"
            "marker = Path(sys.argv[0]).parent / 'gate_ok.flag'\n"
            "sys.exit(0 if marker.is_file() else 1)\n",
        )
        args = argparse.Namespace(
            unit="demo",
            batch=1,
            from_step="p1-wave1",
            to_step="p1-wave1",
            root=str(self.repo),
            hc_bin=str(self.mock_hc),
            herdr_app_bin="/nonexistent/herdr-app",
            space=None,
            hidden=True,
            launch_tab=False,
            state_dir=str(self.state_dir),
            dry_run=False,
            approve_gate1=False,
            decisions_file=None,
            ctest=None,
            kernel_tests=None,
        )
        orch = run_unit.Orchestrator(args)
        orch.audit_dir = self.tmp / "audit-wave-resume"
        rep = orch.audit_dir / "passes" / "helpers" / "report.md"
        rep.parent.mkdir(parents=True)
        rep.write_text("- checked\n", encoding="utf-8")
        (self.repo / "scripts" / "gate_ok.flag").write_text("ok\n", encoding="utf-8")
        orch.step_p1_wave1()
        runs = [c for c in self.hc_calls() if c and c[0] == "run"]
        self.assertEqual(runs, [])

    def test_p3_plan_v2_prep_prereview_dryrun_fix_loop_and_freeze(self):
        write_executable(
            self.repo / "scripts" / "plan_batches.py",
            "#!/usr/bin/env python3\n"
            "import sys\n"
            "if '--next' in sys.argv:\n"
            "    print('Next batch: ACT-DEMO-001')\n"
            "    print('Remaining APPROVED: 1')\n"
            "else:\n"
            "    print('Batch 1: ACT-DEMO-001')\n",
        )
        write_executable(
            self.repo / "scripts" / "unit_backlog.py",
            "#!/usr/bin/env python3\nprint('Next free ACT id for card mod-demo: ACT-DEMO-002')\n",
        )
        write_executable(
            self.repo / "scripts" / "evidence_check.py",
            "#!/usr/bin/env python3\nimport sys\nprint('Problems: 0')\nsys.exit(0)\n",
        )
        prep_argv_log = self.tmp / "prep_argv.jsonl"
        write_executable(
            self.repo / "scripts" / "plan_prep.py",
            "#!/usr/bin/env python3\n"
            "import json, sys\n"
            "from pathlib import Path\n"
            f"with Path({str(prep_argv_log)!r}).open('a', encoding='utf-8') as f:\n"
            "    f.write(json.dumps(sys.argv[1:]) + '\\n')\n"
            "out = Path(sys.argv[sys.argv.index('--out-dir') + 1])\n"
            "out.mkdir(parents=True, exist_ok=True)\n"
            "if '--freeze' in sys.argv:\n"
            "    (out / 'plan-prep-frozen.json').write_text(json.dumps({'schema': 'plan-prep-frozen-v1'}), encoding='utf-8')\n"
            "    (out / 'plan-prep-frozen.md').write_text('# frozen\\n', encoding='utf-8')\n"
            "    print('plan_prep_freeze: ok')\n"
            "else:\n"
            "    (out / 'plan-prep.json').write_text(json.dumps({'schema': 'plan-prep-v1'}), encoding='utf-8')\n"
            "    (out / 'plan-prep.md').write_text('# prep\\n', encoding='utf-8')\n"
            "    if '--draft-dir' in sys.argv:\n"
            "        dd = Path(sys.argv[sys.argv.index('--draft-dir') + 1])\n"
            "        dd.mkdir(parents=True, exist_ok=True)\n"
            "        (dd / 'verdicts-draft.json').write_text(json.dumps({'schema': 'plan-verdicts-v1', 'entries': []}), encoding='utf-8')\n"
            "        (dd / 'plan-skeleton.md').write_text('# skeleton\\n', encoding='utf-8')\n"
            "    print('plan_prep: ok')\n",
        )
        dry_count = self.tmp / "dry_count.txt"
        write_executable(
            self.repo / "scripts" / "run_plan_dryrun.py",
            f"#!/usr/bin/env python3\n"
            f"import sys\nfrom pathlib import Path\n"
            f"cpath = Path({str(dry_count)!r})\n"
            f"n = int(cpath.read_text()) + 1 if cpath.exists() else 1\n"
            f"cpath.write_text(str(n))\n"
            f"if n == 1:\n"
            f"    print('dryrun fail: syntax error')\n"
            f"    sys.exit(4)\n"
            f"print('verdict: PASS')\nsys.exit(0)\n",
        )
        plan_dir = self.tmp / "plan-demo-v2-loop"
        plan_dir.mkdir()
        p1 = plan_dir / "plan-v1.md"
        r1 = plan_dir / "plan-review-v1.md"
        rf1 = plan_dir / "review-fixes-v1.json"
        p2 = plan_dir / "plan-v2.md"
        r2 = plan_dir / "plan-review-v2.md"
        p1_txt = "# plan v1\n\n- **Plan Format:** `plan-v2-schema`\n"
        p2_txt = "# plan v2\n\n- **Plan Format:** `plan-v2-schema`\n"
        p1_sha = hashlib.sha256(p1_txt.encode("utf-8")).hexdigest()
        p2_sha = hashlib.sha256(p2_txt.encode("utf-8")).hexdigest()
        rf1_txt = json.dumps({
            "schema": "plan-review-fixes-v1",
            "review_file": "plan-review-v1.md",
            "plan_file": "plan-v1.md",
            "fixes": [{
                "id": "F1",
                "kind": "plan_text",
                "target": {"section": "Q2"},
                "required_action": "Add citation.",
                "required_citations": ["nscad/src/demo.cpp:1"],
            }],
        }) + "\n"

        v2_hc = self.tmp / "v2_loop_hc"
        write_executable(
            v2_hc,
            f"""#!/usr/bin/env python3
import json, sys
from pathlib import Path
log = Path({str(self.log_file)!r})
args = sys.argv[1:]
with log.open("a", encoding="utf-8") as f:
    f.write(json.dumps(args) + "\\n")
if args and args[0] == "run":
    joined = " ".join(args)
    if "pln-demo-b1-f1" in joined or ("pln-demo-b1 " in joined and "r2" not in joined):
        Path({str(p1)!r}).write_text({p1_txt!r}, encoding="utf-8")
    elif "inc-demo-b1 " in joined and "r2" not in joined:
        Path({str(r1)!r}).write_text(
            "VERDICT: REVISE\\nPLAN-FILE: plan-v1.md\\nPLAN-SHA256: {p1_sha}\\n",
            encoding="utf-8",
        )
        Path({str(rf1)!r}).write_text({rf1_txt!r}, encoding="utf-8")
    elif "pln-demo-b1-r2" in joined:
        Path({str(p2)!r}).write_text({p2_txt!r}, encoding="utf-8")
    elif "inc-demo-b1-r2" in joined:
        Path({str(r2)!r}).write_text(
            "VERDICT: PASS\\nPLAN-FILE: plan-v2.md\\nPLAN-SHA256: {p2_sha}\\n",
            encoding="utf-8",
        )
    print("ok")
elif args and args[0] == "get":
    print(json.dumps({{"state": "live", "status": {{"app": "grok", "state": "idle"}}, "first_message": {{"sent": True}}}}))
elif args and args[0] == "wait":
    print("done")
elif args and args[0] in ("read", "kill", "rm"):
    print("ok")
sys.exit(0)
""",
        )

        args = argparse.Namespace(
            unit="demo", batch=1, root=str(self.repo), hc_bin=str(v2_hc),
            herdr_app_bin="/nonexistent/herdr-app", space=None, hidden=True,
            launch_tab=False, state_dir=str(self.state_dir), dry_run=False,
            approve_gate1=False, decisions_file=None, ctest=None, kernel_tests=None,
        )
        scratch_root = self.tmp / "scratch"
        pln_scratch = scratch_root / "demo-1-pln"
        rev_scratch = scratch_root / "demo-1-rev"
        v2_hc.write_text(
            v2_hc.read_text(encoding="utf-8").replace(
                "if args and args[0] == \"run\":\n    joined = \" \".join(args)\n",
                "if args and args[0] == \"run\":\n    joined = \" \".join(args)\n"
                f"    if 'pln-' in joined:\n"
                f"        Path({str(pln_scratch)!r}).mkdir(parents=True, exist_ok=True)\n"
                f"        (Path({str(pln_scratch)!r}) / 'tmp.cpp').write_text('int main(){{}}\\n', encoding='utf-8')\n"
                f"    if 'inc-' in joined:\n"
                f"        Path({str(rev_scratch)!r}).mkdir(parents=True, exist_ok=True)\n"
                f"        (Path({str(rev_scratch)!r}) / 'tmp.cpp').write_text('int main(){{}}\\n', encoding='utf-8')\n",
            ),
            encoding="utf-8",
        )
        orch = run_unit.Orchestrator(args)
        orch.plan_dir = plan_dir
        orch.scratch_root = scratch_root
        orch.step_p3_plan()
        self.assertTrue((plan_dir / "plan-prep.json").is_file())
        self.assertTrue((plan_dir / "plan-prep-frozen.json").is_file())
        prep_calls = [
            json.loads(ln)
            for ln in prep_argv_log.read_text(encoding="utf-8").splitlines()
            if ln.strip()
        ]
        self.assertGreaterEqual(len(prep_calls), 4, prep_calls)
        self.assertIn("--draft-dir", prep_calls[0])
        self.assertEqual(
            prep_calls[0][prep_calls[0].index("--draft-dir") + 1],
            str(pln_scratch),
        )
        self.assertTrue(any("--freeze" in c for c in prep_calls), prep_calls)
        q5_scans = [c for c in prep_calls if "--q5-scan" in c]
        self.assertTrue(any("plan-v1.md" in " ".join(c) for c in q5_scans), prep_calls)
        self.assertTrue(any("plan-v2.md" in " ".join(c) for c in q5_scans), prep_calls)
        runs = [" ".join(c) for c in self.hc_calls() if c and c[0] == "run"]
        # planner v1 -> fix attempt 1 -> reviewer v1 (REVISE) -> freeze -> planner v2 -> reviewer v2 (PASS)
        self.assertEqual(len(runs), 5, runs)
        self.assertIn("pln-demo-b1 ", runs[0])
        self.assertIn("nscad-planlayici ", runs[0])
        self.assertNotIn("Read /Users/ibrahim/NSCAD_WIKI/lessons.md in full", runs[0])
        self.assertIn("plan-prep.md", runs[0])
        self.assertIn("plan-skeleton.md", runs[0])
        self.assertIn("verdicts-draft.json", runs[0])
        self.assertIn("pln-demo-b1-f1", runs[1])
        self.assertIn("nscad-planlayici-fix", runs[1])
        self.assertIn("plan-v1.dryrun.txt", runs[1])
        self.assertNotIn("Read AGENTS.md Section 9 in full", runs[1])
        self.assertNotIn("Read lessons.md in full", runs[1])
        self.assertIn("Do not call hc send", runs[1])
        for cmd in runs:
            self.assertNotIn("Report with hc send", cmd)
            self.assertIn("Do not call hc send", cmd)
        self.assertIn("inc-demo-b1 ", runs[2])
        self.assertIn("--plan", runs[2])
        self.assertIn("measured_from", runs[2])
        self.assertIn("## Batch Verdict Item Texts", runs[2])
        self.assertIn("Do not run evidence_check.py --kind review", runs[2])
        self.assertIn("pln-demo-b1-r2", runs[3])
        self.assertIn("nscad-planlayici-rev", runs[3])
        self.assertNotIn("Read AGENTS.md Section 9 in full", runs[3])
        self.assertNotIn("Read lessons.md in full", runs[3])
        self.assertIn("inc-demo-b1-r2", runs[4])
        self.assertFalse(pln_scratch.exists())
        self.assertFalse(rev_scratch.exists())
        self.assertEqual(orch.state.batch_dict(1)["approved_plan"], "plan-v2.md")
        self.assertEqual(orch.state.batch_dict(1)["dryrun_attempts"], {"v1": 2, "v2": 1})

    def test_p3_plan_v2_dryrun_cap_stops_after_3_attempts_without_reviewer(self):
        write_executable(
            self.repo / "scripts" / "plan_batches.py",
            "#!/usr/bin/env python3\n"
            "import sys\n"
            "if '--next' in sys.argv:\n"
            "    print('Next batch: ACT-DEMO-001')\n"
            "    print('Remaining APPROVED: 1')\n"
            "else:\n"
            "    print('Batch 1: ACT-DEMO-001')\n",
        )
        write_executable(
            self.repo / "scripts" / "unit_backlog.py",
            "#!/usr/bin/env python3\nprint('Next free ACT id for card mod-demo: ACT-DEMO-002')\n",
        )
        write_executable(
            self.repo / "scripts" / "evidence_check.py",
            "#!/usr/bin/env python3\nimport sys\nprint('Problems: 0')\nsys.exit(0)\n",
        )
        write_executable(
            self.repo / "scripts" / "plan_prep.py",
            "#!/usr/bin/env python3\n"
            "import json, sys\nfrom pathlib import Path\n"
            "out = Path(sys.argv[sys.argv.index('--out-dir') + 1])\n"
            "out.mkdir(parents=True, exist_ok=True)\n"
            "(out / 'plan-prep.json').write_text(json.dumps({'schema': 'plan-prep-v1'}), encoding='utf-8')\n"
            "(out / 'plan-prep.md').write_text('# prep\\n', encoding='utf-8')\n",
        )
        write_executable(
            self.repo / "scripts" / "run_plan_dryrun.py",
            "#!/usr/bin/env python3\nimport sys\nprint('always fail')\nsys.exit(1)\n",
        )
        plan_dir = self.tmp / "plan-demo-cap"
        plan_dir.mkdir()
        p1 = plan_dir / "plan-v1.md"
        p1_txt = "# plan v1\n\n- **Plan Format:** `plan-v2-schema`\n"

        cap_hc = self.tmp / "cap_hc"
        write_executable(
            cap_hc,
            f"""#!/usr/bin/env python3
import json, sys
from pathlib import Path
log = Path({str(self.log_file)!r})
args = sys.argv[1:]
with log.open("a", encoding="utf-8") as f:
    f.write(json.dumps(args) + "\\n")
if args and args[0] == "run":
    Path({str(p1)!r}).write_text({p1_txt!r}, encoding="utf-8")
    print("ok")
elif args and args[0] == "get":
    print(json.dumps({{"state": "live", "status": {{"app": "grok", "state": "idle"}}, "first_message": {{"sent": True}}}}))
elif args and args[0] == "wait":
    print("done")
elif args and args[0] in ("read", "kill", "rm"):
    print("ok")
sys.exit(0)
""",
        )

        args = argparse.Namespace(
            unit="demo", batch=1, root=str(self.repo), hc_bin=str(cap_hc),
            herdr_app_bin="/nonexistent/herdr-app", space=None, hidden=True,
            launch_tab=False, state_dir=str(self.state_dir), dry_run=False,
            approve_gate1=False, decisions_file=None, ctest=None, kernel_tests=None,
        )
        orch = run_unit.Orchestrator(args)
        orch.plan_dir = plan_dir
        with self.assertRaises(run_unit.PipelineStop) as ctx:
            orch.step_p3_plan()
        self.assertIn("3 time(s)", str(ctx.exception))
        self.assertTrue(p1.is_file())
        runs = [" ".join(c) for c in self.hc_calls() if c and c[0] == "run"]
        # 1 initial planner + 2 fix turns, NO reviewer launched
        self.assertEqual(len(runs), 3, runs)
        self.assertFalse(any("inc-demo-b1" in r for r in runs), runs)
        self.assertEqual(orch.state.batch_dict(1)["dryrun_attempts"]["v1"], 3)

    def test_clean_version_dryrun_files_preserves_other_versions(self):
        plan_dir = self.tmp / "plan-dryclean"
        dry = plan_dir / "dryrun"
        dry.mkdir(parents=True)
        for name in (
            "plan-v1.dryrun.txt",
            "plan-v1.dryrun.json",
            "plan-v2.dryrun.txt",
            "plan-v2-2.dryrun.txt",
            "plan-v2.dryrun-O0.txt",
            "plan-v2.dryrun-O2.txt",
        ):
            (dry / name).write_text("x\n", encoding="utf-8")
        removed = run_unit.clean_version_dryrun_files(plan_dir, 2)
        self.assertEqual(
            removed,
            ["plan-v2-2.dryrun.txt", "plan-v2.dryrun-O0.txt", "plan-v2.dryrun-O2.txt", "plan-v2.dryrun.txt"],
        )
        self.assertTrue((dry / "plan-v1.dryrun.txt").is_file())
        self.assertTrue((dry / "plan-v1.dryrun.json").is_file())
        self.assertEqual(sorted(p.name for p in dry.iterdir()), ["plan-v1.dryrun.json", "plan-v1.dryrun.txt"])

        # Also verify _run_p3_prereview_gate cleans v2 stale dryrun files before invoking dryrun
        (dry / "plan-v2.dryrun.txt").write_text("stale\n", encoding="utf-8")
        (dry / "plan-v2-2.dryrun.txt").write_text("stale\n", encoding="utf-8")
        p2 = plan_dir / "plan-v2.md"
        p2.write_text("# plan v2\n\n- **Plan Format:** `plan-v2-schema`\n", encoding="utf-8")
        write_executable(
            self.repo / "scripts" / "evidence_check.py",
            "#!/usr/bin/env python3\nimport sys\nprint('Problems: 0')\nsys.exit(0)\n",
        )
        seen_before = self.tmp / "seen_dryrun_before.json"
        write_executable(
            self.repo / "scripts" / "run_plan_dryrun.py",
            f"#!/usr/bin/env python3\nimport json, sys\nfrom pathlib import Path\n"
            f"d = Path(sys.argv[sys.argv.index('--out-dir') + 1])\n"
            f"Path({str(seen_before)!r}).write_text(json.dumps(sorted(p.name for p in d.iterdir())), encoding='utf-8')\n"
            f"(d / 'plan-v2.dryrun.txt').write_text('fresh\\n', encoding='utf-8')\n"
            f"sys.exit(0)\n",
        )
        args = argparse.Namespace(
            unit="demo", batch=1, root=str(self.repo), hc_bin=str(self.mock_hc),
            herdr_app_bin="/nonexistent/herdr-app", space=None, hidden=True,
            launch_tab=False, state_dir=str(self.state_dir), dry_run=False,
            approve_gate1=False, decisions_file=None, ctest=None, kernel_tests=None,
        )
        orch = run_unit.Orchestrator(args)
        orch.plan_dir = plan_dir
        ok, msg = orch._run_p3_prereview_gate(p2, "abc1234", 2)
        self.assertTrue(ok, msg)
        self.assertEqual(
            json.loads(seen_before.read_text(encoding="utf-8")),
            ["plan-v1.dryrun.json", "plan-v1.dryrun.txt"],
        )
        self.assertTrue((dry / "plan-v2.dryrun.txt").is_file())
        self.assertFalse((dry / "plan-v2-2.dryrun.txt").exists())

    def test_p3_plan_v1_revise_rf_completion_v2_revise_v3_pass(self):
        write_executable(
            self.repo / "scripts" / "plan_batches.py",
            "#!/usr/bin/env python3\nimport sys\n"
            "if '--next' in sys.argv:\n    print('Next batch: ACT-DEMO-001')\n    print('Remaining APPROVED: 1')\n"
            "else:\n    print('Batch 1: ACT-DEMO-001')\n",
        )
        write_executable(
            self.repo / "scripts" / "unit_backlog.py",
            "#!/usr/bin/env python3\nprint('Next free ACT id for card mod-demo: ACT-DEMO-002')\n",
        )
        write_executable(
            self.repo / "scripts" / "evidence_check.py",
            "#!/usr/bin/env python3\nimport sys\nprint('Problems: 0')\nsys.exit(0)\n",
        )
        write_executable(
            self.repo / "scripts" / "plan_prep.py",
            "#!/usr/bin/env python3\nimport json, sys\nfrom pathlib import Path\n"
            "out = Path(sys.argv[sys.argv.index('--out-dir') + 1])\n"
            "out.mkdir(parents=True, exist_ok=True)\n"
            "if '--freeze' in sys.argv:\n"
            "    (out / 'plan-prep-frozen.json').write_text(json.dumps({'schema': 'plan-prep-frozen-v1'}), encoding='utf-8')\n"
            "    (out / 'plan-prep-frozen.md').write_text('# frozen\\n', encoding='utf-8')\n"
            "else:\n"
            "    (out / 'plan-prep.json').write_text(json.dumps({'schema': 'plan-prep-v1'}), encoding='utf-8')\n"
            "    (out / 'plan-prep.md').write_text('# prep\\n', encoding='utf-8')\n",
        )
        write_executable(
            self.repo / "scripts" / "run_plan_dryrun.py",
            "#!/usr/bin/env python3\nimport sys\nprint('verdict: PASS')\nsys.exit(0)\n",
        )
        plan_dir = self.tmp / "plan-demo-v3-pass"
        plan_dir.mkdir()
        p_txts = {v: f"# plan v{v}\n\n- **Plan Format:** `plan-v2-schema`\n" for v in (1, 2, 3)}
        p_shas = {v: hashlib.sha256(p_txts[v].encode("utf-8")).hexdigest() for v in (1, 2, 3)}
        rf1_txt = json.dumps({
            "schema": "plan-review-fixes-v1",
            "review_file": "plan-review-v1.md",
            "plan_file": "plan-v1.md",
            "fixes": [{"id": "F1", "kind": "plan_text", "target": {"section": "Q2"}, "required_action": "Fix citation.", "required_citations": ["nscad/src/demo.cpp:1"]}],
        }) + "\n"
        rf2_txt = json.dumps({
            "schema": "plan-review-fixes-v1",
            "review_file": "plan-review-v2.md",
            "plan_file": "plan-v2.md",
            "fixes": [{"id": "F1", "kind": "plan_text", "target": {"section": "Q2"}, "required_action": "Fix v2 note.", "forbidden_strings": ["bad_v2_phrase"]}],
        }) + "\n"

        hc_v3 = self.tmp / "v3_hc"
        write_executable(
            hc_v3,
            f"""#!/usr/bin/env python3
import json, sys
from pathlib import Path
log = Path({str(self.log_file)!r})
pd = Path({str(plan_dir)!r})
args = sys.argv[1:]
with log.open("a", encoding="utf-8") as f:
    f.write(json.dumps(args) + "\\n")
if args and args[0] == "run":
    joined = " ".join(args)
    if "pln-demo-b1 " in joined:
        (pd / "plan-v1.md").write_text({p_txts[1]!r}, encoding="utf-8")
    elif "inc-demo-b1 " in joined:
        # Intentionally omit review-fixes-v1.json on first try
        (pd / "plan-review-v1.md").write_text(
            "VERDICT: REVISE\\nPLAN-FILE: plan-v1.md\\nPLAN-SHA256: {p_shas[1]}\\n", encoding="utf-8"
        )
    elif "inc-demo-b1-rf1" in joined:
        (pd / "review-fixes-v1.json").write_text({rf1_txt!r}, encoding="utf-8")
    elif "pln-demo-b1-r2" in joined:
        (pd / "plan-v2.md").write_text({p_txts[2]!r}, encoding="utf-8")
    elif "inc-demo-b1-r2" in joined:
        (pd / "plan-review-v2.md").write_text(
            "VERDICT: REVISE\\nPLAN-FILE: plan-v2.md\\nPLAN-SHA256: {p_shas[2]}\\n", encoding="utf-8"
        )
        (pd / "review-fixes-v2.json").write_text({rf2_txt!r}, encoding="utf-8")
    elif "pln-demo-b1-r3" in joined:
        (pd / "plan-v3.md").write_text({p_txts[3]!r}, encoding="utf-8")
    elif "inc-demo-b1-r3" in joined:
        (pd / "plan-review-v3.md").write_text(
            "VERDICT: PASS\\nPLAN-FILE: plan-v3.md\\nPLAN-SHA256: {p_shas[3]}\\n", encoding="utf-8"
        )
    print("ok")
elif args and args[0] == "get":
    print(json.dumps({{"state": "live", "status": {{"app": "grok", "state": "idle"}}, "first_message": {{"sent": True}}}}))
elif args and args[0] == "wait":
    print("done")
elif args and args[0] in ("read", "kill", "rm"):
    print("ok")
sys.exit(0)
""",
        )

        scratch_root = self.tmp / "scratch-v3"
        rev_scratch = scratch_root / "demo-1-rev"
        hc_v3.write_text(
            hc_v3.read_text(encoding="utf-8").replace(
                "    elif \"inc-demo-b1-rf1\" in joined:\n",
                "    elif \"inc-demo-b1-rf1\" in joined:\n"
                f"        Path({str(rev_scratch)!r}).mkdir(parents=True, exist_ok=True)\n"
                f"        (Path({str(rev_scratch)!r}) / 'rf.tmp').write_text('x\\n', encoding='utf-8')\n",
            ),
            encoding="utf-8",
        )
        args = argparse.Namespace(
            unit="demo", batch=1, root=str(self.repo), hc_bin=str(hc_v3),
            herdr_app_bin="/nonexistent/herdr-app", space=None, hidden=True,
            launch_tab=False, state_dir=str(self.state_dir), dry_run=False,
            approve_gate1=False, decisions_file=None, ctest=None, kernel_tests=None,
        )
        orch = run_unit.Orchestrator(args)
        orch.plan_dir = plan_dir
        orch.scratch_root = scratch_root
        orch.step_p3_plan()
        self.assertEqual(orch.state.batch_dict(1)["approved_plan"], "plan-v3.md")
        runs = [" ".join(c) for c in self.hc_calls() if c and c[0] == "run"]
        self.assertEqual(len(runs), 7, runs)
        self.assertIn("inc-demo-b1-rf1", runs[2])
        self.assertIn("pln-demo-b1-r2", runs[3])
        self.assertIn("nscad-planlayici-rev", runs[3])
        self.assertIn("pln-demo-b1-r3", runs[5])
        self.assertIn("nscad-planlayici-rev", runs[5])
        self.assertIn("inc-demo-b1-r3", runs[6])
        self.assertFalse(rev_scratch.exists())

    def test_p3_blocked_worker_preserves_scratch_and_stops(self):
        write_executable(
            self.repo / "scripts" / "plan_batches.py",
            "#!/usr/bin/env python3\nimport sys\n"
            "if '--next' in sys.argv:\n    print('Next batch: ACT-DEMO-001')\n    print('Remaining APPROVED: 1')\n"
            "else:\n    print('Batch 1: ACT-DEMO-001')\n",
        )
        write_executable(
            self.repo / "scripts" / "unit_backlog.py",
            "#!/usr/bin/env python3\nprint('Next free ACT id for card mod-demo: ACT-DEMO-002')\n",
        )
        write_executable(
            self.repo / "scripts" / "plan_prep.py",
            "#!/usr/bin/env python3\nimport json, sys\nfrom pathlib import Path\n"
            "out = Path(sys.argv[sys.argv.index('--out-dir') + 1])\n"
            "out.mkdir(parents=True, exist_ok=True)\n"
            "(out / 'plan-prep.json').write_text(json.dumps({'schema': 'plan-prep-v1'}), encoding='utf-8')\n"
            "(out / 'plan-prep.md').write_text('# prep\\n', encoding='utf-8')\n",
        )
        scratch_root = self.tmp / "scratch-blk"
        pln_scratch = scratch_root / "demo-1-pln"
        pln_scratch.mkdir(parents=True, exist_ok=True)
        marker = pln_scratch / "keep.txt"
        marker.write_text("inspect me\n", encoding="utf-8")
        plan_dir = self.tmp / "plan-demo-blk"
        plan_dir.mkdir()
        hc_blk = self.tmp / "blk_hc"
        write_executable(
            hc_blk,
            """#!/usr/bin/env python3
import json, sys
args = sys.argv[1:]
if args and args[0] == "run":
    print("ok")
elif args and args[0] == "get":
    print(json.dumps({"state": "live", "status": {"app": "grok", "state": "blocked"}, "first_message": {"sent": True}}))
elif args and args[0] == "wait":
    print("done")
elif args and args[0] == "read":
    print("Approval required")
elif args and args[0] in ("kill", "rm"):
    print("ok")
sys.exit(0)
""",
        )
        args = argparse.Namespace(
            unit="demo", batch=1, root=str(self.repo), hc_bin=str(hc_blk),
            herdr_app_bin="/nonexistent/herdr-app", space=None, hidden=True,
            launch_tab=False, state_dir=str(self.state_dir), dry_run=False,
            approve_gate1=False, decisions_file=None, ctest=None, kernel_tests=None,
        )
        orch = run_unit.Orchestrator(args)
        orch.plan_dir = plan_dir
        orch.scratch_root = scratch_root
        with self.assertRaises(run_unit.PipelineStop):
            orch.step_p3_plan()
        self.assertTrue(marker.is_file())

    def test_p3_plan_missing_review_fixes_stops_after_completion_turn(self):
        write_executable(
            self.repo / "scripts" / "plan_batches.py",
            "#!/usr/bin/env python3\nimport sys\n"
            "if '--next' in sys.argv:\n    print('Next batch: ACT-DEMO-001')\n    print('Remaining APPROVED: 1')\n"
            "else:\n    print('Batch 1: ACT-DEMO-001')\n",
        )
        write_executable(
            self.repo / "scripts" / "unit_backlog.py",
            "#!/usr/bin/env python3\nprint('Next free ACT id for card mod-demo: ACT-DEMO-002')\n",
        )
        write_executable(
            self.repo / "scripts" / "evidence_check.py",
            "#!/usr/bin/env python3\nimport sys\nprint('Problems: 0')\nsys.exit(0)\n",
        )
        write_executable(
            self.repo / "scripts" / "plan_prep.py",
            "#!/usr/bin/env python3\nimport json, sys\nfrom pathlib import Path\n"
            "out = Path(sys.argv[sys.argv.index('--out-dir') + 1])\n"
            "out.mkdir(parents=True, exist_ok=True)\n"
            "(out / 'plan-prep.json').write_text(json.dumps({'schema': 'plan-prep-v1'}), encoding='utf-8')\n"
            "(out / 'plan-prep.md').write_text('# prep\\n', encoding='utf-8')\n",
        )
        write_executable(
            self.repo / "scripts" / "run_plan_dryrun.py",
            "#!/usr/bin/env python3\nimport sys\nprint('verdict: PASS')\nsys.exit(0)\n",
        )
        plan_dir = self.tmp / "plan-demo-rf-stop"
        plan_dir.mkdir()
        p1_txt = "# plan v1\n\n- **Plan Format:** `plan-v2-schema`\n"
        p1_sha = hashlib.sha256(p1_txt.encode("utf-8")).hexdigest()
        hc_rf_stop = self.tmp / "rf_stop_hc"
        write_executable(
            hc_rf_stop,
            f"""#!/usr/bin/env python3
import json, sys
from pathlib import Path
log = Path({str(self.log_file)!r})
pd = Path({str(plan_dir)!r})
args = sys.argv[1:]
with log.open("a", encoding="utf-8") as f:
    f.write(json.dumps(args) + "\\n")
if args and args[0] == "run":
    joined = " ".join(args)
    if "pln-demo-b1 " in joined:
        (pd / "plan-v1.md").write_text({p1_txt!r}, encoding="utf-8")
    elif "inc-demo-b1 " in joined:
        (pd / "plan-review-v1.md").write_text(
            "VERDICT: REVISE\\nPLAN-FILE: plan-v1.md\\nPLAN-SHA256: {p1_sha}\\n", encoding="utf-8"
        )
    # inc-demo-b1-rf1 still does not write review-fixes-v1.json
    print("ok")
elif args and args[0] == "get":
    print(json.dumps({{"state": "live", "status": {{"app": "grok", "state": "idle"}}, "first_message": {{"sent": True}}}}))
elif args and args[0] == "wait":
    print("done")
elif args and args[0] in ("read", "kill", "rm"):
    print("ok")
sys.exit(0)
""",
        )
        args = argparse.Namespace(
            unit="demo", batch=1, root=str(self.repo), hc_bin=str(hc_rf_stop),
            herdr_app_bin="/nonexistent/herdr-app", space=None, hidden=True,
            launch_tab=False, state_dir=str(self.state_dir), dry_run=False,
            approve_gate1=False, decisions_file=None, ctest=None, kernel_tests=None,
        )
        orch = run_unit.Orchestrator(args)
        orch.plan_dir = plan_dir
        with self.assertRaises(run_unit.PipelineStop) as ctx:
            orch.step_p3_plan()
        msg = str(ctx.exception)
        self.assertTrue("missing_output=True" in msg or "review-fixes-v1.json" in msg, msg)
        self.assertFalse((plan_dir / "plan-prep-frozen.json").exists())
        runs = [" ".join(c) for c in self.hc_calls() if c and c[0] == "run"]
        self.assertEqual(len(runs), 3, runs)
        self.assertIn("inc-demo-b1-rf1", runs[2])

    def test_wait_done_polling_detects_minimax_42212_and_usage_limit_with_quota_fallbacks(self):
        # nscad-planlayici stays outside QUOTA_FALLBACKS
        self.assertNotIn("nscad-planlayici", run_unit.QUOTA_FALLBACKS)
        self.assertIsNone(run_unit.detect_quota_error("nscad-planlayici", "Code: 42212"))
        self.assertEqual(
            run_unit.detect_quota_error("nscad-plan-inceleyici", "Usage limit reached"),
            "Usage limit reached",
        )

        def make_hc(label: str, screen_msg: str) -> Path:
            p = self.tmp / f"poll_hc_{label}"
            write_executable(
                p,
                f"""#!/usr/bin/env python3
import json, sys
from pathlib import Path
log = Path({str(self.log_file)!r})
args = sys.argv[1:]
with log.open("a", encoding="utf-8") as f:
    f.write(json.dumps(args) + "\\n")
if args and args[0] == "run":
    print("ok")
elif args and args[0] == "wait":
    print("timeout")
elif args and args[0] == "get":
    is_fb = any("-fb" in a for a in args)
    st = "idle" if is_fb else "working"
    print(json.dumps({{"state": "live", "status": {{"app": "mcode", "state": st}}, "first_message": {{"sent": True}}}}))
elif args and args[0] == "read":
    is_fb = any("-fb" in a for a in args)
    print("done" if is_fb else {screen_msg!r})
elif args and args[0] in ("kill", "rm"):
    print("ok")
sys.exit(0)
""",
            )
            return p

        # 1) nscad-plan-inceleyici hitting 42212 while state=working -> immediate grok-4.7 fallback
        hc1 = make_hc("42212", "Error: Usage limit reached.\nCode: 42212")
        args1 = argparse.Namespace(
            unit="demo", batch=1, root=str(self.repo), hc_bin=str(hc1),
            herdr_app_bin="/nonexistent/herdr-app", space=None, hidden=True,
            launch_tab=False, state_dir=str(self.state_dir), dry_run=False,
            approve_gate1=False, decisions_file=None, ctest=None, kernel_tests=None,
        )
        orch1 = run_unit.Orchestrator(args1)
        fb_name1 = orch1._run_worker_with_fallback("inc-demo-b1", "nscad-plan-inceleyici", "review")
        self.assertEqual(fb_name1, "inc-demo-b1-fb")
        fb_rec1 = orch1.state.data["fallbacks"][-1]
        self.assertEqual(fb_rec1["model"], "grok-4.7")

        # 2) nscad-dogrulayici hitting Usage limit reached while state=working -> composer-2.5 fallback
        hc2 = make_hc("limit", "Error: Usage limit reached.")
        args2 = argparse.Namespace(
            unit="demo", batch=1, root=str(self.repo), hc_bin=str(hc2),
            herdr_app_bin="/nonexistent/herdr-app", space=None, hidden=True,
            launch_tab=False, state_dir=str(self.state_dir), dry_run=False,
            approve_gate1=False, decisions_file=None, ctest=None, kernel_tests=None,
        )
        orch2 = run_unit.Orchestrator(args2)
        fb_name2 = orch2._run_worker_with_fallback("dog-demo", "nscad-dogrulayici", "verify")
        self.assertEqual(fb_name2, "dog-demo-fb")
        fb_rec2 = orch2.state.data["fallbacks"][-1]
        self.assertEqual(fb_rec2["model"], "composer-2.5")

    def test_quota_fallback_catches_late_42212_after_error(self):
        # Worker transitions to state=error while screen still shows Loading / 5h 25%,
        # then paints Usage limit reached / Code: 42212 on a later settle read -> fallback launches.
        read_count_file = self.tmp / "late_42212_reads.txt"
        read_count_file.write_text("0", encoding="utf-8")
        hc_path = self.tmp / "late_42212_hc"
        write_executable(
            hc_path,
            f"""#!/usr/bin/env python3
import json, sys
from pathlib import Path
log = Path({str(self.log_file)!r})
cnt_path = Path({str(read_count_file)!r})
args = sys.argv[1:]
with log.open("a", encoding="utf-8") as f:
    f.write(json.dumps(args) + "\\n")
if args and args[0] == "run":
    print("ok")
elif args and args[0] == "wait":
    print("done")
elif args and args[0] == "get":
    is_fb = any("-fb" in a for a in args)
    st = "idle" if is_fb else "error"
    print(json.dumps({{"state": "live", "status": {{"app": "mcode", "state": st}}, "first_message": {{"sent": True}}}}))
elif args and args[0] == "read":
    is_fb = any("-fb" in a for a in args)
    if is_fb:
        print("done")
    else:
        c = int(cnt_path.read_text(encoding="utf-8")) + 1
        cnt_path.write_text(str(c), encoding="utf-8")
        if c < 3:
            print("Loading 6min12s\\nM4 | 5h 25%")
        else:
            print("Error: Usage limit reached.\\nCode: 42212\\nM4 | 5h 0%")
elif args and args[0] in ("kill", "rm"):
    print("ok")
sys.exit(0)
""",
        )
        args = argparse.Namespace(
            unit="demo", batch=1, root=str(self.repo), hc_bin=str(hc_path),
            herdr_app_bin="/nonexistent/herdr-app", space=None, hidden=True,
            launch_tab=False, state_dir=str(self.state_dir), dry_run=False,
            approve_gate1=False, decisions_file=None, ctest=None, kernel_tests=None,
        )
        orch = run_unit.Orchestrator(args)
        orch.hc.quota_settle_poll_sec = 0.0
        orch.hc.quota_settle_polls = 5
        fb_name = orch._run_worker_with_fallback("inc-demo-b1", "nscad-plan-inceleyici", "review")
        self.assertEqual(fb_name, "inc-demo-b1-fb")
        self.assertEqual(orch.state.data["fallbacks"][-1]["model"], "grok-4.7")
        self.assertEqual(int(read_count_file.read_text(encoding="utf-8")), 3)

    def test_quota_fallback_stops_when_error_never_shows_quota_text(self):
        # Worker transitions to state=error and screen shows only 5h 0% (no 42212 or Usage limit reached)
        # across the entire settle window -> PipelineStop, no fallback launched.
        read_count_file = self.tmp / "non_quota_err_reads.txt"
        read_count_file.write_text("0", encoding="utf-8")
        hc_path = self.tmp / "non_quota_err_hc"
        write_executable(
            hc_path,
            f"""#!/usr/bin/env python3
import json, sys
from pathlib import Path
log = Path({str(self.log_file)!r})
cnt_path = Path({str(read_count_file)!r})
args = sys.argv[1:]
with log.open("a", encoding="utf-8") as f:
    f.write(json.dumps(args) + "\\n")
if args and args[0] == "run":
    print("ok")
elif args and args[0] == "wait":
    print("done")
elif args and args[0] == "get":
    print(json.dumps({{"state": "live", "status": {{"app": "mcode", "state": "error"}}, "first_message": {{"sent": True}}}}))
elif args and args[0] == "read":
    c = int(cnt_path.read_text(encoding="utf-8")) + 1
    cnt_path.write_text(str(c), encoding="utf-8")
    print("Unexpected process crash\\nM4 | 5h 0%")
elif args and args[0] in ("kill", "rm"):
    print("ok")
sys.exit(0)
""",
        )
        args = argparse.Namespace(
            unit="demo", batch=1, root=str(self.repo), hc_bin=str(hc_path),
            herdr_app_bin="/nonexistent/herdr-app", space=None, hidden=True,
            launch_tab=False, state_dir=str(self.state_dir), dry_run=False,
            approve_gate1=False, decisions_file=None, ctest=None, kernel_tests=None,
        )
        orch = run_unit.Orchestrator(args)
        orch.hc.quota_settle_poll_sec = 0.0
        orch.hc.quota_settle_polls = 3
        with self.assertRaises(run_unit.PipelineStop):
            orch._run_worker_with_fallback("inc-demo-b1", "nscad-plan-inceleyici", "review")
        self.assertEqual(orch.state.data.get("fallbacks", []), [])
        self.assertEqual(int(read_count_file.read_text(encoding="utf-8")), 4)

    def test_parse_p4_counts_reads_total_tests_summary_line(self):
        import gate_phase

        out_ok = (
            "  [PASS] ctest --output-on-failure: 100% tests passed, 0 tests failed out of 10\n"
            "  [PASS] kernel_tests: Total Tests: 1764 | Passed: 1764 | Failed: 0\n"
        )
        self.assertEqual(
            run_unit.parse_p4_counts(out_ok),
            {"ctest": "10/10", "kernel_tests": "1764/1764"},
        )
        out_fail = (
            "  [PASS] ctest --output-on-failure: 100% tests passed, 0 tests failed out of 10\n"
            "  [FAIL] kernel_tests: Total Tests: 1764 | Passed: 1763 | Failed: 1\n"
        )
        self.assertEqual(
            run_unit.parse_p4_counts(out_fail),
            {"ctest": "10/10", "kernel_tests": None},
        )
        # Real macOS test_framework.h output embeds ANSI color escapes unconditionally
        colored_ok = (
            "Total Tests: 1764 | \x1b[32mPassed: 1764\x1b[0m | \x1b[31mFailed: 0\x1b[0m\n"
        )
        self.assertEqual(gate_phase.parse_kernel_tests_summary(colored_ok), (1764, 1764, 0))
        self.assertEqual(
            run_unit.parse_p4_counts(
                "100% tests passed, 0 tests failed out of 10\n" + colored_ok
            ),
            {"ctest": "10/10", "kernel_tests": "1764/1764"},
        )
        colored_fail = (
            "Total Tests: 1764 | \x1b[32mPassed: 1763\x1b[0m | \x1b[31mFailed: 1\x1b[0m\n"
        )
        self.assertEqual(gate_phase.parse_kernel_tests_summary(colored_fail), (1764, 1763, 1))
        self.assertEqual(run_unit.parse_p4_counts(colored_fail)["kernel_tests"], None)

    def test_idle_with_missing_output_waits_while_working_then_stops_after_3_truly_idle(self):
        # 1) Worker briefly reports status=idle while screen shows Thinking... / [hc] only its screen: it is working,
        # then creates expected output on check 3 -> succeeds without PipelineStop.
        out_file = self.tmp / "expected-review.md"
        poll_cnt = self.tmp / "idle_working_polls.txt"
        poll_cnt.write_text("0", encoding="utf-8")
        hc_work = self.tmp / "idle_work_hc"
        write_executable(
            hc_work,
            f"""#!/usr/bin/env python3
import json, sys
from pathlib import Path
cnt = Path({str(poll_cnt)!r})
out = Path({str(out_file)!r})
args = sys.argv[1:]
if args and args[0] == "run":
    print("ok")
elif args and args[0] == "wait":
    print("done")
elif args and args[0] == "get":
    print(json.dumps({{"state": "live", "status": {{"app": "grok", "state": "idle"}}, "first_message": {{"sent": True}}}}))
elif args and args[0] == "read":
    c = int(cnt.read_text(encoding="utf-8")) + 1
    cnt.write_text(str(c), encoding="utf-8")
    if c < 3:
        print(".: Thinking... 6.0s\\n21s 83.2k [stop]\\n[hc] only its screen: it is working; read again once it stops")
    else:
        out.write_text("VERDICT: PASS\\n", encoding="utf-8")
        print("Worked for 2m54s")
elif args and args[0] in ("kill", "rm"):
    print("ok")
sys.exit(0)
""",
        )
        args = argparse.Namespace(
            unit="demo", batch=1, root=str(self.repo), hc_bin=str(hc_work),
            herdr_app_bin="/nonexistent/herdr-app", space=None, hidden=True,
            launch_tab=False, state_dir=str(self.state_dir), dry_run=False,
            approve_gate1=False, decisions_file=None, ctest=None, kernel_tests=None,
        )
        orch = run_unit.Orchestrator(args)
        orch.hc.idle_poll_sec = 0.0
        orch.hc.idle_confirm_checks = 3
        worker = orch._run_worker_with_fallback(
            "inc-demo-b1", "nscad-plan-inceleyici", "review", expected_output=out_file,
        )
        self.assertEqual(worker, "inc-demo-b1")
        self.assertTrue(out_file.is_file())
        self.assertGreaterEqual(int(poll_cnt.read_text(encoding="utf-8")), 3)

        # 2) Screen with ONLY [stop] (no Thinking/Loading/working line) is NOT treated as working;
        # after 3 truly idle checks with missing output, stops with PipelineStop.
        missing_out = self.tmp / "never-created.md"
        idle_cnt = self.tmp / "truly_idle_polls.txt"
        idle_cnt.write_text("0", encoding="utf-8")
        hc_idle = self.tmp / "truly_idle_hc"
        write_executable(
            hc_idle,
            f"""#!/usr/bin/env python3
import json, sys
from pathlib import Path
cnt = Path({str(idle_cnt)!r})
args = sys.argv[1:]
if args and args[0] == "run":
    print("ok")
elif args and args[0] == "wait":
    print("done")
elif args and args[0] == "get":
    print(json.dumps({{"state": "live", "status": {{"app": "grok", "state": "idle"}}, "first_message": {{"sent": True}}}}))
elif args and args[0] == "read":
    c = int(cnt.read_text(encoding="utf-8")) + 1
    cnt.write_text(str(c), encoding="utf-8")
    print("Ready prompt [stop]")
elif args and args[0] in ("kill", "rm"):
    print("ok")
sys.exit(0)
""",
        )
        args2 = argparse.Namespace(
            unit="demo", batch=1, root=str(self.repo), hc_bin=str(hc_idle),
            herdr_app_bin="/nonexistent/herdr-app", space=None, hidden=True,
            launch_tab=False, state_dir=str(self.state_dir), dry_run=False,
            approve_gate1=False, decisions_file=None, ctest=None, kernel_tests=None,
        )
        orch2 = run_unit.Orchestrator(args2)
        orch2.hc.idle_poll_sec = 0.0
        orch2.hc.idle_confirm_checks = 3
        with self.assertRaises(run_unit.PipelineStop):
            orch2._run_worker_with_fallback(
                "inc-demo-b1", "nscad-plan-inceleyici", "review", expected_output=missing_out,
            )
        self.assertGreaterEqual(int(idle_cnt.read_text(encoding="utf-8")), 3)

    def test_p3_review_check_opens_one_fix_turn_and_keeps_scratch_until_pass(self):
        write_executable(
            self.repo / "scripts" / "plan_batches.py",
            "#!/usr/bin/env python3\nimport sys\n"
            "if '--next' in sys.argv:\n    print('Next batch: ACT-DEMO-001')\n    print('Remaining APPROVED: 1')\n"
            "else:\n    print('Batch 1: ACT-DEMO-001')\n",
        )
        write_executable(
            self.repo / "scripts" / "unit_backlog.py",
            "#!/usr/bin/env python3\nprint('Next free ACT id for card mod-demo: ACT-DEMO-002')\n",
        )
        write_executable(
            self.repo / "scripts" / "plan_prep.py",
            "#!/usr/bin/env python3\nimport json, sys\nfrom pathlib import Path\n"
            "out = Path(sys.argv[sys.argv.index('--out-dir') + 1])\n"
            "out.mkdir(parents=True, exist_ok=True)\n"
            "if '--q5-scan' in sys.argv:\n    sys.exit(0)\n"
            "(out / 'plan-prep.json').write_text(json.dumps({'schema': 'plan-prep-v1', 'review_requires_q5_probe': True}), encoding='utf-8')\n"
            "(out / 'plan-prep.md').write_text('# prep\\n', encoding='utf-8')\n",
        )
        write_executable(
            self.repo / "scripts" / "run_plan_dryrun.py",
            "#!/usr/bin/env python3\nimport sys\nprint('DRYRUN PASS')\nsys.exit(0)\n",
        )
        rev_chk_cnt = self.tmp / "rev_chk_cnt.txt"
        rev_chk_cnt.write_text("0", encoding="utf-8")
        # Fail first --kind review check, pass second (after inc-demo-b1-f1 runs)
        write_executable(
            self.repo / "scripts" / "evidence_check.py",
            f"#!/usr/bin/env python3\nimport sys\nfrom pathlib import Path\n"
            f"if 'review' in sys.argv:\n"
            f"    p = Path({str(rev_chk_cnt)!r})\n"
            f"    c = int(p.read_text(encoding='utf-8')) + 1\n"
            f"    p.write_text(str(c), encoding='utf-8')\n"
            f"    if c == 1:\n"
            f"        print('Problems: 1\\n  - missing measured_from')\n"
            f"        sys.exit(1)\n"
            f"print('Problems: 0')\nsys.exit(0)\n",
        )
        plan_dir = self.tmp / "plan-rev-fix"
        plan_dir.mkdir()
        p1 = plan_dir / "plan-v1.md"
        p1_txt = "# plan v1\n\n- **Plan Format:** `plan-v2-schema`\n"
        p1_sha = hashlib.sha256(p1_txt.encode("utf-8")).hexdigest()
        r1 = plan_dir / "plan-review-v1.md"
        scratch_root = self.tmp / "scratch-rev-fix"
        rev_scratch = scratch_root / "demo-1-rev"
        saw_scratch_in_f1 = self.tmp / "saw_scratch_in_f1.txt"

        hc_rev = self.tmp / "rev_fix_hc"
        write_executable(
            hc_rev,
            f"""#!/usr/bin/env python3
import json, sys
from pathlib import Path
log = Path({str(self.log_file)!r})
args = sys.argv[1:]
with log.open("a", encoding="utf-8") as f:
    f.write(json.dumps(args) + "\\n")
if args and args[0] == "run":
    joined = " ".join(args)
    if "pln-demo-b1" in joined:
        Path({str(p1)!r}).write_text({p1_txt!r}, encoding="utf-8")
    elif "inc-demo-b1-f1" in joined:
        Path({str(saw_scratch_in_f1)!r}).write_text(
            "YES" if (Path({str(rev_scratch)!r}) / "probe.cpp").is_file() else "NO",
            encoding="utf-8",
        )
        Path({str(r1)!r}).write_text("VERDICT: PASS\\nPLAN-FILE: plan-v1.md\\nPLAN-SHA256: {p1_sha}\\n", encoding="utf-8")
    elif "inc-demo-b1" in joined:
        Path({str(rev_scratch)!r}).mkdir(parents=True, exist_ok=True)
        (Path({str(rev_scratch)!r}) / "probe.cpp").write_text("int main(){{}}\\n", encoding="utf-8")
        Path({str(r1)!r}).write_text("VERDICT: PASS\\nPLAN-FILE: plan-v1.md\\nPLAN-SHA256: {p1_sha}\\n", encoding="utf-8")
    print("ok")
elif args and args[0] == "get":
    print(json.dumps({{"state": "live", "status": {{"app": "grok", "state": "idle"}}, "first_message": {{"sent": True}}}}))
elif args and args[0] == "wait":
    print("done")
elif args and args[0] in ("read", "kill", "rm"):
    print("ok")
sys.exit(0)
""",
        )
        args = argparse.Namespace(
            unit="demo", batch=1, root=str(self.repo), hc_bin=str(hc_rev),
            herdr_app_bin="/nonexistent/herdr-app", space=None, hidden=True,
            launch_tab=False, state_dir=str(self.state_dir), dry_run=False,
            approve_gate1=False, decisions_file=None, ctest=None, kernel_tests=None,
        )
        orch = run_unit.Orchestrator(args)
        orch.plan_dir = plan_dir
        orch.scratch_root = scratch_root
        orch.step_p3_plan()
        # Reviewer scratch was preserved into inc-demo-b1-f1 and deleted only after review check passed
        self.assertEqual(saw_scratch_in_f1.read_text(encoding="utf-8"), "YES")
        self.assertFalse(rev_scratch.exists())
        runs = [" ".join(c) for c in self.hc_calls() if c and c[0] == "run"]
        self.assertEqual(len(runs), 3, runs)
        self.assertIn("inc-demo-b1-f1", runs[2])
        self.assertIn("missing measured_from", runs[2])

    def test_step_p4_implement_uses_apply_plan_q5_without_llm_for_v2_schema(self):
        plan_file = self.repo / "actions" / "plan-demo-1.md"
        plan_file.parent.mkdir(parents=True, exist_ok=True)
        plan_file.write_text(
            "# Plan demo batch 1\n\n"
            "- **Plan Status:** `APPROVED`\n"
            "- **Plan Format:** `plan-v2-schema`\n",
            encoding="utf-8",
        )
        apply_log = self.tmp / "apply_log.json"
        write_executable(
            self.repo / "scripts" / "apply_plan_q5.py",
            f"#!/usr/bin/env python3\nimport json, sys\nfrom pathlib import Path\n"
            f"Path({str(apply_log)!r}).write_text(json.dumps(sys.argv[1:]), encoding='utf-8')\n"
            f"print('apply_plan_q5: applied 1 file(s) from plan-demo-1.md')\n",
        )
        args = argparse.Namespace(
            unit="demo", batch=1, root=str(self.repo), hc_bin=str(self.mock_hc),
            herdr_app_bin="/nonexistent/herdr-app", space=None, hidden=True,
            launch_tab=False, state_dir=str(self.state_dir), dry_run=False,
            approve_gate1=False, decisions_file=None, ctest=None, kernel_tests=None,
        )
        orch = run_unit.Orchestrator(args)
        orch.step_p4_implement()
        self.assertTrue(apply_log.is_file())
        argv = json.loads(apply_log.read_text(encoding="utf-8"))
        self.assertIn("--plan", argv)
        self.assertIn(str(plan_file.resolve()), [str(Path(a).resolve()) if a.endswith(".md") else a for a in argv])
        # No Herdr worker launched for plan-v2-schema Phase 4!
        runs = [c for c in self.hc_calls() if c and c[0] == "run"]
        self.assertEqual(runs, [], runs)

    def test_worker_briefs_forbid_hc_send_and_end_status_report(self):
        for fn in (
            run_unit.evidence_brief,
            run_unit.round1_plan_brief,
            run_unit.fix_brief,
            run_unit.rev_brief,
            run_unit.review_brief,
        ):
            txt = fn("t166", "/tmp/ev")
            self.assertIn("Do not call hc send", txt)
            self.assertNotIn("Report with hc send", txt)
            self.assertNotIn("t166", txt)

        # _flush_tty_stdin is a safe no-op when stdin is not a TTY
        run_unit._flush_tty_stdin()

        # _report_end_status detects a stray untracked file in a real git repo
        with tempfile.TemporaryDirectory() as td:
            repo = Path(td)
            subprocess.run(["git", "init", "-q"], cwd=repo, check=True)
            self.assertEqual(run_unit._report_end_status(repo), [])
            (repo / "GATE").write_text("", encoding="utf-8")
            entries = run_unit._report_end_status(repo)
            self.assertEqual(entries, ["?? GATE"])

    def test_wait_done_keeps_waiting_on_fix_turn_when_output_already_exists_and_screen_working(self):
        # Fix turns (inc-*-f1, pln-*-f1) pass an expected_output that ALREADY exists on disk.
        # 1) While screen shows Thinking... and file is unchanged, wait_done must keep waiting.
        # 2) Once the file IS updated and screen is no longer working, wait_done finishes.
        # 3) If the file stays unchanged and screen is idle, wait_done requires 3 idle checks.
        existing_out = self.tmp / "plan-review-v1.md"
        existing_out.write_text("OLD BROKEN REVIEW\n", encoding="utf-8")
        poll_cnt = self.tmp / "fix_turn_polls.txt"
        poll_cnt.write_text("0", encoding="utf-8")
        mock_hc = self.tmp / "fix_turn_idle_hc"
        write_executable(
            mock_hc,
            f"""#!/usr/bin/env python3
import json, sys
from pathlib import Path
cnt_f = Path({str(poll_cnt)!r})
out_f = Path({str(existing_out)!r})
args = sys.argv[1:]
if args and args[0] == "get":
    print(json.dumps({{"state": "live", "status": {{"app": "grok", "state": "idle"}}, "first_message": {{"sent": True}}}}))
elif args and args[0] == "read":
    c = int(cnt_f.read_text(encoding="utf-8")) + 1
    cnt_f.write_text(str(c), encoding="utf-8")
    if c <= 2:
        print("Thinking... 0.0s\\n21s [stop]\\n[hc] only its screen: it is working; read again once it stops for its history")
    elif c == 3:
        # Even after updating the file, if screen still shows Thinking..., keep waiting
        out_f.write_text("FIXED REVIEW\\n", encoding="utf-8")
        print("Thinking... 1.0s")
    else:
        print("Done fixing citations.")
elif args and args[0] == "wait":
    print("done")
else:
    print("ok")
sys.exit(0)
""",
        )
        client = run_unit.HerdrClient(
            str(mock_hc), self.repo, idle_poll_sec=0.0, idle_confirm_checks=3
        )
        res = client.wait_done(["inc-demo-b2-f1-fb"], expected_outputs={"inc-demo-b2-f1-fb": existing_out})
        self.assertEqual(run_unit.hc_status_state(res["inc-demo-b2-f1-fb"]), "idle")
        self.assertEqual(existing_out.read_text(encoding="utf-8"), "FIXED REVIEW\n")
        self.assertEqual(int(poll_cnt.read_text(encoding="utf-8")), 4)

        # Case 3: existing file NEVER changes and screen is quiet -> requires 3 idle checks
        unchanged_out = self.tmp / "unchanged-review.md"
        unchanged_out.write_text("UNCHANGED\n", encoding="utf-8")
        quiet_cnt = self.tmp / "quiet_polls.txt"
        quiet_cnt.write_text("0", encoding="utf-8")
        mock_hc2 = self.tmp / "fix_turn_unchanged_hc"
        write_executable(
            mock_hc2,
            f"""#!/usr/bin/env python3
import json, sys
from pathlib import Path
cnt_f = Path({str(quiet_cnt)!r})
args = sys.argv[1:]
if args and args[0] == "get":
    print(json.dumps({{"state": "live", "status": {{"app": "grok", "state": "idle"}}}}))
elif args and args[0] == "read":
    c = int(cnt_f.read_text(encoding="utf-8")) + 1
    cnt_f.write_text(str(c), encoding="utf-8")
    print("Idle prompt.")
elif args and args[0] == "wait":
    print("done")
else:
    print("ok")
sys.exit(0)
""",
        )
        client2 = run_unit.HerdrClient(
            str(mock_hc2), self.repo, idle_poll_sec=0.0, idle_confirm_checks=3
        )
        res2 = client2.wait_done(["inc-demo-b2-f1"], expected_outputs={"inc-demo-b2-f1": unchanged_out})
        self.assertEqual(run_unit.hc_status_state(res2["inc-demo-b2-f1"]), "idle")
        self.assertEqual(int(quiet_cnt.read_text(encoding="utf-8")), 3)

    def test_wait_done_waits_through_working_screen_even_without_expected_output(self):
        poll_cnt = self.tmp / "no_exp_polls.txt"
        poll_cnt.write_text("0", encoding="utf-8")
        mock_hc = self.tmp / "no_exp_idle_hc"
        write_executable(
            mock_hc,
            f"""#!/usr/bin/env python3
import json, sys
from pathlib import Path
cnt_f = Path({str(poll_cnt)!r})
args = sys.argv[1:]
if args and args[0] == "get":
    print(json.dumps({{"state": "live", "status": {{"app": "grok", "state": "idle"}}}}))
elif args and args[0] == "read":
    c = int(cnt_f.read_text(encoding="utf-8")) + 1
    cnt_f.write_text(str(c), encoding="utf-8")
    if c == 1:
        print("Thinking...\\n[hc] only its screen: it is working")
    else:
        print("Completed.")
elif args and args[0] == "wait":
    print("done")
else:
    print("ok")
sys.exit(0)
""",
        )
        client = run_unit.HerdrClient(str(mock_hc), self.repo, idle_poll_sec=0.0)
        res = client.wait_done(["kap-demo"])
        self.assertEqual(run_unit.hc_status_state(res["kap-demo"]), "idle")
        self.assertEqual(int(poll_cnt.read_text(encoding="utf-8")), 2)

    def test_p4b_meta_runs_refresh_live_refs_before_close_audit_meta_and_names_lessons_md(self):
        call_log = self.tmp / "p4b_meta_calls.log"
        write_executable(
            self.repo / "scripts" / "refresh_live_refs.py",
            f"#!/usr/bin/env python3\nimport sys\n"
            f"with open({str(call_log)!r}, 'a', encoding='utf-8') as f:\n"
            f"    f.write('refresh ' + ' '.join(sys.argv[1:]) + '\\n')\n"
            f"print('refresh_live_refs (DONE): 0 change(s)')\n",
        )
        write_executable(
            self.repo / "scripts" / "close_audit_meta.py",
            f"#!/usr/bin/env python3\nimport sys\n"
            f"with open({str(call_log)!r}, 'a', encoding='utf-8') as f:\n"
            f"    f.write('close ' + ' '.join(sys.argv[1:]) + '\\n')\n"
            f"print('NOTE: APPROVED rows remain for this unit: ACT-DEMO-002')\n",
        )
        base_sha = self.git("rev-parse", "--short", "HEAD").strip()
        (self.repo / "nscad" / "a.cpp").write_text("int f() { return 2; }\n", encoding="utf-8")
        self.git("add", "nscad/a.cpp")
        self.git("-c", "user.email=t@t", "-c", "user.name=t", "commit", "-q", "-m", "p4")
        new_sha = self.git("rev-parse", "--short", "HEAD").strip()

        self.state_dir.mkdir(parents=True, exist_ok=True)
        (self.state_dir / "demo.state.json").write_text(json.dumps({
            "batches": {
                "1": {
                    "checkpoint1": {"base_commit": base_sha, "head": base_sha, "files": [], "sha256": {}},
                    "post_phase4_commit": new_sha,
                    "ctest": "10/10",
                    "kernel_tests": "100/100",
                }
            }
        }), encoding="utf-8")

        p = subprocess.run(
            [
                sys.executable, str(SCRIPTS / "run_unit.py"),
                "--unit", "demo", "--batch", "1",
                "--from", "p4b-meta", "--until", "p4b-meta",
                "--root", str(self.repo),
                "--hc-bin", str(self.mock_hc),
                "--state-dir", str(self.state_dir),
            ],
            capture_output=True, text=True,
        )
        self.assertEqual(p.returncode, 0, p.stdout + p.stderr)
        self.assertIn("HUMAN_STOP:", p.stdout)
        self.assertIn("lessons.md", p.stdout)
        lines = call_log.read_text(encoding="utf-8").splitlines()
        self.assertGreaterEqual(len(lines), 3, lines)
        self.assertTrue(lines[0].startswith(f"refresh --from-sha {base_sha} --to-sha {new_sha}"), lines)
        self.assertTrue(lines[1].startswith("close "), lines)
        self.assertIn("--dry-run", lines[1])
        self.assertTrue(lines[2].startswith("close "), lines)

    def test_new_and_modified_scripts_are_pure_ascii(self):
        targets = (
            SCRIPTS / "apply_plan_q5.py",
            SCRIPTS / "archive_audit.py",
            SCRIPTS / "audit_stage.py",
            SCRIPTS / "close_audit_meta.py",
            SCRIPTS / "evidence_check.py",
            SCRIPTS / "evidence_lib.py",
            SCRIPTS / "gate_phase.py",
            SCRIPTS / "lint_wiki.py",
            SCRIPTS / "nscad_wiki_lib.py",
            SCRIPTS / "plan_batches.py",
            SCRIPTS / "plan_prep.py",
            SCRIPTS / "plan_schema.py",
            SCRIPTS / "refresh_live_refs.py",
            SCRIPTS / "run_plan_dryrun.py",
            SCRIPTS / "run_probe.py",
            SCRIPTS / "run_unit.py",
            SCRIPTS / "tests" / "test_archive_audit_target_header.py",
            SCRIPTS / "tests" / "test_audit_stage.py",
            SCRIPTS / "tests" / "test_close_audit_meta.py",
            SCRIPTS / "tests" / "test_lessons_gates.py",
            SCRIPTS / "tests" / "test_plan_prep.py",
            SCRIPTS / "tests" / "test_plan_schema.py",
            SCRIPTS / "tests" / "test_q5_probe_gates.py",
            SCRIPTS / "tests" / "test_refresh_live_refs.py",
            SCRIPTS / "tests" / "test_run_unit.py",
            SCRIPTS / "tests" / "test_units_functions.py",
        )
        for path in targets:
            with self.subTest(file=path.name):
                data = path.read_bytes()
                bad = [(i, b) for i, b in enumerate(data) if b > 0x7E or (b < 0x20 and b not in (9, 10, 13))]
                self.assertEqual(bad, [], f"{path.name} has non-ASCII/control bytes: {bad[:5]}")


if __name__ == "__main__":
    unittest.main()
