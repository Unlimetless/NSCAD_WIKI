# Reproduce: geometry-primitives internal audit

source_commit: 3a57002
git log -1 --format=%h -- nscad

Compiler: Apple clang version 21.0.0 (clang-2100.1.1.101)
Target: arm64-apple-darwin27.2.0

Include order: the audit stub directory first, then nscad/include. geometry.hpp includes "nscad/version.hpp" (generated; not in the source tree) and "policy.hpp" (the real header, found via the second -I).

Files:
- audits/geometry-primitives/3a57002/driver.cpp
- audits/geometry-primitives/3a57002/stub/nscad/version.hpp
- /Users/ibrahim/NSCAD_WIKI/nscad/src/geometry/Point.cpp (compiled in place, not copied)
- /Users/ibrahim/NSCAD_WIKI/nscad/src/geometry/Bounds.cpp (compiled in place, not copied)
- /Users/ibrahim/NSCAD_WIKI/nscad/include/nscad/geometry.hpp
- /Users/ibrahim/NSCAD_WIKI/nscad/include/nscad/policy.hpp

No binary is stored under audits/geometry-primitives/3a57002/. The commands below write binaries under /tmp.

Oracle inside driver.cpp: double-double (two_sum, two_prod via std::fma, Newton sqrt, 40-term atan, Machin pi). __float128 is not supported on this target. Inputs that must not fold are loaded through volatile. feclearexcept runs before each flag block.

## Build and run, -O0

clang++ -std=c++20 -ffp-contract=off -fno-exceptions -fno-rtti -O0 -Wall -Wextra -Wswitch \
  -Iaudits/geometry-primitives/3a57002/stub \
  -I/Users/ibrahim/NSCAD_WIKI/nscad/include \
  audits/geometry-primitives/3a57002/driver.cpp \
  /Users/ibrahim/NSCAD_WIKI/nscad/src/geometry/Point.cpp \
  /Users/ibrahim/NSCAD_WIKI/nscad/src/geometry/Bounds.cpp \
  -o /tmp/nscad-gp-O0

/tmp/nscad-gp-O0 > audits/geometry-primitives/3a57002/measured-O0.txt

## Build and run, -O2

clang++ -std=c++20 -ffp-contract=off -fno-exceptions -fno-rtti -O2 -Wall -Wextra -Wswitch \
  -Iaudits/geometry-primitives/3a57002/stub \
  -I/Users/ibrahim/NSCAD_WIKI/nscad/include \
  audits/geometry-primitives/3a57002/driver.cpp \
  /Users/ibrahim/NSCAD_WIKI/nscad/src/geometry/Point.cpp \
  /Users/ibrahim/NSCAD_WIKI/nscad/src/geometry/Bounds.cpp \
  -o /tmp/nscad-gp-O2

/tmp/nscad-gp-O2 > audits/geometry-primitives/3a57002/measured-O2.txt

Both compiles emitted no warnings. diff -q of the two logs exited 0. The output below is measured-O0.txt. measured-O2.txt is the same bytes.

## Observed output

