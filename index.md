---
okf_version: "0.3"
title: "NSCAD 2D CAD Kernel — LLM Wiki Ana İndeksi"
description: "NSCAD C++20 2B CAD geometrik çekirdeği için Google OKF uyumlu derlenmiş bilgi tabanı ve Clang AST kod indeksi."
---

# NSCAD 2D CAD Kernel — LLM Wiki Ana İndeksi

Bu kök katalog, **progressive disclosure** (*kademeli açılım*) ilkesine göre tüm teknik indeksleri, modül kaynak kartlarını, C++ varlıklarını ve kavram sayfalarını tek satırlık özetlerle listeler.

- **Genel Bakış & CI Referans Notu**: [overview.md](overview.md) — Wiki amacı, okuma sırası ve orijinal `v1.1.0` CI kalite kapısı özeti.
- **Şema & Kurallar**: [AGENTS.md](AGENTS.md) — Üç katmanlı mimari, Google OKF kimlik kartı ve `Ingest`/`Query`/`Lint` kuralları.
- **İşlem Günlüğü**: [log.md](log.md) — ISO 8601 (`## YYYY-MM-DD`) tarih başlıklarıyla tutulan değişiklik günlüğü.
- **Açık Sorular & Lint Raporu**: [open-questions.md](open-questions.md) — Cevapsız sorular ve deterministik linter çıktısı.
- **Mühendislik Dersleri**: [lessons.md](lessons.md) — Faz 5: `audits/` ve `actions/` içindeki doğrulanmış bulgulardan damıtılmış, değişmez kimlikli (`LES-<MODUL>-NNN`), saf ASCII İngilizce dersler (denetim/plan ajanları ve yapay zeka eğitimi için).
- **Sorgu Aracı**: `python3 scripts/query_index.py --impact <sembol>` (`wiki/_generated/codebase_index.json` üzerinden sıfır tokenla etki yarıçapı sorgusu).

---

## Teknik Kod İndeksleri (`wiki/index/`)

- [codebase-inventory.md](wiki/index/codebase-inventory.md) — `nscad/` dosya envanteri, satır sayıları, SHA-256 özetleri ve `compiled`/`disabled_by_option`/`uncompiled` durumları.
- [symbol-index.md](wiki/index/symbol-index.md) — Clang AST ile çıkarılmış tipler, policy sabitleri ve fonksiyon/metod bildirimleri.
- [dependency-graph.md](wiki/index/dependency-graph.md) — Modüller arası `#include` bağımlılık grafiği, fan-out tablosu ve başlık fan-in sıralaması.
- [call-graph.md](wiki/index/call-graph.md) — Clang AST tabanlı fonksiyon çağrı grafiği özeti ve en yüksek etki yarıçaplı çekirdek fonksiyonlar.
- [tolerance-map.md](wiki/index/tolerance-map.md) — 3 katmanlı tolerans haritası (`policy.hpp`, `internal/tolerance.hpp`, yerel sayısal eşikler).
- [math-callsites.md](wiki/index/math-callsites.md) — Deterministik `math::*`, `detail::exact::*`, `std::*` çağrıları ve kayan nokta risk noktaları.
- [invariants-and-contracts.md](wiki/index/invariants-and-contracts.md) — Kodda belgelenmiş matematiksel değişmezler, tolerans bağları ve sözleşme testleri matrisi.
- [test-coverage-map.md](wiki/index/test-coverage-map.md) — AST tabanlı `Public API -> Doğrudan Test & Fuzz` kapsam haritası.

---

## Çekirdek Kavramlar (`wiki/concepts/`)

