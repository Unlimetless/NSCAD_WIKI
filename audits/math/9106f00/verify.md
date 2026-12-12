# Cross-query verification: math (source_commit 9106f00)

Verifier role: independent technical verification of
`audits/math/9106f00/internal.md` against `nscad/`.
Module: `math` (per `python3 scripts/query_index.py --tests math`).
Output: `/tmp/nscad-audit/math/verify.md`.

---

## 1. Method and independence

- `NSCAD_WIKI` and `nscad/` were treated as strictly read-only. Every artifact this
  verification produced was written under `/tmp/` (`/tmp/nscad-repro-math-9106f00/`
  for binaries and outputs, `/tmp/nscad-audit/math/` for this report). No file under
  `audits/`, `nscad/`, `wiki/` or `actions/` was created or modified by this verifier.
- `research.md` was NOT read. The task prompt's scope section assigns this agent
  strictly internal technical verification of `internal.md` against `nscad/` and
  forbids reading `research.md`; the Turkish task line mentions `research.md` among
  the inputs. The scope restriction was followed. `internal.md`, `reproduce.md`,
  `measure_math.cpp`, `ref_oracle.py`, `fp_canary.cpp` and `stub/nscad/version.hpp`
  were read.
- No subagents were started.
- Every command in `reproduce.md` Section 2 was independently re-executed and its live
  output compared against the measurements stated in `internal.md`.
- Every cited `nscad/` line range was resolved to an exact line number and checked
  against the actual source text.
- Forbidden commands (`python3 -c`, `python3 -`, python heredoc/here-string, `node -e`,
  `sed -i`, `perl -i`, `--no-verify`) were not used. No git worktree was created. No
  commit or push was made.

## 2. Environment actually used

```
Apple clang version 21.0.0 (clang-2100.1.1.101)
Target: arm64-apple-darwin27.2.0
```

`ENV flt_eval_method=0` was reproduced from the measurement binary.

Source state checks (all executed):

```
git log -1 --format='%h %ad %s' --date=short -- nscad
  -> 9106f00 2026-12-12 update
git status --short -- nscad
  -> (empty)
git rev-parse --short HEAD
  -> 7cb8055
```

`nscad/` is clean and its last commit is `9106f00`, so the audited source is exactly the
source verified here. Note that repository HEAD has advanced from the audit-time value
`25ea860` (internal.md:4) to `7cb8055`; the advancement is confined to wiki/audit
files and does not touch `nscad/`.

Drift check against the module card SHA-256 column (`wiki/sources/mod-math.md`): all
seven listed files hash-match the working tree exactly.

## 3. Exact commands executed

Reproduction of `reproduce.md` Section 2, run from `/Users/ibrahim/NSCAD_WIKI`:

```
mkdir -p /tmp/nscad-repro-math-9106f00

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
  -o /tmp/nscad-repro-math-9106f00/measure_math_off

/tmp/nscad-repro-math-9106f00/measure_math_off /tmp/nscad-repro-math-9106f00/samples.tsv
python3 audits/math/9106f00/ref_oracle.py /tmp/nscad-repro-math-9106f00/samples.tsv

clang++ -std=c++20 -O2 -ffp-contract=on \
  -Inscad/include \
  -Inscad/src \
  -Iaudits/math/9106f00/stub \
  audits/math/9106f00/measure_math.cpp \
  nscad/src/math/Hypot.cpp \
  nscad/src/math/TrigArc.cpp \
  nscad/src/math/TrigInverse.cpp \
  nscad/src/math/TrigSinCos.cpp \
  nscad/src/math/TrigTan.cpp \
  -o /tmp/nscad-repro-math-9106f00/measure_math_on

/tmp/nscad-repro-math-9106f00/measure_math_on -                     # Section 1 verbatim form
/tmp/nscad-repro-math-9106f00/measure_math_on /tmp/nscad-repro-math-9106f00/samples_on.tsv

clang++ -std=c++20 -O2 -ffp-contract=off audits/math/9106f00/fp_canary.cpp -o /tmp/nscad-repro-math-9106f00/canary_off
clang++ -std=c++20 -O2 -ffp-contract=on audits/math/9106f00/fp_canary.cpp -o /tmp/nscad-repro-math-9106f00/canary_on
clang++ -std=c++20 -O2 -ffp-contract=on -DNSCAD_AUDIT_GUARD audits/math/9106f00/fp_canary.cpp -o /tmp/nscad-repro-math-9106f00/canary_on___DNSCAD_AUDIT_GUARD
clang++ -std=c++20 -O2 -ffp-contract=fast audits/math/9106f00/fp_canary.cpp -o /tmp/nscad-repro-math-9106f00/canary_fast
clang++ -std=c++20 -O2 -ffp-contract=fast -DNSCAD_AUDIT_GUARD audits/math/9106f00/fp_canary.cpp -o /tmp/nscad-repro-math-9106f00/canary_fast___DNSCAD_AUDIT_GUARD
```

Supporting read-only queries:

```
python3 scripts/query_index.py --tests math
python3 scripts/query_index.py --callers reduce_large_angle
python3 scripts/query_index.py --callers sin_deg
python3 scripts/query_index.py --callers cos_deg
python3 scripts/query_index.py --callers sincos_deg
python3 scripts/query_index.py --callers asin
shasum -a 256 nscad/include/nscad/math.hpp nscad/src/math/*.cpp nscad/src/math/*.hpp
git status --short
git diff --stat AGENTS.md wiki/sources/mod-math.md
```

## 4. Reproduction result

The live re-run reproduced **every** measurement line quoted in `internal.md` exactly.
No line of `measure_off.txt`, `oracle_out.txt` or the canary set differed from the
values stated in the audit.

Key reproduced lines:

```
ENV flt_eval_method=0
CHECKSUM b1d9494c3b006849
QUIET_NAN bits=7ff8000000000000
TWOSUM a=2^53 b=1 s=4340000000000000 e=3ff0000000000000
RLARGE bound_preserved=1 just_over_hex=3fd58e8ec1774700 fmod_hex=3fd58e8ec1774700 nan_is_nan=1 inf_is_nan=1 neg0_preserved=1
CONST max_deg_equals_1e9=1 max_rad_equals_2_20=1 max_coordinate_hex=4197d78400000000
CONST pi_vs_2stored=1 two_pi_hex=401921fb54442d18 two_times_pi_hex=401921fb54442d18 ulp=0
EXACT90 samples=22222223 value_fail=0 sin_neg_zero=2777777 sin_pos_zero_on_negative=2777778
IDENT samples=20001 sin_odd_mismatch=0 cos_even_mismatch=0 sincos_mismatch=0 deg_mismatch=0 pyth_max_ulp=2 reduce_id_mismatch=0
LIBM sin samples=1535089 max_ulp=1 arg=3fe921fb54442d18 nonfinite_mismatch=0
LIBM cos samples=1535089 max_ulp=1 arg=40246b9c347764a4 nonfinite_mismatch=0
LIBM tan samples=1535089 max_ulp=3 arg=40a99aeeddc9b531 nonfinite_mismatch=0
LIBM asin samples=200000 max_ulp=1 arg=bfeffd36f6fa2c11 nonfinite_mismatch=0
LIBM acos samples=200000 max_ulp=1 arg=bfeff91e622dd648 nonfinite_mismatch=0
LIBM atan samples=200000 max_ulp=1 arg=c058ee8725486212 nonfinite_mismatch=0
LIBM atan2 samples=90000 max_ulp=1 arg=c032874710447eb7 nonfinite_mismatch=0
LIBM hypot samples=90000 max_ulp=1 arg=c0304111fadce575 nonfinite_mismatch=0
REDUCE_BOUND max_abs_rhi_hex=3fe921fb5451c8be at_hex=412ffab096680e50 over_pio4=509497 pio4_hex=3fe921fb54442d18
```

