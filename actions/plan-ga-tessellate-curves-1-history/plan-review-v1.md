VERDICT: PASS
PLAN-FILE: plan-v1.md
PLAN-SHA256: 60ca30d8b6dbf7cfd93c47cc7dafaa5a265d64505c2ebbd12455f797eb775e08

## Independent Q5-tree post-fix check

- Reviewer probes `zrev-v1-gtc` and `zrev-v1-gtc2` call the real patched kernel functions `Geometry::tessellate_bulge`, `Geometry::tessellate_polyline` and `Geometry::intersect_circle_circle` through `run_probe.py --plan plan-v1.md`. Both headers carry `q5_sha256` 6c86ac04e466fc0d83b689f4a6a3dfbfa907df3c5cb318479b274c3601404b1a, the canonical Q5 tree the plan cites, and the -O0 and -O2 bodies are identical. EV:MEASURED evidence/zrev-v1-gtc-O0.txt:15 EV:MEASURED evidence/zrev-v1-gtc2-O0.txt:15
- The reviewer driver sha256 values (61a5189bbcfd213e7f54f08e22208a8604e669a7440593b9380df824a7b5ad8b, 47e0fee6c7a6ffb86dccc366696118f836640ca1a6d09c154d28d35ecb5baa21) differ from the planner driver sha256 23851884df96e87ee4d67cdc81ef342a72b6ce1d421f9dd743dcc67b2537c125; no local Q5 copy is used. EV:MEASURED evidence/zrev-v1-gtc-O0.txt:15

## Q5 edits implement the owner decisions

- `tessellate_bulge` returns empty for a non-finite p1, p2, bulge or max_chord_error, for max_chord_error <= 0, for an overflowing chord and for an Arc whose `bulge_arc` formula overflowed; a finite Straight and a finite short-chord Degenerate keep {p1, p2}. EV:SOURCE nscad/src/geometry/Geometry.cpp:726-782 EV:MEASURED evidence/zrev-v1-gtc-O0.txt:16-34 EV:MEASURED evidence/zrev-v1-gtc-O0.txt:35-38 EV:MEASURED evidence/zrev-v1-gtc-O0.txt:49
- `tessellate_polyline` scans every vertex, the full bulges span and max_chord_error before the early returns, and returns empty when any segment tessellation is empty. EV:SOURCE nscad/src/geometry/Geometry.cpp:662-690 EV:MEASURED evidence/zrev-v1-gtc-O0.txt:52-67
- `intersect_circle_circle` keeps the hits in local temporaries and writes out_i1 and out_i2 only after the finiteness check, with out_count set to 0 on every failure path. EV:SOURCE nscad/src/geometry/Geometry.cpp:838-887 EV:MEASURED evidence/zrev-v1-gtc-O0.txt:74-76

## Q4 tests and pins on the patched kernel

- REWRITE-TEST: Bulge_TessellateBulgeDegenerateInputReturnsTwoPoints locks the empty result for the three non-finite bulges, the five invalid tolerances, bulges 1e300 and DBL_MAX, every non-finite endpoint position and a DBL_MAX endpoint, and keeps the finite pins: Straight n=2 with exact endpoints, short-chord Degenerate n=2 with exact endpoints, Arc n=26 >= 3 with exact endpoints. EV:MEASURED evidence/zrev-v1-gtc-O0.txt:16-40
- TEST_CASE(TessellatePolyline_InvalidInputsReturnEmpty) locks empty for non-finite vertices, non-finite bulges inside and past the vertex count, an invalid chord error, a one-point NaN span, a DBL_MAX endpoint and a bulge of 1e300, and keeps the finite pins n=4, n=2 and n=15. EV:MEASURED evidence/zrev-v1-gtc-O0.txt:52-70
- TEST_CASE(IntersectCircleCircle_PreserveOutputsOnFailure) locks the preserved seeds (7,7) and (8,8) with count 0 on the DBL_MAX radii and NaN centre failures, and the two-hit success. EV:MEASURED evidence/zrev-v1-gtc-O0.txt:74-75 EV:MEASURED evidence/zrev-v1-gtc-O0.txt:78
- Bit-exact pin proof: the four ASSERT_NEAR expected pins of the appended circle-circle test (0.5, 0.8660254037844386, 0.5, -0.8660254037844386 at tol 1e-12) are measured exactly, so every pin is within tolerance with 0 ULP difference. EV:MEASURED evidence/zrev-v1-gtc-O0.txt:78 EV:REFERENCE evidence/zrev-v1-gtc-oracle.ref.txt:14-17

## Oracle-supported changed ops

- `circle_circle` post-fix cases (unit pair, envelope touch) and `bulge_arc` post-fix cases (unit semicircle, envelope semicircle) run with `measured_from` bound to the reviewer Q5-tree probe lines: 12 WITHIN, 0 OUTSIDE, 0 MISMATCH. EV:REFERENCE evidence/zrev-v1-gtc-oracle.ref.txt:8 EV:REFERENCE evidence/zrev-v1-gtc-oracle.ref.txt:19 EV:REFERENCE evidence/zrev-v1-gtc-oracle.ref.txt:30 EV:REFERENCE evidence/zrev-v1-gtc-oracle.ref.txt:41 EV:REFERENCE evidence/zrev-v1-gtc-oracle.ref.txt:51

## Non-oracle coverage of the changed functions

