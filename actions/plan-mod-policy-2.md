# Fix Plan - `mod-policy` (Phase 3, round 2: ACT-POLICY-008)

- **Target Repo:** Local twin `NSCAD_WIKI/nscad/` (`Unlimetless/nscad` untouched)
- **Audited Kernel Commit:** `8b747d5` (archive `audits/mod-policy/8b747d5-2/`)
- **Planned Against:** `nscad/` HEAD `5de45e3` (`git log -1 -- nscad`); repo HEAD `495801b`
- **Source Archives:** [verdict.md](../audits/mod-policy/8b747d5-2/verdict.md), [verify.md](../audits/mod-policy/8b747d5-2/verify.md)
- **Backlog:** [backlog.md](backlog.md) (`ACT-POLICY-008`, line 26)
- **Module Card:** [mod-policy.md](../wiki/sources/mod-policy.md) (`checked_stream_size`: 1 direct caller, 2 transitive, 1 direct test)
- **Revision:** round 2, final approved version; incorporates Round 2 `plan-review.md` items 1-3 (`TMPDIR` isolation and fail-fast verification, transitive `tessellate_polyline` / `hatch_loops` / `MText::explode` / `CadEntity::bounds` links, and three tightened boundary wordings). Edit 1 is unchanged.
- **Files Permitted to Edit in Phase 4:** `nscad/tests/persistence/hostile_characterization.cpp` (ONLY)
- **Plan Status:** `COMPLETED (c1d496b)` (applied to local twin `NSCAD_WIKI/nscad/` by `nscad-uygulayici`, verified via `ctest` + i386 `-fsyntax-only` + `build_index.py` + `lint_wiki.py --strict`)

---

## 0. Review Items Addressed

| Review item | Change in this revision | Where |
|---|---|---|
| 1. Test execution out of the checkout | Removed the extra `kernel_tests` run from the repo root; results are read from `Testing/Temporary/LastTest.log` in a fresh `mktemp -d` build directory, which also supplies the generated-header include and is the only path removed at cleanup. | Section 3 Q5 |
| 2. 32-bit evidence | Ran the i386 and arm64 strict checks on a `/tmp` copy of the full edited translation unit with the exact `kernel_tests` flags; separated compile-time evaluation from runtime execution; stated that no 32-bit runtime result was obtained on this setup. | P-E, P-F, Q2, Q4, Q5 |
| 3. Dependency map | Added `geometry_primitives.cpp:522-532`, the production floor/ceil consumers `MText.cpp:78` and `Geometry.cpp:528`, and labeled the seven transitive test files as static matches. | Q1, Q3 |
| 4. Precise claims and citations | Corrected `policy.hpp:234-243` / `:234-235`, the `kernel.h` range, the assertion count, the guard-isolation wording, and replaced quoted archive and tool messages with plain English paraphrases. | Sections 1, 2, 3 |

---

## 1. Scope

| ID | Kind | Target (HEAD `5de45e3`) | Included? | Notes |
|---|---|---|---|---|
| `ACT-POLICY-008` | `TEST_GAP` | `nscad/include/nscad/policy.hpp:236-243`; `nscad/tests/persistence/hostile_characterization.cpp:428-483` | Yes | Add a test with `LLONG_MIN` that isolates the `size < 0` guard on a 64-bit `size_t` target; record that the 32-bit branches are compile-checked for i386 and that no 32-bit runtime result was obtained on this setup. |
| `ACT-POLICY-001` | `DEFECT` | `nscad/include/nscad/policy.hpp:27` | No | Already `FIXED (5de45e3)` (`actions/backlog.md:19`). |
| `ACT-POLICY-002` | `DEFECT` | `nscad/include/kernel.h:3-6` (current umbrella list) | No | Already `FIXED (5de45e3)` (`actions/backlog.md:20`). The backlog row records the historical range `kernel.h:3-5` at `8b747d5`; the fix added one line, so the full current list spans `kernel.h:3-6`. |
| `ACT-POLICY-007` | `TEST_GAP` | `nscad/include/nscad/policy.hpp:123-125` | No | Already `FIXED (5de45e3)` (`actions/backlog.md:25`). |
| `ACT-POLICY-003` | `DESIGN_DECISION` | `nscad/include/nscad/policy.hpp:119-121` | Deferred (`OPEN`) | `nearly_equal` rounded-subtraction contract. Out of scope; no edit proposed. |
| `ACT-POLICY-004` | `DESIGN_DECISION` | `nscad/include/nscad/policy.hpp:194-203` | Deferred (`OPEN`) | `checked_ceil_to_size` rejection of `(-1, 0)`. Out of scope; no edit proposed. |
| `ACT-POLICY-005` | `DESIGN_DECISION` | `nscad/include/nscad/policy.hpp:42-45` | Deferred (`OPEN`) | Arc step / chord error / 256-segment budget. Out of scope; no edit proposed. |
| `ACT-POLICY-006` | `DESIGN_DECISION` | `nscad/include/nscad/policy.hpp:123-125` | Deferred (`OPEN`) | `is_zero` single default tolerance across quantities. Out of scope; no edit proposed. |