pi_oracle_known=1 pi_lo=0x1.1a62633145c04p-53 two_lo=0x1.1a62633145c04p-52
PI got=3.1415926535897931 0x1.921fb54442d18p+1 cr=1 abs_err=1.22465e-16 ulp=0.2758
TWO_PI got=6.2831853071795862 0x1.921fb54442d18p+2 cr=1 abs_err=2.44929e-16 ulp=0.2758
TWO_PI_vs_2PI bit_exact got=6.2831853071795862 0x1.921fb54442d18p+2
PI_bits=400921fb54442d18 TWO_PI_bits=401921fb54442d18 rounded_pi_bits=400921fb54442d18 rounded_2pi_bits=401921fb54442d18 PI_eq_rounded=1 TWO_PI_eq_rounded=1 TWO_PI_eq_2PI=1
GEOMETRIC_TOLERANCE got=9.9999999999999995e-07 0x1.0c6f7a0b5ed8dp-20 cr=1 abs_err=4.52519e-23 ulp=0.2137
EPSILON got=1.0000000000000001e-09 0x1.12e0be826d695p-30 cr=1 abs_err=6.22816e-26 ulp=0.3012
MAX_COORDINATE bit_exact got=100000000 0x1.7d784p+26
deg180 got=3.1415926535897931 0x1.921fb54442d18p+1 cr=1 abs_err=1.22465e-16 ulp=0.2758
deg180_eq_PI=1
deg90 got=1.5707963267948966 0x1.921fb54442d18p+0 cr=1 abs_err=6.12323e-17 ulp=0.2758
deg45 got=0.78539816339744828 0x1.921fb54442d18p-1 cr=1 abs_err=3.06162e-17 ulp=0.2758
deg0 bit_exact got=0 0x0p+0
deg_neg90 got=-1.5707963267948966 -0x1.921fb54442d18p+0 cr=1 abs_err=6.12323e-17 ulp=0.2758
deg_1e8 got=1745329.2519943293 0x1.aa1b14082b34bp+20 cr=0 abs_err=3.05086e-10 ulp=1.3103
rad_to_deg_PI got=180 0x1.68p+7 cr=1 abs_err=7.01671e-15 ulp=0.2469
roundtrip_45 bit_exact got=45 0x1.68p+5
deg_nan nan=1 deg_inf inf=1 sign=0
rad_nan nan=1 rad_ninf inf=1 sign=1
len_3_4 bit_exact got=5 0x1.4p+2
len_sq_3_4 bit_exact got=25 0x1.9p+4
dist_3_4 bit_exact got=5 0x1.4p+2
dist_sq_3_4 bit_exact got=25 0x1.9p+4
norm_3_4_x got=0.59999999999999998 0x1.3333333333333p-1 cr=1 abs_err=2.22045e-17 ulp=0.2000
norm_3_4_y got=0.80000000000000004 0x1.999999999999ap-1 cr=1 abs_err=4.44089e-17 ulp=0.4000
norm_3_4_len bit_exact got=1 0x1p+0
norm_1_1_x got=0.70710678118654746 0x1.6a09e667f3bccp-1 cr=0 abs_err=6.26858e-17 ulp=0.5646
norm_1_1_y got=0.70710678118654746 0x1.6a09e667f3bccp-1 cr=0 abs_err=6.26858e-17 ulp=0.5646
len_1e8 got=141421356.23730952 0x1.0dbd6587980a2p+27 cr=1 abs_err=1.05961e-08 ulp=0.3555
len_sq_1e8 bit_exact got=20000000000000000 0x1.1c37937e08p+54
dist_1e8 got=141421356.23730952 0x1.0dbd6587980a2p+27 cr=1 abs_err=1.05961e-08 ulp=0.3555
dist_1ulp_at_1e8 bit_exact got=1.4901161193847656e-08 0x1p-26
len_0p1_0p2 got=0.22360679774997899 0x1.c9f25c5bfeddap-3 cr=1 abs_err=9.55379e-18 ulp=0.3442
norm_zero x=0x0p+0 sx=0 nanx=0 infx=0 y=0x0p+0 sy=0 nany=0 infy=0
norm_at_eps x=0x0p+0 sx=0 nanx=0 infx=0 y=0x0p+0 sy=0 nany=0 infy=0
norm_past_eps_x bit_exact got=1 0x1p+0
norm_past_eps_y bit_exact got=0 0x0p+0
diag_len got=1.4142135623730949e-06 0x1.7ba004188699p-20 cr=1 abs_err=4.03423e-23 ulp=0.1905
diag_norm_x got=0.70710678118654757 0x1.6a09e667f3bcdp-1 cr=1 abs_err=4.83365e-17 ulp=0.4354
diag_nearly_origin=1 diag_norm_is_zero=0
axis_eps_nearly_origin=1 axis_eps_norm_zero=1 past_nearly_origin=0
norm_collapse_axis first=0x1p+512 prev=0x1p+511
norm_collapse_both first=0x1p+512 prev=0x1p+511
norm_nan x=nan sx=0 nanx=1 infx=0 y=nan sy=0 nany=1 infy=0
norm_inf x=nan sx=0 nanx=1 infx=0 y=0x0p+0 sy=0 nany=0 infy=0
norm_1e200 x=0x0p+0 sx=0 nanx=0 infx=0 y=0x0p+0 sy=0 nany=0 infy=0
len_1e200 inf=1 sign=0 truth=0x1.4e718d7d7625ap+664
len_1e-200 got=0 0x0p+0 cr=0 abs_err=1e-200 ulp=6894565328877484.0000
norm_1e-200 x=0x0p+0 sx=0 nanx=0 infx=0 y=0x0p+0 sy=0 nany=0 infy=0
div_nan x=0x0p+0 sx=0 nanx=0 infx=0 y=0x0p+0 sy=0 nany=0 infy=0
div_nan fe_invalid=0 fe_divbyzero=0 fe_overflow=0 fe_underflow=0
divas_nan x=nan sx=0 nanx=1 infx=0 y=nan sy=0 nany=1 infy=0
divas_nan fe_invalid=0 fe_divbyzero=0 fe_overflow=0 fe_underflow=0
div_snan x=0x0p+0 sx=0 nanx=0 infx=0 y=0x0p+0 sy=0 nany=0 infy=0
div_snan fe_invalid=1 fe_divbyzero=0 fe_overflow=0 fe_underflow=0
divas_snan x=nan sx=0 nanx=1 infx=0 y=nan sy=0 nany=1 infy=0
divas_snan fe_invalid=1 fe_divbyzero=0 fe_overflow=0 fe_underflow=0
div_pinf x=0x0p+0 sx=0 nanx=0 infx=0 y=0x0p+0 sy=0 nany=0 infy=0
div_pinf fe_invalid=0 fe_divbyzero=0 fe_overflow=0 fe_underflow=0
divas_pinf x=-0x0p+0 sx=1 nanx=0 infx=0 y=0x0p+0 sy=0 nany=0 infy=0
divas_pinf fe_invalid=0 fe_divbyzero=0 fe_overflow=0 fe_underflow=0
div_ninf x=0x0p+0 sx=0 nanx=0 infx=0 y=0x0p+0 sy=0 nany=0 infy=0
div_ninf fe_invalid=0 fe_divbyzero=0 fe_overflow=0 fe_underflow=0
divas_ninf x=0x0p+0 sx=0 nanx=0 infx=0 y=-0x0p+0 sy=1 nany=0 infy=0
divas_ninf fe_invalid=0 fe_divbyzero=0 fe_overflow=0 fe_underflow=0
div_zero x=0x0p+0 sx=0 nanx=0 infx=0 y=0x0p+0 sy=0 nany=0 infy=0
div_zero fe_invalid=0 fe_divbyzero=0 fe_overflow=0 fe_underflow=0
divas_zero x=0x0p+0 sx=0 nanx=0 infx=0 y=0x0p+0 sy=0 nany=0 infy=0
divas_zero fe_invalid=0 fe_divbyzero=0 fe_overflow=0 fe_underflow=0
div_negzero x=0x0p+0 sx=0 nanx=0 infx=0 y=0x0p+0 sy=0 nany=0 infy=0
div_negzero fe_invalid=0 fe_divbyzero=0 fe_overflow=0 fe_underflow=0
divas_negzero x=0x0p+0 sx=0 nanx=0 infx=0 y=0x0p+0 sy=0 nany=0 infy=0
divas_negzero fe_invalid=0 fe_divbyzero=0 fe_overflow=0 fe_underflow=0
div_nan_num x=0x0p+0 sx=0 nanx=0 infx=0 y=0x0p+0 sy=0 nany=0 infy=0
divas_nan_num x=0x0p+0 sx=0 nanx=0 infx=0 y=0x0p+0 sy=0 nany=0 infy=0
div_inf_num x=0x0p+0 sx=0 nanx=0 infx=0 y=0x0p+0 sy=0 nany=0 infy=0
divas_inf_num x=nan sx=0 nanx=1 infx=0 y=-0x0p+0 sy=1 nany=0 infy=0
div_tiny x=inf sx=0 nanx=0 infx=1 y=-inf sy=1 nany=0 infy=1
div_tiny fe_invalid=0 fe_divbyzero=0 fe_overflow=1 fe_underflow=0
divas_tiny x=inf sx=0 nanx=0 infx=1 y=-inf sy=1 nany=0 infy=1
divas_tiny fe_invalid=0 fe_divbyzero=0 fe_overflow=1 fe_underflow=0
div3_x got=0.33333333333333331 0x1.5555555555555p-2 cr=1 abs_err=1.85037e-17 ulp=0.3333
div_preserves_source=1
add_x got=0.40000000000000002 0x1.999999999999ap-2 cr=1 abs_err=2.77556e-17 ulp=0.5000
add_y got=0.60000000000000009 0x1.3333333333334p-1 cr=1 abs_err=5.55112e-17 ulp=0.5000
sub_x bit_exact got=0.5 0x1p-1
sub_y bit_exact got=-2.5 -0x1.4p+1
neg_zero x=-0x0p+0 sx=1 nanx=0 infx=0 y=0x0p+0 sy=0 nany=0 infy=0
perp_x bit_exact got=30000000 0x1.c9c38p+24
perp_y bit_exact got=100000000 0x1.7d784p+26
dot_perp bit_exact got=0 0x0p+0
cross_perp bit_exact got=10900000000000000 0x1.35cbf0206ap+53
cross_perp_eq_len_sq=1
dot_perp_small bit_exact got=0 0x0p+0
cross_perp_small got=0.05000000000000001 0x1.999999999999bp-5 cr=0 abs_err=4.16334e-18 ulp=0.6000
dot_self bit_exact got=10900000000000000 0x1.35cbf0206ap+53
cross_self bit_exact got=0 0x0p+0
scalar_commutative=1
add_sub_restores=1
add_overflow x=inf sx=0 nanx=0 infx=1 y=-inf sy=1 nany=0 infy=1
near_same=1 near_neg_tol=0 near_nan_tol=0 near_pinf_tol_far=1 near_ninf_tol=0 near_pos0_neg0=1
near_after fe_invalid=0 fe_divbyzero=0 fe_overflow=0 fe_underflow=0
near_inf_self_finite_tol=0 near_inf_self_pinf_tol=0 near_inf_origin_pinf_tol=1 exact_inf_self=1 exact_nan_self=0 exact_pos0_neg0=1
near_nan_point fe_invalid=0 fe_divbyzero=0 fe_overflow=0 fe_underflow=0
near_nan_point=0
near_exact_tol=1 near_past_tol=0
ctor_nan fe_invalid=0 fe_divbyzero=0 fe_overflow=0 fe_underflow=0
ctor_nan_empty=1 ctor_inf_empty=1 ctor_nan_intersects=0 ctor_width=0x0p+0
expand_pt_nan fe_invalid=0 fe_divbyzero=0 fe_overflow=0 fe_underflow=0
expand_pt_ignored_nan_empty=1 after_finite_empty=0 minx=0x1p+0 miny=0x1p+1 maxx=0x1p+0 maxy=0x1p+1
expand_box_copy empty=0 finite_min=0 finite_max=0 intersects_unit=1 contains_origin=0 contains_nanpt=0
poison_direct intersects_unit=1 unit_intersects_poison=1 poison_contains_origin=0 poison_contains_self=0
expand_poison_onto_finite unchanged=1
expand_one_nan_corner empty=0 intersects_unit=1 contains_origin=0 max_finite=0
empty_center x=0x0p+0 y=0x0p+0 width=0x0p+0 height=0x0p+0 area=0x0p+0 contains_origin=0 contains_empty=0 intersects_unit=0
point_box empty=0 width=0x0p+0 contains_origin=1 contains_tol=1 contains_past=0
center_0p1_0p2_x got=0.15000000000000002 0x1.3333333333334p-3 cr=1 abs_err=1.38778e-17 ulp=0.5000
center_0p1_0p2_y got=0.34999999999999998 0x1.6666666666666p-2 cr=1 abs_err=2.77556e-17 ulp=0.5000
center_1e8_x got=100000000 0x1.7d784p+26 cr=1 abs_err=7.45058e-09 ulp=0.5000
area_1e8 bit_exact got=10000000000000000 0x1.1c37937e08p+53
area_0p1 got=0.010000000000000002 0x1.47ae147ae147cp-7 cr=1 abs_err=8.32667e-19 ulp=0.4800
width_unit bit_exact got=1 0x1p+0
height_unit bit_exact got=1 0x1p+0
reset empty=1 minx=0x0p+0 maxx=0x0p+0
contains_max 0 edge=0x0p+0 last_in=0x1.0c6f7a0b5ed8dp-20 first_out=0x1.0c6f7a0b5ed8ep-20 last_ok=1 first_ok=0 on_edge=1 far=0 abs_err_m=4.52519e-23
contains_max 1e8 edge=0x1.7d784p+26 last_in=0x1.7d78400000043p+26 first_out=0x1.7d78400000044p+26 last_ok=1 first_ok=0 on_edge=1 far=0 abs_err_m=1.6222e-09
contains_min 0 edge=0x0p+0 last_in=-0x1.0c6f7a0b5ed8dp-20 first_out=-0x1.0c6f7a0b5ed8ep-20 last_ok=1 first_ok=0 on_edge=1 far=0 abs_err_m=4.52519e-23
contains_min -1e8 edge=-0x1.7d784p+26 last_in=-0x1.7d78400000043p+26 first_out=-0x1.7d78400000044p+26 last_ok=1 first_ok=0 on_edge=1 far=0 abs_err_m=1.6222e-09
intersects_gap 0 edge=0x0p+0 last_true=0x1.0c6f7a0b5ed8dp-20 first_false=0x1.0c6f7a0b5ed8ep-20 true_ok=1 false_ok=0 touch0=1 far=0 abs_err_m=4.52519e-23
intersects_gap 1e8 edge=0x1.7d784p+26 last_true=0x1.0dfffffffffffp-20 first_false=0x1.0ep-20 true_ok=1 false_ok=0 touch0=1 far=0 abs_err_m=5.82838e-09
intersects_gap -1e8 edge=-0x1.7d784p+26 last_true=0x1.0dfffffffffffp-20 first_false=0x1.0ep-20 true_ok=1 false_ok=0 touch0=1 far=0 abs_err_m=5.82838e-09
contains_nan=0 contains_inf=0
contains_box_equal=1 contains_box_at_tol=1 contains_box_past_tol=0 contains_box_empty=0
budget zero_ok=1 rem_after_zero=1000000 ov0=0 exact_ok=1 rem_exact=0 ov_exact=0 more_ok=0 rem_more=0 ov_more=1 zero_on_empty=1 ov_sticky=1
budget_wipe ok=0 rem=0 ov=1
budget_size_max ok=0 rem=0 ov=1
budget_overflow_not_cleared ok=1 rem=9 ov=1
to_string match=55 miss=0 unknown55=Unknown unknown255=Unknown oor=CoordinateOutOfRange (|x| or |y| > 1e8)
poly_default empty=1 size=0
poly_add_nan empty=0 size=1 x_nan=1 x=nan
poly_init size=3 x0=0x1p+0 y2=0x1.8p+2
poly_move size=1 x=0x1p+3 src_size=0
