---
type: source
title: "Modül: snap (Object Snap Engine)"
description: "Nesne yakalama (`SnapEngine`), dik/polar/grid ve kesişim çift limiti. (2 dosya, 848 LOC)."
resource: "nscad/include/nscad/snap_engine.hpp"
tags: [module, snap, nscad]
authored_by: "build_index.py"
created: "2026-12-06"
updated: "2026-12-06"
source_commit: "8b747d5"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Modül Kaynak Kartı: `snap` — Object Snap Engine

Üst dizin: [Ana İndeks](../../index.md) | Envanter: [codebase-inventory.md](../index/codebase-inventory.md) | Çağrı Grafiği: [call-graph.md](../index/call-graph.md)

## Özet

Nesne yakalama (`SnapEngine`), dik/polar/grid ve kesişim çift limiti.

## Dosya & Sembol Envanteri

- **Toplam Dosya**: 2 (`include/`: 1, `src/`: 1), toplam **848** LOC (`nscad/include/nscad/snap_engine.hpp:1`).
- **Bağımlı Olduğu Modüller**: [database](mod-database.md), [edit](mod-edit.md), [geometry](mod-geometry.md), [internal](mod-internal.md), [math](mod-math.md), [policy](mod-policy.md)
- **Bu Modülü Kullanan Modüller**: *(yok)*

| Katman | Dosya | Satır | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/snap_engine.hpp` | 151 | `7122628247e4dd01ba10154b06fbbc7ada6ccd185ad454f29f8d906d35288216` |
| `src` | `nscad/src/snap/SnapEngine.cpp` | 697 | `beca797f7e243d0eecf1b11cfc7efbaf45f99e654fd48d9540547d0eb15e1295` |

## Ana İddialar

- `struct` `nscad::kernel::(anon)::NearCandidate` tipi bu modülde tanımlıdır (`nscad/src/snap/SnapEngine.cpp:181`).
- `class` `nscad::kernel::SnapEngine` tipi bu modülde tanımlıdır (`nscad/include/nscad/snap_engine.hpp:91`).
- `using` `nscad::kernel::SnapFlags` tipi bu modülde tanımlıdır (`nscad/include/nscad/snap_engine.hpp:29`).
- `enum` `nscad::kernel::SnapMode` tipi bu modülde tanımlıdır (`nscad/include/nscad/snap_engine.hpp:17`).
- `struct` `nscad::kernel::SnapResult` tipi bu modülde tanımlıdır (`nscad/include/nscad/snap_engine.hpp:68`).
- `nscad::kernel::SnapEngine::set_tolerance` API girişi (`nscad/include/nscad/snap_engine.hpp:107`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::SnapEngine::set_active_modes` API girişi (`nscad/include/nscad/snap_engine.hpp:103`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 1 doğrudan teste bağlıdır.
- `nscad::kernel::SnapEngine::SnapEngine` API girişi (`nscad/include/nscad/snap_engine.hpp:95`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 0 doğrudan teste bağlıdır.
- `nscad::kernel::snap_supports` API girişi (`nscad/include/nscad/snap_engine.hpp:42`) 1 doğrudan çağıran / 1 geçişli (doğrudan dahil) ve 1 doğrudan teste bağlıdır.
- `nscad::kernel::SnapEngine::active_modes` API girişi (`nscad/include/nscad/snap_engine.hpp:104`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 1 doğrudan teste bağlıdır.
- `nscad::kernel::SnapEngine::tolerance` API girişi (`nscad/include/nscad/snap_engine.hpp:110`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 1 doğrudan teste bağlıdır.
- `nscad::kernel::SnapEngine::supports` API girişi (`nscad/include/nscad/snap_engine.hpp:99`) 0 doğrudan çağıran / 0 geçişli (doğrudan dahil) ve 1 doğrudan teste bağlıdır.
- Modül `policy::ANGLE_EPS` sabitini 2 noktada kullanır (örn. `nscad/src/snap/SnapEngine.cpp:591`).
- Modül `policy::GEOMETRIC_EPS` sabitini 11 noktada kullanır (örn. `nscad/src/snap/SnapEngine.cpp:74`).
- Modül `policy::MAX_SNAP_PAIR_TESTS` sabitini 1 noktada kullanır (örn. `nscad/src/snap/SnapEngine.cpp:440`).
- Modül `policy::MIN_LEN_SQ` sabitini 1 noktada kullanır (örn. `nscad/src/snap/SnapEngine.cpp:92`).
- Deterministik `math::acos` 1 noktada çağrılır (örn. `nscad/src/snap/SnapEngine.cpp:668`).
- Deterministik `math::atan2` 10 noktada çağrılır (örn. `nscad/src/snap/SnapEngine.cpp:366`).
- Deterministik `math::sincos` 5 noktada çağrılır (örn. `nscad/src/snap/SnapEngine.cpp:338`).
- Exact/açı yardımcısı `reduce_large_angle` 4 noktada çağrılır (örn. `nscad/src/snap/SnapEngine.cpp:338`).

## Doğrudan AST Test Kapsamı

- `nscad/tests/geometry/bulge_arc_math.cpp`
- `nscad/tests/geometry/concave_ortho_placement_locks.cpp`
- `nscad/tests/geometry/grip_points_stretch.cpp`
- `nscad/tests/geometry/snap_engine.cpp`
- `nscad/tests/geometry/snap_intersection.cpp`
- `nscad/tests/geometry/snap_pair_cap.cpp`
- `nscad/tests/input_gate/transform_snap_errors.cpp`
- `nscad/tests/test_includes.cpp`
- `nscad/tests/test_math_migration_edit.cpp`

## İlişkili Varlıklar ve Kavramlar

- **Kavramlar**: [cad-editing-and-spatial](../concepts/cad-editing-and-spatial.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Varlıklar**: [Bounds2D](../entities/bounds2d.md), [CadDatabase](../entities/cad-database.md), [CadEntity](../entities/cad-entity.md), [EntityType](../entities/entity-type.md), [GripPoint](../entities/grip-point.md), [KernelError](../entities/kernel-error.md), [Point2D](../entities/point2d.md)

<!-- AUTO-GENERATED:END -->

## Sentez

*(Henüz elle sentez notu eklenmedi.)*
