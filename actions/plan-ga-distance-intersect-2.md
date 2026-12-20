# Fix Plan - `ga-distance-intersect` batch 2 (Phase 3: ACT-GEOMETRY-024, 025, 026, 027, 028, 029, 030)

- **Target Repo:** Local twin `NSCAD_WIKI/nscad/` (`Unlimetless/nscad` untouched)
- **Audited Kernel Commit:** `335f131` (`335f1318404819e3985d51f366e9defc1bad1ee3`)
- **Planned Against:** `nscad/` commit `335f131` (`git log -1 --format=%h -- nscad`). `git status --short -- nscad` is empty. `nscad/build` is absent. This plan does not edit `actions/backlog.md`, `wiki/sources/mod-geometry.md`, or `audits/ga-distance-intersect/`.
- **Source Archives:** [verdict.md](../audits/ga-distance-intersect/0730f1e/verdict.md), [verify.md](../audits/ga-distance-intersect/0730f1e/verify.md)
- **Backlog:** [backlog.md](backlog.md) rows `ACT-GEOMETRY-024` (`:110`) through `ACT-GEOMETRY-030` (`:116`).
- **Module Card:** [mod-geometry.md](../wiki/sources/mod-geometry.md)
- **Index:** `python3 scripts/query_index.py` on `wiki/_generated/codebase_index.json` at `source_commit 335f131`. Static AST is a lower bound. Definition symbols often list callers=0; each section uses the `geometry.hpp` declaration.
- **Plan Status:** `COMPLETED (0a2ff18)` (applied to local twin `NSCAD_WIKI/nscad/` by owner push, verified via `ctest` 10/10 + `kernel_tests` 1760/1760 + `build_index.py` + `lint_wiki.py --strict`)
- **Revision:** `plan-v2.md`. Addresses every `REVISE` issue of `plan-review-v1.md`. `plan-v1.md` is unchanged.

Owner decisions applied from [backlog.md](backlog.md): keep unscaled intersection arithmetic inside `[-MAX_COORDINATE, MAX_COORDINATE]`, return false without writing hits when intermediate products overflow, and treat `DBL_MAX`-scale coordinates as out of contract (`ACT-GEOMETRY-025`); after the length-scaled window, keep `intersect_segments` rejecting zero-length segments while `segments_overlap` keeps `policy::is_zero` length rejection, and document the complementary roles (`ACT-GEOMETRY-027`); reject `segments_overlap` when any intermediate length or parameter is non-finite (`ACT-GEOMETRY-030`).

Lessons applied from [lessons.md](../lessons.md): `LES-POLICY-003` (each new guard has a test that fails if that guard is deleted), `LES-POLICY-004` (one parallel-test boundary, NaN-safe form), `LES-POLICY-005` (`GEOMETRIC_EPS` is a length, never a dimensionless parameter window), `LES-POLICY-008` (Inf and NaN probe inputs loaded from volatile), `LES-POLICY-011` (rewrite the near-collinear test that pins the one-way overlap), `LES-POLICY-012` (every copy of each pattern is listed), `LES-POLICY-013` (backlog IDs are canonical), `LES-GEOMETRY-002` (`std::isfinite` before a divide by a computed length or determinant), `LES-GEOMETRY-008` (non-finite length is rejected, not treated as a short vector), `Tree-1.1` (dimensioned tolerances), `Tree-1.3` (sibling predicates share `detail::param_on_segment` and `finite_pt`), `Tree-2.1` (reject non-finite input first), `Tree-2.2` (fail-closed booleans, output preserved on failure), `Tree-2.3` (document preconditions), `Tree-3.1` (sibling agreement), `Tree-3.2` (defer unaudited-unit copies). Pending branches `Tree-4.1.2`, `Tree-4.2`, `Tree-4.3`, `Tree-4.4` carry no contract and are not cited.

`python3 scripts/query_index.py --tests geometry` reports 111 direct module tests and 201 transitive module tests.

`python3 scripts/plan_batches.py --unit ga-distance-intersect --start 2` prints `Batch 2: ACT-GEOMETRY-024, ACT-GEOMETRY-025, ACT-GEOMETRY-026, ACT-GEOMETRY-027, ACT-GEOMETRY-028, ACT-GEOMETRY-029, ACT-GEOMETRY-030` and `Remaining APPROVED: 7`. This batch is the last approved batch of the unit. No later-batch `APPROVED` row remains.

Evidence commands (all against commit `335f131`):

```text
python3 scripts/run_probe.py --driver plan-ga-distance-intersect-2-history/drivers/gadi_b2_v2_measure.cpp --evidence-dir plan-ga-distance-intersect-2-history/evidence --name gadi_b2_v2_measure
python3 scripts/run_probe.py --driver plan-ga-distance-intersect-2-history/drivers/gadi_b2_v2_nf.cpp --evidence-dir plan-ga-distance-intersect-2-history/evidence --name gadi_b2_v2_nf
python3 scripts/run_probe.py --driver plan-ga-distance-intersect-2-history/drivers/gadi_b2_v2_vals.cpp --evidence-dir plan-ga-distance-intersect-2-history/evidence --name gadi_b2_v2_vals
python3 scripts/run_probe.py --driver plan-ga-distance-intersect-2-history/drivers/gadi_b2_v2_param.cpp --evidence-dir plan-ga-distance-intersect-2-history/evidence --name gadi_b2_v2_param
python3 scripts/ref_oracle.py --spec plan-ga-distance-intersect-2-history/specs/gadi_b2_v2_oracle.json --evidence-dir plan-ga-distance-intersect-2-history/evidence --name gadi_b2_v2_oracle
python3 scripts/run_red_test.py --overlay nscad/tests/input_gate/geometry_non_finite.cpp=plan-ga-distance-intersect-2-history/overlays/gadi_b2_v2_geometry_non_finite.cpp --overlay nscad/tests/geometry/geometry_primitives.cpp=plan-ga-distance-intersect-2-history/overlays/gadi_b2_v2_geometry_primitives.cpp --overlay nscad/tests/boolean/near_collinear_contract.cpp=plan-ga-distance-intersect-2-history/overlays/gadi_b2_v2_near_collinear_contract.cpp --evidence-dir plan-ga-distance-intersect-2-history/evidence --name gadi_b2_v2_red --test IntersectLines_PreserveOutputOnFailure --test IntersectSegments_LengthScaledWindow --test SegmentsOverlap_NonFiniteReturnsFalse --test SegmentsOverlap_SwapSymmetric --test SegmentsOverlap_DmaxIntermediateRejected --test Boolean_NearCollinear_PerpDistanceMatchesSegmentsOverlap
```

`gadi_b2_v2_measure`, `gadi_b2_v2_nf`, `gadi_b2_v2_vals`, and `gadi_b2_v2_param` printed IDENTICAL output at `-O0` and `-O2`. `gadi_b2_v2_oracle` exited 1: 28 cases, 22 WITHIN, 4 OUTSIDE, 7 MATCH, 3 MISMATCH. The OUTSIDE and MISMATCH rows are the current window and swap defects. `gadi_b2_v2_red` exited 0: all six named tests are RED at `-O0` and `-O2`.

## Files Permitted to Edit in Phase 4

- `nscad/src/geometry/Geometry.cpp`
- `nscad/include/nscad/geometry.hpp`
- `nscad/tests/input_gate/geometry_non_finite.cpp`
- `nscad/tests/geometry/geometry_primitives.cpp`
- `nscad/tests/boolean/near_collinear_contract.cpp`
- `nscad/tests/tolerance/is_simple_distance.cpp`

Phase 4 edits no other file. In particular it leaves unchanged: `nscad/src/internal/tolerance.hpp`, `nscad/src/edit/EditTrim.cpp`, `nscad/src/hatch/HatchLoops.cpp`, `nscad/src/snap/SnapEngine.cpp`, `nscad/src/edit/EditFillet.cpp`, `nscad/src/edit/EditOffset.cpp`, `nscad/src/polygon/PolygonOffset.cpp`, `nscad/src/polygon/PolygonValidate.cpp`, `nscad/CMakeLists.txt`, `actions/`, `audits/`, `wiki/`, and `Unlimetless/nscad`. It does not create `nscad/build/`.

The four test files are already registered (`nscad/CMakeLists.txt:465`, `:511`, `:546`, `:659`). No `CMakeLists.txt` line is added. `-Wfloat-equal` is an error (`nscad/CMakeLists.txt:53`), so tests compare with `ASSERT_NEAR`, `std::isnan`, and `std::isfinite`, never `==` on doubles.

Match snippets by text. Apply `geometry.hpp` comment hunks from the bottom of the `Geometry` declarations upward so earlier line numbers stay the pre-edit numbers.

---

## 1. Scope

| ID | Kind | Target | Included? | Edit |
|---|---|---|---|---|
| `ACT-GEOMETRY-024` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:95-118` | Yes | Compute the hit in a local `Point2D`, reject non-finite `det`/`rhs`/`t`, write `out_intersection` only on success, and apply the same local-temp pattern in `intersect_segments`. Document output preservation. |
| `ACT-GEOMETRY-025` | `DESIGN_DECISION` | `nscad/src/geometry/Geometry.cpp:95-152` | Yes | Keep unscaled arithmetic. Return false without writing hits when an intermediate overflows. Document that `DBL_MAX`-scale coordinates are out of contract. |
| `ACT-GEOMETRY-026` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:141-142` | Yes | Replace the dimensionless `t`/`u` window with `detail::param_on_segment(t, len1) && detail::param_on_segment(u, len2)`. Document the physical `GEOMETRIC_EPS` window. Update the stale `is_simple_distance.cpp` comment. |
| `ACT-GEOMETRY-027` | `DESIGN_DECISION` | `nscad/src/geometry/Geometry.cpp:133-134`, `nscad/src/geometry/Geometry.cpp:160-161` | Yes | Keep zero-length rejection in `intersect_segments` and `policy::is_zero` rejection in `segments_overlap`. Keep the `5e-7 m` crossing. Document both contracts. |
| `ACT-GEOMETRY-028` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:154-185` | Yes | Gate `segments_overlap` with `finite_pt` on `p1`, `p2`, `p3`, and `p4`. Document the contract. |
| `ACT-GEOMETRY-029` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:169-184` | Yes | Check perpendicular distance of both segments against both supporting lines and require 1D overlap on both axes. Rewrite the near-collinear test. |
| `ACT-GEOMETRY-030` | `DESIGN_DECISION` | `nscad/src/geometry/Geometry.cpp:154-185` | Yes | Keep unscaled arithmetic. Reject `segments_overlap` when `len1`, `len2`, a distance, or a parameter is non-finite. Document the envelope. |
| `ACT-GEOMETRY-032` | `DEFECT` | `nscad/src/internal/polygon_boolean_internal.hpp:48-71` | No | OPEN. Future unit `polygon-boolean`. |
| `ACT-GEOMETRY-033` | `DEFECT` | `nscad/src/snap/SnapEngine.cpp:89-119` | No | OPEN. Future unit `snap-engine`. |
| `ACT-GEOMETRY-035` | `DESIGN_DECISION` | `nscad/src/dimension/Dimension.cpp:130` | No | OPEN. Future unit `dimension`. |
| `ACT-GEOMETRY-036` | `DESIGN_DECISION` | `nscad/src/polygon/Simplify.cpp:31-57` | No | OPEN. Future unit `region-simplify`. |
| `ACT-GEOMETRY-037` | `DESIGN_DECISION` | `nscad/src/polygon/OffsetRingsCheck.cpp:53` | No | OPEN. Future unit `offset-rings`. |
| `ACT-GEOMETRY-038` | `DESIGN_DECISION` | `nscad/src/block/BlockMath.cpp:58` | No | OPEN. Future unit `block-resolve-math`. |
| `ACT-GEOMETRY-039` | `DESIGN_DECISION` | `nscad/src/geometry/Entity.cpp:192-193` | No | OPEN. Future unit `entity-bounds`. |
| `PROPOSED:ACT-GEOMETRY-040` | `DEFECT` | `nscad/src/edit/EditTrim.cpp:112` | No | Future unit `edit-trim`. `add_line_hit` uses the same `std::abs(det) <= PARALLEL_REL_TOL * len1 * len2` form and has no `std::isfinite` reject of a NaN product. Needs that unit's own design. |
| `PROPOSED:ACT-GEOMETRY-041` | `DEFECT` | `nscad/src/polygon/PolygonValidate.cpp:36-37` | No | Future unit `polygon-validate`. The comment says `Geometry::intersect_segments` tolerance scales with edge length. After this batch that sentence is stale. Needs that unit's comment update. |
| `PROPOSED:ACT-GEOMETRY-042` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:593`, `nscad/src/geometry/Geometry.cpp:601-602` | No | Future unit `ga-tessellate-curves`. `Geometry::intersect_line_circle` writes `out_i1`/`out_i2` before the `finite_pt` check at `:595-598` and `:604-606`, then returns false with out parameters mutated. Local restructure with no shared helper; deferred per Tree-3.2. |
| `PROPOSED:ACT-GEOMETRY-043` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:640`, `nscad/src/geometry/Geometry.cpp:651-652` | No | Future unit `ga-tessellate-curves`. `Geometry::intersect_circle_circle` writes `out_i1`/`out_i2` before the `finite_pt` check at `:642-645` and `:654-656`, then returns false with out parameters mutated. Local restructure with no shared helper; deferred per Tree-3.2. |

