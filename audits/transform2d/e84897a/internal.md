# Internal audit: transform2d

- source_commit: e84897a (`git log -1 --format=%h -- nscad`)
- Date of measurement: 2026-12-13
- Compiler: Apple clang 21.0.0 (clang-2100.1.1.101), target arm64-apple-darwin27.2.0
- Scope files: `nscad/include/nscad/transform2d.hpp`, `nscad/src/geometry/Transform2D.cpp`
- Index: 50 function nodes on those two files. Each out-of-line method is stored twice (header declaration and cpp definition). Callers attach to one of the two nodes. Every unique function is covered below.
- Carry-over backlog: none. No OPEN item targets a file of this unit.
- Next free id used here: ACT-GEOMETRY-001 through ACT-GEOMETRY-005. These ids are proposals in this report only.

`Transform2D` is a 2x3 affine map. The homogeneous row is hardcoded `0, 0, 1`. A point maps as `x' = m00*x + m01*y + m02`, `y' = m10*x + m11*y + m12`. Composition is `(A * B) * P = A * (B * P)`, so B runs first (`nscad/include/nscad/transform2d.hpp:18-26`, `:130-132`, `nscad/src/geometry/Transform2D.cpp:108-126`).

Policy constants used by this unit (`nscad/include/nscad/policy.hpp:17`, `:26`, `:35`, `:38`):

- `MAX_COORDINATE = 1e8`
- `GEOMETRIC_EPS = 1e-6` (aliased as `GEOMETRIC_TOLERANCE` at `nscad/include/nscad/geometry.hpp:31`)
- `DET_EPS = 1e-12` (bits `0x1.19799812dea11p-40`)
- `NORMALIZATION_EPS = 1e-18` (bits `0x1.2725dd1d243acp-60`)

`KernelError::None = 0`, `InvalidCoordinates = 1`, `SingularTransform = 27` (`nscad/include/nscad/geometry.hpp:58-86`).

Independent trig reference: `oracle.py` (Decimal, 80 digits, Machin pi, Taylor sin/cos after an integer reduction). It does not call libm and does not call nscad math. Self-check: sin(1) = 0.8414709848078965..., cos(1) = 0.5403023058681397..., pi matches the Machin expansion. The series residual of true pi/2 is about 1e-72, far below one double ULP.

Optimization check: `-O0` and `-O2` double results match on every printed line. The only difference is `rotlike_1e200 flags_pred` (`5` at `-O2`, `4` at `-O0`). That is `FE_OVERFLOW|FE_INVALID` versus `FE_OVERFLOW`. Per LES-POLICY-008 the flag word is not the defect. FE bits on this clang: INVALID 1, DIVBYZERO 2, OVERFLOW 4, UNDERFLOW 8, INEXACT 16.

## Lessons checked

| ID | Match on this unit |
| --- | --- |
| LES-POLICY-004 | Holds. `inverse` calls `is_invertible()` (`Transform2D.cpp:130`). `abs(det) > DET_EPS` is strict. Measured: det == DET_EPS, det == -DET_EPS, and `nextafter(DET_EPS, 0)` are not invertible, `validate` is 27, `inverse` returns identity with ok=0. `nextafter(DET_EPS, 1)` is invertible, `validate` is 0, round-trip of (1e8, -1e8) error is 0. A NaN entry is not invertible and `validate` is 1. |
| LES-POLICY-005 | The squared-length floor is used as m^2 (`len_sq < NORMALIZATION_EPS` at `Transform2D.cpp:77`). The defect below is the magnitude of that floor, not a metres-versus-m^2 mix-up. |
| LES-POLICY-008 | Applied. Doubles match at `-O0` and `-O2`. The one flag-word difference is recorded and is not filed. |
| LES-POLICY-010 | Applied at coordinate 1e8. Absolute `DET_EPS` fails inside that envelope (ACT-GEOMETRY-002). |
| LES-POLICY-011 | The identical-point mirror and the identity-on-failed-inverse are pinned by tests. A fix has to update those tests in the same step. |
| LES-MATH-001 | Holds. `rotation` and `from_block_insert` call `detail::sincos_reduced` (`Transform2D.cpp:33`, `:41`, `:15`). `|a| <= 2^20` uses `math::sincos`; above that, Payne-Hanek. Neither branch calls libm `fmod` (`nscad/src/internal/angle_reduce.hpp:11-16`, `nscad/src/math/TrigSinCos.cpp:135-157`, `MAX_RAD_BITS` at `nscad/src/math/TrigReduce.hpp:21`). |
| LES-MATH-003 | The two composition sites in this unit (`rotation`, `from_block_insert`) go through `sincos_reduced`. Large-angle samples match the independent oracle within 1 ULP. |
| LES-MATH-006 | Holds. `rotation(deg_to_rad(90))` cosine bits are `0x3c91a62633145c07`. The hex lives in `nscad/include/nscad/math.hpp:27-28`. `transform2d.hpp:52-55` states the same residual without repeating the hex. |
| LES-MATH-009 | One libm call on this unit: `std::sqrt` at `Transform2D.cpp:83`. Mirror rows matched at `-O0` and `-O2` on this Apple clang. Other platforms were not measured. |
| LES-INTERNAL-001 | Matches `nearly_equals` (ACT-GEOMETRY-001). `abs(a-b) > eps` is false when `a-b` is NaN, so a NaN entry compares as within tolerance. |

