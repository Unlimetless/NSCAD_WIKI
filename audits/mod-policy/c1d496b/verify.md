# Verification report: mod-policy (Stage 1, independent)

Archive under test: audits/mod-policy/c1d496b/ (internal.md, reproduce.md, policy_audit.cpp, umbrella_audit.cpp, i386_audit.cpp, stub/nscad/version.hpp).
research.md was not opened.
Verifier writes: /tmp/nscad-audit/mod-policy/ (this report, e2e_probe.cpp, flags_probe.cpp, oracle.py). Binaries and outputs: /tmp/nscad-repro-mod-policy-c1d496b/ and /tmp/nscad-verify-policy/. No file under NSCAD_WIKI or nscad/ was modified. `git status --short` before and after: ` M wiki/sources/mod-policy.md` and `?? audits/mod-policy/c1d496b/`, both present at session start.

## 1. Summary

| verdict | count |
| --- | --- |
| VERIFIED | 54 |
| CONTRADICTED | 6 |
| INSUFFICIENT_EVIDENCE | 1 |
| total | 61 |

The live replay of reproduce.md Section 2 reproduces every number printed in internal.md, byte for byte. The four exit codes also match: compile 0 / run 0, compile 0 / run 0, expected fatal error, syntax-only 0. An independent exact-rational oracle (oracle.py, Python fractions and decimal) agrees with all 17 constant bit patterns and with every derived quantity. The end-to-end probe links the real kernel library and confirms Defects 1, 2 and 3 through the real out-of-line functions (Transform2D::inverse, ConstraintSolver::solve, Polygon2D::centroid). It confirms Defect 4 as a per-step bound.

Contradicted:
1. Defect 5 (internal.md:262, :264, :288, :298). The only caller of tessellate_bulge is tessellate_polyline. It drops the first point of every arc (nscad/src/geometry/Geometry.cpp:450-452), and hatch loops are built and capped through it (nscad/src/hatch/HatchLoops.cpp:82, :87). An arc therefore adds at most 256 points to a loop, which is what nscad/include/nscad/policy.hpp:115 says. The 257-point count is the standalone output of tessellate_bulge. The comment is not wrong.
2. internal.md:132. "nearly_equal(+Inf, +Inf) raised no sticky flags" is an artifact of -O2 constant folding of literal arguments. With runtime arguments, +Inf - +Inf raises FE_INVALID at -O2 and -O0. The archived driver itself prints invalid=1 at -O0.
3. internal.md:151. The FE_INVALID of is_zero(signaling NaN) does not come from std::abs. fabs on the sNaN raises nothing and returns the payload unchanged (0x7ff4000000000000). The ordered `<=` comparison (AArch64 fcmp) raises it.
4. internal.md:170. "this libm did not raise FE_INEXACT" is wrong: no libm function is called. std::floor is lowered to the inline AArch64 instruction frintm at -O0 and -O2, including in the archived driver.

Insufficient evidence: internal.md:97, the judgement "The wording is wrong" for the UNDERFLOW_EPS comment.

## 2. Provenance and environment

- `git log -1 -- nscad` = c1d496b04d4fe134bff69658ae3d849988e183a9 (2026-12-11 22:51:37 +0300). HEAD = b736526c53af56d57354ee96ca03c00769844160. `git diff --stat c1d496b b736526 -- nscad` is empty. The working tree has no changes under nscad/.
- policy.hpp and kernel.h were last changed by 5de45e379357b8f49144632a475270b8e1d75620 (2026-12-11 20:48:15 +0300).
- SHA-256: policy.hpp 423f8ca2ccbfe6013977a629a9449041f3e910692ca9fdd4f5479e39be17dd71 (247 lines); kernel.h ec02f02ed28405a0aa3d5fabf9798491de40caad714743a934e2fcf165800030 (46 lines).
- Host: arm64, Apple clang version 21.0.0 (clang-2100.1.1.101), target arm64-apple-darwin27.2.0.

## 3. Commands executed

All commands were run from /Users/ibrahim/NSCAD_WIKI unless a cd is shown.

Index queries:

    python3 scripts/query_index.py --tests policy
    python3 scripts/query_index.py --callers inverse
    python3 scripts/query_index.py --callers tessellate_bulge

