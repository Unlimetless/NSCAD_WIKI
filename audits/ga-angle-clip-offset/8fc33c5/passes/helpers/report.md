# Helpers

Unit ga-angle-clip-offset. Pass helpers. Kernel commit 8fc33c5. Pending Tree 4.1.3 carries no contract for this unit.

## Scope

- HELPER rows from tables/lists.tsv under nscad/src/internal/: angle_reduce.hpp, exact_crossing.hpp, exact_orient.hpp, polygon_internal.hpp, and tolerance.hpp. Unit functions are signed_area, angle, normalize_angle, clip_line_to_box, extend_segment, and offset_polygon_variable in nscad/src/geometry/Geometry.cpp. EV:SOURCE nscad/src/geometry/Geometry.cpp:10 EV:SOURCE nscad/src/geometry/Geometry.cpp:239 EV:SOURCE nscad/src/geometry/Geometry.cpp:256 EV:SOURCE nscad/src/geometry/Geometry.cpp:260 EV:SOURCE nscad/src/geometry/Geometry.cpp:269 EV:SOURCE nscad/src/geometry/Geometry.cpp:320 EV:SOURCE nscad/src/geometry/Geometry.cpp:331

## Method

- Read each HELPER definition at the lists.tsv line. Query AST callees of the six unit functions. Search Geometry.cpp for calls of the listed helpers. Flag a unit function that writes a listed helper rule inline or skips a helper that a sibling calls.

## Contracts

- nscad::kernel::detail::reduce_large_angle nscad/src/internal/angle_reduce.hpp: for |a| <= 2^20 the helper returns a; for a non-finite a it returns quiet NaN; above 2^20 it folds with Payne-Hanek into (-pi, pi]. Unit function normalize_angle writes std::fmod(rad, TWO_PI) at nscad/src/geometry/Geometry.cpp:261 and does not call this helper. USED_BY=none CONTRACT=WRONG FINDING F-1. EV:SOURCE nscad/src/internal/angle_reduce.hpp:33 EV:SOURCE nscad/src/geometry/Geometry.cpp:260-266 EV:SOURCE Tree-1.4 EV:SOURCE LES-MATH-001 EV:SOURCE LES-MATH-009

- nscad::kernel::detail::exact::BigInt::trim nscad/src/internal/exact_crossing.hpp: drops trailing zero limbs and clears the sign of a zero BigInt. No unit function names BigInt or trim. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/exact_crossing.hpp:26

- nscad::kernel::detail::exact::big_from_u64 nscad/src/internal/exact_crossing.hpp: builds a BigInt from a uint64 value. No unit function calls it. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/exact_crossing.hpp:36

- nscad::kernel::detail::exact::cmp_abs nscad/src/internal/exact_crossing.hpp: compares absolute limb values. No unit function calls it. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/exact_crossing.hpp:49

- nscad::kernel::detail::exact::add_abs nscad/src/internal/exact_crossing.hpp: adds absolute limb values. No unit function calls it. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/exact_crossing.hpp:61

- nscad::kernel::detail::exact::sub_abs nscad/src/internal/exact_crossing.hpp: subtracts absolute limb values and trims. No unit function calls it. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/exact_crossing.hpp:77

- nscad::kernel::detail::exact::add_signed nscad/src/internal/exact_crossing.hpp: signed BigInt add. No unit function calls it. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/exact_crossing.hpp:94

- nscad::kernel::detail::exact::shl_bits nscad/src/internal/exact_crossing.hpp: left-shifts a BigInt by a bit count. No unit function calls it. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/exact_crossing.hpp:113

- nscad::kernel::detail::exact::shr1_inplace nscad/src/internal/exact_crossing.hpp: shifts a BigInt right by one bit in place. No unit function calls it. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/exact_crossing.hpp:136

- nscad::kernel::detail::exact::top_bit nscad/src/internal/exact_crossing.hpp: returns the index of the highest set bit, or -1 when empty. No unit function calls it. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/exact_crossing.hpp:146

- nscad::kernel::detail::exact::term_from_double nscad/src/internal/exact_crossing.hpp: splits a double into an ExactTerm. No unit function calls it. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/exact_crossing.hpp:164