No other lesson names this unit.

## Contract of every function

Factories do not validate. They write the six entries and return. `validate()` is the check, and it does not modify the matrix (`transform2d.hpp:112-116`, `Transform2D.cpp:154-163`). It does not apply `MAX_COORDINATE`. Non-finite entry returns `InvalidCoordinates` (1). Otherwise `!is_invertible()` returns `SingularTransform` (27). Otherwise `None` (0).

`is_invertible(eps = DET_EPS)` is `abs(determinant()) > eps` (`transform2d.hpp:108-109`). The test is strict. A NaN determinant is not greater than `DET_EPS`, so it is not invertible. A caller-supplied `eps` of NaN or +Inf makes the predicate false for the identity (measured). A caller-supplied negative `eps` makes the zero matrix report invertible (measured). The default `eps` is the contract that callers use.

`inverse(ok = nullptr)` (`Transform2D.cpp:129-150`): if `!is_invertible()`, set `*ok = false` when `ok` is non-null and return `identity()`. The input matrix is unchanged. A null `ok` drops the only failure signal; measured on `scaling(0, 1)`, the return is the identity and the call does not abort. On success, `*ok = true` and the cofactor inverse is returned: `m00' = d/det`, `m01' = -b/det`, `m02' = (b*ty - d*tx)/det`, `m10' = -c/det`, `m11' = a/det`, `m12' = (c*tx - a*ty)/det`. When `abs(det)` overflows to infinity the predicate is true, `ok` is set true, and the divisions produce a zero matrix (ACT-GEOMETRY-003).

`determinant()` is `m00*m11 - m01*m10` (`transform2d.hpp:104-106`). A product of finite entries can be +Inf or NaN.

`nearly_equals(rhs, eps = GEOMETRIC_TOLERANCE)` returns false only when `abs(diff) > eps` for some entry (`Transform2D.cpp:203-209`). A NaN difference does not fail that test (ACT-GEOMETRY-001). A NaN `eps` makes every pair match. A negative `eps` makes a matrix fail to match itself. `is_identity(eps)` uses `<= eps` against the identity entries (`Transform2D.cpp:166-172`). A NaN entry, a NaN `eps`, or a negative `eps` yields false. For finite values the inclusive boundary agrees with `nearly_equals`: a difference equal to `eps` matches. `operator==` is `std::array` equality (`Transform2D.cpp:212-214`): -0 equals +0, NaN equals NaN is false. `operator!=` is the negation (`transform2d.hpp:152`).

`from_block_insert` (`Transform2D.cpp:12-22`) builds `T(insert) * R(rotation) * S(sx, sy) * T(-base)` in closed form. The header precondition (`transform2d.hpp:75-77`) says the caller already validated a finite insert point, a finite rotation, and a finite non-zero scale, and that `base_point` is finite. This function performs no checks. A `CadEntity` whose payload is not Text, MText, Insert, or Dimension aborts in `rotation_rad()` (`nscad/include/nscad/entities.hpp:373`). Text has `rotation_rad` and then aborts in `scale()`, which calls `one<InsertData>` (`entities.hpp:405`, abort at `:483`). Measured on the final `-O2` binary: argv `line` (default entity, a Line) and argv `text` both raise SIGABRT, exit 134, empty stdout.

