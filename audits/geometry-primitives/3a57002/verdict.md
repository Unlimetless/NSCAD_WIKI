# Cross-comparator verdict: geometry-primitives (source_commit 3a57002)

Role: Phase 2 cross-comparison of verified NSCAD Point2D, Bounds2D, ResolveBudget,
and in-unit helpers against external 2D CAD systems and geometric kernels documented
in research.md.
Inputs: audits/geometry-primitives/3a57002/internal.md,
audits/geometry-primitives/3a57002/verify.md,
audits/geometry-primitives/3a57002/research.md.
Comparator wrote only this file under audits/geometry-primitives/3a57002/.
NSCAD_WIKI and nscad/ were not modified.

## Verification carry-forward

From verify.md (independent reproduction of internal.md):

- 132 classified verifier claims are VERIFIED, including findings GP-1 through GP-4,
  GP-C1, GP-N1, GP-D1, and GP-D2 (verify.md:569-585).
- CONTRADICTED (5): internal.md:39 (operator+= has production callers),
  :43 (default Polygon2D() is implicitly noexcept),
  :97 (intersects fail-open generalization for "any NaN corner"),
  :179/:279 (both-components square-overflow threshold scan granularity),
  :183/:191 (tiny-divisor row uses point (1,-2) not (-3,4)).
  None overturns a defect finding; scope and wording corrections only
  (verify.md:577-580, sections 9.1-9.5).
- INSUFFICIENT_EVIDENCE (4): non-Apple-clang libm/flags, BulgeArc comment,
  full sweep of all operator/ call sites for non-finite divisors, out-of-unit
  Geometry:: and Polygon2D methods (verify.md:533-541). Do not treat those as
  established facts beyond the stated limits.
- verify.md did not read research.md (verify.md:9); external claims below come
  only from research.md URLs quoted there.

Difference taxonomy per item: `clear_defect`, `design_choice`, `cleaner_in_nscad`.
Final verdict per item: `CORRECT`, `DEFECT`, `DESIGN_DECISION`,
`INSUFFICIENT_EVIDENCE`.
Criteria: (C1) mathematical correctness, (C2) numerical stability and
determinism, (C3) 2D CAD scale 1e-6 m to 1e8 m coordinate envelope, (C4) kernel
simplicity.

---

## Item 1 -- Point2D component arithmetic (+, -, unary -, scalar *)

**NSCAD (verified):** Plain IEEE 754 on components; no NaN/Inf rejection; overflow
to Inf (internal.md:49-53, verify.md:111-113).

**External (research.md):** Clipper2 Point<T> uses the same component-wise add,
sub, and negate (research.md:64-76,
https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h).

**Difference:** `cleaner_in_nscad` -- matches permissive kernel style; callers
remain responsible for finiteness upstream.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Pass for finite IEEE semantics | Deterministic per platform | Pass within envelope | Minimal wrappers |

**Verdict:** CORRECT

**Sources:** internal.md:49-53; verify.md:111-113; research.md:64-76.

---

## Item 2 -- Point2D::operator/ versus operator/= on non-finite divisors (GP-1)

**NSCAD (verified):** operator/ returns {+0,+0} for +0, -0, NaN, and +/-Inf
divisors (geometry.hpp:302-309). operator/= guards only FP_ZERO; NaN and Inf
divisors fall through to IEEE division with differing results and flags
(geometry.hpp:313-319, internal.md:257-261, verify.md:262-280).

