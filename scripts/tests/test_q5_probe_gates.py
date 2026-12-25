"""
Regression tests for Q5-tree probes (run_probe.py --plan), copy-driver & union-call gates,
oracle measured_from lock, deterministic Phase 4 apply_plan_q5.py, post-p4 equality check,
and archive_audit plan-prep-q5-vN.md linking.
"""

from __future__ import annotations

import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPTS = Path(os.environ.get("NSCAD_SCRIPTS_DIR", str(Path(__file__).resolve().parent.parent))).resolve()
ROOT = SCRIPTS.parent
sys.path.insert(0, str(SCRIPTS))

import apply_plan_q5  # noqa: E402
import evidence_check as evc  # noqa: E402
import gate_phase  # noqa: E402
import nscad_wiki_lib as lib  # noqa: E402
import plan_schema  # noqa: E402


def _sha(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def _write_probe_set(
    ev_dir: Path,
    stem: str,
    driver_cpp: str,
    body_lines: list[str],
    commit: str = "be05970",
    plan_name: str | None = None,
    q5_sha: str | None = None,
    link_patched: bool = True,
) -> None:
    (ev_dir / "src").mkdir(parents=True, exist_ok=True)
    cpp_bytes = driver_cpp.encode("utf-8")
    (ev_dir / "src" / f"{stem}.cpp").write_bytes(cpp_bytes)
    dsha = _sha(cpp_bytes)
    hdr = [
        "tool: run_probe.py",
        f"commit: {commit}",
        "compiler: clang++",
        f"input: driver {dsha} {stem}.cpp",
    ]
    if plan_name:
        hdr.append(f"plan: {plan_name}")
    else:
        hdr.append("flags: -O0")
    if q5_sha:
        hdr.append(f"q5_sha256: {q5_sha}")
    else:
        hdr.append("arch: arm64")
    hdr.append("---")
    for lv in ("O0", "O2"):
        lines = list(hdr) + [f"run: /tmp/{stem}-{lv}", "status: exit 0", *body_lines]
        (ev_dir / f"{stem}-{lv}.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")
    (ev_dir / f"{stem}.compare.txt").write_text("identical: yes\n", encoding="utf-8")
    if link_patched and q5_sha:
        lib_path = f"/tmp/nscad-evidence/{commit}-plan-{q5_sha[:12]}/build-O0/libnscad_kernel.a"
    else:
        lib_path = f"/tmp/nscad-evidence/{commit}/build-O0/libnscad_kernel.a"
    (ev_dir / f"{stem}.commands.txt").write_text(
        f"clang++ -std=c++20 {stem}.cpp {lib_path} -o /tmp/{stem}-O0\n",
        encoding="utf-8",
    )


def _write_oracle_set(
    ev_dir: Path,
    stem: str,
    spec: dict,
    ref_lines: list[str],
) -> None:
    (ev_dir / "src").mkdir(parents=True, exist_ok=True)
    spec_bytes = json.dumps(spec, indent=2).encode("utf-8")
    (ev_dir / "src" / f"{stem}.ref.json").write_bytes(spec_bytes)
    ssha = _sha(spec_bytes)
    lines = [
        "tool: scripts/ref_oracle.py",
        f"input: spec {ssha} {stem}.ref.json",
        "---",
        *ref_lines,
    ]
    (ev_dir / f"{stem}.ref.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")


def _sample_plan_text(probe_cite: str) -> str:
    return "\n".join([
        "# Fix Plan",
        "",
        "- **Plan Status:** `DRAFT`",
        "- **Plan Format:** `plan-v2-schema`",
        "- **Base commit:** `be05970`",
        "",
        "## Files Permitted to Edit in Phase 4",
        "",
        "- `nscad/src/geometry/Geometry.cpp`",
        "",
        "### Q2. Breakage and contract risk",
        "",
        f"- Post-fix probe checks NaN handling. {probe_cite}",
        "",
        "### Q5. Exact code change",
        "",
        "#### OP: REPLACE",
        "- **FILE:** `nscad/src/geometry/Geometry.cpp`",
        "- **LINES:** `293-295`",
        "- **REPLACEMENT:**",
        "```cpp",
        "double Geometry::angle(const Point2D& from, const Point2D& to) {",
        "    if (!std::isfinite(from.x) || !std::isfinite(from.y) || !std::isfinite(to.x) || !std::isfinite(to.y)) {",
        "        return std::numeric_limits<double>::quiet_NaN();",
        "    }",
        "    return std::atan2(to.y - from.y, to.x - from.x);",
        "}",
        "```",
    ]) + "\n"


def _prep_dict(require_q5: bool = True) -> dict:
    d = {
        "schema": "plan-prep-v1",
        "changed_functions": [
            {
                "name": "angle",
                "qualified_name": "nscad::kernel::angle",
                "file": "nscad/src/geometry/Geometry.cpp",
                "line": 293,
                "end_line": 295,
                "signature": "double (const Point2D &, const Point2D &) noexcept",
                "kind": "CXXMethodDecl",
                "is_static_method": True,
                "owner_type": "nscad::kernel::Geometry",
            },
            {
                "name": "signed_area",
                "qualified_name": "nscad::kernel::signed_area",
                "file": "nscad/src/geometry/Geometry.cpp",
                "line": 276,
                "end_line": 291,
                "signature": "double (std::span<const Point2D>) noexcept",
                "kind": "CXXMethodDecl",
                "is_static_method": True,
                "owner_type": "nscad::kernel::Geometry",
            },
        ],
    }
    if require_q5:
        d["review_requires_q5_probe"] = True
    return d


class Q5ProbeGatesTest(unittest.TestCase):
    def test_planner_q5_probe_copy_and_union_gates(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            pdir = Path(td)
            ev = pdir / "evidence"
            ev.mkdir()
            (pdir / "plan-prep.json").write_text(json.dumps(_prep_dict(True)), encoding="utf-8")

            plan_text = _sample_plan_text("EV:MEASURED evidence/p1-O0.txt:10 EV:MEASURED evidence/p1-O2.txt:10")
            q5_sha = plan_schema.q5_production_sha256(plan_text, "plan-v1.md")
            self.assertEqual(len(q5_sha), 64)

            # 1) Local same-signature copy in planner probe fails
            _write_probe_set(
                ev, "p1",
                "double postfix_angle(const Point2D& a, const Point2D& b) { return 0.0; }\n"
                "int main() { return (int)postfix_angle({}, {}); }\n",
                ["out=nan"],
                plan_name="plan-v1.md", q5_sha=q5_sha, link_patched=True,
            )
            ctx = evc.Ctx(ROOT, pdir, base_commit="be05970")
            tags, _ = evc.doc_tags(ctx, plan_text, "plan-v1.md")
            probs_copy = evc._check_plan_q5_probes(ctx, plan_text, "plan-v1.md", tags)
            self.assertTrue(any("reimplements a changed function" in p for p in probs_copy), probs_copy)

            # 2) Unpatched base-only probe (no --plan) fails when production Q5 op exists
            shutil.rmtree(ev)
            ev.mkdir()
            _write_probe_set(
                ev, "p1",
                "int main() { Geometry::angle({}, {}); Geometry::signed_area({}); }\n",
                ["out=0"],
                plan_name=None, q5_sha=None, link_patched=False,
            )
            ctx = evc.Ctx(ROOT, pdir, base_commit="be05970")
            tags, _ = evc.doc_tags(ctx, plan_text, "plan-v1.md")
            probs_unpatched = evc._check_plan_q5_probes(ctx, plan_text, "plan-v1.md", tags)
            self.assertTrue(any("cites no run_probe.py --plan" in p for p in probs_unpatched), probs_unpatched)

            # 3) Comment-only mention of changed function does NOT satisfy call check
            shutil.rmtree(ev)
            ev.mkdir()
            _write_probe_set(
                ev, "p1",
                "// Geometry::angle() and Geometry::signed_area() only in comment\nint main() { return 0; }\n",
                ["out=0"],
                plan_name="plan-v1.md", q5_sha=q5_sha, link_patched=True,
            )
            ctx = evc.Ctx(ROOT, pdir, base_commit="be05970")
            tags, _ = evc.doc_tags(ctx, plan_text, "plan-v1.md")
            probs_comment = evc._check_plan_q5_probes(ctx, plan_text, "plan-v1.md", tags)
            self.assertTrue(any("does not call changed function" in p for p in probs_comment), probs_comment)

            # 4) Stale q5_sha256 fails
            shutil.rmtree(ev)
            ev.mkdir()
            _write_probe_set(
                ev, "p1",
                "int main() { Geometry::angle({}, {}); Geometry::signed_area({}); }\n",
                ["out=0"],
                plan_name="plan-v1.md", q5_sha="0" * 64, link_patched=True,
            )
            ctx = evc.Ctx(ROOT, pdir, base_commit="be05970")
            tags, _ = evc.doc_tags(ctx, plan_text, "plan-v1.md")
            probs_stale = evc._check_plan_q5_probes(ctx, plan_text, "plan-v1.md", tags)
            self.assertTrue(any("does not match plan-v1.md non-test Q5 ops" in p for p in probs_stale), probs_stale)

            # 5) Two companion --plan drivers (each calls 1 changed function, union covers both) PASS
            shutil.rmtree(ev)
            ev.mkdir()
            plan_split = _sample_plan_text(
                "EV:MEASURED evidence/p1-O0.txt:10 EV:MEASURED evidence/p1-O2.txt:10 "
                "EV:MEASURED evidence/p2-O0.txt:10 EV:MEASURED evidence/p2-O2.txt:10"
            )
            q5_sha_split = plan_schema.q5_production_sha256(plan_split, "plan-v1.md")
            _write_probe_set(
                ev, "p1",
                "int main() { Geometry::angle({}, {}); }\n",
                ["angle=nan"],
                plan_name="plan-v1.md", q5_sha=q5_sha_split, link_patched=True,
            )
            _write_probe_set(
                ev, "p2",
                "int main() { Geometry::signed_area({}); }\n",
                ["area=nan"],
                plan_name="plan-v1.md", q5_sha=q5_sha_split, link_patched=True,
            )
            ctx = evc.Ctx(ROOT, pdir, base_commit="be05970")
            tags, _ = evc.doc_tags(ctx, plan_split, "plan-v1.md")
            self.assertEqual(evc._check_plan_q5_probes(ctx, plan_split, "plan-v1.md", tags), [])

            # 6) Legacy prep without review_requires_q5_probe skips cleanly
            (pdir / "plan-prep.json").write_text(json.dumps(_prep_dict(False)), encoding="utf-8")
            self.assertEqual(evc._check_plan_q5_probes(ctx, plan_text, "plan-v1.md", tags), [])

    def test_reviewer_pass_q5_probe_copy_union_and_oracle_measured_from(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            pdir = Path(td)
            ev = pdir / "evidence"
            ev.mkdir()
            (pdir / "plan-prep.json").write_text(json.dumps(_prep_dict(True)), encoding="utf-8")

            plan_text = _sample_plan_text("EV:MEASURED evidence/p1-O0.txt:10 EV:MEASURED evidence/p1-O2.txt:10")
            (pdir / "plan-v1.md").write_text(plan_text, encoding="utf-8")
            plan_sha = _sha(plan_text.encode("utf-8"))
            q5_sha = plan_schema.q5_production_sha256(plan_text, "plan-v1.md")

            review_text = "\n".join([
                "VERDICT: PASS",
                "PLAN-FILE: plan-v1.md",
                f"PLAN-SHA256: {plan_sha}",
                "",
                "- Post-fix angle checked. EV:MEASURED evidence/zrev-v1-a-O0.txt:10 EV:MEASURED evidence/zrev-v1-a-O2.txt:10",
                "- Post-fix signed_area checked. EV:MEASURED evidence/zrev-v1-b-O0.txt:10 EV:MEASURED evidence/zrev-v1-b-O2.txt:10",
                "- Oracle verified. EV:REFERENCE evidence/zrev-v1-o.ref.txt:5",
            ]) + "\n"

            body_a = ["angle=0.7853981633974483 nan inf dbl_max 1e8 -1e8"]
            body_b = ["signed_area=nan inf dbl_max 1e8 -1e8"]
            ref_lines = [
                "case 1 [c1] op=signed_area",
                "  area: measured 0.7853981633974483 | ref 0.7853981633974483 | abs 0 | rel 0 | ulp 0 | tol abs<=1e-12 -> WITHIN",
            ]
            valid_spec = {
                "cases": [
                    {
                        "id": "c1",
                        "op": "signed_area",
                        "pts": [[0, 0], [1, 0], [1, 1]],
                        "measured": {"area": "0.7853981633974483"},
                        "measured_from": "evidence/zrev-v1-a-O0.txt:10",
                    }
                ]
            }

            # Case A: Clean split companion Q5-tree drivers + valid measured_from -> PASS (0 problems)
            _write_probe_set(
                ev, "zrev-v1-a",
                "int main() { return (int)Geometry::angle({}, {}); }\n",
                body_a, plan_name="plan-v1.md", q5_sha=q5_sha, link_patched=True,
            )
            _write_probe_set(
                ev, "zrev-v1-b",
                "int main() { return (int)Geometry::signed_area({}); }\n",
                body_b, plan_name="plan-v1.md", q5_sha=q5_sha, link_patched=True,
            )
            _write_oracle_set(ev, "zrev-v1-o", valid_spec, ref_lines)
            ctx = evc.Ctx(ROOT, pdir, base_commit="be05970")
            _, probs_ok, _ = evc.check_review(ctx, review_text, "plan-review-v1.md")
            self.assertEqual(probs_ok, [])

            # Case B: Missing measured_from on post-fix oracle case -> FAIL
            spec_no_mf = json.loads(json.dumps(valid_spec))
            del spec_no_mf["cases"][0]["measured_from"]
            _write_oracle_set(ev, "zrev-v1-o", spec_no_mf, ref_lines)
            ctx = evc.Ctx(ROOT, pdir, base_commit="be05970")
            _, probs_no_mf, _ = evc.check_review(ctx, review_text, "plan-review-v1.md")
            self.assertTrue(any("without 'measured_from'" in p for p in probs_no_mf), probs_no_mf)

            # Case C: measured_from pointing to non-zrev file -> FAIL
            spec_bad_mf = json.loads(json.dumps(valid_spec))
            spec_bad_mf["cases"][0]["measured_from"] = "evidence/p1-O0.txt:10"
            _write_oracle_set(ev, "zrev-v1-o", spec_bad_mf, ref_lines)
            ctx = evc.Ctx(ROOT, pdir, base_commit="be05970")
            _, probs_bad_mf, _ = evc.check_review(ctx, review_text, "plan-review-v1.md")
            self.assertTrue(any("must point to a same-review zrev-v" in p for p in probs_bad_mf), probs_bad_mf)

            # Restore valid oracle, test Case D: unpatched base-linked zrev probe -> FAIL
            _write_oracle_set(ev, "zrev-v1-o", valid_spec, ref_lines)
            _write_probe_set(
                ev, "zrev-v1-a",
                "int main() { return (int)Geometry::angle({}, {}); }\n",
                body_a, plan_name=None, q5_sha=None, link_patched=False,
            )
            ctx = evc.Ctx(ROOT, pdir, base_commit="be05970")
            _, probs_unp, _ = evc.check_review(ctx, review_text, "plan-review-v1.md")
            self.assertTrue(any("cites unpatched probe" in p for p in probs_unp), probs_unp)

            # Case E: local postfix_ copy inside zrev-v1-a driver -> FAIL
            _write_probe_set(
                ev, "zrev-v1-a",
                "double postfix_angle(const Point2D& a, const Point2D& b) { return 0.0; }\n"
                "int main() { Geometry::angle({}, {}); return (int)postfix_angle({}, {}); }\n",
                body_a, plan_name="plan-v1.md", q5_sha=q5_sha, link_patched=True,
            )
            ctx = evc.Ctx(ROOT, pdir, base_commit="be05970")
            _, probs_lcopy, _ = evc.check_review(ctx, review_text, "plan-review-v1.md")
            self.assertTrue(any("reimplements a changed function" in p for p in probs_lcopy), probs_lcopy)

            # Case F: comment-only signed_area in zrev-v1-b -> FAIL union call check
            _write_probe_set(
                ev, "zrev-v1-a",
                "int main() { return (int)Geometry::angle({}, {}); }\n",
                body_a, plan_name="plan-v1.md", q5_sha=q5_sha, link_patched=True,
            )
            _write_probe_set(
                ev, "zrev-v1-b",
                "// Geometry::signed_area({}) in comment only\nint main() { return 0; }\n",
                body_b, plan_name="plan-v1.md", q5_sha=q5_sha, link_patched=True,
            )
            ctx = evc.Ctx(ROOT, pdir, base_commit="be05970")
            _, probs_comm, _ = evc.check_review(ctx, review_text, "plan-review-v1.md")
            self.assertTrue(any("does not call changed function 'signed_area'" in p for p in probs_comm), probs_comm)

            # Case G: calling poly.signed_area() or bare signed_area(region) does NOT satisfy Geometry::signed_area
            for wrong_call in (
                "int main() { Polygon2D poly; return (int)poly.signed_area(); }\n",
                "int main() { Region reg; return (int)signed_area(reg); }\n",
                "int main() { return (int)Polygon2D::signed_area(); }\n",
            ):
                _write_probe_set(
                    ev, "zrev-v1-b",
                    wrong_call,
                    body_b, plan_name="plan-v1.md", q5_sha=q5_sha, link_patched=True,
                )
                ctx = evc.Ctx(ROOT, pdir, base_commit="be05970")
                _, probs_wrong, _ = evc.check_review(ctx, review_text, "plan-review-v1.md")
                self.assertTrue(
                    any("does not call changed function 'signed_area'" in p for p in probs_wrong),
                    f"expected rejection for {wrong_call!r}, got {probs_wrong}",
                )

    def test_driver_calls_changed_fn_distinguishes_static_member_and_free(self) -> None:
        fn_static = {
            "name": "signed_area",
            "kind": "CXXMethodDecl",
            "is_static_method": True,
            "owner_type": "nscad::kernel::Geometry",
        }
        fn_member = {
            "name": "signed_area",
            "kind": "CXXMethodDecl",
            "is_static_method": False,
            "owner_type": "nscad::kernel::Polygon2D",
        }
        fn_free = {
            "name": "signed_area",
            "qualified_name": "nscad::kernel::signed_area",
            "kind": "FunctionDecl",
            "is_static_method": False,
            "owner_type": "",
        }
        with tempfile.TemporaryDirectory() as td:
            d = Path(td) / "drv.cpp"

            d.write_text("int main() { return (int)Geometry::signed_area(pts); }\n", encoding="utf-8")
            self.assertTrue(evc._driver_calls_changed_fn(d, fn_static))
            self.assertFalse(evc._driver_calls_changed_fn(d, fn_member))
            self.assertFalse(evc._driver_calls_changed_fn(d, fn_free))

            d.write_text("int main() { return (int)nscad::kernel::Geometry::signed_area(pts); }\n", encoding="utf-8")
            self.assertTrue(evc._driver_calls_changed_fn(d, fn_static))

            d.write_text("int main() { Polygon2D poly; return (int)poly.signed_area(); }\n", encoding="utf-8")
            self.assertFalse(evc._driver_calls_changed_fn(d, fn_static))
            self.assertTrue(evc._driver_calls_changed_fn(d, fn_member))
            self.assertFalse(evc._driver_calls_changed_fn(d, fn_free))

            d.write_text("int main() { Region r; return (int)r.signed_area(); }\n", encoding="utf-8")
            self.assertFalse(evc._driver_calls_changed_fn(d, fn_static))
            self.assertFalse(evc._driver_calls_changed_fn(d, fn_member))
            self.assertFalse(evc._driver_calls_changed_fn(d, fn_free))

            d.write_text("int main() { Region r; return (int)nscad::kernel::signed_area(r); }\n", encoding="utf-8")
            self.assertFalse(evc._driver_calls_changed_fn(d, fn_static))
            self.assertFalse(evc._driver_calls_changed_fn(d, fn_member))
            self.assertTrue(evc._driver_calls_changed_fn(d, fn_free))

            d.write_text("int main() { Region r; return (int)signed_area(r); }\n", encoding="utf-8")
            self.assertFalse(evc._driver_calls_changed_fn(d, fn_static))
            self.assertFalse(evc._driver_calls_changed_fn(d, fn_member))
            self.assertTrue(evc._driver_calls_changed_fn(d, fn_free))

            # Member method must bind receiver type: Polygon2D poly; Bounds2D bounds; bounds.area() MUST FAIL!
            fn_poly_area = {
                "name": "area",
                "kind": "CXXMethodDecl",
                "is_static_method": False,
                "owner_type": "nscad::kernel::Polygon2D",
            }
            d.write_text(
                "int main() { Polygon2D poly; Bounds2D bounds; return (int)bounds.area(); }\n",
                encoding="utf-8",
            )
            self.assertFalse(evc._driver_calls_changed_fn(d, fn_poly_area))

            # Untyped auto from unknown factory is fail-closed
            d.write_text(
                "int main() { Polygon2D unused; auto x = make_box(); return (int)x.area(); }\n",
                encoding="utf-8",
            )
            self.assertFalse(evc._driver_calls_changed_fn(d, fn_poly_area))

            # Real Polygon2D receivers pass: direct var, auto=Polygon2D{...}, temp, vector, optional
            for valid_src in (
                "int main() { Polygon2D poly; Bounds2D bounds; return (int)poly.area(); }\n",
                "int main() { Polygon2D a, poly; return (int)poly.area(); }\n",
                "int main() { auto poly = Polygon2D{{{0,0},{1,0},{1,1}}}; return (int)poly.area(); }\n",
                "int main() { return (int)Polygon2D{{{0,0},{1,0},{1,1}}}.area(); }\n",
                "int main() { std::vector<Polygon2D> ps; return (int)ps[0].area(); }\n",
                "int main() { std::vector<Polygon2D> ps; for (const auto& p : ps) { (void)p.area(); } }\n",
                "int main() { std::optional<Polygon2D> op; return (int)op->area(); }\n",
            ):
                d.write_text(valid_src, encoding="utf-8")
                self.assertTrue(evc._driver_calls_changed_fn(d, fn_poly_area), valid_src)

            # Fail-closed when kind / owner_type / is_static_method are missing on a flagged prep
            d.write_text("int main() { return (int)Geometry::signed_area(pts); }\n", encoding="utf-8")
            self.assertFalse(evc._driver_calls_changed_fn(d, {"name": "signed_area"}))
            self.assertIsNotNone(evc._changed_fn_call_metadata_problem({"name": "signed_area"}))
            self.assertFalse(evc._driver_calls_changed_fn(d, {"name": "signed_area", "kind": "CXXMethodDecl", "is_static_method": True}))
            self.assertIsNotNone(evc._changed_fn_call_metadata_problem({"name": "signed_area", "kind": "CXXMethodDecl", "is_static_method": True}))
            self.assertFalse(evc._driver_calls_changed_fn(d, {"name": "signed_area", "kind": "CXXMethodDecl", "owner_type": "nscad::kernel::Geometry"}))
            self.assertIsNotNone(evc._changed_fn_call_metadata_problem({"name": "signed_area", "kind": "CXXMethodDecl", "owner_type": "nscad::kernel::Geometry"}))

            # 1) FunctionDecl arbitrary nested namespace from qualified_name (attribute_ops::)
            fn_attr = {
                "name": "explode_attributes_to_text",
                "qualified_name": "nscad::kernel::attribute_ops::explode_attributes_to_text",
                "kind": "FunctionDecl",
                "is_static_method": False,
                "owner_type": "",
            }
            for good_ns in (
                "int main() { attribute_ops::explode_attributes_to_text(a, b); }\n",
                "int main() { kernel::attribute_ops::explode_attributes_to_text(a, b); }\n",
                "int main() { nscad::kernel::attribute_ops::explode_attributes_to_text(a, b); }\n",
                "int main() { explode_attributes_to_text(a, b); }\n",
            ):
                d.write_text(good_ns, encoding="utf-8")
                self.assertTrue(evc._driver_calls_changed_fn(d, fn_attr), good_ns)
            for bad_ns in (
                "int main() { OtherClass::explode_attributes_to_text(a, b); }\n",
                "int main() { obj.explode_attributes_to_text(a, b); }\n",
            ):
                d.write_text(bad_ns, encoding="utf-8")
                self.assertFalse(evc._driver_calls_changed_fn(d, fn_attr), bad_ns)

            # 2) Constructor, destructor, and conversion without owner_type (exact codebase_index.json shape)
            fn_ctor = {
                "name": "CadDatabase",
                "qualified_name": "nscad::kernel::CadDatabase::CadDatabase",
                "kind": "CXXConstructorDecl",
                "is_static_method": False,
                "owner_type": "",
            }
            self.assertIsNone(evc._changed_fn_call_metadata_problem(fn_ctor))
            for good_ctor in (
                "int main() { CadDatabase db; return 0; }\n",
                "int main() { CadDatabase db{}; return 0; }\n",
                "int main() { auto p = std::make_unique<CadDatabase>(); return 0; }\n",
            ):
                d.write_text(good_ctor, encoding="utf-8")
                self.assertTrue(evc._driver_calls_changed_fn(d, fn_ctor), good_ctor)
            d.write_text("int main() { CadDatabase* p = nullptr; (void)p; return 0; }\n", encoding="utf-8")
            self.assertFalse(evc._driver_calls_changed_fn(d, fn_ctor))

            fn_dtor = {
                "name": "~SpatialIndex",
                "qualified_name": "nscad::kernel::~SpatialIndex",
                "kind": "CXXDestructorDecl",
                "is_static_method": False,
                "owner_type": "",
            }
            self.assertIsNone(evc._changed_fn_call_metadata_problem(fn_dtor))
            d.write_text("int main() { SpatialIndex idx; return 0; }\n", encoding="utf-8")
            self.assertTrue(evc._driver_calls_changed_fn(d, fn_dtor))
            d.write_text("int main() { SpatialIndex* p = nullptr; (void)p; return 0; }\n", encoding="utf-8")
            self.assertFalse(evc._driver_calls_changed_fn(d, fn_dtor))

            fn_conv = {
                "name": "operator bool",
                "qualified_name": "nscad::kernel::PersistenceResult::operator bool",
                "kind": "CXXConversionDecl",
                "is_static_method": False,
                "owner_type": "",
            }
            self.assertIsNone(evc._changed_fn_call_metadata_problem(fn_conv))
            for good_conv in (
                "int main() { PersistenceResult r; if (r) return 1; return 0; }\n",
                "int main() { PersistenceResult r; return static_cast<bool>(r) ? 1 : 0; }\n",
                "int main() { PersistenceResult r; return !r ? 1 : 0; }\n",
            ):
                d.write_text(good_conv, encoding="utf-8")
                self.assertTrue(evc._driver_calls_changed_fn(d, fn_conv), good_conv)
            d.write_text("int main() { PersistenceResult r; bool ok = true; if (ok) return 1; (void)r; }\n", encoding="utf-8")
            self.assertFalse(evc._driver_calls_changed_fn(d, fn_conv))

            # 3) Overloaded operators: operator[], operator=, operator+=, operator+, operator==
            fn_index = {
                "name": "operator[]",
                "qualified_name": "nscad::kernel::Polygon2D::operator[]",
                "kind": "CXXMethodDecl",
                "is_static_method": False,
                "owner_type": "nscad::kernel::Polygon2D",
            }
            d.write_text("int main() { Polygon2D poly; auto p = poly[0]; return (int)p.x; }\n", encoding="utf-8")
            self.assertTrue(evc._driver_calls_changed_fn(d, fn_index))
            d.write_text("int main() { Polygon2D poly; Bounds2D bounds[2]; (void)bounds[0]; (void)poly; }\n", encoding="utf-8")
            self.assertFalse(evc._driver_calls_changed_fn(d, fn_index))
            d.write_text("int main() { Polygon2D arr[2]; (void)arr; }\n", encoding="utf-8")
            self.assertFalse(evc._driver_calls_changed_fn(d, fn_index))

            fn_assign = {
                "name": "operator=",
                "qualified_name": "nscad::kernel::SpatialIndex::operator=",
                "kind": "CXXMethodDecl",
                "is_static_method": False,
                "owner_type": "nscad::kernel::SpatialIndex",
            }
            d.write_text("int main() { SpatialIndex a, b; a = std::move(b); return 0; }\n", encoding="utf-8")
            self.assertTrue(evc._driver_calls_changed_fn(d, fn_assign))
            d.write_text("int main() { SpatialIndex a; Bounds2D b, c; b = c; (void)a; }\n", encoding="utf-8")
            self.assertFalse(evc._driver_calls_changed_fn(d, fn_assign))
            d.write_text("int main() { SpatialIndex a = b; return 0; }\n", encoding="utf-8")
            self.assertFalse(evc._driver_calls_changed_fn(d, fn_assign))

            fn_mul_eq = {
                "name": "operator*=",
                "qualified_name": "nscad::kernel::Transform2D::operator*=",
                "kind": "CXXMethodDecl",
                "is_static_method": False,
                "owner_type": "nscad::kernel::Transform2D",
            }
            d.write_text("int main() { Transform2D t1, t2; t1 *= t2; return 0; }\n", encoding="utf-8")
            self.assertTrue(evc._driver_calls_changed_fn(d, fn_mul_eq))
            d.write_text("int main() { Transform2D t1; double x = 1.0; x *= 2.0; (void)t1; }\n", encoding="utf-8")
            self.assertFalse(evc._driver_calls_changed_fn(d, fn_mul_eq))

    def test_all_live_core_ast_functions_pass_call_metadata_check(self) -> None:
        idx_path = ROOT / "wiki" / "_generated" / "codebase_index.json"
        if not idx_path.is_file():
            self.skipTest("codebase_index.json not present")
        idx = json.loads(idx_path.read_text(encoding="utf-8"))
        core_defs = [
            f for f in idx.get("functions", [])
            if f.get("layer") in ("src", "include") and f.get("is_definition")
        ]
        self.assertGreater(len(core_defs), 500)
        bad = []
        for fn in core_defs:
            err = evc._changed_fn_call_metadata_problem(fn)
            if err:
                bad.append((fn.get("qualified_name"), fn.get("kind"), fn.get("file"), fn.get("line"), err))
        self.assertEqual(bad, [], f"core AST functions failed call metadata check: {bad[:10]}")

    def test_internal_linkage_per_symbol_probe_entries(self) -> None:
        fn_add_chunk = {
            "name": "add_chunk",
            "qualified_name": "nscad::kernel::(anon)::add_chunk",
            "kind": "FunctionDecl",
            "is_static_method": False,
            "owner_type": "",
            "internal_linkage": True,
            "probe_entry_functions": [{
                "name": "normalize_angle",
                "qualified_name": "nscad::kernel::normalize_angle",
                "kind": "CXXMethodDecl",
                "is_static_method": True,
                "owner_type": "nscad::kernel::Geometry",
            }],
        }
        fn_chord_frame = {
            "name": "chord_frame",
            "qualified_name": "nscad::kernel::(anon)::chord_frame",
            "kind": "FunctionDecl",
            "is_static_method": False,
            "owner_type": "",
            "internal_linkage": True,
            "probe_entry_functions": [
                {
                    "name": "tessellate_bulge",
                    "qualified_name": "nscad::kernel::tessellate_bulge",
                    "kind": "CXXMethodDecl",
                    "is_static_method": True,
                    "owner_type": "nscad::kernel::Geometry",
                },
                {
                    "name": "arc_segment_bounds",
                    "qualified_name": "nscad::kernel::arc_segment_bounds",
                    "kind": "CXXMethodDecl",
                    "is_static_method": True,
                    "owner_type": "nscad::kernel::Geometry",
                },
            ],
        }
        with tempfile.TemporaryDirectory() as td:
            d1 = Path(td) / "drv1.cpp"
            d2 = Path(td) / "drv2.cpp"
            # Calling only Geometry::normalize_angle satisfies add_chunk, NOT chord_frame!
            d1.write_text("int main() { return (int)Geometry::normalize_angle(1e8); }\n", encoding="utf-8")
            ok_ac, err_ac = evc._drivers_cover_changed_fn([d1], fn_add_chunk)
            self.assertTrue(ok_ac, err_ac)
            ok_cf, err_cf = evc._drivers_cover_changed_fn([d1], fn_chord_frame)
            self.assertFalse(ok_cf)
            self.assertIn("chord_frame", err_cf)
            self.assertIn("tessellate_bulge", err_cf)

            # Adding companion driver calling Geometry::tessellate_bulge satisfies chord_frame too
            d2.write_text("int main() { (void)Geometry::tessellate_bulge({}, {}, 0.5, 1e-3); }\n", encoding="utf-8")
            ok_cf2, err_cf2 = evc._drivers_cover_changed_fn([d1, d2], fn_chord_frame)
            self.assertTrue(ok_cf2, err_cf2)

            # Empty probe_entry_functions on internal_linkage=True is fail-closed
            fn_empty = dict(fn_add_chunk, probe_entry_functions=[])
            ok_emp, err_emp = evc._drivers_cover_changed_fn([d1, d2], fn_empty)
            self.assertFalse(ok_emp)
            self.assertIn("fail-closed", err_emp)

    def test_live_run_probe_with_plan_and_rerun_verification(self) -> None:
        # Pin be05970 where Geometry::angle sits at Geometry.cpp:293-295 without a non-finite gate
        rc_chk = subprocess.run(
            ["git", "-C", str(ROOT), "rev-parse", "--verify", "be05970^{commit}"],
            capture_output=True, text=True,
        )
        if rc_chk.returncode != 0:
            self.skipTest("be05970 commit not available")
        base_commit = "be05970"
        with tempfile.TemporaryDirectory(prefix="nscad-q5-probe-e2e-") as td:
            pdir = Path(td)
            ev = pdir / "evidence"
            ev.mkdir()
            plan_path = pdir / "plan-v1.md"
            plan_text = "\n".join([
                "# Live Q5 Probe E2E Plan",
                "",
                "- **Plan Status:** `DRAFT`",
                "- **Plan Format:** `plan-v2-schema`",
                "",
                "## Files Permitted to Edit in Phase 4",
                "",
                "- `nscad/src/geometry/Geometry.cpp`",
                "",
                "### Q5. Exact code change",
                "",
                "#### OP: REPLACE",
                "- **FILE:** `nscad/src/geometry/Geometry.cpp`",
                "- **LINES:** `293-295`",
                "- **REPLACEMENT:**",
                "```cpp",
                "double Geometry::angle(const Point2D& from, const Point2D& to) noexcept {",
                "    if (!std::isfinite(from.x) || !std::isfinite(from.y) || !std::isfinite(to.x) || !std::isfinite(to.y)) {",
                "        return std::numeric_limits<double>::quiet_NaN();",
                "    }",
                "    return std::atan2(to.y - from.y, to.x - from.x);",
                "}",
                "```",
            ]) + "\n"
            plan_path.write_text(plan_text, encoding="utf-8")
            expected_q5_sha = plan_schema.q5_production_sha256(plan_text, "plan-v1.md")

            driver = pdir / "drv_angle.cpp"
            driver.write_text(
                "\n".join([
                    "#include <cmath>",
                    "#include <iostream>",
                    "#include <limits>",
                    '#include "nscad/geometry.hpp"',
                    "int main() {",
                    "    using namespace nscad::kernel;",
                    "    const double inf = std::numeric_limits<double>::infinity();",
                    "    double a = Geometry::angle(Point2D{inf, 0.0}, Point2D{0.0, 0.0});",
                    '    std::cout << "angle_inf_isnan=" << (std::isnan(a) ? 1 : 0) << "\\n";',
                    "    return 0;",
                    "}",
                ]) + "\n",
                encoding="utf-8",
            )
            proc = subprocess.run(
                [
                    sys.executable, str(SCRIPTS / "run_probe.py"),
                    "--driver", str(driver),
                    "--evidence-dir", str(ev),
                    "--name", "zrev-v1-live",
                    "--commit", base_commit,
                    "--plan", str(plan_path),
                    "--root", str(ROOT),
                ],
                capture_output=True, text=True,
            )
            self.assertEqual(proc.returncode, 0, proc.stdout + proc.stderr)
            o0 = (ev / "zrev-v1-live-O0.txt").read_text(encoding="utf-8")
            o2 = (ev / "zrev-v1-live-O2.txt").read_text(encoding="utf-8")
            self.assertIn(f"commit: {base_commit}", o0)
            self.assertIn("plan: plan-v1.md\n", o0)
            self.assertIn(f"q5_sha256: {expected_q5_sha}\n", o0)
            self.assertIn(f"-plan-{expected_q5_sha[:12]}/build-O0/libnscad_kernel.a", o0)
            # Patched Geometry::angle returns NaN on +Inf input (base returned atan2(0, -inf) = pi)
            self.assertIn("angle_inf_isnan=1\n", o0)
            self.assertIn("angle_inf_isnan=1\n", o2)

            # rerun_probe_problems must resolve plan-v1.md from header and match byte-for-byte
            ctx = evc.Ctx(ROOT, pdir, base_commit=base_commit)
            sets, set_probs = evc.evidence_sets(ctx)
            self.assertEqual(set_probs, [])
            self.assertEqual(evc.rerun_probe_problems(ctx, sets), [])

    def test_apply_plan_q5_and_post_p4_equality_check(self) -> None:
        with tempfile.TemporaryDirectory(prefix="nscad-apply-q5-test-") as td:
            repo = Path(td)
            subprocess.run(["git", "init", "-q"], cwd=repo, check=True)
            subprocess.run(["git", "config", "user.email", "t@example.com"], cwd=repo, check=True)
            subprocess.run(["git", "config", "user.name", "Test"], cwd=repo, check=True)
            src = repo / "nscad" / "src" / "demo.cpp"
            src.parent.mkdir(parents=True)
            src.write_text("int foo(int x) {\n    return x;\n}\n", encoding="utf-8")
            (repo / "nscad" / "CMakeLists.txt").write_text("cmake_minimum_required(VERSION 3.20)\n", encoding="utf-8")
            subprocess.run(["git", "add", "nscad/src/demo.cpp", "nscad/CMakeLists.txt"], cwd=repo, check=True)
            subprocess.run(["git", "commit", "-q", "-m", "base"], cwd=repo, check=True)
            base_sha = subprocess.check_output(
                ["git", "-C", str(repo), "log", "-1", "--format=%h", "--", "nscad"],
                text=True,
            ).strip()

            def mk_plan(status: str, lines: str = "1-3", current: str | None = None) -> Path:
                p = repo / "actions" / f"plan-{status.lower()}.md"
                p.parent.mkdir(parents=True, exist_ok=True)
                body = [
                    "# Demo Plan",
                    "",
                    f"- **Plan Status:** `{status}`",
                    "- **Plan Format:** `plan-v2-schema`",
                    "",
                    "## Files Permitted to Edit in Phase 4",
                    "",
                    "- `nscad/src/demo.cpp`",
                    "",
                    "### Q5. Exact code change",
                    "",
                    "#### OP: REPLACE",
                    "- **FILE:** `nscad/src/demo.cpp`",
                    "- **LINES:** `1-3`",
                ]
                if current is not None:
                    body += ["- **CURRENT:**", "```cpp", current, "```"]
                body += [
                    "- **REPLACEMENT:**",
                    "```cpp",
                    "int foo(int x) {",
                    "    return x + 1;",
                    "}",
                    "```",
                ]
                p.write_text("\n".join(body) + "\n", encoding="utf-8")
                return p

            # 1) Refuses DRAFT
            draft_p = mk_plan("DRAFT")
            with self.assertRaises(apply_plan_q5.Refused) as ctx_d:
                apply_plan_q5.apply_approved_plan(repo, draft_p)
            self.assertIn("APPROVED", str(ctx_d.exception))

            # 2) Refuses Q5 mismatch (CURRENT wrong), leaving nscad/ completely untouched
            bad_p = mk_plan("APPROVED", current="int wrong() {}")
            with self.assertRaises(apply_plan_q5.Refused):
                apply_plan_q5.apply_approved_plan(repo, bad_p)
            self.assertEqual(src.read_text(encoding="utf-8"), "int foo(int x) {\n    return x;\n}\n")

            # 3) Refuses dirty nscad/
            src.write_text("// dirty\n", encoding="utf-8")
            good_p = mk_plan("APPROVED")
            with self.assertRaises(apply_plan_q5.Refused) as ctx_dirty:
                apply_plan_q5.apply_approved_plan(repo, good_p)
            self.assertIn("not clean", str(ctx_dirty.exception))
            subprocess.run(["git", "checkout", "--", "nscad/src/demo.cpp"], cwd=repo, check=True)

            # 4) Applies APPROVED plan cleanly
            touched = apply_plan_q5.apply_approved_plan(repo, good_p)
            self.assertEqual(touched, ["nscad/src/demo.cpp"])
            self.assertEqual(src.read_text(encoding="utf-8"), "int foo(int x) {\n    return x + 1;\n}\n")

            # 5) gate_phase.verify_nscad_matches_approved_plan passes on exact match, fails on drift or extra file
            ok, msg = gate_phase.verify_nscad_matches_approved_plan(
                repo, good_p, ["nscad/src/demo.cpp"], base_commit=base_sha
            )
            self.assertTrue(ok, msg)

            ok_extra, msg_extra = gate_phase.verify_nscad_matches_approved_plan(
                repo, good_p, ["nscad/src/demo.cpp", "nscad/src/other.cpp"], base_commit=base_sha
            )
            self.assertFalse(ok_extra)
            self.assertIn("extra=nscad/src/other.cpp", msg_extra)

            src.write_text("int foo(int x) {\n    return x + 2;\n}\n", encoding="utf-8")
            ok_drift, msg_drift = gate_phase.verify_nscad_matches_approved_plan(
                repo, good_p, ["nscad/src/demo.cpp"], base_commit=base_sha
            )
            self.assertFalse(ok_drift)
            self.assertIn("differs", msg_drift)


if __name__ == "__main__":
    unittest.main()