| Function | Lines | Invalid / edge input | What is returned | Mode |
| --- | --- | --- | --- | --- |
| `Transform2D()` | hpp:30-32 | none | identity entries | writes |
| `Transform2D(m00..m12)` | hpp:37-40 | NaN, Inf accepted | the six values unchanged | writes, no check |
| `identity()` | hpp:43-45 | none | same as the default constructor | writes |
| `translation(dx, dy)` | cpp:25-28 | NaN/Inf stored in tx, ty | linear part stays identity | continues |
| `translation(Point2D)` | hpp:48-50 | forwards to the pair overload | same | continues |
| `rotation(angle)` | cpp:30-36 | NaN/Inf angle: four linear NaNs, tx = +0, ty = +0 | sincos_reduced | continues |
| `rotation(angle, pivot)` | cpp:38-46 | NaN angle poisons all six entries, including tx, ty | same sincos, then `T(pivot)*R*T(-pivot)` | continues |
| `scaling(s)` | hpp:59-61 | forwards to `(s, s)` | diagonal | continues |
| `scaling(sx, sy)` | cpp:48-51 | zero scale is singular; NaN/Inf stored | diagonal, translation 0 | continues |
| `scaling(sx, sy, pivot)` | cpp:53-58 | `tx = pivot.x*(1-sx)`, `ty = pivot.y*(1-sy)` | no invertibility check | continues |
| `mirror_x()` | cpp:60-64 | none | det exactly -1, `y' = -y` | writes |
| `mirror_y()` | cpp:66-70 | none | det exactly -1, `x' = -x` | writes |
| `mirror(p1, p2)` | cpp:72-101 | `len_sq < NORMALIZATION_EPS`: point reflection through p1, det +1. NaN/Inf axis: six NaNs. Else Householder line reflection | header text says line reflection only (hpp:67) | silent branch |
| `from_block_insert` | cpp:12-22 | wrong payload aborts. Zero scale is singular and is still returned | closed form of T*R*S*T(-base) | precondition, else abort |
| `shear(shx, shy)` | cpp:103-106 | `shear(1, 1)` has det 0. NaN stored | `[[1, shx, 0], [shy, 1, 0]]` | continues |
| `m00`..`m12`, `tx`, `ty` | hpp:83-92 | none | the stored double | read |
| `translation_vector()` | hpp:93 | none | `{tx, ty}` | read |
| `matrix3x3()` | hpp:97-101 | none | six entries plus the tail `0, 0, 1`, even when an entry is NaN | read |
| `determinant()` | hpp:104-106 | overflow to Inf, or NaN | the product | continues |
| `is_invertible` | hpp:108-109 | NaN det is not invertible. Inf det is invertible | bool, matrix unchanged | reject by predicate |
| `validate` | cpp:154-163 | see above | KernelError, matrix unchanged | reject by code |
| `inverse` | cpp:129-150 | not invertible: identity and ok=false. Inf det: zero matrix and ok=true | see above | identity sentinel, or silent zero |
| `is_identity` | cpp:166-172 | NaN entry or NaN/negative eps: false | bool | compare |
| `operator*(Transform2D)` | cpp:108-126 | NaN/Inf propagate by arithmetic | composed 2x3 | continues |
| `operator*=` | hpp:124-127 | assigns `*this * rhs` | reference to `*this` | continues |
| `transform` | hpp:130-133 | NaN/Inf propagate | the image point | continues |
| `operator*(Point2D)` | hpp:135-137 | calls `transform` | same point | continues |
| `transform_vector` | hpp:140-143 | ignores translation | linear image | continues |
| `transform_bounds` | cpp:175-191 | empty input: default empty box. Non-finite corner images are dropped by `Bounds2D` | AABB of the surviving corners | silent drop |
| `transform_points` | cpp:194-200 | empty input: empty vector. Order kept | one image per input | continues |
| `nearly_equals` | cpp:203-209 | NaN difference counts as equal | bool | compare |
| `operator==` / `operator!=` | cpp:212-214, hpp:152 | NaN is not equal to NaN. -0 equals +0 | bool | compare |

