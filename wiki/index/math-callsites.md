---
type: index
title: "Matematik, Exact Predicate ve Kayan Nokta Risk Haritası"
description: "Deterministik math::*, detail::exact::*, std:: sızıntıları ve float->int dönüşüm risk noktaları."
resource: "nscad/include/nscad/math.hpp"
tags: [index, math, determinism, exact-predicates]
authored_by: "build_index.py"
created: "2026-12-11"
updated: "2026-12-11"
source_commit: "c1d496b"
human_approved: false
---

# Matematik, Exact Predicate ve Kayan Nokta Risk Haritası

Üst dizin: [Ana İndeks](../../index.md) | Kavramlar: [deterministic-math](../concepts/deterministic-math.md), [exact-predicates](../concepts/exact-predicates.md)

## 1. `src/math/` Dışındaki `std::` Trigonometrik / `hypot` Çağrıları

> [!tip] Temiz: `src/math/` dışında doğrudan `std::sin/cos/tan/atan/atan2/asin/acos/hypot` çağrısı yok.


## 2. `reduce_large_angle` İle Korunmayan `math::sin/cos/sincos/tan` Çağrıları

- `nscad/src/dimension/Dimension.cpp:342` ([dimension](../sources/mod-dimension.md)) — `math::sincos`: `math::sincos(a1, sin_a1, cos_a1);`
- `nscad/src/dimension/Dimension.cpp:345` ([dimension](../sources/mod-dimension.md)) — `math::sincos`: `math::sincos(a2, sin_a2, cos_a2);`
- `nscad/src/dimension/Dimension.cpp:361` ([dimension](../sources/mod-dimension.md)) — `math::sincos`: `math::sincos(mid_ang, sin_mid, cos_mid);`
- `nscad/src/edit/EditFillet.cpp:76` ([edit](../sources/mod-edit.md)) — `math::tan`: `const double tlen = radius / math::tan(phi * 0.5);`
- `nscad/src/edit/EditFillet.cpp:83` ([edit](../sources/mod-edit.md)) — `math::sin`: `out_center = corner + (sum / sum.length()) * (radius / math::sin(phi * 0.5));`
- `nscad/src/edit/EditFillet.cpp:129` ([edit](../sources/mod-edit.md)) — `math::tan`: `const Point2D u = (pa - corner) / radius * math::tan(phi * 0.5);`
- `nscad/src/edit/EditFillet.cpp:130` ([edit](../sources/mod-edit.md)) — `math::tan`: `const Point2D v = (pb - corner) / radius * math::tan(phi * 0.5);`
- `nscad/src/edit/EditTrim.cpp:567` ([edit](../sources/mod-edit.md)) — `math::sincos`: `math::sincos(ang_c, sin_c, cos_c);`
- `nscad/src/edit/EditTrim.cpp:633` ([edit](../sources/mod-edit.md)) — `math::tan`: `return math::tan((f1 - f0) * e.shape.sweep * 0.25);`
- `nscad/src/geometry/Entity.cpp:92` ([geometry](../sources/mod-geometry.md)) — `math::sincos`: `math::sincos(c, sin_c, cos_c);`
- `nscad/src/geometry/Entity.cpp:189` ([geometry](../sources/mod-geometry.md)) — `math::sincos`: `math::sincos(phi, ss, cc);`
- `nscad/src/geometry/Entity.cpp:236` ([geometry](../sources/mod-geometry.md)) — `math::sincos`: `math::sincos(c, sin_c, cos_c);`
- `nscad/src/geometry/Geometry.cpp:42` ([geometry](../sources/mod-geometry.md)) — `math::sin`: `const double h = math::sin(0.5 * phi);`
- `nscad/src/geometry/Geometry.cpp:43` ([geometry](../sources/mod-geometry.md)) — `math::sin`: `return mid + t * (r * math::sin(phi)) + n * (s - 2.0 * r * h * h);`
- `nscad/src/geometry/Geometry.cpp:405` ([geometry](../sources/mod-geometry.md)) — `math::sin`: `double t_minus_sin = t - math::sin(t);`
- `nscad/src/hatch/HatchEngine.cpp:225` ([hatch](../sources/mod-hatch.md)) — `math::sincos`: `math::sincos(-eff_angle, sin_neg, cos_neg);`
- `nscad/src/hatch/HatchEngine.cpp:301` ([hatch](../sources/mod-hatch.md)) — `math::sincos`: `math::sincos(eff_angle, sin_back, cos_back);`
- `nscad/src/selection/Selection.cpp:428` ([selection](../sources/mod-selection.md)) — `math::sincos`: `math::sincos(theta, sin_theta, cos_theta);`
- `nscad/src/snap/SnapEngine.cpp:624` ([snap](../sources/mod-snap.md)) — `math::sincos`: `math::sincos(snapped, s, c);`

## 3. `[-1, 1]` Tanım Kümesine Duyarlı `math::acos` / `math::asin` Çağrıları

- `nscad/src/edit/EditFillet.cpp:71` ([edit](../sources/mod-edit.md)) — `math::acos`: `const double phi = math::acos(dot);`
- `nscad/src/geometry/Geometry.cpp:518` ([geometry](../sources/mod-geometry.md)) — `math::acos`: `dtheta = 2.0 * math::acos(cos_half);`
- `nscad/src/snap/SnapEngine.cpp:668` ([snap](../sources/mod-snap.md)) — `math::acos`: `const double alpha = math::acos(entity.radius() / d);`

## 4. `policy::checked_*` Dışı Ham Tam Sayı `static_cast` Noktaları

