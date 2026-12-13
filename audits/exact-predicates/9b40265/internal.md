# Internal audit: exact-predicates

source_commit: 9b40265 (git log -1 --format=%h -- nscad, 2026-12-12 21:04:57 +0300)
Unit files: nscad/src/internal/exact_orient.hpp (140 lines), nscad/src/internal/exact_crossing.hpp (336 lines), nscad/src/internal/tolerance.hpp (53 lines)
Host: Apple clang 21.0.0, arm64. Both -O0 and -O2. Outputs differ only in the opt= line.
Reproduce: audits/exact-predicates/9b40265/reproduce.md

## Lessons applied

- LES-POLICY-008. Flag and value claims were run at -O0 and -O2 with volatile NaN, Inf, and zero. A separate probe reads AArch64 FPSR after the compare. -O0 and -O2 agree. Relational compares of NaN do not set FPSR.IOC on this host (see same_value). That is an observation, not a claim that the hardware never can.
- LES-POLICY-010. The orientation stress case is a non-degenerate det = +1 triple on the MAX_COORDINATE box, not an identity that is zero by construction. length_reaches is measured at need = MAX_COORDINATE. Parameter distances are measured at length 2e8 and at hypot(2e8, 2e8).
- LES-MATH-007. The oracle is dyadic integer arithmetic (uint32 limbs, unsigned __int128 products, __int128 crosses). IEEE division is only the cross-check for integers that fit in 53 bits. A second restoring divider on unsigned __int128 checks 2^80/3. Production BigInt is not the oracle.
- LES-POLICY-004 and LES-POLICY-012. The seven tolerance helpers share one distance, GEOMETRIC_EPS, and one boundary: strict outside, inclusive on the segment. EditTrim.cpp:459-460 is a same-class copy and matches that boundary for finite values.
- LES-POLICY-005. Parameter tests multiply t by a length. arc_angle_tol returns radians (meters divided by radius). Neither compares a length with an area.
- LES-POLICY-009. exact_range_ok has two caller outcomes, recorded below. They are not the same.

## What the code computes

orient_sign is the sign of (b - a) x (c - a). A Shewchuk ccwerrboundA filter uses eps = numeric_limits<double>::epsilon()/2, which is 2^-53 (nscad/src/internal/exact_orient.hpp:57-67). The test is strict greater-than. When the filter does not decide, differences are split with two_sum, products with an explicit fma (two_prod), and the 16 terms are summed by grow. The sign is the sign of the last non-zero expansion component (exact_orient.hpp:88-93).

exact_proper_crossing is the intersection of two open segments. It rejects a separating box and any orientation product that is not strictly opposite (exact_crossing.hpp:296-310), builds the intersection as an exact dyadic rational, and rounds each coordinate once with div_term_to_double (exact_crossing.hpp:327-333). An axis-aligned side snaps that coordinate to the endpoint value (exact_crossing.hpp:329-332).

The tolerance helpers turn a parameter into a length by multiplying by the segment length, or an angle into a length by multiplying by the radius, and compare with GEOMETRIC_EPS = 1e-6 (nscad/include/nscad/policy.hpp:26, nscad/src/internal/tolerance.hpp:17-51).

## Verdict

On the documented domain (finite coordinates inside exact_range_ok), the measured orientation signs, closed-segment predicates, products, and rounded crossings match the independent oracle.

- Orientation: 4351 integer triples, 0 sign mismatches, including 200 triples whose exact __int128 determinant is +1. 303 in-range dyadic triples, 0 mismatches. 148 collinear triples, all returned 0. Filter disagreements with the exact sign: 0.
- Crossing: 305 proper integer-endpoint crossings, 0 ulp disagreements with the independent nearest-even rational, max |rounded double - exact rational| = 7.3136737250531223e-09 m.
- mul_term, add_term, sub_term, and div_term_to_double matched the oracle on the cases below, including the tie-to-even quotients and an 8-limb all-ones product.

One contract defect: same_value returns true when either argument is NaN, so same_point does too. The comment at exact_orient.hpp:105 calls this bitwise equality. The body is an ordered compare (exact_orient.hpp:107). Details under Finding 1.

