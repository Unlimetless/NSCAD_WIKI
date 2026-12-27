# Plan Prep: ga-tessellate-curves batch 1

- **Schema:** `plan-prep-v1`
- **Unit:** `ga-tessellate-curves` (`wiki/sources/mod-geometry.md`)
- **Batch:** `1`
- **Base commit:** `6cc6630`
- **Batch ACT IDs:** `ACT-GEOMETRY-076`, `ACT-GEOMETRY-077`, `ACT-GEOMETRY-078`, `ACT-GEOMETRY-079`, `ACT-GEOMETRY-083`
- **Remaining APPROVED:** 11
- **Next proposed ACT ID:** `PROPOSED:ACT-GEOMETRY-090`

## Batch ACT Rows and Verdict Item Mapping

| ACT ID | Kind | Target | Verdict Items | Decision |
|---|---|---|---|---|
| `ACT-GEOMETRY-076` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:662-690` | Item 1 | tessellate_polyline scans all vertices for finite_pt, the full bulges span (including excess entries past pts.size()) for std::isfinite, and max_chord_error > 0 and finite before early returns; invalid input, overflowing chord, or Arc overflow returns empty {}; finite Straight and finite short-chord Degenerate keep their finite chord/vertices (never equate all Degenerate with empty); document on geometry.hpp:597-603. |
| `ACT-GEOMETRY-077` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:726-782` | Item 2 | tessellate_bulge rejects any non-finite endpoint p1 or p2 with empty {}; finite Straight and finite short-chord Degenerate with valid finite max_chord_error > 0 keep chord {p1, p2}; document on geometry.hpp:611-618. |
| `ACT-GEOMETRY-078` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:726-782` | Item 3 | Align tessellate_bulge and tessellate_polyline with ga-bulge-arc (Tree-2.2, Tree-4.1.4): valid Arc tessellates; finite Straight and finite short-chord Degenerate with finite max_chord_error > 0 keep chord {p1, p2} (never equate all Degenerate with empty); invalid input (non-finite p1/p2, non-finite bulge including excess span, non-finite or <= 0 max_chord_error, overflowing chord, or Arc overflow such as 1e300/DBL_MAX) returns empty {}; update geometry.hpp:597-618 and rewrite Bulge_TessellateBulgeDegenerateInputReturnsTwoPoints in bulge_polyline_shapes.cpp:209-250 in the same step (Tree-3.2). |
| `ACT-GEOMETRY-079` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:662-690` | Item 4 | tessellate_polyline scans the full bulges span (including entries past pts.size()) and returns empty {} on any non-finite bulge, matching bulge_ring_signed_area; include carry-over OPEN row ACT-GEOMETRY-072 as Included? = Yes in the same Phase 3 batch Scope table so both close FIXED together. |
| `ACT-GEOMETRY-083` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:838-887` | Item 8 | intersect_circle_circle computes hits into local temporaries, validates finite_pt, and writes out_i1/out_i2 only on success (leaving out_i1/out_i2 untouched and out_count = 0 on failure); document out-parameter preservation on geometry.hpp:544-548; include carry-over OPEN row ACT-GEOMETRY-043 as Included? = Yes in the same Phase 3 batch Scope table so both close FIXED together. |

## Batch Verdict Item Texts

### Item 1 - tessellate_polyline publishes a non-finite vertex instead of rejecting the input (DEFECT; ACT-GEOMETRY-076)

**Verdict:** DEFECT

**Difference:** clear_defect; undocumented contract. No surveyed system documents a polyline tessellation entry point that publishes a NaN or Inf vertex: the only documented non-finite policies in research.md are ezdxf rejecting a non-finite circle radius at construction (research.md:1183-1192, https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/circle.py) and lyon asserting on NaN endpoints and radii in the SVG arc conversion (research.md:1194-1205, https://docs.rs/lyon_geom/latest/src/lyon_geom/arc.rs.html); research.md:1447-1451 records that no other surveyed system documents a NaN or Inf policy. NSCAD returns a 2-point result that carries the poisoned coordinate, while its own siblings on the same input fail closed: arc_segment_bounds returns an empty box and bulge_midpoint returns NaN. The header at nscad/include/nscad/geometry.hpp:597-603 states neither a non-finite vertex rule nor a failure signal, so the behaviour is an undocumented contract.

**Criteria:**

- Mathematical correctness: on the open span (nan,0)-(2,0) with bulge 1 the result has 2 points with p0x=nan; with (+inf,0) p0x=+inf; with (-inf,0) p0x=-inf; with the second vertex poisoned the last point carries nan. The mechanism is the no-arc copy at nscad/src/geometry/Geometry.cpp:675-677: bulge_kind classifies the poisoned segment as Degenerate, is_arc_bulge is false for every segment, and the input vertices are copied verbatim.
- Numerical stability and determinism: every cited probe printed identical bodies at -O0 and -O2 (verify.md:30-31).
- 2D CAD scale: the defect is input validation and does not depend on scale; the finite envelope behaviour is in Item 11.
- Kernel simplicity: the same-file siblings bulge_ring_signed_area and arc_segment_bounds scan their inputs with finite_pt before any length test; tessellate_polyline has no gate at all.
- Kernel Design Tree consistency: Tree-2.1 (reject NaN and Inf before any numeric comparison) and Tree-3.1 (siblings agree on non-finite input) are contradicted.

**Tree:** EV:SOURCE Tree-2.1 (non-pending, contradicted). EV:SOURCE Tree-3.1 (non-pending, contradicted).

**Evidence:** EV:MEASURED evidence/vf_gtc_core-O0.txt:28-31 EV:MEASURED evidence/vf_gtc_core-O2.txt:28-31 EV:MEASURED evidence/vf_gtc_cells-O0.txt:19-22 EV:MEASURED evidence/vf_gtc_cells-O2.txt:19-22 EV:MEASURED evidence/vf_gtc_core-O0.txt:15-19 EV:SOURCE nscad/src/geometry/Geometry.cpp:671-678 EV:SOURCE nscad/include/nscad/geometry.hpp:597-603 EV:SOURCE Tree-2.1 EV:SOURCE Tree-3.1

**Sources:** internal.md:34-35, internal.md:55, internal.md:68, internal.md:70; passes/probe-matrix/b2/cells.md:7-8; passes/siblings/report.md:18, passes/siblings/report.md:44; passes/copy-sweep/report.md:34, passes/copy-sweep/report.md:38; verify.md:37, verify.md:47, verify.md:53; research.md:1183-1205, research.md:1447-1451.

### Item 2 - tessellate_bulge returns the chord with a non-finite endpoint inside it (DEFECT; ACT-GEOMETRY-077)

**Verdict:** DEFECT

**Difference:** clear_defect; undocumented contract. The header at nscad/include/nscad/geometry.hpp:611-615 names a non-finite bulge, a non-finite tolerance, a non-positive tolerance and a segment that is not an arc as the degenerate inputs that return the chord, and it does not name a non-finite endpoint. ezdxf refuses identical or invalid construction points with ValueError instead of returning geometry built from them (research.md:1223-1232, https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/arc.py) and lyon asserts on NaN endpoints (research.md:1194-1205). NSCAD returns the 2-point chord with the poisoned coordinate inside it, so a caller receives a polyline that contains a NaN or Inf vertex with no failure signal.

**Criteria:**

- Mathematical correctness: on (nan,0)-(2,0) with bulge 1 tessellate_bulge returns 2 points with the first x nan; on (0,0)-(nan,0) the last x is nan; the y coordinate variants carry nan, +inf and -inf the same way. bulge_kind is Degenerate and bulge_arc fails on the same input, so the chord is the fallback of nscad/src/geometry/Geometry.cpp:734-743.
- Numerical stability and determinism: identical bodies at -O0 and -O2 (verify.md:30-31).
- 2D CAD scale: independent of scale; the in-envelope behaviour is in Item 11.
- Kernel simplicity: the fallback is one branch, but it is reached through bulge_arc failing on an invalid endpoint rather than through an explicit finiteness gate.
- Kernel Design Tree consistency: Tree-2.1 is contradicted; Tree-3.1 is contradicted because arc_segment_bounds returns an empty box on the same input.

**Tree:** EV:SOURCE Tree-2.1 (non-pending, contradicted). EV:SOURCE Tree-3.1 (non-pending, contradicted).

**Evidence:** EV:MEASURED evidence/vf_gtc_core-O0.txt:15-19 EV:MEASURED evidence/vf_gtc_core-O2.txt:15-19 EV:MEASURED evidence/vf_gtc_cells-O0.txt:23-26 EV:MEASURED evidence/vf_gtc_cells-O2.txt:23-26 EV:SOURCE nscad/src/geometry/Geometry.cpp:726-743 EV:SOURCE nscad/include/nscad/geometry.hpp:611-615 EV:SOURCE Tree-2.1 EV:SOURCE Tree-3.1

**Sources:** internal.md:42-45, internal.md:67, internal.md:75; passes/probe-matrix/b3/cells.md:7-8, passes/probe-matrix/b3/cells.md:14-15; passes/copy-sweep/report.md:33, passes/copy-sweep/report.md:43; verify.md:38, verify.md:58; research.md:1194-1205, research.md:1223-1232.

### Item 3 - a NaN or Inf bulge tessellates to the finite two-point chord (DEFECT; ACT-GEOMETRY-078)

**Verdict:** DEFECT

**Difference:** clear_defect. The header at nscad/include/nscad/geometry.hpp:611-615 documents the chord fallback for a non-finite bulge, and nscad/tests/geometry/bulge_polyline_shapes.cpp:209-250 pins it, so the behaviour is written down; it is still reported as a defect because it contradicts a non-pending Tree branch and disagrees with the same-file siblings that were fixed for exactly this input. bulge_midpoint, bulge_segment_length and bulge_segment_area return quiet NaN for a NaN or Inf bulge (LES-GEOMETRY-019, LES-GEOMETRY-020) and bulge_ring_signed_area returns NaN, while tessellate_bulge and tessellate_polyline publish the finite chord (0,0)-(2,0). Tree-2.2 names a finite chord midpoint or length from a poisoned bulge as a silent fallback that a misuse or degenerate-input path must not publish. The external systems do not decide the case: ezdxf treats a bulge below the required accuracy as a straight segment and refuses a zero bulge with ValueError (research.md:103-107, https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/bulge.py), and no surveyed system documents a NaN or Inf bulge policy (research.md:1447-1451). The owner decision is between rewriting the header and the pinning test, and keeping the fallback with an explicit Tree amendment.

**Criteria:**

- Mathematical correctness: on the open unit span (0,0)-(2,0) a NaN, +Inf or -Inf bulge returns n=2 with the endpoints (0,0) and (2,0); bulge_kind is Degenerate, bulge_arc fails, bulge_midpoint and bulge_segment_length are NaN on the same line.
- Numerical stability and determinism: identical bodies at -O0 and -O2 (verify.md:30-31).
- 2D CAD scale: a finite chord is a valid result only when the segment is finite; the fallback does not distinguish a poisoned bulge from a finite Straight segment at any scale.
- Kernel simplicity: one fallback branch serves both the finite degenerate case and the poisoned case, which is why the two cannot be told apart by the caller.
- Kernel Design Tree consistency: Tree-2.2 is contradicted; Tree-4.1.4 (bulge metrics return quiet NaN on invalid input instead of finite chord sentinels) is not contradicted for the metrics themselves, but the tessellation now disagrees with them.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, contradicted). EV:SOURCE Tree-4.1.4 (non-pending, followed by the metric siblings, disagreed with by the tessellation).

**Evidence:** EV:MEASURED evidence/vf_gtc_core-O0.txt:20-22 EV:MEASURED evidence/vf_gtc_core-O2.txt:20-22 EV:MEASURED evidence/vf_gtc_core-O0.txt:32-34 EV:MEASURED evidence/vf_gtc_core-O2.txt:32-34 EV:SOURCE nscad/src/geometry/Geometry.cpp:730-743 EV:SOURCE nscad/include/nscad/geometry.hpp:611-615 EV:SOURCE nscad/tests/geometry/bulge_polyline_shapes.cpp:209-250 EV:SOURCE LES-GEOMETRY-019 EV:SOURCE LES-GEOMETRY-020 EV:SOURCE Tree-2.2 EV:SOURCE Tree-4.1.4

**Sources:** internal.md:36-37, internal.md:50-51; passes/probe-matrix/b2/cells.md:14-15; passes/siblings/report.md:18, passes/siblings/report.md:45; passes/existing-tests/report.md:18; verify.md:39, verify.md:48; research.md:103-107, research.md:1447-1451.

### Item 4 - tessellate_polyline ignores an excess NaN or Inf bulge past the vertex count (DEFECT; ACT-GEOMETRY-079)

**Verdict:** DEFECT

**Difference:** clear_defect; undocumented contract. The header at nscad/include/nscad/geometry.hpp:597-603 states that a missing bulge value reads as 0 and says nothing about an excess bulge, while the sibling bulge_ring_signed_area scans every bulge in the full span and returns quiet NaN for an entry past the vertex count (nscad/include/nscad/geometry.hpp:587-596, LES-GEOMETRY-017, LES-GEOMETRY-021). NSCAD keeps the unchanged 15-point semicircle tessellation of the closed square and the unchanged 13-point tessellation of the open two-point span when an excess NaN, +Inf or -Inf bulge is present. No surveyed system documents an excess-span rule for a polyline flattening entry point (research.md:1422-1456).

**Criteria:**

- Mathematical correctness: the closed square with bulges (1,0,0,0) and one excess NaN, +Inf or -Inf bulge returns tp_n=15 while bulge_ring_signed_area on the same span returns nan; the open two-point span with bulges (1,0,nan) returns n=13.
- Numerical stability and determinism: identical bodies at -O0 and -O2 (verify.md:30-31).
- 2D CAD scale: independent of scale.
- Kernel simplicity: the loop bound at nscad/src/geometry/Geometry.cpp:671-674 and the read at nscad/src/geometry/Geometry.cpp:681-684 never look past the segment count, so the excess element is invisible.
- Kernel Design Tree consistency: Tree-3.1 (sibling agreement) is contradicted; Tree-2.1 is not applicable because no numeric comparison is made on the excess element.

**Tree:** EV:SOURCE Tree-3.1 (non-pending, contradicted).

**Evidence:** EV:MEASURED evidence/vf_gtc_cells-O0.txt:14-17 EV:MEASURED evidence/vf_gtc_cells-O2.txt:14-17 EV:MEASURED evidence/vf_gtc_core-O0.txt:39-41 EV:MEASURED evidence/vf_gtc_core-O2.txt:39-41 EV:SOURCE nscad/src/geometry/Geometry.cpp:671-684 EV:SOURCE nscad/include/nscad/geometry.hpp:587-603 EV:SOURCE LES-GEOMETRY-017 EV:SOURCE LES-GEOMETRY-021 EV:SOURCE Tree-3.1

**Sources:** internal.md:38, internal.md:51, internal.md:56, internal.md:64, internal.md:69, internal.md:71; passes/probe-matrix/b2/cells.md:38; passes/siblings/report.md:45; passes/copy-sweep/report.md:26, passes/copy-sweep/report.md:39; verify.md:40, verify.md:48, verify.md:54; research.md:1422-1456.

### Item 8 - intersect_circle_circle writes out_i1 on the overflow failure path (DEFECT; ACT-GEOMETRY-083)

**Verdict:** DEFECT

**Difference:** clear_defect; undocumented contract. The header at nscad/include/nscad/geometry.hpp:544-548 states only the false return; it does not state that the out-parameters are preserved. ezdxf returns a tuple of 0, 1 or 2 points and documents no out-parameter behaviour (research.md:947-1000, https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/circle.py). NSCAD returns false with out_count 0 and out_i1 overwritten with (nan,nan) while out_i2 keeps its seed, while a NaN center keeps both seeds and the sibling intersect_line_arc keeps both seeds on the same overflow.

**Criteria:**

- Mathematical correctness: with radii DBL_MAX at (0,0) and (1,0) the call returns ok=0, count=0, i1=(nan,nan) and i2=(8,8); a NaN c1 keeps (7,7) and (8,8). The mechanism is that nscad/src/geometry/Geometry.cpp:878-879 writes both hits before the finiteness check at nscad/src/geometry/Geometry.cpp:881-884.
- Numerical stability and determinism: identical bodies at -O0 and -O2 (verify.md:30-31).
- 2D CAD scale: the finite envelope case is correct (Item 16).
- Kernel simplicity: the same missing local-temp pattern as Item 7.
- Kernel Design Tree consistency: Tree-2.2 and Tree-3.1 are contradicted.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, contradicted). EV:SOURCE Tree-3.1 (non-pending, contradicted).

**Evidence:** EV:MEASURED evidence/vf_gtc_core-O0.txt:73 EV:MEASURED evidence/vf_gtc_core-O2.txt:73 EV:MEASURED evidence/vf_gtc_core-O0.txt:72 EV:MEASURED evidence/vf_gtc_core-O0.txt:78 EV:SOURCE nscad/src/geometry/Geometry.cpp:866-886 EV:SOURCE nscad/include/nscad/geometry.hpp:544-548 EV:SOURCE LES-GEOMETRY-009 EV:SOURCE Tree-2.2 EV:SOURCE Tree-3.1

**Sources:** internal.md:48, internal.md:54, internal.md:59, internal.md:65, internal.md:74; passes/probe-matrix/b5/cells.md:60; passes/siblings/report.md:23, passes/siblings/report.md:48; passes/copy-sweep/report.md:29, passes/copy-sweep/report.md:42; verify.md:45, verify.md:51, verify.md:57; research.md:947-1000.


## Later Batches (APPROVED, not deferred)

- Batch 2: `ACT-GEOMETRY-080`, `ACT-GEOMETRY-081`, `ACT-GEOMETRY-082`, `ACT-GEOMETRY-084`, `ACT-GEOMETRY-085`
- Batch 3: `ACT-GEOMETRY-089`

## Existing OPEN Rows in This Unit

- `ACT-GEOMETRY-042` (`DEFECT`) `nscad/src/geometry/Geometry.cpp:820`, `nscad/src/geometry/Geometry.cpp:828-829`
- `ACT-GEOMETRY-043` (`DEFECT`) `nscad/src/geometry/Geometry.cpp:867`, `nscad/src/geometry/Geometry.cpp:878-879`
- `ACT-GEOMETRY-070` (`DEFECT`) `nscad/src/geometry/Geometry.cpp:692-704`
- `ACT-GEOMETRY-072` (`DEFECT`) `nscad/src/geometry/Geometry.cpp:672-683`
- `ACT-GEOMETRY-087` (`DEFECT`) `nscad/src/hatch/HatchLoops.cpp:80-83`
- `ACT-GEOMETRY-088` (`DEFECT`) `nscad/src/geometry/Entity.cpp:31-43`

## Changed Functions (this batch only)

- `nscad::kernel::tessellate_polyline` @ `nscad/src/geometry/Geometry.cpp:662-690` `std::vector<Point2D> (std::span<const Point2D>, std::span<const double>, bool, double)`
- `nscad::kernel::tessellate_bulge` @ `nscad/src/geometry/Geometry.cpp:726-782` `std::vector<Point2D> (const Point2D &, const Point2D &, double, double) noexcept`
- `nscad::kernel::intersect_circle_circle` @ `nscad/src/geometry/Geometry.cpp:838-887` `bool (const Point2D &, double, const Point2D &, double, Point2D &, Point2D &, int &) noexcept`

## Undocumented Contracts

### Required (batch items - Q2 must carry DOCUMENT or CHANGE)

- `ACT-GEOMETRY-076` -> Item 1 (DEFECT): tessellate_polyline publishes a non-finite vertex instead of rejecting the input
- `ACT-GEOMETRY-077` -> Item 2 (DEFECT): tessellate_bulge returns the chord with a non-finite endpoint inside it
- `ACT-GEOMETRY-079` -> Item 4 (DEFECT): tessellate_polyline ignores an excess NaN or Inf bulge past the vertex count
- `ACT-GEOMETRY-083` -> Item 8 (DEFECT): intersect_circle_circle writes out_i1 on the overflow failure path

### Related CORRECT items (informational)

- (none)

## Coverage List 1: Callers (Q1 required)

- `nscad::kernel::tessellate_polyline`: direct_callers=1, affected_modules=3, transitive_blast_radius=6, callees=2
  - direct caller: `nscad::kernel::detail::hatch_loops` (short: `hatch_loops`) @ `nscad/src/hatch/HatchLoops.cpp:75` (call sites: `nscad/src/hatch/HatchLoops.cpp:82`)
- `nscad::kernel::tessellate_bulge`: direct_callers=1, affected_modules=4, transitive_blast_radius=7, callees=5
  - direct caller: `nscad::kernel::tessellate_polyline` (short: `tessellate_polyline`) @ `nscad/src/geometry/Geometry.cpp:662` (call sites: `nscad/src/geometry/Geometry.cpp:684`)
- `nscad::kernel::intersect_circle_circle`: direct_callers=2, affected_modules=2, transitive_blast_radius=9, callees=5
  - direct caller: `nscad::kernel::(anon)::cut_by_round` (short: `cut_by_round`) @ `nscad/src/edit/EditTrim.cpp:229` (call sites: `nscad/src/edit/EditTrim.cpp:246`)
  - direct caller: `nscad::kernel::snap` (short: `snap`) @ `nscad/src/snap/SnapEngine.cpp:225` (call sites: `nscad/src/snap/SnapEngine.cpp:497`, `nscad/src/snap/SnapEngine.cpp:506`, `nscad/src/snap/SnapEngine.cpp:514`, `nscad/src/snap/SnapEngine.cpp:523`)

Source/include caller files (direct + call sites): 5 files, 10 call sites (full list in `plan-prep.json`)
- `nscad/include/nscad/geometry.hpp`
- `nscad/src/edit/EditTrim.cpp`
- `nscad/src/geometry/Geometry.cpp`
- `nscad/src/hatch/HatchLoops.cpp`
- `nscad/src/snap/SnapEngine.cpp`

## Coverage List 2: Existing Tests (Q3 required, always on)

Test files: 10
- `nscad/tests/geometry/bulge.cpp` (direct AST test)
- `nscad/tests/geometry/bulge_arc_math.cpp` (direct AST test)
- `nscad/tests/geometry/bulge_polyline_shapes.cpp` (direct AST test)
- `nscad/tests/geometry/bulge_tessellation_endpoints.cpp` (direct AST test)
- `nscad/tests/geometry/intersect_circle_circle.cpp` (direct AST test)
- `nscad/tests/input_gate/associative_hatch_loop_cap.cpp` (direct AST test)
- `nscad/tests/input_gate/geometry_non_finite.cpp` (direct AST test)
- `nscad/tests/refint/hatch.cpp` (text ref in nscad/tests)
- `nscad/tests/test_r420_size_conversion.cpp` (direct AST test)
- `nscad/tests/test_math_migration_edit.cpp` (transitive FrozenBits pin)

Test call sites: 39 (full list in `plan-prep.json`)

## Coverage List 3: Policy Constants (count summary ONLY)

- (none)

## Selected Lessons (5 + 5 partition)

### Sweep Lessons
- `LES-GEOMETRY-009` (`API_CONTRACT`): Intersection out-parameters unchanged on every failure path
  - **Anti-Pattern:** `Geometry::intersect_lines` and `Geometry::intersect_segments` wrote `out_intersection` before finiteness checks or after an overflow path, so a failure could leave a stale seed, a non-finite pair, or a hit from a parallel miss (`ov_preserved=0` on overflow in probe-matrix class 12).
  - **Verified Rule:** Compute the candidate hit in a local `Point2D`; reject non-finite `det`, lengths, cross products, parameters, and the hit with `std::isfinite` and `finite_pt`; assign `out_intersection` only on success. The header documents that failures leave the out-parameter unchanged (`nscad/include/nscad/geometry.hpp:462-464`, `nscad/include/nscad/geometry.hpp:472-474`).
  - **Principle:** A boolean geometry routine must not mutate out-parameters unless every success check has passed.
  - **Sweep:** Search: `grep -rnE 'intersect_(lines|segments)|out_intersection' nscad/src nscad/include`. Each routine that fills an out `Point2D` on a false return needs a local-temp pattern.
  - **Command:** `grep -En 'intersect_(lines|segments)|out_intersection' nscad/src nscad/include nscad/tests`
  - **Applies To:** a function that returns `bool` and writes an intersection or hit into an out `Point2D` reference
- `LES-GEOMETRY-017` (`API_CONTRACT`): Variable polygon offset scans every inset in the span
  - **Anti-Pattern:** `offset_polygon_variable` validated only the first `n` inset distances, so an excess NaN past the vertex count still returned a four-vertex offset (`ov_nan_n=4` with a fifth NaN inset in the probe matrix).
  - **Verified Rule:** Reject with an empty result when any entry in `edge_insets` is non-finite, including entries past the vertex count, before calling `offset_edges`. Document the full-span rule on `geometry.hpp`.
  - **Principle:** A span-validated API must scan the entire span for non-finite scalars, not only the prefix used by the core algorithm.
  - **Sweep:** Search: `grep -rn 'offset_polygon_variable\|offset_edges\|edge_insets' nscad/src nscad/include`. Each variable-offset entry point must loop all span elements for finiteness.
  - **Command:** `grep -En 'offset_polygon_variable|offset_edges|edge_insets' nscad/src nscad/include nscad/tests`
  - **Applies To:** a function taking `std::span<const double>` distances that may be longer than the immediate vertex count
- `LES-GEOMETRY-019` (`API_CONTRACT`): Bulge midpoint and length reject invalid input before chord fallback
  - **Anti-Pattern:** `bulge_midpoint` and `bulge_segment_length` returned the finite chord midpoint `(1, 0)` and length `2` on `(0, 0)-(2, 0)` with a NaN, `+Inf`, or `-Inf` bulge while `bulge_kind` was `Degenerate` and `bulge_arc` rejected the segment (`val_out_x=1 val_out=2 val_finite=1` on the NaN bulge drives; see LES-INTERNAL-002).
  - **Verified Rule:** Gate endpoints with `finite_pt` and the bulge with `std::isfinite` first; call `bulge_arc` on `Arc` segments; on failure return quiet NaN unless the segment is finite Straight or finite short-chord Degenerate with a finite chord and a finite `(p1 + p2) * 0.5`. Document the contract on `geometry.hpp`.
  - **Principle:** Bulge segment metrics must not publish finite chord values when classification already treated the bulge as invalid.
  - **Sweep:** Search: `python3 scripts/query_index.py --callers bulge_midpoint`; `python3 scripts/query_index.py --callers bulge_segment_length`; `grep -rnE 'bulge_midpoint|bulge_segment_length' nscad/src nscad/include nscad/tests`. Every copy must match the `bulge_kind` / `bulge_arc` gate order of `Geometry.cpp`.
  - **Command:** `grep -En 'bulge_midpoint|bulge_segment_length' nscad/src nscad/include nscad/tests`
  - **Applies To:** a bulge segment helper that falls back to chord midpoint or chord length when `bulge_arc` fails
- `LES-GEOMETRY-020` (`API_CONTRACT`): Bulge segment area uses quiet NaN not zero on non-finite input
  - **Anti-Pattern:** `bulge_segment_area` returned the finite sentinel `0` on NaN or Inf coordinates or bulge while `bulge_midpoint` and `bulge_segment_length` on the same drives were quiet NaN or `+Inf`, and returned `0` on DBL_MAX or `1e300` overflow while `bulge_kind` still classified `Arc` (`nan_x_out=0`, `dmax_out=0`, `huge_kind=1`; see LES-INTERNAL-002, Tree-3.1).
  - **Verified Rule:** Apply the same non-finite and overflow gates as `bulge_segment_length`; return area `0` only on finite Straight or finite short-chord Degenerate segments with no arc; return quiet NaN on any other invalid or overflowing input, including a non-finite computed circular-segment area.
  - **Principle:** Zero area must not mask invalid bulge input when sibling segment metrics already signal failure.
  - **Sweep:** Search: `python3 scripts/query_index.py --callers bulge_segment_area`; `grep -rn 'bulge_segment_area' nscad/src nscad/include nscad/tests`. Each callsite must propagate quiet NaN from the callee.
  - **Command:** `grep -En bulge_segment_area nscad/src nscad/include nscad/tests`
  - **Applies To:** a signed circular-segment area helper on a polyline bulge segment
- `LES-GEOMETRY-021` (`API_CONTRACT`): Bulge ring signed area scans full spans and propagates segment errors
  - **Anti-Pattern:** `bulge_ring_signed_area` absorbed a NaN or Inf bulge as segment area `0`, returned `0` on a one-point NaN span before scanning vertices, ignored excess poisoned bulges past the vertex count, and returned `0` when a `DBL_MAX` vertex or bulge overflowed (`nan_first_ring=4`, `ONENAN ring=0`, `over_nan_out=3.1415926535897931`, `dmax_out=0`; see LES-GEOMETRY-017, LES-GEOMETRY-018).
  - **Verified Rule:** Scan every vertex with `finite_pt` and every bulge in the full span with `std::isfinite` before the `n < 2` return; accumulate shoelace area and each `bulge_segment_area`, returning quiet NaN when any intermediate value is non-finite. Document vertex scan, full bulges span, short-span `0`, and overflow on `geometry.hpp`.
  - **Principle:** A ring aggregator must validate every parallel span element before early length returns and must not treat a failed segment as zero area.
  - **Sweep:** Search: `python3 scripts/query_index.py --callers bulge_ring_signed_area`; `grep -rn 'bulge_ring_signed_area' nscad/src nscad/include nscad/tests`. Parallel-span APIs must scan the entire bulges span like `offset_polygon_variable` (LES-GEOMETRY-017).
  - **Command:** `grep -En bulge_ring_signed_area nscad/src nscad/include nscad/tests`
  - **Applies To:** a signed ring area built from shoelace plus per-segment bulge corrections over parallel point and bulge spans

### Reference-Only Lessons (no verdict table rows)
- (none)

## Coverage List 4: Verdict Hits (helpers + sweep lessons)

- **Total unique `(file, line)` verdict hits:** 222 (full list in `plan-prep.json`)
- **Multi-source merged locations:** 0

| Source | Unique Hits |
|---|---:|
| `LES-GEOMETRY-009` | 42 |
| `LES-GEOMETRY-017` | 36 |
| `LES-GEOMETRY-019` | 63 |
| `LES-GEOMETRY-020` | 37 |
| `LES-GEOMETRY-021` | 34 |
| `changed-fn:nscad::kernel::intersect_circle_circle` | 6 |
| `changed-fn:nscad::kernel::tessellate_bulge` | 2 |
| `changed-fn:nscad::kernel::tessellate_polyline` | 2 |

### Compact Verdict Hit List

| File:Line | Unit (Status) | Open ACTs | Sources | Snippet |
|---|---|---|---|---|
| `nscad/include/nscad/geometry.hpp:469` | geometry-primitives (AUDITED (0730f1e)) | - | LES-GEOMETRY-009 | `[[nodiscard]] static bool intersect_lines(const Point2D& p1, const Point2D& p2,` |
| `nscad/include/nscad/geometry.hpp:471` | geometry-primitives (AUDITED (0730f1e)) | - | LES-GEOMETRY-009 | `Point2D& out_intersection) noexcept;` |
| `nscad/include/nscad/geometry.hpp:490` | geometry-primitives (AUDITED (0730f1e)) | - | LES-GEOMETRY-009 | `[[nodiscard]] static bool intersect_segments(const Point2D& p1, const Point2D& p2,` |
| `nscad/include/nscad/geometry.hpp:492` | geometry-primitives (AUDITED (0730f1e)) | - | LES-GEOMETRY-009 | `Point2D& out_intersection) noexcept;` |
| `nscad/include/nscad/geometry.hpp:535` | geometry-primitives (AUDITED (0730f1e)) | - | LES-GEOMETRY-017 | `[[nodiscard]] static std::vector<Point2D> offset_polygon_variable(` |
| `nscad/include/nscad/geometry.hpp:537` | geometry-primitives (AUDITED (0730f1e)) | - | LES-GEOMETRY-017 | `std::span<const double> edge_insets) noexcept;` |
| `nscad/include/nscad/geometry.hpp:545` | geometry-primitives (AUDITED (0730f1e)) | - | changed-fn:nscad::kernel::intersect_circle_circle | `[[nodiscard]] static bool intersect_circle_circle(const Point2D& c1, double r1,` |
| `nscad/include/nscad/geometry.hpp:575` | geometry-primitives (AUDITED (0730f1e)) | - | LES-GEOMETRY-019 | `[[nodiscard]] static Point2D bulge_midpoint(const Point2D& p1, const Point2D& p2, double bulge) noexcept;` |
| `nscad/include/nscad/geometry.hpp:580` | geometry-primitives (AUDITED (0730f1e)) | - | LES-GEOMETRY-019 | `[[nodiscard]] static double bulge_segment_length(const Point2D& p1, const Point2D& p2, double bulge) noexcept;` |
| `nscad/include/nscad/geometry.hpp:587` | geometry-primitives (AUDITED (0730f1e)) | - | LES-GEOMETRY-020 | `[[nodiscard]] static double bulge_segment_area(const Point2D& p1, const Point2D& p2, double bulge) noexcept;` |
| `nscad/include/nscad/geometry.hpp:596` | geometry-primitives (AUDITED (0730f1e)) | - | LES-GEOMETRY-021 | `[[nodiscard]] static double bulge_ring_signed_area(std::span<const Point2D> pts,` |
| `nscad/include/nscad/geometry.hpp:601` | geometry-primitives (AUDITED (0730f1e)) | - | changed-fn:nscad::kernel::tessellate_polyline | `[[nodiscard]] static std::vector<Point2D> tessellate_polyline(std::span<const Point2D> pts,` |
| `nscad/include/nscad/geometry.hpp:618` | geometry-primitives (AUDITED (0730f1e)) | - | changed-fn:nscad::kernel::tessellate_bulge | `[[nodiscard]] static std::vector<Point2D> tessellate_bulge(const Point2D& p1, const Point2D& p2,` |
| `nscad/include/nscad/polygon_offset.hpp:59` | polygon-offset (PENDING) | - | LES-GEOMETRY-017 | `[[nodiscard]] Polygon2D offset_edges(const Polygon2D& polygon, std::span<const double> distances, double miter_limit ...` |
| `nscad/src/edit/EditFillet.cpp:37` | edit-fillet-offset (PENDING) | - | LES-GEOMETRY-009 | `if (!Geometry::intersect_lines(line_a.start_pt(), line_a.end_pt(), line_b.start_pt(), line_b.end_pt(), corner)) {` |
| `nscad/src/edit/EditOffset.cpp:147` | edit-fillet-offset (PENDING) | - | LES-GEOMETRY-009 | `const bool intersected = Geometry::intersect_lines(prev.sa, prev.sb, curr.sa, curr.sb, isect);` |
| `nscad/src/edit/EditTrim.cpp:246` | edit-trim (PENDING) | - | changed-fn:nscad::kernel::intersect_circle_circle | `if (!Geometry::intersect_circle_circle(target.center, target.radius, cutter.center_pt(), cutter.radius(),` |
| `nscad/src/edit/Grip.cpp:48` | edit-grip (PENDING) | ACT-GEOMETRY-068 | LES-GEOMETRY-019 | `const Point2D mid = Geometry::bulge_midpoint(p1, p2, b);` |
| `nscad/src/edit/Grip.cpp:350` | edit-grip (PENDING) | - | LES-GEOMETRY-019 | `const Point2D mid = Geometry::bulge_midpoint(ent->points()[grip.sub_index], ent->points()[next_idx], b);` |
| `nscad/src/geometry/Geometry.cpp:133` | ga-distance-intersect (AUDITED (0a2ff18)) | - | LES-GEOMETRY-009 | `bool Geometry::intersect_lines(const Point2D& p1, const Point2D& p2,` |
| `nscad/src/geometry/Geometry.cpp:135` | ga-distance-intersect (AUDITED (0a2ff18)) | - | LES-GEOMETRY-009 | `Point2D& out_intersection) noexcept {` |
| `nscad/src/geometry/Geometry.cpp:166` | ga-distance-intersect (AUDITED (0a2ff18)) | - | LES-GEOMETRY-009 | `out_intersection = hit;` |
| `nscad/src/geometry/Geometry.cpp:170` | ga-distance-intersect (AUDITED (0a2ff18)) | - | LES-GEOMETRY-009 | `bool Geometry::intersect_segments(const Point2D& p1, const Point2D& p2,` |
| `nscad/src/geometry/Geometry.cpp:172` | ga-distance-intersect (AUDITED (0a2ff18)) | - | LES-GEOMETRY-009 | `Point2D& out_intersection) noexcept {` |
| `nscad/src/geometry/Geometry.cpp:209` | ga-distance-intersect (AUDITED (0a2ff18)) | - | LES-GEOMETRY-009 | `out_intersection = hit;` |
| `nscad/src/geometry/Geometry.cpp:442` | ga-angle-clip-offset (AUDITED (5fbfe27)) | - | LES-GEOMETRY-017 | `std::vector<Point2D> Geometry::offset_polygon_variable(` |
| `nscad/src/geometry/Geometry.cpp:444` | ga-angle-clip-offset (AUDITED (5fbfe27)) | - | LES-GEOMETRY-017 | `std::span<const double> edge_insets) noexcept {` |
| `nscad/src/geometry/Geometry.cpp:446` | ga-angle-clip-offset (AUDITED (5fbfe27)) | - | LES-GEOMETRY-017 | `if (n < 3 \|\| edge_insets.size() < n) {` |
| `nscad/src/geometry/Geometry.cpp:450` | ga-angle-clip-offset (AUDITED (5fbfe27)) | - | LES-GEOMETRY-017 | `for (const double inset : edge_insets) {` |
| `nscad/src/geometry/Geometry.cpp:461` | ga-angle-clip-offset (AUDITED (5fbfe27)) | - | LES-GEOMETRY-017 | `Polygon2D result = offset_edges(poly, edge_insets);` |
| `nscad/src/geometry/Geometry.cpp:548` | ga-bulge-arc (AUDITED (6cc6630)) | - | LES-GEOMETRY-019 | `Point2D Geometry::bulge_midpoint(const Point2D& p1, const Point2D& p2, double bulge) noexcept {` |
| `nscad/src/geometry/Geometry.cpp:574` | ga-bulge-arc (AUDITED (6cc6630)) | - | LES-GEOMETRY-019 | `double Geometry::bulge_segment_length(const Point2D& p1, const Point2D& p2, double bulge) noexcept {` |
| `nscad/src/geometry/Geometry.cpp:592` | ga-bulge-arc (AUDITED (6cc6630)) | - | LES-GEOMETRY-020 | `double Geometry::bulge_segment_area(const Point2D& p1, const Point2D& p2, double bulge) noexcept {` |
| `nscad/src/geometry/Geometry.cpp:628` | ga-bulge-arc (AUDITED (6cc6630)) | - | LES-GEOMETRY-021 | `double Geometry::bulge_ring_signed_area(std::span<const Point2D> pts,` |
| `nscad/src/geometry/Geometry.cpp:650` | ga-bulge-arc (AUDITED (6cc6630)) | ACT-GEOMETRY-072 | LES-GEOMETRY-020 | `const double seg = bulge_segment_area(pts[i], pts[(i + 1) % n], bulges[i]);` |
| `nscad/src/geometry/Geometry.cpp:684` | ga-tessellate-curves (PENDING) | ACT-GEOMETRY-070, ACT-GEOMETRY-072 | changed-fn:nscad::kernel::tessellate_bulge | `const std::vector<Point2D> arc = tessellate_bulge(pts[i], p2, b, max_chord_error);` |
| `nscad/src/hatch/HatchLoops.cpp:35` | hatch (PENDING) | - | LES-GEOMETRY-009 | `if (Geometry::intersect_segments(p1, p2, q1, q2, hit) \|\|` |
| `nscad/src/hatch/HatchLoops.cpp:82` | hatch (PENDING) | ACT-GEOMETRY-087 | changed-fn:nscad::kernel::tessellate_polyline | `rings.emplace_back(Geometry::tessellate_polyline(b->points(), b->bulges(), true));` |
| `nscad/src/polygon/PolygonOffset.cpp:301` | polygon-offset (PENDING) | - | LES-GEOMETRY-009 | `const bool intersected = Geometry::intersect_lines(` |
| `nscad/src/polygon/PolygonOffset.cpp:348` | polygon-offset (PENDING) | - | LES-GEOMETRY-009 | `const bool own_ok = Geometry::intersect_lines(` |
| `nscad/src/polygon/PolygonOffset.cpp:947` | polygon-offset (PENDING) | ACT-GEOMETRY-059 | LES-GEOMETRY-017 | `return offset_edges(polygon, dists, miter_limit);` |
| `nscad/src/polygon/PolygonOffset.cpp:950` | polygon-offset (PENDING) | ACT-GEOMETRY-059 | LES-GEOMETRY-017 | `Polygon2D offset_edges(const Polygon2D& polygon, std::span<const double> distances, double miter_limit) {` |
| `nscad/src/snap/SnapEngine.cpp:296` | snap-engine (PENDING) | ACT-GEOMETRY-069 | LES-GEOMETRY-019 | `const Point2D mid = Geometry::bulge_midpoint(p1, p2, b);` |
| `nscad/src/snap/SnapEngine.cpp:452` | snap-engine (PENDING) | ACT-GEOMETRY-069 | LES-GEOMETRY-009 | `if (Geometry::intersect_lines(e1->start_pt(), e1->end_pt(), e2->start_pt(), e2->end_pt(), inter)) {` |
| `nscad/src/snap/SnapEngine.cpp:497` | snap-engine (PENDING) | ACT-GEOMETRY-069 | changed-fn:nscad::kernel::intersect_circle_circle | `if (Geometry::intersect_circle_circle(e1->center_pt(), e1->radius(), e2->center_pt(), e2->radius(), i1, i2, c)) {` |
| `nscad/src/snap/SnapEngine.cpp:506` | snap-engine (PENDING) | ACT-GEOMETRY-069 | changed-fn:nscad::kernel::intersect_circle_circle | `if (Geometry::intersect_circle_circle(e1->center_pt(), e1->radius(), e2->center_pt(), e2->radius(), i1, i2, c)) {` |
| `nscad/src/snap/SnapEngine.cpp:514` | snap-engine (PENDING) | ACT-GEOMETRY-069 | changed-fn:nscad::kernel::intersect_circle_circle | `if (Geometry::intersect_circle_circle(e2->center_pt(), e2->radius(), e1->center_pt(), e1->radius(), i1, i2, c)) {` |
| `nscad/src/snap/SnapEngine.cpp:523` | snap-engine (PENDING) | ACT-GEOMETRY-069 | changed-fn:nscad::kernel::intersect_circle_circle | `if (Geometry::intersect_circle_circle(e1->center_pt(), e1->radius(), e2->center_pt(), e2->radius(), i1, i2, c)) {` |
| `nscad/tests/geometry/bulge.cpp:26` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_NEAR(Geometry::bulge_segment_length(p1, p2, 1e-6), 2.0, 0.0);` |
| `nscad/tests/geometry/bulge.cpp:27` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_NEAR(Geometry::bulge_segment_area(p1, p2, -1e-6), 0.0, 0.0);` |
| `nscad/tests/geometry/bulge.cpp:29` | tests (TEST) | - | LES-GEOMETRY-019 | `const Point2D mid = Geometry::bulge_midpoint(p1, p2, 1e-6);` |
| `nscad/tests/geometry/bulge.cpp:47` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_NEAR(Geometry::bulge_segment_length(p1, p2, 2e-6), 2.0 + 16.0 / 3.0 * 1e-12, 1e-15);` |
| `nscad/tests/geometry/bulge.cpp:48` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_NEAR(Geometry::bulge_segment_area(p1, p2, 2e-6), 8.0 / 3.0 * 1e-6 * (1.0 + 8e-13), 1e-19);` |
| `nscad/tests/geometry/bulge.cpp:81` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_NEAR(Geometry::bulge_segment_length(p1, p2, 5e-13), 2e7, 1e-8);` |
| `nscad/tests/geometry/bulge.cpp:82` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_NEAR(Geometry::bulge_segment_area(p1, p2, 5e-13), 200.0 / 3.0, 1e-10);` |
| `nscad/tests/geometry/bulge.cpp:213` | tests (TEST) | - | LES-GEOMETRY-020 | `const double area = Geometry::bulge_segment_area(p1, p2, b);` |
| `nscad/tests/geometry/bulge.cpp:350` | tests (TEST) | - | LES-GEOMETRY-019 | `const Point2D nan_mid = Geometry::bulge_midpoint(p1, p2, nan);` |
| `nscad/tests/geometry/bulge.cpp:352` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length(p1, p2, nan)));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:141` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_TRUE(near_pt(Geometry::bulge_midpoint(f.map({0.0, 0.0}), f.map({2.0, 0.0}), a.bulge),` |
| `nscad/tests/geometry/bulge_arc_math.cpp:210` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_NEAR(Geometry::bulge_segment_length(p1, p2, 1.0), PI, 1e-15);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:211` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_NEAR(Geometry::bulge_segment_length(p1, p2, -1.0), PI, 1e-15);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:212` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_NEAR(Geometry::bulge_segment_length(p1, p2, 0.5), 2.3182380450040305, 1e-15);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:213` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_NEAR(Geometry::bulge_segment_length(p1, p2, 2.0), 1.25 * (TWO_PI - 1.8545904360032244), 1e-14);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:216` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_NEAR(Geometry::bulge_segment_length(p1, p2, 2e-6), 2.0 + 16.0 / 3.0 * 1e-12, 1e-15);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:217` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_NEAR(Geometry::bulge_segment_length(p1, p2, 1e-6), 2.0, 0.0);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:218` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_NEAR(Geometry::bulge_segment_length(p1, p2, 0.0), 2.0, 0.0);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:219` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_NEAR(Geometry::bulge_segment_length({1.0, 1.0}, {4.0, 5.0}, 0.0), 5.0, 0.0);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:222` | tests (TEST) | - | LES-GEOMETRY-019 | `const double len = Geometry::bulge_segment_length(f.map({0.0, 0.0}), f.map({2.0, 0.0}), a.bulge);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:234` | tests (TEST) | - | LES-GEOMETRY-021 | `ASSERT_NEAR(Geometry::bulge_ring_signed_area(donut, std::vector<double>{1.0, 1.0}), PI, 1e-15);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:235` | tests (TEST) | - | LES-GEOMETRY-021 | `ASSERT_NEAR(Geometry::bulge_ring_signed_area(donut, std::vector<double>{-1.0, -1.0}), -PI, 1e-15);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:239` | tests (TEST) | - | LES-GEOMETRY-021 | `return Geometry::bulge_ring_signed_area(square, std::vector<double>{b, 0.0, 0.0, 0.0});` |
| `nscad/tests/geometry/bulge_arc_math.cpp:242` | tests (TEST) | - | LES-GEOMETRY-021 | `ASSERT_NEAR(Geometry::bulge_ring_signed_area(square, {}), 4.0, 0.0);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:250` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_NEAR(Geometry::bulge_segment_area({0.0, 0.0}, {2.0, 0.0}, 2e-6), 8.0 / 3.0 * 1e-6 * (1.0 + 8e-13), 1e-19);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:251` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_NEAR(Geometry::bulge_segment_area({0.0, 0.0}, {2.0, 0.0}, -2e-6), -8.0 / 3.0 * 1e-6 * (1.0 + 8e-13), 1e-19);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:252` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_NEAR(Geometry::bulge_segment_area({0.0, 0.0}, {2.0, 0.0}, 1e-6), 0.0, 0.0);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:261` | tests (TEST) | - | LES-GEOMETRY-020 | `const double sum = Geometry::bulge_segment_area(p1, p2, a.bulge) +` |
| `nscad/tests/geometry/bulge_arc_math.cpp:262` | tests (TEST) | - | LES-GEOMETRY-020 | `Geometry::bulge_segment_area(p1, p2, 1.0 / a.bulge);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:279` | tests (TEST) | - | LES-GEOMETRY-021 | `ASSERT_NEAR(Geometry::bulge_ring_signed_area(one, one_bulge), 0.0, 0.0);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:300` | tests (TEST) | - | LES-GEOMETRY-021 | `const double want = Geometry::bulge_ring_signed_area(square, bulges);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:302` | tests (TEST) | - | LES-GEOMETRY-019 | `const double arcs = Geometry::bulge_segment_length(square[0], square[1], 0.5) +` |
| `nscad/tests/geometry/bulge_arc_math.cpp:303` | tests (TEST) | - | LES-GEOMETRY-019 | `Geometry::bulge_segment_length(square[2], square[3], 1.0);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:322` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_TRUE(near_pt(Geometry::bulge_midpoint({0.0, 0.0}, {2.0, 4.0}, 1e-13), {1.0, 2.0}, 0.0));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:323` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_NEAR(Geometry::bulge_segment_area({0.0, 0.0}, {2.0, 0.0}, 0.0), 0.0, 0.0);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:325` | tests (TEST) | - | LES-GEOMETRY-019 | `const Point2D nan_mid = Geometry::bulge_midpoint({0.0, 0.0}, {2.0, 0.0}, nan);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:327` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length({0.0, 0.0}, {2.0, 0.0}, nan)));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:363` | tests (TEST) | - | LES-GEOMETRY-021 | `const double want = Geometry::bulge_ring_signed_area(OUTLINE, OUTLINE_BULGES);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:364` | tests (TEST) | - | LES-GEOMETRY-019 | `const double slack = 0.01 * Geometry::bulge_segment_length(OUTLINE[0], OUTLINE[1], 0.5);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:393` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_TRUE(near_pt(g.position, Geometry::bulge_midpoint(p1, p2, a.bulge), 0.0));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:401` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_TRUE(near_pt(res.point, Geometry::bulge_midpoint(p1, p2, a.bulge), 0.0));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:464` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_TRUE(near_pt(Geometry::bulge_midpoint(parts[0].points()[0], parts[0].points()[1], parts[0].bulges()[0]),` |
| `nscad/tests/geometry/bulge_arc_math.cpp:516` | tests (TEST) | - | LES-GEOMETRY-019 | `const Point2D nan_mid = Geometry::bulge_midpoint(p1, p2, nan);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:518` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length(p1, p2, nan)));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:519` | tests (TEST) | - | LES-GEOMETRY-019 | `const Point2D pinf_mid = Geometry::bulge_midpoint(p1, p2, inf);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:521` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length(p1, p2, inf)));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:522` | tests (TEST) | - | LES-GEOMETRY-019 | `const Point2D ninf_mid = Geometry::bulge_midpoint(p1, p2, ninf);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:524` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length(p1, p2, ninf)));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:526` | tests (TEST) | - | LES-GEOMETRY-019 | `const Point2D nan_p1 = Geometry::bulge_midpoint(Point2D{nan, 0.0}, p2, 1.0);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:528` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length(Point2D{nan, 0.0}, p2, 1.0)));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:529` | tests (TEST) | - | LES-GEOMETRY-019 | `const Point2D inf_p1 = Geometry::bulge_midpoint(Point2D{inf, 0.0}, p2, 1.0);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:531` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length(Point2D{inf, 0.0}, p2, 1.0)));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:535` | tests (TEST) | - | LES-GEOMETRY-019 | `const Point2D ovf_mid = Geometry::bulge_midpoint(west, east, 1.0);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:537` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length(west, east, 1.0)));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:539` | tests (TEST) | - | LES-GEOMETRY-019 | `const Point2D arc_ovf = Geometry::bulge_midpoint(p1, p2, 1e300);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:541` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length(p1, p2, 1e300)));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:542` | tests (TEST) | - | LES-GEOMETRY-019 | `const Point2D dmax_mid = Geometry::bulge_midpoint(p1, p2, dmax);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:544` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length(p1, p2, dmax)));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:545` | tests (TEST) | - | LES-GEOMETRY-019 | `const Point2D dmax_pt = Geometry::bulge_midpoint(p1, Point2D{dmax, 0.0}, 1.0);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:547` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_TRUE(std::isnan(Geometry::bulge_segment_length(p1, Point2D{dmax, 0.0}, 1.0)));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:549` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_TRUE(near_pt(Geometry::bulge_midpoint(p1, p2, 0.0), {1.0, 0.0}, 0.0));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:550` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_NEAR(Geometry::bulge_segment_length(p1, p2, 0.0), 2.0, 0.0);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:552` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_TRUE(near_pt(Geometry::bulge_midpoint({0.0, 0.0}, {1e-6, 0.0}, 3.0), {5e-7, 0.0}, 0.0));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:553` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_NEAR(Geometry::bulge_segment_length({0.0, 0.0}, {1e-6, 0.0}, 3.0), 1e-6, 0.0);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:555` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_TRUE(near_pt(Geometry::bulge_midpoint(p1, p2, 1.0), {1.0, -1.0}, 0.0));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:556` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_NEAR(Geometry::bulge_segment_length(p1, p2, 1.0), PI, 1e-15);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:557` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_TRUE(near_pt(Geometry::bulge_midpoint({-1e8, 0.0}, {1e8, 0.0}, 1.0), {0.0, -1e8}, 0.0));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:558` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_NEAR(Geometry::bulge_segment_length({-1e8, 0.0}, {1e8, 0.0}, 1.0), PI * 1e8, 1e-6);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:563` | tests (TEST) | - | LES-GEOMETRY-019 | `const Point2D sum_mid = Geometry::bulge_midpoint(sum_a, sum_b, 0.0);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:565` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_NEAR(Geometry::bulge_segment_length(sum_a, sum_b, 0.0), 0.0, 0.0);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:570` | tests (TEST) | - | LES-GEOMETRY-019 | `const Point2D deg_sum_mid = Geometry::bulge_midpoint(deg_sum_a, deg_sum_b, 5.0);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:572` | tests (TEST) | - | LES-GEOMETRY-019 | `ASSERT_NEAR(Geometry::bulge_segment_length(deg_sum_a, deg_sum_b, 5.0), 5e-7, 0.0);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:586` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(p1, p2, nan)));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:587` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(p1, p2, inf)));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:588` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(p1, p2, ninf)));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:589` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(Point2D{nan, 0.0}, p2, 1.0)));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:590` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(Point2D{0.0, nan}, p2, 1.0)));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:591` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(p1, Point2D{nan, 0.0}, 1.0)));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:592` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(p1, Point2D{2.0, nan}, 1.0)));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:593` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(Point2D{inf, 0.0}, p2, 1.0)));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:594` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(Point2D{ninf, 0.0}, p2, 1.0)));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:595` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(p1, Point2D{2.0, inf}, 1.0)));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:596` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(p1, Point2D{2.0, ninf}, 1.0)));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:598` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(Point2D{dmax, 0.0}, p2, 1.0)));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:599` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(p1, Point2D{dmax, 0.0}, 1.0)));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:600` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(p1, p2, dmax)));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:601` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(p1, p2, 1e300)));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:602` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_TRUE(std::isnan(Geometry::bulge_segment_area(Point2D{1.0e308, 0.0}, Point2D{-1.0e308, 0.0}, 1.0)));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:604` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_NEAR(Geometry::bulge_segment_area(p1, p2, 0.0), 0.0, 0.0);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:605` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_NEAR(Geometry::bulge_segment_area(p1, p2, 1e-6), 0.0, 0.0);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:606` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_NEAR(Geometry::bulge_segment_area(p1, p2, 2e-6), 8.0 / 3.0 * 1e-6 * (1.0 + 8e-13), 1e-19);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:608` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_NEAR(Geometry::bulge_segment_area({0.0, 0.0}, {1e-6, 0.0}, 3.0), 0.0, 0.0);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:609` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_NEAR(Geometry::bulge_segment_area(p1, p2, 1.0), 1.5707963267948966, 1e-15);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:610` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_NEAR(Geometry::bulge_segment_area(p1, p2, -1.0), -1.5707963267948966, 1e-15);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:611` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_NEAR(Geometry::bulge_segment_area({-1e8, 0.0}, {1e8, 0.0}, 1.0), 15707963267948966.0, 1.0);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:612` | tests (TEST) | - | LES-GEOMETRY-020 | `ASSERT_NEAR(Geometry::bulge_segment_area(Point2D{1.5e308, 0.0}, Point2D{1.5e308, 0.0}, 0.0), 0.0, 0.0);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:626` | tests (TEST) | - | LES-GEOMETRY-021 | `ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(donut, std::vector<double>{nan, 1.0})));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:627` | tests (TEST) | - | LES-GEOMETRY-021 | `ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(donut, std::vector<double>{1.0, nan})));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:628` | tests (TEST) | - | LES-GEOMETRY-021 | `ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(donut, std::vector<double>{inf, 1.0})));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:629` | tests (TEST) | - | LES-GEOMETRY-021 | `ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(donut, std::vector<double>{ninf, 1.0})));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:630` | tests (TEST) | - | LES-GEOMETRY-021 | `ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(donut, std::vector<double>{1.0, inf})));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:631` | tests (TEST) | - | LES-GEOMETRY-021 | `ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(donut, std::vector<double>{1.0, ninf})));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:632` | tests (TEST) | - | LES-GEOMETRY-021 | `ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(square, std::vector<double>{nan, 0.0, 0.0, 0.0})));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:634` | tests (TEST) | - | LES-GEOMETRY-021 | `ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(std::vector<Point2D>{{nan, 4.0}}, std::vector<double>{1.0})));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:635` | tests (TEST) | - | LES-GEOMETRY-021 | `ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(std::vector<Point2D>{{3.0, nan}}, std::vector<double>{1.0})));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:636` | tests (TEST) | - | LES-GEOMETRY-021 | `ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(std::vector<Point2D>{{inf, 4.0}}, std::vector<double>{1.0})));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:639` | tests (TEST) | - | LES-GEOMETRY-021 | `ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(donut, std::vector<double>{1.0, 1.0, nan})));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:640` | tests (TEST) | - | LES-GEOMETRY-021 | `ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(donut, std::vector<double>{1.0, 1.0, inf})));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:641` | tests (TEST) | - | LES-GEOMETRY-021 | `ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(donut, std::vector<double>{1.0, 1.0, ninf})));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:642` | tests (TEST) | - | LES-GEOMETRY-021 | `ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(square, std::vector<double>{1.0, 0.0, 0.0, 0.0, nan})));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:644` | tests (TEST) | - | LES-GEOMETRY-021 | `ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(std::vector<Point2D>{{0.0, 0.0}, {dmax, 0.0}},` |
| `nscad/tests/geometry/bulge_arc_math.cpp:646` | tests (TEST) | - | LES-GEOMETRY-021 | `ASSERT_TRUE(std::isnan(Geometry::bulge_ring_signed_area(donut, std::vector<double>{dmax, 1.0})));` |
| `nscad/tests/geometry/bulge_arc_math.cpp:648` | tests (TEST) | - | LES-GEOMETRY-021 | `ASSERT_NEAR(Geometry::bulge_ring_signed_area(donut, std::vector<double>{1.0, 1.0}), 3.1415926535897931, 1e-15);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:649` | tests (TEST) | - | LES-GEOMETRY-021 | `ASSERT_NEAR(Geometry::bulge_ring_signed_area(square, std::vector<double>{0.0, 0.0, 0.0, 0.0}), 4.0, 0.0);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:650` | tests (TEST) | - | LES-GEOMETRY-021 | `ASSERT_NEAR(Geometry::bulge_ring_signed_area(square, std::vector<double>{}), 4.0, 0.0);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:651` | tests (TEST) | - | LES-GEOMETRY-021 | `ASSERT_NEAR(Geometry::bulge_ring_signed_area(std::vector<Point2D>{{3.0, 4.0}}, std::vector<double>{1.0}), 0.0, 0.0);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:652` | tests (TEST) | - | LES-GEOMETRY-021 | `ASSERT_NEAR(Geometry::bulge_ring_signed_area(std::vector<Point2D>{}, std::vector<double>{}), 0.0, 0.0);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:653` | tests (TEST) | - | LES-GEOMETRY-021 | `ASSERT_NEAR(Geometry::bulge_ring_signed_area(donut, std::vector<double>{1.0, 1.0, 0.5}), 3.1415926535897931, 1e-15);` |
| `nscad/tests/geometry/bulge_arc_math.cpp:654` | tests (TEST) | - | LES-GEOMETRY-021 | `ASSERT_NEAR(Geometry::bulge_ring_signed_area(std::vector<Point2D>{{-1e8, 0.0}, {1e8, 0.0}},` |
| `nscad/tests/geometry/bulge_arc_math.cpp:657` | tests (TEST) | - | LES-GEOMETRY-021 | `ASSERT_NEAR(Geometry::bulge_ring_signed_area(donut, std::vector<double>{MAX_COORDINATE, 1.0}),` |
| `nscad/tests/geometry/concave_ortho_offset.cpp:123` | tests (TEST) | - | LES-GEOMETRY-017 | `const Polygon2D out = offset_edges(Polygon2D(l_ccw()), distances);` |
| `nscad/tests/geometry/concave_ortho_offset.cpp:134` | tests (TEST) | - | LES-GEOMETRY-017 | `const std::vector<Point2D> variable = Geometry::offset_polygon_variable(l_ccw(), distances);` |
| `nscad/tests/geometry/concave_ortho_offset_notch.cpp:220` | tests (TEST) | - | LES-GEOMETRY-017 | `const Polygon2D edges = offset_edges(Polygon2D(u_ccw()), dist);` |
| `nscad/tests/geometry/concave_ortho_offset_notch.cpp:225` | tests (TEST) | - | LES-GEOMETRY-017 | `const std::vector<Point2D> variable = Geometry::offset_polygon_variable(u_ccw(), dist);` |
| `nscad/tests/geometry/concave_ortho_offset_notch.cpp:250` | tests (TEST) | - | LES-GEOMETRY-017 | `ASSERT_TRUE(no_spike(offset_edges(Polygon2D(l_ccw()), ed)));` |
| `nscad/tests/geometry/geometry_primitives.cpp:82` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_TRUE(Geometry::intersect_segments(a1, a2, b1, b2, isect));` |
| `nscad/tests/geometry/geometry_primitives.cpp:89` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_segments(c1, c2, d1, d2, isect));` |
| `nscad/tests/geometry/geometry_primitives.cpp:92` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_TRUE(Geometry::intersect_lines(c1, c2, d1, d2, isect));` |
| `nscad/tests/geometry/geometry_primitives.cpp:99` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_lines(p1, p2, p3, p4, isect));` |
| `nscad/tests/geometry/geometry_primitives.cpp:175` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_lines(a1, a2, b1, b2, hit));` |
| `nscad/tests/geometry/geometry_primitives.cpp:182` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_TRUE(Geometry::intersect_lines(c1, c2, d1, d2, hit));` |
| `nscad/tests/geometry/geometry_primitives.cpp:190` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1e6, 0.0},` |
| `nscad/tests/geometry/geometry_primitives.cpp:194` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1e6, 0.0},` |
| `nscad/tests/geometry/geometry_primitives.cpp:197` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_segments(Point2D{-MAX_COORDINATE, 0.0}, Point2D{MAX_COORDINATE, 0.0},` |
| `nscad/tests/geometry/geometry_primitives.cpp:200` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{10000.0, 0.0},` |
| `nscad/tests/geometry/geometry_primitives.cpp:202` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_TRUE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{0.1, 0.0},` |
| `nscad/tests/geometry/geometry_primitives.cpp:206` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_TRUE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1.0, 0.0},` |
| `nscad/tests/geometry/geometry_primitives.cpp:210` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_TRUE(Geometry::intersect_segments(Point2D{0.0, 5.0}, Point2D{10.0, 5.0},` |
| `nscad/tests/geometry/geometry_primitives.cpp:377` | tests (TEST) | - | LES-GEOMETRY-017 | `const auto res = Geometry::offset_polygon_variable(rect, insets);` |
| `nscad/tests/geometry/geometry_primitives.cpp:405` | tests (TEST) | - | LES-GEOMETRY-017 | `const auto inset_poly = Geometry::offset_polygon_variable(polygon, insets);` |
| `nscad/tests/geometry/geometry_primitives.cpp:431` | tests (TEST) | - | LES-GEOMETRY-017 | `const auto res = Geometry::offset_polygon_variable(l_shape, insets);` |
| `nscad/tests/geometry/geometry_primitives.cpp:458` | tests (TEST) | - | LES-GEOMETRY-017 | `const auto res = Geometry::offset_polygon_variable(rect, insets);` |
| `nscad/tests/geometry/geometry_primitives.cpp:466` | tests (TEST) | - | LES-GEOMETRY-017 | `ASSERT_TRUE(Geometry::offset_polygon_variable(degen, insets).empty());` |
| `nscad/tests/geometry/geometry_primitives.cpp:470` | tests (TEST) | - | LES-GEOMETRY-017 | `ASSERT_TRUE(Geometry::offset_polygon_variable(rect, nan_insets).empty());` |
| `nscad/tests/geometry/geometry_primitives.cpp:478` | tests (TEST) | - | LES-GEOMETRY-017 | `const auto res = Geometry::offset_polygon_variable(rect, excessive_insets);` |
| `nscad/tests/geometry/geometry_primitives.cpp:487` | tests (TEST) | - | LES-GEOMETRY-017 | `const auto res = Geometry::offset_polygon_variable(rect, crossing_insets);` |
| `nscad/tests/geometry/geometry_primitives.cpp:496` | tests (TEST) | - | LES-GEOMETRY-017 | `const auto res = Geometry::offset_polygon_variable(rect, zero_area_insets);` |
| `nscad/tests/geometry/grip_points_stretch.cpp:351` | tests (TEST) | - | LES-GEOMETRY-019 | `const Point2D mid = Geometry::bulge_midpoint({0.0, 0.0}, {2.0, 0.0}, 1.0);` |
| `nscad/tests/geometry/offset_rings.cpp:105` | tests (TEST) | - | LES-GEOMETRY-009 | `if (!Geometry::intersect_lines(prev + n1 * distance, vertex + n1 * distance,` |
| `nscad/tests/geometry/polygon_offset.cpp:411` | tests (TEST) | - | LES-GEOMETRY-017 | `Polygon2D buildable = offset_edges(plot, offsets);` |
| `nscad/tests/geometry/polygon_offset.cpp:483` | tests (TEST) | - | LES-GEOMETRY-017 | `const Polygon2D edges = offset_edges(wedge, dists, 4.0);` |
| `nscad/tests/geometry/polygon_offset.cpp:505` | tests (TEST) | - | LES-GEOMETRY-017 | `const Polygon2D per_edge = offset_edges(rect, dists, lim);` |
| `nscad/tests/geometry/polygon_offset.cpp:917` | tests (TEST) | - | LES-GEOMETRY-017 | `ASSERT_TRUE(offset_edges(rect, bad_dists).empty());` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:16` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_lines(Point2D{1e308, 0.0}, Point2D{1.7e308, 1e308},` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:21` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_lines(Point2D{1e308, 0.0}, Point2D{1e308, 1.0},` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:26` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_segments(Point2D{1e308, 0.0}, Point2D{1.7e308, 1e308},` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:31` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_TRUE(Geometry::intersect_lines(Point2D{0.0, 0.0}, Point2D{2.0, 2.0},` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:81` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_lines(Point2D{NaN, 0.0}, Point2D{2.0, 2.0},` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:83` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_lines(Point2D{0.0, 0.0}, Point2D{2.0, 2.0},` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:85` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_TRUE(Geometry::intersect_lines(Point2D{0.0, 0.0}, Point2D{2.0, 2.0},` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:94` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_segments(Point2D{NaN, 0.0}, Point2D{2.0, 2.0},` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:96` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_TRUE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{2.0, 2.0},` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:105` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{NaN, 0.0},` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:108` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1.0, 0.0},` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:110` | tests (TEST) | - | LES-GEOMETRY-009 | `ASSERT_FALSE(Geometry::intersect_segments(Point2D{0.0, 0.0}, Point2D{1.0, 0.0},` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:173` | tests (TEST) | - | LES-GEOMETRY-017 | `const std::vector<Point2D> res_bad = Geometry::offset_polygon_variable(bad_poly, insets);` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:178` | tests (TEST) | - | LES-GEOMETRY-017 | `const std::vector<Point2D> res = Geometry::offset_polygon_variable(poly, insets);` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:364` | tests (TEST) | - | LES-GEOMETRY-017 | `const std::vector<Point2D> ok = Geometry::offset_polygon_variable(rect, insets);` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:368` | tests (TEST) | - | LES-GEOMETRY-017 | `ASSERT_TRUE(Geometry::offset_polygon_variable(rect, excess_nan).empty());` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:376` | tests (TEST) | - | LES-GEOMETRY-017 | `ASSERT_TRUE(Geometry::offset_polygon_variable(rect, excess_pinf).empty());` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:377` | tests (TEST) | - | LES-GEOMETRY-017 | `ASSERT_TRUE(Geometry::offset_polygon_variable(rect, excess_ninf).empty());` |
| `nscad/tests/refint/hatch.cpp:255` | tests (TEST) | - | LES-GEOMETRY-021 | `ASSERT_NEAR(Geometry::bulge_ring_signed_area(pts, bulges), PI, 1e-15);` |
| `nscad/tests/test_correctness.cpp:188` | tests (TEST) | - | LES-GEOMETRY-017 | `ASSERT_TRUE(offset_edges(rect, nan_d).empty()); // audit T6: silent (nan,nan)` |
| `nscad/tests/test_correctness.cpp:191` | tests (TEST) | - | LES-GEOMETRY-017 | `ASSERT_TRUE(offset_edges(rect, inf_d).empty());` |

## Relevant Internal Helpers (33 defs in 5 files)

- `nscad/src/internal/angle_reduce.hpp`
- `nscad/src/internal/exact_crossing.hpp`
- `nscad/src/internal/exact_orient.hpp`
- `nscad/src/internal/polygon_internal.hpp`
- `nscad/src/internal/tolerance.hpp`
