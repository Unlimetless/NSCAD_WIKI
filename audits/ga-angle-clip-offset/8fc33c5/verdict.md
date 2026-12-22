# Verdict: ga-angle-clip-offset

Cross-comparator report for unit ga-angle-clip-offset (audits/units.json id ga-angle-clip-offset, card wiki/sources/mod-geometry.md). Kernel commit 8fc33c51f252636e5f4cd4167f5174f526ff78a2. Report file audits/ga-angle-clip-offset/8fc33c5/verdict.md.

## Scope

- Inputs read in full: internal.md (Format: staged-index-v2), passes/<id>/report.md for the nine passes, passes/probe-matrix/b1/cells.md, passes/probe-matrix/b2/cells.md, research.md, verify.md, na-justified.md, and lessons.md (Kernel Design Tree plus every LES- record).
- No probe was run in this stage. Every runtime claim cites a measured line that verify.md or internal.md already cites, from audits/ga-angle-clip-offset/8fc33c5/evidence/.
- nscad/ and the NSCAD_WIKI repository were not modified.

## Method

- Every item compares the verified NSCAD behaviour with the external 2D CAD systems and geometric kernels quoted in research.md. No external behaviour is used that research.md does not quote.
- Verification status is carried forward from verify.md. No CONTRADICTED or INSUFFICIENT_EVIDENCE row of verify.md is treated as established fact.
- Five fixed criteria are applied to every item: mathematical correctness; numerical stability and determinism; 2D CAD scale (1e-6 m to 1e8 m coordinate envelope); kernel simplicity; Kernel Design Tree consistency.
- Kernel Design Tree branch 4.1.3 covers this unit and is pending, so it carries no contract and is never cited. A covering non-pending branch is cited with a Tree source tag in the Tree line of the item; an item without such a branch carries the line Tree: none - <reason>.

## Item 1 - normalize_angle reduces modulo the rounded double TWO_PI and the error reaches production callers

**Verdict:** DEFECT

**Difference:** clear_defect. NSCAD reduces with std::fmod(rad, TWO_PI) against the stored double, while the only documented external intervals belong to angle functions (Boost.Geometry azimuth -pi..pi, PostGIS ST_Azimuth 0..2pi, Open CASCADE 0..PI and -PI..PI) and no researched system documents a standalone wrapping function (research.md:325-332, research.md:750-751). The interval choice [0, 2*pi) is a legitimate design choice; the accuracy of the reduction is not.

**Criteria:**

- Mathematical correctness: at input 1e7 the function returns 2.7075436367120531 while the true 2*pi remainder is 2.707543636322236, abs 3.89817e-10 rad, ulp 877790. At input TWO_PI it returns 0 while the true remainder of that double is 6.283185307179586, a full turn.
- Numerical stability and determinism: the output is identical at -O0 and -O2 and deterministic on the measured platform, but the error grows with the turn count. The sibling detail::reduce_large_angle returns the true remainder 2.707543636322236 at the same input, so the two reducers in the same kernel disagree.
- 2D CAD scale: at radius MAX_COORDINATE the remainder error moves results beyond GEOMETRIC_EPS (1e-6 m). Measured deltas: grip and snap midpoint 0.073187116533517838 m, selection and block explode start grip 0.016393661499023438 m, hatch first segment 0.0018357336521148682 m, trim start grip 0.016217827796936035 m. add_arc rejects a valid arc with error 5 because the kernel span 7.1018302350012164e-10 is below ANGLE_EPS while the true span 1.1000000910144081e-09 is above it, and bounds of that arc is the full envelope box instead of a local box.
- Kernel simplicity: the inline fmod is a second reduction rule beside the shared Payne-Hanek helper; calling the shared helper is the simpler kernel.
- Kernel Design Tree consistency: Tree-1.4 forbids reduction by a rounded fmod(2*pi) and LES-MATH-001 states the same rule. The measured behaviour contradicts both, so it is not a design choice grounded in that branch.

**Tree:** EV:SOURCE Tree-1.4 (non-pending, contradicted). Unit branch 4.1.3 is pending and carries no contract.

**Evidence:** EV:MEASURED evidence/vf_gaco_core-O0.txt:13 EV:MEASURED evidence/vf_gaco_core-O2.txt:13 EV:REFERENCE evidence/vf_gaco_na.ref.txt:9 EV:REFERENCE evidence/vf_gaco_na.ref.txt:10 EV:REFERENCE evidence/vf_gaco_na.ref.txt:13 EV:MEASURED evidence/vf_gaco_callers-O0.txt:13-21 EV:MEASURED evidence/vf_gaco_callers-O2.txt:13-21 EV:SOURCE nscad/src/geometry/Geometry.cpp:260-266 EV:SOURCE nscad/include/nscad/geometry.hpp:517-518 EV:SOURCE nscad/src/internal/angle_reduce.hpp:33 EV:SOURCE nscad/include/nscad/policy.hpp:26-27 EV:SOURCE LES-MATH-001 EV:SOURCE LES-MATH-009

**Sources:** internal.md:43, internal.md:50, internal.md:55, internal.md:56, internal.md:63, internal.md:80-84 (oracle-math:F-1, siblings:F-1, helpers:F-1, lessons:F-1, copy-sweep:F-1, caller-impact:F-1 to caller-impact:F-5); passes/oracle-math/report.md:30; passes/siblings/report.md:41; passes/helpers/report.md:83; passes/lessons/report.md:56; passes/copy-sweep/report.md:40; passes/caller-impact/report.md:76-84; verify.md:43, verify.md:46, verify.md:50, verify.md:51, verify.md:52, verify.md:57-61 (all VERIFIED); research.md:325-332, research.md:750-751.

