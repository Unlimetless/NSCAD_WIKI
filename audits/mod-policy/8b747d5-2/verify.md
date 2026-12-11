# Independent verification: `audits/mod-policy/8b747d5-2/`

Verifier: independent cross-check, run with no subagents. `research.md` was not opened. Nothing was written inside `NSCAD_WIKI`. All compiled binaries and outputs are under `/tmp/nscad-verify-mod-policy-2/`. `git status --short` after the run shows only the pre-existing ` M AGENTS.md`.

## Result

- **Reproduction:** exact. The archived driver output and a fresh rebuild are byte-identical (`diff` exit 0, 93 lines). The umbrella program prints the same line, and the `SemanticKind` compile check succeeds.
- **Verdict counts:** the table has 43 rows. 37 are VERIFIED, 5 are CONTRADICTED, and 1 is INSUFFICIENT_EVIDENCE. Where a sentence mixes a correct measurement with a wrong conclusion, it is split into rows a and b. The 5 contradicted rows cover four distinct issues, because row 37b repeats row 18.
- **The four contradictions:**
  1. Comment finding 3 (`internal.md:84`), and the matching test-section sentence (`internal.md:213`), are wrong. The `policy.hpp:114-115` comment is correct. A bulged arc adds at most 256 points to a hatch loop, because `tessellate_polyline` drops the shared start point of each arc. `tessellate_bulge` alone returns 257 points.
  2. `internal.md:16` says "four comments in the same header disagree". Finding 4 concerns `kernel.h`, not `policy.hpp`, and finding 3 is not a disagreement.
  3. Finding 1 (`internal.md:80`) calls the comment's degree figure "milliradian-scale". It is microradian-scale. The ratio of about 995 is VERIFIED.
  4. The generalization in the Sterbenz paragraph (`internal.md:122`) is wrong. Same-sign pairs also give `nearly_equal == true` while the exact distance is greater than `eps`. Also, values within `GEOMETRIC_EPS` of each other are not always within a factor of two of each other.
- **Insufficient evidence:** the interpretive half of finding 2 (`internal.md:82`), that the word "subnormal" is wrong.
- **Minor citation slips:** these do not change any verdict.
  - `internal.md:84` cites `test_r420_size_conversion.cpp:151` for `<= 257`. The assertion is at line 152; line 151 is `>= 2`.
  - `internal.md:76` cites `policy.hpp:84` for the snap timing sentence. The timing text is at `policy.hpp:75-77`, and line 84 is the constant.

## Source state

- `nscad/include/nscad/policy.hpp`: 247 lines, SHA-256 `15008523af86cb72a9f3dfafada02b99cb74062c90d30205c5f1a4733a6461d0`.
- `nscad/include/kernel.h`: 45 lines, SHA-256 `8094f9adcf3589b14e6f4863d24b29651348ea8b738804504cfcfcaff5864b26`.
- `git log -1 --format=%h -- nscad/include/nscad/policy.hpp nscad/include/kernel.h` gives `8b747d5`.
- Working `HEAD` is now `78e534b`. `internal.md:3` recorded `8c470f8`, and `git diff --stat 8c470f8 78e534b -- nscad` is empty. Every cited `nscad/` line number therefore still applies.

## Commands run (from the repo root `/Users/ibrahim/NSCAD_WIKI`)

### A. reproduce.md Section 2, with outputs redirected to `/tmp/nscad-verify-mod-policy-2/`