Line-number check at HEAD `5de45e3`: `git diff --stat 8b747d5 5de45e3 -- nscad` touches only `kernel.h` (+4/-3), `policy.hpp` (one-line replacement at `:27`, no line shift) and `geometry_primitives.cpp` (+31). The backlog references `policy.hpp:174-176`, `:236-243`, `:240` and `hostile_characterization.cpp:435-479` are therefore unchanged; all were re-read at HEAD.

---

## 2. Evidence Base

### 2.1 Audit findings

- `verdict.md:35` (item 11): `MAX_SIZE_FROM_DOUBLE` is `2^53` on 64-bit; the 32-bit value `2^32-1` is an arithmetic result only, and the archive states that the 32-bit case was not executed. Verdict `design_choice` / `DESIGN_DECISION`.
- `verdict.md:65` (item 34): `checked_stream_size` rejects negatives before the unsigned cast; on 64-bit every non-negative `long long` fits `size_t`; the 32-bit guard was not executed. Verdict `cleaner_in_nscad` / `CORRECT`.
- `verdict.md:66` (item 35): tests cover negative, zero, limit, limit+1 and wide values; `LLONG_MIN` was measured only in the audit; `-1` and `LLONG_MIN` take the same early-reject path. Verdict `CORRECT`.
- `verify.md:132` (item 11): the 32-bit branch was confirmed arithmetically only, not executed.
- `verify.md:157` (item 34): contract reproduced; `LLONG_MAX` and `2^32` against `MAX_DOCUMENT_BYTES` both return false with `out` preserved.
- `verify.md:158` (item 35): helper-call assertions at `hostile_characterization.cpp:435, 439, 444, 449, 454, 459, 464, 469, 476, 479`; no `LLONG_MIN` call exists.
- `verify.md:159` (item 36): `Persistence.cpp:1067-1075` maps a negative `tellg` to `FileReadError` and a helper failure to `DocumentTooLarge`.

### 2.2 Code under test (HEAD `5de45e3`)

`nscad/include/nscad/policy.hpp:234-243`:

```cpp
// Converts a stream size to size_t. Returns false (out untouched) if size is
// negative (tellg failure), larger than max_bytes, or not representable in size_t.
[[nodiscard]] inline bool checked_stream_size(long long size, std::uint64_t max_bytes, std::size_t& out) noexcept {
    if (size < 0) return false;
    const auto u = static_cast<std::uint64_t>(size);
    if (u > max_bytes) return false;
    if (u > static_cast<std::uint64_t>(SIZE_MAX)) return false;
    out = static_cast<std::size_t>(u);
    return true;
}
```

`nscad/include/nscad/policy.hpp:174-176` (compile-time selection of the size bound; the `SIZE_MAX` arm is selected when `static_cast<double>(SIZE_MAX) < MAX_SAFE_INTEGRAL`):

```cpp
inline constexpr double MAX_SIZE_FROM_DOUBLE =
    (static_cast<double>(SIZE_MAX) < MAX_SAFE_INTEGRAL) ? static_cast<double>(SIZE_MAX)
                                                        : MAX_SAFE_INTEGRAL;
```

### 2.3 Planning probes (this host; files under `/tmp/nscad-plan/mod-policy/`)

Host: Apple clang 21.0.0, `arm64-apple-darwin27.2.0`, `sizeof(size_t) = 8`, `SIZE_MAX = 18446744073709551615`, `MAX_SIZE_FROM_DOUBLE = 9007199254740992`.

Exact `kernel_tests` compile flags for this file, taken from the baseline `compile_commands.json` and matching `nscad/CMakeLists.txt:46-72` (base and probed lists), `:93-111` (probe loop), `:117-121` (`nscad_apply_strict_warnings`) and `:725-738` (target options; hardening is off by default, `:131`). The configure log reports the probed set `-Wdouble-promotion -Wold-style-cast -Wnull-dereference -Wcast-align -Wimplicit-fallthrough -Wunreachable-code -Wextra-semi -Wcomma -Wshorten-64-to-32`. Full flag string (`STRICT` below):

