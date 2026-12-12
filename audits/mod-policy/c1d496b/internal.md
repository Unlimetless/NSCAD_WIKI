# Internal audit: mod-policy

source_commit: c1d496b04d4fe134bff69658ae3d849988e183a9 (c1d496b, 2026-12-11 22:51:37 +0300), which is `git log -1 -- nscad`.
Repo HEAD: b736526c53af56d57354ee96ca03c00769844160 (b736526, 2026-12-12 05:52:15 +0300). That commit does not change `nscad/`.
`nscad/include/nscad/policy.hpp` and `nscad/include/kernel.h` were last changed by 5de45e379357b8f49144632a475270b8e1d75620 (5de45e3, 2026-12-11 20:48:15 +0300).

SHA-256:
- policy.hpp (247 lines): 423f8ca2ccbfe6013977a629a9449041f3e910692ca9fdd4f5479e39be17dd71
- kernel.h (46 lines): ec02f02ed28405a0aa3d5fabf9798491de40caad714743a934e2fcf165800030

Host: arm64, Apple clang 21.0.0 (clang-2100.1.1.101), target arm64-apple-darwin27.2.0.
Measured: sizeof(size_t)=8, sizeof(long long)=8, sizeof(streamoff)=8, DBL_MANT_DIG=53, LDBL_MANT_DIG=53.
long double is not a wider reference on this host. Oracles are integer (multi-limb decimal rounding, unsigned __int128, and a bit-level floor/ceil that does not call std::floor). Kernel flags used by the drivers match nscad/CMakeLists.txt:414-428: -std=c++20 -ffp-contract=off -fno-exceptions -fno-rtti.

Scope read: nscad/include/nscad/policy.hpp (full), nscad/include/kernel.h (full), and the direct call sites and callees named below. Direct AST tests from `python3 scripts/query_index.py --tests policy`: geometry_primitives.cpp, hostile_characterization.cpp, test_r420_size_conversion.cpp, constraint_solver.cpp. Only the policy-relevant ranges of those four files were read. `python3 scripts/query_index.py --callers inverse` reports 0 callers of Transform2D::inverse.

## Reproduction

Sources (no binaries) under audits/mod-policy/c1d496b/:
- policy_audit.cpp
- umbrella_audit.cpp
- i386_audit.cpp
- stub/nscad/version.hpp (CMake header is not checked in; project VERSION is 1.1.0 at nscad/CMakeLists.txt:4)

Include order on every compile that needs the stub: stub directory first, then nscad/include. The stub supplies nscad/version.hpp, which geometry.hpp:25 includes.

Policy driver (exit 0, -Wall -Wextra -Wpedantic clean):

    clang++ -std=c++20 -ffp-contract=off -fno-fast-math -fno-exceptions -fno-rtti -O2 -Wall -Wextra -Wpedantic \
      -I audits/mod-policy/c1d496b/stub \
      -I nscad/include \
      -o /tmp/nscad-policy-audit \
      audits/mod-policy/c1d496b/policy_audit.cpp \
      nscad/src/geometry/Point.cpp
    /tmp/nscad-policy-audit

Point.cpp is linked so Point2D::normalized() is the real function (nscad/src/geometry/Point.cpp:15-20). Transform2D::determinant and is_invertible are inline (transform2d.hpp:100-106). The inverse predicate was evaluated as the same expression Transform2D.cpp:131 uses; the out-of-line inverse() was not linked.

Umbrella (exit 0):

    clang++ -std=c++20 -ffp-contract=off -fno-fast-math -fno-exceptions -fno-rtti -O2 -Wall -Wextra -Wpedantic \
      -I audits/mod-policy/c1d496b/stub \
      -I nscad/include \
      -o /tmp/nscad-policy-umbrella \
      audits/mod-policy/c1d496b/umbrella_audit.cpp
    /tmp/nscad-policy-umbrella

Same umbrella translation unit without the stub include path:

    clang++ -std=c++20 -ffp-contract=off -fno-fast-math -fno-exceptions -fno-rtti -O2 -Wall -Wextra -Wpedantic \
      -I nscad/include \
      -c -o /tmp/nscad-policy-nostub.o \
      audits/mod-policy/c1d496b/umbrella_audit.cpp