- [architecture-overview.md](wiki/concepts/architecture-overview.md) — Saf 2B tasarım, sıfır harici bağımlılık, `-fno-exceptions/-fno-rtti`, 28 başlıklı DAG ve DoS korumaları.
- [tolerance-policy.md](wiki/concepts/tolerance-policy.md) — `policy.hpp` sabitleri (`MAX_COORDINATE=1e8`, `GEOMETRIC_EPS=1e-6`), ULP analizi ve ölçekli tolerans kuralları.
- [deterministic-math.md](wiki/concepts/deterministic-math.md) — `fdlibm` tabanlı `nscad::kernel::math`, `<= 1 ULP` sözleşmesi, `-ffp-contract=off` ve `reduce_large_angle`.
- [exact-predicates.md](wiki/concepts/exact-predicates.md) — Shewchuk uyarlamalı genişletme (`exact_orient`), `BigInt` (`exact_crossing`) ve `exact_range_ok` sınırı.
- [polygon-boolean-csg.md](wiki/concepts/polygon-boolean-csg.md) — Düzlemsel düzenleme tabanlı 2B CSG (`Union`, `Intersection`, `Difference`, `Xor`) ve `Region`.
- [polygon-offset-and-rings.md](wiki/concepts/polygon-offset-and-rings.md) — Tek halka mitered `offset()`, çoklu halka geçici boolean `offset_rings()` ve `OffsetRingsCheck`.
- [constraint-solver.md](wiki/concepts/constraint-solver.md) — Kapalı form 2B geometrik kısıt çözücü (`ConstraintSolver`) ve atomik güncelleme sözleşmesi.
- [cad-editing-and-spatial.md](wiki/concepts/cad-editing-and-spatial.md) — Trim/Fillet/Grip, `HatchEngine` ve `SnapEngine` sınırları, R-Tree `SpatialIndex` ve `UndoStack`.

---

## Çoklu Modül Varlıkları (`wiki/entities/`)

