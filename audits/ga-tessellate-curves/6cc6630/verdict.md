# Verdict: ga-tessellate-curves

Cross-comparator report for unit ga-tessellate-curves (audits/units.json id ga-tessellate-curves, card wiki/sources/mod-geometry.md). Kernel commit 6cc66309055ed015e3e8ff2c27e7256fd24ae6bd. Report file audits/ga-tessellate-curves/6cc6630/verdict.md.

## Scope

- Inputs read in full: internal.md (Format: staged-index-v2), passes/<id>/report.md for the eight passes, passes/probe-matrix/b1/cells.md through b6/cells.md, research.md, verify.md, na-justified.md, reproduce.md and lessons.md (Kernel Design Tree plus every LES- record).
- No probe was run in this stage. Every runtime claim cites a measured line that verify.md or a pass report already cites, from audits/ga-tessellate-curves/6cc6630/evidence/.
- nscad/ and the NSCAD_WIKI repository were not modified; this file is the only output.

## Method

- Every item compares the verified NSCAD behaviour with the external 2D CAD systems and geometric kernels quoted in research.md. No external behaviour is used that research.md does not quote.
- Verification status is carried forward from verify.md. Every row of the Verdicts table (verify.md:37-60) is VERIFIED; no row is CONTRADICTED and no row is INSUFFICIENT_EVIDENCE. Item 20 reports internal pass statements that have no verify.md row and is therefore INSUFFICIENT_EVIDENCE.
- Five fixed criteria are applied to every item: mathematical correctness; numerical stability and determinism; 2D CAD scale (1e-6 m to 1e8 m coordinate envelope); kernel simplicity; Kernel Design Tree consistency.
- Kernel Design Tree branches 1.1, 1.2, 1.3, 1.4, 2.1, 2.2, 2.3, 3.1, 3.2 and 4.1.1 through 4.1.4 are non-pending and may be cited. Branches 4.2, 4.3 and 4.4 are pending, carry no contract and are never cited.
- Commands that produced the cited measured lines, as named in verify.md:19-27 and in the Commands section of each pass report:
  - python3 scripts/run_probe.py --driver /tmp/vf_gtc_core.cpp --evidence-dir audits/ga-tessellate-curves/6cc6630/evidence --name vf_gtc_core
  - python3 scripts/run_probe.py --driver /tmp/vf_gtc_callers.cpp --evidence-dir audits/ga-tessellate-curves/6cc6630/evidence --name vf_gtc_callers
  - python3 scripts/run_probe.py --driver /tmp/vf_gtc_cells.cpp --evidence-dir audits/ga-tessellate-curves/6cc6630/evidence --name vf_gtc_cells
  - python3 scripts/run_probe.py --driver /tmp/vf_gtc_lines.cpp --evidence-dir audits/ga-tessellate-curves/6cc6630/evidence --name vf_gtc_lines
  - python3 scripts/ref_oracle.py --spec /tmp/vf_gtc_oracle.json --evidence-dir audits/ga-tessellate-curves/6cc6630/evidence --name vf_gtc_oracle
  - python3 scripts/run_probe.py --driver /tmp/gtc_helpers.cpp --evidence-dir audits/ga-tessellate-curves/6cc6630/evidence --name gtc_helpers
  - python3 scripts/run_probe.py --driver /tmp/gtc_les.cpp --evidence-dir audits/ga-tessellate-curves/6cc6630/evidence --name gtc_les
  - python3 scripts/run_probe.py --driver /tmp/gtc_om_env.cpp --evidence-dir audits/ga-tessellate-curves/6cc6630/evidence --name gtc_om_env
  - python3 scripts/run_probe.py --driver /tmp/gtc_ci.cpp --evidence-dir audits/ga-tessellate-curves/6cc6630/evidence --name gtc_ci
- Every cited probe printed IDENTICAL bodies at -O0 and -O2 (verify.md:30-31 and the Commands section of each pass report).

## Item 1 - tessellate_polyline publishes a non-finite vertex instead of rejecting the input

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

## Item 2 - tessellate_bulge returns the chord with a non-finite endpoint inside it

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

## Item 3 - a NaN or Inf bulge tessellates to the finite two-point chord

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

## Item 4 - tessellate_polyline ignores an excess NaN or Inf bulge past the vertex count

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

## Item 5 - arc_segment_bounds returns a non-empty chord box for a NaN or Inf bulge

**Verdict:** DEFECT

**Difference:** clear_defect; undocumented contract. The declaration at nscad/include/nscad/geometry.hpp:610 has no doc comment at all, so nothing states the non-finite bulge rule. ezdxf builds the arc box from the two endpoints plus the main-axis points that fall inside the sweep (research.md:642-660, https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/arc.py) and lyon from the endpoints plus the local extrema (research.md:680-724, https://docs.rs/lyon_geom/latest/src/lyon_geom/arc.rs.html); neither documents a box for an invalid arc. NSCAD returns the non-empty chord box min (0,0) max (2,0) for a NaN, +Inf or -Inf bulge on finite endpoints, while bulge_kind is Degenerate, bulge_arc fails and bulge_midpoint returns NaN on the same input, and while the same function returns an empty box for a NaN endpoint.

**Criteria:**

- Mathematical correctness: box_nan_bulge, box_pinf_bulge and box_ninf_bulge are all empty=0 with min (0,0) and max (2,0); the unit semicircle box is min (0,-1) max (2,0); a NaN endpoint returns empty=1. The mechanism is the chord box built at nscad/src/geometry/Geometry.cpp:697-699 and returned at nscad/src/geometry/Geometry.cpp:702-704 when bulge_arc fails.
- Numerical stability and determinism: identical bodies at -O0 and -O2 (verify.md:30-31).
- 2D CAD scale: the in-envelope box is correct (Item 13); the defect is the invalid-input channel.
- Kernel simplicity: one gate for the endpoints and none for the bulge is the whole difference from the sibling metrics.
- Kernel Design Tree consistency: Tree-2.2 (a degenerate-input path must not publish a finite result) and Tree-3.1 (sibling agreement) are contradicted.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, contradicted). EV:SOURCE Tree-3.1 (non-pending, contradicted).

