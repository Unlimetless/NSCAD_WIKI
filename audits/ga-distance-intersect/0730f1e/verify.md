# Verification report: ga-distance-intersect

Verifier role: independent internal technical verification of repaired `internal.md` against `nscad/`.
Input directory: `audits/ga-distance-intersect/0730f1e/`
Unit id: `ga-distance-intersect`; `query_index.py --tests geometry`
source_commit: `0730f1e` (`git log -1 --format=%h -- nscad` -> 0730f1e)
Compiler: Apple clang version 21.0.0 (clang-2100.1.1.101), arm64-apple-darwin27.2.0
`nscad/` and NSCAD_WIKI were read-only. `research.md` was not read.
Citation shorthand: `internal.md:N` means `audits/ga-distance-intersect/0730f1e/internal.md` line N.

Every verifier probe driver sha256 differs from every driver sha256 cited in `internal.md`.

## Method

1. Read `internal.md`, `reproduce.md`, `na-justified.md`, `tables/cells.tsv`, probe-matrix `passes/probe-matrix/b*/cells.md`, and cited `nscad/` line ranges.
2. Read `lessons.md` in full (Kernel Design Tree and all `LES-*` entries).
3. Replayed the internal `ga_b1_matrix` evidence set via `reproduce.md` (exploration only; not cited).
4. Wrote eleven independent C++ probe drivers under `/tmp/` (copies in `evidence/src/vf_gadi_*.cpp`) and ran each with `scripts/run_probe.py` into `evidence/`.
5. Ran four `scripts/ref_oracle.py` specs from `/tmp/` (`vf_ref_contracts.json`, `vf_ref_window.json`, `vf_ref_overlap.json`, `vf_ref_scale.json`).

### Commands executed (representative)

```text
cd /Users/ibrahim/NSCAD_WIKI && git log -1 --format=%h -- nscad
python3 scripts/query_index.py --tests geometry
python3 scripts/run_probe.py --driver audits/ga-distance-intersect/0730f1e/evidence/src/vf_gadi_contracts.cpp --evidence-dir audits/ga-distance-intersect/0730f1e/evidence --name vf_gadi_contracts
python3 scripts/run_probe.py --driver audits/ga-distance-intersect/0730f1e/evidence/src/vf_gadi_sib.cpp --evidence-dir audits/ga-distance-intersect/0730f1e/evidence --name vf_gadi_sib
python3 scripts/run_probe.py --driver audits/ga-distance-intersect/0730f1e/evidence/src/vf_gadi_nonfinite.cpp --evidence-dir audits/ga-distance-intersect/0730f1e/evidence --name vf_gadi_nonfinite
python3 scripts/run_probe.py --driver audits/ga-distance-intersect/0730f1e/evidence/src/vf_gadi_window.cpp --evidence-dir audits/ga-distance-intersect/0730f1e/evidence --name vf_gadi_window
python3 scripts/run_probe.py --driver audits/ga-distance-intersect/0730f1e/evidence/src/vf_gadi_helpers.cpp --evidence-dir audits/ga-distance-intersect/0730f1e/evidence --name vf_gadi_helpers
python3 scripts/run_probe.py --driver audits/ga-distance-intersect/0730f1e/evidence/src/vf_gadi_scale.cpp --evidence-dir audits/ga-distance-intersect/0730f1e/evidence --name vf_gadi_scale
python3 scripts/run_probe.py --driver audits/ga-distance-intersect/0730f1e/evidence/src/vf_gadi_f07.cpp --evidence-dir audits/ga-distance-intersect/0730f1e/evidence --name vf_gadi_f07
python3 scripts/run_probe.py --driver audits/ga-distance-intersect/0730f1e/evidence/src/vf_gadi_inf_cells.cpp --evidence-dir audits/ga-distance-intersect/0730f1e/evidence --name vf_gadi_inf_cells
python3 scripts/run_probe.py --driver audits/ga-distance-intersect/0730f1e/evidence/src/vf_gadi_symmetry.cpp --evidence-dir audits/ga-distance-intersect/0730f1e/evidence --name vf_gadi_symmetry
python3 scripts/run_probe.py --driver audits/ga-distance-intersect/0730f1e/evidence/src/vf_gadi_overlap_bool.cpp --evidence-dir audits/ga-distance-intersect/0730f1e/evidence --name vf_gadi_overlap_bool
python3 scripts/run_probe.py --driver audits/ga-distance-intersect/0730f1e/evidence/src/vf_gadi_extra.cpp --evidence-dir audits/ga-distance-intersect/0730f1e/evidence --name vf_gadi_extra
python3 scripts/ref_oracle.py --spec /tmp/vf_ref_contracts.json --evidence-dir audits/ga-distance-intersect/0730f1e/evidence --name vf_ref_contracts
python3 scripts/ref_oracle.py --spec /tmp/vf_ref_window.json --evidence-dir audits/ga-distance-intersect/0730f1e/evidence --name vf_ref_window
python3 scripts/ref_oracle.py --spec /tmp/vf_ref_overlap.json --evidence-dir audits/ga-distance-intersect/0730f1e/evidence --name vf_ref_overlap
python3 scripts/ref_oracle.py --spec /tmp/vf_ref_scale.json --evidence-dir audits/ga-distance-intersect/0730f1e/evidence --name vf_ref_scale
python3 scripts/evidence_check.py --kind verify audits/ga-distance-intersect/0730f1e/verify.md
```