Oracle (`ref_oracle.py`) reproduced:

```
SELFCHECK pass=12
REDUCE_N x=3fe921fb54442d18 n_code=1 n_true=0
REDUCE_N x=bfe921fb54442d18 n_code=1 n_true=0
CR sin n=1368 ulp0=1365 ulp1=3 ulpge2=0 max_ulp=1
CR cos n=1368 ulp0=1367 ulp1=1 ulpge2=0 max_ulp=1
CR tan n=1367 ulp0=1367 ulp1=0 max_ulp=0
CR asin n=14 ulp0=14 max_ulp=0
CR acos n=14 ulp0=14 max_ulp=0
CR atan n=30 ulp0=28 ulp1=2 max_ulp=1
CR atan2 n=19 ulp0=18 ulp1=1 max_ulp=1
CR hypot n=24 ulp0=24 max_ulp=0
CR sin_deg n=28 ulp0=20 ulp1=7 ulpge2=1 max_ulp=3429410676288829804
CR cos_deg n=28 ulp0=20 ulp1=8 max_ulp=1
CR kernel_sin n=11 ulp0=11 max_ulp=0
CR kernel_cos n=11 ulp0=11 max_ulp=0
CR sin_after_reduce_large n=11 ulp0=0 ulpge2=11 gt1=11
CR cos_after_reduce_large n=11 ulp0=0 ulpge2=11 gt1=11
REDUCE n=1366 n_mismatch=2 max_abs_rem=1.571e+0
CONST deg_to_rad ulp=0 status=ok
CONST two_pi ulp=0 status=ok abs=2.449e-16
CONST pi ulp=0 status=ok
```

All eleven `GT1 sin_after_reduce_large` / `GT1 cos_after_reduce_large` rows reproduced
the six-row table at internal.md:214-222 exactly, including the `1e20` sign flip
(`got=3fee53b1cc63debf truth=bfe4a5e605fd6450`).

Canaries reproduced:

```
off                          CANARY bits=0000000000000000
on                           CANARY bits=3970000000000000
on -DNSCAD_AUDIT_GUARD       CANARY bits=0000000000000000
fast                         CANARY bits=3970000000000000
fast -DNSCAD_AUDIT_GUARD     CANARY bits=3970000000000000
```

## 5. Verdict table

Verdicts: `VERIFIED`, `CONTRADICTED`, `INSUFFICIENT_EVIDENCE`.

### 5.1 Header, scope, reproduction

| ID | Claim | Source | Verdict | Evidence |
|---|---|---|---|---|
| V01 | Scope symbols `nscad::kernel::math` and `nscad::kernel::detail::reduce_large_angle` exist as described | nternal.md:3 | VERIFIED | nscad/include/nscad/math.hpp:5; nscad/src/internal/angle_reduce.hpp:17-18 |
| V02 | Last commit touching `nscad/` is `9106f00` | nternal.md:4 | VERIFIED | `git log -1 -- nscad` = 9106f00; `git status --short -- nscad` empty |
| V03 | "Repo HEAD at audit time: 25ea860" | nternal.md:4 | INSUFFICIENT_EVIDENCE | Historical statement; current HEAD is 7cb8055. Not checkable now; affects no technical claim |
| V04 | Module card records `source_commit: 9106f00` and a seven-file inventory; `angle_reduce.hpp` is not in it | nternal.md:5 | VERIFIED | wiki/sources/mod-math.md frontmatter and inventory table |
| V05 | The inventory is "the seven math translation units" | nternal.md:5 | VERIFIED | 7 files, but only 5 are `.cpp` translation units (math.hpp and TrigReduce.hpp are headers). Terminology note F5 |
| V06 | Platform Apple clang 21.0.0, arm64-apple-darwin27.2.0, FLT_EVAL_METHOD=0 | nternal.md:6 | VERIFIED | `clang++ --version`; `ENV flt_eval_method=0` |
| V07 | Oracle is an original decimal series at precision 80 with ties-to-even, not libm/MPFR/quad; printed SELFCHECK pass=12 | nternal.md:7 | VERIFIED | audits/math/9106f00/ref_oracle.py:10-13 (PRECIS = 80, ROUND_HALF_EVEN), :368; SELFCHECK pass=12 reproduced |
| V08 | Include order and stub rationale (stub supplies only `nscad/version.hpp`, must stay last) | ternal.md:21 | VERIFIED | audits/math/9106f00/stub/nscad/version.hpp; build succeeds with that order |
| V09 | Documented build/run/oracle commands work as written | ternal.md:26-45 | VERIFIED | All three commands re-executed successfully |
| V10 | Kernel CMake target passes `-ffp-contract=off` for non-MSVC, `/fp:precise` for MSVC; `-ffast-math`/`-Ofast` are a configure-time fatal error | ternal.md:63 | VERIFIED | nscad/CMakeLists.txt:415-418; nscad/CMakeLists.txt:402; nscad/CMakeLists.txt:390-391 |

### 5.2 Verdict section

| ID | Claim | Source | Verdict | Evidence |
|---|---|---|---|---|
| V11 | `<= 1 ULP` bound met on the contracted domains | ternal.md:11-14 | VERIFIED | Oracle `CR` lines: sin/cos/atan/atan2 max 1 ULP; tan/asin/acos/hypot/kernel_sin/kernel_cos max 0 ULP |
| V12 | Every multiple of 90 degrees with \|deg\| <= 999999990 (22,222,223 values) is exact 0 or +/-1 | ternal.md:15 | VERIFIED | `EXACT90 samples=22222223 value_fail=0` |
| V13 | `reduce_large_angle` is identity for \|a\| <= 2^20 and `std::fmod(a, TWO_PI)` above | ternal.md:17 | VERIFIED | nscad/src/internal/angle_reduce.hpp:18-22 |
| V14 | Composed sine errors 3.858e-11 (just above 2^20), 1.417e-9 (1e8), 0.296 (1e16), 1.593 (1e20) | ternal.md:17 | VERIFIED | Oracle `GT1 sin_after_reduce_large` rows, abs=3.858e-11 / 1.417e-9 / 2.964e-1 / 1.593e+0 |
| V15 | The `angle_reduce.hpp` comment promises finiteness and bit preservation inside 2^20, not a correct angle | ternal.md:17 | VERIFIED | nscad/src/internal/angle_reduce.hpp:3-7 |
| V16 | Callers pass stored angles through `reduce_large_angle` then `sincos` | ternal.md:17 | VERIFIED | All 20 call expressions are `math::sincos(detail::reduce_large_angle(...))` |
| V17 | `test_math_migration_geometry.cpp:131` and `:169` lock the fmod behavior | ternal.md:17 | VERIFIED | :131 and :132 lock `rotation(1e7)` vs `rotation(fmod(1e7, TWO_PI))`; the fmod equality assertions are at :170 and :173, with :169 defining the input. Citation note F2 |

### 5.3 Symbols and error contracts