**Note on LES-MATH-009:** that record lists the surviving std::fmod call as a determinism exception that must be listed with file and line. It does not license the remainder error, and Tree-1.4 and LES-MATH-001 forbid the reduction itself.

## Item 2 - clip_line_to_box accepts a box with a non-finite corner

**Verdict:** DEFECT

**Difference:** clear_defect. QCAD clipToXY sets both endpoints invalid when the line is entirely outside the box (research.md:343-345), GEOS states that its rectangle clip is not guaranteed to return valid results (research.md:386) and Shapely returns an empty collection for input that does not overlap the bounds (research.md:404-405). NSCAD promises the stronger rule in its own header, false for non-finite input, and its Bounds2D siblings fail closed on the same box, so accepting the box is a defect and not a documented trade-off.

**Criteria:**

- Mathematical correctness: a box with a NaN corner has no defined region, yet the function returns intersects=true and enter (-1,5) for a box whose min_pt.x is NaN.
- Numerical stability and determinism: the output is identical at -O0 and -O2, but four of the eight Inf corner drives measure hit=1 and four measure hit=0, so the outcome depends on which corner is poisoned.
- 2D CAD scale: the acceptance is independent of magnitude; at envelope scale every clip against a corrupted box silently succeeds.
- Kernel simplicity: one finite-corner gate, already file-local in Bounds.cpp, aligns the function with its siblings.
- Kernel Design Tree consistency: Tree-2.1 requires non-finite rejection before any numeric comparison for bounds query operations, and LES-GEOMETRY-007 requires a query on a box with a non-finite corner to fail closed. Both are contradicted.

**Tree:** EV:SOURCE Tree-2.1 (non-pending, contradicted).

**Evidence:** EV:CELL F04.box.C1 evidence/vf_gaco_core EV:CELL F04.box.C2 evidence/vf_gaco_core EV:MEASURED evidence/vf_gaco_core-O0.txt:15-26 EV:MEASURED evidence/vf_gaco_core-O2.txt:15-26 EV:MEASURED evidence/vf_gaco_core-O0.txt:30-32 EV:MEASURED evidence/vf_gaco_core-O2.txt:30-32 EV:MEASURED evidence/vf_gaco_sweep2-O0.txt:13 EV:MEASURED evidence/vf_gaco_sweep2-O2.txt:13 EV:SOURCE nscad/src/geometry/Geometry.cpp:274-276 EV:SOURCE nscad/include/nscad/geometry.hpp:510-511 EV:SOURCE nscad/src/geometry/Bounds.cpp:63-80 EV:SOURCE Tree-2.1 EV:SOURCE LES-GEOMETRY-007

**Sources:** internal.md:33, internal.md:34, internal.md:51, internal.md:64 (probe-matrix:F-1, probe-matrix:F-2, siblings:F-2, copy-sweep:F-2); passes/probe-matrix/b1/cells.md:85-86; passes/siblings/report.md:43; passes/copy-sweep/report.md:42; verify.md:38, verify.md:39, verify.md:47, verify.md:53 (all VERIFIED); research.md:343-345, research.md:386, research.md:404-405.

## Item 3 - clip_line_to_box returns a NaN hit for a DBL_MAX span

**Verdict:** DEFECT

**Difference:** clear_defect. The header requires false for overflowing output (nscad/include/nscad/geometry.hpp:510-511), yet the function returns intersects=true with NaN enter.x and exit.x while the exact edge hits are (-1,0) and (1,0). No researched system documents a NaN success for a rectangle clip.

**Criteria:**

- Mathematical correctness: dx = p2.x - p1.x overflows to +Inf, so t0 * dx is not finite and enter.x = p1.x + t0 * dx is NaN; the clamp at the end of the function passes NaN through and the hit is still reported as true.
- Numerical stability and determinism: identical at -O0 and -O2; a NaN result is returned as a valid hit, so every caller that trusts intersects receives a non-finite point.
- 2D CAD scale: the DBL_MAX span is outside the 1e8 m envelope, but the header states the failure rule for overflowing output, so the contract is documented and violated. Inside the envelope dx stays finite and the path is unaffected.
- Kernel simplicity: one finiteness test on enter and exit before returning true is enough.
- Kernel Design Tree consistency: Tree-2.2 requires an explicit failure signal instead of a NaN success, and the sibling principle of LES-GEOMETRY-009 is that a boolean geometry routine does not publish a hit unless every success check has passed.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, contradicted).

**Evidence:** EV:CELL F04.p1.C5 evidence/vf_gaco_core EV:MEASURED evidence/vf_gaco_core-O0.txt:27-28 EV:MEASURED evidence/vf_gaco_core-O2.txt:27-28 EV:REFERENCE evidence/vf_gaco_clip.ref.txt:17 EV:REFERENCE evidence/vf_gaco_clip.ref.txt:24 EV:SOURCE nscad/src/geometry/Geometry.cpp:283-284 EV:SOURCE nscad/src/geometry/Geometry.cpp:309-317 EV:SOURCE nscad/include/nscad/geometry.hpp:510-511 EV:SOURCE Tree-2.2 EV:SOURCE LES-GEOMETRY-009

