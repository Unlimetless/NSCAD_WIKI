# Fix Plan - `ga-distance-intersect` batch 1 (Phase 3: ACT-GEOMETRY-019, 020, 021, 022, 023, 031)

- **Target Repo:** Local twin `NSCAD_WIKI/nscad/` (`Unlimetless/nscad` untouched)
- **Audited Kernel Commit:** `0730f1e` (`0730f1edb77cc13ee421e13155bc304918eae9c5`)
- **Planned Against:** `nscad/` commit `0730f1e` (`git log -1 --format=%h -- nscad`). `git status --short -- nscad` is empty. `nscad/build` is absent. This plan does not edit `actions/backlog.md`, `wiki/sources/mod-geometry.md`, or `audits/ga-distance-intersect/`.
- **Source Archives:** [verdict.md](../audits/ga-distance-intersect/0730f1e/verdict.md), [verify.md](../audits/ga-distance-intersect/0730f1e/verify.md)
- **Backlog:** [backlog.md](backlog.md) rows `ACT-GEOMETRY-019` (`:105`) through `ACT-GEOMETRY-023` (`:109`) and `ACT-GEOMETRY-031` (`:117`).
- **Module Card:** [mod-geometry.md](../wiki/sources/mod-geometry.md)
- **Index:** `python3 scripts/query_index.py` on `wiki/_generated/codebase_index.json` at `source_commit 0730f1e`. Static AST is a lower bound. Unqualified names also match other overloads; each section names the overload in scope.
- **Plan Status:** `COMPLETED (335f131)` (applied to local twin `NSCAD_WIKI/nscad/` by owner push, verified via `ctest` 10/10 + `kernel_tests` 1755/1755 + `build_index.py` + `lint_wiki.py --strict`)
- **Revision:** `plan-v2.md` addresses every Required Fix of `plan-review-v1.md`. `plan-v1.md` is unchanged.

Owner decisions applied from [backlog.md](backlog.md): keep unscaled `std::sqrt(dx*dx + dy*dy)` in `Geometry::distance`, `Point2D::distance_to`, and `Point2D::length` inside `[-MAX_COORDINATE, MAX_COORDINATE]` (`ACT-GEOMETRY-019`); keep unscaled dot-product projection in `closest_point_on_segment` without a `DBL_MIN` scaled fallback (`ACT-GEOMETRY-021`); keep unscaled composition `distance(pt, closest_point_on_segment(...))` with the finite-input gates from `ACT-GEOMETRY-020`/`022` (`ACT-GEOMETRY-023`).

Lessons applied from [lessons.md](../lessons.md): `LES-POLICY-003` (each new guard has a test that fails if that guard is deleted; the `distance_to_segment` gate is a defensive sibling of the `closest_point_on_segment` gate), `LES-POLICY-004` (one finite-point predicate, `finite_pt`), `LES-POLICY-008` (Inf and NaN probe inputs loaded from volatile), `LES-POLICY-011` (no inspected test pins the Inf clamp of `closest_point_on_segment` or the finite Inf-endpoint distance), `LES-POLICY-012` (every copy of the missing finite gate and of unscaled length is listed), `LES-POLICY-013` (backlog IDs are canonical), `LES-INTERNAL-002` (non-finite numeric paths return quiet NaN, never a finite sentinel), `LES-GEOMETRY-008` (non-finite length is NaN, not `{+0,+0}`), `LES-MATH-009` (`std::sqrt` stays on the kept unscaled path), `Tree-1.3` (sibling predicates share `finite_pt`), `Tree-2.1` (reject non-finite input before numeric work on the gated APIs), `Tree-2.2` (quiet NaN on misuse), `Tree-2.3` (document preconditions), `Tree-3.1` (sibling agreement), `Tree-3.2` (defer unaudited-unit copies). Pending branches `Tree-4.1.2`, `Tree-4.2`, `Tree-4.3`, `Tree-4.4` carry no contract and are not cited.

`python3 scripts/query_index.py --tests geometry` reports 111 direct module tests and 201 transitive module tests.

Evidence commands (all against commit `0730f1e`):

```text
python3 scripts/run_probe.py --driver plan-ga-distance-intersect-1-history/drivers/gadi_b1_v2_measure.cpp --evidence-dir plan-ga-distance-intersect-1-history/evidence --name gadi_b1_v2_measure
python3 scripts/run_probe.py --driver plan-ga-distance-intersect-1-history/drivers/gadi_b1_v2_exact.cpp --evidence-dir plan-ga-distance-intersect-1-history/evidence --name gadi_b1_v2_exact
python3 scripts/ref_oracle.py --spec plan-ga-distance-intersect-1-history/specs/gadi_b1_v2_oracle.json --evidence-dir plan-ga-distance-intersect-1-history/evidence --name gadi_b1_v2_oracle
python3 scripts/run_red_test.py --overlay nscad/tests/input_gate/geometry_non_finite.cpp=plan-ga-distance-intersect-1-history/overlays/geometry_non_finite_v2.cpp --evidence-dir plan-ga-distance-intersect-1-history/evidence --test ClosestPoint_NonFiniteReturnsNaN --test DistanceToSegment_NonFiniteReturnsNaN --name gadi_b1_v2_red
```

`gadi_b1_v2_measure` and `gadi_b1_v2_exact` printed IDENTICAL output at `-O0` and `-O2`. `gadi_b1_v2_oracle` exited 1 because the two scale-end cases are OUTSIDE; the eight envelope cases are WITHIN. `gadi_b1_v2_red` exited 0: both named tests are RED at `-O0` and `-O2`.

## Files Permitted to Edit in Phase 4

- `nscad/src/geometry/Geometry.cpp`
- `nscad/include/nscad/geometry.hpp`
- `nscad/tests/input_gate/geometry_non_finite.cpp`

Phase 4 edits no other file. In particular it leaves unchanged: `nscad/src/geometry/Point.cpp` (unscaled `distance_to` and the `length()` body stay; only the `geometry.hpp` comments of those methods change), `nscad/src/internal/polygon_boolean_internal.hpp`, `nscad/src/snap/SnapEngine.cpp`, `nscad/src/edit/EditTrim.cpp`, `nscad/src/polygon/Polygon.cpp`, `nscad/src/polygon/PolygonOffset.cpp`, `nscad/src/polygon/PolygonValidate.cpp`, `nscad/src/polygon/Region.cpp`, `nscad/src/polygon/Simplify.cpp`, `nscad/src/polygon/OffsetRingsCheck.cpp`, `nscad/src/geometry/Entity.cpp`, `nscad/src/hatch/HatchLoops.cpp`, `nscad/src/edit/EditOffset.cpp`, `nscad/tests/geometry/geometry_primitives.cpp`, `nscad/CMakeLists.txt`, `actions/`, `audits/`, `wiki/`, and `Unlimetless/nscad`. It does not create `nscad/build/`.

`geometry_non_finite.cpp` is already registered (`nscad/CMakeLists.txt:511`). No `CMakeLists.txt` line is added. `-Wfloat-equal` is an error (`nscad/CMakeLists.txt:53-54`), so tests compare with `std::isnan`, `std::isfinite`, and `ASSERT_NEAR`, never `==` on doubles.

Match snippets by text. Apply `geometry.hpp` comment hunks from the bottom of the `Geometry` declarations upward so earlier line numbers stay the pre-edit numbers.

---

## 1. Scope

| ID | Kind | Target | Included? | Edit |
|---|---|---|---|---|
| `ACT-GEOMETRY-019` | `DESIGN_DECISION` | `nscad/src/geometry/Geometry.cpp:58-60` | Yes | Keep unscaled `distance_to`. Document the envelope precondition on `Geometry::distance`, `Point2D::distance_to`, and `Point2D::length`. |
| `ACT-GEOMETRY-020` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:62-80` | Yes | Gate `closest_point_on_segment` with `finite_pt` before the `c2 <= 0.0` branch. Return `{quiet_NaN, quiet_NaN}` on any non-finite input. Document the contract. |
| `ACT-GEOMETRY-021` | `DESIGN_DECISION` | `nscad/src/geometry/Geometry.cpp:62-80` | Yes | Keep unscaled `c2 = v.dot(v)`. Document the envelope precondition. No scaled fallback. |
| `ACT-GEOMETRY-022` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:82-85` | Yes | Gate `distance_to_segment` with `finite_pt`. Return `quiet_NaN` on any non-finite input. Document the contract. |
| `ACT-GEOMETRY-023` | `DESIGN_DECISION` | `nscad/src/geometry/Geometry.cpp:82-85` | Yes | Keep unscaled composition. Document the envelope precondition. |
| `ACT-GEOMETRY-031` | `TEST_GAP` | `nscad/tests/input_gate/geometry_non_finite.cpp:14-48` | Yes | Add direct tests that `closest_point_on_segment` and `distance_to_segment` return NaN on NaN and `+/-Inf` on both coordinates, including a zero-length segment. Remaining Item 20 coverage that needs batch 2 code is listed in section 7 Q4 and is added with those batch 2 items. |
| `ACT-GEOMETRY-024` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:99-109` | No | APPROVED (batch 2) |
| `ACT-GEOMETRY-025` | `DESIGN_DECISION` | `nscad/src/geometry/Geometry.cpp:94-104` | No | APPROVED (batch 2) |
| `ACT-GEOMETRY-026` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:133-136` | No | APPROVED (batch 2) |
| `ACT-GEOMETRY-027` | `DESIGN_DECISION` | `nscad/src/geometry/Geometry.cpp:125-127` | No | APPROVED (batch 2) |
| `ACT-GEOMETRY-028` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:146-177` | No | APPROVED (batch 2) |
| `ACT-GEOMETRY-029` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:161-177` | No | APPROVED (batch 2) |
| `ACT-GEOMETRY-030` | `DESIGN_DECISION` | `nscad/src/geometry/Geometry.cpp:148-176` | No | APPROVED (batch 2) |
| `PROPOSED:ACT-GEOMETRY-032` | `DEFECT` | `nscad/src/internal/polygon_boolean_internal.hpp:48-71` | No | Future unit `polygon-boolean`. `internal::closest_on_segment` has no `finite_pt` gate and uses unscaled `len_sq`. Needs that unit's own design. |
| `PROPOSED:ACT-GEOMETRY-033` | `DEFECT` | `nscad/src/snap/SnapEngine.cpp:89-119` | No | Future unit `snap-engine`. File-local `project_on_segment` (`:89-98`), `closest_on_segment` (`:100-105`), and `point_on_segment` (`:108-119`) have no `finite_pt` gate. Callers at `:264` and `:301`. Needs that unit's own design. |
| `PROPOSED:ACT-GEOMETRY-035` | `DESIGN_DECISION` | `nscad/src/dimension/Dimension.cpp:130` | No | Future unit `dimension`. Unscaled `std::sqrt(dx*dx+dy*dy)` at `:130`, `:197`, `:555`, `:722`. Needs that unit's design. |
| `PROPOSED:ACT-GEOMETRY-036` | `DESIGN_DECISION` | `nscad/src/polygon/Simplify.cpp:31-57` | No | Future unit `region-simplify`. `chord_distance` uses unscaled `len_sq <= 0.0`, unscaled projection, and unscaled `std::sqrt` at `:38`, `:46`, `:52`, `:56`. Needs that unit's design. |
| `PROPOSED:ACT-GEOMETRY-037` | `DESIGN_DECISION` | `nscad/src/polygon/OffsetRingsCheck.cpp:53` | No | Future unit `offset-rings`. Unscaled `std::sqrt(x*x+y*y)` at `:53`, `point_segment_lower` at `:60-88` with unscaled `std::sqrt(ux*ux+uy*uy)` at `:67` and no internal finiteness check. Needs that unit's design. |
| `PROPOSED:ACT-GEOMETRY-038` | `DESIGN_DECISION` | `nscad/src/block/BlockMath.cpp:58` | No | Future unit `block-resolve-math`. Unscaled `std::sqrt(ax*ax+ay*ay)`. Needs that unit's design. |
| `PROPOSED:ACT-GEOMETRY-039` | `DESIGN_DECISION` | `nscad/src/geometry/Entity.cpp:192-193` | No | Future unit `entity-bounds`. Unscaled `std::sqrt` of rotated ellipse half-extents. Needs that unit's design. |