fails at geometry.hpp:25: fatal error: 'nscad/version.hpp' file not found.

ILP32 syntax check only (exit 0). Not linked and not run:

    clang++ -std=c++20 -fsyntax-only --target=i386-apple-macos10.15 -ffp-contract=off -fno-exceptions -fno-rtti \
      -I audits/mod-policy/c1d496b/stub \
      -I nscad/include \
      audits/mod-policy/c1d496b/i386_audit.cpp

## Constants

Every decimal constant below is 0 ULP from an independent round-to-nearest-even decimal conversion. Measured bits are listed as printed.

| name | ulp | bits |
| --- | --- | --- |
| MAX_COORDINATE = 1e8 (policy.hpp:17) | 0 | 4197d78400000000 |
| GEOMETRIC_EPS = 1e-6 (policy.hpp:26) | 0 | 3eb0c6f7a0b5ed8d |
| ANGLE_EPS = 1e-9 (policy.hpp:27) | 0 | 3e112e0be826d695 |
| PARALLEL_REL_TOL = 1e-7 (policy.hpp:33) | 0 | 3e7ad7f29abcaf48 |
| MIN_LEN_SQ = 1e-12 (policy.hpp:34) | 0 | 3d719799812dea11 |
| DET_EPS = 1e-12 (policy.hpp:35) | 0 | 3d719799812dea11 |
| AREA_EPS = 1e-5 (policy.hpp:36) | 0 | 3ee4f8b588e368f1 |
| DENOM_EPS = 1e-15 (policy.hpp:37) | 0 | 3cd203af9ee75616 |
| NORMALIZATION_EPS = 1e-18 (policy.hpp:38) | 0 | 3c32725dd1d243ac |
| UNDERFLOW_EPS = 1e-300 (policy.hpp:39) | 0 | 1a56e1fc2f8f359 |
| MIN_ARC_STEP_RAD = 0.01 (policy.hpp:42) | 0 | 3f847ae147ae147b |
| TESSELLATION_CHORD_ERROR = 0.01 (policy.hpp:45) | 0 | 3f847ae147ae147b |
| TEXT_WIDTH_FACTOR = 0.6 (policy.hpp:46) | 0 | 3fe3333333333333 |
| DIM_CHAIN_MERGE_DIST = 1e-3 (policy.hpp:50) | 0 | 3f50624dd2f1a9fc |
| INV_SQRT_2 decimal (policy.hpp:41) | 0 | 3fe6a09e667f3bcd |
| MAX_SAFE_INTEGRAL = 9007199254740992 (policy.hpp:143) | 0 | 4340000000000000 |
| literal 1e-14 | 0 | 3d06849b86a12b9b |

INV_SQRT_2 also matches an integer isqrt rounding of 1/sqrt(2): inv_sqrt2_integer_ulp=0.
GEOMETRIC_EPS * GEOMETRIC_EPS vs MIN_LEN_SQ: 0 ULP (geometric_eps_squared_vs_min_len_sq_ulp=0).
ANGLE_ABS (policy.hpp:32) vs the runtime quotient GEOMETRIC_EPS / MAX_COORDINATE: 0 ULP.
ANGLE_ABS vs the literal 1e-14: 0 ULP. The comment at policy.hpp:30-31 is exact.

ULP at MAX_COORDINATE is bit-identical to 2^-26 (bits 0x3e50000000000000). Printed value 1.4901161193847656e-08, ulp_vs_2em26=0. The comment at policy.hpp:14-16 is correct. GEOMETRIC_EPS / that ULP printed 67.108863999999997. The mathematical ratio 2^26 / 1e6 is 67.108864; the printed double is the division of the stored (correctly rounded) 1e-6 by the exact ULP. The tolerance is about 67 ULPs at the envelope, above 1 ULP.

GEOMETRIC_EPS / PARALLEL_REL_TOL printed 10 and compared equal to 10.0 (exact_10=1). Below 10 m the relative parallel test is tighter than a 1 um gap; above 10 m it is looser. Geometry.cpp:20-23 documents that calibration for edges of at least 1 m. This is a measured boundary, not an arithmetic defect.