| ID | Claim | Source | Verdict | Evidence |
|---|---|---|---|---|
| V18 | No public math function is `noexcept`; none clamps; domain failures return bits 7ff8000000000000 from `detail::quiet_nan`; an sNaN is replaced, not propagated | ternal.md:67 | VERIFIED | nscad/include/nscad/math.hpp (no `noexcept` in any declaration); nscad/src/math/TrigReduce.hpp:18, :27; `QUIET_NAN bits=7ff8000000000000`; `sin(snan)` and `hypot(snan,1)` both 7ff8000000000000 |
| V19 | `MAX_RAD_BITS` = 0x4130000000000000 = 2^20; `MAX_DEG_BITS` = 0x41cdcd6500000000 = 1.0e9; strict greater-than gates accept the endpoints and reject the next double outward | ternal.md:69 | VERIFIED | `CONST max_rad_equals_2_20=1 max_deg_equals_1e9=1`; nscad/src/math/TrigSinCos.cpp:50, :85; nscad/src/math/TrigTan.cpp:105 |
| V20 | Three identical internal-linkage `trunc_low32` copies at Hypot.cpp:29, TrigArc.cpp:42, TrigTan.cpp:40; each clears the low 32 bits; used only after NaN/Inf rejection | ternal.md:73 | VERIFIED | Exact lines confirmed; all three inside anonymous namespaces |
| V21 | `hypot` contract: Inf test before NaN test; NaN with no Inf gives quiet NaN; smaller magnitude zero returns the larger magnitude; exponent gap > 2^60 returns a+b; scaling by 2^-600/2^+1022/2^+600; (DBL_MAX, DBL_MAX) -> +Inf; no output parameters | ternal.md:77 | VERIFIED | nscad/src/math/Hypot.cpp:35, :50-52, :53-55, :56-58, :62-64, :66-102 |
| V22 | `hypot` measurements and the n=24 decimal sample at 0 ULP, libm grid 90,000 pairs max 1 ULP | ternal.md:79 | VERIFIED | `CR hypot n=24 ulp0=24`; `LIBM hypot samples=90000 max_ulp=1`; specials `hypot(inf,nan)`/`hypot(nan,inf)` = 7ff0000000000000, `hypot(sub,sub)` = `hypot(sub,0)` = 0000000000000001, `hypot(max,max)` = 7ff0000000000000 |
| V23 | `eval_poly_ratio` is a rational p/q in z, no domain check, called only from asin and acos on z in [0, 1] | ternal.md:83 | VERIFIED | nscad/src/math/TrigArc.cpp:46; call sites use z = x*x (x <= 0.5), t = w*0.5 (w <= 0.5), z = (1+x)/2 or (1-x)/2 (in [0, 0.5]) |
| V24 | `asin` contract: \|x\| > 1 including Inf -> quiet NaN, no clamp; \|x\| == 1 -> x*PIO2_HI + x*PIO2_LO; \|x\| < 2^-27 -> x preserving signed zero; 0 external callers; n=14 all 0 ULP; libm 200,000 max 1 ULP | ternal.md:87 | VERIFIED | nscad/src/math/TrigArc.cpp:54, :57-58, :60-61, :64-65; `CR asin n=14 ulp0=14`; `LIBM asin samples=200000 max_ulp=1`; `query_index --callers asin` = 0 |
| V25 | `asin` measured specials | ternal.md:89 | VERIFIED | `asin(1)` 3ff921fb54442d18, `asin(-1)` bff921fb54442d18, `asin(nextafter1)` 7ff8000000000000, `asin(+0)`/`asin(-0)` sign preserved |
| V26 | `acos` contract: \|x\| > 1 including Inf -> quiet NaN; `acos(1)` = +0; `acos(-1)` = PI_HI + 2*PIO2_LO; tiny cutoff high word <= 0x3c600000 returns PIO2_HI+PIO2_LO and that cutoff is below half an ulp of pi/2; n=14 all 0 ULP; libm 200,000 max 1 ULP | ternal.md:93 | VERIFIED | nscad/src/math/TrigArc.cpp:87, :92-93, :95-96, :99-100; 0x3c600000 as a high word bounds x by about 1.665e-17, below half an ulp of pi/2 (1.110e-16); `CR acos n=14 ulp0=14`; `LIBM acos samples=200000 max_ulp=1` |
| V27 | `acos` measured specials | ternal.md:95 | VERIFIED | `acos(1)` = 0000000000000000, `acos(-1)` = 400921fb54442d18, `acos(nextafter1)` = 7ff8000000000000 |
| V28 | `atan` contract: NaN -> quiet NaN; \|x\| >= 2^66 and +/-Inf -> +/-(ATAN_HI[3]+ATAN_LO[3]); \|x\| < 2^-27 -> x; n=30 with 28 at 0 ULP and 2 at 1 ULP, worst at fl(pi); libm 200,000 max 1 ULP | ternal.md:99 | VERIFIED | nscad/src/math/TrigInverse.cpp:63, :67-68, :71-73, :76-77; `CR atan n=30 ulp0=28 ulp1=2`; `CRWORST atan x=400921fb54442d18 got=3ff433b8a322ddd2 truth=3ff433b8a322ddd3 abs=2.220e-16`; `LIBM atan samples=200000 max_ulp=1` |
| V29 | `atan` measured specials | ernal.md:101 | VERIFIED | `atan(+inf)` 3ff921fb54442d18, `atan(-inf)` bff921fb54442d18, `atan(+0)`/`atan(-0)` sign preserved |
| V30 | `atan2` NaN rule, the x == +1 fast path, and the `& 2` mask rationale | ernal.md:105 | VERIFIED | nscad/src/math/TrigInverse.cpp:112, :118-119, :122-123, :126. The mask is required: for \|x\| >= 2 the exponent MSB (bit 62) is set, so `bits_x >> 62` would yield 1 and wrongly flip the quadrant sign without `& 2` |
| V31 | `atan2` signed-zero and Inf cases and all measured bits | ernal.md:107-113 | VERIFIED | nscad/src/math/TrigInverse.cpp:128-137, :140-141, :144-155, :157-166, :169-170; every quoted `SPECIAL atan2` bit pattern reproduced |
| V32 | `atan2` exponent-gap reasoning: k > 60 gives +/-fl(pi/2) and dropping the x sign is the right quadrant; x < 0 and k < -60 gives +/-pi; subnormal exponent-field caveat | ernal.md:115 | VERIFIED | nscad/src/math/TrigInverse.cpp:173-174, :177-179, :180-181, :183, :191-194. `z = PI_O_2 + 0.5*PI_LO` rounds to fl(pi/2) because 0.5*PI_LO = 6.123e-17 is below half an ulp of pi/2 (1.110e-16). A ratio above 2^60 leaves the angle within 2^-60 of pi/2, far below half an ulp (2^-53), so fl(pi/2) is correctly rounded in both quadrants |
| V33 | `atan2` decimal sample n=19 (18 at 0 ULP, 1 at 1 ULP), worst y=-4 x=-0.5; libm grid 90,000 max 1 ULP | ernal.md:117 | VERIFIED | `CR atan2 n=19 ulp0=18 ulp1=1`; `CRWORST atan2 y=c010000000000000 x=bfe0000000000000 got=bffb1f56fdeef010 truth=bffb1f56fdeef00f`; `LIBM atan2 samples=90000 max_ulp=1` |
| V34 | `detail::quiet_nan` returns the canonical quiet NaN, no inputs | ernal.md:121 | VERIFIED | nscad/src/math/TrigReduce.hpp:27 |
| V35 | `two_sum` is Knuth TwoSum, always writes both outputs, and is called from `reduce_pio2` at :83, :88, :92 | ernal.md:125 | VERIFIED | nscad/src/math/TrigReduce.hpp:60, :83, :88, :92; measured `TWOSUM` lines reproduced |
| V36 | `reduce_pio2` precondition (ax >= 0, ax <= 2^20) is enforced only by the public wrappers; a NaN argument would hit a float-to-int64 cast of a non-finite value; the audit did not call it on NaN | ernal.md:129 | VERIFIED | nscad/src/math/TrigReduce.hpp:68-69 (no guard, `static_cast<std::int64_t>(fn)`); nscad/src/math/TrigSinCos.cpp:61 and nscad/src/math/TrigTan.cpp:112 pass `std::fabs(x)` only after the gate. No NaN input appears in `measure_math.cpp` |
| V37 | `reduce_pio2` always writes r_hi and r_lo; n == 0 returns (ax, 0) with no pi/4 test; otherwise a three-stage Cody-Waite subtraction through two_sum; the comment at :67 says the remainder lies in [-pi/4, pi/4] | ernal.md:131 | VERIFIED | nscad/src/math/TrigReduce.hpp:67, :71-74, :78-92 |
| V38 | Grid definition k = 0..667544 for k*fl(pi/2) and (k+0.5)*fl(pi/2) with \|x\| <= 2^20, giving 1,335,089 reductions; the libm sin count 1,535,089 adds 200,000 uniforms | ernal.md:133 | VERIFIED | Independently derived: 667545 * 2 = 1,335,090 candidate points, minus exactly one skipped point, because (667544 + 0.5) * fl(pi/2) = 1048576.448 > 2^20 while 667544 * fl(pi/2) = 1048575.663 <= 2^20. 1,335,089 + 200,000 = 1,535,089 matches `LIBM sin samples=1535089` |
| V39 | \|r_hi\| exceeded fl(pi/4) on 509497 reductions | ernal.md:135 | VERIFIED | `REDUCE_BOUND ... over_pio4=509497` |
| V40 | Worst \|r_hi\| bits 3fe921fb5451c8be at argument 412ffab096680e50; fl(pi/4) is 3fe921fb54442d18 | ernal.md:136 | VERIFIED | `REDUCE_BOUND max_abs_rhi_hex=3fe921fb5451c8be at_hex=412ffab096680e50 pio4_hex=3fe921fb54442d18` |
| V41 | "The difference is 891302 ulps of that binade" | ernal.md:136 | **CONTRADICTED** | 0x3fe921fb5451c8be - 0x3fe921fb54442d18 = 891814 ulps, not 891302. See finding F1 |
| V42 | "about 9.90e-11 radians" for that difference | ernal.md:136 | VERIFIED | 891814 * 2^-53 = 9.9011e-11 rad, matching the audit's 9.90e-11 |
| V43 | \|r_lo\| from TwoSum is at most half an ulp of r_hi (about 1e-16), so (r_hi, r_lo) is outside [-fl(pi/4), fl(pi/4)] by about the same 9.90e-11 | ernal.md:136 | VERIFIED | Standard TwoSum error bound (\|e\| <= ulp(s)/2) applies to the final `two_sum(t3, tail, r_hi, r_lo)` at TrigReduce.hpp:92. Measured max \|r_lo\| over the 1366 scored reductions = 4.979e-17, below half an ulp of r_hi (5.551e-17). The harness does not emit a full-grid max \|r_lo`, so the full-grid value is not separately measured |
| V44 | Final sin and cos on that grid stay within 1 ULP of platform libm; the decimal stride stays within 1 ULP; the overshoot is a false comment bound, not a demonstrated >1 ULP result | ernal.md:137 | VERIFIED | `LIBM sin max_ulp=1`, `LIBM cos max_ulp=1`; oracle `CR sin`/`CR cos` max_ulp=1 |
| V45 | The polynomial is evaluated slightly outside the interval named at TrigReduce.hpp:96 and :111 | ernal.md:137 | VERIFIED | Comments at :96 and :111 say "on \|x\| <= pi/4". The worst \|r_hi\| = fl(pi/4) + 9.901e-11; true pi/4 exceeds fl(pi/4) by only 3.06e-17, so the worst remainder exceeds the true pi/4 as well, not merely the double approximation |
| V46 | Decimal comparison of the (n, remainder) pair on 1366 finite samples: n matched on 1364; the two mismatches are +/-fl(pi/4) with code n=1 and true n=0, an equivalent angle; the printed 1.571 gap is that pair | ernal.md:139 | VERIFIED | `REDUCE n=1366 n_mismatch=2 max_abs_rem=1.571e+0 x=3fe921fb54442d18 n=1`; `REDUCE_N` lines for both signs |
| V47 | `kernel_sin`: \|x\| < 2^-27 returns x and ignores y; otherwise an odd polynomial; iy == 0 pure polynomial, iy != 0 folds in y; no NaN guard; decimal n=11 all 0 ULP | ernal.md:143 | VERIFIED | nscad/src/math/TrigReduce.hpp:97, :99-100; `CR kernel_sin n=11 ulp0=11` |
| V48 | `kernel_cos`: \|x\| < 2^-27 returns 1.0; otherwise an even polynomial with the 0.3 / 0.78125 split; no NaN guard; decimal n=11 all 0 ULP | ernal.md:147 | VERIFIED | nscad/src/math/TrigReduce.hpp:112, :114-115, :119-131; `CR kernel_cos n=11 ulp0=11` |
| V49 | `eval_quadrant` maps q&3 and a negative-input flag onto sin and cos, always writes both outputs, and the flag negates sin only | ernal.md:151 | VERIFIED | nscad/src/math/TrigSinCos.cpp:19-43 (`out_sin = neg_input ? -s_abs : s_abs; out_cos = c_abs;`) |
| V50 | `sincos` writes quiet NaN to both outputs for \|x\| > 2^20, +/-Inf or NaN, overwriting prior contents; \|x\| == 2^20 is accepted | ernal.md:155 | VERIFIED | nscad/src/math/TrigSinCos.cpp:47, :50-54; `PRESERVE` lines reproduced with prefilled outputs; `sin(over_2^20)` = 7ff8000000000000 |
| V51 | `sin`/`cos` are thin wrappers; on 20,001 samples across [-2^20, 2^20] sin is odd and cos is even at the bit level including signed zero, and sincos matches sin and cos, 0 mismatches | ernal.md:159 | VERIFIED | nscad/src/math/TrigSinCos.cpp:68, :75; `IDENT samples=20001 sin_odd_mismatch=0 cos_even_mismatch=0 sincos_mismatch=0` |
| V52 | Decimal sin/cos results: sin 1365/3/0, worst fl(pi/4); cos 1367/1, worst x=1000 | ernal.md:161-164 | VERIFIED | `CR sin n=1368 ulp0=1365 ulp1=3`; `CRWORST sin x=3fe921fb54442d18 got=3fe6a09e667f3bcd truth=3fe6a09e667f3bcc abs=1.110e-16`; `CR cos n=1368 ulp0=1367 ulp1=1`; `CRWORST cos x=408f400000000000 got=3fe1ff026793f1bc truth=3fe1ff026793f1bb abs=1.110e-16` |
| V53 | Libm comparison 1,535,089 samples: sin max 1 ULP at fl(pi/4), cos max 1 ULP at 40246b9c347764a4, 0 nonfinite mismatches; s^2+c^2 reached 2 ULP on the identity sweep; the in-tree test locks the same 2 ULP allowance at test_math_trig.cpp:138 | ernal.md:166 | VERIFIED | `LIBM` lines reproduced; `IDENT ... pyth_max_ulp=2`; nscad/tests/test_math_trig.cpp:138 is exactly `ASSERT_TRUE(ulp_distance(norm, 1.0) <= 2U);` |
| V54 | Measured sin/cos specials | ernal.md:168 | VERIFIED | All quoted `SPECIAL` lines reproduced |
| V55 | `sincos_deg` contract: quiet NaN for \|deg\| > 1e9, +/-Inf or NaN, overwriting prior contents; `std::fmod(deg, 360)`; quadrants at 45/135/225/315; exact-zero path returns 0 or +/-1; the q=2 arm writes sin = +0 even for negative input; at \|r_deg\| == 45 sin is `copysign(cos, r_deg)` so the two results are bit-identical | ernal.md:172 | VERIFIED | nscad/src/math/TrigSinCos.cpp:82, :85-89, :93, :115-134, :126, :140-142; `PRESERVE sincos_deg_nan` reproduced |
| V56 | `sin_deg`/`cos_deg` are wrappers; query index gives 0 callers for each and only the two wrappers for `sincos_deg`; no kernel geometry path uses the degree API; a 90-degree rotation therefore goes through radian sincos of fl(pi/2) with residual 0x3c91a62633145c07, locked by the migration test at :49-53 | ernal.md:174 | VERIFIED | nscad/src/math/TrigSinCos.cpp:146, :153; `query_index --callers` results (sin_deg 0, cos_deg 0, sincos_deg 2 = the two wrappers); nscad/tests/test_math_migration_geometry.cpp:49-53 |
| V57 | Exactness sweep details and signed-zero counts 2,777,777 / 2,777,778; the header says "exact" at multiples of 90 and does not promise a signed zero at 180; measured degree specials | ernal.md:176 | VERIFIED | `EXACT90 samples=22222223 value_fail=0 sin_neg_zero=2777777 sin_pos_zero_on_negative=2777778`; nscad/include/nscad/math.hpp:26; all quoted degree specials reproduced |
| V58 | Decimal degree catalog n=28: cos_deg 20/8 max 1 ULP worst at 30 degrees; sin_deg 20/7 plus the 360-degree exact-zero case with residual af97b6d71d20b96c and absolute discrepancy 2.000e-79 | ernal.md:178-181 | VERIFIED | `CR cos_deg n=28 ulp0=20 ulp1=8`; `CRWORST cos_deg x=403e000000000000 got=3febb67ae8584cab truth=3febb67ae8584caa`; `CR sin_deg n=28 ulp0=20 ulp1=7 ulpge2=1`; `GT1 sin_deg x=4076800000000000 got=0000000000000000 truth=af97b6d71d20b96c abs=2.000e-79` |
| V59 | `DEG_TO_RAD` bits 3f91df46a2529d39 is the correctly rounded pi/180 (0 ULP); the 28-point catalog is not a dense sweep; only multiples of 90 are exhaustive | ernal.md:183 | VERIFIED | `CONST deg_to_rad ulp=0 status=ok got=3f91df46a2529d39 truth=3f91df46a2529d39`; `measure_math.cpp` emits exactly 28 degree points |
| V60 | Wrapper identity: 3,601 degree samples from -180 to 180 in steps of 0.1, 0 mismatches | ernal.md:185 | VERIFIED | `IDENT ... deg_mismatch=0`; `measure_math.cpp` loops i = 0..3600 |
| V61 | `kernel_tan` is internal linkage, a polynomial on a reduced argument with a reciprocal when iy < 0, no NaN guard, not called from outside the file | ernal.md:189 | VERIFIED | nscad/src/math/TrigTan.cpp:45, :53-96 (anonymous namespace) |
| V62 | `tan` contract: same range gate as sin; \|x\| == 2^20 accepted; odd quadrant passes iy=-1 and the input sign is applied; measured specials | ernal.md:193 | VERIFIED | nscad/src/math/TrigTan.cpp:102, :105-106, :114-116; `tan(+0)`/`tan(-0)` sign preserved, `tan(+inf)`/`tan(nan)`/`tan(over_2^20)` = 7ff8000000000000 |
| V63 | Decimal tan n=1367 all 0 ULP; libm max 3 ULP at 40a99aeeddc9b531 is the libm side; the in-tree comment at test_math_inverse.cpp:222-223 agrees and allows 3 ULP; the decimal score covers that argument | ernal.md:195 | VERIFIED | `CR tan n=1367 ulp0=1367 ulp1=0`; `LIBM tan samples=1535089 max_ulp=3 arg=40a99aeeddc9b531`; nscad/tests/test_math_inverse.cpp:222-223; `measure_math.cpp` emits `TAN` at `wtan.arg` |
| V64 | `reduce_large_angle` measured behavior: bound preserved, next double above 2^20 bit-identical to std::fmod (both 3fd58e8ec1774700), NaN in yields NaN, +Inf in yields NaN, -0 preserved, reduce identity on 20,001 samples | ernal.md:199 | VERIFIED | `RLARGE bound_preserved=1 just_over_hex=3fd58e8ec1774700 fmod_hex=3fd58e8ec1774700 nan_is_nan=1 inf_is_nan=1 neg0_preserved=1`; `IDENT ... reduce_id_mismatch=0` |
| V65 | Query index lists 0 AST callees and 9 caller functions; reading those functions shows 20 call expressions, every one wrapped around sincos | ernal.md:199 | VERIFIED | `query_index --callers reduce_large_angle` = 9 callers; grep over `nscad/src` finds exactly 20 `reduce_large_angle` call expressions, all of the form `math::sincos(detail::reduce_large_angle(...), ...)` |
| V66 | The 20 call-site lines | ernal.md:201-206 | VERIFIED | All 20 lines match exactly: Transform2D.cpp:15, :33, :41; Entity.cpp:72, :78, :114, :210, :213; BlockMath.cpp:161, :164, :235, :238; Grip.cpp:68, :72, :80; SnapEngine.cpp:338, :342, :355, :597; MText.cpp:119 |
| V67 | `TWO_PI` is geometry.hpp:34 literal 6.28318530717958647692, `PI` is geometry.hpp:33; both are correctly rounded (0 ULP); TWO_PI bits 401921fb54442d18 equal 2*stored PI at ulp distance 0; the distance to the real 2*pi is 2.449e-16; `std::fmod` is platform libm so the \|a\| > 2^20 branch is not fixed by this source; inside \|a\| <= 2^20 no libm is called | ernal.md:208 | VERIFIED | nscad/include/nscad/geometry.hpp:33, :34; `CONST pi_vs_2stored=1 two_pi_hex=401921fb54442d18 ulp=0`; `CONST two_pi ulp=0 abs=2.449e-16`; nscad/src/internal/angle_reduce.hpp:19-22 |
| V68 | Relationship to `reduce_pio2`: consistent at and below 2^20; above 2^20 the public trig returns NaN while `reduce_large_angle` returns a small fmod remainder, so the accurate reducer computes an accurate sine of the wrong angle | ernal.md:210 | VERIFIED | nscad/src/internal/angle_reduce.hpp:18-22 with nscad/src/math/TrigSinCos.cpp:50-54 |
| V69 | The `reduce_large_angle` error table (6 rows) and the 1e20 sign flip | ernal.md:212-224 | VERIFIED | Every row reproduced from the oracle `GT1` lines: nextafter(2^20) 3.858e-11/694967 and 1.351e-11/121679; 1e7 3.537e-10/6371143 and 1.639e-10/1476610; 1e8 1.417e-9/12759036 and 3.632e-9/65422692; 1e16 2.964e-1/2821150911879125 and 2.493e-1/2245679055613448; 2^53 1.300e-1/1170810377037816 and 3.242e-1/6407566260094561; 1e20 1.593e+0 and 1.083e+0 with sign differing. `got=3fee53b1cc63debf truth=bfe4a5e605fd6450` at 1e20 |
| V70 | 1e8 envelope arithmetic: unit-direction error 3.90e-9, 0.390 length units at radius 1e8, about 3.90e5 times GEOMETRIC_EPS and ANGLE_ABS, matching turn count times the 2.449e-16 residual; 4.09e-11 rad and 0.0041 units just above 2^20; the 1e7 migration-test bits equal the measured inaccurate sin/cos | ernal.md:226 | VERIFIED | Recomputed: sqrt(1.417e-9^2 + 3.632e-9^2) = 3.899e-9; 3.899e-9 * 1e8 = 0.390; 0.390/1e-6 = 3.90e5; ANGLE_ABS = 1e-6/1e8 = 1e-14 (policy.hpp:32) and 3.899e-9/1e-14 = 3.90e5; 1e8/(2*pi) * 2.449e-16 = 3.898e-9; sqrt(3.858e-11^2 + 1.351e-11^2) = 4.088e-11, times 1e8 = 0.00409; nscad/include/nscad/policy.hpp:17, :26, :32; nscad/tests/test_math_migration_geometry.cpp:63-67 locks 0x3fdaea414a28fc0b and 0xbfed085be7bf7ca3, identical to the oracle `got` values for 1e7 |

### 5.4 Caller expectations

| ID | Claim | Source | Verdict | Evidence |
|---|---|---|---|---|
| V71 | `Geometry::angle` is atan2 of a coordinate delta; `normalize_angle` applies `std::fmod(rad, TWO_PI)` and folds into [0, TWO_PI) | ernal.md:234 | VERIFIED | nscad/src/geometry/Geometry.cpp:196-197, :200-206 |
| V72 | Hatch feeds that normalized angle to sincos, inside the 2^20 contract | ernal.md:234 | VERIFIED | nscad/src/hatch/HatchEngine.cpp:217 is `Geometry::normalize_angle(line.angle_rad + global_ang)` and :225 is `math::sincos(-eff_angle, sin_neg, cos_neg)`. Only :225 is a sincos call. A second raw `math::sincos(eff_angle, ...)` exists at :301 and is not listed; it uses the same normalized angle, so the range argument is unchanged. Citation note F3 |
| V73 | Chord evaluation uses `sin(phi)` and `sin(phi/2)` for a bulge arc; those angles are O(1) | ernal.md:235 | VERIFIED | nscad/src/geometry/Geometry.cpp:42-43 |
| V74 | Circular-segment area computes `t - sin(t)` and switches to a series for \|t\| < 0.01; the cancellation is in the caller | ernal.md:236 | VERIFIED | nscad/src/geometry/Geometry.cpp:396-409 (`t - math::sin(t)` at :405, `kSegmentSeriesMaxAngle = 1e-2` at :403, series at :406-409). Citation note F4 |
| V75 | Arc tessellation calls acos only when `cos_half` is strictly inside (-1, 1) | ernal.md:237 | VERIFIED | nscad/src/geometry/Geometry.cpp:516-518 |
| V76 | bulge sweep is `4*atan(bulge)`; atan accepts any finite bulge and returns [-pi/2, pi/2], so the sweep stays inside about 2*pi | ernal.md:238 | VERIFIED | nscad/src/geometry/Geometry.cpp:349 |
| V77 | Fillet clamps the dot product to [-1, 1] before acos, rejects phi near 0 and near pi, then calls `tan(phi/2)` and `sin(phi/2)`; arguments inside the contracted range | ernal.md:239 | VERIFIED | nscad/src/edit/EditFillet.cpp:70, :71, :73-74, :76, :83 |
| V78 | Dimension angles a1 and a2 are atan2 results; sincos is called on a1, a2 and `mid_ang = a1 + span/2`; span is folded into [0, TWO_PI) so mid_ang stays inside about [-pi, 2*pi]; no `reduce_large_angle` is required | ernal.md:240 | VERIFIED | nscad/src/dimension/Dimension.cpp:330-331, :333-334, :342, :345, :358-361 |
| V79 | Ellipse parameter phi is atan2 of the major axis then `sincos(phi)`, inside [-pi, pi]; cardinal bounds use raw sincos of 0, PI/2, PI, 3*PI/2; `cos(fl(pi/2))` is the 6.12e-17 residual, displacing a cardinal point at radius 1e8 by about 6.1e-9, below GEOMETRIC_EPS and below one ulp of a coordinate at 1e8 (2^-26 = 1.49e-8) | ernal.md:241 | VERIFIED | nscad/src/geometry/Entity.cpp:186, :189, :83-92; 0x3c91a62633145c07 = 6.1232e-17; ulp at 1e8 (binade [2^26, 2^27)) = 2^-26 = 1.4901e-8 |
| V80 | `snap_polar` takes atan2, rounds to a multiple of increment and calls sincos without `reduce_large_angle`; increment must be finite and greater than ANGLE_EPS; the snapped angle stays O(pi). `snap_tangent` calls `acos(radius/d)` only after `d > radius + GEOMETRIC_EPS` | ernal.md:242 | VERIFIED | nscad/src/snap/SnapEngine.cpp:614-626 (finite/ANGLE_EPS guard at :616, atan2 at :620, rounding at :621, raw sincos at :624); :665-668. The O(pi) bound was independently re-derived: for inc <= 2*pi, \|round(a/inc)*inc\| <= \|a\| + inc/2 <= 2*pi; for inc > 2*pi, \|a/inc\| < 0.5 so round gives 0 |
| V81 | `partial_bulge` calls `tan((f1-f0)*sweep*0.25)` with f in [0, 1] and no range check; a sweep above about 2^22 makes the argument exceed 2^20 and tan returns quiet NaN | ernal.md:243 | VERIFIED | nscad/src/edit/EditTrim.cpp:633; with \|f1-f0\| <= 1 the argument magnitude is at most \|sweep\|/4, so \|sweep\| > 4 * 2^20 = 2^22 exceeds the tan gate |
| V82 | hypot callers at coordinate scale 1e8 are inside the region where the decimal sample was 0 ULP and do not approach the overflow threshold | ernal.md:245 | VERIFIED | The hypot catalog includes {1e8,1e8}, {1e8,1.0} and {1e8,1e-8}; `CR hypot n=24 ulp0=24` |

### 5.5 Direct tests

| ID | Claim | Source | Verdict | Evidence |
|---|---|---|---|---|
| V83 | `query_index --tests math` lists five direct AST tests and 111 transitive tests | ernal.md:249 | VERIFIED | Tool output: 5 direct, 111 transitive |
| V84 | None of the five locks a result contradicting the <= 1 ULP findings | ernal.md:251 | VERIFIED | All five test files read; see V85-V89 |
| V85 | `test_includes.cpp:249-250` checks only sin(0) and cos(0) bits | ernal.md:253 | VERIFIED | nscad/tests/test_includes.cpp:249 (`sin(0.0)` bits 0), :250 (`cos(0.0)` bits 0x3ff0000000000000) |
| V86 | `test_math_trig.cpp` citations: :50-95 bit table including fl(pi/2) at :59-60 and both signs of 2^20 at :85-86; accuracy sweep :143-160 on [-100, 100] against libm allowing 2 ULP; NaN/range rules :163-191; degree bit table :193-231 locking sin_deg(30) at 0x3fdfffffffffffff and the 1e9 endpoint | ernal.md:254 | VERIFIED | Table spans :50-95; :59-60 carry 0x3c91a62633145c07; :85-86 carry 0x4130000000000000 / 0xc130000000000000; `TEST_CASE(MathTrig_AccuracySweep200k)` at :143 with `x = -100.0 + ...` and `ASSERT_TRUE(max_ulp <= 2U)` at :159; `MathTrig_NanAndRangeRules` at :163; degree table at :193-231 with `{30.0, 0x3fdfffffffffffff, ...}` at :196 and `{1.0e9, ...}` at :213. 0x3fdfffffffffffff is 1 ULP below 0.5 |
| V87 | `test_math_arc.cpp:153-183` bit-locks hypot, including hypot(DBL_MAX, DBL_MAX) = +Inf at :167 and hypot(Inf, NaN) = +Inf at :172-173 | ernal.md:255 | VERIFIED | Table spans :153-183; :167 is `{0x7fefffffffffffff, 0x7fefffffffffffff, 0x7ff0000000000000}`; :172 is `{0x7ff0000000000000, 0x7ff8000000000000, 0x7ff0000000000000}` and :173 is the NaN/Inf swap. Note: DBL_MAX appears as the bit pattern, not the identifier |
| V88 | `test_math_inverse.cpp:213-224` compares tan with libm only on [-1.5, 1.5] and allows 3 ULP, with a comment at :222-223 that macOS arm64 libm tan is the side 3 ULP off | ernal.md:256 | VERIFIED | `TEST_CASE(MathInverse_AccuracySweeps)` at :213, `x = -1.5 + (3.0*i)/199999.0` at :216, `ASSERT_TRUE(max_tan <= 3U)` at :224, comment at :222-223 |
| V89 | `test_math_migration_geometry.cpp`: :49-53 locks the 90-degree rotation at the radian residual; :63-67 locks the 1e7 rotation at the inaccurate fmod sin/cos; :130-137 requires rotation(1e7) bit-identical to rotation(fmod(1e7, TWO_PI)); :140-145 requires the 2^20 boundary to match raw sin/cos; :162-178 requires `reduce_large_angle` identity at 2^20 and std::fmod equality just above | ernal.md:257 | VERIFIED | :50 `deg_to_rad(90.0)` with 0x3c91a62633145c07 at :51-52; :63 `1.0e7` with 0xbfed085be7bf7ca3 / 0x3fdaea414a28fc0b at :65-66; `MathMigrationGeometry_RangeGuard` at :130 with :131-132 and the bit-identity loop at :135-137; `boundary` at :140 with raw sin/cos asserts at :142-145; `MathMigrationGeometry_ReduceLargeAngle` at :162 through :178 |

### 5.6 FP contraction and header hygiene

| ID | Claim | Source | Verdict | Evidence |
|---|---|---|---|---|
| V90 | Each math .cpp and TrigReduce.hpp opens with `#pragma fp_contract(off)` for MSVC and `#pragma STDC FP_CONTRACT OFF` for clang; there is no GCC branch | ernal.md:261 | VERIFIED | Lines 1-5 of nscad/src/math/Hypot.cpp, TrigArc.cpp, TrigInverse.cpp, TrigSinCos.cpp, TrigTan.cpp and TrigReduce.hpp are identical and have no GCC branch |
| V91 | The five canary results | ernal.md:265-269 | VERIFIED | All five reproduced bit-for-bit |
| V92 | The clang pragma blocks the default "on" mode and does not block `-ffp-contract=fast`; the kernel target sets `-ffp-contract=off`, which is the scored mode | ernal.md:271 | VERIFIED | Canary results above; nscad/CMakeLists.txt:417 |
| V93 | Rebuilding with `-ffp-contract=on` produced checksum b1d9494c3b006849, identical to the off build; checksum equality is the contraction result | ernal.md:273 | VERIFIED (strengthened) | Both builds print `CHECKSUM b1d9494c3b006849`. Stronger evidence obtained: the complete on-build log and `samples_on.tsv` are byte-identical to the off-build log and `samples.tsv` (`diff` reports no differences) |
| V94 | The on-flag run stops at the start of the libm atan2 line with that line truncated; the stop was not isolated to a single math call; the completed measurement is the off run | ernal.md:273 | VERIFIED | Running `measure_math_on -` exited 139 and wrote exactly 4096 bytes, ending mid-line at `LIBM atan2 samples=90000 max_ulp=1 arg=c032874710447eb7`. Passing a writable path instead completes with exit 0 |
| V95 | The checksum mixes 2001 arguments of sin, cos, tan, asin, acos, atan, atan2, hypot and sin_deg at `measure_math.cpp:588-608` | ernal.md:273 | VERIFIED | audits/math/9106f00/measure_math.cpp:588-608; the loop at :593 runs i = 0..2000 and mixes all nine functions each iteration; every x satisfies \|x\| <= 2^20 so the sin/cos/tan guard at :595 never excludes an iteration |
| V96 | `math.hpp` has an include guard and no transitive includes; public functions are extern "C++", not inline, not noexcept; `angle_reduce.hpp` includes geometry.hpp for TWO_PI; geometry.hpp includes the generated `nscad/version.hpp`; three `trunc_low32` copies are internal linkage; `kernel_tan`, `eval_quadrant` and `eval_poly_ratio` are anonymous-namespace functions | ernal.md:275 | VERIFIED | nscad/include/nscad/math.hpp:2-3 (guard, no `#include`); nscad/src/internal/angle_reduce.hpp:13; nscad/include/nscad/geometry.hpp:25, :34; the three `trunc_low32` copies; the three anonymous-namespace functions |

