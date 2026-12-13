---
type: source
title: "Modül: internal (Internal Kernel Helpers & Exact Predicates)"
description: "Shewchuk `exact_orient`/`exact_crossing`, ölçekli toleranslar, `angle_reduce` ve iç yardımcılar. (24 dosya, 3231 LOC)."
resource: "nscad/src/internal/"
tags: [module, internal, nscad]
authored_by: "build_index.py"
created: "2026-12-12"
updated: "2026-12-12"
source_commit: "9b40265"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Modül Kaynak Kartı: `internal` — Internal Kernel Helpers & Exact Predicates

Üst dizin: [Ana İndeks](../../index.md) | Envanter: [codebase-inventory.md](../index/codebase-inventory.md) | Çağrı Grafiği: [call-graph.md](../index/call-graph.md)

## Özet

Shewchuk `exact_orient`/`exact_crossing`, ölçekli toleranslar, `angle_reduce` ve iç yardımcılar.

## Dosya & Sembol Envanteri

- **Toplam Dosya**: 24 (`include/`: 0, `src/`: 24), toplam **3231** LOC (`nscad/src/internal/angle_reduce.hpp:1`).
- **Bağımlı Olduğu Modüller**: [block](mod-block.md), [database](mod-database.md), [geometry](mod-geometry.md), [math](mod-math.md), [policy](mod-policy.md)
- **Bu Modülü Kullanan Modüller**: [block](mod-block.md), [boolean](mod-boolean.md), [constraint](mod-constraint.md), [database](mod-database.md), [dimension](mod-dimension.md), [edit](mod-edit.md), [format](mod-format.md), [geometry](mod-geometry.md), [hatch](mod-hatch.md), [polygon](mod-polygon.md), [selection](mod-selection.md), [snap](mod-snap.md), [tables](mod-tables.md), [text](mod-text.md), [undo](mod-undo.md)

| Katman | Dosya | Satır | SHA-256 |
|---|---|---|---|
| `src` | `nscad/src/internal/angle_reduce.hpp` | 57 | `c7a266fec84bd113766fe5e124d5dfd18ab9d77ba0e0915b5e37e3001173b67e` |
| `src` | `nscad/src/internal/ascii_utils.hpp` | 52 | `c07c412caae48c189fba513120595b98ae93a0775fcead54d9f6cfd209cf7850` |
| `src` | `nscad/src/internal/attribute_ids.hpp` | 37 | `7d8b4226ee467a07f0df741d90508bc2cf847713e0ec6db9edafd297080e127e` |
| `src` | `nscad/src/internal/attribute_persistence.hpp` | 55 | `c85e1db1760f85e373e933015d25904fcbeb4acb99189edd8a7facb9fb4bfeaa` |
| `src` | `nscad/src/internal/block_resolve.hpp` | 68 | `adf7b6af2be1bb3173773d6a5ed78643662b597b2bf7805d60fb6c89877cf8f4` |
| `src` | `nscad/src/internal/edit_guards.hpp` | 54 | `e8a151733d93cd733df52eaea5a1c28d7e94ff2a630f4ae98d4e232ef2cf34dd` |
| `src` | `nscad/src/internal/edit_internal.hpp` | 18 | `4d6d2cd7f02159d1aed7a72449aaa3ee65f326ab48169a6166423e9d19ca1aca` |
| `src` | `nscad/src/internal/exact_crossing.hpp` | 336 | `d8a1383fa4e1e3ee875ebc8975f86cf3880a822a29d2bd1b478c10470221170d` |
| `src` | `nscad/src/internal/exact_orient.hpp` | 140 | `11d6cd47975de04820e1cc811bf8444386ef1986d3deedfa098a1fa4afb546bf` |
| `src` | `nscad/src/internal/json_dom.hpp` | 974 | `48b12806ead709ba48348ba18c95baa6db2e69bf4f416dee1d26211f90ad3536` |
| `src` | `nscad/src/internal/layer_rules.hpp` | 44 | `7290fad30fbf2d5f318e6c75bcb19c331015db674b72ade82cd4aeb835d8f9b5` |
| `src` | `nscad/src/internal/loop_width.hpp` | 69 | `b09e7bff77f44e0d9e83e9dcec6aa4265d7d009b840900596ce812d4f39a73aa` |
| `src` | `nscad/src/internal/name_checks.hpp` | 68 | `6d01c45ea30d430be39aa7a816cb4f85df45bf2ba630f65e664a4c9de5b71eac` |
| `src` | `nscad/src/internal/offset_construction.hpp` | 50 | `fcfeb0a67e4aa4a778b16109b11c7e3dd69ba0dcd1af1c132e5d806ac16eb317` |
| `src` | `nscad/src/internal/partial_bulge.hpp` | 23 | `bdece1675b75fd63fd8a806745ec99bf5c798feaadefb0fbcbf134c7698db9d0` |
| `src` | `nscad/src/internal/persistence_entities.hpp` | 19 | `872d589e7c3a86e7f41fe054c6143cd615e9904ba642334ff9a9055b154f1a2e` |
| `src` | `nscad/src/internal/polygon_boolean_internal.hpp` | 251 | `7242e57c9c4b542f2f4928ccfa4425dc21d8e44e28e3c3b926ba9ce7b5d4d9c7` |
| `src` | `nscad/src/internal/polygon_internal.hpp` | 31 | `b1e98078aa1ee559d312abe0b0bc60637338c9c041458a0338f356db5ab9cf46` |
| `src` | `nscad/src/internal/refint.hpp` | 289 | `6864a7abd8bbd77bd31e16aa135c9c7fc451eb5dbf5a71fe1370a2a42259451a` |
| `src` | `nscad/src/internal/reserve.hpp` | 59 | `9e313e37a88bc3f0bfcb697dd4aea017ce6a85cff2be567c80263a10d4f5fa4d` |
| `src` | `nscad/src/internal/semantic_check.hpp` | 158 | `8c2c15e2cf61a71351c11a4a7dd3fff3547691a233f0d3105f21f0a91d956d7d` |
| `src` | `nscad/src/internal/semantic_persistence.hpp` | 282 | `b885079a6b5b7cb73ba60a523f0f4077109bbf5e41210a53e6768d908b0cb9db` |
| `src` | `nscad/src/internal/text_angle.hpp` | 44 | `fb351da6c7eb251ef6aae72b23fa380be9f6cd6a757b9c5874cb3e71a0a46eb2` |
| `src` | `nscad/src/internal/tolerance.hpp` | 53 | `b923adca0d12305ffddf1ef4eac225869ec5f55d8b1fcdea2bf40492ed56731c` |

