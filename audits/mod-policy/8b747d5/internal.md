# Internal audit: mod-policy (Policy & Kernel Umbrella)

Host: arm64, Darwin. `sizeof(size_t) = sizeof(long long) = sizeof(std::streamoff) = 8`. `long double` has 53 mantissa bits, the same as `double`, so it was not used as a higher-precision reference. Integer references were an IEEE-754 binary64 floor/ceil (no `std::floor` / `std::ceil`), a Newton integer square root for `1/sqrt(2)`, and a Machin series for π. The kernel was compiled with `-std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off`. `nscad/` and the wiki repo were not modified.

Drivers: `audits/mod-policy/8b747d5/audit.cpp` (exit 0, oracle mismatches 0) and `audits/mod-policy/8b747d5/followup.cpp`. Umbrella parse: `audits/mod-policy/8b747d5/umbrella.cpp` (`-fsyntax-only`, success).

## Verdict

`nearly_equal`, `is_zero`, and the five checked conversions do what their comments say on finite values, including NaN, infinities, signed zero, subnormals, and the `2^53` boundary. The conversion results matched the bit oracle on every sample; failures left the output unchanged.

The defects are in the tolerance set, not in those conversions:

1. `inverse()` and `is_invertible()` / `validate()` disagree when `|det| == DET_EPS`.
2. `MIN_ARC_STEP_RAD` forces chord errors far above `TESSELLATION_CHORD_ERROR` on large arcs.
3. `DET_EPS` sits below the rounding noise of matrices whose entries are near `MAX_COORDINATE`.
4. `is_zero` (`<=`) and `MIN_LEN_SQ` (`<`) disagree at exactly 1 μm, and `normalized()` then returns the zero vector.
5. `NORMALIZATION_EPS` and `PARALLEL_REL_TOL` are not on the same scale as `GEOMETRIC_EPS`.
6. The comment on `ANGLE_EPS` is off by a factor of about 995. The absolute angle is also not the 1 μm arc-length tolerance except near radius 1000 m.

`kernel.h` parses and is transitively complete. Its leading comment is stale. Several caller counts on `wiki/sources/mod-policy.md` do not match the source.

## What the functions compute

### `nearly_equal` and `is_zero`

`nscad/include/nscad/policy.hpp:119-125`

```
nearly_equal(a, b, eps)  =  |a - b| <= eps
is_zero(a, eps)          =  |a| <= eps
```

Default `eps` is `GEOMETRIC_EPS`. Both are closed absolute tests. There is no relative term and no ULP term.

Finite checks that came out true, all bit decisions (no rounding residual in the Boolean):

| Input | Result |
|---|---|
| `is_zero(0)`, `is_zero(-0)` | true |
| `is_zero(GEOMETRIC_EPS)` | true |
| `is_zero(nextafter(GEOMETRIC_EPS, +∞))` | false |
| `is_zero(NaN)`, `is_zero(±∞)` | false |
| `nearly_equal(1, 1)` and `nearly_equal(1, 1, 0)` | true |
| `nearly_equal(NaN, NaN)`, `nearly_equal(±∞, ±∞)`, `nearly_equal(+∞, −∞)` | false |
| `nearly_equal(DBL_MAX, -DBL_MAX)` | false (`|a-b|` overflows to ∞, and ∞ ≰ 1e-6) |

Edges that are not an equivalence relation:

- `nearly_equal(∞, ∞)` is false because `|∞−∞|` is NaN. The predicate is not reflexive on non-finite values.
- `is_zero(0, -1)` and `nearly_equal(1, 1, -1)` are false. A negative tolerance accepts nothing, including exact equality. `eps = NaN` likewise accepts nothing.
- `nearly_equal(0, ∞, ∞)` is true, because `|0−∞| = ∞` and `∞ <= ∞`.

