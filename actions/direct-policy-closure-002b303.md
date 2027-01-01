# Direct Policy Closure Record (`002b303`)

Parent: [Action Backlog](backlog.md) | Module: [mod-policy](../wiki/sources/mod-policy.md) | Override Map: `actions/live-refs-override-6f68c58-002b303.json`

- **Target Commit:** `002b303` (12-stage Policy work `70d9c77` .. `002b303`)
- **Verification:** `-O0 -DNDEBUG -Werror` and `-O2 -DNDEBUG -Werror`, 0 warnings, `kernel_header_checks` 31/31, `ctest` 10/10, `kernel_tests` 1825/1825, final inventory 53 symbols / 0 unit-boundary mismatches.
- **Scope:** Owner-approved direct closure of 10 backlog items resolved on `nscad/` by `70d9c77` .. `002b303` (plus `1627967`), and relocation of dead `policy.hpp` (>18 lines) targets on 6 already-`FIXED` rows to live `002b303` targets (preserving their historical `FIXED (<sha>)` statuses).

## 1. Closed `OPEN` Rows (`10` Items)

| ID | Kind | Resolution | Live `002b303` Target | Basis |
|---|---|---|---|---|
| `ACT-POLICY-003` | `DESIGN_DECISION` | `FIXED (7b30d4f)` | `nscad/include/nscad/precision.hpp:111-114` | Owner approved keeping fast absolute rounded `nearly_equal`, documented contract (`70d9c77`), rejected `+/-Inf` `eps` (`7b30d4f`), pinned by `Policy_NearlyEqual_ContractAndBoundaries` and `Policy_ScalarPredicates_RejectNonFiniteEps`. |
| `ACT-POLICY-004` | `DESIGN_DECISION` | `FIXED (70d9c77)` | `nscad/include/nscad/checked_cast.hpp:83-88` | Owner approved keeping non-negative count-input contract on `checked_ceil_to_size`, documented contract (`70d9c77`), locked by `geometry_primitives.cpp:614-618`. |
| `ACT-POLICY-006` | `DESIGN_DECISION` | `FIXED (c7888c7)` | `nscad/include/nscad/precision.hpp:123-126` | Owner approved keeping single scalar `is_zero` with caller-side unit/`isfinite` contract (`70d9c77`), `+/-Inf` `eps` reject (`7b30d4f`), and explicit `SCALE_EPS` / `MIN_LEN_SQ` separation (`c7888c7`). |
| `ACT-POLICY-012` | `DESIGN_DECISION` | `FIXED (70d9c77)` | `nscad/include/nscad/precision.hpp:66`, `nscad/src/polygon/PolygonSlice.cpp:80`, `:86` | Owner approved keeping `DENOM_EPS` as a pure divide-by-zero floor and clamping `t` to `[0, 1]` in `PolygonSlice` (`70d9c77`). |
| `ACT-POLICY-013` | `DESIGN_DECISION` | `FIXED (0b77ecf)` | `nscad/src/text/MText.cpp:78-115`, `:108-110` | Owner approved fail-closed `MText::wrap` (`70d9c77`) with per-paragraph fit check, lazy `checked_floor_to_size`, `max_bytes >= 1` clamp, and full-vector clear on conversion failure (`0b77ecf`). |
| `ACT-POLICY-016` | `TEST_GAP` | `FIXED (70d9c77)` | `nscad/src/polygon/PolygonSlice.cpp:80`, `:86` | Large-coordinate (`~MAX_COORDINATE`) `PolygonSlice` band-straddle and denominator clamp test `PolygonSlice_LargeCoordinateEnvelope1e8` added (`70d9c77`). |
| `ACT-GEOMETRY-038` | `DESIGN_DECISION` | `FIXED (c7888c7)` | `nscad/src/block/BlockMath.cpp:57-58` | Unscaled `std::sqrt(ax*ax+ay*ay)` replaced by `math::hypot(ax, ay)` and `math::hypot(bx, by)` in Stage 4 (`c7888c7`). |
| `ACT-GEOMETRY-040` | `DEFECT` | `FIXED (efe650d)` | `nscad/src/edit/EditTrim.cpp:115-116` | `add_line_hit` upgraded to `!std::isfinite(det/len1/len2)` and `!(std::abs(det) > detail::segment_parallel_tol(len1, len2) * len1 * len2)` in Stage 7 (`efe650d`). |
| `ACT-GEOMETRY-087` | `DEFECT` | `FIXED (1627967)` | `nscad/src/hatch/HatchLoops.cpp:80-83` | `Geometry::tessellate_polyline` (`Geometry.cpp:670-674`, `geometry.hpp:614-615`) scans the full `bulges` span and returns empty on any first or excess `NaN`/`+/-Inf` bulge; `HatchLoops.cpp:82-83` validates the empty ring and returns `DegeneratePolygon`. |
| `ACT-GEOMETRY-090` | `DEFECT` | `FIXED (678d2e6)` | `nscad/src/snap/SnapEngine.cpp:698` | `snap_tangent` inline reach replaced by `detail::length_reaches(entity.radius(), d)` (`nscad/src/internal/tolerance.hpp:66-68`) in Stage 6 (`678d2e6`). |

## 2. Live Target Relocations on Historical `FIXED` Rows (`6` Items)

These rows keep their original `FIXED (<sha>)` resolution commits; only dead `policy.hpp` (>18 lines) and drifted symbol targets are updated to their live `002b303` locations:

- `ACT-POLICY-001` (`FIXED (5de45e3)`): `nscad/include/nscad/precision.hpp:33` (`ANGLE_EPS`)
- `ACT-POLICY-005` (`FIXED (9106f00)`): `nscad/src/geometry/Geometry.cpp:762-774`, `nscad/include/nscad/precision.hpp:76`, `nscad/include/nscad/geometry.hpp:641-645` (`MIN_ARC_STEP_RAD` removed in `9106f00`; live `dtheta` block, `TESSELLATION_CHORD_ERROR`, and `[2, 256]` cap + `tessellate_bulge` declaration)
- `ACT-POLICY-007` (`FIXED (5de45e3)`): `nscad/include/nscad/precision.hpp:123-126` (`is_zero`)
- `ACT-POLICY-008` (`FIXED (c1d496b)`): `nscad/include/nscad/checked_cast.hpp:93-100` (summary `checked_cast.hpp:57-59`, `:97`)
- `ACT-GEOMETRY-002` (`FIXED (3a57002)`): `nscad/include/nscad/precision.hpp:63` and `nscad/include/nscad/transform2d.hpp:115-137`
- `ACT-GEOMETRY-006` (`FIXED (3a57002)`): `nscad/include/nscad/precision.hpp:63` vs `nscad/src/selection/Selection.cpp:622`

## 3. Live Reference Override Map (`6f68c58` -> `002b303`)

The 97 fail-closed hunk/path conflicts (77 unique citations: 31 `policy.hpp` moves + 46 same-file/other-header overlaps) were applied deterministically via `scripts/refresh_live_refs.py --from-sha 6f68c58 --to-sha 002b303 --override-map actions/live-refs-override-6f68c58-002b303.json`.
