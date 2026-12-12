# Internal audit: math (source_commit 9106f00)

Scope: nscad::kernel::math and nscad::kernel::detail::reduce_large_angle.
Repo HEAD at audit time: 25ea860. Last commit touching nscad/: 9106f00.
Module card wiki/sources/mod-math.md records source_commit 9106f00 and lists the seven math translation units. This audit also covers nscad/src/internal/angle_reduce.hpp, which is on the assigned file list and is not in that seven-file inventory.
Platform: Apple clang 21.0.0 (clang-2100.1.1.101), target arm64-apple-darwin27.2.0. FLT_EVAL_METHOD=0 (no excess precision). One platform only. g++ was not run.
Reference: audits/math/9106f00/ref_oracle.py, an original decimal series at precision 80 with ties-to-even conversion to binary64. It is not a libm, MPFR, or quad-precision library. It printed SELFCHECK pass=12 before scoring. Platform libm is used only as a second, non-independent comparison and is labeled as such.

## Verdict

On the contracted domains in nscad/include/nscad/math.hpp, the measured results meet the stated <= 1 ULP bound.

- sin, cos, atan, atan2: maximum 1 ULP versus the decimal reference on the scored sample.
- tan, asin, acos, hypot, kernel_sin, kernel_cos: maximum 0 ULP on that sample (bit-exact versus the reference on every scored point).
- sin_deg / cos_deg / sincos_deg: every multiple of 90 degrees with absolute value <= 999999990 (22,222,223 values) is exact 0 or +/-1. The small non-multiple catalog is 0 or 1 ULP, aside from the exact-zero path at 360 degrees explained below.

reduce_large_angle is a different contract. For |a| <= 1048576 it returns a unchanged. For |a| > 1048576 it returns std::fmod(a, TWO_PI) (nscad/src/internal/angle_reduce.hpp:18-22). That remainder is not an accurate reduction modulo 2*pi. Composing it with sincos produces absolute sine errors of 3.858e-11 just above 2^20, 1.417e-9 at 1e8 (MAX_COORDINATE), 0.296 at 1e16, and 1.593 at 1e20, where the sine even has the wrong sign. The header comment at angle_reduce.hpp:3-7 promises finiteness and bit preservation inside 2^20. It does not promise a correct angle. Callers that pass a stored angle through this function and then through sincos (Transform2D::rotation, arc and ellipse endpoints) therefore get a finite value of the wrong angle once the input exceeds 2^20. nscad/tests/test_math_migration_geometry.cpp:131 and :169 lock that fmod behavior.

## How to reproduce

Include order is nscad/include, then nscad/src, then the stub directory. The stub supplies only nscad/version.hpp so that angle_reduce.hpp -> geometry.hpp can include it outside a CMake build. Quoted includes of policy.hpp resolve beside geometry.hpp. The stub directory must stay last so it cannot shadow any real nscad header.

Shipping-flag build (measurement of record):

```
clang++ -std=c++20 -O2 -ffp-contract=off \
  -Inscad/include \
  -Inscad/src \
  -Iaudits/math/9106f00/stub \
  audits/math/9106f00/measure_math.cpp \
  nscad/src/math/Hypot.cpp \
  nscad/src/math/TrigArc.cpp \
  nscad/src/math/TrigInverse.cpp \
  nscad/src/math/TrigSinCos.cpp \
  nscad/src/math/TrigTan.cpp \
  -o /tmp/nscad-audit-bin-math/measure_math_off
```

```
/tmp/nscad-audit-bin-math/measure_math_off /tmp/nscad-audit-bin-math/samples.tsv
```

```
python3 audits/math/9106f00/ref_oracle.py /tmp/nscad-audit-bin-math/samples.tsv
```

Same compile with -ffp-contract=on, output /tmp/nscad-audit-bin-math/measure_math_on, then:

```
/tmp/nscad-audit-bin-math/measure_math_on -
```

Contraction canaries:

```
clang++ -std=c++20 -O2 -ffp-contract=off audits/math/9106f00/fp_canary.cpp -o /tmp/nscad-audit-bin-math/canary_off
clang++ -std=c++20 -O2 -ffp-contract=on audits/math/9106f00/fp_canary.cpp -o /tmp/nscad-audit-bin-math/canary_on
clang++ -std=c++20 -O2 -ffp-contract=on -DNSCAD_AUDIT_GUARD audits/math/9106f00/fp_canary.cpp -o /tmp/nscad-audit-bin-math/canary_guard_on
clang++ -std=c++20 -O2 -ffp-contract=fast audits/math/9106f00/fp_canary.cpp -o /tmp/nscad-audit-bin-math/canary_fast
clang++ -std=c++20 -O2 -ffp-contract=fast -DNSCAD_AUDIT_GUARD audits/math/9106f00/fp_canary.cpp -o /tmp/nscad-audit-bin-math/canary_guard_fast
```