Kernel units stay metres. `MAX_COORDINATE = 1e8` (`nscad/include/nscad/policy.hpp:17`). No `OPEN` backlog row targets this unit. `ACT-GEOMETRY-001` through `ACT-GEOMETRY-018` are `FIXED` and are not reopened.

---

## 2. ACT-GEOMETRY-019 - keep unscaled Euclidean distance; document the envelope

### Q1. Impact map

- `Geometry::distance` is defined at `nscad/src/geometry/Geometry.cpp:58-60` and declared at `nscad/include/nscad/geometry.hpp:421`. It returns `a.distance_to(b)`. EV:SOURCE nscad/src/geometry/Geometry.cpp:58-60 EV:SOURCE nscad/include/nscad/geometry.hpp:421
- `python3 scripts/query_index.py --impact distance` on the definition: direct caller `distance_to_segment` at `Geometry.cpp:82`; transitive blast radius 1; direct tests 0. EV:SOURCE nscad/src/geometry/Geometry.cpp:82
- `python3 scripts/query_index.py --impact Geometry::distance` on the header: direct caller `same_ring` at `nscad/src/hatch/HatchLoops.cpp:48`; the call itself is `HatchLoops.cpp:54`; transitive `settle_hatch_loops` and `settle_loops`; direct test `nscad/tests/geometry/hatch.cpp`. EV:SOURCE nscad/src/hatch/HatchLoops.cpp:48 EV:SOURCE nscad/src/hatch/HatchLoops.cpp:54 EV:SOURCE nscad/tests/geometry/hatch.cpp:40
- `python3 scripts/query_index.py --callees distance`: `Point2D::distance_to` at `nscad/src/geometry/Point.cpp:35`. EV:SOURCE nscad/src/geometry/Point.cpp:35-37
- `Point2D::length` is `std::sqrt(length_sq())` at `nscad/include/nscad/geometry.hpp:319`. `python3 scripts/query_index.py --callers length` reports 42 callers, including `intersect_lines` `Geometry.cpp:99`, `intersect_segments` `Geometry.cpp:125`, `segments_overlap` `Geometry.cpp:150-151`, and `normalized` `Point.cpp:24`. EV:SOURCE nscad/include/nscad/geometry.hpp:319 EV:SOURCE nscad/src/geometry/Geometry.cpp:99 EV:SOURCE nscad/src/geometry/Geometry.cpp:125 EV:SOURCE nscad/src/geometry/Geometry.cpp:150-151 EV:SOURCE nscad/src/geometry/Point.cpp:24
- `python3 scripts/query_index.py --callers distance_to` reports 16 callers, including `Geometry::distance` `Geometry.cpp:58` and `project_pick` `EditTrim.cpp:539`. EV:SOURCE nscad/src/geometry/Geometry.cpp:58 EV:SOURCE nscad/src/edit/EditTrim.cpp:552
- Existing helpers searched: `ls nscad/src/internal`; `python3 scripts/query_index.py --symbol hypot` finds `math::hypot` at `nscad/src/math/Hypot.cpp:35` with contract `<= 1 ULP` and no spurious overflow (`nscad/include/nscad/math.hpp:80-84`). The owner decision keeps unscaled `sqrt`, so `math::hypot` is rejected for this item. EV:SOURCE nscad/src/math/Hypot.cpp:35 EV:SOURCE nscad/include/nscad/math.hpp:80-84
- Copy sweep commands: `grep -rnE 'std::sqrt\(' nscad/src nscad/include nscad/tests`; `grep -rnE 'std::sqrt\(length_sq\(\)\)|std::sqrt\(distance_to_sq' nscad/src nscad/include`; `grep -rnE 'std::sqrt\(dx \* dx \+ dy \* dy\)' nscad/src nscad/include`; `grep -rnE 'Geometry::distance\(' nscad/src nscad/include nscad/tests`; `python3 scripts/query_index.py --tolerance MAX_COORDINATE`; `python3 scripts/query_index.py --symbol hypot`. EV:SOURCE nscad/src/geometry/Point.cpp:36 EV:SOURCE nscad/include/nscad/geometry.hpp:319 EV:SOURCE nscad/include/nscad/policy.hpp:17

| Hit | Verdict | Evidence |
|---|---|---|
| `nscad/src/geometry/Geometry.cpp:58-60` `Geometry::distance` | included: comment only; body stays `a.distance_to(b)` | EV:SOURCE nscad/src/geometry/Geometry.cpp:58-60 |
| `nscad/src/geometry/Point.cpp:35-37` `distance_to` | included: document in `geometry.hpp:340`; body stays | EV:SOURCE nscad/src/geometry/Point.cpp:35-37 |
| `nscad/include/nscad/geometry.hpp:319` `length` | included: document the envelope; body stays | EV:SOURCE nscad/include/nscad/geometry.hpp:319 |
| `nscad/include/nscad/geometry.hpp:340` `distance_to` declaration | included: document the envelope | EV:SOURCE nscad/include/nscad/geometry.hpp:340 |
| `nscad/src/hatch/HatchLoops.cpp:54` `Geometry::distance` | not the same pattern: caller of the kept API; in-envelope hatch lengths stay | EV:SOURCE nscad/src/hatch/HatchLoops.cpp:54 |
| `nscad/tests/geometry/hatch.cpp:40` | not the same pattern: finite hatch fill lengths | EV:SOURCE nscad/tests/geometry/hatch.cpp:40 |
| `nscad/src/math/Hypot.cpp:35` `math::hypot` | not the same pattern: scaled hypot; owner decision keeps unscaled sqrt | EV:SOURCE nscad/src/math/Hypot.cpp:35 |
| `nscad/src/math/Hypot.cpp:88` | not the same pattern: internal scaled hypot remainder | EV:SOURCE nscad/src/math/Hypot.cpp:88 |
| `nscad/src/math/Hypot.cpp:95` | not the same pattern: internal scaled hypot remainder | EV:SOURCE nscad/src/math/Hypot.cpp:95 |
| `nscad/src/math/TrigArc.cpp:73` | not the same pattern: arc sqrt of a non-length quantity | EV:SOURCE nscad/src/math/TrigArc.cpp:73 |
| `nscad/src/math/TrigArc.cpp:107` | not the same pattern: arc sqrt of a non-length quantity | EV:SOURCE nscad/src/math/TrigArc.cpp:107 |
| `nscad/src/math/TrigArc.cpp:114` | not the same pattern: arc sqrt of a non-length quantity | EV:SOURCE nscad/src/math/TrigArc.cpp:114 |
| `nscad/src/geometry/Geometry.cpp:342` `std::sqrt(chord_sq)` | not the same pattern: bulge chord length in future unit `ga-bulge-arc` | EV:SOURCE nscad/src/geometry/Geometry.cpp:342 |
| `nscad/src/internal/polygon_boolean_internal.hpp:48` | deferred: future unit `polygon-boolean`; see the Included?=No scope row | EV:SOURCE nscad/src/internal/polygon_boolean_internal.hpp:48 |
| `nscad/src/dimension/Dimension.cpp:130` | deferred: future unit `dimension`; see the Included?=No scope row | EV:SOURCE nscad/src/dimension/Dimension.cpp:130 |
| `nscad/src/dimension/Dimension.cpp:197` | deferred: future unit `dimension`; same unscaled length formula | EV:SOURCE nscad/src/dimension/Dimension.cpp:197 |
| `nscad/src/dimension/Dimension.cpp:555` | deferred: future unit `dimension`; same unscaled length formula | EV:SOURCE nscad/src/dimension/Dimension.cpp:555 |
| `nscad/src/dimension/Dimension.cpp:722` | deferred: future unit `dimension`; same unscaled length formula | EV:SOURCE nscad/src/dimension/Dimension.cpp:722 |
| `nscad/src/polygon/Simplify.cpp:38` | deferred: future unit `region-simplify`; see the Included?=No scope row | EV:SOURCE nscad/src/polygon/Simplify.cpp:38 |
| `nscad/src/polygon/Simplify.cpp:46` | deferred: future unit `region-simplify`; unscaled edge length | EV:SOURCE nscad/src/polygon/Simplify.cpp:46 |
| `nscad/src/polygon/Simplify.cpp:52` | deferred: future unit `region-simplify`; unscaled edge length | EV:SOURCE nscad/src/polygon/Simplify.cpp:52 |
| `nscad/src/polygon/Simplify.cpp:56` | deferred: future unit `region-simplify`; unscaled `sqrt(len_sq)` in `chord_distance` | EV:SOURCE nscad/src/polygon/Simplify.cpp:56 |
| `nscad/src/polygon/OffsetRingsCheck.cpp:53` | deferred: future unit `offset-rings`; see the Included?=No scope row | EV:SOURCE nscad/src/polygon/OffsetRingsCheck.cpp:53 |
| `nscad/src/polygon/OffsetRingsCheck.cpp:67` | deferred: future unit `offset-rings`; unscaled `sqrt(ux*ux+uy*uy)` | EV:SOURCE nscad/src/polygon/OffsetRingsCheck.cpp:67 |
| `nscad/src/block/BlockMath.cpp:36` | not the same pattern: discriminant sqrt, not a 2-vector length | EV:SOURCE nscad/src/block/BlockMath.cpp:36 |
| `nscad/src/block/BlockMath.cpp:39` | not the same pattern: eigenvalue sqrt, not a 2-vector length | EV:SOURCE nscad/src/block/BlockMath.cpp:39 |
| `nscad/src/block/BlockMath.cpp:40` | not the same pattern: eigenvalue sqrt, not a 2-vector length | EV:SOURCE nscad/src/block/BlockMath.cpp:40 |
| `nscad/src/block/BlockMath.cpp:58` | deferred: future unit `block-resolve-math`; see the Included?=No scope row | EV:SOURCE nscad/src/block/BlockMath.cpp:58 |
| `nscad/src/geometry/Entity.cpp:192` | deferred: future unit `entity-bounds`; see the Included?=No scope row | EV:SOURCE nscad/src/geometry/Entity.cpp:192 |
| `nscad/src/geometry/Entity.cpp:193` | deferred: future unit `entity-bounds`; same unscaled rotated-extent length | EV:SOURCE nscad/src/geometry/Entity.cpp:193 |
| `nscad/src/geometry/Transform2D.cpp:83` | not the same pattern: already-audited transform2d inverse-length | EV:SOURCE nscad/src/geometry/Transform2D.cpp:83 |
| `nscad/src/geometry/Geometry.cpp:577` | not the same pattern: circle-line unit vector, future `ga-tessellate-curves` | EV:SOURCE nscad/src/geometry/Geometry.cpp:577 |
| `nscad/src/geometry/Geometry.cpp:583` | not the same pattern: circle-line half-chord, future `ga-tessellate-curves` | EV:SOURCE nscad/src/geometry/Geometry.cpp:583 |
| `nscad/src/geometry/Geometry.cpp:629` | not the same pattern: circle-circle half-chord, future `ga-tessellate-curves` | EV:SOURCE nscad/src/geometry/Geometry.cpp:629 |
| `nscad/tests/geometry/geometry_primitives.cpp:39` | not the same pattern: test oracle `std::sqrt(4+4)` for a finite pin | EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:39 |

