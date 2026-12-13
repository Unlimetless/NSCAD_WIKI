# Verification report: exact-predicates

Unit: exact-predicates
Input directory: audits/exact-predicates/9b40265/ (internal.md, reproduce.md, driver.cpp, fenv_probe.cpp, invalid_term.cpp, include/nscad/version.hpp)
source_commit: 9b40265 (git log -1 --format=%h -- nscad -> 9b40265 2026-12-12 21:04:57 +0300)
Host: Apple clang version 21.0.0 (clang-2100.1.1.101), arm64-apple-darwin27.2.0
Verifier scope: internal technical verification of internal.md against nscad/. research.md was NOT read.
Re-read of nscad/ and NSCAD_WIKI: read-only. No repo file was created, edited, committed or pushed.

## 1. Method

Three independent lines of evidence were used:

1. Exact reproduction of the audit build and run (reproduce.md Section 2).
2. A separate oracle written for this verification, deliberately different from the audit driver:
   - own sign-magnitude big integer with uint64 limbs (audit used uint32 limbs and __int128);
   - exact dyadic arithmetic with full exponent alignment (no production BigInt/ExactTerm code);
   - correct-rounding verification by exact distance comparison of the returned double against
     its two neighbouring doubles, using big-integer arithmetic only (no division in the oracle).
     This proves "returned value is the nearest double, ties to even" without re-implementing a
     divider, so it cannot share a rounding bug with production div_term_to_double.
3. Direct reading of every cited nscad/ line range, every cited call site and every cited test file.

### 1.1 Commands executed

    mkdir -p /tmp/nscad-verify-exact-predicates

    FLAGS="-std=c++20 -ffp-contract=off -fno-exceptions -fno-rtti -fno-fast-math -Wall -Wextra
           -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Wfloat-equal -Werror"
    INC="-I audits/exact-predicates/9b40265/include -I /Users/ibrahim/NSCAD_WIKI/nscad/include
         -I /Users/ibrahim/NSCAD_WIKI/nscad/src"

    clang++ $FLAGS $INC -O0 -DAUDIT_OPT="O0" -o drv-O0 audits/exact-predicates/9b40265/driver.cpp
    clang++ $FLAGS $INC -O2 -DAUDIT_OPT="O2" -o drv-O2 audits/exact-predicates/9b40265/driver.cpp
    ./drv-O0 > live-O0.txt ; ./drv-O2 > live-O2.txt
    clang++ $FLAGS $INC -O0 -o fenv-O0 audits/exact-predicates/9b40265/fenv_probe.cpp
    clang++ $FLAGS $INC -O2 -o fenv-O2 audits/exact-predicates/9b40265/fenv_probe.cpp
    clang++ $FLAGS $INC -O0 -o invalid audits/exact-predicates/9b40265/invalid_term.cpp

    clang++ -std=c++20 -ffp-contract=off -fno-exceptions -fno-rtti -fno-fast-math -Wall -Wextra -O2 \
        $INC -o indep indep.cpp      # verifier oracle probe 1
    clang++ -std=c++20 -ffp-contract=off -fno-exceptions -fno-rtti -fno-fast-math -Wall -Wextra -O2 \
        -I . $INC -o indep2 indep2.cpp   # verifier oracle probe 2 (includes ivlib.hpp)

    git log -1 --format=%h -- nscad
    wc -l nscad/src/internal/{exact_orient,exact_crossing,tolerance}.hpp
    python3 scripts/query_index.py --tests internal
    python3 scripts/query_index.py --tests <symbol>      # for all 31 audited symbols

All five audit builds compiled clean under -Werror and exited 0. All binaries and outputs were
written under /tmp only.

## 2. Reproduction result

- drv-O0 and drv-O2 both exit 0; `diff live-O0.txt live-O2.txt` reports exactly one line,
  `opt=O0` vs `opt=O2`. Matches internal.md:5 and reproduce.md:52.
- `diff recorded-O0.txt live-O0.txt` (recorded block = reproduce.md lines 55-241, 187 lines):
  **0 differences, byte identical**. Every number quoted in internal.md that comes from the
  driver is therefore reproduced exactly on this host.
- fenv-O0 and fenv-O2 outputs are identical to each other and to the recorded block
  (reproduce.md lines 258-272), including fpsr_ioc=0 and fetest=0 on all three probes.