```text
-O3 -DNDEBUG -std=c++20 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Wfloat-equal -Werror
-ffp-contract=off -Wdouble-promotion -Wold-style-cast -Wnull-dereference -Wcast-align -Wimplicit-fallthrough
-Wunreachable-code -Wextra-semi -Wcomma -Wshorten-64-to-32 -fno-exceptions -fno-rtti
```

P-A. Mutation probe `probe/stream_size_probe.cpp` (real `policy.hpp` vs. a copy of `policy.hpp:236-243` with line 237 `if (size < 0) return false;` removed); identical output at `-O0` and `-O2`, re-run for this revision:

```text
P1 minus1_doc real=0 out=12345 mutant=0 out=12345 isolates_guard=0
P2 llong_min_doc real=0 out=12345 mutant=0 out=12345 isolates_guard=0
P3 minus1_u64max real=0 out=12345 mutant=1 out=18446744073709551615 isolates_guard=1
P4 llong_min_u64max real=0 out=12345 mutant=1 out=9223372036854775808 isolates_guard=1
P5 llong_min_plus1_u64max real=0 out=12345 mutant=1 out=9223372036854775809 isolates_guard=1
P6 llong_max_u64max real=1 out=9223372036854775807 mutant=1 out=9223372036854775807 isolates_guard=0
P7 zero_u64max real=1 out=0 mutant=1 out=0 isolates_guard=0
```

Finding: the existing negative assertion (`hostile_characterization.cpp:435`, `max_bytes = MAX_DOCUMENT_BYTES`) exercises `policy.hpp:237` but does not detect its removal. Without the guard, `-1` wraps to `2^64-1` and `LLONG_MIN` wraps to `2^63`; both are then rejected by the limit check at `policy.hpp:239`, so the assertion still passes (P1-P2). On this 64-bit host, a limit isolates the guard for a given input only if it is at least the wrapped value: for `LLONG_MIN` alone any limit of at least `2^63` suffices, `LLONG_MIN + 1` needs at least `2^63 + 1`, and `-1` needs `2^64 - 1`. Because the proposed test includes `-1`, `UINT64_MAX` is the only limit that isolates the guard for all three proposed inputs (P3-P5).

P-B. Proposed `TEST_CASE` (byte-identical to Edit 1) in the standalone `probe/new_test_probe.cpp`, compiled with the strict warning set, re-run for this revision:

```text
real header   : [ OK ] Hostile_CheckedStreamSizeNegativeGuard   Total Tests: 1 | Passed: 1 | Failed: 0
mutant header : ASSERT_FALSE on checked_stream_size fails at new_test_probe.cpp:18; Total Tests: 1 | Passed: 0 | Failed: 1
```

On an i386 target the same mutant would still reject the wrapped values at `policy.hpp:240` (each exceeds the 32-bit `SIZE_MAX`), so the test isolates the guard only on a 64-bit `size_t` target.

P-C. Header-only i386 compile checks (`--target=i386-apple-macos10.15 -fsyntax-only`):

- `probe/size32_syntax.cpp` (`static_assert(sizeof(std::size_t) == 4)` and `static_assert(MAX_SIZE_FROM_DOUBLE == 4294967295.0)`): exit 0. This evaluates the constexpr selection at `policy.hpp:174-176` and the `static_assert`s at `:178-181` with a 32-bit `size_t`.
- Negative control `probe/size32_negative_control.cpp` (`static_assert(MAX_SIZE_FROM_DOUBLE == 9007199254740992.0)`): fails, reporting that the bound evaluates to 4294967295 rather than 9007199254740992, so the positive check is not vacuous.
- At `i386-apple-macos10.13` the hostile file fails only because `std::filesystem::temp_directory_path` requires macOS 10.15 (`hostile_characterization.cpp:638`); `10.15` is therefore used. This is unrelated to this item.

P-D. Baseline at HEAD `5de45e3`, out of tree in `/tmp/nscad-plan/mod-policy/build-baseline` (`-DCMAKE_BUILD_TYPE=Release -DNSCAD_BUILD_TESTS=ON`): `ctest` 10/10 passed; `Testing/Temporary/LastTest.log:3457` records `Total Tests: 1720 | Passed: 1720 | Failed: 0` for `kernel_tests`; `Hostile_CheckedStreamSize` is `OK`.