### Q2. Breakage and contract risk

Undocumented contract: DOCUMENT. `geometry.hpp:421` currently has no envelope precondition (verdict.md:80). EV:SOURCE nscad/include/nscad/geometry.hpp:421

- The owner decision keeps unscaled `std::sqrt(dx*dx + dy*dy)` and documents the envelope. No arithmetic change. Callers that already pass envelope coordinates keep the same bits. EV:SOURCE nscad/src/geometry/Geometry.cpp:58-60 EV:SOURCE nscad/src/geometry/Point.cpp:35-37
- Inside the envelope, `Geometry::distance((0,0),(3,4))` is `5` and matches the oracle at abs 0, rel 0, ulp 0. EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:13 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:13 EV:REFERENCE evidence/gadi_b1_v2_oracle.ref.txt:9
- `Geometry::distance((0,0),(1e8,0))` is `100000000`, WITHIN. EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:15 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:15 EV:REFERENCE evidence/gadi_b1_v2_oracle.ref.txt:15
- Span `(-1e8,0)` to `(1e8,0)` is `200000000`, WITHIN. EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:16 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:16 EV:REFERENCE evidence/gadi_b1_v2_oracle.ref.txt:18
- Envelope diagonal is `282842712.47461903`, abs `2.11921e-8`, rel `7.49254e-17`, ulp 0, WITHIN length `1e-6`. EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:17 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:17 EV:REFERENCE evidence/gadi_b1_v2_oracle.ref.txt:21
- `MAX_COORDINATE` is `1e8`. `DBL_MAX` (`1.7976931348623157e+308`) lies outside `[-MAX_COORDINATE, MAX_COORDINATE]`. `distance((DBL_MAX,0),(0,0))` is `inf` while the oracle reference is `1.7976931348623157e+308` (OUTSIDE). EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:25 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:25 EV:REFERENCE evidence/gadi_b1_v2_oracle.ref.txt:33 EV:SOURCE nscad/include/nscad/policy.hpp:17
- `DBL_MIN` (`2.2250738585072014e-308`) and `denorm_min` lie inside `[-MAX_COORDINATE, MAX_COORDINATE]`. `distance((DBL_MIN,0),(0,0))` is `0` while the reference is `2.2250738585072014e-308` (abs `2.22507e-308`, rel `1`, ulp `4503599627370496`, OUTSIDE). `distance((denorm_min,0),(0,0))` is `0`. `DBL_MIN * DBL_MIN` is `0`. EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:26-27 EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:35 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:26-27 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:35 EV:REFERENCE evidence/gadi_b1_v2_oracle.ref.txt:36
- Square overflow of a finite delta: `1e154 * 1e154` is `1e+308` (finite); `1.4e154 * 1.4e154` is `inf`. `sqrt(DBL_MIN)` is `1.4916681462400413e-154`. Those magnitudes are far from CAD scale `[GEOMETRIC_EPS, MAX_COORDINATE]`. EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:36-40 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:36-40 EV:SOURCE nscad/include/nscad/policy.hpp:26
- `Point2D::length` and `distance_to` show the same scale-end results: `len_dmax` is `inf`, `len_dmin` is `0`, `dto_dmax` is `inf`, `dto_dmin` is `0`. EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:29-34 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:29-34
- NaN on `.x` or `.y` yields `nan`. `+Inf` or `-Inf` against a finite point yields `inf`. `distance({+Inf,0},{+Inf,0})` and `distance({-Inf,0},{-Inf,0})` yield `nan` because `(+Inf)-(+Inf)` is NaN. Numeric NaN/Inf propagation stays (`Tree-2.2`). EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:19-24 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:19-24 EV:SOURCE Tree-2.2 EV:SOURCE nscad/src/geometry/Point.cpp:35-43
- ABI and signatures stay. `1e-6 m` to `1e8 m` squared deltas stay far from overflow. EV:SOURCE nscad/include/nscad/policy.hpp:17 EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:15-17
- The owner decision and `LES-INTERNAL-003` require documenting the envelope precondition when unscaled arithmetic is kept. The comment must not say that underflow happens outside `[-MAX_COORDINATE, MAX_COORDINATE]`. EV:SOURCE LES-INTERNAL-003 EV:SOURCE LES-MATH-009 EV:SOURCE nscad/include/nscad/geometry.hpp:421 EV:SOURCE nscad/include/nscad/policy.hpp:17

### Q3. Existing tests

- `nscad/tests/geometry/geometry_primitives.cpp:28` asserts `p1.length()` is `5.0` for `(3,4)`. That pin stays. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:28 EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:28 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:28
- `nscad/tests/geometry/geometry_primitives.cpp:39` asserts `p1.distance_to(p2)` of `(3,4)` and `(1,2)`. Measured `2.8284271247461903`, oracle abs `1.93346e-16`, rel `6.83581e-17`, ulp 0, WITHIN. Finite pin stays. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:39 EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:32 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:32 EV:REFERENCE evidence/gadi_b1_v2_oracle.ref.txt:12
- `nscad/tests/geometry/hatch.cpp:40` sums `Geometry::distance` of hatch segments. Finite lengths stay. EV:SOURCE nscad/tests/geometry/hatch.cpp:40
- `Point_NormalizedNonFiniteLengthIsNaN` (`geometry_primitives.cpp:807-836`) pins `normalized()` on overflow length, not the `length()` overflow value itself. It stays. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:807-836 EV:SOURCE LES-GEOMETRY-008
- No inspected test pins `DBL_MAX` distance as `+Inf` or `DBL_MIN` distance as `0`. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:10-40 EV:SOURCE LES-POLICY-011

### Q4. New tests

No new `TEST_CASE` for this item. A test that asserts the kept in-envelope `5` would be GREEN on the base commit. A test that asserts `DBL_MAX` overflow as `+Inf` would pin the documented residual. Envelope accuracy is already measured (`gadi_b1_v2_oracle.ref.txt:9-21`). The documentation edit is verified by reading the new comments after Phase 4.

### Q5. Edit specification

Edit 1. `nscad/include/nscad/geometry.hpp:319`. Current:

```cpp
    double length()                          const noexcept { return std::sqrt(length_sq()); }
```

Replacement:

```cpp
    // Unscaled sqrt(x*x + y*y). Defined for finite coordinates inside
    // [-MAX_COORDINATE, MAX_COORDINATE]. A coordinate delta whose absolute
    // value exceeds about 1.4e154 (outside that envelope) can overflow the
    // square to +Inf. Tiny non-zero magnitudes below about 1.49e-154, still
    // inside the envelope and far below GEOMETRIC_EPS, can underflow the
    // square to 0. Unscaled arithmetic is accurate across CAD scale
    // [GEOMETRIC_EPS, MAX_COORDINATE].
    double length()                          const noexcept { return std::sqrt(length_sq()); }
```

Edit 2. `nscad/include/nscad/geometry.hpp:340`. Current:

```cpp
    [[nodiscard]] double distance_to(const Point2D& other) const noexcept;
```

Replacement:

```cpp
    // Unscaled Euclidean distance. Same envelope precondition as length().
    [[nodiscard]] double distance_to(const Point2D& other) const noexcept;
```

Edit 3. `nscad/include/nscad/geometry.hpp:421`. Current:

```cpp
    [[nodiscard]] static double distance(const Point2D& a, const Point2D& b) noexcept;
```

Replacement:

```cpp
    /// Unscaled Euclidean distance, equal to a.distance_to(b).
    /// Precondition: finite coordinates inside [-MAX_COORDINATE, MAX_COORDINATE].
    /// A coordinate delta whose absolute value exceeds about 1.4e154 (outside
    /// that envelope) can overflow dx*dx+dy*dy to +Inf. Tiny non-zero
    /// magnitudes below about 1.49e-154, still inside the envelope and far
    /// below GEOMETRIC_EPS, can underflow the square to 0. Unscaled
    /// arithmetic is accurate across CAD scale [GEOMETRIC_EPS, MAX_COORDINATE].
    [[nodiscard]] static double distance(const Point2D& a, const Point2D& b) noexcept;
```

No `Geometry.cpp` or `Point.cpp` body change.

Phase 4 verification (after all batch 1 edits):

```text
rm -rf /tmp/nscad-phase4-ga-distance-intersect
mkdir -p /tmp/nscad-phase4-ga-distance-intersect/tmp
cmake -S /Users/ibrahim/NSCAD_WIKI/nscad -B /tmp/nscad-phase4-ga-distance-intersect/build -DCMAKE_BUILD_TYPE=Release
cmake --build /tmp/nscad-phase4-ga-distance-intersect/build -j 6
TMPDIR=/tmp/nscad-phase4-ga-distance-intersect/tmp ctest --test-dir /tmp/nscad-phase4-ga-distance-intersect/build --output-on-failure
grep -En 'Unscaled Euclidean distance' /Users/ibrahim/NSCAD_WIKI/nscad/include/nscad/geometry.hpp
grep -En '1.49e-154' /Users/ibrahim/NSCAD_WIKI/nscad/include/nscad/geometry.hpp
test ! -d /Users/ibrahim/NSCAD_WIKI/nscad/build
rm -rf /tmp/nscad-phase4-ga-distance-intersect
```

---

## 3. ACT-GEOMETRY-020 - finite_pt gate on closest_point_on_segment

### Q1. Impact map

- Definition `nscad/src/geometry/Geometry.cpp:62-80`. Declaration `nscad/include/nscad/geometry.hpp:422-424`. No `finite_pt` call today. The `c2 <= 0.0` branch at `Geometry.cpp:66-68` returns `seg_a` before inspecting `w = pt - seg_a`. EV:SOURCE nscad/src/geometry/Geometry.cpp:62-80 EV:SOURCE nscad/include/nscad/geometry.hpp:422-424
- `python3 scripts/query_index.py --impact closest_point_on_segment` on the definition: direct caller `distance_to_segment` `Geometry.cpp:82`. EV:SOURCE nscad/src/geometry/Geometry.cpp:83
- Header impact: direct caller `project_pick` `EditTrim.cpp:539`; direct test `geometry_primitives.cpp`. EV:SOURCE nscad/src/edit/EditTrim.cpp:548 EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:104
- Callees: `Point2D::dot`, `operator-`, `operator*`, `operator+`. EV:SOURCE nscad/src/geometry/Geometry.cpp:63-79 EV:SOURCE nscad/include/nscad/geometry.hpp:297-316
- Shared helper: file-local `finite_pt` at `Geometry.cpp:18`, contract `std::isfinite(p.x) && std::isfinite(p.y)`. `python3 scripts/query_index.py --callers finite_pt` reports 9 callers; `closest_point_on_segment` is not among them. EV:SOURCE nscad/src/geometry/Geometry.cpp:16-18 EV:SOURCE Tree-1.3
- `quiet_NaN` needs `<limits>`. `Geometry.cpp` currently includes `geometry.hpp`, `math.hpp`, `polygon_offset.hpp`, `policy.hpp`, `<algorithm>`, `<cmath>`. EV:SOURCE nscad/src/geometry/Geometry.cpp:6-11
- Copy sweep commands: `grep -rnE 'finite_pt' nscad/src nscad/include nscad/tests`; `grep -rnE 'closest_on_segment|closest_point_on_segment|project_on_segment' nscad/src nscad/include nscad/tests`; `python3 scripts/query_index.py --symbol finite_pt`; `python3 scripts/query_index.py --symbol closest_on_segment`; `ls nscad/src/internal`. EV:SOURCE nscad/src/geometry/Geometry.cpp:18 EV:SOURCE nscad/src/geometry/Geometry.cpp:62

