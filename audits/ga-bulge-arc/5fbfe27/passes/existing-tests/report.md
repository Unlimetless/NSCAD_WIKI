# existing-tests: ga-bulge-arc

## Scope

Unit ga-bulge-arc, file nscad/src/geometry/Geometry.cpp. TESTS rows from tables/lists.tsv: 8 files. Wave 1 findings are WRONG or SILENT_DROP on F05 bulge_midpoint, F06 bulge_segment_length, F07 bulge_segment_area and F08 bulge_ring_signed_area for non-finite or scale-end inputs. F01-F04 reject a non-finite bulge.

## Commands

Read wave1-summary.md, tables/lists.tsv, tables/passes/existing-tests.json, and the eight TESTS files. Grep of nscad/tests for bulge_kind, is_arc_bulge, bulge_arc, bulge_to_arc, bulge_midpoint, bulge_segment_length, bulge_segment_area and bulge_ring_signed_area. No new probe was required: this pass classifies existing assertions against wave 1 CELL evidence already in evidence/.

## Tests inspected

- nscad/tests/geometry/bulge.cpp STATUS=COVERS. Finite sagitta Straight and Arc cases call bulge_kind, bulge_arc, bulge_midpoint, bulge_segment_length, bulge_segment_area and bulge_to_arc. An overflowing chord is Degenerate. A database add of a NaN bulge is refused. No assertion pins the F05-F08 NaN or Inf finite fallbacks. EV:SOURCE nscad/tests/geometry/bulge.cpp:22-30 EV:SOURCE nscad/tests/geometry/bulge.cpp:43-48 EV:SOURCE nscad/tests/geometry/bulge.cpp:297-300 EV:SOURCE nscad/tests/geometry/bulge.cpp:316-317
- nscad/tests/geometry/bulge_arc_math.cpp STATUS=COVERS. Finite closed-form checks of bulge_to_arc, bulge_arc, bulge_midpoint, bulge_segment_length, bulge_segment_area and bulge_ring_signed_area. bulge_arc returns false for a NaN bulge and leaves the seeded radius. The NoArcCases midpoint and area assertions use finite 1e-13 and bulge 0, not NaN. EV:SOURCE nscad/tests/geometry/bulge_arc_math.cpp:123-141 EV:SOURCE nscad/tests/geometry/bulge_arc_math.cpp:209-218 EV:SOURCE nscad/tests/geometry/bulge_arc_math.cpp:233-251 EV:SOURCE nscad/tests/geometry/bulge_arc_math.cpp:315-322
- nscad/tests/geometry/bulge_polyline_shapes.cpp STATUS=COVERS. Finite semicircle bulge_to_arc and CCW/CW sign. tessellate_bulge on a NaN or Inf bulge returns the documented two-point chord; that caller uses the F03 reject, not F05-F08. EV:SOURCE nscad/tests/geometry/bulge_polyline_shapes.cpp:14-21 EV:SOURCE nscad/tests/geometry/bulge_polyline_shapes.cpp:33-38 EV:SOURCE nscad/tests/geometry/bulge_polyline_shapes.cpp:209-226 EV:SOURCE nscad/include/nscad/geometry.hpp:596-600
- nscad/tests/geometry/bulge_tessellation_endpoints.cpp STATUS=COVERS. tessellate_bulge keeps exact endpoints on finite bulges, and bulge_to_arc succeeds on bulge 0.37 so interior samples can be checked against the circle. EV:SOURCE nscad/tests/geometry/bulge_tessellation_endpoints.cpp:24-30 EV:SOURCE nscad/tests/geometry/bulge_tessellation_endpoints.cpp:78-84
- nscad/tests/geometry/grip_points_stretch.cpp STATUS=COVERS. Finite bulge 1 midpoint grip is compared with bulge_midpoint of (0,0)-(2,0) bulge 1, and the grip y is required to leave the chord. No NaN bulge is passed to bulge_midpoint. EV:SOURCE nscad/tests/geometry/grip_points_stretch.cpp:345-354
- nscad/tests/input_gate/geometry_non_finite.cpp STATUS=COVERS. bulge_to_arc rejects a NaN p1 and a 1e300 bulge, and accepts a finite semicircle. No F05-F08 NaN assertion is present. EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:140-149 EV:SOURCE nscad/include/nscad/geometry.hpp:590-594
- nscad/tests/input_gate/polyline_bulge_rule.cpp STATUS=COVERS. Finite bulge_arc on envelope chords of bulge 0.5 and 2.0, with midpoint y checks against the true arc. EV:SOURCE nscad/tests/input_gate/polyline_bulge_rule.cpp:193-198
- nscad/tests/refint/hatch.cpp STATUS=COVERS. Finite two-semicircle donut bulge_ring_signed_area equals PI. EV:SOURCE nscad/tests/refint/hatch.cpp:252-255