**Sources:** internal.md:35, internal.md:44, internal.md:52, internal.md:65 (probe-matrix:F-3, oracle-math:F-2, siblings:F-3, copy-sweep:F-3); passes/probe-matrix/b1/cells.md:87; passes/oracle-math/report.md:32; passes/siblings/report.md:45; passes/copy-sweep/report.md:44; verify.md:40, verify.md:44, verify.md:48, verify.md:54 (all VERIFIED); research.md:352-377, research.md:756-757.

## Item 4 - clip_line_to_box finite clipping matches the exact reference

**Verdict:** CORRECT

**Difference:** design_choice; undocumented contract. NSCAD implements Liang-Barsky, the algorithm named by QCAD (research.md:343-345), and returns the two box-edge points. The header states only the failure rule, so the finite contract is an undocumented contract.

**Design source:** mathematical invariant, stated in full: for a segment p1-p2 and an axis-aligned box, the clipped segment is the set of p1 + t * (p2 - p1) for t in [t0, t1], where t0 and t1 are the Liang-Barsky window bounds of the segment against the four box edges, and its endpoints lie on the box boundary.

**Criteria:**

- Mathematical correctness: the finite clip of (-1,5)-(11,5) against [0,10]x[0,10] measures enter (0,5) and exit (10,5), matching the exact intersection with the left and right box edges.
- Numerical stability and determinism: identical at -O0 and -O2; the parameters t0 and t1 stay inside the initial [0, 1] window.
- 2D CAD scale: the finite path is exact at the measured coordinates and keeps t inside [0, 1], so no scale-dependent cancellation appears in the finite case.
- Kernel simplicity: one clip_edge lambda shared by the four edges.
- Kernel Design Tree consistency: Tree-2.1 is satisfied for the finite path because p1 and p2 are gated with finite_pt before any comparison.

**Tree:** EV:SOURCE Tree-2.1 (non-pending, consistent).

**Evidence:** EV:MEASURED evidence/vf_gaco_core-O0.txt:14 EV:MEASURED evidence/vf_gaco_core-O2.txt:14 EV:REFERENCE evidence/vf_gaco_clip.ref.txt:10-11 EV:SOURCE nscad/src/geometry/Geometry.cpp:269-317 EV:SOURCE nscad/include/nscad/geometry.hpp:510-511 EV:SOURCE Tree-2.1

**Sources:** passes/oracle-math/report.md:22; passes/lessons/report.md:20, passes/lessons/report.md:36; verify.md:72 (VERIFIED); research.md:343-345, research.md:352-377.

## Item 5 - extend_segment drops the requested extension when the length overflows

**Verdict:** DEFECT

**Difference:** clear_defect; undocumented contract. PostGIS ST_LineExtend documents extension of a line by a distance along the line (research.md:446-456). NSCAD returns the input endpoints, so the requested extension is silently dropped. The declaration of extend_segment carries no doc comment, so the overflow behaviour is an undocumented contract.

**Criteria:**

- Mathematical correctness: the length of (0,0)-(DBL_MAX,0) overflows to +Inf, the unit vector v / len collapses to (0,0) and both extended endpoints equal the input endpoints. Measured: (0,0) and (DBL_MAX,0) while the closed-form first endpoint (-1,0) is at distance 1 from the origin.
- Numerical stability and determinism: identical at -O0 and -O2; the sibling Point2D::normalized of the same vector returns NaN, so the two paths of the kernel disagree on the same overflow.
- 2D CAD scale: the DBL_MAX span is outside the 1e8 m envelope. The envelope precondition is documented for segments_overlap (nscad/include/nscad/geometry.hpp:500-501) but not for extend_segment, so nothing tells a caller that this input is out of contract.
- Kernel simplicity: one std::isfinite(len) test before the divide, exactly as Point2D::normalized already does.
- Kernel Design Tree consistency: Tree-2.2 forbids a silent fallback on a degenerate path and LES-GEOMETRY-008 requires NaN when the length is non-finite. Both are contradicted.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, contradicted).

**Evidence:** EV:CELL F05.p2.C5 evidence/vf_gaco_core EV:MEASURED evidence/vf_gaco_core-O0.txt:33 EV:MEASURED evidence/vf_gaco_core-O2.txt:33 EV:REFERENCE evidence/vf_gaco_ext.ref.txt:9 EV:MEASURED evidence/vf_gaco_sweep2-O0.txt:14 EV:MEASURED evidence/vf_gaco_sweep2-O2.txt:14 EV:SOURCE nscad/src/geometry/Geometry.cpp:320-328 EV:SOURCE nscad/include/nscad/geometry.hpp:512-513 EV:SOURCE nscad/include/nscad/geometry.hpp:500-501 EV:SOURCE nscad/src/geometry/Point.cpp:23-32 EV:SOURCE Tree-2.2 EV:SOURCE LES-GEOMETRY-008

**Sources:** internal.md:38, internal.md:45, internal.md:53, internal.md:66 (probe-matrix:F-4, oracle-math:F-3, siblings:F-4, copy-sweep:F-4); passes/probe-matrix/b2/cells.md:65; passes/oracle-math/report.md:34; passes/siblings/report.md:47; passes/copy-sweep/report.md:46; verify.md:41, verify.md:45, verify.md:49, verify.md:55 (all VERIFIED); research.md:446-456, research.md:753-754.