No inspected test locks that defect in, and none of the inspected tests contradicted the numeric findings. Direct AST tests of these 31 functions: 0 (query_index.py --tests internal).

## Finding 1. same_value is true for NaN

nscad/src/internal/exact_orient.hpp:105-108:

    // Bitwise-value equality of two doubles without -Wfloat-equal.
    return !(a < b) && !(b < a);

Measured with volatile inputs, identical at -O0 and -O2:

- same_value(-0, +0) = 1, fetestexcept = 0. Ordered compare, not a sign-bit test. Geometrically this is the right identity, and it matches ==.
- same_value(NaN, NaN) = 1, fetestexcept = 0.
- same_value(NaN, 1) = 1, fetestexcept = 0.
- (NaN == 1) = 0, fetestexcept = 0.
- same_point({NaN, 0}, {1, 0}) = 1.

The -O0 image of the compare is an fcmp, and the caller reads FPSR immediately after the call returns. FPSR.IOC is 0 and fetestexcept is 0 at both -O0 and -O2 (fenv_probe). LES-POLICY-008: do not report a raised FE_INVALID for this compare on this host. The return value is the defect.

IEEE == is false if either side is NaN. A bitwise test would be false for +0 versus -0 and false for two NaNs with different payloads. The function is neither.

Call-path consequence, from the sites actually read:

- check_offset_rings returns 1 before any same_value use when any source or ring vertex fails exact_range_ok (nscad/src/polygon/OffsetRingsCheck.cpp:342-349). NaN does not reach ring_is_ccw, same_side_of, ring_simple_exact, or half_of on that entry.
- exact_proper_crossing uses same_value only to snap an axis (exact_crossing.hpp:329-332), after the orientation gates. A segment with a NaN or Inf coordinate returned false and left the sentinel hit unchanged (measured). The snap did not run on those inputs.
- same_point is the same predicate on both coordinates (exact_orient.hpp:110-111). Its callers in OffsetRingsCheck.cpp (interior_sector, ring_simple_exact, interiors_disjoint) sit behind the same range gate.

The predicate is still wrong for a NaN that reaches it. exact_range_ok is a caller convention, not a check inside same_value.

## Contract of each function

No function here clamps. "Preserved" means an output parameter is left unchanged. two_sum and two_prod have no failure return; they always overwrite both outputs.

### exact_orient.hpp

two_sum (exact_orient.hpp:24-29). Knuth TwoSum. Always writes x and y. On the 16-by-16 finite grid (0, -0, +/-1, 3, -7, +/-1e8, +/-0.5, +/-2^-400, nextafter(1e8, 0), 1e-6, 2, 1e16) the dyadic residual of (x + y) - (a + b) had sign 0 (256 pairs, 0 failures). Volatile NaN + 1 writes NaN to both outputs. No reject.

two_prod (exact_orient.hpp:31-34). x = a*b, y = fma(a, b, -x). Same grid, 0 residuals. two_prod(1e8, 1e8) residual sign 0, low word bits 0: 1e16 is an exact double, so the error term is +0. Volatile NaN * 1 writes NaN to both outputs. No reject. The explicit fma is not removed by -ffp-contract=off.

grow (exact_orient.hpp:38-54). Shewchuk grow-expansion with zero elimination. Returns the new length. A zero component is dropped; a NaN is not FP_ZERO and would be kept. grow(empty, 1e16) then grow(..., 1) has length 2 and dyadic residual 0 against 1e16+1. grow of 1 then -1 has length 0. No output parameter besides the expansion buffer the caller passed, which is overwritten in place. No reject.

orient_sign (exact_orient.hpp:56-94). Returns -1, 0, or +1. Does not call exact_range_ok. The header (exact_orient.hpp:3-6) says callers check the range first. Inside that domain the sign matched __int128 for every integer trial and the dyadic oracle for every dyadic trial, including the scaled det = +1 case. Outside the domain, measured: orient_sign of a volatile NaN point returns -1; orient_sign of +Inf returns -1. It does not reject and it does not return a distinguished error. No output parameter. Filter uses strict > against ccwerrboundA, so an exact tie with the bound takes the expansion. No measured case sat on the bound.

