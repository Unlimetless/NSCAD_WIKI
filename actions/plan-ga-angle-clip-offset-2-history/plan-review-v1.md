VERDICT: PASS
PLAN-FILE: plan-v1.md
PLAN-SHA256: 503e7516c9cb855527d4642ded036658ea69044f178c16475f21a9c6bdbf4324

## Review scope

Independent Round 1 review of the batch 2 plan of unit ga-angle-clip-offset (base commit be05970). The planner base lab, the red-test overlays and the dry-run were not rebuilt. Post-fix values were re-measured by the reviewer on the Q5 tree with two own probe drivers and one own oracle spec.

## Reviewer post-fix evidence

- zrev-v1-gaco: driver zrev_v1_gaco.cpp, sha256 2a2fd7b45f26e28cdbb6a7f6500a165571e0989fdd89274da9b6e87ce906924c, differs from the planner driver sha256 9a6953ef61d088883fbafa494b789d52c5e1d0067fdc48b1f62486cbf890bb3d. It calls Geometry::angle, Geometry::signed_area and Geometry::offset_polygon_variable on the Q5-applied kernel (q5_sha256 d9348a41b1d18092e65b8c52eeb9bf5ef48144b7e1903ae57bd5867feb766edf). Output identical at -O0 and -O2.
- zrev-v1-shape: driver zrev_v1_shape.cpp, sha256 c00be9be8bb078bc3c448a2e67f28b7da0c35afa419abb208048fb651105a59c, independent ring shapes on the same Q5 tree. Output identical at -O0 and -O2.

```text
python3 scripts/run_probe.py --driver /tmp/nscad-scratch/ga-angle-clip-offset-2-rev/zrev_v1_gaco.cpp --plan /tmp/nscad-plan/ga-angle-clip-offset-2/plan-v1.md --evidence-dir /tmp/nscad-plan/ga-angle-clip-offset-2/evidence --name zrev-v1-gaco
python3 scripts/run_probe.py --driver /tmp/nscad-scratch/ga-angle-clip-offset-2-rev/zrev_v1_shape.cpp --plan /tmp/nscad-plan/ga-angle-clip-offset-2/plan-v1.md --evidence-dir /tmp/nscad-plan/ga-angle-clip-offset-2/evidence --name zrev-v1-shape
python3 scripts/ref_oracle.py --spec /tmp/nscad-scratch/ga-angle-clip-offset-2-rev/zrev_v1_oracle.json --evidence-dir /tmp/nscad-plan/ga-angle-clip-offset-2/evidence --name zrev-v1-oracle
```

## ACT-GEOMETRY-048 - angle gate

- Every measured non-finite coordinate (NaN and Inf in x or y of from and of to) returns quiet NaN on the Q5 tree. EV:MEASURED evidence/zrev-v1-gaco-O0.txt:21-32
- The finite axis, coincident, negative-x, envelope and DBL_MAX samples keep their base values. EV:MEASURED evidence/zrev-v1-gaco-O0.txt:15-20 EV:MEASURED evidence/zrev-v1-gaco-O0.txt:34-38
- The four FrozenBits angle pins of the migration test are bit-identical on the Q5 tree. EV:MEASURED evidence/zrev-v1-gaco-O0.txt:39-42
- The gate reuses the finite-point predicate already used by the sibling gates of the same file. EV:SOURCE nscad/src/geometry/Geometry.cpp:22

## ACT-GEOMETRY-049 - offset_polygon_variable full-span gate

- The excess NaN, excess +Inf and excess -Inf spans return empty on the Q5 tree, while the excess finite span still returns the 4-vertex ring. EV:MEASURED evidence/zrev-v1-gaco-O0.txt:84-91
- The in-span NaN and Inf spans, the short span and the NaN vertex still return empty. EV:MEASURED evidence/zrev-v1-gaco-O0.txt:92-95
- The finite 10x10 inset-1 ring and the envelope ring are unchanged and agree with the miter oracle at ulp 0. EV:MEASURED evidence/zrev-v1-gaco-O0.txt:74-83 EV:REFERENCE evidence/zrev-v1-oracle.ref.txt:27-28 EV:REFERENCE evidence/zrev-v1-oracle.ref.txt:37-38
- The deferred twin offset_edges still returns 4 vertices for the excess NaN span, so the Tree-3.2 exclusion row is accurate. EV:MEASURED evidence/zrev-v1-gaco-O0.txt:107 EV:SOURCE nscad/src/polygon/PolygonOffset.cpp:966-969