Sources kept for reproduction: measure_math.cpp, ref_oracle.py, fp_canary.cpp, stub/nscad/version.hpp. Binaries were written only under /tmp/nscad-audit-bin-math/ and removed after the runs. The kernel CMake target passes -ffp-contract=off for non-MSVC (nscad/CMakeLists.txt:415-418) and /fp:precise for MSVC (nscad/CMakeLists.txt:402). -ffast-math and -Ofast are a configure-time fatal error (nscad/CMakeLists.txt:390-391).

## Symbols and error contracts

Public functions are declared in nscad/include/nscad/math.hpp. None of them is noexcept. None clamps an out-of-range finite input into range. Domain failures return a canonical quiet NaN, bits 7ff8000000000000, from detail::quiet_nan (nscad/src/math/TrigReduce.hpp:18 and :27). A signaling NaN is replaced by that payload; it is not propagated. Measured quiet-NaN bits: 7ff8000000000000.

Boundary constants, measured equal to the named values: MAX_RAD_BITS 0x4130000000000000 is 1048576 (2^20). MAX_DEG_BITS 0x41cdcd6500000000 is 1.0e9. Comparisons are strict greater-than on the absolute-value bits, so the endpoints themselves are accepted and the next double outward is rejected (TrigSinCos.cpp:50, TrigTan.cpp:105, TrigSinCos.cpp:85).

### nscad::kernel::math::(anon)::trunc_low32

Three identical internal-linkage copies: Hypot.cpp:29, TrigArc.cpp:42, TrigTan.cpp:40. Each clears the low 32 bits of the IEEE word. No domain check. Not reachable from outside the translation unit. Used only after the caller has already rejected NaN and Inf.

### nscad::kernel::math::hypot (Hypot.cpp:35)

Returns +Inf if either absolute value is Inf, and that test runs before the NaN test, so hypot(+/-Inf, NaN) and hypot(NaN, +/-Inf) are +Inf (Hypot.cpp:50-52). If either argument is NaN and neither is Inf, returns quiet NaN (Hypot.cpp:53-55). If the smaller magnitude is zero, returns the absolute value of the other argument, so hypot(x, 0) = |x| and both signed zeros become +0 (Hypot.cpp:56-58). If the exponent gap exceeds 2^60, returns a+b (Hypot.cpp:62-64), which is the correctly rounded hypotenuse when the smaller term is below half an ulp of the larger. Otherwise scales by 2^-600, 2^+1022, or 2^+600 to avoid overflow and underflow, takes a split square root, and rescales by writing the exponent bits (Hypot.cpp:66-102). Overflow of a finite pair such as (DBL_MAX, DBL_MAX) returns +Inf. No output parameters. Does not preserve anything; it always returns a new value.

Measured: hypot(+0,+0) and hypot(-0,-0) are +0. hypot(-3, 0) is 3. hypot(Inf, NaN) and hypot(NaN, Inf) are +Inf. hypot(NaN, 1) and hypot(signaling NaN, 1) are quiet NaN. hypot(DBL_MAX, DBL_MAX) is +Inf. hypot(min subnormal, min subnormal) is the min subnormal (sqrt(2)*2^-1074 rounds to 2^-1074). hypot(min subnormal, 0) is the min subnormal. Decimal sample n=24, all 0 ULP, including a 3-4-5 triple, 1e8, 1e200, 1e300, 1e-200, 1e-320, the 2^60 ratio boundary, and subnormals. Libm grid 90,000 pairs in [-20, 20]: max 1 ULP, 0 nonfinite mismatches.

### nscad::kernel::math::(anon)::eval_poly_ratio (TrigArc.cpp:46)

Rational approximation p/q in z. No domain check. Called only from asin and acos on z in [0, 1].

### nscad::kernel::math::asin (TrigArc.cpp:54)

If |x| > 1, including Inf, returns quiet NaN (TrigArc.cpp:57-58). Does not clamp. If |x| == 1, returns x*PIO2_HI + x*PIO2_LO, which rounds to +/-fl(pi/2) (TrigArc.cpp:60-61). If |x| < 2^-27, returns x, preserving signed zero (TrigArc.cpp:64-65). Otherwise a polynomial on [0, 0.5] or a sqrt form on (0.5, 1). No output parameters. Query index: 0 callers outside this function. Decimal sample n=14, all 0 ULP. Libm sweep 200,000 points in [-1, 1]: max 1 ULP.

Measured: asin(+0)=+0, asin(-0)=-0, asin(+1)=fl(pi/2) bits 3ff921fb54442d18, asin(-1) bits bff921fb54442d18, asin(nextafter(1, 2))=quiet NaN.

### nscad::kernel::math::acos (TrigArc.cpp:87)

