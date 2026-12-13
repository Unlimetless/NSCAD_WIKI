# Internal audit: geometry-primitives

source_commit: 3a57002 (2026-12-13 12:48:31 +0300, "update")
Unit id: geometry-primitives (vertical)
Unit files:
- nscad/include/nscad/geometry.hpp
- nscad/src/geometry/Point.cpp
- nscad/src/geometry/Bounds.cpp

Compiler: Apple clang 21.0.0 (clang-2100.1.1.101), target arm64-apple-darwin27.2.0.
Flags: -std=c++20 -ffp-contract=off -fno-exceptions -fno-rtti, both -O0 and -O2, plus -Wall -Wextra -Wswitch. No warnings. The two runs are byte-identical (diff exit 0). Floating-point flag claims were taken with volatile inputs and feclearexcept before each block (LES-POLICY-008).

Oracle: double-double (~106 bits). two_sum / two_prod (std::fma only inside the oracle), 3 Newton steps for sqrt from std::sqrt, 40-term atan, Machin pi = 16*atan(1/5) - 4*atan(1/239). The DD pi rounds to the known IEEE hex 0x400921fb54442d18 (measured pi_oracle_known=1). __float128 is not available on this target. "cr=1" means the stored double equals the correctly rounded DD value. ULP is ldexp(1, exponent-53) of the magnitude; ulps = abs_err / that ulp. One platform only. Other libm implementations are INSUFFICIENT_EVIDENCE.

Carry-over backlog: none. No OPEN item was supplied for this unit.

Production sources were compiled in place. The only stub is stub/nscad/version.hpp (NSCAD_KERNEL_VERSION "1.1.0"), included via -I before nscad/include so geometry.hpp:25 resolves. policy.hpp is the real header.

## Lessons checked

| ID | Result on this unit |
| --- | --- |
| LES-POLICY-004 | Match. Applies To lists geometry-primitives. operator/ and operator/= disagree on non-finite divisors (finding GP-1). normalized() uses inclusive policy::is_zero (length <= GEOMETRIC_EPS) and that boundary is the verified rule, pinned by the test at geometry_primitives.cpp:631. |
| LES-POLICY-005 | No match. contains/intersects expand coordinates by the linear GEOMETRIC_TOLERANCE. No area-versus-length comparison in these three files. |
| LES-POLICY-008 | Method. Flags below are -O0 and -O2, volatile inputs. |
| LES-POLICY-010 | Checked, holds. Containment and intersection edges at +/-1e8 miss a true 1e-6 m expansion by at most 5.82838e-9 m. |
| LES-POLICY-012 | Out of unit. Constraint.cpp:127 and :143 use strict length_sq < MIN_LEN_SQ and then call normalized(). The inclusive zero test in this unit is the verified side. Not filed here. |
| LES-GEOMETRY-003 | Match on the point predicate. Matrix nearly_equals rejects a non-finite epsilon. Point2D::nearly_equals(+Inf) does not (finding GP-2). |
| LES-GEOMETRY-004 | Partial match. The two-point constructor and expand(Point) force an empty box when a corner is non-finite. expand(Bounds) copies a non-empty NaN box, and intersects then returns true (finding GP-3). |
| LES-INTERNAL-001 | No match. exact_equal uses == (geometry.hpp:336). NaN == NaN is false. There is no !(a<b) && !(b<a) predicate. |
| LES-INTERNAL-002 | Match. operator/ and the overflow path of normalized() return the finite sentinel {0,0} (findings GP-1 and GP-4). |
| LES-MATH-001 | Checked, not reproduced. TWO_PI absolute error vs true 2*pi is 2.44929e-16 and the constant is correctly rounded (0.2758 ulp). The lesson's defect was argument reduction, not this literal. |
| LES-MATH-009 | Match as a listing duty. std::sqrt at geometry.hpp:325 (length) and Point.cpp:24 (distance_to). |

## Scope

In-unit bodies and inline APIs were executed. Geometry:: analytic functions are declared in geometry.hpp and defined in another translation unit. They were not executed and no accuracy claim is made for them. Polygon2D methods below add_vertex (signed_area, area, is_ccw, ensure_ccw, centroid, perimeter, contains_point, bounds, is_simple, vertex_count_without_zero_length_edges, is_simple_ignoring_zero_length_edges, validate) are out of line and were not audited. The BulgeArc comment at geometry.hpp:395-396 ("a positive bulge therefore lies to the right") is computed by Geometry::bulge_arc and is UNVERIFIED.