`transform_bounds` calls `Bounds2D::Bounds2D(Point2D, Point2D)` and `Bounds2D::expand` (`nscad/src/geometry/Bounds.cpp:11-36`). A non-finite corner makes the constructor emit an empty box. `expand` ignores a non-finite point. Those are the direct callees.

## Measurements

Bit-exact on the cases that were run (error 0, so no extra error figure):

- Default constructor equals `identity()`, det = 1, `validate` = 0.
- `translation(10.5, -20.25)` of (3, -4) is (13.5, -24.25). `transform_vector` leaves (3, -4) unchanged. The `Point2D` overload matches the pair overload.
- `translation(-0, -0) == identity`. Sign bits of tx and ty are 1.
- `scaling(2, -3)` of (4, 5) is (8, -15), det = -6. The uniform overload matches `scaling(2, 2)`.
- `scaling(2, 2, pivot (10, 10))` of (12, 13) is (14, 1).
- `shear(0.5, -0.25)` of (1, 1) is (1.5, 0.75), det = 1.125. `shear(1, 1)` is not invertible.
- `mirror_x` and `mirror_y` of (3, 5) are (3, -5) and (-3, 5), det = -1 exactly. `mirror` of the segment (0, 0)-(1, 0) is bit-identical to `mirror_x`, and (0, 1) maps to (0, -1).
- `rotation(0)` and `rotation(-0)` equal the identity. `m10` of `rotation(-0)` has sign bit 1.
- `rotation(angle, pivot (1e8, -1e8))` matches `T*R*T(-pivot)` with coefficient difference 0 and image difference 0 at angle 0.3.
- The pivot stays fixed (error 0) for angles 0, `deg_to_rad(90)`, 1e-8, 0.3, 1e8, 1e20, and the double just above 2^20.
- Composition of the finite translation/rotation/scale sample is associative with coefficient difference 0 and point difference 0. `operator*=` matches `operator*`.
- `transform_points` of {(0, 0), (1, -2)} by `translation(5, 6)` is {(5, 6), (6, 4)}. Empty input has size 0.
- `matrix3x3` tail is 0, 0, 1 when m02 is NaN.
- `from_block_insert` matches the factory product with coefficient difference 0 for (insert (10, 20), scale (2, 3), rotation 0.7, base (2, 3)) and for (insert (1e8, -1e8), scale (2, -3), rotation 1e8, base (-1e8, 1e8)). The base point maps onto the insert point with error 0. Negative scale (sx=-1, sy=1) sends (3, 4) to (-3, 4), det = -1. Zero scale: `validate` = 27, not invertible.
- `scaling(1e3, 1e3)` inverse chain: both inverses succeed, coefficient round-trip 0, point round-trip of (1e8, -4e7) error 0.
- Empty bounds stay empty. Identity of a NaN-corner box is reported under ACT-GEOMETRY-005.

Results that are not bit-exact:

Quarter turn. `deg_to_rad(90)` equals `PI * 0.5` as doubles (`geometry.hpp:33`, `:451`). `rotation` of that angle has cosine bits `0x3c91a62633145c07` (the documented residual). Image of (1e8, 0): x = `0x1.a4c912576cb47p-28` = 6.123233995736766e-9 m, y error = 0. Bounds of [0, 1e8]^2: min x = -1e8, max x = that same residual, y in [0, 1e8]. Versus the true sin/cos of the double `fl(pi/2)`, the position error at radius 1e8 is 4.81e-25 m (multiply rounding only). The 6.12e-9 m figure is the distance from the exact quarter turn (0, R), and it is below `GEOMETRIC_EPS`.

Pivot fixed point at angle `PI`, pivot (1e8, -1e8): dx = dy = `0x1p-26` = 1.4901161193847656e-8 m (one ULP of 1e8). hypot = `0x1.6a09e667f3bcdp-26` = 2.107342425544702e-8 m. Below `GEOMETRIC_EPS`.

Rotation versus the Decimal oracle, position error at radius 1e8 against the true sin/cos of that double. ULP is the kernel value minus the oracle value.

