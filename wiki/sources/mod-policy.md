---
type: source
title: "Modül: policy (Policy & Kernel Umbrella)"
description: "Merkezi sayısal tolerans sözleşmesi (`policy.hpp`) ve `kernel.h` şemsiye başlığı. (2 dosya, 293 LOC)."
resource: "nscad/include/kernel.h"
tags: [module, policy, nscad]
authored_by: "build_index.py"
created: "2026-12-11"
updated: "2026-12-11"
source_commit: "c1d496b"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Modül Kaynak Kartı: `policy` — Policy & Kernel Umbrella

Üst dizin: [Ana İndeks](../../index.md) | Envanter: [codebase-inventory.md](../index/codebase-inventory.md) | Çağrı Grafiği: [call-graph.md](../index/call-graph.md)

## Özet

Merkezi sayısal tolerans sözleşmesi (`policy.hpp`) ve `kernel.h` şemsiye başlığı.

## Dosya & Sembol Envanteri

- **Toplam Dosya**: 2 (`include/`: 2, `src/`: 0), toplam **293** LOC (`nscad/include/kernel.h:1`).
- **Bağımlı Olduğu Modüller**: *(yok — yaprak modül)*
- **Bu Modülü Kullanan Modüller**: [block](mod-block.md), [boolean](mod-boolean.md), [constraint](mod-constraint.md), [database](mod-database.md), [dimension](mod-dimension.md), [edit](mod-edit.md), [format](mod-format.md), [geometry](mod-geometry.md), [hatch](mod-hatch.md), [internal](mod-internal.md), [polygon](mod-polygon.md), [selection](mod-selection.md), [snap](mod-snap.md), [text](mod-text.md), [undo](mod-undo.md)