Headline, LES-POLICY-010. Points (0,0), (99999999, 1e8), (99999998, 99999999). Both nonzero points pass exact_range_ok (1e8 inclusive, policy.hpp:17). __int128 determinant is +1 (oracle sanity). The double products cancel: float det = 0, bound = 6.6613380145241798, filter does not decide, orient_sign returns +1. The same triple scaled by ldexp(..., -400) is still in range (scaled_det1_in_range=1) and both orient_sign and the dyadic oracle return +1. The exact determinant there is 2^-800, which is normal. The expansion did not flush it to zero.

exact_range_ok (exact_orient.hpp:96-103). True only when both coordinates are finite, abs <= MAX_COORDINATE, and each is zero or abs >= 2^-400. Measured true: (0,0), (-0,-0), (+/-1e8, -/+1e8), (+/-2^-400). Measured false: nextafter(1e8, 1e9), nextafter(2^-400, 0), NaN, +Inf, -Inf. 0 mismatches. No output parameter. Rejects by returning false. Does not clamp.

same_value (exact_orient.hpp:106-108). See Finding 1. No output parameter. Does not reject NaN; it accepts it.

same_point (exact_orient.hpp:110-111). same_value on x and on y. same_point({NaN,0},{1,0}) is true. No output parameter.

on_closed_segment (exact_orient.hpp:116-120). Closed axis-aligned box, exact compares. Assumes collinearity (exact_orient.hpp:114-115) and does not recheck it. Measured: midpoint of (0,0)-(4,6) is true; (6,9) is false; vertical endpoint true; one unit past a vertical end false; (2,4), which is inside the box and not collinear, is true. Callers that were read invoke it only when orient_sign is 0 (exact_orient.hpp:136-137, OffsetRingsCheck.cpp:120, :245, :296-305). No output parameter. A NaN coordinate makes a compare false, so the predicate returns false. No clamp.

segments_meet (exact_orient.hpp:123-138). Closed segments. A strict separating box returns false. Otherwise true on a proper crossing (both orientation products negative) or when an endpoint lies on the other closed segment. 9 analytic cases (proper cross, T-junction, collinear overlap, collinear gap, separated, corner touch, degenerate point on a segment, degenerate point off a segment, and a crossing of (0,0)-(4,2) with (0,1)-(4,1)) plus 2000 random integer segments in [-1e8, 1e8]: 2009 trials, 0 mismatches against the same predicate evaluated with __int128. Does not check exact_range_ok. No output parameter. No clamp.

### exact_crossing.hpp

BigInt::trim (exact_crossing.hpp:24-31). Drops leading zero limbs. If none remain, clears neg. In place. No failure return.

big_from_u64 (exact_crossing.hpp:34-45). 0 becomes an empty non-negative value. Other values are one or two little-endian uint32 limbs, neg false. 0 and 2^64-1 matched. No failure.

cmp_abs (exact_crossing.hpp:47-57). Compares magnitude only (length, then limb). Empty equals empty. Ignores neg. 100 random uint64 pairs matched. No failure.

add_abs (exact_crossing.hpp:59-73). Unsigned add. 100 random uint64 pairs matched unsigned __int128. No failure. Does not read signs.

sub_abs (exact_crossing.hpp:75-90). Precondition: the caller has already ordered the arguments so |a| >= |b|, and a has a limb for every limb of b. The function does not check. sub_abs(1, 2) wraps: one limb, limb0 = 4294967295 (2^32-1), leftover borrow discarded, then trim. add_signed (exact_crossing.hpp:99-107) and div_term_to_double (exact_crossing.hpp:258) call it only after cmp_abs >= 0. Not an unguarded production path. No output preserved: it returns the wrapped magnitude.

add_signed (exact_crossing.hpp:92-109). Same-sign path adds magnitudes. Opposite signs subtract the smaller magnitude, so the sub_abs precondition holds. Measured: 5+7 = 12, -3+10 = 7, -3+1 = -2. Empty sum clears neg via trim. No failure return.