If |x| > 1, including Inf, returns quiet NaN (TrigArc.cpp:92-93). Does not clamp. acos(1) returns +0. acos(-1) returns PI_HI + 2*PIO2_LO, which rounds to fl(pi) (TrigArc.cpp:95-96). For a tiny positive magnitude (high word <= 0x3c600000, about 2^-57) returns PIO2_HI+PIO2_LO (TrigArc.cpp:99-100). That cutoff is below half an ulp of pi/2, so dropping x there is the correctly rounded pi/2. No output parameters. Decimal sample n=14, all 0 ULP. Libm sweep 200,000 points in [-1, 1]: max 1 ULP.

Measured: acos(1)=+0, acos(-1) bits 400921fb54442d18, acos(nextafter(1, 2))=quiet NaN.

### nscad::kernel::math::atan (TrigInverse.cpp:63)

NaN returns quiet NaN (TrigInverse.cpp:67-68). |x| >= 2^66, and +/-Inf, return +/-(ATAN_HI[3]+ATAN_LO[3]), which rounds to +/-fl(pi/2) (TrigInverse.cpp:71-73). |x| < 2^-27 returns x, preserving signed zero (TrigInverse.cpp:76-77). All other finite values continue through a polynomial. No output parameters. Decimal sample n=30: 28 at 0 ULP, 2 at 1 ULP, max 1 ULP. Worst: x=fl(pi) hex 400921fb54442d18, got 3ff433b8a322ddd2, truth 3ff433b8a322ddd3, absolute error 2.220e-16 (1 ULP). Libm sweep 200,000 points in [-100, 100]: max 1 ULP.

Measured: atan(+0)=+0, atan(-0)=-0, atan(+Inf)=+fl(pi/2), atan(-Inf)=-fl(pi/2).

### nscad::kernel::math::atan2 (TrigInverse.cpp:112)

If either payload is a NaN, returns quiet NaN, including atan2(NaN, Inf) and atan2(Inf, NaN) (TrigInverse.cpp:118-119). This differs from hypot, which lets Inf win over NaN. If x is exactly +1, returns atan(y) (TrigInverse.cpp:122-123). Quadrant index m is built from the two sign bits; the mask `& 2` drops the exponent bit that a 62-bit shift would otherwise leak (TrigInverse.cpp:126).

Signed-zero and Inf cases, all measured, follow the IEEE quadrant rules and do not fall through into the division:

- y == +/-0 and x >= 0: returns y (signed zero). y == +0 and x < 0: +PI_HI. y == -0 and x < 0: -PI_HI (TrigInverse.cpp:128-137). Measured atan2(+0,+0)=+0, atan2(-0,+0)=-0, atan2(+0,-0)=+pi bits 400921fb54442d18, atan2(-0,-0)=-pi bits c00921fb54442d18.
- x == +/-0 and y nonzero: +/-PI_O_2 (TrigInverse.cpp:140-141). Measured atan2(+1,+0)=+fl(pi/2), atan2(-1,-0)=-fl(pi/2).
- Both Inf: +/-pi/4 or +/-3*pi/4 (TrigInverse.cpp:144-155). Measured atan2(+Inf,+Inf) bits 3fe921fb54442d18, atan2(+Inf,-Inf) bits 4002d97c7f3321d2, and the two negative-y counterparts with the sign bit set.
- y finite, x Inf: +0, -0, +pi, or -pi (TrigInverse.cpp:157-166). Measured atan2(+1,+Inf)=+0, atan2(-1,+Inf)=-0, atan2(+1,-Inf)=+pi, atan2(-1,-Inf)=-pi.
- y Inf, x finite: +/-pi/2 (TrigInverse.cpp:169-170).

For finite nonzero pairs, if the raw exponent-field gap k = ey-ex is greater than 60, z is set to a pi/2 constant and the x sign is discarded (TrigInverse.cpp:177-179). A true ratio above 2^60 puts the angle within about 2^-60 of +/-pi/2 (the x < 0 case is pi - atan(|y/x|), which is also within 2^-60 of pi/2), so the correctly rounded result is +/-fl(pi/2) and dropping the x sign is the right quadrant. If x < 0 and k < -60, z is set to 0 and the later branch returns +/-pi (TrigInverse.cpp:180-181 and :191-194). Otherwise z = atan(|y/x|). Subnormal inputs have a zero exponent field (TrigInverse.cpp:173-174), so k is not the true binary exponent gap and can be off by the subnormal leading-zero count (at most 52). The slack between 60 and 52, and the fall-through into atan for smaller gaps, kept every scored subnormal-scale pair inside 1 ULP. That is not a proof for every subnormal pair.

No output parameters. Decimal sample n=19: 18 at 0 ULP, 1 at 1 ULP. Worst: y=-4 (c010000000000000), x=-0.5 (bfe0000000000000), got bffb1f56fdeef010, truth bffb1f56fdeef00f, absolute error 2.220e-16 (1 ULP in that binade). Libm grid 90,000 pairs in [-20, 20]: max 1 ULP, 0 nonfinite mismatches.

