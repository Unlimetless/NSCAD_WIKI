# Reproduce: transform2d internal audit

source_commit: e84897a
Command: `git -C /Users/ibrahim/NSCAD_WIKI log -1 --format=%h -- nscad`
Commit time: 2026-12-13 09:57:37 +0300

Compiler: Apple clang version 21.0.0 (clang-2100.1.1.101)
Target: arm64-apple-darwin27.2.0
Command: `clang++ --version`

## Files

Sources and stub (keep these; do not keep the linked binaries):

- `audits/transform2d/e84897a/driver.cpp`
- `audits/transform2d/e84897a/compile.sh`
- `audits/transform2d/e84897a/include/nscad/version.hpp` (stub, VERSION 1.1.0, because `nscad/include/nscad/geometry.hpp` includes the CMake-generated `nscad/version.hpp`)
- `audits/transform2d/e84897a/oracle.py`
- `audits/transform2d/e84897a/decimals.py`
- `audits/transform2d/e84897a/trig_lines.txt` (the `trig` rows extracted from the driver log)

Kernel sources compiled unchanged from the repo (read-only):

- `nscad/src/geometry/Transform2D.cpp`
- `nscad/src/geometry/Bounds.cpp` (direct callee of `transform_bounds`)
- `nscad/src/math/TrigSinCos.cpp` (direct callee `detail::sincos_reduced`)

Logs:

- `audits/transform2d/e84897a/out_O2.txt`
- `audits/transform2d/e84897a/out_O0.txt`
- `audits/transform2d/e84897a/opt_diff.txt`
- `audits/transform2d/e84897a/oracle_out.txt`
- `audits/transform2d/e84897a/decimals_out.txt`
- `audits/transform2d/e84897a/abort_line.txt` (empty)
- `audits/transform2d/e84897a/abort_text.txt` (empty)

Report: `audits/transform2d/e84897a/internal.md`

## Include order and flags

Include order, left to right:

1. `-I audits/transform2d/e84897a/include` (version.hpp stub)
2. `-I /Users/ibrahim/NSCAD_WIKI/nscad/include`
3. `-I /Users/ibrahim/NSCAD_WIKI/nscad/src`

Kernel objects (`Transform2D.cpp`, `Bounds.cpp`, `TrigSinCos.cpp`), both `-O2` and `-O0`:

```
-std=c++20 -ffp-contract=off -fno-exceptions -fno-rtti
-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow
-Wfloat-equal -Werror -Wdouble-promotion -Wold-style-cast
-Wnull-dereference -Wcast-align -Wimplicit-fallthrough
-Wunreachable-code -Wextra-semi -Wcomma -Wshorten-64-to-32
```

`compile.sh` builds those three objects with `clang++`, then links `driver.cpp` with `-std=c++20 -ffp-contract=off -fno-exceptions -fno-rtti` plus the same `-O2` or `-O0`. The warning set matches `nscad/CMakeLists.txt:415-418` (`-ffp-contract=off` and `-fno-exceptions` / `-fno-rtti` when exceptions and RTTI are off).

## Commands

```
bash audits/transform2d/e84897a/compile.sh
audits/transform2d/e84897a/driver-O2 > audits/transform2d/e84897a/out_O2.txt
audits/transform2d/e84897a/driver-O0 > audits/transform2d/e84897a/out_O0.txt
diff -u audits/transform2d/e84897a/out_O2.txt audits/transform2d/e84897a/out_O0.txt > audits/transform2d/e84897a/opt_diff.txt
grep '^trig ' audits/transform2d/e84897a/out_O2.txt > audits/transform2d/e84897a/trig_lines.txt
python3 audits/transform2d/e84897a/oracle.py audits/transform2d/e84897a/trig_lines.txt > audits/transform2d/e84897a/oracle_out.txt
python3 audits/transform2d/e84897a/decimals.py > audits/transform2d/e84897a/decimals_out.txt
audits/transform2d/e84897a/driver-O2 line > audits/transform2d/e84897a/abort_line.txt
audits/transform2d/e84897a/driver-O2 text > audits/transform2d/e84897a/abort_text.txt
```