Kernel units stay metres. `MAX_COORDINATE = 1e8` (`nscad/include/nscad/policy.hpp:17`). `GEOMETRIC_EPS = 1e-6` (`nscad/include/nscad/policy.hpp:26`). `PARALLEL_REL_TOL = 1e-7` (`nscad/include/nscad/policy.hpp:33`). `GEOMETRIC_TOLERANCE = policy::GEOMETRIC_EPS` (`nscad/include/nscad/geometry.hpp:31`). `ACT-GEOMETRY-019` through `ACT-GEOMETRY-023` are `FIXED (335f131)`. `ACT-GEOMETRY-031` is recorded `FIXED (335f131)` on [backlog.md](backlog.md) `:117`, and that row still names the remaining tests for `intersect_lines` output preservation, the `intersect_segments` length-scaled window on `0.1 m`, `1e6 m` and `1e8 m` segments, `segments_overlap` on NaN and Inf inputs, and `segments_overlap` swap symmetry. `grep -rnE` of those five new names in `nscad/tests` finds none of them. The existing `CONTRACT_TEST` string `Boolean_NearCollinear_PerpDistanceMatchesSegmentsOverlap` is present at `nscad/tests/boolean/near_collinear_contract.cpp:534`. The new tests of items 2, 4, 6, 7 and 8 close that remaining TEST_GAP. No later approved batch remains.

---

## 2. ACT-GEOMETRY-024 - preserve `out_intersection` on every `intersect_lines` failure

### Q1. Impact map

- `Geometry::intersect_lines` is defined at `nscad/src/geometry/Geometry.cpp:95-118` and declared at `nscad/include/nscad/geometry.hpp:462-464`. The header says it returns false for non-finite input or overflowing output and does not state output preservation. EV:SOURCE nscad/src/geometry/Geometry.cpp:95-118 EV:SOURCE nscad/include/nscad/geometry.hpp:461-464
- `python3 scripts/query_index.py --impact intersect_lines` on the definition lists 0 callers. The header declaration lists 4 direct callers: `snap` at `nscad/src/snap/SnapEngine.cpp:225` (the call is `SnapEngine.cpp:452`), `corner_frame` at `nscad/src/edit/EditFillet.cpp:35` (the call is `:37`), `join_open_corner` at `nscad/src/edit/EditOffset.cpp:143` (the call is `:147`), and `compute_corners` at `nscad/src/polygon/PolygonOffset.cpp:293`. `compute_corners` has two call sites: `:301` seeds `isect{0.0, 0.0}` and reads `isect` only when `intersected` is true (`:310`); `:348` seeds `own{0.0, 0.0}` and reads `own` only under `own_ok` (`:354`). Transitive blast radius 16. Direct tests: `geometry_primitives.cpp`, `offset_rings.cpp`, `geometry_non_finite.cpp`. Transitive tests: 31, the 31st being `nscad/tools/bench/bench_scenarios.cpp`. EV:SOURCE nscad/src/snap/SnapEngine.cpp:452 EV:SOURCE nscad/src/edit/EditFillet.cpp:37 EV:SOURCE nscad/src/edit/EditOffset.cpp:147 EV:SOURCE nscad/src/polygon/PolygonOffset.cpp:301 EV:SOURCE nscad/src/polygon/PolygonOffset.cpp:348
- `python3 scripts/query_index.py --callees intersect_lines` lists `Point2D::cross`, `length`, `operator-`, `operator*`, `operator+`, and `finite_pt` at `nscad/src/geometry/Geometry.cpp:19`. EV:SOURCE nscad/src/geometry/Geometry.cpp:19 EV:SOURCE nscad/src/geometry/Geometry.cpp:95-118
- Sibling `intersect_segments` writes `out_intersection` at `nscad/src/geometry/Geometry.cpp:144` before the `finite_pt` check at `:145`. The backlog requires the same local-temp pattern there. EV:SOURCE nscad/src/geometry/Geometry.cpp:144-145
- Existing helper `finite_pt` returns `std::isfinite(p.x) && std::isfinite(p.y)`. It is the shared finite-point predicate of this file. EV:SOURCE nscad/src/geometry/Geometry.cpp:17-19 EV:SOURCE Tree-1.3
- `ls nscad/src/internal` lists `tolerance.hpp`. `python3 scripts/query_index.py --symbol finite_pt` finds only the file-local helper. No other finite-point helper is shared with `intersect_lines`. EV:SOURCE nscad/src/geometry/Geometry.cpp:19
- Copy sweep commands for the `out_intersection` write and the `abs(det) <= PARALLEL_REL_TOL * length * length` form. EV:SOURCE nscad/src/geometry/Geometry.cpp:107 EV:SOURCE nscad/src/geometry/Geometry.cpp:113

```text
grep -rnE '^[[:space:]]*out_[a-zA-Z0-9_]+ *=' nscad/src nscad/include
grep -rnE 'finite_pt\(out|isfinite\(out' nscad/src nscad/include nscad/tests
grep -rnE 'abs\(det\)' nscad/src nscad/include nscad/tests
grep -rnE 'PARALLEL_REL_TOL \*' nscad/src nscad/include nscad/tests
python3 scripts/query_index.py --tolerance PARALLEL_REL_TOL
```

| Hit | Verdict |
|---|---|
| `nscad/src/geometry/Geometry.cpp:113` writes `out_intersection` before the finite check | included in this plan; edit in Q5. EV:SOURCE nscad/src/geometry/Geometry.cpp:113 |
| `nscad/src/geometry/Geometry.cpp:144` writes `out_intersection` before the finite check | included in this plan; same local-temp pattern in Q5. EV:SOURCE nscad/src/geometry/Geometry.cpp:144 |
| `nscad/src/geometry/Geometry.cpp:107` `std::abs(det) <= PARALLEL_REL_TOL * d1.length() * d2.length()` | included in this plan; NaN-safe reject in Q5. EV:SOURCE nscad/src/geometry/Geometry.cpp:107 |
| `nscad/src/geometry/Geometry.cpp:133` same parallel form in `intersect_segments` | included in this plan; same NaN-safe form in Q5. EV:SOURCE nscad/src/geometry/Geometry.cpp:133 |
| `nscad/src/geometry/Geometry.cpp:165` same `PARALLEL_REL_TOL` parallel test in `segments_overlap` | included in this plan; edit in item 7 Q5. EV:SOURCE nscad/src/geometry/Geometry.cpp:165 |
| `nscad/src/geometry/Geometry.cpp:593`, `:601-602` `intersect_line_circle` writes `out_i1`/`out_i2` before `finite_pt` check at `:595-598`, `:604-606` | deferred; future unit `ga-tessellate-curves`; listed as an `Included?` `No` scope row per Tree-3.2. EV:SOURCE nscad/src/geometry/Geometry.cpp:593-606 EV:SOURCE Tree-3.2 |
| `nscad/src/geometry/Geometry.cpp:640`, `:651-652` `intersect_circle_circle` writes `out_i1`/`out_i2` before `finite_pt` check at `:642-645`, `:654-656` | deferred; future unit `ga-tessellate-curves`; listed as an `Included?` `No` scope row per Tree-3.2. EV:SOURCE nscad/src/geometry/Geometry.cpp:640-656 EV:SOURCE Tree-3.2 |
| `nscad/src/edit/EditTrim.cpp:112` same `<=` form in `add_line_hit` | deferred; future unit `edit-trim`; listed as an `Included?` `No` scope row. EV:SOURCE nscad/src/edit/EditTrim.cpp:112 |
| `nscad/include/nscad/policy.hpp:36` comment about `abs(det)` and `DET_EPS` | not the same pattern; matrix invertibility comment. EV:SOURCE nscad/include/nscad/policy.hpp:36 |
| `nscad/include/nscad/transform2d.hpp:111` and `:132` `abs(det)` against `DET_EPS * scale * scale` | not the same pattern; already uses the strict `>` form. EV:SOURCE nscad/include/nscad/transform2d.hpp:132 |
| `nscad/src/polygon/PolygonOffset.cpp:63` `abs(cross) <= PARALLEL_REL_TOL * scale` | not the same pattern; one scale factor, not a two-length product. EV:SOURCE nscad/src/polygon/PolygonOffset.cpp:63 |
| `nscad/src/block/BlockMath.cpp:79` and `:99` scale-ratio compares | not the same pattern; isotropic scale test. EV:SOURCE nscad/src/block/BlockMath.cpp:79 |
| `nscad/tests/geometry/constraint_solver.cpp:97` `ASSERT_NEAR` of a cross product | not the same pattern; test assertion, not a kernel guard. EV:SOURCE nscad/tests/geometry/constraint_solver.cpp:97 |

### Q2. Breakage and contract risk

Undocumented contract: CHANGE. Verdict item 11 records that `geometry.hpp:461` omits output preservation, and the body writes `out_intersection` before the finite check. The plan changes that runtime and documents the new postcondition. EV:SOURCE nscad/include/nscad/geometry.hpp:461 EV:SOURCE nscad/src/geometry/Geometry.cpp:113-116

- The header at `nscad/include/nscad/geometry.hpp:461` states only "Returns false (no result) for non-finite input or overflowing output." Verdict item 11 records this as an undocumented contract. The plan changes the runtime so a false return leaves `out_intersection` unchanged, and it writes that postcondition into the header. EV:SOURCE nscad/include/nscad/geometry.hpp:461 EV:SOURCE nscad/src/geometry/Geometry.cpp:113-116
- On `intersect_lines({1e308, 0}, {1.7e308, 1e308}, {0, 0}, {0, 0})` with seed `(7, 7)`, the call returns false and writes `(nan, nan)` (`preserved=0`). EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:13
- On `intersect_lines({1e308, 0}, {1e308, 1}, {0, 0}, {1, 2})` with seed `(7, 7)`, the call returns false and writes `(nan, inf)` (`preserved=0`). EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:14
- A NaN `p1.x` already returns false and preserves `(7, 7)`. A parallel pair already returns false and preserves `(7, 7)`. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:15-16
- Sibling `intersect_segments` on the same NaN-bypass inputs already returns false and preserves `(7, 7)`. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:17
- NaN and `+/-Inf` on each coordinate of `p1`..`p4` of `intersect_lines` return false and preserve `(7, 7)`. EV:MEASURED evidence/gadi_b2_v2_nf-O0.txt:13-36
- Callers that read `out_intersection` only after a true return keep their current success path. `compute_corners` at `PolygonOffset.cpp:348` reads `own` only when `own_ok` is true. The diagonal crossing writes `(1, 1)`. Aliasing `out_intersection` with `p1` still writes `(1, 1)`. EV:SOURCE nscad/src/polygon/PolygonOffset.cpp:348-354 EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:18-19 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:10-11
- ABI and signatures stay unchanged. Inside `[-MAX_COORDINATE, MAX_COORDINATE]` the envelope crossing still returns true at `(0, 0)`. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:22 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:86-87
- `Tree-2.2` requires a fail-closed result with no partial write. `LES-POLICY-003` requires the false path to leave the output untouched. EV:SOURCE Tree-2.2 EV:SOURCE LES-POLICY-003

### Q3. Existing tests

- `nscad/tests/input_gate/geometry_non_finite.cpp:14-24` asserts false on NaN `p1` and Inf `p4`, then a successful diagonal hit `(1, 1)`. Those assertions stay valid. EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:14-24 EV:MEASURED evidence/gadi_b2_v2_vals-O0.txt:13
- `nscad/tests/geometry/geometry_primitives.cpp:76-99` and `:166-186` assert unit crossings, a miss, parallel rejection, and a large-coordinate parallel rejection. None of them inspect `out_intersection` after a false return. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:76-99 EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:166-186
- `nscad/tests/geometry/offset_rings.cpp:105-108` reads the out parameter only after a true return. That assertion stays valid. EV:SOURCE nscad/tests/geometry/offset_rings.cpp:105-108
- No inspected test pins the `(nan, nan)` or `(nan, inf)` write. `LES-POLICY-011` finds no assertion of the defective output. EV:SOURCE LES-POLICY-011 EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:13-14