```sh
V=/tmp/nscad-verify-mod-policy-2
clang++ -std=c++20 -ffp-contract=off -fno-fast-math -fno-exceptions -fno-rtti -O2 -Wall -Wextra -Inscad/include -o $V/policy_audit_bin audits/mod-policy/8b747d5-2/policy_audit.cpp            # compile1=0
$V/policy_audit_bin > $V/policy_audit.out.txt                                                        # run1=0
diff -u audits/mod-policy/8b747d5-2/policy_audit.out.txt $V/policy_audit.out.txt                      # diff=0 (no output)
clang++ -std=c++20 -ffp-contract=off -fno-fast-math -fno-exceptions -fno-rtti -O2 -Wall -Wextra -Inscad/include -Iaudits/mod-policy/8b747d5-2/stub -o $V/kernel_umbrella_bin audits/mod-policy/8b747d5-2/kernel_umbrella.cpp   # compile2=0
$V/kernel_umbrella_bin                                                                                # run2=0
#   UMBRELLA ge=0x1.0c6f7a0b5ed8dp-20 nearly_equal=1 is_zero=1
clang++ -std=c++20 -ffp-contract=off -fno-fast-math -fno-exceptions -fno-rtti -O2 -Wall -Wextra -c -Inscad/include -Iaudits/mod-policy/8b747d5-2/stub audits/mod-policy/8b747d5-2/umbrella_semantic.cpp -o $V/umbrella_semantic.o   # compile3=0
```

### B. Verifier's own checks (independent of the audit driver)

1. **Exact-rational constant check.** The script uses only the Python standard library (`fractions`, `decimal`, `math`) and an 80-digit literal for π. It is a script file; no `-c` and no stdin.

   ```sh
   python3 /tmp/nscad-verify-mod-policy-2/exact_consts.py > /tmp/nscad-verify-mod-policy-2/exact_consts.out   # exit 0
   ```

   Output (abridged; the full file is in `/tmp`):

   ```text
   PYCONST <17 constants>: every signed_err identical to internal.md:40-56; closest=1 for all
   PYCONST INV_SQRT_2 literal_eq_hex=1 closest=1 (midpoint-square test)
   PYREL angle_abs_eq_div=1  ulp_maxc=0x1p-26  geom_over_ulp=+6.71088639999999969e+1  denom_over_ulp=+6.71088640000000052e-8  ulp_over_denom=1.490116e+07
   PYREL exact_sq_cmp=-1 fl_sq_eq=1 fl_next_sq_gt=1
   PYREL underflow_normal=1 u_over_dblmin=+4.49423283715578988e+7 sqrt_dblmin_eq_2m511=1 s_over_u=+1.49166814624004131e+146
   PYREL product_1e-160_sq=1e-320 subnormal=1 both_factors_gt_u=1
   PYREL angle_eps_deg=5.72957795130823244e-8 comment_deg_in_rad=9.948377e-7
   PYREL one_milliradian_deg=5.729578e-2 one_microradian_deg=5.729578e-5
   PYDIGITS inv_sqrt2_err_25=4.8336466567264565185935844e-17 angle_ratio_25=9.9483767363676779688643018e+2
   PYREL entity_id=9007199254740991 plus1_eq_2p53=1 undo=268435456 json=4194304
   PYREL size_max64_as_double=0x1.0000000000000p+64 size_max32_exact=1
   ```

   Truncated to 18 significant digits, the 25-digit values give `+4.83364665672645651e-17` and `+9.94837673636767796e+2`, exactly as the archive prints them.