query_index.py is a static-AST lower bound. It reports the caller function's definition line, not the call expression, and it indexes methods under unqualified names. contains(Point) and deg_to_rad / rad_to_deg showed 0 production callers. operator/= and the compound assignments showed 0 callers and 0 direct tests in the index used for this unit.

## Contracts

Every function below is noexcept except Polygon2D::add_vertex and the Polygon2D constructors, which can throw from std::vector. None of the numeric functions returns KernelError. Invalid inputs are rejected, clamped, or continued as stated. "Preserves source" means the call does not write the receiver.

ResolveBudget::try_consume (geometry.hpp:49-53). If units > remaining, sets remaining = 0, overflow = true, returns false. Otherwise subtracts units and returns true. units == 0 always succeeds, including on an exhausted budget, and does not clear overflow. Consuming exactly the remainder leaves overflow false. The success path never clears overflow. remaining and overflow are public; writing remaining after overflow leaves the sticky flag set. No floating-point.

to_string (geometry.hpp:178-271). Returns the comment string for KernelError values 0..54. Any other uint8_t, including 55 and 255, returns "Unknown". No numeric work.

Point2D::operator+ / operator- / unary operator- / operator* (geometry.hpp:297-300). IEEE add, sub, negate, scale. Return a new point. Do not reject NaN or Inf. Overflow becomes Inf (measured (1e308,-1e308)+(1e308,-1e308) = (+Inf,-Inf)). Source preserved.

Point2D::operator/ (geometry.hpp:302-309). If the divisor is +0, -0, NaN, or beyond +/-numeric_limits<double>::max() (+/-Inf), return {+0,+0} and do not divide. Source preserved (measured div_preserves_source=1). A huge finite numerator divided by a tiny finite divisor (1e-320) overflows to +/-Inf and raises FE_OVERFLOW. The "{0,0} instead of inf/NaN" comment covers only a bad divisor.

Point2D::operator+= / operator-= / operator*= (geometry.hpp:310-312). Same arithmetic as the binary forms. Overwrite *this. No rejection. Overflow becomes Inf.

Point2D::operator/= (geometry.hpp:313-319). If fpclassify(s) == FP_ZERO (+0 and -0 only), store {+0,+0} and return. NaN and +/-Inf fall through to division, as the comment at geometry.hpp:316-317 states. Overwrites *this. Quiet NaN divisor yields {NaN,NaN} and, on this clang, raises no FE_INVALID. Signaling NaN yields {NaN,NaN} and FE_INVALID=1. Dividing (-3,4) by +Inf yields {-0,+0}; by -Inf yields {+0,-0}. A 1e-320 divisor agrees with operator/ (overflow to Inf, FE_OVERFLOW=1).

Point2D::dot / cross (geometry.hpp:322-323). IEEE. No rejection. No output parameter.

Point2D::length_sq (geometry.hpp:324). x*x + y*y. No rejection. Overflows to +Inf when a square overflows.

Point2D::length (geometry.hpp:325). std::sqrt(length_sq()). No rejection. A finite input whose square overflows returns +Inf.

Point2D::exact_equal (geometry.hpp:331-336). Component ==. +0 equals -0. NaN does not equal NaN (measured exact_nan_self=0). +Inf equals +Inf (exact_inf_self=1). Not an equivalence on all doubles. No flags.

Point2D::nearly_equals (Point.cpp:11-13). L-infinity: abs(dx) <= tol and abs(dy) <= tol. Default tol is GEOMETRIC_TOLERANCE. Inclusive at a finite tol. A negative or NaN tol returns false. +Inf tol returns true for distant finite points and for an Inf point versus the origin. An Inf point versus itself is false (Inf-Inf is NaN). No output parameter. Measured flag block was all zeros.

Point2D::normalized (Point.cpp:15-21). length(), then if policy::is_zero(len) (abs(len) <= GEOMETRIC_EPS, policy.hpp:126-128) return {+0,+0}, else {x/len, y/len}. Inclusive on the axis. Does not reject NaN: normalized({NaN,0}) is {NaN,NaN} because is_zero(NaN) is false. normalized({+Inf,0}) is {NaN,+0} (Inf/Inf, 0/Inf). A finite vector whose square overflows takes the else branch and x/Inf returns {+0,+0}, the same bits as the short-vector sentinel.

Point2D::perpendicular (geometry.hpp:344). Returns {-y, x}. No rejection. Bit-exact swap of finite values, including at 1e8.

Point2D::distance_to_sq (Point.cpp:27-31). (dx*dx)+(dy*dy). No rejection. Overflows like length_sq.

Point2D::distance_to (Point.cpp:23-25). std::sqrt of distance_to_sq. No rejection.