| Hit | Verdict | Evidence |
|---|---|---|
| `nscad/src/geometry/Geometry.cpp:18` `finite_pt` | included: reuse this helper | EV:SOURCE nscad/src/geometry/Geometry.cpp:18 |
| `nscad/src/geometry/Geometry.cpp:62-80` | included: add the gate before `c2 <= 0.0` | EV:SOURCE nscad/src/geometry/Geometry.cpp:62-80 |
| `nscad/src/geometry/Geometry.cpp:83` | included with ACT-GEOMETRY-022 | EV:SOURCE nscad/src/geometry/Geometry.cpp:82-85 |
| `nscad/src/geometry/Geometry.cpp:91` `intersect_lines` | not the same pattern: already gated; batch 2 item 024 is output preservation | EV:SOURCE nscad/src/geometry/Geometry.cpp:91 |
| `nscad/src/geometry/Geometry.cpp:116` `intersect_segments` | not the same pattern: already gated | EV:SOURCE nscad/src/geometry/Geometry.cpp:116 |
| `nscad/src/geometry/Geometry.cpp:146-177` `segments_overlap` | deferred: missing gate is ACT-GEOMETRY-028, APPROVED (batch 2) | EV:SOURCE nscad/src/geometry/Geometry.cpp:146-177 |
| `nscad/src/geometry/Geometry.cpp:211` `clip_line_to_box` | not the same pattern: already calls `finite_pt`; future unit `ga-angle-clip-offset` | EV:SOURCE nscad/src/geometry/Geometry.cpp:211 |
| `nscad/src/geometry/Geometry.cpp:106` | not the same pattern: already calls `finite_pt` on the computed hit | EV:SOURCE nscad/src/geometry/Geometry.cpp:106 |
| `nscad/src/geometry/Geometry.cpp:137` | not the same pattern: already calls `finite_pt` on the computed hit | EV:SOURCE nscad/src/geometry/Geometry.cpp:137 |
| `nscad/src/geometry/Geometry.cpp:283` | not the same pattern: already gated; future unit `ga-angle-clip-offset` | EV:SOURCE nscad/src/geometry/Geometry.cpp:283 |
| `nscad/src/geometry/Geometry.cpp:290` | not the same pattern: already gated; future unit `ga-angle-clip-offset` | EV:SOURCE nscad/src/geometry/Geometry.cpp:290 |
| `nscad/src/geometry/Geometry.cpp:301` | not the same pattern: already gated; future unit `ga-bulge-arc` | EV:SOURCE nscad/src/geometry/Geometry.cpp:301 |
| `nscad/src/geometry/Geometry.cpp:353` | not the same pattern: already gated; future unit `ga-bulge-arc` | EV:SOURCE nscad/src/geometry/Geometry.cpp:353 |
| `nscad/src/geometry/Geometry.cpp:459` | not the same pattern: already gated; future unit `ga-tessellate-curves` | EV:SOURCE nscad/src/geometry/Geometry.cpp:459 |
| `nscad/src/geometry/Geometry.cpp:566` | not the same pattern: already gated; future unit `ga-tessellate-curves` | EV:SOURCE nscad/src/geometry/Geometry.cpp:566 |
| `nscad/src/geometry/Geometry.cpp:587` | not the same pattern: already calls `finite_pt` on the computed hit | EV:SOURCE nscad/src/geometry/Geometry.cpp:587 |
| `nscad/src/geometry/Geometry.cpp:596` | not the same pattern: already calls `finite_pt` on the computed hits | EV:SOURCE nscad/src/geometry/Geometry.cpp:596 |
| `nscad/src/geometry/Geometry.cpp:609` | not the same pattern: already gated; future unit `ga-tessellate-curves` | EV:SOURCE nscad/src/geometry/Geometry.cpp:609 |
| `nscad/src/geometry/Geometry.cpp:634` | not the same pattern: already calls `finite_pt` on the computed hit | EV:SOURCE nscad/src/geometry/Geometry.cpp:634 |
| `nscad/src/geometry/Geometry.cpp:646` | not the same pattern: already calls `finite_pt` on the computed hits | EV:SOURCE nscad/src/geometry/Geometry.cpp:646 |
| `nscad/src/internal/polygon_boolean_internal.hpp:48-71` | deferred: future unit `polygon-boolean`; see the Included?=No scope row | EV:SOURCE nscad/src/internal/polygon_boolean_internal.hpp:48-71 |
| `nscad/src/internal/polygon_boolean_internal.hpp:82` | deferred: caller of the polygon-boolean helper; same future unit | EV:SOURCE nscad/src/internal/polygon_boolean_internal.hpp:82 |
| `nscad/src/boolean/PolygonBoolean.cpp:157` | deferred: using-declaration of the polygon-boolean helper | EV:SOURCE nscad/src/boolean/PolygonBoolean.cpp:157 |
| `nscad/src/boolean/PolygonBoolean.cpp:397` | deferred: caller of the polygon-boolean helper | EV:SOURCE nscad/src/boolean/PolygonBoolean.cpp:397 |
| `nscad/src/snap/SnapEngine.cpp:89-98` `project_on_segment` | deferred: future unit `snap-engine`; see the Included?=No scope row | EV:SOURCE nscad/src/snap/SnapEngine.cpp:89-98 |
| `nscad/src/snap/SnapEngine.cpp:100-105` `closest_on_segment` | deferred: future unit `snap-engine`; calls `project_on_segment` at `:102` | EV:SOURCE nscad/src/snap/SnapEngine.cpp:100-105 |
| `nscad/src/snap/SnapEngine.cpp:108-119` `point_on_segment` | deferred: future unit `snap-engine`; calls `project_on_segment` at `:117` | EV:SOURCE nscad/src/snap/SnapEngine.cpp:108-119 |
| `nscad/src/snap/SnapEngine.cpp:264` | deferred: caller of `project_on_segment` | EV:SOURCE nscad/src/snap/SnapEngine.cpp:264 |
| `nscad/src/snap/SnapEngine.cpp:270` | deferred: caller of `closest_on_segment` | EV:SOURCE nscad/src/snap/SnapEngine.cpp:270 |
| `nscad/src/snap/SnapEngine.cpp:301` | deferred: caller of `project_on_segment` | EV:SOURCE nscad/src/snap/SnapEngine.cpp:301 |
| `nscad/src/snap/SnapEngine.cpp:307` | deferred: caller of `closest_on_segment` | EV:SOURCE nscad/src/snap/SnapEngine.cpp:307 |
| `nscad/src/edit/EditTrim.cpp:548` | not the same pattern: finite-gated direct caller; `trim_entity` rejects non-finite `pick` at `:789-791` and validates polyline vertices via `detail::edit_shape_error` at `:794` (`edit_guards.hpp:38-40`) | EV:SOURCE nscad/src/edit/EditTrim.cpp:548-552 EV:SOURCE nscad/src/edit/EditTrim.cpp:789-797 EV:SOURCE nscad/src/internal/edit_guards.hpp:38-40 |
| `nscad/include/nscad/geometry.hpp:422-424` | included: document the NaN contract | EV:SOURCE nscad/include/nscad/geometry.hpp:422-424 |
| `nscad/tests/geometry/geometry_primitives.cpp:104` | not the same pattern: finite interior closest-point pin; stays | EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:104-106 |
| `nscad/tests/geometry/geometry_primitives.cpp:192` | not the same pattern: zero-length segment pin; stays | EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:188-194 |

### Q2. Breakage and contract risk

Undocumented contract: CHANGE. `geometry.hpp:422-424` does not state the Inf clamp (verdict.md:101). EV:SOURCE nscad/include/nscad/geometry.hpp:422-424

- Today `pt = (+Inf, 0)` on `(0,0)-(10,0)` returns `(10, 0)` and `pt = (-Inf, 0)` returns `(0, 0)`. `pt.y = +/-Inf` already returns NaN. EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:51-54 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:51-54
- `seg_a = (+Inf, 0)`, `(-Inf, 0)`, `(0, +Inf)`, `(0, -Inf)` all return finite `(10, 0)`. EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:55-58 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:55-58
- `seg_b = (-Inf, 0)` and `(10, -Inf)` return `(0, 0)`; `seg_b = (+Inf, 0)` returns `(+Inf, 0)`; `seg_b = (10, +Inf)` returns `(10, +Inf)`. EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:59-62 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:59-62
- On a non-degenerate segment, NaN on `pt.x`, `pt.y`, `seg_a.x`, `seg_a.y`, `seg_b.x`, or `seg_b.y` already returns `{NaN, NaN}`. EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:49-50 EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:63-66 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:49-50 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:63-66
- On a zero-length segment `seg_a = seg_b = {0, 0}`, `pt = {NaN, 0}`, `{0, NaN}`, `{+Inf, 0}`, and `{-Inf, 0}` all return finite `(0, 0)` because `c2 <= 0.0` returns `seg_a` first. EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:67-70 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:67-70 EV:SOURCE nscad/src/geometry/Geometry.cpp:66-68
- After the gate, every non-finite input returns `{quiet_NaN, quiet_NaN}`, including a zero-length segment. That is the Tree-2.1 / Tree-2.2 / LES-INTERNAL-002 contract. Finite envelope results stay: interior `(5, 0)`, clamp `(0, 0)`, far end `(10, 0)`, swap `(5, 0)`, zero-length `(0, 0)`, degenerate `(3, 4)`. EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:43-48 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:43-48 EV:SOURCE Tree-2.1 EV:SOURCE Tree-2.2 EV:SOURCE LES-INTERNAL-002
- Independent closed-form check: interior foot of `(5,10)` on `(0,0)-(10,0)` is `(5, 0)` with abs 0; clamp of `(-1, 5)` is `(0, 0)` with abs 0. EV:MEASURED evidence/gadi_b1_v2_exact-O0.txt:17-18 EV:MEASURED evidence/gadi_b1_v2_exact-O2.txt:17-18
- Envelope foot of `(0, 1)` on `(-1e8, 0)-(1e8, 0)` is `(0, 0)`. EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:73 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:73 EV:MEASURED evidence/gadi_b1_v2_exact-O0.txt:19 EV:MEASURED evidence/gadi_b1_v2_exact-O2.txt:19
- `distance_to_segment` inherits the new NaN foot (`ACT-GEOMETRY-022` also gates). Finite callers stay unchanged on finite inputs. EV:SOURCE nscad/src/polygon/Polygon.cpp:156 EV:SOURCE nscad/src/geometry/Geometry.cpp:82-85
- `project_pick` is a file-local helper with sole caller `trim_chain` (`EditTrim.cpp:681`), reached from `CadDatabase::trim_entity` (`EditTrim.cpp:776`). `trim_entity` already rejects non-finite `pick` (`EditTrim.cpp:789-791`) and validates vertices (`EditTrim.cpp:794`, `edit_guards.hpp:38-40`). Finite CAD picks stay unchanged. EV:SOURCE nscad/src/edit/EditTrim.cpp:539-555 EV:SOURCE nscad/src/edit/EditTrim.cpp:681 EV:SOURCE nscad/src/edit/EditTrim.cpp:789-797 EV:SOURCE nscad/src/internal/edit_guards.hpp:38-40
- Signature and ABI stay. CAD scale `1e-6 m` to `1e8 m` stays on the finite path. EV:SOURCE nscad/include/nscad/geometry.hpp:422-424

