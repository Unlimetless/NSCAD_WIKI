# Plan Prep: ga-bulge-arc batch 2

- **Schema:** `plan-prep-v1`
- **Unit:** `ga-bulge-arc` (`wiki/sources/mod-geometry.md`)
- **Batch:** `2`
- **Base commit:** `e633e43`
- **Batch ACT IDs:** `ACT-GEOMETRY-062`, `ACT-GEOMETRY-063`, `ACT-GEOMETRY-064`, `ACT-GEOMETRY-065`, `ACT-GEOMETRY-066`, `ACT-GEOMETRY-067`, `ACT-GEOMETRY-075`
- **Remaining APPROVED:** 7
- **Next proposed ACT ID:** `PROPOSED:ACT-GEOMETRY-076`

## Batch ACT Rows and Verdict Item Mapping

| ACT ID | Kind | Target | Verdict Items | Decision |
|---|---|---|---|---|
| `ACT-GEOMETRY-062` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:592-613` | Item 9 | Finite Straight and finite short-chord Degenerate keep chord midpoint, chord length and area 0. Invalid NaN Inf overflowing chord or Arc overflow returns quiet_NaN. Non-finite check stays first. BulgeKind stays Straight Arc Degenerate. Ring scans all finite pts and the full bulges span before n<2. |
| `ACT-GEOMETRY-063` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:592-613` | Item 10 | Finite Straight and finite short-chord Degenerate keep chord midpoint, chord length and area 0. Invalid NaN Inf overflowing chord or Arc overflow returns quiet_NaN. Non-finite check stays first. BulgeKind stays Straight Arc Degenerate. Ring scans all finite pts and the full bulges span before n<2. |
| `ACT-GEOMETRY-064` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:615-626` | Item 11 | Finite Straight and finite short-chord Degenerate keep chord midpoint, chord length and area 0. Invalid NaN Inf overflowing chord or Arc overflow returns quiet_NaN. Non-finite check stays first. BulgeKind stays Straight Arc Degenerate. Ring scans all finite pts and the full bulges span before n<2. |
| `ACT-GEOMETRY-065` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:615-626` | Item 12 | Finite Straight and finite short-chord Degenerate keep chord midpoint, chord length and area 0. Invalid NaN Inf overflowing chord or Arc overflow returns quiet_NaN. Non-finite check stays first. BulgeKind stays Straight Arc Degenerate. Ring scans all finite pts and the full bulges span before n<2. |
| `ACT-GEOMETRY-066` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:615-626` | Item 13 | Finite Straight and finite short-chord Degenerate keep chord midpoint, chord length and area 0. Invalid NaN Inf overflowing chord or Arc overflow returns quiet_NaN. Non-finite check stays first. BulgeKind stays Straight Arc Degenerate. Ring scans all finite pts and the full bulges span before n<2. |
| `ACT-GEOMETRY-067` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:615-626` | Item 14 | Finite Straight and finite short-chord Degenerate keep chord midpoint, chord length and area 0. Invalid NaN Inf overflowing chord or Arc overflow returns quiet_NaN. Non-finite check stays first. BulgeKind stays Straight Arc Degenerate. Ring scans all finite pts and the full bulges span before n<2. |
| `ACT-GEOMETRY-075` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:615-626` | Item 20 | Finite Straight and finite short-chord Degenerate keep chord midpoint, chord length and area 0. Invalid NaN Inf overflowing chord or Arc overflow returns quiet_NaN. Non-finite check stays first. BulgeKind stays Straight Arc Degenerate. Ring scans all finite pts and the full bulges span before n<2. |

## Batch Verdict Item Texts

### Item 9 - bulge_segment_area returns the finite sentinel 0 on NaN or Inf input (DEFECT; ACT-GEOMETRY-062)

**Verdict:** DEFECT

**Difference:** clear_defect. undocumented contract. The header states 0 when the segment has no arc and does not name NaN or Inf (nscad/include/nscad/geometry.hpp:574-576). GEOS documents the enclosed arc-chord area (research.md:291-292, https://libgeos.org/doxygen/classgeos_1_1geom_1_1CircularArc.html). On a NaN point the midpoint and the length of the same input are NaN, while the area is 0. On a NaN or Inf bulge the area is 0 while kind is Degenerate.

**Criteria:**

- Mathematical correctness: NaN p1.x returns area 0 with mid_x nan and length nan. NaN p1.y, Inf p1, NaN p2 and Inf p2 all return area 0. NaN bulge returns area 0 with val_finite=1. +Inf and -Inf bulge return area 0.
- Numerical stability and determinism: identical at -O0 and -O2.
- 2D CAD scale: a poisoned coordinate still yields a legal area 0.
- Kernel simplicity: quiet NaN on non-finite input aligns F07 with F05 and F06 on the same point drives.
- Kernel Design Tree consistency: Tree-2.2, Tree-3.1 and LES-INTERNAL-002 are contradicted.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, contradicted). EV:SOURCE Tree-3.1 (non-pending, contradicted).

**Evidence:** EV:CELL F07.p1.C1 evidence/vf_gba_w1 EV:CELL F07.p1.C2 evidence/vf_gba_w1 EV:CELL F07.p2.C1 evidence/vf_gba_w1 EV:CELL F07.p2.C2 evidence/vf_gba_w1 EV:CELL F07.bulge.C1 evidence/vf_gba_w1 EV:CELL F07.bulge.C2 evidence/vf_gba_w1 EV:MEASURED evidence/vf_gba_w1-O0.txt:17-22 EV:MEASURED evidence/vf_gba_w1-O2.txt:17-22 EV:MEASURED evidence/vf_gba_sign-O0.txt:14 EV:MEASURED evidence/vf_gba_sign-O2.txt:14 EV:SOURCE nscad/include/nscad/geometry.hpp:574-576 EV:SOURCE nscad/src/geometry/Geometry.cpp:564-567 EV:SOURCE LES-INTERNAL-002 EV:SOURCE Tree-2.2 EV:SOURCE Tree-3.1

**Sources:** internal.md:37-44, internal.md:60, internal.md:69; passes/probe-matrix/b5/cells.md:7-22; passes/siblings/report.md:39; passes/copy-sweep/report.md:27; verify.md:34, verify.md:44, verify.md:54 (all VERIFIED); research.md:291-292, research.md:475-482.

### Item 10 - bulge_segment_area returns 0 when a DBL_MAX or 1e300 input overflows the arc (DEFECT; ACT-GEOMETRY-063)

**Verdict:** DEFECT

**Difference:** clear_defect. undocumented contract. The header states 0 when the segment has no arc (nscad/include/nscad/geometry.hpp:574-576). On a 1e300 bulge, kind is Arc (huge_kind=1) and the area is 0. Open CASCADE treats abs(R) > 1e100 as infinite (research.md:442-443, https://occt3d.com/dev/doc/refman/html/class_precision.html). Clipper2 reports a range error and returns an empty path (research.md:356-360). LES-GEOMETRY-008 requires quiet NaN when a computed length is non-finite, rather than the short-vector sentinel. The header of bulge_arc documents overflow as a failed conversion; F07 then publishes the finite sentinel 0. Tree-2.2 forbids that sentinel, so the header fallback is not a design choice grounded in Tree-2.2.

**Criteria:**

- Mathematical correctness: DBL_MAX p1.x returns area 0 while the length of the same input is +Inf and the midpoint x is 8.9884656743115785e+307. DBL_MAX p2, DBL_MAX bulge and 1e300 bulge all return area 0. huge_kind=1 shows the 1e300 bulge is still classified Arc.
- Numerical stability and determinism: identical at -O0 and -O2. The three fallback siblings disagree on the DBL_MAX endpoint: midpoint finite, length +Inf, area 0.
- 2D CAD scale: DBL_MAX and 1e300 sit outside the 1e8 m envelope. The envelope chord (-1e8,0)-(1e8,0) with bulge 1 still returns the finite area 15707963267948966. The overflow path is the one LES-GEOMETRY-008 names.
- Kernel simplicity: quiet NaN on overflow matches the explicit failure of bulge_arc.
- Kernel Design Tree consistency: Tree-2.2, Tree-3.1 and LES-GEOMETRY-008 are contradicted.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, contradicted). EV:SOURCE Tree-3.1 (non-pending, contradicted).

**Evidence:** EV:CELL F07.p1.C5 evidence/vf_gba_w1 EV:CELL F07.p2.C5 evidence/vf_gba_w1 EV:CELL F07.bulge.C5 evidence/vf_gba_w1 EV:CELL F07.C10 evidence/vf_gba_w1 EV:MEASURED evidence/vf_gba_w1-O0.txt:23-26 EV:MEASURED evidence/vf_gba_w1-O2.txt:23-26 EV:MEASURED evidence/vf_gba_sign-O0.txt:14 EV:MEASURED evidence/vf_gba_sign-O2.txt:14 EV:SOURCE nscad/include/nscad/geometry.hpp:564-568 EV:SOURCE nscad/include/nscad/geometry.hpp:574-576 EV:SOURCE nscad/src/geometry/Geometry.cpp:564-567 EV:SOURCE LES-GEOMETRY-008 EV:SOURCE LES-INTERNAL-002 EV:SOURCE Tree-2.2 EV:SOURCE Tree-3.1

**Sources:** internal.md:39, internal.md:42, internal.md:45-46, internal.md:60; passes/probe-matrix/b5/cells.md:11, passes/probe-matrix/b5/cells.md:18, passes/probe-matrix/b5/cells.md:25, passes/probe-matrix/b5/cells.md:30; verify.md:35, verify.md:70-72 (VERIFIED); research.md:356-360, https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h; research.md:442-443, https://occt3d.com/dev/doc/refman/html/class_precision.html.

### Item 11 - bulge_ring_signed_area absorbs a NaN or Inf bulge as a zero segment (DEFECT; ACT-GEOMETRY-064)

**Verdict:** DEFECT

**Difference:** clear_defect. undocumented contract. The header states that a missing bulge reads as 0 and does not name a non-finite bulge (nscad/include/nscad/geometry.hpp:578-581). A NaN, +Inf or -Inf bulge in the two-point ring is absorbed as segment area 0, so the ring stays at the one-semicircle value 1.5707963267948966. A NaN first bulge on the unit square returns 4, equal to the zero-bulge ring. Clipper2 returns 0 for a short polygon (research.md:317-318, https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h); that rule does not license absorbing a poisoned bulge as a straight segment.

**Criteria:**

- Mathematical correctness: two-point ring with bulges (nan,1) or (1,nan) returns 1.5707963267948966. The same holds for +Inf and -Inf in either slot. Unit square with a NaN first bulge returns 4, equal to the zero-bulge ring.
- Numerical stability and determinism: identical at -O0 and -O2.
- 2D CAD scale: a poisoned bulge on an otherwise finite ring still yields a legal area.
- Kernel simplicity: scanning each used bulge for finiteness before adding the segment area is one gate.
- Kernel Design Tree consistency: Tree-2.1 requires shoelace area to reject non-finite input. Tree-2.2 forbids the silent zero. Both are contradicted.

**Tree:** EV:SOURCE Tree-2.1 (non-pending, contradicted). EV:SOURCE Tree-2.2 (non-pending, contradicted).

**Evidence:** EV:CELL F08.bulges.C1 evidence/vf_gba_w1 EV:CELL F08.bulges.C2 evidence/vf_gba_w1 EV:MEASURED evidence/vf_gba_w1-O0.txt:28-30 EV:MEASURED evidence/vf_gba_w1-O2.txt:28-30 EV:MEASURED evidence/vf_gba_w1-O0.txt:33 EV:MEASURED evidence/vf_gba_w1-O2.txt:33 EV:SOURCE nscad/include/nscad/geometry.hpp:578-581 EV:SOURCE nscad/src/geometry/Geometry.cpp:587-596 EV:SOURCE LES-INTERNAL-002 EV:SOURCE Tree-2.1 EV:SOURCE Tree-2.2

**Sources:** internal.md:48-49, internal.md:61, internal.md:67; passes/probe-matrix/b5/cells.md:41-42; passes/siblings/report.md:40; passes/copy-sweep/report.md:26; verify.md:37, verify.md:46, verify.md:55 (all VERIFIED); research.md:317-318, research.md:475-482. F08.bulges.C5 is Item 20.

### Item 12 - a one-point NaN span returns ring area 0 while signed_area returns NaN (DEFECT; ACT-GEOMETRY-065)

**Verdict:** DEFECT

**Difference:** clear_defect. undocumented contract. Geometry::signed_area documents quiet NaN for any NaN or Inf vertex, including a span shorter than 3 (nscad/include/nscad/geometry.hpp:527-530). bulge_ring_signed_area returns 0 when n < 2 before that scan (nscad/src/geometry/Geometry.cpp:589-591). LES-GEOMETRY-018 requires the stricter NaN rule to be documented when two signed-area entry points differ. The ring header states neither the n < 2 return nor the non-finite rule. Clipper2 returns 0 for a path with fewer than three points (research.md:317-318, https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h).

**Criteria:**

- Mathematical correctness: one-point NaN span returns ring 0 while signed_area returns nan. Two-point NaN span returns nan on both functions.
- Numerical stability and determinism: identical at -O0 and -O2.
- 2D CAD scale: the short-span gate fires before any coordinate magnitude test.
- Kernel simplicity: scanning vertices with finite_pt before the n < 2 return aligns F08 with signed_area.
- Kernel Design Tree consistency: Tree-2.1 names shoelace area among the gates that reject non-finite input. Tree-4.1.3 records the signed_area NaN contract. Both are contradicted on the one-point NaN span.

**Tree:** EV:SOURCE Tree-2.1 (non-pending, contradicted). EV:SOURCE Tree-4.1.3 (non-pending, contradicted).

**Evidence:** EV:MEASURED evidence/vf_gba_w1-O0.txt:34-35 EV:MEASURED evidence/vf_gba_w1-O2.txt:34-35 EV:SOURCE nscad/include/nscad/geometry.hpp:527-530 EV:SOURCE nscad/include/nscad/geometry.hpp:578-581 EV:SOURCE nscad/src/geometry/Geometry.cpp:276-284 EV:SOURCE nscad/src/geometry/Geometry.cpp:587-593 EV:SOURCE LES-GEOMETRY-018 EV:SOURCE Tree-2.1 EV:SOURCE Tree-4.1.3

**Sources:** internal.md:62; passes/siblings/report.md:41; passes/lessons/report.md:26; verify.md:47 (VERIFIED); research.md:317-318.

### Item 13 - bulge_ring_signed_area ignores an excess NaN or Inf bulge past the vertex count (DEFECT; ACT-GEOMETRY-066)

**Verdict:** DEFECT

**Difference:** clear_defect. undocumented contract. The header states that bulges is empty or has one value per point and that a missing value reads as 0; it does not state the excess-span rule (nscad/include/nscad/geometry.hpp:578-581). LES-GEOMETRY-017 requires a span-validated API to scan the whole span. An excess NaN, +Inf or -Inf bulge past two vertices leaves the ring at 3.1415926535897931. An excess NaN after four square points and four finite bulges leaves 5.5707963267948966.

**Criteria:**

- Mathematical correctness: base_n=2 base_out=3.1415926535897931; over_nan, over_pinf and over_ninf keep that same value. Square semicircle ring with an excess NaN stays 5.5707963267948966.
- Numerical stability and determinism: identical at -O0 and -O2.
- 2D CAD scale: the ignored entry is a count error, independent of the envelope.
- Kernel simplicity: looping the full bulges span is the same rule already used by offset_polygon_variable.
- Kernel Design Tree consistency: LES-GEOMETRY-017 and Tree-2.1 are contradicted. The loop stops at i < n && i < bulges.size().

**Tree:** EV:SOURCE Tree-2.1 (non-pending, contradicted).

**Evidence:** EV:CELL F08.C11 evidence/vf_gba_w1 EV:MEASURED evidence/vf_gba_w1-O0.txt:31 EV:MEASURED evidence/vf_gba_w1-O2.txt:31 EV:MEASURED evidence/vf_gba_w1-O0.txt:33 EV:MEASURED evidence/vf_gba_w1-O2.txt:33 EV:PROPERTY evidence/vf_gba_ref-O0.txt:17 EV:PROPERTY evidence/vf_gba_ref-O2.txt:17 EV:SOURCE nscad/include/nscad/geometry.hpp:578-581 EV:SOURCE nscad/src/geometry/Geometry.cpp:594-596 EV:SOURCE LES-GEOMETRY-017 EV:SOURCE Tree-2.1

**Sources:** internal.md:51, internal.md:63, internal.md:68; passes/probe-matrix/b5/cells.md:51; passes/siblings/report.md:42; passes/copy-sweep/report.md:26; passes/lessons/report.md:25; verify.md:38, verify.md:48, verify.md:56 (all VERIFIED); research.md:475-482. No researched system documents an excess-bulge rule for a mixed ring.

### Item 14 - a two-point ring with a DBL_MAX vertex returns 0 (DEFECT; ACT-GEOMETRY-067)

**Verdict:** DEFECT

**Difference:** clear_defect. undocumented contract. The header states the signed ring area and does not name overflow (nscad/include/nscad/geometry.hpp:578-581). The two-point ring with bulges (1,1) and a DBL_MAX second vertex returns 0. The envelope two-point ring (-1e8,0)-(1e8,0) with the same bulges returns 31415926535897932. LES-GEOMETRY-008 and Tree-2.2 require an explicit non-finite failure when a computed quantity overflows, rather than the finite sentinel 0. Open CASCADE treats abs(R) > 1e100 as infinite (research.md:442-443, https://occt3d.com/dev/doc/refman/html/class_precision.html).

**Criteria:**

- Mathematical correctness: dmax_out=0 on F08.pts.C5. The same cell at MAX_COORDINATE returns 31415926535897932.
- Numerical stability and determinism: identical at -O0 and -O2.
- 2D CAD scale: MAX_COORDINATE stays finite; DBL_MAX collapses to 0.
- Kernel simplicity: returning quiet NaN when signed_area or a segment area is non-finite is one check after the accumulation.
- Kernel Design Tree consistency: Tree-2.2 and LES-GEOMETRY-008 are contradicted.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, contradicted).

**Evidence:** EV:CELL F08.pts.C5 evidence/vf_gba_w1 EV:MEASURED evidence/vf_gba_w1-O0.txt:27 EV:MEASURED evidence/vf_gba_w1-O2.txt:27 EV:SOURCE nscad/include/nscad/geometry.hpp:578-581 EV:SOURCE nscad/src/geometry/Geometry.cpp:587-596 EV:SOURCE LES-GEOMETRY-008 EV:SOURCE Tree-2.2

**Sources:** internal.md:47; passes/probe-matrix/b5/cells.md:38; verify.md:36 (VERIFIED); research.md:442-443, https://occt3d.com/dev/doc/refman/html/class_precision.html.

### Item 20 - a two-point ring absorbs a DBL_MAX bulge as a zero segment (DEFECT; ACT-GEOMETRY-075)

**Verdict:** DEFECT

**Difference:** clear_defect. undocumented contract. The header states that a missing bulge reads as 0 and does not name overflow (nscad/include/nscad/geometry.hpp:578-581). On the two-point ring (0,0)-(2,0) with bulges (DBL_MAX, 1), the ring stays at the one-semicircle value 1.5707963267948966. The same ring with a MAX_COORDINATE first bulge returns 7853981633974485. Open CASCADE treats abs(R) > 1e100 as infinite (research.md:442-443, https://occt3d.com/dev/doc/refman/html/class_precision.html). Clipper2 reports a range error and returns an empty path (research.md:356-360, https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h). LES-GEOMETRY-008 and Tree-2.2 require an explicit non-finite failure when a computed quantity overflows, rather than absorbing the overflow as a finite zero segment.

**Criteria:**

- Mathematical correctness: F08.bulges.C5 dmax_out=1.5707963267948966. The same cell at MAX_COORDINATE returns 7853981633974485.
- Numerical stability and determinism: identical at -O0 and -O2.
- 2D CAD scale: MAX_COORDINATE on the bulge stays finite; DBL_MAX collapses the first segment to the zero-area fallback and leaves a legal ring area.
- Kernel simplicity: returning quiet NaN when a used bulge overflows the arc matches the explicit failure of bulge_arc.
- Kernel Design Tree consistency: Tree-2.2 and LES-GEOMETRY-008 are contradicted. The header fallback of 0 when the segment has no arc does not license a finite ring result after overflow.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, contradicted).

**Evidence:** EV:CELL F08.bulges.C5 evidence/vf_gba_w1 EV:MEASURED evidence/vf_gba_w1-O0.txt:30 EV:MEASURED evidence/vf_gba_w1-O2.txt:30 EV:SOURCE nscad/include/nscad/geometry.hpp:578-581 EV:SOURCE nscad/src/geometry/Geometry.cpp:587-596 EV:SOURCE LES-GEOMETRY-008 EV:SOURCE LES-INTERNAL-002 EV:SOURCE Tree-2.2

**Sources:** internal.md:50; passes/probe-matrix/b5/cells.md:45; verify.md:37 (VERIFIED F08.bulges.C5); research.md:356-360, research.md:442-443.


## Later Batches (APPROVED, not deferred)

- (none)

## Existing OPEN Rows in This Unit

- `ACT-GEOMETRY-068` (`DEFECT`) `nscad/src/edit/Grip.cpp:47-48`
- `ACT-GEOMETRY-069` (`DEFECT`) `nscad/src/snap/SnapEngine.cpp:295-296`
- `ACT-GEOMETRY-071` (`DEFECT`) `nscad/src/geometry/Entity.cpp:36-42`

## Changed Functions (this batch only)

- `nscad::kernel::bulge_segment_area` @ `nscad/src/geometry/Geometry.cpp:592-613` `double (const Point2D &, const Point2D &, double) noexcept`
- `nscad::kernel::bulge_ring_signed_area` @ `nscad/src/geometry/Geometry.cpp:615-626` `double (std::span<const Point2D>, std::span<const double>) noexcept`

## Undocumented Contracts

### Required (batch items - Q2 must carry DOCUMENT or CHANGE)

- `ACT-GEOMETRY-062` -> Item 9 (DEFECT): bulge_segment_area returns the finite sentinel 0 on NaN or Inf input
- `ACT-GEOMETRY-063` -> Item 10 (DEFECT): bulge_segment_area returns 0 when a DBL_MAX or 1e300 input overflows the arc
- `ACT-GEOMETRY-064` -> Item 11 (DEFECT): bulge_ring_signed_area absorbs a NaN or Inf bulge as a zero segment
- `ACT-GEOMETRY-065` -> Item 12 (DEFECT): a one-point NaN span returns ring area 0 while signed_area returns NaN
- `ACT-GEOMETRY-066` -> Item 13 (DEFECT): bulge_ring_signed_area ignores an excess NaN or Inf bulge past the vertex count
- `ACT-GEOMETRY-067` -> Item 14 (DEFECT): a two-point ring with a DBL_MAX vertex returns 0
- `ACT-GEOMETRY-075` -> Item 20 (DEFECT): a two-point ring absorbs a DBL_MAX bulge as a zero segment

### Related CORRECT items (informational)

- (none)

## Coverage List 1: Callers (Q1 required)

- `nscad::kernel::bulge_segment_area`: direct_callers=1, affected_modules=1, transitive_blast_radius=1, callees=2
  - direct caller: `nscad::kernel::bulge_ring_signed_area` (short: `bulge_ring_signed_area`) @ `nscad/src/geometry/Geometry.cpp:615` (call sites: `nscad/src/geometry/Geometry.cpp:623`)
- `nscad::kernel::bulge_ring_signed_area`: direct_callers=0, affected_modules=0, transitive_blast_radius=0, callees=2

Source/include caller files (direct + call sites): 2 files, 3 call sites (full list in `plan-prep.json`)
- `nscad/include/nscad/geometry.hpp`
- `nscad/src/geometry/Geometry.cpp`

## Coverage List 2: Existing Tests (Q3 required, always on)

Test files: 3
- `nscad/tests/geometry/bulge.cpp` (direct AST test)
- `nscad/tests/geometry/bulge_arc_math.cpp` (direct AST test)
- `nscad/tests/refint/hatch.cpp` (direct AST test)

Test call sites: 18 (full list in `plan-prep.json`)

## Coverage List 3: Policy Constants (count summary ONLY)

| Constant | Tolerance Refs (`src+include`) | Test Grep Hits | Command |
|---|---:|---:|---|
| `MAX_COORDINATE` | 19 | 40 | `python3 scripts/query_index.py --tolerance MAX_COORDINATE` |

## Selected Lessons (5 + 5 partition)

### Sweep Lessons
- `LES-GEOMETRY-008` (`API_CONTRACT`): Point2D normalized returns {NaN,NaN} when length is non-finite
  - **Anti-Pattern:** When `length_sq` overflow made `length()` `+Inf`, `normalized()` divided by `Inf` and returned `{+0,+0}`, conflating component overflow with the `{+0,+0}` short-vector sentinel from `policy::is_zero` (see LES-POLICY-004).
  - **Verified Rule:** After `length()` is computed, if `!std::isfinite(len)` return `{quiet_NaN, quiet_NaN}` before `policy::is_zero(len)`. `{+0,+0}` remains only for finite length inside the `is_zero` branch. In-envelope vectors are unchanged because their length stays finite below overflow.
  - **Principle:** A normalize or divide-by-length result tells overflow (non-finite length) apart from a short vector: overflow returns quiet NaN, not the short-vector sentinel.
  - **Sweep:** Search: `python3 scripts/query_index.py --callers normalized`; `grep -rnE '/ *(len|length)( |;|\))' nscad/src nscad/include`. Each division by a computed length needs `std::isfinite(len)` before the `is_zero` test.
  - **Command:** `grep -En '/ *(len|length)( |;|\))' nscad/src nscad/include nscad/tests`
  - **Applies To:** a divide by a computed length where the length can overflow to infinity before the short-vector test
- `LES-GEOMETRY-017` (`API_CONTRACT`): Variable polygon offset scans every inset in the span
  - **Anti-Pattern:** `offset_polygon_variable` validated only the first `n` inset distances, so an excess NaN past the vertex count still returned a four-vertex offset (`ov_nan_n=4` with a fifth NaN inset in the probe matrix).
  - **Verified Rule:** Reject with an empty result when any entry in `edge_insets` is non-finite, including entries past the vertex count, before calling `offset_edges`. Document the full-span rule on `geometry.hpp`.
  - **Principle:** A span-validated API must scan the entire span for non-finite scalars, not only the prefix used by the core algorithm.
  - **Sweep:** Search: `grep -rn 'offset_polygon_variable\|offset_edges\|edge_insets' nscad/src nscad/include`. Each variable-offset entry point must loop all span elements for finiteness.
  - **Command:** `grep -En 'offset_polygon_variable|offset_edges|edge_insets' nscad/src nscad/include nscad/tests`
  - **Applies To:** a function taking `std::span<const double>` distances that may be longer than the immediate vertex count
- `LES-INTERNAL-002` (`API_CONTRACT`): Misuse paths return quiet_NaN, not arbitrary finite sentinels
  - **Anti-Pattern:** Returning `4.0` on empty `BigInt` denominator or silently using `ANGLE_ABS` when `arc_angle_tol` receives a negative, NaN, or infinite radius hides caller bugs and poisons downstream geometry.
  - **Verified Rule:** `div_term_to_double` asserts `!den.mag.limbs.empty()` in debug and returns `quiet_NaN` on empty denominator in all builds. `arc_angle_tol` keeps signed zero as `+Inf` radius semantics but returns `quiet_NaN` when `r` is not a positive finite radius.
  - **Principle:** Misuse and out-of-domain paths return quiet NaN or a fail-closed result, never an arbitrary finite sentinel.
  - **Sweep:** Search: `grep -rn 'quiet_NaN' nscad/src nscad/include`; `grep -rn 'assert(' nscad/src/internal`. In every function with a documented precondition, check that no branch returns a finite fallback constant.
  - **Command:** `grep -En quiet_NaN nscad/src nscad/include nscad/tests`
  - **Command:** `grep -En 'assert\(' nscad/src nscad/include nscad/tests`
  - **Applies To:** a function that returns a finite fallback constant (for example `4.0` or `ANGLE_ABS`) on empty, negative, NaN or infinite input

### Reference-Only Lessons (no verdict table rows)
- `LES-GEOMETRY-018` (`API_CONTRACT`): Geometry signed_area documents NaN for non-finite vertices
  - **Anti-Pattern:** `Geometry::signed_area` returned NaN on non-finite vertices without a documented contract while `Polygon2D::signed_area` documents `0` for degenerate rings; callers could not rely on one rule.
  - **Verified Rule:** Scan every vertex with `finite_pt` first; any NaN or Inf coordinate returns quiet NaN (including spans shorter than three). A finite span with fewer than three vertices still returns `0`. Document both rules on `geometry.hpp`; leave `Polygon2D::signed_area` unchanged.
  - **Principle:** When two signed-area entry points differ on non-finite input, document the stricter rule explicitly instead of leaving it implicit.
  - **Applies To:** a free-function shoelace signed-area on a point span distinct from a polygon class method

## Coverage List 4: Verdict Hits (helpers + sweep lessons)

- **Total unique `(file, line)` verdict hits:** 204 (full list in `plan-prep.json`)
- **Multi-source merged locations:** 0

| Source | Unique Hits |
|---|---:|
| `LES-GEOMETRY-008` | 9 |
| `LES-GEOMETRY-017` | 36 |
| `LES-INTERNAL-002` | 156 |
| `changed-fn:nscad::kernel::bulge_ring_signed_area` | 1 |
| `changed-fn:nscad::kernel::bulge_segment_area` | 2 |

### Compact Verdict Hit List

| File:Line | Unit (Status) | Open ACTs | Sources | Snippet |
|---|---|---|---|---|
| `nscad/include/nscad/entities.hpp:179` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(std::variant_size_v<Payload> == 11);` |
| `nscad/include/nscad/entities.hpp:180` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(std::is_same_v<std::variant_alternative_t<0, Payload>, LineData>);` |
| `nscad/include/nscad/entities.hpp:181` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(std::is_same_v<std::variant_alternative_t<1, Payload>, PolylineData>);` |
| `nscad/include/nscad/entities.hpp:182` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(std::is_same_v<std::variant_alternative_t<2, Payload>, ArcData>);` |
| `nscad/include/nscad/entities.hpp:183` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(std::is_same_v<std::variant_alternative_t<3, Payload>, CircleData>);` |
| `nscad/include/nscad/entities.hpp:184` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(std::is_same_v<std::variant_alternative_t<4, Payload>, TextData>);` |
| `nscad/include/nscad/entities.hpp:185` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(std::is_same_v<std::variant_alternative_t<5, Payload>, DimensionData>);` |
| `nscad/include/nscad/entities.hpp:186` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(std::is_same_v<std::variant_alternative_t<6, Payload>, EllipseData>);` |
| `nscad/include/nscad/entities.hpp:187` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(std::is_same_v<std::variant_alternative_t<7, Payload>, InsertData>);` |
| `nscad/include/nscad/entities.hpp:188` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(std::is_same_v<std::variant_alternative_t<8, Payload>, HatchKernel>);` |
| `nscad/include/nscad/entities.hpp:189` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(std::is_same_v<std::variant_alternative_t<9, Payload>, LeaderData>);` |
| `nscad/include/nscad/entities.hpp:190` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(std::is_same_v<std::variant_alternative_t<10, Payload>, MTextData>);` |
| `nscad/include/nscad/entities.hpp:191` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(static_cast<std::size_t>(EntityType::Line) == 0);` |
| `nscad/include/nscad/entities.hpp:192` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(static_cast<std::size_t>(EntityType::Polyline) == 1);` |
| `nscad/include/nscad/entities.hpp:193` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(static_cast<std::size_t>(EntityType::Arc) == 2);` |
| `nscad/include/nscad/entities.hpp:194` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(static_cast<std::size_t>(EntityType::Circle) == 3);` |
| `nscad/include/nscad/entities.hpp:195` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(static_cast<std::size_t>(EntityType::Text) == 4);` |
| `nscad/include/nscad/entities.hpp:196` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(static_cast<std::size_t>(EntityType::Dimension) == 5);` |
| `nscad/include/nscad/entities.hpp:197` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(static_cast<std::size_t>(EntityType::Ellipse) == 6);` |
| `nscad/include/nscad/entities.hpp:198` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(static_cast<std::size_t>(EntityType::Insert) == 7);` |
| `nscad/include/nscad/entities.hpp:199` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(static_cast<std::size_t>(EntityType::Hatch) == 8);` |
| `nscad/include/nscad/entities.hpp:200` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(static_cast<std::size_t>(EntityType::Leader) == 9);` |
| `nscad/include/nscad/entities.hpp:201` | entities-semantic (PENDING) | - | LES-INTERNAL-002 | `static_assert(static_cast<std::size_t>(EntityType::MText) == 10);` |
| `nscad/include/nscad/geometry.hpp:535` | geometry-primitives (AUDITED (0730f1e)) | - | LES-GEOMETRY-017 | `[[nodiscard]] static std::vector<Point2D> offset_polygon_variable(` |
| `nscad/include/nscad/geometry.hpp:537` | geometry-primitives (AUDITED (0730f1e)) | - | LES-GEOMETRY-017 | `std::span<const double> edge_insets) noexcept;` |
| `nscad/include/nscad/geometry.hpp:584` | geometry-primitives (AUDITED (0730f1e)) | - | changed-fn:nscad::kernel::bulge_segment_area | `[[nodiscard]] static double bulge_segment_area(const Point2D& p1, const Point2D& p2, double bulge) noexcept;` |
| `nscad/include/nscad/geometry.hpp:588` | geometry-primitives (AUDITED (0730f1e)) | - | changed-fn:nscad::kernel::bulge_ring_signed_area | `[[nodiscard]] static double bulge_ring_signed_area(std::span<const Point2D> pts,` |
| `nscad/include/nscad/policy.hpp:181` | policy (AUDITED (c1d496b)) | ACT-POLICY-004 | LES-INTERNAL-002 | `static_assert(MAX_SIZE_FROM_DOUBLE >= 0.0 && MAX_SIZE_FROM_DOUBLE <= MAX_SAFE_INTEGRAL,` |
| `nscad/include/nscad/policy.hpp:183` | policy (AUDITED (c1d496b)) | ACT-POLICY-004 | LES-INTERNAL-002 | `static_assert(static_cast<std::uint64_t>(MAX_SIZE_FROM_DOUBLE) <= static_cast<std::uint64_t>(SIZE_MAX),` |
| `nscad/include/nscad/polygon_offset.hpp:59` | polygon-offset (PENDING) | - | LES-GEOMETRY-017 | `[[nodiscard]] Polygon2D offset_edges(const Polygon2D& polygon, std::span<const double> distances, double miter_limit ...` |
| `nscad/src/geometry/Entity.cpp:261` | entity-bounds (PENDING) | ACT-GEOMETRY-039, ACT-GEOMETRY-054, ACT-GEOMETRY-071 | LES-GEOMETRY-008 | `const Point2D u = delta / len;` |
| `nscad/src/geometry/Geometry.cpp:103` | ga-distance-intersect (AUDITED (0a2ff18)) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:127` | ga-distance-intersect (AUDITED (0a2ff18)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:279` | ga-angle-clip-offset (AUDITED (5fbfe27)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:300` | ga-angle-clip-offset (AUDITED (5fbfe27)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:307` | ga-angle-clip-offset (AUDITED (5fbfe27)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:432` | ga-angle-clip-offset (AUDITED (5fbfe27)) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:438` | ga-angle-clip-offset (AUDITED (5fbfe27)) | - | LES-GEOMETRY-008 | `const Point2D u = v / len;` |
| `nscad/src/geometry/Geometry.cpp:442` | ga-angle-clip-offset (AUDITED (5fbfe27)) | - | LES-GEOMETRY-017 | `std::vector<Point2D> Geometry::offset_polygon_variable(` |
| `nscad/src/geometry/Geometry.cpp:444` | ga-angle-clip-offset (AUDITED (5fbfe27)) | - | LES-GEOMETRY-017 | `std::span<const double> edge_insets) noexcept {` |
| `nscad/src/geometry/Geometry.cpp:446` | ga-angle-clip-offset (AUDITED (5fbfe27)) | - | LES-GEOMETRY-017 | `if (n < 3 \|\| edge_insets.size() < n) {` |
| `nscad/src/geometry/Geometry.cpp:450` | ga-angle-clip-offset (AUDITED (5fbfe27)) | - | LES-GEOMETRY-017 | `for (const double inset : edge_insets) {` |
| `nscad/src/geometry/Geometry.cpp:461` | ga-angle-clip-offset (AUDITED (5fbfe27)) | - | LES-GEOMETRY-017 | `Polygon2D result = offset_edges(poly, edge_insets);` |
| `nscad/src/geometry/Geometry.cpp:551` | ga-bulge-arc (PENDING) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:563` | ga-bulge-arc (PENDING) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:568` | ga-bulge-arc (PENDING) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:577` | ga-bulge-arc (PENDING) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:587` | ga-bulge-arc (PENDING) | ACT-GEOMETRY-072 | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Geometry.cpp:623` | ga-bulge-arc (PENDING) | ACT-GEOMETRY-070, ACT-GEOMETRY-072 | changed-fn:nscad::kernel::bulge_segment_area | `area += bulge_segment_area(pts[i], pts[(i + 1) % n], bulges[i]);` |
| `nscad/src/geometry/Point.cpp:26` | geometry-primitives (AUDITED (0730f1e)) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/geometry/Transform2D.cpp:79` | transform2d (AUDITED (3a57002)) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/internal/exact_crossing.hpp:243` | exact-predicates (AUDITED (e84897a)) | - | LES-INTERNAL-002 | `assert(!den.mag.limbs.empty());` |
| `nscad/src/internal/exact_crossing.hpp:245` | exact-predicates (AUDITED (e84897a)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/internal/exact_orient.hpp:72` | exact-predicates (AUDITED (e84897a)) | - | LES-INTERNAL-002 | `assert(exact_range_ok(a) && exact_range_ok(b) && exact_range_ok(c));` |
| `nscad/src/internal/json_dom.hpp:194` | json-dom (PENDING) | - | LES-INTERNAL-002 | `static_assert(std::is_integral_v<T> && std::is_integral_v<U>, "integer types required");` |
| `nscad/src/internal/json_dom.hpp:195` | json-dom (PENDING) | - | LES-INTERNAL-002 | `static_assert(sizeof(T) <= sizeof(U), "narrowing conversion only");` |
| `nscad/src/internal/loop_width.hpp:35` | offset-rings (PENDING) | ACT-GEOMETRY-055 | LES-GEOMETRY-008 | `const double dist = std::abs((p - a).cross(dir)) / len;` |
| `nscad/src/internal/tolerance.hpp:53` | exact-predicates (AUDITED (e84897a)) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/src/polygon/OffsetRingsCheck.cpp:87` | offset-rings (PENDING) | ACT-GEOMETRY-056 | LES-GEOMETRY-008 | `return num / len * (1.0 - kSlack);` |
| `nscad/src/polygon/PolygonOffset.cpp:171` | polygon-offset (PENDING) | - | LES-GEOMETRY-008 | `const Point2D u = delta / len;` |
| `nscad/src/polygon/PolygonOffset.cpp:254` | polygon-offset (PENDING) | ACT-GEOMETRY-057 | LES-GEOMETRY-008 | `const Point2D tangent = edge / len;` |
| `nscad/src/polygon/PolygonOffset.cpp:947` | polygon-offset (PENDING) | ACT-GEOMETRY-059 | LES-GEOMETRY-017 | `return offset_edges(polygon, dists, miter_limit);` |
| `nscad/src/polygon/PolygonOffset.cpp:950` | polygon-offset (PENDING) | ACT-GEOMETRY-059 | LES-GEOMETRY-017 | `Polygon2D offset_edges(const Polygon2D& polygon, std::span<const double> distances, double miter_limit) {` |
| `nscad/src/text/Leader.cpp:34` | text-leader-mtext (PENDING) | ACT-GEOMETRY-058 | LES-GEOMETRY-008 | `const Point2D u = delta / len;` |
| `nscad/tests/atomicity/constraint_solve_all_or_nothing.cpp:16` | tests (TEST) | - | LES-INTERNAL-002 | `return std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/atomicity/edit_guards_stretch_grip.cpp:224` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/atomicity/journal_before_mutate.cpp:20` | tests (TEST) | - | LES-INTERNAL-002 | `constexpr double NaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/atomicity/measure_chain_all_or_nothing.cpp:13` | tests (TEST) | - | LES-INTERNAL-002 | `const double NaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/atomicity/register_entity_ids.cpp:37` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/boolean/near_collinear_contract.cpp:367` | tests (TEST) | - | LES-GEOMETRY-008 | `return std::abs((point - origin).cross(dir)) / len;` |
| `nscad/tests/edit/edit_fillet.cpp:67` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_EQ(db.chamfer_lines(line, circle, std::numeric_limits<double>::quiet_NaN(), 1.0), std::uint64_t{0});` |
| `nscad/tests/edit/edit_offset.cpp:305` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_TRUE(db.offset_entity(line, std::numeric_limits<double>::quiet_NaN()).empty());` |
| `nscad/tests/edit/edit_offset.cpp:313` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_FALSE(db.trim_entity(line, {other}, {std::numeric_limits<double>::quiet_NaN(), 0.0}));` |
| `nscad/tests/edit/edit_trim.cpp:192` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_FALSE(db.extend_entity(line, {}, {std::numeric_limits<double>::quiet_NaN(), 0.0}));` |
| `nscad/tests/edit/edit_trim.cpp:234` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/attribute_explode_metrics.cpp:124` | tests (TEST) | - | LES-INTERNAL-002 | `nan_def.text_height = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/boolean_basics.cpp:140` | tests (TEST) | - | LES-INTERNAL-002 | `{10.0, std::numeric_limits<double>::quiet_NaN()},` |
| `nscad/tests/geometry/bulge.cpp:297` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/bulge.cpp:326` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/bulge_arc_math.cpp:324` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/bulge_arc_math.cpp:511` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/bulge_polyline_shapes.cpp:213` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/concave_ortho_offset.cpp:123` | tests (TEST) | - | LES-GEOMETRY-017 | `const Polygon2D out = offset_edges(Polygon2D(l_ccw()), distances);` |
| `nscad/tests/geometry/concave_ortho_offset.cpp:134` | tests (TEST) | - | LES-GEOMETRY-017 | `const std::vector<Point2D> variable = Geometry::offset_polygon_variable(l_ccw(), distances);` |
| `nscad/tests/geometry/concave_ortho_offset_notch.cpp:220` | tests (TEST) | - | LES-GEOMETRY-017 | `const Polygon2D edges = offset_edges(Polygon2D(u_ccw()), dist);` |
| `nscad/tests/geometry/concave_ortho_offset_notch.cpp:225` | tests (TEST) | - | LES-GEOMETRY-017 | `const std::vector<Point2D> variable = Geometry::offset_polygon_variable(u_ccw(), dist);` |
| `nscad/tests/geometry/concave_ortho_offset_notch.cpp:250` | tests (TEST) | - | LES-GEOMETRY-017 | `ASSERT_TRUE(no_spike(offset_edges(Polygon2D(l_ccw()), ed)));` |
| `nscad/tests/geometry/constraint_solver.cpp:1197` | tests (TEST) | - | LES-INTERNAL-002 | `lost.anchor_b = {std::numeric_limits<double>::quiet_NaN(), 0.0};` |
| `nscad/tests/geometry/geometry_primitives.cpp:377` | tests (TEST) | - | LES-GEOMETRY-017 | `const auto res = Geometry::offset_polygon_variable(rect, insets);` |
| `nscad/tests/geometry/geometry_primitives.cpp:405` | tests (TEST) | - | LES-GEOMETRY-017 | `const auto inset_poly = Geometry::offset_polygon_variable(polygon, insets);` |
| `nscad/tests/geometry/geometry_primitives.cpp:431` | tests (TEST) | - | LES-GEOMETRY-017 | `const auto res = Geometry::offset_polygon_variable(l_shape, insets);` |
| `nscad/tests/geometry/geometry_primitives.cpp:458` | tests (TEST) | - | LES-GEOMETRY-017 | `const auto res = Geometry::offset_polygon_variable(rect, insets);` |
| `nscad/tests/geometry/geometry_primitives.cpp:466` | tests (TEST) | - | LES-GEOMETRY-017 | `ASSERT_TRUE(Geometry::offset_polygon_variable(degen, insets).empty());` |
| `nscad/tests/geometry/geometry_primitives.cpp:469` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan_insets[4] = {1.0, std::numeric_limits<double>::quiet_NaN(), 1.0, 1.0};` |
| `nscad/tests/geometry/geometry_primitives.cpp:470` | tests (TEST) | - | LES-GEOMETRY-017 | `ASSERT_TRUE(Geometry::offset_polygon_variable(rect, nan_insets).empty());` |
| `nscad/tests/geometry/geometry_primitives.cpp:478` | tests (TEST) | - | LES-GEOMETRY-017 | `const auto res = Geometry::offset_polygon_variable(rect, excessive_insets);` |
| `nscad/tests/geometry/geometry_primitives.cpp:487` | tests (TEST) | - | LES-GEOMETRY-017 | `const auto res = Geometry::offset_polygon_variable(rect, crossing_insets);` |
| `nscad/tests/geometry/geometry_primitives.cpp:496` | tests (TEST) | - | LES-GEOMETRY-017 | `const auto res = Geometry::offset_polygon_variable(rect, zero_area_insets);` |
| `nscad/tests/geometry/geometry_primitives.cpp:511` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_FALSE(policy::checked_floor_to_int64(std::numeric_limits<double>::quiet_NaN(), i64));` |
| `nscad/tests/geometry/geometry_primitives.cpp:512` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_FALSE(policy::checked_ceil_to_int64(std::numeric_limits<double>::quiet_NaN(), i64));` |
| `nscad/tests/geometry/geometry_primitives.cpp:513` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_FALSE(policy::checked_floor_to_size(std::numeric_limits<double>::quiet_NaN(), sz));` |
| `nscad/tests/geometry/geometry_primitives.cpp:514` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_FALSE(policy::checked_ceil_to_size(std::numeric_limits<double>::quiet_NaN(), sz));` |
| `nscad/tests/geometry/geometry_primitives.cpp:663` | tests (TEST) | - | LES-INTERNAL-002 | `const double qnan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/geometry_primitives.cpp:758` | tests (TEST) | - | LES-INTERNAL-002 | `volatile double qnan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/geometry_primitives.cpp:835` | tests (TEST) | - | LES-INTERNAL-002 | `volatile double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/intersect_circle_circle.cpp:43` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/polygon_basics.cpp:95` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/polygon_offset.cpp:411` | tests (TEST) | - | LES-GEOMETRY-017 | `Polygon2D buildable = offset_edges(plot, offsets);` |
| `nscad/tests/geometry/polygon_offset.cpp:483` | tests (TEST) | - | LES-GEOMETRY-017 | `const Polygon2D edges = offset_edges(wedge, dists, 4.0);` |
| `nscad/tests/geometry/polygon_offset.cpp:499` | tests (TEST) | - | LES-INTERNAL-002 | `std::numeric_limits<double>::quiet_NaN(),` |
| `nscad/tests/geometry/polygon_offset.cpp:505` | tests (TEST) | - | LES-GEOMETRY-017 | `const Polygon2D per_edge = offset_edges(rect, dists, lim);` |
| `nscad/tests/geometry/polygon_offset.cpp:917` | tests (TEST) | - | LES-GEOMETRY-017 | `ASSERT_TRUE(offset_edges(rect, bad_dists).empty());` |
| `nscad/tests/geometry/polygon_offset.cpp:924` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/polygon_slice.cpp:30` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/region_basics.cpp:103` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/selection_set_transforms.cpp:521` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_EQ(db.move_selection({std::numeric_limits<double>::quiet_NaN(), 0.0}), std::size_t{0});` |
| `nscad/tests/geometry/selection_set_transforms.cpp:537` | tests (TEST) | - | LES-INTERNAL-002 | `std::numeric_limits<double>::quiet_NaN(), 0.0)),` |
| `nscad/tests/geometry/snap_engine.cpp:206` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Line, SnapMode::Endpoint));` |
| `nscad/tests/geometry/snap_engine.cpp:207` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Line, SnapMode::Midpoint));` |
| `nscad/tests/geometry/snap_engine.cpp:208` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Line, SnapMode::Perpendicular));` |
| `nscad/tests/geometry/snap_engine.cpp:209` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Line, SnapMode::Nearest));` |
| `nscad/tests/geometry/snap_engine.cpp:210` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(!snap_supports(EntityType::Line, SnapMode::Center));` |
| `nscad/tests/geometry/snap_engine.cpp:211` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(!snap_supports(EntityType::Line, SnapMode::None));` |
| `nscad/tests/geometry/snap_engine.cpp:214` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Polyline, SnapMode::Endpoint));` |
| `nscad/tests/geometry/snap_engine.cpp:215` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Polyline, SnapMode::Midpoint));` |
| `nscad/tests/geometry/snap_engine.cpp:216` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Polyline, SnapMode::Perpendicular));` |
| `nscad/tests/geometry/snap_engine.cpp:217` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Polyline, SnapMode::Nearest));` |
| `nscad/tests/geometry/snap_engine.cpp:218` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(!snap_supports(EntityType::Polyline, SnapMode::Center));` |
| `nscad/tests/geometry/snap_engine.cpp:221` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Arc, SnapMode::Endpoint));` |
| `nscad/tests/geometry/snap_engine.cpp:222` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Arc, SnapMode::Midpoint));` |
| `nscad/tests/geometry/snap_engine.cpp:223` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Arc, SnapMode::Center));` |
| `nscad/tests/geometry/snap_engine.cpp:224` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Arc, SnapMode::Nearest));` |
| `nscad/tests/geometry/snap_engine.cpp:225` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Arc, SnapMode::Tangent));` |
| `nscad/tests/geometry/snap_engine.cpp:226` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(!snap_supports(EntityType::Arc, SnapMode::Perpendicular));` |
| `nscad/tests/geometry/snap_engine.cpp:229` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Circle, SnapMode::Center));` |
| `nscad/tests/geometry/snap_engine.cpp:230` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Circle, SnapMode::Nearest));` |
| `nscad/tests/geometry/snap_engine.cpp:231` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(snap_supports(EntityType::Circle, SnapMode::Tangent));` |
| `nscad/tests/geometry/snap_engine.cpp:232` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(!snap_supports(EntityType::Circle, SnapMode::Endpoint));` |
| `nscad/tests/geometry/snap_engine.cpp:233` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(!snap_supports(EntityType::Line, SnapMode::Tangent));` |
| `nscad/tests/geometry/snap_engine.cpp:234` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(!snap_supports(EntityType::Circle, SnapMode::Midpoint));` |
| `nscad/tests/geometry/snap_engine.cpp:237` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(!snap_supports(EntityType::Text, SnapMode::Endpoint));` |
| `nscad/tests/geometry/snap_engine.cpp:238` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(!snap_supports(EntityType::Dimension, SnapMode::Nearest));` |
| `nscad/tests/geometry/snap_engine.cpp:239` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(!snap_supports(EntityType::Insert, SnapMode::Center));` |
| `nscad/tests/geometry/snap_engine.cpp:558` | tests (TEST) | - | LES-INTERNAL-002 | `const SnapResult bad = ends.snap(Point2D{std::numeric_limits<double>::quiet_NaN(), 0.0}, line_only);` |
| `nscad/tests/geometry/snap_engine.cpp:898` | tests (TEST) | - | LES-INTERNAL-002 | `broken.end_pt() = {std::numeric_limits<double>::quiet_NaN(), 0.0};` |
| `nscad/tests/geometry/snap_engine.cpp:912` | tests (TEST) | - | LES-INTERNAL-002 | `const SnapResult bad = engine.snap(Point2D{std::numeric_limits<double>::quiet_NaN(), 0.0}, db);` |
| `nscad/tests/geometry/snap_engine.cpp:928` | tests (TEST) | - | LES-INTERNAL-002 | `circle.radius() = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/transform2d_basics.cpp:334` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/transform2d_basics.cpp:347` | tests (TEST) | - | LES-INTERNAL-002 | `volatile double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/geometry/transform2d_basics.cpp:410` | tests (TEST) | - | LES-INTERNAL-002 | `nan_box.max_pt.x = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/hatch/pattern_table.cpp:15` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(!Registers<PatternTable>);` |
| `nscad/tests/hatch/pattern_table.cpp:16` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(!std::is_default_constructible_v<PatternTable>);` |
| `nscad/tests/input_gate/attdef_rule.cpp:34` | tests (TEST) | - | LES-INTERNAL-002 | `constexpr double NaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/input_gate/bounds_non_finite.cpp:13` | tests (TEST) | - | LES-INTERNAL-002 | `const double NaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/input_gate/dimension_calculate_errors.cpp:12` | tests (TEST) | - | LES-INTERNAL-002 | `const double NaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/input_gate/dimension_style_contract.cpp:13` | tests (TEST) | - | LES-INTERNAL-002 | `const double NaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/input_gate/edit_api_errors.cpp:12` | tests (TEST) | - | LES-INTERNAL-002 | `const double NaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/input_gate/entity_common_fields.cpp:59` | tests (TEST) | - | LES-INTERNAL-002 | `std::numeric_limits<double>::quiet_NaN()};` |
| `nscad/tests/input_gate/entity_type_fields.cpp:36` | tests (TEST) | - | LES-INTERNAL-002 | `constexpr double NaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:10` | tests (TEST) | - | LES-INTERNAL-002 | `const double NaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:173` | tests (TEST) | - | LES-GEOMETRY-017 | `const std::vector<Point2D> res_bad = Geometry::offset_polygon_variable(bad_poly, insets);` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:178` | tests (TEST) | - | LES-GEOMETRY-017 | `const std::vector<Point2D> res = Geometry::offset_polygon_variable(poly, insets);` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:364` | tests (TEST) | - | LES-GEOMETRY-017 | `const std::vector<Point2D> ok = Geometry::offset_polygon_variable(rect, insets);` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:368` | tests (TEST) | - | LES-GEOMETRY-017 | `ASSERT_TRUE(Geometry::offset_polygon_variable(rect, excess_nan).empty());` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:376` | tests (TEST) | - | LES-GEOMETRY-017 | `ASSERT_TRUE(Geometry::offset_polygon_variable(rect, excess_pinf).empty());` |
| `nscad/tests/input_gate/geometry_non_finite.cpp:377` | tests (TEST) | - | LES-GEOMETRY-017 | `ASSERT_TRUE(Geometry::offset_polygon_variable(rect, excess_ninf).empty());` |
| `nscad/tests/input_gate/layer_record_rule.cpp:33` | tests (TEST) | - | LES-INTERNAL-002 | `std::numeric_limits<double>::quiet_NaN()};` |
| `nscad/tests/input_gate/measure_input.cpp:25` | tests (TEST) | - | LES-INTERNAL-002 | `constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/input_gate/mtext_leader_no_repair.cpp:19` | tests (TEST) | - | LES-INTERNAL-002 | `constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/input_gate/operation_result_errors.cpp:12` | tests (TEST) | - | LES-INTERNAL-002 | `const double NaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/input_gate/polygon_validation.cpp:13` | tests (TEST) | - | LES-INTERNAL-002 | `const double NaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/input_gate/semantic_field.cpp:121` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_TRUE(refused(segment({field("w", real_value(std::numeric_limits<double>::quiet_NaN()))})));` |
| `nscad/tests/input_gate/style_tables_measure_errors.cpp:12` | tests (TEST) | - | LES-INTERNAL-002 | `const double NaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/input_gate/transform_snap_errors.cpp:12` | tests (TEST) | - | LES-INTERNAL-002 | `const double NaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/internal/exact_predicates.cpp:38` | tests (TEST) | - | LES-INTERNAL-002 | `volatile double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/internal/exact_predicates.cpp:90` | tests (TEST) | - | LES-INTERNAL-002 | `const double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/internal/exact_predicates.cpp:205` | tests (TEST) | - | LES-INTERNAL-002 | `volatile double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/internal/exact_predicates.cpp:218` | tests (TEST) | - | LES-GEOMETRY-008 | `const double t_edge = GEOMETRIC_EPS / len;` |
| `nscad/tests/internal/exact_predicates.cpp:239` | tests (TEST) | - | LES-INTERNAL-002 | `volatile double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/internal/exact_predicates.cpp:251` | tests (TEST) | - | LES-INTERNAL-002 | `volatile double nan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/persistence/hostile_characterization.cpp:53` | tests (TEST) | - | LES-INTERNAL-002 | `edit.start_pt().x = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/persistence/hostile_characterization.cpp:62` | tests (TEST) | - | LES-INTERNAL-002 | `bad_layer.line_weight = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/persistence/hostile_characterization.cpp:72` | tests (TEST) | - | LES-INTERNAL-002 | `weighted.line_weight = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/refint/hatch.cpp:319` | tests (TEST) | - | LES-INTERNAL-002 | `bad.hatch().angle_rad = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/test_correctness.cpp:188` | tests (TEST) | - | LES-GEOMETRY-017 | `ASSERT_TRUE(offset_edges(rect, nan_d).empty()); // audit T6: silent (nan,nan)` |
| `nscad/tests/test_correctness.cpp:191` | tests (TEST) | - | LES-GEOMETRY-017 | `ASSERT_TRUE(offset_edges(rect, inf_d).empty());` |
| `nscad/tests/test_database.cpp:419` | tests (TEST) | - | LES-INTERNAL-002 | `bad.end_pt().x = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/test_determinism_corpus.cpp:84` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(sizeof(CadEntity) == 248, "CadEntity size must be 248 bytes (wasm32)");` |
| `nscad/tests/test_determinism_corpus.cpp:87` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(sizeof(CadEntity) == 352, "CadEntity size must be 352 bytes (MSVC, x64)");` |
| `nscad/tests/test_determinism_corpus.cpp:94` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(sizeof(CadEntity) == 312, "CadEntity size must be 312 bytes (libc++, 64-bit)");` |
| `nscad/tests/test_determinism_corpus.cpp:97` | tests (TEST) | - | LES-INTERNAL-002 | `static_assert(sizeof(CadEntity) == 352, "CadEntity size must be 352 bytes (libstdc++, 64-bit)");` |
| `nscad/tests/test_math_arc.cpp:190` | tests (TEST) | - | LES-INTERNAL-002 | `const double qnan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/test_math_arc.cpp:200` | tests (TEST) | - | LES-INTERNAL-002 | `const double qnan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/test_math_inverse.cpp:92` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_TRUE(std::isnan(nm::tan(std::numeric_limits<double>::quiet_NaN())));` |
| `nscad/tests/test_math_inverse.cpp:138` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_TRUE(std::isnan(nm::atan(std::numeric_limits<double>::quiet_NaN())));` |
| `nscad/tests/test_math_inverse.cpp:194` | tests (TEST) | - | LES-INTERNAL-002 | `const double qnan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/test_math_migration_geometry.cpp:152` | tests (TEST) | - | LES-INTERNAL-002 | `const double qnan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/test_math_migration_geometry.cpp:174` | tests (TEST) | - | LES-INTERNAL-002 | `ASSERT_TRUE(std::isnan(nd::reduce_large_angle(std::numeric_limits<double>::quiet_NaN())));` |
| `nscad/tests/test_math_trig.cpp:167` | tests (TEST) | - | LES-INTERNAL-002 | `const double qnan = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/test_mtext.cpp:65` | tests (TEST) | - | LES-INTERNAL-002 | `const auto nan_width = MText::wrap("hello world", std::numeric_limits<double>::quiet_NaN(), 1e-3);` |
| `nscad/tests/test_mtext.cpp:78` | tests (TEST) | - | LES-INTERNAL-002 | `const auto nan_height = MText::wrap("hello world", 1.0, std::numeric_limits<double>::quiet_NaN());` |
| `nscad/tests/test_r412_cleanup.cpp:12` | tests (TEST) | - | LES-INTERNAL-002 | `const double NaN = std::numeric_limits<double>::quiet_NaN();` |
| `nscad/tests/test_styles.cpp:93` | tests (TEST) | - | LES-INTERNAL-002 | `nan_pattern.pattern = {10.0, std::numeric_limits<double>::quiet_NaN()};` |
| `nscad/tests/test_styles.cpp:162` | tests (TEST) | - | LES-INTERNAL-002 | `bad.oblique_angle_rad = std::numeric_limits<double>::quiet_NaN();` |

## Relevant Internal Helpers (33 defs in 5 files)

- `nscad/src/internal/angle_reduce.hpp`
- `nscad/src/internal/exact_crossing.hpp`
- `nscad/src/internal/exact_orient.hpp`
- `nscad/src/internal/polygon_internal.hpp`
- `nscad/src/internal/tolerance.hpp`
