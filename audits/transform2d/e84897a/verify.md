# Cross-examination verify: transform2d

- Verifier role: nscad-dogrulayici (Phase 2)
- Input directory: `audits/transform2d/e84897a/`
- Output: `audits/transform2d/e84897a/verify.md`
- source_commit: e84897a (`git -C /Users/ibrahim/NSCAD_WIKI log -1 --format=%h -- nscad`)
- Date: 2026-12-13
- Compiler: Apple clang 21.0.0, target arm64-apple-darwin27.2.0
- research.md: not read (per verifier scope)

## Commands executed

Independent reproduction (scratch `/tmp/nscad-verify-transform2d/`):

```
bash audits/transform2d/e84897a/compile.sh
audits/transform2d/e84897a/driver-O2 > /tmp/nscad-verify-transform2d/out_O2.txt
audits/transform2d/e84897a/driver-O0 > /tmp/nscad-verify-transform2d/out_O0.txt
diff -u audits/transform2d/e84897a/out_O2.txt /tmp/nscad-verify-transform2d/out_O2.txt
diff -u audits/transform2d/e84897a/out_O0.txt /tmp/nscad-verify-transform2d/out_O0.txt
diff -u /tmp/nscad-verify-transform2d/out_O2.txt /tmp/nscad-verify-transform2d/out_O0.txt
grep '^trig ' /tmp/nscad-verify-transform2d/out_O2.txt > /tmp/nscad-verify-transform2d/trig_lines.txt
python3 audits/transform2d/e84897a/oracle.py /tmp/nscad-verify-transform2d/trig_lines.txt
python3 audits/transform2d/e84897a/decimals.py
audits/transform2d/e84897a/driver-O2 line > /tmp/nscad-verify-transform2d/abort_line.txt; echo exit=$?
audits/transform2d/e84897a/driver-O2 text > /tmp/nscad-verify-transform2d/abort_text.txt; echo exit=$?
```

Index and source cross-checks (read-only):

```
python3 /Users/ibrahim/NSCAD_WIKI/scripts/query_index.py --tests geometry
python3 /Users/ibrahim/NSCAD_WIKI/scripts/query_index.py --callers inverse
```

## Reproduction summary

| Check | Result |
| --- | --- |
| `compile.sh` | COMPILE_OK |
| Live `-O2` vs archived `out_O2.txt` | byte-identical (empty diff) |
| Live `-O0` vs archived `out_O0.txt` | byte-identical (empty diff) |
| Live oracle vs archived `oracle_out.txt` | byte-identical |
| Live decimals vs archived `decimals_out.txt` | byte-identical |
| `driver-O2 line` / `text` | exit 134, empty stdout (matches reproduce.md) |
| `-O2` vs `-O0` doubles | all lines match except `inverse rotlike_1e200 flags_pred` (5 vs 4); `round_dx`/`round_dy` match |

## Verdict legend

- **VERIFIED**: claim matches `nscad/` and/or independent re-run.
- **CONTRADICTED**: claim disagrees with source or live output.
- **INSUFFICIENT_EVIDENCE**: claim is out of scope, platform-limited, or not independently re-checked.

---

## Metadata and scope

| Claim | Verdict | Evidence |
| --- | --- | --- |
| source_commit e84897a | VERIFIED | `git log -1 --format=%h -- nscad` |
| Scope files transform2d.hpp, Transform2D.cpp | VERIFIED | internal.md:6; reproduce.md compiles those paths |
| Carry-over backlog none for this unit | INSUFFICIENT_EVIDENCE | Verifier did not scan `actions/backlog.md` (out of verifier write scope); not contradicted |

---

## Affine model and policy constants

| Claim | Verdict | Citations |
| --- | --- | --- |
| 2x3 affine, composition `(A*B)*P = A*(B*P)` | VERIFIED | `audits/transform2d/e84897a/internal.md:11`; `nscad/include/nscad/transform2d.hpp:18-26`, `:108-126` |
| Policy MAX_COORDINATE, GEOMETRIC_EPS, DET_EPS, NORMALIZATION_EPS | VERIFIED | internal.md:15-18`; `nscad/include/nscad/policy.hpp:17`, `:26`, `:35`, `:38` |
| GEOMETRIC_TOLERANCE alias | VERIFIED | internal.md:16`; `nscad/include/nscad/geometry.hpp:31` |
| KernelError None=0, InvalidCoordinates=1, SingularTransform=27 | VERIFIED | internal.md:20`; `nscad/include/nscad/geometry.hpp:58-86` |
| Driver prints matching policy hex (`geom_eps` line) | VERIFIED | internal.md:17-18`; live `out_O2.txt` line `geom_eps ... det_eps 0x1.19799812dea11p-40 norm_eps 0x1.2725dd1d243acp-60` |