shl_bits (exact_crossing.hpp:111-132). bits <= 0 or empty input returns the value unchanged. Otherwise inserts whole limbs and shifts the remainder. shl_bits(1, 53) matched the independent shift. No failure.

shr1_inplace (exact_crossing.hpp:134-142). Logical right shift by one, then trim. shr1 of 5 is 2. Empty input stays empty. Overwrites the argument. No failure return.

top_bit (exact_crossing.hpp:144-155). Empty returns -1. Otherwise the index of the highest set bit. top_bit(1) = 0, top_bit(2^53) = 53. No failure.

term_from_double (exact_crossing.hpp:162-176). FP_ZERO, including -0, returns an empty non-negative term with pow2 0. Measured: volatile -0 is empty, neg = 0. The sign of zero is dropped. Finite non-zero values store the 53-bit frexp significand and pow2 = exponent - 53. Round-trip against the independent from_double matched on 1, -1, +/-1e8, 2^-400, 0, -0, 3, and (2^53-1)*2^-27. 0 mismatches.

Non-finite inputs are outside that contract. The conversion of a non-finite value to int64 is undefined. This clang did not trap. Observed, invalid_term probe, volatile inputs:

- NaN: 0 limbs, neg = 0, pow2 = -53, fetestexcept = 1 (FE_INVALID is bit 1). The zero early-return was not taken (that return leaves pow2 at 0).
- +Inf: two limbs, low 4294967295, high 2147483647, which is 2^63-1, neg = 0, pow2 = -53, fetestexcept = 1.
- -Inf: two limbs, low 0, high 2147483648, which is 2^63, neg = 1, pow2 = -53, fetestexcept = 1.

These values were not fed to exact_proper_crossing through term_from_double in the main driver. exact_range_ok rejects them first on the production caller.

mul_term (exact_crossing.hpp:178-211). Schoolbook product. An empty factor returns an empty magnitude, pow2 = sum of pow2, neg false. Otherwise the sign is the xor of the signs. Compared with an independent product that accumulates in unsigned __int128: 0 * 1, 1 * 1, the 53-bit all-ones significand squared, term_from_double pairs (1e8*1e8, 2^-400*1e8, -1e8*2^-400), and two 8-limb values of 0xFFFFFFFF squared. Geometric mismatches: 0. Dense mismatches: 0. The 8-limb all-ones square is wider than any product term_from_double can form (those significands are 53 bits). It passed anyway. No reject, no clamp.

add_term (exact_crossing.hpp:213-227). An empty argument returns the other term unchanged, including its pow2. Otherwise the larger pow2 is shifted down and add_signed is applied. add_term(1, -1) is an empty magnitude with neg false and pow2 = -52 (the aligned exponent is kept). Dividing that term by 1 yields +0 (bits 0). sub_term(1e8, 2^-400) and add_term(1e8, 1) matched the independent dyadic sum limb for limb. Mismatches: 0. No reject.

sub_term (exact_crossing.hpp:229-234). Flips the sign of a non-empty subtrahend and calls add_term. Covered by the add_term checks above.

div_term_to_double (exact_crossing.hpp:236-289). Comment: the caller guarantees a non-empty denominator. Empty numerator returns +0, including when the denominator is negative (bits 0). Empty denominator was called directly: it returns a finite double whose bits are 4616189618054758400, which is 4.0. It does not trap. exact_proper_crossing does not call it in that state (exact_crossing.hpp:319-321).

Defined quotients, all bit-exact against the independent nearest-even rounder (0 mismatches): 1/1, 1/2, 1/3, 2/3, 1/10, -1/3, 1e8/1, 1e16/7 = 1428571428571428.5. Ties: (2^53+1)/2^53 rounds to 1 (tie to even). (2^53+3)/2^53 = 1 + 3*2^-53, the midpoint between 1+2^-52 and 1+2^-51, rounds to 1+2^-51. (2^53+1)/2^52 rounds to 2. (2^54+3)/2^54 rounds up to nextafter(1). No clamp. A non-empty finite quotient overwrites nothing except the returned double.