### Q3. Existing tests

- `Geometry_SegmentAndLineIntersections` asserts closest `(5, 0)` and distance `10` on finite inputs. Those pins stay. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:101-107 EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:43 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:43 EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:74 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:74
- `Geometry_ClosestPointOnDegenerateSegment` asserts `closest_point_on_segment({10,10},{3,4},{3,4})` equals `{3,4}`. Measured `(3, 4)`. That pin stays. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:188-194 EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:47 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:47
- `geometry_non_finite.cpp` has no `closest_point_on_segment` case. EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:14-48
- No inspected test pins the Inf clamp to `(10, 0)` or `(0, 0)`, or the zero-length NaN `pt` return of finite `seg_a`. EV:SOURCE LES-POLICY-011 EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:76-107 EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:67 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:67

### Q4. New tests

New test in `nscad/tests/input_gate/geometry_non_finite.cpp`:

`TEST_CASE(ClosestPoint_NonFiniteReturnsNaN)`

It asserts the finite interior foot `(5, 0)` (does not over-lock unrelated APIs), then NaN and `+/-Inf` on `pt.x`, `pt.y`, `seg_a.x`, `seg_a.y`, `seg_b.x`, and `seg_b.y`, each expecting both coordinates NaN, then `{NaN, 0}` and `{Inf, 0}` on the zero-length segment `a == b`. Deleting the new `finite_pt` guard makes the Inf assertions fail. A gate placed after `if (c2 <= 0.0)` still fails the zero-length NaN and Inf assertions (`LES-POLICY-003`). Red run: EV:MEASURED evidence/gadi_b1_v2_red.result.txt:9

The case is written against the base API.

### Q5. Edit specification

Edit 1. `nscad/src/geometry/Geometry.cpp` includes. After `#include <cmath>` add:

```cpp
#include <limits>
```

Edit 2. `nscad/src/geometry/Geometry.cpp:62-80`. Current:

```cpp
Point2D Geometry::closest_point_on_segment(const Point2D& pt, const Point2D& seg_a, const Point2D& seg_b) noexcept {
    const Point2D v = seg_b - seg_a;
    const Point2D w = pt - seg_a;

    const double c2 = v.dot(v);   // |v|^2
    if (c2 <= 0.0) {
        return seg_a;             // zero-length (degenerate) segment
    }

    const double c1 = w.dot(v);
    if (c1 <= 0.0) {
        return seg_a;
    }
    if (c1 >= c2) {
        return seg_b;
    }

    return seg_a + v * (c1 / c2);
}
```

Replacement:

```cpp
Point2D Geometry::closest_point_on_segment(const Point2D& pt, const Point2D& seg_a, const Point2D& seg_b) noexcept {
    if (!finite_pt(pt) || !finite_pt(seg_a) || !finite_pt(seg_b)) {
        const double nan = std::numeric_limits<double>::quiet_NaN();
        return {nan, nan};
    }
    const Point2D v = seg_b - seg_a;
    const Point2D w = pt - seg_a;

    const double c2 = v.dot(v);   // |v|^2
    if (c2 <= 0.0) {
        return seg_a;             // zero-length (degenerate) segment
    }

    const double c1 = w.dot(v);
    if (c1 <= 0.0) {
        return seg_a;
    }
    if (c1 >= c2) {
        return seg_b;
    }

    return seg_a + v * (c1 / c2);
}
```

Edit 3. `nscad/include/nscad/geometry.hpp:422-424`. Current:

```cpp
    [[nodiscard]] static Point2D closest_point_on_segment(const Point2D& pt,
                                                           const Point2D& seg_a,
                                                           const Point2D& seg_b) noexcept;
```

Replacement:

```cpp
    /// Closest point on the closed segment [seg_a, seg_b].
    /// Any non-finite coordinate of pt, seg_a, or seg_b returns {NaN, NaN}.
    /// Unscaled dot-product projection. Precondition: finite coordinates
    /// inside [-MAX_COORDINATE, MAX_COORDINATE]. Tiny non-zero segment
    /// lengths below about 1.49e-154, still inside that envelope and far
    /// below GEOMETRIC_EPS, can underflow |v|^2 to 0 and return seg_a.
    /// A zero-length segment returns seg_a. Unscaled arithmetic is accurate
    /// across CAD scale [GEOMETRIC_EPS, MAX_COORDINATE].
    [[nodiscard]] static Point2D closest_point_on_segment(const Point2D& pt,
                                                           const Point2D& seg_a,
                                                           const Point2D& seg_b) noexcept;
```

Edit 4. Append to `nscad/tests/input_gate/geometry_non_finite.cpp` the case below. The red-run overlay is `plan-ga-distance-intersect-1-history/overlays/geometry_non_finite_v2.cpp`.

```cpp
TEST_CASE(ClosestPoint_NonFiniteReturnsNaN) {
    const Point2D a{0.0, 0.0};
    const Point2D b{10.0, 0.0};
    const Point2D q{5.0, 10.0};
    const double ninf = -Inf;

    const Point2D finite = Geometry::closest_point_on_segment(q, a, b);
    ASSERT_NEAR(finite.x, 5.0, 1e-9);
    ASSERT_NEAR(finite.y, 0.0, 1e-9);

    const Point2D nan_ptx = Geometry::closest_point_on_segment(Point2D{NaN, 0.0}, a, b);
    ASSERT_TRUE(std::isnan(nan_ptx.x) && std::isnan(nan_ptx.y));
    const Point2D nan_pty = Geometry::closest_point_on_segment(Point2D{0.0, NaN}, a, b);
    ASSERT_TRUE(std::isnan(nan_pty.x) && std::isnan(nan_pty.y));

    const Point2D inf_ptx = Geometry::closest_point_on_segment(Point2D{Inf, 0.0}, a, b);
    ASSERT_TRUE(std::isnan(inf_ptx.x) && std::isnan(inf_ptx.y));
    const Point2D ninf_ptx = Geometry::closest_point_on_segment(Point2D{ninf, 0.0}, a, b);
    ASSERT_TRUE(std::isnan(ninf_ptx.x) && std::isnan(ninf_ptx.y));
    const Point2D inf_pty = Geometry::closest_point_on_segment(Point2D{0.0, Inf}, a, b);
    ASSERT_TRUE(std::isnan(inf_pty.x) && std::isnan(inf_pty.y));
    const Point2D ninf_pty = Geometry::closest_point_on_segment(Point2D{0.0, ninf}, a, b);
    ASSERT_TRUE(std::isnan(ninf_pty.x) && std::isnan(ninf_pty.y));

    const Point2D inf_ax = Geometry::closest_point_on_segment(q, Point2D{Inf, 0.0}, b);
    ASSERT_TRUE(std::isnan(inf_ax.x) && std::isnan(inf_ax.y));
    const Point2D ninf_ax = Geometry::closest_point_on_segment(q, Point2D{ninf, 0.0}, b);
    ASSERT_TRUE(std::isnan(ninf_ax.x) && std::isnan(ninf_ax.y));
    const Point2D inf_ay = Geometry::closest_point_on_segment(q, Point2D{0.0, Inf}, b);
    ASSERT_TRUE(std::isnan(inf_ay.x) && std::isnan(inf_ay.y));
    const Point2D ninf_ay = Geometry::closest_point_on_segment(q, Point2D{0.0, ninf}, b);
    ASSERT_TRUE(std::isnan(ninf_ay.x) && std::isnan(ninf_ay.y));

    const Point2D inf_bx = Geometry::closest_point_on_segment(q, a, Point2D{Inf, 0.0});
    ASSERT_TRUE(std::isnan(inf_bx.x) && std::isnan(inf_bx.y));
    const Point2D ninf_bx = Geometry::closest_point_on_segment(q, a, Point2D{ninf, 0.0});
    ASSERT_TRUE(std::isnan(ninf_bx.x) && std::isnan(ninf_bx.y));
    const Point2D inf_by = Geometry::closest_point_on_segment(q, a, Point2D{10.0, Inf});
    ASSERT_TRUE(std::isnan(inf_by.x) && std::isnan(inf_by.y));
    const Point2D ninf_by = Geometry::closest_point_on_segment(q, a, Point2D{10.0, ninf});
    ASSERT_TRUE(std::isnan(ninf_by.x) && std::isnan(ninf_by.y));

    const Point2D nan_ax = Geometry::closest_point_on_segment(q, Point2D{NaN, 0.0}, b);
    ASSERT_TRUE(std::isnan(nan_ax.x) && std::isnan(nan_ax.y));
    const Point2D nan_ay = Geometry::closest_point_on_segment(q, Point2D{0.0, NaN}, b);
    ASSERT_TRUE(std::isnan(nan_ay.x) && std::isnan(nan_ay.y));
    const Point2D nan_bx = Geometry::closest_point_on_segment(q, a, Point2D{NaN, 0.0});
    ASSERT_TRUE(std::isnan(nan_bx.x) && std::isnan(nan_bx.y));
    const Point2D nan_by = Geometry::closest_point_on_segment(q, a, Point2D{10.0, NaN});
    ASSERT_TRUE(std::isnan(nan_by.x) && std::isnan(nan_by.y));

    const Point2D nan_zero = Geometry::closest_point_on_segment(Point2D{NaN, 0.0}, a, a);
    ASSERT_TRUE(std::isnan(nan_zero.x) && std::isnan(nan_zero.y));
    const Point2D inf_zero = Geometry::closest_point_on_segment(Point2D{Inf, 0.0}, a, a);
    ASSERT_TRUE(std::isnan(inf_zero.x) && std::isnan(inf_zero.y));
    return true;
}
```

Phase 4 verification: the same Release cmake/ctest sequence as section 2 Q5, plus:

```text
grep -En 'finite_pt\(pt\)' /Users/ibrahim/NSCAD_WIKI/nscad/src/geometry/Geometry.cpp
grep -En 'ClosestPoint_NonFiniteReturnsNaN' /Users/ibrahim/NSCAD_WIKI/nscad/tests/input_gate/geometry_non_finite.cpp
```

---

## 4. ACT-GEOMETRY-021 - keep unscaled projection; document the envelope

### Q1. Impact map

- Same function as ACT-GEOMETRY-020: `Geometry.cpp:62-80`. The `c2 = v.dot(v)` test is `Geometry.cpp:66-67`. EV:SOURCE nscad/src/geometry/Geometry.cpp:66-67
- Callers and tests are those listed in section 3 Q1. EV:SOURCE nscad/src/geometry/Geometry.cpp:82-83 EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:104
- Copy sweep commands: `grep -rnE 'c2 <= 0\.0|v\.dot\(v\)' nscad/src nscad/include`; `grep -rnE 'len_sq > 0|length_sq\(\) <= 0|len_sq <= 0' nscad/src nscad/include`; `grep -rnE 'len_sq' nscad/src nscad/include`; `python3 scripts/query_index.py --tolerance MIN_LEN_SQ`. EV:SOURCE nscad/src/geometry/Geometry.cpp:66-67 EV:SOURCE nscad/include/nscad/policy.hpp:34

