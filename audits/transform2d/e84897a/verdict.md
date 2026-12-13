# Cross-comparator verdict: transform2d (source_commit e84897a)

Role: Phase 2 cross-comparison of verified NSCAD Transform2D behavior against
external 2D CAD systems and geometric kernels documented in blind web research.
Inputs: audits/transform2d/e84897a/internal.md,
audits/transform2d/e84897a/verify.md,
audits/transform2d/e84897a/research.md.
Comparator wrote only this file under audits/transform2d/e84897a/.
NSCAD_WIKI and nscad/ were not modified.

## Verification carry-forward

From verify.md (independent reproduction of internal.md):

- 62 classified verifier claims are VERIFIED; findings ACT-GEOMETRY-001 through
  ACT-GEOMETRY-005 stand (verify.md:213-217).
- CONTRADICTED: none (verify.md:216).
- INSUFFICIENT_EVIDENCE: carry-over backlog scan not performed by verifier
  (verify.md:62,217); mirror std::sqrt cross-platform behavior not measured beyond
  Apple clang (internal.md:217-218, verify.md:166). Do not treat those as audit
  facts beyond the stated scope limits.
- verify.md did not read research.md (verify.md:9); external claims below come
  only from research.md in this report.

Difference taxonomy per item: `clear_defect`, `design_choice`, `cleaner_in_nscad`.
Final verdict per item: `CORRECT`, `DEFECT`, `DESIGN_DECISION`,
`INSUFFICIENT_EVIDENCE`.
Criteria: (C1) mathematical correctness, (C2) numerical stability and
determinism, (C3) 2D CAD scale 1e-6 m to 1e8 m, (C4) kernel simplicity.

---

## Item 1 -- 2x3 affine layout and point map

**NSCAD (verified):** Six coefficients plus implicit row [0,0,1];
x' = m00*x + m01*y + m02, y' = m10*x + m11*y + m12 (internal.md:11,
verify.md:70).