exact_proper_crossing (exact_crossing.hpp:293-334). Returns false when the open segments do not properly cross. On every measured false return the sentinel hit {42, -7} was unchanged: separating boxes, parallel, collinear overlap, T-junction, a volatile NaN endpoint, a volatile +Inf endpoint, and the pair (0,0)-(1e308,1e308) with (0,1e308)-(1e308,0). So those inputs take an early return (exact_crossing.hpp:296-321) and do not reach the writes at 327-328.

On success it writes hit, snaps axis coordinates, then returns whether both components are finite (exact_crossing.hpp:327-333). The write happens before that finite test. No measured input took the "written, then false" path. In-range endpoints cannot place a proper intersection outside the finite range; the 1e308 attempt returned false before the write.

Correctness where it returned true. Integer endpoints in [-1e8, 1e8], truth is the exact rational (a1*den + da*num)/den in __int128, rounded by the independent nearest-even divider:

- Vertical x=5 with horizontal y=7: bit-exact (5, 7), axis snap.
- (0,0)-(1e8,0) with (0,1)-(1e8,-1): bit-exact against the rounded rational (the y side is the horizontal axis).
- (0,0)-(1e8,1) with (0,1)-(1e8,0), and the same with the second end at x = 1e8+3, and (0,0)-(1e8,1) with (0,1)-(100000003,0).
- 300 further random proper crossings (1321 attempts to find them).

305 trials, 0 misses, 0 false positives, 0 ulp mismatches, max |hit - rounded double| = 0, max |hit - exact rational| = 7.3136737250531223e-09 m. That maximum is below half an ulp at 1e8 (7.4505805969238281e-09). The non-dyadic sample hit is x = 50000000.749999985, absolute error 3.6511613625976539e-09 against half-ulp 3.7252902984619141e-09, and y = 0.50000000749999984, absolute error 4.410333643193175e-17 against half-ulp 5.5511151231257827e-17.

The vector-backed helpers are not noexcept. The kernel is built with -fno-exceptions, so a failed allocation would terminate. That path was not executed.

### tolerance.hpp

All seven are noexcept, have no output parameter, and do not clamp. NaN inputs make the relational tests false, except arc_angle_tol, which is a std::max.

param_inside (tolerance.hpp:17-19). True only when t*len and (1-t)*len are both strictly greater than GEOMETRIC_EPS. At t = GEOMETRIC_EPS/len for len = 2e8 and for the diagonal length, the product equals the stored constant and param_inside is false. len = 0: false. Negative len: false (the products are negative). NaN parameter: false.

param_before_start (tolerance.hpp:22-24). True only when -t*len is strictly greater than GEOMETRIC_EPS. At t = -GEOMETRIC_EPS/len the product equals the stored constant (plen_before_prod = 9.9999999999999995e-07, gap 0) and the predicate is false. len = 0: false. NaN: false.

param_after_end (tolerance.hpp:27-29). True only when (t-1)*len is strictly greater than GEOMETRIC_EPS. Forming the end parameter as t = 1 + GEOMETRIC_EPS/len and then evaluating (t-1)*len is not the same double as the start-side product, because 1 + a tiny value rounds. Measured:

- len = 200000000. before product = 9.9999999999999995e-07 (equal to the stored constant, gap bits 0). after product = 1.021405182655144e-06, which is 2.1405182655144e-08 m above the stored constant, so param_after_end is true at that formed t. One parameter ulp past the negative start boundary turns param_on_segment off (plen_on_out = 0).
- len = hypot(2e8, 2e8) = 282842712.47461903. after product = 1.0048591735576161e-06, excess 4.859173557616e-10 m, so param_after_end is again true. One parameter ulp past the start boundary is still on the segment (phyp_on_out = 1): the parameter ulp is finer than the product ulp. The product at the divided boundary is still equal to the stored constant (gap 0).

This is rounding of t near 1, not a second operator. The predicate implements the formula in the source. The excess is a few hundredths of a micrometer, inside the headroom LES-POLICY-010 records for GEOMETRIC_EPS at this magnitude (one ulp at 1e8 is 1.49e-8; GEOMETRIC_EPS is about 67 ulps). len = 0: false. NaN: false.