### Q4. New tests

- `TEST_CASE(IntersectLines_PreserveOutputOnFailure)` in `nscad/tests/input_gate/geometry_non_finite.cpp`. It seeds `hit` to `(7, 7)`, calls the two overflow inputs of Q2, asserts false and `ASSERT_NEAR` of both coordinates to `7.0` with tolerance `0.0`, repeats the NaN-bypass input on `intersect_segments`, then asserts the diagonal success `(1, 1)`. The success coordinates are the oracle values. The test does not lock a particular NaN payload. EV:MEASURED evidence/gadi_b2_v2_red.result.txt:11 EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:13-14 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:10-11
- The case compiles against the base API. Red row: `EV:MEASURED evidence/gadi_b2_v2_red.result.txt:11`.

### Q5. Edit specification

Edit 1. `nscad/src/geometry/Geometry.cpp` includes. After `#include "nscad/policy.hpp"` insert:

```cpp
#include "internal/tolerance.hpp"
```

Edit 2. Replace `nscad/src/geometry/Geometry.cpp:95-118` with:

```cpp
bool Geometry::intersect_lines(const Point2D& p1, const Point2D& p2,
                               const Point2D& p3, const Point2D& p4,
                               Point2D& out_intersection) noexcept {
    // non-finite input or overflow -> failure, never a NaN success
    if (!finite_pt(p1) || !finite_pt(p2) || !finite_pt(p3) || !finite_pt(p4)) {
        return false;
    }
    const Point2D d1 = p2 - p1;
    const Point2D d2 = p4 - p3;
    const double det = d1.cross(d2);
    const double len1 = d1.length();
    const double len2 = d2.length();

    // Relative parallel test (scale-aware at 8-digit coordinates).
    // !(abs(det) > rhs) rejects a NaN determinant or a NaN length product.
    if (!std::isfinite(det) || !std::isfinite(len1) || !std::isfinite(len2) ||
        !(std::abs(det) > PARALLEL_REL_TOL * len1 * len2)) {
        return false;
    }

    const Point2D d31 = p3 - p1;
    const double rhs = d31.cross(d2);
    if (!std::isfinite(rhs)) {
        return false;
    }
    const double t = rhs / det;
    if (!std::isfinite(t)) {
        return false;
    }
    const Point2D hit = p1 + d1 * t;
    if (!finite_pt(hit)) {
        return false;
    }
    out_intersection = hit;
    return true;
}
```

Edit 3. Replace `nscad/include/nscad/geometry.hpp:461-464` with:

```cpp
    /// Intersection of the infinite lines through (p1, p2) and (p3, p4).
    /// Returns false and leaves out_intersection unchanged for non-finite
    /// input, a parallel or zero-length direction, a non-finite determinant
    /// or parameter, or a non-finite hit. On success writes the hit.
    /// Precondition: finite coordinates inside [-MAX_COORDINATE, MAX_COORDINATE].
    /// DBL_MAX-scale coordinates are out of contract: an intermediate
    /// difference or length can overflow, and the call then returns false
    /// without writing out_intersection. Arithmetic is unscaled.
    [[nodiscard]] static bool intersect_lines(const Point2D& p1, const Point2D& p2,
                                               const Point2D& p3, const Point2D& p4,
                                               Point2D& out_intersection) noexcept;
```

Edit 4. Append to `nscad/tests/input_gate/geometry_non_finite.cpp` the case below. The same local-temp change of `intersect_segments` is specified in item 4 Q5 and is required for the third assertion of this case.

```cpp
TEST_CASE(IntersectLines_PreserveOutputOnFailure) {
    Point2D hit{7.0, 7.0};
    ASSERT_FALSE(Geometry::intersect_lines(Point2D{1e308, 0.0}, Point2D{1.7e308, 1e308},
                                          Point2D{0.0, 0.0}, Point2D{0.0, 0.0}, hit));
    ASSERT_NEAR(hit.x, 7.0, 0.0);
    ASSERT_NEAR(hit.y, 7.0, 0.0);
    hit = Point2D{7.0, 7.0};
    ASSERT_FALSE(Geometry::intersect_lines(Point2D{1e308, 0.0}, Point2D{1e308, 1.0},
                                          Point2D{0.0, 0.0}, Point2D{1.0, 2.0}, hit));
    ASSERT_NEAR(hit.x, 7.0, 0.0);
    ASSERT_NEAR(hit.y, 7.0, 0.0);
    hit = Point2D{7.0, 7.0};
    ASSERT_FALSE(Geometry::intersect_segments(Point2D{1e308, 0.0}, Point2D{1.7e308, 1e308},
                                             Point2D{0.0, 0.0}, Point2D{0.0, 0.0}, hit));
    ASSERT_NEAR(hit.x, 7.0, 0.0);
    ASSERT_NEAR(hit.y, 7.0, 0.0);
    hit = Point2D{7.0, 7.0};
    ASSERT_TRUE(Geometry::intersect_lines(Point2D{0.0, 0.0}, Point2D{2.0, 2.0},
                                         Point2D{0.0, 2.0}, Point2D{2.0, 0.0}, hit));
    ASSERT_NEAR(hit.x, 1.0, 1e-9);
    ASSERT_NEAR(hit.y, 1.0, 1e-9);
    return true;
}
```

Verification is the shared Phase 4 sequence in section 9.

---

## 3. ACT-GEOMETRY-025 - keep unscaled intersection arithmetic; document the envelope

### Q1. Impact map

- `intersect_lines` and `intersect_segments` form `d1 = p2 - p1` and `d2 = p4 - p3` with unscaled subtraction, then `d1.length()` and `d2.length()`. EV:SOURCE nscad/src/geometry/Geometry.cpp:102-107 EV:SOURCE nscad/src/geometry/Geometry.cpp:128-133
- Callers are the four `intersect_lines` sites, including both `compute_corners` calls at `PolygonOffset.cpp:301` and `:348`, and `rings_meet` listed in items 2 and 4. No caller scales the inputs before the call. EV:SOURCE nscad/src/hatch/HatchLoops.cpp:35 EV:SOURCE nscad/src/snap/SnapEngine.cpp:452 EV:SOURCE nscad/src/polygon/PolygonOffset.cpp:348
- Owner decision on [backlog.md](backlog.md) `:111`: keep unscaled arithmetic inside the `MAX_COORDINATE` envelope and document that `DBL_MAX`-scale coordinates are out of contract. EV:SOURCE nscad/include/nscad/policy.hpp:11-17
- Copy sweep of unscaled `p2 - p1` intersection arithmetic is the two functions in this unit. `EditTrim.cpp:109-110` forms the same differences in a future unit and is listed as an `Included?` `No` scope row for the parallel NaN form; scaling that unit is that unit's design. EV:SOURCE nscad/src/edit/EditTrim.cpp:109-112

### Q2. Breakage and contract risk

Undocumented contract: DOCUMENT. Verdict item 12 records that the header omits the intermediate-overflow envelope. The owner decision keeps the fail-closed `false` and documents that precondition. EV:SOURCE nscad/include/nscad/geometry.hpp:461-468 EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:20-21

- Verdict item 12 records that `geometry.hpp:461-468` documents overflowing output and does not document intermediate overflow outside the envelope. The owner decision keeps the current fail-closed `false` on those inputs and documents the precondition. EV:SOURCE nscad/include/nscad/geometry.hpp:461-468
- `intersect_lines` and `intersect_segments` on `(-DBL_MAX, 0)-(DBL_MAX, 0)` versus `(0, -1)-(0, 1)` return false and preserve `(7, 7)`. The oracle exact crossing of that pair is `(0, 0)`. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:20-21 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:92-93
- `intersect_segments` on `(-1, 0)-(DBL_MAX, 0)` versus `(0, -1)-(0, 1)` returns false and preserves `(7, 7)`. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:24
- Envelope crossings at `MAX_COORDINATE` return true at `(0, 0)`. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:22-23 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:86-87
- Item 2 already specifies no write on overflow. This item documents that contract and does not add scaled arithmetic. `Tree-2.3` requires the documented precondition. EV:SOURCE Tree-2.3 EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:14
- CAD scale `1e-6 m` to `1e8 m` stays inside the envelope where the measured crossings succeed. EV:MEASURED evidence/gadi_b2_v2_vals-O0.txt:24

### Q3. Existing tests

- `Geometry_ParallelDetectionAtLargeCoordinates` uses coordinates near `4.5e7`, inside the envelope, and asserts a parallel reject and a crossing. Those assertions stay valid. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:166-186
- No inspected test asserts a successful `DBL_MAX` crossing. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:76-99 EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:20-21

### Q4. New tests

- No separate new test. `IntersectLines_PreserveOutputOnFailure` already asserts false and preserved output on the `1e308` overflow inputs. The envelope success is already covered by the measured envelope crossing and by existing unit tests. EV:MEASURED evidence/gadi_b2_v2_red.result.txt:11 EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:22-23

### Q5. Edit specification

The runtime no-write path is Edit 2 of item 2 and the `intersect_segments` body in item 4. This item adds the envelope sentences already shown in the `intersect_lines` header of item 2 Edit 3, and the matching sentences in the `intersect_segments` header of item 4.

Verification is the shared Phase 4 sequence in section 9.

---

## 4. ACT-GEOMETRY-026 - length-scale the `intersect_segments` window

### Q1. Impact map

- `Geometry::intersect_segments` is defined at `nscad/src/geometry/Geometry.cpp:120-152` and declared at `nscad/include/nscad/geometry.hpp:466-468`. The window is `t` and `u` against `[-GEOMETRIC_EPS, 1 + GEOMETRIC_EPS]`. EV:SOURCE nscad/src/geometry/Geometry.cpp:141-142 EV:SOURCE nscad/include/nscad/geometry.hpp:465-468
- `python3 scripts/query_index.py --impact intersect_segments` on the header lists 1 direct caller: `rings_meet` at `nscad/src/hatch/HatchLoops.cpp:27`. The call is `:35`. The fallback at `:36-37` tests only `distance_to_segment(p1, q1, q2)` and `distance_to_segment(q1, p1, p2)`, that is the start endpoint of each edge pair. `hatch_loops` returns `SelfIntersectingPolygon` when `rings_meet` is true (`HatchLoops.cpp:93`). Transitive blast radius 7. Direct tests: `geometry_primitives.cpp`, `geometry_non_finite.cpp`. Transitive tests: 22. EV:SOURCE nscad/src/hatch/HatchLoops.cpp:35-37 EV:SOURCE nscad/src/hatch/HatchLoops.cpp:93
- `python3 scripts/query_index.py --callees intersect_segments` lists the same `Point2D` operators as `intersect_lines` plus `finite_pt`. EV:SOURCE nscad/src/geometry/Geometry.cpp:120-152
- Existing helper `detail::param_on_segment(s, len)` is `-s * len <= GEOMETRIC_EPS && (s - 1.0) * len <= GEOMETRIC_EPS`. `python3 scripts/query_index.py --symbol param_on_segment` finds the definition at `nscad/src/internal/tolerance.hpp:33` with 3 callers, all in `EditTrim.cpp`. `Geometry.cpp` does not include `internal/tolerance.hpp` today. EV:SOURCE nscad/src/internal/tolerance.hpp:32-35 EV:SOURCE nscad/src/edit/EditTrim.cpp:119
- `param_inside`, `param_before_start`, and `param_after_end` are strict interior tests and do not fit a closed segment window. EV:SOURCE nscad/src/internal/tolerance.hpp:18-29
- Copy sweep commands for the dimensionless `t`/`u` window and for existing `param_on_segment` callers. EV:SOURCE nscad/src/geometry/Geometry.cpp:141-142 EV:SOURCE nscad/src/internal/tolerance.hpp:33-35

```text
grep -rnE 'param_on_segment' nscad/src nscad/include nscad/tests
grep -rnE 't >= -policy::GEOMETRIC_EPS|u >= -policy::GEOMETRIC_EPS|1\.0 \+ policy::GEOMETRIC_EPS' nscad/src nscad/include nscad/tests
grep -rnE 'GEOMETRIC_EPS &&' nscad/src nscad/include nscad/tests
python3 scripts/query_index.py --tolerance GEOMETRIC_EPS
python3 scripts/query_index.py --callers param_on_segment
```