### nscad::kernel::math::detail::quiet_nan (TrigReduce.hpp:27)

Returns the canonical quiet NaN. No inputs.

### nscad::kernel::math::detail::two_sum (TrigReduce.hpp:60)

Knuth TwoSum. Always writes both s and e. No rejection. Order-independent on the measured cases: two_sum(2^53, 1) and two_sum(1, 2^53) both give s bits 4340000000000000 (2^53) and e bits 3ff0000000000000 (1). two_sum(1, -1) gives s=0, e=0. Called from reduce_pio2 at TrigReduce.hpp:83, :88, and :92.

### nscad::kernel::math::detail::reduce_pio2 (TrigReduce.hpp:68)

Precondition, enforced by the public wrappers and not by this function: ax is non-negative and ax <= 2^20. A NaN argument would hit a float-to-int64 cast of a non-finite value; the public sin/cos/tan/sincos paths reject NaN and Inf before the call (ux > MAX_RAD_BITS). This audit did not call reduce_pio2 on NaN.

Always writes r_hi and r_lo. n == 0 returns r_hi = ax, r_lo = 0 (TrigReduce.hpp:71-74) with no pi/4 test. Otherwise a three-stage Cody-Waite subtraction of n*(PIO2_1+PIO2_2+PIO2_3+PIO2_3T) through two_sum. The comment at TrigReduce.hpp:67 says the remainder lies in [-pi/4, pi/4].

On the grid of k*fl(pi/2) and (k+0.5)*fl(pi/2) for k = 0..667544 with |x| <= 2^20 (1,335,089 reductions; the libm sin sample count 1,535,089 also includes 200,000 extra uniforms that are not in this counter):

- |r_hi| exceeded fl(pi/4) on 509497 reductions.
- Worst |r_hi| bits 3fe921fb5451c8be at argument 412ffab096680e50. fl(pi/4) is 3fe921fb54442d18. The difference is 891302 ulps of that binade, about 9.90e-11 radians. |r_lo| from TwoSum is at most half an ulp of r_hi (about 1e-16), so the pair (r_hi, r_lo) is outside [-fl(pi/4), fl(pi/4)] by about the same 9.90e-11. The comment is not a strict bound.
- Final sin and cos on that same grid stay within 1 ULP of platform libm (worst sin is fl(pi/4), 1 ULP; worst cos 1 ULP). The decimal stride of the same grid stays within 1 ULP. The overshoot is a false comment bound. It is not a demonstrated >1 ULP result on the tested set. The polynomial is being evaluated slightly outside the interval named in TrigReduce.hpp:96 and :111.

Decimal comparison of the (n, remainder) pair on 1366 finite samples: n matched on 1364. The two mismatches are fl(pi/4) and -fl(pi/4): code n=1, a remainder near -pi/4; the real x/(pi/2) is slightly below 0.5 because fl(pi/4) is slightly below true pi/4, so the true nearest quadrant is 0 and the true remainder is the input itself. Those two representations differ by pi/2 in the remainder and by 1 in n. They are the same angle. The final sin at fl(pi/4) is the 1 ULP case below, not a wrong-quadrant failure. The printed max remainder gap of 1.571 is that equivalent-angle pair. It is not the ordinary reduction error.

### nscad::kernel::math::detail::kernel_sin (TrigReduce.hpp:97)

If |x| < 2^-27, returns x and ignores y (TrigReduce.hpp:99-100). Otherwise an odd polynomial. iy == 0 uses the pure polynomial; iy != 0 folds in the low part y. No NaN guard. Decimal sample with y=0 and |x| <= fl(pi/4), n=11, all 0 ULP.

### nscad::kernel::math::detail::kernel_cos (TrigReduce.hpp:112)

If |x| < 2^-27, returns 1.0 (TrigReduce.hpp:114-115). Otherwise an even polynomial with the 0.3 / 0.78125 split (TrigReduce.hpp:119-131). No NaN guard. Decimal sample with y=0 and |x| <= fl(pi/4), n=11, all 0 ULP.

### nscad::kernel::math::(anon)::eval_quadrant (TrigSinCos.cpp:19)

Maps quadrant q&3 and a negative-input flag onto sin and cos. Always writes both outputs. The negative-input flag negates sin only.

### nscad::kernel::math::sincos (TrigSinCos.cpp:47)

If |x| > 2^20, or x is +/-Inf, or x is NaN, writes quiet NaN to both out_sin and out_cos and returns (TrigSinCos.cpp:50-54). Prior contents are overwritten, not preserved. Measured with prefilled outputs. On success, writes both outputs from reduce_pio2 + kernel_sin + kernel_cos + eval_quadrant. |x| == 2^20 is accepted.

