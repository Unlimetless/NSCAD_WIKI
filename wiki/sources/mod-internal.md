---
type: source
title: "Module: internal (Internal Kernel Helpers & Exact Predicates)"
description: "Shewchuk `exact_orient`/`exact_crossing`, scaled tolerances, `angle_reduce` and internal helpers. (25 files, 3360 LOC)."
resource: "nscad/src/internal/"
tags: [module, internal, nscad]
authored_by: "build_index.py"
created: "2026-12-30"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Module Source Card: `internal` - Internal Kernel Helpers & Exact Predicates

Parent: [Main Index](../../index.md) | Inventory: [codebase-inventory.md](../index/codebase-inventory.md) | Call Graph: [call-graph.md](../index/call-graph.md)

## Summary

Shewchuk `exact_orient`/`exact_crossing`, scaled tolerances, `angle_reduce` and internal helpers.

## File & Symbol Inventory

- **Total Files**: 25 (`include/`: 0, `src/`: 25), total **3360** LOC (`nscad/src/internal/angle_reduce.hpp:1`).
- **Depends On Modules**: [block](mod-block.md), [database](mod-database.md), [geometry](mod-geometry.md), [math](mod-math.md), [policy](mod-policy.md)
- **Used By Modules**: [block](mod-block.md), [boolean](mod-boolean.md), [constraint](mod-constraint.md), [database](mod-database.md), [dimension](mod-dimension.md), [edit](mod-edit.md), [format](mod-format.md), [geometry](mod-geometry.md), [hatch](mod-hatch.md), [polygon](mod-polygon.md), [selection](mod-selection.md), [snap](mod-snap.md), [tables](mod-tables.md), [text](mod-text.md), [undo](mod-undo.md)

| Layer | File | Lines | SHA-256 |
|---|---|---|---|
| `src` | `nscad/src/internal/angle_reduce.hpp` | 57 | `c7a266fec84bd113766fe5e124d5dfd18ab9d77ba0e0915b5e37e3001173b67e` |
| `src` | `nscad/src/internal/arc_angle.hpp` | 56 | `4471eddf3e0855c25ee5eff646fdadc212d9fc2abb25ec61203841e27fd8de5e` |
| `src` | `nscad/src/internal/ascii_utils.hpp` | 52 | `c07c412caae48c189fba513120595b98ae93a0775fcead54d9f6cfd209cf7850` |
| `src` | `nscad/src/internal/attribute_ids.hpp` | 37 | `7d8b4226ee467a07f0df741d90508bc2cf847713e0ec6db9edafd297080e127e` |
| `src` | `nscad/src/internal/attribute_persistence.hpp` | 55 | `c85e1db1760f85e373e933015d25904fcbeb4acb99189edd8a7facb9fb4bfeaa` |
| `src` | `nscad/src/internal/block_resolve.hpp` | 67 | `55f766cc7c01ffb5df83ce6a81de8b56e25627054ac7023b47ee87d0810ee0d9` |
| `src` | `nscad/src/internal/edit_guards.hpp` | 54 | `a75ba8cdd6773885612d6c984d1d87c81dc4460b02b605037e35ce6336d5d0e8` |
| `src` | `nscad/src/internal/edit_internal.hpp` | 18 | `4d6d2cd7f02159d1aed7a72449aaa3ee65f326ab48169a6166423e9d19ca1aca` |
| `src` | `nscad/src/internal/exact_crossing.hpp` | 344 | `adc49bcc45eea8f86015076e12954439ff681561916b09286f75da33d43c954d` |
| `src` | `nscad/src/internal/exact_orient.hpp` | 153 | `73297e0b1497528b90959224ed4507c2f29e27ba6c7fd9884c3c30e6f2445565` |
| `src` | `nscad/src/internal/json_dom.hpp` | 975 | `26affa92f5c3b218fd75d932d66203f1a9c9db7087c66af71afc5a23ee3789f2` |
| `src` | `nscad/src/internal/layer_rules.hpp` | 44 | `7290fad30fbf2d5f318e6c75bcb19c331015db674b72ade82cd4aeb835d8f9b5` |
| `src` | `nscad/src/internal/loop_width.hpp` | 69 | `e8188f168c6ba4ced61cb6c6c32ec0a666a79c36bd72e51cd4aedc2f1509a30c` |
| `src` | `nscad/src/internal/name_checks.hpp` | 68 | `6d01c45ea30d430be39aa7a816cb4f85df45bf2ba630f65e664a4c9de5b71eac` |
| `src` | `nscad/src/internal/offset_construction.hpp` | 50 | `fcfeb0a67e4aa4a778b16109b11c7e3dd69ba0dcd1af1c132e5d806ac16eb317` |
| `src` | `nscad/src/internal/partial_bulge.hpp` | 23 | `bdece1675b75fd63fd8a806745ec99bf5c798feaadefb0fbcbf134c7698db9d0` |
| `src` | `nscad/src/internal/persistence_entities.hpp` | 19 | `872d589e7c3a86e7f41fe054c6143cd615e9904ba642334ff9a9055b154f1a2e` |
| `src` | `nscad/src/internal/polygon_boolean_internal.hpp` | 250 | `a48f3a5f773c831b8c3f6820c948df1eab4fca0be51bfffc37f28299171b0b84` |
| `src` | `nscad/src/internal/polygon_internal.hpp` | 34 | `2f1816694ce4d5516abfbec28ced1d74ff18d63663cebe5b50bc05a21c1e2018` |
| `src` | `nscad/src/internal/refint.hpp` | 290 | `29f07a81fea9dd781a438f12643ceb3b6337a70403a27152fdf39e6e20fc5edd` |
| `src` | `nscad/src/internal/reserve.hpp` | 59 | `9e313e37a88bc3f0bfcb697dd4aea017ce6a85cff2be567c80263a10d4f5fa4d` |
| `src` | `nscad/src/internal/semantic_check.hpp` | 159 | `c5fb9f1e6ba576c477552a86ac3be5efcf40100cb50879d16bc8f3167f0d1fca` |
| `src` | `nscad/src/internal/semantic_persistence.hpp` | 282 | `dd8159090c29233162a6280d30ca99da3cb7bbd3cf04d038d0c862b3cf3792db` |
| `src` | `nscad/src/internal/text_angle.hpp` | 46 | `92cd627111f3029ee7959667db340d720b6c2ea385e0699db4e310ce6af36cc6` |
| `src` | `nscad/src/internal/tolerance.hpp` | 99 | `219915759d53e1ae608f1fed76616f497f72153e6868e7cf26137d65134c9e25` |