| Hit | Verdict |
|---|---|
| `nscad/src/geometry/Geometry.cpp:141-142` dimensionless window | included in this plan; edit in Q5. EV:SOURCE nscad/src/geometry/Geometry.cpp:141-142 |
| `nscad/src/internal/tolerance.hpp:34` helper definition | not edited; this plan calls it. EV:SOURCE nscad/src/internal/tolerance.hpp:33-35 |
| `nscad/src/edit/EditTrim.cpp:119`, `:222`, `:458` already call `param_on_segment` | not the same pattern; already length-scaled. EV:SOURCE nscad/src/edit/EditTrim.cpp:119 |
| `nscad/tests/internal/exact_predicates.cpp:227-241` helper tests | not the same pattern; they test the helper, not `intersect_segments`. EV:SOURCE nscad/tests/internal/exact_predicates.cpp:227 |
| `nscad/src/polygon/PolygonOffset.cpp:413` `-1.0 + policy::GEOMETRIC_EPS` | not the same pattern; a normal-dot window, not a segment parameter. EV:SOURCE nscad/src/polygon/PolygonOffset.cpp:413 |
| `nscad/src/edit/EditTrim.cpp:631` `f0 * elen` length form | not the same pattern; already multiplied by length. EV:SOURCE nscad/src/edit/EditTrim.cpp:631 |
| `nscad/tests/tolerance/is_simple_distance.cpp:3-9` comment that `intersect_segments` tolerance is parametric | included in this plan; comment update in Q5 covering lines 1-9. EV:SOURCE nscad/tests/tolerance/is_simple_distance.cpp:3-9 |
| `nscad/src/polygon/PolygonValidate.cpp:36-37` comment that the tolerance scales with edge length | deferred; future unit `polygon-validate`; listed as an `Included?` `No` scope row. EV:SOURCE nscad/src/polygon/PolygonValidate.cpp:36-37 |

### Q2. Breakage and contract risk

Undocumented contract: CHANGE. Verdict item 13 records that the header states no parameter tolerance while the code compares metres to a dimensionless parameter. The plan changes the window and documents the physical tolerance. EV:SOURCE nscad/include/nscad/geometry.hpp:465-468 EV:SOURCE nscad/src/geometry/Geometry.cpp:141-142 EV:SOURCE LES-POLICY-005

- Verdict item 13 records that `geometry.hpp:465-468` states no parameter tolerance, while the code compares a metre constant to a dimensionless parameter. The plan changes the window to the length-scaled helper and documents the physical tolerance. EV:SOURCE nscad/include/nscad/geometry.hpp:465-468 EV:SOURCE LES-POLICY-005 EV:SOURCE Tree-1.1
- On `(0, 0)-(1e6, 0)` with a vertical cutter at `x = -0.5`, `intersect_segments` returns true and writes `(0, 0)`. `param_on_segment(-5e-7, 1e6)` returns false. The oracle class is `cross_outside`, exact `x = -0.5`, measured `x = 0`, abs `0.5`, OUTSIDE. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:25-26 EV:MEASURED evidence/gadi_b2_v2_vals-O0.txt:17 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:38
- The same `0.5 m` miss past the end returns true and writes `(1000000, 0)`. `param_on_segment` of that end parameter returns false. Oracle exact `x = 1000000.5`, abs `0.5`, OUTSIDE. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:27 EV:MEASURED evidence/gadi_b2_v2_param-O0.txt:13 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:45
- On a `0.1 m` segment, a `0.5 um` miss returns false and preserves `(7, 7)`. `param_on_segment` of `t = 1.000005` on length `0.1` returns true. Oracle exact `x = 0.1000005`, class `cross_outside`. After the fix the helper accepts the miss and the existing clamp writes the endpoint `(0.1, 0)`. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:28-29 EV:MEASURED evidence/gadi_b2_v2_vals-O0.txt:19 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:51-53
- A `0.5 m` miss past the `MAX_COORDINATE` end returns true and writes `(100000000, 0)`. `param_on_segment` returns false. Oracle exact `x = 100000000.5`, abs `0.5`, OUTSIDE. The cutter endpoints sit at `MAX_COORDINATE + 0.5`, outside the envelope. The header states that the precondition covers the endpoints of the two segments, that an out-of-envelope cutter whose crossing lies farther than `GEOMETRIC_EPS` beyond an endpoint returns false without writing `out_intersection`, and that any other out-of-envelope input is outside the precondition. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:30 EV:MEASURED evidence/gadi_b2_v2_param-O0.txt:14 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:58 EV:SOURCE nscad/include/nscad/policy.hpp:17
- A `5 mm` miss on a `10000 m` segment returns true and writes `(0, 0)`. `param_on_segment` returns false. Oracle exact `x = -0.005`, abs `0.005`, OUTSIDE. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:31 EV:MEASURED evidence/gadi_b2_v2_param-O0.txt:15 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:65
- A `0.5 um` miss on a `1 m` segment already returns true and writes `(0, 0)`. `param_on_segment` returns true. Oracle abs `5e-7`, WITHIN. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:32 EV:MEASURED evidence/gadi_b2_v2_param-O0.txt:16 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:72
- Unit crossing `(5, 5)`, endpoint touch `(2, 0)`, and T-junction `(5, 0)` already match the oracle. EV:MEASURED evidence/gadi_b2_v2_vals-O0.txt:14-16 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:17-18 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:24-25 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:31-32
- The window change is bidirectional: long-edge `0.5 m` misses currently accepted become rejected, and short-edge `0.5 um` misses currently rejected become accepted. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:25-29 EV:MEASURED evidence/gadi_b2_v2_param-O0.txt:13
- `rings_meet` currently treats the `0.5 m` miss on `(0, 0)-(1e6, 0)` as a crossing. After the fix that miss returns false. The fallback distances of the start endpoints are `0.5` (`p1` to the cutter) and `1.1180339887498949` (`q1` to the long edge), both above `GEOMETRIC_EPS`, so that pair stays unmet. The end-endpoint distances `1000000.5` and `1.1180339887498949` are not consulted by the fallback. A constructed pair whose end endpoints sit `4.9999999999999998e-07` from the other edge, while the start endpoints sit about `10` away, is accepted today by `intersect_segments` and is not accepted by the start-endpoint fallback. `HatchLoops.cpp` is not edited. EV:SOURCE nscad/src/hatch/HatchLoops.cpp:36-37 EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:85-91 EV:MEASURED evidence/gadi_b2_v2_vals-O0.txt:35-38 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:196 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:199 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:202 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:205
- `param_on_segment(0.5, 0.0)` returns true, so the zero-length reject must stay in front of the window. Item 5 keeps that reject. EV:MEASURED evidence/gadi_b2_v2_param-O0.txt:19 EV:SOURCE nscad/src/internal/tolerance.hpp:33-35
- Signature and ABI stay unchanged. `Tree-1.3` requires the shared helper. EV:SOURCE Tree-1.3

### Q3. Existing tests

- `Geometry_SegmentAndLineIntersections` asserts a unit crossing and a miss whose lines meet outside both segments. Those assertions stay valid. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:76-94 EV:MEASURED evidence/gadi_b2_v2_vals-O0.txt:14
- `IsSimple_HalfUnitGapAtLongEdgeEndIsSimple` expects a simple ring when a `0.5` gap sits past a `1e6` edge. The file comment still describes the old parametric window through line 9. The comment is updated in Q5. The assertion itself does not call `intersect_segments`. EV:SOURCE nscad/tests/tolerance/is_simple_distance.cpp:3-9 EV:SOURCE nscad/tests/tolerance/is_simple_distance.cpp:17-20
- No inspected assertion requires the `0.5 m` false positive. `LES-POLICY-011` therefore rewrites the stale comment in the same step. EV:SOURCE LES-POLICY-011 EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:25
- `python3 scripts/query_index.py --impact intersect_segments` lists 22 transitive tests. `grep -nE 'intersect_segments'` on those 22 files finds calls only in `geometry_primitives.cpp` and `geometry_non_finite.cpp`. Each remaining file is inspected below. No assertion in those files changes. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:82 EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:29

| File | Inspection |
|---|---|
| `nscad/tests/atomicity/alloc_copy_selection.cpp` | `copy_selection` allocation order; no `intersect_segments` call; no assertion changes. EV:SOURCE nscad/tests/atomicity/alloc_copy_selection.cpp:80 |
| `nscad/tests/atomicity/alloc_rollback_clear.cpp` | `copy_selection` rollback; no `intersect_segments` call; no assertion changes. EV:SOURCE nscad/tests/atomicity/alloc_rollback_clear.cpp:237 |
| `nscad/tests/atomicity/edit_all_or_nothing.cpp` | failed `copy_selection` and `transform_selection`; no `intersect_segments` call; no assertion changes. EV:SOURCE nscad/tests/atomicity/edit_all_or_nothing.cpp:353 |
| `nscad/tests/atomicity/operation_scope.cpp` | `copy_selection` and `transform_selection` counts; no `intersect_segments` call; no assertion changes. EV:SOURCE nscad/tests/atomicity/operation_scope.cpp:62 |
| `nscad/tests/atomicity/rollback_and_clear.cpp` | `copy_selection` count; no `intersect_segments` call; no assertion changes. EV:SOURCE nscad/tests/atomicity/rollback_and_clear.cpp:155 |
| `nscad/tests/atomicity/selection_edit_step.cpp` | failed `copy_selection` and `transform_selection`; no `intersect_segments` call; no assertion changes. EV:SOURCE nscad/tests/atomicity/selection_edit_step.cpp:213 |
| `nscad/tests/geometry/bulge_arc_math.cpp` | `copy_selection` and `transform_selection` of bulge geometry; no `intersect_segments` call; no assertion changes. EV:SOURCE nscad/tests/geometry/bulge_arc_math.cpp:486 |
| `nscad/tests/geometry/dimension_text_angle.cpp` | `transform_selection` of dimension text; no `intersect_segments` call; no assertion changes. EV:SOURCE nscad/tests/geometry/dimension_text_angle.cpp:121 |
| `nscad/tests/geometry/geometry_primitives.cpp` | direct unit crossing and miss; those assertions stay valid. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:76-94 |
| `nscad/tests/geometry/hatch.cpp` | 10 m plate and nested island, `compute_hatch_fill` and hatch rebuild; no `intersect_segments` call; no assertion changes. EV:SOURCE nscad/tests/geometry/hatch.cpp:13-14 EV:SOURCE nscad/tests/geometry/hatch.cpp:86-108 |
| `nscad/tests/geometry/selection_insert_contract.cpp` | `transform_selection` of inserts; no `intersect_segments` call; no assertion changes. EV:SOURCE nscad/tests/geometry/selection_insert_contract.cpp:59 |
| `nscad/tests/geometry/selection_set_transforms.cpp` | `transform_selection` and `copy_selection` counts; no `intersect_segments` call; no assertion changes. EV:SOURCE nscad/tests/geometry/selection_set_transforms.cpp:226 |
| `nscad/tests/input_gate/edit_api_errors.cpp` | failed `transform_selection`; no `intersect_segments` call; no assertion changes. EV:SOURCE nscad/tests/input_gate/edit_api_errors.cpp:91 |
| `nscad/tests/input_gate/geometry_non_finite.cpp` | NaN rejects and a unit crossing; those assertions stay valid. EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:27-48 |
| `nscad/tests/input_gate/hatch_loop_simplicity.cpp` | bow-tie and self-touching loops refused as `SelfIntersectingPolygon`; no `intersect_segments` call; no assertion changes. EV:SOURCE nscad/tests/input_gate/hatch_loop_simplicity.cpp:153-169 |
| `nscad/tests/input_gate/polyline_bulge_rule.cpp` | bulge move and `transform_selection`; no `intersect_segments` call; no assertion changes. EV:SOURCE nscad/tests/input_gate/polyline_bulge_rule.cpp:224 |
| `nscad/tests/input_gate/semantic_field.cpp` | `copy_selection` counts; no `intersect_segments` call; no assertion changes. EV:SOURCE nscad/tests/input_gate/semantic_field.cpp:231 |
| `nscad/tests/refint/copy_selection_hatch_ids.cpp` | hatch id remapping after `copy_selection`; no `intersect_segments` call; no assertion changes. EV:SOURCE nscad/tests/refint/copy_selection_hatch_ids.cpp:69 |
| `nscad/tests/refint/edit.cpp` | `transform_selection` of a selection; no `intersect_segments` call; no assertion changes. EV:SOURCE nscad/tests/refint/edit.cpp:103 |
| `nscad/tests/refint/hatch.cpp` | hatch boundary ids and `copy_selection`; no `intersect_segments` call; no assertion changes. EV:SOURCE nscad/tests/refint/hatch.cpp:23-24 EV:SOURCE nscad/tests/refint/hatch.cpp:71 |
| `nscad/tests/test_error_contract.cpp` | `SelfIntersectingPolygon` numeric code and selection counts; no `intersect_segments` call; no assertion changes. EV:SOURCE nscad/tests/test_error_contract.cpp:46 |
| `nscad/tests/test_math_migration_edit.cpp` | `transform_selection` count; no `intersect_segments` call; no assertion changes. EV:SOURCE nscad/tests/test_math_migration_edit.cpp:146 |