- invalid probe output is identical to the recorded block (reproduce.md lines 286-304).

Verdict: **VERIFIED** (reproduce.md Section 2 reproduces exactly).

## 3. Verdict per audited claim

Citations are `<input_dir>/internal.md:<line>` and `nscad/<path>:<line>`.

### 3.1 Header and description

| Claim | Verdict | Evidence |
|---|---|---|
| internal.md:3 commit 9b40265, 2026-12-12 21:04:57 +0300 | VERIFIED | git log -1 -- nscad |
| internal.md:4 line counts 140 / 336 / 53 | VERIFIED | wc -l on the three headers |
| internal.md:5 host, -O0 and -O2 differ only in opt= | VERIFIED | diff of live runs |
| internal.md:19 eps = epsilon()/2 = 2^-53, strict greater-than filter, 16 grow terms, sign of last non-zero component | VERIFIED | exact_orient.hpp:57-67 (eps, bound, strict >), :68-87 (16 grow calls), :88-93 (sign scan) |
| internal.md:21 rejecting box, strictly opposite orientation products, one rounding per coordinate, axis snap | VERIFIED | exact_crossing.hpp:296-310, :327-333, :329-332 |
| internal.md:23 GEOMETRIC_EPS = 1e-6 | VERIFIED | policy.hpp:26 |

### 3.2 Verdict block (internal.md:25-35)

| Claim | Verdict | Evidence |
|---|---|---|
| internal.md:29 4351 int triples, 0 mismatches, 200 det=+1, 303 dyadic, 148 collinear, 0 filter disagreements | VERIFIED | reproduced driver output; independently: 20000 int triples 0 mismatch, 4929 dyadic triples 0 mismatch (270 of them through the exact expansion path, 0 mismatch), 0 filter-unsound |
| internal.md:30 305 crossings, 0 ulp disagreements, max abs 7.3136737250531223e-09 | VERIFIED | reproduced driver output; independent oracle confirms the 5 named cases and 400 fresh proper crossings are all correctly rounded; own max 7.2110453913607276e-09, below half ulp at 1e8 |
| internal.md:31 mul/add/sub/div matched the oracle incl. ties and 8-limb all-ones product | VERIFIED | independent oracle: 0 mul failures (incl. 8-limb all-ones square), 0 add/sub failures on 1000 random dyadic pairs, 0 of 4000 random rationals not correctly rounded |
| internal.md:33 Finding 1 statement | VERIFIED | see Section 4 |
| internal.md:35 no inspected test locks the defect; none contradicted the numbers | VERIFIED | see Section 3.6 |
| internal.md:35 "Direct AST tests of these 31 functions: 0 (query_index.py --tests internal)" | CONTRADICTED as cited | substance VERIFIED, citation wrong: see Section 6 |

### 3.3 Finding 1 (internal.md:37-62)

| Claim | Verdict | Evidence |
|---|---|---|
| internal.md:41-42 quoted comment and body | VERIFIED | exact_orient.hpp:105 (comment), :106-108 (function), :107 (body) |
| internal.md:46 same_value(-0,+0) = 1 | VERIFIED | probe A: A_same_value_pos0_neg0=1, A_same_value_neg0_pos0=1 |
| internal.md:47 same_value(NaN,NaN) = 1 | VERIFIED | A_same_value_nan_nan=1 |
| internal.md:48 same_value(NaN,1) = 1 | VERIFIED | A_same_value_nan_one=1, and symmetric A_same_value_one_nan=1 |
| internal.md:49 (NaN == 1) = 0 | VERIFIED | A_operator_eq_payloads=0 |
| internal.md:50 same_point({NaN,0},{1,0}) = 1 | VERIFIED | A_same_point_nan_one=1, A_same_point_one_nan=1 |
| internal.md:52 FPSR.IOC 0 and fetestexcept 0 at -O0 and -O2 | VERIFIED | fenv probe reproduced; no raised FE_INVALID reported |
| internal.md:54 a bitwise test would be false for +0 vs -0 and for two NaNs of different payload | VERIFIED | A_bits_payload_differ=1 while A_same_value_nan_payloads=1: production returns true where a bitwise test returns false |
| internal.md:58 check_offset_rings returns 1 before any same_value use | VERIFIED | OffsetRingsCheck.cpp:341-352 gates src and ring vertices, then :354 ring_simple_exact; same_value users ring_is_ccw (:143,:165), same_side_of (:152-155), half_of (:201) are only reached after that gate |
| internal.md:59 exact_proper_crossing uses same_value only for the snap, after the gates; NaN/Inf return false, hit unchanged | VERIFIED and strengthened | probe H: all 4 endpoint positions x {NaN,+Inf} (8 cases) return false with the {42,-7} sentinel bit-identical |
| internal.md:60 same_point callers sit behind the range gate | VERIFIED | OffsetRingsCheck.cpp:236 (interior_sector), :168 (ring_simple_exact), :262/:285/:290-291 (interiors_disjoint, called at :392) |
| internal.md:62 the predicate is still wrong for a NaN that reaches it | VERIFIED | exact_range_ok is not called inside same_value (exact_orient.hpp:106-108) |