P-E. Strict compile of the full edited translation unit (new for this revision). `probe/edited/hostile_characterization.cpp` is a copy of the HEAD file with Edit 1 applied by the editor; `probe/edited/edit1.diff` shows exactly 15 added lines after line 484 and nothing else (772 lines; new `TEST_CASE` at `:489`, `Hostile_DeserializeTooLarge` at `:502`). Command: `/usr/bin/c++ STRICT -I<nscad>/tests -I<nscad>/src -I<nscad>/include -I<build-baseline>/include <target> {-fsyntax-only | -c}`:

| Target | `-fsyntax-only` | `-c` (object) |
|---|---|---|
| `-arch arm64` | exit 0 | exit 0 (`Mach-O 64-bit object arm64`) |
| `--target=i386-apple-macos10.15` | exit 0 | exit 0 (`Mach-O object i386`) |

- Negative control: the same edited file with `static_assert(sizeof(std::size_t) == 8)` appended passes on arm64 and fails on i386, so the i386 run compiled the translation unit with a 32-bit `size_t`.
- `nscad/tests/test_r420_size_conversion.cpp` with the same flags: exit 0 on both targets.
- What the i386 run establishes: the constexpr selection at `policy.hpp:174-176` and the `static_assert`s at `:178-181` are evaluated at compile time with the 32-bit `SIZE_MAX`. The runtime branch `u > SIZE_MAX` at `policy.hpp:240`, the `else` arm at `hostile_characterization.cpp:478-480` and the new test are compiled for i386 but not executed.
- No 32-bit runtime result was obtained on this setup: linking an i386 executable fails because the installed macOS SDK system library has no i386 slice, and no Emscripten toolchain (`emcc`, `em++`) is installed. `nscad/CMakeLists.txt:760-769` already provides an `EMSCRIPTEN` branch for `kernel_tests`, so a 32-bit runtime run is possible on a setup with that toolchain.

P-F. Full suite on an edited copy (new for this revision). `/tmp/nscad-plan/mod-policy/twin-edited` is a copy of `nscad/` at HEAD whose only difference is Edit 1 (`diff -rq` reports one file). Configured, built and tested in the fresh directory `/tmp/nscad-plan/mod-policy/build-edited.YIeyFr` (from `mktemp -d`) with `-DCMAKE_BUILD_TYPE=Release -DNSCAD_BUILD_TESTS=ON`:

- Build: exit 0, no compiler warnings in `build.log`; the `kernel_tests` compile command for this file carries the `STRICT` flags above.
- `ctest`: `100% tests passed out of 10`.
- `Testing/Temporary/LastTest.log:1227-1230`: `[ OK ] Hostile_CheckedStreamSize`, `[ OK ] Hostile_CheckedStreamSizeNegativeGuard`; `:3459`: `Total Tests: 1721 | Passed: 1721 | Failed: 0` (`kernel_tests`); `:3706`: `Total Tests: 23 | Passed: 23 | Failed: 0` (`kernel_alloc_probe_tests`).
- No `.nscad` file remains in the build directory, and `git status --short` in `NSCAD_WIKI` is empty.

---

## 3. ACT-POLICY-008 - Five Questions

### Q1. Direct and transitive impact map

`python3 scripts/query_index.py --impact checked_stream_size`, `--callers`, `--callees` (index `source_commit: "5de45e3"`). The index notes that its static AST call graph is a lower bound.

- Symbol: `nscad::kernel::policy::checked_stream_size`, `bool (long long, std::uint64_t, std::size_t &) noexcept`, `nscad/include/nscad/policy.hpp:236` (module `policy`).
- Callees: 0. Constants read: `SIZE_MAX` (`<cstdint>`); the caller passes `policy::MAX_DOCUMENT_BYTES` (`nscad/include/nscad/policy.hpp:210`).
- Direct callers (1): `nscad::kernel::load_database` at `nscad/src/format/Persistence.cpp:1049` (call at `:1073`), module `format`.
- Transitive blast radius (2, including the direct caller): `load_database` (`nscad/src/format/Persistence.cpp:1049`) and `nscad::kernel::CadDatabase::load` (`nscad/src/format/Persistence.cpp:1118`).
- Affected modules: `format` only.
- Direct tests (1): `nscad/tests/persistence/hostile_characterization.cpp` (helper calls at `:435-479` inside `Hostile_CheckedStreamSize`, `:430-483`).
- Transitive tests (7, static transitive matches through `load_database` / `CadDatabase::load`, not proof that any test executes the helper): `nscad/tests/input_gate/associative_hatch_loop_cap.cpp`, `nscad/tests/persistence/entity_id_precision.cpp`, `nscad/tests/persistence/hostile_characterization.cpp` (which also calls the helper directly), `nscad/tests/persistence/load_contract.cpp`, `nscad/tests/persistence/round_trip.cpp`, `nscad/tests/persistence/save_error.cpp`, `nscad/tests/persistence/save_load_limits.cpp`.
- `--tests policy`: 4 direct test files (`nscad/tests/geometry/constraint_solver.cpp`, `nscad/tests/geometry/geometry_primitives.cpp`, `nscad/tests/persistence/hostile_characterization.cpp`, `nscad/tests/test_r420_size_conversion.cpp`); 162 transitive (160 under `nscad/tests/`, 2 under `nscad/tools/`).

