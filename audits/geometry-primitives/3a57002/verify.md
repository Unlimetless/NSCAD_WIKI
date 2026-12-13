# Verification report: geometry-primitives

Verifier role: independent internal technical verification of internal.md against nscad/.
Input directory: audits/geometry-primitives/3a57002/
Unit id: geometry-primitives (vertical), module name for query_index.py --tests: geometry
source_commit: 3a57002 (confirmed: `git log -1 --format=%h -- nscad` -> 3a57002)
Compiler: Apple clang version 21.0.0 (clang-2100.1.1.101), target arm64-apple-darwin27.2.0
nscad/ and NSCAD_WIKI were treated as read-only. research.md was NOT read.

Citation shorthand used throughout: `internal.md:N` means audits/geometry-primitives/3a57002/internal.md line N.
`reproduce.md:N` means audits/geometry-primitives/3a57002/reproduce.md line N.
`nscad/<path>:<line>` is the production source line.

Verdict vocabulary: VERIFIED, CONTRADICTED, INSUFFICIENT_EVIDENCE.

## 1. Method

1. Re-compiled and re-ran the audit driver exactly as reproduce.md Section 2 specifies, into /tmp.
2. Wrote three verifier-authored C++ probes (/tmp/nscad-verify-gp/indep.cpp, indep2.cpp, indep3.cpp)
   with their own double-double oracle (two_sum, two_prod via std::fma, Newton sqrt, 80-term atan
   series, Machin pi, refined DD division). The audit driver and its oracle were NOT reused, so no
   measured value below depends on the audit's own code.