## Main Claims

- `struct` `nscad::kernel::detail::FieldError` type is defined in this module (`nscad/src/internal/json_dom.hpp:832`).
- `struct` `nscad::kernel::detail::InheritedAttrs` type is defined in this module (`nscad/src/internal/block_resolve.hpp:30`).
- `class` `nscad::kernel::detail::JsonParser` type is defined in this module (`nscad/src/internal/json_dom.hpp:337`).
- `enum` `nscad::kernel::detail::JsonType` type is defined in this module (`nscad/src/internal/json_dom.hpp:32`).
- `struct` `nscad::kernel::detail::JsonValue` type is defined in this module (`nscad/src/internal/json_dom.hpp:213`).
- `enum` `nscad::kernel::detail::NameFault` type is defined in this module (`nscad/src/internal/name_checks.hpp:39`).
- `struct` `nscad::kernel::detail::OffsetConstructionStats` type is defined in this module (`nscad/src/internal/offset_construction.hpp:15`).
- `struct` `nscad::kernel::detail::RebuildScope` type is defined in this module (`nscad/src/internal/refint.hpp:87`).
- `struct` `nscad::kernel::detail::UsersScope` type is defined in this module (`nscad/src/internal/refint.hpp:105`).
- `struct` `nscad::kernel::detail::exact::BigInt` type is defined in this module (`nscad/src/internal/exact_crossing.hpp:22`).
- `struct` `nscad::kernel::detail::exact::ExactTerm` type is defined in this module (`nscad/src/internal/exact_crossing.hpp:159`).
- `struct` `nscad::kernel::internal::Edge` type is defined in this module (`nscad/src/internal/polygon_boolean_internal.hpp:19`).
- The module uses the `policy::ANGLE_ABS` constant at 2 points (e.g. `nscad/src/internal/tolerance.hpp:61`).
- The module uses the `policy::ANGLE_EPS` constant at 2 points (e.g. `nscad/src/internal/text_angle.hpp:35`).
- The module uses the `policy::CLEARANCE_SLACK` constant at 1 points (e.g. `nscad/src/internal/tolerance.hpp:74`).
- The module uses the `policy::GEOMETRIC_EPS` constant at 12 points (e.g. `nscad/src/internal/edit_guards.hpp:34`).
- The module uses the `policy::MAX_COORDINATE` constant at 1 points (e.g. `nscad/src/internal/exact_orient.hpp:63`).
- The module uses the `policy::MAX_ENTITY_ID` constant at 1 points (e.g. `nscad/src/internal/semantic_check.hpp:75`).
- The module uses the `policy::MAX_JSON_DEPTH` constant at 2 points (e.g. `nscad/src/internal/json_dom.hpp:431`).
- The module uses the `policy::MAX_JSON_VALUES` constant at 1 points (e.g. `nscad/src/internal/json_dom.hpp:339`).
- The module uses the `policy::MAX_SAFE_INTEGRAL` constant at 4 points (e.g. `nscad/src/internal/json_dom.hpp:67`).
- The module uses the `policy::MAX_SEMANTIC_BYTES` constant at 8 points (e.g. `nscad/src/internal/semantic_check.hpp:132`).
- The module uses the `policy::MAX_SEMANTIC_FIELDS` constant at 2 points (e.g. `nscad/src/internal/semantic_check.hpp:109`).
- The module uses the `policy::MAX_SEMANTIC_KEY_BYTES` constant at 1 points (e.g. `nscad/src/internal/semantic_check.hpp:19`).
- The module uses the `policy::MAX_SEMANTIC_LIST_ITEMS` constant at 2 points (e.g. `nscad/src/internal/semantic_check.hpp:113`).
- The module uses the `policy::MAX_SEMANTIC_TEXT_BYTES` constant at 1 points (e.g. `nscad/src/internal/semantic_check.hpp:34`).
- The module uses the `policy::MAX_SIMPLE_CHECK_VERTICES` constant at 1 points (e.g. `nscad/src/internal/refint.hpp:130`).
- The module uses the `policy::MIN_LEN_SQ` constant at 1 points (e.g. `nscad/src/internal/tolerance.hpp:81`).
- The module uses the `policy::PARALLEL_REL_TOL` constant at 1 points (e.g. `nscad/src/internal/tolerance.hpp:96`).
- Deterministic `math::atan2` is called at 1 points (e.g. `nscad/src/internal/polygon_boolean_internal.hpp:211`).
- Deterministic `math::tan` is called at 1 points (e.g. `nscad/src/internal/partial_bulge.hpp:18`).
- Exact/angle helper `exact_range_ok` is called at 3 points (e.g. `nscad/src/internal/exact_orient.hpp:72`).
- Exact/angle helper `grow` is called at 4 points (e.g. `nscad/src/internal/exact_orient.hpp:97`).
- Exact/angle helper `on_closed_segment` is called at 4 points (e.g. `nscad/src/internal/exact_orient.hpp:149`).
- Exact/angle helper `orient_sign` is called at 8 points (e.g. `nscad/src/internal/exact_crossing.hpp:310`).
- Exact/angle helper `two_prod` is called at 2 points (e.g. `nscad/src/internal/exact_orient.hpp:96`).
- Exact/angle helper `two_sum` is called at 5 points (e.g. `nscad/src/internal/exact_orient.hpp:47`).

