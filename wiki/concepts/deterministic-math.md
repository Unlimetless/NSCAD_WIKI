---
type: concept
title: "Deterministik Matematik Motoru (fdlibm)"
description: "Platform libm çağrısı olmadan <= 1 ULP bit-özdeş trigonometri, hypot ve büyük açı indirgeme mimarisi."
resource: "nscad/include/nscad/math.hpp"
tags: [concept, math, determinism, fdlibm, ieee754]
authored_by: "setup"
created: "2026-12-07"
updated: "2026-12-07"
source_commit: "8b747d5"
human_approved: false
---

# Deterministik Matematik Motoru (`nscad::kernel::math`)

Üst dizin: [Ana İndeks](../../index.md) | Çağrı Haritası: [math-callsites.md](../index/math-callsites.md) | Modül: [mod-math](../sources/mod-math.md)

## Özet

Linux, macOS, Windows ve WebAssembly hedeflerinde bit-özdeş sonuç üretmek için NSCAD, platform `libm` aşkın fonksiyonları yerine kendi `fdlibm` tabanlı `nscad::kernel::math` çekirdeğini kullanır (`nscad/README.md:70-76`).

## Ana İddialar

- `math::sin`, `math::cos`, `math::sincos` ve `math::tan` fonksiyonları `|x| <= 2^20` (`1048576.0`) aralığında `<= 1 ULP` doğruluk sözleşmesine sahiptir ve aralık dışında quiet `NaN` döndürür (`nscad/include/nscad/math.hpp:8-48`).
- `math::sin_deg`, `math::cos_deg` ve `math::sincos_deg` `|deg| <= 1.0e9` aralığında çalışır ve $90^\circ$ katlarında tam sonuç üretir (`nscad/include/nscad/math.hpp:26-42`).
- `math::atan`, `math::atan2` ve `math::hypot` tüm sonlu çiftlerde `<= 1 ULP` doğruluk sağlar; `math::asin` ve `math::acos` `|x| <= 1.0` dışındaki değerlerde quiet `NaN` döndürür (`nscad/include/nscad/math.hpp:50-78`).
- FMA daraltması GNU/Clang'da `-ffp-contract=off`, MSVC'de `/fp:precise` ve `src/math/*.cpp` başlarındaki `STDC FP_CONTRACT OFF` / `fp_contract(off)` pragmalarıyla kapatılmıştır (`nscad/src/math/TrigSinCos.cpp:1-5`, `nscad/CMakeLists.txt:1048`).
- `|a| > 2^20` büyüklüğündeki açılar için iç çağrı noktaları `detail::reduce_large_angle` (`std::fmod(a, TWO_PI)`) kullanır (`nscad/src/internal/angle_reduce.hpp:18-23`).

## İlişkili Modüller ve Varlıklar

- Modüller: [mod-math](../sources/mod-math.md), [mod-internal](../sources/mod-internal.md), [mod-geometry](../sources/mod-geometry.md), [mod-edit](../sources/mod-edit.md)
- Kavramlar: [tolerance-policy.md](tolerance-policy.md)

## Sentez

*(Henüz elle sentez notu eklenmedi.)*