**External (research.md):** JTS documents the same 3x3 layout with bottom row
0,0,1 (research.md:31-32,
https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/util/AffineTransformation.html).
Cairo gives the same bilinear formulas (research.md:21-22,
https://cairographics.org/manual/cairo-cairo-matrix-t.html).
Open CASCADE gp_Trsf2d uses a11..a23 with homogeneous 1 (research.md:42-44,
https://occt3d.com/dev/doc/refman/html/classgp___trsf2d.html).
Direct2D omits the third column but keeps affine semantics (research.md:27-28,
https://learn.microsoft.com/en-us/windows/win32/direct2d/direct2d-transforms-overview).

**Difference:** `cleaner_in_nscad` -- explicit 2x3 storage matches widespread
practice; no novelty risk.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Pass | Pass | Pass within documented envelope | Minimal representation |

**Verdict:** CORRECT

**Sources:** internal.md:11; verify.md:70; research.md:21-22,27-28,31-32,42-44.

---

## Item 2 -- Matrix multiplication composition order

**NSCAD (verified):** (A * B) * P = A * (B * P); B applies first
(internal.md:11, verify.md:70). Measured associativity on finite samples
(internal.md:108, verify.md:113).

**External (research.md):** Cairo: product applies first operand a then b to
coordinates when combining matrices (research.md:145-147,
https://cairographics.org/manual/cairo-cairo-matrix-t.html).
JTS: A.compose(B) effect is A followed by B with matrix product TB x TA
(research.md:156-159,
https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/util/AffineTransformation.html).
Skia documents preConcat vs postConcat explicitly (research.md:149-152,
https://api.skia.org/classSkMatrix.html).

**Difference:** `design_choice` -- NSCAD picks one fixed convention and documents
it; matches common math if read as right-to-left on points. No verified
mismatch with a single external doc because vendors use naming (pre/post) to
disambiguate.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Pass on tested algebra | Deterministic | Pass | Single operator* |

**Verdict:** CORRECT

**Sources:** internal.md:11,108; verify.md:70,113; research.md:145-159.

---

## Item 3 -- Elementary factories (translation, rotation, scale, shear)

**NSCAD (verified):** Factories write coefficients without validation;
rotation uses detail::sincos_reduced (internal.md:45,57-73, verify.md:98-104).

**External (research.md):** Skia, Cairo, Direct2D, Imath, JTS, and Open CASCADE
document translation, rotation, scale, and shear (or skew) factories
(research.md:48-84,
https://api.skia.org/classSkMatrix.html,
https://cairographics.org/manual/cairo-cairo-matrix-t.html,
https://learn.microsoft.com/en-us/windows/win32/direct2d/direct2d-transforms-overview,
https://imath.readthedocs.io/en/stable/classes/Matrix33.html).

**Difference:** `cleaner_in_nscad` -- rotation path shares the kernel Payne-Hanek /
small-angle branch (LES-MATH-001 verified, internal.md:35, verify.md:87).

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Pass for finite inputs | Pass; large angles within 1 ULP of oracle at 1e8 radius | Position error below 1e-6 m on measured table | No extra validation in factories |

**Verdict:** CORRECT

**Sources:** internal.md:35,45,121-134; verify.md:87,113-118; research.md:48-84.

---

## Item 4 -- from_block_insert vs CAD block INSERT

**NSCAD (verified):** Closed form T(insert)*R*S*T(-base); preconditions on caller;
matches composed product on measured inserts (internal.md:54-55,111-112,
verify.md:104).

**External (research.md):** DXF INSERT uses insertion point, X/Y scale, rotation
(research.md:117-119,
https://help.autodesk.com/cloudhelp/2026/ENU/AutoCAD-DXF/files/GUID-28FA4CFB-9D5E-4880-9F11-36C97578252F.htm).
AutoCAD user docs: location, scale, rotation about insertion point
(research.md:122-126,
https://help.autodesk.com/cloudhelp/2026/ENU/AutoCAD-Core/files/GUID-BC0FD3C1-3BFC-4C5D-AB9A-BF480D5084BE.htm).
Negative scale factors yield mirror image (research.md:104-107,
https://help.autodesk.com/cloudhelp/2026/ENU/AutoCAD-Core/files/GUID-E3413A03-8EEF-44D5-B5C7-8B345A9257FE.htm).

**Difference:** `design_choice` -- no surveyed kernel names `from_block_insert`;
semantics align with INSERT composition. Wrong entity type aborts (precondition,
internal.md:55, verify.md:104).

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Pass on Insert path | Pass on measured negative scale | Pass at 1e8 insert/rotation | Dedicated closed form |

**Verdict:** CORRECT

**Sources:** internal.md:54-55,111-112; verify.md:104; research.md:104-107,117-126.

---

## Item 5 -- Point transform vs vector transform

**NSCAD (verified):** transform applies translation; transform_vector uses linear
part only (internal.md:85-86, verify.md:98).

**External (research.md):** Cairo transform_distance ignores translation
(research.md:231-233, https://cairographics.org/manual/cairo-cairo-matrix-t.html).
Skia maps vectors with translation treated as zero (research.md:237-238,
https://api.skia.org/classSkMatrix.html).
Imath multDirMatrix uses upper 2x2 only (research.md:243-244,
https://imath.readthedocs.io/en/stable/classes/Matrix33.html).

**Difference:** `cleaner_in_nscad` -- same separation as major 2D APIs; naming
`transform_vector` is documented in research as non-universal but behavior matches
(research.md:367).

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Pass | Pass | Pass | Two clear entry points |

**Verdict:** CORRECT

**Sources:** internal.md:85-86,99; verify.md:98; research.md:231-244,367.

---

## Item 6 -- Determinant formula and strict DET_EPS invertibility

**NSCAD (verified):** det = m00*m11 - m01*m10; is_invertible when abs(det) > DET_EPS
(1e-12); validate uses same predicate (internal.md:47-48,161-178,
verify.md:100,136-144).

**External (research.md):** JTS: determinant m00*m11 - m01*m10; zero determinant
means singular (research.md:187-189,
https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/util/AffineTransformation.html).
Cairo: degenerate collapse yields non-invertible matrix status
(research.md:193-195, https://cairographics.org/manual/cairo-cairo-matrix-t.html).
Open CASCADE: non-inversible when scale factor <= gp Resolution
(research.md:220-222,
https://occt3d.com/dev/doc/refman/html/classgp___trsf2d.html).
No surveyed kernel publishes a fixed absolute DET_EPS at 1e-12
(research.md:369).

**Difference:** `design_choice` at the mathematical zero-determinate boundary
(LES-POLICY-004 verified, internal.md:30, verify.md:82). `clear_defect` for
closure: scaling(1e6) forward validates but inverse det equals DET_EPS exactly and
fails validate (ACT-GEOMETRY-002, Item 8).

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Strict epsilon is not mathematical invertibility | Deterministic but asymmetric forward/inverse acceptance | Uniform scale |s| must stay below 1e6 for two-pass validate | Simple comparison |

**Verdict:** DESIGN_DECISION for absolute epsilon; DEFECT for non-closure (Item 8).

**Sources:** internal.md:30,47-48,161-178; verify.md:82,136-144; research.md:187-189,220-222,369.

---

## Item 7 -- inverse() on failure and overflow

**NSCAD (verified):** Not invertible: return identity, *ok=false (internal.md:49,
verify.md:101). Inf determinant: is_invertible true, ok=true, zero matrix returned
(ACT-GEOMETRY-003, internal.md:181-197, verify.md:146-154).

**External (research.md):** Skia: if not invertible, inverse is unchanged, bool false
(research.md:199-201, https://api.skia.org/classSkMatrix.html).
Direct2D Invert returns false when not invertible (research.md:208-210,
https://learn.microsoft.com/en-us/windows/win32/api/d2d1helper/nf-d2d1helper-matrix3x2f-invert).
Cairo sets status INVALID_MATRIX on failure (research.md:193-195,
https://cairographics.org/manual/cairo-cairo-matrix-t.html).

**Difference:** `design_choice` for identity sentinel on singular (pinned by tests,
LES-POLICY-011, internal.md:34, verify.md:85). `clear_defect` for Inf det branch
reporting success with zero inverse (Item 10).

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Singular sentinel is mathematically wrong matrix but signaled via ok | Inf path loses all finite points at origin on round-trip | Envelope-safe coeffs never hit Inf det; defect is extrapolation | Cofactor without overflow guard |

**Verdict:** DESIGN_DECISION (singular sentinel); DEFECT (Inf det success path, Item 10).

**Sources:** internal.md:49,181-197; verify.md:101,146-154; research.md:193-201,208-210.

---

## Item 8 -- ACT-GEOMETRY-002: validate() not closed under inverse for uniform scale

**NSCAD (verified):** scaling(1e6) forward validate 0; first inverse is correct
scale 1/s but inverse validate 27; second inverse becomes identity
(internal.md:162-178, verify.md:136-144). Selection accepts forward matrix via default
is_invertible (internal.md:178, verify.md:144).

**External (research.md):** JTS inverse throws when determinant is zero
(research.md:188-189). Cairo refuses degenerate inverse
(research.md:193-195). Surveyed docs do not describe accepting forward maps whose
floating-point inverse fails a fixed absolute det floor while remaining
well-conditioned at 1e8 coordinates (research.md:369).

**Difference:** `clear_defect` -- numeric policy breaks invertibility closure inside
the CAD coordinate envelope; not required by external kernels but violates C1/C3 for
practical editing at metre-scale with large uniform scale factors up to 1e6.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Fail closure | Deterministic failure | Fail: |s|>=1e6 uniform scale inside [-1e8,1e8] | DET_EPS constant |

**Verdict:** DEFECT

**Sources:** internal.md:162-178; verify.md:136-144; research.md:187-189,193-195,369.

---

## Item 9 -- ACT-GEOMETRY-001: nearly_equals treats NaN difference as equal

**NSCAD (verified):** abs(diff) > eps only; NaN difference does not fail;
rotation(NaN).nearly_equals(identity) true; is_identity and validate reject
(internal.md:52,146-158, verify.md:103,127-134).

**External (research.md):** Skia operator== returns false if either matrix contains
NaN (research.md:346-348, https://api.skia.org/classSkMatrix.html).
Imath equalWithAbsError uses abs(coeff difference) <= e on finite coefficients
(research.md:341-343,
https://imath.readthedocs.io/en/stable/classes/Matrix33.html); NaN breaks the
ordered compare similarly to NSCAD.
JTS equals is exact matrix equality (research.md:352-354). No surveyed
AffineTransformation nearly_equals with NaN policy (research.md:354,368).

**Difference:** `clear_defect` -- default geometric tolerance reports corrupted
rotation(NaN) as nearly identity; diverges from Skia strict finiteness expectation.
Low caller exposure (no core callers, internal.md:160, verify.md:133).

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Fail semantic safety | NaN poisons silently under default eps | Rare if angles vetted upstream | One loop |

**Verdict:** DEFECT

**Sources:** internal.md:52,146-160; verify.md:103,127-134; research.md:341-348,352-354,368.

---

## Item 10 -- ACT-GEOMETRY-003: determinant overflow inverse reports ok with zero matrix

**NSCAD (verified):** scaling(1e200): det +Inf, validate 0, inverse ok=1, zero
matrix, round-trip sends (1e8,-1e8) to origin (internal.md:181-192,
verify.md:146-154).

**External (research.md):** Skia and Direct2D document invertibility boolean outcomes;
neither documents succeeding with an all-zero inverse while validate passes
(research.md:199-210). Cairo invalid on degenerate inverse (research.md:193-195).

**Difference:** `clear_defect` -- incorrect success flag and destructive inverse for
overflowed determinant; outside MAX_COORDINATE entry bound but reachable via
composed selection-scale tests (internal.md:198-199).

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Fail | Deterministic wrong recovery | Needs coefficients beyond 1e8 | Missing overflow check before divide |

**Verdict:** DEFECT

**Sources:** internal.md:181-199; verify.md:146-154; research.md:193-201,208-210.

---

## Item 11 -- ACT-GEOMETRY-004: mirror(p1,p2) axis discontinuity and coincident endpoints

**NSCAD (verified):** len_sq < NORMALIZATION_EPS uses point reflection det +1;
at NORMALIZATION_EPS uses line Householder det ~ -1; one ULP flip moves image ~2 m
(internal.md:201-214, verify.md:156-166). Identical points reflect through p1
(0,0)->(4,6) det +1, test-pinned (internal.md:212-215, verify.md:163-164).

**External (research.md):** Open CASCADE splits SetMirror(point) vs SetMirror(axis)
(research.md:91-94,
https://occt3d.com/dev/doc/refman/html/classgp___trsf2d.html).
JTS reflection factories take a line through two points
(research.md:98-100,
https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/util/AffineTransformation.html).
Negative determinant documents orientation flip in OCCT (research.md:94-95).

**Difference:** `clear_defect` for threshold discontinuity and doc saying line-only
(internal.md:73,201). `design_choice` for coincident-point branch vs reject:
external kernels separate APIs; NSCAD unifies under one function with silent branch
(LES-POLICY-011 pins current behavior).

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Fail local continuity at 1e-18 scale | Deterministic jump | Sub-GEOMETRIC_EPS axis still reflects line | Single sqrt and branch |

**Verdict:** DEFECT (discontinuity and misleading line-only header text).
DESIGN_DECISION (retain vs reject coincident axis; see Action Items).

**Sources:** internal.md:73,201-215; verify.md:156-166; research.md:91-100.

---

## Item 12 -- ACT-GEOMETRY-005: transform_bounds silent width collapse

**NSCAD (verified):** No validate gate; non-finite corner images dropped by Bounds2D;
scaling(1e308,1) on [0,2]x[0,1] yields width 0 while forward validate 0
(internal.md:222-229, verify.md:168-173). Callers include local_bounds and
expand_block_corners (internal.md:228-229, verify.md:173).

**External (research.md):** Skia mapRect returns bounds of mapped rectangle corners
(research.md:264-265, https://api.skia.org/classSkMatrix.html). No surveyed doc
describes dropping infinite corners to leave a degenerate AABB without error
(research.md:366-367). Clipper2 leaves range checking to the user (research.md:275-277,
296-297).

**Difference:** `clear_defect` -- silent under-estimation of bounds under overflow;
same envelope caveat as Item 10.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Fail safe enclosure | Deterministic shrink | Requires overflow outside 1e8 per-corner products | Delegates to Bounds2D rules |

**Verdict:** DEFECT

**Sources:** internal.md:87,222-229; verify.md:104,168-173; research.md:264-267,296-297,366.

---

## Item 13 -- validate() and factory non-finites

**NSCAD (verified):** validate rejects non-finite entries and singular det; does not
apply MAX_COORDINATE; factories store NaN/Inf (internal.md:45,79,
verify.md:99).

**External (research.md):** Skia isFinite on matrix elements (research.md:286-287,
https://api.skia.org/classSkMatrix.html). Cairo documents invalid matrix on
degenerate inverse, not full validate (research.md:289-292). Clipper2 defers range
checks (research.md:296-297). No unified validate covering NaN, Inf, and coordinate
caps in one method (research.md:365-366).

**Difference:** `design_choice` -- explicit KernelError validate is richer than Skia
finiteness alone; coordinate cap omitted matches surveyed partial checks.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Pass for finite singular detection | Pass | MAX_COORDINATE not enforced in validate | Optional validate after factories |

**Verdict:** CORRECT (for finite singular detection); coordinate omission is
DESIGN_DECISION documented in internal contract table.

**Sources:** internal.md:45,79; verify.md:99; research.md:286-292,296-297,365-366.

---

## Item 14 -- is_identity vs nearly_equals vs operator==

**NSCAD (verified):** is_identity uses <= eps; nearly_equals uses strict > per entry;
operator== exact array equality with IEEE NaN rules (internal.md:52-53,
verify.md:103).

**External (research.md):** Imath approximate equalWithAbsError (research.md:341-343).
Skia exact == with NaN false (research.md:346-348). JTS exact matrix equals
(research.md:352-354).

**Difference:** `design_choice` -- dual tolerance APIs; NaN asymmetry with
nearly_equals is defect (Item 9), not is_identity.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Pass for is_identity on finite data | Pass | Pass | Three comparators |

**Verdict:** CORRECT for is_identity and operator==; nearly_equals defect filed
separately (Item 9).

**Sources:** internal.md:52-53,146-155; verify.md:103,127-134; research.md:341-354.

---

## Item 15 -- Axis mirrors and quarter-turn residual at MAX_COORDINATE

**NSCAD (verified):** mirror_x/y exact det -1; rotation 90 deg cosine residual
~6.1e-9 m at radius 1e8, below GEOMETRIC_EPS 1e-6 (internal.md:105-118,
verify.md:114-118).

**External (research.md):** Reflections listed in JTS affine types
(research.md:77-78). Rotations standard in all kernels (research.md:48-84).
No surveyed kernel documents the specific 1 ULP cos(pi/2) residual at 1e8.

**Difference:** `cleaner_in_nscad` -- documented residual (LES-MATH-006) within
kernel geometric tolerance.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Pass within double model | Deterministic | Pass below GEOMETRIC_EPS | Uses kernel sincos |

**Verdict:** CORRECT

**Sources:** internal.md:105-118,270-273; verify.md:114-118,208-209; research.md:48-84,77-78.

---

## Item 16 -- mirror sqrt and cross-platform libm (INSUFFICIENT_EVIDENCE scope)

**NSCAD (verified):** std::sqrt in mirror; -O0/-O2 match on Apple clang
(internal.md:38,217-218, verify.md:90,166).

**External (research.md):** Not compared per verifier scope limit.

**Difference:** Cannot classify against external kernels on unmeasured platforms.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| n/a | INSUFFICIENT_EVIDENCE off Apple clang | n/a | Single libm call |

**Verdict:** INSUFFICIENT_EVIDENCE (platform coverage).

**Sources:** internal.md:217-218; verify.md:166.

---

## Item 17 -- Unified validate() naming vs industry

**NSCAD (verified):** validate returns KernelError; distinct from factories
(internal.md:45,79, verify.md:99).

**External (research.md):** No surveyed literal validate() on matrix types; Skia
isFinite partial (research.md:365-366,286-287).

**Difference:** `design_choice` -- NSCAD centralizes error codes for editing gates
(transform_snap_errors tests, internal.md:250).

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Pass | Pass | Does not cap coordinates | Extra API surface |

**Verdict:** DESIGN_DECISION (acceptable kernel policy).

**Sources:** internal.md:45,250; verify.md:99; research.md:365-366.

---

## Item 18 -- Selection path uses default is_invertible only

**NSCAD (verified):** transform_selection checks finite_matrix then default eps
(internal.md:232-233,178, verify.md:144,181-183).

**External (research.md):** Clipper2 user-discretion on range (research.md:296-297).
No external selection API cited for DET_EPS.

**Difference:** `clear_defect` consequence of Item 8 -- accepts forward maps whose
inverses fail validate inside envelope.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Inherited from Item 8 | Inherited | scale 1e6 passes gate | Reuses predicate |

**Verdict:** DEFECT (downstream of ACT-GEOMETRY-002 policy).

**Sources:** internal.md:178,232-233; verify.md:144,181-183; research.md:296-297.

---

## Summary

- NSCAD Transform2D core affine model, composition, point/vector split, block-insert
  semantics, and measured rotation accuracy match or exceed documented precedents
  in Skia, Cairo, Direct2D, JTS, Imath, Open CASCADE, and AutoCAD INSERT docs
  (Items 1-5, 13-15).
- Five verified defects: nearly_equals NaN tolerance (Item 9), DET_EPS closure and
  selection acceptance (Items 8, 18), overflow inverse success with zero matrix
  (Item 10), mirror axis discontinuity (Item 11), transform_bounds silent collapse
  (Item 12).
- Owner decisions recommended: absolute DET_EPS versus scale-relative singularity
  (Item 6), coincident mirror axis behavior versus OCCT-style split APIs (Item 11),
  singular inverse identity sentinel retention (Item 7, already test-pinned).

---

## Action Items

| ID | Kind | Target | Summary | Source |
|----|------|--------|---------|--------|
| ACT-GEOMETRY-001 | DEFECT | nscad/src/geometry/Transform2D.cpp:203-209 | Fix nearly_equals so NaN entry differences are not treated as within default GEOMETRIC_TOLERANCE; align with is_identity/validate rejection of non-finite maps. | Item 9; internal.md:146-158; verify.md:127-134 |
| ACT-GEOMETRY-002 | DEFECT | nscad/include/nscad/policy.hpp:35 and nscad/include/nscad/transform2d.hpp:108-109 | Revise invertibility/validate so well-conditioned in-envelope maps (e.g. uniform scale 1e6) remain valid through inverse(); absolute DET_EPS breaks closure. | Item 8,18; internal.md:162-178; verify.md:136-144 |
| ACT-GEOMETRY-003 | DEFECT | nscad/src/geometry/Transform2D.cpp:129-150 | On determinant overflow to infinity, do not set ok=true with zero inverse; detect overflow before cofactor divide (cf. Skia/Direct2D invert failure pattern). | Item 10; internal.md:181-197; verify.md:146-154 |
| ACT-GEOMETRY-004 | DEFECT | nscad/src/geometry/Transform2D.cpp:72-80 and nscad/include/nscad/transform2d.hpp:67 | Remove NORMALIZATION_EPS discontinuity or document/reject degenerate axes; header claims line reflection only while coincident endpoints point-reflect. | Item 11; internal.md:201-215; verify.md:156-166 |
| ACT-GEOMETRY-005 | DEFECT | nscad/src/geometry/Transform2D.cpp:175-191 | transform_bounds should not return silently collapsed boxes when corners map non-finitely; propagate error or empty sentinel consistent with Bounds2D contract. | Item 12; internal.md:222-229; verify.md:168-173 |
| ACT-GEOMETRY-006 | DESIGN_DECISION | nscad/include/nscad/policy.hpp:35 vs nscad/src/selection/Selection.cpp:629 | Owner: keep absolute DET_EPS, switch to scale-relative singularity (OCCT Resolution-style), or document max uniform scale 1e6 for round-trip editing. | Item 6,8; internal.md:161-178; research.md:220-222,369 |
| ACT-GEOMETRY-007 | DESIGN_DECISION | nscad/src/geometry/Transform2D.cpp:72-101 | Owner: retain point reflection for identical mirror endpoints (bulge parity) versus reject zero-length axis; tests at transform2d_basics.cpp:240-246 lock current image. | Item 11; internal.md:212-215; research.md:91-100; verify.md:163-164 |
| ACT-GEOMETRY-008 | DESIGN_DECISION | nscad/src/geometry/Transform2D.cpp:129-135 | Owner: keep identity sentinel on failed inverse (ok=false) versus Skia-style leave-unmodified; LES-POLICY-011 tests pin current contract. | Item 7; internal.md:49,246-251; research.md:199-201; verify.md:101 |
| ACT-GEOMETRY-009 | TEST_GAP | nscad/tests/geometry/transform2d_basics.cpp | Add regression for nearly_equals on rotation(NaN) expecting false under default eps. | Item 9; internal.md:157; verify.md:134 |
| ACT-GEOMETRY-010 | TEST_GAP | nscad/tests/geometry/transform2d_basics.cpp | Add scale_chain test: scaling(1e6) forward validate ok, inverse validate failure, or policy fix removes gap. | Item 8; internal.md:168-174; verify.md:120,136-141 |
| ACT-GEOMETRY-011 | TEST_GAP | nscad/tests/geometry/transform2d_basics.cpp or selection_set_transforms.cpp | Assert inverse/validate behavior for determinant overflow (scaling 1e200) and transform_bounds width collapse. | Item 10,12; internal.md:181-192,222-225; verify.md:146-154,168-173 |

---

End of report.