### 3.4 Function contracts (internal.md:64-185)

| Claim | Verdict | Evidence |
|---|---|---|
| internal.md:70 two_sum exact on the 16x16 grid, 256 pairs, 0 failures | VERIFIED | probe C: 256 pairs, 0 not exact, checked against the big-integer sum (not a residual sign) |
| internal.md:70 NaN input writes NaN to both outputs | VERIFIED | C_two_sum_nan_x_isnan=1, C_two_sum_nan_y_isnan=1 |
| internal.md:72 two_prod x = a*b, y = fma(a,b,-x), 0 residuals, fma not contracted away | VERIFIED | exact_orient.hpp:31-34; C_two_prod_pairs=256, C_two_prod_not_exact=0 |
| internal.md:72 two_prod(1e8,1e8) low word bits 0 | VERIFIED | C_two_prod_1e8_lo_bits=0, C_two_prod_1e8_exact=1 |
| internal.md:74 grow: zero dropped, NaN kept, length 2 for 1e16 then 1, residual 0, grow(1,-1) length 0 | VERIFIED | exact_orient.hpp:38-54; D_grow_1e16_plus_1_n=2, D_grow_1e16_plus_1_exact=1, D_grow_cancel_n=0; plus 2000 random expansions all exact (D_grow_random_not_exact=0) |
| internal.md:76 orient_sign returns -1/0/+1, does not check the range, header says callers check first | VERIFIED | exact_orient.hpp:56-94, :3-6 |
| internal.md:76 NaN point returns -1, +Inf returns -1 | VERIFIED and strengthened | probe B: 8 non-finite placements (4 endpoint positions x {NaN,+Inf}) all return -1 (B_nan_sign_not_minus1=0, B_inf_sign_not_minus1=0) |
| internal.md:76 filter uses strict > so a tie with the bound takes the expansion | VERIFIED | exact_orient.hpp:62 and :65 use `>` |
| internal.md:78 headline triple, det = +1, float det 0, bound 6.6613380145241798, filter undecided, orient +1 | VERIFIED | B_headline_float_det=0, B_headline_bound=6.6613380145241798, B_headline_filter_decided=0, B_headline_orient=1, B_headline_exact=1, B_headline_in_range=1 |
| internal.md:78 scaled by ldexp(-400) still in range, orient and oracle both +1 | VERIFIED | B_scaled_in_range=1, B_scaled_orient=1, B_scaled_exact=1 |
| internal.md:80 exact_range_ok truth table, 0 mismatches | VERIFIED | probe E: 10 rows, E_range_mismatches=0, including nextafter(1e8,1e9), nextafter(2^-400,0), NaN, +Inf, -Inf |
| internal.md:82 same_value does not reject NaN | VERIFIED | Section 4 |
| internal.md:84 same_point({NaN,0},{1,0}) true | VERIFIED | A_same_point_nan_one=1 |
| internal.md:86 on_closed_segment measured cases | VERIFIED | F_on_mid=1, F_on_past=0, F_on_inside_not_collinear=1, F_on_nan=0; driver on_closed_vert_end=1, on_closed_vert_past=0 |
| internal.md:86 callers invoke it only when orient_sign is 0 | VERIFIED | exact_orient.hpp:136-137; OffsetRingsCheck.cpp:120, :245, :296-305 |
| internal.md:88 segments_meet, 2009 trials 0 mismatches | VERIFIED | reproduced; independently F_segments_trials=5000, F_segments_mismatch=0 against a predicate built on the exact oracle |
| internal.md:92-108 trim, big_from_u64, cmp_abs, add_abs, sub_abs, add_signed, shl_bits, shr1_inplace, top_bit | VERIFIED | probe M against the independent oracle: M_big_from_u64_fails=0, M_cmp_abs_fails=0, M_add_abs_fails=0, add_signed 5+7=12, -3+10=7, -3+1=-2, cancel empty with neg=0, shl(1,53) ok, shr1(5)=2, shr1(empty) empty, top_bit empty=-1, top_bit(1)=0, top_bit(2^53)=53 |
| internal.md:100 sub_abs(1,2) wraps to limb0 = 4294967295 | VERIFIED | J_sub_abs_1_minus_2_nlimbs=1, J_sub_abs_1_minus_2_limb0=4294967295; guard sites exact_crossing.hpp:99 and :258 |
| internal.md:110 term_from_double round-trip, -0 -> empty non-negative with pow2 0 | VERIFIED | N_term_roundtrip_fail=0 (10 samples incl. the audited set), N_term_neg0_empty=1, N_term_neg0_neg=0, N_term_neg0_pow2=0 |
| internal.md:112-118 non-finite term_from_double observations | VERIFIED | invalid probe reproduced exactly (nan_pow2=-53, inf limbs 4294967295/2147483647, ninf limbs 0/2147483648, flags=1) |
| internal.md:120 mul_term incl. 8-limb all-ones square | VERIFIED | N_mul_term_fail=0 including the 8-limb all-ones square |
| internal.md:122 add_term cancellation: empty, neg false, pow2 -52, divide by 1 gives +0 | VERIFIED | N_add_cancel_empty=1, N_add_cancel_neg=0, N_add_cancel_pow2=-52, N_add_cancel_div_bits=0; plus 1000 random add/sub pairs exact |
| internal.md:124 sub_term covered by add_term | VERIFIED | N_add_sub_term_fail=0 |
| internal.md:126 empty numerator returns +0 even for a negative denominator | VERIFIED | O_empty_num_neg_den_bits=0 |
| internal.md:126 empty denominator called directly returns bits 4616189618054758400 = 4.0, no trap | VERIFIED | O_empty_den_bits=4616189618054758400, O_empty_den_value=4, finite |
| internal.md:128 defined quotients and all four tie cases | VERIFIED | J: 1, 1.0000000000000004 (=1+2^-51), 2, 1.0000000000000002 (=nextafter(1)), and 1e16/7 = 1428571428571428.5 |
| internal.md:130 every measured false return leaves the sentinel unchanged | VERIFIED and strengthened | probe H: 8 non-finite cases + the 1e308 pair, all false, sentinel bit-identical |
| internal.md:132 write happens before the finite test; no measured input took the written-then-false path | VERIFIED | exact_crossing.hpp:327-333 order; driver outputs |
| internal.md:132 "in-range endpoints cannot place a proper intersection outside the finite range" | VERIFIED (analytical, not measured) | the exact intersection of two segments lies in the intersection of their bounding boxes, so for endpoints inside MAX_COORDINATE the rounded coordinate magnitude is <= 1e8 and finite. The audit measured only the 1e308 case. |
| internal.md:136-138 the five named crossing cases | VERIFIED | probe G: all 5 return true, oracle agrees they are proper, all correctly rounded. axis_vert_horiz hit = (5,7) bit exact; axis_horiz hit = (50000000,0) |
| internal.md:141 non-dyadic sample x = 50000000.749999985, abs err 3.6511613625976539e-09, half ulp 3.7252902984619141e-09 | VERIFIED | G_named2 / G_named3 hit = (50000000.749999985, 0.50000000749999984), abs_err_x = 3.6511613625976539e-09, abs_err_y = 4.410333643193175e-17; G_ulp_at_5e7 = 7.4505805969238281e-09 so half ulp = 3.7252902984619141e-09 |
| internal.md:141 max abs error below half an ulp at 1e8 (7.4505805969238281e-09) | VERIFIED | G_half_ulp_at_1e8 = 7.4505805969238281e-09; own max 7.2110453913607276e-09 |
| internal.md:143 vector-backed helpers are not noexcept, kernel built with -fno-exceptions | VERIFIED | exact_crossing.hpp:34, :59, :75, :92, :111, :162, :178, :213, :229, :238, :293 carry no noexcept; CMakeLists.txt:424 |
| internal.md:147 all seven tolerance helpers are noexcept, no output parameter, no clamp | VERIFIED | tolerance.hpp:17-51 |
| internal.md:149 param_inside boundary, len 0, negative len, NaN | VERIFIED | K_plen_inside_at_eps=0, K_param_inside_len0=0, K_param_inside_neg_len=0, K_param_inside_nan=0 |
| internal.md:151 param_before_start boundary product equals the constant, gap 0 | VERIFIED | K_plen_prod=9.9999999999999995e-07, K_plen_prod_minus_eps=0, K_plen_before_at_eps=0 |
| internal.md:153-155 param_after_end at len 2e8: after product 1.021405182655144e-06, excess 2.1405182655144e-08, predicate true, on_out 0 | VERIFIED | K_plen_after_prod=1.021405182655144e-06, K_plen_after_excess=2.1405182655144062e-08, K_plen_after_at_eps=1, K_plen_on_out=0 |
| internal.md:156 diagonal length after product 1.0048591735576161e-06 | VERIFIED | K_phyp_after_prod=1.0048591735576161e-06, K_phyp_after_at_eps=1, K_phyp_on_out=1, K_phyp_prod_minus_eps=0 |
| internal.md:156 "excess 4.859173557616e-10 m" at the diagonal length | **CONTRADICTED** | see Section 5 |
| internal.md:158 rounding of t near 1, not a second operator; excess inside the headroom | VERIFIED (reasoning) | 1 + GEOMETRIC_EPS/len rounds at 1; both excesses are below one ulp at 1e8 (1.4901161193847656e-08) |
| internal.md:160 param_on_segment inclusive behaviour, len 0, NaN, negative len | VERIFIED | K_plen_on_at_neg_edge=1, K_phyp_on_at_neg_edge=1, K_plen_on_out=0, K_phyp_on_out=1, K_param_on_len0=1, K_param_on_nan=0, K_param_on_neg_len=0 |
| internal.md:162 same_param inclusive, len 0 true for t=0 and t=100, NaN false | VERIFIED | K_plen_same_at_edge=1, K_phyp_same_at_edge=1, K_same_param_len0=1, K_same_param_nan=0 |
| internal.md:164-172 arc_angle_tol values incl. r=0 -> +Inf, r=-1/NaN/+Inf -> ANGLE_ABS, denorm_min -> +Inf | VERIFIED | K_arc_at_max=1e-14 bit-identical to ANGLE_ABS, K_arc_at_1=9.9999999999999995e-07, K_arc_at_50=2e-08, K_arc_at_0p001=0.001, K_arc_at_0_bits=9218868437227405312, K_arc_at_neg1=1e-14, K_arc_at_nan=1e-14, K_arc_at_inf=1e-14, K_arc_at_denorm_min=inf |
| internal.md:174 angle_on_sweep with r = 0 treats every finite direction as on the sweep | VERIFIED | EditTrim.cpp:139; arc_angle_tol(0) is +Inf so `d > sweep + Inf` is false for finite d |
| internal.md:176-185 length_reaches at need = 1e8, all six listed numbers | VERIFIED | K_reach_threshold=99999999.999999002, K_reach_shortfall=9.9837779998779297e-07, K_reach_bias=-1.622200012206986e-09, K_reach_at_thr=1, K_reach_below=0, K_reach_below_shortfall=1.0132789611816406e-06, K_reach_below_minus_eps=1.327896118164067e-08, K_reach_nan=0, K_reach_inf=1 |