operator*(double, Point2D) (geometry.hpp:357-359). Same as member operator*. Source preserved. Measured commutative with the member on a finite scalar.

Bounds2D default constructor (geometry.hpp:368). empty=true, min_pt=max_pt={0,0}.

Bounds2D(Point, Point) (Bounds.cpp:11-22). Orders each axis with std::min/std::max, then if any of the four coordinates is non-finite sets min=max={0,0} and empty=true. On this clang the NaN constructor raised no FE_INVALID. A constructed NaN or Inf box intersects nothing.

Bounds2D::is_empty (geometry.hpp:372). Returns the public empty flag. A zero-area box (min==max, both finite) is not empty.

Bounds2D::width / height / area (geometry.hpp:373-375). Return +0 when empty. Otherwise max-min, and the product of those extents. No rejection of a caller-poisoned non-empty NaN box: the differences become NaN.

Bounds2D::center (geometry.hpp:378-380). Empty returns {0,0}. The comment at geometry.hpp:376-377 requires the caller to check !is_empty(). Otherwise the midpoint. No rejection.

Bounds2D::reset (geometry.hpp:382). Sets min=max={0,0}, empty=true. Overwrites.

Bounds2D::expand(Point) (Bounds.cpp:24-37). Non-finite point: return, no write, no flag on this clang. Empty box becomes that point. Otherwise component min/max. Does not clear a NaN already stored in the box if the new point is finite and the NaN is the other corner: std::min/std::max with NaN is platform-dependent; the measured path that matters is the early return and the empty-to-point path.

Bounds2D::expand(Bounds) (Bounds.cpp:39-49). If other.empty, return (no write). If this is empty, *this = other with no finiteness check. Otherwise expand(min) and expand(max), which ignore non-finite corners. A non-empty NaN box copied onto an empty receiver stays non-empty and non-finite. The same box expanded onto an already finite box left that box unchanged (measured unchanged=1), because expand(Point) ignores the NaN corners.

Bounds2D::contains(Point) (Bounds.cpp:53-59). Empty returns false. Otherwise inclusive on each axis, expanded by GEOMETRIC_TOLERANCE. A NaN or Inf point returns false (comparisons fail). Does not write.

Bounds2D::contains(Bounds) (Bounds.cpp:61-67). False if either box is empty. Otherwise the other's min and max must lie in this box expanded by GEOMETRIC_TOLERANCE. A non-empty NaN box contains neither the origin nor itself.

Bounds2D::intersects (Bounds.cpp:69-80). False if either box is empty. Otherwise false only when one axis is strictly separated by more than GEOMETRIC_TOLERANCE (max < other.min - tol). A gap equal to the double 1e-6 still intersects. A non-empty box with a NaN corner fails every '<' test, so the function returns true against every finite box. Does not write.

Geometry::deg_to_rad (geometry.hpp:451). d * PI / 180. No rejection. NaN stays NaN. +Inf stays +Inf (sign 0).

Geometry::rad_to_deg (geometry.hpp:452). r * 180 / PI. No rejection. NaN stays NaN. -Inf stays -Inf.

Polygon2D() (geometry.hpp:543). Empty vector.
Polygon2D(initializer_list) (geometry.hpp:544). Copies the list. No finiteness or envelope check.
Polygon2D(vector) (geometry.hpp:545). Moves. After a move of one vertex, this libc++ left the source size 0. The standard only requires a valid unspecified state; that size is an observation, not a portable contract.
size / empty (geometry.hpp:547-548). Forward to the vector.
operator[] const and non-const (geometry.hpp:551-552). Unchecked. i >= size() is undefined behaviour, as the comment at geometry.hpp:549-550 says. Not executed out of range.
add_vertex (geometry.hpp:553). push_back. Accepts NaN and |coordinate| > MAX_COORDINATE. No KernelError. validate() is out of line and was not called.

Data-only types in the header, no function body to execute: Vertex2D (geometry.hpp:350), BulgeArc (geometry.hpp:397), BulgeKind (geometry.hpp:412), TextHAlign (geometry.hpp:278, DXF 0/1/2), TextVAlign (geometry.hpp:284, DXF 0/1/2/3), KernelError (geometry.hpp:58, values 0..54), Geometry::ClipLineResult (geometry.hpp:437, declaration only).

Constants (geometry.hpp:30-42). EPSILON aliases policy::ANGLE_EPS. GEOMETRIC_TOLERANCE aliases policy::GEOMETRIC_EPS. MAX_COORDINATE aliases policy::MAX_COORDINATE and is the exact double 1e8. PI and TWO_PI are the decimal literals at geometry.hpp:33-34. MAX_EXPLODE_DEPTH and MAX_RESOLVE_DEPTH are 64. DEFAULT_RESOLVE_BUDGET is 1000000. static_asserts in the driver compiled for those values and for KernelError 0 and 26..54.

