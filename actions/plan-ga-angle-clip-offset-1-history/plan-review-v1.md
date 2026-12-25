VERDICT: PASS
PLAN-FILE: plan-v1.md
PLAN-SHA256: 7b6cfe2d22faed0e2779901ab03919790df7a499abb8a0ea0e98d644d1c3f2e6

# Independent review - ga-angle-clip-offset batch 1 (plan-v1.md)

## Scope

- Unit `ga-angle-clip-offset`, batch 1, base commit `8fc33c5`; ACT-GEOMETRY-044, ACT-GEOMETRY-045, ACT-GEOMETRY-046, ACT-GEOMETRY-047, ACT-GEOMETRY-051.
- Read `plan-v1.md`, `verdicts-v1.json`, `dryrun/plan-v1.dryrun.txt`, the batch items of the archived `verdict.md`, the `LES-*` records the plan cites, and every changed function, header comment and new or rewritten test.
- No red-test overlay was rebuilt, no base-commit value was re-measured, and no mechanical plan gate was re-run.
- Reviewer post-fix evidence, own driver and own oracle spec, no planner driver or spec reused; the driver re-implements the three Q5 replacement bodies and the `-O0` and `-O2` runs print identical output. EV:MEASURED evidence/zrev-v1-postfix-O0.txt:13-51 EV:MEASURED evidence/zrev-v1-postfix-O2.txt:13-51
  `python3 scripts/run_probe.py --driver /tmp/nscad-scratch/ga-angle-clip-offset-1-rev/zrev_postfix_driver.cpp --evidence-dir /tmp/nscad-plan/ga-angle-clip-offset-1/evidence --name zrev-v1-postfix --commit 8fc33c5`
  `python3 scripts/ref_oracle.py --spec /tmp/nscad-scratch/ga-angle-clip-offset-1-rev/zrev_oracle_spec.json --evidence-dir /tmp/nscad-plan/ga-angle-clip-offset-1/evidence --name zrev-v1-oracle`

## Independent post-fix check

- REWRITE-TEST `NormalizeAngle_MinusTwoPi`: post-fix `normalize_angle(-TWO_PI)` measures `2.4492935982947064e-16`, bit-identical to the Q5 pin at `tol 0.0`, and stays inside `[0, TWO_PI)`. EV:MEASURED evidence/zrev-v1-postfix-O0.txt:15 EV:REFERENCE evidence/zrev-v1-oracle.ref.txt:17
- TEST_CASE `NormalizeAngle_Large1e7`: post-fix `normalize_angle(1e7)` measures `2.707543636322236`, bit-identical to the Q5 pin at `tol 0.0`, `| ulp 0` against the 256-bit reference. EV:MEASURED evidence/zrev-v1-postfix-O0.txt:22 EV:REFERENCE evidence/zrev-v1-oracle.ref.txt:45
- TEST_CASE `ClipLine_NaNBoxRejected`: post-fix clip against a box whose `min_pt.x` is NaN returns `intersects=false`; a `+Inf` corner, a `-Inf` corner and a NaN endpoint also return false. EV:MEASURED evidence/zrev-v1-postfix-O0.txt:36-39
- TEST_CASE `ClipLine_DblMaxSpanRejected`: post-fix clip of `(-DBL_MAX,0)-(DBL_MAX,0)` against `[-1,1]^2` returns `intersects=false` with zeroed output. EV:MEASURED evidence/zrev-v1-postfix-O0.txt:35
- TEST_CASE `ExtendSegment_OverflowNaN`: post-fix `extend_segment((0,0),(DBL_MAX,0),1,1)` returns NaN endpoints; a NaN first point and an Inf second point return NaN endpoints. EV:MEASURED evidence/zrev-v1-postfix-O0.txt:44-46
- Owner wrap: post-fix `normalize_angle(TWO_PI)` and `normalize_angle(2*TWO_PI)` return `0`, so the kept `NormalizeAngle_TwoPi` and `NormalizeAngle_FourPi` stay green under the WONTFIX decision on ACT-GEOMETRY-052. EV:MEASURED evidence/zrev-v1-postfix-O0.txt:13-14
- Numeric contract of the Q5 replacement: every post-fix `|x| >= TWO_PI` case measures `| ulp 0` on `mod_2pi` except the two owner-contract wraps; the Payne-Hanek path is covered at `1e7`, `-1e7`, `1e8`, `-1e8`, `1e300` and `-1e300`, the Cody-Waite path at `1e6`, `2^20`, `2^20+1`, `3*TWO_PI` and `2.5*PI`. EV:REFERENCE evidence/zrev-v1-oracle.ref.txt:25-65
- Non-oracle contract of `clip_line_to_box` and `extend_segment`: overflow, NaN, Inf, the `+-1e8` envelope and the `1e-6` threshold straddle are printed with their actual results; lengths `5e-7` and `1e-6` return the input endpoints and `1.5e-6` extends. EV:MEASURED evidence/zrev-v1-postfix-O0.txt:35-51
- The block-text performance test drives `normalize_angle` with `1e300` and `-1e300`; post-fix both stay finite, inside `[0, TWO_PI)` and `| ulp 0`, so its half-turn window assertion is unaffected. EV:MEASURED evidence/zrev-v1-postfix-O0.txt:26-27 EV:REFERENCE evidence/zrev-v1-oracle.ref.txt:61-65