## ACT-GEOMETRY-050 - signed_area non-finite vertex rule

- Every NaN and Inf vertex returns quiet NaN on the Q5 tree, including the 2-vertex spans, while the finite 2-vertex span and the empty span still return 0. EV:MEASURED evidence/zrev-v1-gaco-O0.txt:50-57
- The finite CCW and CW squares, the envelope square and the DBL_MAX overflow keep their base values. EV:MEASURED evidence/zrev-v1-gaco-O0.txt:48-49 EV:MEASURED evidence/zrev-v1-gaco-O0.txt:58-59
- Polygon2D::signed_area keeps the documented 0 for the same rings, as the owner decision states. EV:MEASURED evidence/zrev-v1-gaco-O0.txt:69-70 EV:SOURCE nscad/include/nscad/geometry.hpp:603-608
- Independent rings (triangle, pentagon, clockwise pentagon) agree with the exact oracle at ulp 0. EV:REFERENCE evidence/zrev-v1-oracle.ref.txt:9 EV:REFERENCE evidence/zrev-v1-oracle.ref.txt:12 EV:REFERENCE evidence/zrev-v1-oracle.ref.txt:15

## Q1 caller branch outcomes re-checked on the Q5 tree

- A NaN area fails abs > 0, > 0 and < 0, so the plan statements drop, unreversed and else/hole are true for every listed caller. EV:MEASURED evidence/zrev-v1-gaco-O0.txt:64-66
- The +Inf and -Inf rings now measure NaN, so the Inf loops that were previously kept, reversed or classified as outer change exactly as the plan states. EV:MEASURED evidence/zrev-v1-gaco-O0.txt:55-56 EV:MEASURED evidence/zrev-v1-gaco-O0.txt:64-66
- bulge_ring_signed_area of a 2-vertex NaN span now measures NaN, as the plan states. EV:MEASURED evidence/zrev-v1-gaco-O0.txt:67
- is_angle_on_arc of a NaN angle stays false. EV:MEASURED evidence/zrev-v1-gaco-O0.txt:71

## Q4 test coverage binding

- TEST_CASE(Angle_NonFiniteReturnsNaN) drives every non-finite from and to coordinate plus the two finite pins; all non-finite drives return NaN on the Q5 tree. EV:MEASURED evidence/zrev-v1-gaco-O0.txt:15-32
- TEST_CASE(SignedArea_NonFiniteReturnsNaN) drives the 2-vertex and 4-vertex NaN and Inf rings plus the finite pins; all non-finite drives return NaN on the Q5 tree. EV:MEASURED evidence/zrev-v1-gaco-O0.txt:48-57
- TEST_CASE(OffsetPolygonVariable_ExcessNaNRejected) drives the excess NaN span; the Q5 tree returns empty. EV:MEASURED evidence/zrev-v1-gaco-O0.txt:84
- TEST_CASE(OffsetPolygonVariable_ExcessInfRejected) drives the excess +Inf and -Inf spans; the Q5 tree returns empty. EV:MEASURED evidence/zrev-v1-gaco-O0.txt:85-86

## Bit-exact pin proof (tol 0.0)

- angle(origin, axis) expected 0.0: measured bits 0x0000000000000000, 0 ULP. EV:MEASURED evidence/zrev-v1-gaco-O0.txt:18
- angle of the coincident pair expected 0.0: measured bits 0x0000000000000000, 0 ULP. EV:MEASURED evidence/zrev-v1-gaco-O0.txt:19
- signed_area of the 10x10 square expected 100.0: measured bits 0x4059000000000000, which is 100.0 exactly, 0 ULP. EV:MEASURED evidence/zrev-v1-gaco-O0.txt:60
- signed_area of the 2-vertex span expected 0.0: measured bits 0x0000000000000000, 0 ULP. EV:MEASURED evidence/zrev-v1-gaco-O0.txt:61
- The Q5 test edits carry no hexadecimal pin, so no hex pin is left unverified.