Replay of reproduce.md Section 2 (verbatim flags, R=/tmp/nscad-repro-mod-policy-c1d496b):

    mkdir -p $R
    clang++ -std=c++20 -ffp-contract=off -fno-fast-math -fno-exceptions -fno-rtti -O2 -Wall -Wextra -Wpedantic \
      -I audits/mod-policy/c1d496b/stub -I nscad/include -o $R/policy_audit \
      audits/mod-policy/c1d496b/policy_audit.cpp nscad/src/geometry/Point.cpp      # exit 0, no warnings
    $R/policy_audit > $R/policy_audit.out                                           # exit 0
    clang++ -std=c++20 -ffp-contract=off -fno-fast-math -fno-exceptions -fno-rtti -O2 -Wall -Wextra -Wpedantic \
      -I audits/mod-policy/c1d496b/stub -I nscad/include -o $R/umbrella_audit \
      audits/mod-policy/c1d496b/umbrella_audit.cpp                                  # exit 0
    $R/umbrella_audit > $R/umbrella_audit.out                                       # exit 0
    clang++ -std=c++20 -ffp-contract=off -fno-fast-math -fno-exceptions -fno-rtti -O2 -Wall -Wextra -Wpedantic \
      -I nscad/include -c -o $R/umbrella_nostub.o audits/mod-policy/c1d496b/umbrella_audit.cpp
      # exit 1: nscad/include/nscad/geometry.hpp:25:10: fatal error: 'nscad/version.hpp' file not found
    clang++ -std=c++20 -fsyntax-only --target=i386-apple-macos10.15 -ffp-contract=off -fno-exceptions -fno-rtti \
      -I audits/mod-policy/c1d496b/stub -I nscad/include audits/mod-policy/c1d496b/i386_audit.cpp   # exit 0

Archived driver at -O0 (optimization sensitivity check):

    clang++ -std=c++20 -ffp-contract=off -fno-fast-math -fno-exceptions -fno-rtti -O0 -Wall -Wextra -Wpedantic \
      -I audits/mod-policy/c1d496b/stub -I nscad/include -o /tmp/nscad-verify-policy/policy_audit_O0 \
      audits/mod-policy/c1d496b/policy_audit.cpp nscad/src/geometry/Point.cpp
    /tmp/nscad-verify-policy/policy_audit_O0 > /tmp/nscad-verify-policy/policy_audit_O0.out      # exit 0
    diff /tmp/nscad-repro-mod-policy-c1d496b/policy_audit.out /tmp/nscad-verify-policy/policy_audit_O0.out
      # only line 54 differs: nearly_equal_inf_inf flags=0 invalid=0 (-O2) vs flags=1 invalid=1 (-O0)
    clang++ ... -O2 -S -o /tmp/nscad-verify-policy/policy_audit_O2.s audits/mod-policy/c1d496b/policy_audit.cpp
      # same flags and includes; 'bl _floor' count 0, 'frintm' count 6

Out-of-tree kernel build and test suite (CMake writes the generated version.hpp into the build tree, nscad/CMakeLists.txt:18-22):

    cmake -S /Users/ibrahim/NSCAD_WIKI/nscad -B /tmp/nscad-verify-policy/build -G Ninja \
      -DCMAKE_BUILD_TYPE=Release -DNSCAD_BUILD_TESTS=ON
    cmake --build /tmp/nscad-verify-policy/build --target kernel kernel_tests      # BUILD_EXIT=0
    cd /tmp/nscad-verify-policy/build && ./kernel_tests                            # Total 1721, Passed 1721, Failed 0