## Findings

- No TESTS row locks in wrong behavior or contradicts a wave 1 finding. No assertion in the eight files calls bulge_midpoint, bulge_segment_length, bulge_segment_area or bulge_ring_signed_area with a NaN or Inf bulge, a NaN point, or an excess NaN bulge. Wave 1 still measures those finite fallbacks: F05 NaN bulge midpoint (1,0), F06 NaN bulge length 2, F07 NaN bulge area 0, F08 NaN first bulge ring equal to the zero-bulge ring. EV:CELL F05.bulge.C1 evidence/gba_b4_matrix EV:CELL F06.bulge.C1 evidence/gba_b4_matrix EV:CELL F07.bulge.C1 evidence/gba_b5_matrix-2 EV:CELL F08.bulges.C1 evidence/gba_sib EV:MEASURED evidence/gba_sib-O0.txt:28 EV:MEASURED evidence/gba_sib-O0.txt:40 EV:MEASURED evidence/gba_sib-O0.txt:43 EV:MEASURED evidence/gba_sib-O0.txt:47 EV:MEASURED evidence/gba_sib-O0.txt:51 EV:SOURCE nscad/tests/geometry/bulge_arc_math.cpp:319-322 EV:SOURCE LES-POLICY-011

## Not defects

- BulgeArc_NoArcCases comments that a non-finite value makes the midpoint the chord midpoint and the area 0, but the assertions only require bulge_arc false for NaN, the chord midpoint for finite bulge 1e-13, and area 0 for bulge 0. Changing F05 or F07 on a NaN bulge would not fail those assertions. EV:SOURCE nscad/tests/geometry/bulge_arc_math.cpp:309-322 EV:CELL F05.bulge.C1 evidence/gba_sib EV:CELL F07.bulge.C1 evidence/gba_sib
- tessellate_bulge returning the two-point chord for a NaN or Inf bulge is the documented caller contract and uses bulge_arc, which wave 1 marked REJECT on that input. EV:SOURCE nscad/tests/geometry/bulge_polyline_shapes.cpp:209-226 EV:SOURCE nscad/include/nscad/geometry.hpp:596-600 EV:SOURCE nscad/src/geometry/Geometry.cpp:495-500
- Finite Straight fallbacks that return the chord midpoint, the chord length and area 0 are the written F05-F07 contract and are asserted on sagitta at or below GEOMETRIC_EPS. EV:SOURCE nscad/tests/geometry/bulge.cpp:26-30 EV:SOURCE nscad/include/nscad/geometry.hpp:569-576 EV:MEASURED evidence/gba_sib-O0.txt:16
- is_arc_bulge has no call in nscad/tests. bulge_kind is covered on finite Straight, Arc and overflowing-chord Degenerate inputs. Missing is_arc_bulge coverage is a test gap, not a pin of a wave 1 finding. EV:SOURCE nscad/tests/geometry/bulge.cpp:22-23 EV:SOURCE nscad/tests/geometry/bulge.cpp:43 EV:SOURCE nscad/tests/geometry/bulge.cpp:316 EV:SOURCE nscad/include/nscad/geometry.hpp:562-563 EV:SOURCE nscad/src/geometry/Geometry.cpp:491-492
