# Internal audit: `policy` (numerical contract and umbrella header)

Working tree `HEAD` is `8c470f8`. The two audited files last changed in `8b747d5` (2026-12-06). Their SHA-256 values match the module card in `wiki/sources/mod-policy.md`:

| File | Lines | SHA-256 |
|---|---|---|
| `nscad/include/kernel.h` | 45 | `8094f9adcf3589b14e6f4863d24b29651348ea8b738804504cfcfcaff5864b26` |
| `nscad/include/nscad/policy.hpp` | 247 | `15008523af86cb72a9f3dfafada02b99cb74062c90d30205c5f1a4733a6461d0` |

Host: arm64, Apple clang 21.0.0 (`clang-2100.1.1.101`). `sizeof(void*)` is 8, `SIZE_MAX` is `18446744073709551615`, `long double` has a 53-bit mantissa (same width as `double`), and `std::streamoff` is 8 bytes, the same width as `long long`. Higher-precision checks use integer arithmetic because `long double` is not wider than `double` on this host.

## Verdict

The seven functions do what their comments say for finite inputs inside the documented bounds. `checked_floor_to_int64`, `checked_ceil_to_int64`, `checked_floor_to_size`, and the non-negative branch of `checked_ceil_to_size` match an independent IEEE-754 floor/ceil decoder on every tested binade (0 mismatches). `checked_stream_size` matches integer comparison. `is_zero` matches the exact predicate `|a| ≤ eps` for finite `a`. Every decimal constant is the correctly rounded `double` of the literal written in the header; `MAX_COORDINATE` and `MAX_SAFE_INTEGRAL` are bit-exact.

Four comments in the same header disagree with a measured value or with a direct caller. `nearly_equal` follows rounded subtraction, so a few opposite-sign pairs just outside the exact tolerance compare equal. `checked_ceil_to_size` rejects every negative input, including values in `(-1, 0)` whose mathematical ceiling is `0`. That rejection is the behavior the comment and the existing test both specify.

## Method

Read `index.md`, `wiki/sources/mod-policy.md`, and `wiki/concepts/tolerance-policy.md`. Callers, callees, and tests came from `python3 scripts/query_index.py --tests policy` and `--callers` / `--callees` for each of the seven functions. The AST reports no kernel callees. The bodies call `std::abs`, `std::isfinite`, `std::floor`, and `std::ceil` from `<cmath>`. Floor and ceil of a binary64 value are exact integer operations, so the audit compares them with a bit decoder instead of another libm.

Outside this module the only source read was the direct call expressions and the matching ranges of the four direct test files. `nscad/CMakeLists.txt:14-21` and `nscad/cmake/version.hpp.in` were read only to explain why a bare include of `kernel.h` fails before CMake configure.

Reference checks that had to pass before any policy result was accepted (`policy_audit.out.txt` line 2, exit status 0):

- `10^6 = 1000000`, `isqrt(2) = 1`, `isqrt(100) = 10`, and `isqrt(2^801)` satisfies `X^2 ≤ 2^801 ≤ 2X`.
- Machin fixed-point π (`16·atan(1/5) − 4·atan(1/239)` at scale `2^256`) produced the digits `3.14159265358979323846`.
- The error printer gave `0` for `1.0` against `1/1`, and `+5.55111512312578270e-18` for `0.1` against `1/10` (the usual binary64 residual), and marked both correctly rounded.
- The floor decoder matched analytic values for `0`, `-0`, `±2.5`, `±0.5`, `±2^53`, `2^53−1`, `±(2^53+2)`, `2^52−0.5`, `2^51+0.5`, the smallest subnormal, and `DBL_MIN` (0 mismatches).
- No big-integer overflow (`END overflow=0`).

`cr=1` below means the stored `double` is a closest binary64 value of the target rational (ties would have to be even). `signed_err` is stored value minus the exact target.

## Constants

`ANGLE_ABS` is bit-identical to `GEOMETRIC_EPS / MAX_COORDINATE` (`policy.hpp:32`, measurement `angle_abs_eq_div=1`). One ULP at `MAX_COORDINATE` is exactly `2^-26` (`ulp_max=0x1p-26`). The comment at `policy.hpp:14-16` is right: `1e8` sits in `[2^26, 2^27)`, and that ULP is below `GEOMETRIC_EPS`. The measured ratio `GEOMETRIC_EPS / 2^-26` is `+6.71088639999999969e+1` (about 67 ULPs).

