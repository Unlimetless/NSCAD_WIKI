#!/usr/bin/env python3
"""Unit and end-to-end tests for scripts/run_plan_dryrun.py.

All synthetic git repos, build directories, and dry-run outputs live inside
tempfile.TemporaryDirectory() (or cleaned /tmp dirs created by the script).
nscad/ and /tmp/nscad-plan/ga-angle-clip-offset-1/ are never touched.
"""

from __future__ import annotations

import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
SCRIPTS = ROOT / "scripts"
SCRIPT = SCRIPTS / "run_plan_dryrun.py"

sys.path.insert(0, str(SCRIPTS))
import nscad_wiki_lib as lib  # noqa: E402
import run_plan_dryrun as dryrun  # noqa: E402

BT = chr(96)
FENCE = BT * 3


def write(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


def git_run(repo: Path, *args: str) -> str:
    proc = subprocess.run(
        ["git", *args],
        cwd=str(repo),
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
        check=True,
    )
    return proc.stdout.strip()


def init_synthetic_git_repo(repo: Path, extra_ctest_pass: bool = True) -> str:
    """Create a tiny C++20 git repo with nscad/CMakeLists.txt and commit it."""
    write(
        repo / "nscad" / "CMakeLists.txt",
        "\n".join([
            "cmake_minimum_required(VERSION 3.16)",
            "project(synthetic_nscad LANGUAGES CXX)",
            "set(CMAKE_CXX_STANDARD 20)",
            "set(CMAKE_CXX_STANDARD_REQUIRED ON)",
            "option(NSCAD_BUILD_TESTS \"Build tests\" ON)",
            "add_library(kernel STATIC src/demo.cpp)",
            "target_include_directories(kernel PUBLIC include)",
            "target_compile_options(kernel PRIVATE -Wall -Wextra)",
            "if(NSCAD_BUILD_TESTS)",
            "  enable_testing()",
            "  add_executable(kernel_tests",
            "    tests/test_main.cpp",
            "    tests/base_test.cpp",
            "  )",
            "  target_link_libraries(kernel_tests PRIVATE kernel)",
            "  target_include_directories(kernel_tests PRIVATE tests)",
            "  target_compile_options(kernel_tests PRIVATE -Wall -Wextra)",
            "  add_test(NAME kernel_tests COMMAND kernel_tests)",
            "  add_executable(extra_check tests/extra_check.cpp)",
            "  add_test(NAME extra_check COMMAND extra_check)",
            "endif()",
        ]) + "\n",
    )
    write(
        repo / "nscad" / "include" / "demo.hpp",
        "#pragma once\ndouble demo_add(double x);\n",
    )
    write(
        repo / "nscad" / "src" / "demo.cpp",
        "\n".join([
            "#include \"demo.hpp\"",
            "double demo_add(double x) {",
            "    return x + 1.0;",
            "}",
            "double demo_tail(double x) {",
            "    return x;",
            "}",
        ]) + "\n",
    )
    write(
        repo / "nscad" / "tests" / "test_main.cpp",
        "\n".join([
            "#include <iostream>",
            "#include <string>",
            "#include <vector>",
            "#include <functional>",
            "#include \"mini_test.hpp\"",
            "int main() {",
            "  int failed = 0;",
            "  for (const auto& t : tests()) {",
            "    std::cout << \"[ RUN      ] \" << t.name << \"\\n\";",
            "    if (t.fn()) {",
            "      std::cout << \"[       OK ] \" << t.name << \"\\n\";",
            "    } else {",
            "      std::cout << \"[  FAILED  ] \" << t.name << \"\\n\";",
            "      ++failed;",
            "    }",
            "  }",
            "  return failed ? 1 : 0;",
            "}",
        ]) + "\n",
    )
    write(
        repo / "nscad" / "tests" / "mini_test.hpp",
        "\n".join([
            "#pragma once",
            "#include <functional>",
            "#include <string>",
            "#include <vector>",
            "struct Entry { std::string name; std::function<bool()> fn; };",
            "inline std::vector<Entry>& tests() { static std::vector<Entry> v; return v; }",
            "#define TEST_CASE(name) \\",
            "  static bool fn_##name(); \\",
            "  namespace { struct Reg_##name { Reg_##name() { tests().push_back({#name, fn_##name}); } } reg_##name; } \\",
            "  static bool fn_##name()",
        ]) + "\n",
    )
    write(
        repo / "nscad" / "tests" / "base_test.cpp",
        "\n".join([
            "#include \"demo.hpp\"",
            "#include \"mini_test.hpp\"",
            "TEST_CASE(BaseTest) {",
            "    return demo_add(1.0) > 1.5;",
            "}",
            "#include <cassert>",
            "TEST_CASE(NdebugAssertDisabled) {",
            "    assert(false);",
            "    return true;",
            "}",
        ]) + "\n",
    )
    write(
        repo / "nscad" / "tests" / "extra_check.cpp",
        f"int main() {{ return {0 if extra_ctest_pass else 1}; }}\n",
    )

    git_run(repo, "init")
    git_run(repo, "config", "user.email", "test@example.com")
    git_run(repo, "config", "user.name", "Test User")
    git_run(repo, "add", ".")
    git_run(repo, "commit", "-m", "initial")
    return git_run(repo, "rev-parse", "HEAD")


def make_valid_plan(
    demo_ret: str = "return x + 2.0;",
    base_assert: str = "return demo_add(1.0) > 2.5;",
    added_assert: str = "return demo_add(2.0) > 3.5;",
    register_extra: bool = True,
    q4_extra_name: str = "AddedTest",
    extra_fn_body: str = "double demo_extra(double x) { return x * 2.0; }",
) -> str:
    cmake_rep = [
        "  add_executable(kernel_tests",
        "    tests/test_main.cpp",
        "    tests/base_test.cpp",
    ]
    if register_extra:
        cmake_rep.append("    tests/extra_test.cpp")
    cmake_rep.append("  )")

    return "\n".join([
        "# Fix Plan - synthetic dry-run",
        "",
        f"- **Plan Format:** {BT}plan-v2-schema{BT}",
        f"- **Plan Status:** {BT}DRAFT{BT}",
        "",
        "## Files Permitted to Edit in Phase 4",
        "",
        f"- {BT}nscad/src/demo.cpp{BT}",
        f"- {BT}nscad/tests/base_test.cpp{BT}",
        f"- {BT}nscad/tests/extra_test.cpp{BT}",
        f"- {BT}nscad/CMakeLists.txt{BT}",
        "",
        "## 1. ACT-DEMO-001",
        "",
        "### Q4. New test requirements",
        "",
        "- REWRITE-TEST: `BaseTest` checks new return value.",
        f"- `TEST_CASE({q4_extra_name})` checks added path.",
        "",
        "### Q5. Edit specification",
        "",
        "#### OP: INSERT_AFTER",
        f"- **FILE:** {BT}nscad/src/demo.cpp{BT}",
        "- **ANCHOR:**",
        f"{FENCE}cpp",
        "double demo_tail(double x) {",
        "    return x;",
        "}",
        FENCE,
        "- **CONTENT:**",
        f"{FENCE}cpp",
        extra_fn_body,
        FENCE,
        "",
        "#### OP: REPLACE",
        f"- **FILE:** {BT}nscad/src/demo.cpp{BT}",
        f"- **LINES:** {BT}2-4{BT}",
        "- **CURRENT:**",
        f"{FENCE}cpp",
        "double demo_add(double x) {",
        "    return x + 1.0;",
        "}",
        FENCE,
        "- **REPLACEMENT:**",
        f"{FENCE}cpp",
        "double demo_add(double x) {",
        f"    {demo_ret}",
        "}",
        FENCE,
        "",
        "#### OP: APPEND",
        f"- **FILE:** {BT}nscad/src/demo.cpp{BT}",
        "- **CONTENT:**",
        f"{FENCE}cpp",
        "// appended marker",
        FENCE,
        "",
        "#### OP: REPLACE",
        f"- **FILE:** {BT}nscad/tests/base_test.cpp{BT}",
        f"- **LINES:** {BT}3-5{BT}",
        "- **CURRENT:**",
        f"{FENCE}cpp",
        "TEST_CASE(BaseTest) {",
        "    return demo_add(1.0) > 1.5;",
        "}",
        FENCE,
        "- **REPLACEMENT:**",
        f"{FENCE}cpp",
        "TEST_CASE(BaseTest) {",
        f"    {base_assert}",
        "}",
        FENCE,
        "",
        "#### OP: CREATE",
        f"- **FILE:** {BT}nscad/tests/extra_test.cpp{BT}",
        "- **CONTENT:**",
        f"{FENCE}cpp",
        "#include \"demo.hpp\"",
        "#include \"mini_test.hpp\"",
        "TEST_CASE(AddedTest) {",
        f"    {added_assert}",
        "}",
        FENCE,
        "",
        "#### OP: REPLACE",
        f"- **FILE:** {BT}nscad/CMakeLists.txt{BT}",
        f"- **LINES:** {BT}11-14{BT}",
        "- **CURRENT:**",
        f"{FENCE}cmake",
        "  add_executable(kernel_tests",
        "    tests/test_main.cpp",
        "    tests/base_test.cpp",
        "  )",
        FENCE,
        "- **REPLACEMENT:**",
        f"{FENCE}cmake",
        *cmake_rep,
        FENCE,
    ]) + "\n"


def run_cli(*args: str) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        [sys.executable, str(SCRIPT), *args],
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
    )