## Ana İddialar

- `struct` `nscad::kernel::detail::FieldError` tipi bu modülde tanımlıdır (`nscad/src/internal/json_dom.hpp:831`).
- `struct` `nscad::kernel::detail::InheritedAttrs` tipi bu modülde tanımlıdır (`nscad/src/internal/block_resolve.hpp:31`).
- `class` `nscad::kernel::detail::JsonParser` tipi bu modülde tanımlıdır (`nscad/src/internal/json_dom.hpp:336`).
- `enum` `nscad::kernel::detail::JsonType` tipi bu modülde tanımlıdır (`nscad/src/internal/json_dom.hpp:31`).
- `struct` `nscad::kernel::detail::JsonValue` tipi bu modülde tanımlıdır (`nscad/src/internal/json_dom.hpp:212`).
- `enum` `nscad::kernel::detail::NameFault` tipi bu modülde tanımlıdır (`nscad/src/internal/name_checks.hpp:39`).
- `struct` `nscad::kernel::detail::OffsetConstructionStats` tipi bu modülde tanımlıdır (`nscad/src/internal/offset_construction.hpp:15`).
- `struct` `nscad::kernel::detail::RebuildScope` tipi bu modülde tanımlıdır (`nscad/src/internal/refint.hpp:86`).
- `struct` `nscad::kernel::detail::UsersScope` tipi bu modülde tanımlıdır (`nscad/src/internal/refint.hpp:104`).
- `struct` `nscad::kernel::detail::exact::BigInt` tipi bu modülde tanımlıdır (`nscad/src/internal/exact_crossing.hpp:20`).
- `struct` `nscad::kernel::detail::exact::ExactTerm` tipi bu modülde tanımlıdır (`nscad/src/internal/exact_crossing.hpp:157`).
- `struct` `nscad::kernel::internal::Edge` tipi bu modülde tanımlıdır (`nscad/src/internal/polygon_boolean_internal.hpp:18`).
- Modül `policy::ANGLE_ABS` sabitini 1 noktada kullanır (örn. `nscad/src/internal/tolerance.hpp:44`).
- Modül `policy::ANGLE_EPS` sabitini 2 noktada kullanır (örn. `nscad/src/internal/text_angle.hpp:33`).
- Modül `policy::GEOMETRIC_EPS` sabitini 12 noktada kullanır (örn. `nscad/src/internal/edit_guards.hpp:34`).
- Modül `policy::MAX_COORDINATE` sabitini 1 noktada kullanır (örn. `nscad/src/internal/exact_orient.hpp:100`).
- Modül `policy::MAX_ENTITY_ID` sabitini 1 noktada kullanır (örn. `nscad/src/internal/semantic_check.hpp:74`).
- Modül `policy::MAX_JSON_DEPTH` sabitini 2 noktada kullanır (örn. `nscad/src/internal/json_dom.hpp:430`).
- Modül `policy::MAX_JSON_VALUES` sabitini 1 noktada kullanır (örn. `nscad/src/internal/json_dom.hpp:338`).
- Modül `policy::MAX_SAFE_INTEGRAL` sabitini 4 noktada kullanır (örn. `nscad/src/internal/json_dom.hpp:66`).
- Modül `policy::MAX_SEMANTIC_BYTES` sabitini 8 noktada kullanır (örn. `nscad/src/internal/semantic_check.hpp:131`).
- Modül `policy::MAX_SEMANTIC_FIELDS` sabitini 2 noktada kullanır (örn. `nscad/src/internal/semantic_check.hpp:108`).
- Modül `policy::MAX_SEMANTIC_KEY_BYTES` sabitini 1 noktada kullanır (örn. `nscad/src/internal/semantic_check.hpp:18`).
- Modül `policy::MAX_SEMANTIC_LIST_ITEMS` sabitini 2 noktada kullanır (örn. `nscad/src/internal/semantic_check.hpp:112`).
- Modül `policy::MAX_SEMANTIC_TEXT_BYTES` sabitini 1 noktada kullanır (örn. `nscad/src/internal/semantic_check.hpp:33`).
- Modül `policy::MAX_SIMPLE_CHECK_VERTICES` sabitini 1 noktada kullanır (örn. `nscad/src/internal/refint.hpp:129`).
- Deterministik `math::atan2` 1 noktada çağrılır (örn. `nscad/src/internal/polygon_boolean_internal.hpp:212`).
- Deterministik `math::tan` 1 noktada çağrılır (örn. `nscad/src/internal/partial_bulge.hpp:18`).
- Exact/açı yardımcısı `grow` 4 noktada çağrılır (örn. `nscad/src/internal/exact_orient.hpp:81`).
- Exact/açı yardımcısı `on_closed_segment` 4 noktada çağrılır (örn. `nscad/src/internal/exact_orient.hpp:136`).
- Exact/açı yardımcısı `orient_sign` 8 noktada çağrılır (örn. `nscad/src/internal/exact_crossing.hpp:302`).
- Exact/açı yardımcısı `two_prod` 2 noktada çağrılır (örn. `nscad/src/internal/exact_orient.hpp:80`).
- Exact/açı yardımcısı `two_sum` 5 noktada çağrılır (örn. `nscad/src/internal/exact_orient.hpp:44`).