| Katman | Dosya | Satır | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/kernel.h` | 46 | `ec02f02ed28405a0aa3d5fabf9798491de40caad714743a934e2fcf165800030` |
| `include` | `nscad/include/nscad/policy.hpp` | 247 | `423f8ca2ccbfe6013977a629a9449041f3e910692ca9fdd4f5479e39be17dd71` |

## Ana İddialar

- `nscad::kernel::policy::nearly_equal` API girişi (`nscad/include/nscad/policy.hpp:119`) 2 doğrudan çağıran / 12 geçişli (doğrudan dahil) ve 1 doğrudan teste bağlıdır.
- `nscad::kernel::policy::checked_stream_size` API girişi (`nscad/include/nscad/policy.hpp:236`) 1 doğrudan çağıran / 2 geçişli (doğrudan dahil) ve 1 doğrudan teste bağlıdır.
- `nscad::kernel::policy::checked_ceil_to_size` API girişi (`nscad/include/nscad/policy.hpp:197`) 1 doğrudan çağıran / 1 geçişli (doğrudan dahil) ve 2 doğrudan teste bağlıdır.
- `nscad::kernel::policy::checked_ceil_to_int64` API girişi (`nscad/include/nscad/policy.hpp:159`) 1 doğrudan çağıran / 1 geçişli (doğrudan dahil) ve 1 doğrudan teste bağlıdır.
- `nscad::kernel::policy::checked_floor_to_size` API girişi (`nscad/include/nscad/policy.hpp:186`) 1 doğrudan çağıran / 2 geçişli (doğrudan dahil) ve 2 doğrudan teste bağlıdır.
- `nscad::kernel::policy::checked_floor_to_int64` API girişi (`nscad/include/nscad/policy.hpp:148`) 1 doğrudan çağıran / 1 geçişli (doğrudan dahil) ve 1 doğrudan teste bağlıdır.
- `nscad::kernel::policy::is_zero` API girişi (`nscad/include/nscad/policy.hpp:123`) 14 doğrudan çağıran / 82 geçişli (doğrudan dahil) ve 1 doğrudan teste bağlıdır.
- Modül `policy::ANGLE_ABS` sabitini tanımlar (`nscad/include/nscad/policy.hpp:32`); çekirdek genelinde 1 doğrudan kullanım (örn. `nscad/src/internal/tolerance.hpp:44`) vardır.
- Modül `policy::ANGLE_EPS` sabitini tanımlar (`nscad/include/nscad/policy.hpp:27`); çekirdek genelinde 18 doğrudan kullanım (örn. `nscad/src/block/BlockMath.cpp:193`) ve 1 takma ad (örn. `nscad/include/nscad/geometry.hpp:30`) vardır.
- Modül `policy::AREA_EPS` sabitini tanımlar (`nscad/include/nscad/policy.hpp:36`); çekirdek genelinde 2 doğrudan kullanım (örn. `nscad/src/selection/SpatialIndex.cpp:141`) vardır.
- Modül `policy::DENOM_EPS` sabitini tanımlar (`nscad/include/nscad/policy.hpp:37`); çekirdek genelinde 2 doğrudan kullanım (örn. `nscad/src/polygon/PolygonSlice.cpp:78`) vardır.
- Modül `policy::DET_EPS` sabitini tanımlar (`nscad/include/nscad/policy.hpp:35`); çekirdek genelinde 2 doğrudan kullanım (örn. `nscad/include/nscad/transform2d.hpp:104`) vardır.
- Modül `policy::DIM_CHAIN_MERGE_DIST` sabitini tanımlar (`nscad/include/nscad/policy.hpp:50`); çekirdek genelinde 1 doğrudan kullanım (örn. `nscad/src/dimension/Dimension.cpp:771`) vardır.
- Modül `policy::GEOMETRIC_EPS` sabitini tanımlar (`nscad/include/nscad/policy.hpp:26`); çekirdek genelinde 162 doğrudan kullanım (örn. `nscad/include/nscad/hatch.hpp:160`) ve 1 takma ad (örn. `nscad/include/nscad/geometry.hpp:31`) vardır.
- Modül `policy::INV_SQRT_2` sabitini tanımlar (`nscad/include/nscad/policy.hpp:41`); çekirdek genelinde 3 doğrudan kullanım (örn. `nscad/src/dimension/Dimension.cpp:159`) vardır.
- Modül `policy::MAX_CONSTRAINTS` sabitini tanımlar (`nscad/include/nscad/policy.hpp:104`); çekirdek genelinde 2 doğrudan kullanım (örn. `nscad/src/constraint/Constraint.cpp:529`) vardır.
- Modül `policy::MAX_COORDINATE` sabitini tanımlar (`nscad/include/nscad/policy.hpp:17`); çekirdek genelinde 17 doğrudan kullanım (örn. `nscad/include/nscad/policy.hpp:32`) ve 1 takma ad (örn. `nscad/include/nscad/geometry.hpp:32`) vardır.
- Modül `policy::MAX_DIM_PRECISION` sabitini tanımlar (`nscad/include/nscad/policy.hpp:22`); çekirdek genelinde 3 doğrudan kullanım (örn. `nscad/src/database/DatabaseValidation.cpp:601`) vardır.
- Modül `policy::MAX_DOCUMENT_BYTES` sabitini tanımlar (`nscad/include/nscad/policy.hpp:210`); çekirdek genelinde 3 doğrudan kullanım (örn. `nscad/src/format/Persistence.cpp:381`) vardır.
- Modül `policy::MAX_ENTITIES` sabitini tanımlar (`nscad/include/nscad/policy.hpp:101`); çekirdek genelinde 2 doğrudan kullanım (örn. `nscad/include/nscad/database.hpp:896`) vardır.
- Modül `policy::MAX_ENTITY_ID` sabitini tanımlar (`nscad/include/nscad/policy.hpp:224`); çekirdek genelinde 15 doğrudan kullanım (örn. `nscad/src/block/Attribute.cpp:30`) vardır.
- Modül `policy::MAX_HATCH_EDGE_TESTS` sabitini tanımlar (`nscad/include/nscad/policy.hpp:72`); çekirdek genelinde 1 doğrudan kullanım (örn. `nscad/src/hatch/HatchEngine.cpp:313`) vardır.
- Modül `policy::MAX_HATCH_SCANLINES_PER_PATTERN_LINE` sabitini tanımlar (`nscad/include/nscad/policy.hpp:59`); çekirdek genelinde 2 doğrudan kullanım (örn. `nscad/src/hatch/HatchEngine.cpp:292`) vardır.
- Modül `policy::MAX_HATCH_SEGMENTS` sabitini tanımlar (`nscad/include/nscad/policy.hpp:71`); çekirdek genelinde 1 doğrudan kullanım (örn. `nscad/src/hatch/HatchEngine.cpp:359`) vardır.
- Modül `policy::MAX_JSON_DEPTH` sabitini tanımlar (`nscad/include/nscad/policy.hpp:207`); çekirdek genelinde 2 doğrudan kullanım (örn. `nscad/src/internal/json_dom.hpp:430`) vardır.
- Modül `policy::MAX_JSON_VALUES` sabitini tanımlar (`nscad/include/nscad/policy.hpp:215`); çekirdek genelinde 2 doğrudan kullanım (örn. `nscad/src/format/Persistence.cpp:1009`) vardır.
- Modül `policy::MAX_SAFE_INTEGRAL` sabitini tanımlar (`nscad/include/nscad/policy.hpp:143`); çekirdek genelinde 9 doğrudan kullanım (örn. `nscad/include/nscad/policy.hpp:151`) vardır.
- Modül `policy::MAX_SEMANTIC_BYTES` sabitini tanımlar (`nscad/include/nscad/policy.hpp:232`); çekirdek genelinde 8 doğrudan kullanım (örn. `nscad/src/internal/semantic_check.hpp:131`) vardır.
- Modül `policy::MAX_SEMANTIC_FIELDS` sabitini tanımlar (`nscad/include/nscad/policy.hpp:231`); çekirdek genelinde 2 doğrudan kullanım (örn. `nscad/src/internal/semantic_check.hpp:108`) vardır.
- Modül `policy::MAX_SEMANTIC_KEY_BYTES` sabitini tanımlar (`nscad/include/nscad/policy.hpp:228`); çekirdek genelinde 1 doğrudan kullanım (örn. `nscad/src/internal/semantic_check.hpp:18`) vardır.
- Modül `policy::MAX_SEMANTIC_LIST_ITEMS` sabitini tanımlar (`nscad/include/nscad/policy.hpp:230`); çekirdek genelinde 2 doğrudan kullanım (örn. `nscad/src/internal/semantic_check.hpp:112`) vardır.
- Modül `policy::MAX_SEMANTIC_TEXT_BYTES` sabitini tanımlar (`nscad/include/nscad/policy.hpp:229`); çekirdek genelinde 1 doğrudan kullanım (örn. `nscad/src/internal/semantic_check.hpp:33`) vardır.
- Modül `policy::MAX_SIMPLE_CHECK_VERTICES` sabitini tanımlar (`nscad/include/nscad/policy.hpp:116`); çekirdek genelinde 1 doğrudan kullanım (örn. `nscad/src/internal/refint.hpp:129`) vardır.
- Modül `policy::MAX_SNAP_PAIR_TESTS` sabitini tanımlar (`nscad/include/nscad/policy.hpp:84`); çekirdek genelinde 1 doğrudan kullanım (örn. `nscad/src/snap/SnapEngine.cpp:440`) vardır.
- Modül `policy::MAX_UNDO_BYTES` sabitini tanımlar (`nscad/include/nscad/policy.hpp:92`); çekirdek genelinde 1 doğrudan kullanım (örn. `nscad/include/nscad/undo_stack.hpp:36`) vardır.
- Modül `policy::MIN_ARC_STEP_RAD` sabitini tanımlar (`nscad/include/nscad/policy.hpp:42`); çekirdek genelinde 1 doğrudan kullanım (örn. `nscad/src/geometry/Geometry.cpp:521`) vardır.
- Modül `policy::MIN_LEN_SQ` sabitini tanımlar (`nscad/include/nscad/policy.hpp:34`); çekirdek genelinde 22 doğrudan kullanım (örn. `nscad/src/constraint/Constraint.cpp:127`) vardır.
- Modül `policy::NORMALIZATION_EPS` sabitini tanımlar (`nscad/include/nscad/policy.hpp:38`); çekirdek genelinde 1 doğrudan kullanım (örn. `nscad/src/geometry/Transform2D.cpp:77`) vardır.
- Modül `policy::PARALLEL_REL_TOL` sabitini tanımlar (`nscad/include/nscad/policy.hpp:33`); çekirdek genelinde 10 doğrudan kullanım (örn. `nscad/src/block/BlockMath.cpp:79`) ve 1 takma ad (örn. `nscad/src/geometry/Geometry.cpp:23`) vardır.
- Modül `policy::TESSELLATION_CHORD_ERROR` sabitini tanımlar (`nscad/include/nscad/policy.hpp:45`); çekirdek genelinde 2 doğrudan kullanım (örn. `nscad/include/nscad/geometry.hpp:510`) vardır.
- Modül `policy::TEXT_WIDTH_FACTOR` sabitini tanımlar (`nscad/include/nscad/policy.hpp:46`); çekirdek genelinde 5 doğrudan kullanım (örn. `nscad/src/dimension/Dimension.cpp:887`) vardır.
- Modül `policy::UNDERFLOW_EPS` sabitini tanımlar (`nscad/include/nscad/policy.hpp:39`); çekirdek genelinde 1 doğrudan kullanım (örn. `nscad/src/block/BlockMath.cpp:53`) vardır.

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

## Onaylı Denetimler

- `c1d496b` (tam denetim + çapraz sorgu): [internal.md](../../audits/mod-policy/c1d496b/internal.md) | [research.md](../../audits/mod-policy/c1d496b/research.md) | [reproduce.md](../../audits/mod-policy/c1d496b/reproduce.md) | [verify.md](../../audits/mod-policy/c1d496b/verify.md) | [verdict.md](../../audits/mod-policy/c1d496b/verdict.md)
- `8b747d5-2` (tam denetim + çapraz sorgu): [internal.md](../../audits/mod-policy/8b747d5-2/internal.md) | [research.md](../../audits/mod-policy/8b747d5-2/research.md) | [reproduce.md](../../audits/mod-policy/8b747d5-2/reproduce.md) | [verify.md](../../audits/mod-policy/8b747d5-2/verify.md) | [verdict.md](../../audits/mod-policy/8b747d5-2/verdict.md)
- `8b747d5` (ilk pilot): [internal.md](../../audits/mod-policy/8b747d5/internal.md) | [research.md](../../audits/mod-policy/8b747d5/research.md) | [reproduce.md](../../audits/mod-policy/8b747d5/reproduce.md)
