---
type: source
title: "Modül: hatch (Hatch Boundary & Pattern Engine)"
description: "Tarama sınır döngüleri ve tarama çizgisi (scanline) dolgu üretimi. (3 dosya, 719 LOC)."
resource: "nscad/include/nscad/hatch.hpp"
tags: [module, hatch, nscad]
authored_by: "build_index.py"
created: "2026-12-11"
updated: "2026-12-11"
source_commit: "c1d496b"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Modül Kaynak Kartı: `hatch` — Hatch Boundary & Pattern Engine

Üst dizin: [Ana İndeks](../../index.md) | Envanter: [codebase-inventory.md](../index/codebase-inventory.md) | Çağrı Grafiği: [call-graph.md](../index/call-graph.md)

## Özet

Tarama sınır döngüleri ve tarama çizgisi (scanline) dolgu üretimi.

## Dosya & Sembol Envanteri

- **Toplam Dosya**: 3 (`include/`: 1, `src/`: 2), toplam **719** LOC (`nscad/include/nscad/hatch.hpp:1`).
- **Bağımlı Olduğu Modüller**: [boolean](mod-boolean.md), [database](mod-database.md), [geometry](mod-geometry.md), [internal](mod-internal.md), [math](mod-math.md), [policy](mod-policy.md)
- **Bu Modülü Kullanan Modüller**: [database](mod-database.md)

| Katman | Dosya | Satır | SHA-256 |
|---|---|---|---|
| `include` | `nscad/include/nscad/hatch.hpp` | 164 | `b626fc0497fb34fd3c77b7512fdc3dd69ea021f252a95056d9caac4c25ab07f6` |
| `src` | `nscad/src/hatch/HatchEngine.cpp` | 411 | `b529a2e3e3dd46de5b353ca04061f106de872f4db75e47f8aad4840dbe8a1894` |
| `src` | `nscad/src/hatch/HatchLoops.cpp` | 144 | `94dbd81b56684662cd01669317f767b0263a606a00953623de44b55d5c2b69a3` |

## Ana İddialar

- `using` `nscad::kernel::HatchFlags` tipi bu modülde tanımlıdır (`nscad/include/nscad/hatch.hpp:26`).
- `struct` `nscad::kernel::HatchKernel` tipi bu modülde tanımlıdır (`nscad/include/nscad/hatch.hpp:57`).
- `struct` `nscad::kernel::HatchLine` tipi bu modülde tanımlıdır (`nscad/include/nscad/hatch.hpp:40`).
- `struct` `nscad::kernel::HatchPattern` tipi bu modülde tanımlıdır (`nscad/include/nscad/hatch.hpp:48`).
- `enum` `nscad::kernel::HatchPatternType` tipi bu modülde tanımlıdır (`nscad/include/nscad/hatch.hpp:33`).
- `struct` `nscad::kernel::HatchResult` tipi bu modülde tanımlıdır (`nscad/include/nscad/hatch.hpp:114`).
- `enum` `nscad::kernel::HatchRule` tipi bu modülde tanımlıdır (`nscad/include/nscad/hatch.hpp:20`).
- `struct` `nscad::kernel::HatchSegment` tipi bu modülde tanımlıdır (`nscad/include/nscad/hatch.hpp:108`).
- `class` `nscad::kernel::PatternTable` tipi bu modülde tanımlıdır (`nscad/include/nscad/hatch.hpp:93`).
- `nscad::kernel::HatchKernel::is_associative` API girişi (`nscad/include/nscad/hatch.hpp:84`) 4 doğrudan çağıran / 24 geçişli (doğrudan dahil) ve 8 doğrudan teste bağlıdır.
- `nscad::kernel::HatchKernel::is_solid` API girişi (`nscad/include/nscad/hatch.hpp:80`) 1 doğrudan çağıran / 1 geçişli (doğrudan dahil) ve 2 doğrudan teste bağlıdır.
- `nscad::kernel::PatternTable::instance` API girişi (`nscad/include/nscad/hatch.hpp:95`) 1 doğrudan çağıran / 48 geçişli (doğrudan dahil) ve 1 doğrudan teste bağlıdır.
- Modül `policy::GEOMETRIC_EPS` sabitini 10 noktada kullanır (örn. `nscad/include/nscad/hatch.hpp:160`).
- Modül `policy::MAX_HATCH_EDGE_TESTS` sabitini 1 noktada kullanır (örn. `nscad/src/hatch/HatchEngine.cpp:313`).
- Modül `policy::MAX_HATCH_SCANLINES_PER_PATTERN_LINE` sabitini 2 noktada kullanır (örn. `nscad/src/hatch/HatchEngine.cpp:292`).
- Modül `policy::MAX_HATCH_SEGMENTS` sabitini 1 noktada kullanır (örn. `nscad/src/hatch/HatchEngine.cpp:359`).
- Deterministik `math::sincos` 2 noktada çağrılır (örn. `nscad/src/hatch/HatchEngine.cpp:225`).

## Doğrudan AST Test Kapsamı

- `nscad/tests/geometry/concave_ortho_placement_locks.cpp`
- `nscad/tests/geometry/hatch.cpp`
- `nscad/tests/geometry/hatch_fill_rule.cpp`
- `nscad/tests/geometry/hatch_pattern_fill.cpp`
- `nscad/tests/geometry/hatch_solid_rule_loops.cpp`
- `nscad/tests/geometry/selection_set_transforms.cpp`
- `nscad/tests/hatch/pattern_table.cpp`
- `nscad/tests/input_gate/associative_hatch_loop_cap.cpp`
- `nscad/tests/input_gate/hatch_stored_loops.cpp`
- `nscad/tests/input_gate/operation_result_errors.cpp`
- `nscad/tests/performance/allocation_failure_policy.cpp`
- `nscad/tests/performance/hatch_output_cap.cpp`
- `nscad/tests/performance/hatch_scanline_cap.cpp`
- `nscad/tests/refint/copy_selection_hatch_ids.cpp`
- `nscad/tests/refint/edit.cpp`
- `nscad/tests/refint/format.cpp`
- `nscad/tests/refint/hatch_stretch_dissociates.cpp`
- `nscad/tests/refint/remove_selection.cpp`
- `nscad/tests/test_api_characterization.cpp`
- `nscad/tests/test_includes.cpp`
- *(+2 ek test; tam liste [test-coverage-map.md](../index/test-coverage-map.md) içinde)*

## İlişkili Varlıklar ve Kavramlar

- **Kavramlar**: [cad-editing-and-spatial](../concepts/cad-editing-and-spatial.md), [polygon-boolean-csg](../concepts/polygon-boolean-csg.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Varlıklar**: [Bounds2D](../entities/bounds2d.md), [CadEntity](../entities/cad-entity.md), [HatchKernel](../entities/hatch-kernel.md), [HatchRule](../entities/hatch-rule.md), [KernelError](../entities/kernel-error.md), [PatternTable](../entities/pattern-table.md), [Point2D](../entities/point2d.md), [Polygon2D](../entities/polygon2d.md), [Region](../entities/region.md)

<!-- AUTO-GENERATED:END -->

## Sentez

*(Henüz elle sentez notu eklenmedi.)*