param_on_segment (tolerance.hpp:32-34). Inclusive: -s*len <= GEOMETRIC_EPS and (s-1)*len <= GEOMETRIC_EPS. At the start boundary above, true. One ulp further out on len = 2e8, false. len = 0: true for a finite parameter (both products are 0). NaN: false. Negative len: false for s = 0.5, because the products change sign and the <= tests fail.

same_param (tolerance.hpp:37-39). Inclusive abs(t1-t2)*len <= GEOMETRIC_EPS. At the start edge for both lengths, true. len = 0: true for t = 0 and t = 100. NaN: false.

arc_angle_tol (tolerance.hpp:43-45). max(ANGLE_ABS, GEOMETRIC_EPS/r), with ANGLE_ABS = GEOMETRIC_EPS/MAX_COORDINATE (policy.hpp:32).

- r = 1e8: bit-identical to ANGLE_ABS, printed 1e-14.
- r = 1: 9.9999999999999995e-07 (the stored 1e-6).
- r = 50: 2e-08, which is 1e-6/50.
- r = 0.001: 0.001.
- r = 0 (volatile): bits 9218868437227405312, which is +Inf.
- r = -1, NaN, and +Inf: each bit-identical to ANGLE_ABS (1e-14). Not rejected. std::max keeps the first argument when the compare is false, which is what a negative quotient and a NaN quotient do.
- r = numeric_limits<double>::denorm_min: +Inf (the division overflows).

angle_on_sweep returns -1 when d > sweep + arc_angle_tol(r) (EditTrim.cpp:139). With r = 0 the tolerance is +Inf, and a finite d is not greater than sweep + Inf, so every finite direction that reaches that line is treated as on the sweep. A zero radius is a single point, so that outcome matches the geometry. A negative or NaN radius silently uses 1e-14 rad instead. Those callers were not given a negative radius in the tests that were read.

length_reaches (tolerance.hpp:49-51). far >= need - GEOMETRIC_EPS, inclusive. At need = MAX_COORDINATE = 1e8:

- threshold = 99999999.999999002
- implemented shortfall = 9.9837779998779297e-07
- bias against the stored GEOMETRIC_EPS = -1.622200012206986e-09 m (stricter than the constant)
- half ulp of 1e8 = 7.4505805969238281e-09
- the double itself is accepted (reach_at_thr = 1)
- the next double toward zero is rejected, and its shortfall is 1.0132789611816406e-06, which is 1.327896118164067e-08 m past the stored constant

The bias is real and smaller than one ulp. There is no representable `far` near 1e8 that is within the stored GEOMETRIC_EPS and still rejected, and the first rejected double is already past it. NaN returns false. +Inf returns true (the compare succeeds). No clamp.

## Call sites and failure behavior

orient_sign does not check the range. These callers do, or they sit behind a caller that does:

- proper_crossing calls exact_proper_crossing only when all four endpoints pass exact_range_ok (PolygonBoolean.cpp:650-652). If any fails, it does not reject the crossing. It falls through to a double parameter test and may write hit (PolygonBoolean.cpp:657-670). That is a silent change of algorithm, not an error return.
- If all four are in range and exact_proper_crossing returns false, proper_crossing returns false immediately (PolygonBoolean.cpp:652-653).
- If exact_proper_crossing returns true, proper_crossing still requires coincident on both segments (PolygonBoolean.cpp:655), whose contract is distance at most GEOMETRIC_EPS (PolygonBoolean.cpp:70-71). A hit that is at most 0.5 ulp from the rational, as measured, is inside that tolerance at MAX_COORDINATE. This audit did not execute coincident.
- check_offset_rings returns 1 if any vertex fails exact_range_ok (OffsetRingsCheck.cpp:342-349) and only then calls ring_simple_exact. segment_segment_lower, which calls segments_meet (OffsetRingsCheck.cpp:94), is reached from check_offset_rings at line 377, after that gate.