| Constant | `policy.hpp` | Target | signed error | cr |
|---|---|---|---|---|
| `MAX_COORDINATE` | 17 | `100000000` | `0` (bit-exact) | 1 |
| `MAX_SAFE_INTEGRAL` | 143 | `2^53` | `0` (bit-exact, `0x1p+53`) | 1 |
| `GEOMETRIC_EPS` | 26 | `10^-6` | `−4.52518881741137413e-23` | 1 |
| `ANGLE_EPS` | 27 | `10^-9` | `+6.22815914577798564e-26` | 1 |
| `ANGLE_ABS` | 32 | `10^-14` | `−1.18069064544010130e-32` | 1 |
| `PARALLEL_REL_TOL` | 33 | `10^-7` | `−4.52518881741137413e-24` | 1 |
| `MIN_LEN_SQ` | 34 | `10^-12` | `−2.01133523707443846e-29` | 1 |
| `DET_EPS` | 35 | `10^-12` | same double as `MIN_LEN_SQ` | 1 |
| `AREA_EPS` | 36 | `10^-5` | `+8.18030539140313095e-22` | 1 |
| `DENOM_EPS` | 37 | `10^-15` | `+7.77053998766610792e-32` | 1 |
| `NORMALIZATION_EPS` | 38 | `10^-18` | `+7.15424240546219245e-35` | 1 |
| `UNDERFLOW_EPS` | 39 | `10^-300` | `+2.50590918352087596e-317` | 1 |
| `INV_SQRT_2` | 41 | `1/sqrt(2)` | `+4.83364665672645651e-17` | 1 |
| `MIN_ARC_STEP_RAD` | 42 | `1/100` | `+2.08166817117216851e-19` | 1 |
| `TESSELLATION_CHORD_ERROR` | 45 | `1/100` | same double as `MIN_ARC_STEP_RAD` | 1 |
| `TEXT_WIDTH_FACTOR` | 46 | `3/5` | `−2.22044604925031308e-17` | 1 |
| `DIM_CHAIN_MERGE_DIST` | 50 | `10^-3` | `+2.08166817117216851e-20` | 1 |

`strtod` of each source literal matched the stored double (`strtod=1` on every `CONST` line). `INV_SQRT_2` is also the closest double to the integer reference `isqrt(2^801) / 2^401`.

Integer limits are exact and match the expressions in the header:

- `MAX_DIM_PRECISION = 6` (`policy.hpp:22`). A 7th decimal digit of a metre is `10^-7` m, which is `0.1` times `GEOMETRIC_EPS`. The comment's scale is consistent with that.
- `MAX_HATCH_SCANLINES_PER_PATTERN_LINE = 10000`, `MAX_HATCH_SEGMENTS = 1000000`, `MAX_HATCH_EDGE_TESTS = 100000000`, `MAX_SNAP_PAIR_TESTS = 1000000`.
- `MAX_UNDO_BYTES = 268435456` (`256 * 1024 * 1024`). `MAX_DOCUMENT_BYTES` is the same integer (`policy.hpp:210`).
- `MAX_ENTITIES = 1000000`, `MAX_CONSTRAINTS = MAX_ENTITIES` (`policy.hpp:101-104`).
- `MAX_SIMPLE_CHECK_VERTICES = 4096`.
- `MAX_JSON_DEPTH = 128`, `MAX_JSON_VALUES = 4194304` (`4 * 1024 * 1024`).
- `MAX_ENTITY_ID = 9007199254740991 = 2^53 − 1`, and `MAX_ENTITY_ID + 1` equals the integer value of `MAX_SAFE_INTEGRAL`. Both `2^53−1` and `2^53` are exact doubles, which is what the comment at `policy.hpp:217-223` requires.
- Semantic caps: key 64, text 4096, list 256, fields 64, bytes 8192 (`policy.hpp:228-232`).
- On this 64-bit host `MAX_SIZE_FROM_DOUBLE == MAX_SAFE_INTEGRAL` (`policy.hpp:174-176`). `static_cast<double>(SIZE_MAX)` rounds to `2^64`, which is larger than `2^53`, so the ternary keeps `2^53`. A 32-bit `SIZE_MAX` of `4294967295` was not executed. It is an integer below `2^53`, so it is an exact double and the same ternary would select it. That split is what `nscad/tests/test_r420_size_conversion.cpp:28-33` encodes.