- `nscad/include/nscad/entities.hpp:191` ([database](../sources/mod-database.md)): `static_assert(static_cast<std::size_t>(EntityType::Line) == 0);`
- `nscad/include/nscad/entities.hpp:192` ([database](../sources/mod-database.md)): `static_assert(static_cast<std::size_t>(EntityType::Polyline) == 1);`
- `nscad/include/nscad/entities.hpp:193` ([database](../sources/mod-database.md)): `static_assert(static_cast<std::size_t>(EntityType::Arc) == 2);`
- `nscad/include/nscad/entities.hpp:194` ([database](../sources/mod-database.md)): `static_assert(static_cast<std::size_t>(EntityType::Circle) == 3);`
- `nscad/include/nscad/entities.hpp:195` ([database](../sources/mod-database.md)): `static_assert(static_cast<std::size_t>(EntityType::Text) == 4);`
- `nscad/include/nscad/entities.hpp:196` ([database](../sources/mod-database.md)): `static_assert(static_cast<std::size_t>(EntityType::Dimension) == 5);`
- `nscad/include/nscad/entities.hpp:197` ([database](../sources/mod-database.md)): `static_assert(static_cast<std::size_t>(EntityType::Ellipse) == 6);`
- `nscad/include/nscad/entities.hpp:198` ([database](../sources/mod-database.md)): `static_assert(static_cast<std::size_t>(EntityType::Insert) == 7);`
- `nscad/include/nscad/entities.hpp:199` ([database](../sources/mod-database.md)): `static_assert(static_cast<std::size_t>(EntityType::Hatch) == 8);`
- `nscad/include/nscad/entities.hpp:200` ([database](../sources/mod-database.md)): `static_assert(static_cast<std::size_t>(EntityType::Leader) == 9);`
- `nscad/include/nscad/entities.hpp:201` ([database](../sources/mod-database.md)): `static_assert(static_cast<std::size_t>(EntityType::MText) == 10);`
- `nscad/src/boolean/PolygonBoolean.cpp:613` ([boolean](../sources/mod-boolean.md)): `const std::size_t k = order[static_cast<std::size_t>(it - xs.begin())];`
- `nscad/src/boolean/PolygonBoolean.cpp:718` ([boolean](../sources/mod-boolean.md)): `consider(vertex_order[static_cast<std::size_t>(it - vertex_xs.begin())]);`
- `nscad/src/boolean/PolygonBoolean.cpp:1070` ([boolean](../sources/mod-boolean.md)): `return (static_cast<std::uint64_t>(lo) << 32U) | static_cast<std::uint64_t>(hi);`
- `nscad/src/boolean/PolygonBoolean.cpp:1180` ([boolean](../sources/mod-boolean.md)): `const std::size_t b = static_cast<std::size_t>(f);`
- `nscad/src/database/DatabaseLayers.cpp:51` ([database](../sources/mod-database.md)): `const std::size_t index = static_cast<std::size_t>(slot - layers_.begin());`
- `nscad/src/dimension/Dimension.cpp:93` ([dimension](../sources/mod-dimension.md)): `const int prec = static_cast<int>(precision > policy::MAX_DIM_PRECISION ? policy::MAX_DIM_PRECISION : precision);`
- `nscad/src/format/AttributePersistence.cpp:59` ([format](../sources/mod-format.md)): `.append(std::to_string(static_cast<int>(def.text_halign)));`
- `nscad/src/format/AttributePersistence.cpp:61` ([format](../sources/mod-format.md)): `.append(std::to_string(static_cast<int>(def.text_valign)));`
- `nscad/src/format/Persistence.cpp:48` ([format](../sources/mod-format.md)): `if (static_cast<std::uint64_t>(json.size()) > max_bytes) {`
- `nscad/src/format/Persistence.cpp:170` ([format](../sources/mod-format.md)): `out.append("      \"precision\": ").append(std::to_string(static_cast<int>(ds.precision))).append(",\n");`
- `nscad/src/format/Persistence.cpp:381` ([format](../sources/mod-format.md)): `if (static_cast<std::uint64_t>(json.size()) > policy::MAX_DOCUMENT_BYTES) {`
- `nscad/src/format/Persistence.cpp:1083` ([format](../sources/mod-format.md)): `if (!in || static_cast<std::size_t>(in.gcount()) != size) {`
- `nscad/src/format/PersistenceEntity.cpp:90` ([format](../sources/mod-format.md)): `int halign_to_int(TextHAlign h) noexcept { return static_cast<int>(h); }`
- `nscad/src/format/PersistenceEntity.cpp:91` ([format](../sources/mod-format.md)): `int valign_to_int(TextVAlign v) noexcept { return static_cast<int>(v); }`
- `nscad/src/format/PersistenceEntity.cpp:243` ([format](../sources/mod-format.md)): `out.append(",\n").append(in2).append("\"dim_type\": ").append(std::to_string(static_cast<int>(ent.dim_type())));`
- `nscad/src/format/PersistenceEntity.cpp:245` ([format](../sources/mod-format.md)): `out.append(",\n").append(in2).append("\"ordinate_axis\": ").append(std::to_string(static_cast<int>(ent.ordinate_axis())));`
- `nscad/src/format/PersistenceEntity.cpp:249` ([format](../sources/mod-format.md)): `out.append(",\n").append(in2).append("\"precision\": ").append(std::to_string(static_cast<int>(ent.dim_precision())));`
- `nscad/src/format/PersistenceEntity.cpp:312` ([format](../sources/mod-format.md)): `out.append(",\n").append(in2).append("\"rule\": ").append(std::to_string(static_cast<int>(ent.hatch().rule)));`
- `nscad/src/internal/exact_crossing.hpp:65` ([internal](../sources/mod-internal.md)): `carry += static_cast<std::uint64_t>(a.limbs[i]) + bv;`
- `nscad/src/internal/exact_crossing.hpp:78` ([internal](../sources/mod-internal.md)): `const std::int64_t bv = i < b.limbs.size() ? static_cast<std::int64_t>(b.limbs[i]) : 0;`
- `nscad/src/internal/exact_crossing.hpp:79` ([internal](../sources/mod-internal.md)): `std::int64_t v = static_cast<std::int64_t>(a.limbs[i]) - bv - borrow;`
- `nscad/src/internal/exact_crossing.hpp:81` ([internal](../sources/mod-internal.md)): `v += static_cast<std::int64_t>(0x100000000LL);`
- `nscad/src/internal/exact_crossing.hpp:118` ([internal](../sources/mod-internal.md)): `a.limbs.insert(a.limbs.begin(), static_cast<std::size_t>(words), 0u);`
- `nscad/src/internal/exact_crossing.hpp:154` ([internal](../sources/mod-internal.md)): `return static_cast<int>(last) * 32 + b;`
- `nscad/src/internal/exact_crossing.hpp:169` ([internal](../sources/mod-internal.md)): `const auto bits = static_cast<std::int64_t>(std::ldexp(frac, 53));`
- `nscad/src/internal/exact_crossing.hpp:171` ([internal](../sources/mod-internal.md)): `bits < 0 ? static_cast<std::uint64_t>(-bits) : static_cast<std::uint64_t>(bits);`
- `nscad/src/internal/exact_crossing.hpp:190` ([internal](../sources/mod-internal.md)): `static_cast<std::uint64_t>(a.mag.limbs[i]) * b.mag.limbs[j];`
- `nscad/src/internal/json_dom.hpp:68` ([internal](../sources/mod-internal.md)): `const int64_t exact = static_cast<int64_t>(d);`
- `nscad/src/internal/json_dom.hpp:138` ([internal](../sources/mod-internal.md)): `const int drop = static_cast<int>(-scale);`
- `nscad/src/internal/json_dom.hpp:148` ([internal](../sources/mod-internal.md)): `const int extra = scale < 0 ? 0 : static_cast<int>(scale);`
- `nscad/src/internal/json_dom.hpp:161` ([internal](../sources/mod-internal.md)): `const int canon_n = static_cast<int>(written.ptr - canon);`
- `nscad/src/internal/json_dom.hpp:176` ([internal](../sources/mod-internal.md)): `out = static_cast<int64_t>(d);`
- `nscad/src/internal/json_dom.hpp:185` ([internal](../sources/mod-internal.md)): `out = static_cast<uint64_t>(d);`
- `nscad/src/internal/json_dom.hpp:633` ([internal](../sources/mod-internal.md)): `const std::size_t int_digits = static_cast<std::size_t>(p - int_begin);`
- `nscad/src/internal/json_dom.hpp:641` ([internal](../sources/mod-internal.md)): `frac_digits = static_cast<std::size_t>(p - frac_begin);`
- `nscad/src/internal/json_dom.hpp:792` ([internal](../sources/mod-internal.md)): `const std::string_view sv(buf, static_cast<std::size_t>(res.ptr - buf));`
- `nscad/src/internal/polygon_boolean_internal.hpp:149` ([internal](../sources/mod-internal.md)): `ia = static_cast<int>(i);`
- `nscad/src/internal/polygon_boolean_internal.hpp:150` ([internal](../sources/mod-internal.md)): `ib = static_cast<int>(j);`
- `nscad/src/internal/polygon_boolean_internal.hpp:164` ([internal](../sources/mod-internal.md)): `const auto a = static_cast<std::size_t>(ia);`
- `nscad/src/internal/polygon_boolean_internal.hpp:165` ([internal](../sources/mod-internal.md)): `const auto b = static_cast<std::size_t>(ib);`
- `nscad/src/internal/polygon_boolean_internal.hpp:218` ([internal](../sources/mod-internal.md)): `next_idx = static_cast<int>(j);`
- `nscad/src/internal/polygon_boolean_internal.hpp:222` ([internal](../sources/mod-internal.md)): `const auto u_idx = static_cast<std::size_t>(next_idx);`
- `nscad/src/internal/semantic_check.hpp:65` ([internal](../sources/mod-internal.md)): `constexpr std::int64_t kExact = static_cast<std::int64_t>(policy::MAX_SAFE_INTEGRAL);`
- `nscad/src/math/Hypot.cpp:99` ([math](../sources/mod-math.md)): `const std::uint64_t exp_bits = static_cast<std::uint64_t>(1023 + k) << 52;`
- `nscad/src/math/TrigInverse.cpp:173` ([math](../sources/mod-math.md)): `const int ey = static_cast<int>(uy >> 52);`
- `nscad/src/math/TrigInverse.cpp:174` ([math](../sources/mod-math.md)): `const int ex = static_cast<int>(ux >> 52);`
- `nscad/src/math/TrigReduce.hpp:70` ([math](../sources/mod-math.md)): `const auto n = static_cast<std::int64_t>(fn);`
- `nscad/src/polygon/OffsetRings.cpp:378` ([polygon](../sources/mod-polygon.md)): `stats.fail_reason = 20 + static_cast<int>(res.error);`
- `nscad/src/polygon/OffsetRings.cpp:414` ([polygon](../sources/mod-polygon.md)): `stats.fail_reason = 20 + static_cast<int>(res.error);`
- *(+6 ek satır `codebase_index.json` içinde)*