At `MAX_COORDINATE` the default ball is 67 ULPs wide. One ULP there is bit-identical to `2^-26` (`1.490116119384765625e-8`). The comment at `policy.hpp:14-16` states that value; the measured `nextafter(1e8, +∞) - 1e8` matches it bit for bit. `GEOMETRIC_EPS / ulp(1e8) = 67.1088639999999969632`. Walking `nextafter` upward, `nearly_equal(1e8, x)` stays true for 67 steps. The last accepted gap prints as `9.9837779998779296875e-7` (about `1.62e-9` under the stored epsilon). Past that, the next double is outside the ball. So the 1 μm test is above the local rounding unit, as the comment claims, by that measured factor of 67.11.

`is_zero` has no direct test in `nscad/tests/`. Call sites use the default epsilon as a length floor (`nscad/src/geometry/Point.cpp:17`, `nscad/src/dimension/Dimension.cpp:132`).

### Checked floor and ceil

`nscad/include/nscad/policy.hpp:148-165` and `:186-202`

A finite `v` is accepted only when the rounded value lies in `[-MAX_SAFE_INTEGRAL, MAX_SAFE_INTEGRAL]` for the `int64` helpers, or in `[0, MAX_SIZE_FROM_DOUBLE]` for the `size_t` helpers. Otherwise `out` is left untouched. `MAX_SAFE_INTEGRAL` is bit-identical to `2^53` (`9007199254740992`). On this 64-bit host `MAX_SIZE_FROM_DOUBLE` is bit-identical to that same value. `static_cast<double>(SIZE_MAX)` is `2^64`, which is larger, so the ternary at `policy.hpp:174-176` selects `2^53`. That matches the comment.

The bit oracle and both helpers agreed on quiet NaN, a signaling NaN payload (`0x7ff0000000000001`), ±∞, ±0, `DBL_MIN`, `DBL_TRUE_MIN`, `±DBL_MAX`, `±1e300`, `±1e-320`, `±2^53`, the adjacent doubles, `±2^54`, `±2^63`, and a grid of 6480 magnitude/fraction groups from `2^-20` through `2^60`. A separate libm cross-check of the oracle against `std::floor` / `std::ceil` on `n+0.25` for `n ∈ [-1000, 1000]` had 0 mismatches. Every rejection kept the sentinel.

Boundary values that are exact:

| `v` | floor | ceil |
|---|---|---|
| `2^53` | accept `9007199254740992` | accept same |
| `nextafter(2^53, +∞) = 2^53+2` | reject | reject |
| `-2^53` | accept `-9007199254740992` | accept same |
| `-0.5` | accept `-1` | accept `0` |
| `+0` and `-0` | accept `0` | accept `0` |
| positive subnormal `4.94e-324` | accept `0` | accept `1` |
| `2^54` (exact, and it fits in `int64_t`) | reject | reject |

`2^54` is an exactly representable integer. Rejecting it does not lose a value the double could not name; it follows the written rule that consecutive integers stop at `2^53`. Same for `checked_*_to_size`.

`checked_ceil_to_size(-0.5)` returns false and does not write `out`. The mathematical ceiling is `0`. The comment at `policy.hpp:194-196` says this helper uses the floor helper's rule, and that rule rejects `v < 0` before rounding (`policy.hpp:184-185`). `nscad/tests/geometry/geometry_primitives.cpp:541-542` locks the rejection in. The only production caller passes `abs(sweep) / dtheta` (`nscad/src/geometry/Geometry.cpp:528`), which is non-negative when it is finite. This is a deliberate domain restriction, not a mis-rounded ceiling. `-0.0` is accepted, because `-0.0 < 0` is false; the stored size is `0`.

`checked_stream_size` (`policy.hpp:236-243`) is an inclusive range check on a non-negative `long long`:

| Input | Result |
|---|---|
| `LLONG_MIN`, and `-1` with `max_bytes = 0` | false, sentinel kept |
| `(0, max=0)` | true, `out = 0` |
| `(1, max=0)` | false, sentinel kept |
| document limit `268435456` | true, `out = 268435456` |
| one past that limit | false, sentinel kept |
| `LLONG_MAX` with `max_bytes = UINT64_MAX` | true, `out = 9223372036854775807` |

`streamoff` and `long long` are the same width here, so the cast in `nscad/src/format/Persistence.cpp:1073` does not truncate before the check. The negative test runs before the conversion to `uint64_t`, so `LLONG_MIN` is not turned into `2^63`.