| Angle | ULP sin | ULP cos | Position error (m) |
| --- | --- | --- | --- |
| 0 | 0 | 0 | 0 |
| 1 | 0 | 0 | 8.24e-9 |
| deg_to_rad(45) | 1 (kernel `0x3fe6a09e667f3bcd`, oracle `0x3fe6a09e667f3bcc`) | 0 | 8.09e-9 |
| deg_to_rad(90) and pi/2 | 0 | 0 | 4.81e-25 |
| pi, two_pi | 0 | 0 | 1.16e-24, 3.48e-24 |
| 1e6 | 0 | 0 | 5.32e-9 |
| +/-1e7 | 0 | 1 | 2.70e-9 |
| +/-1e8 | 0 | 1 | 6.33e-9 |
| +/-1e20 | 0 | 0 | 8.26e-9 |
| 2^20 and the next double above it (both signs) | 0 | 0 | 7.04e-9 and 4.18e-10 |

Every position error is below 1e-6 m. On this platform, libm `sin(1)` and `cos(1)` are bit-identical to the kernel. That libm line is a cross-check, not the reference.

Ordinary inverse of `T * R(0.75) * S(1.5, 0.8)`: ok=1, inverse `validate` = 0, round-trip of (1e8, -1e8) is one ULP: dx = `0x1p-26` = 1.4901161193847656e-8 m, dy = -1.4901161193847656e-8 m.

`scaling(1e5)` inverse chain still succeeds. Coefficient round-trip error `0x1p-36` = 1.455191522836685e-11. Point error at (1e8, -4e7): dx = 1.4901161193847656e-8 m, dy = -7.450580596923828e-9 m.

Line mirror through (0, 0) and (1, 1), image of (1, 0): (0, `0x1.ffffffffffffep-1`) = (0, 0.999999999999999778). Second application: (`0x1.ffffffffffffcp-1`, 0) = (0.999999999999999556, 0), two ULPs short of (1, 0). det = `-0x1.ffffffffffffcp-1`. `mirror(p1, p2)` is not `operator==` to `mirror(p2, p1)`. Far diagonal through (+/-1e8, +/-1e8), image of (1e8, -1e8): x = -1e8 exactly, y = `0x1.7d783fffffffep+26` = 99999999.999999702, short of 1e8 by 2.980232238769531e-8 m. These ULP gaps are below `GEOMETRIC_EPS`.

## Findings

### ACT-GEOMETRY-001 DEFECT API_CONTRACT

`nearly_equals` treats a NaN difference as inside tolerance (`Transform2D.cpp:203-209`). Same ordered-compare hole as LES-INTERNAL-001.

Measured:

- `rotation(NaN).nearly_equals(identity)` is 1. `is_identity` is 0, `operator==` is 0, `validate` is 1, four NaNs, tx = +0.
- `rotation(Inf)` is the same: `nearly_equals(identity)` is 1, `validate` is 1, four NaNs, tx = +0.
- `rotation(NaN, pivot)` poisons all six entries (tx is NaN).
- `translation(1e6, -1e6).nearly_equals(identity, NaN)` is 1, while `identity.is_identity(NaN)` is 0.
- `identity.nearly_equals(identity, -1)` is 0 and `is_identity(-1)` is 0.

The default-eps result on a public `rotation(NaN)` matrix is the defect. NaN `eps` and negative `eps` are caller misuse and are recorded in the contract table. No inspected test asserts `nearly_equals` on a NaN matrix.

Core callers of `nearly_equals` and `is_identity`: none.

### ACT-GEOMETRY-002 DEFECT NUMERIC_POLICY

`abs(det) > DET_EPS` is not mathematical invertibility, and the set accepted by `validate()` is not closed under `inverse()`. Inside the coordinate envelope a uniform scale of 1e6 is a well-conditioned map (condition number 1). Its inverse is a uniform scale of 1e-6, whose determinant equals `DET_EPS` exactly, and the strict test rejects it.

Measured `scaling(s, s)`:

| s | forward det | forward validate | ok1 | inverse det | inverse validate | inverse invertible | ok2 | coeff error of inverse(inverse) | point error of forward(inverse(p)) |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 1e3 | finite | 0 | 1 | about 1e-6 | 0 | 1 | 1 | 0 | 0 |
| 1e5 | finite | 0 | 1 | about 1e-10 | 0 | 1 | 1 | 1.455e-11 | 1.49e-8, -7.45e-9 |
| 1e6 | `0x1.d1a94a2p+39` (= 1e12) | 0 | 1 | `0x1.19799812dea11p-40` (= DET_EPS) | 27 | 0 | 0 | `0x1.e847ep+19` = 999999 | 0 |
| 1e7 | finite, about 1e14 | 0 | 1 | below DET_EPS | 27 | 0 | 0 | `0x1.312cfep+23` = 9999999 | 0 |