2. **Predicate and converter checks.** The exact reference for `|a−b| ≤ eps` is the TwoSum/TwoDiff error-free transform: `a − b = s + t` exactly.

   ```sh
   clang++ -std=c++20 -ffp-contract=off -fno-fast-math -fno-exceptions -fno-rtti -O2 -Wall -Wextra -Inscad/include -o /tmp/nscad-verify-mod-policy-2/verify_checks_bin /tmp/nscad-verify-mod-policy-2/verify_checks.cpp   # exit 0, no warnings
   /tmp/nscad-verify-mod-policy-2/verify_checks_bin   # exit 0
   ```

   ```text
   V1 audit_set n=2800 mismatch_exact=12 mismatch_rounded=0
   V2 symmetric_set n=11200 mismatch_exact=64 mismatch_rounded=0 same_sign=0
   V2b pos_half_neg_dblmin got=1 exact=0 | neg_ge_pos_dmin got=1 exact=0 | neg_area_pos_dmin got=1 exact=0
   V3 same_sign a=0x1.0c6f7a0b5ed8ep-20 b=0x1.8p-73 ulpGE=0x1p-72 fl(a-b)=0x1.0c6f7a0b5ed8dp-20 t=0x1p-74 nearly_equal=1 exact=0
   V4 same_sign_sweep n=16384 mismatch=124 max_excess_in_ulpGE=0.484375
   V5 sterbenz n=1000000 inexact=0 predicate_mismatch=0
   V5b pair_1e-7_1e-9 within_ge=1 ratio=100 a_minus_b_exact=0
   V6 inf_inf_infeps=0 ninf_ninf_infeps=0 iszero_ninf_infeps=1 nan_eps_zero_iszero=0
   V7 iszero_random n=11993922 mismatch=0
   V8 converters_random n=1998986 bad=0 neg_open_unit=492389 ceil_size_rejected=492389
   V9 llong_max_doc=0 two32_doc=0 preserved=1 small100=1 out=100
   V10 g2_eq_minlensq=1 next_g2_gt=1 next_g2=0x1.19799812dea13p-40 minlensq=0x1.19799812dea11p-40
   V11 area_tie fl(1+AREA_EPS)-1=0x1.4f8b588e4p-17 AREA_EPS=0x1.4f8b588e368f1p-17 nearly=0 exact=0
   ```

3. **Loop points per bulged arc.** This is linked against the real `Geometry.cpp`, using the default `TESSELLATION_CHORD_ERROR`, which is the `HatchLoops.cpp:82` path.

   ```sh
   clang++ -std=c++20 -ffp-contract=off -fno-fast-math -fno-exceptions -fno-rtti -O2 -Wall -Wextra -Inscad/include -Iaudits/mod-policy/8b747d5-2/stub -Inscad/src -o /tmp/nscad-verify-mod-policy-2/tess_count_bin /tmp/nscad-verify-mod-policy-2/tess_count.cpp nscad/src/geometry/Geometry.cpp nscad/src/geometry/Point.cpp nscad/src/geometry/Bounds.cpp nscad/src/math/*.cpp nscad/src/polygon/PolygonOffset.cpp nscad/src/polygon/Polygon.cpp nscad/src/polygon/PolygonValidate.cpp   # exit 0
   /tmp/nscad-verify-mod-policy-2/tess_count_bin   # exit 0
   ```

   ```text
   T1 tessellate_bulge_semicircle_r5e5 points=257
   T2 open_1arc total=257 added_after_first_vertex=256
   T3 closed_2arc total=512 per_arc=256
   T4 closed_3arc total=768 per_arc=256
   T5 closed_16arc total=4096 closed_17arc total=4352
   ```

4. **Bare umbrella compile.** `bare_kernel.cpp` is `#include "kernel.h"` plus a trivial `is_zero` call.

   ```sh
   clang++ -std=c++20 -ffp-contract=off -fno-fast-math -fno-exceptions -fno-rtti -O2 -Wall -Wextra -Inscad/include -fsyntax-only /tmp/nscad-verify-mod-policy-2/bare_kernel.cpp
   #   nscad/include/nscad/geometry.hpp:25:10: fatal error: 'nscad/version.hpp' file not found
   clang++ -std=c++20 -ffp-contract=off -fno-fast-math -fno-exceptions -fno-rtti -O2 -Wall -Wextra -Inscad/include -Iaudits/mod-policy/8b747d5-2/stub -o /tmp/nscad-verify-mod-policy-2/bare_kernel_bin /tmp/nscad-verify-mod-policy-2/bare_kernel.cpp   # exit 0; run exit 0
   ```

   `verify_checks.cpp` includes only `nscad/policy.hpp` and compiled with `-Inscad/include` alone, with no stub.

## Claim-by-claim verdicts

Each row cites the claim in `audits/mod-policy/8b747d5-2/internal.md:<line>` and the evidence in `nscad/`.

