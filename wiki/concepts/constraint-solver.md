---
type: concept
title: "Kapalı Form 2B Geometrik Kısıt Çözücü"
description: "Coincident, Horizontal, Vertical, Parallel, Perpendicular ve FixedDistance kısıtlarını atomik çözen ConstraintSolver."
resource: "nscad/include/nscad/constraint.hpp"
tags: [concept, constraint, solver, geometry]
authored_by: "setup"
created: "2026-12-07"
updated: "2026-12-07"
source_commit: "8b747d5"
human_approved: false
---

# Kapalı Form 2B Geometrik Kısıt Çözücü

Üst dizin: [Ana İndeks](../../index.md) | Modül: [mod-constraint](../sources/mod-constraint.md), [mod-database](../sources/mod-database.md)

## Özet

`ConstraintSolver`, iteratif sayısal optimizasyon yerine 6 geometrik kısıt türünü (`Coincident`, `Horizontal`, `Vertical`, `Parallel`, `Perpendicular`, `FixedDistance`) kapalı formda (closed-form) çözer (`nscad/include/nscad/constraint.hpp:17-24`).

## Ana İddialar

- `ConstraintSolver` içinde veritabanı işaretçisi tutulmaz; hedef `CadDatabase` yalnızca `solve(CadDatabase& db)` çağrısında verilir (`nscad/include/nscad/constraint.hpp:63-65`, `nscad/include/nscad/constraint.hpp:92`).
- `ConstraintSolver::add` negatif/sonlu olmayan mesafeyi, sonlu olmayan çapa/hedef noktasını veya bilinmeyen kısıt türünü reddeder (`nscad/include/nscad/constraint.hpp:67-71`).
- `solve(db)` tüm mutasyonları `CadDatabase::update_entity` üzerinden uygular ve hata durumunda belge ile kısıtları tamamen değişmeden bırakır (`nscad/include/nscad/constraint.hpp:88-92`).
- Kısıt sayısı `policy::MAX_CONSTRAINTS = policy::MAX_ENTITIES` ($10^6$) sınırına tabidir (`nscad/include/nscad/policy.hpp:104`).

## İlişkili Modüller ve Varlıklar

- Modüller: [mod-constraint](../sources/mod-constraint.md), [mod-database](../sources/mod-database.md)
- Varlıklar: [cad-database.md](../entities/cad-database.md), [cad-entity.md](../entities/cad-entity.md), [point2d.md](../entities/point2d.md)

## Sentez

- `Constraint::target_point` alanının `std::optional<Point2D>` olması, dünya orijini `{0, 0}` hedefinin "hedef belirtilmemiş" durumundan ayırt edilmesini sağlar (`nscad/include/nscad/constraint.hpp:52-55`).