- DBL_MAX and overflow: DBL_MAX radii and DBL_MAX bulge return failure, a DBL_MAX endpoint returns empty, opposite 1e308 endpoints return empty. EV:MEASURED evidence/zrev-v1-gtc-O0.txt:25 EV:MEASURED evidence/zrev-v1-gtc-O0.txt:34 EV:MEASURED evidence/zrev-v1-gtc-O0.txt:49 EV:MEASURED evidence/zrev-v1-gtc-O0.txt:66 EV:MEASURED evidence/zrev-v1-gtc-O0.txt:74
- NaN and Inf return results printed: empty for every non-finite bulge, endpoint and vertex, and ok=false with count 0 and preserved seeds for a NaN and an Inf centre. EV:MEASURED evidence/zrev-v1-gtc-O0.txt:16-18 EV:MEASURED evidence/zrev-v1-gtc-O0.txt:26-33 EV:MEASURED evidence/zrev-v1-gtc-O0.txt:52-58 EV:MEASURED evidence/zrev-v1-gtc-O0.txt:75-76
- CAD envelope values printed as numbers: the envelope semicircle tessellates from -100000000 to 100000000 with n=257, the envelope polyline keeps n=257, and the envelope circle touch stays at (0,0). EV:MEASURED evidence/zrev-v1-gtc-O0.txt:47 EV:MEASURED evidence/zrev-v1-gtc-O0.txt:73 EV:MEASURED evidence/zrev-v1-gtc-O0.txt:81-82
- GEOMETRIC_EPS threshold straddle of the changed `intersect_circle_circle` body: two_h = 6.322027276634105e-07 below the 1e-6 cut returns one hit, two_h = 6.3245555819847801e-06 above it returns two hits, and a centre distance of 5e-7 returns false while 2e-6 proceeds. EV:SOURCE nscad/src/geometry/Geometry.cpp:838-887 EV:MEASURED evidence/zrev-v1-gtc-O0.txt:83-90

## Q1 caller bullets

- `hatch_loops` builds the ring at the cited call site and validates it before any vertex indexing, so an empty ring now returns DegeneratePolygon instead of a poisoned loop; the call is not dropped. EV:SOURCE nscad/src/hatch/HatchLoops.cpp:82-89 EV:SOURCE nscad/src/polygon/PolygonValidate.cpp:211-213
- `cut_by_round` returns on the false branch of the cited call, so the preserved out points are never read on failure. EV:SOURCE nscad/src/edit/EditTrim.cpp:246 EV:MEASURED evidence/zrev-v1-gtc-O0.txt:74
- `snap` records points only inside the true branch at its four cited call sites, so a failure that now preserves the out points adds no snap point and the success hits are unchanged. EV:SOURCE nscad/src/snap/SnapEngine.cpp:497-523 EV:MEASURED evidence/zrev-v1-gtc-O0.txt:78 EV:MEASURED evidence/zrev-v1-gtc-O0.txt:80

## Existing tests stay green

- The whole `TessellateBulgeStepCountStaysCapped` grid (6 bulges, 4 chords, 4 tolerances, 96 cases) returns no empty result, with sizes between 2 and 257, so the [2, 257] cap pin is unaffected by the new empty contract. EV:MEASURED evidence/zrev-v1-gtc2-O0.txt:15
- The plan's post-fix counts are reproduced at the tolerances the existing tests use: sagitta 2e-6 at tol 1e-9 gives n=46, bulge 1e15 on chord 1 at tol 1 gives n=257, and bulge 1e6 on chord 1 at tol 1e-9 gives n=257. EV:MEASURED evidence/zrev-v1-gtc2-O0.txt:16-18
- Finite Straight, finite short-chord Degenerate and finite Arc results are unchanged on the patched kernel: sagitta at the 1e-6 cut keeps n=2, the chord 1e-7 case keeps n=2, the chord 1e-5 case gives n=27, the unit semicircle gives n=13 and the envelope semicircle gives n=257. EV:MEASURED evidence/zrev-v1-gtc-O0.txt:41-47

## Verdict reasons and deferral boundary

- The same write-before-check pattern in `intersect_line_circle` is not an unnamed twin: its write lines lie inside the batch 2 targets, so the Tree-3.2 deferral boundary is respected. EV:SOURCE nscad/src/geometry/Geometry.cpp:795-836 EV:SOURCE nscad/src/geometry/Geometry.cpp:820-830
- The header comment rewrites replace exactly the documented comment spans of the three declarations, and the two test edits replace or append complete TEST_CASE blocks. EV:SOURCE nscad/include/nscad/geometry.hpp:544-545 EV:SOURCE nscad/include/nscad/geometry.hpp:598-601 EV:SOURCE nscad/include/nscad/geometry.hpp:611-618
- No owner-approval exception is claimed in Q4.

## Additional Sweep Commands

- ROUND1-SWEEP: `grep -rn 'intersect_circle_circle' nscad/src nscad/include` - the caller set is the definition plus EditTrim and the four SnapEngine sites; no further caller exists. EV:SOURCE nscad/src/geometry/Geometry.cpp:838
- ROUND1-SWEEP: `grep -rnE 'tessellate_(polyline|bulge)' nscad/src nscad/include nscad/tests` - the only production callers are the polyline self-call and hatch_loops; no unnamed copy of the tessellation contract exists. EV:SOURCE nscad/src/geometry/Geometry.cpp:684
