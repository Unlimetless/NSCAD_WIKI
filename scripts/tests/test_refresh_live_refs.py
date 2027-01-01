#!/usr/bin/env python3
"""Regression tests for scripts/refresh_live_refs.py (stdlib unittest, isolated temp git repo)."""

from __future__ import annotations

import json
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SCRIPT = ROOT / "scripts" / "refresh_live_refs.py"
sys.path.insert(0, str(ROOT / "scripts"))
import refresh_live_refs  # noqa: E402


def _write(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


def _git(repo: Path, *args: str) -> str:
    proc = subprocess.run(
        ["git", "-C", str(repo), *args],
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
        check=True,
    )
    return proc.stdout.strip()


class RefreshLiveRefsTests(unittest.TestCase):
    def setUp(self) -> None:
        self.repo = Path(tempfile.mkdtemp(prefix="refresh-live-refs-"))
        _git(self.repo, "init")
        _git(self.repo, "config", "user.email", "test@example.com")
        _git(self.repo, "config", "user.name", "Test")

        # Commit 1: initial header and source
        _write(
            self.repo / "nscad" / "include" / "nscad" / "demo.hpp",
            "\n".join([
                "// line 1",
                "/// Alpha doc.",
                "void alpha();",
                "/// Beta doc line 1.",
                "/// Beta doc line 2.",
                "void beta();",
                "/// Gamma doc.",
                "void gamma();",
                "",
            ]),
        )
        _write(
            self.repo / "nscad" / "src" / "demo.cpp",
            "\n".join([
                "void alpha() {",
                "    int a = 1;",
                "}",
                "void beta() {",
                "    int b = 2;",
                "    int c = 3;",
                "}",
                "",
            ]),
        )
        _git(self.repo, "add", "nscad")
        _git(self.repo, "commit", "-m", "c1")
        self.sha1 = _git(self.repo, "rev-parse", "--short", "HEAD")

        # Commit 2: add 2 lines to alpha() in demo.hpp (shifting beta/gamma by +2)
        # and edit alpha() in demo.cpp (shifting beta by +2 while modifying line 2)
        _write(
            self.repo / "nscad" / "include" / "nscad" / "demo.hpp",
            "\n".join([
                "// line 1",
                "/// Alpha doc.",
                "/// Alpha extra 1.",
                "/// Alpha extra 2.",
                "void alpha();",
                "/// Beta doc line 1.",
                "/// Beta doc line 2.",
                "void beta();",
                "/// Gamma doc.",
                "void gamma();",
                "",
            ]),
        )
        _write(
            self.repo / "nscad" / "src" / "demo.cpp",
            "\n".join([
                "void alpha() {",
                "    int a = 10;",
                "    int a2 = 20;",
                "    int a3 = 30;",
                "}",
                "void beta() {",
                "    int b = 2;",
                "    int c = 3;",
                "}",
                "",
            ]),
        )
        _git(self.repo, "add", "nscad")
        _git(self.repo, "commit", "-m", "c2")
        self.sha2 = _git(self.repo, "rev-parse", "--short", "HEAD")

        # Write lessons.md + wiki files with refs at sha1 (except frontmatter/AUTO-GENERATED already at sha2)
        _write(
            self.repo / "lessons.md",
            "\n".join([
                "---",
                "type: note",
                'title: "Lessons"',
                'description: "Test."',
                'authored_by: "test"',
                'updated: "2026-12-27"',
                f'source_commit: "{self.sha1}"',
                "human_approved: false",
                "---",
                "",
                "- `nscad/include/nscad/demo.hpp:4-6`, `nscad/src/demo.cpp:5-6`",
                "",
            ]),
        )
        _write(
            self.repo / "wiki" / "sources" / "mod-demo.md",
            "\n".join([
                "---",
                "type: source",
                'title: "mod-demo"',
                'description: "Fresh auto ref (nscad/include/nscad/demo.hpp:8)."',
                'authored_by: "build_index.py"',
                'updated: "2026-12-27"',
                f'source_commit: "{self.sha2}"',
                "human_approved: false",
                "---",
                "<!-- AUTO-GENERATED:START -->",
                "- Auto ref `nscad/include/nscad/demo.hpp:8`",
                "<!-- AUTO-GENERATED:END -->",
                "",
                "## Synthesis",
                "",
                "- Manual beta ref (`nscad/include/nscad/demo.hpp:4-6`).",
                "",
                "## Approved Audits",
                "",
                "- Audit note `nscad/include/nscad/demo.hpp:4-6` stays untouched.",
                "",
            ]),
        )
        _write(
            self.repo / "wiki" / "entities" / "beta.md",
            "\n".join([
                "---",
                "type: entity",
                'title: "Entity: Beta"',
                'description: "Beta (nscad/include/nscad/demo.hpp:8)."',
                'authored_by: "build_index.py"',
                'updated: "2026-12-27"',
                f'source_commit: "{self.sha2}"',
                "human_approved: false",
                "---",
                "<!-- AUTO-GENERATED:START -->",
                "- Defined at `nscad/include/nscad/demo.hpp:8`",
                "<!-- AUTO-GENERATED:END -->",
                "",
                "## Main Claims",
                "",
                "- Manual entity claim (`nscad/include/nscad/demo.hpp:7-8`).",
                "",
            ]),
        )
        _write(
            self.repo / "wiki" / "concepts" / "demo-concept.md",
            "\n".join([
                "---",
                "type: concept",
                'title: "Demo Concept"',
                'description: "Concept."',
                'authored_by: "test"',
                'updated: "2026-12-27"',
                'source_commit: "0000000"',
                "human_approved: false",
                "---",
                "",
                "## Main Claims",
                "",
                "- Concept claim (`nscad/include/nscad/demo.hpp:4-6`).",
                "",
            ]),
        )
        _write(
            self.repo / "wiki" / "concepts" / "approved.md",
            "\n".join([
                "---",
                "type: concept",
                'title: "Approved"',
                'description: "Protected."',
                'authored_by: "human"',
                'updated: "2026-12-27"',
                'source_commit: "0000000"',
                "human_approved: true",
                "---",
                "",
                "- Protected ref (`nscad/include/nscad/demo.hpp:4-6`).",
                "",
            ]),
        )
        _write(self.repo / "actions" / "backlog.md", "- `nscad/include/nscad/demo.hpp:4-6`\n")
        _write(self.repo / "audits" / "demo" / "x" / "verdict.md", "- `nscad/include/nscad/demo.hpp:4-6`\n")

    def tearDown(self) -> None:
        shutil.rmtree(self.repo, ignore_errors=True)

    def _run(self, *extra: str) -> subprocess.CompletedProcess:
        return subprocess.run(
            [sys.executable, str(SCRIPT), "--root", str(self.repo), "--from-sha", self.sha1, "--to-sha", self.sha2, *extra],
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
        )

    def test_shifts_manual_refs_only_and_preserves_auto_frontmatter_and_human_approved(self) -> None:
        p = self._run()
        self.assertEqual(p.returncode, 0, p.stdout)

        # lessons.md updated + source_commit advanced
        les = (self.repo / "lessons.md").read_text(encoding="utf-8")
        self.assertIn(f'source_commit: "{self.sha2}"', les)
        self.assertIn("demo.hpp:6-8", les)
        self.assertIn("demo.cpp:7-8", les)

        # mod-demo.md: Synthesis shifted, frontmatter/AUTO-GENERATED/Approved Audits untouched
        mod = (self.repo / "wiki" / "sources" / "mod-demo.md").read_text(encoding="utf-8")
        self.assertIn('description: "Fresh auto ref (nscad/include/nscad/demo.hpp:8)."', mod)
        self.assertIn("- Auto ref `nscad/include/nscad/demo.hpp:8`", mod)
        self.assertIn("- Manual beta ref (`nscad/include/nscad/demo.hpp:6-8`).", mod)
        self.assertIn("- Audit note `nscad/include/nscad/demo.hpp:4-6` stays untouched.", mod)

        # entity beta.md: Main Claims shifted, frontmatter/AUTO-GENERATED untouched (no double shift 8->10!)
        ent = (self.repo / "wiki" / "entities" / "beta.md").read_text(encoding="utf-8")
        self.assertIn('description: "Beta (nscad/include/nscad/demo.hpp:8)."', ent)
        self.assertIn("- Defined at `nscad/include/nscad/demo.hpp:8`", ent)
        self.assertIn("- Manual entity claim (`nscad/include/nscad/demo.hpp:9-10`).", ent)

        # concept uses explicit --from-sha (ignoring stale concept source_commit "0000000")
        con = (self.repo / "wiki" / "concepts" / "demo-concept.md").read_text(encoding="utf-8")
        self.assertIn("demo.hpp:6-8", con)

        # human_approved: true untouched; actions/ and audits/ untouched
        self.assertIn("demo.hpp:4-6", (self.repo / "wiki" / "concepts" / "approved.md").read_text(encoding="utf-8"))
        self.assertIn("demo.hpp:4-6", (self.repo / "actions" / "backlog.md").read_text(encoding="utf-8"))
        self.assertIn("demo.hpp:4-6", (self.repo / "audits" / "demo" / "x" / "verdict.md").read_text(encoding="utf-8"))

    def test_idempotent_on_repeated_same_from_and_to_sha(self) -> None:
        # First run shifts refs and writes LIVE-REFS-COMMIT markers below AUTO-GENERATED:END.
        p1 = self._run()
        self.assertEqual(p1.returncode, 0, p1.stdout)
        snap1 = {
            rel: (self.repo / rel).read_text(encoding="utf-8")
            for rel in (
                "lessons.md",
                "wiki/sources/mod-demo.md",
                "wiki/entities/beta.md",
                "wiki/concepts/demo-concept.md",
            )
        }
        self.assertIn(f"<!-- LIVE-REFS-COMMIT: {self.sha2} -->", snap1["wiki/sources/mod-demo.md"])
        self.assertIn(f"<!-- LIVE-REFS-COMMIT: {self.sha2} -->", snap1["wiki/entities/beta.md"])
        self.assertIn(f"<!-- LIVE-REFS-COMMIT: {self.sha2} -->", snap1["wiki/concepts/demo-concept.md"])

        # Second run with the EXACT same --from-sha..--to-sha (e.g. p4b-meta re-run) must make 0 changes.
        p2_chk = self._run("--check")
        self.assertEqual(p2_chk.returncode, 0, p2_chk.stdout)
        self.assertIn("0 change(s)", p2_chk.stdout)
        p2 = self._run()
        self.assertEqual(p2.returncode, 0, p2.stdout)
        self.assertIn("0 change(s)", p2.stdout)
        for rel, before in snap1.items():
            self.assertEqual((self.repo / rel).read_text(encoding="utf-8"), before, rel)

    def test_fails_closed_on_edited_hunk_overlap_without_writing_anything(self) -> None:
        # Reference demo.cpp:2 which was edited between sha1 and sha2 -> must REFUSE and write nothing
        les_path = self.repo / "lessons.md"
        les_path.write_text(
            les_path.read_text(encoding="utf-8") + "- Edited ref `nscad/src/demo.cpp:2`\n",
            encoding="utf-8",
        )
        before_les = les_path.read_text(encoding="utf-8")
        before_ent = (self.repo / "wiki" / "entities" / "beta.md").read_text(encoding="utf-8")

        p = self._run()
        self.assertEqual(p.returncode, 1, p.stdout)
        self.assertIn("overlaps edited hunk", p.stdout)
        self.assertEqual(les_path.read_text(encoding="utf-8"), before_les)
        self.assertEqual((self.repo / "wiki" / "entities" / "beta.md").read_text(encoding="utf-8"), before_ent)

    def test_override_map_rejects_unpinned_commit_pair(self) -> None:
        omap = self.repo / "override.json"
        omap.write_text(json.dumps({
            "from_sha": self.sha1,
            "to_sha": self.sha2,
            "overrides": {"nscad/src/demo.cpp:2": "nscad/src/demo.cpp:2-4"},
        }), encoding="utf-8")
        p = self._run("--override-map", str(omap))
        self.assertEqual(p.returncode, 1, p.stdout)
        self.assertIn("pinned to", p.stdout)

    def test_override_map_conflict_only_split_marker_and_unused_refusal(self) -> None:
        les_path = self.repo / "lessons.md"
        les_path.write_text(
            les_path.read_text(encoding="utf-8")
            + "- Edited split ref `nscad/src/demo.cpp:2` and bare nscad/src/demo.cpp:2\n",
            encoding="utf-8",
        )
        con_path = self.repo / "wiki" / "concepts" / "demo-concept.md"
        con_path.write_text(
            con_path.read_text(encoding="utf-8") + "- Concept edited ref `nscad/src/demo.cpp:2`.\n",
            encoding="utf-8",
        )

        # 1) Unused entry must refuse without writing.
        omap_unused = self.repo / "override_unused.json"
        omap_unused.write_text(json.dumps({
            "from_sha": self.sha1,
            "to_sha": self.sha2,
            "overrides": {
                "nscad/src/demo.cpp:2": ["nscad/src/demo.cpp:2", "nscad/src/demo.cpp:3-4"],
                "nscad/include/nscad/demo.hpp:1": "nscad/include/nscad/demo.hpp:1",
            },
        }), encoding="utf-8")
        old_pin = refresh_live_refs.PINNED_OVERRIDE_PAIR
        refresh_live_refs.PINNED_OVERRIDE_PAIR = (self.sha1, self.sha2)
        try:
            with self.assertRaises(refresh_live_refs.Refused) as ctx:
                refresh_live_refs.refresh_repo(
                    self.repo, self.sha1, self.sha2, override_map_path=omap_unused
                )
            self.assertIn("unused override-map entries", str(ctx.exception))

            # 2) Valid override applies only on conflicting ref, supports 1-to-many split,
            #    preserves backticks, and stamps LIVE-REFS-COMMIT on wiki concept page.
            omap_ok = self.repo / "override_ok.json"
            omap_ok.write_text(json.dumps({
                "from_sha": self.sha1,
                "to_sha": self.sha2,
                "overrides": {
                    "nscad/src/demo.cpp:2": ["nscad/src/demo.cpp:2", "nscad/src/demo.cpp:3-4"],
                },
            }), encoding="utf-8")
            changes, conflicts, _ = refresh_live_refs.refresh_repo(
                self.repo, self.sha1, self.sha2, override_map_path=omap_ok
            )
            self.assertEqual(conflicts, [])
            self.assertTrue(any("(override)" in c for c in changes), changes)
            les_after = les_path.read_text(encoding="utf-8")
            self.assertIn("`nscad/src/demo.cpp:2`, `nscad/src/demo.cpp:3-4`", les_after)
            self.assertIn("bare nscad/src/demo.cpp:2, nscad/src/demo.cpp:3-4", les_after)
            con_after = con_path.read_text(encoding="utf-8")
            self.assertIn(f"<!-- LIVE-REFS-COMMIT: {self.sha2} -->", con_after)
            self.assertIn("`nscad/src/demo.cpp:2`, `nscad/src/demo.cpp:3-4`", con_after)
        finally:
            refresh_live_refs.PINNED_OVERRIDE_PAIR = old_pin


if __name__ == "__main__":
    unittest.main()