Verifier probes:

    clang++ -std=c++20 -ffp-contract=off -fno-fast-math -fno-exceptions -fno-rtti -O2 -Wall -Wextra -Wpedantic \
      -I /tmp/nscad-verify-policy/build/include -I /Users/ibrahim/NSCAD_WIKI/nscad/include \
      -o /tmp/nscad-verify-policy/e2e_probe /tmp/nscad-audit/mod-policy/e2e_probe.cpp \
      /tmp/nscad-verify-policy/build/libnscad_kernel.a && /tmp/nscad-verify-policy/e2e_probe
    for O in O2 O0; do clang++ -std=c++20 -ffp-contract=off -fno-fast-math -fno-exceptions -fno-rtti -$O \
      -Wall -Wextra -Wpedantic -I /Users/ibrahim/NSCAD_WIKI/nscad/include \
      -o /tmp/nscad-verify-policy/flags_probe_$O /tmp/nscad-audit/mod-policy/flags_probe.cpp \
      && /tmp/nscad-verify-policy/flags_probe_$O; done
    clang++ ... -O2 -S and -O0 -S of flags_probe.cpp       # frintm present, no 'bl _floor'
    python3 /tmp/nscad-audit/mod-policy/oracle.py
    diff <(grep -v '^//' /tmp/nscad-verify-policy/build/include/nscad/version.hpp) \
         <(grep -v '^//' audits/mod-policy/c1d496b/stub/nscad/version.hpp)        # exit 0, identical
    clang++ -std=c++20 -fsyntax-only -H -I audits/mod-policy/c1d496b/stub -I nscad/include \
      audits/mod-policy/c1d496b/umbrella_audit.cpp      # 27 of 27 nscad/include/nscad/*.hpp reached

## 4. Verdicts

### 4.1 Provenance, scope, reproduction

| id | claim (internal.md) | verdict | evidence |
| --- | --- | --- | --- |
| V01 | :3-5 source_commit c1d496b, HEAD b736526 with no nscad change, policy.hpp and kernel.h last changed in 5de45e3 | VERIFIED | git log and git diff, Section 2 |
| V02 | :7-9 SHA-256 and line counts of policy.hpp (247) and kernel.h (46) | VERIFIED | shasum -a 256, wc -l |
| V03 | :11-13 host, compiler, sizeof(size_t)=8, sizeof(long long)=8, streamoff=8, DBL and LDBL mantissa 53 | VERIFIED | replay lines arch_size_t=8 ... long_long_bytes=8; clang++ --version |
| V04 | :13 driver flags match nscad/CMakeLists.txt:414-428 | VERIFIED | -ffp-contract=off at nscad/CMakeLists.txt:417, -fno-exceptions at :424, -fno-rtti at :427. Citation correction: C++20 comes from nscad/CMakeLists.txt:10 (CMAKE_CXX_STANDARD 20) and :386 (cxx_std_20), not from 414-428. -O2 and -fno-fast-math are driver choices, not CMake flags. |
| V05 | :15 four direct AST tests; 0 callers of Transform2D::inverse | VERIFIED | query_index output: constraint_solver.cpp, geometry_primitives.cpp, hostile_characterization.cpp, test_r420_size_conversion.cpp; inverse @ nscad/src/geometry/Transform2D.cpp:129 callers (0). No src/ caller; the only callers are tests (nscad/tests/geometry/transform2d_basics.cpp:46, :167, :184, :248). |
| V06 | :23, :25, :55, :278 version.hpp is CMake-generated, not checked in; the stub equals project VERSION 1.1.0 | VERIFIED | nscad/CMakeLists.txt:4 VERSION 1.1.0; :18-22 configure_file to the binary dir; the stub matches the generated build/include/nscad/version.hpp apart from comments (diff exit 0) |
| V07 | :28-35 policy driver compiles warning-free and exits 0 | VERIFIED | replay.log compile_exit=0, run_exit=0, no diagnostics |
| V08 | :41-46 umbrella driver exits 0 | VERIFIED | replay.log |
| V09 | :48-55 no-stub compile fails at geometry.hpp:25 | VERIFIED | replay.log; nscad/include/nscad/geometry.hpp:25 |
| V10 | :57-62 i386 syntax-only check exits 0, not linked or run | VERIFIED | replay.log syntax_exit=0 |
| V11 | every numeric value printed in internal.md equals the live replay output | VERIFIED | all 92 policy_audit output lines and 6 umbrella_audit output lines of the replay were compared with the values quoted at :70-116, :126-183, :191-196, :206-209, :217-220, :241-248, :254-258, :270; no difference |

### 4.2 Constants