### 3.5 Call sites (internal.md:187-204)

| Claim | Verdict | Evidence |
|---|---|---|
| internal.md:191 proper_crossing calls exact_proper_crossing only when all four endpoints pass exact_range_ok | VERIFIED | PolygonBoolean.cpp:650-652 |
| internal.md:191 otherwise it falls through to a double parameter test and may write hit (silent algorithm change) | VERIFIED | PolygonBoolean.cpp:657-670, write at :669 |
| internal.md:192 in-range + false returns false immediately | VERIFIED | PolygonBoolean.cpp:652-653 |
| internal.md:193 coincident contract is distance at most GEOMETRIC_EPS | VERIFIED | PolygonBoolean.cpp:70-71 |
| internal.md:194 segment_segment_lower reached after the gate | VERIFIED | OffsetRingsCheck.cpp:94 and :377, gate at :341-352 |
| internal.md:196 param_inside only production call is the line trim | VERIFIED | EditTrim.cpp:901 |
| internal.md:196 param_before_start / param_after_end are the extend choice, NoIntersection otherwise | VERIFIED | EditTrim.cpp:977-978, :982-984 |
| internal.md:196 length_reaches is reach_error returning OutOfReach | VERIFIED | EditFillet.cpp:57-59 |
| internal.md:196 arc_angle_tol used by angle_on_sweep, fraction_on_sweep and the arc interior test | VERIFIED | EditTrim.cpp:139, :161, :864-869 |
| internal.md:198-202 EditTrim.cpp:459-460 inlines the reject side, same class and boundary | VERIFIED | EditTrim.cpp:458-460; probe L: 20000 finite random (t, len) pairs, 0 differences between the inline expression and !param_on_segment |
| internal.md:204 Dimension.cpp:458 is a different same_value | VERIFIED | Dimension.cpp:456-460; note its comment states the NaN precondition explicitly, which the exact_orient.hpp:105 comment does not |