## 5. Tüm Deterministik `math::*` Çağrıları

### `math::acos` (3 çağrı)

- `nscad/src/edit/EditFillet.cpp:71` ([edit](../sources/mod-edit.md)): `const double phi = math::acos(dot);`
- `nscad/src/geometry/Geometry.cpp:518` ([geometry](../sources/mod-geometry.md)): `dtheta = 2.0 * math::acos(cos_half);`
- `nscad/src/snap/SnapEngine.cpp:668` ([snap](../sources/mod-snap.md)): `const double alpha = math::acos(entity.radius() / d);`

### `math::atan` (1 çağrı)

- `nscad/src/geometry/Geometry.cpp:349` ([geometry](../sources/mod-geometry.md)): `arc.sweep = 4.0 * math::atan(b);`

### `math::atan2` (40 çağrı)

- `nscad/src/block/BlockMath.cpp:106` ([block](../sources/mod-block.md)): `return math::atan2(v.dot(u2) / s2, v.dot(u1) / s1);`
- `nscad/src/block/BlockMath.cpp:112` ([block](../sources/mod-block.md)): `const double rot = math::atan2(m.m10(), m.m00());`
- `nscad/src/block/BlockMath.cpp:147` ([block](../sources/mod-block.md)): `const double arot = math::atan2(m.m10(), m.m00());`
- `nscad/src/boolean/PolygonBoolean.cpp:1271` ([boolean](../sources/mod-boolean.md)): `double ang = math::atan2(reversed.cross(out), reversed.dot(out));`
- `nscad/src/dimension/Dimension.cpp:170` ([dimension](../sources/mod-dimension.md)): `g.text_rotation = detail::readable_text_angle(math::atan2(dy, dx));`
- `nscad/src/dimension/Dimension.cpp:248` ([dimension](../sources/mod-dimension.md)): `g.text_rotation = detail::readable_text_angle(math::atan2(u.y, u.x));`
- `nscad/src/dimension/Dimension.cpp:296` ([dimension](../sources/mod-dimension.md)): `g.text_rotation = detail::readable_text_angle(math::atan2(u.y, u.x));`
- `nscad/src/dimension/Dimension.cpp:330` ([dimension](../sources/mod-dimension.md)): `double a1 = math::atan2(v1.y, v1.x);`
- `nscad/src/dimension/Dimension.cpp:331` ([dimension](../sources/mod-dimension.md)): `double a2 = math::atan2(v2.y, v2.x);`
- `nscad/src/edit/EditFillet.cpp:132` ([edit](../sources/mod-edit.md)): `const double a1 = math::atan2(pa.y - center.y, pa.x - center.x);`
- `nscad/src/edit/EditFillet.cpp:133` ([edit](../sources/mod-edit.md)): `const double a2 = math::atan2(pb.y - center.y, pb.x - center.x);`
- `nscad/src/edit/EditTrim.cpp:200` ([edit](../sources/mod-edit.md)): `math::atan2(p.y - target.center.y, p.x - target.center.x),`
- `nscad/src/edit/EditTrim.cpp:251` ([edit](../sources/mod-edit.md)): `const double ang = math::atan2(p.y - cutter.center_pt().y, p.x - cutter.center_pt().x);`
- `nscad/src/edit/EditTrim.cpp:553` ([edit](../sources/mod-edit.md)): `const double ang = math::atan2(pick.y - e.shape.center.y, pick.x - e.shape.center.x);`
- `nscad/src/edit/EditTrim.cpp:843` ([edit](../sources/mod-edit.md)): `math::atan2(from_center.y, from_center.x)) / TWO_PI;`
- `nscad/src/edit/EditTrim.cpp:871` ([edit](../sources/mod-edit.md)): `math::atan2(pick.y - ent->center_pt().y, pick.x - ent->center_pt().x),`
- `nscad/src/edit/Grip.cpp:379` ([edit](../sources/mod-edit.md)): `const double ang = math::atan2(new_pos.y - ent->center_pt().y, new_pos.x - ent->center_pt().x);`
- `nscad/src/geometry/Entity.cpp:186` ([geometry](../sources/mod-geometry.md)): `const double phi = math::atan2(major_axis().y, major_axis().x);`
- `nscad/src/geometry/Entity.cpp:222` ([geometry](../sources/mod-geometry.md)): `const double tx1 = math::atan2(minor_vec.x, major_axis().x);`
- `nscad/src/geometry/Entity.cpp:224` ([geometry](../sources/mod-geometry.md)): `const double ty1 = math::atan2(minor_vec.y, major_axis().y);`
- `nscad/src/geometry/Geometry.cpp:197` ([geometry](../sources/mod-geometry.md)): `return math::atan2(to.y - from.y, to.x - from.x);`
- `nscad/src/geometry/Geometry.cpp:350` ([geometry](../sources/mod-geometry.md)): `arc.start_angle = normalize_angle(math::atan2(p1.y - arc.center.y, p1.x - arc.center.x));`
- `nscad/src/geometry/Geometry.cpp:477` ([geometry](../sources/mod-geometry.md)): `const double phi = math::atan2(d.dot(f.t), d.dot(f.n));`
- `nscad/src/geometry/Geometry.cpp:669` ([geometry](../sources/mod-geometry.md)): `const double a1 = math::atan2(c1.y - center.y, c1.x - center.x);`
- `nscad/src/geometry/Geometry.cpp:675` ([geometry](../sources/mod-geometry.md)): `const double a2 = math::atan2(c2.y - center.y, c2.x - center.x);`
- `nscad/src/internal/polygon_boolean_internal.hpp:212` ([internal](../sources/mod-internal.md)): `double ang = math::atan2(reversed.cross(out), reversed.dot(out));`
- `nscad/src/selection/Selection.cpp:425` ([selection](../sources/mod-selection.md)): `const double theta = math::atan2(neg_x ? -b : b, neg_x ? -a : a);`
- `nscad/src/selection/Selection.cpp:473` ([selection](../sources/mod-selection.md)): `out.rotation_rad() = detail::readable_text_angle(math::atan2(dy, dx));`
- `nscad/src/selection/Selection.cpp:671` ([selection](../sources/mod-selection.md)): `const double rot = math::atan2(xform.m10(), xform.m00());`
- `nscad/src/snap/SnapEngine.cpp:366` ([snap](../sources/mod-snap.md)): `const double ang = math::atan2(delta.y, delta.x);`
- `nscad/src/snap/SnapEngine.cpp:507` ([snap](../sources/mod-snap.md)): `if (c >= 1 && Geometry::is_angle_on_arc(math::atan2(i1.y - e2->center_pt().y, i1.x - e2->center_pt().x), e2->start_angle(), e2->end_angle())`
- `nscad/src/snap/SnapEngine.cpp:508` ([snap](../sources/mod-snap.md)): `if (c >= 2 && Geometry::is_angle_on_arc(math::atan2(i2.y - e2->center_pt().y, i2.x - e2->center_pt().x), e2->start_angle(), e2->end_angle())`
- `nscad/src/snap/SnapEngine.cpp:515` ([snap](../sources/mod-snap.md)): `if (c >= 1 && Geometry::is_angle_on_arc(math::atan2(i1.y - e1->center_pt().y, i1.x - e1->center_pt().x), e1->start_angle(), e1->end_angle())`
- `nscad/src/snap/SnapEngine.cpp:516` ([snap](../sources/mod-snap.md)): `if (c >= 2 && Geometry::is_angle_on_arc(math::atan2(i2.y - e1->center_pt().y, i2.x - e1->center_pt().x), e1->start_angle(), e1->end_angle())`
- `nscad/src/snap/SnapEngine.cpp:526` ([snap](../sources/mod-snap.md)): `const double a1 = math::atan2(p.y - e1->center_pt().y, p.x - e1->center_pt().x);`
- `nscad/src/snap/SnapEngine.cpp:527` ([snap](../sources/mod-snap.md)): `const double a2 = math::atan2(p.y - e2->center_pt().y, p.x - e2->center_pt().x);`
- `nscad/src/snap/SnapEngine.cpp:620` ([snap](../sources/mod-snap.md)): `const double angle = math::atan2(delta.y, delta.x);`
- `nscad/src/snap/SnapEngine.cpp:655` ([snap](../sources/mod-snap.md)): `!angle_on_ccw_arc(entity.start_angle(), entity.end_angle(), math::atan2(cursor.y - entity.center_pt().y,`
- `nscad/src/snap/SnapEngine.cpp:669` ([snap](../sources/mod-snap.md)): `const double base = math::atan2(from_v.y, from_v.x);`
- `nscad/src/text/Leader.cpp:51` ([text](../sources/mod-text.md)): `double angle = math::atan2(b.y - a.y, b.x - a.x);`