## Item 6 - extend_segment finite extension matches the exact reference

**Verdict:** CORRECT

**Difference:** design_choice; undocumented contract. The distance-based semantics match PostGIS ST_LineExtend, which extends forwards and backwards by the given distances along the line (research.md:451-455). The declaration of extend_segment carries no doc comment.

**Design source:** mathematical invariant, stated in full: with u = (p2 - p1) / |p2 - p1|, the extended endpoints are p1 - d1 * u and p2 + d2 * u; each lies on the supporting line of the segment at distance |d1| respectively |d2| from its original endpoint.

**Criteria:**

- Mathematical correctness: extend of (0,0)-(10,0) by 1 m measures (-1,0) and (11,0), matching the exact reference distance of 11 for the second endpoint.
- Numerical stability and determinism: identical at -O0 and -O2; the finite path divides by a finite length.
- 2D CAD scale: the finite path holds at the measured coordinates and inside the envelope, where the length stays finite.
- Kernel simplicity: one length, one unit vector, two scaled offsets.
- Kernel Design Tree consistency: Tree-2.2 is satisfied for the finite path; the failure signal is missing only on the overflow path of Item 5.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, consistent for the finite path).

**Evidence:** EV:MEASURED evidence/vf_gaco_core-O0.txt:33 EV:MEASURED evidence/vf_gaco_core-O2.txt:33 EV:REFERENCE evidence/vf_gaco_ext.ref.txt:12 EV:SOURCE nscad/src/geometry/Geometry.cpp:320-328 EV:SOURCE Tree-2.2

**Sources:** passes/oracle-math/report.md:24; passes/lessons/report.md:50; verify.md:73 (VERIFIED); research.md:446-456.

## Item 7 - extend_segment treats a length below GEOMETRIC_EPS as degenerate

**Verdict:** DESIGN_DECISION

**Difference:** design_choice; undocumented contract. PostGIS ignores duplicate points and does not add a point for a zero distance (research.md:452-455). NSCAD returns the input endpoints for any segment shorter than GEOMETRIC_EPS (1e-6 m), which is the lower end of the documented 2D CAD scale. The rule is not stated on the extend_segment declaration, so it is an undocumented contract that needs an owner decision: document the rule or gate it explicitly.

**Design source:** EV:SOURCE nscad/include/nscad/policy.hpp:126-127 (header contract of policy::is_zero, which compares |a| <= eps with eps defaulting to GEOMETRIC_EPS at nscad/include/nscad/policy.hpp:26).

**Criteria:**

- Mathematical correctness: a segment shorter than the coordinate resolution of the kernel has no reliable direction, so the extension is dropped instead of being computed from noise. Measured: a segment of length 5e-7 returns the input endpoints because policy::is_zero(len) is true.
- Numerical stability and determinism: identical at -O0 and -O2; the gate is a single comparison against a dimensioned tolerance.
- 2D CAD scale: GEOMETRIC_EPS is 1e-6 m, the documented lower end of the envelope, so the gate sits exactly at the scale boundary.
- Kernel simplicity: one is_zero call, no extra state.
- Kernel Design Tree consistency: Tree-1.1 requires tolerances to carry a physical dimension; comparing a length in metres against GEOMETRIC_EPS in metres is consistent with that branch.

**Tree:** EV:SOURCE Tree-1.1 (non-pending, consistent).

**Evidence:** EV:MEASURED evidence/vf_gaco_core-O0.txt:33 EV:MEASURED evidence/vf_gaco_core-O2.txt:33 EV:SOURCE nscad/src/geometry/Geometry.cpp:323-326 EV:SOURCE nscad/include/nscad/policy.hpp:26-27 EV:SOURCE nscad/include/nscad/policy.hpp:126-127 EV:SOURCE Tree-1.1

**Sources:** passes/siblings/report.md:23, passes/siblings/report.md:59; passes/lessons/report.md:38; verify.md:73 (VERIFIED); research.md:452-455.

## Item 8 - offset_polygon_variable finite variable offset matches the exact miter reference

**Verdict:** CORRECT

**Difference:** design_choice. Clipper2 re-queries the offset distance per vertex through DeltaCallback64 (research.md:551-563) and GRASS GIS v.buffer takes a per-feature distance (research.md:628-660); Boost.Geometry, GEOS and R polyclip use one constant distance per call (research.md:733-741). NSCAD takes one inset per edge and uses the larger of the two absolute edge distances at a corner, which its header documents.

**Design source:** EV:SOURCE nscad/include/nscad/polygon_offset.hpp:54-58 (header contract of offset_edges: distances[i] is the shift of the edge from vertex i to the next vertex, the last edge closes the ring, and the corner distance is the larger of the two absolute edge distances).

**Criteria:**

- Mathematical correctness: offset of a 10 m square with insets [1,1,1,1] measures first vertex (1,1), matching the exact miter reference.
- Numerical stability and determinism: identical at -O0 and -O2; the non-finite vertex gate and the finite result gate are applied before the result is returned.
- 2D CAD scale: the miter reference is exact at the measured coordinates and the result vertices are checked for finiteness.
- Kernel simplicity: one gate loop plus one delegation to offset_edges.
- Kernel Design Tree consistency: Tree-2.1 is satisfied for the finite path because every vertex and every used inset is checked before the offset.