The point column is the first inverse applied to (1e8, -4e7), then the forward map. Error 0 means the inverse really is scale `1/s`. The coefficient column is `inverse(inverse(M))` against M. On failure that second inverse is the identity, so the gap is about `|s| - 1` (999999 for s = 1e6, which is `1e6 - 1`).

A rotation-like matrix with entries +/-1e8 (det about 2e16, every entry inside `MAX_COORDINATE`) has the same shape: ok1 = 1, point round-trip error 0, inverse det `0x1.cd2b297d889bdp-55` (about 5e-17), ok2 = 0, coefficient gap `0x1.7d784p+26` = 1e8.

Threshold for a uniform scale: `|det| = s^2`, and `|det|` must stay strictly above `DET_EPS` after inversion, so `|s|` must stay strictly below 1e6. `scaling(1e6)` is the first uniform sample that fails. `Selection.cpp:629` calls `is_invertible()` with the default eps, so `transform_selection` accepts these matrices. Core callers of `inverse()`: none (the only caller in the index is the method itself, and tests). This is separate from the overflow in ACT-GEOMETRY-003: here every entry and the determinant stay finite.

### ACT-GEOMETRY-003 DEFECT NUMERIC_POLICY

When `m00*m11 - m01*m10` overflows to +Inf, `is_invertible` is true (`abs(Inf) > DET_EPS`), `validate` returns `None`, and `inverse` sets ok=true and returns the zero matrix. The image of (1e8, -1e8) under forward-then-inverse is the origin.

Measured:

| Matrix | det | invertible | validate | ok | inv m00 | inv m11 | inv validate | round-trip dx, dy | flags |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| scaling(1e200) | +Inf | 1 | 0 | 1 | 0 | 0 | 27 | -1e8, +1e8 | OVERFLOW, OVERFLOW |
| scaling(1e308) | +Inf | 1 | 0 | 1 | 0 | 0 | 27 | -1e8, +1e8 | OVERFLOW, OVERFLOW |
| rotlike entries 1e200 | +Inf | 1 | 0 | 1 | 0 | 0 | 27 | -1e8, +1e8 | OVERFLOW or OVERFLOW\|INVALID at -O2 on the predicate, OVERFLOW on the inverse |
| scaling(1e154) | finite, near DBL_MAX | 1 | 0 | 1 | tiny non-zero | same | 27 | 0, 0 | 0 |
| scaling(1e153) | finite | 1 | 0 | 1 | tiny non-zero | same | 27 | one ULP, one ULP | 0 |
| scaling(1e308, 1) | finite, near DBL_MAX | 1 | 0 | 1 | subnormal-scale | almost 1 | 27 | -1 ULP, +1 ULP (1.49e-8 m) | 0 |

`scaling(1e154)` and `scaling(1e308, 1)` still have a finite determinant. Their inverse exists as a floating-point matrix and the point round-trip is 0 or one ULP, but `validate` of the inverse is 27 because `|det(inverse)|` is far below `DET_EPS`. That part is the same absolute floor as ACT-GEOMETRY-002. The new failure is the Inf branch: ok=true together with a zero matrix, which sends every finite point to the origin.

Coefficients and coordinates that all lie in `[-1e8, 1e8]` cannot overflow the determinant (the maximum magnitude is about 2e16). The Inf branch needs a product outside that envelope. `selection_set_transforms.cpp:724-729` composes `rotation(pi/4) * scaling(DBL_MAX, DBL_MAX)` and expects `InsertShear` with the insert left in place. That is a later selection refusal. It does not assert `validate()` or `inverse()` on that product. `DBL_MAX` is finite, so `finite_matrix` (`Selection.cpp:307-309`) accepts it, and an overflowing determinant still passes `is_invertible` at `Selection.cpp:629`.

### ACT-GEOMETRY-004 DEFECT API_CONTRACT