<!-- AUTO-ENTITIES:START -->
- [point2d.md](wiki/entities/point2d.md) — `Point2D` (`struct`): 15 modülde referanslanır (`nscad/include/nscad/geometry.hpp:293`).
- [kernel-error.md](wiki/entities/kernel-error.md) — `KernelError` (`enum`): 14 modülde referanslanır (`nscad/include/nscad/geometry.hpp:58`).
- [cad-entity.md](wiki/entities/cad-entity.md) — `CadEntity` (`struct`): 13 modülde referanslanır (`nscad/include/nscad/entities.hpp:175`).
- [entity-type.md](wiki/entities/entity-type.md) — `EntityType` (`enum`): 11 modülde referanslanır (`nscad/include/nscad/entities.hpp:28`).
- [cad-database.md](wiki/entities/cad-database.md) — `CadDatabase` (`class`): 10 modülde referanslanır (`nscad/include/nscad/database.hpp:77`).
- [polygon2d.md](wiki/entities/polygon2d.md) — `Polygon2D` (`class`): 10 modülde referanslanır (`nscad/include/nscad/geometry.hpp:539`).
- [region.md](wiki/entities/region.md) — `Region` (`struct`): 10 modülde referanslanır (`nscad/include/nscad/region.hpp:17`).
- [dim-style.md](wiki/entities/dim-style.md) — `DimStyle` (`struct`): 9 modülde referanslanır (`nscad/include/nscad/dimensions.hpp:19`).
- [cad-block.md](wiki/entities/cad-block.md) — `CadBlock` (`struct`): 8 modülde referanslanır (`nscad/include/nscad/entities.hpp:495`).
- [hatch-kernel.md](wiki/entities/hatch-kernel.md) — `HatchKernel` (`struct`): 8 modülde referanslanır (`nscad/include/nscad/hatch.hpp:57`).
- [bounds2d.md](wiki/entities/bounds2d.md) — `Bounds2D` (`struct`): 7 modülde referanslanır (`nscad/include/nscad/geometry.hpp:363`).
- [cad-layer.md](wiki/entities/cad-layer.md) — `CadLayer` (`struct`): 7 modülde referanslanır (`nscad/include/nscad/entities.hpp:85`).
- [cad-linetype.md](wiki/entities/cad-linetype.md) — `CadLinetype` (`struct`): 7 modülde referanslanır (`nscad/include/nscad/styles.hpp:14`).
- [cad-text-style.md](wiki/entities/cad-text-style.md) — `CadTextStyle` (`struct`): 7 modülde referanslanır (`nscad/include/nscad/styles.hpp:22`).
- [constraint.md](wiki/entities/constraint.md) — `Constraint` (`struct`): 7 modülde referanslanır (`nscad/include/nscad/constraint.hpp:46`).
- [dimension-type.md](wiki/entities/dimension-type.md) — `DimensionType` (`enum`): 7 modülde referanslanır (`nscad/include/nscad/entities.hpp:62`).
- [delta-op.md](wiki/entities/delta-op.md) — `DeltaOp` (`enum`): 6 modülde referanslanır (`nscad/include/nscad/transaction.hpp:22`).
- [inverse-delta.md](wiki/entities/inverse-delta.md) — `InverseDelta` (`struct`): 6 modülde referanslanır (`nscad/include/nscad/transaction.hpp:38`).
- [ordinate-axis.md](wiki/entities/ordinate-axis.md) — `OrdinateAxis` (`enum`): 6 modülde referanslanır (`nscad/include/nscad/entities.hpp:71`).
- [semantic-field.md](wiki/entities/semantic-field.md) — `SemanticField` (`struct`): 6 modülde referanslanır (`nscad/include/nscad/semantic.hpp:29`).
- [text-halign.md](wiki/entities/text-halign.md) — `TextHAlign` (`enum`): 6 modülde referanslanır (`nscad/include/nscad/geometry.hpp:278`).
- [text-valign.md](wiki/entities/text-valign.md) — `TextVAlign` (`enum`): 6 modülde referanslanır (`nscad/include/nscad/geometry.hpp:284`).
- [attribute-value.md](wiki/entities/attribute-value.md) — `AttributeValue` (`struct`): 4 modülde referanslanır (`nscad/include/nscad/attribute.hpp:49`).
- [block-name-less.md](wiki/entities/block-name-less.md) — `BlockNameLess` (`struct`): 4 modülde referanslanır (`nscad/include/nscad/entities.hpp:555`).
- [constraint-solver.md](wiki/entities/constraint-solver.md) — `ConstraintSolver` (`class`): 4 modülde referanslanır (`nscad/include/nscad/constraint.hpp:61`).
- [selection-set.md](wiki/entities/selection-set.md) — `SelectionSet` (`class`): 4 modülde referanslanır (`nscad/include/nscad/selection.hpp:24`).
- [transaction-guard.md](wiki/entities/transaction-guard.md) — `TransactionGuard` (`class`): 4 modülde referanslanır (`nscad/include/nscad/transaction.hpp:97`).
- [attribute-def.md](wiki/entities/attribute-def.md) — `AttributeDef` (`struct`): 3 modülde referanslanır (`nscad/include/nscad/attribute.hpp:29`).
- [bulge-arc.md](wiki/entities/bulge-arc.md) — `BulgeArc` (`struct`): 3 modülde referanslanır (`nscad/include/nscad/geometry.hpp:397`).
- [grip-point.md](wiki/entities/grip-point.md) — `GripPoint` (`struct`): 3 modülde referanslanır (`nscad/include/nscad/grip.hpp:42`).
- [hatch-rule.md](wiki/entities/hatch-rule.md) — `HatchRule` (`enum`): 3 modülde referanslanır (`nscad/include/nscad/hatch.hpp:20`).
- [transform2d.md](wiki/entities/transform2d.md) — `Transform2D` (`class`): 3 modülde referanslanır (`nscad/include/nscad/transform2d.hpp:27`).
- [bulge-kind.md](wiki/entities/bulge-kind.md) — `BulgeKind` (`enum`): 2 modülde referanslanır (`nscad/include/nscad/geometry.hpp:412`).
- [constraint-kind.md](wiki/entities/constraint-kind.md) — `ConstraintKind` (`enum`): 2 modülde referanslanır (`nscad/include/nscad/constraint.hpp:17`).
- [dimension-geometry.md](wiki/entities/dimension-geometry.md) — `DimensionGeometry` (`struct`): 2 modülde referanslanır (`nscad/include/nscad/dimensions.hpp:44`).
- [pattern-table.md](wiki/entities/pattern-table.md) — `PatternTable` (`class`): 2 modülde referanslanır (`nscad/include/nscad/hatch.hpp:93`).
- [poly-bool-result.md](wiki/entities/poly-bool-result.md) — `PolyBoolResult` (`struct`): 2 modülde referanslanır (`nscad/include/nscad/polygon_boolean.hpp:26`).
- [polygon-bool-op.md](wiki/entities/polygon-bool-op.md) — `PolygonBoolOp` (`enum`): 2 modülde referanslanır (`nscad/include/nscad/polygon_boolean.hpp:13`).
- [resolve-budget.md](wiki/entities/resolve-budget.md) — `ResolveBudget` (`struct`): 2 modülde referanslanır (`nscad/include/nscad/geometry.hpp:44`).
- [semantic-kind.md](wiki/entities/semantic-kind.md) — `SemanticKind` (`enum`): 2 modülde referanslanır (`nscad/include/nscad/semantic.hpp:12`).
- [semantic-value.md](wiki/entities/semantic-value.md) — `SemanticValue` (`struct`): 2 modülde referanslanır (`nscad/include/nscad/semantic.hpp:20`).
- [spatial-index.md](wiki/entities/spatial-index.md) — `SpatialIndex` (`class`): 2 modülde referanslanır (`nscad/include/nscad/spatial_index.hpp:16`).
- [undo-stack.md](wiki/entities/undo-stack.md) — `UndoStack` (`class`): 2 modülde referanslanır (`nscad/include/nscad/undo_stack.hpp:28`).
<!-- AUTO-ENTITIES:END -->