UNDERFLOW_EPS / DBL_MIN printed 44942328.371557899 and std::isnormal is true (underflow_is_normal=1). The value is a normal double, about 4.494232837e7 times DBL_MIN (denorm_min printed 4.9406564584124654e-324). The comment at policy.hpp:39 calls it a "Subnormal underflow guard". The number is the correctly rounded double of 1e-300 (0 ULP). The wording is wrong; the numeric value is not. BlockMath.cpp:53 uses `!(abs(e12) > UNDERFLOW_EPS)` so a tinier component takes an axis instead of a later normalize path. That use is consistent with the comment at BlockMath.cpp:45-51. Severity: comment only.

ANGLE_EPS in degrees, from a Machin pi (pi/4 = 4*atan(1/5) - atan(1/239)) at scale 1e18: machin_pi_1e18_abs_err=14, so the pi reference is off by 1.4e-17. angle_eps_degrees_1e16=572957795, which is 5.72957795e-8 deg. The comment at policy.hpp:27 ("~5.73e-8 deg") matches to three significant figures. The pi error does not move those digits.

Integer caps compared equal to their expressions (dos_integers_exact=1):
- MAX_UNDO_BYTES = 268435456 (policy.hpp:92), 256 * 1024 * 1024
- MAX_DOCUMENT_BYTES = 268435456 (policy.hpp:210)
- MAX_JSON_VALUES = 4194304 (policy.hpp:215)
- MAX_JSON_DEPTH = 128 (policy.hpp:207)
- MAX_ENTITY_ID = 9007199254740991 = 2^53 - 1 (policy.hpp:224)
- MAX_SAFE_INTEGRAL = 2^53
- MAX_HATCH_SCANLINES_PER_PATTERN_LINE = 10000 (policy.hpp:59)
- MAX_HATCH_SEGMENTS = 1000000 (policy.hpp:71)
- MAX_HATCH_EDGE_TESTS = 100000000 (policy.hpp:72)
- MAX_SEMANTIC_BYTES = 8192 (policy.hpp:232)
- MAX_ENTITIES = 1000000 (policy.hpp:101), printed by the umbrella driver

HatchSegment is two Point2D values (hatch.hpp:108-111). Umbrella measured hatch_segment_bytes=32 and hatch_segment_cap_bytes=32000000. The "~32 MB" comment at policy.hpp:67 matches 32,000,000 decimal bytes. A difference of two scanline indices inside +/- 2^53 fits in int64 because 2^54 < INT64_MAX (scanline_index_span_fits_int64=1). HatchEngine.cpp:288-293 is consistent: the inclusive count is k_end - k_start + 1, and the clip sets k_end = k_start + MAX - 1.

On this LP64 host MAX_SIZE_FROM_DOUBLE (policy.hpp:174-176) is 2^53, because static_cast<double>(SIZE_MAX) rounds to 2^64 and the min then selects MAX_SAFE_INTEGRAL. The i386 syntax check static_asserts that the same expression is the integer 4294967295 when sizeof(size_t)==4, and that it is <= MAX_SAFE_INTEGRAL. That translation unit was not executed.

## Function contracts

All seven functions are inline and noexcept (policy.hpp:119-243). They do not throw. They do not clamp. The conversions return false and leave the output parameter unchanged on failure. nearly_equal and is_zero have no output parameter and no status channel: a rejected comparison is a false boolean.

### nearly_equal(a, b, eps = GEOMETRIC_EPS) (policy.hpp:119-121)

Returns abs(a - b) <= eps. Inclusive.