### Q4. New tests

- `TEST_CASE(IntersectSegments_LengthScaledWindow)` in `nscad/tests/geometry/geometry_primitives.cpp`. It asserts false and preserved `(7, 7)` on the `1e6` start miss, the `1e6` end miss, the `MAX_COORDINATE` end miss, and the `10 km` `5 mm` miss; true and clamped hit `(0.1, 0)` on the `0.1 m` `0.5 um` miss; true and clamped hit `(0, 0)` on the `1 m` `0.5 um` miss; and true hit `(5, 5)` on the unit crossing. Clamped hits are the API postcondition after `std::clamp`. Exact unclamped oracle points are cited in Q2. The `MAX_COORDINATE + 0.5` cutter is the measured long-edge miss; the header states that an out-of-envelope cutter whose crossing lies farther than `GEOMETRIC_EPS` beyond an endpoint returns false without writing `out_intersection`, and that any other out-of-envelope input is outside the precondition. The test does not lock a particular clamp implementation beyond the written endpoint. EV:MEASURED evidence/gadi_b2_v2_red.result.txt:12 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:38 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:51 EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:30
- Red row: `EV:MEASURED evidence/gadi_b2_v2_red.result.txt:12`.

### Q5. Edit specification

Edit 1. Replace `nscad/src/geometry/Geometry.cpp:120-152` with:

```cpp
bool Geometry::intersect_segments(const Point2D& p1, const Point2D& p2,
                                  const Point2D& p3, const Point2D& p4,
                                  Point2D& out_intersection) noexcept {
    // non-finite input or overflow -> failure, never a NaN success
    if (!finite_pt(p1) || !finite_pt(p2) || !finite_pt(p3) || !finite_pt(p4)) {
        return false;
    }

    const Point2D d1 = p2 - p1;
    const Point2D d2 = p4 - p3;
    const double det = d1.cross(d2);
    const double len1 = d1.length();
    const double len2 = d2.length();

    // Relative parallel test (scale-aware at 8-digit coordinates).
    // Zero-length segments fail this test. !(abs(det) > rhs) rejects NaN.
    if (!std::isfinite(det) || !std::isfinite(len1) || !std::isfinite(len2) ||
        !(std::abs(det) > PARALLEL_REL_TOL * len1 * len2)) {
        return false;
    }

    const Point2D d31 = p3 - p1;
    const double rhs_t = d31.cross(d2);
    const double rhs_u = d31.cross(d1);
    if (!std::isfinite(rhs_t) || !std::isfinite(rhs_u)) {
        return false;
    }
    const double t = rhs_t / det;
    const double u = rhs_u / det;
    if (!std::isfinite(t) || !std::isfinite(u)) {
        return false;
    }
    // Length-scaled GEOMETRIC_EPS window on both segments.
    if (detail::param_on_segment(t, len1) && detail::param_on_segment(u, len2)) {
        const double clamped_t = std::clamp(t, 0.0, 1.0);
        const Point2D hit = p1 + d1 * clamped_t;
        if (!finite_pt(hit)) {
            return false;
        }
        out_intersection = hit;
        return true;
    }

    return false;
}
```

Edit 2. Replace `nscad/include/nscad/geometry.hpp:465-468` with:

```cpp
    /// Intersection of the closed segments [p1, p2] and [p3, p4].
    /// Returns false and leaves out_intersection unchanged for non-finite
    /// input, a parallel or zero-length segment, a collinear overlap, a miss
    /// farther than GEOMETRIC_EPS beyond an endpoint, or a non-finite hit.
    /// A crossing within GEOMETRIC_EPS of an endpoint is accepted and the
    /// hit is clamped onto the segment. The window is
    /// detail::param_on_segment on each segment length. Zero-length segments
    /// are rejected. A non-zero segment shorter than GEOMETRIC_EPS can still
    /// cross. Collinear overlap is reported by segments_overlap.
    /// Precondition: the endpoints of the two segments are finite
    /// coordinates inside [-MAX_COORDINATE, MAX_COORDINATE]. An
    /// out-of-envelope cutter whose crossing lies farther than
    /// GEOMETRIC_EPS beyond an endpoint returns false without writing
    /// out_intersection; any other out-of-envelope input is outside
    /// the precondition.
    /// DBL_MAX-scale coordinates are out of contract: an intermediate
    /// difference or length can overflow, and the call then returns false
    /// without writing out_intersection. Arithmetic is unscaled.
    [[nodiscard]] static bool intersect_segments(const Point2D& p1, const Point2D& p2,
                                                 const Point2D& p3, const Point2D& p4,
                                                 Point2D& out_intersection) noexcept;
```

Edit 3. Replace `nscad/tests/tolerance/is_simple_distance.cpp:1-9` with:

```cpp
// NSCAD 2D CAD Kernel - is_simple tolerance tests
//
// Polygon2D::is_simple uses a true Euclidean distance tolerance of
// GEOMETRIC_EPS between non-adjacent edges and a fold-back test between
// adjacent edges. Geometry::intersect_segments uses the same physical
// GEOMETRIC_EPS window through detail::param_on_segment.
```

Also replace the historical note at `nscad/tests/tolerance/is_simple_distance.cpp:17-20` so it no longer states that the current kernel uses a parametric window. Keep the test assertions unchanged. Current text:

`nscad/tests/tolerance/is_simple_distance.cpp:17-20`

Replacement:

```cpp
// 1) Edge 3 runs parallel to edge 1 at 0.5 units and crosses the
//    extension of edge 0 just past its end. The real gap is 0.5, far above
//    GEOMETRIC_EPS: the ring is simple.
```

Edit 4. Append to `nscad/tests/geometry/geometry_primitives.cpp`:

```cpp
TEST_CASE(IntersectSegments_LengthScaledWindow) {
    Point2D hit{7.0, 7.0};
    ASSERT_FALSE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1e6, 0.0},
                                             Point2D{-0.5, -1.0}, Point2D{-0.5, 1.0}, hit));
    ASSERT_NEAR(hit.x, 7.0, 0.0);
    ASSERT_NEAR(hit.y, 7.0, 0.0);
    ASSERT_FALSE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1e6, 0.0},
                                             Point2D{1000000.5, -1.0}, Point2D{1000000.5, 1.0}, hit));
    ASSERT_NEAR(hit.x, 7.0, 0.0);
    ASSERT_FALSE(Geometry::intersect_segments(Point2D{-MAX_COORDINATE, 0.0}, Point2D{MAX_COORDINATE, 0.0},
                                             Point2D{MAX_COORDINATE + 0.5, -1.0},
                                             Point2D{MAX_COORDINATE + 0.5, 1.0}, hit));
    ASSERT_FALSE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{10000.0, 0.0},
                                             Point2D{-0.005, -1.0}, Point2D{-0.005, 1.0}, hit));
    ASSERT_TRUE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{0.1, 0.0},
                                            Point2D{0.1 + 5e-7, -1.0}, Point2D{0.1 + 5e-7, 1.0}, hit));
    ASSERT_NEAR(hit.x, 0.1, 1e-9);
    ASSERT_NEAR(hit.y, 0.0, 1e-9);
    ASSERT_TRUE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1.0, 0.0},
                                            Point2D{-5e-7, -1.0}, Point2D{-5e-7, 1.0}, hit));
    ASSERT_NEAR(hit.x, 0.0, 1e-9);
    ASSERT_NEAR(hit.y, 0.0, 1e-9);
    ASSERT_TRUE(Geometry::intersect_segments(Point2D{0.0, 5.0}, Point2D{10.0, 5.0},
                                            Point2D{5.0, 0.0}, Point2D{5.0, 10.0}, hit));
    ASSERT_NEAR(hit.x, 5.0, 1e-9);
    ASSERT_NEAR(hit.y, 5.0, 1e-9);
    return true;
}
```

Verification is the shared Phase 4 sequence in section 9.

---

## 5. ACT-GEOMETRY-027 - document the degeneracy split

### Q1. Impact map

- `intersect_segments` rejects a zero-length segment through the parallel test `std::abs(det) <= PARALLEL_REL_TOL * len1 * len2`, because a zero direction makes `det` and the length product 0. EV:SOURCE nscad/src/geometry/Geometry.cpp:133-134
- `segments_overlap` rejects `policy::is_zero(len1) || policy::is_zero(len2)`, and `policy::is_zero` is `std::abs(a) <= GEOMETRIC_EPS`. EV:SOURCE nscad/src/geometry/Geometry.cpp:160-161 EV:SOURCE nscad/include/nscad/policy.hpp:126-127
- Owner decision on [backlog.md](backlog.md) `:113`: keep both thresholds and document the complementary roles. EV:SOURCE nscad/include/nscad/geometry.hpp:465-470
- Callers are those of items 4 and 6. No caller depends on a zero-length `intersect_segments` success. EV:SOURCE nscad/src/hatch/HatchLoops.cpp:35
- Copy sweep commands for the zero-length and `policy::is_zero` length rejects. EV:SOURCE nscad/src/geometry/Geometry.cpp:133-134 EV:SOURCE nscad/src/geometry/Geometry.cpp:160-161

```text
grep -rnE 'is_zero\(len' nscad/src nscad/include nscad/tests
grep -rnE 'PARALLEL_REL_TOL \* .*length' nscad/src nscad/include
```

| Hit | Verdict |
|---|---|
| `nscad/src/geometry/Geometry.cpp:133-134` zero-length reject via the parallel product | included in this plan; keep the reject and document it. EV:SOURCE nscad/src/geometry/Geometry.cpp:133-134 |
| `nscad/src/geometry/Geometry.cpp:160-161` `policy::is_zero` length reject | included in this plan; keep the reject and document it. EV:SOURCE nscad/src/geometry/Geometry.cpp:160-161 |
| `nscad/src/geometry/Geometry.cpp:272` `policy::is_zero(len)` in another Geometry helper | not the same pattern; not an intersection or overlap gate. EV:SOURCE nscad/src/geometry/Geometry.cpp:272 |
| `nscad/src/geometry/Point.cpp:29` `policy::is_zero(len)` in `normalized` | not the same pattern; already audited sibling. EV:SOURCE nscad/src/geometry/Point.cpp:29 |
| `nscad/src/edit/Grip.cpp:410` and `Dimension.cpp` length `is_zero` sites | not the same pattern; other units' short-vector tests. EV:SOURCE nscad/src/edit/Grip.cpp:410 EV:SOURCE nscad/src/dimension/Dimension.cpp:132 |

### Q2. Breakage and contract risk

Undocumented contract: DOCUMENT. Verdict item 14 records that the header omits the zero-length reject, the collinear-overlap reject, and the short-segment split. The owner decision documents those contracts and keeps the current degeneracy results. EV:SOURCE nscad/include/nscad/geometry.hpp:465-470 EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:36-42

- Verdict item 14 records that `geometry.hpp:465-470` does not state the zero-length reject, the collinear-overlap reject, or the short-segment split. The owner decision documents those contracts and keeps the current degeneracy results. EV:SOURCE nscad/include/nscad/geometry.hpp:465-470
- A zero-length point on a diagonal, on a horizontal segment, and at an endpoint returns false and preserves `(7, 7)`. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:36-38
- Endpoint touch and T-junction of non-degenerate segments return true. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:34-35
- Collinear overlap returns false from `intersect_segments` and true from `segments_overlap`. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:41-42
- A `5e-7 m` segment crossed at its midpoint returns true and writes `x = 2.4999999999999999e-07`. The oracle exact `x` is `2.5e-07`, WITHIN. `segments_overlap` of that short pair returns 0. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:39-40 EV:MEASURED evidence/gadi_b2_v2_vals-O0.txt:23 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:79-80
- After item 4, `param_on_segment` would accept a zero length, so the parallel reject must remain in front of the window. EV:MEASURED evidence/gadi_b2_v2_param-O0.txt:19
- `Tree-2.3` and `Tree-3.1` are met by documenting the two sibling thresholds rather than silently unifying them. EV:SOURCE Tree-2.3 EV:SOURCE Tree-3.1

### Q3. Existing tests

- `Geometry_ACornerAndAPointAreNotAnOverlap` asserts that a zero-length segment is not an overlap. That assertion stays valid. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:160-164 EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:40
- No inspected test requires `intersect_segments` to accept a zero-length contact. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:76-94 EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:36

### Q4. New tests

- No new test. The documented contracts are pinned by the measured zero-length, short-crossing, and collinear-overlap lines, and by the existing corner/point overlap test. A new case that only restates those measured results would over-lock the same inputs. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:36-42

### Q5. Edit specification