## Geometry:: declarations not executed

Implementation is not in this unit. Not executed:

- distance, geometry.hpp:418
- closest_point_on_segment, geometry.hpp:419
- distance_to_segment, geometry.hpp:422
- intersect_lines, geometry.hpp:427
- intersect_segments, geometry.hpp:431
- segments_overlap, geometry.hpp:434
- clip_line_to_box, geometry.hpp:443
- extend_segment, geometry.hpp:444
- angle, geometry.hpp:448
- normalize_angle, geometry.hpp:450
- signed_area, geometry.hpp:454
- offset_polygon_variable, geometry.hpp:456
- intersect_line_circle, geometry.hpp:461
- intersect_circle_circle, geometry.hpp:466
- intersect_line_arc, geometry.hpp:470
- is_angle_on_arc, geometry.hpp:476
- bulge_kind, geometry.hpp:482
- is_arc_bulge, geometry.hpp:484
- bulge_arc, geometry.hpp:488
- bulge_midpoint, geometry.hpp:492
- bulge_segment_length, geometry.hpp:494
- bulge_segment_area, geometry.hpp:498
- bulge_ring_signed_area, geometry.hpp:502
- tessellate_polyline, geometry.hpp:507
- bulge_to_arc, geometry.hpp:513
- arc_segment_bounds, geometry.hpp:516
- tessellate_bulge, geometry.hpp:524

Header comments on those functions were not treated as measurements.

## Measurements

Non-bit-exact results state abs_err and ulp. Bit-exact rows are named so the boundary is visible.

Constants and angles.

- PI cr=1, abs_err=1.22465e-16, ulp=0.2758, hex 0x1.921fb54442d18p+1. Bits equal the rounded DD pi.
- TWO_PI cr=1, abs_err=2.44929e-16, ulp=0.2758. TWO_PI == 2*PI (bit-exact with the stored PI, not with true 2*pi).
- GEOMETRIC_TOLERANCE cr=1, abs_err=4.52519e-23, ulp=0.2137. Printed 9.9999999999999995e-07.
- EPSILON cr=1, abs_err=6.22816e-26, ulp=0.3012.
- MAX_COORDINATE bit-exact 100000000.
- deg_to_rad(180) is bit-exact with stored PI, and cr=1 ulp=0.2758 versus true pi (the PI rounding itself).
- deg_to_rad(90), (45), (-90): cr=1, ulp=0.2758, abs_err 6.12323e-17, 3.06162e-17, 6.12323e-17.
- deg_to_rad(0) bit-exact 0.
- deg_to_rad(1e8) cr=0, abs_err=3.05086e-10 rad, ulp=1.3103. Each multiply/divide is an IEEE operation; the excess is the composition d*PI/180. At radius MAX_COORDINATE the arc displacement is 3.05086e-2 m (about 30509 times GEOMETRIC_EPS). No production AST caller. Accuracy note GP-N1, not a defect: the header states no tighter bound.
- rad_to_deg(stored PI) returns the bit pattern of 180. Versus the real conversion of that stored double, cr=1, abs_err=7.01671e-15, ulp=0.2469.
- rad_to_deg(deg_to_rad(45)) bit-exact 45.
- deg_to_rad(NaN) is NaN; deg_to_rad(+Inf) is +Inf. rad_to_deg(NaN) is NaN; rad_to_deg(-Inf) is -Inf.

Point length, distance, normalize, inside and outside the envelope.