## Oracle reference

- Reviewer oracle over 10 post-fix cases covering both oracle-supported changed operations (signed_area and offset_edges_miter): 16 WITHIN, 0 OUTSIDE, 0 MATCH, 0 MISMATCH. EV:REFERENCE evidence/zrev-v1-oracle.ref.txt:63
- Every case carries measured_from on a same-review Q5-tree probe line. EV:REFERENCE evidence/zrev-v1-oracle.ref.txt:8 EV:REFERENCE evidence/zrev-v1-oracle.ref.txt:46

## Non-oracle coverage

- DBL_MAX and overflow of the difference for angle, with the printed label and value. EV:MEASURED evidence/zrev-v1-gaco-O0.txt:33-36
- NaN and Inf drives for angle, signed_area and offset_polygon_variable with the printed return results. EV:MEASURED evidence/zrev-v1-gaco-O0.txt:21-32 EV:MEASURED evidence/zrev-v1-gaco-O0.txt:52-57 EV:MEASURED evidence/zrev-v1-gaco-O0.txt:84-86
- CAD envelope coordinates printed as actual values 100000000 and -100000000. EV:MEASURED evidence/zrev-v1-gaco-O0.txt:37-38
- Threshold context on both sides of 1e-6 for all three changed functions. EV:MEASURED evidence/zrev-v1-gaco-O0.txt:43-44 EV:MEASURED evidence/zrev-v1-gaco-O0.txt:62-63 EV:MEASURED evidence/zrev-v1-gaco-O0.txt:96-105

## Sampled verdict reasons

- geometry.hpp:627 stays NOT_SAME_PATTERN: the Polygon2D declaration keeps the documented safe 0. EV:SOURCE nscad/include/nscad/geometry.hpp:603-608
- Geometry.cpp:299 stays ALREADY_FIXED: normalize_angle already returns quiet NaN for non-finite input. EV:SOURCE nscad/src/geometry/Geometry.cpp:297-300
- polygon_offset.hpp:54-58 documents only the short-span rule, as the plan states. EV:SOURCE nscad/include/nscad/polygon_offset.hpp:54-58
- tolerance.hpp:53 is the arc_angle_tol quiet NaN return, not a batch 2 function. EV:SOURCE nscad/src/internal/tolerance.hpp:48-55
- polygon_boolean_internal.hpp:25 is the normalize_ccw caller, outside the ACT-GEOMETRY-032 span. EV:SOURCE nscad/src/internal/polygon_boolean_internal.hpp:23-29

## Additional Sweep Commands

```text
grep -rEn "Geometry::angle\(|::angle\(" nscad/src
grep -rEn "offset_polygon_variable" nscad/src
grep -rEn "0\.5 \* " nscad/src
grep -rEn "Geometry::signed_area\(" nscad/tests
```

- The first two commands return only the two definitions, so the Q1 statement that both functions have 0 production callers is true. EV:SOURCE nscad/src/geometry/Geometry.cpp:293-295 EV:SOURCE nscad/src/geometry/Geometry.cpp:434-436
- The third command returns the changed shoelace and the all-finite gated Polygon2D raw area only, so no unnamed shoelace twin exists. EV:SOURCE nscad/src/geometry/Geometry.cpp:290 EV:SOURCE nscad/src/polygon/Polygon.cpp:60
- The fourth command returns finite-ring call sites only, so no existing test pins the old 0 for a non-finite vertex. EV:SOURCE nscad/tests/geometry/bulge_arc_math.cpp:300

## Owner-approval exceptions

- None. Every new test drives behaviour that exists on the base commit and is RED there.

## Findings

- None. No technical defect was found in the Q5 edits, the Q1 caller outcomes, the Q2 contract statements, the sampled verdict reasons or the new tests.