**Evidence:** EV:MEASURED evidence/vf_gtc_core-O0.txt:47-49 EV:MEASURED evidence/vf_gtc_core-O2.txt:47-49 EV:MEASURED evidence/vf_gtc_core-O0.txt:20-22 EV:MEASURED evidence/vf_gtc_core-O0.txt:50-51 EV:SOURCE nscad/src/geometry/Geometry.cpp:692-704 EV:SOURCE nscad/include/nscad/geometry.hpp:610 EV:SOURCE LES-INTERNAL-002 EV:SOURCE Tree-2.2 EV:SOURCE Tree-3.1

**Sources:** internal.md:40-41, internal.md:52, internal.md:57, internal.md:62-63, internal.md:72; passes/probe-matrix/b2/cells.md:55-56; passes/siblings/report.md:19, passes/siblings/report.md:46; passes/copy-sweep/report.md:22-23, passes/copy-sweep/report.md:40; verify.md:41, verify.md:49, verify.md:55; research.md:642-660, research.md:680-724.

## Item 6 - arc_segment_bounds returns the chord box after an overflowing arc

**Verdict:** DEFECT

**Difference:** clear_defect; undocumented contract. The body comment at nscad/src/geometry/Geometry.cpp:693 states that non-finite input or overflow is a failure and never a NaN success, and the declaration at nscad/include/nscad/geometry.hpp:610 states nothing. With p2 at DBL_MAX and bulge 1 the arc cannot be computed (bulge_kind is Degenerate, bulge_arc fails, bulge_midpoint is NaN) and the function returns the non-empty box min (0,0) max (1.7976931348623157e+308), which is the box of the chord and not a bound of the requested semicircle. No surveyed system documents a coordinate-range limit for an arc bounding box (research.md:1452-1456).

**Criteria:**

- Mathematical correctness: box_dmax_p2 is empty=0 with max x 1.7976931348623157e+308 and min y 0, while the same chord at the envelope (p2 = 1e8) gives min y -50000000, so the chord box understates the arc extent only when the arc computation overflowed.
- Numerical stability and determinism: identical bodies at -O0 and -O2 (verify.md:30-31).
- 2D CAD scale: the in-envelope case is correct; DBL_MAX is outside the 1e8 envelope, and the returned box silently replaces an arc that cannot be represented.
- Kernel simplicity: the failure channel of bulge_arc is not distinguished from the finite no-arc case.
- Kernel Design Tree consistency: Tree-2.2 (no silent fallback on a degenerate or overflowing input) is contradicted.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, contradicted).

**Evidence:** EV:MEASURED evidence/vf_gtc_core-O0.txt:52 EV:MEASURED evidence/vf_gtc_core-O2.txt:52 EV:MEASURED evidence/vf_gtc_core-O0.txt:23 EV:MEASURED evidence/vf_gtc_cells-O0.txt:28-30 EV:MEASURED evidence/vf_gtc_cells-O2.txt:28-30 EV:SOURCE nscad/src/geometry/Geometry.cpp:692-704 EV:SOURCE nscad/include/nscad/geometry.hpp:610 EV:SOURCE Tree-2.2

**Sources:** internal.md:39, internal.md:77, internal.md:79; passes/probe-matrix/b2/cells.md:52; passes/caller-impact/report.md:16, passes/caller-impact/report.md:24; verify.md:42, verify.md:60; research.md:1452-1456.

## Item 7 - intersect_line_circle writes out_i1 on the overflow failure path

**Verdict:** DEFECT

**Difference:** clear_defect; undocumented contract. The header at nscad/include/nscad/geometry.hpp:539-543 states only that the function returns false for non-finite input or overflowing output; it does not state that the out-parameters are preserved. The sibling contract does: intersect_lines and intersect_segments document that a failure leaves the out-parameter unchanged (LES-GEOMETRY-009), and the same-file siblings intersect_line_arc and intersect_lines keep the seeds on the same DBL_MAX input. The external systems return tuples or counts and document no out-parameter behaviour (research.md:823-893, https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/circle.py). NSCAD returns false with out_count 0 and out_i1 overwritten with (nan,nan) while out_i2 keeps its seed.

**Criteria:**

- Mathematical correctness: with endpoints (-DBL_MAX,0)-(DBL_MAX,0) against the unit circle the call returns ok=0, count=0, i1=(nan,nan) and i2=(8,8); a NaN p1 and a NaN center keep both seeds (7,7) and (8,8). The mechanism is that nscad/src/geometry/Geometry.cpp:828-829 writes both hits before the finiteness check at nscad/src/geometry/Geometry.cpp:831-834.
- Numerical stability and determinism: identical bodies at -O0 and -O2 (verify.md:30-31).
- 2D CAD scale: the finite envelope case is correct (Item 15); the mutation appears only on the overflow path.
- Kernel simplicity: the local-temp pattern that the sibling intersection routines use is missing here.
- Kernel Design Tree consistency: Tree-2.2 (explicit failure signals, out-parameters untouched on failure) and Tree-3.1 (sibling agreement) are contradicted.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, contradicted). EV:SOURCE Tree-3.1 (non-pending, contradicted).

**Evidence:** EV:MEASURED evidence/vf_gtc_core-O0.txt:57 EV:MEASURED evidence/vf_gtc_core-O2.txt:57 EV:MEASURED evidence/vf_gtc_core-O0.txt:55-56 EV:MEASURED evidence/vf_gtc_core-O0.txt:78 EV:MEASURED evidence/vf_gtc_lines-O0.txt:15-16 EV:SOURCE nscad/src/geometry/Geometry.cpp:820-836 EV:SOURCE nscad/include/nscad/geometry.hpp:539-543 EV:SOURCE LES-GEOMETRY-009 EV:SOURCE Tree-2.2 EV:SOURCE Tree-3.1

**Sources:** internal.md:46, internal.md:53, internal.md:58, internal.md:66, internal.md:73; passes/probe-matrix/b4/cells.md:60; passes/siblings/report.md:22, passes/siblings/report.md:47; passes/copy-sweep/report.md:31, passes/copy-sweep/report.md:41; verify.md:43, verify.md:50, verify.md:56; research.md:823-893.