- (3,4): length, length_sq, distance_to, distance_to_sq bit-exact 5 and 25.
- normalized(3,4): x cr=1 ulp=0.2000 abs_err=2.22045e-17; y cr=1 ulp=0.4000 abs_err=4.44089e-17; length of the result bit-exact 1.
- normalized(1,1): both components cr=0, abs_err=6.26858e-17, ulp=0.5646 (one ulp off 1/sqrt(2)). Times 1e8 m that is 6.27e-9 m, below 1e-6 m.
- length and distance of (1e8,1e8): cr=1, abs_err=1.05961e-08, ulp=0.3555. length_sq bit-exact 2e16.
- distance of one ulp (2^-26) at 1e8: bit-exact 1.4901161193847656e-08.
- length(0.1,0.2): cr=1, abs_err=9.55379e-18, ulp=0.3442, against sqrt of the squares of the stored doubles.
- normalized({0,-0}) = {+0,+0}.
- normalized({GEOMETRIC_EPS, 0}) = {+0,+0}. One ulp past: {1, 0} bit-exact.
- length(GEOMETRIC_EPS, GEOMETRIC_EPS): cr=1, abs_err=4.03423e-23, ulp=0.1905 (about sqrt(2)*eps). normalized x: cr=1, abs_err=4.83365e-17, ulp=0.4354. nearly_equals(origin) is true and the normalized vector is not zero (GP-C1).
- Axis point at GEOMETRIC_EPS is nearly the origin and normalizes to zero. One ulp past is not nearly the origin.
- Square overflow threshold, axis and both components: first collapsing magnitude 2^512 (0x1p+512), previous finite square 2^511. normalized returns {+0,+0}. length(1e200, 0) is +Inf; the finite truth is 0x1.4e718d7d7625ap+664 (GP-4).
- normalized({NaN,0}) = {NaN,NaN}. normalized({+Inf,0}) = {NaN,+0}.
- length(1e-200) = 0, cr=0, abs_err=1e-200 (square underflows). normalized is {+0,+0}. The true length is far below 1e-6 m, so the zero class matches the contract. Not a CAD defect.

Division, point (-3, 4) unless noted.

- operator/ by qNaN: {+0,+0}, flags 0. operator/= by qNaN: {NaN,NaN}, FE_INVALID=0 on this clang.
- operator/ by sNaN: {+0,+0}, FE_INVALID=1 (the guard comparison). operator/= by sNaN: {NaN,NaN}, FE_INVALID=1.
- operator/ by +Inf or -Inf: {+0,+0}, flags 0. operator/= by +Inf: {-0,+0}. operator/= by -Inf: {+0,-0}. Flags 0.
- operator/ and operator/= by +0 and by -0: both {+0,+0}, FE_DIVBYZERO=0 (division not performed).
- ({NaN,1})/0 and /=0: both {+0,+0} (the NaN numerator is erased).
- ({+Inf,-4})/+Inf: operator/ is {+0,+0}; operator/= is {NaN,-0}.
- Both operators by 1e-320: (+Inf,-Inf), FE_OVERFLOW=1. They agree. Overflow of a finite divisor is not guarded.
- (1,1)/3 x: cr=1, abs_err=1.85037e-17, ulp=0.3333.
- operator/ does not modify the source.

Other point arithmetic.

- (0.1,0.2)+(0.3,0.4): x cr=1 ulp=0.5000 abs_err=2.77556e-17; y cr=1 ulp=0.5000 abs_err=5.55112e-17. Oracle is the exact sum of the stored doubles.
- (3,4)-(2.5,6.5): bit-exact 0.5 and -2.5.
- unary minus of {+0,-0} is {-0,+0}.
- perpendicular(1e8, -3e7) bit-exact (3e7, 1e8). Dot with the source bit-exact 0. Cross bit-exact 1.09e16 and equal to length_sq.
- Dot of (0.1,-0.2) with its perpendicular is bit-exact 0. Cross versus exact x*x+y*y: cr=0, abs_err=4.16334e-18, ulp=0.6000. Below 1 um. Not a defect.
- dot(self) of (1e8,-3e7) bit-exact 1.09e16. cross(self) bit-exact 0.
- scalar * is commutative (measured 1). += then -= restores bits at 1e8 (measured 1).
- (1e308,-1e308)+=(1e308,-1e308) = (+Inf,-Inf). Silent overflow, no rejection.

nearly_equals.

- Identical points, tol 1e-6: true. Same points, tol -1: false. tol NaN: false. Origin versus (1e8,-1e8) at tol +Inf: true. tol -Inf: false. {+0,+0} versus {-0,-0} at tol 0: true.
- Flag block after those calls: all zeros.
- +Inf versus itself at a finite tol: false. At tol +Inf: false. +Inf versus the origin at tol +Inf: true. exact_equal(+Inf,+Inf) is true.
- A NaN point versus itself: false, FE_INVALID=0.
- dx == 1e-6: true. One ulp past 1e-6: false. Inclusive.

Bounds.