Measured:
- nearly_equal(1, 1) = 1
- nearly_equal(0, GEOMETRIC_EPS) = 1
- nearly_equal(0, nextafter(GEOMETRIC_EPS, 2)) = 0
- nearly_equal(0, -0) = 1
- nearly_equal(qNaN, qNaN) = 0
- nearly_equal(+Inf, +Inf) = 0, and that call raised no sticky flags (Inf - Inf is NaN; the comparison is false)
- nearly_equal(1, 2, +Inf) = 1
- nearly_equal(1, 1, -1) = 0
- nearly_equal(1, 1, -0.0) = 1, because -0.0 compares equal to 0
- (MAX_COORDINATE + GEOMETRIC_EPS) - MAX_COORDINATE printed 9.9837779998779297e-07, and nearly_equal(MAX_COORDINATE, MAX_COORDINATE + GEOMETRIC_EPS) = 1. Adding 1e-6 at 1e8 is not exact; the stored gap is about 0.998 um and still inside the inclusive test.

Quiet NaN and Inf return false. They are not a separate error code.

### is_zero(a, eps = GEOMETRIC_EPS) (policy.hpp:123-125)

Returns abs(a) <= eps. Inclusive. +0 and -0 are zero.

Measured:
- is_zero(GEOMETRIC_EPS) = 1
- is_zero(nextafter(GEOMETRIC_EPS, 2)) = 0
- is_zero(-0.0) = 1
- is_zero(0, -1) = 0
- is_zero(denorm_min, 0) = 0
- is_zero(qNaN), is_zero(+Inf), is_zero(0): flags = 0
- is_zero(signaling NaN) = 0 and raises FE_INVALID (flags word 1, invalid=1). The invalid flag comes from std::abs on a signaling NaN.

Default eps treats a subnormal as zero. eps = 0 does not.

### checked_floor_to_int64 / checked_ceil_to_int64 (policy.hpp:148-165)

Return false, without writing `out`, when v is not finite or when the rounded value is outside [-MAX_SAFE_INTEGRAL, MAX_SAFE_INTEGRAL]. The bound is inclusive. Otherwise they store the mathematical floor or ceil and return true. -0 rounds to 0. floor(-2.5) = -3, ceil(-2.5) = -2.

The independent oracle decodes the IEEE significand and rounds in integer arithmetic. Named samples plus exponents -20 through 60: convert_compared=1776, convert_mismatches=0.

Boundary rows, all matched the oracle, sentinels preserved on failure:
- floor(-0) ok=1 out=0
- ceil(-2.5) ok=1 out=-2
- floor(-2.5) ok=1 out=-3
- floor(2^53) ok=1 out=9007199254740992
- floor(next double above 2^53) ok=0 out=42 preserved
- floor(-2^53) ok=1 out=-9007199254740992
- floor(next double below -2^53) ok=0 out=42 preserved
- floor(qNaN) flags=0, out preserved as 5
- floor(2.5) and floor(2.0) flags=0 (this libm did not raise FE_INEXACT)
- floor(signaling NaN) ok=0, flags=0, out preserved as 99. std::isfinite rejects the NaN before std::floor.

### checked_floor_to_size / checked_ceil_to_size (policy.hpp:186-203)

Same finite and upper-bound rules, plus `v < 0.0` is rejected before rounding. So every value in [-inf, 0) is rejected, including values whose mathematical ceil is 0. -0.0 is not < 0.0, so it is accepted as 0. The upper bound is MAX_SIZE_FROM_DOUBLE (2^53 on this host).

Measured, oracle matched, sentinel 77 preserved on failure:
- ceil(-0) ok=1 out=0
- ceil(negative subnormal) ok=0 out=77
- floor(negative subnormal) ok=0 out=77
- ceil(positive subnormal) ok=1 out=1
- floor(positive subnormal) ok=1 out=0
- ceil(-0.5) ok=0 out=77

The negative-open interval is a deliberate rejection, not a rounding error. geometry_primitives.cpp:542 locks the same rejection for -0.5 on both floor and ceil.

### checked_stream_size(size, max_bytes, out) (policy.hpp:236-243)

Returns false, without writing `out`, when size < 0, when uint64(size) > max_bytes, or when uint64(size) > SIZE_MAX. size == 0 and size == max_bytes are accepted, including max_bytes == 0 with size == 0.