### `math::hypot` (8 çağrı)

- `nscad/src/block/BlockMath.cpp:64` ([block](../sources/mod-block.md)): `const double ahyp = math::hypot(ax, ay);`
- `nscad/src/block/BlockMath.cpp:65` ([block](../sources/mod-block.md)): `const double blen = math::hypot(bx, by);`
- `nscad/src/block/BlockMath.cpp:89` ([block](../sources/mod-block.md)): `const double lv_len = math::hypot(lv.x, lv.y);`
- `nscad/src/dimension/Dimension.cpp:741` ([dimension](../sources/mod-dimension.md)): `dist = math::hypot(wx, wy);`
- `nscad/src/dimension/Dimension.cpp:743` ([dimension](../sources/mod-dimension.md)): `dist = math::hypot(pt.x - end.x, pt.y - end.y);`
- `nscad/src/selection/Selection.cpp:413` ([selection](../sources/mod-selection.md)): `const double len0 = math::hypot(a, b);`
- `nscad/src/selection/Selection.cpp:414` ([selection](../sources/mod-selection.md)): `const double len1 = math::hypot(c, d);`
- `nscad/src/selection/Selection.cpp:672` ([selection](../sources/mod-selection.md)): `const double linear = math::hypot(xform.m00(), xform.m10());`