| id | claim | verdict | evidence |
| --- | --- | --- | --- |
| V12 | :66-86 every listed decimal constant is the correctly rounded double, with the listed bits | VERIFIED | oracle.py: float(Fraction(decimal)) gives the same bits for all 17 rows (match=1). Source lines nscad/include/nscad/policy.hpp:17, :26, :27, :33-39, :41, :42, :45, :46, :50, :143. |
| V13 | :88 INV_SQRT_2 is correctly rounded 1/sqrt(2) | VERIFIED | oracle.py: Decimal(2).sqrt()/2 at 80 digits rounds to 0x3fe6a09e667f3bcd (nscad/include/nscad/policy.hpp:41) |
| V14 | :89 GEOMETRIC_EPS*GEOMETRIC_EPS is bit-identical to MIN_LEN_SQ | VERIFIED | oracle.py geps_sq_double_ulp_vs_min_len_sq=0 |
| V15 | :90-91 ANGLE_ABS equals the runtime quotient and the literal 1e-14; the comment at policy.hpp:30-31 is exact | VERIFIED | oracle.py angle_abs_quotient_ulp_vs_1e-14=0; nscad/include/nscad/policy.hpp:32 |
| V16 | :93 the ULP at 1e8 is 2^-26 and the comment at policy.hpp:14-16 is right; GEOMETRIC_EPS is about 67 ULPs | VERIFIED | oracle.py: 2^26 <= 1e8 < 2^27, math.ulp(1e8) == 2^-26. GEOMETRIC_EPS/ULP is the double whose shortest repr is 67.108864. The value 67.108863999999997 at :93 is the same double printed with %.17g, not a different value. |
| V17 | :95 GEOMETRIC_EPS/PARALLEL_REL_TOL == 10 exactly; the relative test is tighter below 10 m and looser above | VERIFIED | oracle.py 10.0. The test at nscad/src/geometry/Geometry.cpp:20-23 is \|sin\| <= 1e-7, so the lateral offset over a length L is L*1e-7, which equals 1e-6 at L = 10 m. |
| V18 | :97 UNDERFLOW_EPS is a normal double, 4.4942328371557899e7 times DBL_MIN, 0 ULP | VERIFIED | oracle.py underflow_over_dbl_min=44942328.3715579 (same double), is_normal=1; nscad/include/nscad/policy.hpp:39 |
| V19 | :97 "The wording is wrong" for the comment "Subnormal underflow guard" | INSUFFICIENT_EVIDENCE | The comment at nscad/include/nscad/policy.hpp:39 admits the reading "a guard against subnormal underflow", and a normal threshold is what that reading predicts. Nothing in nscad/ states that the value itself is meant to be subnormal. |
| V20 | :97 BlockMath.cpp:53 use is consistent with the comment at BlockMath.cpp:45-51 | VERIFIED | nscad/src/block/BlockMath.cpp:53 `!(std::abs(e12) > policy::UNDERFLOW_EPS)` takes the axis branch at :54 |
| V21 | :99 ANGLE_EPS = 5.72957795e-8 deg; the comment at policy.hpp:27 matches | VERIFIED | oracle.py, Machin pi in Decimal at 80 digits: angle_eps_deg=5.729577951308e-8; nscad/include/nscad/policy.hpp:27 says "~5.73e-8 deg (~0.000000057 deg)" |
| V22 | :101-112 integer caps equal their expressions and are at the cited lines | VERIFIED | replay dos_integers_exact=1; nscad/include/nscad/policy.hpp:59, :71, :72, :92, :101, :143, :207, :210, :215, :224, :232; umbrella max_entities=1000000 |
| V23 | :114 HatchSegment is 32 bytes; the cap is 32,000,000 bytes ("~32 MB" at policy.hpp:67); a scanline index difference fits int64; the HatchEngine clip logic | VERIFIED | umbrella hatch_segment_bytes=32; nscad/include/nscad/hatch.hpp:108-111; 2^54 < 2^63-1; nscad/src/hatch/HatchEngine.cpp:292-293 sets k_end = k_start + MAX - 1, so the inclusive count is MAX |
| V24 | :116 MAX_SIZE_FROM_DOUBLE = 2^53 on LP64; the i386 static_asserts give 4294967295 | VERIFIED | oracle.py float(2^64-1) == 2^64; nscad/include/nscad/policy.hpp:174-176; i386 syntax-only exit 0 (compile time only; not linked and not run) |

### 4.3 Function contracts