`MIN_LEN_SQ` is not the exact square of the stored `GEOMETRIC_EPS` (integer compare result `−1`: the exact square is smaller). The `double` product `GEOMETRIC_EPS * GEOMETRIC_EPS` is bit-identical to `MIN_LEN_SQ` (`0x1.19799812dea11p-40`). A binary search over every positive `double` in `(0, 1]` found the largest `L` with `L*L ≤ MIN_LEN_SQ` to be bit-identical to `GEOMETRIC_EPS` (bit gap 0). For every larger finite positive `double`, `L*L` is either above `MIN_LEN_SQ` or overflows to `+Inf`, and `L > GEOMETRIC_EPS` as well. The length test and the squared-length test therefore accept the same positive doubles.

`DENOM_EPS / ULP(MAX_COORDINATE)` measures `+6.71088640000000052e-8`. The absolute floor at `policy.hpp:37` is many millions of times smaller than one ULP of a coordinate at the envelope. It can mark a denominator near zero only when that denominator is already far below coordinate rounding noise.

The byte and timing sentences attached to the hatch, snap, and undo caps (`policy.hpp:67-68`, `84`, `87-88`) were not re-measured. They are not values the header computes.

## Comment findings

1. `ANGLE_EPS` at `nscad/include/nscad/policy.hpp:27` is commented as `~0.000057 deg`. The stored constant, converted with the Machin π above, is `+5.72957795130823244e-8` degrees. The comment's figure divided by that measurement is `+9.94837673636767796e+2` (about 995). The constant itself is the correctly rounded `10^-9` radian. The degree figure matches a milliradian-scale angle, three orders above the stored value.

2. `UNDERFLOW_EPS` at `nscad/include/nscad/policy.hpp:39` is commented as a subnormal underflow guard. The stored value is `+4.49423283715578988e+7` times `DBL_MIN` (`2^-1022`), so it lies in the normal range. `sqrt(DBL_MIN)` equals `2^-511` (checked against `std::sqrt`), and that threshold is `+1.49166814624004131e+146` times `UNDERFLOW_EPS`. A product of two normals larger than `10^-300` can still underflow. The constant is the correctly rounded `10^-300`; the word "subnormal" does not describe its position.

3. `nscad/include/nscad/policy.hpp:114-115` says each bulged arc adds up to 256 loop points via `Geometry::tessellate_bulge`. The direct caller at `nscad/src/geometry/Geometry.cpp:526-536` presets `steps = 256`, replaces it only when `checked_ceil_to_size` succeeds, then clamps with `if (steps > 256) steps = 256` and emits `i = 0; i <= steps`. That is at most 257 points. `nscad/tests/test_r420_size_conversion.cpp:151` expects `pts.size() <= 257`, and line 158 expects exactly 257 for the fine case. The integer cap `MAX_SIMPLE_CHECK_VERTICES = 4096` is unaffected. The sentence undercounts the caller's point count by one.

4. The prose list at `nscad/include/kernel.h:3-5` omits headers the file does include: `policy.hpp`, `math.hpp`, `polygon_offset.hpp`, `offset_rings.hpp`, `polygon_slice.hpp`, `leader.hpp`, and `mtext.hpp` (`kernel.h:18-43`). There is no direct `#include` of `nscad/semantic.hpp`. A translation unit that includes `kernel.h` and names `nscad::kernel::SemanticKind` still compiles, so that type is visible through some other included header. The umbrella's include guard is `NSCAD_KERNEL_H` (`kernel.h:15-16`, `45`). It defines no numeric policy of its own. With the generated version header stubbed, `policy::GEOMETRIC_EPS` through `kernel.h` is the same double as the direct include (`0x1.0c6f7a0b5ed8dp-20`), and `nearly_equal(g, g)` and `is_zero(0)` both return true.