| Hit | Verdict | Evidence |
|---|---|---|
| `nscad/src/geometry/Geometry.cpp:66-67` | included: keep; document envelope | EV:SOURCE nscad/src/geometry/Geometry.cpp:66-67 |
| `nscad/src/internal/polygon_boolean_internal.hpp:51-53` `len_sq` degenerate test | deferred: future unit `polygon-boolean`; see the Included?=No scope row | EV:SOURCE nscad/src/internal/polygon_boolean_internal.hpp:51-53 |
| `nscad/src/polygon/Simplify.cpp:31-57` `chord_distance` | deferred: future unit `region-simplify`; unscaled `len_sq <= 0.0` at `:35` and unscaled projection at `:41` | EV:SOURCE nscad/src/polygon/Simplify.cpp:31-57 |
| `nscad/src/snap/SnapEngine.cpp:91-96` | deferred: future unit `snap-engine`; unscaled `v.length_sq()` and `(p - a).dot(v) / len_sq`; uses `MIN_LEN_SQ` rather than `c2 <= 0.0`; see the Included?=No scope row | EV:SOURCE nscad/src/snap/SnapEngine.cpp:89-98 |
| `nscad/src/geometry/Transform2D.cpp:76` `len_sq` invert guard | not the same pattern: already-audited transform2d invertibility | EV:SOURCE nscad/src/geometry/Transform2D.cpp:76 |

### Q2. Breakage and contract risk

Undocumented contract: DOCUMENT. `geometry.hpp:422-424` does not state the unscaled-dot range precondition (verdict.md:137). EV:SOURCE nscad/include/nscad/geometry.hpp:422-424

- Owner decision: keep unscaled dots; no `DBL_MIN` scaled fallback. Body of the projection stays, except the finite gate from ACT-GEOMETRY-020. EV:SOURCE nscad/src/geometry/Geometry.cpp:66-79
- On segment `(0,0)-(2*DBL_MIN, 0)` with query `(DBL_MIN, 1)`, the current function returns `(0, 0)` because `c2` underflows. The same collapse happens for `2*denorm_min`. Those magnitudes lie inside `[-MAX_COORDINATE, MAX_COORDINATE]` and far below `GEOMETRIC_EPS`. EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:71-72 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:71-72 EV:SOURCE nscad/include/nscad/policy.hpp:17 EV:SOURCE nscad/include/nscad/policy.hpp:26
- Inside CAD scale the projection is exact on the measured cases in section 3 Q2. EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:43-48 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:43-48 EV:MEASURED evidence/gadi_b1_v2_exact-O0.txt:17-18 EV:MEASURED evidence/gadi_b1_v2_exact-O2.txt:17-18
- The owner decision and `LES-INTERNAL-003` require documenting the range precondition. The comment must not say that underflow happens outside `[-MAX_COORDINATE, MAX_COORDINATE]`. EV:SOURCE LES-INTERNAL-003 EV:SOURCE nscad/include/nscad/geometry.hpp:422-424
- Callers on finite envelope segments see no change. `project_pick` is finite-gated by `trim_entity`. EV:SOURCE nscad/src/edit/EditTrim.cpp:548 EV:SOURCE nscad/src/edit/EditTrim.cpp:789-791

### Q3. Existing tests

- Finite closest-point tests stay (`geometry_primitives.cpp:101-107` and `:188-194`). EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:101-107 EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:188-194
- No inspected test pins the `DBL_MIN` collapse to `seg_a`. EV:SOURCE LES-POLICY-011 EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:71 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:71

### Q4. New tests

No new `TEST_CASE`. A test that asserts the `DBL_MIN` collapse would pin a documented residual of the kept unscaled path. A test of the in-envelope foot would be GREEN on base.

### Q5. Edit specification

The documentation sentences are included in the ACT-GEOMETRY-020 `geometry.hpp` replacement (section 3 Q5 Edit 3).

No additional body change. The `c2 <= 0.0` branch stays.

Phase 4 verification: same cmake/ctest sequence as section 2 Q5, plus:

```text
grep -En 'Unscaled dot-product projection' /Users/ibrahim/NSCAD_WIKI/nscad/include/nscad/geometry.hpp
grep -En 'c2 <= 0.0' /Users/ibrahim/NSCAD_WIKI/nscad/src/geometry/Geometry.cpp
```

---

## 5. ACT-GEOMETRY-022 - quiet_NaN from distance_to_segment on non-finite input

### Q1. Impact map

- Definition `Geometry.cpp:82-85`. Declaration `geometry.hpp:425-427` with no doc comment. EV:SOURCE nscad/src/geometry/Geometry.cpp:82-85 EV:SOURCE nscad/include/nscad/geometry.hpp:425-427
- `python3 scripts/query_index.py --impact distance_to_segment` on the definition: 0 callers (AST lower bound). Header impact: 7 direct callers: `is_point_inside` `Region.cpp:88`, `contains_point` `Polygon.cpp:139`, `open_offset_keeps_clearance` `EditOffset.cpp:78`, `rings_meet` `HatchLoops.cpp:27`, `offset_keeps_clearance` `PolygonOffset.cpp:118`, `segments_touch` `PolygonValidate.cpp:43`, `adjacent_edges_fold` `PolygonValidate.cpp:71`. Transitive blast radius 74. Direct tests: 6 files including `geometry_primitives.cpp`. EV:SOURCE nscad/src/polygon/Region.cpp:107 EV:SOURCE nscad/src/polygon/Polygon.cpp:156 EV:SOURCE nscad/src/edit/EditOffset.cpp:113 EV:SOURCE nscad/src/hatch/HatchLoops.cpp:36 EV:SOURCE nscad/src/polygon/PolygonOffset.cpp:145 EV:SOURCE nscad/src/polygon/PolygonValidate.cpp:57 EV:SOURCE nscad/src/polygon/PolygonValidate.cpp:74
- Callees: `closest_point_on_segment` `Geometry.cpp:62`, `distance` `Geometry.cpp:58`. EV:SOURCE nscad/src/geometry/Geometry.cpp:83-84
- Helper: reuse `finite_pt` (`Geometry.cpp:18`). EV:SOURCE nscad/src/geometry/Geometry.cpp:18 EV:SOURCE Tree-1.3
- Copy sweep: same `finite_pt` and `distance_to_segment` greps as section 3, plus `grep -rnE 'distance_to_segment' nscad/src nscad/include nscad/tests`; `grep -rnE 'chord_distance|point_segment_lower' nscad/src nscad/include`. EV:SOURCE nscad/src/geometry/Geometry.cpp:82-85 EV:SOURCE nscad/include/nscad/geometry.hpp:425-427

| Hit | Verdict | Evidence |
|---|---|---|
| `nscad/src/geometry/Geometry.cpp:82-85` | included: add `finite_pt` gate | EV:SOURCE nscad/src/geometry/Geometry.cpp:82-85 |
| `nscad/include/nscad/geometry.hpp:425-427` | included: document | EV:SOURCE nscad/include/nscad/geometry.hpp:425-427 |
| `nscad/src/polygon/Polygon.cpp:156` | not the same pattern: finite caller after `validate()` and a non-finite query reject; `NaN <= eps` is false | EV:SOURCE nscad/src/polygon/Polygon.cpp:141-156 |
| `nscad/src/polygon/PolygonOffset.cpp:145-148` | not the same pattern: finite clearance caller using `< need` | EV:SOURCE nscad/src/polygon/PolygonOffset.cpp:145-148 |
| `nscad/src/polygon/PolygonValidate.cpp:57-75` | not the same pattern: finite touch caller; `validate()` rejects non-finite vertices first | EV:SOURCE nscad/src/polygon/PolygonValidate.cpp:57-75 EV:SOURCE nscad/src/polygon/PolygonValidate.cpp:156-197 |
| `nscad/src/polygon/Region.cpp:107` | not the same pattern: finite caller; `is_point_inside` rejects non-finite `p` at `:93-96` | EV:SOURCE nscad/src/polygon/Region.cpp:90-107 |
| `nscad/src/hatch/HatchLoops.cpp:36-37` | not the same pattern: finite caller | EV:SOURCE nscad/src/hatch/HatchLoops.cpp:36-37 |
| `nscad/src/edit/EditOffset.cpp:113-116` | not the same pattern: finite clearance caller using `< need` | EV:SOURCE nscad/src/edit/EditOffset.cpp:113-116 |
| `nscad/tests/geometry/geometry_primitives.cpp:107` | not the same pattern: finite distance pin; stays | EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:107 |
| `nscad/tests/edit/edit_offset.cpp:91-94` | not the same pattern: finite offset clearance pin | EV:SOURCE nscad/tests/edit/edit_offset.cpp:91-94 |
| `nscad/tests/geometry/concave_ortho_offset_notch.cpp:100-101` | not the same pattern: finite notch pin | EV:SOURCE nscad/tests/geometry/concave_ortho_offset_notch.cpp:100-101 |
| `nscad/tests/geometry/concave_ortho_placement_locks.cpp:116` | not the same pattern: finite placement pin | EV:SOURCE nscad/tests/geometry/concave_ortho_placement_locks.cpp:116 |
| `nscad/tests/geometry/concave_ortho_real_scale_offset.cpp:46` | not the same pattern: finite real-scale pin | EV:SOURCE nscad/tests/geometry/concave_ortho_real_scale_offset.cpp:46 |
| `nscad/tests/geometry/concave_ortho_offset_closure.cpp:80` | not the same pattern: finite closure pin | EV:SOURCE nscad/tests/geometry/concave_ortho_offset_closure.cpp:80 |
| `nscad/tests/geometry/offset_rings.cpp:54` | not the same pattern: finite ring pin | EV:SOURCE nscad/tests/geometry/offset_rings.cpp:54 |
| `nscad/tests/geometry/offset_rings.cpp:424` | not the same pattern: finite ring pin | EV:SOURCE nscad/tests/geometry/offset_rings.cpp:424 |
| `nscad/tests/geometry/polygon_offset.cpp:36-39` | not the same pattern: finite offset pin | EV:SOURCE nscad/tests/geometry/polygon_offset.cpp:36-39 |
| `nscad/src/polygon/Simplify.cpp:31-57` `chord_distance` | deferred: future unit `region-simplify`; inline point-to-segment distance | EV:SOURCE nscad/src/polygon/Simplify.cpp:31-57 |
| `nscad/src/polygon/OffsetRingsCheck.cpp:60-88` `point_segment_lower` | deferred: future unit `offset-rings`; inline point-to-segment lower bound | EV:SOURCE nscad/src/polygon/OffsetRingsCheck.cpp:60-88 |
| `nscad/src/geometry/Geometry.cpp:146` `segments_overlap` | deferred: ACT-GEOMETRY-028 APPROVED (batch 2) | EV:SOURCE nscad/src/geometry/Geometry.cpp:146 |

### Q2. Breakage and contract risk

Undocumented contract: CHANGE. `geometry.hpp:425-427` has no doc comment (verdict.md:154). EV:SOURCE nscad/include/nscad/geometry.hpp:425-427