Full compile lines for each probe are in `evidence/vf_gadi_*.commands.txt`.

## NA_JUSTIFIED cells

`na-justified.md` lists no cell ids (header only). No `NA_JUSTIFIED` rows required.

## Lessons applied

| Lesson / Tree | How it changed probes or verdict | Evidence |
| --- | --- | --- |
| LES-POLICY-004 | Compared parallel test form and class-8 swap asymmetry on `segments_overlap` | EV:SOURCE LES-POLICY-004 EV:MEASURED evidence/vf_gadi_symmetry-O0.txt:13-15 EV:MEASURED evidence/vf_gadi_symmetry-O0.txt:17-18 |
| LES-POLICY-005 | Length-scaled `param_on_segment` vs dimensionless `intersect_segments` window; oracle on 1e6 m miss | EV:SOURCE LES-POLICY-005 EV:MEASURED evidence/vf_gadi_window-O0.txt:13-14 EV:REFERENCE evidence/vf_ref_window.ref.txt:9 EV:REFERENCE evidence/vf_ref_window.ref.txt:21 |
| LES-POLICY-006 | Unit has no caller error-bound argument; `intersect_segments` clamp is kernel-side only | EV:SOURCE LES-POLICY-006 EV:MEASURED evidence/vf_gadi_window-O0.txt:19 |
| LES-POLICY-007 | No point-count API in unit; lesson does not apply to defect classification | EV:SOURCE LES-POLICY-007 EV:SOURCE nscad/src/geometry/Geometry.cpp:58-176 |
| LES-POLICY-009 | No checked conversions in unit bodies | EV:SOURCE LES-POLICY-009 EV:SOURCE nscad/src/geometry/Geometry.cpp:58-176 |
| LES-POLICY-011 | Confirmed direct geometry tests do not pin a known unit-function defect value | EV:SOURCE LES-POLICY-011 EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:104-107 |
| LES-MATH-009 | Measured `Geometry::distance` against oracle; sqrt path acknowledged | EV:SOURCE LES-MATH-009 EV:MEASURED evidence/vf_gadi_contracts-O0.txt:16 EV:REFERENCE evidence/vf_ref_contracts.ref.txt:8 |
| Tree-2.1 | Non-finite rejection split: bool intersections vs numeric propagators | EV:SOURCE Tree-2.1 EV:MEASURED evidence/vf_gadi_helpers-2-O0.txt:20 EV:MEASURED evidence/vf_gadi_nonfinite-O0.txt:30-33 |
| Tree-2.2 | NaN query on segment returns full NaN point from `closest_point_on_segment` | EV:SOURCE Tree-2.2 EV:MEASURED evidence/vf_gadi_helpers-2-O0.txt:16-17 |
| Tree-3.1 | `segments_overlap` vs intersection siblings on non-finite p4 | EV:SOURCE Tree-3.1 EV:MEASURED evidence/vf_gadi_nonfinite-O0.txt:13-18 EV:MEASURED evidence/vf_gadi_nonfinite-O0.txt:30-33 |

## Coverage sweep

Listed all seven public unit functions from `nscad/include/nscad/geometry.hpp` and `nscad/src/geometry/Geometry.cpp` (`finite_pt`, `distance`, `closest_point_on_segment`, `distance_to_segment`, `intersect_lines`, `intersect_segments`, `segments_overlap`) with every argument and `out_intersection` output parameter. Cross-checked against `tables/cells.tsv` and four probe-matrix batches (203 matrix rows in `passes/probe-matrix/b1`..`b4`). No missing function, argument, or class cell; no empty `NA_JUSTIFIED` without reason. Verifier spot-checked `NA_SCRIPT` class-6/7 rows on scalar functions. No additional gap required independent probes beyond the matrix-equivalent `vf_gadi_*` sweeps.

