---
type: concept
title: "Deterministik Matematik Motoru (fdlibm)"
description: "Platform libm çağrısı olmadan <= 1 ULP bit-özdeş trigonometri, hypot ve büyük açı indirgeme mimarisi."
resource: "nscad/include/nscad/math.hpp"
tags: [concept, math, determinism, fdlibm, ieee754]
authored_by: "setup"
created: "2026-12-07"
updated: "2026-12-12"
source_commit: "9b40265"
human_approved: false
---

# Deterministik Matematik Motoru (`nscad::kernel::math`)

Üst dizin: [Ana İndeks](../../index.md) | Çağrı Haritası: [math-callsites.md](../index/math-callsites.md) | Modül: [mod-math](../sources/mod-math.md)

## Özet

Linux, macOS, Windows ve WebAssembly hedeflerinde bit-özdeş sonuç üretmek için NSCAD, platform `libm` aşkın fonksiyonları yerine kendi `fdlibm` tabanlı `nscad::kernel::math` çekirdeğini kullanır (`nscad/README.md:70-76`).

## Ana İddialar

- `math::sin`, `math::cos`, `math::sincos` ve `math::tan` fonksiyonları `|x| <= 2^20` (`1048576.0`) aralığında `<= 1 ULP` doğruluk sözleşmesine sahiptir ve aralık dışında quiet `NaN` döndürür (`nscad/include/nscad/math.hpp:8-54`).
- `math::sin_deg`, `math::cos_deg` ve `math::sincos_deg` `|deg| <= 1.0e9` aralığında çalışır ve $90^\circ$ katlarında tam sonuç üretir (`nscad/include/nscad/math.hpp:32-48`).
- `math::atan`, `math::atan2` ve `math::hypot` tüm sonlu çiftlerde `<= 1 ULP` doğruluk sağlar; `math::asin` ve `math::acos` `|x| <= 1.0` dışındaki değerlerde quiet `NaN` döndürür (`nscad/include/nscad/math.hpp:56-84`).
- FMA daraltması GNU/Clang'da `-ffp-contract=off`, MSVC'de `/fp:precise` ve `src/math/*.cpp` başlarındaki `STDC FP_CONTRACT OFF` / `fp_contract(off)` pragmalarıyla kapatılmıştır (`nscad/src/math/TrigSinCos.cpp:1-5`, `nscad/CMakeLists.txt:1048`).
- Saklanan açıları değerlendiren iç çağrı noktaları `detail::sincos_reduced` kullanır; `|a| <= 2^20` için `math::sincos` ile bit-özdeştir, `2^20` üstündeki sonlu açılar için Payne-Hanek `math::detail::reduce_pio2_large` ile indirgenir ve `+/-Inf` / `NaN` için iki çıktıyı da quiet `NaN` yapar (`nscad/src/math/TrigSinCos.cpp:135-157`).
- `reduce_pio2_large` yalnızca tamsayı aritmetiği kullanır; `libm` `fmod`, `sin` veya `cos` çağırmaz ve `2/pi` değerinin 1280 bitlik kesirli kısmını gömülü tablo olarak taşır (`nscad/src/math/TrigPayneHanek.hpp:7-8`, `nscad/src/math/TrigPayneHanek.hpp:17-30`, `nscad/src/math/TrigPayneHanek.hpp:132`).
- `detail::reduce_large_angle` `|a| <= 2^20` için özdeşlik fonksiyonudur; üstünde `(-pi, pi]` aralığında tek bir `double` döndürür, `std::fmod` kullanmaz ve `sin`/`cos` isteyen çağıranlar `sincos_reduced` kullanır (`nscad/src/internal/angle_reduce.hpp:11-16`, `nscad/src/internal/angle_reduce.hpp:33-53`).
- Çekirdek dönmeleri ve kardinal sınırlar radyan `sincos` yolunu kullanır, `sincos_deg` yolunu kullanmaz; bu nedenle `sincos(fl(pi/2))` kosinüsü tam `0` değil `0x3c91a62633145c07` artığıdır ve tam kardinal sonuç yalnızca derece API'sindedir (`nscad/include/nscad/math.hpp:25-29`, `nscad/include/nscad/transform2d.hpp:52-55`).
- `reduce_pio2` kalanı `[-fl(pi/4), fl(pi/4)]` aralığının kesin içinde değildir; ölçülen kümede `1335089` indirgemenin `509497` tanesi `fl(pi/4)` değerini aşar ve `kernel_sin` / `kernel_cos` yine de `<= 1 ULP` sağlar (`nscad/src/math/TrigReduce.hpp:66-71`).
- `|sweep| > 2^22` olan kısmi bulge, `tan` etki alanı dışına çıkmak yerine `NaN` döndürür (`nscad/src/internal/partial_bulge.hpp:12-19`, `nscad/src/edit/EditTrim.cpp:634`).

## İlişkili Modüller ve Varlıklar

- Modüller: [mod-math](../sources/mod-math.md), [mod-internal](../sources/mod-internal.md), [mod-geometry](../sources/mod-geometry.md), [mod-edit](../sources/mod-edit.md)
- Kavramlar: [tolerance-policy.md](tolerance-policy.md)

## Sentez

*(Henüz elle sentez notu eklenmedi.)*