`mirror(p1, p2)` is documented as reflection across the line (`transform2d.hpp:67`). The implementation switches on `len_sq < NORMALIZATION_EPS` (`Transform2D.cpp:72-80`). Below the cut it returns the point reflection through p1, determinant +1. On the cut and above it returns the Householder line reflection.

Measured on the axis from (0, 0) toward (1, 0.5), length `sqrt(NORMALIZATION_EPS)`:

- Endpoint whose `len_sq` is bit-identical to `NORMALIZATION_EPS`: line branch (below = 0). det = `-0x1.ffffffffffffcp-1` (about -1, two ULPs short). Image of (1, 0.5) is about (1, -0.5), one ULP off each coordinate.
- The next double toward 0: point branch (below = 1). det = +1 exactly. Image of (1, 0.5) is exactly (-1, -0.5).

One ULP of endpoint motion flips the orientation and moves the image by about 2 m in x.

Separately, an axis of length 5e-7 m is shorter than `GEOMETRIC_EPS` (1e-6 m) and still takes the line branch, because `len_sq` is about 2.5e-13, which is above 1e-18. Mirror across that short x-axis sends (1, 0) to (1, 0). Mirror across the short y-axis sends (1, 0) to (-1, 0). Both determinants are exactly -1. A direction shorter than the geometric tolerance is still a real reflection.

Identical points (2, 3), (2, 3): image of (0, 0) is (4, 6), det = +1, `validate` = 0. `BlockMath.cpp:125` negates bulges only when `det < 0`, so this matrix would not flip bulges. `mirror` has zero core callers, so that interaction is latent.

NaN or Inf endpoints return a six-NaN matrix, `validate` = 1. No rejection and no clamp.

`nscad/tests/geometry/transform2d_basics.cpp:240-246` pins the identical-point image (0, 0) -> (4, 6) within 1e-12, and pins the point (2, 3) as fixed. A change that still point-reflects an exactly coincident pair keeps that test. A change that rejects a zero-length axis has to rewrite it (LES-POLICY-011). The diagonal test at `transform2d_basics.cpp:112-117` allows 1e-9, which is wider than the 1 ULP residual measured here, so it does not lock that residual in as a required value.

`std::sqrt` at `Transform2D.cpp:83` is the libm call. Those mirror lines matched at `-O0` and `-O2` on this clang. Other platforms were not measured.

### ACT-GEOMETRY-005 DEFECT NUMERIC_POLICY

`transform_bounds` does not look at `validate()`. It maps the four corners and lets `Bounds2D` drop non-finite images (`Transform2D.cpp:175-191`, `Bounds.cpp:16-20`, `Bounds.cpp:24-26`).

Measured: `scaling(1e308, 1)` has a finite determinant and `validate` = 0. The box [0, 2] x [0, 1] comes back non-empty with min (0, 0) and max (0, 1). Width is 0. The images of the x=2 corners are infinite and are dropped, so only the x=0 edge remains.

A hand-built box with `empty = false` and min x = NaN, passed through the identity, also comes back non-empty. The constructor empties on the NaN corner, then `expand` restores the box from the finite corners only.

Products of values inside `MAX_COORDINATE` stay finite (`1e8 * 1e8 = 1e16`). This collapse needs an overflowing product, the same envelope as ACT-GEOMETRY-003. Callers: `local_bounds` (`nscad/src/block/BlockApi.cpp:75` and `:84`) and `expand_block_corners` (`nscad/src/block/BlockResolve.cpp:134`).

## Direct call sites (not re-audited as their own modules)

- `CadDatabase::transform_selection` (`Selection.cpp:619-631`): non-finite matrix returns 0 and `InvalidCoordinates` before mutation. Otherwise `!is_invertible()` returns 0 and `SingularTransform`. The comment at line 628 says a singular matrix collapses geometry. The check uses the default `DET_EPS`, so ACT-GEOMETRY-002 matrices pass. `finite_matrix` is lines 307-309.
- `apply_record_transform` (`Selection.cpp:443-477`) multiplies the stored insert placement by the caller matrix and decomposes T*R*S. Shear fails with `InsertShear`. That decomposition was not re-audited.
- `from_block_insert` callers: `resolve_walk` (`BlockResolve.cpp:67`), `expand_block_corners` (`BlockResolve.cpp:129`), `expand_insert_bounds` (`BlockResolve.cpp:209`), `local_bounds` (`BlockApi.cpp:75`).
- `transform_entity` (`BlockMath.cpp:109-128`) uses `determinant()` and negates polyline bulges when `det < 0`. A second `determinant()` sits on the ellipse composition at `BlockMath.cpp:229`. `svd_linear` (`BlockMath.cpp:25-39`) reads `m00`, `m01`, `m10`, `m11` and calls `transform_vector`.
- Core callers of `inverse`, `validate`, `nearly_equals`, `is_identity`, `mirror`, `shear`, and `transform_points`: none.