## Oracle-math contracts (internal.md:251-263)

| internal.md | Claim | Verdict | Evidence |
| --- | --- | --- | --- |
| :251 | F01 `finite_pt` observed through `intersect_lines`: finite diagonal ok, NaN and +Inf rejected | VERIFIED | EV:MEASURED evidence/vf_gadi_contracts-O0.txt:13-15 EV:MEASURED evidence/vf_gadi_contracts-O2.txt:13-15 EV:SOURCE nscad/src/geometry/Geometry.cpp:18 EV:SOURCE nscad/src/geometry/Geometry.cpp:91 |
| :253 | F02 `distance` matches exact-rational oracle on three finite pairs | VERIFIED | EV:MEASURED evidence/vf_gadi_contracts-O0.txt:16-18 EV:MEASURED evidence/vf_gadi_contracts-O2.txt:16-18 EV:REFERENCE evidence/vf_ref_contracts.ref.txt:8 EV:REFERENCE evidence/vf_ref_contracts.ref.txt:10 EV:REFERENCE evidence/vf_ref_contracts.ref.txt:12 |
| :255 | F03 `closest_point_on_segment` returns clamped feet on horizontal segment | VERIFIED | EV:MEASURED evidence/vf_gadi_contracts-O0.txt:22-25 EV:MEASURED evidence/vf_gadi_contracts-O2.txt:22-25 EV:SOURCE nscad/src/geometry/Geometry.cpp:62 |
| :257 | F04 `distance_to_segment` interior and endpoint distances | VERIFIED | EV:MEASURED evidence/vf_gadi_contracts-O0.txt:26-28 EV:MEASURED evidence/vf_gadi_contracts-O2.txt:26-28 EV:MEASURED evidence/vf_gadi_extra-O0.txt:14 |
| :259 | F05 `intersect_lines` diagonal and extension hits match oracle | VERIFIED | EV:MEASURED evidence/vf_gadi_contracts-O0.txt:29-31 EV:MEASURED evidence/vf_gadi_contracts-O2.txt:29-31 EV:REFERENCE evidence/vf_ref_contracts.ref.txt:15 EV:REFERENCE evidence/vf_ref_contracts.ref.txt:21 |
| :261 | F06 `intersect_segments` interior cross and collinear disjoint | VERIFIED | EV:MEASURED evidence/vf_gadi_contracts-O0.txt:32-34 EV:MEASURED evidence/vf_gadi_contracts-O2.txt:32-34 EV:REFERENCE evidence/vf_ref_contracts.ref.txt:27 |
| :263 | F07 `segments_overlap` overlap, disjoint, touch | VERIFIED | EV:MEASURED evidence/vf_gadi_contracts-O0.txt:35-37 EV:MEASURED evidence/vf_gadi_contracts-O2.txt:35-37 EV:REFERENCE evidence/vf_ref_overlap.ref.txt:9 EV:REFERENCE evidence/vf_ref_overlap.ref.txt:17 |

## Sibling pass summaries (internal.md:271-283)