32-bit `SIZE_MAX` branches named by the backlog row (outside the edit; listed for completeness):

- `nscad/include/nscad/policy.hpp:174-176` (`MAX_SIZE_FROM_DOUBLE`). `query_index.py --tolerance MAX_SIZE_FROM_DOUBLE` reports no match (the index does not track this constant), so direct uses were taken from `rg` at HEAD:
  - Header: `policy.hpp:178-181` (`static_assert`s), `:189` (`checked_floor_to_size`), `:200` (`checked_ceil_to_size`).
  - Tests that read the constant directly: `nscad/tests/test_r420_size_conversion.cpp:59-60`, `:73`; `nscad/tests/geometry/geometry_primitives.cpp:522-532` (reads it at `:525` and asserts the helpers at the bound).
  - Production consumers through the helpers (`query_index.py --impact`): `checked_floor_to_size` feeds `MText::wrap` (`nscad/include/nscad/mtext.hpp:18-22`, `nscad/src/text/MText.cpp:78`, function at `:66`), which feeds `MText::explode` (`nscad/src/text/MText.cpp:104-107`, blast radius adds module `text`), which feeds `CadEntity::bounds` (`nscad/src/geometry/Entity.cpp:100-103`), plus further static matches from `python3 scripts/query_index.py --impact 'MText::explode'`. `checked_ceil_to_size` feeds `Geometry::tessellate_bulge` (`nscad/include/nscad/geometry.hpp:524`, `nscad/src/geometry/Geometry.cpp:528`, function at `:491`, module `geometry`), which feeds `Geometry::tessellate_polyline` (`nscad/include/nscad/geometry.hpp:507`, `nscad/src/geometry/Geometry.cpp:449`), which feeds `detail::hatch_loops` (`nscad/src/hatch/HatchLoops.cpp:75-82`), plus further static matches from `python3 scripts/query_index.py --impact 'Geometry::tessellate_polyline'`. Both helpers have direct tests `geometry_primitives.cpp` and `test_r420_size_conversion.cpp`.
- `nscad/include/nscad/policy.hpp:240` (`u > SIZE_MAX`): inside `checked_stream_size`; same impact map as above.

Edit impact: one new `TEST_CASE` in `nscad/tests/persistence/hostile_characterization.cpp`, which is already compiled into `kernel_tests` (`nscad/CMakeLists.txt:510`) and registered with CTest (`:771`). No header, source, caller, callee or module changes; `MText.cpp`, `Geometry.cpp`, `HatchLoops.cpp`, `Entity.cpp`, and `Persistence.cpp` are not touched.

### Q2. Breakage and contract risk

