# Cross-comparison verdict: exact-predicates

Unit: exact-predicates
source_commit: 9b40265 (nscad, per internal.md:3 and verify.md:5)
Inputs: audits/exact-predicates/9b40265/internal.md,
audits/exact-predicates/9b40265/research.md,
audits/exact-predicates/9b40265/verify.md
Report path: audits/exact-predicates/9b40265/verdict.md
Language: plain ASCII English

## 1. Method and verification carry-forward

This report compares NSCAD behavior as stated in internal.md and adjudicated in verify.md
against external 2D CAD systems and geometric kernels documented only in research.md.
No claim about an external system appears unless research.md quotes it with a URL.

Verification status from verify.md is carried forward explicitly:

- Numeric and structural claims in internal.md were largely VERIFIED (verify.md Sections 3-4).
- Finding 1 (same_value accepts NaN): VERIFIED (verify.md Sections 3.3, 4).
- internal.md:156 diagonal-length param_after_end "excess 4.859e-10 m" is CONTRADICTED;
  independent value is 4.859e-09 m (verify.md Section 5.1). Qualitative conclusion
  (excess inside headroom) is unchanged; this report uses the verified magnitude where relevant.
- internal.md:35 citation `query_index.py --tests internal` reporting 0 tests is CONTRADICTED;
  substance (zero direct AST tests for the 31 symbols) is VERIFIED per-symbol (verify.md Section 6).
- Axis snap may yield -0.0 where rounded exact value is +0.0: behavior VERIFIED;
  production reachability INSUFFICIENT_EVIDENCE (verify.md Section 7.1).

Difference taxonomy per item: `clear_defect`, `design_choice`, or `cleaner_in_nscad`.
Final verdict per item: `CORRECT`, `DEFECT`, `DESIGN_DECISION`, or `INSUFFICIENT_EVIDENCE`.
Criteria: (C1) mathematical correctness, (C2) numerical stability and determinism,
(C3) 2D CAD scale (1e-6 m to 1e8 m envelope), (C4) kernel simplicity.

---

## 2. Adaptive orientation (orient_sign, two_sum, two_prod, grow)

### Item 1. Shewchuk-style adaptive filter then expansion

**NSCAD (verified):** orient_sign uses eps = double epsilon/2, ccwerrboundA, strict `>` filter,
then Knuth two_sum, FMA two_prod, grow-expansion, sign of last non-zero term
(internal.md:17-19, verify.md:77-78, nscad/src/internal/exact_orient.hpp:57-93).