| internal.md | Claim | Verdict | Evidence |
| --- | --- | --- | --- |
| :271 | F01 `finite_pt` gating on intersections only; numeric siblings propagate | VERIFIED | EV:MEASURED evidence/vf_gadi_sib-O0.txt:13-15 EV:MEASURED evidence/vf_gadi_contracts-O0.txt:20-21 EV:SOURCE Tree-2.1 |
| :273 | F02 distance swap-symmetric; span 2e8; NaN/Inf propagate | VERIFIED | EV:MEASURED evidence/vf_gadi_sib-O0.txt:18-21 EV:MEASURED evidence/vf_gadi_contracts-O0.txt:20-21 |
| :275 | F03 closest-point matches helper on finite inputs; NaN query differs | VERIFIED | EV:MEASURED evidence/vf_gadi_sib-O0.txt:22-24 EV:MEASURED evidence/vf_gadi_helpers-2-O0.txt:16-19 EV:SOURCE Tree-2.2 |
| :277 | F04 `distance_to_segment` equals distance to closest foot | VERIFIED | EV:MEASURED evidence/vf_gadi_sib-O0.txt:25-28 EV:MEASURED evidence/vf_gadi_extra-O0.txt:14 |
| :279 | F05 lines vs segments: extension accepted only on lines | VERIFIED | EV:MEASURED evidence/vf_gadi_sib-O0.txt:29 EV:MEASURED evidence/vf_gadi_contracts-O0.txt:30-31 EV:MEASURED evidence/vf_gadi_contracts-O0.txt:33 |
| :281 | F06 dimensionless window accepts 0.5 m miss on 1e6 m segment (defect) | VERIFIED | EV:MEASURED evidence/vf_gadi_window-O0.txt:13-14 EV:MEASURED evidence/vf_gadi_window-O2.txt:13-14 EV:REFERENCE evidence/vf_ref_window.ref.txt:9 EV:REFERENCE evidence/vf_ref_window.ref.txt:21 EV:SOURCE nscad/src/geometry/Geometry.cpp:133-135 |
| :283 | F07 `segments_overlap` returns true with non-finite p4 on overlapping pair | VERIFIED | EV:MEASURED evidence/vf_gadi_nonfinite-O0.txt:13-18 EV:MEASURED evidence/vf_gadi_nonfinite-O0.txt:21-22 EV:MEASURED evidence/vf_gadi_overlap_bool-O0.txt:22 |

## Findings and WRONG cells (internal.md:287-289, :543-571, helpers :312-323)

| internal.md | Claim | Verdict | Evidence |
| --- | --- | --- | --- |
| :287 | FINDING F-1 (siblings): `segments_overlap` true with NaN/Inf p4 while intersections reject | VERIFIED | EV:MEASURED evidence/vf_gadi_nonfinite-O0.txt:13-18 EV:MEASURED evidence/vf_gadi_nonfinite-O0.txt:30-33 EV:SOURCE nscad/src/geometry/Geometry.cpp:146-177 EV:SOURCE Tree-2.1 EV:SOURCE Tree-3.1 |
| :289 | FINDING F-2: 0.5 m miss on 1e6 m segment accepted and clamped to (0,0); oracle x=-0.5 | VERIFIED | EV:MEASURED evidence/vf_gadi_window-O0.txt:13-14 EV:REFERENCE evidence/vf_ref_window.ref.txt:9 EV:SOURCE nscad/src/geometry/Geometry.cpp:133-135 EV:SOURCE LES-POLICY-005 |
| :312-315 | Helpers F-1: dimensionless window vs `param_on_segment` on 10000 m and 1 m controls | VERIFIED | EV:MEASURED evidence/vf_gadi_helpers-2-O0.txt:13-15 EV:MEASURED evidence/vf_gadi_helpers-2-O2.txt:13-15 EV:SOURCE nscad/src/geometry/Geometry.cpp:133-134 |
| :316-317 | Helpers F-2: collinear 10000 m gap 5 mm rejected by `segments_overlap` | VERIFIED | EV:MEASURED evidence/vf_gadi_window-O0.txt:21-22 EV:MEASURED evidence/vf_gadi_overlap_bool-O0.txt:16-18 |
| :318-320 | Helpers F-3: NaN query `{NaN,NaN}` vs helper `{NaN,0}`; control (1,0) matches | VERIFIED | EV:MEASURED evidence/vf_gadi_helpers-2-O0.txt:16-19 EV:SOURCE nscad/src/geometry/Geometry.cpp:62-80 |
| :321-322 | Helpers F-4: `finite_pt` skipped on distance family; intersections reject NaN p1 | VERIFIED | EV:MEASURED evidence/vf_gadi_helpers-2-O0.txt:20 EV:SOURCE nscad/src/geometry/Geometry.cpp:58 EV:SOURCE nscad/src/geometry/Geometry.cpp:91 |
| :323 | SRC: Helpers F-5: `intersect_segments` does not call exact crossing helpers | VERIFIED | EV:SOURCE nscad/src/geometry/Geometry.cpp:112-143 EV:SOURCE nscad/src/internal/exact_orient.hpp:136 EV:SOURCE nscad/src/internal/exact_crossing.hpp:299 |
| :545-551 | F02/F03 WRONG scale and SILENT_DROP cells (F-1..F-3 family) | VERIFIED | EV:MEASURED evidence/vf_gadi_scale-O0.txt:13-26 EV:MEASURED evidence/vf_gadi_inf_cells-O0.txt:13-32 EV:MEASURED evidence/vf_gadi_helpers-2-O0.txt:16 |
| :552-554 | F04 F-5 scale and SILENT_DROP on Inf endpoints | VERIFIED | EV:MEASURED evidence/vf_gadi_scale-O0.txt:27-31 EV:MEASURED evidence/vf_gadi_inf_cells-O0.txt:25-32 |
| :555-559 | F05 F-6 scale ends on all four points; F-7 C12 output on overflow path | VERIFIED | EV:MEASURED evidence/vf_gadi_scale-O0.txt:32-36 EV:MEASURED evidence/vf_gadi_nonfinite-O0.txt:34-35 EV:SOURCE nscad/include/nscad/geometry.hpp:429 |
| :560-565 | F06 F-8..F-10 parallel offset, envelope, and window cells | VERIFIED | EV:MEASURED evidence/vf_gadi_scale-O0.txt:32-35 EV:MEASURED evidence/vf_gadi_window-O0.txt:24-25 EV:MEASURED evidence/vf_gadi_f07-O0.txt:38 |
| :566-571 | F07 F-11..F-13 Inf p4/p3 and class-8 asymmetry on overlap | VERIFIED | EV:MEASURED evidence/vf_gadi_f07-O0.txt:13-38 EV:MEASURED evidence/vf_gadi_symmetry-O0.txt:13-15 EV:MEASURED evidence/vf_gadi_nonfinite-O0.txt:13-18 |