- NaN constructor: flags 0, empty, intersects a unit box false, width +0. Inf constructor: empty.
- expand(Point) of NaN: flags 0, stays empty. Then expand(1,2) keeps min=max=(1,2). A later Inf point is ignored.
- Empty receiver.expand(poison) where poison.empty is false and both corners are NaN (public fields): result empty=0, corners non-finite, intersects(unit)=1, contains(origin)=0, contains(NaN point)=0.
- The poison box itself: intersects(unit) and unit.intersects(poison) both 1. contains(origin)=0. contains(self)=0.
- expand(poison) onto an already finite unit box: unchanged=1.
- One NaN max corner, empty=false, copied onto an empty receiver: empty=0, intersects(unit)=1, contains(origin)=0, max not finite.
- Default empty: center {+0,+0}, width/height/area +0, contains(origin)=0, contains(empty)=0, intersects(unit)=0.
- Point box (same finite corner twice): not empty, width +0, contains the point, contains a point at L-inf distance 1e-6, does not contain one ulp past 1e-6 on x.
- Center of [0.1,0.2] x [0.3,0.4]: x cr=1 ulp=0.5000 abs_err=1.38778e-17; y cr=1 ulp=0.5000 abs_err=2.77556e-17.
- Center of [1e8, nextafter(1e8)]: cr=1, abs_err=7.45058e-09, ulp=0.5000. Below 1e-6 m.
- Area of [0,1e8]^2 bit-exact 1e16. Area of [0,0.1]^2: cr=1, abs_err=8.32667e-19, ulp=0.4800.
- Unit box width and height bit-exact 1.
- reset: empty, min=max=+0.
- contains(Point) max edge at 0: last inside is the double 1e-6, first outside is nextafter, on-edge true, abs_err versus real 1e-6 is 4.52519e-23 m.
- contains max edge at 1e8: last inside 0x1.7d78400000043p+26, first outside the next double, abs_err_m=1.6222e-09. Inclusive. One ulp past excluded.
- contains min edge at 0: abs_err 4.52519e-23 m. At -1e8: abs_err_m=1.6222e-09.
- intersects gap at 0: last true gap is the double 1e-6, touch at gap 0 intersects, gap 1e-3 does not, abs_err 4.52519e-23 m.
- intersects gap at 1e8 and at -1e8: abs_err_m=5.82838e-09, touch at 0 still intersects. Still far below 1e-6 m (LES-POLICY-010).
- contains(NaN point)=0, contains(Inf point)=0.
- contains(equal box)=1, contains(box extended by the double 1e-6)=1, one ulp past=0, empty other=0.

ResolveBudget, measured on a fresh object with remaining 1000000.

- try_consume(0): true, remaining 1000000, overflow false.
- Consume exactly the remainder: true, remaining 0, overflow false.
- Next try_consume(1): false, remaining 0, overflow true.
- try_consume(0) on that object: true, overflow stays true.
- remaining 5, try_consume(6): false, remaining 0, overflow true.
- try_consume(SIZE_MAX): false, remaining 0, overflow true.
- After overflow, set the public remaining field to 10 and try_consume(1): true, remaining 9, overflow stays true.

to_string and polygon.

- Names for codes 0..54: 55 matches, 0 misses, against the prefix of each switch string. Code 55 and 255 return "Unknown". CoordinateOutOfRange string contains "1e8".
- Default polygon: empty, size 0.
- add_vertex({NaN, 1e9}): accepted, size 1, x is NaN.
- initializer_list of three points: size 3, values bit-exact.
- Move-constructed from one vertex: size 1, x=8, source size 0 on this libc++.

## Findings

### GP-1 DEFECT. operator/ and operator/= disagree on non-finite divisors

geometry.hpp:302-309 returns {+0,+0} for NaN and +/-Inf. geometry.hpp:313-319 divides those values. Measured on (-3,4): / qNaN is {+0,+0} with flags 0; /= qNaN is {NaN,NaN} with FE_INVALID=0. / +Inf is {+0,+0}; /= +Inf is {-0,+0}. / -Inf is {+0,+0}; /= -Inf is {+0,-0}. / sNaN is {+0,+0} with FE_INVALID=1; /= sNaN is {NaN,NaN} with FE_INVALID=1. ({+Inf,-4})/+Inf is {+0,+0}; the compound form is {NaN,-0}. The comments document the split (geometry.hpp:301 and geometry.hpp:316-317). LES-POLICY-004 (sibling agreement) and LES-INTERNAL-002 (finite sentinel versus the IEEE quotient).

operator/ by zero returning {0,0} is the written contract and is pinned by nscad/tests/geometry/geometry_primitives.cpp:125-127. That test does not cover operator/=. The index shows 0 direct callers and 0 direct tests of operator/=. The defect is the disagreement, not the zero result of operator/ by itself. Callers that were inspected do not pass a non-finite divisor to nearly_equals; the division split is latent the same way. Both operators agree on 0, -0, and on overflow of a tiny finite divisor.

### GP-2 DEFECT. nearly_equals(+Inf) is not a geometric predicate