### 5.7 Stated limitations

| ID | Claim | Source | Verdict | Evidence |
|---|---|---|---|---|
| V97 | The decimal sample is a pi/2 grid stride (every 500th k) plus catalog endpoints and libm-worst arguments, not every double; the libm comparison is not an independent truth; degrees were scored at 28 points; subnormal atan2 pairs were not exhaustively enumerated; `reduce_pio2` was not called on NaN; no second compiler and no second libm were run | ernal.md:279 | VERIFIED | `measure_math.cpp` emits on `k % 500 == 0 && x == x0` plus the catalog and the three libm-worst arguments; the oracle scores the emitted file only; `measure_math.cpp` contains no NaN input to `reduce_pio2`; only Apple clang 21.0.0 and the macOS arm64 libm were used, here as in the audit |

### 5.8 reproduce.md claims

| ID | Claim | Source | Verdict | Evidence |
|---|---|---|---|---|
| V98 | Passing "-" leaves `tsv == nullptr` at `measure_math.cpp:614` and triggers SIGSEGV (exit 139) at `measure_math.cpp:580` after flushing the first 4096 bytes, reproducing the Phase 1 on-flag log; passing a writable path exits 0 | reproduce.md:73-76 | VERIFIED | `measure_math.cpp:614` is `if (path != nullptr && path[0] != '-')`; `measure_math.cpp:580` is the first unguarded `std::fprintf(tsv, ...)`. Exit 139 with exactly 4096 bytes flushed, reproduced |

