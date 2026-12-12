# Cross-comparator verdict: math (source_commit 9106f00)

Role: Phase 2 cross-comparison of verified NSCAD math behavior against external
2D CAD systems and geometric kernels documented in blind web research.
Inputs: audits/math/9106f00/internal.md, /tmp/nscad-audit/math/verify.md,
audits/math/9106f00/research.md.
Comparator wrote only this file under /tmp/nscad-audit/math/.
NSCAD_WIKI and nscad/ were not modified.

## Verification carry-forward

From verify.md (independent reproduction of internal.md):

- 96 of 98 classified verifier claims are VERIFIED; substantive conclusions stand
  (verify.md:423-445).
- CONTRADICTED (do not treat as audit fact): F1 at internal.md:136 states
  891302 ulps between worst |r_hi| and fl(pi/4); verify.md:330-350 shows
  891814 ulps. The radian figure 9.90e-11 remains correct. Qualitative
  reduce_pio2 comment conclusion is unchanged.
- INSUFFICIENT_EVIDENCE: V03 historical repo HEAD 25ea860 (internal.md:4);
  current HEAD advanced; no technical impact (verify.md:198).
- verify.md did not read research.md (verify.md:415-416); external claims below
  come only from research.md in this report.
- Coverage limits from verify.md Section 7 (single platform/libm, sample not
  exhaustive, 111 transitive tests not opened) apply to NSCAD claims cited here.

Difference taxonomy per item: `clear_defect`, `design_choice`, `cleaner_in_nscad`.
Final verdict per item: `CORRECT`, `DEFECT`, `DESIGN_DECISION`,
`INSUFFICIENT_EVIDENCE`.
Criteria: (C1) mathematical correctness, (C2) numerical stability and
determinism, (C3) 2D CAD scale 1e-6 m to 1e8 m, (C4) kernel simplicity.

---

## Item 1 -- Contracted-domain trig accuracy (<= 1 ULP)

**NSCAD (verified):** On domains in nscad/include/nscad/math.hpp, measured
results meet <= 1 ULP versus the decimal reference; tan/asin/acos/hypot and
kernels often 0 ULP on the scored sample (internal.md:11-14, verify.md:V11).
Libm sweeps agree within 1 ULP for sin/cos/inverses/hypot; tan matches reference
at 0 ULP while platform libm reaches 3 ULP on one point (internal.md:195,
verify.md:V63).