The runtime reject stays in the item 4 body: the parallel test remains before `param_on_segment`. The `segments_overlap` body in item 6 keeps `policy::is_zero`. The header text of item 4 Edit 2 and item 6 documents both contracts.

Verification is the shared Phase 4 sequence in section 9.

---

## 6. ACT-GEOMETRY-028 - reject non-finite `segments_overlap` inputs

### Q1. Impact map

- `Geometry::segments_overlap` is defined at `nscad/src/geometry/Geometry.cpp:154-185` and declared at `nscad/include/nscad/geometry.hpp:469-470`. The body has no `finite_pt` call. The header has no doc comment. EV:SOURCE nscad/src/geometry/Geometry.cpp:154-185 EV:SOURCE nscad/include/nscad/geometry.hpp:469-470
- `python3 scripts/query_index.py --callers segments_overlap` lists 0 callers on both the definition and the header. `grep -rnE 'segments_overlap' nscad/src nscad/include nscad/tests` finds the definition, the declaration, `geometry_primitives.cpp:149-162`, and `near_collinear_contract.cpp:537-559`. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:149 EV:SOURCE nscad/tests/boolean/near_collinear_contract.cpp:558-559
- `python3 scripts/query_index.py --callees segments_overlap` lists `policy::is_zero`, `Point2D::dot`, `cross`, `length`, and `operator-`. EV:SOURCE nscad/src/geometry/Geometry.cpp:154-185
- Existing helper `finite_pt` is the shared gate of `intersect_lines` and `intersect_segments`. `segments_overlap` will call the same helper. EV:SOURCE nscad/src/geometry/Geometry.cpp:19 EV:SOURCE Tree-3.1
- Copy sweep commands for `segments_overlap` call sites and the shared `finite_pt` gate. EV:SOURCE nscad/src/geometry/Geometry.cpp:154-185 EV:SOURCE nscad/src/geometry/Geometry.cpp:19

```text
grep -rnE 'segments_overlap' nscad/src nscad/include nscad/tests
grep -rnE 'finite_pt' nscad/src/geometry/Geometry.cpp
python3 scripts/query_index.py --symbol finite_pt
python3 scripts/query_index.py --callers finite_pt
```

| Hit | Verdict |
|---|---|
| `nscad/src/geometry/Geometry.cpp:154-185` missing `finite_pt` gate | included in this plan; edit in Q5. EV:SOURCE nscad/src/geometry/Geometry.cpp:154-155 |
| `nscad/src/geometry/Geometry.cpp:99` and `:124` already gate the intersection siblings | not a missing copy; those gates stay. EV:SOURCE nscad/src/geometry/Geometry.cpp:99 |
| `nscad/tests/geometry/geometry_primitives.cpp:149-162` finite overlap tests | included only as regression coverage; assertions stay. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:147-163 |
| `nscad/tests/boolean/near_collinear_contract.cpp:558-559` finite overlap calls | rewritten under item 7 because they pin the one-way rule. EV:SOURCE nscad/tests/boolean/near_collinear_contract.cpp:558-561 |

### Q2. Breakage and contract risk

Undocumented contract: CHANGE. Verdict item 16 records that the header has no doc comment and that a true result on NaN or Inf breaks fail-closed boolean semantics. The plan adds the gate and documents it. EV:SOURCE nscad/include/nscad/geometry.hpp:469-470 EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:44-51 EV:SOURCE Tree-2.2

- Verdict item 16 records that the header has no doc comment and that a true result on NaN or Inf breaks fail-closed boolean semantics. The plan adds the gate and documents it. EV:SOURCE nscad/include/nscad/geometry.hpp:469-470 EV:SOURCE Tree-2.1 EV:SOURCE Tree-2.2
- Finite overlap of `(0, 0)-(4, 0)` with `(2, 0)-(3, 0)` returns 1. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:43 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:99
- NaN on `p1.x`, `p1.y`, `p2.x`, `p2.y`, `p3.x`, and `p3.y` already returns 0. NaN on `p4.x` and `p4.y` returns 1. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:44-51
- `+Inf` and `-Inf` on `p1.x` and `p2.x` return 0. `+Inf` and `-Inf` on `p3.x` and `p4.x` return 1. `+Inf` on `p3.y` and `p4.y` returns 0. `-Inf` on `p1.y`, `p2.y`, `p3.y`, and `p4.y` returns 0. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:52-65
- `+Inf` on `p1.y` and `p2.y`, and `-Inf` on `p1.x` and `p2.x`, return 0. EV:MEASURED evidence/gadi_b2_v2_nf-O0.txt:53-56
- After the gate, every measured true result on a non-finite coordinate becomes false. Finite overlap stays true. Signed zero and a negative-coordinate overlap currently return 1 and stay inside the finite path. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:83-84
- No production caller is listed. Tests that pass finite segments keep their results. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:149-155
- A NaN or Inf input has no oracle reference value. The contract is the fail-closed boolean. EV:SOURCE Tree-2.2

### Q3. Existing tests

- `Geometry_CollinearOverlapDetection` and `Geometry_ACornerAndAPointAreNotAnOverlap` use finite coordinates only. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:147-164
- `geometry_non_finite.cpp` has no `segments_overlap` case today. EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:14-49
- No inspected test asserts true on a NaN or Inf overlap input. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:50-51

### Q4. New tests

- `TEST_CASE(SegmentsOverlap_NonFiniteReturnsFalse)` in `nscad/tests/input_gate/geometry_non_finite.cpp`. It asserts the finite overlap true, then false for NaN on each of the eight coordinates, for `+/-Inf` on each of the four x coordinates, and for `+Inf` on each of the four y coordinates. Those cases include every measured true result on a non-finite coordinate. The Inf and NaN values come from the file's existing constants. The test does not inspect intermediate lengths. EV:MEASURED evidence/gadi_b2_v2_red.result.txt:13 EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:50-59
- Red row: `EV:MEASURED evidence/gadi_b2_v2_red.result.txt:13`.

### Q5. Edit specification

The `finite_pt` gate is the first statement of the `segments_overlap` body in item 7 Q5. The header text is also in that body of work.

Append to `nscad/tests/input_gate/geometry_non_finite.cpp`:

```cpp
TEST_CASE(SegmentsOverlap_NonFiniteReturnsFalse) {
    const Point2D a1{0.0, 0.0};
    const Point2D a2{4.0, 0.0};
    const Point2D b1{2.0, 0.0};
    const Point2D b2{3.0, 0.0};
    const double ninf = -Inf;
    ASSERT_TRUE(Geometry::segments_overlap(a1, a2, b1, b2));
    ASSERT_FALSE(Geometry::segments_overlap(Point2D{NaN, 0.0}, a2, b1, b2));
    ASSERT_FALSE(Geometry::segments_overlap(Point2D{0.0, NaN}, a2, b1, b2));
    ASSERT_FALSE(Geometry::segments_overlap(a1, Point2D{NaN, 0.0}, b1, b2));
    ASSERT_FALSE(Geometry::segments_overlap(a1, Point2D{4.0, NaN}, b1, b2));
    ASSERT_FALSE(Geometry::segments_overlap(a1, a2, Point2D{NaN, 0.0}, b2));
    ASSERT_FALSE(Geometry::segments_overlap(a1, a2, Point2D{2.0, NaN}, b2));
    ASSERT_FALSE(Geometry::segments_overlap(a1, a2, b1, Point2D{NaN, 0.0}));
    ASSERT_FALSE(Geometry::segments_overlap(a1, a2, b1, Point2D{3.0, NaN}));
    ASSERT_FALSE(Geometry::segments_overlap(Point2D{Inf, 0.0}, a2, b1, b2));
    ASSERT_FALSE(Geometry::segments_overlap(Point2D{ninf, 0.0}, a2, b1, b2));
    ASSERT_FALSE(Geometry::segments_overlap(a1, Point2D{Inf, 0.0}, b1, b2));
    ASSERT_FALSE(Geometry::segments_overlap(a1, Point2D{ninf, 0.0}, b1, b2));
    ASSERT_FALSE(Geometry::segments_overlap(a1, a2, Point2D{Inf, 0.0}, b2));
    ASSERT_FALSE(Geometry::segments_overlap(a1, a2, Point2D{ninf, 0.0}, b2));
    ASSERT_FALSE(Geometry::segments_overlap(a1, a2, b1, Point2D{Inf, 0.0}));
    ASSERT_FALSE(Geometry::segments_overlap(a1, a2, b1, Point2D{ninf, 0.0}));
    ASSERT_FALSE(Geometry::segments_overlap(Point2D{0.0, Inf}, a2, b1, b2));
    ASSERT_FALSE(Geometry::segments_overlap(a1, Point2D{4.0, Inf}, b1, b2));
    ASSERT_FALSE(Geometry::segments_overlap(a1, a2, Point2D{2.0, Inf}, b2));
    ASSERT_FALSE(Geometry::segments_overlap(a1, a2, b1, Point2D{3.0, Inf}));
    return true;
}
```

Verification is the shared Phase 4 sequence in section 9.

---

## 7. ACT-GEOMETRY-029 - make `segments_overlap` swap-symmetric

### Q1. Impact map

- The current body measures only `dist3` and `dist4` from `p3` and `p4` to the supporting line of `(p1, p2)`, then tests the 1D interval on the first axis with slack `GEOMETRIC_TOLERANCE / len1`. EV:SOURCE nscad/src/geometry/Geometry.cpp:169-184
- Call sites are the test files listed in item 6. `near_collinear_contract.cpp:560-561` asserts the one-way rule. EV:SOURCE nscad/tests/boolean/near_collinear_contract.cpp:557-561
- Copy sweep commands for the one-way `dist3`/`dist4` test and the first-axis slack. EV:SOURCE nscad/src/geometry/Geometry.cpp:172-174 EV:SOURCE nscad/src/geometry/Geometry.cpp:183-184

```text
grep -rnE 'dist3|dist4' nscad/src nscad/include nscad/tests
grep -rnE 'GEOMETRIC_TOLERANCE */' nscad/src nscad/include nscad/tests
grep -rnE 'segments_overlap' nscad/tests
```

| Hit | Verdict |
|---|---|
| `nscad/src/geometry/Geometry.cpp:172-174` one-way `dist3`/`dist4` | included in this plan; edit in Q5. EV:SOURCE nscad/src/geometry/Geometry.cpp:172-174 |
| `nscad/src/geometry/Geometry.cpp:183` slack `GEOMETRIC_TOLERANCE / len1` only | included in this plan; apply the same slack on the second axis. EV:SOURCE nscad/src/geometry/Geometry.cpp:183-184 |
| `nscad/tests/boolean/near_collinear_contract.cpp:534-564` pins the one-way rule | included in this plan; rewrite in Q5. EV:SOURCE nscad/tests/boolean/near_collinear_contract.cpp:560-561 |
| `nscad/tests/geometry/geometry_primitives.cpp:149-155` equal-length collinear cases | not a one-way pin; both orders already agree on those finite pairs. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:149-155 EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:72-73 |

### Q2. Breakage and contract risk

Undocumented contract: CHANGE. Verdict item 17 records that overlap is a symmetric relation and that the header states no such contract. The plan checks both directions and documents symmetry. EV:SOURCE nscad/include/nscad/geometry.hpp:469-470 EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:66-67

- Verdict item 17 records that overlap is a symmetric relation and that the header states no such contract. The plan checks both directions and documents symmetry. EV:SOURCE nscad/include/nscad/geometry.hpp:469-470
- On `A = (0, 0)-(100, 0)` and `B = (0, 0)-(1, 5e-8)`, `segments_overlap(A, B)` returns 1 and `segments_overlap(B, A)` returns 0. Oracle overlap is false in both orders. Forward `dist4` is `5e-8`. Reverse `dist4` is about `4.999999999999994e-6`. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:66-67 EV:MEASURED evidence/gadi_b2_v2_vals-O0.txt:26-27 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:108-110 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:119
- On `A = (0, 0)-(1e6, 0)` and the same short segment, the forward call returns 1 and the reverse call returns 0. Oracle overlap is false. Reverse `dist4` is about `0.05`. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:68-69 EV:MEASURED evidence/gadi_b2_v2_vals-O0.txt:28-29 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:126 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:137
- A 10 m near-collinear pair already returns 1 in both orders. Endpoint touch returns 1 in both orders. A disjoint collinear pair returns 0. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:70-75 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:144 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:153
- A 5 mm gap on a 10 km collinear pair returns 0. A 0.5 um gap returns 1. The oracle exact overlap of the 0.5 um gap is false; the kernel keeps its length-scaled slack `GEOMETRIC_TOLERANCE / len`. This item does not remove that slack. It applies the same slack on both axes so the slack test is swap-symmetric. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:77-78 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:171
- Envelope overlap returns 1 and matches the oracle. EV:MEASURED evidence/gadi_b2_v2_vals-O0.txt:34 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:180
- After the both-ways distance test, the 100 m / 1 m pair returns false in both orders, matching the oracle. Equal-length collinear overlap stays true. EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:108 EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:70-71
- `LES-POLICY-011` requires rewriting the test that pins the one-way result. EV:SOURCE LES-POLICY-011 EV:SOURCE nscad/tests/boolean/near_collinear_contract.cpp:560