## Direct AST Test Coverage

- `nscad/tests/atomicity/edit_guards_stretch_grip.cpp`
- `nscad/tests/boolean/eps_boundary_contract.cpp`
- `nscad/tests/edit/edit_trim.cpp`
- `nscad/tests/geometry/boolean_holes.cpp`
- `nscad/tests/geometry/boolean_regularized_contracts.cpp`
- `nscad/tests/geometry/concave_ortho_offset_closure.cpp`
- `nscad/tests/geometry/offset_rings.cpp`
- `nscad/tests/internal/exact_predicates.cpp`
- `nscad/tests/persistence/json_dom.cpp`
- `nscad/tests/test_math_migration_boolean.cpp`
- `nscad/tests/test_math_migration_geometry.cpp`
- `nscad/tests/tolerance/chain_loops_characterization.cpp`

## Related Entities and Concepts

- **Concepts**: [exact-predicates](../concepts/exact-predicates.md), [tolerance-policy](../concepts/tolerance-policy.md), [deterministic-math](../concepts/deterministic-math.md)
- **Entities**: *(linked as entity pages are added)*

<!-- AUTO-GENERATED:END -->

<!-- LIVE-REFS-COMMIT: 002b303 -->
## Synthesis

Phase 4 at kernel `e84897a` ([plan-exact-predicates.md](../../actions/plan-exact-predicates.md), `ACT-INTERNAL-001` .. `008` except deferred `004`):

- `same_value` / `same_point` reject NaN explicitly; ordered equality keeps `+0` equal to `-0` (`nscad/src/internal/exact_orient.hpp:112-125`).
- `orient_sign` documents and debug-asserts `exact_range_ok`; return stays `int` in `{-1,0,+1}` only (`nscad/src/internal/exact_orient.hpp:68-72`).
- `arc_angle_tol` keeps `r==0` as `+Inf`; negative, NaN, or infinite `r` yields `quiet_NaN` (`nscad/src/internal/tolerance.hpp:48-62`).
- `div_term_to_double` on empty denominator: `assert` then `quiet_NaN`, not `4.0` (`nscad/src/internal/exact_crossing.hpp:238-246`).
- Direct tests: `nscad/tests/internal/exact_predicates.cpp:1` (registered at `nscad/CMakeLists.txt:673`).

## Approved Audits

- `9b40265` (Phase 1 + Phase 2): [internal.md](../../audits/exact-predicates/9b40265/internal.md) | [research.md](../../audits/exact-predicates/9b40265/research.md) | [reproduce.md](../../audits/exact-predicates/9b40265/reproduce.md) | [verify.md](../../audits/exact-predicates/9b40265/verify.md) | [verdict.md](../../audits/exact-predicates/9b40265/verdict.md)