| id | claim | verdict | evidence |
| --- | --- | --- | --- |
| V25 | :120 all seven functions are inline noexcept, do not throw, do not clamp, and leave out unchanged on failure | VERIFIED | nscad/include/nscad/policy.hpp:119-125, :148-165, :186-203, :236-243; every `out =` follows all rejections |
| V26 | :124-131, :133-136 nearly_equal is inclusive; the result rows (1,1), (0,eps), (0,eps+ulp), (0,-0), (qNaN,qNaN), (Inf,Inf)=0, eps=+Inf, eps=-1, eps=-0.0, the 1e8+1e-6 gap of 9.9837779998779297e-07 | VERIFIED | replay rows; oracle.py max_plus_eps_minus_max=9.98377799987793e-07 (67 ULPs of 2^-26) |
| V27 | :132 nearly_equal(+Inf, +Inf) "raised no sticky flags" | CONTRADICTED | The archived call passes literal infinities, which clang folds at -O2. flags_probe with volatile inputs prints nearly_equal_inf_inf_runtime flags=1 invalid=1 at -O2 and -O0, and the literal form prints invalid=1 at -O0. The archived driver at -O0 prints `nearly_equal_inf_inf flags=1 ... invalid=1`. nscad/include/nscad/policy.hpp:120 evaluates a - b, and +Inf - +Inf is an IEEE invalid operation. The return value 0 is correct. |
| V28 | :138 qNaN and Inf return false with no separate error code | VERIFIED | nscad/include/nscad/policy.hpp:119-125 return bool only |
| V29 | :142-150, :153 is_zero is inclusive; the rows eps, eps+ulp, -0.0, eps=-1, denorm_min with eps=0; qNaN, Inf and 0 raise no flags; the default eps treats a subnormal as zero | VERIFIED | replay rows; flags_probe is_zero_qnan_runtime and is_zero_inf_runtime flags=0 at -O2 and -O0 |
| V30 | :151 is_zero(signaling NaN) = 0 and raises FE_INVALID | VERIFIED | replay is_zero_snan flags=1 invalid=1; flags_probe is_zero_snan_runtime invalid=1 |
| V31 | :151 "The invalid flag comes from std::abs on a signaling NaN" | CONTRADICTED | flags_probe: fabs_snan_only flags=0, in_bits=out_bits=7ff4000000000000 (the sNaN is not quieted); le_snan_only invalid=1; le_qnan_only flags=0. On AArch64 fabs is a sign-bit operation. The quiet fcmp emitted for `<=` (nscad/include/nscad/policy.hpp:124) raises invalid only for a signaling NaN. |
| V32 | :157-159 floor and ceil to int64: finite and inclusive +/-2^53 rule, mathematical floor and ceil; 1776 comparisons with 0 mismatches | VERIFIED | replay convert_compared=1776 convert_mismatches=0; nscad/include/nscad/policy.hpp:148-165; kernel_tests Policy_CheckedFloatToInt_* all OK |
| V33 | :161-169, :171 boundary rows; floor(sNaN) ok=0, flags=0, out preserved; std::isfinite rejects before std::floor | VERIFIED | replay rows; flags_probe floor_int64_snan_runtime flags=0 out=99 and isfinite_snan_only flags=0 at -O2 and -O0; nscad/include/nscad/policy.hpp:149 |
| V34 | :170 floor(2.5) and floor(2.0) raise no flags | VERIFIED | replay floor_int_2_5 and floor_int_2 flags=0; flags_probe runtime rows flags=0 |
| V35 | :170 the parenthetical "this libm did not raise FE_INEXACT" | CONTRADICTED | No libm call exists. policy_audit_O2.s has 0 `bl _floor` and 6 `frintm`; flags_probe assembly has frintm at -O2 and -O0. std::floor at nscad/include/nscad/policy.hpp:150 is the AArch64 frintm instruction, which does not signal inexact. |
| V36 | :175-183 size conversions reject v < 0 (including negative subnormals and -0.5), accept -0.0 as 0, upper bound MAX_SIZE_FROM_DOUBLE | VERIFIED | replay rows; nscad/include/nscad/policy.hpp:187, :198 |
| V37 | :185 the rejection is deliberate; geometry_primitives.cpp:542 locks -0.5 for floor and ceil | VERIFIED | Citation correction: floor(-0.5) is at nscad/tests/geometry/geometry_primitives.cpp:541 and ceil(-0.5) at :542 |
| V38 | :189-196 checked_stream_size rows; the SIZE_MAX test is unreachable for long long on this host | VERIFIED | replay stream_* rows and stream_size_guard_dead_on_this_host=1; nscad/include/nscad/policy.hpp:236-243; LLONG_MAX = 2^63-1 < SIZE_MAX = 2^64-1 |
| V39 | :198 load_database rejects end_pos < 0 as FileReadError, maps false to DocumentTooLarge, and does not read size on that path | VERIFIED | nscad/src/format/Persistence.cpp:1049 (load_database), :1067-1076 |