class RunPlanDryrunTests(unittest.TestCase):
    def test_apply_q5_ops_all_four_ops_and_multi_op_same_file(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            work = Path(td)
            write(
                work / "nscad" / "src" / "m.cpp",
                "\n".join([
                    "#include <cmath>",
                    "int a() { return 1; }",
                    "int b() { return 2; }",
                    "int c() { return 3; }",
                ]) + "\n",
            )
            plan = "\n".join([
                f"- **Plan Format:** {BT}plan-v2-schema{BT}",
                "## Files Permitted to Edit in Phase 4",
                f"- {BT}nscad/src/m.cpp{BT}",
                f"- {BT}nscad/src/new.hpp{BT}",
                "### Q5. Edit specification",
                # Intentionally out-of-order: APPEND, INSERT_AFTER line 4, REPLACE line 2
                "#### OP: APPEND",
                f"- **FILE:** {BT}nscad/src/m.cpp{BT}",
                "- **CONTENT:**",
                f"{FENCE}cpp",
                "// end",
                FENCE,
                "#### OP: INSERT_AFTER",
                f"- **FILE:** {BT}nscad/src/m.cpp{BT}",
                "- **ANCHOR:**",
                f"{FENCE}cpp",
                "int c() { return 3; }",
                FENCE,
                "- **CONTENT:**",
                f"{FENCE}cpp",
                "int d() { return 4; }",
                FENCE,
                "#### OP: REPLACE",
                f"- **FILE:** {BT}nscad/src/m.cpp{BT}",
                f"- **LINES:** {BT}2{BT}",
                "- **CURRENT:**",
                f"{FENCE}cpp",
                "int a() { return 1; }",
                FENCE,
                "- **REPLACEMENT:**",
                f"{FENCE}cpp",
                "int a() { return 10; }",
                "int a2() { return 11; }",
                FENCE,
                "#### OP: CREATE",
                f"- **FILE:** {BT}nscad/src/new.hpp{BT}",
                "- **CONTENT:**",
                f"{FENCE}cpp",
                "#pragma once",
                FENCE,
            ]) + "\n"
            touched, probs = dryrun.apply_q5_ops(work, plan, "plan-v1.md")
            self.assertEqual(probs, [])
            self.assertEqual(touched, ["nscad/src/m.cpp", "nscad/src/new.hpp"])
            self.assertEqual(
                (work / "nscad" / "src" / "m.cpp").read_text(encoding="utf-8"),
                "\n".join([
                    "#include <cmath>",
                    "int a() { return 10; }",
                    "int a2() { return 11; }",
                    "int b() { return 2; }",
                    "int c() { return 3; }",
                    "int d() { return 4; }",
                    "// end",
                ]) + "\n",
            )
            self.assertEqual(
                (work / "nscad" / "src" / "new.hpp").read_text(encoding="utf-8"),
                "#pragma once\n",
            )

    def test_apply_q5_ops_rejects_conflicts_and_cross_op_duplicate_includes(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            work = Path(td)
            write(
                work / "nscad" / "src" / "m.cpp",
                "\n".join([
                    "int a() { return 1; }",
                    "int b() { return 2; }",
                    "int c() { return 3; }",
                ]) + "\n",
            )
            header = "\n".join([
                f"- **Plan Format:** {BT}plan-v2-schema{BT}",
                "## Files Permitted to Edit in Phase 4",
                f"- {BT}nscad/src/m.cpp{BT}",
                "### Q5. Edit specification",
            ])
            # 1. Overlapping REPLACE
            p_overlap = header + "\n" + "\n".join([
                "#### OP: REPLACE",
                f"- **FILE:** {BT}nscad/src/m.cpp{BT}",
                f"- **LINES:** {BT}1-2{BT}",
                "- **CURRENT:**",
                f"{FENCE}cpp",
                "int a() { return 1; }",
                "int b() { return 2; }",
                FENCE,
                "- **REPLACEMENT:**",
                f"{FENCE}cpp",
                "int a() { return 9; }",
                FENCE,
                "#### OP: REPLACE",
                f"- **FILE:** {BT}nscad/src/m.cpp{BT}",
                f"- **LINES:** {BT}2-3{BT}",
                "- **CURRENT:**",
                f"{FENCE}cpp",
                "int b() { return 2; }",
                "int c() { return 3; }",
                FENCE,
                "- **REPLACEMENT:**",
                f"{FENCE}cpp",
                "int c() { return 9; }",
                FENCE,
            ])
            _, probs = dryrun.apply_q5_ops(work, p_overlap)
            self.assertTrue(any("overlapping REPLACE" in p for p in probs), probs)

            # 2. INSERT_AFTER anchor overlaps REPLACE
            p_ins_rep = header + "\n" + "\n".join([
                "#### OP: REPLACE",
                f"- **FILE:** {BT}nscad/src/m.cpp{BT}",
                f"- **LINES:** {BT}1-2{BT}",
                "- **CURRENT:**",
                f"{FENCE}cpp",
                "int a() { return 1; }",
                "int b() { return 2; }",
                FENCE,
                "- **REPLACEMENT:**",
                f"{FENCE}cpp",
                "int a() { return 9; }",
                FENCE,
                "#### OP: INSERT_AFTER",
                f"- **FILE:** {BT}nscad/src/m.cpp{BT}",
                "- **ANCHOR:**",
                f"{FENCE}cpp",
                "int b() { return 2; }",
                FENCE,
                "- **CONTENT:**",
                f"{FENCE}cpp",
                "int z() { return 0; }",
                FENCE,
            ])
            _, probs = dryrun.apply_q5_ops(work, p_ins_rep)
            self.assertTrue(any("overlaps REPLACE" in p for p in probs), probs)

            # 3. Cross-op duplicate #include
            p_dup_inc = header + "\n" + "\n".join([
                "#### OP: INSERT_AFTER",
                f"- **FILE:** {BT}nscad/src/m.cpp{BT}",
                "- **ANCHOR:**",
                f"{FENCE}cpp",
                "int a() { return 1; }",
                FENCE,
                "- **CONTENT:**",
                f"{FENCE}cpp",
                "#include <cstdint>",
                FENCE,
                "#### OP: INSERT_AFTER",
                f"- **FILE:** {BT}nscad/src/m.cpp{BT}",
                "- **ANCHOR:**",
                f"{FENCE}cpp",
                "int c() { return 3; }",
                FENCE,
                "- **CONTENT:**",
                f"{FENCE}cpp",
                "#include <cstdint>",
                FENCE,
            ])
            _, probs = dryrun.apply_q5_ops(work, p_dup_inc)
            self.assertTrue(any("duplicate #include <cstdint>" in p for p in probs), probs)

            # 4. Duplicate CREATE on same file
            p_dup_create = "\n".join([
                f"- **Plan Format:** {BT}plan-v2-schema{BT}",
                "## Files Permitted to Edit in Phase 4",
                f"- {BT}nscad/src/new.cpp{BT}",
                "### Q5. Edit specification",
                "#### OP: CREATE",
                f"- **FILE:** {BT}nscad/src/new.cpp{BT}",
                "- **CONTENT:**",
                f"{FENCE}cpp",
                "int x = 1;",
                FENCE,
                "#### OP: CREATE",
                f"- **FILE:** {BT}nscad/src/new.cpp{BT}",
                "- **CONTENT:**",
                f"{FENCE}cpp",
                "int y = 2;",
                FENCE,
            ])
            _, probs = dryrun.apply_q5_ops(work, p_dup_create)
            self.assertTrue(any("cannot be combined" in p for p in probs), probs)

    def test_end_to_end_cmake_ctest_and_no_ctest(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            base = Path(td)
            repo = base / "repo"
            out_dir = base / "out"
            commit = init_synthetic_git_repo(repo, extra_ctest_pass=True)
            plan_file = base / "plan-v1.md"
            write(plan_file, make_valid_plan())

            res = run_cli(
                "--plan", str(plan_file),
                "--out-dir", str(out_dir),
                "--root", str(repo),
                "--commit", commit,
                "--levels=-O0,-O2",
                "--ctest",
            )
            self.assertEqual(res.returncode, 0, msg=res.stdout + res.stderr)
            self.assertEqual(git_run(repo, "status", "--short"), "")

            data = json.loads((out_dir / "plan-v1.dryrun.json").read_text(encoding="utf-8"))
            self.assertEqual(data["schema"], "plan-dryrun-v1")
            self.assertEqual(data["verdict"], "PASS")
            self.assertEqual(len(data["level_results"]), 2)
            self.assertEqual(data["level_results"][0]["build_type"], "Release")
            self.assertEqual(data["level_results"][0]["cxx_flags_release"], "-O0 -DNDEBUG")
            self.assertEqual(data["level_results"][1]["build_type"], "Release")
            self.assertEqual(data["level_results"][1]["cxx_flags_release"], "-O2 -DNDEBUG")
            cmds_txt = (out_dir / "plan-v1.dryrun-cmds.txt").read_text(encoding="utf-8")
            self.assertIn("-DCMAKE_BUILD_TYPE=Release", cmds_txt)
            self.assertIn("CMAKE_CXX_FLAGS_RELEASE=-O0 -DNDEBUG", cmds_txt)
            self.assertIn("CMAKE_CXX_FLAGS_RELEASE=-O2 -DNDEBUG", cmds_txt)
            for lv in data["level_results"]:
                self.assertTrue(lv["ok"], lv)
                self.assertEqual(lv["warnings_count"], 0)
                self.assertEqual(lv["q4_states"], {"BaseTest": "GREEN", "AddedTest": "GREEN"})
                self.assertEqual(lv["ctest_rc"], 0)
            self.assertFalse(list(out_dir.glob("*.commands.txt")))
            for f in out_dir.iterdir():
                if f.is_file():
                    self.assertEqual(lib.ascii_problems(f.read_bytes(), f.name), [])

            # Failing extra_check ctest: --no-ctest passes, --ctest fails
            repo2 = base / "repo2"
            out2 = base / "out2"
            commit2 = init_synthetic_git_repo(repo2, extra_ctest_pass=False)
            r_no_ct = run_cli(
                "--plan", str(plan_file),
                "--out-dir", str(out2),
                "--root", str(repo2),
                "--commit", commit2,
                "--levels", "O0",
                "--no-ctest",
                "--name", "noct",
            )
            self.assertEqual(r_no_ct.returncode, 0, msg=r_no_ct.stdout + r_no_ct.stderr)
            r_ct = run_cli(
                "--plan", str(plan_file),
                "--out-dir", str(out2),
                "--root", str(repo2),
                "--commit", commit2,
                "--levels=-O0",
                "--ctest",
                "--name", "withct",
            )
            self.assertEqual(r_ct.returncode, 1, msg=r_ct.stdout + r_ct.stderr)
            d_ct = json.loads((out2 / "withct.dryrun.json").read_text(encoding="utf-8"))
            self.assertEqual(d_ct["verdict"], "CTEST_FAILED")
            self.assertTrue(d_ct["level_results"][0]["failure_excerpt"])
            ct_summary = (out2 / "withct.dryrun.txt").read_text(encoding="utf-8")
            self.assertIn("Failure excerpt (-O0):", ct_summary)
            self.assertIn("extra_check", ct_summary)

    def test_end_to_end_failure_classifications(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            base = Path(td)
            repo = base / "repo"
            out_dir = base / "out"
            commit = init_synthetic_git_repo(repo, extra_ctest_pass=True)

            # 1. Failing Q4 test (RED)
            p_red = base / "red.md"
            write(p_red, make_valid_plan(added_assert="return false;"))
            r = run_cli(
                "--plan", str(p_red), "--out-dir", str(out_dir), "--root", str(repo),
                "--commit", commit, "--levels=-O0", "--no-ctest", "--name", "case-red",
            )
            self.assertEqual(r.returncode, 1, msg=r.stdout + r.stderr)
            d = json.loads((out_dir / "case-red.dryrun.json").read_text(encoding="utf-8"))
            self.assertEqual(d["level_results"][0]["q4_states"]["AddedTest"], "RED")
            self.assertTrue(d["level_results"][0]["failure_excerpt"])
            red_summary = (out_dir / "case-red.dryrun.txt").read_text(encoding="utf-8")
            self.assertIn("Failed tests (-O0): AddedTest", red_summary)
            self.assertIn("Failure excerpt (-O0):", red_summary)
            self.assertIn("[  FAILED  ] AddedTest", red_summary)

            # 2. Missing Q4 test in binary (ABSENT)
            p_abs = base / "absent.md"
            write(p_abs, make_valid_plan(q4_extra_name="MissingTest"))
            r = run_cli(
                "--plan", str(p_abs), "--out-dir", str(out_dir), "--root", str(repo),
                "--commit", commit, "--levels=-O0", "--no-ctest", "--name", "case-absent",
            )
            self.assertEqual(r.returncode, 1, msg=r.stdout + r.stderr)
            d = json.loads((out_dir / "case-absent.dryrun.json").read_text(encoding="utf-8"))
            self.assertEqual(d["level_results"][0]["q4_states"]["MissingTest"], "ABSENT")

            # 3. C++ syntax error -> EXIT_BUILD (4)
            p_err = base / "syntax.md"
            write(p_err, make_valid_plan(demo_ret="return x + ;"))
            r = run_cli(
                "--plan", str(p_err), "--out-dir", str(out_dir), "--root", str(repo),
                "--commit", commit, "--levels=-O0", "--no-ctest", "--name", "case-build",
            )
            self.assertEqual(r.returncode, 4, msg=r.stdout + r.stderr)
            d_err = json.loads((out_dir / "case-build.dryrun.json").read_text(encoding="utf-8"))
            self.assertTrue(d_err["level_results"][0]["failure_excerpt"])
            err_summary = (out_dir / "case-build.dryrun.txt").read_text(encoding="utf-8")
            self.assertIn("Failure excerpt (-O0):", err_summary)
            self.assertIn("error:", err_summary.lower())

            # 4. Compiler warning (-Wall unused variable) -> EXIT_FAIL (1) with warnings_count > 0
            p_warn = base / "warn.md"
            write(p_warn, make_valid_plan(extra_fn_body="double demo_extra(double x) { int unused = 1; return x; }"))
            r = run_cli(
                "--plan", str(p_warn), "--out-dir", str(out_dir), "--root", str(repo),
                "--commit", commit, "--levels=-O0", "--no-ctest", "--name", "case-warn",
            )
            self.assertEqual(r.returncode, 1, msg=r.stdout + r.stderr)
            d = json.loads((out_dir / "case-warn.dryrun.json").read_text(encoding="utf-8"))
            self.assertGreater(d["level_results"][0]["warnings_count"], 0)
            self.assertEqual(d["verdict"], "WARNINGS")
            self.assertTrue(d["level_results"][0]["failure_excerpt"])
            warn_summary = (out_dir / "case-warn.dryrun.txt").read_text(encoding="utf-8")
            self.assertIn("Failure excerpt (-O0):", warn_summary)

            # 5. Plan without plan-v2-schema marker -> EXIT_USAGE (2)
            p_leg = base / "legacy.md"
            write(p_leg, "# Legacy plan\n")
            r = run_cli(
                "--plan", str(p_leg), "--out-dir", str(out_dir), "--root", str(repo),
                "--commit", commit, "--name", "case-legacy",
            )
            self.assertEqual(r.returncode, 2, msg=r.stdout + r.stderr)

    def test_replace_without_current_applies_and_checks_includes(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            base = Path(td)
            repo = base / "repo"
            out_dir = base / "out"
            commit = init_synthetic_git_repo(repo, extra_ctest_pass=True)

            # Valid REPLACE without CURRENT (also replaces line 1 #include "demo.hpp" with itself -> allowed)
            plan_ok = "\n".join([
                "# Dry-run test without CURRENT",
                "",
                f"- **Plan Format:** {BT}plan-v2-schema{BT}",
                "",
                "## Files Permitted to Edit in Phase 4",
                "",
                f"- {BT}nscad/src/demo.cpp{BT}",
                f"- {BT}nscad/tests/base_test.cpp{BT}",
                "",
                "### Q4. New tests",
                "",
                "- REWRITE-TEST: `BaseTest`",
                "",
                "### Q5. Edit specification",
                "",
                "#### OP: REPLACE",
                f"- **FILE:** {BT}nscad/src/demo.cpp{BT}",
                f"- **LINES:** {BT}1-4{BT}",
                "- **REPLACEMENT:**",
                f"{FENCE}cpp",
                "#include \"demo.hpp\"",
                "double demo_add(double x) {",
                "    return x + 2.0;",
                "}",
                FENCE,
                "",
                "#### OP: REPLACE",
                f"- **FILE:** {BT}nscad/tests/base_test.cpp{BT}",
                f"- **LINES:** {BT}3-5{BT}",
                "- **REPLACEMENT:**",
                f"{FENCE}cpp",
                "TEST_CASE(BaseTest) {",
                "    return demo_add(1.0) > 2.5;",
                "}",
                FENCE,
            ]) + "\n"
            p_ok = base / "nocurrent-ok.md"
            write(p_ok, plan_ok)
            r_ok = run_cli(
                "--plan", str(p_ok), "--out-dir", str(out_dir), "--root", str(repo),
                "--commit", commit, "--levels=-O0", "--ctest", "--name", "nocurrent-ok",
            )
            self.assertEqual(r_ok.returncode, 0, msg=r_ok.stdout + r_ok.stderr)
            d_ok = json.loads((out_dir / "nocurrent-ok.dryrun.json").read_text(encoding="utf-8"))
            self.assertEqual(d_ok["verdict"], "PASS")
            self.assertEqual(d_ok["level_results"][0]["warnings_count"], 0)
            self.assertEqual(d_ok["level_results"][0]["q4_states"]["BaseTest"], "GREEN")

            # Re-adding #include "demo.hpp" in a REPLACE that does NOT cover line 1 must fail
            plan_dup = plan_ok.replace(
                f"- **LINES:** {BT}1-4{BT}\n- **REPLACEMENT:**",
                f"- **LINES:** {BT}2-4{BT}\n- **REPLACEMENT:**",
                1,
            )
            p_dup = base / "nocurrent-dup.md"
            write(p_dup, plan_dup)
            r_dup = run_cli(
                "--plan", str(p_dup), "--out-dir", str(out_dir), "--root", str(repo),
                "--commit", commit, "--levels=-O0", "--no-ctest", "--name", "nocurrent-dup",
            )
            self.assertEqual(r_dup.returncode, 3, msg=r_dup.stdout + r_dup.stderr)
            self.assertIn("duplicate #include \"demo.hpp\"", r_dup.stdout + r_dup.stderr)


if __name__ == "__main__":
    unittest.main()