The hatch caller asks for `ceil` of the lower index and `floor` of the upper index (`nscad/src/hatch/HatchEngine.cpp:274-275`). That is the inclusive integer range of a real interval. The helpers return those mathematical values inside ±`2^53`.

## Constants that match their claims

Bit-exact on this host:

| Claim | Measurement |
|---|---|
| `MAX_COORDINATE = 1e8` | equal to `100000000.0`; `1e8` is an integer below `2^53` |
| ULP at `1e8` is `2^-26` | `nextafter` difference bit-identical to `ldexp(1, -26)` |
| `ANGLE_ABS = GEOMETRIC_EPS / MAX_COORDINATE` and that quotient is the double `1e-14` | both bit-identical (`policy.hpp:32`). ULP of that double is `1.57772181044202361082e-30`; the double is the rounding of real `10^-14`, so the absolute error is at most half of that ULP (`7.89e-31`) |
| `MAX_SAFE_INTEGRAL = 2^53` | bit-identical to `ldexp(1, 53)` |
| `MAX_ENTITY_ID = 2^53 - 1` | `9007199254740991`, and `MAX_ENTITY_ID + 1` equals the integer value of `MAX_SAFE_INTEGRAL` (`policy.hpp:224`, `:143`) |
| `MIN_LEN_SQ = GEOMETRIC_EPS²` | the product and the literal share bits `3d719799812dea11`; difference `0` |
| `sqrt(GEOMETRIC_EPS²)` | bit-identical to `GEOMETRIC_EPS` |
| `geometry.hpp` aliases | `EPSILON`, `GEOMETRIC_TOLERANCE`, `MAX_COORDINATE` bit-identical to `ANGLE_EPS`, `GEOMETRIC_EPS`, `policy::MAX_COORDINATE` (`nscad/include/nscad/geometry.hpp:30-32`) |
| DoS products | `MAX_UNDO_BYTES` and `MAX_DOCUMENT_BYTES` are `268435456` (`256 * 1024 * 1024`). `MAX_JSON_VALUES` is `4194304`. `MAX_CONSTRAINTS == MAX_ENTITIES == 1000000` |

`INV_SQRT_2` (`policy.hpp:41`) is the correctly rounded double of `1/sqrt(2)`. The integer reference is `floor(sqrt(2^121)) / 2^61`, which sits within `2^-61` under the real value. The stored double is 112 units of `2^-61` above that floor, and one unit of uncertainty remains, so the absolute error is in `(4.81385764583564e-17, 4.85722573273506e-17]`. The local ULP is `1.11022302462515654042e-16`, so the error is about 0.4375 ULP. Squaring the stored double in IEEE arithmetic gives `0.5 + 1.11022302462515654042e-16` (one ULP of `0.5` above one half). That residual is the multiplication, not a second approximation error.

The tick uses it as a unit-length factor. `Dimension.cpp:138-159` builds a unit tangent `u` and a unit normal `n = (-u.y, u.x)`, then `(u + n) * (tick_size * INV_SQRT_2)`. `|u+n| = sqrt(2)` when both are unit and perpendicular, and `sqrt(2) * (1/sqrt(2)) = 1`. The length error per meter of tick is `sqrt(2)` times the absolute error above, about `6.9e-17` m. That is far under `GEOMETRIC_EPS`.

`UNDERFLOW_EPS / DBL_MIN = 44942328.3715578988194`. The comment says "subnormal underflow guard" (`policy.hpp:39`). The threshold is about `4.49e7` times the smallest normal (`2.2250738585072014e-308`), so it also catches a band of normals. Every subnormal, including `DBL_TRUE_MIN = 4.9406564584124654e-324`, is below it. The only use is `abs(e12) > UNDERFLOW_EPS` in `nscad/src/block/BlockMath.cpp:53`. As an underflow tripwire it is conservative, not inverted.