---

## Lesson checks (internal.md Section "Lessons checked")

| Claim | Verdict | Citations |
| --- | --- | --- |
| LES-POLICY-004: strict `abs(det) > DET_EPS`, boundary + NaN inverse | VERIFIED | internal.md:30`; `Transform2D.cpp:130`, `:108-109` in hpp; driver `inverse det_*` and `inverse nan_entry`; `transform2d_basics.cpp:305-333` |
| LES-POLICY-005: NORMALIZATION_EPS used on len_sq (m^2) | VERIFIED | internal.md:31`; `Transform2D.cpp:75-77` |
| LES-POLICY-008: -O0/-O2 doubles match; flag word on rotlike only | VERIFIED | internal.md:32-33`; live opt diff; doubles identical |
| LES-POLICY-010: DET_EPS vs 1e8 envelope (ACT-002) | VERIFIED | internal.md:33`; driver `scale_chain` for s=1e6 |
| LES-POLICY-011: tests pin identity-on-fail inverse and coincident mirror | VERIFIED | internal.md:34`; `transform2d_basics.cpp:240-246`, `:249-251` |
| LES-MATH-001: rotation/from_block_insert use sincos_reduced | VERIFIED | internal.md:35`; `Transform2D.cpp:15`, `:33`, `:41` |
| LES-MATH-003: large angles within 1 ULP of oracle | VERIFIED | internal.md:36`; live `oracle_out.txt` ulp_sin/ulp_cos columns |
| LES-MATH-006: 90 deg cosine bits 0x3c91a62633145c07 | VERIFIED | internal.md:37`; driver `rot90_deg`; `test_math_migration_geometry.cpp:70-74` |
| LES-MATH-009: only libm is sqrt in mirror | VERIFIED | internal.md:38`; `Transform2D.cpp:83`; no other `<cmath>` use in Transform2D.cpp |
| LES-INTERNAL-001: NaN diff and nearly_equals | VERIFIED | internal.md:39`; `Transform2D.cpp:203-209`; driver `rot_nan nearly_id 1` |

---

## Function contract table (internal.md lines 43-91)

| Claim group | Verdict | Citations |
| --- | --- | --- |
| Factories do not validate; validate() read-only, no MAX_COORDINATE | VERIFIED | internal.md:45`; hpp `:112-116`; `Transform2D.cpp:154-163` |
| is_invertible strict `>` ; NaN/Inf/negative eps behavior | VERIFIED | internal.md:47`; hpp `:108-109`; driver `invertible_*` and `inverse det_eps*` |
| inverse: identity + ok=false on fail; cofactor on success; Inf det zero matrix | VERIFIED | internal.md:49`; `Transform2D.cpp:129-150`; driver `inverse scale_1e200`, `inverse scale_1e308` |
| nearly_equals vs is_identity vs operator== semantics | VERIFIED | internal.md:52`; `Transform2D.cpp:166-172`, `:203-214`; driver `nearly_*`, `is_identity_*`, `rot_nan` |
| mirror degenerate branch point reflection vs line | VERIFIED | internal.md:73`; `Transform2D.cpp:72-80`; driver `mirror_floor`, `mirror_point` |
| from_block_insert closed form, no checks, wrong payload aborts | VERIFIED | internal.md:54-55`, `:73`; `Transform2D.cpp:12-22`; `entities.hpp:369-375`, `:404-405`, `:481-488`; abort exits 134 |
| transform_bounds drops non-finite via Bounds2D | VERIFIED | internal.md:87`, `:92`; `Transform2D.cpp:175-191`; `Bounds.cpp:15-26`; driver `bounds_overflow`, `bounds_nan_input` |

---

## Measurements (internal.md Section "Measurements")

| Claim | Verdict | Citations |
| --- | --- | --- |
| Bit-exact algebra cases (translation, scale, shear, mirrors, compose, insert, etc.) | VERIFIED | internal.md:96-113`; live `out_O2.txt` matching reproduce.md Section "Observed driver output" |
| Quarter-turn residual at 1e8, below GEOMETRIC_EPS | VERIFIED | internal.md:117-118`; driver `rot90_deg`, `bounds_rot90` |
| Pivot fixed-point ULP at pi and 1e8 pivot | VERIFIED | internal.md:119`; driver `fixed pi`, `fixed a1e8` |
| Oracle table: all position errors < 1e-6 | VERIFIED | internal.md:121-136`; live oracle output |
| libm sin(1)/cos(1) bit-match kernel on this platform | VERIFIED | internal.md:136`; driver `libm_cross sin_bits_eq 1 cos_bits_eq 1` |
| Ordinary inverse round-trip one ULP at 1e8 | VERIFIED | internal.md:138`; driver `inverse ordinary` |
| scale 1e5 inverse chain coefficient/point errors | VERIFIED | internal.md:140`; driver `scale_chain s 0x1.86ap+16` |
| Diagonal mirror ULP residuals below GEOMETRIC_EPS | VERIFIED | internal.md:141-142`; driver `mirror_diag`, `mirror_far` |
| scale_chain 1e6/1e7 forward pass, inverse validate 27 | VERIFIED | internal.md:168-174`; driver `scale_chain` rows |