### `math::sin` (4 çağrı)

- `nscad/src/edit/EditFillet.cpp:83` ([edit](../sources/mod-edit.md)): `out_center = corner + (sum / sum.length()) * (radius / math::sin(phi * 0.5));`
- `nscad/src/geometry/Geometry.cpp:42` ([geometry](../sources/mod-geometry.md)): `const double h = math::sin(0.5 * phi);`
- `nscad/src/geometry/Geometry.cpp:43` ([geometry](../sources/mod-geometry.md)): `return mid + t * (r * math::sin(phi)) + n * (s - 2.0 * r * h * h);`
- `nscad/src/geometry/Geometry.cpp:405` ([geometry](../sources/mod-geometry.md)): `double t_minus_sin = t - math::sin(t);`

### `math::sincos` (31 çağrı)

- `nscad/src/block/BlockMath.cpp:161` ([block](../sources/mod-block.md)): `math::sincos(detail::reduce_large_angle(sub.start_angle()), ss, cs);`
- `nscad/src/block/BlockMath.cpp:164` ([block](../sources/mod-block.md)): `math::sincos(detail::reduce_large_angle(sub.end_angle()), se, ce);`
- `nscad/src/block/BlockMath.cpp:235` ([block](../sources/mod-block.md)): `math::sincos(detail::reduce_large_angle(sub.start_angle()), ss, cs);`
- `nscad/src/block/BlockMath.cpp:238` ([block](../sources/mod-block.md)): `math::sincos(detail::reduce_large_angle(sub.end_angle()), se, ce);`
- `nscad/src/dimension/Dimension.cpp:342` ([dimension](../sources/mod-dimension.md)): `math::sincos(a1, sin_a1, cos_a1);`
- `nscad/src/dimension/Dimension.cpp:345` ([dimension](../sources/mod-dimension.md)): `math::sincos(a2, sin_a2, cos_a2);`
- `nscad/src/dimension/Dimension.cpp:361` ([dimension](../sources/mod-dimension.md)): `math::sincos(mid_ang, sin_mid, cos_mid);`
- `nscad/src/edit/EditTrim.cpp:567` ([edit](../sources/mod-edit.md)): `math::sincos(ang_c, sin_c, cos_c);`
- `nscad/src/edit/Grip.cpp:68` ([edit](../sources/mod-edit.md)): `math::sincos(detail::reduce_large_angle(e.start_angle()), s_sin, s_cos);`
- `nscad/src/edit/Grip.cpp:72` ([edit](../sources/mod-edit.md)): `math::sincos(detail::reduce_large_angle(e.end_angle()), e_sin, e_cos);`
- `nscad/src/edit/Grip.cpp:80` ([edit](../sources/mod-edit.md)): `math::sincos(detail::reduce_large_angle(mid_ang), m_sin, m_cos);`
- `nscad/src/geometry/Entity.cpp:72` ([geometry](../sources/mod-geometry.md)): `math::sincos(detail::reduce_large_angle(start_angle()), sin_s, cos_s);`
- `nscad/src/geometry/Entity.cpp:78` ([geometry](../sources/mod-geometry.md)): `math::sincos(detail::reduce_large_angle(end_angle()), sin_e, cos_e);`
- `nscad/src/geometry/Entity.cpp:92` ([geometry](../sources/mod-geometry.md)): `math::sincos(c, sin_c, cos_c);`
- `nscad/src/geometry/Entity.cpp:114` ([geometry](../sources/mod-geometry.md)): `math::sincos(detail::reduce_large_angle(rotation_rad()), sin_r, cos_r);`
- `nscad/src/geometry/Entity.cpp:189` ([geometry](../sources/mod-geometry.md)): `math::sincos(phi, ss, cc);`
- `nscad/src/geometry/Entity.cpp:210` ([geometry](../sources/mod-geometry.md)): `math::sincos(detail::reduce_large_angle(start_angle()), sin_s, cos_s);`
- `nscad/src/geometry/Entity.cpp:213` ([geometry](../sources/mod-geometry.md)): `math::sincos(detail::reduce_large_angle(end_angle()), sin_e, cos_e);`
- `nscad/src/geometry/Entity.cpp:236` ([geometry](../sources/mod-geometry.md)): `math::sincos(c, sin_c, cos_c);`
- `nscad/src/geometry/Transform2D.cpp:15` ([geometry](../sources/mod-geometry.md)): `math::sincos(detail::reduce_large_angle(ins.rotation_rad()), s, c);`
- `nscad/src/geometry/Transform2D.cpp:33` ([geometry](../sources/mod-geometry.md)): `math::sincos(detail::reduce_large_angle(angle_rad), s, c);`
- `nscad/src/geometry/Transform2D.cpp:41` ([geometry](../sources/mod-geometry.md)): `math::sincos(detail::reduce_large_angle(angle_rad), s, c);`
- `nscad/src/hatch/HatchEngine.cpp:225` ([hatch](../sources/mod-hatch.md)): `math::sincos(-eff_angle, sin_neg, cos_neg);`
- `nscad/src/hatch/HatchEngine.cpp:301` ([hatch](../sources/mod-hatch.md)): `math::sincos(eff_angle, sin_back, cos_back);`
- `nscad/src/selection/Selection.cpp:428` ([selection](../sources/mod-selection.md)): `math::sincos(theta, sin_theta, cos_theta);`
- `nscad/src/snap/SnapEngine.cpp:338` ([snap](../sources/mod-snap.md)): `math::sincos(detail::reduce_large_angle(ent->start_angle()), s_sin, s_cos);`
- `nscad/src/snap/SnapEngine.cpp:342` ([snap](../sources/mod-snap.md)): `math::sincos(detail::reduce_large_angle(ent->end_angle()), e_sin, e_cos);`
- `nscad/src/snap/SnapEngine.cpp:355` ([snap](../sources/mod-snap.md)): `math::sincos(detail::reduce_large_angle(mid_ang), m_sin, m_cos);`
- `nscad/src/snap/SnapEngine.cpp:597` ([snap](../sources/mod-snap.md)): `math::sincos(detail::reduce_large_angle(angle), s, c);`
- `nscad/src/snap/SnapEngine.cpp:624` ([snap](../sources/mod-snap.md)): `math::sincos(snapped, s, c);`
- `nscad/src/text/MText.cpp:119` ([text](../sources/mod-text.md)): `math::sincos(detail::reduce_large_angle(mtext.rotation_rad()), s, c);`