### Q3. Existing tests

- `Boolean_NearCollinear_PerpDistanceMatchesSegmentsOverlap` is a `CONTRACT_TEST` at `nscad/tests/boolean/near_collinear_contract.cpp:534-621`. Lines `:560-561` assert `overlap == one_way` and `overlap_rev == (da1 <= eps && da2 <= eps)`. Those assertions pin the defect. EV:SOURCE nscad/tests/boolean/near_collinear_contract.cpp:534-561 EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:66-67
- `Geometry_CollinearOverlapDetection` uses equal-length collinear pairs and stays valid after the symmetric check. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:147-157 EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:72-75

### Q4. New tests

- `TEST_CASE(SegmentsOverlap_SwapSymmetric)` in `nscad/tests/geometry/geometry_primitives.cpp`. It asserts false on both orders of the 100 m / 1 m pair and both orders of the `1e6` m / 1 m pair; true on both orders of the 10 m collinear overlap; true on endpoint touch; false on a disjoint collinear pair. EV:MEASURED evidence/gadi_b2_v2_red.result.txt:14 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:108 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:144
- `REWRITE-TEST: Boolean_NearCollinear_PerpDistanceMatchesSegmentsOverlap`. The current case is `nscad/tests/boolean/near_collinear_contract.cpp:534-621`. The rewrite registers it as `TEST_CASE` so the red runner can name it, replaces the one-way asserts with `ASSERT_EQ(overlap, collinear)` and `ASSERT_EQ(overlap_rev, collinear)`, and adds the 100 m / 1 m pair in both orders. The 10 m classify cases stay. EV:MEASURED evidence/gadi_b2_v2_red.result.txt:16 EV:SOURCE nscad/tests/boolean/near_collinear_contract.cpp:560-561
- Red rows: `EV:MEASURED evidence/gadi_b2_v2_red.result.txt:14` and `EV:MEASURED evidence/gadi_b2_v2_red.result.txt:16`.

### Q5. Edit specification

Replace `nscad/src/geometry/Geometry.cpp:154-185` with:

```cpp
bool Geometry::segments_overlap(const Point2D& p1, const Point2D& p2,
                                const Point2D& p3, const Point2D& p4) noexcept {
    if (!finite_pt(p1) || !finite_pt(p2) || !finite_pt(p3) || !finite_pt(p4)) {
        return false;
    }
    const Point2D d1 = p2 - p1;
    const Point2D d2 = p4 - p3;
    const double len1 = d1.length();
    const double len2 = d2.length();
    if (!std::isfinite(len1) || !std::isfinite(len2)) {
        return false;
    }
    if (policy::is_zero(len1) || policy::is_zero(len2)) {
        return false;   // degenerate (near-zero) segment
    }

    // Must be (nearly) parallel. !(abs(cross) <= rhs) rejects NaN.
    const double cross = d1.cross(d2);
    if (!std::isfinite(cross) ||
        !(std::abs(cross) <= PARALLEL_REL_TOL * len1 * len2)) {
        return false;
    }

    // Both endpoints of each segment must lie on the other supporting line.
    const double dist3 = std::abs((p3 - p1).cross(d1)) / len1;
    const double dist4 = std::abs((p4 - p1).cross(d1)) / len1;
    const double dist1 = std::abs((p1 - p3).cross(d2)) / len2;
    const double dist2 = std::abs((p2 - p3).cross(d2)) / len2;
    if (!std::isfinite(dist3) || !std::isfinite(dist4) ||
        !std::isfinite(dist1) || !std::isfinite(dist2)) {
        return false;
    }
    if (dist3 > GEOMETRIC_TOLERANCE || dist4 > GEOMETRIC_TOLERANCE ||
        dist1 > GEOMETRIC_TOLERANCE || dist2 > GEOMETRIC_TOLERANCE) {
        return false;
    }

    // 1D interval overlap on both axes, each with length-scaled slack.
    const double t3 = (p3 - p1).dot(d1) / (len1 * len1);
    const double t4 = (p4 - p1).dot(d1) / (len1 * len1);
    const double u1 = (p1 - p3).dot(d2) / (len2 * len2);
    const double u2 = (p2 - p3).dot(d2) / (len2 * len2);
    if (!std::isfinite(t3) || !std::isfinite(t4) ||
        !std::isfinite(u1) || !std::isfinite(u2)) {
        return false;
    }
    const double tlo = std::min(t3, t4);
    const double thi = std::max(t3, t4);
    const double ulo = std::min(u1, u2);
    const double uhi = std::max(u1, u2);
    const double tol1 = GEOMETRIC_TOLERANCE / len1;
    const double tol2 = GEOMETRIC_TOLERANCE / len2;
    if (!std::isfinite(tol1) || !std::isfinite(tol2)) {
        return false;
    }
    const bool on1 = tlo <= 1.0 + tol1 && thi >= -tol1;
    const bool on2 = ulo <= 1.0 + tol2 && uhi >= -tol2;
    return on1 && on2;
}
```

Replace `nscad/include/nscad/geometry.hpp:469-470` with:

```cpp
    /// True when the closed segments overlap on a common supporting line.
    /// Returns false for any non-finite coordinate, for a length at most
    /// GEOMETRIC_EPS, when any intermediate length, distance, or parameter
    /// is non-finite, when either segment is farther than GEOMETRIC_EPS
    /// from the other supporting line, or when the projected intervals are
    /// disjoint beyond GEOMETRIC_EPS. The relation is symmetric in the two
    /// segments. Interval slack is GEOMETRIC_EPS / length on each axis.
    /// Precondition: finite coordinates inside [-MAX_COORDINATE, MAX_COORDINATE].
    /// DBL_MAX-scale spans are out of contract. Arithmetic is unscaled.
    [[nodiscard]] static bool segments_overlap(const Point2D& p1, const Point2D& p2,
                                               const Point2D& p3, const Point2D& p4) noexcept;
```

Append to `nscad/tests/geometry/geometry_primitives.cpp`:

```cpp
TEST_CASE(SegmentsOverlap_SwapSymmetric) {
    ASSERT_FALSE(Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{100.0, 0.0},
                                            Point2D{0.0, 0.0}, Point2D{1.0, 5e-8}));
    ASSERT_FALSE(Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{1.0, 5e-8},
                                            Point2D{0.0, 0.0}, Point2D{100.0, 0.0}));
    ASSERT_FALSE(Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{1e6, 0.0},
                                            Point2D{0.0, 0.0}, Point2D{1.0, 5e-8}));
    ASSERT_FALSE(Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{1.0, 5e-8},
                                            Point2D{0.0, 0.0}, Point2D{1e6, 0.0}));
    ASSERT_TRUE(Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{10.0, 0.0},
                                           Point2D{5.0, 0.0}, Point2D{15.0, 0.0}));
    ASSERT_TRUE(Geometry::segments_overlap(Point2D{5.0, 0.0}, Point2D{15.0, 0.0},
                                           Point2D{0.0, 0.0}, Point2D{10.0, 0.0}));
    ASSERT_TRUE(Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{10.0, 0.0},
                                           Point2D{10.0, 0.0}, Point2D{20.0, 0.0}));
    ASSERT_FALSE(Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{10.0, 0.0},
                                            Point2D{12.0, 0.0}, Point2D{20.0, 0.0}));
    return true;
}
```

Replace the current `CONTRACT_TEST` at `nscad/tests/boolean/near_collinear_contract.cpp:534-621` with:

```cpp
TEST_CASE(Boolean_NearCollinear_PerpDistanceMatchesSegmentsOverlap) {
    // A 10 m edge pair at 1e-9 rad. Collinear means both endpoints of each
    // edge are within GEOMETRIC_EPS of the other line (|cross| / length,
    // closed). That is segments_overlap's perpendicular-distance rule, in
    // both directions. The absolute cross product of this pair is above
    // MIN_LEN_SQ, which is the branch the distance test replaces.
    ASSERT_TRUE(oracle_sane());
    const double eps = policy::GEOMETRIC_EPS;
    const double rise = 10.0 * 1e-9;
    const auto subject = rect4(0.0, -4.0, 10.0, 0.0);
    const Point2D a1 = subject[2];
    const Point2D a2 = subject[3];
    const Point2D da = a2 - a1;
    const double len_a = da.length();

    auto classify = [&](const Point2D& b1, const Point2D& b2, bool& collinear, bool& overlap) -> bool {
        const Point2D db = b2 - b1;
        const double len_b = db.length();
        const double db1 = line_distance(b1, a1, da, len_a);
        const double db2 = line_distance(b2, a1, da, len_a);
        const double da1 = line_distance(a1, b1, db, len_b);
        const double da2 = line_distance(a2, b1, db, len_b);
        collinear = db1 <= eps && db2 <= eps && da1 <= eps && da2 <= eps;
        overlap = Geometry::segments_overlap(a1, a2, b1, b2);
        const bool overlap_rev = Geometry::segments_overlap(b1, b2, a1, a2);
        ASSERT_EQ(overlap, collinear);
        ASSERT_EQ(overlap_rev, collinear);
        ASSERT_TRUE(std::abs(da.cross(db)) > policy::MIN_LEN_SQ);
        return true;
    };

    ASSERT_FALSE(Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{100.0, 0.0},
                                            Point2D{0.0, 0.0}, Point2D{1.0, 5e-8}));
    ASSERT_FALSE(Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{1.0, 5e-8},
                                            Point2D{0.0, 0.0}, Point2D{100.0, 0.0}));

    auto edge_pair = [&](double y0, double y1) {
        return std::vector<Point2D>{{0.0, y0}, {10.0, y1}, {10.0, y1 + 2.0}, {0.0, y0 + 2.0}};
    };

    bool collinear = false;
    bool overlap = false;
    const double below = 0.5 * eps;
    const auto below_clip = edge_pair(below, below + rise);
    if (!classify(below_clip[0], below_clip[1], collinear, overlap)) {
        return false;
    }
    ASSERT_TRUE(collinear);
    ASSERT_TRUE(overlap);

    const double y_exact = eps;
    const auto exact_clip = edge_pair(y_exact - rise, y_exact);
    if (!classify(exact_clip[0], exact_clip[1], collinear, overlap)) {
        return false;
    }
    const double far = line_distance(exact_clip[1], a1, da, len_a);
    ASSERT_TRUE(same_double(far, eps));
    ASSERT_TRUE(collinear);
    ASSERT_TRUE(overlap);

    const double above = std::nextafter(eps, 1.0);
    const auto above_clip = edge_pair(above, above + rise);
    if (!classify(above_clip[0], above_clip[1], collinear, overlap)) {
        return false;
    }
    ASSERT_FALSE(collinear);
    ASSERT_FALSE(overlap);
    const auto above_union = polygon_boolean(subject, above_clip, PolygonBoolOp::Union);
    ASSERT_EQ(above_union.error, KernelError::None);
    ASSERT_EQ(above_union.polygons.size(), std::size_t{2});
    ASSERT_TRUE(area_matches(above_union.total_shape_area(), exact_sum(subject, above_clip)));

    // Ends at +/- (rise / 2), so the pair crosses inside the 1 um band.
    // The distance rule is collinear: the difference keeps the subject
    // vertices and does not insert the transversal crossing.
    const double half_rise = 0.5 * rise;
    const auto cross_clip = edge_pair(half_rise, -half_rise);
    if (!classify(cross_clip[0], cross_clip[1], collinear, overlap)) {
        return false;
    }
    ASSERT_TRUE(collinear);
    ASSERT_TRUE(overlap);
    const auto diff = polygon_boolean(subject, cross_clip, PolygonBoolOp::Difference);
    ASSERT_EQ(diff.error, KernelError::None);
    ASSERT_EQ(vertex_count(diff), std::size_t{4});
    ASSERT_TRUE(vertices_are(diff, subject));
    ASSERT_TRUE(area_matches(diff.total_shape_area(), exact_area(subject)));
    const auto inter = polygon_boolean(subject, cross_clip, PolygonBoolOp::Intersection);
    ASSERT_EQ(inter.error, KernelError::None);
    ASSERT_TRUE(inter.empty());
    return true;
}
```

Verification is the shared Phase 4 sequence in section 9.

---

## 8. ACT-GEOMETRY-030 - reject non-finite overlap intermediates

### Q1. Impact map