### nscad::kernel::math::sin (TrigSinCos.cpp:68) and cos (TrigSinCos.cpp:75)

Thin wrappers around sincos. They return quiet NaN when sincos does. No separate range logic. On 20,001 samples across [-2^20, 2^20], sin was odd and cos was even at the bit level including signed zero (0 mismatches), and sincos matched sin and cos (0 mismatches).

Decimal sample, n=1368 each:

- sin: 1365 at 0 ULP, 3 at 1 ULP, 0 above 1 ULP. Worst: x=fl(pi/4) hex 3fe921fb54442d18, got 3fe6a09e667f3bcd, truth 3fe6a09e667f3bcc, absolute error 1.110e-16.
- cos: 1367 at 0 ULP, 1 at 1 ULP. Worst: x=1000 hex 408f400000000000, got 3fe1ff026793f1bc, truth 3fe1ff026793f1bb, absolute error 1.110e-16.

Libm comparison, 1,535,089 samples (the pi/2 grid above plus 200,000 uniforms in [-100, 100]): sin max 1 ULP at fl(pi/4); cos max 1 ULP at argument 40246b9c347764a4; 0 nonfinite mismatches. s^2+c^2 versus 1 reached 2 ULP on the 20,001-point identity sweep. That is an identity residual. Correctly rounded sin and cos need not make the sum of squares exact. It is not a function-error defect. The in-tree test locks the same 2 ULP allowance (nscad/tests/test_math_trig.cpp:138).

Measured specials: sin(+0)=+0, sin(-0)=-0, cos(+0)=cos(-0)=1, sin/cos of +Inf, NaN, and a signaling NaN are quiet NaN, sin/cos of nextafter(2^20) are quiet NaN.

### nscad::kernel::math::sincos_deg (TrigSinCos.cpp:82)

If |deg| > 1e9, or deg is +/-Inf or NaN, writes quiet NaN to both outputs (TrigSinCos.cpp:85-89). Prior contents are overwritten. On success, reduces with std::fmod(deg, 360) (TrigSinCos.cpp:93), picks a quadrant at 45/135/225/315 degrees, and on an exact 0-degree reduced value returns 0 or +/-1 (TrigSinCos.cpp:115-134). The q=2 arm writes sin = +0 even when the input is negative (TrigSinCos.cpp:126). At |r_deg| == 45 (high bits 0x4046800000000000) sin is copysign(cos, r_deg), so the two results are bit-identical (TrigSinCos.cpp:140-142). Otherwise kernel_sin/kernel_cos of r_deg*DEG_TO_RAD.

sin_deg and cos_deg (TrigSinCos.cpp:146 and :153) are wrappers. Query index: sin_deg callers 0, cos_deg callers 0, sincos_deg callers are only those two wrappers. No kernel geometry path uses the degree API. A 90-degree rotation therefore goes through radian sincos of fl(pi/2), whose cosine is the residual 0x3c91a62633145c07, not exact 0. The migration test locks that residual (nscad/tests/test_math_migration_geometry.cpp:49-53).

Exactness sweep: every multiple of 90 degrees from -999999990 through 999999990, 22,222,223 values, value_fail=0. Each result is exact 0 or +/-1. Of the negative inputs whose sine is zero, 2,777,777 (negative multiples of 360, quadrant 0) return sin=-0, and 2,777,778 (negative multiples of 180 that are not multiples of 360, quadrant 2) return sin=+0. Both are exact zeros. The header says "exact" at multiples of 90 degrees (math.hpp:26) and does not promise a signed zero at 180. Measured: sin_deg(-180)=+0, sin_deg(180)=+0, cos_deg(90)=+0, cos_deg(-180)=-1, sin_deg(+0)=+0, sin_deg(-0)=-0. sin_deg(nextafter(1e9)) is quiet NaN.

Decimal degree catalog, n=28:

- cos_deg: 20 at 0 ULP, 8 at 1 ULP, max 1 ULP. Worst: x=30 degrees hex 403e000000000000, got 3febb67ae8584cab, truth 3febb67ae8584caa, absolute error 1.110e-16.
- sin_deg: 20 at 0 ULP, 7 at 1 ULP, and one enormous ULP count at x=360 degrees hex 4076800000000000. The code returns +0 (0000000000000000) by the exact path. The series evaluation returned hex af97b6d71d20b96c, magnitude 2.000e-79, which is the leftover of reducing an integer multiple of a full turn with a truncated pi. The mathematical value is 0, and the contract requires exact 0. The ULP distance between +0 and a 2e-79 residual is not an accuracy failure. Absolute discrepancy 2.000e-79.

DEG_TO_RAD bits 3f91df46a2529d39 match the correctly rounded pi/180 (0 ULP). The 28-point catalog is not a dense sweep of [-1e9, 1e9]. Large-degree fmod by 360 was not scored degree-by-degree against the decimal reference. The exhaustive statement is only the multiples of 90.