### `math::tan` (4 çağrı)

- `nscad/src/edit/EditFillet.cpp:76` ([edit](../sources/mod-edit.md)): `const double tlen = radius / math::tan(phi * 0.5);`
- `nscad/src/edit/EditFillet.cpp:129` ([edit](../sources/mod-edit.md)): `const Point2D u = (pa - corner) / radius * math::tan(phi * 0.5);`
- `nscad/src/edit/EditFillet.cpp:130` ([edit](../sources/mod-edit.md)): `const Point2D v = (pb - corner) / radius * math::tan(phi * 0.5);`
- `nscad/src/edit/EditTrim.cpp:633` ([edit](../sources/mod-edit.md)): `return math::tan((f1 - f0) * e.shape.sweep * 0.25);`

## 6. `detail::exact::*` & `reduce_large_angle` Çağrıları

### `exact_proper_crossing` (1 çağrı)

- `nscad/src/boolean/PolygonBoolean.cpp:652` ([boolean](../sources/mod-boolean.md)): `if (!detail::exact::exact_proper_crossing(a1, a2, b1, b2, hit)) {`

### `exact_range_ok` (6 çağrı)

- `nscad/src/boolean/PolygonBoolean.cpp:650` ([boolean](../sources/mod-boolean.md)): `if (detail::exact::exact_range_ok(a1) && detail::exact::exact_range_ok(a2) &&`
- `nscad/src/boolean/PolygonBoolean.cpp:650` ([boolean](../sources/mod-boolean.md)): `if (detail::exact::exact_range_ok(a1) && detail::exact::exact_range_ok(a2) &&`
- `nscad/src/boolean/PolygonBoolean.cpp:651` ([boolean](../sources/mod-boolean.md)): `detail::exact::exact_range_ok(b1) && detail::exact::exact_range_ok(b2)) {`
- `nscad/src/boolean/PolygonBoolean.cpp:651` ([boolean](../sources/mod-boolean.md)): `detail::exact::exact_range_ok(b1) && detail::exact::exact_range_ok(b2)) {`
- `nscad/src/polygon/OffsetRingsCheck.cpp:342` ([polygon](../sources/mod-polygon.md)): `if (!exact::exact_range_ok(p)) {`
- `nscad/src/polygon/OffsetRingsCheck.cpp:348` ([polygon](../sources/mod-polygon.md)): `if (!exact::exact_range_ok(p)) {`

### `grow` (4 çağrı)

- `nscad/src/internal/exact_orient.hpp:81` ([internal](../sources/mod-internal.md)): `n = grow(e, n, lo);`
- `nscad/src/internal/exact_orient.hpp:82` ([internal](../sources/mod-internal.md)): `n = grow(e, n, hi);`
- `nscad/src/internal/exact_orient.hpp:84` ([internal](../sources/mod-internal.md)): `n = grow(e, n, -lo);`
- `nscad/src/internal/exact_orient.hpp:85` ([internal](../sources/mod-internal.md)): `n = grow(e, n, -hi);`

### `on_closed_segment` (11 çağrı)