**Tree:** EV:SOURCE Tree-2.1 (non-pending, consistent for the finite path).

**Evidence:** EV:MEASURED evidence/vf_gaco_core-O0.txt:34 EV:MEASURED evidence/vf_gaco_core-O2.txt:34 EV:REFERENCE evidence/vf_gaco_oe.ref.txt:9-10 EV:SOURCE nscad/src/geometry/Geometry.cpp:331-354 EV:SOURCE nscad/include/nscad/polygon_offset.hpp:54-58 EV:SOURCE Tree-2.1

**Sources:** passes/oracle-math/report.md:26; verify.md:74 (VERIFIED); research.md:546-563, research.md:628-660, research.md:733-741.

## Item 9 - offset_polygon_variable validates only the first n insets

**Verdict:** DEFECT

**Difference:** clear_defect; undocumented contract. A span longer than the vertex count is accepted: insets [1,1,1,1] plus one excess NaN, +Inf or -Inf entry return a 4-vertex offset, while a NaN inside the first n entries returns empty. The inline contract at nscad/src/geometry/Geometry.cpp:338 states that non-finite input or overflow is a failure and never a NaN success, and the header at nscad/include/nscad/polygon_offset.hpp:54-58 states only the short-span rule, so the excess-entry behaviour is an undocumented contract.

**Criteria:**

- Mathematical correctness: the returned polygon is the exact miter offset of the first n insets, so no wrong geometry is produced; the defect is that a non-finite entry past the vertex count is neither rejected nor documented.
- Numerical stability and determinism: identical at -O0 and -O2; the gate loop stops at n, so the outcome depends on the position of the non-finite entry.
- 2D CAD scale: the inconsistency is independent of magnitude and therefore holds at every envelope scale.
- Kernel simplicity: one loop bound or one size check makes the gate cover the whole span.
- Kernel Design Tree consistency: Tree-2.1 requires non-finite input to be rejected before any numeric comparison, and Tree-2.2 forbids a silent fallback on a misuse path. Both are contradicted for entries past n.

**Tree:** EV:SOURCE Tree-2.1 EV:SOURCE Tree-2.2 (both non-pending, both contradicted).

**Evidence:** EV:CELL F06.C11 evidence/vf_gaco_core EV:MEASURED evidence/vf_gaco_core-O0.txt:34 EV:MEASURED evidence/vf_gaco_core-O2.txt:34 EV:MEASURED evidence/vf_gaco_core-O0.txt:40 EV:MEASURED evidence/vf_gaco_core-O2.txt:40 EV:REFERENCE evidence/vf_gaco_oe.ref.txt:9-10 EV:SOURCE nscad/src/geometry/Geometry.cpp:331-354 EV:SOURCE nscad/include/nscad/polygon_offset.hpp:54-58 EV:SOURCE Tree-2.1 EV:SOURCE Tree-2.2

**Sources:** internal.md:39, internal.md:67 (probe-matrix:F-5, copy-sweep:F-5); passes/probe-matrix/b2/cells.md:66; passes/copy-sweep/report.md:48; passes/siblings/report.md:61; verify.md:42, verify.md:56 (VERIFIED); research.md:747-748.

## Item 10 - signed_area finite results match the signed-area precedents

**Verdict:** CORRECT

**Difference:** cleaner_in_nscad; undocumented contract. CGAL returns a signed area (research.md:26-36), Clipper2 accumulates a signed shoelace and returns 0.0 for fewer than three points (research.md:37-73), the Rust crate geo exposes signed and unsigned area separately (research.md:75-113) and Boost.Geometry returns a magnitude with zero area for too-short rings (research.md:115-138). NSCAD matches the signed convention and the short-span zero, and subtracts the anchor vertex so that intermediate magnitudes stay at polygon extent scale, which the raw-product accumulation of Clipper2 does not do. The declaration of signed_area carries no doc comment.

**Design source:** mathematical invariant, stated in full: for a closed ring the signed area is one half of the sum over i of (p_i - p_0) cross (p_{i+1} - p_0); it is positive for a counter-clockwise ring, negative for a clockwise ring and zero for fewer than three points.

**Criteria:**

- Mathematical correctness: a CCW 2 by 5 rectangle measures 10, the CW rectangle -10, the triangle (1,1),(5,1),(1,4) 6 and a two-point span 0, all matching the independent reference.
- Numerical stability and determinism: identical at -O0 and -O2; the fan around vertex 0 keeps intermediate magnitudes at the extent of the polygon instead of the square of the coordinate magnitude.
- 2D CAD scale: the anchor subtraction is the property that keeps the area accurate at large coordinate magnitudes inside the envelope.
- Kernel simplicity: one loop over the fan, no special cases beyond the n < 3 early return.
- Kernel Design Tree consistency: Tree-1.1 is satisfied because no area is compared against a linear epsilon; Tree 4.1.3 is pending.

**Tree:** EV:SOURCE Tree-1.1 (non-pending, consistent).

**Evidence:** EV:MEASURED evidence/vf_gaco_area2-O0.txt:13 EV:MEASURED evidence/vf_gaco_area2-O2.txt:13 EV:REFERENCE evidence/vf_gaco_area2.ref.txt:9 EV:REFERENCE evidence/vf_gaco_area2.ref.txt:12 EV:SOURCE nscad/src/geometry/Geometry.cpp:239-253 EV:SOURCE nscad/include/nscad/geometry.hpp:522 EV:SOURCE Tree-1.1