## Doğrudan AST Test Kapsamı

- `nscad/tests/atomicity/edit_guards_stretch_grip.cpp`
- `nscad/tests/boolean/eps_boundary_contract.cpp`
- `nscad/tests/edit/edit_trim.cpp`
- `nscad/tests/geometry/boolean_holes.cpp`
- `nscad/tests/geometry/boolean_regularized_contracts.cpp`
- `nscad/tests/persistence/json_dom.cpp`
- `nscad/tests/test_math_migration_boolean.cpp`
- `nscad/tests/test_math_migration_geometry.cpp`
- `nscad/tests/tolerance/chain_loops_characterization.cpp`

## İlişkili Varlıklar ve Kavramlar

- **Kavramlar**: [exact-predicates](../concepts/exact-predicates.md), [tolerance-policy](../concepts/tolerance-policy.md), [deterministic-math](../concepts/deterministic-math.md)
- **Varlıklar**: *(varlık sayfaları eklendikçe bağlanır)*

<!-- AUTO-GENERATED:END -->

## Sentez

*(Henüz elle sentez notu eklenmedi.)*

## Onaylı Denetimler

- `9b40265` (Faz 1 + Faz 2): [internal.md](../../audits/exact-predicates/9b40265/internal.md) | [research.md](../../audits/exact-predicates/9b40265/research.md) | [reproduce.md](../../audits/exact-predicates/9b40265/reproduce.md) | [verify.md](../../audits/exact-predicates/9b40265/verify.md) | [verdict.md](../../audits/exact-predicates/9b40265/verdict.md)