## Tests inspected

Relevant ranges only. None of them asserts a numeric result that contradicts the measurements above.

Pins that agree with this audit:

- `nscad/tests/geometry/transform2d_basics.cpp:305-333` locks the strict `DET_EPS` boundary, including equality, one ULP below, one ULP above, and the NaN-entry inverse (identity, ok=false).
- `transform2d_basics.cpp:185-187` and `:249-251` lock identity-on-failed-inverse for a singular matrix and for `scaling(0, 1)`.
- `transform2d_basics.cpp:240-246` locks the identical-point mirror (ACT-GEOMETRY-004).
- `nscad/tests/test_math_migration_geometry.cpp:70-74` freezes the 90-degree cosine bits `0x3c91a62633145c07`.
- `test_math_migration_geometry.cpp:180-207` allows at most 1 ULP on the 1e7 and 1e8 rotations. The kernel values sit inside that allowance. The 45-degree row at lines 63-66 freezes the kernel sin bits, which are 1 ULP from the Decimal oracle and inside the documented `math::sincos` bound (`math.hpp:20-21`).
- `nscad/tests/input_gate/transform_snap_errors.cpp:18-39` matches `validate` for identity, a NaN translation, an Inf rotation, `scaling(0, 1)`, and a proper axis mirror.
- `nscad/tests/geometry/selection_set_transforms.cpp:533` and `:722-723`, and `nscad/tests/input_gate/edit_api_errors.cpp:91-92`, expect `SingularTransform` for a zero scale. Consistent.
- `nscad/tests/test_error_contract.cpp:38` locks `SingularTransform` as the integer 27.

Other listed tests call `transform_selection` with a translation, a rotation, or a positive scale, or they include the header. They do not assert an inverse, a `nearly_equals` on NaN, a determinant floor, or a degenerate mirror:

- `nscad/tests/atomicity/edit_all_or_nothing.cpp:376`, `operation_scope.cpp:95` and `:173`, `selection_edit_step.cpp:237` (`scaling(1e-7, 1)` or `rotation(0.5)`).
- `nscad/tests/geometry/block_insert_transform.cpp` (full file, 113 lines) checks `from_block_insert` placement, including a negative scale.
- `nscad/tests/geometry/bulge_arc_math.cpp:493`, `dimension_text_angle.cpp:121`, `hatch.cpp:98`, `selection_insert_contract.cpp:68-69` and `:219-257`.
- `nscad/tests/input_gate/hatch_loop_simplicity.cpp:303`, `polyline_bulge_rule.cpp:226`.
- `nscad/tests/refint/copy_selection_hatch_ids.cpp:111`, `refint/edit.cpp:103`, `:192`, `:221`.
- `nscad/tests/test_determinism_corpus.cpp:133-142`.
- `nscad/tests/test_includes.cpp:8`.
- `nscad/tests/test_math_migration_edit.cpp:144-145`.
- `selection_set_transforms.cpp:724-729` expects `InsertShear` for `scaling(DBL_MAX)` composed with a rotation. See ACT-GEOMETRY-003.

No inspected test contradicted the measured values. The tests that pin identity-on-failure and the coincident-point mirror will need a same-step edit if those contracts change (LES-POLICY-011).

## What is correct and is not re-filed

- LES-POLICY-004 boundary behavior, including NaN rejection inside `inverse`.
- LES-MATH-006 residual and the large-angle samples within 1 ULP of an independent Decimal sin/cos.
- Factory algebra for translation, scale, shear, axis mirrors, pivot rotation, composition, and `from_block_insert` on valid Insert entities.
- First-inverse point round-trips at coordinate 1e8 for ordinary rigid/scale maps, with at most one ULP (1.49e-8 m), under `GEOMETRIC_EPS`.