**Sources:** passes/oracle-math/report.md:16; passes/existing-tests/report.md:21-27; verify.md:68 (VERIFIED); research.md:26-36, research.md:37-73, research.md:75-113, research.md:115-138, research.md:173-183.

## Item 11 - signed_area of a ring with a non-finite vertex

**Verdict:** DESIGN_DECISION

**Difference:** design_choice; undocumented contract. Geometry::signed_area returns NaN for a ring with a NaN vertex, while the sibling Polygon2D::signed_area returns 0, which its own header documents (nscad/include/nscad/geometry.hpp:603-604). The declaration of Geometry::signed_area states nothing, so the NaN rule is an undocumented contract that needs an owner decision: document the NaN contract on the declaration or align the two functions.

**Design source:** EV:SOURCE Tree-2.2 (misuse and degenerate-input paths return quiet NaN rather than an arbitrary finite sentinel), with EV:SOURCE LES-INTERNAL-002 as the record behind that branch.

**Criteria:**

- Mathematical correctness: a ring with a NaN vertex has no defined area; NaN is the honest value and 0 would assert an area that does not exist.
- Numerical stability and determinism: identical at -O0 and -O2; NaN propagates without a division.
- 2D CAD scale: independent of magnitude.
- Kernel simplicity: no gate is needed; the gap is documentation, not a second rule.
- Kernel Design Tree consistency: Tree-2.2 supports the NaN result. Tree-3.1 covers sibling methods on the same type and does not cover a static Geometry function against a Polygon2D method, so the sibling difference is not a Tree-3.1 violation.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, consistent).

**Evidence:** EV:MEASURED evidence/vf_gaco_area2-O0.txt:13 EV:MEASURED evidence/vf_gaco_area2-O2.txt:13 EV:SOURCE nscad/src/geometry/Geometry.cpp:239-253 EV:SOURCE nscad/include/nscad/geometry.hpp:522 EV:SOURCE nscad/include/nscad/geometry.hpp:603-604 EV:SOURCE Tree-2.2 EV:SOURCE LES-INTERNAL-002

**Sources:** passes/siblings/report.md:15, passes/siblings/report.md:51; passes/helpers/report.md:87; verify.md:69 (VERIFIED); research.md:759-760.

## Item 12 - angle range and coincident-point convention

**Verdict:** CORRECT

**Difference:** design_choice. The (-pi, pi] range matches Boost.Geometry azimuth (research.md:215) and Open CASCADE AngleWithRef (research.md:243); PostGIS returns NULL for coincident points (research.md:226) while NSCAD returns 0, which its header documents. QCAD states the unit but no interval (research.md:189-197).

**Design source:** EV:SOURCE nscad/include/nscad/geometry.hpp:515-516 (header contract: direction from 'from' to 'to' in (-pi, pi], 0 when the points coincide).

**Criteria:**

- Mathematical correctness: east measures 0, north pi/2, west pi, south -pi/2 and coincident points 0, matching the atan2 definition and the documented range.
- Numerical stability and determinism: identical at -O0 and -O2; the values match the independent reference within 1 ULP on the axis and diagonal cases.
- 2D CAD scale: atan2 of a difference vector is scale-free; the measured axis and diagonal directions are exact.
- Kernel simplicity: one atan2 call, no branch.
- Kernel Design Tree consistency: no non-pending branch covers the numeric range of angle; Tree 4.1.3 is pending.

**Tree:** Tree: none - no non-pending branch states the numeric range of the angle function; unit branch 4.1.3 is pending.

**Evidence:** EV:MEASURED evidence/vf_gaco_area2-O0.txt:14 EV:MEASURED evidence/vf_gaco_area2-O2.txt:14 EV:SOURCE nscad/src/geometry/Geometry.cpp:256-257 EV:SOURCE nscad/include/nscad/geometry.hpp:515-516

**Sources:** passes/oracle-math/report.md:18; passes/siblings/report.md:17; verify.md:70 (VERIFIED); research.md:189-197, research.md:215, research.md:226, research.md:243, research.md:263-272.

## Item 13 - angle of a non-finite from-point returns a finite direction

**Verdict:** DEFECT

**Difference:** clear_defect; undocumented contract. A +Inf from-point measures pi and a -Inf from-point measures 0, so a non-finite input produces a finite direction, while the header states only the range and the coincident rule. No researched 2D kernel documents a numeric angle for a zero-length operand (research.md:762-763); Open CASCADE raises ConstructionError for a direction whose magnitude is at most Resolution (research.md:246), and std::atan2 documents NaN on a domain error (research.md:317-319). The sibling is_angle_on_arc already fails closed on NaN, measuring 0.

**Criteria:**

- Mathematical correctness: the direction from a point at infinity is undefined; pi and 0 are fabricated values, not results.
- Numerical stability and determinism: identical at -O0 and -O2; the value depends on the sign of the infinite coordinate, so two invalid inputs give two different finite answers.
- 2D CAD scale: the input is outside the envelope, but the function has neither a gate nor a documented precondition, so a caller has no way to know that the input is out of contract.
- Kernel simplicity: one finite gate on both points, as clip_line_to_box already applies at nscad/src/geometry/Geometry.cpp:271-272.
- Kernel Design Tree consistency: Tree-2.2 forbids a finite result from an Inf input, the class of clamping an Inf query onto a finite value. Tree-2.1 does not name angle, and unit branch 4.1.3 is pending.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, contradicted).