Wrapper identity: 3,601 degree samples from -180 to 180 in steps of 0.1, sincos_deg matched sin_deg and cos_deg, 0 mismatches.

### nscad::kernel::math::(anon)::kernel_tan (TrigTan.cpp:45)

Internal linkage. Polynomial tangent on a reduced argument, with a reciprocal when iy < 0. No NaN guard. trunc_low32 splits the sum. Not called from outside this file.

### nscad::kernel::math::tan (TrigTan.cpp:102)

Same range gate as sin: |x| > 2^20, Inf, and NaN return quiet NaN (TrigTan.cpp:105-106). |x| == 2^20 is accepted. Odd quadrant passes iy=-1 so the kernel returns a reciprocal form, then the input sign is applied (TrigTan.cpp:114-116). There is one output, the return value. Measured: tan(+0)=+0, tan(-0)=-0, tan(+Inf) and tan(NaN) and tan(nextafter(2^20)) are quiet NaN.

Decimal sample n=1367, all 0 ULP, including the argument where platform libm is 3 ULP off. Libm comparison on the same 1,535,089-point set as sin: max 3 ULP at argument 40a99aeeddc9b531, 0 nonfinite mismatches. That 3 ULP gap is the libm value. The in-tree comment at nscad/tests/test_math_inverse.cpp:222-223 says the same thing and allows 3 ULP against libm. The decimal score says nscad tan matched the reference on every scored point, including that libm-worst argument (it was emitted into the sample file, and the tan histogram has no nonzero ULP bucket).

### nscad::kernel::detail::reduce_large_angle (angle_reduce.hpp:18)

If !(abs(a) > 1048576), returns a unchanged (angle_reduce.hpp:19-20). That keeps every bit, including -0, and it also returns a NaN input unchanged because the comparison is false. If abs(a) > 1048576, returns std::fmod(a, TWO_PI) (angle_reduce.hpp:22). Inf takes this branch and fmod returns NaN. Measured: bound 1048576 preserved (bound_preserved=1); the next double above 2^20 is bit-identical to std::fmod of that input (both hex 3fd58e8ec1774700); NaN in yields NaN; +Inf in yields NaN; -0 is preserved. On 20,001 samples in [-2^20, 2^20], sin/cos of the reduced value matched sin/cos of the original (reduce_id_mismatch=0). Query index lists 0 AST callees (std::fmod and TWO_PI are not kernel functions) and 9 caller functions. Reading those functions shows 20 call expressions, every one wrapped around sincos:

- nscad/src/geometry/Transform2D.cpp:15, :33, :41
- nscad/src/geometry/Entity.cpp:72, :78, :114, :210, :213
- nscad/src/block/BlockMath.cpp:161, :164, :235, :238
- nscad/src/edit/Grip.cpp:68, :72, :80
- nscad/src/snap/SnapEngine.cpp:338, :342, :355, :597
- nscad/src/text/MText.cpp:119

TWO_PI is nscad/include/nscad/geometry.hpp:34, literal 6.28318530717958647692. PI is geometry.hpp:33. Both stored doubles are the correctly rounded values of pi and 2*pi (0 ULP versus the decimal reference). TWO_PI bits 401921fb54442d18 equal 2*stored PI (ulp distance 0). The absolute distance from that double to the real number 2*pi is 2.449e-16. That residual, times the number of turns, is the phase error of an fmod reduction. std::fmod is platform libm, so bit identity of the |a| > 2^20 branch is not fixed by this source. Only one libm was measured. Inside |a| <= 2^20 the function does not call libm and the bits are the input bits.

Relationship to reduce_pio2: at and below 2^20 the two are consistent, because reduce_large_angle is the identity and sincos then runs reduce_pio2. Above 2^20, sin/cos/tan/sincos return quiet NaN, while reduce_large_angle returns a small fmod remainder and the caller feeds that already-wrong angle to the accurate reducer. The precise kernel then computes an accurate sine of the wrong angle.

Measured sin and cos of reduce_large_angle(a), versus the decimal sine and cosine of a. All 11 scored values are above 1 ULP. Negative inputs mirror the positives. Absolute errors:

```
a                         sin abs     sin ulp        cos abs     cos ulp
nextafter(2^20)           3.858e-11   694967         1.351e-11   121679
1e7                       3.537e-10   6371143        1.639e-10   1476610
1e8 = MAX_COORDINATE      1.417e-9    12759036       3.632e-9    65422692
1e16                      2.964e-1    2.821e15       2.493e-1    2.246e15
2^53                      1.300e-1    1.171e15       3.242e-1    6.408e15
1e20                      1.593e+0    (sign differs) 1.083e+0    (sign differs)
```

At 1e20 the code sine is positive (3fee53b1cc63debf) and the true sine is negative (bfe4a5e605fd6450). The reduction has lost the angle, not merely rounded it.