- `nscad/src/internal/exact_orient.hpp:136` ([internal](../sources/mod-internal.md)): `return (o1 == 0 && on_closed_segment(a, b, c)) || (o2 == 0 && on_closed_segment(a, b, d)) ||`
- `nscad/src/internal/exact_orient.hpp:136` ([internal](../sources/mod-internal.md)): `return (o1 == 0 && on_closed_segment(a, b, c)) || (o2 == 0 && on_closed_segment(a, b, d)) ||`
- `nscad/src/internal/exact_orient.hpp:137` ([internal](../sources/mod-internal.md)): `(o3 == 0 && on_closed_segment(c, d, a)) || (o4 == 0 && on_closed_segment(c, d, b));`
- `nscad/src/internal/exact_orient.hpp:137` ([internal](../sources/mod-internal.md)): `(o3 == 0 && on_closed_segment(c, d, a)) || (o4 == 0 && on_closed_segment(c, d, b));`
- `nscad/src/polygon/OffsetRingsCheck.cpp:120` ([polygon](../sources/mod-polygon.md)): `if (o == 0 && on_closed_segment(a, b, x)) {`
- `nscad/src/polygon/OffsetRingsCheck.cpp:245` ([polygon](../sources/mod-polygon.md)): `if (orient_sign(a, b, x) == 0 && on_closed_segment(a, b, x)) {`
- `nscad/src/polygon/OffsetRingsCheck.cpp:285` ([polygon](../sources/mod-polygon.md)): `return on_closed_segment(s, e, p) && !same_point(p, s) && !same_point(p, e);`
- `nscad/src/polygon/OffsetRingsCheck.cpp:296` ([polygon](../sources/mod-polygon.md)): `if (o1 == 0 && on_closed_segment(a, b, c)) {`
- `nscad/src/polygon/OffsetRingsCheck.cpp:299` ([polygon](../sources/mod-polygon.md)): `if (o2 == 0 && on_closed_segment(a, b, d)) {`
- `nscad/src/polygon/OffsetRingsCheck.cpp:302` ([polygon](../sources/mod-polygon.md)): `if (o3 == 0 && on_closed_segment(c, d, a)) {`
- `nscad/src/polygon/OffsetRingsCheck.cpp:305` ([polygon](../sources/mod-polygon.md)): `if (o4 == 0 && on_closed_segment(c, d, b)) {`

### `orient_sign` (19 çağrı)

- `nscad/src/internal/exact_crossing.hpp:302` ([internal](../sources/mod-internal.md)): `const int o1 = orient_sign(a1, a2, b1);`
- `nscad/src/internal/exact_crossing.hpp:303` ([internal](../sources/mod-internal.md)): `const int o2 = orient_sign(a1, a2, b2);`
- `nscad/src/internal/exact_crossing.hpp:307` ([internal](../sources/mod-internal.md)): `const int o3 = orient_sign(b1, b2, a1);`
- `nscad/src/internal/exact_crossing.hpp:308` ([internal](../sources/mod-internal.md)): `const int o4 = orient_sign(b1, b2, a2);`
- `nscad/src/internal/exact_orient.hpp:129` ([internal](../sources/mod-internal.md)): `const int o1 = orient_sign(a, b, c);`
- `nscad/src/internal/exact_orient.hpp:130` ([internal](../sources/mod-internal.md)): `const int o2 = orient_sign(a, b, d);`
- `nscad/src/internal/exact_orient.hpp:131` ([internal](../sources/mod-internal.md)): `const int o3 = orient_sign(c, d, a);`
- `nscad/src/internal/exact_orient.hpp:132` ([internal](../sources/mod-internal.md)): `const int o4 = orient_sign(c, d, b);`
- `nscad/src/polygon/OffsetRingsCheck.cpp:119` ([polygon](../sources/mod-polygon.md)): `const int o = orient_sign(a, b, x);`
- `nscad/src/polygon/OffsetRingsCheck.cpp:147` ([polygon](../sources/mod-polygon.md)): `return orient_sign(ring[(k + n - 1) % n], ring[k], ring[(k + 1) % n]) > 0;`
- `nscad/src/polygon/OffsetRingsCheck.cpp:176` ([polygon](../sources/mod-polygon.md)): `if (orient_sign(a, b, c) == 0 && same_side_of(b, a, c)) {`
- `nscad/src/polygon/OffsetRingsCheck.cpp:181` ([polygon](../sources/mod-polygon.md)): `return orient_sign(ring[0], ring[1], ring[2]) != 0;`
- `nscad/src/polygon/OffsetRingsCheck.cpp:211` ([polygon](../sources/mod-polygon.md)): `return orient_sign(x, p, q) > 0;`
- `nscad/src/polygon/OffsetRingsCheck.cpp:215` ([polygon](../sources/mod-polygon.md)): `return half_of(x, p) == half_of(x, q) && orient_sign(x, p, q) == 0;`
- `nscad/src/polygon/OffsetRingsCheck.cpp:245` ([polygon](../sources/mod-polygon.md)): `if (orient_sign(a, b, x) == 0 && on_closed_segment(a, b, x)) {`
- `nscad/src/polygon/OffsetRingsCheck.cpp:277` ([polygon](../sources/mod-polygon.md)): `const int o1 = orient_sign(a, b, c);`
- `nscad/src/polygon/OffsetRingsCheck.cpp:278` ([polygon](../sources/mod-polygon.md)): `const int o2 = orient_sign(a, b, d);`
- `nscad/src/polygon/OffsetRingsCheck.cpp:279` ([polygon](../sources/mod-polygon.md)): `const int o3 = orient_sign(c, d, a);`
- `nscad/src/polygon/OffsetRingsCheck.cpp:280` ([polygon](../sources/mod-polygon.md)): `const int o4 = orient_sign(c, d, b);`

### `proper_crossing` (1 çağrı)

- `nscad/src/boolean/PolygonBoolean.cpp:684` ([boolean](../sources/mod-boolean.md)): `return proper_crossing(a1, a2, b1, b2, hit);`

### `reduce_large_angle` (20 çağrı)

