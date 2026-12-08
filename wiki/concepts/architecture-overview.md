---
type: concept
title: "NSCAD Mimari Genel Bakış"
description: "Saf 2B tasarım, sıfır harici bağımlılık, -fno-exceptions/-fno-rtti, 28 başlıklı DAG ve DoS korumaları."
resource: "nscad/README.md"
tags: [concept, architecture, c++20, dag, nscad]
authored_by: "setup"
created: "2026-12-07"
updated: "2026-12-07"
source_commit: "8b747d5"
human_approved: false
---

# NSCAD Mimari Genel Bakış

Üst dizin: [Ana İndeks](../../index.md) | Genel Bakış: [overview.md](../../overview.md) | Bağımlılık Grafiği: [dependency-graph.md](../index/dependency-graph.md)

## Özet

NSCAD (`nscad::kernel`), C++20 standart kütüphanesi dışında sıfır harici bağımlılıkla çalışan, istisna ve RTTI kullanmayan, deterministik bir 2B düzlemsel CAD geometrik çekirdeğidir (`nscad/README.md:3-5`).

## Ana İddialar

- Çekirdek yalnızca tek bir düzlemde 2B noktalar, eğriler ve bölgeler modeller; 3B katılar veya sahne grafiği içermez (`nscad/README.md:34-36`).
- `CMakeLists.txt` içinde üçüncü parti `find_package` bağımlılığı yoktur ve varsayılan olarak `-fno-exceptions -fno-rtti` (`/EHs-c- /GR-`) ile derlenir (`nscad/README.md:38-40`, `nscad/CMakeLists.txt:126-127`).
- Tüm başarısızlıklar istisna yerine [KernelError](../entities/kernel-error.md) (`nscad/include/nscad/geometry.hpp:58`) veya `CadDatabase::last_error()` üzerinden raporlanır (`nscad/include/nscad/database.hpp:36-38`).
- Çekirdek alan-bağımsızdır (domain-neutral) ve uygulama terimleri içermez (`nscad/README.md:42-44`); bu kural `nscad/tools/lint_domain_neutrality.sh:1` ile korunur.
- İstemciler `kernel.h` şemsiye başlığı veya `nscad/` altındaki modüler başlıkların herhangi biriyle bağımsız derleyebilir (`nscad/README.md:82-110`, `nscad/include/kernel.h:1-14`).
- Belge varlık sayısı `policy::MAX_ENTITIES = 1000000`, blok çözümleme derinliği `MAX_RESOLVE_DEPTH = 64` / `DEFAULT_RESOLVE_BUDGET = 1'000'000` ve JSON derinliği `MAX_JSON_DEPTH = 128` ile korunur (`nscad/include/nscad/policy.hpp:101`, `nscad/include/nscad/geometry.hpp:41-42`, `nscad/include/nscad/policy.hpp:207`).

## İlişkili Modüller ve Varlıklar

- Modüller: [mod-policy](../sources/mod-policy.md), [mod-database](../sources/mod-database.md), [mod-geometry](../sources/mod-geometry.md), [mod-format](../sources/mod-format.md)
- Varlıklar: [cad-database.md](../entities/cad-database.md), [cad-entity.md](../entities/cad-entity.md), [kernel-error.md](../entities/kernel-error.md)

## Sentez

- Ana başlık ekleme zinciri yapraktan üste tek yönlü ilerler: `policy.hpp` (`nscad/include/nscad/policy.hpp:5-7`) ve `styles.hpp` (`nscad/include/nscad/styles.hpp:6-8`) yalnızca STL içerir; `geometry.hpp` -> `policy.hpp` (`nscad/include/nscad/geometry.hpp:11`), `entities.hpp` -> `geometry.hpp` (`nscad/include/nscad/entities.hpp:7`), `database.hpp` -> `entities.hpp` (`nscad/include/nscad/database.hpp:7`) ve `persistence.hpp` -> `database.hpp` (`nscad/include/nscad/persistence.hpp:6`) yönünde bağlanır.