### 3.6 Tests (internal.md:206-217)

| Claim | Verdict | Evidence |
|---|---|---|
| internal.md:210 eps_boundary_contract.cpp:30 and :164 define their own Big and mul_term | VERIFIED | file lines 30 and 164 |
| internal.md:210 within_eps_of_exact_crossing at :1041 compares squared distance with (GEOMETRIC_EPS*den)^2 at :1066, does not call production exact_proper_crossing | VERIFIED | file lines 1041-1066; no production symbol is called |
| internal.md:211 near_collinear_contract.cpp:25 and :159 private Big, area_matches allows 16 ulps at :314 | VERIFIED | file lines 25, 159, 314-318 |
| internal.md:212 extend_reach.cpp, 5 mm past a 10 km end is an extend, 0.5 um past a 1 cm end is NoIntersection | VERIFIED | extend_reach.cpp:12-31 |
| internal.md:213 trim_cut_distance.cpp, 5 mm before a 10 km end is a cut, 0.5 um before a 1 cm end is not inside | VERIFIED | trim_cut_distance.cpp:23-43 |
| internal.md:214 fillet_chamfer_reach.cpp, 3e-7 past the end is DegenerateLine, 2e-6 is OutOfReach, at length 1 | VERIFIED | fillet_chamfer_reach.cpp:14-26 |
| internal.md:215 arc_trim_cut_distance.cpp:25 comment "50 um (1e-6 rad)", about 50 tolerances inside the end | VERIFIED | arc_trim_cut_distance.cpp:25-35; arc_angle_tol(50) = 2e-08 rad, cutter offset 1e-6 rad, ratio 50 |
| internal.md:217 no inspected test calls the production symbols by name, so none pins Finding 1 | VERIFIED | a content search over nscad/tests for all 31 symbol names finds only local copies inside eps_boundary_contract.cpp and near_collinear_contract.cpp, plus unrelated same_point/same_points helpers; no test file includes exact_orient.hpp, exact_crossing.hpp or internal/tolerance.hpp |