- `distance_to_segment({5,10}, seg_a, seg_b)` returns finite `11.180339887498949` for `seg_a = (+/-Inf, 0)` and `(0, +/-Inf)`, and for `seg_b = (-Inf, 0)` and `(10, -Inf)`. Oracle distance of `(5,10)` to `(0,0)` is `11.180339887498949`, abs `5.43212e-16`, rel `4.85863e-17`, ulp 0, WITHIN. EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:85-88 EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:90 EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:92 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:85-88 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:90 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:92 EV:REFERENCE evidence/gadi_b1_v2_oracle.ref.txt:30
- `pt = (+Inf, 0)` returns `+Inf`; `pt = (0, +Inf)` returns `nan`; `pt = (-Inf, 0)` returns `+Inf`; `pt = (0, -Inf)` returns `nan`. EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:81-84 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:81-84
- `seg_b = (+Inf, 0)` and `(10, +Inf)` return `+Inf`. NaN on `pt.x`, `pt.y`, `seg_a.x`, `seg_a.y`, `seg_b.x`, or `seg_b.y` already returns `nan`. EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:79-80 EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:89 EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:91 EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:93-96 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:79-80 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:89 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:91 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:93-96
- After the gate, every non-finite input returns `quiet_NaN`. Finite interior distance stays `10`; endpoint `(-3,4)` to `(0,0)-(4,0)` stays `5`; on-segment stays `0`; zero-length stays `5`; swap stays `10`. EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:74-78 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:74-78 EV:REFERENCE evidence/gadi_b1_v2_oracle.ref.txt:24 EV:REFERENCE evidence/gadi_b1_v2_oracle.ref.txt:27
- Independent exact check: interior `10` abs 0; before-end `5` abs 0. EV:MEASURED evidence/gadi_b1_v2_exact-O0.txt:15-16 EV:MEASURED evidence/gadi_b1_v2_exact-O2.txt:15-16
- `NaN <= GEOMETRIC_EPS` is false. `NaN < 1.0` is false. `Polygon.cpp:141-156` rejects a non-finite query and an invalid polygon before `distance_to_segment <= GEOMETRIC_TOLERANCE`. `Region.cpp:90-107` rejects a non-finite query after `validate`. `PolygonValidate.cpp:156-197` rejects non-finite vertices in `validate` before `is_simple` calls `segments_touch` / `adjacent_edges_fold`. `PolygonOffset.cpp:145-148` and `EditOffset.cpp:113-116` reject clearance with `distance_to_segment(...) < need`; if NaN reached those sites, `NaN < need` is false and the clearance check would not fire. Finite production inputs stay. EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:41-42 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:41-42 EV:SOURCE nscad/src/polygon/Polygon.cpp:141-156 EV:SOURCE nscad/src/polygon/Region.cpp:90-107 EV:SOURCE nscad/src/polygon/PolygonValidate.cpp:156-197 EV:SOURCE nscad/src/polygon/PolygonOffset.cpp:145-148 EV:SOURCE nscad/src/edit/EditOffset.cpp:113-116 EV:SOURCE Tree-2.2 EV:SOURCE LES-INTERNAL-002
- The `finite_pt` gate in `distance_to_segment` is a defensive sibling gate per the owner decision of `ACT-GEOMETRY-023`, sharing `finite_pt` (`Tree-1.3`). After `ACT-GEOMETRY-020`, `closest_point_on_segment` already returns `{NaN, NaN}` on every non-finite input, and `distance(pt, {NaN, NaN})` returns NaN, so deleting only the `distance_to_segment` gate while the closest-point gate stays does not change the public NaN result. EV:SOURCE nscad/src/geometry/Geometry.cpp:62-85 EV:SOURCE Tree-1.3 EV:SOURCE LES-POLICY-003
- Signature stays. CAD envelope distances stay. EV:SOURCE nscad/include/nscad/geometry.hpp:425-427

### Q3. Existing tests

- `geometry_primitives.cpp:107` pins finite distance `10.0`. That pin stays. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:107 EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:74 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:74
- Offset and concave tests call `distance_to_segment` on finite geometry. EV:SOURCE nscad/tests/geometry/polygon_offset.cpp:36-39 EV:SOURCE nscad/tests/geometry/offset_rings.cpp:54
- No inspected test pins the finite `11.180339887498949` result on an Inf endpoint. EV:SOURCE LES-POLICY-011 EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:14-48 EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:85 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:85

### Q4. New tests

`TEST_CASE(DistanceToSegment_NonFiniteReturnsNaN)` in `nscad/tests/input_gate/geometry_non_finite.cpp`.

It asserts the finite interior distance `10.0`, then NaN and `+/-Inf` on `pt.x`, `pt.y`, `seg_a.x`, `seg_a.y`, `seg_b.x`, and `seg_b.y`, expecting `std::isnan`. The case tests the combined `ACT-GEOMETRY-020`/`022` non-finite contract and is RED on the base commit, where neither gate exists. After both gates are applied, deleting only the `distance_to_segment` gate while the `closest_point_on_segment` gate stays does not make this case fail. The `distance_to_segment` gate remains as the defensive sibling required by `ACT-GEOMETRY-023` (`Tree-1.3`, `LES-POLICY-003`). Red run: EV:MEASURED evidence/gadi_b1_v2_red.result.txt:10

### Q5. Edit specification

Edit 1. `nscad/src/geometry/Geometry.cpp:82-85`. Current:

```cpp
double Geometry::distance_to_segment(const Point2D& pt, const Point2D& seg_a, const Point2D& seg_b) noexcept {
    const Point2D closest = closest_point_on_segment(pt, seg_a, seg_b);
    return distance(pt, closest);
}
```

Replacement:

```cpp
double Geometry::distance_to_segment(const Point2D& pt, const Point2D& seg_a, const Point2D& seg_b) noexcept {
    if (!finite_pt(pt) || !finite_pt(seg_a) || !finite_pt(seg_b)) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    const Point2D closest = closest_point_on_segment(pt, seg_a, seg_b);
    return distance(pt, closest);
}
```

Edit 2. `nscad/include/nscad/geometry.hpp:425-427`. Current:

```cpp
    [[nodiscard]] static double distance_to_segment(const Point2D& pt,
                                                    const Point2D& seg_a,
                                                    const Point2D& seg_b) noexcept;
```

Replacement:

```cpp
    /// Euclidean distance from pt to the closed segment [seg_a, seg_b].
    /// Equal to distance(pt, closest_point_on_segment(pt, seg_a, seg_b)).
    /// Any non-finite coordinate of pt, seg_a, or seg_b returns quiet NaN.
    /// Precondition: finite coordinates inside [-MAX_COORDINATE, MAX_COORDINATE].
    /// A coordinate delta whose absolute value exceeds about 1.4e154 (outside
    /// that envelope) can overflow the unscaled square to +Inf. Tiny non-zero
    /// magnitudes below about 1.49e-154, still inside the envelope and far
    /// below GEOMETRIC_EPS, can underflow the square to 0. Unscaled
    /// arithmetic is accurate across CAD scale [GEOMETRIC_EPS, MAX_COORDINATE].
    [[nodiscard]] static double distance_to_segment(const Point2D& pt,
                                                    const Point2D& seg_a,
                                                    const Point2D& seg_b) noexcept;
```

Edit 3. Append to `nscad/tests/input_gate/geometry_non_finite.cpp`:

```cpp
TEST_CASE(DistanceToSegment_NonFiniteReturnsNaN) {
    const Point2D a{0.0, 0.0};
    const Point2D b{10.0, 0.0};
    const Point2D q{5.0, 10.0};
    const double ninf = -Inf;

    ASSERT_NEAR(Geometry::distance_to_segment(q, a, b), 10.0, 1e-9);

    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(Point2D{NaN, 0.0}, a, b)));
    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(Point2D{0.0, NaN}, a, b)));
    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(Point2D{Inf, 0.0}, a, b)));
    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(Point2D{ninf, 0.0}, a, b)));
    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(Point2D{0.0, Inf}, a, b)));
    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(Point2D{0.0, ninf}, a, b)));

    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(q, Point2D{NaN, 0.0}, b)));
    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(q, Point2D{0.0, NaN}, b)));
    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(q, Point2D{Inf, 0.0}, b)));
    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(q, Point2D{ninf, 0.0}, b)));
    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(q, Point2D{0.0, Inf}, b)));
    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(q, Point2D{0.0, ninf}, b)));

    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(q, a, Point2D{NaN, 0.0})));
    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(q, a, Point2D{10.0, NaN})));
    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(q, a, Point2D{Inf, 0.0})));
    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(q, a, Point2D{ninf, 0.0})));
    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(q, a, Point2D{10.0, Inf})));
    ASSERT_TRUE(std::isnan(Geometry::distance_to_segment(q, a, Point2D{10.0, ninf})));
    return true;
}
```

Phase 4 verification: same cmake/ctest sequence as section 2 Q5, plus:

```text
grep -En 'quiet_NaN' /Users/ibrahim/NSCAD_WIKI/nscad/src/geometry/Geometry.cpp
grep -En 'DistanceToSegment_NonFiniteReturnsNaN' /Users/ibrahim/NSCAD_WIKI/nscad/tests/input_gate/geometry_non_finite.cpp
```

---

## 6. ACT-GEOMETRY-023 - keep unscaled composition; document the envelope

### Q1. Impact map

- Same composition as ACT-GEOMETRY-022: `distance_to_segment` calls `closest_point_on_segment` then `distance`. EV:SOURCE nscad/src/geometry/Geometry.cpp:82-85
- Callers and tests are those in section 5 Q1. EV:SOURCE nscad/include/nscad/geometry.hpp:425
- Copy sweep: unscaled `distance` / `distance_to` / `length` hits from section 2, plus `distance_to_segment` composition. No additional production composition of this pair exists under `nscad/src/geometry/Geometry.cpp` besides `Geometry.cpp:82-85`. EV:SOURCE nscad/src/geometry/Geometry.cpp:82-85

| Hit | Verdict | Evidence |
|---|---|---|
| `nscad/src/geometry/Geometry.cpp:82-85` | included: keep composition; document | EV:SOURCE nscad/src/geometry/Geometry.cpp:82-85 |
| `nscad/src/geometry/Geometry.cpp:58-60` | included with ACT-GEOMETRY-019 | EV:SOURCE nscad/src/geometry/Geometry.cpp:58-60 |
| `nscad/src/geometry/Point.cpp:35-37` | included with ACT-GEOMETRY-019 (comment only) | EV:SOURCE nscad/src/geometry/Point.cpp:35-37 |
| `nscad/src/internal/polygon_boolean_internal.hpp:82` uses `closest_on_segment` then a distance | deferred: future unit `polygon-boolean`; see the Included?=No scope row | EV:SOURCE nscad/src/internal/polygon_boolean_internal.hpp:82 |
| `nscad/src/polygon/Simplify.cpp:31-57` `chord_distance` | deferred: future unit `region-simplify`; inline closest-then-distance composition | EV:SOURCE nscad/src/polygon/Simplify.cpp:31-57 |
| `nscad/src/polygon/OffsetRingsCheck.cpp:60-88` `point_segment_lower` | deferred: future unit `offset-rings`; inline point-to-segment lower bound | EV:SOURCE nscad/src/polygon/OffsetRingsCheck.cpp:60-88 |

### Q2. Breakage and contract risk

Undocumented contract: DOCUMENT. `geometry.hpp:425-427` omits the envelope precondition (verdict.md:190). EV:SOURCE nscad/include/nscad/geometry.hpp:425-427

- Owner decision: keep `distance(pt, closest_point_on_segment(...))` inside the envelope, with the finite gates from 020/022. EV:SOURCE nscad/src/geometry/Geometry.cpp:82-85
- `distance_to_segment((DBL_MAX,0), (0,0), (1,0))` is `inf`. `DBL_MAX` lies outside `[-MAX_COORDINATE, MAX_COORDINATE]`. EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:97 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:97 EV:SOURCE nscad/include/nscad/policy.hpp:17
- `distance_to_segment((DBL_MIN,DBL_MIN), (0,0), (1,0))` is `0`. `DBL_MIN` lies inside `[-MAX_COORDINATE, MAX_COORDINATE]` and far below `GEOMETRIC_EPS`. EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:98 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:98 EV:SOURCE nscad/include/nscad/policy.hpp:17 EV:SOURCE nscad/include/nscad/policy.hpp:26
- Envelope composition matches the oracle distances in section 5 Q2. EV:REFERENCE evidence/gadi_b1_v2_oracle.ref.txt:24 EV:REFERENCE evidence/gadi_b1_v2_oracle.ref.txt:27 EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:74-75 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:74-75
- The owner decision and `LES-INTERNAL-003` require the documented precondition. The comment must not say that underflow happens outside `[-MAX_COORDINATE, MAX_COORDINATE]`. Finite callers stay. EV:SOURCE LES-INTERNAL-003 EV:SOURCE nscad/src/polygon/Polygon.cpp:156