## Item 8 - intersect_circle_circle writes out_i1 on the overflow failure path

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

## Item 9 - aliasing out_i1 with out_i2 silently loses the first hit

**Verdict:** DEFECT

**Difference:** clear_defect; undocumented contract. No header in nscad/include/nscad/geometry.hpp:539-553 states an aliasing precondition for the two out-parameters, and no surveyed system documents an out-parameter aliasing rule (research.md:823-893, research.md:947-1000). When the caller passes the same object as out_i1 and out_i2, intersect_line_circle and intersect_circle_circle return out_count 2 while the single object holds the second hit, so the first hit is lost without any signal. The three siblings behave the same way, so this is a shared API gap and not a sibling disagreement; the owner decision is between documenting an aliasing precondition and detecting the alias.

**Criteria:**

- Mathematical correctness: on the unit line-circle pair the aliased call returns ok=1, count=2 and both=(1,0); on the unit circle-circle pair it returns ok=1, count=2 and both=(0.5,-0.8660254037844386). The second write at nscad/src/geometry/Geometry.cpp:829 and nscad/src/geometry/Geometry.cpp:879 overwrites the first.
- Numerical stability and determinism: identical bodies at -O0 and -O2 (verify.md:30-31).
- 2D CAD scale: independent of scale.
- Kernel simplicity: the two writes are unconditional, so nothing in the function can observe the alias.
- Kernel Design Tree consistency: Tree-3.1 is followed (all three siblings agree); no non-pending branch states an aliasing contract, so the item carries Tree: none for the contract itself.

**Tree:** Tree: none - no non-pending branch covers out-parameter aliasing; Tree-3.1 is followed because the three siblings share the outcome.

**Evidence:** EV:MEASURED evidence/vf_gtc_core-O0.txt:59 EV:MEASURED evidence/vf_gtc_core-O2.txt:59 EV:MEASURED evidence/vf_gtc_core-O0.txt:75 EV:MEASURED evidence/vf_gtc_core-O2.txt:75 EV:REFERENCE evidence/vf_gtc_oracle.ref.txt:14-17 EV:SOURCE nscad/src/geometry/Geometry.cpp:828-830 EV:SOURCE nscad/src/geometry/Geometry.cpp:877-880 EV:SOURCE nscad/include/nscad/geometry.hpp:539-553

**Sources:** internal.md:47, internal.md:49; passes/probe-matrix/b4/cells.md:61, passes/probe-matrix/b5/cells.md:61; passes/siblings/report.md:46-48; verify.md:44, verify.md:46, verify.md:98-100; research.md:823-893, research.md:947-1000.

## Item 10 - the three reach tests restate detail::length_reaches inline

**Verdict:** DEFECT

**Difference:** clear_defect. detail::length_reaches is the shared GEOMETRIC_EPS reach predicate (nscad/src/internal/tolerance.hpp:58-62), and the same-file sibling intersect_segments calls the shared parameter helper while intersect_line_circle and intersect_circle_circle restate the reach rule three times as h > radius + GEOMETRIC_EPS, dist > r1 + r2 + GEOMETRIC_EPS and dist < abs(r1 - r2) - GEOMETRIC_EPS. The measured windows agree with the helper on every probed case, so there is no numeric difference today; the defect is the missing shared predicate required by Tree-1.3 and LES-POLICY-004, and no header or doc comment states that the inline spelling is intended. ezdxf spells its tangent tests once with abs_tol (research.md:1292-1299, https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/circle.py), which is the same single-predicate shape.

**Criteria:**

- Mathematical correctness: a miss of 0.5*GEOMETRIC_EPS and of GEOMETRIC_EPS is accepted and a miss of 2*GEOMETRIC_EPS is rejected on the line-circle, external circle-circle and internal circle-circle tests, and length_reaches returns 1, 1 and 0 on the same three pairs.
- Numerical stability and determinism: identical bodies at -O0 and -O2 (verify.md:30-31).
- 2D CAD scale: the reach window is the 1e-6 m GEOMETRIC_EPS at every scale; the envelope line-circle at x=1e8 returns two hits.
- Kernel simplicity: three private copies of one boundary convention.
- Kernel Design Tree consistency: Tree-1.3 (one boundary convention, one shared helper) is contradicted; LES-POLICY-004 and LES-POLICY-012 are the records behind it.

**Tree:** EV:SOURCE Tree-1.3 (non-pending, contradicted).

**Evidence:** EV:MEASURED evidence/vf_gtc_core-O0.txt:61-69 EV:MEASURED evidence/vf_gtc_core-O2.txt:61-69 EV:MEASURED evidence/gtc_helpers-O0.txt:13-25 EV:MEASURED evidence/gtc_les-O0.txt:23 EV:SOURCE nscad/src/geometry/Geometry.cpp:815 EV:SOURCE nscad/src/geometry/Geometry.cpp:851-854 EV:SOURCE nscad/src/internal/tolerance.hpp:58-62 EV:SOURCE LES-POLICY-004 EV:SOURCE LES-POLICY-012 EV:SOURCE Tree-1.3

**Sources:** internal.md:60-61; passes/helpers/report.md:46, passes/helpers/report.md:50; passes/copy-sweep/report.md:25; verify.md:52; research.md:1292-1299.

## Item 11 - finite tessellation matches the sagitta-driven precedents and keeps the caller endpoints

**Verdict:** CORRECT

