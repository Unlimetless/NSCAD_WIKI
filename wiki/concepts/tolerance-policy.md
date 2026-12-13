---
type: concept
title: "Tolerans Politikası ve Sayısal Sözleşme"
description: "policy.hpp sabitleri (MAX_COORDINATE=1e8, GEOMETRIC_EPS=1e-6), ULP analizi ve internal/tolerance.hpp ölçekli kuralları."
resource: "nscad/include/nscad/policy.hpp"
tags: [concept, tolerance, floating-point, policy]
authored_by: "setup"
created: "2026-12-07"
updated: "2026-12-13"
source_commit: "3a57002"
human_approved: false
---

# Tolerans Politikası ve Sayısal Sözleşme

Üst dizin: [Ana İndeks](../../index.md) | Harita: [tolerance-map.md](../index/tolerance-map.md) | Modül: [mod-policy](../sources/mod-policy.md), [mod-internal](../sources/mod-internal.md)

## Özet

NSCAD çekirdeği sihirli sayısal eşikleri yasaklar; tüm sabit toleranslar `policy.hpp` içinde, segment uzunluğuna ve yay yarıçapına bağlı ölçekli eşikler ise `src/internal/tolerance.hpp` içinde toplanmıştır.

## Ana İddialar

- Koordinat zarfı `policy::MAX_COORDINATE = 1e8` olarak tanımlıdır; $10^8 \in [2^{26}, 2^{27})$ aralığında 1 ULP $= 2^{-26} \approx 1.49 \times 10^{-8}$ olup `policy::GEOMETRIC_EPS` ($10^{-6}$) altındadır (`nscad/include/nscad/policy.hpp:17`, `nscad/include/nscad/policy.hpp:26`).
- Açısal çözünürlük `ANGLE_EPS = 1e-9` iken büyük yarıçaplı yaylarda alt sınır `ANGLE_ABS = GEOMETRIC_EPS / MAX_COORDINATE` ($10^{-14}$) olarak türetilir (`nscad/include/nscad/policy.hpp:27-32`).
- Paralellik `PARALLEL_REL_TOL = 1e-7`, cokmus kenar karesi `MIN_LEN_SQ = 1e-12`, boyutsuz matris tekillik carpani `DET_EPS = 1e-12` (`Transform2D::is_invertible` icin `abs(det) > DET_EPS * scale * scale`, mutlak determinant tabani degil), poligon alani `AREA_EPS = 1e-5`, kirpma paydasi `DENOM_EPS = 1e-15` ve alt tasima `UNDERFLOW_EPS = 1e-300` ile belirlenir (`nscad/include/nscad/policy.hpp:33-43`).
- `src/internal/tolerance.hpp` segment parametresi $t \in [0, 1]$ için sabit `1e-6` yerine fiziksel mesafe $t \cdot L$ kuralını (`param_inside`, `param_on_segment`, `same_param`) ve yaylarda `arc_angle_tol(r)` formülünü uygular; gecersiz yaricap `quiet_NaN` doner (`nscad/src/internal/tolerance.hpp:18-55`).
- `MAX_SAFE_INTEGRAL = 2^53` (`9007199254740992.0`) ve `MAX_SIZE_FROM_DOUBLE` sınırları `checked_floor_to_int64` ve `checked_floor_to_size` ile `double -> int` tanımsız davranışını önler (`nscad/include/nscad/policy.hpp:143-192`).

## İlişkili Modüller ve Varlıklar

- Modüller: [mod-policy](../sources/mod-policy.md), [mod-internal](../sources/mod-internal.md), [mod-geometry](../sources/mod-geometry.md)
- Varlıklar: [point2d.md](../entities/point2d.md), [bounds2d.md](../entities/bounds2d.md), [transform2d.md](../entities/transform2d.md)

## Sentez

- Parametrik segment kontrolleri (`param_inside`, `param_before_start`, `param_after_end`, `param_on_segment`, `same_param`) parametre farkını segment uzunluğu `len` ile çarparak `policy::GEOMETRIC_EPS` ile karşılaştırır (`nscad/src/internal/tolerance.hpp:17-39`); koordinat üst sınırı `policy::MAX_COORDINATE = 1e8` olarak tanımlıdır (`nscad/include/nscad/policy.hpp:17`).