Point.cpp:11-13. With tol=+Inf, the origin nearly_equals (1e8,-1e8), and an Inf point nearly_equals the origin. The same Inf point does not nearly_equal itself at tol=+Inf or at a finite tol, because Inf-Inf is NaN and abs(NaN) <= tol is false. exact_equal of that Inf point with itself is true. Negative, NaN, and -Inf tolerances return false, which matches the reject-non-finite-epsilon side of LES-GEOMETRY-003. A finite tolerance against a non-finite point returns false. Inclusive finite boundary: dx == 1e-6 is true, one ulp past is false.

No inspected test passes a non-finite tolerance. Inspected call sites pass the default or policy::GEOMETRIC_EPS (Grip, Entity, PolygonSlice, PolygonBoolean, DatabaseValidation, Dimension, edit_guards, PolygonValidate). Latent. Do not treat the finite tests as locking this path.

### GP-3 DEFECT. A non-empty NaN box intersects every finite box

Bounds.cpp:69-80. Every '<' against NaN is false, so the separation tests do not reject. Measured: poison.empty=false with NaN corners, intersects(unit) and the reverse are both true; contains(origin) and contains(self) are false. contains fails closed. intersects fails open.

Bounds.cpp:43-45 copies that box onto an empty receiver with no finiteness check. Measured empty=0, intersects(unit)=1, max corner non-finite. The constructor (Bounds.cpp:15-21) and expand(Point) (Bounds.cpp:26) cannot create this state: both force empty or ignore the non-finite point. The comment at Bounds.cpp:15 ("a NaN box must never intersect everything") holds for those two paths and fails once empty==false and a corner is NaN. The fields min_pt, max_pt, and empty are public (geometry.hpp:364-366), so the state is representable without a private back door.

nscad/tests/input_gate/bounds_non_finite.cpp:17-36 locks the constructor (NaN and Inf become empty and intersect nothing). nscad/tests/input_gate/geometry_non_finite.cpp:121-132 locks expand(Point). Neither constructs a non-empty NaN box, and neither contradicts the fail-open measurement. LES-GEOMETRY-004.

### GP-4 DEFECT outside the coordinate envelope. normalized() of a huge finite vector is {0,0}

Point.cpp:15-21 and geometry.hpp:324-325. For |component| >= 2^512 the square overflows, length() is +Inf, is_zero(+Inf) is false, and x/Inf is 0. Measured first collapse 0x1p+512, previous value 0x1p+511, on one axis and on both. length(1e200, 0) is +Inf; the value is finite (hex above). The returned {+0,+0} is the same sentinel as a vector shorter than GEOMETRIC_EPS (LES-INTERNAL-002).

Inside the envelope this does not fire. length_sq(1e8,1e8) is bit-exact 2e16. length is cr=1, 0.3555 ulp, abs_err=1.05961e-08 (about 0.01 um). Callers of normalized() seen in this audit (Constraint.cpp:130, :146, :163, and the polygon-offset chord use reported by the index) operate on coordinate differences. If those stay inside MAX_COORDINATE the collapse is unreachable. The comparator can downgrade on that ground. The function itself does not distinguish "too short" from "square overflowed".

### GP-C1 CONTRACT. L-infinity nearly_equals versus Euclidean normalized

Point.cpp:11-13 versus Point.cpp:15-17 plus policy.hpp:126-128. The point (GEOMETRIC_EPS, GEOMETRIC_EPS) nearly_equals the origin (each axis <= 1e-6) and does not normalize to zero (Euclidean length is about 1.414e-6, measured cr=1 ulp=0.1905). An axis-aligned vector of length GEOMETRIC_EPS does both. This is the inclusive rule of LES-POLICY-004, pinned by nscad/tests/geometry/geometry_primitives.cpp:631-640. Not a defect. Callers that mix the two predicates should know they answer different questions.

### GP-N1 NOTE. deg_to_rad(1e8) is 1.31 ulp off

geometry.hpp:451. abs_err=3.05086e-10 rad. At radius 1e8 m the displacement is 3.05086e-2 m. AST production callers: 0. rad_to_deg(deg_to_rad(45)) is bit-exact. deg_to_rad(180) is bit-exact with stored PI. Not filed as a defect.

### GP-D1 DOC. Stale operator== comment

geometry.hpp:291-292 says "EXACT operator== (strict-weak-ordering)". There is no operator==. exact_equal is at geometry.hpp:331-336 and is false for NaN versus NaN, so it is not an equivalence and not a strict weak order on all doubles. geometry.hpp:327-330 already says operator== was replaced by exact_equal.