- Kernel code: unchanged. No API, ABI, inline-function body, constant or `static_assert` changes; `policy.hpp` is not edited.
- Contract pinned by the new test: "Returns false (out untouched) if size is negative" (`policy.hpp:234-235`), for any `max_bytes` including `UINT64_MAX`. This is the documented contract, not a new one; `verdict.md:65` classifies the guard-before-cast design as `CORRECT`.
- Platform independence: every assertion expects `false` with `out == 12345`. On a 32-bit `size_t` the wrapped values would also be rejected at `policy.hpp:240`, so the expectations hold on both widths; the test isolates line 237 only on a 64-bit `size_t` target (P-B). The edited translation unit compiles under the strict flags for i386 and arm64 (P-E).
- Caller assumptions: `load_database` rejects `end_pos < 0` with `FileReadError` before calling the helper (`nscad/src/format/Persistence.cpp:1067-1072`), so no negative value reaches `checked_stream_size` through `load_database` or `CadDatabase::load`. Line 237 is reached only by direct unit calls; the existing call at `hostile_characterization.cpp:435` reaches it but does not detect its removal (P-A). Caller-visible error mapping is unchanged (`verify.md:159`).
- No undefined behavior in the test: the real helper returns at `policy.hpp:237` before `static_cast<std::uint64_t>(size)`, and `LLONG_MIN + 1` does not overflow.
- Warning policy: the full edited translation unit passes the exact `kernel_tests` flags, including `-ffp-contract=off`, `-Wsign-conversion`, `-Wshorten-64-to-32` and `-Wunreachable-code`, on both targets (P-E), and the edited full build has no warnings (P-F).
- 2D CAD scale `1e-6 m` to `1e8 m`: not applicable. The helper handles a byte count from `std::streamoff`; it is independent of the coordinate envelope (`verdict.md:65-66`).
- Compile-time vs. runtime coverage of the 32-bit branches:
  - `policy.hpp:174-176` is a constexpr selection. On arm64 it selects `MAX_SAFE_INTEGRAL`; under the i386 target it is evaluated at compile time and selects `SIZE_MAX = 4294967295` (P-C, P-E).
  - `policy.hpp:240` is a runtime branch. On a 64-bit `size_t` it is unreachable: after `:237`, `u <= LLONG_MAX = 2^63-1 < SIZE_MAX = 2^64-1` (P-A `ENV llong_max_le_size_max=1`). Under i386 it was compiled but not executed (P-E).
  - Existing 32-bit test arms: in `test_r420_size_conversion.cpp`, the `if constexpr (SIZE_IS_32_BIT)` true arms at `:61-62` and `:81-82` are checked in these non-template functions but discarded, not executed on the 64-bit target, while the `else` arms at `:63-64` and `:83-84` execute. The `wide` assertions at `:105-112` do execute on the 64-bit target with `wide == true` (`:104`); their `wide == false` expectations were not executed. In `hostile_characterization.cpp:474-481` the split is a runtime `if (sizeof(std::size_t) == 8)`; the `else` arm at `:478-480` is compiled but not taken on the 64-bit target.
  - No 32-bit runtime result was obtained on this setup (P-E). This plan does not claim 32-bit runtime coverage.

### Q3. Effect on existing tests; tests that lock incorrect behavior

- Existing tests are not modified. `Hostile_CheckedStreamSize` (`hostile_characterization.cpp:430-483`) keeps its ten helper-call assertion sites (`:435, 439, 444, 449, 454, 459, 464, 469, 476, 479`), of which nine execute per target (eight unconditional plus one arm of the width split at `:474-481`), each followed by a separate `out` assertion.
- Expected `kernel_tests` count: 1720 at baseline (P-D) to 1721 after Edit 1, confirmed on the edited `/tmp` copy (P-F); all 10 CTest entries unchanged.
- No test under `nscad/tests/` locks in incorrect behavior for this item:
  - `hostile_characterization.cpp:435-436` (`-1` rejected, `out` kept) asserts correct behavior; it exercises `policy.hpp:237` but does not detect its removal (P-A rows P1-P2). It is weak, not wrong.
  - `hostile_characterization.cpp:474-481` splits on `sizeof(std::size_t) == 8`; both arms match the contract.
  - `test_r420_size_conversion.cpp:57-114` derives its width-dependent expectations from `SIZE_MAX` (`:29`, `:32-33`); correct on both widths.
  - `geometry_primitives.cpp:510-513,522-532` checks `ceil` immediately above `size_bound` and both variants above `2^53`; on 32-bit, `floor` just above `size_bound` is accepted and covered by `test_r420_size_conversion.cpp:77-91`. Correct on both widths and unaffected by Edit 1.
  - The 7 transitive test files are static matches through `load_database`, which pre-rejects negatives (`Persistence.cpp:1069`); `save_load_limits.cpp:69`, `:80-86` test `detail::check_document_limits`, a different function. None asserts a negative-size outcome of `checked_stream_size`.

### Q4. New test requirements