- `nscad/src/block/BlockMath.cpp:161` ([block](../sources/mod-block.md)): `math::sincos(detail::reduce_large_angle(sub.start_angle()), ss, cs);`
- `nscad/src/block/BlockMath.cpp:164` ([block](../sources/mod-block.md)): `math::sincos(detail::reduce_large_angle(sub.end_angle()), se, ce);`
- `nscad/src/block/BlockMath.cpp:235` ([block](../sources/mod-block.md)): `math::sincos(detail::reduce_large_angle(sub.start_angle()), ss, cs);`
- `nscad/src/block/BlockMath.cpp:238` ([block](../sources/mod-block.md)): `math::sincos(detail::reduce_large_angle(sub.end_angle()), se, ce);`
- `nscad/src/edit/Grip.cpp:68` ([edit](../sources/mod-edit.md)): `math::sincos(detail::reduce_large_angle(e.start_angle()), s_sin, s_cos);`
- `nscad/src/edit/Grip.cpp:72` ([edit](../sources/mod-edit.md)): `math::sincos(detail::reduce_large_angle(e.end_angle()), e_sin, e_cos);`
- `nscad/src/edit/Grip.cpp:80` ([edit](../sources/mod-edit.md)): `math::sincos(detail::reduce_large_angle(mid_ang), m_sin, m_cos);`
- `nscad/src/geometry/Entity.cpp:72` ([geometry](../sources/mod-geometry.md)): `math::sincos(detail::reduce_large_angle(start_angle()), sin_s, cos_s);`
- `nscad/src/geometry/Entity.cpp:78` ([geometry](../sources/mod-geometry.md)): `math::sincos(detail::reduce_large_angle(end_angle()), sin_e, cos_e);`
- `nscad/src/geometry/Entity.cpp:114` ([geometry](../sources/mod-geometry.md)): `math::sincos(detail::reduce_large_angle(rotation_rad()), sin_r, cos_r);`
- `nscad/src/geometry/Entity.cpp:210` ([geometry](../sources/mod-geometry.md)): `math::sincos(detail::reduce_large_angle(start_angle()), sin_s, cos_s);`
- `nscad/src/geometry/Entity.cpp:213` ([geometry](../sources/mod-geometry.md)): `math::sincos(detail::reduce_large_angle(end_angle()), sin_e, cos_e);`
- `nscad/src/geometry/Transform2D.cpp:15` ([geometry](../sources/mod-geometry.md)): `math::sincos(detail::reduce_large_angle(ins.rotation_rad()), s, c);`
- `nscad/src/geometry/Transform2D.cpp:33` ([geometry](../sources/mod-geometry.md)): `math::sincos(detail::reduce_large_angle(angle_rad), s, c);`
- `nscad/src/geometry/Transform2D.cpp:41` ([geometry](../sources/mod-geometry.md)): `math::sincos(detail::reduce_large_angle(angle_rad), s, c);`
- `nscad/src/snap/SnapEngine.cpp:338` ([snap](../sources/mod-snap.md)): `math::sincos(detail::reduce_large_angle(ent->start_angle()), s_sin, s_cos);`
- `nscad/src/snap/SnapEngine.cpp:342` ([snap](../sources/mod-snap.md)): `math::sincos(detail::reduce_large_angle(ent->end_angle()), e_sin, e_cos);`
- `nscad/src/snap/SnapEngine.cpp:355` ([snap](../sources/mod-snap.md)): `math::sincos(detail::reduce_large_angle(mid_ang), m_sin, m_cos);`
- `nscad/src/snap/SnapEngine.cpp:597` ([snap](../sources/mod-snap.md)): `math::sincos(detail::reduce_large_angle(angle), s, c);`
- `nscad/src/text/MText.cpp:119` ([text](../sources/mod-text.md)): `math::sincos(detail::reduce_large_angle(mtext.rotation_rad()), s, c);`

### `segments_meet` (3 çağrı)

- `nscad/src/polygon/OffsetRingsCheck.cpp:94` ([polygon](../sources/mod-polygon.md)): `if (segments_meet(p, q, a, b)) {`
- `nscad/src/polygon/OffsetRingsCheck.cpp:190` ([polygon](../sources/mod-polygon.md)): `if (segments_meet(a, b, ring[j], ring[(j + 1) % n])) {`
- `nscad/src/polygon/OffsetRingsCheck.cpp:274` ([polygon](../sources/mod-polygon.md)): `if (!segments_meet(a, b, c, d)) {`

### `two_prod` (2 çağrı)

- `nscad/src/internal/exact_orient.hpp:80` ([internal](../sources/mod-internal.md)): `two_prod(u[0][i], v[1][j], hi, lo);`
- `nscad/src/internal/exact_orient.hpp:83` ([internal](../sources/mod-internal.md)): `two_prod(u[1][i], v[0][j], hi, lo);`

### `two_sum` (8 çağrı)

- `nscad/src/internal/exact_orient.hpp:44` ([internal](../sources/mod-internal.md)): `two_sum(q, e[i], sum, err);`
- `nscad/src/internal/exact_orient.hpp:70` ([internal](../sources/mod-internal.md)): `two_sum(b.x, -a.x, u[0][0], u[0][1]);`
- `nscad/src/internal/exact_orient.hpp:71` ([internal](../sources/mod-internal.md)): `two_sum(b.y, -a.y, u[1][0], u[1][1]);`
- `nscad/src/internal/exact_orient.hpp:72` ([internal](../sources/mod-internal.md)): `two_sum(c.x, -a.x, v[0][0], v[0][1]);`
- `nscad/src/internal/exact_orient.hpp:73` ([internal](../sources/mod-internal.md)): `two_sum(c.y, -a.y, v[1][0], v[1][1]);`
- `nscad/src/math/TrigReduce.hpp:83` ([math](../sources/mod-math.md)): `two_sum(t1, -(fn * PIO2_2), t2, e2);`
- `nscad/src/math/TrigReduce.hpp:88` ([math](../sources/mod-math.md)): `two_sum(t2, -(fn * PIO2_3), t3, e3);`
- `nscad/src/math/TrigReduce.hpp:92` ([math](../sources/mod-math.md)): `two_sum(t3, tail, r_hi, r_lo);`