## 4. Finding 1 re-verification (same_value true for NaN)

Finding 1 is confirmed on its merits, at -O2, with volatile inputs:

- same_value(NaN, NaN) = 1, same_value(NaN, 1) = 1, same_value(1, NaN) = 1.
- same_value(-0, +0) = 1 and same_value(+0, -0) = 1.
- same_value(NaN with payload 1, NaN with payload 2) = 1 while their bit patterns differ,
  so the function is not bitwise either.
- same_point({NaN,0},{1,0}) = 1 and the mirrored argument order also 1.
- The comment at exact_orient.hpp:105 says "Bitwise-value equality"; the body at
  exact_orient.hpp:107 is an ordered compare. The comment is wrong on both counts.

The audit is also right that no raised FE_INVALID should be reported on this host: the fenv probe
reproduced fpsr_ioc=0 and fetest=0 for cmp_lt, same_value and orient_nan at both -O0 and -O2.

The audit is right that the defect is not reachable on the paths it read: the range gate at
OffsetRingsCheck.cpp:341-352 runs before every same_value user, and in exact_proper_crossing the
NaN/Inf endpoints are rejected by the orientation gates before the snap at
exact_crossing.hpp:329-332. Probe H strengthens this from the 2 audited placements to all 8
(4 endpoint positions x {NaN, +Inf}), all returning false with the sentinel unchanged.