- File: `nscad/tests/persistence/hostile_characterization.cpp` (already includes `"test_framework.h"`, `"nscad/policy.hpp"`, `<climits>`, `<cstdint>` at `:5`, `:7`, `:10`, `:11`; already `using namespace nscad::kernel;` at `:20`).
- `TEST_CASE` name: `Hostile_CheckedStreamSizeNegativeGuard` (no existing `TEST_CASE` with this name; `rg "TEST_CASE\(Hostile_CheckedStreamSize"` at HEAD matches only `:430`).
- Inputs and assertions (3 sizes x 2 limits = 6 calls):
  - Sizes: `-1` (the `tellg` failure value), `LLONG_MIN + 1`, and `LLONG_MIN` (type minimum; the backlog gap).
  - Limits: `policy::MAX_DOCUMENT_BYTES` (production limit, `Persistence.cpp:1073`) and `UINT64_MAX` (the only limit that isolates the guard for all three sizes on a 64-bit `size_t`, because the set includes `-1`; P-A rows P3-P5).
  - Each call: `ASSERT_FALSE(...)` and `ASSERT_EQ(out, 12345)` (sentinel preserved, `policy.hpp:234-235`).
- Why it detects the gap: removing `policy.hpp:237` makes the new test fail on this arm64 host (P-B); the existing assertion at `:435` does not (P-A). It does not isolate the guard on an i386 target, where `:240` also rejects the wrapped values (P-B).
- Why it does not over-lock:
  - It asserts only the documented rejection for negative input; it does not pin accepted values, the order of the later checks, error codes, or `size_t` width.
  - Expectations are identical on 32-bit and 64-bit targets, so no `sizeof` branch is needed.
  - It asserts nothing about `LLONG_MAX` with `UINT64_MAX` (accepted on 64-bit, rejected on 32-bit); that width split is already pinned for `2^32` at `hostile_characterization.cpp:474-481`.
  - It exercises no persistence path, file I/O or other module.
- No new test is proposed for `policy.hpp:174-176` or `:240`. On a 64-bit `size_t` build the `:240` branch is unreachable and the `:174-176` selection is fixed at compile time (Q2); their 32-bit expectations are already written in `hostile_characterization.cpp:478-480` and `test_r420_size_conversion.cpp:61-62`, `:81-82`, `:104-112`. Executing them needs a 32-bit target runtime (for example the existing `EMSCRIPTEN` path, `nscad/CMakeLists.txt:760-769`), which is not available on this setup.

### Q5. Edit specification and verification

#### Edit 1 - `nscad/tests/persistence/hostile_characterization.cpp`, insert after line 484

Current lines 481-487 (anchor; unchanged):

```cpp
    }
    return true;
}

// A document larger than policy::MAX_DOCUMENT_BYTES must be rejected before
// parsing, and the open document must stay unchanged.
TEST_CASE(Hostile_DeserializeTooLarge) {
```

Replacement for lines 481-487 (15 new lines inserted after the blank line at `:484`, which follows the closing brace of `Hostile_CheckedStreamSize` at `:483`; all other lines unchanged):

```cpp
    }
    return true;
}

// The negative-size guard must reject on its own. With max_bytes =
// UINT64_MAX the limit check cannot reject, and on a 64-bit size_t the
// size_t check cannot either, so only `size < 0` keeps a negative size from
// wrapping (-1 to 2^64 - 1, LLONG_MIN to 2^63) and being accepted.
TEST_CASE(Hostile_CheckedStreamSizeNegativeGuard) {
    for (const long long size : {-1LL, LLONG_MIN + 1, LLONG_MIN}) {
        for (const std::uint64_t max_bytes : {policy::MAX_DOCUMENT_BYTES, std::uint64_t{UINT64_MAX}}) {
            std::size_t out = 12345;
            ASSERT_FALSE(policy::checked_stream_size(size, max_bytes, out));
            ASSERT_EQ(out, static_cast<std::size_t>(12345));
        }
    }
    return true;
}

// A document larger than policy::MAX_DOCUMENT_BYTES must be rejected before
// parsing, and the open document must stay unchanged.
TEST_CASE(Hostile_DeserializeTooLarge) {
```

- Net change: +15 lines (comment `:485-488`, `TEST_CASE` `:489-498`, blank line `:499`); `Hostile_DeserializeTooLarge` moves from `:487` to `:502`. File length 757 to 772 (matches `probe/edited/edit1.diff`, P-E).
- No other file in `nscad/` is edited. No change to `nscad/CMakeLists.txt` (file already in `TEST_SOURCES` at `:510`).

#### Out-of-tree verification (Phase 4, local twin only)