Measured:
- size=-1, max=MAX_DOCUMENT_BYTES: ok=0, out stays 12345
- size=0, max=0: ok=1, out=0
- size=268435456, max=MAX_DOCUMENT_BYTES: ok=1, out=268435456
- one byte over that cap: ok=0, out stays 12345
- LLONG_MIN with max_bytes=UINT64_MAX: ok=0, out stays 12345. The negative test is what stops the unsigned wrap. On this host LLONG_MAX < SIZE_MAX, so the SIZE_MAX test is unreachable for every long long (stream_size_guard_dead_on_this_host=1).

load_database (Persistence.cpp:1067-1076) rejects end_pos < 0 as FileReadError before the call, and maps a later false return to DocumentTooLarge. `size` is not read on that path.

## Defects

### 1. Determinant equality is split

is_invertible uses abs(det) > eps (transform2d.hpp:104-106), default DET_EPS. inverse uses abs(det) < DET_EPS (Transform2D.cpp:131). On failure inverse sets *ok = false and returns identity(); it does not modify the input. validate() calls is_invertible() (Transform2D.cpp:160) and returns SingularTransform. transform_selection does the same (Selection.cpp:629-631) and returns 0.

A matrix with m00 = DET_EPS, m11 = 1, and the other entries 0 has determinant bit-identical to DET_EPS (det_on_bound printed 9.9999999999999998e-13, det_minus_eps_ulp=0). Measured:
- on the bound: is_invertible=0, inverse predicate rejects=0
- one ULP below: is_invertible=0, inverse rejects=1
- one ULP above: is_invertible=1, inverse rejects=0

At exact equality, validate and transform_selection refuse the matrix, and inverse would set ok=true and scale by 1/det. query_index reports 0 production callers of inverse. This is a public-function contract split, not a wrong determinant formula (the formula at transform2d.hpp:100-102 is m00*m11 - m01*m10).

### 2. MIN_LEN_SQ and normalized() disagree at 1 um

Point2D::length is sqrt(length_sq) (geometry.hpp:324-325). normalized() returns (0, 0) when is_zero(length) (Point.cpp:15-20).

The vector (GEOMETRIC_EPS, 0) has length_sq bit-identical to MIN_LEN_SQ and length bit-identical to GEOMETRIC_EPS (len_sq_vs_min_ulp=0, length_vs_eps_ulp=0). Then:
- length_sq < MIN_LEN_SQ is false (lt_min=0), because the comparison is strict
- is_zero(length) is true (is_zero_len=1)
- normalized() returned (0, 0) (norm_x=0, norm_y=0)

Constraint.cpp:163 uses the strict length_sq test, then calls normalized() on the other branch:

    Point2D u = (v.length_sq() < policy::MIN_LEN_SQ) ? Point2D{1.0, 0.0} : v.normalized();

At exact 1 um the fallback (1, 0) is not taken, and normalized() returns (0, 0), so anchor_b becomes anchor_a (Constraint.cpp:164). The fixed-distance direction collapses.

PolygonSlice.cpp uses two more predicates on the same constant:
- line 91 keeps a point only when distance_sq > MIN_LEN_SQ (equality drops it)
- line 95 pops the closing point only when distance_sq < MIN_LEN_SQ (equality keeps it)

At one squared length, three predicates give two answers, and the normalize path returns a zero vector rather than a unit vector.

### 3. is_zero applied to a signed area

Polygon2D::centroid (Polygon.cpp:96-104) takes the vertex average when is_zero(signed_area()). The default eps is GEOMETRIC_EPS, a length of 1e-6 m (policy.hpp:26). The area is in square metres. is_ccw uses signed_area() > GEOMETRIC_EPS (Polygon.cpp:78-80), the same length threshold on an area. AREA_EPS (1e-5, policy.hpp:36) is the named area threshold and is not used here. SpatialIndex.cpp:141 and :176 use AREA_EPS only as a nearly_equal tie-break on enlargement, which matches an area quantity.

Independent trapezoid, fan shoelace matching Polygon.cpp:50-61 (half the cross-sum about vertex 0):
vertices (0, 0), (0.5, 0), (0.5, h), (0.25, h), h = 2 * GEOMETRIC_EPS.