### 4.4 Defects

| id | claim | verdict | evidence |
| --- | --- | --- | --- |
| V40 | Defect 1, :202-212 is_invertible uses `> DET_EPS`, inverse uses `< DET_EPS`; at \|det\| == DET_EPS validate and transform_selection refuse while inverse succeeds | VERIFIED | nscad/include/nscad/transform2d.hpp:104-106; nscad/src/geometry/Transform2D.cpp:131, :160; nscad/src/selection/Selection.cpp:619, :629-631. e2e_probe through the real out-of-line inverse(): det_on is_invertible=0, validate=27 (SingularTransform), inverse_ok=1, inv_m00=1000000000000. det_below gives inverse_ok=0 and an identity result; det_above accepts in both. The constructor order (m00, m01, m02, m10, m11, m12) at transform2d.hpp:37-40 makes det = DET_EPS*1 - 0*0. |
| V41 | Defect 2, :215-232 at exactly 1 um the strict MIN_LEN_SQ test is false, normalized() returns (0, 0), and the FixedDistance anchor collapses; PolygonSlice uses `>` at :91 and `<` at :95 | VERIFIED | nscad/include/nscad/geometry.hpp:324-325; nscad/src/geometry/Point.cpp:15-20; nscad/src/constraint/Constraint.cpp:163-164; nscad/src/polygon/PolygonSlice.cpp:91, :95. e2e_probe through ConstraintSolver::solve with anchor_a=(0,0) and distance 5: anchor_b (1e-6, 0) -> (0, 0); controls (0,0) -> (5,0), (2e-6,0) -> (5,0), next double above 1e-6 -> (5,0). Among 24 neighbouring x values on the axis, only x == GEOMETRIC_EPS collapses (collapse_window_count=1). |
| V42 | Defect 3, :236-248 centroid and is_ccw apply GEOMETRIC_EPS to an area; the trapezoid has area 0.75*GEOMETRIC_EPS, vertex-average error 1/144 m in x and h/18 in y; AREA_EPS would not change this case | VERIFIED | nscad/src/polygon/Polygon.cpp:50-61, :78-80, :96-104. e2e_probe Polygon2D: signed_area=7.5000000000000002e-07, is_ccw=0, centroid=(0.3125, 9.9999999999999995e-07). A control with h = 4 um (area 1.5e-6) gives is_ccw=1, centroid_x=0.30555555555555552. oracle.py with exact rationals: cx=11/36, avx=5/16, dx=1/144, dy=h/18, dx/GEOMETRIC_EPS=6944.44, area < AREA_EPS. AREA_EPS is used only at nscad/src/selection/SpatialIndex.cpp:141, :176. See note N1. |
| V43 | Defect 4, :252-257 the clamp at Geometry.cpp:521 overrides the chord error; clamp radius 800.001666 m; per-step sagitta at R = 1e8 is 1249.997395 m; last series term 25 | VERIFIED | nscad/src/geometry/Geometry.cpp:514-521. oracle.py with Decimal cos at 80 digits: clamp_radius=800.001666669 m, sagitta_R1e8_exact_step=1249.997395836 m (internal.md truncates to micrometres). See note N2: these are per-step bounds for a step of exactly 0.01 rad. |
| V44 | Defect 4, :258 the quarter circle ceils to 158 steps (159 points), under the cap, so the miss there is the angular floor, not the cap | VERIFIED | nscad/src/geometry/Geometry.cpp:528, :536; oracle.py (pi/2)/0.01 = 157.0796..., ceil 158; e2e_probe quarter_max points=159, realised max sagitta 1235.4770968 m. The scope matters: sweeps above 2.56 rad also hit the 256 cap (note N2). |
| V45 | Defect 5, :262-264 (fact part) tessellate_bulge emits up to 257 points; failure leaves 256 steps; the clamp is [2, 256]; the loop is `i <= steps`; test_r420 lines 142, 152, 158 state and assert 257 | VERIFIED | nscad/src/geometry/Geometry.cpp:526-536, :544-545; nscad/tests/test_r420_size_conversion.cpp:142, :152, :158; e2e_probe tessellate_bulge_fine_points=257; kernel_tests TessellateBulgeStepCountStaysCapped OK |
| V46 | Defect 5, :262 and :264 the 257-point output contradicts "each arc of a bulged boundary adds up to 256 loop points" at policy.hpp:115 | CONTRADICTED | The only caller is Geometry::tessellate_polyline (query_index --callers tessellate_bulge: 1 caller, nscad/src/geometry/Geometry.cpp:427). It inserts `arc.begin() + 1` and drops the shared start point (nscad/src/geometry/Geometry.cpp:450-452), and drops the closing point too on the last segment of a closed ring. Hatch loops are built with it (nscad/src/hatch/HatchLoops.cpp:82), and the MAX_SIMPLE_CHECK_VERTICES cap is applied to that ring (HatchLoops.cpp:87, nscad/src/internal/refint.hpp:128-131). e2e_probe with a closed 4-vertex ring: one finest arc gives 259 vertices (the arc segment contributes 256: 255 interior points plus its end vertex), a closing arc gives 259, two arcs give 514, and there are no consecutive duplicates. An arc never adds more than 256 points to a loop, so policy.hpp:115 is accurate. |
| V47 | :266 failure-path contracts: tessellate falls back to 256 steps silently; HatchEngine drops or clips with counters; MText leaves max_bytes = 0 (unbounded) | VERIFIED | nscad/src/geometry/Geometry.cpp:523-530; nscad/src/hatch/HatchEngine.cpp:274-279, :292-296; nscad/src/text/MText.cpp:69-80, :85 |