- nscad::kernel::detail::exact::mul_term nscad/src/internal/exact_crossing.hpp: multiplies two ExactTerm values. No unit function calls it. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/exact_crossing.hpp:180

- nscad::kernel::detail::exact::add_term nscad/src/internal/exact_crossing.hpp: adds two ExactTerm values after aligning pow2. No unit function calls it. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/exact_crossing.hpp:215

- nscad::kernel::detail::exact::sub_term nscad/src/internal/exact_crossing.hpp: subtracts ExactTerm values through add_term. No unit function calls it. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/exact_crossing.hpp:231

- nscad::kernel::detail::exact::div_term_to_double nscad/src/internal/exact_crossing.hpp: divides ExactTerm values and returns quiet_NaN on an empty denominator. No unit function calls it. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/exact_crossing.hpp:242

- nscad::kernel::detail::exact::exact_proper_crossing nscad/src/internal/exact_crossing.hpp: exact proper crossing of two open segments. No unit function calls it. clip_line_to_box clips a segment to an axis-aligned box and does not compute a segment-segment crossing. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/exact_crossing.hpp:301 EV:SOURCE nscad/src/geometry/Geometry.cpp:269-317

- nscad::kernel::detail::exact::two_sum nscad/src/internal/exact_orient.hpp: Knuth two-sum split. No unit function calls it. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/exact_orient.hpp:27

- nscad::kernel::detail::exact::two_prod nscad/src/internal/exact_orient.hpp: two-product split with fma. No unit function calls it. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/exact_orient.hpp:34

- nscad::kernel::detail::exact::grow nscad/src/internal/exact_orient.hpp: Shewchuk grow_expansion step. No unit function calls it. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/exact_orient.hpp:41

- nscad::kernel::detail::exact::exact_range_ok nscad/src/internal/exact_orient.hpp: finite coordinate, MAX_COORDINATE bound, and 2^-400 tiny bound. No unit function calls it. clip_line_to_box and offset_polygon_variable gate points with file-local finite_pt. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/exact_orient.hpp:59 EV:SOURCE nscad/src/geometry/Geometry.cpp:20 EV:SOURCE nscad/src/geometry/Geometry.cpp:271 EV:SOURCE nscad/src/geometry/Geometry.cpp:343

- nscad::kernel::detail::exact::orient_sign nscad/src/internal/exact_orient.hpp: exact orientation sign under the exact_range_ok precondition. No unit function calls it. signed_area uses Point2D::cross on translated edges. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/exact_orient.hpp:71 EV:SOURCE nscad/src/geometry/Geometry.cpp:251

- nscad::kernel::detail::exact::same_value nscad/src/internal/exact_orient.hpp: ordered equality that rejects NaN. No unit function calls it. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/exact_orient.hpp:115

- nscad::kernel::detail::exact::same_point nscad/src/internal/exact_orient.hpp: same_value on both coordinates. No unit function calls it. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/exact_orient.hpp:123

- nscad::kernel::detail::exact::on_closed_segment nscad/src/internal/exact_orient.hpp: closed-segment membership by exact coordinate bounds. No unit function calls it. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/exact_orient.hpp:129

- nscad::kernel::detail::exact::segments_meet nscad/src/internal/exact_orient.hpp: closed segments share a point. No unit function calls it. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/exact_orient.hpp:136

- nscad/src/internal/polygon_internal.hpp: declares all_finite, offset_corner_is_convex_side, within_geometric_eps, segments_cross, and miter_cut_hits. Geometry.cpp does not include this header. offset_polygon_variable gates vertices with finite_pt and then calls offset_edges. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/polygon_internal.hpp:17 EV:SOURCE nscad/src/geometry/Geometry.cpp:339-348 EV:SOURCE Tree-2.1

- nscad::kernel::detail::param_inside nscad/src/internal/tolerance.hpp: t is more than GEOMETRIC_EPS away from both ends after multiplying by length. No unit function calls it. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/tolerance.hpp:18

- nscad::kernel::detail::param_before_start nscad/src/internal/tolerance.hpp: t lies more than GEOMETRIC_EPS before the start after multiplying by length. No unit function calls it. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/tolerance.hpp:23