Verdict: **VERIFIED** (Finding 1 stands as written).

## 5. Contradicted claim

### 5.1 The diagonal-length excess of param_after_end is off by a factor of 10

- internal.md:156: "after product = 1.0048591735576161e-06, excess 4.859173557616e-10 m".
- internal.md:227: "4.859173557616e-10 m over it at the diagonal length".

Independently recomputed (probe K, len = hypot(2e8, 2e8) = 282842712.47461903):

    K_phyp_after_prod     = 1.0048591735576161e-06   (matches the audit)
    K_phyp_after_excess   = 4.8591735576161586e-09   (audit states 4.859173557616e-10)

So the excess is 4.859e-09 m, not 4.859e-10 m. The audit product value itself is correct; only
the reported excess is wrong, by exactly one decimal exponent, in two places.

Impact: none on the conclusion. 4.8591735576161586e-09 m is still below one ulp at 1e8
(1.4901161193847656e-08) and far below GEOMETRIC_EPS, so the audit statement that the excess is
"inside the headroom" still holds. The companion sentence at internal.md:158, "a few hundredths
of a micrometer", is accurate for the len = 2e8 case (2.14e-08 m = 0.0214 um) but not for the
diagonal case (4.86e-09 m = 0.00486 um).

Verdict: **CONTRADICTED** (numeric magnitude only; the qualitative conclusion is unaffected).

## 6. Citation defect in the test-coverage claim

internal.md:35 states "Direct AST tests of these 31 functions: 0 (query_index.py --tests internal)"
and internal.md:208 states "query_index.py --tests internal reports no direct AST test of these
headers".

The cited command does not print 0. On this tree it prints:

    Module internal - Direct AST tests (9):
      nscad/tests/atomicity/edit_guards_stretch_grip.cpp
      nscad/tests/boolean/eps_boundary_contract.cpp
      nscad/tests/edit/edit_trim.cpp
      nscad/tests/geometry/boolean_holes.cpp
      nscad/tests/geometry/boolean_regularized_contracts.cpp
      nscad/tests/persistence/json_dom.cpp
      nscad/tests/test_math_migration_boolean.cpp
      nscad/tests/test_math_migration_geometry.cpp
      nscad/tests/tolerance/chain_loops_characterization.cpp

Module `internal` covers all 24 headers in nscad/src/internal/, not only the three audited ones.
Those 9 files include internal/edit_guards.hpp, internal/polygon_boolean_internal.hpp,
internal/partial_bulge.hpp, internal/json_dom.hpp and internal/angle_reduce.hpp; none of them
includes exact_orient.hpp, exact_crossing.hpp or internal/tolerance.hpp.

The substance of the claim is correct and was re-established two ways:

1. `python3 scripts/query_index.py --tests <symbol>` was run for all 31 audited symbols
   (orient_sign, same_value, same_point, exact_range_ok, segments_meet, on_closed_segment,
   two_sum, two_prod, grow, BigInt::trim, big_from_u64, cmp_abs, add_abs, sub_abs, add_signed,
   shl_bits, shr1_inplace, top_bit, term_from_double, mul_term, add_term, sub_term,
   div_term_to_double, exact_proper_crossing, param_inside, param_before_start,
   param_after_end, param_on_segment, same_param, arc_angle_tol, length_reaches).
   Every one reports `Direct (0)`.
2. A content search over nscad/tests for the 31 symbol names finds no call to any production
   symbol, and no test includes the three headers.

Verdict: substance **VERIFIED**; the cited evidence at internal.md:35 and :208 is
**CONTRADICTED** as written and should be replaced with the per-symbol query.

## 7. New observation not covered by internal.md

### 7.1 The axis snap can return a negative zero where the rounded exact value is positive zero