The 1e8 row is the coordinate-envelope case (MAX_COORDINATE = 1e8, nscad/include/nscad/policy.hpp:17). The unit-direction error is sqrt((1.417e-9)^2 + (3.632e-9)^2) = 3.90e-9. A point at distance 1e8 from the origin, rotated by this path, moves by about 0.390 length units. GEOMETRIC_EPS is 1e-6 (policy.hpp:26), so the displacement is about 3.90e5 times that tolerance. The same 3.90e-9 radian phase is about 3.90e5 times ANGLE_ABS (policy.hpp:32, GEOMETRIC_EPS/MAX_COORDINATE = 1e-14). It matches the turn count times the 2.449e-16 residual of the double 2*pi: 1e8/(2*pi) * 2.449e-16 is about 3.90e-9. At the first double above 2^20 the phase error is about 4.09e-11 radians, which is 0.0041 length units at radius 1e8, still thousands of geometric tolerances. The migration test freezes the 1e7 matrix bits (nscad/tests/test_math_migration_geometry.cpp:63-67). Those bits are exactly the inaccurate sine and cosine measured here (sin got 3fdaea414a28fc0b, cos got bfed085be7bf7ca3).

## Caller expectations

Arguments that stay inside the contracted domains behave as the callers assume. The large-angle wrapper does not.

Checked call sites, limited to the call and the lines that produce its argument:

- Geometry::angle is atan2 of a coordinate delta (Geometry.cpp:196-197). normalize_angle then applies std::fmod(rad, TWO_PI) and folds into [0, TWO_PI) (Geometry.cpp:200-206). Hatch feeds that normalized angle to sincos (HatchEngine.cpp:217 and :225), which is inside the 2^20 contract.
- Chord evaluation uses sin(phi) and sin(phi/2) for a bulge arc (Geometry.cpp:42-43). Those angles are O(1).
- Circular-segment area computes t - sin(t) and switches to a series for |t| < 0.01 because the difference cancels (Geometry.cpp:396-408). The cancellation is in the caller. sin itself is not the defect.
- Arc tessellation calls acos only when cos_half is strictly inside (-1, 1) (Geometry.cpp:516-518).
- bulge sweep is 4*atan(bulge) (Geometry.cpp:349). atan accepts any finite bulge and returns a value in [-pi/2, pi/2], so the sweep stays inside about 2*pi.
- Fillet clamps the dot product to [-1, 1] before acos (EditFillet.cpp:70-71), rejects phi near 0 and near pi (EditFillet.cpp:73-74), then calls tan(phi/2) and sin(phi/2) (EditFillet.cpp:76 and :83). Those arguments are inside the contracted range.
- Dimension angles a1 and a2 are atan2 results (Dimension.cpp:330-331). sincos is called on a1, a2, and mid_ang = a1 + span/2 (Dimension.cpp:342, :345, :358-361). span is folded into [0, TWO_PI), so mid_ang stays inside about [-pi, 2*pi]. No reduce_large_angle, and none is required.
- Ellipse parameter phi is atan2 of the major axis, then sincos(phi) (Entity.cpp:186-189), inside [-pi, pi]. Cardinal bounds use raw sincos of 0, PI/2, PI, and 3*PI/2 (Entity.cpp:83-92). Those constants are inside 2^20. cos(fl(pi/2)) is the 6.12e-17 residual, so a cardinal point at radius 1e8 is displaced by about 6.1e-9, which is below GEOMETRIC_EPS and below one ulp of a coordinate at 1e8 (ulp 2^-26 is about 1.49e-8). That residual is the radian path, not the large-angle fmod error.
- snap_polar takes atan2, rounds to a multiple of increment, and calls sincos without reduce_large_angle (SnapEngine.cpp:616-624). increment must be finite and greater than ANGLE_EPS, and the atan2 result is in [-pi, pi], so the snapped angle stays O(pi). snap_tangent calls acos(radius/d) only after d > radius + GEOMETRIC_EPS (SnapEngine.cpp:666-668). A correctly rounded quotient of those values is at most 1.
- partial_bulge calls tan((f1-f0)*sweep*0.25) with f in [0, 1] and with no range check (EditTrim.cpp:633). A sweep whose absolute value is above about 2^22 makes the argument exceed 2^20, and tan then returns quiet NaN. Bulge-constructed sweeps from 4*atan stay inside about 2*pi. A stored sweep from any other source is trusted. This is a caller gap, not a defect in tan.

hypot callers at coordinate scale 1e8 (block lengths, dimension distances, selection) are inside the region where the decimal sample was 0 ULP. hypot(1e8-scale, 1e8-scale) does not approach the overflow threshold.

## Direct tests

query_index --tests math lists five direct AST tests. Those five were read. The 111 transitive tests were not opened.

None of the five locks a result that contradicts the <= 1 ULP findings inside the contracted domains.

