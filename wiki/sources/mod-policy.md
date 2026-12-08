---
type: source
title: "Modül: policy (Policy & Kernel Umbrella)"
description: "Merkezi sayısal tolerans sözleşmesi (`policy.hpp`) ve `kernel.h` şemsiye başlığı. (2 dosya, 292 LOC)."
resource: "nscad/include/kernel.h"
tags: [module, policy, nscad]
authored_by: "build_index.py"
created: "2026-12-06"
updated: "2026-12-06"
source_commit: "8b747d5"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Modül Kaynak Kartı: `policy` — Policy & Kernel Umbrella

Üst dizin: [Ana İndeks](../../index.md) | Envanter: [codebase-inventory.md](../index/codebase-inventory.md) | Çağrı Grafiği: [call-graph.md](../index/call-graph.md)

## Özet

Merkezi sayısal tolerans sözleşmesi (`policy.hpp`) ve `kernel.h` şemsiye başlığı.

## Dosya & Sembol Envanteri

- **Toplam Dosya**: 2 (`include/`: 2, `src/`: 0), toplam **292** LOC (`nscad/include/kernel.h:1`).
- **Bağımlı Olduğu Modüller**: *(yok — yaprak modül)*
- **Bu Modülü Kullanan Modüller**: [block](mod-block.md), [boolean](mod-boolean.md), [constraint](mod-constraint.md), [database](mod-database.md), [dimension](mod-dimension.md), [edit](mod-edit.md), [format](mod-format.md), [geometry](mod-geometry.md), [hatch](mod-hatch.md), [internal](mod-internal.md), [polygon](mod-polygon.md), [selection](mod-selection.md), [snap](mod-snap.md), [text](mod-text.md), [undo](mod-undo.md)

| Katman | Dosya | Satır | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/kernel.h` | 45 | `8094f9adcf3589b14e6f4863d24b29651348ea8b738804504cfcfcaff5864b26` |
| `include` | `nscad/include/nscad/policy.hpp` | 247 | `15008523af86cb72a9f3dfafada02b99cb74062c90d30205c5f1a4733a6461d0` |

## Ana İddialar

- `nscad::kernel::policy::nearly_equal` API girişi (`nscad/include/nscad/policy.hpp:119`) 12 çekirdek çağırana ve 1 doğrudan teste bağlıdır.
- `nscad::kernel::policy::checked_stream_size` API girişi (`nscad/include/nscad/policy.hpp:236`) 2 çekirdek çağırana ve 1 doğrudan teste bağlıdır.
- `nscad::kernel::policy::checked_ceil_to_size` API girişi (`nscad/include/nscad/policy.hpp:197`) 1 çekirdek çağırana ve 2 doğrudan teste bağlıdır.
- `nscad::kernel::policy::checked_ceil_to_int64` API girişi (`nscad/include/nscad/policy.hpp:159`) 1 çekirdek çağırana ve 1 doğrudan teste bağlıdır.
- `nscad::kernel::policy::checked_floor_to_size` API girişi (`nscad/include/nscad/policy.hpp:186`) 2 çekirdek çağırana ve 2 doğrudan teste bağlıdır.
- `nscad::kernel::policy::checked_floor_to_int64` API girişi (`nscad/include/nscad/policy.hpp:148`) 1 çekirdek çağırana ve 1 doğrudan teste bağlıdır.
- `nscad::kernel::policy::is_zero` API girişi (`nscad/include/nscad/policy.hpp:123`) 82 çekirdek çağırana ve 0 doğrudan teste bağlıdır.
- Modül `policy::ANGLE_ABS` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:32`).
- Modül `policy::ANGLE_EPS` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:27`).
- Modül `policy::AREA_EPS` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:36`).
- Modül `policy::DENOM_EPS` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:37`).
- Modül `policy::DET_EPS` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:35`).
- Modül `policy::DIM_CHAIN_MERGE_DIST` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:50`).
- Modül `policy::GEOMETRIC_EPS` sabitini 4 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:26`).
- Modül `policy::INV_SQRT_2` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:41`).
- Modül `policy::MAX_CONSTRAINTS` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:104`).
- Modül `policy::MAX_COORDINATE` sabitini 2 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:17`).
- Modül `policy::MAX_DIM_PRECISION` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:22`).
- Modül `policy::MAX_DOCUMENT_BYTES` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:210`).
- Modül `policy::MAX_ENTITIES` sabitini 2 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:101`).
- Modül `policy::MAX_ENTITY_ID` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:224`).
- Modül `policy::MAX_HATCH_EDGE_TESTS` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:72`).
- Modül `policy::MAX_HATCH_SCANLINES_PER_PATTERN_LINE` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:59`).
- Modül `policy::MAX_HATCH_SEGMENTS` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:71`).
- Modül `policy::MAX_JSON_DEPTH` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:207`).
- Modül `policy::MAX_JSON_VALUES` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:215`).
- Modül `policy::MAX_SAFE_INTEGRAL` sabitini 6 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:143`).
- Modül `policy::MAX_SEMANTIC_BYTES` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:232`).
- Modül `policy::MAX_SEMANTIC_FIELDS` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:231`).
- Modül `policy::MAX_SEMANTIC_KEY_BYTES` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:228`).
- Modül `policy::MAX_SEMANTIC_LIST_ITEMS` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:230`).
- Modül `policy::MAX_SEMANTIC_TEXT_BYTES` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:229`).
- Modül `policy::MAX_SIMPLE_CHECK_VERTICES` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:116`).
- Modül `policy::MAX_SNAP_PAIR_TESTS` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:84`).
- Modül `policy::MAX_UNDO_BYTES` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:92`).
- Modül `policy::MIN_ARC_STEP_RAD` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:42`).
- Modül `policy::MIN_LEN_SQ` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:34`).
- Modül `policy::NORMALIZATION_EPS` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:38`).
- Modül `policy::PARALLEL_REL_TOL` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:33`).
- Modül `policy::TESSELLATION_CHORD_ERROR` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:45`).
- Modül `policy::TEXT_WIDTH_FACTOR` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:46`).
- Modül `policy::UNDERFLOW_EPS` sabitini 1 noktada kullanır (örn. `nscad/include/nscad/policy.hpp:39`).

## Doğrudan AST Test Kapsamı

- `nscad/tests/geometry/constraint_solver.cpp`
- `nscad/tests/geometry/geometry_primitives.cpp`
- `nscad/tests/persistence/hostile_characterization.cpp`
- `nscad/tests/test_r420_size_conversion.cpp`

## İlişkili Varlıklar ve Kavramlar

- **Kavramlar**: [architecture-overview](../concepts/architecture-overview.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Varlıklar**: *(varlık sayfaları eklendikçe bağlanır)*

<!-- AUTO-GENERATED:END -->

## Sentez

*(Henüz elle sentez notu eklenmedi.)*