`DENOM_EPS / epsilon = 4.50359962737049634995` (about 4.5 machine eps). `ulp(MAX_COORDINATE) / DENOM_EPS = 14901161.193847654`. The clipper (`nscad/src/polygon/PolygonSlice.cpp:77-82`) falls back to `t = 0.5` only when the distance difference is that small. A real crossing of the 1 μm band has a much larger denominator, so this guard does not move a geometrically resolved intersection.

`DIM_CHAIN_MERGE_DIST / GEOMETRIC_EPS` prints as `1000.00000000000011369`. Absolute error against real 1000 is `1.14e-13`, one ULP of 1000. The comment's decimal story is right: `0.01 * 10 m = 0.1 m`, which is wider than a 9 cm gap (`policy.hpp:47-50`). The constant is 1 mm, one thousand times the point tolerance, by that measured ratio.

`MAX_DIM_PRECISION = 6` (`policy.hpp:22`). A 7th decimal of a meter is `1e-7` m, and `1e-7 / GEOMETRIC_EPS = 0.1`. The sentence that a 7th digit is a 0.1 μm digit under the 1 μm floor is true. The 6th digit is not stable on that closed ball. Witness, formatted with `std::to_chars` fixed 6, the same formatter as `nscad/src/dimension/Dimension.cpp:93-96`:

- `a = 1.00000010000000005839` → `"1.000000"`
- `b = 1.00000090000000008139` → `"1.000001"`
- `b - a = 8.000000000230045e-7` (absolute error about `2.3e-17` against `8e-7`)
- `nearly_equal(a, b)` is true

`TEXT_WIDTH_FACTOR = 0.6` is the ordinary rounded double (`bits 3fe3333333333333`). The comment calls it a per-byte glyph estimate (`policy.hpp:46`). It is not a derived identity. Call sites multiply byte count by height by this factor (`nscad/src/text/MText.cpp:68`, `nscad/src/dimension/Dimension.cpp:887`).

DoS arithmetic that was checked, not timed:

- `MAX_SIMPLE_CHECK_VERTICES = 4096` gives `4096 * 4095 / 2 = 8386560` unordered edge pairs.
- One hatch pattern line at both caps is `10000 * 4096 = 40960000` edge tests, under `MAX_HATCH_EDGE_TESTS = 100000000`. Three such lines are `122880000`, over the cap. The comment at `policy.hpp:61-66` already says the per-line cap does not bound the total.
- `MAX_SNAP_PAIR_TESTS = 1000000` allows `C(1414, 2) = 998991` and not `C(1415, 2)`.
- The timing sentences (0.13 s, 5.8 ms, 0.54 s, ~32 MB, ~500 MB) were not remeasured.

## Defects

### 1. `is_invertible` / `validate` and `inverse` split at `|det| == DET_EPS`

`nscad/include/nscad/transform2d.hpp:104-105` accepts a matrix when `|det| > eps` (default `DET_EPS`).

`nscad/src/geometry/Transform2D.cpp:131` refuses the inverse only when `|det| < DET_EPS`.

`nscad/src/geometry/Transform2D.cpp:160` reports `SingularTransform` when `is_invertible()` is false.

Those are opposite strictnesses. Diagonal matrix `(DET_EPS, 0, 0, 1)`, determinant bit-identical to `DET_EPS`:

| API | Measured |
|---|---|
| `determinant()` | `DET_EPS` |
| `is_invertible()` | false |
| `validate()` | `KernelError::SingularTransform` |
| `inverse(&ok)` | `ok = true`, inverse `m00` bit-identical to `1000000000000` (`1e12`), `m11 = 1` |

The next double below `DET_EPS` is singular for both. The next double above is invertible for both. Only the exact threshold splits. The matrix is reachable: it is the public six-coefficient constructor filled with the policy constant. Mathematically the determinant is not zero, so a tolerance has to choose a closed side. The two entry points choose different sides, and the inverse that is returned scales by `1e12`.

### 2. `DET_EPS` is below the noise of large matrix entries

`DET_EPS` is `1e-12` (`policy.hpp:35`). A mathematically singular pair of columns at scale `1e8` does not round to a determinant that small.

Witness: columns `(p, p/3)` and `k` times that column, with `p = 1e8` and `k = nextafter(1, 2)`. The real determinant is 0. The computed absolute determinant is `0.5`, which is `5e11` times `DET_EPS`. `inverse()` treats that matrix as invertible.