**Evidence:** EV:MEASURED evidence/vf_gaco_area2-O0.txt:14 EV:MEASURED evidence/vf_gaco_area2-O2.txt:14 EV:SOURCE nscad/src/geometry/Geometry.cpp:256-257 EV:SOURCE nscad/src/geometry/Geometry.cpp:271-272 EV:SOURCE nscad/include/nscad/geometry.hpp:515-516 EV:SOURCE Tree-2.2 EV:SOURCE LES-INTERNAL-002

**Sources:** passes/siblings/report.md:17, passes/siblings/report.md:31, passes/siblings/report.md:55; passes/lessons/report.md:44; verify.md:70, verify.md:71 (VERIFIED); research.md:246, research.md:317-319, research.md:762-763.

## Item 14 - normalize_angle_range.cpp pins the stored-TWO_PI fold

**Verdict:** DEFECT

**Difference:** clear_defect. NormalizeAngle_TwoPi and NormalizeAngle_FourPi require normalize_angle(TWO_PI) and normalize_angle(2*TWO_PI) to be near 0, which pins the defective fold of Item 1. LES-POLICY-011 and Tree-3.2 require a test that pins a defective value to be rewritten in the same step as the fix.

**Criteria:**

- Mathematical correctness: the assertion requires 0 where the true remainder of the double TWO_PI is 6.283185307179586.
- Numerical stability and determinism: the assertion freezes the fmod result at both optimisation levels, so a correct reducer would fail the suite.
- 2D CAD scale: the pinned value is the one that produces the full-turn error of Item 1.
- Kernel simplicity: a range or oracle-based assertion replaces the exact-value assertion without adding kernel code.
- Kernel Design Tree consistency: Tree-3.2 requires the pinning test to be rewritten in the same step as the fix.

**Tree:** EV:SOURCE Tree-3.2 (non-pending, contradicted).

**Evidence:** EV:MEASURED evidence/vf_gaco_core-O0.txt:13 EV:MEASURED evidence/vf_gaco_core-O2.txt:13 EV:REFERENCE evidence/vf_gaco_na.ref.txt:13 EV:SOURCE nscad/tests/geometry/normalize_angle_range.cpp:35-49 EV:SOURCE nscad/src/geometry/Geometry.cpp:260-266 EV:SOURCE LES-POLICY-011 EV:SOURCE Tree-3.2

**Sources:** internal.md:86 (existing-tests:F-1); passes/existing-tests/report.md:39, passes/existing-tests/report.md:51; verify.md:62 (VERIFIED); research.md:750-751.

## Item 15 - the verified defect paths are not driven by any listed test

**Verdict:** DEFECT

**Difference:** clear_defect. The internal auditor records that no listed test asserts clip_line_to_box success on a NaN or Inf box corner, a DBL_MAX clip span, extend_segment of a DBL_MAX segment, offset_polygon_variable with an excess NaN or Inf inset, or normalize_angle at 1e7 (passes/existing-tests/report.md:55). The verifier did not re-measure that coverage statement; the defect behaviour itself is VERIFIED at verify.md:38-42.

**Criteria:**

- Mathematical correctness: not applicable; the item is about test coverage of the verified defects of Items 1, 2, 3, 5 and 9.
- Numerical stability and determinism: the measured defect lines are identical at -O0 and -O2, so a test that drives them is level independent.
- 2D CAD scale: the untested paths are exactly the scale-end and non-finite drives of the envelope.
- Kernel simplicity: the drives belong in the existing input-gate test file, not in new kernel code.
- Kernel Design Tree consistency: Tree-3.2 requires the whole surface of a fix to be swept, and a fix without a driving test leaves the defect unpinned.

**Tree:** EV:SOURCE Tree-3.2 (non-pending, contradicted).

**Evidence:** EV:MEASURED evidence/vf_gaco_core-O0.txt:15-40 EV:MEASURED evidence/vf_gaco_core-O2.txt:15-40 EV:SOURCE nscad/tests/input_gate/geometry_non_finite.cpp:161-181 EV:SOURCE nscad/tests/geometry/geometry_primitives.cpp:283-370 EV:SOURCE LES-POLICY-011 EV:SOURCE Tree-3.2

**Sources:** internal.md:33-39; passes/existing-tests/report.md:43, passes/existing-tests/report.md:55; verify.md:38-42, verify.md:80; research.md:756-757.

## Item 16 - copy-sweep statement that no other candidate reconstructs the Liang-Barsky hit

**Verdict:** INSUFFICIENT_EVIDENCE

**Difference:** not classified. verify.md:75 records that the sweep result of passes/copy-sweep/sweep.tsv was not re-measured, so the statement is not established fact and is not used by any item above.

**Criteria:**

- Mathematical correctness: not assessed; the underlying sweep was not re-measured.
- Numerical stability and determinism: not assessed.
- 2D CAD scale: not assessed.
- Kernel simplicity: not assessed.
- Kernel Design Tree consistency: Tree: none - the statement is not established, and unit branch 4.1.3 is pending.

**Sources:** internal.md:65; passes/copy-sweep/report.md:44; verify.md:75.

## Item 17 - caller-impact contract rows that were not re-measured

**Verdict:** INSUFFICIENT_EVIDENCE