## Not defects (internal.md:293-299)

| internal.md | Claim | Verdict | Evidence |
| --- | --- | --- | --- |
| :293 | Distance family omits `finite_pt`; intersections return false (Tree 2.2 split) | VERIFIED | EV:MEASURED evidence/vf_gadi_helpers-2-O0.txt:20 EV:SOURCE Tree-2.2 |
| :295 | Lines report extension hit; segments reject (documented domains) | VERIFIED | EV:MEASURED evidence/vf_gadi_sib-O0.txt:29 EV:MEASURED evidence/vf_gadi_contracts-O0.txt:30-31 EV:MEASURED evidence/vf_gadi_contracts-O0.txt:33 |
| :297 | Collinear overlap: `intersect_segments` false, `segments_overlap` true | VERIFIED | EV:MEASURED evidence/vf_gadi_sib-O0.txt:33-34 EV:MEASURED evidence/vf_gadi_contracts-O0.txt:34 |
| :299 | Degeneracy threshold: overlap rejects 5e-7 m; segments still cross tiny segment | VERIFIED | EV:MEASURED evidence/vf_gadi_window-O0.txt:24-25 EV:MEASURED evidence/vf_gadi_overlap_bool-O0.txt:19 |

## Tests inspected (internal.md:515-541)

| internal.md | Claim | Verdict | Evidence |
| --- | --- | --- | --- |
| :519 | SRC: Direct geometry tests exist though `existing-tests.json` is empty | VERIFIED | EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:76 |
| :523 | SRC: `Geometry_SegmentAndLineIntersections` covers intersections and closest/distance | VERIFIED | EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:76-107 |
| :525 | SRC: `Geometry_CollinearOverlapDetection` covers overlap predicates | VERIFIED | EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:147-156 |
| :533-537 | SRC: `geometry_non_finite.cpp` gates intersections on NaN/Inf | VERIFIED | EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:14-48 |
| :541 | SRC: No test asserts non-finite p4 on `segments_overlap` or 1e6 m window miss | VERIFIED | EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:76-194 EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:14-48 |

## Helpers scope (internal.md:305-308)

| internal.md | Claim | Verdict | Evidence |
| --- | --- | --- | --- |
| :305-306 | SRC: Seven unit functions; Geometry.cpp includes only public headers | VERIFIED | EV:SOURCE nscad/src/geometry/Geometry.cpp:6-11 EV:SOURCE nscad/src/geometry/Geometry.cpp:18 |
| :308 | -O0 and -O2 identical on helpers measurements | VERIFIED | EV:MEASURED evidence/vf_gadi_helpers-2-O0.txt:13 EV:MEASURED evidence/vf_gadi_helpers-2-O2.txt:13 |

## Summary

All runtime defect findings (F-1 through F-13 and helper F-1..F-5 reimplementation claims with measurements) are **VERIFIED** against independent probes. Documented non-defect splits (Tree 2.2, line vs segment domain) are **VERIFIED**. No claim in scope was **CONTRADICTED**. Test-gap statements are **VERIFIED** by source inspection only.