**External (research.md):** Clipper2 exposes component arithmetic but no
documented non-finite divisor guard on Point division (research.md:64-76, same
clipper.core.h URL). Apache Commons Geometry classifies non-finite vectors
explicitly (isNaN, isInfinite) and rejects them from normalization and angle
(research.md:1575-1620,
https://raw.githubusercontent.com/apache/commons-geometry/master/commons-geometry-euclidean/src/main/java/org/apache/commons/geometry/euclidean/twod/Vector2D.java).
Industry practice favors consistent operator pairs, not two different contracts
on the same type.

**Difference:** `clear_defect` -- sibling operators disagree while comments
acknowledge the split (internal.md:301, geometry.hpp:301, :314-317). Latent
(no callers of operator/=, verify.md:277-278) but breaks API coherence and
LES-POLICY-004.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Fail on consistency | Mixed determinism under non-finite divisors | No envelope impact for sane inputs | Two code paths for one operation |

**Verdict:** DEFECT

**Sources:** internal.md:257-261; verify.md:262-280; research.md:64-76,1575-1620.

---

## Item 3 -- operator/ by zero returns {0,0} (intentional contract)

**NSCAD (verified):** Finite bad divisor only; source preserved; test-pinned at
geometry_primitives.cpp:125-127 (internal.md:51,305, verify.md:273-274).

**External (research.md):** Flatten.js normalize throws on zero length
(research.md:527-538, flatten-js vector.js). Commons Geometry throws on zero,
NaN, or infinite norm (research.md:500-518,
https://raw.githubusercontent.com/apache/commons-geometry/master/commons-geometry-core/src/main/java/org/apache/commons/geometry/core/Vector.java).

**Difference:** `design_choice` -- NSCAD uses a finite sentinel instead of
exceptions (noexcept kernel). Not a defect; only operator/= disagreement (Item 2)
is filed.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Defined contract | Stable for CAD paths | Pass | Matches LES-INTERNAL-002 |

**Verdict:** CORRECT

**Sources:** internal.md:51,305; verify.md:273-274,549; research.md:500-538.

---

## Item 4 -- exact_equal (component ==)

**NSCAD (verified):** Bitwise ==; +0 equals -0; NaN != NaN; not an equivalence on
all doubles (internal.md:63, verify.md:117).

**External (research.md):** Clipper2 operator== is coordinate-wise == with no
tolerance (research.md:48-58, clipper.core.h). Commons Geometry strict bounds
comparisons: equal only if they match exactly (research.md:214-218,647-650,
AbstractBounds.java).

**Difference:** `cleaner_in_nscad` -- explicit name documents non-equivalence
on NaN (LES-INTERNAL-001).

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Pass for defined domain | Exact | Pass | Clear split from nearly_equals |

**Verdict:** CORRECT

**Sources:** internal.md:63; verify.md:117; research.md:48-58,647-650.

---

## Item 5 -- Point2D::nearly_equals tolerance and non-finite tol (GP-2)

**NSCAD (verified):** L-infinity inclusive at finite tol; negative/NaN tol false;
+Inf tol makes distant finite points "nearly equal"; +Inf point does not nearly
equal itself (Inf-Inf); Transform2D::nearly_equals rejects non-finite epsilon
(internal.md:263-267, verify.md:283-303). Identical infinite points can raise
FE_INVALID (verify.md:506-518, CONTRADICTED not applicable -- additive).

**External (research.md):** Commons Geometry eq(vec, precision) uses a precision
context object, not a raw scalar that can be +Inf (research.md:408-418,412-417,
Vector2D.java). Flatten.js EQ uses fixed DP_TOL = 1e-6 (research.md:424-444,
utils.js). ezdxf isclose uses rel_tol and abs_tol defaults 1e-9 / 1e-12
(research.md:467-468, _vector.py). No surveyed library documents +Inf tolerance
making unrelated finite points equal.

**Difference:** `clear_defect` -- predicate is not geometric; inconsistent with
Transform2D in the same kernel (verify.md:302-303, LES-GEOMETRY-003).

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Fails for +Inf tol | Inf-Inf invalid operation | Finite default tol OK at 1e-6 | One-line guard missing |

**Verdict:** DEFECT

**Sources:** internal.md:263-267; verify.md:283-303,506-518; research.md:408-468.

---

## Item 6 -- L-infinity nearly_equals versus Euclidean normalized threshold (GP-C1)

**NSCAD (verified):** (GEOMETRIC_EPS, GEOMETRIC_EPS) nearly equals origin but does
not normalize to zero; axis-aligned GEOMETRIC_EPS does both; test-pinned
(internal.md:283-285, verify.md:354-357).

**External (research.md):** Flatten.js EQ_0 tests |x| < DP_TOL (research.md:458-460).
Commons normalize throws when norm is zero, NaN, or infinite -- separate from
per-axis closeness (research.md:500-518). ezdxf isclose is per-axis like NSCAD
nearly_equals (research.md:119-134).

**Difference:** `design_choice` -- documented dual predicate; callers must not
mix axis tolerance with Euclidean length for "zero direction."

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Pass if predicates used consistently | Deterministic | Within 1e-6 m contract | Two explicit rules |

**Verdict:** CORRECT

**Sources:** internal.md:283-285; verify.md:354-357; research.md:119-134,458-518.

---

## Item 7 -- Point2D::normalized (short vector and envelope)

**NSCAD (verified):** Inclusive policy::is_zero(length) returns {+0,+0}; else
divide; NaN/Inf components propagate; inside MAX_COORDINATE envelope behavior
measured (internal.md:67, verify.md:121).

**External (research.md):** Commons normalize / normalizeOrNull return null or
throw when norm is zero, NaN, or infinite (research.md:500-518, Vector.java).
Flatten.js throws ZERO_DIVISION on zero length (research.md:533-537).
ezdxf normalize scales by magnitude (research.md:548-550).

**Difference:** `design_choice` for short vectors -- sentinel {0,0} fits a
noexcept kernel (LES-INTERNAL-002). External libraries prefer throw/null.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Pass in envelope | cr<=1 ulp at 1e8 scale | Pass | Simpler than exceptions |

**Verdict:** CORRECT (in-envelope)

**Sources:** internal.md:67,303-304; verify.md:121,344-347; research.md:500-550.

---

## Item 8 -- normalized() after length_sq overflow (GP-4)

**NSCAD (verified):** For huge finite |component| (square overflows), length is
+Inf, is_zero(+Inf) is false, x/Inf yields {+0,+0} -- same bits as "too short"
sentinel (internal.md:277-281, verify.md:329-352). Unreachable for coordinate
differences inside MAX_COORDINATE 1e8 per audited callers (verify.md:344-349).

**External (research.md):** Commons and Flatten reject NaN/Inf norm before divide
(research.md:500-518,533-537). Clipper2 documents ProductsAreEqual for very
large coordinates instead of naive cross products (research.md:1667-1674,
clipper.core.h) -- awareness of overflow, not {0,0} conflation.

**Difference:** `clear_defect` outside envelope; `design_choice` to accept as
latent inside envelope only. Owner should decide: guard overflow, distinct
sentinel, or documented unreachable.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Wrong class of vector | Collapses distinct inputs | No fire at 1e8 | Single branch |

**Verdict:** DEFECT (technical); downgrade to DESIGN_DECISION for fix priority
because envelope-bound callers use differences (internal.md:281, verify.md:344-349).

**Sources:** internal.md:277-281; verify.md:329-352; research.md:1667-1674,500-537.

---

## Item 9 -- length, length_sq, distance_to, distance_to_sq, dot, cross

**NSCAD (verified):** IEEE formulas; sqrt from libm; sub-1 um errors at envelope
(internal.md:59-73,307-311, verify.md:115-124,170-181).

**External (research.md):** Clipper2 DotProduct/CrossProduct with double accumulation
(research.md:697-703,777-782). Commons norm, normSq, dot, distanceSq
(research.md:568-577,855-869,721-727). Flatten length = sqrt(dot(self))
(research.md:878-885). Boost documents dot_product and distance algorithms
(research.md:764-767,630-632).

**Difference:** `cleaner_in_nscad` -- standard kernel primitives; LES-MATH-009
listing only.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Pass | O0/O2 identical (verify.md:87-88) | Measured errors below 1e-6 m | Direct |

**Verdict:** CORRECT

**Sources:** internal.md:59-73,333-337; verify.md:115-124,170-211; research.md:630-885.

---

## Item 10 -- perpendicular {-y, x}

**NSCAD (verified):** Bit-exact swap; no normalization (internal.md:69, verify.md:122).

**External (research.md):** Commons Vector2D::orthogonal rotates pi/2 and normalizes
to unit vector (research.md:920-933, Vector2D.java). Flatten rotate90CCW (research.md:941-946).
Clipper2 PerpendicDistFromLineSqrd handles degenerate segment (research.md:956-969).

**Difference:** `design_choice` -- NSCAD returns raw perpendicular; callers
normalize when needed. Correct for a lightweight Point2D.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Pass | Exact on finite tests | Pass at 1e8 | Simpler type |

**Verdict:** CORRECT

**Sources:** internal.md:69; verify.md:122; research.md:920-969.

---

## Item 11 -- Bounds2D constructor and expand(Point) on non-finite input

**NSCAD (verified):** Two-point ctor forces empty {0,0} if any corner non-finite;
expand(Point) ignores non-finite points; comment: NaN box must not intersect
everything on those paths (internal.md:79,89,308, verify.md:128-133).

**External (research.md):** Clipper2 invalid Rect uses extreme sentinels;
IsValid() separate from emptiness (research.md:164-205, clipper.core.h). JTS
null envelope distinct from numeric extents (research.md:282-287, Envelope javadoc).
ezdxf uses inf until has_data (research.md:259-277, bbox.py).

**Difference:** `cleaner_in_nscad` -- ctor fail-safe matches tests
(bounds_non_finite.cpp, verify.md:323-326).

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Pass | Deterministic | Pass | Small explicit checks |

**Verdict:** CORRECT

**Sources:** internal.md:79,89,308; verify.md:128-133,323-326; research.md:164-287.

---

## Item 12 -- Bounds2D::contains / intersects with GEOMETRIC_TOLERANCE

**NSCAD (verified):** Inclusive contains expanded by linear 1e-6; intersects false
only on strict separation beyond tol; at +/-1e8 edge error <= 5.83e-9 m
(internal.md:93-97,307, verify.md:135-137,551).

**External (research.md):** Commons strict contains plus optional
contains(pt, precision) for float error (research.md:214-241, AbstractBounds.java).
Clipper2 Rect Contains point uses strict inequalities on edges (research.md:1087-1091).
Qt contains point on edge returns true (research.md:1124-1127, qrectf.html).
Flatten box contains uses inclusive >= <= (research.md:1110-1113).

**Difference:** `design_choice` -- fixed 1e-6 linear padding matches NSCAD policy;
similar in spirit to Commons precision overload but not identical to strict-only.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Pass | Deterministic | LES-POLICY-010 verified | One constant |

**Verdict:** CORRECT

**Sources:** internal.md:93-97,307; verify.md:135-137,391; research.md:214-241,1087-1127.

---

## Item 13 -- Non-empty fully NaN Bounds2D and intersects fail-open (GP-3)

**NSCAD (verified):** Public fields allow empty=false with NaN corners;
intersects returns true versus every finite box when all four compared coordinates
are NaN; contains stays false; expand(Bounds) copies without finiteness check
(internal.md:269-275, verify.md:305-327). Single-axis NaN does not intersect
distant boxes (verify.md:432-450 -- scope correction to internal.md:97).

**External (research.md):** Clipper2 invalid rect is explicitly non-valid, not
"intersects all" (research.md:195-205). JTS null envelope (research.md:282-287).
Commons isNaN on vectors (research.md:1577-1580). No surveyed box API documents
intersect-everything on poisoned stored state while contains rejects.

**Difference:** `clear_defect` -- asymmetric fail-open on intersects vs fail-closed
on contains; reachable via expand(Bounds) or manual field write (LES-GEOMETRY-004).

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Fails spatial logic | NaN comparisons poison | Latent for well-formed inputs | Public fields amplify risk |

**Verdict:** DEFECT

**Sources:** internal.md:269-275; verify.md:305-327,432-450; research.md:195-205,1577-1580.

---

## Item 14 -- is_empty flag versus zero-area box

**NSCAD (verified):** empty flag; min==max finite is not empty; width/height zero
(internal.md:81, verify.md:129).

**External (research.md):** Clipper2 IsEmpty from width/height sign (research.md:1248-1250).
Qt empty width or height <= 0 (research.md:1256-1259). JTS isNull (research.md:1291-1295).

**Difference:** `design_choice` -- explicit empty flag supports expand-from-empty
workflow; documented.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Pass | Deterministic | Pass | Clear semantics |

**Verdict:** CORRECT

**Sources:** internal.md:81; verify.md:129; research.md:1248-1295.

---

## Item 15 -- ResolveBudget

**NSCAD (verified):** Integer counter; try_consume wipes on overshoot; sticky
overflow; units==0 succeeds (internal.md:45-46, verify.md:108).

**External (research.md):** No "ResolveBudget" name; closest mechanisms are OCCT
tolerance ladder, Boost miter_limit, ClipperD decimal precision -- not iteration
counters (research.md:321-387,1688-1690).

**Difference:** `cleaner_in_nscad` -- kernel-specific guard for resolve depth;
no external precedent required.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Pass | Integer exact | N/A | Small struct |

**Verdict:** CORRECT

**Sources:** internal.md:45-46,310; verify.md:108; research.md:321-387,1688-1690.

---

## Item 16 -- Geometry::deg_to_rad / rad_to_deg

**NSCAD (verified):** d*PI/180; composition error at deg_to_rad(1e8) noted
(GP-N1); zero production callers (internal.md:99-101,287-289, verify.md:360-364).

**External (research.md):** Standard angle conversion pattern; no rival cited for
header-only literals in this unit.

**Difference:** `design_choice` -- stored PI propagation; GP-N1 is accuracy note
only.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Pass at common angles | Deterministic | 1e8 deg case far outside edit use | Trivial inline |

**Verdict:** CORRECT

**Sources:** internal.md:287-289; verify.md:360-364.

---

## Item 17 -- Polygon2D::add_vertex accepts non-finite and out-of-envelope coords

**NSCAD (verified):** push_back without check; validate out of line (internal.md:107, verify.md:140).

**External (research.md):** Many kernels validate at ingest; NSCAD defers to
validate() elsewhere -- consistent with layered kernel (no single external quote
required for deferral pattern).

**Difference:** `design_choice` -- not a defect in this unit scope (internal.md:37).

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Pass if validate used downstream | N/A | Envelope check elsewhere | Separation of concerns |

**Verdict:** CORRECT

**Sources:** internal.md:37,107; verify.md:140.

---

## Item 18 -- Documentation-only findings (GP-D1, GP-D2)

**NSCAD (verified):** Stale operator== comment; Point.cpp/Bounds.cpp file headers
list wrong owners (internal.md:291-299, verify.md:366-381).

**External (research.md):** N/A.

**Difference:** `clear_defect` in docs only; no runtime behavior change.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| N/A | N/A | N/A | Confusing maintenance |

**Verdict:** CORRECT behavior; doc drift noted. Not escalated to Action Items
(no owner decision on geometry contract).

**Sources:** internal.md:291-299; verify.md:366-381.

---

## Summary

| Final verdict | Count | Items |
|---------------|-------|-------|
| CORRECT | 12 | 1,3,4,6,7,9,10,11,12,14,15,16,17 (and 18 docs) |
| DEFECT | 4 | 2 (GP-1), 5 (GP-2), 8 (GP-4), 13 (GP-3) |
| DESIGN_DECISION | 0 standalone | Item 8 fix priority folded into ACT-GEOMETRY-015 |

Substance of internal.md is confirmed (verify.md:583-585). External comparison
shows three clear gaps versus common kernel practice: inconsistent division
operators (Item 2), non-finite tolerance in nearly_equals (Item 5), and poisoned
bounds intersect semantics (Item 13). Short-vector and divide-by-zero sentinels
(Items 3, 7) are intentional NSCAD choices versus throw/null ecosystems.

## Action Items

| ID | Kind | Target | Summary | Source |
| --- | --- | --- | --- | --- |
| ACT-GEOMETRY-012 | DEFECT | nscad/include/nscad/geometry.hpp:302-319 | Align Point2D::operator/= with operator/ for NaN and +/-Inf divisors (or narrow operator/ to match IEEE /=); preserve zero-divisor {0,0} contract and geometry_primitives.cpp:125-127 pin. | Item 2; verify.md:262-280 |
| ACT-GEOMETRY-013 | DEFECT | nscad/src/geometry/Point.cpp:11-13 | Reject non-finite tolerance in Point2D::nearly_equals (match Transform2D.cpp:209-212); keep finite inclusive 1e-6 boundary tests. | Item 5; verify.md:283-303 |
| ACT-GEOMETRY-014 | DEFECT | nscad/src/geometry/Bounds.cpp:39-80 | Fail-closed intersects for non-finite boxes: validate on expand(Bounds), treat non-finite corners as empty or non-intersecting; align with Bounds.cpp:15 intent. | Item 13; verify.md:305-327 |
| ACT-GEOMETRY-015 | DESIGN_DECISION | nscad/src/geometry/Point.cpp:15-21 | Owner: keep {0,0} on length_sq overflow as unreachable inside MAX_COORDINATE, add explicit overflow guard returning error/sentinel, or document conflation with GEOMETRIC_EPS zero class. | Item 8; verify.md:329-352 |
| ACT-GEOMETRY-016 | TEST_GAP | nscad/tests/geometry/geometry_primitives.cpp | Add tests for operator/= with NaN, Inf, and sNaN divisors mirroring operator/ cases (GP-1 compound side). | Item 2; verify.md:275-276,405 |
| ACT-GEOMETRY-017 | TEST_GAP | nscad/tests/geometry/geometry_primitives.cpp | Add Point2D::nearly_equals cases: tol=+Inf, tol=NaN, and Inf point versus itself (expect false; optionally assert FE_INVALID policy). | Item 5; verify.md:292-295,506-518 |
| ACT-GEOMETRY-018 | TEST_GAP | nscad/tests/input_gate/bounds_non_finite.cpp | Construct non-empty NaN-corner box via expand(Bounds) or public fields; assert intersects(unit)==false and contains(self)==false. | Item 13; verify.md:326-327,405 |