`compile.sh` prints `COMPILE_OK`. Both abort runs exit 134 (SIGABRT) and write no stdout. The shell must not use `set -e` around those two runs if the exit code is to be recorded.

`oracle.py` is Decimal precision 80, Machin pi, Taylor sin/cos. It reads the seven-field `trig` rows. `decimals.py` prints `float.fromhex` of the hex constants cited in `internal.md`.

## Observed driver output (-O2)

```
fenv FE_INVALID 1 FE_DIVBYZERO 2 FE_OVERFLOW 4 FE_UNDERFLOW 8 FE_INEXACT 16
identity_eq_default 1 det 0x1p+0 validate 0
translation_point 0x1.bp+3 -0x1.84p+4 exact_dx 1 vec_unchanged 1
translation_overload_eq 1
neg0_eq_identity 1 signbit_tx 1 signbit_ty 1
scale_point 0x1p+3 -0x1.ep+3 det -0x1.8p+2 uniform_eq 1
scale_pivot 0x1.cp+3 0x1p+0
shear_point 0x1.8p+0 0x1.8p-1 det 0x1.2p+0 singular_11 0
mirror_xy detx -0x1p+0 dety -0x1p+0 px 0x1.8p+1 py -0x1.4p+2 qx -0x1.8p+1 qy 0x1.4p+2
mirror_xaxis_exact 1 det -0x1p+0 bits_x 0000000000000000 bits_y bff0000000000000
mirror_diag img 0x0p+0 0x1.ffffffffffffep-1 back 0x1.ffffffffffffcp-1 0x0p+0 det -0x1.ffffffffffffcp-1 same_reverse 0
mirror_far img -0x1.7d784p+26 0x1.7d783fffffffep+26 det -0x1.ffffffffffffcp-1
mirror_floor dx 0x1.12e0be826d695p-30 len_sq 0x1.2725dd1d243acp-60 below 0 det -0x1.ffffffffffffcp-1 img 0x1.ffffffffffffep-1 -0x1.ffffffffffffep-2
mirror_floor dx 0x1.12e0be826d694p-30 len_sq 0x1.2725dd1d243aap-60 below 1 det 0x1p+0 img -0x1p+0 -0x1p-1
mirror_sub_eps img_x 0x1p+0 0x0p+0 img_y -0x1p+0 0x0p+0 detx -0x1p+0 dety -0x1p+0 len_sq 0x1.19799812dea11p-42
mirror_point img 0x1p+2 0x1.8p+2 det 0x1p+0 validate 0
mirror_nan nans 6 validate 1 mirror_inf nans 6 validate 1
rot0_eq_identity 1 rot_neg0_eq_identity 1 m10_signbit 1
rot90_deg bits_cos 3c91a62633145c07 documented 1 disp_x 0x1.a4c912576cb47p-28 disp_y 0x0p+0
rot90_angles_equal 1
fixed zero dx 0x0p+0 dy 0x0p+0 hypot 0x0p+0
fixed deg90 dx 0x0p+0 dy 0x0p+0 hypot 0x0p+0
fixed pi dx 0x1p-26 dy 0x1p-26 hypot 0x1.6a09e667f3bcdp-26
fixed tiny dx 0x0p+0 dy 0x0p+0 hypot 0x0p+0
fixed rad_0_3 dx 0x0p+0 dy 0x0p+0 hypot 0x0p+0
fixed a1e8 dx 0x0p+0 dy 0x0p+0 hypot 0x0p+0
fixed a1e20 dx 0x0p+0 dy 0x0p+0 hypot 0x0p+0
fixed just_over_2_20 dx 0x0p+0 dy 0x0p+0 hypot 0x0p+0
pivot_vs_compose coeff 0x0p+0 img_dx 0x0p+0 img_dy 0x0p+0
trig zero 0000000000000000 0000000000000000 3ff0000000000000 4197d78400000000 0000000000000000
trig one 3ff0000000000000 3feaed548f090cee 3fe14a280fb5068c 4189c37cb4b1cb87 41940fee69ec541f
trig deg45 3fe921fb54442d18 3fe6a09e667f3bcd 3fe6a09e667f3bcd 4190dbd6587980a2 4190dbd6587980a2
trig deg90 3ff921fb54442d18 3ff0000000000000 3c91a62633145c07 3e3a4c912576cb47 4197d78400000000
trig pi_half 3ff921fb54442d18 3ff0000000000000 3c91a62633145c07 3e3a4c912576cb47 4197d78400000000
trig pi 400921fb54442d18 3ca1a62633145c07 bff0000000000000 c197d78400000000 3e4a4c912576cb47
trig two_pi 401921fb54442d18 bcb1a62633145c07 3ff0000000000000 4197d78400000000 be5a4c912576cb47
trig a1e6 412e848000000000 bfd6664b2568d867 3fedf9df9906d32c 4196557b330364df c180b061b1bcae48
trig a1e7 416312d000000000 3fdaea414a8a3352 bfed085be7a8f4a0 c195a189fa790298 41840da3da8d78e6
trig a_neg1e7 c16312d000000000 bfdaea414a8a3352 bfed085be7a8f4a0 c195a189fa790298 c1840da3da8d78e6
trig a1e8 4197d78400000000 3fedcffca623a20b bfd741b388a8c02a c18153da677c0ba1 41963645fad80934
trig a_neg1e8 c197d78400000000 bfedcffca623a20b bfd741b388a8c02a c18153da677c0ba1 c1963645fad80934
trig a1e20 4415af1d78b58c40 bfe4a5e605fd6450 3fe872720fc60d3d 419236e7c1c6d53e c18ec49a44366e91
trig a_neg1e20 c415af1d78b58c40 3fe4a5e605fd6450 3fe872720fc60d3d 419236e7c1c6d53e 418ec49a44366e91
trig bound 4130000000000000 3fd526ccb2fc8656 3fee33ada92fe2ae 4196808c9d8f7e8e 417f84ae2008e70c
trig just_over 4130000000000001 3fd526ccb338edb1 3fee33ada9254f48 4196808c9d879d62 417f84ae2062e93e
trig just_over_neg c130000000000001 bfd526ccb338edb1 3fee33ada9254f48 4196808c9d879d62 c17f84ae2062e93e
libm_cross sin_bits_eq 1 cos_bits_eq 1
rot_nan nearly_id 1 is_id 0 eq_id 0 validate 1 nans 4 tx 0x0p+0
rot_inf nearly_id 1 validate 1 nans 4 tx 0x0p+0
rot_nan_pivot nans 6 tx_nan 1 validate 1
nearly_nan_eps 1 is_identity_nan_eps 0 nearly_neg_self 0 is_identity_neg 0
invertible_neg_eps_on_zero 1 invertible_nan_eps_on_id 0 invertible_inf_eps_on_id 0
is_identity_at_eps 1 is_identity_over_eps 0 nearly_at_eps 1 nearly_over_eps 0
compose_tr 0x1.4p+3 0x1p+0
compose_point_dx 0x0p+0 dy 0x0p+0 assoc_coeff 0x0p+0 mul_eq 1
inverse ordinary det 0x1.3333333333332p+0 invertible 1 validate 0 ok 1 nans 0 inv_m00 0x1.f37fe5dc6d6d5p-2 inv_m11 0x1.d447e77ea6968p-1 inv_validate 0 flags_pred 0 flags_inv 0 round_dx 0x1p-26 round_dy -0x1p-26
inverse det_eps det 0x1.19799812dea11p-40 invertible 0 validate 27 ok 0 nans 0 inv_m00 0x1p+0 inv_m11 0x1p+0 inv_validate 0 flags_pred 0 flags_inv 0 round_dx -0x1.7d783ffffe5c9p+26 round_dy 0x0p+0
inverse det_eps_neg det -0x1.19799812dea11p-40 invertible 0 validate 27 ok 0 nans 0 inv_m00 0x1p+0 inv_m11 0x1p+0 inv_validate 0 flags_pred 0 flags_inv 0 round_dx -0x1.7d78400001a37p+26 round_dy 0x0p+0
inverse det_below det 0x1.19799812dea1p-40 invertible 0 validate 27 ok 0 nans 0 inv_m00 0x1p+0 inv_m11 0x1p+0 inv_validate 0 flags_pred 0 flags_inv 0 round_dx -0x1.7d783ffffe5c9p+26 round_dy 0x0p+0
inverse det_above det 0x1.19799812dea12p-40 invertible 1 validate 0 ok 1 nans 0 inv_m00 0x1.d1a94a1ffffffp+39 inv_m11 0x1p+0 inv_validate 0 flags_pred 0 flags_inv 0 round_dx 0x0p+0 round_dy 0x0p+0
inverse singular det 0x0p+0 invertible 0 validate 27 ok 0 nans 0 inv_m00 0x1p+0 inv_m11 0x1p+0 inv_validate 0 flags_pred 0 flags_inv 0 round_dx -0x1.7d783fap+27 round_dy -0x1.7d783ecp+26
inverse nan_entry det nan invertible 0 validate 1 ok 0 nans 0 inv_m00 0x1p+0 inv_m11 0x1p+0 inv_validate 0 flags_pred 0 flags_inv 0 round_dx nan round_dy 0x0p+0
inverse zero_scale det 0x0p+0 invertible 0 validate 27 ok 0 nans 0 inv_m00 0x1p+0 inv_m11 0x1p+0 inv_validate 0 flags_pred 0 flags_inv 0 round_dx -0x1.7d784p+26 round_dy 0x0p+0
inverse_null_returns_identity 1
inverse scale_1e308 det inf invertible 1 validate 0 ok 1 nans 0 inv_m00 0x0p+0 inv_m11 0x0p+0 inv_validate 27 flags_pred 4 flags_inv 4 round_dx -0x1.7d784p+26 round_dy 0x1.7d784p+26
inverse scale_1e200 det inf invertible 1 validate 0 ok 1 nans 0 inv_m00 0x0p+0 inv_m11 0x0p+0 inv_validate 27 flags_pred 4 flags_inv 4 round_dx -0x1.7d784p+26 round_dy 0x1.7d784p+26
inverse scale_1e154 det 0x1.1ccf385ebc8ap+1023 invertible 1 validate 0 ok 1 nans 0 inv_m00 0x1.573d68f903ea2p-512 inv_m11 0x1.573d68f903ea2p-512 inv_validate 27 flags_pred 0 flags_inv 0 round_dx 0x0p+0 round_dy 0x0p+0
inverse scale_1e153 det 0x1.6c8e5ca239029p+1016 invertible 1 validate 0 ok 1 nans 0 inv_m00 0x1.ad0cc33744e4bp-509 inv_m11 0x1.ad0cc33744e4bp-509 inv_validate 27 flags_pred 0 flags_inv 0 round_dx 0x1p-26 round_dy -0x1p-26
inverse rotlike_1e200 det inf invertible 1 validate 0 ok 1 nans 0 inv_m00 0x0p+0 inv_m11 0x0p+0 inv_validate 27 flags_pred 5 flags_inv 4 round_dx -0x1.7d784p+26 round_dy 0x1.7d784p+26
inverse rotlike_1e8 det 0x1.1c37937e08p+54 invertible 1 validate 0 ok 1 nans 0 inv_m00 0x1.5798ee2308c3ap-28 inv_m11 0x1.5798ee2308c3ap-28 inv_validate 27 flags_pred 0 flags_inv 0 round_dx 0x0p+0 round_dy 0x0p+0
scale_chain s 0x1.f4p+9 fwd_det 0x1.e848p+19 fwd_validate 0 ok1 1 inv_det 0x1.0c6f7a0b5ed8dp-20 inv_validate 0 inv_invertible 1 ok2 1 coeff_back 0x0p+0 point_dx 0x0p+0 point_dy 0x0p+0
scale_chain s 0x1.86ap+16 fwd_det 0x1.2a05f2p+33 fwd_validate 0 ok1 1 inv_det 0x1.b7cdfd9d7bdbcp-34 inv_validate 0 inv_invertible 1 ok2 1 coeff_back 0x1p-36 point_dx 0x1p-26 point_dy -0x1p-27
scale_chain s 0x1.e848p+19 fwd_det 0x1.d1a94a2p+39 fwd_validate 0 ok1 1 inv_det 0x1.19799812dea11p-40 inv_validate 27 inv_invertible 0 ok2 0 coeff_back 0x1.e847ep+19 point_dx 0x0p+0 point_dy 0x0p+0
scale_chain s 0x1.312dp+23 fwd_det 0x1.6bcc41e9p+46 fwd_validate 0 ok1 1 inv_det 0x1.6849b86a12b9ap-47 inv_validate 27 inv_invertible 0 ok2 0 coeff_back 0x1.312cfep+23 point_dx 0x0p+0 point_dy 0x0p+0
rotlike_1e8_chain ok1 1 ok2 0 inv_det 0x1.cd2b297d889bdp-55 coeff_back 0x1.7d784p+26
inverse col_1e308 det 0x1.1ccf385ebc8ap+1023 invertible 1 validate 0 ok 1 nans 0 inv_m00 0x1.cc359e067a348p-1024 inv_m11 0x1.fffffffffffffp-1 inv_validate 27 flags_pred 0 flags_inv 0 round_dx -0x1p-26 round_dy 0x1p-26
bounds_overflow empty 0 min 0x0p+0 0x0p+0 max 0x0p+0 0x1p+0 validate 0
bounds_rot90 empty 0 min -0x1.7d784p+26 0x0p+0 max 0x1.a4c912576cb47p-28 0x1.7d784p+26
bounds_empty 1
bounds_nan_input empty 0
points_n 2 p0 0x1.4p+2 0x1.8p+2 p1 0x1.8p+2 0x1p+2 empty_n 0
matrix3_tail 0x0p+0 0x0p+0 0x1p+0 nan0 1
insert_vs_compose coeff 0x0p+0 base_dx 0x0p+0 base_dy 0x0p+0 det 0x1.8p+2
insert_neg_scale img -0x1.8p+1 0x1p+2 det -0x1p+0
insert_large coeff 0x0p+0 base_dx 0x0p+0 base_dy 0x0p+0 validate 0
insert_zero_scale validate 27 invertible 0
vector_vs_point 0x1p+3 0x1.2p+3 op_eq 1
geom_eps 0x1.0c6f7a0b5ed8dp-20 det_eps 0x1.19799812dea11p-40 norm_eps 0x1.2725dd1d243acp-60 max_coord 0x1.7d784p+26
```