Measured:
- height_m = 1.9999999999999999e-06, height_is_zero = 0
- trap_area = 7.5000000000000002e-07, which is 0.75 * GEOMETRIC_EPS, area_is_zero = 1
- short-edge length_sq = h*h is not < MIN_LEN_SQ and is > MIN_LEN_SQ (trap_short_edge_sq_lt_min=0, short_edge_sq_gt_min=1)

The height is not a zero length, and the short edge is not a collapsed edge under either PolygonSlice predicate. is_zero(area) is still true, so centroid returns the vertex average and is_ccw is false.

Analytic centroid x of this trapezoid is 11/36. Vertex-average x is 5/16 = 0.3125 (printed trap_vertex_avg_x=0.3125). The separation is exactly 1/144 m. The driver printed err_x=0.0069444444444444198, which is 1/144 within 1 ULP (the double (11/18)*0.5 is not 11/36). Analytic y separation is h/18. Printed err_y=1.1111111111111119e-07. The x error is 1/144 m, about 6944 times GEOMETRIC_EPS. AREA_EPS is also larger than this area (7.5e-7 < 1e-5), so substituting AREA_EPS would still take the average on this polygon. The defect is the unit mismatch: a non-collapsed polygon is classified by a length tolerance, and the fallback is 1/144 m away from the area centroid.

### 4. MIN_ARC_STEP_RAD overrides the chord error

Geometry::tessellate_bulge computes dtheta = 2*acos(1 - chord/radius) and then, if dtheta < MIN_ARC_STEP_RAD, sets dtheta = MIN_ARC_STEP_RAD (Geometry.cpp:515-521). MIN_ARC_STEP_RAD and TESSELLATION_CHORD_ERROR are both 0.01 (policy.hpp:42-45), but one is radians and the other is metres.

Integer series for 1 - cos(step/2), fixed point 2^60, last term 25 on that grid (about 2.2e-9 m once multiplied by R = 1e8). The reported sagitta integer dropped 0 in units of 1e-6 m.
- Radius where the clamp starts to exceed the 0.01 m chord: chord_clamp_radius_micro_m=800001666, which is 800.001666 m.
- Sagitta at R = MAX_COORDINATE with the step clamped: sagitta_at_max_micro_m=1249997395, which is 1249.997395 m, not 0.01 m.

A quarter circle at the clamped step: (pi/2) / 0.01 has a nonzero remainder and ceils to 158 (quarter_circle_steps_ceil=158, remainder_nonzero=1). That is 159 points, under the 256 step cap. The chord-error miss is therefore not caused by the point cap. It is the angular floor.

### 5. Comment says 256 loop points; the function emits 257

policy.hpp:115 says each bulged arc adds up to 256 loop points via Geometry::tessellate_bulge. The conversion failure path leaves steps = 256 (Geometry.cpp:526-530). A successful count is then clamped to [2, 256] (Geometry.cpp:531-532). The loop is `for (i = 0; i <= steps; ++i)` (Geometry.cpp:536), so the maximum is 257 points. Endpoints are then overwritten with the caller's vertices (Geometry.cpp:544-545).

nscad/tests/test_r420_size_conversion.cpp:142 states the cap as at most 257 points. Line 152 asserts size <= 257. Line 158 asserts the finest case equals 257. That test matches the code and contradicts the sentence at policy.hpp:115. It does not lock a wrong floor or ceil.

Checked conversion failure in tessellate is a silent fallback to 256 steps, not an error return (Geometry.cpp:523-530). HatchEngine.cpp:274-279 drops the pattern line and increments dropped_pattern_lines. The cap at HatchEngine.cpp:292-296 clips and increments clipped_pattern_lines. MText.cpp:69-80 leaves max_bytes at 0 when checked_floor_to_size fails, and the comment says that means unbounded width. Those are caller contracts. The policy functions themselves still reject rather than clamp.

## Scale notes that are not wrong constants

DENOM_EPS is 1e-15 (policy.hpp:37). One ULP at MAX_COORDINATE divided by DENOM_EPS printed 14901161.193847654, about 1.4901161e7. PolygonSlice.cpp:78 and :82 replace the intersection parameter with 0.5 when abs(denom) <= DENOM_EPS. Four algebraic identities that are exactly zero, including (A+B)(A-B) versus A*A - B*B at A = MAX_COORDINATE, all computed to a difference of 0 (ident_hits_above_denom_eps=0, ident_worst_abs=0). No false nonzero was measured. The scale fact remains: a one-ULP cancellation residue at the envelope is about 1e7 times DENOM_EPS, so the guard cannot absorb it.