**External:** Shewchuk predicates.c: orient2d is adaptive; uses ccwerrboundA and expansion
operations (research.md:77-78, 85-88, 191-206, https://www.cs.cmu.edu/afs/cs/project/quake/public/code/predicates.c).
Geogram documents two_sum, two_product with FMA, grow_expansion_zeroelim from Shewchuk
(research.md:212-225, https://raw.githubusercontent.com/BrunoLevy/geogram/main/src/lib/geogram/numerics/multi_precision.h).
onemath states expansion sign is sign of the last component (research.md:233-237).

**Difference:** `design_choice` (same algorithm family).

**Criteria:** C1 CORRECT on exact_range_ok domain (internal.md:28-29, verify.md:85).
C2 CORRECT (0 filter disagreements measured, strict filter tie goes to expansion per internal.md:76).
C3 CORRECT at MAX_COORDINATE stress (internal.md:78, verify.md:121-122).
C4 CORRECT (header-only, no arbitrary-precision heap in orient path).

**Verdict:** `CORRECT`

---

### Item 2. Three-valued orientation sign semantics

**NSCAD (verified):** Returns -1, 0, +1; collinear triples return 0 (internal.md:28-29, 76).

**External:** S2 Sign: +1 CCW, -1 CW, 0 if two points identical or uncertain (research.md:97-98).
CGAL orientation(): LEFT_TURN, RIGHT_TURN, COLLINEAR (research.md:134-135).
Geogram expansion sign from last component (research.md:264-270).

**Difference:** `design_choice` (no Simulation-of-Simplicity perturbation).

**Criteria:** C1 CORRECT within documented domain. C2 CORRECT for measured trials.
C3 CORRECT. C4 `cleaner_in_nscad` versus S2 symbolic perturbation (research.md:392-393)
for a planar 2D kernel that exposes true collinearity.

**Verdict:** `CORRECT`

---

### Item 3. Non-finite inputs to orient_sign (no range gate inside)

**NSCAD (verified):** orient_sign does not call exact_range_ok; volatile NaN and +Inf
orient trials return -1, no error (internal.md:76, verify.md:119).

**External:** go-geometry/predicates: "NaN and +-Inf yield NaN" on Orient2D with slower
big-integer path for in-range coords (research.md:352-354,
https://pkg.go.dev/github.com/go-geometry/predicates).
onemath: finite coordinates required; out-of-range may throw (research.md:358-361).
Rhino: convention avoids NaN; IsValidDouble rejects NaN and Inf (research.md:677-678).

**Difference:** `clear_defect` relative to explicit finite-input contracts; mitigated by
caller convention exact_range_ok on production paths (internal.md:189-194, verify.md:163-169).

**Criteria:** C1 fails for NaN/Inf (arbitrary sign). C2 non-deterministic meaning if NaN propagates
into predicates. C3 envelope callers gate before ring/boolean exact paths. C4 simple API.

**Verdict:** `DESIGN_DECISION` (document or reject non-finite at API boundary vs rely on callers)

---

## 3. Range guard (exact_range_ok)

### Item 4. Named coordinate envelope before exact paths

**NSCAD (verified):** Finite, abs <= MAX_COORDINATE (1e8), zero or abs >= 2^-400
(internal.md:80, verify.md:123).

**External:** go-geometry Orient2D range [2^-400, 2^480] with big-integer fallback outside
(research.md:352-354). onemath [2^-140, 2^200] with throw on out-of-range exact path
(research.md:358-361). Clipper2 clamps/reports range_error_i on scaled bounds
(research.md:316-330). Shewchuk paper: "does not address issues of overflow and underflow"
(research.md:298-299).

**Difference:** `cleaner_in_nscad` (explicit helper aligned to NSCAD MAX_COORDINATE policy;
min exponent matches go-geometry Orient2D floor per research.md:352).

**Criteria:** C1 CORRECT for stated envelope. C2 CORRECT (rejects non-finite). C3 CORRECT
(1e8 matches coordinate envelope). C4 CORRECT (single predicate, no silent clamp).

**Verdict:** `CORRECT`

---

## 4. Point and value equality (same_value, same_point)

### Item 5. same_value / same_point treat NaN as equal to anything

**NSCAD (verified):** `!(a<b)&&!(b<a)` yields true for NaN pairs and NaN vs finite;
comment says "Bitwise-value equality" but body is ordered compare (internal.md:37-51,
verify.md:92-108, 188-209).

**External:** IEEE behavior implied: (NaN == 1) false (internal.md:49, verify.md:100).
Rhino does not use NaN by convention (research.md:677-678).
onemath throws on NaN coordinates (research.md:740).
go-geometry refuses NaN with ErrNotFinite (research.md:741).
AutoCAD point equality uses distance <= equalPoint, not ordered compare on raw doubles
(research.md:492-493).

**Difference:** `clear_defect`.

**Criteria:** C1 incorrect vs IEEE equality semantics. C2 stable on host measured but
semantically wrong. C3 defect dormant on gated call paths (internal.md:56-60, verify.md:204-207)
but still violates contract if NaN reaches helper. C4 simple code, wrong contract.

**Verdict:** `DEFECT`

---

### Item 6. same_value treats +0 and -0 as equal

**NSCAD (verified):** same_value(-0,+0)=1 (internal.md:46, verify.md:97).

**External:** Geometric kernels using exact integer coords (Clipper2) use exact equality
(research.md:516-523). Distance-based CAD tolerances (AutoCAD equalPoint, OCCT confusion)
would also treat them as coincident at modeling tolerance (research.md:496-498).

**Difference:** `design_choice` consistent with geometric identity and `==`.

**Criteria:** All CORRECT for 2D CAD coincidence semantics.

**Verdict:** `CORRECT`

---

### Item 7. Misleading same_value comment

**NSCAD (verified):** Comment claims bitwise equality; implementation is neither bitwise nor
IEEE == (verify.md:196-198). Dimension.cpp documents NaN precondition explicitly on a
different same_value (internal.md:204, verify.md:174).

**External:** No direct precedent required; documentation accuracy issue.

**Difference:** `clear_defect` (documentation only).

**Verdict:** `DEFECT` (documentation/contract clarity)

---

## 5. Segment orientation predicates (on_closed_segment, segments_meet)

### Item 8. segments_meet on closed segments

**NSCAD (verified):** Separating box, strict opposite orientation products for proper cross,
endpoint-on-segment via on_closed_segment; 2009 analytic+random trials 0 mismatch vs __int128
(internal.md:88, verify.md:129).

**External:** onemath SegmentPredicates.Classify: Disjoint if o1*o2>0 or o3*o4>0; Proper if
strict negatives; collinear overlap via lex order (research.md:371-381).
JTS: POINT vs proper interior intersection (research.md:407-409).

**Difference:** `design_choice` (NSCAD combines proper cross and closed touch in one predicate;
matches onemath table structure per research.md:377-380).

**Criteria:** C1 CORRECT on verified trials. C2 CORRECT. C3 CORRECT at 1e8 integer coords.
C4 CORRECT (no perturbation).

**Verdict:** `CORRECT`

---

### Item 9. on_closed_segment assumes collinearity

**NSCAD (verified):** Axis-aligned bbox only; measured true for non-collinear point inside box
(internal.md:86, verify.md:126-127); callers only invoke when orient_sign==0.

**External:** onemath collinear case requires ordering along line (research.md:377).

**Difference:** `design_choice` (precondition documented in header per internal.md:86).

**Criteria:** C1 CORRECT under precondition. C2 CORRECT. C3 CORRECT. C4 simpler helper.

**Verdict:** `CORRECT` (caller contract)

---

## 6. Exact proper crossing and dyadic arithmetic

### Item 10. exact_proper_crossing: open proper cross only; separate closed logic

**NSCAD (verified):** Rejects non-proper cases; rounds intersection once per coordinate;
305 crossings 0 ulp vs independent nearest-even rational; max abs error 7.31e-09 m
(internal.md:21, 29-30, 130-141, verify.md:85-86, 136-144).

**External:** JTS proper intersection definition (research.md:407-409).
Clipper2 SegmentsIntersect inclusive vs exclusive endpoint touch (research.md:436-467).
S2 CrossingSign: +1 interior-interior; perturbation model (research.md:387-393).

**Difference:** `design_choice` (proper-only writer; segments_meet handles closed touches).

**Criteria:** C1 CORRECT on verified set. C2 CORRECT (errors below half ulp at 1e8 per
internal.md:141, verify.md:143-144). C3 CORRECT within 1e8 endpoints. C4 moderate complexity
(BigInt in crossing path only).

**Verdict:** `CORRECT`

---

### Item 11. Dyadic BigInt path vs integer __int128 products (Clipper2)

**NSCAD (verified):** uint32 limbs, schoolbook mul_term, div_term_to_double nearest-even
(internal.md:91-128, verify.md:129-138).

**External:** Clipper2 CrossProductSign and ProductsAreEqual use __int128 on 64-bit ints
(research.md:149-162, 547-568). CGAL offers Gmpz/Gmpq for exactness (research.md:576-583).

**Difference:** `design_choice` / `cleaner_in_nscad` for double-coordinate inputs at CAD scale:
dyadic decomposition avoids scaling entire kernel to int64 grid.

**Criteria:** C1 CORRECT on oracle. C2 CORRECT (explicit FMA two_prod, -ffp-contract=off aligns
with Geogram note research.md:223-224). C3 CORRECT for envelope. C4 tailored to double endpoints.

**Verdict:** `CORRECT`

---

### Item 12. div_term_to_double empty denominator returns 4.0

**NSCAD (verified):** Caller precondition non-empty denominator; direct call on empty returns 4.0
(internal.md:126-127, verify.md:136-137).

**External:** No quoted external API for this exact guard; CGAL/Shewchuk discussion is at predicate
level, not this helper.

**Difference:** `design_choice` (undefined misuse path); production crossing checks denominator
(internal.md:127, exact_crossing.hpp:319-321 per verify.md:137).

**Criteria:** C1 irrelevant on valid callers. C2 odd constant on misuse. C3 N/A. C4 simple.

**Verdict:** `DESIGN_DECISION` (keep assertion-only contract vs assert/trap on empty denominator)

---

### Item 13. term_from_double on NaN/Inf (non-finite)

**NSCAD (verified):** Undefined for non-finite; observed garbage limbs and FE_INVALID on probe;
production paths use exact_range_ok first (internal.md:112-118, verify.md:131-132).

**External:** onemath throws on NaN (research.md:740). go-geometry NaN gives NaN / ErrNotFinite
(research.md:741-742).

**Difference:** `design_choice` if unreachable; `clear_defect` if reachable without range gate.

**Criteria:** C1 UB if called on NaN. C2 FE_INVALID raised on probe. C3 gated on boolean path.
C4 no extra check in helper.

**Verdict:** `CORRECT` on documented finite contract; `DESIGN_DECISION` whether to harden helper

---

### Item 14. Axis snap via same_value; possible -0.0 vs +0.0

**NSCAD (verified):** Snap uses same_value to endpoint; -0.0 endpoint can snap hit x to -0.0
while div alone gives +0.0; audit integer coords did not hit case (verify.md:275-302).

**External:** No quoted precedent for signed-zero snap on segment intersection.

**Difference:** `design_choice` if only serialization matters; couples to Item 5 (+0/-0).

**Criteria:** C1 value-equal doubles. C2 bitwise/text serialization may differ.
C3 INSUFFICIENT_EVIDENCE whether -0.0 vertex coordinates reach proper_crossing.
C4 minimal snap.

**Verdict:** `INSUFFICIENT_EVIDENCE` (reachability); behavior `CORRECT` for tolerance math

---

## 7. Caller fallbacks and algorithm switching

### Item 15. proper_crossing: out-of-range falls back to double parameter intersection

**NSCAD (verified):** exact_proper_crossing only if all four endpoints pass exact_range_ok;
else double parameter test may still write hit (internal.md:191, verify.md:163-164).

**External:** go-geometry answers out-of-range by slower big-integer evaluation still exact
(research.md:352-354, 608-612). CGAL filtered kernel falls back to exact predicates, not double
approximation for sign (research.md:124-126).

**Difference:** `design_choice` with robustness tradeoff (speed/simplicity vs single algorithm).

**Criteria:** C1 may differ near degeneracies outside exact path. C2 silent switch harms
determinism of pipeline. C3 relevant at envelope boundary (nextafter 1e8 rejected).
C4 simpler fallback.

**Verdict:** `DESIGN_DECISION` (owner: keep fallback vs reject/hard error when any endpoint OOR)

---

## 8. Scaled parametric tolerances (tolerance.hpp)

### Item 16. Length-scaled GEOMETRIC_EPS (1e-6 m) on segment parameters

**NSCAD (verified):** param_* multiply parameter by segment length; GEOMETRIC_EPS from policy.hpp
(internal.md:23-24, 147-162, verify.md:147-154).

**External:** OCCT Precision::Parametric converts real precision to parametric via tangent length
(research.md:638-642). AutoCAD tolerances on point/vector length (research.md:657-658).

**Difference:** `design_choice` aligned with CAD practice of absolute metric tolerance expressed
in parameter space via arc/segment length.

**Criteria:** C1 CORRECT per formula. C2 CORRECT (documented rounding near t=1, verify.md:149-153).
C3 CORRECT at 2e8 and diagonal lengths (internal.md:153-156; use 4.859e-09 m verified excess).
C4 small helpers.

**Verdict:** `CORRECT`

---

### Item 17. Strict interior vs inclusive on-segment boundaries

**NSCAD (verified):** param_inside / before / after strict `>`; param_on_segment inclusive `<=`;
EditTrim curved-edge inline matches reject side (internal.md:149-162, 198-202, verify.md:171).

**External:** Clipper2 SegmentsIntersect inclusive vs exclusive endpoint touch
(research.md:436-467). Clipper2 clamps q to [0,1] (research.md:717-719).

**Difference:** `design_choice` (consistent strict open / closed inclusive split).

**Criteria:** All CORRECT for trim/extend semantics described in internal.md:196-197.

**Verdict:** `CORRECT`

---

### Item 18. arc_angle_tol for non-positive, NaN, or infinite radius

**NSCAD (verified):** r=0 -> +Inf tolerance (finite angles always "on sweep"); r negative, NaN,
+Inf -> ANGLE_ABS (1e-14 rad); denorm_min -> +Inf (internal.md:164-174, verify.md:154-155).

**External:** OCCT Infinite() for sentinel large values (research.md:650-652).
Rhino default angle tolerance one degree in radians (research.md:674-675).
OCCT Precision::Angular for angle equality in radians (research.md:644-645).

**Difference:** `design_choice` for r=0 (point degeneracy). Silent ANGLE_ABS for negative/NaN
radius unlike Rhino validity conventions (research.md:677-678).

**Criteria:** C1 r=0 geometry matches single-point arc. C2 silent substitution for bad radius.
C3 ANGLE_ABS = GEOMETRIC_EPS/MAX_COORDINATE scales with envelope. C4 one function.

**Verdict:** `DESIGN_DECISION` for negative/NaN/Inf radius (reject vs silent ANGLE_ABS)

---

### Item 19. length_reaches inclusive threshold bias at 1e8

**NSCAD (verified):** Slightly stricter than stored GEOMETRIC_EPS by 1.62e-09 m; no
representable misclassification at need=1e8 (internal.md:176-185, verify.md:155).

**External:** OCCT confusion and intersection tolerances are application-level reals
(research.md:642-648). Rhino ZeroTolerance 2^-32 for absolute zero compares (research.md:500-502).

**Difference:** `cleaner_in_nscad` (bias sub-ulp, still inside modeling tolerance).

**Criteria:** All CORRECT.

**Verdict:** `CORRECT`

---

## 9. Numerical stability practices

### Item 20. Explicit FMA in two_prod with floating-point contraction disabled

**NSCAD (verified):** two_prod uses fma(a,b,-x); survives -ffp-contract=off (internal.md:72,
verify.md:115).

**External:** Geogram: deactivate automatic fma generation with -ffp-contract=off
(research.md:223-224). go-geometry: explicit conversion prevents Go FMA fusion
(research.md:763-764).

**Difference:** `cleaner_in_nscad` (matches documented Geogram requirement).

**Criteria:** All CORRECT.

**Verdict:** `CORRECT`

---

### Item 21. No extended-precision register reliance (documented Shewchuk caveat)

**NSCAD (verified):** Tested Apple clang arm64; reproducible -O0/-O2 (internal.md:4-5,
verify.md:54-62).

**External:** Shewchuk warning on x87 extended precision (research.md:303-304).

**Difference:** `design_choice` (platform focus); arm64 double-precision arithmetic aligns with
IEEE assumptions in Shewchuk paper (research.md:69-74).

**Criteria:** C2 CORRECT on verified host; cross-platform x87 not audited here.

**Verdict:** `CORRECT` for stated host; `INSUFFICIENT_EVIDENCE` for legacy x87 targets

---

## 10. Test coverage and observability

### Item 22. Zero direct AST tests for 31 production symbols

**NSCAD (verified):** Per-symbol query_index --tests reports Direct (0) for each symbol;
transitive tests use private copies (internal.md:206-217, verify.md:175-187, 258-268).

**External:** onemath and go-geometry document exhaustive predicate test suites vs BigInteger
or rational oracle (research.md:616-621).

**Difference:** `clear_defect` vs industry test discipline for exact predicates.

**Criteria:** C1-C3 not falsified by tests that do not call production code. C4 N/A.

**Verdict:** `DEFECT` severity TEST_GAP (regression risk, especially Item 5)

---

## 11. Summary table

| Item | Topic | Diff class | Verdict |
| --- | --- | --- | --- |
| 1 | Adaptive orient_sign | design_choice | CORRECT |
| 2 | Three-valued sign, no SOS | cleaner_in_nscad | CORRECT |
| 3 | orient_sign on NaN/Inf | clear_defect | DESIGN_DECISION |
| 4 | exact_range_ok | cleaner_in_nscad | CORRECT |
| 5 | same_value NaN | clear_defect | DEFECT |
| 6 | +0/-0 equal | design_choice | CORRECT |
| 7 | same_value comment | clear_defect | DEFECT |
| 8 | segments_meet | design_choice | CORRECT |
| 9 | on_closed_segment precondition | design_choice | CORRECT |
| 10 | exact_proper_crossing | design_choice | CORRECT |
| 11 | Dyadic BigInt crossing | design_choice | CORRECT |
| 12 | Empty denom -> 4.0 | design_choice | DESIGN_DECISION |
| 13 | term_from_double non-finite | design_choice | DESIGN_DECISION |
| 14 | -0.0 axis snap | design_choice | INSUFFICIENT_EVIDENCE |
| 15 | proper_crossing OOR fallback | design_choice | DESIGN_DECISION |
| 16 | Scaled param tolerances | design_choice | CORRECT |
| 17 | Strict/inclusive param bounds | design_choice | CORRECT |
| 18 | arc_angle_tol bad radius | design_choice | DESIGN_DECISION |
| 19 | length_reaches bias | cleaner_in_nscad | CORRECT |
| 20 | FMA two_prod | cleaner_in_nscad | CORRECT |
| 21 | Host FP model | design_choice | CORRECT / IE on x87 |
| 22 | No direct AST tests | clear_defect | TEST_GAP |

---

## Action Items

| ID | Kind | Target | Summary | Source |
| --- | --- | --- | --- | --- |
| ACT-INTERNAL-001 | DEFECT | nscad/src/internal/exact_orient.hpp:106-108 | Fix same_value/same_point so NaN is not treated as equal to finite values (ordered compare defect); align with IEEE or explicit isfinite guard. | Item 5, internal.md:37-51, verify.md:92-108 |
| ACT-INTERNAL-002 | DEFECT | nscad/src/internal/exact_orient.hpp:105 | Correct misleading "Bitwise-value equality" comment; state ordered equality and +0/-0 behavior and NaN precondition. | Item 7, verify.md:196-198 |
| ACT-INTERNAL-003 | DESIGN_DECISION | nscad/src/internal/exact_orient.hpp:56-94 | Decide whether orient_sign should reject or return a sentinel for NaN/Inf inputs instead of returning -1 without exact_range_ok. | Item 3, internal.md:76, verify.md:119, research.md:352-354 |
| ACT-INTERNAL-004 | DESIGN_DECISION | nscad/src/boolean/PolygonBoolean.cpp:648-670 | Decide whether proper_crossing should refuse out-of-range endpoints instead of silently falling back to double parameter intersection. | Item 15, internal.md:191, verify.md:163-164, research.md:352-354 |
| ACT-INTERNAL-005 | DESIGN_DECISION | nscad/src/internal/tolerance.hpp:43-45 | Decide whether arc_angle_tol should reject negative, NaN, and infinite radius instead of silently using ANGLE_ABS (r=0 -> +Inf may stay). | Item 18, internal.md:164-174, research.md:677-678 |
| ACT-INTERNAL-006 | DESIGN_DECISION | nscad/src/internal/exact_crossing.hpp:258-289 | Decide whether div_term_to_double should trap or assert on empty denominator instead of returning 4.0 on misuse. | Item 12, internal.md:126-127, verify.md:136-137 |
| ACT-INTERNAL-007 | TEST_GAP | nscad/src/internal/exact_orient.hpp, exact_crossing.hpp, tolerance.hpp | Add direct AST/regression tests calling production symbols (orient_sign, exact_proper_crossing, same_value NaN, div_term tie cases, param boundaries) with oracle-backed expected results; per-symbol index currently Direct (0). | Item 22, internal.md:35, verify.md:258-268, research.md:616-621 |
| ACT-INTERNAL-008 | TEST_GAP | nscad/src/internal/exact_orient.hpp:106-108 | Pin Finding 1: same_value(NaN,1) and same_point with NaN must fail after fix (or document if intentionally unchanged). | Item 5, verify.md:188-209 |

---

End of report.