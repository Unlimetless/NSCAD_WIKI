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

    def test_p3_plan_enforces_max_one_revision_round(self):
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

        # Pre-populate both REVISE reviews in a scratch plan dir
        plan_dir = self.tmp / "plan-demo-1"
        plan_dir.mkdir()
        for v in (1, 2):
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
        self.assertIn("max 1 revision round exhausted", str(ctx.exception))
        # Exactly 4 launches: pln v1, inc v1, pln v2, inc v2 (never round 3)
        runs = [c for c in self.hc_calls() if c and c[0] == "run"]
        self.assertEqual(len(runs), 4, runs)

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
        write_executable(
            self.repo / "scripts" / "plan_prep.py",
            "#!/usr/bin/env python3\n"
            "import json, sys\n"
            "from pathlib import Path\n"
            "out = Path(sys.argv[sys.argv.index('--out-dir') + 1])\n"
            "out.mkdir(parents=True, exist_ok=True)\n"
            "if '--freeze' in sys.argv:\n"
            "    (out / 'plan-prep-frozen.json').write_text(json.dumps({'schema': 'plan-prep-frozen-v1'}), encoding='utf-8')\n"
            "    (out / 'plan-prep-frozen.md').write_text('# frozen\\n', encoding='utf-8')\n"
            "    print('plan_prep_freeze: ok')\n"
            "else:\n"
            "    (out / 'plan-prep.json').write_text(json.dumps({'schema': 'plan-prep-v1'}), encoding='utf-8')\n"
            "    (out / 'plan-prep.md').write_text('# prep\\n', encoding='utf-8')\n"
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
        p2 = plan_dir / "plan-v2.md"
        r2 = plan_dir / "plan-review-v2.md"
        p1_txt = "# plan v1\n\n- **Plan Format:** `plan-v2-schema`\n"
        p2_txt = "# plan v2\n\n- **Plan Format:** `plan-v2-schema`\n"
        p1_sha = hashlib.sha256(p1_txt.encode("utf-8")).hexdigest()
        p2_sha = hashlib.sha256(p2_txt.encode("utf-8")).hexdigest()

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
        orch = run_unit.Orchestrator(args)
        orch.plan_dir = plan_dir
        orch.step_p3_plan()
        self.assertTrue((plan_dir / "plan-prep.json").is_file())
        self.assertTrue((plan_dir / "plan-prep-frozen.json").is_file())
        runs = [" ".join(c) for c in self.hc_calls() if c and c[0] == "run"]
        # planner v1 -> fix attempt 1 -> reviewer v1 (REVISE) -> freeze -> planner v2 -> reviewer v2 (PASS)
        self.assertEqual(len(runs), 5, runs)
        self.assertIn("pln-demo-b1 ", runs[0])
        self.assertIn("pln-demo-b1-f1", runs[1])
        self.assertIn("inc-demo-b1 ", runs[2])
        self.assertIn("pln-demo-b1-r2", runs[3])
        self.assertIn("inc-demo-b1-r2", runs[4])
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

    def test_new_and_modified_scripts_are_pure_ascii(self):
        targets = (
            SCRIPTS / "archive_audit.py",
            SCRIPTS / "audit_stage.py",
            SCRIPTS / "evidence_check.py",
            SCRIPTS / "plan_prep.py",
            SCRIPTS / "plan_schema.py",
            SCRIPTS / "run_plan_dryrun.py",
            SCRIPTS / "run_unit.py",
            SCRIPTS / "tests" / "test_archive_audit_target_header.py",
            SCRIPTS / "tests" / "test_audit_stage.py",
            SCRIPTS / "tests" / "test_run_unit.py",
        )
        for path in targets:
            with self.subTest(file=path.name):
                data = path.read_bytes()
                bad = [(i, b) for i, b in enumerate(data) if b > 0x7E or (b < 0x20 and b not in (9, 10, 13))]
                self.assertEqual(bad, [], f"{path.name} has non-ASCII/control bytes: {bad[:5]}")


if __name__ == "__main__":
    unittest.main()