param_inside's only production call is the line trim (EditTrim.cpp:901). param_before_start and param_after_end are the extend choice (EditTrim.cpp:977-978); no hit means NoIntersection at the caller, which was not re-audited past that call. length_reaches is reach_error (EditFillet.cpp:57), which returns KernelError::OutOfReach. arc_angle_tol is used by angle_on_sweep (EditTrim.cpp:139), fraction_on_sweep (EditTrim.cpp:161), and the arc interior test (EditTrim.cpp:864-869). The arc test multiplies the parameter by the sweep and compares with the angle tolerance, which is the length test written in radians.

EditTrim.cpp:459-460, curved edges, inlines the reject side of param_on_segment instead of calling it:

    h.t * elen < -GEOMETRIC_EPS || (h.t - 1) * elen > GEOMETRIC_EPS

For finite values this matches -s*len > GEOMETRIC_EPS || (s-1)*len > GEOMETRIC_EPS, because unary minus is exact. Straight edges at EditTrim.cpp:458 call param_on_segment. The copy is the same class and the same boundary. It is not a second convention. LES-POLICY-012: left as a residual copy, not a defect.

Dimension.cpp:458 is a different same_value, on dimension style fields. The test files' Big / mul_term types are copies. Neither is this unit.

## Tests inspected

query_index.py --tests internal reports no direct AST test of these headers. The transitive tests whose relevant ranges were read:

- nscad/tests/boolean/eps_boundary_contract.cpp:30 and :164 define their own Big and mul_term. within_eps_of_exact_crossing (line 1041) accepts a vertex within GEOMETRIC_EPS of the exact crossing (line 1066 compares squared distance with (GEOMETRIC_EPS * den)^2). That is 1e-6 m, not 0.5 ulp. It does not call production exact_proper_crossing. A rounding error between 0.5 ulp and 1e-6 would still pass, and a bug shared only with production mul_term would not be seen. The assertions do not pin a wrong 0.5-ulp value.
- nscad/tests/boolean/near_collinear_contract.cpp:25 and :159 are another private Big. area_matches (line 314) allows 16 ulps of a shoelace area, not a crossing coordinate.
- nscad/tests/tolerance/extend_reach.cpp. 5 mm past a 10 km end is an extend; 0.5 um past a 1 cm end is NoIntersection. Matches param_after_end (strict, 1e-6 m). Not an exact-boundary pin.
- nscad/tests/tolerance/trim_cut_distance.cpp. 5 mm before a 10 km end is a cut; 0.5 um before a 1 cm end is not inside. Matches param_inside.
- nscad/tests/tolerance/fillet_chamfer_reach.cpp. A fillet 3e-7 past the end is DegenerateLine; 2e-6 past the end is OutOfReach. Matches length_reaches at length 1 (the bias measured at 1e8 is far below these gaps).
- nscad/tests/tolerance/arc_trim_cut_distance.cpp:25. Radius 50, cutter 1e-6 rad before the end. Arc length of that offset is 50e-6 m. arc_angle_tol(50) = 2e-8 rad, so the cutter is about 50 tolerances inside the end, not on the boundary. The comment's "50 um (1e-6 rad)" matches r * angle. It does not pin a wrong tolerance.

None of the inspected tests contradicted these findings. None calls the production symbols by name, so none pins Finding 1.

## Measured error, summary

Bit-exact results are stated as 0 ulp above. Results that are not bit-exact:

- Non-dyadic crossing x: absolute error 3.6511613625976539e-09 m, half ulp 3.7252902984619141e-09 m.
- Non-dyadic crossing y: absolute error 4.410333643193175e-17 m, half ulp 5.5511151231257827e-17 m.
- Worst proper crossing in the 305: absolute error 7.3136737250531223e-09 m, and 0 ulp from the independently rounded rational.
- length_reaches shortfall at 1e8: 1.622200012206986e-09 m stricter than the stored GEOMETRIC_EPS. No representable misclassification at that magnitude.
- param_after_end at the formed end parameter: 2.1405182655144e-08 m over the stored constant at length 2e8, and 4.859173557616e-10 m over it at the diagonal length. The predicate then returns true. The start side at the same lengths matches the stored constant exactly (gap 0).