### 4.5 Scale notes, kernel.h, tests, result

| id | claim | verdict | evidence |
| --- | --- | --- | --- |
| V48 | :270 the ULP at 1e8 over DENOM_EPS is 1.4901161193847654e7; PolygonSlice uses 0.5 when \|denom\| <= DENOM_EPS; the four identities give 0 | VERIFIED | oracle.py ulp_over_denom_eps=14901161.193847654; nscad/src/polygon/PolygonSlice.cpp:78, :82. Methodological note: each identity pair is either the same exact real value rounded once ((A+B)(A-B) and A*A-B*B both round 1e16-9 once; (A+1)(A-1) and A*A-1 both round 1e16-1 once) or an exact power-of-two rescaling or a commutation. A zero difference is guaranteed by construction, and the operands are compile-time constants. The row does not test whether a false nonzero can occur. |
| V49 | :272 MAX_DIM_PRECISION = 6; the 7th decimal is 0.1 um; the 6th digit sits on the inclusive is_zero boundary | VERIFIED | nscad/include/nscad/policy.hpp:19-22, :26, :123-125 |
| V50 | :274 arc_angle_tol = max(ANGLE_ABS, GEOMETRIC_EPS/r), and ANGLE_ABS never wins inside the envelope | VERIFIED | nscad/src/internal/tolerance.hpp:43-45. Correctly rounded division is monotone in r, so fl(1e-6/r) >= fl(1e-6/1e8) = ANGLE_ABS for 0 < r <= 1e8 (oracle.py arc_angle_tol_monotone_at_max=1). |
| V51 | :278 kernel.h:19-44 includes 26 headers; the comment at kernel.h:2-6 lists the same 26 and omits semantic.hpp; semantic.hpp is reached via entities.hpp:10 | VERIFIED | nscad/include/kernel.h:2-6, :19-44 (26 #include lines); nscad/include/nscad/entities.hpp:10; clang -H reaches all 27 nscad/include/nscad/*.hpp |
| V52 | :284 geometry_primitives.cpp:455-618 coverage list; Point_AZeroVectorHasNoDirection (622-628) covers only the zero vector | VERIFIED | nscad/tests/geometry/geometry_primitives.cpp:455-618, :622-628 (see V37 for 541/542) |
| V53 | :286 hostile_characterization.cpp:430-497 coverage list | VERIFIED | nscad/tests/persistence/hostile_characterization.cpp:430-483, :489-497 |
| V54 | :288 test_r420 locks MAX_SIZE_FROM_DOUBLE and the 257-point tessellate_bulge cap | VERIFIED | nscad/tests/test_r420_size_conversion.cpp:58-67, :143-159 |
| V55 | :288 the 257 lock "contradicts only the comment at policy.hpp:115" | CONTRADICTED | Same evidence as V46. The test bounds the standalone tessellate_bulge output (nscad/tests/test_r420_size_conversion.cpp:150-158). The comment bounds points added to a loop (nscad/include/nscad/policy.hpp:114-115), and that count is at most 256 (nscad/src/geometry/Geometry.cpp:450-452). The two do not conflict. |
| V56 | :290 constraint_solver.cpp:207 uses nearly_equal only for the disabled-constraint assertion | VERIFIED | nscad/tests/geometry/constraint_solver.cpp:207 |
| V57 | :292 no inspected test locks an incorrect floor, ceil, stream-size or is_zero result | VERIFIED | the four files read; kernel_tests 1721/1721 pass in an out-of-tree Release build |
| V58 | :296 1776 conversions with 0 mismatches; all constants at 0 ULP; failure preserves out; NaN and Inf rejected; the size conversions reject the whole negative open interval | VERIFIED | V11, V12, V32, V36 |
| V59 | :298 summary of Defects 1 to 3 | VERIFIED | V40, V41, V42 |
| V60 | :298 "the 0.01 rad arc floor produces a sagitta of 1249.997395 m at MAX_COORDINATE" | VERIFIED | V43, with note N2: this is the per-step bound; the realised quarter-circle value is 1235.477 m |
| V61 | :298 "policy.hpp:115 says 256 loop points where the function and its test both use 257" | CONTRADICTED | V46, V55 |

## 5. Notes that do not change a verdict

N1 (Defect 3 completeness). The same pattern, a length tolerance applied to an area, appears at three more sites that internal.md does not list:
- nscad/src/polygon/Polygon.cpp:83 (ensure_ccw: signed_area() < -GEOMETRIC_EPS)
- nscad/src/polygon/PolygonSlice.cpp:100 (poly.area() > GEOMETRIC_EPS)
- nscad/src/polygon/PolygonOffset.cpp:869 (signed_area() <= GEOMETRIC_EPS)

N2 (Defect 4 scope). 1249.997395 m and 800.001666 m apply to a step of exactly MIN_ARC_STEP_RAD. Geometry.cpp:528 then takes ceil(|sweep|/dtheta), so the realised step is |sweep|/steps <= 0.01 rad. Realised maximum sagitta from e2e_probe with the default TESSELLATION_CHORD_ERROR (oracle.py agrees to 9 digits):
- quarter circle, R = 1e8: 159 points, 1235.4770968 m
- quarter circle, R = 801 m: 159 points, 0.0098962 m (within 0.01 m)
- quarter circle, R = 1000 m: 159 points, 0.0123548 m (exceeds 0.01 m)
- sweep 0.0105 rad, R = 1e8: 3 points, 344.53 m

Above 800.0017 m the clamp is active, and the chord error can exceed 0.01 m depending on the sweep. For sweeps above 2.56 rad the 256-step cap also applies: sweep 6 rad at R = 1e8 gives 257 points and 6866.38 m. nscad/include/nscad/geometry.hpp:522-523 documents the cap case ("at the 256 cap max_chord_error is not guaranteed") but not the MIN_ARC_STEP_RAD floor.

N3 (FP-flag methodology). The archived driver feeds literal arguments to the predicates at -O2, apart from the volatile sNaN rows. Rows that depend on runtime flag behaviour are therefore folding-sensitive: internal.md:132 changes between -O2 and -O0 (V27). The runtime probe confirms the other flag rows (qNaN, Inf, zero, floor of qNaN, 2.5 and 2.0).

N4 (determinant boundary test gap). nscad/tests/geometry/transform2d_basics.cpp:179-186 and :247-250 test only det = 0. No test pins inverse() or is_invertible() at \|det\| == DET_EPS.

## 6. Verdict counts by section

| section | VERIFIED | CONTRADICTED | INSUFFICIENT_EVIDENCE |
| --- | --- | --- | --- |
| 4.1 provenance and reproduction (V01-V11) | 11 | 0 | 0 |
| 4.2 constants (V12-V24) | 12 | 0 | 1 |
| 4.3 function contracts (V25-V39) | 12 | 3 | 0 |
| 4.4 defects (V40-V47) | 7 | 1 | 0 |
| 4.5 scale notes, kernel.h, tests, result (V48-V61) | 12 | 2 | 0 |
| total | 54 | 6 | 1 |
