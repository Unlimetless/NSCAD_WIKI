---
type: index
title: "Değişmezler ve Sözleşmeler Matrisi (Invariants & Contracts)"
description: "NSCAD çekirdeğinin kodda belgelenmiş matematiksel değişmezleri, ön/son koşulları, tolerans bağları ve sözleşme testleri."
resource: "nscad/include/nscad/policy.hpp"
tags: [invariants, contracts, math, tolerances, index]
authored_by: "setup"
created: "2026-12-07"
updated: "2026-12-13"
source_commit: "e84897a"
human_approved: false
---

# Değişmezler ve Sözleşmeler Matrisi (`invariants-and-contracts`)

Üst dizin: [Ana İndeks](../../index.md) | İlgili: [Tolerans Haritası](tolerance-map.md), [Matematik Çağrı Haritası](math-callsites.md), [Çağrı Grafiği](call-graph.md)

Bu tablo, çekirdek üzerinde bir değişiklik yapıldığında sessizce bozulmaması gereken **kodda belgelenmiş sayısal ve topolojik değişmezleri** ilgili sembol, kaynak satırı ve sözleşme testiyle eşler.

| Değişmez / Sözleşme | Kural ve Matematiksel Sınır | Zorlayan Sembol & Kaynak | İlişkili Test / Doğrulama |
|---|---|---|---|
| **Koordinat Zarfı (`MAX_COORDINATE`)** | Tüm sonlu koordinatlar `\|x\| <= 1e8`, `\|y\| <= 1e8` aralığında kalır; $10^8$ büyüklüğünde 1 ULP $= 2^{-26} < \text{GEOMETRIC\_EPS}$ (`1e-6`). | `policy::MAX_COORDINATE` (`nscad/include/nscad/policy.hpp:17`) | `nscad/tests/geometry/concave_ortho_real_scale_boolean.cpp`, `nscad/tests/geometry/concave_ortho_real_scale_offset.cpp` |
| **Asla Yanlış Sonuç Döndürmeme** | Kenar/tekil durumlarda kısmi veya hatalı geometri döndürülmez; boş poligon/liste veya `KernelError` döndürülür. | `polygon_boolean` (`nscad/include/nscad/polygon_boolean.hpp:82`), `offset_rings` (`nscad/include/nscad/offset_rings.hpp:70`) | `nscad/tests/geometry/boolean_regularized_contracts.cpp` |
| **Deterministik Trigonometri (`<= 1 ULP`)** | Tüm aşkın fonksiyonlar dahili `fdlibm` çekirdeğini kullanır; `sin`/`cos`/`sincos`/`tan` için `\|x\| <= 2^20`, dışı quiet NaN; saklanan büyük açılar `sincos_reduced` ile Payne-Hanek indirgemesinden geçer (`fmod` yok). | `nscad::kernel::math` (`nscad/include/nscad/math.hpp:11-84`), `detail::sincos_reduced` (`nscad/src/math/TrigSinCos.cpp:135`), `detail::reduce_large_angle` (`nscad/src/internal/angle_reduce.hpp:33`) | `nscad/tests/test_math_trig.cpp`, `nscad/tests/test_math_inverse.cpp`, `nscad/tests/test_determinism_audit.cpp` |
| **FMA Daraltması Kapalı** | Platformlar arası bit-özdeşlik için `-ffp-contract=off` (`/fp:precise`) ve `STDC FP_CONTRACT OFF` uygulanır. | `CMakeLists.txt` (`nscad/CMakeLists.txt:1048`), `TrigSinCos.cpp` (`nscad/src/math/TrigSinCos.cpp:1-5`) | `nscad/tests/test_determinism_corpus.cpp` |
| **Tam Yönelim & Kesişim (`exact_range_ok`)** | `orient_sign` ve `exact_proper_crossing` tüm sonlu koordinatların `<= MAX_COORDINATE` ve sıfır olmayanların `>= 2^-400` olduğu bölgede tamdır; `orient_sign` donusu yalnizca `-1`, `0`, `+1` (debug `exact_range_ok` assert). | `detail::exact::orient_sign` (`nscad/src/internal/exact_orient.hpp:71`), `exact_range_ok` (`nscad/src/internal/exact_orient.hpp:59`) | `nscad/tests/internal/exact_predicates.cpp`, `nscad/tests/tolerance/boolean_chain_distance.cpp` |
| **Tek Çakışma Predikatı (`PolygonBoolean`)** | Düğüm birleştirme mesafesi girdi köşelerinden en fazla `GEOMETRIC_EPS` sapar; iki düğüm birbirine `GEOMETRIC_EPS` içinde olamaz. | `polygon_boolean` (`nscad/src/boolean/PolygonBoolean.cpp:87-90`, `nscad/src/boolean/PolygonBoolean.cpp:1835`) | `nscad/tests/boolean/coincidence_predicate_contract.cpp`, `nscad/tests/boolean/eps_boundary_contract.cpp` |
| **`Region` Yönelim Konvansiyonu** | Dış sınır (`outer`) saat yönünün tersine (**CCW**), delikler (`holes`) saat yönünde (**CW**). | `Region` (`nscad/include/nscad/region.hpp:17`), `ensure_winding` (`nscad/include/nscad/region.hpp:54`) | `nscad/tests/geometry/region_basics.cpp` |
| **`offset_rings` Açıklık Garantisi** | Geçici boolean zinciri çıktısı `OffsetRingsCheck` ile doğrulanır; her halka kaynak kenarlardan `>= \|distance\| - GEOMETRIC_EPS` uzaktır ve içleri ayrık kalır. | `offset_rings` (`nscad/include/nscad/offset_rings.hpp:40-60`), `check_offset_rings` (`nscad/src/polygon/OffsetRingsCheck.cpp:339`) | `nscad/tests/geometry/offset_rings.cpp`, `nscad/tools/fuzz_polygon_invariant.cpp` |
| **Güvenli `float -> int` Dönüşümleri** | Ham float-to-int UB'sini önlemek için dönüşümler `MAX_SAFE_INTEGRAL` ($2^{53}$) ve `MAX_SIZE_FROM_DOUBLE` ile sınırlandırılır. | `checked_floor_to_int64` (`nscad/include/nscad/policy.hpp:148`), `checked_floor_to_size` (`nscad/include/nscad/policy.hpp:186`) | `nscad/tests/test_r420_size_conversion.cpp` |
| **Güçlü Mutasyon & Geri Alma Bütçesi** | `CadDatabase` mutasyonları hata durumunda belgeyi değiştirmez; `UndoStack` en fazla `MAX_DEPTH = 100` ve `MAX_UNDO_BYTES = 256 MiB` ile sınırlıdır. | `CadDatabase` (`nscad/include/nscad/database.hpp:39`), `UndoStack` (`nscad/include/nscad/undo_stack.hpp:30-48`) | `nscad/tests/atomicity/edit_all_or_nothing.cpp` |
| **Ölçekli Parametre Toleransı** | Segment parametresi $t \in [0, 1]$ fiziksel uzunlukla çarpılarak ($t \cdot L$) `GEOMETRIC_EPS` ile kıyaslanır; yaylarda `r=0` -> `+Inf`, gecersiz yaricap -> `quiet_NaN`, sonlu `r>0` icin `max(ANGLE_ABS, GEOMETRIC_EPS / r)`. | `detail::param_inside` (`nscad/src/internal/tolerance.hpp:18`), `detail::arc_angle_tol` (`nscad/src/internal/tolerance.hpp:48`) | `nscad/tests/internal/exact_predicates.cpp`, `nscad/tests/tolerance/concave_ortho_near_tolerance.cpp` |
| **Çift ID ve JSON Güvenliği** | `MAX_ENTITY_ID = 2^53 - 1`, `MAX_JSON_DEPTH = 128`, `MAX_DOCUMENT_BYTES = 256 MiB`, `MAX_JSON_VALUES = 4M`. | `policy::MAX_ENTITY_ID` (`nscad/include/nscad/policy.hpp:224`), `policy::MAX_JSON_DEPTH` (`nscad/include/nscad/policy.hpp:207`) | `nscad/tools/fuzz_json_mutation.cpp`, `nscad/tests/persistence/` |