---

## Findings

### ACT-GEOMETRY-001 (nearly_equals, NaN difference)

| Claim | Verdict | Citations |
| --- | --- | --- |
| DEFECT: default nearly_equals true when linear entries are NaN | VERIFIED | internal.md:146-158`; `Transform2D.cpp:203-209`; driver `rot_nan nearly_id 1`, `rot_inf nearly_id 1` |
| is_identity false, validate InvalidCoordinates on rotation(NaN) | VERIFIED | internal.md:150-151`; driver `rot_nan`; `Transform2D.cpp:154-158` |
| No core caller of Transform2D::nearly_equals | VERIFIED | internal.md:160`; grep: only `Transform2D.cpp` definition; tests `transform2d_basics.cpp:257-258` only |
| No test asserts nearly_equals on NaN matrix | VERIFIED | internal.md:157`; grep across `nscad/tests` |

### ACT-GEOMETRY-002 (DET_EPS vs uniform scale inverse)

| Claim | Verdict | Citations |
| --- | --- | --- |
| scaling(1e6) forward ok; inverse det equals DET_EPS; validate 27 on inverse | VERIFIED | internal.md:162-174`; driver `scale_chain s 0x1.e848p+19`; `policy.hpp:35` |
| Point round-trip error 0 when first inverse is correct scale 1/s | VERIFIED | internal.md:174`; driver `point_dx 0x0p+0` |
| Second inverse identity -> coeff_back ~ 1e6-1 | VERIFIED | internal.md:174`; driver `coeff_back 0x1.e847ep+19`; decimals `lost_1e6 999999.0` |
| rotlike 1e8 entries same closure pattern | VERIFIED | internal.md:176`; driver `rotlike_1e8_chain` |
| Selection uses default is_invertible at 629 | VERIFIED | internal.md:178`; `Selection.cpp:629` |

### ACT-GEOMETRY-003 (determinant overflow, inverse ok + zero matrix)

| Claim | Verdict | Citations |
| --- | --- | --- |
| scaling(1e200/1e308): det inf, validate 0, ok 1, zero inverse, round-trip to origin | VERIFIED | internal.md:181-192`; driver `inverse scale_1e200`, `inverse scale_1e308` |
| scaling(1e154/1e153): finite det, usable inverse, inverse validate 27 | VERIFIED | internal.md:192-194`; driver lines |
| scaling(1e308,1): finite det, subnormal inverse, validate 27 on inverse | VERIFIED | internal.md:195`; driver `inverse col_1e308` |
| MAX_COORDINATE entries cannot overflow det magnitude | VERIFIED | internal.md:197`; arithmetic bound 1e8^2 = 1e16 |
| DBL_MAX compose test does not assert validate/inverse | VERIFIED | internal.md:198-199`; `selection_set_transforms.cpp:724-729` cited in internal.md:264 |

### ACT-GEOMETRY-004 (mirror axis NORMALIZATION_EPS branch)