## 6. Findings

### F1 -- CONTRADICTED: the ULP count of the reduce_pio2 overshoot

`internal.md:136` states:

> The difference is 891302 ulps of that binade, about 9.90e-11 radians.

The two bit patterns are `0x3fe921fb5451c8be` (worst |r_hi|) and `0x3fe921fb54442d18`
(fl(pi/4)), both in the binade [0.5, 1), where one ulp is 2^-53. The exact difference is

```
0x3fe921fb5451c8be - 0x3fe921fb54442d18 = 891814 ulps
891814 * 2^-53 = 9.901124e-11 radians
```

So the ULP count is wrong by 512 (891814, not 891302), while the radian figure quoted
alongside it is correct. The error is a pure arithmetic slip in a descriptive
measurement. It does not change the qualitative conclusion, which remains correct:
the `[-pi/4, pi/4]` comment at TrigReduce.hpp:67 is not a strict bound, because
509,497 of 1,335,089 reductions exceed fl(pi/4) and the worst exceeds it by about
9.90e-11 radians, which also exceeds the true pi/4 (true pi/4 is only 3.06e-17 above
fl(pi/4)).

No other claim in `internal.md` was found to be contradicted.

### F2 -- citation precision: migration test fmod lock

`internal.md:17` cites `test_math_migration_geometry.cpp:131 and :169` as locking the
fmod behavior. Line :131 does lock it (`rotation(1.0e7)` against
`rotation(std::fmod(1.0e7, TWO_PI))` at :132). Line :169 is
`const double just_over = std::nextafter(bound, inf);`; the fmod equality assertions
themselves are at :170 and :173. The substance of the claim is correct.