- The current body divides by `len1` and by `len1 * len1` with no `std::isfinite` check on `len1`, `len2`, `t3`, or `t4`. `std::min` and `std::max` can swallow a NaN parameter. EV:SOURCE nscad/src/geometry/Geometry.cpp:158-184 EV:SOURCE LES-GEOMETRY-002
- Owner decision on [backlog.md](backlog.md) `:116`: reject the call when any intermediate length or parameter is non-finite. EV:SOURCE nscad/include/nscad/policy.hpp:11-17
- Call sites are the test files listed in item 6. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:149
- Copy sweep of a length divide without `isfinite` in this unit is the `segments_overlap` body. `intersect_segments` divides by `det` and is covered by the item 4 `isfinite` checks. EV:SOURCE nscad/src/geometry/Geometry.cpp:138-139 EV:SOURCE nscad/src/geometry/Geometry.cpp:172-180

### Q2. Breakage and contract risk

Undocumented contract: CHANGE. Verdict item 18 records that the header states no envelope or overflow contract, and that `dmax_end` returns true through NaN swallowing. The owner decision adds explicit finiteness rejects and documents the envelope. EV:SOURCE nscad/include/nscad/geometry.hpp:469-470 EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:81 EV:SOURCE Tree-2.1

- Verdict item 18 records that the header states no envelope or overflow contract, and that `dmax_end` returns true through NaN swallowing. The owner decision adds explicit finiteness rejects and documents the envelope. EV:SOURCE nscad/include/nscad/geometry.hpp:469-470 EV:SOURCE Tree-2.1
- Opposite `DBL_MAX` endpoints return 0. A far overlap on a `DBL_MAX` first segment returns 0. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:79-80
- `(-1, 0)-(DBL_MAX, 0)` with `(0, 0)-(0.5, 0)` returns 1. The oracle exact overlap is true, with exact `t3` about `5.56e-309`. The measured true result is the NaN-swallow path named by the verdict. After the fix, a non-finite `len1` returns false. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:81 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:188-191
- Envelope span overlap returns 1 and matches the oracle. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:82 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:180
- Inside the envelope, `len1 * len1` stays finite, so the new `isfinite` rejects do not change the measured finite overlap results. EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:43 EV:MEASURED evidence/gadi_b2_v2_vals-O0.txt:25
- The item 7 body already contains the `isfinite` rejects required here. EV:SOURCE LES-GEOMETRY-002

### Q3. Existing tests

- Existing overlap tests use envelope coordinates and do not assert the `dmax_end` true result. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:147-164 EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:81

### Q4. New tests

- `TEST_CASE(SegmentsOverlap_DmaxIntermediateRejected)` in `nscad/tests/input_gate/geometry_non_finite.cpp`. It asserts false on the `dmax_end` pair and on the opposite `DBL_MAX` pair, and true on the envelope span. The envelope true result is the oracle match. EV:MEASURED evidence/gadi_b2_v2_red.result.txt:15 EV:MEASURED evidence/gadi_b2_v2_measure-O0.txt:81-82 EV:REFERENCE evidence/gadi_b2_v2_oracle.ref.txt:180
- Red row: `EV:MEASURED evidence/gadi_b2_v2_red.result.txt:15`.

### Q5. Edit specification

The runtime rejects are in the item 7 `segments_overlap` body. The header text of item 7 documents the envelope.

Append to `nscad/tests/input_gate/geometry_non_finite.cpp`:

```cpp
TEST_CASE(SegmentsOverlap_DmaxIntermediateRejected) {
    const double dmax = std::numeric_limits<double>::max();
    ASSERT_FALSE(Geometry::segments_overlap(Point2D{-1.0, 0.0}, Point2D{dmax, 0.0},
                                            Point2D{0.0, 0.0}, Point2D{0.5, 0.0}));
    ASSERT_FALSE(Geometry::segments_overlap(Point2D{-dmax, 0.0}, Point2D{dmax, 0.0},
                                            Point2D{-1.0, 0.0}, Point2D{1.0, 0.0}));
    ASSERT_TRUE(Geometry::segments_overlap(Point2D{-MAX_COORDINATE, 0.0}, Point2D{MAX_COORDINATE, 0.0},
                                           Point2D{-1.0, 0.0}, Point2D{1.0, 0.0}));
    return true;
}
```

`geometry_non_finite.cpp` already includes `<limits>`. `MAX_COORDINATE` is visible through `kernel.h`.

Verification is the shared Phase 4 sequence in section 9.

---

## 9. Phase 4 verification

Run from `/Users/ibrahim/NSCAD_WIKI` after the owner approves this plan. Do not leave `build/` inside `nscad/`.

```text
mkdir -p /tmp/nscad-phase4-ga-distance-intersect
export TMPDIR=/tmp/nscad-phase4-ga-distance-intersect
cmake -S nscad -B /tmp/nscad-phase4-ga-distance-intersect/build -DCMAKE_BUILD_TYPE=Release
cmake --build /tmp/nscad-phase4-ga-distance-intersect/build
ctest --test-dir /tmp/nscad-phase4-ga-distance-intersect/build --output-on-failure
grep -En 'param_on_segment' nscad/src/geometry/Geometry.cpp
grep -En 'finite_pt\(p1\).*finite_pt\(p4\)' nscad/src/geometry/Geometry.cpp
grep -En 'out_intersection = hit' nscad/src/geometry/Geometry.cpp
grep -En 't >= -policy::GEOMETRIC_EPS' nscad/src/geometry/Geometry.cpp
test ! -d nscad/build
rm -rf /tmp/nscad-phase4-ga-distance-intersect
```

The dimensionless window grep must print no hit in `Geometry.cpp` after the fix. The `param_on_segment` grep must print the two calls in `intersect_segments`. `ctest` must pass, including `kernel_tests`.

---

## Proposed Backlog Additions

- `PROPOSED:ACT-GEOMETRY-040` `DEFECT` `nscad/src/edit/EditTrim.cpp:112`. `add_line_hit` uses `std::abs(det) <= policy::PARALLEL_REL_TOL * d1.length() * d2.length()` with no `std::isfinite` reject. Future unit `edit-trim`. Deferred because that unit owns the trim-hit contract.
- `PROPOSED:ACT-GEOMETRY-041` `DEFECT` `nscad/src/polygon/PolygonValidate.cpp:36-37`. The comment says `Geometry::intersect_segments` tolerance scales with edge length. After this batch the sentence is stale. Future unit `polygon-validate`. Deferred because that file is outside this unit.
- `PROPOSED:ACT-GEOMETRY-042` `DEFECT` `nscad/src/geometry/Geometry.cpp:593`, `nscad/src/geometry/Geometry.cpp:601-602`. `Geometry::intersect_line_circle` writes `out_i1`/`out_i2` before the `finite_pt` check at `:595-598` and `:604-606`, leaving out parameters mutated on false return. Future unit `ga-tessellate-curves`. Deferred per Tree-3.2 because the fix is a local restructure with no shared helper.
- `PROPOSED:ACT-GEOMETRY-043` `DEFECT` `nscad/src/geometry/Geometry.cpp:640`, `nscad/src/geometry/Geometry.cpp:651-652`. `Geometry::intersect_circle_circle` writes `out_i1`/`out_i2` before the `finite_pt` check at `:642-645` and `:654-656`, leaving out parameters mutated on false return. Future unit `ga-tessellate-curves`. Deferred per Tree-3.2 because the fix is a local restructure with no shared helper.

## Residue grep

`plan-v1.md` and the six `REVISE` issues of `plan-review-v1.md` named these superseded forms, all replaced in this file:

- The `is_simple_distance.cpp` header replace range ended at line 8; this plan replaces lines 1-9. The Q3 citation of that comment ended at line 8; this plan cites lines 3-9.
- The `rings_meet` fallback was described as accepting a pair when a distance of one of the two endpoints is within `GEOMETRIC_EPS`; this plan states that the fallback tests only the start endpoints `p1` and `q1`.
- `ACT-GEOMETRY-031` was described as already closed and left alone; this plan states that the new tests of items 2, 4, 6, 7 and 8 close the remaining TEST_GAP.
- Evidence stems, overlay paths, and the oracle case counts of `plan-v1.md` are replaced by the `gadi_b2_v2_*` runs recorded above (28 cases, 22 WITHIN).
- The item 2 impact map named only the first `compute_corners` call; this plan also names `PolygonOffset.cpp:348`.
- The `intersect_segments` header precondition was the same one-line envelope sentence used for `intersect_lines`; this plan states that the precondition covers the endpoints of the two segments, that an out-of-envelope cutter whose crossing lies farther than `GEOMETRIC_EPS` beyond an endpoint returns false without writing `out_intersection`, and that any other out-of-envelope input is outside the precondition.
- Item 4 Q3 stopped at the two direct tests; this plan inspects all 22 transitive tests.
- The hatch citation range of the first draft of this revision stopped before the end-endpoint distances; this plan cites `gadi_b2_v2_measure-O0.txt:85-91`.

```text
grep -En 'is_simple_distance[.]cpp:1-8' plan-ga-distance-intersect-2.md
(no output)
0 stale hits

grep -En 'is_simple_distance[.]cpp:3-8' plan-ga-distance-intersect-2.md
(no output)
0 stale hits

grep -En 'either[ ]endpoint' plan-ga-distance-intersect-2.md
(no output)
0 stale hits

grep -En 'either[ ]endpoint-to-segment' plan-ga-distance-intersect-2.md
(no output)
0 stale hits

grep -En 'not[ ]reopened' plan-ga-distance-intersect-2.md
(no output)
0 stale hits

grep -En 'gadi_b2_[m]easure' plan-ga-distance-intersect-2.md
(no output)
0 stale hits

grep -En 'gadi_b2_[n]f' plan-ga-distance-intersect-2.md
(no output)
0 stale hits

grep -En 'gadi_b2_[v]als' plan-ga-distance-intersect-2.md
(no output)
0 stale hits

grep -En 'gadi_b2_[p]aram' plan-ga-distance-intersect-2.md
(no output)
0 stale hits

grep -En 'gadi_b2_[o]racle' plan-ga-distance-intersect-2.md
(no output)
0 stale hits

grep -En 'gadi_b2_[r]ed' plan-ga-distance-intersect-2.md
(no output)
0 stale hits

grep -En '24[ ]cases' plan-ga-distance-intersect-2.md
(no output)
0 stale hits

grep -En '18[ ]WITHIN' plan-ga-distance-intersect-2.md
(no output)
0 stale hits

grep -En 'overlays/geometry_non_finite[.]cpp' plan-ga-distance-intersect-2.md
(no output)
0 stale hits

grep -En 'overlays/geometry_primitives[.]cpp' plan-ga-distance-intersect-2.md
(no output)
0 stale hits

grep -En 'overlays/near_collinear_contract[.]cpp' plan-ga-distance-intersect-2.md
(no output)
0 stale hits

grep -En 'the call is `:30[1]`' plan-ga-distance-intersect-2.md
(no output)
0 stale hits

grep -En 'distance_to_segment[ ]fallback' plan-ga-distance-intersect-2.md
(no output)
0 stale hits

grep -En 'measure-O0[.]txt:86-90' plan-ga-distance-intersect-2.md
(no output)
0 stale hits

grep -En '^[[:space:]]*/// Precondition: finite coordinates insid[e]' plan-ga-distance-intersect-2.md
190:    /// Precondition: finite coordinates inside [-MAX_COORDINATE, MAX_COORDINATE].
751:    /// Precondition: finite coordinates inside [-MAX_COORDINATE, MAX_COORDINATE].
Hit at line 190 is the intersect_lines header, whose envelope sentence is unchanged. Hit at line 751 is the segments_overlap header, whose envelope sentence is unchanged. Neither hit is the superseded intersect_segments header.
0 stale hits
```

## Plan History

`actions/plan-ga-distance-intersect-2-history/` is an unchanged copy of the Phase 3 plan folder (plan versions, reviews, evidence); each review binds its plan by PLAN-SHA256.

- [plan-v1.md](plan-ga-distance-intersect-2-history/plan-v1.md) sha256 `be6d455c91147a4e0c0f0fe6ca6dc7b99f5ce82dac5906d385b31f09cb8734a3`, review [plan-review-v1.md](plan-ga-distance-intersect-2-history/plan-review-v1.md) (`REVISE`)
- [plan-v2.md](plan-ga-distance-intersect-2-history/plan-v2.md) sha256 `c1dd1414a43f40bb81f72f3c3a17060eaa283d9e52f3e6072dd93ef70ba5b2b8`, review [plan-review-v2.md](plan-ga-distance-intersect-2-history/plan-review-v2.md) (`PASS`)
- evidence: `plan-ga-distance-intersect-2-history/evidence/` (125 file(s))