Run from `/Users/ibrahim/NSCAD_WIKI` after Edit 1 using fail-fast (`&&`) chaining so execution stops immediately on any error. Every build artifact, generated header, and temporary test file (both relative paths like `round_trip.cpp:282-292` and `std::filesystem::temp_directory_path()` files like `hostile_characterization.cpp:638-642,667-671,691-695` via `TMPDIR="$B"`) stays inside a fresh subdirectory under `/tmp/nscad-phase4-mod-policy/`, never inside `nscad/`. Keep `$B` on failure for inspection; delete `/tmp/nscad-phase4-mod-policy` only after all checks pass and results are recorded. Never touch `Unlimetless/nscad`.

```sh
cd /Users/ibrahim/NSCAD_WIKI && \
W="$PWD/nscad" && \
mkdir -p /tmp/nscad-phase4-mod-policy && \
B="$(mktemp -d /tmp/nscad-phase4-mod-policy/build.XXXXXX)" && \
echo "BUILD_DIR=$B" && \
cmake -S "$W" -B "$B" -DCMAKE_BUILD_TYPE=Release -DNSCAD_BUILD_TESTS=ON && \
cmake --build "$B" -j 8 && \
TMPDIR="$B" ctest --test-dir "$B" --output-on-failure && \
rg -n 'CheckedStreamSize|Total Tests' "$B/Testing/Temporary/LastTest.log" && \
STRICT=(-O3 -DNDEBUG -std=c++20 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Wfloat-equal -Werror -ffp-contract=off -Wdouble-promotion -Wold-style-cast -Wnull-dereference -Wcast-align -Wimplicit-fallthrough -Wunreachable-code -Wextra-semi -Wcomma -Wshorten-64-to-32 -fno-exceptions -fno-rtti) && \
INC=(-I"$W/tests" -I"$W/src" -I"$W/include" -I"$B/include") && \
c++ "${STRICT[@]}" "${INC[@]}" --target=i386-apple-macos10.15 -fsyntax-only "$W/tests/persistence/hostile_characterization.cpp" && \
c++ "${STRICT[@]}" "${INC[@]}" --target=i386-apple-macos10.15 -fsyntax-only "$W/tests/test_r420_size_conversion.cpp" && \
git status --short -- nscad
```

Expected: clean `-Werror` build; `100% tests passed out of 10`; `LastTest.log` shows `[ OK ] Hostile_CheckedStreamSize`, `[ OK ] Hostile_CheckedStreamSizeNegativeGuard`, `Total Tests: 1721 | Passed: 1721 | Failed: 0` (`kernel_tests`) and `Total Tests: 23 | Passed: 23 | Failed: 0` (`kernel_alloc_probe_tests`); both i386 strict `-fsyntax-only` checks exit 0 (evaluating `policy.hpp:174-176` at compile time and compiling `policy.hpp:240` and the new test, without 32-bit runtime execution); `git status --short -- nscad` lists only `M nscad/tests/persistence/hostile_characterization.cpp`.

(Note: the negative-guard mutation check was already executed during Phase 3 planning as probe P-B.)

Cleanup ONLY after recording successful results (do NOT remove `$B` if any check above failed):

```sh
rm -rf /tmp/nscad-phase4-mod-policy && \
test ! -e /tmp/nscad-phase4-mod-policy && \
test ! -e /Users/ibrahim/NSCAD_WIKI/nscad/build && \
echo PHASE4_TMP_CLEAN
```

---

## 4. Phase 4 Closure Checklist (`NSCAD_WIKI`)

1. Owner reviews and approves this plan; owner or implementer sets `ACT-POLICY-008` in `actions/backlog.md:26` from `OPEN` to `APPROVED`.
2. Phase 4a: apply Edit 1 to `NSCAD_WIKI/nscad/tests/persistence/hostile_characterization.cpp`; run the Section 3 Q5 verification in its `mktemp -d` directory; record the `LastTest.log` lines; remove that directory.
3. Owner commits the `nscad/` change so a real `<new_commit>` exists before re-indexing.
4. Phase 4b: run `python3 scripts/build_index.py` and `python3 scripts/lint_wiki.py --strict` (expect `0 ERROR | 0 WARNING`); confirm `wiki/sources/mod-policy.md` still lists `checked_stream_size` with 1 direct test file; mark `ACT-POLICY-008` as `FIXED (<new_commit>)`. The backlog row note should state that `policy.hpp:174-176` is evaluated at compile time for i386, that `policy.hpp:240` is compiled for i386 but not executed, and that no 32-bit runtime result was obtained on this setup.
5. `ACT-POLICY-003`, `ACT-POLICY-004`, `ACT-POLICY-005`, `ACT-POLICY-006` stay `OPEN` (design decisions; out of scope for this plan).