**Difference:** not classified. verify.md:76 records that the caller contracts for fillet_lines, stretch_grip of an arc end grip, bulge_to_arc, angle_on_ccw_arc nearest snap, the signed_area callers and the polygon boolean areas were not re-measured. They are not treated as established fact and are not used by any item above.

**Criteria:**

- Mathematical correctness: not assessed; the caller contracts were not re-measured.
- Numerical stability and determinism: not assessed.
- 2D CAD scale: not assessed.
- Kernel simplicity: not assessed.
- Kernel Design Tree consistency: Tree: none - the rows are not established, and unit branch 4.1.3 is pending.

**Sources:** internal.md:68-79; passes/caller-impact/report.md:21-70; verify.md:76.

## NA_JUSTIFIED cells

# NA_JUSTIFIED cells: ga-angle-clip-offset

| cell_id | pass | file |
|---|---|---|

verify.md:94 records that na-justified.md lists no NA_JUSTIFIED cell, so there is no id to accept or reject and no coverage gap arises from this file.

## Action Items

| ID | Kind | Target | Summary | Source |
|---|---|---|---|---|
| ACT-GEOMETRY-044 | DEFECT | nscad/src/geometry/Geometry.cpp:261 | normalize_angle reduces with std::fmod against the rounded double TWO_PI: at 1e7 the result is 3.89817e-10 rad (ulp 877790) off the true 2*pi remainder and at TWO_PI it returns 0 against the true remainder 6.283185307179586; the error moves grip, snap, selection, block explode, hatch, arc validation, bounds and trim results beyond GEOMETRIC_EPS at MAX_COORDINATE; Tree-1.4 and LES-MATH-001 forbid the rounded fmod(2*pi) reduction | Item 1, verify.md:43, internal.md:43 |
| ACT-GEOMETRY-045 | DEFECT | nscad/src/geometry/Geometry.cpp:274-276 | clip_line_to_box returns intersects=true for a Bounds2D with a NaN or Inf corner while the header requires false for non-finite input and Bounds2D::contains and intersects fail closed on the same box; four of the eight Inf corner drives hit and four miss | Item 2, verify.md:38, internal.md:33 |
| ACT-GEOMETRY-046 | DEFECT | nscad/src/geometry/Geometry.cpp:309-317 | clip_line_to_box of a DBL_MAX span returns intersects=true with NaN enter and exit while the header requires false for overflowing output; the exact edge hits are (-1,0) and (1,0) | Item 3, verify.md:40, internal.md:35 |
| ACT-GEOMETRY-047 | DEFECT | nscad/src/geometry/Geometry.cpp:320-328 | extend_segment returns the input endpoints when the segment length overflows to +Inf, so the requested extension is dropped while the sibling Point2D::normalized returns NaN; undocumented contract: the declaration states no overflow rule and no envelope precondition | Item 5, verify.md:41, internal.md:38 |
| ACT-GEOMETRY-048 | DEFECT | nscad/src/geometry/Geometry.cpp:256-257 | angle of a non-finite from-point returns a finite direction (+Inf from-point measures pi, -Inf from-point measures 0) while the sibling is_angle_on_arc fails closed on NaN; undocumented contract: the header states only the range and the coincident rule | Item 13, verify.md:70 |
| ACT-GEOMETRY-049 | DEFECT | nscad/src/geometry/Geometry.cpp:335-341 | offset_polygon_variable validates only the first n insets, so a NaN, +Inf or -Inf entry past the vertex count returns a 4-vertex offset against the inline contract that non-finite input is a failure; undocumented contract: polygon_offset.hpp:54-58 states only the short-span rule, and the twin loop sits at nscad/src/polygon/PolygonOffset.cpp:956-969 | Item 9, verify.md:42, internal.md:39 |
| ACT-GEOMETRY-050 | DESIGN_DECISION | nscad/src/geometry/Geometry.cpp:239-253 | Geometry::signed_area returns NaN for a ring with a non-finite vertex while the sibling Polygon2D::signed_area returns the documented 0; undocumented contract: the declaration at nscad/include/nscad/geometry.hpp:522 states no rule; owner decision: document the NaN contract or align the two functions | Item 11, verify.md:69 |
| ACT-GEOMETRY-051 | DESIGN_DECISION | nscad/src/geometry/Geometry.cpp:324 | extend_segment returns the input endpoints for a segment shorter than GEOMETRIC_EPS because policy::is_zero(len) is true; undocumented contract: the sub-eps rule is not stated on the declaration; owner decision: document the rule or gate it explicitly | Item 7, verify.md:73 |
| ACT-GEOMETRY-052 | TEST_GAP | nscad/tests/geometry/normalize_angle_range.cpp:35-49 | NormalizeAngle_TwoPi and NormalizeAngle_FourPi pin the stored-TWO_PI fold produced at nscad/src/geometry/Geometry.cpp:261 and must be rewritten in the same step as the normalize_angle fix | Item 14, verify.md:62, internal.md:86 |
| ACT-GEOMETRY-053 | TEST_GAP | nscad/tests/input_gate/geometry_non_finite.cpp:161-181 | no listed test drives a NaN or Inf box corner, a DBL_MAX clip span, a DBL_MAX extend segment or an excess NaN inset, so the fixes at nscad/src/geometry/Geometry.cpp:261, 274-276, 309-317, 320-328 and 335-341 would not be pinned | Item 15, verify.md:38, internal.md:33 |