- nscad::kernel::detail::param_after_end nscad/src/internal/tolerance.hpp: t lies more than GEOMETRIC_EPS beyond the end after multiplying by length. No unit function calls it. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/tolerance.hpp:28

- nscad::kernel::detail::param_on_segment nscad/src/internal/tolerance.hpp: s is on the segment or beyond an end by at most GEOMETRIC_EPS after multiplying by length. Same-file sibling intersect_segments calls it. No unit function computes a crossing parameter that needs this window. clip_line_to_box starts t0=0 and t1=1 and only tightens those bounds. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/tolerance.hpp:33 EV:SOURCE nscad/src/geometry/Geometry.cpp:166 EV:SOURCE nscad/src/geometry/Geometry.cpp:286-301 EV:SOURCE LES-GEOMETRY-010

- nscad::kernel::detail::same_param nscad/src/internal/tolerance.hpp: two parameters on one segment name the same point when abs(t1-t2)*len <= GEOMETRIC_EPS. No unit function calls it. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/tolerance.hpp:38

- nscad::kernel::detail::arc_angle_tol nscad/src/internal/tolerance.hpp: arc angle tolerance max(ANGLE_ABS, GEOMETRIC_EPS / r), with +Inf for signed zero radius and quiet_NaN for a non-positive or non-finite radius. No unit function calls it. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/tolerance.hpp:48

- nscad::kernel::detail::length_reaches nscad/src/internal/tolerance.hpp: far >= need - GEOMETRIC_EPS. No unit function calls it. extend_segment tests policy::is_zero(len) and does not test a reach against a target length. USED_BY=none CONTRACT=OK. EV:SOURCE nscad/src/internal/tolerance.hpp:60 EV:SOURCE nscad/src/geometry/Geometry.cpp:324

## Findings

- FINDING F-1. normalize_angle re-implements large-angle reduction inline with std::fmod(rad, TWO_PI) at nscad/src/geometry/Geometry.cpp:261. The listed helper detail::reduce_large_angle at nscad/src/internal/angle_reduce.hpp:33 is the Payne-Hanek fold named on Tree 1.4, which forbids rounded fmod(2*pi). normalize_angle does not call that helper. CONTRACT=WRONG. EV:SOURCE nscad/src/geometry/Geometry.cpp:261 EV:SOURCE nscad/src/internal/angle_reduce.hpp:33 EV:SOURCE Tree-1.4 EV:SOURCE LES-MATH-001 EV:SOURCE LES-MATH-009

## Not defects

- signed_area does not call internal::all_finite. Tree 2.1 names finite_pt as the Geometry file gate. Polygon2D::signed_area documents return 0 for a non-finite vertex; Geometry::signed_area has no matching header sentence. EV:SOURCE nscad/src/geometry/Geometry.cpp:239-253 EV:SOURCE nscad/src/internal/polygon_internal.hpp:17 EV:SOURCE nscad/src/polygon/Polygon.cpp:65-70 EV:SOURCE nscad/include/nscad/geometry.hpp:522 EV:SOURCE nscad/include/nscad/geometry.hpp:603-604 EV:SOURCE Tree-2.1

- offset_polygon_variable writes the all_finite vertex rule with file-local finite_pt, which Tree 2.1 names for Geometry.cpp, then delegates to offset_edges. EV:SOURCE nscad/src/geometry/Geometry.cpp:339-348 EV:SOURCE nscad/src/geometry/Geometry.cpp:20 EV:SOURCE nscad/src/internal/polygon_internal.hpp:17 EV:SOURCE Tree-2.1

- clip_line_to_box does not call param_on_segment. Liang-Barsky keeps the clip parameters inside the initial [0, 1] window of segment p1-p2. EV:SOURCE nscad/src/geometry/Geometry.cpp:286-301 EV:SOURCE nscad/src/internal/tolerance.hpp:33

- reduce_large_angle maps into (-pi, pi]. normalize_angle is documented to map into [0, 2*pi). The finding is the inline fmod reduction, not a requirement that normalize_angle return the helper range unchanged. EV:SOURCE nscad/src/internal/angle_reduce.hpp:14-16 EV:SOURCE nscad/include/nscad/geometry.hpp:518 EV:SOURCE nscad/src/geometry/Geometry.cpp:260-266