A second witness: columns `(1e8, 1e8)` and `(1e8, nextafter(1e8, 0))`. The entries differ by one ULP (`1.490116119384765625e-8`). The computed determinant is `2`, which is `2e12` times `DET_EPS`.

`epsilon * (1e8)^2 ≈ 1.11`. Any singularity test with a fixed `1e-12` cannot see rounding error in a linear map whose entries are tens or larger. The scale where a 1-ULP product error crosses `1e-12` is a linear entry near `100`, well inside the coordinate envelope.

### 3. `MIN_ARC_STEP_RAD` breaks `TESSELLATION_CHORD_ERROR` on large radii

`nscad/src/geometry/Geometry.cpp:515-519` computes the step from the sagitta identity `cos(θ/2) = 1 - err/R`, then line 521 raises any smaller step to `MIN_ARC_STEP_RAD` (`0.01`, `policy.hpp:42`). The default error is `TESSELLATION_CHORD_ERROR = 0.01` m (`policy.hpp:45`). Both literals share the same double bits.

Independent sagitta at half of that guard (`x = 0.005`), Taylor polynomial `x^2/2 - x^4/24 + x^6/720`:

- series `1 - cos(x) = 1.24999739583550350711e-5`
- next term bound `x^8/40320 = 9.68812003968254e-24`
- `1 - std::cos(x) = 1.24999739583575575352e-5`
- series minus libm `= -2.5224641169233064e-18`

Forced chord error `R * (1 - cos(0.005))` against the requested 0.01 m:

| Radius (m) | Forced chord error (m) | Excess over 0.01 m | Guard binds |
|---|---|---|---|
| 1 | `1.2499973958355035e-5` | `-0.009987500026041644` | no |
| 10 | `1.2499973958355034e-4` | `-0.009875000260416451` | no |
| 800 | `0.009999979166684029` | `-2.08333159717e-8` | no |
| 1000 | `0.012499973958355035` | `+0.002499973958355035` | yes |
| 10000 | `0.12499973958355035` | `+0.11499973958355035` | yes |
| `1e6` | `12.499973958355035` | `+12.489973958355035` | yes |
| `1e8` | `1249.9973958355035` | `+1249.9873958355035` | yes |

The excess values carry the `2.52e-18 * R` uncertainty of the cosine residual. At `R = 1e8` that is `2.5e-10` m, nothing next to 1250 m.

A second clamp in the same function, not a policy constant, caps the step count at 256 (`Geometry.cpp:532`). A semicircle at the 0.01 rad guard wants `ceil(π / 0.01) = 315` steps. Sweeps longer than `256 * 0.01 = 2.56` rad are limited by that cap before the guard. Short sweeps on a large radius are limited by the guard alone: the chord-error formula is computed, then replaced.

### 4. Exact 1 μm is zero for `is_zero` and not collapsed for `MIN_LEN_SQ`

`GEOMETRIC_EPS * GEOMETRIC_EPS` is bit-identical to `MIN_LEN_SQ`, and `sqrt` of that square is bit-identical to `GEOMETRIC_EPS`.

`is_zero` uses `<=` (`policy.hpp:124`). Every `MIN_LEN_SQ` test found uses `<` (for example `nscad/src/constraint/Constraint.cpp:163`, `nscad/src/polygon/PolygonValidate.cpp:83`).

For the vector `(GEOMETRIC_EPS, 0)`:

- length `= GEOMETRIC_EPS`, so `is_zero` is true and `Point2D::normalized()` returns `(0, 0)` (`nscad/src/geometry/Point.cpp:15-19`)
- `length_sq < MIN_LEN_SQ` is false

`Constraint.cpp:163` therefore does not take the `Point2D{1, 0}` fallback. It calls `normalized()`, gets the zero vector, and writes `anchor_b = anchor_a`. The next smaller double does collapse (`length_sq` prints `9.99999999999999576e-13`, which is under `MIN_LEN_SQ`). The disagreement is the exact floor the rest of the kernel treats as the 1 μm boundary (`nscad/tests/test_correctness.cpp:243-248`).