A bare `clang++` of `kernel.h` fails before CMake configure: `nscad/include/nscad/geometry.hpp:25` includes `nscad/version.hpp`, which `nscad/CMakeLists.txt:14-21` generates from `nscad/cmake/version.hpp.in`. The stub used here is `audits/mod-policy/8b747d5-2/stub/nscad/version.hpp` with the project version `1.1.0` from `nscad/CMakeLists.txt:4`. `policy.hpp` itself includes only `<cmath>`, `<cstddef>`, and `<cstdint>` and compiled with no stub.

## Function contracts and measurements

None of the seven functions throw (`noexcept`), set `errno`, or clamp an out-of-range input into a nearby representable value. The `bool` helpers return false. The checked converters return false and leave the output argument unchanged (sentinel `0x5A5A5A5A5A5A5A5A` survived every failing case below).

### `nearly_equal` (`policy.hpp:119-121`)

Computes `std::abs(a - b) <= eps`, default `eps = GEOMETRIC_EPS`. The comparison is closed: a difference equal to `eps` counts as equal.

Finite behavior on this host:

- `nearly_equal(0, GEOMETRIC_EPS)` is true and `nearly_equal(0, nextafter(GEOMETRIC_EPS, 2))` is false. Both match the exact comparison.
- `nearly_equal(MAX_COORDINATE, nextafter(MAX_COORDINATE, +∞))` is true. The gap is one ULP, `2^-26`, which is below `GEOMETRIC_EPS`.
- `nearly_equal(MAX_COORDINATE, MAX_COORDINATE - 1)` is false (exact difference `1`).
- `nearly_equal(MAX_COORDINATE, MAX_COORDINATE - GEOMETRIC_EPS)` is true, and the exact difference is also `≤ GEOMETRIC_EPS`.
- `nearly_equal(-0.0, 0.0)` is true.
- `nearly_equal(1, 1, -0.0)` is true. `-0.0` compares equal to `+0`, so a negative-zero tolerance keeps exact equality.
- `nearly_equal(1, 1, -1)` is false. A strictly negative tolerance makes `|d| ≤ eps` false for every pair, including bit-identical finite values. There is no separate error return.
- `nearly_equal(1, 1, NaN)` is false while `1.0 == 1.0` is true. A NaN tolerance rejects every pair.
- `nearly_equal(NaN, NaN)` is false (`NaN == NaN` is also false).
- `nearly_equal(+∞, +∞)` is false and `nearly_equal(−∞, −∞)` is false, while IEEE equality of each pair is true. `∞ − ∞` is NaN, and `NaN ≤ eps` is false.
- `nearly_equal(+∞, 0, +∞)` is true (`|+∞| ≤ +∞`), so an infinite tolerance treats `+∞` as close to `0` and does not treat `+∞` as close to itself.

On 2800 finite pairs drawn from 20 values (coordinates, `±2^53`, subnormals, `DBL_MIN`, `UNDERFLOW_EPS`, the policy epsilons) and 7 tolerances, the function matched `|fl(a−b)| ≤ eps` on every pair. It matched the exact real comparison on 2788 pairs. The 12 exceptions are all the same pattern: opposite signs, `eps` equal to the larger magnitude, and the smaller magnitude below half an ULP of the larger, so `fl(a−b)` drops the tiny term and the rounded test succeeds while the exact distance exceeds `eps` by exactly that tiny magnitude. `got` and `rounded` are both 1, `exact` is 0:

| `a` | `b` | `eps` | excess |
|---|---|---|---|
| `±0.5` | `∓2^-1074` | `0.5` | `2^-1074` |
| `±0.5` | `∓2^-1022` | `0.5` | `2^-1022` (`DBL_MIN`) |
| `±0.5` | `∓UNDERFLOW_EPS` | `0.5` | the stored `10^-300` |
| `±GEOMETRIC_EPS` | `∓2^-1074` | `GEOMETRIC_EPS` | `2^-1074` |
| `±AREA_EPS` | `∓2^-1074` | `AREA_EPS` | `2^-1074` |

