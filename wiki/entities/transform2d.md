---
type: entity
title: "Varlık: Transform2D"
description: "nscad::kernel::Transform2D (class): 3 çekirdek modülünde referanslanan çapraz modül C++ tipi (nscad/include/nscad/transform2d.hpp:27)."
resource: "nscad/include/nscad/transform2d.hpp"
tags: [entity, geometry, transform2d, core-type]
authored_by: "build_index.py"
created: "2026-12-13"
updated: "2026-12-13"
source_commit: "0730f1e"
human_approved: false
---

<!-- AUTO-GENERATED:START -->
# Varlık: `Transform2D`

Üst dizin: [Ana İndeks](../../index.md) | Kaynak Modül: [mod-geometry](../sources/mod-geometry.md) | Sembol İndeksi: [symbol-index.md](../index/symbol-index.md)

## Özet

`nscad::kernel::Transform2D` (`class`), `nscad/include/nscad/transform2d.hpp:27` konumunda tanımlanan ve `3` çekirdek modülü tarafından referanslanan bir C++ varlığıdır.

## Ana İddialar

- `nscad::kernel::Transform2D` (`class`) tipi `nscad/include/nscad/transform2d.hpp:27` konumunda tanımlıdır ve `3` çekirdek modülü tarafından referanslanır.
- Tanım başlığı `nscad/include/nscad/transform2d.hpp:1` toplam `8` çekirdek dosyası tarafından `#include` edilir.
- `nscad::kernel::Transform2D::Transform2D` metodu (`nscad/include/nscad/transform2d.hpp:30`) `0` doğrudan çağırana ve `0` doğrudan AST testine sahiptir.
- `nscad::kernel::Transform2D::Transform2D` metodu (`nscad/include/nscad/transform2d.hpp:37`) `0` doğrudan çağırana ve `0` doğrudan AST testine sahiptir.
- `nscad::kernel::Transform2D::identity` metodu (`nscad/include/nscad/transform2d.hpp:43`) `3` doğrudan çağırana ve `2` doğrudan AST testine sahiptir.
- `nscad::kernel::Transform2D::translation` metodu (`nscad/include/nscad/transform2d.hpp:47`) `1` doğrudan çağırana ve `7` doğrudan AST testine sahiptir.
- `nscad::kernel::Transform2D::translation` metodu (`nscad/include/nscad/transform2d.hpp:48`) `2` doğrudan çağırana ve `7` doğrudan AST testine sahiptir.
- `nscad::kernel::Transform2D::rotation` metodu (`nscad/include/nscad/transform2d.hpp:56`) `1` doğrudan çağırana ve `7` doğrudan AST testine sahiptir.
- `nscad::kernel::Transform2D::rotation` metodu (`nscad/include/nscad/transform2d.hpp:57`) `0` doğrudan çağırana ve `7` doğrudan AST testine sahiptir.
- `nscad::kernel::Transform2D::scaling` metodu (`nscad/include/nscad/transform2d.hpp:59`) `0` doğrudan çağırana ve `4` doğrudan AST testine sahiptir.
- `nscad::kernel::Transform2D::scaling` metodu (`nscad/include/nscad/transform2d.hpp:62`) `2` doğrudan çağırana ve `10` doğrudan AST testine sahiptir.
- `nscad::kernel::Transform2D::scaling` metodu (`nscad/include/nscad/transform2d.hpp:63`) `0` doğrudan çağırana ve `2` doğrudan AST testine sahiptir.
- `nscad::kernel::Transform2D::mirror_x` metodu (`nscad/include/nscad/transform2d.hpp:65`) `0` doğrudan çağırana ve `2` doğrudan AST testine sahiptir.
- `nscad::kernel::Transform2D::mirror_y` metodu (`nscad/include/nscad/transform2d.hpp:66`) `0` doğrudan çağırana ve `1` doğrudan AST testine sahiptir.
- `nscad::kernel::Transform2D::mirror` metodu (`nscad/include/nscad/transform2d.hpp:70`) `0` doğrudan çağırana ve `2` doğrudan AST testine sahiptir.
- `nscad::kernel::Transform2D::from_block_insert` metodu (`nscad/include/nscad/transform2d.hpp:81`) `4` doğrudan çağırana ve `1` doğrudan AST testine sahiptir.
- `nscad::kernel::Transform2D::shear` metodu (`nscad/include/nscad/transform2d.hpp:83`) `0` doğrudan çağırana ve `2` doğrudan AST testine sahiptir.

*(+17 ek metod; tam liste [symbol-index.md](../index/symbol-index.md) içinde.)*

## Kullanan Modüller

[mod-block](../sources/mod-block.md), [mod-geometry](../sources/mod-geometry.md), [mod-selection](../sources/mod-selection.md)

## İlişkili Kavramlar ve Varlıklar

- **Kavramlar**: [architecture-overview](../concepts/architecture-overview.md), [deterministic-math](../concepts/deterministic-math.md), [tolerance-policy](../concepts/tolerance-policy.md)
- **Aynı Başlıktaki Varlıklar**: *(yok)*

<!-- AUTO-GENERATED:END -->

## Sentez

- `Transform2D::from_block_insert` ön koşul olarak `valid_entity` ve `add_block` ile doğrulanmış girdi bekler ve kendi içinde ek doğrulama yapmaz (`nscad/include/nscad/transform2d.hpp:78-80`).
- `Transform2D::rotation(double angle_rad)` açıyı radyan alır ve `detail::sincos_reduced` çağırır; 90 derecelik dönme `sin_deg` / `cos_deg` yoluna yönlendirilmez, bu nedenle `cos(pi/2)` radyan artığını korur (`nscad/include/nscad/transform2d.hpp:52-56`).
- `is_invertible` sonlu olmayan determinantta false döner; aksi halde `abs(det) > eps * scale * scale` testini uygular (`scale`, doğrusal girdilerin en büyük mutlak değeri) (`nscad/include/nscad/transform2d.hpp:111-132`); `inverse` ve `validate` bu öncülü paylaşır (`nscad/src/geometry/Transform2D.cpp:129-136`, `nscad/src/geometry/Transform2D.cpp:155-164`).
- Sıfır uzunluklu veya sonlu olmayan uçlu `mirror` ekseni quiet-NaN matris döndürür; `validate` `InvalidCoordinates` bildirir, nokta yansıtma yedeklemesi yoktur (`nscad/include/nscad/transform2d.hpp:67-70`, `nscad/src/geometry/Transform2D.cpp:72-81`).
- `nearly_equals` negatif veya sonlu olmayan `eps` ile ya da herhangi bir matris girdisi sonlu değilse false döner (`nscad/include/nscad/transform2d.hpp:175-179`, `nscad/src/geometry/Transform2D.cpp:209-221`).
- `transform_bounds` herhangi bir köşe sonlu olmayan koordinata map edilirse boş kutu döndürür (`nscad/include/nscad/transform2d.hpp:169-171`, `nscad/src/geometry/Transform2D.cpp:176-191`).