### Q3. Existing tests

- Finite `distance_to_segment` pins stay. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:107 EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:74 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:74
- No inspected test pins `DBL_MAX` `distance_to_segment` as `+Inf`. EV:SOURCE LES-POLICY-011 EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:97 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:97

### Q4. New tests

No new `TEST_CASE`. Envelope composition is already pinned at `geometry_primitives.cpp:107`. A `DBL_MAX` overflow pin would lock a documented residual.

### Q5. Edit specification

The envelope sentences are included in the ACT-GEOMETRY-022 `geometry.hpp` replacement (section 5 Q5 Edit 2).

No additional body change beyond the 022 gate.

Phase 4 verification: same cmake/ctest sequence as section 2 Q5, plus:

```text
grep -En 'Precondition: finite coordinates inside' /Users/ibrahim/NSCAD_WIKI/nscad/include/nscad/geometry.hpp
```

---

## 7. ACT-GEOMETRY-031 - direct tests for closest-point and distance-to-segment non-finite inputs

### Q1. Impact map

- Verdict Item 20 lists five coverage areas. This batch adds area 1: `closest_point_on_segment` and `distance_to_segment` on NaN and `+/-Inf`. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:76-107 EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:14-48
- Areas 2-5 (`intersect_lines` output preservation, `intersect_segments` length-scaled window, `segments_overlap` non-finite `p1..p4`, `segments_overlap` swap) require the batch 2 code of ACT-GEOMETRY-024, 026, 028, and 029. Those tests are added with those items so they can pass after the batch that changes the behavior. EV:SOURCE nscad/src/geometry/Geometry.cpp:87-177
- `query_index.py --tests closest_point_on_segment` on the header: direct test `geometry_primitives.cpp`. `--tests distance_to_segment` on the header: six direct test files, including `geometry_primitives.cpp`. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:104-107
- `geometry_non_finite.cpp` currently gates only intersections and other Geometry APIs, not closest-point or distance-to-segment. EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:14-48

| Hit | Verdict | Evidence |
|---|---|---|
| `nscad/tests/input_gate/geometry_non_finite.cpp` | included: append the two new cases | EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:1-12 |
| `nscad/tests/geometry/geometry_primitives.cpp:76-107` | not the same pattern: finite pins stay; no rewrite | EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:76-107 |
| `nscad/tests/boolean/near_collinear_contract.cpp` | deferred: overlap swap pin belongs with ACT-GEOMETRY-029 APPROVED (batch 2) | EV:SOURCE nscad/src/geometry/Geometry.cpp:146-177 |

### Q2. Breakage and contract risk

- The new tests call the public base API. After 020/022 they must pass. Finite assertions inside the new cases keep the existing interior results. EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:43 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:43 EV:MEASURED evidence/gadi_b1_v2_measure-O0.txt:74 EV:MEASURED evidence/gadi_b1_v2_measure-O2.txt:74 EV:MEASURED evidence/gadi_b1_v2_red.result.txt:9-10
- Adding tests does not change ABI. EV:SOURCE nscad/include/nscad/geometry.hpp:422-427
- Item 20 area 1 is the coverage this batch can close. Areas 2-5 stay with batch 2. EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:14-48

### Q3. Existing tests

- Direct finite tests exist and do not assert Inf rejection on closest-point or distance-to-segment. EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:101-107 EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:14-48
- No rewrite of an existing `TEST_CASE` is required for area 1. EV:SOURCE LES-POLICY-011 EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:188-194

### Q4. New tests

The two new cases are specified in sections 3 Q4 and 5 Q4:

`TEST_CASE(ClosestPoint_NonFiniteReturnsNaN)` EV:MEASURED evidence/gadi_b1_v2_red.result.txt:9

`TEST_CASE(DistanceToSegment_NonFiniteReturnsNaN)` EV:MEASURED evidence/gadi_b1_v2_red.result.txt:10

Item 20 areas 2-5 are not given `TEST_CASE` names in this plan. A test that asserted the post-batch-2 contract would stay RED after batch 1. A test that asserted the current batch 2 defect values would pin wrong behavior (`LES-POLICY-011`). Those tests are added in the batch 2 plan together with ACT-GEOMETRY-024, 026, 028, and 029.

### Q5. Edit specification

The two cases are appended exactly as in section 3 Q5 Edit 4 and section 5 Q5 Edit 3. Overlay file: `plan-ga-distance-intersect-1-history/overlays/geometry_non_finite_v2.cpp`.

Phase 4 verification: same cmake/ctest sequence as section 2 Q5, plus:

```text
grep -En 'ClosestPoint_NonFiniteReturnsNaN|DistanceToSegment_NonFiniteReturnsNaN' /Users/ibrahim/NSCAD_WIKI/nscad/tests/input_gate/geometry_non_finite.cpp
```

---

## Proposed Backlog Additions

| ID | Kind | Target | Summary | Reason |
|---|---|---|---|---|
| `PROPOSED:ACT-GEOMETRY-032` | `DEFECT` | `nscad/src/internal/polygon_boolean_internal.hpp:48-71` | `internal::closest_on_segment` has no finite-point gate and uses unscaled `len_sq`. | Future unit `polygon-boolean`; Tree-3.2 defers because the copy is not fixed through `Geometry.cpp` `finite_pt` without changing that unit's helper. |
| `PROPOSED:ACT-GEOMETRY-033` | `DEFECT` | `nscad/src/snap/SnapEngine.cpp:89-119` | File-local `project_on_segment` (`:89-98`), `closest_on_segment` (`:100-105`), and `point_on_segment` (`:108-119`) have no finite-point gate. Callers at `:264` and `:301`. | Future unit `snap-engine`; needs that unit's design. |
| `PROPOSED:ACT-GEOMETRY-035` | `DESIGN_DECISION` | `nscad/src/dimension/Dimension.cpp:130` | Unscaled `std::sqrt(dx*dx+dy*dy)` at `Dimension.cpp:130`, `:197`, `:555`, `:722`. | Future unit `dimension`; Tree-3.2 defers because the copy is not rewritten through `Point2D::length` without that unit's design. |
| `PROPOSED:ACT-GEOMETRY-036` | `DESIGN_DECISION` | `nscad/src/polygon/Simplify.cpp:31-57` | `chord_distance` uses unscaled `len_sq <= 0.0` at `:35`, unscaled projection at `:41`, and unscaled `std::sqrt` at `:38`, `:46`, `:52`, `:56`. | Future unit `region-simplify`; needs that unit's design. |
| `PROPOSED:ACT-GEOMETRY-037` | `DESIGN_DECISION` | `nscad/src/polygon/OffsetRingsCheck.cpp:53` | Unscaled `std::sqrt(x*x+y*y)` at `:53` and `point_segment_lower` at `:60-88` with unscaled `std::sqrt(ux*ux+uy*uy)` at `:67` and no internal finiteness check. | Future unit `offset-rings`; needs that unit's design. |
| `PROPOSED:ACT-GEOMETRY-038` | `DESIGN_DECISION` | `nscad/src/block/BlockMath.cpp:58` | Unscaled `std::sqrt(ax*ax+ay*ay)`. | Future unit `block-resolve-math`; needs that unit's design. |
| `PROPOSED:ACT-GEOMETRY-039` | `DESIGN_DECISION` | `nscad/src/geometry/Entity.cpp:192-193` | Unscaled `std::sqrt` of rotated ellipse half-extents at `Entity.cpp:192-193`. | Future unit `entity-bounds`; Tree-3.2 defers because the copy is not rewritten through `Point2D::length` without that unit's design. |

## Residue grep

Changed or removed from `plan-v1.md`, and every form named by `plan-review-v1.md`: the four first-round evidence stems; the first-round overlay path; the snap helper line range that started at 90; the snap `MIN_LEN_SQ` row that was marked not the same pattern; the doc-comment sentence that placed underflow outside the envelope; the scale-end classification of `DBL_MIN`; the same-sign Inf distance claim; the unqualified NaN closest-point claim; the over-broad `<= eps` caller claim; the distance-to-segment guard-isolation claim; the deferred edit-trim pick handling; the region-simplify proposed target that named only the first `sqrt` line; the first-round envelope-case count; the degenerate closest-point pin wording; and the `.x`-only non-finite test coverage. The removed proposed deferral for the finite-gated `EditTrim` caller is searched by number with a character class and is not spelled as a proposed id.

```text
grep -En 'gadi_b1_[b]as[e]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En 'gadi_b1_[e]xac[t]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En 'gadi_b1_[o]racl[e]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En 'gadi_b1_[r]e[d]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En 'overlays/geometry_non_finite[.]cp[p]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En 'SnapEngine[.]cpp:90-10[5]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En 'SnapEngine[.]cpp:91-9[3]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En 'Outside that [e]nvelop[e]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En '[o]verflow to \+Inf or underflo[w]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En 'out of the [d]ocumented contrac[t]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En 'outside the [C]AD envelop[e]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En '\+Inf and -Inf distance[s]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En 'already return \{Na[N]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En 'fail [c]lose[d]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En 'boolean [c]aller[s]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En 'Deleting the new [g]at[e]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En 'even if a future [c]losest-poin[t]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En 'six [e]nvelope case[s]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En 'out-of-[c]ontrac[t]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En 'Non-finite pick handling is [d]eferre[d]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En 'EditTrim[.]cpp:548. \| deferre[d]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En 'future unit .edit-[t]ri[m]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En 'Those inputs are [o]u[t]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En 'Those lengths are [o]utsid[e]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En 'NaN inputs alread[y]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En 'zrev-[v][1]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En 'Simplify[.]cpp:38` \| N[o]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En 'OffsetRingsCheck[.]cpp:53` \| N[o]' plan-ga-distance-intersect-1.md
line 65 hit, new role: offset-rings proposed row names the unscaled sqrt site and the expanded point_segment_lower range
0 stale hits

grep -En 'ACT-GEOMETRY-03[4]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En 'documented out-o[f]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En 'gadi_b1_[o]racle[.]ref[.]txt:9-1[8]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En 'asserts the stored [e]ndpoin[t]' plan-ga-distance-intersect-1.md
0 stale hits

grep -En 'each of [.]pt., [.]seg_a., and [.]seg_[b]' plan-ga-distance-intersect-1.md
0 stale hits
```

## Plan History

`actions/plan-ga-distance-intersect-1-history/` is an unchanged copy of the Phase 3 plan folder (plan versions, reviews, evidence); each review binds its plan by PLAN-SHA256.

- [plan-v1.md](plan-ga-distance-intersect-1-history/plan-v1.md) sha256 `e27d43f920f3ef6dd823c22db3307be7e5fadb1f49184b154eb8c4486c86ed86`, review [plan-review-v1.md](plan-ga-distance-intersect-1-history/plan-review-v1.md) (`REVISE`)
- [plan-v2.md](plan-ga-distance-intersect-1-history/plan-v2.md) sha256 `aea0f64a69a4bbe3176a4ec90338e5af572f94bce2d8818262c25af3ddaacb06`, review [plan-review-v2.md](plan-ga-distance-intersect-1-history/plan-review-v2.md) (`PASS`)
- evidence: `plan-ga-distance-intersect-1-history/evidence/` (68 file(s))