When two finite values lie within a factor of two, Sterbenz's lemma makes `a−b` exact, and the predicate matches the real comparison. Values inside the coordinate envelope that are actually within `GEOMETRIC_EPS` of each other are in that range, except a value near the tolerance and a tiny value of opposite sign. The default-tolerance excess in this set is one subnormal, `2^-1074`.

`nearly_equal(1, fl(1+AREA_EPS), AREA_EPS)` is false both exactly and in the function: the rounded sum is farther from `1` than `AREA_EPS`. The direct callers pass `AREA_EPS` as a tie tolerance on enlargements that are already `double`s (`nscad/src/selection/SpatialIndex.cpp:141` and `:176`). A false result means the strict `<` comparison decides the tie. There is no output parameter to preserve.

### `is_zero` (`policy.hpp:123-125`)

Computes `std::abs(a) ≤ eps`, default `eps = GEOMETRIC_EPS`. Absolute value of a finite `double` is exact (sign-bit clear), so this predicate does not have the subtraction rounding of `nearly_equal`.

Measured:

- `is_zero(GEOMETRIC_EPS)` is true; `is_zero(nextafter(GEOMETRIC_EPS, 2))` is false.
- `is_zero(-0.0)` is true. `is_zero(NaN)` is false. `is_zero(+∞)` is false.
- `is_zero(+∞, +∞)` is true, because `|+∞| ≤ +∞`.
- `is_zero(0, -1)` is false. `is_zero(0, -0.0)` is true.
- On 65504 finite samples (every binary64 exponent, four significands, both signs, four tolerances: `GEOMETRIC_EPS`, `+0`, `−0`, `−1`), mismatches against the exact predicate were 0, and mismatches against `nearly_equal(a, 0, eps)` were 0.

A false return means "not within `eps`". That is also the result for NaN, so a caller that only tests `is_zero` cannot tell NaN from a large finite value. Every direct caller uses the default tolerance. What a false or true result does there:

- `nscad/src/geometry/Point.cpp:17`: a short vector becomes `{0, 0}`.
- `nscad/src/geometry/Entity.cpp:179`: a short ellipse axis contributes only its center to the bounds.
- `nscad/src/polygon/Polygon.cpp:97`: a numerically zero signed area uses the vertex average. The caller has already rejected a non-finite vertex (`Polygon.cpp:92`).
- `nscad/src/geometry/Geometry.cpp:152`: a short segment does not count as overlapping.
- `nscad/src/geometry/Geometry.cpp:230`: a clip edge with a near-zero direction component is treated as parallel; `q < 0` then rejects the clip.
- `nscad/src/geometry/Geometry.cpp:264`: a short segment is returned unchanged.
- `nscad/src/dimension/Dimension.cpp:132`, `:198`, `:556`, `:723`: a short measured length takes the degenerate-dimension path.
- `nscad/src/dimension/Dimension.cpp:861`: a zero measured length produces no exploded primitives.
- `nscad/src/database/DatabaseValidation.cpp:618` and `:633`: a short major axis, or a short scale component, is an error. The axis components are already required to be finite and inside `MAX_COORDINATE` in the same condition.
- `nscad/src/edit/Grip.cpp:365`, `:393`, `:410`, `:417`: a short radius or axis is a degenerate grip. Those sites also test `isfinite` where shown. `Grip.cpp:388` updates the radius when `is_zero` is false, which is the result `is_zero` gives for NaN.
- `nscad/src/tables/StyleTables.cpp:131`: a zero pattern length on a non-empty pattern is replaced by the sum of absolute entries. The length has already been required finite and non-negative (`StyleTables.cpp:127`).

### `checked_floor_to_int64` and `checked_ceil_to_int64` (`policy.hpp:148-165`)

Non-finite input returns false and does not write `out`. Otherwise the function stores `std::floor` or `std::ceil` when that integer-valued `double` lies in `[−2^53, 2^53]`, and returns false without writing `out` otherwise. `2^53` is included. The next double above `2^53` is `2^53+2`, and the next below is `2^53−1` (`EDGE binade_2p53 below_eq_m1=1 above_eq_p2=1`).

The independent decoder and the two functions disagreed 0 times on 16397 values: every exponent field, four significands, both signs, plus `±2.5`, `±0.5`, `2^52−0.5`, `2^51+0.5`, `±1e300`, `±MAX_COORDINATE`, `5e9`, and `2^32` boundaries. Analytic spots:

| Input | Result |
|---|---|
| `-0.0` | success, `out = 0` |
| `2^53` and `−2^53` | success, `±9007199254740992` |
| `2^53+2` | false, `out` preserved |
| `2^60` (exact integer, fits in `int64`) | false, `out` preserved |
| `−2^63` (exact `INT64_MIN`) | false, `out` preserved |
| NaN, `+∞`, `−∞`, `1e300` | false, `out` preserved |
| `ceil(−0.5)` | success, `out = 0` |

The accepted interval is the range in which every integer is a binary64 value, which is the range named at `policy.hpp:140-147`. Exact integers with magnitude above `2^53` that still fit in `int64`, including `2^60` and `−2^63`, are rejected. The cast after the range test is therefore a cast of an integer-valued double inside `int64`, which is defined and exact. Fractional values below `2^52` round toward `−∞` or `+∞` as floor and ceil require (`floor(−2.5) = −3`, `ceil(−2.5) = −2`, `ceil(2^52−0.5) = 2^52`).

Direct caller `nscad/src/hatch/HatchEngine.cpp:274-275`: if either conversion fails, the pattern line is counted in `dropped_pattern_lines` and skipped. The pre-zeroed indices are not used after a failure.

### `checked_floor_to_size` and `checked_ceil_to_size` (`policy.hpp:186-203`)

Both return false, without writing `out`, when `v` is non-finite, when `v < 0`, or when the rounded value is outside `[0, MAX_SIZE_FROM_DOUBLE]`. On this host the upper bound is `2^53`. `-0.0` is not `< 0`, so both functions accept it and store `0`.

`checked_floor_to_size` matched mathematical floor on the same 16397-value grid (0 mismatches). `floor` of every negative finite value is `≤ −1`, so the early negative rejection and mathematical floor agree, including on `(-1, 0)`.

`checked_ceil_to_size` matched its written contract (same negative rule as floor) with 0 mismatches. It disagreed with mathematical ceil on 4092 of the 16397 values, and every disagreement was in the open interval `(-1, 0)`, where the ceiling is `0` and the function returns false. `checked_ceil_to_size(-0.5)` returns false and preserves `out`. `checked_ceil_to_size` of the negative smallest subnormal does the same. `checked_ceil_to_size` of the positive smallest subnormal stores `1`. The bound itself stores `9007199254740992` for both directions.

`nscad/tests/geometry/geometry_primitives.cpp:541-542` asserts both size helpers return false for `-0.5` and that `out` is unchanged (`:545-546`). That locks the comment's rule. It also locks a result that is not mathematical `ceil(−0.5) = 0`.

Direct callers:

- `nscad/src/text/MText.cpp:78` uses `checked_floor_to_size((width + GEOMETRIC_EPS) / char_w)`. Failure leaves `max_bytes` at 0, which that function treats as unbounded width (one line per paragraph). `char_w` is `height * TEXT_WIDTH_FACTOR` (`MText.cpp:68`).
- `nscad/src/geometry/Geometry.cpp:528` uses `checked_ceil_to_size(|sweep| / dtheta)`. Failure keeps the preset `steps = 256`, then the caller clamps into `[2, 256]`.

### `checked_stream_size` (`policy.hpp:236-243`)

`size` is a `long long`. A negative value returns false before the conversion to `uint64_t`, so `LLONG_MIN` is not reinterpreted as a large unsigned value. Otherwise the function accepts `size` when `0 ≤ size ≤ max_bytes` and `size ≤ SIZE_MAX`, and stores that value. The bound is inclusive. Failure does not write `out`.

Measured against those integers:

| Case | Result |
|---|---|
| `-1` and `LLONG_MIN` with `MAX_DOCUMENT_BYTES` | false, `out` preserved |
| `0` with `MAX_DOCUMENT_BYTES`, and `0` with max `0` | true, `out = 0` |
| `1` with max `0` | false, `out` preserved |
| exactly `268435456` | true, `out = 268435456` |
| one byte over that limit | false, `out` preserved |
| `LLONG_MAX` with `max_bytes = UINT64_MAX` | true, `out = 9223372036854775807` |
| `2^32` with `max_bytes = UINT64_MAX` | true, `out = 4294967296` |