| # | Claim (`internal.md`) | `nscad/` evidence | Verdict | Basis |
|---|---|---|---|---|
| 1 | `:3-8` line counts, SHA-256 values, and last change in `8b747d5` | `nscad/include/nscad/policy.hpp:1-247`, `nscad/include/kernel.h:1-45` | VERIFIED | `shasum` and `git log` match. HEAD moved to `78e534b`, but `nscad/` is unchanged since `8c470f8`. |
| 2 | `:10` host: 64-bit, `SIZE_MAX`, 53-bit `long double`, 8-byte `streamoff` | `nscad/include/nscad/policy.hpp:174-176` | VERIFIED | The live driver ENV line is identical (archive line 1). |
| 3 | `:14` the seven functions match their comments for finite in-bound inputs | `nscad/include/nscad/policy.hpp:119-125`, `:148-165`, `:186-203`, `:236-243` | VERIFIED | V7, V8 and V9 give 0 mismatches beyond the driver's own sweeps. |
| 4 | `:14`, `:36-58` every decimal constant is the correctly rounded double; `MAX_COORDINATE` and `MAX_SAFE_INTEGRAL` are bit-exact; all signed errors | `nscad/include/nscad/policy.hpp:17`, `:26-50`, `:143` | VERIFIED | Exact rationals: all 17 signed errors match digit for digit; `closest=1` for every constant; `INV_SQRT_2` passes the midpoint-square test. The table's line numbers are all correct. |
| 5a | `:16` "nearly_equal follows rounded subtraction, so a few opposite-sign pairs … compare equal" | `nscad/include/nscad/policy.hpp:119-121` | VERIFIED | V1 has 12 mismatches against the exact reference and 0 against the rounded one. It is not limited to opposite signs; see row 25b. |
| 5b | `:16` "Four comments in the same header disagree with a measured value or with a direct caller" | `nscad/include/kernel.h:3-5`, `nscad/include/nscad/policy.hpp:27`, `:39`, `:114-115` | CONTRADICTED | Finding 4 concerns `kernel.h:3-5`, which is a different file. Finding 3 is not a disagreement (row 18). At most findings 1 and 2 are `policy.hpp` comments, and finding 2 is unresolved (row 17b). |
| 6 | `:16` `checked_ceil_to_size` rejects all negatives including `(-1, 0)`, as the comment and test specify | `nscad/include/nscad/policy.hpp:194-198`, `nscad/tests/geometry/geometry_primitives.cpp:541-546` | VERIFIED | V8: all 492389 random values in `(-1, 0)` are rejected, with `out` preserved. |
| 7 | `:20-30` method; bodies call only `std::abs`, `isfinite`, `floor` and `ceil`; reference checks passed; no overflow | `nscad/include/nscad/policy.hpp:5-7`, `:120`, `:124`, `:149-161`, `:187-199`; `nscad/CMakeLists.txt:14-21` | VERIFIED | Archive line 2 (`REF … floor_ref_mismatch=0 overflow=0`) is reproduced byte for byte; the bodies are as stated. |
| 8 | `:34` `ANGLE_ABS == GEOMETRIC_EPS / MAX_COORDINATE`; ULP at 1e8 is `2^-26`; the comment is right; ratio `+6.71088639999999969e+1` | `nscad/include/nscad/policy.hpp:14-16`, `:32` | VERIFIED | `PYREL angle_abs_eq_div=1 ulp_maxc=0x1p-26 geom_over_ulp=+6.71088639999999969e+1`. |
| 9 | `:58` `strtod` of each literal matches; `INV_SQRT_2` is the closest double | `nscad/include/nscad/policy.hpp:41` | VERIFIED | `literal_eq_hex=1 closest=1`. |
| 10 | `:60-69` integer limits (`MAX_DIM_PRECISION`, hatch, snap, undo, document, entities, constraints, vertices, JSON, entity id, semantic caps) | `nscad/include/nscad/policy.hpp:22`, `:59`, `:71-72`, `:84`, `:92`, `:101`, `:104`, `:116`, `:206`, `:210`, `:214`, `:224`, `:228-232` | VERIFIED | Header expressions read directly; `PYREL entity_id=9007199254740991 plus1_eq_2p53=1 undo=268435456 json=4194304`. |
| 11 | `:70` `MAX_SIZE_FROM_DOUBLE == 2^53` on 64-bit; the 32-bit branch would select `4294967295` (not executed) | `nscad/include/nscad/policy.hpp:174-176`, `nscad/tests/test_r420_size_conversion.cpp:28-33` | VERIFIED | `size_max64_as_double=0x1p+64` and `size_max32_exact=1`. The 32-bit branch was also confirmed arithmetically only, not executed, as the audit itself says. |
| 12 | `:72` the exact square of the stored eps is smaller than `MIN_LEN_SQ`; `fl(GE*GE) == MIN_LEN_SQ`; the largest `L` with `fl(L*L) ≤ MIN_LEN_SQ` is GE | `nscad/include/nscad/policy.hpp:26`, `:34` | VERIFIED | `exact_sq_cmp=-1 fl_sq_eq=1`; V10 `next_g2_gt=1`. Round-to-nearest multiplication is monotone, so every larger `L` also fails. |
| 13 | `:74` `DENOM_EPS / ULP(MAX_COORDINATE) = +6.71088640000000052e-8`, "many millions of times smaller" | `nscad/include/nscad/policy.hpp:37` | VERIFIED | `denom_over_ulp=+6.71088640000000052e-8`, and the inverse ratio is `1.490116e+07`. |
| 14 | `:76` the byte and timing sentences were not re-measured | `nscad/include/nscad/policy.hpp:64-68`, `:75-77`, `:87-88` | VERIFIED | Scope statement: the driver measures none of them. The citation `:84` should be `:75-77`. |
| 15 | `:80` `ANGLE_EPS` is `+5.72957795130823244e-8` degrees; comment/true ratio `+9.94837673636767796e+2` (about 995); the constant is the correctly rounded `1e-9` | `nscad/include/nscad/policy.hpp:27` | VERIFIED | `angle_eps_deg=5.72957795130823244e-8`; the 25-digit ratio `9.94837673636767796886…e+2` truncates to the archived digits. |
| 16 | `:80` "The degree figure matches a milliradian-scale angle" | `nscad/include/nscad/policy.hpp:27` | CONTRADICTED | `0.000057°` is `9.948e-7` rad, about 1 µrad (`one_microradian_deg=5.729578e-5`). One milliradian is `0.0573°` (`one_milliradian_deg=5.729578e-2`). The figure is microradian-scale; "three orders above" the stored value is still correct. |
| 17a | `:82` numeric facts: `UNDERFLOW_EPS` is `4.494e7 × DBL_MIN` (normal); `sqrt(DBL_MIN) = 2^-511`, which is `1.4917e146 × UNDERFLOW_EPS`; a product of two normals above `1e-300` can underflow | `nscad/include/nscad/policy.hpp:39` | VERIFIED | `underflow_normal=1 u_over_dblmin=+4.49423283715578988e+7 sqrt_dblmin_eq_2m511=1 s_over_u=+1.49166814624004131e+146`; `1e-160 * 1e-160 = 1e-320` is subnormal, and both factors are above `1e-300`. |
| 17b | `:82` "the word 'subnormal' does not describe its position" (the comment is wrong) | `nscad/include/nscad/policy.hpp:39`, `nscad/src/block/BlockMath.cpp:53` | INSUFFICIENT_EVIDENCE | The comment reads "Subnormal underflow guard". That can name the hazard being guarded against rather than claim the constant is subnormal. The only use, `BlockMath.cpp:53` (`!(std::abs(e12) > policy::UNDERFLOW_EPS)`), is a near-zero gate and does not settle the intent. No measurement can decide what the comment means. |
| 18 | `:84` "`policy.hpp:114-115` … That is at most 257 points … The sentence undercounts the caller's point count by one" | `nscad/include/nscad/policy.hpp:114-115`, `nscad/src/geometry/Geometry.cpp:445-452`, `:526-536`, `nscad/src/hatch/HatchLoops.cpp:82` | CONTRADICTED | The comment counts *loop points added per arc*. Hatch loops are built with `tessellate_polyline(…, true)` (`HatchLoops.cpp:82`). It pushes `pts[0]` once and inserts `arc.begin() + 1` up to `last`, where `last` drops the closing endpoint on the final arc of a closed ring (`Geometry.cpp:445-452`). Linked run: T1 `tessellate_bulge` gives 257; T2 adds 256 after the first vertex; T3, T4 and T5 give exactly 256 per arc, and 16 closed arcs give 4096 = `MAX_SIMPLE_CHECK_VERTICES`. The comment is correct; the 257 bound applies only to the `tessellate_bulge` return value. The assertion is at test line 152, not 151. |
| 19 | `:86` `kernel.h:3-5` leaves out seven included headers; no direct `semantic.hpp` include, but `SemanticKind` is visible; include guard; same `GEOMETRIC_EPS` via the umbrella | `nscad/include/kernel.h:3-5`, `:15-16`, `:18-43`, `:45`; `nscad/include/nscad/entities.hpp:10` | VERIFIED | Header read directly. `compile3=0`, and the path is `entities.hpp:10` including `semantic.hpp`. `run2` prints `UMBRELLA ge=0x1.0c6f7a0b5ed8dp-20 nearly_equal=1 is_zero=1`. |
| 20 | `:88` a bare `kernel.h` compile fails on `version.hpp` (`geometry.hpp:25`); the stub uses version 1.1.0; `policy.hpp` compiles without a stub | `nscad/include/nscad/geometry.hpp:25`, `nscad/CMakeLists.txt:4`, `:14-21`, `nscad/include/nscad/policy.hpp:5-7` | VERIFIED | The bare compile gives `fatal error: 'nscad/version.hpp' file not found`. `verify_checks.cpp` compiled with `-Inscad/include` only. |
| 21 | `:92` all `noexcept`; no clamping; failing converters leave `out` unchanged | `nscad/include/nscad/policy.hpp:119`, `:123`, `:148`, `:159`, `:186`, `:197`, `:236` | VERIFIED | V8 and V9 sentinels are preserved; archive lines 71-80 and 84-90 show `preserved=1`. |
| 22 | `:96-110` the `nearly_equal` edge list (eps boundary, one ULP past, `MAX_COORDINATE` cases, ±0, negative or NaN eps, NaN, ±∞, ∞ eps) | `nscad/include/nscad/policy.hpp:119-121` | VERIFIED | Archive lines 31-43 are reproduced. V6 adds `nearly_equal(-∞, -∞, +∞) = 0`, consistent with `:110`. |
| 23 | `:112` on 2800 pairs it matches the rounded test on all pairs and the exact test on 2788; the 12 exceptions are opposite-sign, `eps` equals the larger magnitude, and the smaller magnitude is below half an ULP | `nscad/include/nscad/policy.hpp:120` | VERIFIED | V1 `n=2800 mismatch_exact=12 mismatch_rounded=0`. Archive lines 47-58 show all 12 with opposite signs. |
| 24 | `:114-120` the ± mismatch table | `nscad/include/nscad/policy.hpp:120` | VERIFIED | The driver sampled only one sign orientation for the `DBL_MIN`, `UNDERFLOW_EPS`, `GEOMETRIC_EPS` and `AREA_EPS` rows (archive lines 49-51, 55, 57-58). V2b confirms the mirrored orientations. V2, on the set closed under negation, gives 64 mismatches, all opposite-sign. |
| 25a | `:122` "When two finite values lie within a factor of two, Sterbenz's lemma makes `a−b` exact, and the predicate matches" | `nscad/include/nscad/policy.hpp:120` | VERIFIED | V5: 1,000,000 same-sign pairs within a factor of two, `inexact=0 predicate_mismatch=0`. |
| 25b | `:122` "Values … within `GEOMETRIC_EPS` of each other are in that range, except a value near the tolerance and a tiny value of opposite sign" (and the "opposite-sign" restriction at `:16`) | `nscad/include/nscad/policy.hpp:120` | CONTRADICTED | V5b: `1e-7` and `1e-9` are within GE, but their ratio is 100, so they are outside the Sterbenz range, and `a−b` is inexact. V3: both values positive, `a = next(GE)`, `b = 0x1.8p-73`; the exact difference is `GE + 2^-74`, which exceeds eps, yet `fl(a−b) = GE` and `nearly_equal = 1`. V4 finds 124 of 16384 same-sign mismatches, with excess up to `0.484375 ulp(GE)` (about `2^-73`). The sentence "excess in this set is one subnormal" holds only for the audit's 20-value set (archive lines 51 and 54). |
| 26 | `:124` `nearly_equal(1, fl(1+AREA_EPS), AREA_EPS)` is false both exactly and in the function; the `SpatialIndex` callers | `nscad/include/nscad/policy.hpp:36`, `nscad/src/selection/SpatialIndex.cpp:141`, `:176` | VERIFIED | V11 `nearly=0 exact=0`; archive line 44; caller lines read directly. |
| 27 | `:128-136` `is_zero` is exact for finite `a`; edge list; 65504 sweep | `nscad/include/nscad/policy.hpp:123-125` | VERIFIED | V7: 11,993,922 random finite samples × 6 tolerances, 0 mismatches. Archive lines 60-62 are reproduced. |
| 28 | `:138-150` the `is_zero` caller list and what true or false means at each site | `nscad/src/geometry/Point.cpp:17`; `nscad/src/geometry/Entity.cpp:179`; `nscad/src/polygon/Polygon.cpp:92`, `:97`; `nscad/src/geometry/Geometry.cpp:152`, `:230-231`, `:264`; `nscad/src/dimension/Dimension.cpp:132`, `:198`, `:556`, `:723`, `:861`; `nscad/src/database/DatabaseValidation.cpp:618`, `:633`; `nscad/src/edit/Grip.cpp:365`, `:388`, `:393`, `:410`, `:417`; `nscad/src/tables/StyleTables.cpp:127`, `:131` | VERIFIED | Each site read. `Grip.cpp:410` and `:417` have no `isfinite` test, which matches the audit's hedge "where shown". |
| 29 | `:154-168` int64 converters: inclusive ±2^53; `2^60` and `−2^63` rejected; floor and ceil exact; 16397-value sweep with 0 mismatches | `nscad/include/nscad/policy.hpp:143`, `:148-165` | VERIFIED | V8: 1,998,986 random values against a truncation-derived floor and ceil, `bad=0`. Archive lines 3, 63-64 and 68-78 are reproduced. |
| 30 | `:170` the `HatchEngine` caller counts `dropped_pattern_lines` and skips | `nscad/src/hatch/HatchEngine.cpp:274-279` | VERIFIED | Read directly. |
| 31 | `:174-178` size converters: `-0.0` accepted; floor matches the math; ceil differs from the math on 4092 values, all in `(-1, 0)`; subnormal and bound spots | `nscad/include/nscad/policy.hpp:186-203` | VERIFIED | V8 `ceil_size_rejected=492389` of `neg_open_unit=492389`. Archive lines 65-67 and 79-83 are reproduced (4092 = the 4091 grid values in `(-1, 0)` plus `−0.5`). |
| 32 | `:180` `geometry_primitives.cpp:541-546` locks the false result for `-0.5` and that `out` is unchanged | `nscad/tests/geometry/geometry_primitives.cpp:541-546` | VERIFIED | Read directly. |
| 33 | `:184-185` callers `MText.cpp:68`, `:78` (failure means unbounded) and `Geometry.cpp:528` (preset 256, clamp `[2, 256]`) | `nscad/src/text/MText.cpp:68`, `:70-80`; `nscad/src/geometry/Geometry.cpp:526-532` | VERIFIED | Read directly. |
| 34 | `:189-201` `checked_stream_size` contract and case table | `nscad/include/nscad/policy.hpp:236-243` | VERIFIED | Archive lines 84-92 are reproduced. V9 adds `LLONG_MAX` and `2^32` against `MAX_DOCUMENT_BYTES`: both false, `out` preserved. |
| 35 | `:203` coverage in `hostile_characterization.cpp`; no `LLONG_MIN` call | `nscad/tests/persistence/hostile_characterization.cpp:435-479` | VERIFIED | Assertions at 435, 439, 444, 449, 454, 459, 464, 469, 476 and 479 match. A grep finds no `LLONG_MIN`. |
| 36 | `:205` the `Persistence` caller: a negative `tellg` returns `FileReadError`; a failed helper returns `DocumentTooLarge` | `nscad/src/format/Persistence.cpp:1067-1075` | VERIFIED | Read directly. |
| 37a | `:211-215` the tests match the converters and stream helper; the `constraint_solver` lines do not lock a boundary | `nscad/tests/geometry/geometry_primitives.cpp:455-587`; `nscad/tests/test_r420_size_conversion.cpp:138-160`; `nscad/tests/geometry/constraint_solver.cpp:207`, `:1135` | VERIFIED | Read directly. `test_r420:152` and `:158` count the `tessellate_bulge` return value, which is 257 (T1). |
| 37b | `:213` the test expectation "disagrees with the '256 loop points' sentence" | `nscad/tests/test_r420_size_conversion.cpp:150-158`, `nscad/src/geometry/Geometry.cpp:450-452` | CONTRADICTED | Same issue as row 18: the test counts arc samples, while the comment counts points added to a loop (256 per arc, T2-T5). There is no disagreement. |
| 38 | `:217` no inspected direct test calls `is_zero`; the card's "0 direct tests" is consistent | `wiki/sources/mod-policy.md:42`, `nscad/include/nscad/policy.hpp:123` | VERIFIED | True for direct AST tests. Note: `nscad/tests/test_correctness.cpp:226-249` pins the `1e-6` ellipse-axis boundary transitively, through `nscad/src/geometry/Entity.cpp:179`. That does not contradict a claim limited to direct tests. |
| 39 | `:219-243` the reproduce commands and the umbrella output line | `nscad/include/nscad/policy.hpp`, `nscad/include/kernel.h` | VERIFIED | Section A: compile1/2/3 = 0, run1/2 = 0, `diff` = 0, and the same `UMBRELLA` line. |

## Suggested corrections, for the owner

These apply only if the owner accepts this verification. Nothing was edited.

- `internal.md:84` and `:213`: withdraw finding 3. The `policy.hpp:114-115` comment ("adds up to 256 loop points") matches `tessellate_polyline` (`Geometry.cpp:445-452`). Only the `tessellate_bulge` return value has 257 points. Fix the test line citation from `:151` to `:152`.
- `internal.md:16`: replace "Four comments in the same header" with the actual count and files: `policy.hpp:27` (finding 1), possibly `policy.hpp:39` (finding 2), and `kernel.h:3-5` (finding 4). Drop "opposite-sign" as an exclusive condition.
- `internal.md:80`: change "milliradian-scale" to "microradian-scale" (1 µrad ≈ 0.0000573°).
- `internal.md:122`: limit the second and third sentences to the sampled set, or replace them with the same-sign counterexample `a = next(GEOMETRIC_EPS)`, `b = 0x1.8p-73`. The excess can reach just under half an ULP of `eps`, not only one subnormal.
- `internal.md:76`: cite `policy.hpp:75-77` for the snap timing text.