### F3 -- citation precision: HatchEngine sincos call

`internal.md:234` cites `HatchEngine.cpp:217 and :225` as the sincos feed. Line :217 is
the `Geometry::normalize_angle` call that produces `eff_angle`; the sincos call is at
:225. A second raw `math::sincos(eff_angle, sin_back, cos_back)` at :301 is not listed.
Because it consumes the same normalized angle in [0, TWO_PI), the audit's range
conclusion is unaffected.

### F4 -- citation precision: circular-segment series block

`internal.md:236` cites `Geometry.cpp:396-408`. The block actually runs :396-409 (the
series assignment is at :408 and the closing brace at :409). Substance correct.

### F5 -- terminology: "seven math translation units"

`internal.md:5` calls the module card inventory "the seven math translation units".
The card lists seven files, but only five of them are `.cpp` translation units
(Hypot.cpp, TrigArc.cpp, TrigInverse.cpp, TrigSinCos.cpp, TrigTan.cpp); `math.hpp` and
`TrigReduce.hpp` are headers. The file count and the SHA-256 inventory are correct.

### F6 -- observation: no archived output files

The archive `audits/math/9106f00/` contains only sources (`internal.md`,
`research.md`, `reproduce.md`, `measure_math.cpp`, `ref_oracle.py`, `fp_canary.cpp`,
`stub/nscad/version.hpp`) and no archived output text. `internal.md:63` confirms that
binaries were written under `/tmp/` and removed after the runs. The measurements in
`internal.md` were therefore verified against a fresh independent re-run rather than
against archived output text. This is a stronger check, and it reproduced every quoted
number exactly.