## -O0 versus -O2

Every double matches. The only differing line is `inverse rotlike_1e200`:

- `-O2`: `flags_pred 5 flags_inv 4` (FE_OVERFLOW|FE_INVALID, then FE_OVERFLOW)
- `-O0`: `flags_pred 4 flags_inv 4` (FE_OVERFLOW both)

`round_dx` and `round_dy` on that line are the same at both levels.

## Abort

`driver-O2 line` and `driver-O2 text`: exit 134, stdout empty.

## Oracle (ulp against Decimal sin/cos, position error at radius 1e8)

```
selfcheck sin1 0.84147098480789650665250232163029899962256306079837106567275170999191040439121500
selfcheck cos1 0.54030230586813971740093660744297660373231042061792222767009725538110039477306571
selfcheck pi 3.1415926535897932384626433832795028841971693993751058209749445923078164062864426
selfcheck sin_true_half_pi 1.0000000000000000000000000000000000000000000000000000000000000000000000000011429
selfcheck cos_true_half_pi 4.5725852347277972584822302769373280942809493789208779340852603985142711216078E-74
oracle zero ulp_sin 0 ulp_cos 0 pos_err 0E-229
oracle one ulp_sin 0 ulp_cos 0 pos_err 8.2376891836189494918739279035311573975231360924819627122014998866476224544451009E-9
oracle deg45 ulp_sin 1 ulp_cos 0 pos_err 8.0939310915219845345886918533902155089466740788985413057038731568907661235882220E-9
oracle deg90 ulp_sin 0 ulp_cos 0 pos_err 4.8089108505161892973042543654559574742512653330145853958182741281659180809571159E-25
oracle pi_half ulp_sin 0 ulp_cos 0 pos_err 4.8089108505161892973042543654559574742512653330145853958182741281659180809571159E-25
oracle pi ulp_sin 0 ulp_cos 0 pos_err 1.1605019738438008327685871872850158151888521818867922785619784169224329551752594E-24
oracle two_pi ulp_sin 0 ulp_cos 0 pos_err 3.4835179836267902930195597368719933591693108363376265802686889998291205610452334E-24
oracle a1e6 ulp_sin 0 ulp_cos 0 pos_err 5.3212026134403573208015727523400488974121442169173197011043587222237586933298693E-9
oracle a1e7 ulp_sin 0 ulp_cos 1 pos_err 2.6974004052165616983606308187676908799807281988853063091455177358582037620039841E-9
oracle a_neg1e7 ulp_sin 0 ulp_cos 1 pos_err 2.6974004052165616983606308187676908799807281988853063091455177358582037620039841E-9
oracle a1e8 ulp_sin 0 ulp_cos 1 pos_err 6.3330271543847460357718854204297084462377413128075048683870379550160315810108002E-9
oracle a_neg1e8 ulp_sin 0 ulp_cos 1 pos_err 6.3330271543847460357718854204297084462377413128075048683870379550160315810108002E-9
oracle a1e20 ulp_sin 0 ulp_cos 0 pos_err 8.2624274047827370193282444244352534051770970167552553553828136174641774413489709E-9
oracle a_neg1e20 ulp_sin 0 ulp_cos 0 pos_err 8.2624274047827370193282444244352534051770970167552553553828136174641774413489709E-9
oracle bound ulp_sin 0 ulp_cos 0 pos_err 7.0420191185076434313340056818872799809149182327078259721508921516208635312412860E-9
oracle just_over ulp_sin 0 ulp_cos 0 pos_err 4.1779580133605447189258962296579495249601293465902729143208437710089808578176747E-10
oracle just_over_neg ulp_sin 0 ulp_cos 0 pos_err 4.1779580133605447189258962296579495249601293465902729143208437710089808578176747E-10
```

Reference hexes are in `oracle_out.txt` on the same lines (`ref_sin`, `ref_cos`).

## Decimal conversions

```
0x1.a4c912576cb47p-28 6.123233995736766329e-09
0x1p-26 1.490116119384765625e-08
0x1p-27 7.450580596923828125e-09
0x1.6a09e667f3bcdp-26 2.107342425544701733e-08
0x1.e847ep+19 9.999990000000000000e+05
0x1.e848p+19 1.000000000000000000e+06
0x1.312cfep+23 9.999999000000000000e+06
0x1.312dp+23 1.000000000000000000e+07
0x1.7d784p+26 1.000000000000000000e+08
0x1.7d783fffffffep+26 9.999999999999997020e+07
0x1p-36 1.455191522836685181e-11
0x1.ffffffffffffep-1 9.999999999999997780e-01
0x1.ffffffffffffcp-1 9.999999999999995559e-01
lost_1e6 999999.0
far_dy 2.9802322387695312e-08
```

`lost_1e6` is `0x1.e848p+19 - 1` (the coefficient gap when the second inverse of `scaling(1e6)` returns the identity). `far_dy` is `1e8` minus the far-mirror y coordinate.