---

## Modül Kaynak Kartları (`wiki/sources/mod-*.md`)

- [mod-policy.md](wiki/sources/mod-policy.md) — Merkezi sayısal sözleşme (`policy.hpp`) ve `kernel.h` şemsiye başlığı.
- [mod-math.md](wiki/sources/mod-math.md) — Deterministik trigonometri, ters trigonometri ve `hypot` (`fdlibm`).
- [mod-geometry.md](wiki/sources/mod-geometry.md) — `Point2D`, `Bounds2D`, `Geometry`, `Polygon2D`, `KernelError` ve `Transform2D`.
- [mod-polygon.md](wiki/sources/mod-polygon.md) — `Region`, `PolygonOffset`, `OffsetRings`, `OffsetRingsCheck`, `PolygonSlice`, `PolygonValidate`, `Simplify`.
- [mod-boolean.md](wiki/sources/mod-boolean.md) — Analitik 2B CSG (`PolygonBoolean.cpp`).
- [mod-edit.md](wiki/sources/mod-edit.md) — `EditTrim`, `EditOffset`, `EditFillet` ve `Grip`.
- [mod-constraint.md](wiki/sources/mod-constraint.md) — Kapalı form 2B `ConstraintSolver`.
- [mod-hatch.md](wiki/sources/mod-hatch.md) — `HatchEngine` ve `HatchLoops`.
- [mod-snap.md](wiki/sources/mod-snap.md) — `SnapEngine` (OSNAP, kesişim çift limiti, teğet/dik).
- [mod-selection.md](wiki/sources/mod-selection.md) — `SelectionSet` ve R-Tree `SpatialIndex`.
- [mod-dimension.md](wiki/sources/mod-dimension.md) — Hizalı, yarıçap, çap, açısal ve ordinat ölçülendirme.
- [mod-block.md](wiki/sources/mod-block.md) — Blok tanımları, çözümleme (`BlockResolve`), dönüşüm (`BlockMath`) ve `Attribute`.
- [mod-text.md](wiki/sources/mod-text.md) — `Leader` ve `MText` yerleşimi.
- [mod-database.md](wiki/sources/mod-database.md) — `CadDatabase` CRUD, katmanlar, çizim sırası, doğrulama, sınırlar ve semantik alanlar.
- [mod-tables.md](wiki/sources/mod-tables.md) — Çizgi tipi, metin ve ölçülendirme stil tabloları.
- [mod-undo.md](wiki/sources/mod-undo.md) — Ters-delta `Transaction` ve sınırlı `UndoStack`.
- [mod-format.md](wiki/sources/mod-format.md) — `.nscad` akışlı JSON kalıcılık ve şema doğrulama.
- [mod-internal.md](wiki/sources/mod-internal.md) — `exact_orient`, `exact_crossing`, `tolerance`, `angle_reduce`, `json_dom` ve `refint` iç başlıkları.

---

## Ham Kaynaklar & Sentez Notları

- [raw/README.md](raw/README.md) — Değiştirilmez dış makale, not ve ek katmanı (Katman 1).
- [wiki/notes/README.md](wiki/notes/README.md) — Çoklu sayfa sorgu sentezlerinin kaydedileceği klasör.