### 5. `NORMALIZATION_EPS` is a nanometer floor under a micrometer identity

`policy.hpp:38` is `1e-18`, a squared length. `sqrt` of it prints `1.00000000000000006228e-9`. `Transform2D::mirror` uses `len_sq < NORMALIZATION_EPS` as the degenerate-axis test (`nscad/src/geometry/Transform2D.cpp:77`).

A separating length of `1e-8` m has square `1.00000000000000010236e-16`, which is not under `1e-18`, so the mirror keeps that direction. The same length satisfies `is_zero` and `nearly_equal` under `GEOMETRIC_EPS`. Endpoints the kernel calls the same point still define a mirror axis. The first length that passes the squared test is `nextafter(sqrt(NORMALIZATION_EPS), 1)`, about `1.00000000000000027e-9` m, and that length is still `is_zero`.

### 6. `PARALLEL_REL_TOL` and `GEOMETRIC_EPS` cross at 10 m

`policy.hpp:33` is `1e-7`. The use is `|cross| <= PARALLEL_REL_TOL * len1 * len2` (`nscad/src/geometry/Geometry.cpp:99` and `:125`). That is `|sin θ| <= 1e-7`.

`GEOMETRIC_EPS / PARALLEL_REL_TOL` prints as `10`. A lateral jog of one micrometer is a larger angle than `1e-7` on any segment shorter than about 10 m.

Witness: direction `(1, 0)` and direction `(1, 0.5e-6)`.

- cross product `= 4.99999999999999977e-7` (the stored value of `0.5e-6`; not bit-exact `5e-7`)
- threshold `= 1.00000000000012502e-7`
- the test says not parallel
- the jog is within `GEOMETRIC_EPS`, so the endpoints compare equal

At `MAX_COORDINATE` the same relative test allows a lateral gap of `10` m (`1e8 * 1e-7`). The comment in `Geometry.cpp:98` calls this "scale-aware at 8-digit coordinates". A relative `1e-7` is one digit coarser than `1e-8`, and the absolute gap at the envelope is 10 m, not one ULP (`1.49e-8` m).

### 7. `ANGLE_EPS` comment, and the angle is not a 1 μm arc length

`policy.hpp:27`: `ANGLE_EPS = 1e-9` with the comment "~0.000057 deg".

Machin `16*atan(1/5) - 4*atan(1/239)`, scaled by `10^30`, produced `3141592653589793238462643383280`. Real `π * 10^30` is `3141592653589793238462643383279.5`, so the series integer is 0.5 high (`5e-31` absolute). `ANGLE_EPS * (180 / acos(-1))` prints `5.72957795130823244695e-8` degrees. The comment value `0.000057` is larger by the measured factor `994.8376736367678`. In radians, `0.000057` degrees is `9.94837673636768e-7`, about `1e-6` rad, not `1e-9`.

The constant as written, not the comment, is what the callers use (`nscad/src/geometry/Geometry.cpp:558`, `nscad/src/geometry/Entity.cpp:63`). Arc length `r * ANGLE_EPS`:

- at `r = 1` m: `1.00000000000000006228e-9` m, a thousand times under `GEOMETRIC_EPS`
- at `r = MAX_COORDINATE`: `0.100000000000000005551` m, `1e5` times over `GEOMETRIC_EPS` (absolute error about `5.6e-18` against real `0.1`)
- the radius where the arc length equals `GEOMETRIC_EPS` prints `999.999999999999886313` m (absolute error about `1.1e-13` against 1000)

`ANGLE_ABS` (`1e-14`) is the scale-aware floor (`nscad/src/internal/tolerance.hpp:44` uses `max(ANGLE_ABS, GEOMETRIC_EPS / r)`). `ANGLE_EPS` is a separate absolute cutoff, and on the envelope it rejects arcs whose length is 0.1 m.

### 8. `AREA_EPS` does not track area at the coordinate envelope

The comment says "Minimal non-degenerate polygon area threshold" (`policy.hpp:36`). Polygon area tests use `GEOMETRIC_EPS` (`nscad/src/polygon/Polygon.cpp:79`). The only uses of `AREA_EPS` are R-tree enlargement ties:

- `nscad/src/selection/SpatialIndex.cpp:141`
- `nscad/src/selection/SpatialIndex.cpp:176`

Both pass it to `nearly_equal` as an absolute tolerance on an area.

ULP of area exceeds `AREA_EPS` from binade exponent 36 upward (`ulp(2^36) = 1.52587890625e-5`). That binade starts at areas of `2^36`; a square of that area has side `262144` m. The full envelope box has area `(2e8)^2 = 4e16` and a measured ULP of `8`. `AREA_EPS / 8 = 1.2500000000000001e-6` ULP. On those boxes the tolerance never bridges two distinct doubles, so the tie branch is exact equality.

## `kernel.h`

`nscad/include/kernel.h` includes 26 headers under `nscad/`. The 27th public header, `nscad/include/nscad/semantic.hpp`, is included by `nscad/include/nscad/entities.hpp:10`. A syntax-only translation unit that included `kernel.h` and named `SemanticField`, `Transform2D`, `CadDatabase`, and the policy aliases parsed. The umbrella is transitively complete on this tree.

The comment at `kernel.h:2-13` lists a subset and does not mention `policy.hpp`, `math.hpp`, `polygon_offset.hpp`, `offset_rings.hpp`, `polygon_slice.hpp`, `leader.hpp`, `mtext.hpp`, or `semantic.hpp`. Those seven are part of the include closure; the first six are direct includes. `nscad/tests/test_includes.cpp` likewise never includes `polygon_offset.hpp`, `offset_rings.hpp`, `polygon_slice.hpp`, or `semantic.hpp`, despite the comment that it covers every modular header.

No include cycle turned up as a parse error. Include guards make the repeated `policy.hpp` include (direct, via `geometry.hpp`, via `transform2d.hpp`) harmless.

## Source card versus the source

`wiki/sources/mod-policy.md` counts "çekirdek çağıran" against this tree:

| Symbol | Card | Source |
|---|---|---|
| `nearly_equal` | 12 callers | 2 call sites, both in `nscad/src/selection/SpatialIndex.cpp:141` and `:176`. One direct test: `nscad/tests/geometry/constraint_solver.cpp:207` |
| `is_zero` | 82 callers | 20 call expressions in 14 functions (`query_index.py --callers`). Direct tests: 0. The card's "0 direct tests" is right |
| `checked_stream_size` | 2 callers | 1: `nscad/src/format/Persistence.cpp:1073` |
| `checked_floor_to_size` | 2 callers | 1: `nscad/src/text/MText.cpp:78` |
| `checked_ceil_to_size` | 1 caller, 2 direct tests | matches (`Geometry.cpp:528`; `geometry_primitives.cpp` and `test_r420_size_conversion.cpp`) |
| `checked_floor_to_int64`, `checked_ceil_to_int64` | 1 caller, 1 direct test | matches (`HatchEngine.cpp:274-275`) |

`query_index.py --callers` agrees with the source counts above, not with the 12 / 82 / 2 figures on the card.

## Coverage of the existing tests

Re-checked, and they match the independent oracle: non-finite rejection and untouched outputs (`geometry_primitives.cpp:455-480`), the inclusive `2^53` bound (`:500-533`), negative size rejection including `ceil` of `-0.5` (`:536-553`), ordinary ±2.5 (`:556-587`), the 32/64-bit `MAX_SIZE_FROM_DOUBLE` contract (`test_r420_size_conversion.cpp`), stream bounds (`hostile_characterization.cpp:430-482`), and `ANGLE_ABS` versus `1e-14` (`coordinate_envelope.cpp:98-100`).

Not covered there, and measured here: signed zero, subnormals, exact `2^54` rejection, non-reflexivity on infinities, the `DET_EPS` predicate split, the chord-error overrun, and the scale gaps between `GEOMETRIC_EPS`, `MIN_LEN_SQ`, `NORMALIZATION_EPS`, `PARALLEL_REL_TOL`, `ANGLE_EPS`, and `AREA_EPS`.