exact_crossing.hpp:329-332 snaps an axis-aligned coordinate to the endpoint value, and the snap
predicate is same_value, which is true for -0.0 versus +0.0. With a vertical segment whose
endpoints are a1.x = -0.0 and a2.x = +0.0 the snapped coordinate is the endpoint value -0.0,
while the exact intersection coordinate is 0 and rounds to +0.0.

Measured (probe P, segments a = (-0.0,0)-(0.0,10) and b = (-5,5)-(5,5)):

    P_pos_zero_hit_x_bits = 0                    (+0.0, when a1.x = +0.0)
    P_neg_zero_hit_x_bits = 9223372036854775808  (-0.0, when a1.x = -0.0)
    P_bits_differ = 1, P_values_equal = 1
    P_neg_zero_y_is_neg0 = 1   (same effect for a horizontal b with b1.y = -0.0)
    P_div_of_empty_over_neg100_bits = 0  (the division alone yields +0.0)

The last line isolates the cause: div_term_to_double returns +0.0 for that numerator; the snap is
what substitutes -0.0.

This is a value-preserving difference: -0.0 and +0.0 compare equal and every distance or
tolerance predicate in this unit behaves identically for them. It matters only to bitwise
comparisons or to serialized text. It also means the audit statement at internal.md:141,
"0 ulp from the independently rounded rational", is not bit-exact for inputs of this shape.
The audit could not observe it because rng_coord() yields integer coordinates and
static_cast<double>(0) is +0.0, so no -0.0 coordinate occurs in its 305 trials.

Verdict: behaviour **VERIFIED**; production reachability **INSUFFICIENT_EVIDENCE** (whether a
vertex coordinate can actually be -0.0 at the proper_crossing call site was not established; it
was outside the scope of this verification and no caller was traced for a negative zero).

## 8. Coverage and limits of this verification

- Every function of the 31 was exercised through the independent oracle except the following
  read-only contract statements, which were verified by reading only: the exact wording of the
  header comment at exact_orient.hpp:3-13, the sub_abs precondition argument, and the caller
  ordering claims.
- The audit random samples could not be replayed through the independent oracle because the
  driver uses one global LCG stream consumed by earlier sections; the independent oracle was
  therefore run on fresh samples (20000 integer triples, 4929 dyadic triples, 400 proper
  crossings, 4000 random rationals, 1000 random add/sub term pairs, 2000 random grow
  expansions) plus all deterministic named cases.
- The claim at internal.md:30 that the maximum over the audit own 305 trials is
  7.3136737250531223e-09 m is confirmed only in the sense that the driver reproduces that number
  byte-identically; the independent oracle measured 7.2110453913607276e-09 m on its own sample,
  which is consistent but not the same population.
- The "written, then false" path at exact_crossing.hpp:327-333 was not constructed; it is argued
  unreachable for in-range endpoints in Section 3.4 rather than measured.
- No subagent was used. research.md was not read.

## 9. Summary

- Reproduce.md Section 2 reproduces byte-identically: **VERIFIED**.
- Finding 1 (same_value true for NaN) stands as written: **VERIFIED**.
- All orientation, crossing, BigInt/ExactTerm and tolerance numeric claims checked: **VERIFIED**,
  with the independent oracle reaching the same results on fresh samples, including 0 of 4000
  random rationals not correctly rounded by div_term_to_double and 0 of 400 fresh proper
  crossings not correctly rounded by exact_proper_crossing.
- One numeric claim is wrong: the diagonal-length param_after_end excess is 4.859e-09 m, not
  4.859e-10 m (internal.md:156 and internal.md:227): **CONTRADICTED**.
- One citation is wrong: `query_index.py --tests internal` reports 9 direct AST tests, not 0
  (internal.md:35 and internal.md:208); the underlying claim that none of the 31 functions has a
  direct AST test is **VERIFIED** by per-symbol queries.
- One behaviour is not covered by the audit: the axis snap can yield -0.0 where the rounded exact
  value is +0.0 (exact_crossing.hpp:329-332). Value-preserving; reachability
  **INSUFFICIENT_EVIDENCE**.

Report file: audits/exact-predicates/9b40265/verify.md
Verifier binaries and outputs: /tmp/nscad-verify-exact-predicates/ (no compiled artifact was
written inside NSCAD_WIKI or audits/).