**External (research.md):** Java Math requires sin/cos/hypot within 1 ulp
(research.md:310-320, https://docs.oracle.com/javase/8/docs/api/java/lang/Math.html).
FDLIBM targets below one ulp for major functions (research.md:252,
https://www.netlib.org/fdlibm/readme). glibc aims for ideal < 0.5 ulp in
round-to-nearest but does not aim for correctly rounded libm generally
(research.md:228-232, https://sourceware.org/glibc/manual/latest/html_node/Errors-in-Math-Functions.html).
LLVM-libc lists correctly rounded sin/cos/tan/hypot for double where implemented
(research.md:282-287, https://libc.llvm.org/headers/math/index.html).
OpenCL allows <= 4 ulp for sin/cos (research.md:346,
https://registry.khronos.org/OpenCL/specs/3.0-unified/html/OpenCL_C.html).
No Class A 2D CAD kernel publishes a <= 1 ULP trig contract (research.md:669).

**Difference:** `cleaner_in_nscad` versus typical platform libm (tan outlier);
`design_choice` aligned with Java/FDLIBM-style 1 ULP cap, stricter than OpenCL
and than glibc's non-CR goal.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Pass on contracted domain | Pass at scored scale; single compiler measured | Pass for intended |x| <= 2^20 use | Custom Cody-Waite kernel, moderate complexity |

**Verdict:** CORRECT

**Sources:** internal.md:11-14,195; verify.md:V11,V63; research.md:228-232,252,310-320,346,669.

---

## Item 2 -- reduce_large_angle: std::fmod(TWO_PI) above 2^20

**NSCAD (verified):** For |a| <= 1048576 identity; above that std::fmod(a, TWO_PI)
(internal.md:17,199, verify.md:V13,V69). Composed with sincos yields >1 ULP errors,
wrong sign at 1e20, unit-direction error ~3.90e-9 rad at MAX_COORDINATE 1e8
(~0.390 length units at radius 1e8) (internal.md:17,212-226, verify.md:V69,V70).
Twenty call sites wrap sincos(reduce_large_angle(...)) (internal.md:199-206,
verify.md:V65,V66). Tests lock fmod bits, not true sin of large angle
(internal.md:254-257, verify.md:V89).

**External (research.md):** fdlibm __ieee754_rem_pio2 / __kernel_rem_pio2 reduces
x rem pi/2 with |y| < pi/2; operation count independent of exponent for large
|x| (research.md:396-416, https://www.netlib.org/fdlibm/e_rem_pio2.c,
https://www.netlib.org/fdlibm/k_rem_pio2.c). musl uses __rem_pio2_large for
large x (research.md:421-422,
https://git.musl-libc.org/cgit/musl/plain/src/math/__rem_pio2.c). Julia documents
rem(x,2pi,r) as less accurate than dedicated reduction (research.md:447,
https://docs.julialang.org/en/v1/base/math/). No Class A CAD documents fmod-based
large-angle trig (research.md:673).

**Difference:** `clear_defect` -- mathematically incorrect reduction modulo 2*pi
when |a| > 2^20 while callers still invoke accurate sincos on the reduced value.
Public sin/cos/tan reject |a| > 2^20 with NaN (internal.md:155,210); the wrapper
subverts that guard.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Fail above 2^20 composed path | Deterministic only for libm fmod on one platform | Fail at 1e8 envelope per measured displacement | fmod is simpler than Payne-Hanek but wrong |

**Verdict:** DEFECT

**Sources:** internal.md:17,199-226; verify.md:V13,V65-V70,V89; research.md:396-422,447,673.

---

## Item 3 -- Public trig domain gate |x| <= 2^20 returns quiet NaN

**NSCAD (verified):** sincos/sin/cos/tan return quiet NaN for |x| > 2^20, Inf, NaN;
|x| == 2^20 accepted (internal.md:155,193, verify.md:V50,V62).

**External (research.md):** C/POSIX: sin/cos/tan of +-Inf yield NaN (domain error);
no standard cap at 2^20 (research.md:56-58,92-100,
https://en.cppreference.com/w/c/numeric/math/sin). fdlibm/musl reduce large
arguments rather than reject (research.md:267-271,421-422).

**Difference:** `design_choice` -- explicit finite radian envelope for the custom
kernel; stricter than ISO C, consistent with documenting MAX_RAD in the header
(internal.md:69, verify.md:V19).

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Correct inside gate; NaN outside is safe | Reduces surprise from huge angles if callers obey API | 2^20 rad >> any practical 2D angle; gate protects reducer | Simple explicit bound |

**Verdict:** DESIGN_DECISION (acceptable if callers never rely on |x| > 2^20;
reduce_large_angle violates that assumption -- see Item 2)

**Sources:** internal.md:155,193,210; verify.md:V50,V62; research.md:56-100,267-271.

---

## Item 4 -- reduce_pio2 remainder comment [-pi/4, pi/4]

**NSCAD (verified):** Comment at TrigReduce.hpp:67 not strict; 509497 reductions
exceed fl(pi/4); worst |r_hi| ~9.90e-11 rad above fl(pi/4); final sin/cos still
<= 1 ULP on tested grids (internal.md:131-137, verify.md:V37-V45). F1 ULP
count typo: use 891814 not 891302 (verify.md:330-350, status CONTRADICTED for
that arithmetic line only).

**External (research.md):** musl kernel tangent on [-pi/4,pi/4] after
__rem_pio2 (research.md:267-268,
https://git.musl-libc.org/cgit/musl/plain/src/math/tan.c). fdlibm |y| < pi/2
from kernel (research.md:408-409). Polynomial evaluation intervals in mature
libm assume reduced |y| within stated bounds.

**Difference:** `design_choice` / documentation drift -- comment overclaims;
behavior matches fdlibm-style "accurate trig despite loose intermediate bound"
if final outputs stay within 1 ULP (verified). Not a demonstrated output defect.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Outputs verified <= 1 ULP | Overshoot does not break scored identity | No demonstrated failure at CAD scale for direct sincos path | Cody-Waite three-term pi/2 subtraction |

**Verdict:** CORRECT (outputs); DESIGN_DECISION to fix comment or tighten
remainder bound separately from accuracy contract

**Sources:** internal.md:131-137; verify.md:V37-V45,F1; research.md:267-268,408-409.

---

## Item 5 -- atan2 versus hypot: NaN and Inf precedence

**NSCAD (verified):** atan2: any NaN -> quiet NaN (including atan2(NaN,Inf))
(internal.md:105, verify.md:V30). hypot: Inf before NaN, hypot(Inf,NaN)=+Inf
(internal.md:77, verify.md:V21-V22).

**External (research.md):** cppreference atan2: either NaN -> NaN (research.md:177,
https://en.cppreference.com/w/c/numeric/math/atan2). hypot: +-inf wins even if
other is NaN (research.md:210-217,
https://en.cppreference.com/w/c/numeric/math/hypot). Java matches (research.md:316-318,322-323).

**Difference:** `cleaner_in_nscad` for hypot (POSIX-aligned); `design_choice` for
atan2 stricter NaN propagation than pairing hypot's Inf rule -- internally
consistent per function, not POSIX-mismatched within one function.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Matches published tables per function | Deterministic specials | CAD paths use finite atan2 deltas | Straightforward branches |

**Verdict:** CORRECT

**Sources:** internal.md:77,105; verify.md:V21-V22,V30; research.md:177,210-217,322-323.

---

## Item 6 -- hypot scaling and overflow

**NSCAD (verified):** Scaling, 2^60 gap shortcut, (DBL_MAX,DBL_MAX)->+Inf;
decimal sample 0 ULP; libm grid max 1 ULP (internal.md:77-79, verify.md:V21-V22).

**External (research.md):** hypot without undue overflow/underflow (research.md:200,
https://en.cppreference.com/w/c/numeric/math/hypot). POSIX forbids naive underflow
(research.md:215-216). Implementations often < 1 ulp (research.md:214).

**Difference:** None material at coordinate scale; `cleaner_in_nscad` versus
naive sqrt(x*x+y*y) per POSIX note.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Pass | Pass | 1e8 pairs scored 0 ULP | Standard scaled algorithm |

**Verdict:** CORRECT

**Sources:** internal.md:77-79; verify.md:V22; research.md:200,214-216.

---

## Item 7 -- Degree API: sin_deg/cos_deg/sincos_deg

**NSCAD (verified):** |deg| <= 1e9; fmod(deg,360); exact 0/+/-1 at all multiples
of 90 in [-999999990,999999990] (22,222,223 values) (internal.md:15,172-176,
verify.md:V12,V55-V57). 28-point non-multiple catalog <= 1 ULP except exact-zero
path at 360 deg (internal.md:178-181). No geometry callers use degree API
(internal.md:174, verify.md:V56). Kernel rotations use radian sincos(fl(pi/2))
with cosine residual 0x3c91a62633145c07 (internal.md:174).

**External (research.md):** OpenSCAD sin/cos/tan take degrees at API
(research.md:513-517,
https://en.wikibooks.org/wiki/OpenSCAD_User_Manual/Mathematical_Functions).
FreeCAD expressions default to degrees (research.md:525,
https://wiki.freecad.org/Expressions). Julia sind/cosd use rem(x,360) and exact
paths at 0/90/180 (research.md:454-456,
https://raw.githubusercontent.com/JuliaLang/julia/master/base/special/trig.jl).
KiCad EDA_ANGLE with Sin/Cos and Normalize* (research.md:541,
https://docs.kicad.org/doxygen/classEDA__ANGLE.html).

**Difference:** `design_choice` -- NSCAD exposes degree helpers but 2D kernel
geometry uses radians; aligns with C-style radian kernels, unlike OpenSCAD/FreeCAD
user-facing degrees. `cleaner_in_nscad` exhaustive exact 90-deg multiple test
versus typical libm degree conversions. Large-degree fmod(360) not dense-scored
(internal.md:183, verify.md:V59).

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Exact at cardinals per contract | fmod(360) inherits double 360 representability | 1e9 deg bound separate from 1e8 m coords | Dual radian+degree paths |

**Verdict:** DESIGN_DECISION (degree API present but disused in kernel geometry;
radian 90-deg rotation residual is below GEOMETRIC_EPS at 1e8 per internal.md:241)

**Sources:** internal.md:15,172-181,174; verify.md:V12,V55-V59; research.md:454-456,513-517,525,541.

---

## Item 8 -- TWO_PI literal and std::fmod in angle normalization

**NSCAD (verified):** TWO_PI and PI are correctly rounded doubles; |stored 2*pi -
real 2*pi| = 2.449e-16; phase error scales with turn count (internal.md:208,
226, verify.md:V67,V70). Geometry::normalize_angle uses std::fmod(rad, TWO_PI)
(internal.md:234, verify.md:V71).

**External (research.md):** Julia warns rem(x,2pi,r) is less accurate than
dedicated reduction (research.md:447). fdlibm/musl use multi-word pi/2, not a
single double modulus (research.md:400-401,421-422).

**Difference:** `design_choice` for O(1) normalize_angle in [-0, 2pi) at modest
angle magnitudes; becomes `clear_defect` when the same TWO_PI residual is used
for large stored angles via reduce_large_angle (Item 2). Direct hatch/dimension
paths keep angles O(pi) after normalize (internal.md:234,240, verify.md:V72,V78).

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| OK for small/medium angles | libm fmod not cross-platform bit-fixed | Error at 1e8 only via reduce_large_angle path | Minimal constants |

**Verdict:** CORRECT for normalize_angle uses; DEFECT when composed as Item 2

**Sources:** internal.md:208,226,234; verify.md:V67,V71; research.md:400-401,447.

---

## Item 9 -- Large-angle reduction strategy versus libm practice

**NSCAD (verified):** reduce_pio2 Cody-Waite with three-term pi/2 for |x| <= 2^20
(internal.md:129-131). Above 2^20 public API NaN; reduce_large_angle alone uses
fmod (Item 2). No Payne-Hanek table (contrast fdlibm 2/pi table research.md:398-400).

**External (research.md):** fdlibm k_rem_pio2 exponent-independent reduction
(research.md:410-411). musl __rem_pio2_large (research.md:421-422). Class C only;
no CAD kernel documents choice (research.md:673).

**Difference:** `design_choice` for reducer inside 2^20 coupled with `clear_defect`
wrapper fmod outside; `cleaner_in_nscad` than rejecting all large angles if a
correct rem_pio2-style wrapper existed.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Core reducer OK within bound | Good at FLT_EVAL_METHOD=0 | Wrapper breaks 1e8 rotations | Simpler than full Payne-Hanek |

**Verdict:** CORRECT for reduce_pio2 scope; DEFECT for reduce_large_angle (Item 2)

**Sources:** internal.md:129-131,195-210; verify.md:V36-V38; research.md:396-422,673.

---

## Item 10 -- Floating-point contraction and build flags

**NSCAD (verified):** CMake -ffp-contract=off for kernel; pragmas block default
"on" but not -ffp-contract=fast (internal.md:261-271, verify.md:V90-V93).
Checksum and full sample file identical off vs on with pragmas
(verify.md:V93 strengthened).

**External (research.md):** GCC default -ffp-contract=off in standards mode
(research.md:637-639, https://gcc.gnu.org/onlinedocs/gcc/Optimize-Options.html).
MSVC /fp:precise defaults fp_contract(off) from VS2022 (research.md:631-632,
https://learn.microsoft.com/en-us/cpp/build/reference/fp-specify-floating-point-behavior).
musl rem_pio2 depends on FLT_EVAL_METHOD for EPS (research.md:423-424,651-653).

**Difference:** `cleaner_in_nscad` explicit kernel policy; aligns with
deterministic-CAD goal. Risk if downstream links with -ffp-contract=fast only
without matching CMake (internal.md:269-271).

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Pass | Strong on scored toolchain | N/A | Pragmas per TU |

**Verdict:** CORRECT

**Sources:** internal.md:261-273; verify.md:V90-V93; research.md:631-639,651-653.

---

## Item 11 -- Cross-platform bit identical trig

**NSCAD (verified):** Custom kernel sources fixed; std::fmod in
reduce_large_angle and normalize_angle is platform libm (internal.md:208,
verify.md:V67, verify.md:404-407). Single Apple clang / macOS libm measured.

**External (research.md):** SLEEF returns deterministic values across architectures
(research.md:574-576, https://sleef.org/). Java Math not bit-identical; StrictMath
fdlibm-linked (research.md:298-300,328-330). Rust f64 trig precision
non-deterministic (research.md:594-596). Clipper2 C++ differs by platform for
some float ops (research.md:562-563). No Class A CAD bit-identical guarantee
(research.md:670).

**Difference:** `design_choice` -- source-stable custom kernels for core trig;
libm-dependent fmod branches break full cross-platform identity. INSUFFICIENT_EVIDENCE
for non-Apple platforms (verify.md:404-407).

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| N/A cross-platform | Partial determinism | fmod path matters at large angles | Mixed custom+libm |

**Verdict:** DESIGN_DECISION (acceptable for single-libm product if documented);
INSUFFICIENT_EVIDENCE for other targets

**Sources:** internal.md:208,279; verify.md:404-407,V67; research.md:562-563,570-576,670.

---

## Item 12 -- Inverse trig and partial_bulge caller gap

**NSCAD (verified):** asin/acos |x|>1 -> NaN; atan/atan2 contracts verified
(internal.md:87-117). partial_bulge calls tan((f1-f0)*sweep*0.25) without range
check; |sweep| > 2^22 can exceed tan gate (internal.md:243, verify.md:V81).

**External (research.md):** asin/acos NaN for |arg|>1 (research.md:114-116,124,
332-334). No CAD documents partial_bulge equivalent (research.md:676).

**Difference:** `design_choice` in tan gate; caller gap -- not a tan defect per
internal.md:243.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| tan correct per contract | NaN on huge arg is deterministic | Unlikely for bulge from 4*atan | Caller must clamp sweep |

**Verdict:** CORRECT (math); TEST_GAP for untrusted sweep magnitudes

**Sources:** internal.md:243; verify.md:V81; research.md:114-116,332-334.

---

## Item 13 -- Special values: quiet NaN, signed zeros, Inf

**NSCAD (verified):** Canonical quiet NaN 7ff8...; sNaN quieted; signed zeros
preserved where stated (internal.md:67-68,168, verify.md:V18,V54).

**External (research.md):** OpenCL requires quiet NaN returns (research.md:469,
https://registry.khronos.org/OpenCL/specs/3.0-unified/html/OpenCL_C.html).
cppreference sin +-0 unmodified (research.md:54-55). Java sin zero same sign
(research.md:308).

**Difference:** `cleaner_in_nscad` canonical quiet NaN versus implementation-defined.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Pass | Pass | Pass | Central quiet_nan |

**Verdict:** CORRECT

**Sources:** internal.md:67-68; verify.md:V18; research.md:54-55,308,469.

---

## Item 14 -- Identity sin^2+cos^2 and test allowance 2 ULP

**NSCAD (verified):** Pythagorean sweep max 2 ULP residual; test allows 2 ULP
(internal.md:166, verify.md:V53). Not a per-function error defect per audit.

**External (research.md):** Correctly rounded sin and cos need not make sum of
squares exact (implicit in CR vs composition discussions research.md:228-232).

**Difference:** None; documented tolerance.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Pass | Pass | Negligible at 1e8 | N/A |

**Verdict:** CORRECT

**Sources:** internal.md:166; verify.md:V53; research.md:228-232.

---

## Item 15 -- CGAL / Clipper2: angles without transcendental libm contract

**NSCAD (verified):** Full floating trig suite used throughout geometry
(internal.md:230-245).

**External (research.md):** CGAL classifies OBTUSE/RIGHT/ACUTE without prescribing
libm accuracy (research.md:549-551,
https://doc.cgal.org/latest/Kernel_23/group__angle__grp.html). Clipper2 integer
Path64 recommended (research.md:557-558,
https://crates.io/crates/clipper2-rust).

**Difference:** `design_choice` -- NSCAD uses explicit fp trig with stated ULP cap;
different from pure integer clipping kernels.

| C1 | C2 | C3 | C4 |
|----|----|----|-----|
| Appropriate for arc/ellipse/bulge | See Items 2,10 | fp trig fits 1e8 envelope if angles reduced correctly | Heavier than CGAL angle enum |

**Verdict:** DESIGN_DECISION (reasonable for CAD curves); Item 2 still DEFECT

**Sources:** internal.md:230-245; research.md:549-551,557-558.

---

## Summary table

| Item | Topic | Category | Verdict |
|------|--------|----------|---------|
| 1 | <= 1 ULP contracted trig | cleaner_in_nscad / design_choice | CORRECT |
| 2 | reduce_large_angle fmod | clear_defect | DEFECT |
| 3 | |x| <= 2^20 gate | design_choice | DESIGN_DECISION |
| 4 | reduce_pio2 comment | design_choice | CORRECT (+ comment fix optional) |
| 5 | atan2/hypot NaN/Inf | cleaner_in_nscad | CORRECT |
| 6 | hypot | cleaner_in_nscad | CORRECT |
| 7 | Degree vs radian API | design_choice | DESIGN_DECISION |
| 8 | TWO_PI / fmod normalize | design_choice / defect via Item 2 | CORRECT / DEFECT composite |
| 9 | Reduction strategy | mixed | CORRECT core / DEFECT wrapper |
| 10 | FP contraction | cleaner_in_nscad | CORRECT |
| 11 | Cross-platform bits | design_choice | DESIGN_DECISION / INSUFFICIENT_EVIDENCE |
| 12 | partial_bulge sweep | caller gap | CORRECT + TEST_GAP |
| 13 | Special values | cleaner_in_nscad | CORRECT |
| 14 | sin^2+cos^2 identity | none | CORRECT |
| 15 | vs integer kernels | design_choice | DESIGN_DECISION |

Primary finding: the custom nscad::kernel::math layer meets a Java/FDLIBM-class
<= 1 ULP goal on its declared radian and degree domains (verify.md:V11). The
defect is architectural: nscad::kernel::detail::reduce_large_angle applies
std::fmod with a double TWO_PI literal and feeds the result to accurate sincos,
which contradicts both mathematical angle preservation and the public |x| <= 2^20
contract (internal.md:210, verify.md:V68). External Class C practice uses
pi/2 remainder with bounded |y| for all exponent ranges (research.md:396-416),
not fmod(2*pi) for rotation angles at 1e7-1e8 scale.

---

## Action Items

| ID | Kind | Target | Summary | Source |
|----|------|--------|---------|--------|
| ACT-MATH-001 | DEFECT | nscad/src/internal/angle_reduce.hpp:18-22 | Replace or bypass std::fmod(a,TWO_PI) for \|a\|>2^20 so composed sincos(reduce_large_angle(a)) preserves angle modulo 2*pi at least to ANGLE_ABS at MAX_COORDINATE; or reject/NaN and remove caller dependency on wrong remainder. Measured 0.390 length unit error at 1e8 radius. | Item 2; internal.md:212-226; verify.md:V69-V70 |
| ACT-MATH-002 | DEFECT | nscad/src/geometry/Transform2D.cpp:15,33,41 and 17 other reduce_large_angle+sincos sites per internal.md:201-206 | Audit all 20 call expressions: stop passing fmod-reduced angles into sincos without a correct large-angle reducer (Payne-Hanek or extend reduce_pio2 range). | Item 2,9; internal.md:199-206; verify.md:V65-V66 |
| ACT-MATH-003 | DESIGN_DECISION | nscad/include/nscad/math.hpp (MAX_RAD domain) vs nscad/src/internal/angle_reduce.hpp | Owner decision: align reduce_large_angle semantics with public trig (NaN outside 2^20) versus implement true modular reduction for stored cumulative angles up to coordinate-scale magnitudes. | Item 3,8,9; internal.md:155,210; research.md:396-422 |
| ACT-MATH-004 | DESIGN_DECISION | nscad/src/math/TrigReduce.hpp:67 | Owner decision: tighten reduce_pio2 remainder bound or revise comment; 509497 reductions exceed fl(pi/4) with no >1 ULP sin/cos on tested sets (F1 ULP count in internal.md:136 is CONTRADICTED arithmetic only). | Item 4; internal.md:136; verify.md:F1,V39-V44 |
| ACT-MATH-005 | DESIGN_DECISION | Kernel geometry radian path vs sin_deg/cos_deg | Owner decision: document that kernel rotations use radian sincos (cos(pi/2) residual) while degree API gives exact cardinals; optional route 90-deg rotations through sincos_deg for exact 0/1. | Item 7; internal.md:174-176; research.md:513-517,525 |
| ACT-MATH-006 | DESIGN_DECISION | nscad build / angle_reduce.hpp std::fmod | Owner decision: document cross-platform libm dependency for fmod branches; or replace with source-bundled rem_pio2-style reduction for determinism (cf. SLEEF/Julia CORE-MATH precedents). | Item 11; internal.md:208; verify.md:404-407; research.md:574-576 |
| ACT-MATH-007 | TEST_GAP | nscad/tests/test_math_migration_geometry.cpp:63-67,130-178 | Tests lock incorrect fmod sin/cos at 1e7 and fmod equality; add regression for true sin/cos of large angles after fix, or explicit negative test documenting defect until fixed. | Item 2; internal.md:254-257; verify.md:V89 |
| ACT-MATH-008 | TEST_GAP | nscad/src/edit/EditTrim.cpp:633 | Add test or guard for partial_bulge when \|sweep\|>2^22 causes tan NaN. | Item 12; internal.md:243; verify.md:V81 |
| ACT-MATH-009 | TEST_GAP | nscad/tests/test_math_trig.cpp accuracy sweep | Sweep stops at [-100,100] vs libm; no independent truth for (100,2^20] per internal.md:279. Extend oracle-backed sweep toward MAX_RAD. | internal.md:254,279; verify.md:V86,V97 |

---

End of report.