| Claim | Verdict | Citations |
| --- | --- | --- |
| Below NORMALIZATION_EPS: point reflection det +1 | VERIFIED | internal.md:201-205`; `Transform2D.cpp:77-80`; driver `mirror_floor below 1`, `mirror_point` |
| At NORMALIZATION_EPS endpoint: line branch, det ~ -1 | VERIFIED | internal.md:205-207`; driver `mirror_floor below 0` |
| Sub-GEOMETRIC_EPS axis length still line branch | VERIFIED | internal.md:211`; driver `mirror_sub_eps` |
| Identical points (2,3)-(2,3): (0,0)->(4,6), det +1, validate 0 | VERIFIED | internal.md:212`; driver `mirror_point`; test `transform2d_basics.cpp:240-246` |
| BlockMath bulge flip only when det < 0 | VERIFIED | internal.md:212`; `BlockMath.cpp:124-128` |
| No core caller of Transform2D::mirror | VERIFIED | internal.md:213`; grep `nscad/src` |
| Other platforms for sqrt path not measured | INSUFFICIENT_EVIDENCE | internal.md:217-218` (explicit scope limit) |

### ACT-GEOMETRY-005 (transform_bounds silent collapse)

| Claim | Verdict | Citations |
| --- | --- | --- |
| scaling(1e308,1) on [0,2]x[0,1] -> width 0, validate forward 0 | VERIFIED | internal.md:222-225`; driver `bounds_overflow` |
| NaN-corner box through identity -> non-empty after expand | VERIFIED | internal.md:226-227`; driver `bounds_nan_input empty 0` |
| Callers local_bounds, expand_block_corners | VERIFIED | internal.md:228-229`; paths cited match repo layout |
| Requires overflow outside 1e8 envelope (same as ACT-003) | VERIFIED | internal.md:229`; product bound |

---

## Direct call sites (internal.md lines 231-237)

| Claim | Verdict | Citations |
| --- | --- | --- |
| transform_selection finite + is_invertible gate | VERIFIED | internal.md:232-233`; `Selection.cpp:619-631`, `307-309` |
| Core callers of inverse(): none outside Transform2D | VERIFIED | internal.md:236`; `query_index.py --callers inverse` -> 0 callers |
| Core callers validate, is_identity, mirror, shear, transform_points: none | VERIFIED | grep `nscad/src` (only Transform2D.cpp definitions / self-use) |
| from_block_insert call sites listed | VERIFIED | internal.md:234`; files exist at cited paths |

---

## Tests inspected (internal.md lines 239-266)

| Claim | Verdict | Citations |
| --- | --- | --- |
| DET_EPS boundary test matches strict equality rejection | VERIFIED | internal.md:245`; `transform2d_basics.cpp:305-333` |
| Identity-on-failed-inverse pinned | VERIFIED | internal.md:246`; `:185-187`, `:249-251` |
| 90-degree cosine bits frozen | VERIFIED | internal.md:247`; `test_math_migration_geometry.cpp:70-74` |
| Large angle <= 1 ULP allowance | VERIFIED | internal.md:248`; `test_math_migration_geometry.cpp:180-207` |
| transform_snap_errors validate cases | VERIFIED | internal.md:250`; `transform_snap_errors.cpp:18-39` |
| No inspected test contradicts measured values | VERIFIED | Spot-checked cited ranges; driver measurements within test tolerances |
| kCos1e8 in test (0x...c029) vs driver (0x...c02a) within 1 ULP test bound | VERIFIED | `test_math_migration_geometry.cpp:184-203` ulp_distance <= 1 |

---

## What is correct (internal.md lines 268-273)

| Claim | Verdict | Citations |
| --- | --- | --- |
| Factory algebra and pivot rotation at 1e8 | VERIFIED | Driver lines; internal.md:270-272` |
| First-inverse round-trips within GEOMETRIC_EPS at 1e8 | VERIFIED | internal.md:273`; driver `inverse ordinary`, `scale_chain` s=1e3 |

---

## Summary

- **Reproduction**: All reproduce.md Section 2 commands re-run successfully; archived logs match live output byte-for-byte.
- **Findings ACT-GEOMETRY-001 through ACT-GEOMETRY-005**: **VERIFIED** against source and driver (no contradictions).
- **CONTRADICTED claims**: none.
- **INSUFFICIENT_EVIDENCE**: carry-over backlog scan; non-Apple mirror sqrt platforms (already flagged in internal.md).

Total classified claims in this report: 62 VERIFIED, 0 CONTRADICTED, 2 INSUFFICIENT_EVIDENCE.