### GP-D2 DOC. File comments claim operators they do not own

Point.cpp:1-3 says the file owns operator+, operator-, operator*, operator/, and length. Those are inline at geometry.hpp:297-309 and geometry.hpp:325. The file defines nearly_equals, normalized, distance_to, and distance_to_sq.

Bounds.cpp:1-4 says the file owns reset. reset is inline at geometry.hpp:382. The file defines the two-point constructor, both expand overloads, both contains overloads, and intersects.

## Not defects

- PI and TWO_PI are correctly rounded. The 2.44929e-16 figure matches the magnitude quoted under LES-MATH-001; the constant is not the reduction bug.
- normalized({GEOMETRIC_EPS, 0}) == {0,0} is the verified inclusive rule.
- operator/ by zero returning {0,0} is intentional and test-pinned. The defect is only the split with operator/=.
- Empty center {0,0} is documented at geometry.hpp:376-379.
- contains and intersects at +/-1e8 stay within 1.6222e-9 m and 5.82838e-9 m of a true 1 um expansion.
- Constructor and expand(Point) non-finite behavior matches the tests and the comment at Bounds.cpp:15.
- to_string covers 0..54, and the driver static_asserts match the comments for values 0 and 26..54 plus the text-alignment DXF numbers.
- try_consume wiping remaining to 0 on a too-large charge matches the comment at geometry.hpp:47-48. Sticky overflow after a public write of remaining is a consequence of the public fields, not a second bug.
- (1,1) normalized 0.56 ulp and the small perpendicular cross 0.60 ulp are below the 1 um contract.

## Tests inspected

Relevant ranges only. None of the inspected tests contradicted these measurements. None locks GP-1's compound-assignment side, GP-2's non-finite tolerance, or GP-3's non-empty NaN box.

Pinned contracts that this audit confirmed:

- nscad/tests/geometry/geometry_primitives.cpp:125-127 pins operator/ by 0.0 to {0,0}.
- nscad/tests/geometry/geometry_primitives.cpp:110-123 pins finite exact_equal and finite nearly_equals, including the 1e-6 versus 1e-7 boundary.
- nscad/tests/geometry/geometry_primitives.cpp:631-640 pins normalized at GEOMETRIC_EPS and one ulp past.
- nscad/tests/geometry/geometry_primitives.cpp:621-628 pins normalized({0,0}) == {0,0}.
- nscad/tests/geometry/geometry_primitives.cpp:8-38 and :41-71 exercise finite arithmetic and a finite box. Tolerances there are 1e-9, looser than the errors measured here.
- nscad/tests/geometry/geometry_primitives.cpp:133-134 compares deg_to_rad(180) with PI within 1e-12. The values are bit-exact. rad_to_deg(PI) within 1e-9 of 180; the return is the bit pattern of 180. The rest of Geometry_AngleConversions calls normalize_angle and angle, which are out of this unit.
- nscad/tests/geometry/geometry_primitives.cpp:644-662 pins empty contains nothing and expand(empty) does not change a finite box.
- nscad/tests/input_gate/bounds_non_finite.cpp:17-36 pins the constructor. Lines 41-67 go through CadDatabase and were not used as evidence about Bounds2D itself.
- nscad/tests/input_gate/geometry_non_finite.cpp:121-132 pins expand(Point). The rest of that file calls Geometry:: and is out of scope.
- nscad/tests/test_error_contract.cpp:10-90 pins KernelError integers 0..54, unique to_string names, and "1e8" in CoordinateOutOfRange. Agrees with the sweep (55 matches, 0 misses).

## Direct callee

normalized calls policy::is_zero (policy.hpp:126-128), which is abs(a) <= eps with eps defaulting to GEOMETRIC_EPS. NaN and Inf are not <= the epsilon, so they are not classified as zero. That matches the measured normalized({NaN,0}) and normalized({+Inf,0}) paths.

## Libm in this unit (LES-MATH-009)

- std::sqrt in Point2D::length, geometry.hpp:325.
- std::sqrt in Point2D::distance_to, Point.cpp:24.

std::abs, std::min, std::max, std::isfinite, and std::fpclassify are also called. Flag behavior above is this Apple clang only. Quiet-NaN division did not raise FE_INVALID. Signaling NaN did. The NaN box constructor did not raise FE_INVALID.

## Reproduce

Commands, compiler, driver file names, and the full observed output are in audits/geometry-primitives/3a57002/reproduce.md. Driver source: driver.cpp. Stub: stub/nscad/version.hpp. Captured logs: measured-O0.txt and measured-O2.txt (byte-identical). Binaries were left in /tmp, not in this directory.