On this host every non-negative `long long` fits in `size_t`, so the `SIZE_MAX` test cannot fail. The test still matters for a 32-bit `size_t`, which this run did not execute. `nscad/tests/persistence/hostile_characterization.cpp:430-481` covers the negative, zero, exact-limit, over-limit, `2^32`, and `LLONG_MAX` cases and the 64-bit `2^32` acceptance. Those assertions match the measurements. The file does not call `LLONG_MIN`; the measurement above is the same negative path as its `-1` case.

Direct caller `nscad/src/format/Persistence.cpp:1067-1076`: a negative `tellg` (`streamoff`, 8 bytes here, so the cast to `long long` preserves every value) returns `FileReadError` before the helper. A failed helper returns `DocumentTooLarge` and does not use `size`.

## Tests inspected

Direct AST tests from `python3 scripts/query_index.py --tests policy`:

- `nscad/tests/geometry/geometry_primitives.cpp:455-587` exercises the four float-to-integer helpers: NaN, `±Inf`, `1e300`, the inclusive `±2^53` bound, the size bound, negative rejection including `ceil_to_size(-0.5)`, output preservation, and ordinary floor/ceil (`2.5 → 2/3`, `-2.5 → -3/-2`). Those expectations match this audit. The file does not call `nearly_equal` or `is_zero`.
- `nscad/tests/test_r420_size_conversion.cpp` checks `MAX_SIZE_FROM_DOUBLE` against `min(2^53, SIZE_MAX)` and the inclusive bound. On a 64-bit host that is `2^53`, which matched. Its 32-bit branch was not run. Lines 151-158 expect at most 257 bulge samples and exactly 257 in the fine case, which matches `Geometry.cpp:528-536` and disagrees with the "256 loop points" sentence. That expectation does not mis-state the converters.
- `nscad/tests/persistence/hostile_characterization.cpp:428-482` matches `checked_stream_size` as measured above.
- `nscad/tests/geometry/constraint_solver.cpp:207` calls `nearly_equal` on two endpoint coordinates of a disabled constraint. It does not lock a numeric boundary of the predicate. Line 1135 passes `MAX_COORDINATE * 2` into the solver; it does not test the constant's value.

None of these tests lock a result that disagrees with the IEEE floor/ceil decoder, with exact `is_zero`, or with the integer contract of `checked_stream_size`. `geometry_primitives.cpp:542` does lock `checked_ceil_to_size(-0.5) == false`, which is the header's stated rule and is not mathematical ceiling. No inspected test calls `is_zero`. The module card's "0 direct tests" for `is_zero` is consistent with that.

## Reproduce

Policy driver (no generated header):

```text
clang++ -std=c++20 -ffp-contract=off -fno-fast-math -fno-exceptions -fno-rtti -O2 -Wall -Wextra \
  -Inscad/include \
  -o /tmp/policy_audit_bin audits/mod-policy/8b747d5-2/policy_audit.cpp
/tmp/policy_audit_bin > audits/mod-policy/8b747d5-2/policy_audit.out.txt
```

Umbrella, after the version stub. The stub directory is the second `-I`, so it supplies only `nscad/version.hpp`:

```text
clang++ -std=c++20 -ffp-contract=off -fno-fast-math -fno-exceptions -fno-rtti -O2 -Wall -Wextra \
  -Inscad/include \
  -Iaudits/mod-policy/8b747d5-2/stub \
  -o /tmp/kernel_umbrella_bin audits/mod-policy/8b747d5-2/kernel_umbrella.cpp
/tmp/kernel_umbrella_bin
```

Output of that second program: `UMBRELLA ge=0x1.0c6f7a0b5ed8dp-20 nearly_equal=1 is_zero=1`.

The same flags plus `-c` on `audits/mod-policy/8b747d5-2/umbrella_semantic.cpp` succeeded, which is the `SemanticKind` check above.

Sources kept for replay: `policy_audit.cpp`, `kernel_umbrella.cpp`, `umbrella_semantic.cpp`, `stub/nscad/version.hpp`, and `policy_audit.out.txt`. Binaries were left in `/tmp` and are not part of the audit directory's source set.