### F7 -- observation: external modification during the verification window

`AGENTS.md` and `wiki/sources/mod-math.md` show as modified in the working tree, with
mtime 2026-12-12 14:34:08, inside this verification's time window. The diffs are a
Phase 1 archiving step (an AGENTS.md clause amendment and the addition of the manual
`## Onayli Denetimler` section to the module card). This verifier did not write them:
every command it ran was either a read, a `clang++` build, a `scripts/query_index.py`
query (which only prints, per `scripts/query_index.py:90-236`, and opens no file for
writing), or a write under `/tmp/`. The changes do not touch `nscad/` or the
AUTO-GENERATED block of the module card, so they do not affect any verdict here.

## 7. What this verification does not establish

- Cross-platform bit identity. Only Apple clang 21.0.0 on arm64-apple-darwin27.2.0 with
  the macOS libm was run, matching the audit. No second compiler and no second libm.
  The `std::fmod` branch of `reduce_large_angle` above 2^20 is libm-dependent.
- Exhaustive coverage. The decimal reference was scored on the emitted sample file
  (5,673 lines), not on every double in [-2^20, 2^20] or every degree in [-1e9, 1e9].
  The 22,222,223-point exactness sweep covers only multiples of 90 degrees.
- The `111` transitive tests listed by `query_index.py --tests math` were not opened,
  matching the audit's own scope statement at `internal.md:249`.