**Difference:** cleaner_in_nscad. ezdxf counts segments from the sagitta with arc_segment_count and yields equally spaced angles (research.md:342-364, https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/arc.py), lyon derives the flattening step from 2*acos((r - tolerance)/r) (research.md:444-470, https://docs.rs/lyon_geom/latest/src/lyon_geom/arc.rs.html), Open CASCADE distributes points by deflection (research.md:482-490) and Boost.Geometry uses a fixed point count per circle (research.md:492-511). NSCAD derives the step from the same chord-error relation, clamps the step count to [2, 256] and writes the caller endpoints exactly, so consecutive segments join without a gap; the closed result does not repeat the first point and a missing bulge reads as 0, as the header states.

**Criteria:**

- Mathematical correctness: the open unit semicircle returns 13 points from (0,0) to (2,0) with the arc midpoint (1,-1); the closed square with one unit semicircle returns 15 points; an empty bulge span returns the 4 square vertices; the oracle arc_mid, radius and center are WITHIN with abs 0.
- Numerical stability and determinism: identical bodies at -O0 and -O2 (verify.md:30-31); the envelope tessellation has a maximum radial deviation of 1.4901161193847656e-08, one ulp of 1e8.
- 2D CAD scale: the envelope semicircle (-1e8,0)-(1e8,0) tessellates to 257 points with exact endpoints and the midpoint (0,-1e8).
- Kernel simplicity: one step rule, one clamp, one endpoint rule.
- Kernel Design Tree consistency: Tree-1.1 (dimensioned tolerance) and Tree-4.1.4 (one bulge classifier for every consumer) are followed.

**Tree:** EV:SOURCE Tree-1.1 (non-pending, followed). EV:SOURCE Tree-4.1.4 (non-pending, followed).

**Evidence:** EV:MEASURED evidence/vf_gtc_core-O0.txt:14 EV:MEASURED evidence/vf_gtc_core-O2.txt:14 EV:MEASURED evidence/vf_gtc_core-O0.txt:27 EV:MEASURED evidence/vf_gtc_core-O0.txt:36-38 EV:REFERENCE evidence/vf_gtc_oracle.ref.txt:22-28 EV:MEASURED evidence/gtc_om_env-O0.txt:16-17 EV:MEASURED evidence/gtc_les-O0.txt:13-16 EV:SOURCE nscad/include/nscad/geometry.hpp:597-603 EV:SOURCE nscad/include/nscad/geometry.hpp:611-618 EV:SOURCE nscad/src/geometry/Geometry.cpp:745-781 EV:SOURCE Tree-1.1 EV:SOURCE Tree-4.1.4

**Sources:** internal.md:50; passes/siblings/report.md:18; passes/oracle-math/report.md:20-22; verify.md:48; research.md:342-364, research.md:444-470, research.md:482-511.

## Item 12 - the 256-step cap overrides the requested chord error at the envelope

**Verdict:** DESIGN_DECISION

**Difference:** design_choice. The header at nscad/include/nscad/geometry.hpp:616-617 states that the step count is clamped to [2, 256], that below the cap max_chord_error is the sagitta bound and that at the cap max_chord_error is not guaranteed. Below the cap the measured sagitta stays under the default 0.01 m (nscad/include/nscad/policy.hpp:48); at the cap the requested bound is not delivered, and no surveyed system documents a comparable hard step cap for a sagitta-driven flattening (research.md:342-364, research.md:444-470, research.md:492-511). The owner decision is whether a cap may override a requested error bound at the 1e8 envelope.

**Design source:** a header contract: EV:SOURCE nscad/include/nscad/geometry.hpp:616-617 states the [2, 256] clamp and that max_chord_error is not guaranteed at the cap.

**Criteria:**

- Mathematical correctness: R=1000 quarter circle gives n=177 with sag 0.0099568900344676418 and the R=1e8 short arc gives n=178 with sag 0.0099747837465225444, both under the 0.01 m bound; the R=1e8 quarter circle and the envelope semicircle return 257 points, the cap.
- Numerical stability and determinism: identical bodies at -O0 and -O2 (verify.md:30-31).
- 2D CAD scale: at R=1e8 m the cap is reached for a semicircle, and by the step rule the sagitta of one step is R*(1 - cos(sweep/(2*steps))); with steps=256 and sweep=pi this is far above the requested 0.01 m. That is arithmetic from the step rule, not a measurement: the evidence folder holds no measured sagitta at the cap.
- Kernel simplicity: one clamp keeps the point count bounded for every input.
- Kernel Design Tree consistency: Tree-1.3 forbids a hidden floor or cap that silently overrides a requested error bound; the cap is documented in the header, so the branch is not contradicted, but the requested bound is not delivered at the envelope.

**Tree:** EV:SOURCE Tree-1.3 (non-pending, not contradicted because the cap is documented).

**Evidence:** EV:MEASURED evidence/gtc_les-O0.txt:13-15 EV:MEASURED evidence/gtc_les-O2.txt:13-15 EV:MEASURED evidence/gtc_om_env-O0.txt:16-17 EV:MEASURED evidence/gtc_om_env-O2.txt:16-17 EV:SOURCE nscad/include/nscad/geometry.hpp:616-617 EV:SOURCE nscad/include/nscad/policy.hpp:48 EV:SOURCE nscad/src/geometry/Geometry.cpp:757-766 EV:SOURCE Tree-1.3

**Sources:** passes/lessons/report.md:19-21, passes/lessons/report.md:26; passes/oracle-math/report.md:36; research.md:342-364, research.md:444-470, research.md:492-511.

## Item 13 - arc_segment_bounds returns the exact box of a finite arc segment

**Verdict:** CORRECT

**Difference:** cleaner_in_nscad. ezdxf builds the arc box from the endpoints plus the quarter-angle points that pass the arc-range test (research.md:642-660, https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/arc.py) and lyon from the endpoints plus the local x and y extrema (research.md:680-724, https://docs.rs/lyon_geom/latest/src/lyon_geom/arc.rs.html). NSCAD evaluates the four cardinal directions in the chord frame and adds a point only when it lies strictly inside the open sweep, with no angular slack, which the body comment at nscad/src/geometry/Geometry.cpp:705-719 states; a direction just outside the arc has its extreme at an endpoint that is already in the box.

**Criteria:**

- Mathematical correctness: the unit semicircle box is min (0,-1) max (2,0) and matches the arc midpoint (1,-1) of the oracle with abs 0; the negative bulge gives min (0,0) max (2,1); a tiny bulge 1e-7 is Straight with min y 0.
- Numerical stability and determinism: identical bodies at -O0 and -O2 (verify.md:30-31).
- 2D CAD scale: the envelope semicircle box is min (-1e8,-1e8) max (1e8,0).
- Kernel simplicity: one loop over four directions, no second tolerance.
- Kernel Design Tree consistency: Tree-1.1 (dimensioned tolerance, none used here) and Tree-4.1.4 (one bulge classifier) are followed.

**Tree:** EV:SOURCE Tree-1.1 (non-pending, followed). EV:SOURCE Tree-4.1.4 (non-pending, followed).

**Evidence:** EV:MEASURED evidence/vf_gtc_core-O0.txt:14 EV:MEASURED evidence/vf_gtc_core-O2.txt:14 EV:MEASURED evidence/vf_gtc_core-O0.txt:46 EV:MEASURED evidence/vf_gtc_core-O0.txt:24-25 EV:REFERENCE evidence/vf_gtc_oracle.ref.txt:24-28 EV:MEASURED evidence/gtc_om_env-O0.txt:15 EV:SOURCE nscad/src/geometry/Geometry.cpp:692-723 EV:SOURCE nscad/include/nscad/geometry.hpp:610 EV:SOURCE Tree-1.1 EV:SOURCE Tree-4.1.4

**Sources:** internal.md:52; passes/siblings/report.md:19; passes/oracle-math/report.md:21; passes/helpers/report.md:52; verify.md:49; research.md:642-660, research.md:680-724.

## Item 14 - is_angle_on_arc is a CCW range test with ANGLE_EPS slack that fails closed

**Verdict:** CORRECT

**Difference:** cleaner_in_nscad. ezdxf tests (angle - start) % 360 <= span + ANGLE_TOL_DEG with ANGLE_TOL_DEG = 1e-12 degrees and treats a span of at least 360 - tol as a full circle (research.md:728-746, https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/arc.py); QCAD normalises the angles to [0, 2 pi) (research.md:803-819, http://qcad.org/api/classes/RArc/). NSCAD normalises through normalize_angle, adds ANGLE_EPS = 1e-9 rad slack on both ends and treats start == end as a full circle, as the header at nscad/include/nscad/geometry.hpp:554-555 states; a NaN or +Inf angle returns false.

**Criteria:**

- Mathematical correctness: angle 0.5 on [0,1] is on the arc, angle 2 is off, start and end are on, a NaN angle and a +Inf angle are off; 1+0.5*ANGLE_EPS stays on and 1+2*ANGLE_EPS is off.
- Numerical stability and determinism: identical bodies at -O0 and -O2 (verify.md:30-31).
- 2D CAD scale: normalize_angle(1e7) is 2.707543636322236 and is_angle_on_arc accepts that neighbourhood, so large stored angles work.
- Kernel simplicity: one modulo test with one angular slack.
- Kernel Design Tree consistency: Tree-1.4 (deterministic reduction through the (hi, lo) remainder path) is followed because normalize_angle uses reduce_pio2; Tree-2.1 is followed for the NaN and Inf angles.

**Tree:** EV:SOURCE Tree-1.4 (non-pending, followed). EV:SOURCE Tree-2.1 (non-pending, followed).

**Evidence:** EV:MEASURED evidence/vf_gtc_core-O0.txt:81 EV:MEASURED evidence/vf_gtc_core-O2.txt:81 EV:MEASURED evidence/gtc_helpers-O0.txt:26-27 EV:MEASURED evidence/gtc_les-O0.txt:29 EV:SOURCE nscad/src/geometry/Geometry.cpp:784-792 EV:SOURCE nscad/include/nscad/geometry.hpp:554-555 EV:SOURCE nscad/include/nscad/policy.hpp:27 EV:SOURCE Tree-1.4 EV:SOURCE Tree-2.1

**Sources:** passes/siblings/report.md:21; passes/helpers/report.md:51; passes/lessons/report.md:32; research.md:728-746, research.md:803-819.

## Item 15 - intersect_line_circle returns the exact finite hits with a distance-based reach window

**Verdict:** CORRECT

**Difference:** cleaner_in_nscad. ezdxf projects the closest point and applies an absolute tangent tolerance abs_tol = 1e-10 with no relative term (research.md:823-857, research.md:1292-1299, https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/circle.py) and Open CASCADE separates cross intersections from tangential intersection segments with Tol = 1e-6 (research.md:897-926). NSCAD decides by distances: a miss of at most GEOMETRIC_EPS = 1e-6 m touches and two hits closer than GEOMETRIC_EPS are one point, as the body comment at nscad/src/geometry/Geometry.cpp:807-811 states, and a collapsed chord is rejected with MIN_LEN_SQ.

**Criteria:**

- Mathematical correctness: the unit line (-2,0)-(2,0) returns count 2 at (-1,0) and (1,0); a miss of 0.5*GEOMETRIC_EPS and of GEOMETRIC_EPS returns count 1 and a miss of 2*GEOMETRIC_EPS returns false with the seeds kept; a chord length of 1e-6 passes and the next representable value below fails.
- Numerical stability and determinism: identical bodies at -O0 and -O2 (verify.md:30-31).
- 2D CAD scale: at x=1e8 the call returns two hits at (99999999,0) and (100000001,0).
- Kernel simplicity: one projection, one distance test, one merge test.
- Kernel Design Tree consistency: Tree-1.1 (dimensioned tolerances, MIN_LEN_SQ for the squared length) and Tree-2.1 (non-finite rejection first) are followed.

**Tree:** EV:SOURCE Tree-1.1 (non-pending, followed). EV:SOURCE Tree-2.1 (non-pending, followed).

**Evidence:** EV:MEASURED evidence/vf_gtc_core-O0.txt:54 EV:MEASURED evidence/vf_gtc_core-O2.txt:54 EV:MEASURED evidence/vf_gtc_core-O0.txt:61-62 EV:MEASURED evidence/gtc_helpers-O0.txt:14-17 EV:MEASURED evidence/gtc_les-O0.txt:19-23 EV:MEASURED evidence/gtc_om_env-O0.txt:18 EV:SOURCE nscad/src/geometry/Geometry.cpp:795-818 EV:SOURCE nscad/include/nscad/policy.hpp:26 EV:SOURCE nscad/include/nscad/policy.hpp:34 EV:SOURCE Tree-1.1 EV:SOURCE Tree-2.1

**Sources:** internal.md:53; passes/siblings/report.md:22; passes/oracle-math/report.md:25; passes/lessons/report.md:18-20; verify.md:50; research.md:823-857, research.md:897-926, research.md:1292-1299.

## Item 16 - intersect_circle_circle returns the exact finite hits and rejects concentric circles

**Verdict:** CORRECT

**Difference:** cleaner_in_nscad. ezdxf returns no point for concentric circles, detects external and internal tangency with an absolute tolerance and otherwise returns the two chord points (research.md:947-1000, https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/circle.py); CGAL tags the multiplicity of each intersection point (research.md:1034-1044). NSCAD rejects centers closer than GEOMETRIC_EPS, applies the same GEOMETRIC_EPS reach windows on the external and internal sides and merges two hits closer than GEOMETRIC_EPS into one point.

**Criteria:**

- Mathematical correctness: unit circles at (0,0) and (1,0) return count 2 at (0.5,0.8660254037844386) and (0.5,-0.8660254037844386), and the oracle reports abs at most 5.01754e-17 with ulp 0 and WITHIN on all four coordinates; the tangent case returns count 1 at (1,0).
- Numerical stability and determinism: identical bodies at -O0 and -O2 (verify.md:30-31).
- 2D CAD scale: at the envelope the call returns two hits with left y 86602540.378443867.
- Kernel simplicity: one distance test, two reach tests, one merge test.
- Kernel Design Tree consistency: Tree-1.1 and Tree-2.1 are followed.

**Tree:** EV:SOURCE Tree-1.1 (non-pending, followed). EV:SOURCE Tree-2.1 (non-pending, followed).

**Evidence:** EV:MEASURED evidence/vf_gtc_core-O0.txt:71 EV:MEASURED evidence/vf_gtc_core-O2.txt:71 EV:MEASURED evidence/vf_gtc_core-O0.txt:74 EV:REFERENCE evidence/vf_gtc_oracle.ref.txt:14-17 EV:MEASURED evidence/gtc_helpers-O0.txt:18-25 EV:MEASURED evidence/gtc_om_env-O0.txt:19 EV:SOURCE nscad/src/geometry/Geometry.cpp:838-876 EV:SOURCE nscad/include/nscad/policy.hpp:26 EV:SOURCE Tree-1.1 EV:SOURCE Tree-2.1

**Sources:** internal.md:54; passes/siblings/report.md:23; passes/oracle-math/report.md:26; verify.md:51; research.md:947-1000, research.md:1034-1044.

## Item 17 - intersect_line_arc filters the circle hits by the arc range and keeps the seeds on failure

**Verdict:** CORRECT

**Difference:** cleaner_in_nscad. ezdxf intersects the line with the supporting circle and then filters the points by the arc range (research.md:1084-1113, https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/arc.py); research.md:1443-1445 records that no other surveyed system documents the filtering rule itself. NSCAD does the same through intersect_line_circle and is_angle_on_arc and writes the out-parameters only after a hit survives the filter, so a NaN input and a DBL_MAX overflow both leave the seeds untouched, unlike Items 7 and 8.

**Criteria:**

- Mathematical correctness: the unit line against the right semicircle returns count 1 at (1,0) and leaves the unused seed (8,8); a NaN p1 and DBL_MAX endpoints return false with both seeds kept.
- Numerical stability and determinism: identical bodies at -O0 and -O2 (verify.md:30-31).
- 2D CAD scale: inherits the envelope behaviour of Item 15.
- Kernel simplicity: two calls and a local array, no second intersection formula.
- Kernel Design Tree consistency: Tree-2.2 (out-parameters untouched on failure) and Tree-3.1 are followed.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, followed). EV:SOURCE Tree-3.1 (non-pending, followed).

**Evidence:** EV:MEASURED evidence/vf_gtc_core-O0.txt:77-79 EV:MEASURED evidence/vf_gtc_core-O2.txt:77-79 EV:MEASURED evidence/vf_gtc_lines-O0.txt:14-16 EV:MEASURED evidence/gtc_helpers-O0.txt:31 EV:SOURCE nscad/src/geometry/Geometry.cpp:889-918 EV:SOURCE nscad/include/nscad/geometry.hpp:549-553 EV:SOURCE LES-GEOMETRY-009 EV:SOURCE Tree-2.2 EV:SOURCE Tree-3.1

**Sources:** passes/siblings/report.md:24; passes/copy-sweep/report.md:30; passes/helpers/report.md:56; verify.md:50; research.md:1084-1113, research.md:1443-1445.

## Item 18 - the callers publish the unit defects on the in-memory path

**Verdict:** DEFECT

**Difference:** clear_defect; undocumented contract. detail::hatch_loops calls tessellate_polyline at nscad/src/hatch/HatchLoops.cpp:82 and CadEntity::bounds expands arc_segment_bounds at nscad/src/geometry/Entity.cpp:42, so both publish the results of Items 3, 4, 5 and 6. Neither caller states a non-finite rule: nscad/src/geometry/Entity.cpp:31-43 documents only that the chord box is used unless the segment is an arc. No surveyed system documents a hatch-loop or entity-bounds rule for a poisoned bulge (research.md:1447-1451).

**Criteria:**

- Mathematical correctness: hatch_loops returns err 0 with 15 vertices for the closed square with an excess NaN, +Inf or -Inf bulge and err 0 with 4 vertices when the first bulge is NaN or +Inf, while a NaN first vertex is rejected with err 1; CadEntity::bounds returns the chord box min y 0 max x 2 for a NaN, +Inf or -Inf bulge and a non-empty box with max x 1.7976931348623157e+308 for a DBL_MAX p2.
- Numerical stability and determinism: identical bodies at -O0 and -O2 (verify.md:30-31).
- 2D CAD scale: the finite semicircle keeps min y -1 in both callers.
- Kernel simplicity: the callers add no gate of their own, so the unit defects reach them unchanged.
- Kernel Design Tree consistency: Tree-3.2 (a copy in a direct caller is fixed in the same step as the unit) applies; Tree-2.2 is contradicted through the callers.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, contradicted). EV:SOURCE Tree-3.2 (non-pending, applies to the caller copies).

**Evidence:** EV:MEASURED evidence/vf_gtc_callers-O0.txt:14-20 EV:MEASURED evidence/vf_gtc_callers-O2.txt:14-20 EV:MEASURED evidence/vf_gtc_callers-O0.txt:22-27 EV:MEASURED evidence/vf_gtc_callers-O2.txt:22-27 EV:MEASURED evidence/gtc_ci-O0.txt:13-21 EV:SOURCE nscad/src/hatch/HatchLoops.cpp:80-83 EV:SOURCE nscad/src/geometry/Entity.cpp:31-43 EV:SOURCE Tree-2.2 EV:SOURCE Tree-3.2

**Sources:** internal.md:64, internal.md:76-79; passes/copy-sweep/report.md:23, passes/copy-sweep/report.md:26; passes/caller-impact/report.md:14, passes/caller-impact/report.md:16, passes/caller-impact/report.md:23-24; verify.md:54, verify.md:55, verify.md:59, verify.md:60; research.md:1447-1451.

## Item 19 - no listed test drives the verified defect paths

**Verdict:** DEFECT

**Difference:** clear_defect. The existing-tests pass read the eleven test files that call the unit functions and found no assertion that drives tessellate_polyline with a NaN vertex, a NaN bulge or an excess NaN bulge, arc_segment_bounds with a NaN bulge or a DBL_MAX p2, tessellate_bulge with a NaN endpoint, or the seeded out-parameters of intersect_line_circle and intersect_circle_circle on the overflow and alias paths. The NaN and Inf assertions in nscad/tests/geometry/bulge.cpp:343-352 and nscad/tests/geometry/bulge_arc_math.cpp:319-327 call bulge_kind, bulge_midpoint and bulge_segment_length, and the input-gate tests at nscad/tests/input_gate/geometry_non_finite.cpp:119-124 assert only the false return and the count, never the out-parameters. Without such tests the fixes of Items 1 to 10 would not be pinned.

**Criteria:**

- Mathematical correctness: the measured values that no test pins are the 2-point NaN-carrying result, the 13-point and 15-point excess-bulge results, the chord box and the out_i1 overwrite.
- Numerical stability and determinism: every cited probe printed identical bodies at -O0 and -O2 (verify.md:30-31).
- 2D CAD scale: the DBL_MAX overflow paths are the untested ones; the envelope paths are covered by finite tests.
- Kernel simplicity: one input-gate test file per failure channel would close the gap.
- Kernel Design Tree consistency: Tree-3.2 requires that tests pinning wrong behaviour are rewritten in the same step; LES-POLICY-011 is the record behind it.

**Tree:** EV:SOURCE Tree-3.2 (non-pending, applies).

**Evidence:** EV:MEASURED evidence/vf_gtc_core-O0.txt:28-31 EV:MEASURED evidence/vf_gtc_core-O0.txt:47-49 EV:MEASURED evidence/vf_gtc_core-O0.txt:57 EV:MEASURED evidence/vf_gtc_core-O0.txt:73 EV:MEASURED evidence/vf_gtc_callers-O0.txt:14-20 EV:SOURCE nscad/tests/geometry/bulge.cpp:343-352 EV:SOURCE nscad/tests/geometry/bulge_arc_math.cpp:319-327 EV:SOURCE nscad/tests/geometry/bulge_polyline_shapes.cpp:209-250 EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:119-124 EV:SOURCE LES-POLICY-011 EV:SOURCE Tree-3.2

**Sources:** passes/existing-tests/report.md:13-24, passes/existing-tests/report.md:27-33; verify.md:37-60; research.md:1447-1451.

## Item 20 - internal statements about the stored path that verify.md does not cover

**Verdict:** INSUFFICIENT_EVIDENCE

**Difference:** not classified. The caller-impact and copy-sweep passes state that the database gate rejects a NaN or +Inf bulge, an excess NaN bulge and a DBL_MAX endpoint before the chord box is reached (passes/caller-impact/report.md:18, passes/copy-sweep/report.md:20) and that snap and trim read the hits only after a true return, so the mutated out-parameters of Items 7 and 8 stay unpublished (passes/caller-impact/report.md:15, passes/copy-sweep/report.md:30-31). verify.md has no row for these statements, so their behaviour is not VERIFIED and no verdict, design decision or action row is derived from them.

**Criteria:**

- Mathematical correctness: not assessed; the statements were not re-measured by the verifier.
- Numerical stability and determinism: not assessed.
- 2D CAD scale: not assessed.
- Kernel simplicity: not assessed.
- Kernel Design Tree consistency: Tree-3.2 would apply to the stored-path copies once the behaviour is verified.

**Tree:** Tree: none - the behaviour is not VERIFIED in verify.md, so no branch is cited as a contract.

**Evidence:** none - the behaviour is not VERIFIED in verify.md.

**Sources:** passes/caller-impact/report.md:15, passes/caller-impact/report.md:18; passes/copy-sweep/report.md:20, passes/copy-sweep/report.md:30-31; verify.md:37-60.

## NA_JUSTIFIED cells

# NA_JUSTIFIED cells: ga-tessellate-curves

| cell_id | pass | file |
|---|---|---|

verify.md:91-94 records that na-justified.md lists no cell id, so there is no NA_JUSTIFIED cell to accept or reject and no coverage gap arises from this file. verify.md:83-89 records that the coverage sweep found no gap.

## Action Items

| ID | Kind | Target | Summary | Source |
|---|---|---|---|---|
| ACT-GEOMETRY-076 | DEFECT | nscad/src/geometry/Geometry.cpp:671-678 | tessellate_polyline returns a 2-point result that carries the NaN or +/-Inf vertex coordinate instead of rejecting the input, while arc_segment_bounds returns an empty box and bulge_midpoint returns NaN on the same input; undocumented contract: the header at nscad/include/nscad/geometry.hpp:597-603 states neither a non-finite vertex rule nor a failure signal | Item 1, verify.md:37, verify.md:47, internal.md:34-35 |
| ACT-GEOMETRY-077 | DEFECT | nscad/src/geometry/Geometry.cpp:726-743 | tessellate_bulge returns the chord {p1, p2} with the non-finite endpoint coordinate inside it; undocumented contract: the header at nscad/include/nscad/geometry.hpp:611-615 names a non-finite bulge and tolerance but not a non-finite endpoint | Item 2, verify.md:38, verify.md:58, internal.md:42-45 |
| ACT-GEOMETRY-078 | DEFECT | nscad/src/geometry/Geometry.cpp:730-743 | a NaN, +Inf or -Inf bulge tessellates to the finite two-point chord (0,0)-(2,0) while bulge_midpoint, bulge_segment_length, bulge_segment_area and bulge_ring_signed_area return quiet NaN on the same input; the header at nscad/include/nscad/geometry.hpp:611-615 and nscad/tests/geometry/bulge_polyline_shapes.cpp:209-250 pin the fallback, so the owner decision is between rewriting header and test and amending Tree-2.2 | Item 3, verify.md:39, verify.md:48, internal.md:36-37 |
| ACT-GEOMETRY-079 | DEFECT | nscad/src/geometry/Geometry.cpp:671-684 | tessellate_polyline keeps the 15-point semicircle tessellation of the closed square and the 13-point tessellation of the open span when an excess NaN, +Inf or -Inf bulge is present, while bulge_ring_signed_area returns NaN on the same span; undocumented contract: the header states that a missing bulge reads as 0 and does not state the excess-span rule. The same defect is already tracked as ACT-GEOMETRY-072 | Item 4, verify.md:40, verify.md:48, internal.md:38 |
| ACT-GEOMETRY-080 | DEFECT | nscad/src/geometry/Geometry.cpp:692-704 | arc_segment_bounds returns the non-empty chord box min (0,0) max (2,0) for a NaN, +Inf or -Inf bulge on finite endpoints, while bulge_kind is Degenerate, bulge_arc fails and bulge_midpoint returns NaN; undocumented contract: the declaration at nscad/include/nscad/geometry.hpp:610 has no doc comment. The same defect is already tracked as ACT-GEOMETRY-070 | Item 5, verify.md:41, verify.md:49, internal.md:40-41 |
| ACT-GEOMETRY-081 | DEFECT | nscad/src/geometry/Geometry.cpp:692-704 | arc_segment_bounds returns the non-empty chord box with max x 1.7976931348623157e+308 for a DBL_MAX p2 with bulge 1, although the body comment at nscad/src/geometry/Geometry.cpp:693 states that overflow is a failure; undocumented contract: the declaration states no overflow rule | Item 6, verify.md:42, verify.md:60, internal.md:39 |
| ACT-GEOMETRY-082 | DEFECT | nscad/src/geometry/Geometry.cpp:820-836 | intersect_line_circle with DBL_MAX endpoints returns false, sets out_count 0 and writes out_i1 as (nan,nan) while out_i2 keeps its seed, because both hits are written before the finiteness check; undocumented contract: the header at nscad/include/nscad/geometry.hpp:539-543 does not state that the out-parameters are preserved | Item 7, verify.md:43, verify.md:50, internal.md:46 |
| ACT-GEOMETRY-083 | DEFECT | nscad/src/geometry/Geometry.cpp:866-886 | intersect_circle_circle with radii DBL_MAX returns false, sets out_count 0 and writes out_i1 as (nan,nan) while out_i2 keeps its seed; undocumented contract: the header at nscad/include/nscad/geometry.hpp:544-548 does not state that the out-parameters are preserved | Item 8, verify.md:45, verify.md:51, internal.md:48 |
| ACT-GEOMETRY-084 | DEFECT | nscad/src/geometry/Geometry.cpp:828-830 | aliasing out_i1 with out_i2 keeps out_count 2 while the single object holds the second hit, so the first hit is lost without a signal; undocumented contract: no header in nscad/include/nscad/geometry.hpp:539-553 states an aliasing precondition. The owner decision is between documenting a precondition and detecting the alias | Item 9, verify.md:44, verify.md:46, internal.md:47 |
| ACT-GEOMETRY-085 | DEFECT | nscad/src/geometry/Geometry.cpp:815 | intersect_line_circle and intersect_circle_circle restate the GEOMETRIC_EPS reach rule inline at three sites instead of calling detail::length_reaches; the measured windows agree with the helper, so there is no numeric difference today | Item 10, verify.md:52, internal.md:60-61 |
| ACT-GEOMETRY-086 | DESIGN_DECISION | nscad/include/nscad/geometry.hpp:616-617 | the step count is clamped to [2, 256] and at the cap the requested max_chord_error is not guaranteed; at R=1e8 m the cap is reached for a semicircle, so the owner must decide whether a documented cap may override a requested error bound at the envelope | Item 12, passes/lessons/report.md:19-21, passes/oracle-math/report.md:36 |
| ACT-GEOMETRY-087 | DEFECT | nscad/src/hatch/HatchLoops.cpp:80-83 | detail::hatch_loops keeps the 15-vertex semicircle loop when an excess NaN, +Inf or -Inf bulge is present and returns the 4-vertex square when the first bulge is NaN or +Inf, publishing Items 3 and 4; undocumented contract: the caller states no non-finite bulge rule | Item 18, verify.md:54, verify.md:59, internal.md:76 |
| ACT-GEOMETRY-088 | DEFECT | nscad/src/geometry/Entity.cpp:31-43 | CadEntity::bounds returns the finite chord box min y 0 max x 2 for an in-memory NaN, +Inf or -Inf bulge and a non-empty box with max x 1.7976931348623157e+308 for a DBL_MAX p2, publishing Items 5 and 6; undocumented contract: the caller states no non-finite bulge rule. The same defect is already tracked as ACT-GEOMETRY-071 | Item 18, verify.md:55, verify.md:60, internal.md:77 |
| ACT-GEOMETRY-089 | TEST_GAP | nscad/tests/input_gate/geometry_non_finite.cpp:119-124 | no listed test drives tessellate_polyline with a NaN vertex, a NaN bulge or an excess NaN bulge, arc_segment_bounds with a NaN bulge or a DBL_MAX p2, tessellate_bulge with a NaN endpoint, or the seeded out-parameters of intersect_line_circle and intersect_circle_circle on the overflow and alias paths, so the fixes of Items 1 to 10 would not be pinned | Item 19, passes/existing-tests/report.md:27-33, verify.md:37-60 |