3. Read every cited nscad/ line range and every cited test range.
4. Queried the index with scripts/query_index.py for callers, impact and tests.
5. Swept nscad/ with literal searches for operator==, operator/=, contains(, nearly_equals(,
   exact_equal(, deg_to_rad, rad_to_deg and normalized().

### 1.1 Exact commands executed

    cd /Users/ibrahim/NSCAD_WIKI && git log -1 --format=%h -- nscad
    clang++ --version | head -2
    mkdir -p /tmp/nscad-verify-gp

    clang++ -std=c++20 -ffp-contract=off -fno-exceptions -fno-rtti -O0 -Wall -Wextra -Wswitch \
      -Iaudits/geometry-primitives/3a57002/stub \
      -I/Users/ibrahim/NSCAD_WIKI/nscad/include \
      audits/geometry-primitives/3a57002/driver.cpp \
      /Users/ibrahim/NSCAD_WIKI/nscad/src/geometry/Point.cpp \
      /Users/ibrahim/NSCAD_WIKI/nscad/src/geometry/Bounds.cpp \
      -o /tmp/nscad-verify-gp/gp-O0

    clang++ -std=c++20 -ffp-contract=off -fno-exceptions -fno-rtti -O2 -Wall -Wextra -Wswitch \
      -Iaudits/geometry-primitives/3a57002/stub \
      -I/Users/ibrahim/NSCAD_WIKI/nscad/include \
      audits/geometry-primitives/3a57002/driver.cpp \
      /Users/ibrahim/NSCAD_WIKI/nscad/src/geometry/Point.cpp \
      /Users/ibrahim/NSCAD_WIKI/nscad/src/geometry/Bounds.cpp \
      -o /tmp/nscad-verify-gp/gp-O2

    /tmp/nscad-verify-gp/gp-O0 > /tmp/nscad-verify-gp/live-O0.txt
    /tmp/nscad-verify-gp/gp-O2 > /tmp/nscad-verify-gp/live-O2.txt
    diff -q /tmp/nscad-verify-gp/live-O0.txt /tmp/nscad-verify-gp/live-O2.txt
    diff -q /tmp/nscad-verify-gp/live-O0.txt /tmp/nscad-verify-gp/rec-O0.txt

    clang++ -std=c++20 -ffp-contract=off -fno-exceptions -fno-rtti -O2 -Wall -Wextra -Wswitch \
      -Iaudits/geometry-primitives/3a57002/stub -I/Users/ibrahim/NSCAD_WIKI/nscad/include \
      /tmp/nscad-verify-gp/indep.cpp \
      /Users/ibrahim/NSCAD_WIKI/nscad/src/geometry/Point.cpp \
      /Users/ibrahim/NSCAD_WIKI/nscad/src/geometry/Bounds.cpp -o /tmp/nscad-verify-gp/indep
    /tmp/nscad-verify-gp/indep > /tmp/nscad-verify-gp/indep-O2.txt
    (the same two commands were used for indep2.cpp and indep3.cpp)

    python3 scripts/query_index.py --tests geometry
    python3 scripts/query_index.py --callers normalized
    python3 scripts/query_index.py --callers operator/=
    python3 scripts/query_index.py --callers operator/
    python3 scripts/query_index.py --callers contains
    python3 scripts/query_index.py --callers deg_to_rad
    python3 scripts/query_index.py --callers rad_to_deg
    python3 scripts/query_index.py --callers nearly_equals
    python3 scripts/query_index.py --callers exact_equal
    python3 scripts/query_index.py --callers operator+=
    python3 scripts/query_index.py --callers operator-=
    python3 scripts/query_index.py --callers operator*=
    python3 scripts/query_index.py --impact operator/=
    python3 scripts/query_index.py --impact operator+=

All binaries live in /tmp/nscad-verify-gp/. Nothing was written into NSCAD_WIKI or audits/.

## 2. Reproduction (internal.md:10-11, :17, :343; reproduce.md:22-40)

| Claim | Verdict | Evidence |
| --- | --- | --- |
| Commit is 3a57002 | VERIFIED | `git log -1 --format=%h -- nscad` -> 3a57002 |
| Compiler and target as stated | VERIFIED | `clang++ --version` -> Apple clang 21.0.0 (clang-2100.1.1.101), arm64-apple-darwin27.2.0 |
| Both compiles emit no warnings | VERIFIED | -O0 and -O2 compiles produced no diagnostic output |
| -O0 and -O2 runs are byte-identical | VERIFIED | `diff -q live-O0.txt live-O2.txt` exit 0 |
| Live output equals the recorded measured-O0.txt | VERIFIED | `diff -q live-O0.txt rec-O0.txt` exit 0 (142 lines) |
| Only stub is stub/nscad/version.hpp, version 1.1.0 | VERIFIED | audits/geometry-primitives/3a57002/stub/nscad/version.hpp:1-12; geometry.hpp:25 includes it |
| policy.hpp is the real header | VERIFIED | nscad/include/nscad/policy.hpp:17, :26, :27, :126-128 |
| Binaries left in /tmp only | VERIFIED | listing of audits/geometry-primitives/3a57002/ shows no binary |

## 3. Independent oracle sanity

| Check | Verdict | Evidence |
| --- | --- | --- |
| Audit DD pi rounds to 0x400921fb54442d18 (internal.md:13) | VERIFIED | Verifier oracle: dd_pi bits=400921fb54442d18 |
| ULP convention ldexp(1, exponent-53) reproduces the audit's ulp figures (internal.md:13) | VERIFIED | Every shared abs_err/ulp pair below matches under this convention |

The verifier oracle also reproduces sqrt(2) = 0x3ff6a09e667f3bcd, confirming the oracle is sound
independently of the audit's own code.

## 4. Contracts (internal.md:41-112)

| internal.md | Claim | Verdict | Evidence |
| --- | --- | --- | --- |
| :43 | Every listed function is noexcept except add_vertex and the Polygon2D constructors | CONTRADICTED (partial) | Verifier noexcept probe: all 28 listed Point2D/Bounds2D/Geometry/ResolveBudget/to_string operations return noexcept=1; add_vertex=0, poly_init=0, poly_vec=0, but poly_default=1. `Polygon2D() = default` at nscad/include/nscad/geometry.hpp:543 is implicitly noexcept. Detail in section 9.1. |
| :43 | No numeric function returns KernelError | VERIFIED | geometry.hpp:297-346, 357-359, 364-390, 451-452; Point.cpp:11-31; Bounds.cpp:11-80 |
| :45 | try_consume semantics (wipe on overshoot, units==0 always succeeds, success never clears overflow, sticky flag after a public write) | VERIFIED | nscad/include/nscad/geometry.hpp:49-53; verifier probe: zero_ok=1 rem=1000000 ov=0; exact_ok=1 rem=0 ov=0; more_ok=0 rem=0 ov=1; zero_on_empty=1 ov_sticky=1; wipe ok=0 rem=0 ov=1; size_max ok=0 rem=0 ov=1; overflow_not_cleared ok=1 rem=9 ov=1 |
| :47 | to_string covers 0..54, other uint8_t values return "Unknown" | VERIFIED | geometry.hpp:178-271 (no default case, falls to `return "Unknown"`); verifier sweep: match=55 miss=0, code55=Unknown, code255=Unknown |
| :49 | operator+ / - / unary - / * are plain IEEE, no rejection, source preserved, overflow to Inf | VERIFIED | geometry.hpp:297-300; verifier: add_overflow x=inf y=-inf, addas_overflow same |
| :51 | operator/ returns {+0,+0} for +0, -0, NaN and +/-Inf; preserves source; tiny finite divisor overflows | VERIFIED | geometry.hpp:302-309; verifier: div_qnan/snan/pinf/ninf/zero/negzero all {+0,+0}; div_preserves_source=1; div_tiny fe_overflow=1 |
| :53 | operator+= / -= / *= same arithmetic, overwrite *this | VERIFIED | geometry.hpp:310-312 |
| :55 | operator/= guards only FP_ZERO; NaN and +/-Inf fall through; sign and flag results as listed | VERIFIED | geometry.hpp:313-320, comment at :314-317; verifier: divas_qnan {NaN,NaN} fe_invalid=0; divas_snan {NaN,NaN} fe_invalid=1; divas_pinf {-0,+0}; divas_ninf {+0,-0}; divas_zero and divas_negzero {+0,+0} fe_divbyzero=0; divas_tiny fe_overflow=1 |
| :57 | dot / cross are IEEE with no rejection | VERIFIED | geometry.hpp:322-323 |
| :59 | length_sq is x*x+y*y and overflows to +Inf | VERIFIED | geometry.hpp:324 |
| :61 | length is std::sqrt(length_sq()), +Inf on square overflow | VERIFIED | geometry.hpp:325; verifier: len1e200 inf=1 sign=0 |
| :63 | exact_equal uses ==; +0 equals -0; NaN != NaN; +Inf == +Inf; not an equivalence | VERIFIED | geometry.hpp:331-340; verifier: exact_inf_self=1 exact_nan_self=0 exact_pos0_neg0=1 |
| :65 | nearly_equals is L-infinity, inclusive at finite tol, negative/NaN tol false, +Inf tol true for far finite points and Inf-vs-origin, Inf-vs-itself false | VERIFIED | Point.cpp:11-13; verifier: near_same=1 near_neg_tol=0 near_nan_tol=0 near_pinf_tol_far=1 near_ninf_tol=0 near_pos0_neg0=1 near_inf_self_finite=0 near_inf_self_pinf=0 near_inf_origin_pinf=1 |
| :65 | "Measured flag block was all zeros" | VERIFIED | Verifier reproduced the audit's own call set in isolation: block_A fe_invalid=0 fe_divbyzero=0 fe_overflow=0 fe_underflow=0. See addition 10.1 for a case the audit's block did not cover. |
| :67 | normalized uses inclusive policy::is_zero; NaN/Inf behavior; overflow path returns the {+0,+0} sentinel | VERIFIED | Point.cpp:15-21; nscad/include/nscad/policy.hpp:126-128; verifier: norm_at_eps {+0,+0}, norm_past_eps {1,0}, norm_nan {NaN,NaN}, norm_inf {NaN,+0}, norm1e200 {+0,+0} |
| :69 | perpendicular returns {-y,x}, bit-exact | VERIFIED | geometry.hpp:344; verifier: perp x=0x1.c9c38p+24 y=0x1.7d784p+26 |
| :71 | distance_to_sq is (dx*dx)+(dy*dy) | VERIFIED | Point.cpp:27-31 |
| :73 | distance_to is std::sqrt of distance_to_sq | VERIFIED | Point.cpp:23-25 |
| :75 | free operator*(double, Point2D) equals the member form, source preserved | VERIFIED | geometry.hpp:357-359; verifier scalar_commutative=1 |
| :77 | Bounds2D default constructor: empty=true, min=max={0,0} | VERIFIED | geometry.hpp:364-368 |
| :79 | Bounds2D(Point,Point) orders with min/max then forces empty on any non-finite corner; no FE_INVALID; such a box intersects nothing | VERIFIED | Bounds.cpp:11-22; verifier: ctor_flags all 0; ctor_nan_empty=1 ctor_inf_empty=1 ctor_nan_intersects=0 ctor_width=0x0p+0 |
| :81 | is_empty returns the public flag; a zero-area finite box is not empty | VERIFIED | geometry.hpp:372; verifier: point_box empty=0 width=0x0p+0 |
| :83 | width/height/area return +0 when empty; a poisoned non-empty box yields NaN | VERIFIED | geometry.hpp:373-375; verifier: full_nan width=nan height=nan area=nan; one_nan_max width=nan |
| :85 | center returns {0,0} when empty; comment at :376-377 requires the caller check | VERIFIED | geometry.hpp:376-380; verifier: default center=0x0p+0,0x0p+0 |
| :87 | reset sets min=max={0,0}, empty=true | VERIFIED | geometry.hpp:382; verifier: reset empty=1 minx=0x0p+0 maxx=0x0p+0 |
| :89 | expand(Point) ignores a non-finite point with no write and no flag; empty box becomes the point | VERIFIED | Bounds.cpp:24-37; verifier: expand_pt_nan_flags all 0, expand_pt_nan_empty=1, after_finite min=(1,2) max=(1,2) |
| :91 | expand(Bounds) returns on other.empty, copies other onto an empty receiver without a finiteness check, otherwise expands both corners | VERIFIED | Bounds.cpp:39-49; verifier: expand_box_copy empty=0 finite_min=0 finite_max=0 intersects_unit=1 contains_origin=0 contains_nanpt=0; expand_poison_onto_finite unchanged=1 |
| :93 | contains(Point): false when empty, inclusive per axis with GEOMETRIC_TOLERANCE, false for NaN/Inf points, no write | VERIFIED | Bounds.cpp:53-59; verifier: contains_nan=0 contains_inf=0 |
| :95 | contains(Bounds): false if either is empty; NaN box contains neither the origin nor itself | VERIFIED | Bounds.cpp:61-67; verifier: full_nan contains_unit=0 contains_self=0 contains_origin=0 |
| :97 | intersects: false if either is empty; false only on strict separation beyond tol; gap equal to the double 1e-6 still intersects | VERIFIED | Bounds.cpp:69-80; verifier intersects_gap at edge 0: last_true=0x1.0c6f7a0b5ed8dp-20, first_false=0x1.0c6f7a0b5ed8ep-20, touch0=1 far=0 |
| :97 | "A non-empty box with a NaN corner ... returns true against every finite box" | CONTRADICTED (over-broad) | Verifier probe 3: full_nan (all four coordinates NaN) intersects_unit=1 far_left=1 far_right=1, but one_nan_max / one_nan_min / nan_x_both all return far_left=0 far_right=0. Detail in section 9.2. |
| :99 | deg_to_rad is d*PI/180; NaN stays NaN; +Inf stays +Inf | VERIFIED | geometry.hpp:451; verifier: deg_nan nan=1 deg_inf inf=1 sign=0 |
| :101 | rad_to_deg is r*180/PI; NaN stays NaN; -Inf stays -Inf | VERIFIED | geometry.hpp:452; verifier: rad_nan nan=1 rad_ninf inf=1 sign=1 |
| :103-108 | Polygon2D default / initializer_list / vector / size / empty / operator[] / add_vertex as described | VERIFIED | geometry.hpp:539-553; verifier: default empty=1 size=0; add_nan size=1 x_nan=1; init size=3 x0=0x1p+0 y2=0x1.8p+2; move size=1 x=0x1p+3 src_size=0 (with std::move) |
| :110 | Data-only types at the cited lines | VERIFIED | Vertex2D geometry.hpp:350, BulgeArc :397, BulgeKind :412, TextHAlign :278, TextVAlign :284, KernelError :58, ClipLineResult :437 |
| :112 | Constants at geometry.hpp:30-42; aliases; MAX_COORDINATE is the exact double 1e8; depths 64; budget 1000000 | VERIFIED | geometry.hpp:30-42; policy.hpp:17, :26, :27; verifier: MAX_EXPLODE_DEPTH=64 MAX_RESOLVE_DEPTH=64 DEFAULT_RESOLVE_BUDGET=1000000, MAX_COORDINATE bits=4197d78400000000 eq1e8=1 |
| :112 | KernelError values 0..54 and the text-alignment DXF numbers | VERIFIED | geometry.hpp:58-176, :278-289; verifier: KernelError_max=54, TextHAlign L=0 C=1 R=2, TextVAlign B=0 Bo=1 M=2 T=3 |

## 5. Measurements (internal.md:148-253)

Every row below was recomputed with the verifier's own oracle and own program. "identical" means the
verifier reproduced the audit's printed value exactly (same hex, same cr flag, same abs_err and ulp).

### 5.1 Constants and angles (internal.md:154-165)

| internal.md | Audit value | Verifier value | Verdict |
| --- | --- | --- | --- |
| :154 | PI cr=1 abs_err=1.22465e-16 ulp=0.2758, bits 400921fb54442d18 | identical | VERIFIED |
| :155 | TWO_PI cr=1 abs_err=2.44929e-16 ulp=0.2758, == 2*PI | identical, eq_2PI=1 | VERIFIED |
| :156 | GEOMETRIC_TOLERANCE cr=1 abs_err=4.52519e-23 ulp=0.2137, prints 9.9999999999999995e-07 | identical | VERIFIED |
| :157 | EPSILON cr=1 abs_err=6.22816e-26 ulp=0.3012 | identical | VERIFIED |
| :158 | MAX_COORDINATE bit-exact 100000000 | identical | VERIFIED |
| :159 | deg_to_rad(180) bit-exact with stored PI, cr=1 ulp=0.2758 | identical, eq_PI=1 | VERIFIED |
| :160 | deg_to_rad(90/45/-90) cr=1 ulp=0.2758, abs_err 6.12323e-17 / 3.06162e-17 / 6.12323e-17 | identical | VERIFIED |
| :161 | deg_to_rad(0) bit-exact 0 | identical | VERIFIED |
| :162 | deg_to_rad(1e8) cr=0 abs_err=3.05086e-10 ulp=1.3103, displacement 3.05086e-2 m, about 30509 times GEOMETRIC_EPS | identical; ratio_to_eps=30508.6 | VERIFIED |
| :163 | rad_to_deg(PI) is the bit pattern of 180; cr=1 abs_err=7.01671e-15 ulp=0.2469 | identical, eq180=1 | VERIFIED |
| :164 | rad_to_deg(deg_to_rad(45)) bit-exact 45 | identical, eq45=1 | VERIFIED |
| :165 | NaN and Inf propagation through both conversions | identical | VERIFIED |

### 5.2 Point length, distance, normalize (internal.md:169-181)

| internal.md | Audit value | Verifier value | Verdict |
| --- | --- | --- | --- |
| :169 | (3,4): length 5, length_sq 25, distance 5, distance_sq 25, all bit-exact | identical | VERIFIED |
| :170 | normalized(3,4) x cr=1 ulp=0.2000 abs_err=2.22045e-17, y cr=1 ulp=0.4000 abs_err=4.44089e-17, result length bit-exact 1 | identical | VERIFIED |
| :171 | normalized(1,1) cr=0 abs_err=6.26858e-17 ulp=0.5646 | identical, bits 3fe6a09e667f3bcc | VERIFIED |
| :172 | length and distance of (1e8,1e8) cr=1 abs_err=1.05961e-08 ulp=0.3555; length_sq bit-exact 2e16 | identical | VERIFIED |
| :173 | distance of one ulp (2^-26) at 1e8 bit-exact 1.4901161193847656e-08 | identical, eq_2^-26=1 | VERIFIED |
| :174 | length(0.1,0.2) cr=1 abs_err=9.55379e-18 ulp=0.3442 | identical | VERIFIED |
| :175 | normalized({0,-0}) = {+0,+0} | identical | VERIFIED |
| :176 | normalized({GEOMETRIC_EPS,0}) = {+0,+0}; one ulp past = {1,0} bit-exact | identical | VERIFIED |
| :177 | length(GEOMETRIC_EPS,GEOMETRIC_EPS) cr=1 abs_err=4.03423e-23 ulp=0.1905; normalized x cr=1 abs_err=4.83365e-17 ulp=0.4354; nearly_equals(origin) true and the normalized vector is not zero | identical under the audit's stored-double reference | VERIFIED |
| :178 | Axis point at GEOMETRIC_EPS is nearly the origin and normalizes to zero; one ulp past is not nearly the origin | identical (axis_eps nearly_origin=1 norm_zero=1 past_nearly_origin=0) | VERIFIED |
| :179 | Square overflow threshold "axis and both components: first collapsing magnitude 2^512, previous finite square 2^511" | axis: first collapse exactly 0x1p+512, true last finite value 0x1.fffffffffffffp+511. both components: first collapse 0x1.6a09e667f3bcdp+511, about 2^511.5 | CONTRADICTED for the both-components variant (section 9.3); axis variant VERIFIED |
| :179 | length(1e200,0) is +Inf; the finite truth is 0x1.4e718d7d7625ap+664 | identical (truth_bits=6974e718d7d7625a, exponent 664, significand 1.4e718d7d7625a) | VERIFIED |
| :180 | normalized({NaN,0}) = {NaN,NaN}; normalized({+Inf,0}) = {NaN,+0} | identical | VERIFIED |
| :181 | length(1e-200) = 0 and normalized is {+0,+0} | identical | VERIFIED |

### 5.3 Division (internal.md:183-193)

| internal.md | Audit value | Verifier value | Verdict |
| --- | --- | --- | --- |
| :183 | "point (-3,4) unless noted" | The 1e-320 row at :191 is not noted and the driver used (1,-2) at driver.cpp:488 and :490 | CONTRADICTED (section 9.4) |
| :185 | / qNaN {+0,+0} flags 0; /= qNaN {NaN,NaN} FE_INVALID=0 | identical | VERIFIED |
| :186 | / sNaN {+0,+0} FE_INVALID=1; /= sNaN {NaN,NaN} FE_INVALID=1 | identical | VERIFIED |
| :187 | / +Inf and -Inf {+0,+0} flags 0; /= +Inf {-0,+0}; /= -Inf {+0,-0} | identical | VERIFIED |
| :188 | / and /= by +0 and -0 both {+0,+0}, FE_DIVBYZERO=0 | identical | VERIFIED |
| :189 | ({NaN,1})/0 and /=0 both {+0,+0} | identical | VERIFIED |
| :190 | ({+Inf,-4})/+Inf: / is {+0,+0}, /= is {NaN,-0} | identical | VERIFIED |
| :191 | Both operators by 1e-320 give (+Inf,-Inf), FE_OVERFLOW=1, and agree | identical for the source point (1,-2) actually used | VERIFIED (value); source point CONTRADICTED |
| :192 | (1,1)/3 x cr=1 abs_err=1.85037e-17 ulp=0.3333 | identical | VERIFIED |
| :193 | operator/ does not modify the source | identical (div_preserves_source=1) | VERIFIED |

### 5.4 Other point arithmetic (internal.md:197-204)

| internal.md | Audit value | Verifier value | Verdict |
| --- | --- | --- | --- |
| :197 | (0.1,0.2)+(0.3,0.4): x cr=1 ulp=0.5000 abs_err=2.77556e-17, y cr=1 ulp=0.5000 abs_err=5.55112e-17 | identical | VERIFIED |
| :198 | (3,4)-(2.5,6.5) bit-exact 0.5 and -2.5 | identical | VERIFIED |
| :199 | unary minus of {+0,-0} is {-0,+0} | identical | VERIFIED |
| :200 | perpendicular(1e8,-3e7) bit-exact (3e7,1e8); dot 0; cross 1.09e16 equal to length_sq | identical, cross_eq_len_sq=1 | VERIFIED |
| :201 | small perpendicular dot bit-exact 0; cross cr=0 abs_err=4.16334e-18 ulp=0.6000 | identical | VERIFIED |
| :202 | dot(self) 1.09e16 and cross(self) 0 bit-exact | identical | VERIFIED |
| :203 | scalar * commutative; += then -= restores bits at 1e8 | identical | VERIFIED |
| :204 | (1e308,-1e308)+=(1e308,-1e308) = (+Inf,-Inf) | identical | VERIFIED |

### 5.5 nearly_equals (internal.md:208-212)

| internal.md | Audit value | Verifier value | Verdict |
| --- | --- | --- | --- |
| :208 | same/neg-tol/NaN-tol/+Inf-tol-far/-Inf-tol/+0-vs-0 results | identical | VERIFIED |
| :209 | flag block after those calls all zeros | identical (block_A all 0) | VERIFIED |
| :210 | +Inf vs itself false at finite tol and at +Inf tol; +Inf vs origin true at +Inf tol; exact_equal(+Inf,+Inf) true | identical | VERIFIED |
| :211 | NaN point vs itself false, FE_INVALID=0 | identical (block_B all 0) | VERIFIED |
| :212 | dx == 1e-6 true, one ulp past false | identical | VERIFIED |

### 5.6 Bounds (internal.md:216-235)

| internal.md | Audit value | Verifier value | Verdict |
| --- | --- | --- | --- |
| :216 | NaN constructor flags 0, empty, intersects(unit) false, width +0; Inf constructor empty | identical | VERIFIED |
| :217 | expand(Point) of NaN: flags 0, stays empty; then (1,2); later Inf ignored | identical | VERIFIED |
| :218 | empty receiver.expand(poison): empty=0, corners non-finite, intersects(unit)=1, contains(origin)=0, contains(NaN point)=0 | identical | VERIFIED |
| :219 | poison itself: intersects(unit) and unit.intersects(poison) both 1; contains(origin)=0; contains(self)=0 | identical | VERIFIED |
| :220 | expand(poison) onto a finite unit box: unchanged=1 | identical | VERIFIED |
| :221 | one NaN max corner copied onto an empty receiver: empty=0, intersects(unit)=1, contains(origin)=0, max not finite | identical | VERIFIED |
| :222 | default empty: center {+0,+0}, width/height/area +0, contains(origin)=0, contains(empty)=0, intersects(unit)=0 | identical | VERIFIED |
| :223 | point box: not empty, width +0, contains the point, contains a point at L-inf distance 1e-6, not one ulp past | identical | VERIFIED |
| :224 | center of [0.1,0.2]x[0.3,0.4]: x cr=1 ulp=0.5000 abs_err=1.38778e-17, y cr=1 ulp=0.5000 abs_err=2.77556e-17 | identical | VERIFIED |
| :225 | center of [1e8, nextafter(1e8)]: cr=1 abs_err=7.45058e-09 ulp=0.5000 | identical | VERIFIED |
| :226 | area of [0,1e8]^2 bit-exact 1e16; area of [0,0.1]^2 cr=1 abs_err=8.32667e-19 ulp=0.4800 | identical | VERIFIED |
| :227 | unit box width and height bit-exact 1 | identical | VERIFIED |
| :228 | reset: empty, min=max=+0 | identical | VERIFIED |
| :229 | contains max edge at 0: last inside the double 1e-6, first outside nextafter, on-edge true, abs_err 4.52519e-23 m | identical | VERIFIED |
| :230 | contains max edge at 1e8: last inside 0x1.7d78400000043p+26, abs_err_m=1.6222e-09 | identical (1.62220e-09) | VERIFIED |
| :231 | contains min edge at 0: abs_err 4.52519e-23; at -1e8: abs_err_m=1.6222e-09 | identical | VERIFIED |
| :232 | intersects gap at 0: last true gap the double 1e-6, touch at 0 intersects, gap 1e-3 does not, abs_err 4.52519e-23 | identical | VERIFIED |
| :233 | intersects gap at 1e8 and -1e8: abs_err_m=5.82838e-09, touch at 0 still intersects | identical at both signs | VERIFIED |
| :234 | contains(NaN point)=0, contains(Inf point)=0 | identical | VERIFIED |
| :235 | contains(equal box)=1, extended by 1e-6=1, one ulp past=0, empty other=0 | identical | VERIFIED |

### 5.7 ResolveBudget, to_string, polygon (internal.md:239-253)

| internal.md | Audit value | Verifier value | Verdict |
| --- | --- | --- | --- |
| :239-245 | Seven try_consume rows | all seven identical | VERIFIED |
| :249 | codes 0..54 give 55 matches and 0 misses; 55 and 255 return "Unknown"; CoordinateOutOfRange contains "1e8" | identical | VERIFIED |
| :250 | default polygon empty, size 0 | identical | VERIFIED |
| :251 | add_vertex({NaN,1e9}) accepted, size 1, x is NaN | identical | VERIFIED |
| :252 | initializer_list of three points: size 3, values bit-exact | identical | VERIFIED |
| :253 | move-constructed from one vertex: size 1, x=8, source size 0 | identical with std::move (src_size=0) | VERIFIED |

## 6. Findings (internal.md:255-299)

### GP-1 DEFECT, operator/ and operator/= disagree on non-finite divisors (internal.md:257-261) - VERIFIED

Source evidence: nscad/include/nscad/geometry.hpp:302-309 returns {0.0,0.0} for a divisor that is
+0, -0, NaN or beyond +/-max; nscad/include/nscad/geometry.hpp:313-320 guards only FP_ZERO and
divides NaN and +/-Inf. The comments at :301 and :314-317 document the split.

Verifier reproduction on (-3,4): / qNaN {+0,+0} flags 0, /= qNaN {NaN,NaN} FE_INVALID=0; / +Inf
{+0,+0}, /= +Inf {-0,+0}; / -Inf {+0,+0}, /= -Inf {+0,-0}; / sNaN {+0,+0} FE_INVALID=1, /= sNaN
{NaN,NaN} FE_INVALID=1; ({+Inf,-4})/+Inf is {+0,+0} and the compound form is {NaN,-0}.

Supporting sub-claims:
- internal.md:261 "operator/ by zero returning {0,0} ... pinned by geometry_primitives.cpp:125-127" - VERIFIED
  (nscad/tests/geometry/geometry_primitives.cpp:125-127).
- internal.md:261 "That test does not cover operator/=" - VERIFIED (no "/=" occurrence exists anywhere
  in nscad; the only hits are the definition at geometry.hpp:313 and its body at :319).
- internal.md:261 "The index shows 0 direct callers and 0 direct tests of operator/=" - VERIFIED
  (query_index.py --impact operator/=: Direct Callers (0), Direct Tests (0), Transitive Tests (0)).
- internal.md:261 "Both operators agree on 0, -0, and on overflow of a tiny finite divisor" - VERIFIED.
- internal.md:261 "Callers that were inspected do not pass a non-finite divisor" - INSUFFICIENT_EVIDENCE
  (the verifier did not inspect all 18 operator/ call sites reported by the index).

### GP-2 DEFECT, nearly_equals(+Inf) is not a geometric predicate (internal.md:263-267) - VERIFIED

Source evidence: nscad/src/geometry/Point.cpp:11-13 compares abs(dx) <= tolerance with no finiteness
guard on the tolerance or on either point. Verifier reproduction: origin nearly_equals (1e8,-1e8) at
tol +Inf is true; an Inf point nearly_equals the origin at tol +Inf is true; the same Inf point does
not nearly_equal itself at a finite tol or at +Inf tol; exact_equal of that Inf point with itself is
true; negative, NaN and -Inf tolerances return false; dx == 1e-6 is true and one ulp past is false.

Supporting sub-claims:
- internal.md:267 "No inspected test passes a non-finite tolerance" - VERIFIED. A sweep of
  nscad/tests for nearly_equals shows only finite tolerances (default, 1e-6, 1e-9, 1e-12, 0.0,
  policy::GEOMETRIC_EPS, kPointTol, slack, tol). The non-finite tolerances in
  nscad/tests/geometry/transform2d_basics.cpp:353-355 target Transform2D::nearly_equals, not Point2D.
- internal.md:267 "Inspected call sites pass the default or policy::GEOMETRIC_EPS (Grip, Entity,
  PolygonSlice, PolygonBoolean, DatabaseValidation, Dimension, edit_guards, PolygonValidate)" -
  VERIFIED. The production call sites are exactly those eight modules
  (Grip.cpp:318,461; Entity.cpp:161; PolygonSlice.cpp:33; PolygonBoolean.cpp:1465,1470;
  DatabaseValidation.cpp:207,212,509,572; Dimension.cpp:385,644,849; edit_guards.hpp:34;
  PolygonValidate.cpp:218,225) and none passes a non-finite tolerance.
- internal.md:28 "Matrix nearly_equals rejects a non-finite epsilon" - VERIFIED
  (nscad/src/geometry/Transform2D.cpp:209-212).

### GP-3 DEFECT, a non-empty NaN box intersects every finite box (internal.md:269-275) - VERIFIED with a scope correction

Source evidence: nscad/src/geometry/Bounds.cpp:69-80 rejects only on ordered '<' comparisons, so a
NaN coordinate makes every separation test false. nscad/src/geometry/Bounds.cpp:43-45 copies another
box onto an empty receiver with no finiteness check. The constructor (Bounds.cpp:15-21) and
expand(Point) (Bounds.cpp:26) cannot create the state. min_pt, max_pt and empty are public
(geometry.hpp:364-366).

Verifier reproduction: poison (empty=false, both corners NaN) intersects(unit)=1 and
unit.intersects(poison)=1, contains(origin)=0, contains(self)=0; an empty receiver that expands the
poison box keeps empty=0, non-finite corners, intersects(unit)=1, contains(origin)=0,
contains(NaN point)=0; expanding the poison box onto a finite unit box leaves it unchanged=1; a
single NaN max corner copied onto an empty receiver gives empty=0, intersects(unit)=1,
contains(origin)=0, max not finite.

Scope correction: the Contracts sentence at internal.md:97 generalizes this to "a NaN corner" and is
CONTRADICTED (section 9.2). The GP-3 finding as measured and as titled ("NaN box") is correct.

- internal.md:275 "bounds_non_finite.cpp:17-36 locks the constructor" - VERIFIED
  (nscad/tests/input_gate/bounds_non_finite.cpp:17-39; the second case ends at line 39).
- internal.md:275 "geometry_non_finite.cpp:121-132 locks expand(Point)" - VERIFIED
  (nscad/tests/input_gate/geometry_non_finite.cpp:121-133).
- internal.md:275 "Neither constructs a non-empty NaN box" - VERIFIED by reading both files.

### GP-4 DEFECT, normalized() of a huge finite vector is {0,0} (internal.md:277-281) - VERIFIED, one measurement corrected

Source evidence: nscad/src/geometry/Point.cpp:15-21 with nscad/include/nscad/geometry.hpp:324-325.
For |component| >= 2^512 the square overflows, length() is +Inf, policy::is_zero(+Inf) is false
(nscad/include/nscad/policy.hpp:126-128) and x/Inf returns 0.

Verifier reproduction: on one axis the first collapsing magnitude is exactly 0x1p+512 and the largest
non-collapsing value is 0x1.fffffffffffffp+511 (2000 single-ULP steps below all finite, 2000 above all
collapsing). length(1e200,0) is +Inf while the finite truth is 0x1.4e718d7d7625ap+664. normalized
returns {+0,+0}, the same bits as the short-vector sentinel.

Corrected sub-claim: internal.md:279 "Measured first collapse 0x1p+512, previous value 0x1p+511, on
one axis and on both" and internal.md:179 are CONTRADICTED for the both-components variant
(section 9.3). The defect itself is unaffected.

- internal.md:281 "Inside the envelope this does not fire ... length_sq(1e8,1e8) bit-exact 2e16, length
  cr=1 0.3555 ulp abs_err=1.05961e-08" - VERIFIED.
- internal.md:281 "Callers of normalized() ... Constraint.cpp:130, :146, :163, and the polygon-offset
  chord use reported by the index" - VERIFIED for the listed sites
  (nscad/src/constraint/Constraint.cpp:130, :146, :163; index reports
  nscad/src/polygon/PolygonOffset.cpp:293 compute_corners). See addition 10.2 for further sites the
  audit did not list.
- internal.md:281 "The function itself does not distinguish 'too short' from 'square overflowed'" -
  VERIFIED (Point.cpp:17-20 has one branch only).

### GP-C1 CONTRACT, L-infinity nearly_equals versus Euclidean normalized (internal.md:283-285) - VERIFIED

Verifier: (GEOMETRIC_EPS, GEOMETRIC_EPS) nearly_equals(origin)=1 and norm_is_zero=0, Euclidean length
0x1.7ba004188699p-20; an axis vector of length GEOMETRIC_EPS does both. The test pin at
nscad/tests/geometry/geometry_primitives.cpp:631-642 confirms the inclusive rule.

### GP-N1 NOTE, deg_to_rad(1e8) is 1.31 ulp off (internal.md:287-289) - VERIFIED

Verifier: cr=0, abs_err=3.05086e-10 rad, ulp=1.3103, displacement at radius 1e8 = 3.05086e-02 m,
ratio to GEOMETRIC_EPS = 30508.6. Index: deg_to_rad has 0 production callers. rad_to_deg(deg_to_rad(45))
is bit-exact 45 and deg_to_rad(180) is bit-exact with stored PI.

### GP-D1 DOC, stale operator== comment (internal.md:291-293) - VERIFIED

nscad/include/nscad/geometry.hpp:291-292 carries the "EXACT operator== (strict-weak-ordering)"
comment. No operator== exists for Point2D: a sweep of nscad/include found only
nscad/include/nscad/transform2d.hpp:180 (Transform2D) and the two comments at geometry.hpp:291 and
:329. exact_equal is at geometry.hpp:331-340 and returns false for NaN versus NaN
(verifier exact_nan_self=0), so it is not an equivalence on all doubles.

### GP-D2 DOC, file comments claim operators they do not own (internal.md:295-299) - VERIFIED

nscad/src/geometry/Point.cpp:1-3 claims operator+, operator-, operator*, operator/, nearly_equals,
distance_to, length, normalized; the file defines only nearly_equals, normalized, distance_to and
distance_to_sq (Point.cpp:11-31), while the operators are inline at geometry.hpp:297-309 and length at
geometry.hpp:325. nscad/src/geometry/Bounds.cpp:1-4 claims reset, which is inline at
geometry.hpp:382; the file defines the two-point constructor, both expand overloads, both contains
overloads and intersects (Bounds.cpp:11-80).

## 7. Lessons checked (internal.md:19-33)

| internal.md | Lesson | Verdict | Evidence |
| --- | --- | --- | --- |
| :23 | LES-POLICY-004 applies to geometry-primitives | VERIFIED | lessons.md:139 lists geometry-primitives in Applies To |
| :23 | normalized() uses the inclusive policy::is_zero boundary, pinned at geometry_primitives.cpp:631 | VERIFIED | Point.cpp:17; policy.hpp:126-128; nscad/tests/geometry/geometry_primitives.cpp:631-642 |
| :24 | LES-POLICY-005 no match, no area-versus-length comparison in these three files | VERIFIED | geometry.hpp, Point.cpp and Bounds.cpp contain no area/length tolerance comparison; contains/intersects use the linear GEOMETRIC_TOLERANCE (Bounds.cpp:57-58, :65-66, :73, :76) |
| :25 | LES-POLICY-008 method | VERIFIED | Flags below were re-measured at -O2 with volatile inputs; the -O0 and -O2 driver runs are byte-identical |
| :26 | LES-POLICY-010 holds, edges at +/-1e8 miss a true 1e-6 expansion by at most 5.82838e-9 m | VERIFIED | Verifier: contains 1.62220e-09 m, intersects 5.82838e-09 m at both signs |
| :27 | LES-POLICY-012 out of unit; Constraint.cpp:127 and :143 use strict < then call normalized() | VERIFIED | nscad/src/constraint/Constraint.cpp:127 and :143 use length_sq() < policy::MIN_LEN_SQ; :130 and :146 call normalized() |
| :28 | LES-GEOMETRY-003 match on the point predicate | VERIFIED | Transform2D.cpp:209-212 rejects a non-finite eps; Point.cpp:11-13 does not |
| :29 | LES-GEOMETRY-004 partial match | VERIFIED | Bounds.cpp:11-22 and :24-37 force empty or ignore; Bounds.cpp:43-45 copies without a check |
| :30 | LES-INTERNAL-001 no match; exact_equal uses == | VERIFIED | geometry.hpp:336; verifier exact_nan_self=0 |
| :31 | LES-INTERNAL-002 match; finite sentinel {0,0} from operator/ and the normalized overflow path | VERIFIED | geometry.hpp:307; Point.cpp:18 and :20 |
| :32 | LES-MATH-001 checked, not reproduced; TWO_PI error 2.44929e-16, 0.2758 ulp | VERIFIED | Verifier TWO_PI abs_err=2.44929e-16 ulp=0.2758; matches the magnitude quoted in lessons.md:247 |
| :33 | LES-MATH-009 listing duty; std::sqrt at geometry.hpp:325 and Point.cpp:24 | VERIFIED | geometry.hpp:325; Point.cpp:24 |

## 8. Tests inspected (internal.md:313-328)

| internal.md | Claim | Verdict | Evidence |
| --- | --- | --- | --- |
| :315 | No inspected test contradicts the measurements | VERIFIED | Every pinned contract below was re-read and agrees |
| :315 | No test locks GP-1's compound side, GP-2's non-finite tolerance, or GP-3's non-empty NaN box | VERIFIED | No "/=" in nscad; no non-finite tolerance passed to Point2D::nearly_equals; neither input_gate file constructs a non-empty NaN box |
| :319 | geometry_primitives.cpp:125-127 pins operator/ by 0.0 to {0,0} | VERIFIED | nscad/tests/geometry/geometry_primitives.cpp:125-127 |
| :320 | geometry_primitives.cpp:110-123 pins finite exact_equal and nearly_equals including the 1e-6 vs 1e-7 boundary | VERIFIED | same file :110-130, boundary at :122-123 |
| :321 | geometry_primitives.cpp:631-640 pins normalized at GEOMETRIC_EPS and one ulp past | VERIFIED | same file :631-642 |
| :322 | geometry_primitives.cpp:621-628 pins normalized({0,0}) == {0,0} | VERIFIED | same file :621-629 |
| :323 | geometry_primitives.cpp:8-38 and :41-71 exercise finite arithmetic and a finite box with 1e-9 tolerances | VERIFIED | same file :8-39 and :41-72; tolerances are 1e-9. Note: the largest error measured in this unit (1.06e-8 at 1e8) is above 1e-9, but those two tests use small-magnitude inputs where the measured errors are far below 1e-9. |
| :324 | geometry_primitives.cpp:133-134 compares deg_to_rad(180) with PI within 1e-12; rad_to_deg(PI) within 1e-9 of 180 | VERIFIED | same file :133-134; verifier confirms the values are bit-exact and the rad_to_deg return is the bit pattern of 180 |
| :325 | geometry_primitives.cpp:644-662 pins empty contains nothing and expand(empty) leaves a finite box | VERIFIED | same file :644-663 |
| :326 | bounds_non_finite.cpp:17-36 pins the constructor; :41-67 goes through CadDatabase | VERIFIED | nscad/tests/input_gate/bounds_non_finite.cpp:17-39 (constructor cases) and :41-67 (CadDatabase cases) |
| :327 | geometry_non_finite.cpp:121-132 pins expand(Point) | VERIFIED | nscad/tests/input_gate/geometry_non_finite.cpp:121-133 |
| :328 | test_error_contract.cpp:10-90 pins KernelError integers 0..54, unique names and "1e8" | VERIFIED | nscad/tests/test_error_contract.cpp:10-72, :74-85, :87-92; the "1e8" assertion is at :89 |

## 9. Contradictions in detail

### 9.1 internal.md:43 - the default Polygon2D constructor is noexcept

Claim: "Every function below is noexcept except Polygon2D::add_vertex and the Polygon2D constructors,
which can throw from std::vector."

Verifier noexcept probe result: poly_default=1, poly_init=0, poly_vec=0, add_vertex=0. The declared
constructors at nscad/include/nscad/geometry.hpp:544 and :545 carry no noexcept specification, but
`Polygon2D() = default` at geometry.hpp:543 receives an implicit noexcept specification because
std::vector's default constructor is noexcept. The audit's blanket exception for "the Polygon2D
constructors" is therefore one constructor too broad.

Impact: none. No finding, measurement or contract in the report depends on it.

### 9.2 internal.md:97 - intersects fails open only for a fully NaN box

Claim: "A non-empty box with a NaN corner fails every '<' test, so the function returns true against
every finite box."

Verifier probe 3 against a unit box, a far-left box at -1e8 and a far-right box at +1e8:

| Box state (empty=false) | intersects(unit) | intersects(far_left) | intersects(far_right) |
| --- | --- | --- | --- |
| min and max both NaN on both axes | 1 | 1 | 1 |
| max_pt.x NaN only | 1 | 0 | 0 |
| min_pt.x NaN only | 1 | 0 | 0 |
| both x coordinates NaN, y finite | 1 | 0 | 0 |

Reason: nscad/src/geometry/Bounds.cpp:73-78 has four ordered tests. A single NaN coordinate silences
only the tests that read it; the remaining finite comparisons still reject a distant box.

Impact: the GP-3 defect (a fully NaN non-empty box intersects everything) stands as measured and as
titled at internal.md:269. The generalization at internal.md:97 should be narrowed to "a box whose
four compared coordinates are all NaN".

### 9.3 internal.md:179 and :279 - the both-components collapse threshold is not 2^512

Claim: "Square overflow threshold, axis and both components: first collapsing magnitude 2^512
(0x1p+512), previous finite square 2^511" and "Measured first collapse 0x1p+512, previous value
0x1p+511, on one axis and on both."

Verifier bisection result:
- one axis: first collapsing magnitude 0x1p+512, last non-collapsing 0x1.fffffffffffffp+511 (adjacent doubles).
- both components: first collapsing magnitude 0x1.6a09e667f3bcdp+511, last non-collapsing
  0x1.6a09e667f3bccp+511 (adjacent doubles), about 2^511.5, a factor of sqrt(2) below the reported
  2^512. At 2^511 the both-components vector does not collapse; at 2^512 it does.

Cause: the audit's driver scans by doubling (driver.cpp:421-433 for the axis case and driver.cpp:436-448
for the both case, with collapse_x *= 2.0 and both *= 2.0), so it can only report powers of two and its
"prev" value is the previous power of two, not the last non-collapsing double.

Impact: the GP-4 defect is unaffected (normalized() of a huge finite vector still returns {0,0} on
both paths). The measurement row overstates the both-components threshold by a factor of about 1.414.

### 9.4 internal.md:183 and :191 - the tiny-divisor row uses a different source point

Claim: "Division, point (-3,4) unless noted" and "Both operators by 1e-320: (+Inf,-Inf)".

The 1e-320 row is not noted as an exception, and the audit's own driver uses the point (1,-2) for
that row (driver.cpp:488 and :490, div_value(Point2D{vd(1.0), vd(-2.0)}, 1e-320)). Verifier:

    div_tiny_(1,-2)  x=inf  y=-inf     (matches the reported value)
    div_tiny_(-3,4)  x=-inf y=inf      (what the stated source point would give)

Impact: the measured value (+Inf,-Inf) and the FE_OVERFLOW=1 flag are correct for the point actually
used; the stated source point is wrong for that one row.

### 9.5 internal.md:39 - operator+= does have production callers

Claim: "operator/= and the compound assignments showed 0 callers and 0 direct tests in the index used
for this unit."

Verifier index queries:
- operator/=: Direct Callers (0), Direct Tests (0), Transitive Tests (0) - agrees.
- operator-=: callers (0) - agrees.
- operator*= (Point2D): callers (0) - agrees.
- operator+=: Direct Callers (3) - nscad/src/edit/Grip.cpp:281 (stretch_grip),
  nscad/src/edit/Grip.cpp:232 (translate_entity), nscad/src/polygon/Polygon.cpp:88 (centroid);
  Direct Tests (0); Transitive Tests (10).

The call expressions are real: nscad/src/edit/Grip.cpp:235-275 and :324-353 use += on Point2D
members, and nscad/src/polygon/Polygon.cpp:101 accumulates sum += v.

Impact: none on the findings. The "0 direct tests" half of the sentence holds for all four operators
including operator+=.

## 10. Additions (verifier observations not present in internal.md)

### 10.1 nearly_equals on two identical infinite points raises FE_INVALID

internal.md:65 states the Inf-versus-itself result but reports no flag for it, and the audit's flag
block (internal.md:209) excludes that call. Verifier isolated blocks:

    block_A (the audit's own call set)          fe_invalid=0
    block_B (NaN point versus itself)           fe_invalid=0
    block_C (Inf point versus itself, 1e-6)     fe_invalid=1
    block_D (Inf point versus itself, +Inf)     fe_invalid=1
    block_E (Inf point versus origin, +Inf)     fe_invalid=0
    block_F (finite far points, +Inf tol)       fe_invalid=0

Cause: nscad/src/geometry/Point.cpp:12 forms Inf - Inf, which IEEE 754 signals as invalid. This is
not a contradiction of internal.md; it is an unmeasured case that strengthens GP-2.

### 10.2 Further normalized() call sites

internal.md:281 lists Constraint.cpp:130, :146, :163 and the index-reported polygon-offset use. A
literal sweep finds additional production call sites at nscad/src/constraint/Constraint.cpp:356, :370,
:400, :414, :437, :449 and :457. The index reports only three callers for the symbol, consistent with
the audit's own caveat at internal.md:39 that the index is a lower bound. All of the additional sites
operate on coordinate differences, so the GP-4 reachability argument is unaffected.

### 10.3 Poisoned-box accessors return NaN

Consistent with internal.md:83 and confirmed directly: a non-empty box with NaN corners returns
width=nan, height=nan and area=nan (nscad/include/nscad/geometry.hpp:373-375 has no finiteness guard).

## 11. Insufficient evidence

| Item | Why |
| --- | --- |
| Flag and libm behavior on any platform other than this Apple clang / macOS arm64 build | internal.md:13 and :339 already scope the claims to one platform; the verifier measured the same platform only |
| The BulgeArc comment at geometry.hpp:395-396 | internal.md:37 marks it UNVERIFIED; it is computed by Geometry::bulge_arc, which is out of this unit |
| internal.md:261 "Callers that were inspected do not pass a non-finite divisor" | The verifier did not inspect all 18 operator/ call sites reported by the index |
| Polygon2D out-of-line methods (signed_area, area, is_ccw, ensure_ccw, centroid, perimeter, contains_point, bounds, is_simple, validate) and all Geometry:: analytic functions | Out of this unit; not executed by the audit and not executed by the verifier (internal.md:37, :114-146) |

## 12. Not defects list (internal.md:301-311)

| internal.md | Claim | Verdict |
| --- | --- | --- |
| :303 | PI and TWO_PI correctly rounded; 2.44929e-16 matches the LES-MATH-001 magnitude | VERIFIED |
| :304 | normalized({GEOMETRIC_EPS,0}) == {0,0} is the verified inclusive rule | VERIFIED |
| :305 | operator/ by zero returning {0,0} is intentional and test-pinned | VERIFIED |
| :306 | Empty center {0,0} is documented at geometry.hpp:376-379 | VERIFIED (comment at :376-377, function at :378-380) |
| :307 | contains and intersects at +/-1e8 stay within 1.6222e-9 m and 5.82838e-9 m | VERIFIED |
| :308 | Constructor and expand(Point) non-finite behavior matches the tests and Bounds.cpp:15 | VERIFIED |
| :309 | to_string covers 0..54; driver static_asserts match the comments | VERIFIED |
| :310 | try_consume wiping remaining matches the comment at geometry.hpp:47-48 | VERIFIED |
| :311 | (1,1) normalized 0.56 ulp and the small perpendicular cross 0.60 ulp are below 1 um | VERIFIED |

## 13. Scope, backlog and index claims (internal.md:15, :37-39)

| internal.md | Claim | Verdict | Evidence |
| --- | --- | --- | --- |
| :15 | No OPEN backlog item for this unit | VERIFIED | actions/backlog.md OPEN rows are ACT-POLICY-003/004/006/012/013/016 and ACT-INTERNAL-004; none targets geometry.hpp, Point.cpp or Bounds.cpp. ACT-POLICY-010 names nscad/src/geometry/Point.cpp:15-20 but is FIXED (9106f00) |
| :37 | Geometry:: analytic functions are declared in this header and defined elsewhere | VERIFIED | geometry.hpp:416-527 declarations; the audit and the verifier both excluded them |
| :37 | Polygon2D out-of-line methods were not audited | VERIFIED | geometry.hpp:555-569 declarations |
| :39 | query_index.py is a static-AST lower bound reporting the caller function's definition line | VERIFIED | query_index.py --callers normalized reports solve @ Constraint.cpp:173 and solve @ Constraint.cpp:96, not the call expressions at :130, :146, :163 |
| :39 | contains(Point) has 0 production callers | VERIFIED | query_index.py --callers contains: contains @ nscad/src/geometry/Bounds.cpp:53 has callers (0). A literal sweep of nscad/src finds only the two definitions and two contains(Bounds) calls in SpatialIndex.cpp:258 and :358 |
| :39 | deg_to_rad and rad_to_deg have 0 production callers | VERIFIED | query_index.py: both 0 callers. A literal sweep of nscad/src finds only a comment at nscad/src/geometry/Geometry.cpp:4 |
| :39 | operator/= and the compound assignments have 0 callers | CONTRADICTED for operator+= | Section 9.5 |

## 14. Verdict summary

Counts over the audited claims and findings classified in this report:

- VERIFIED: 132 claims, including all four DEFECT findings (GP-1, GP-2, GP-3, GP-4), the CONTRACT
  note GP-C1, the NOTE GP-N1, both DOC findings (GP-D1, GP-D2), every reproduced measurement, every
  cited source line range, every cited test range, every lessons-table row, the backlog claim and the
  reproduction.
- CONTRADICTED: 5 claims (internal.md:39, :43, :97, :179/:279, :183/:191). None of them overturns a
  finding. Three are wording or scope over-reach (default-constructor noexcept, intersects
  generalization, tiny-divisor source point), one is a measurement-precision error caused by a
  power-of-two scan in the audit driver, and one is a wrong index claim for operator+=.
- INSUFFICIENT_EVIDENCE: 4 items, listed in section 11.

Overall: internal.md is technically sound on the substance of this unit. Its four defects reproduce
exactly, its numeric oracle agrees with an independent oracle on every shared value, and its source,
test and line citations are accurate. The five contradictions are narrow and are listed with
replacement wording in sections 9.1 to 9.5.