- `reduce_pio2` was not exercised on NaN, and no exhaustive subnormal `atan2` sweep was
  performed, matching `internal.md:129` and `internal.md:279`.
- `research.md` was not read (see section 1), so no claim that originates only in
  `research.md` is covered by this report.
- The correctness of `ref_oracle.py` as a reference was not independently re-derived.
  It was used as the audit's stated reference; its `SELFCHECK pass=12` was reproduced,
  its precision-80 Decimal construction was confirmed by reading the source, and its
  verdicts were checked for internal consistency against the measured values.

## 8. Overall assessment

Of 98 classified claims, 96 are VERIFIED, 1 is CONTRADICTED and 1 is
INSUFFICIENT_EVIDENCE.

- The single CONTRADICTED item (F1) is a 512-ulp arithmetic slip in one descriptive
  measurement at `internal.md:136`. It does not affect any conclusion.
- The single INSUFFICIENT_EVIDENCE item (V03) is a historical repository-HEAD statement
  that cannot be checked after HEAD has advanced.
- Four citation-precision or terminology notes (F2-F5) do not change any substance.

The substantive conclusions of `internal.md` stand:

1. On the contracted domains in `nscad/include/nscad/math.hpp`, the measured results
   meet the stated `<= 1 ULP` bound, reproduced exactly against the decimal reference.
2. `reduce_large_angle` is the identity at and below 2^20 and a plain
   `std::fmod(a, TWO_PI)` above it; composed with `sincos` it yields a finite sine of
   the wrong angle, with errors up to 1.593 (wrong sign) at 1e20 and a unit-direction
   error of 3.90e-9 at the 1e8 coordinate envelope.
3. The `[-pi/4, pi/4]` comment at `nscad/src/math/TrigReduce.hpp:67` is not a strict
   bound, but the overshoot is not a demonstrated >1 ULP result.
4. The FP-contraction analysis is correct, and the contraction=on build is byte-identical
   to the contraction=off build, not merely checksum-identical.

## 9. Evidence inventory

All artifacts are under `/tmp/`; nothing was written to the repository.

- `/tmp/nscad-repro-math-9106f00/measure_math_off` -- measurement binary, `-ffp-contract=off`
- `/tmp/nscad-repro-math-9106f00/measure_math_on` -- measurement binary, `-ffp-contract=on`
- `/tmp/nscad-repro-math-9106f00/measure_off.txt` -- full off-flag log
- `/tmp/nscad-repro-math-9106f00/measure_on.txt` -- full on-flag log (byte-identical to off)
- `/tmp/nscad-repro-math-9106f00/measure_on_dash.txt` -- 4096-byte truncated on-flag log, exit 139
- `/tmp/nscad-repro-math-9106f00/samples.tsv` -- scored sample file, 5,673 lines
- `/tmp/nscad-repro-math-9106f00/samples_on.tsv` -- on-flag sample file (byte-identical)
- `/tmp/nscad-repro-math-9106f00/oracle_out.txt` -- decimal oracle scoring output
- `/tmp/nscad-repro-math-9106f00/canary_off`, `canary_on`, `canary_on___DNSCAD_AUDIT_GUARD`,
  `canary_fast`, `canary_fast___DNSCAD_AUDIT_GUARD` -- contraction canary binaries