- nscad/tests/test_includes.cpp:249-250 checks only sin(0) and cos(0) bits.
- nscad/tests/test_math_trig.cpp:50-95 bit-locks a catalog that includes fl(pi/2) (lines 59-60, cosine residual 0x3c91a62633145c07) and both signs of 2^20 (lines 85-86). Those 2^20 bits sit inside the decimal sample, whose worst sine is the 1 ULP fl(pi/4) case, not 2^20. The accuracy sweep (lines 143-160) compares only [-100, 100] with platform libm and allows 2 ULP. It does not cover (100, 2^20] against an independent truth. NaN and range rules (lines 163-191) match the header. Degree bit table (lines 193-231) locks sin_deg(30) at 0x3fdfffffffffffff, which is 1 ULP below 0.5, and locks the 1e9 endpoint. That 1 ULP value is inside the contract. The test does not claim correct rounding.
- nscad/tests/test_math_arc.cpp:153-183 bit-locks hypot, including hypot(DBL_MAX, DBL_MAX)=+Inf (line 167) and hypot(Inf, NaN)=+Inf (lines 172-173). Both match the measured contract.
- nscad/tests/test_math_inverse.cpp:213-224 compares tan with libm only on [-1.5, 1.5] and allows 3 ULP, with a comment that macOS arm64 libm tan is the side that is 3 ULP off. The decimal score agrees: nscad tan was 0 ULP on the scored set.
- nscad/tests/test_math_migration_geometry.cpp:49-53 locks the 90-degree rotation at the radian residual, not at exact 0/1. Lines 63-67 lock the 1e7 rotation at the inaccurate fmod sine and cosine. Lines 130-137 require rotation(1e7) to be bit-identical to rotation(fmod(1e7, TWO_PI)). Lines 140-145 require the 2^20 boundary to match raw sin/cos. Lines 162-178 require reduce_large_angle to be the identity at 2^20 and equal to std::fmod just above it. These tests document the fmod behavior. They do not check the mathematical sine of an angle above 2^20, and they do not contradict the code or the comment in angle_reduce.hpp. They do contradict a reading in which reduce_large_angle should preserve the original angle modulo 2*pi.

## FP contraction and header hygiene

Each math .cpp and TrigReduce.hpp opens with `#pragma fp_contract(off)` for MSVC and `#pragma STDC FP_CONTRACT OFF` for clang. There is no GCC branch. A GCC build of these files is deterministic only because CMake passes -ffp-contract=off.

Canary, a volatile-loaded a*b+c that is not a math-library call:

- -O2 -ffp-contract=off: bits 0000000000000000
- -O2 -ffp-contract=on: bits 3970000000000000
- -O2 -ffp-contract=on plus the same pragma guard: bits 0000000000000000
- -O2 -ffp-contract=fast: bits 3970000000000000
- -O2 -ffp-contract=fast plus the pragma guard: bits 3970000000000000

The clang pragma blocks the default "on" mode and does not block -ffp-contract=fast. The kernel target sets -ffp-contract=off, which is the mode that was scored.

Rebuilding the math sources with -ffp-contract=on produced checksum b1d9494c3b006849, identical to the off build. The checksum mixes 2001 arguments of sin, cos, tan, asin, acos, atan, atan2, hypot, and sin_deg (measure_math.cpp:588-608). The on-flag log is a prefix of the off-flag log through the specials, the exact-90 sweep, the identity sweep, and the start of the libm atan2 line, and then the process stopped with that line truncated. That stop was not isolated to a single math call. The completed measurement is the -ffp-contract=off run. Checksum equality is the contraction result: with the pragma present, -ffp-contract=on did not change those 2001 results.

math.hpp has an include guard and no transitive includes. Public functions are extern "C++" linkage, not inline, not noexcept. angle_reduce.hpp includes the whole of geometry.hpp to obtain TWO_PI (angle_reduce.hpp:13, geometry.hpp:34), and geometry.hpp includes the generated nscad/version.hpp (geometry.hpp:25). Three copies of trunc_low32 are internal linkage only. kernel_tan, eval_quadrant, and eval_poly_ratio are anonymous-namespace functions and are not part of the exported ABI.

## What this sample does not prove

The decimal sample is a stride of the pi/2 grid (every 500th k), the catalog endpoints, and the libm-worst arguments. It is not every double in [-2^20, 2^20]. The 1.3e6-point libm comparison covers that grid but is not an independent truth; it agrees with the decimal stride to within 1 ULP, and for tan the libm side is the one that reaches 3 ULP. Degree values that are not multiples of 90 were scored at 28 points, not across the whole of [-1e9, 1e9]. Subnormal atan2 pairs were not exhaustively enumerated. reduce_pio2 was not called on NaN. No second compiler and no second libm were run, so cross-platform bit identity of std::fmod was not observed.