## Plan correctness

- ACT-GEOMETRY-044: the replacement drops `std::fmod`, reduces through `math::detail::reduce_pio2` for `|x| <= 2^20` and `math::detail::reduce_pio2_large` above it, keeps `rad + TWO_PI` on `(-TWO_PI, 0)` and folds only a result that rounds to `TWO_PI`, which is the owner decision recorded for this row. EV:SOURCE nscad/src/math/TrigReduce.hpp:72-97 EV:SOURCE nscad/src/math/TrigPayneHanek.hpp:132 EV:SOURCE LES-MATH-001
- ACT-GEOMETRY-045 and ACT-GEOMETRY-046: the box-corner gate and the enter/exit finiteness gate implement the header contract without changing the signature. EV:SOURCE nscad/include/nscad/geometry.hpp:510-511 EV:SOURCE nscad/src/geometry/Geometry.cpp:271 EV:SOURCE LES-GEOMETRY-007
- ACT-GEOMETRY-047 and ACT-GEOMETRY-051: a non-finite length returns quiet NaN endpoints before the short-vector gate, and the documented `policy::is_zero` rule stays unchanged, matching `Point2D::normalized()`. EV:SOURCE nscad/src/geometry/Geometry.cpp:320-329 EV:SOURCE nscad/src/geometry/Point.cpp:23-32 EV:SOURCE LES-GEOMETRY-008
- The plan keeps one `- **Plan Status:**` line with `DRAFT`, lists `## Files Permitted to Edit in Phase 4`, and its evidence commands stay out of tree against the local twin.

## Verdicts and coverage

- Every `verdicts-v1.json` reason was checked against its own `file:line`; the `INCLUDED`, `DEFERRED`, `ALREADY_AUDITED`, `NOT_SAME_PATTERN`, `TEST_ONLY` and `TEST_FILE` rows are technically true for their lines, and each `DEFERRED` row names the future unit of its same-pattern copy. EV:SOURCE nscad/src/geometry/Entity.cpp:261 EV:SOURCE nscad/src/internal/loop_width.hpp:35 EV:SOURCE nscad/src/polygon/OffsetRingsCheck.cpp:87 EV:SOURCE nscad/src/polygon/PolygonOffset.cpp:254 EV:SOURCE nscad/src/text/Leader.cpp:34
- `query_index.py --symbol extend_segment` reports `callers=0`, and the call-site sweeps find only the eleven production caller files of `normalize_angle` that Q1 lists plus test-only callers of `clip_line_to_box` and `extend_segment`. EV:SOURCE nscad/include/nscad/geometry.hpp:511-513

## Additional Sweep Commands

ROUND1-SWEEP: `grep -rEn 'normalize_angle\s*\(' nscad/src nscad/include nscad/tests`
ROUND1-SWEEP: `grep -rEn 'clip_line_to_box|extend_segment' nscad/src nscad/include nscad/tests`
ROUND1-SWEEP: `grep -rEn '/ *(len|length|c|chord|dist)( |;|\))' nscad/src nscad/include`
ROUND1-SWEEP: `grep -rEn '\.length\(\)' nscad/src nscad/include`

- The widened divide-by-length sweep adds two sites that `verdicts-v1.json` does not list, and neither is a same-pattern copy: `chord_frame` divides by a chord that `bulge_arc` already gated to a finite value above `GEOMETRIC_EPS`, and `intersect_circle_circle` fails closed on its own non-finite output. EV:SOURCE nscad/src/geometry/Geometry.cpp:49-56 EV:SOURCE nscad/src/geometry/Geometry.cpp:386-393 EV:SOURCE nscad/src/geometry/Geometry.cpp:685-699

## Owner-approval exceptions

- None. No `### Q4.` section asks for a test that needs an API absent on the base commit.