MAX_DIM_PRECISION = 6 (policy.hpp:22). The comment at policy.hpp:19-21 says a 7th decimal is 0.1 um, below GEOMETRIC_EPS. That sentence is right. The 6th decimal metre digit is 1e-6 m, which is the inclusive is_zero boundary, so two points is_zero calls the same can still differ in a displayed 6th digit. Boundary note only.

arc_angle_tol (nscad/src/internal/tolerance.hpp:43-45) is max(ANGLE_ABS, GEOMETRIC_EPS / r). For r in (0, MAX_COORDINATE], GEOMETRIC_EPS / r is at least ANGLE_ABS, and the two are bit-identical at r = MAX_COORDINATE. ANGLE_ABS does not change the result inside the envelope.

## kernel.h

kernel.h:19-44 includes 26 public headers. The leading comment at kernel.h:2-6 names that same list and does not name semantic.hpp. semantic.hpp is reached through entities.hpp:10. With the version stub on the include path, the umbrella parsed (umbrella_parsed=1), the version macros are 1.1.0 (version_macros_1_1_0=1), and a SemanticField is visible (semantic_kind=1). Without the stub, the include fails at geometry.hpp:25, as recorded above. The checked-in tree does not contain version.hpp; CMake generates it from the project version.

## Tests inspected

Only the four direct AST tests, and only the policy ranges.

nscad/tests/geometry/geometry_primitives.cpp:455-618 locks NaN and Inf rejection with the output preserved, 1e300 rejection, inclusive 2^53, nextafter rejection, negative size rejection including -0.5 for both floor and ceil (line 542), zero accepted, floor/ceil of +/- 2.5, and the is_zero edges (inclusive GEOMETRIC_EPS, one ULP past, -0.0, denorm_min at eps 0, is_zero(0, -0.0), is_zero(0, -1), NaN and Inf). These match the oracle. Point_AZeroVectorHasNoDirection (lines 622-628) checks only the zero vector. It does not cover the 1 um normalized() collapse, and it does not contradict it.

nscad/tests/persistence/hostile_characterization.cpp:430-497 locks negative stream sizes (including LLONG_MIN) with the output preserved, zero accepted, the exact document cap accepted, one byte over rejected, 2^32 rejected under the 256 MiB cap, LLONG_MAX rejected, and 2^32 accepted against UINT64_MAX only when sizeof(size_t)==8. Consistent with the implementation.

nscad/tests/test_r420_size_conversion.cpp locks MAX_SIZE_FROM_DOUBLE and the tessellation point cap of 257 (lines 142, 152, 158). The 257 lock matches Geometry.cpp:531-539 and contradicts only the comment at policy.hpp:115. It does not lock a wrong conversion.

nscad/tests/geometry/constraint_solver.cpp:207 uses nearly_equal only to assert that a disabled vertical constraint did not make two x coordinates equal. It does not pin a wrong predicate.

None of the inspected tests locks an incorrect floor, ceil, stream-size, or is_zero result.

## Result

The seven policy functions match the integer IEEE oracle on 1776 conversions with 0 mismatches, and every audited decimal constant is 0 ULP from an independent rounding. Failure preserves the output parameter. NaN and Inf are rejected. Size conversions reject the whole negative open interval, including values whose ceil is 0.

The arithmetic of the conversions is correct. The defects are contract and tolerance consistency: the determinant test is strict > in is_invertible and strict < in inverse; a vector of length exactly 1 um fails the MIN_LEN_SQ collapse test and then normalized() returns (0, 0); centroid and is_ccw apply a 1 um length tolerance to an area and mis-place a non-collapsed trapezoid by exactly 1/144 m; the 0.01 rad arc floor produces a sagitta of 1249.997395 m at MAX_COORDINATE; and policy.hpp:115 says 256 loop points where the function and its test both use 257.
