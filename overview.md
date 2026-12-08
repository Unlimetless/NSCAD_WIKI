---
type: concept
title: "NSCAD LLM Wiki Genel Bakış"
description: "nscad 2B CAD çekirdeğini bağımsız geliştirmek için kurulan OKF uyumlu LLM Wiki ve AST kod indeksinin genel haritası."
resource: "nscad/README.md"
tags: [overview, architecture, ci-reference, okf]
authored_by: "setup"
created: "2026-12-07"
updated: "2026-12-07"
source_commit: "8b747d5"
human_approved: false
---

# NSCAD LLM Wiki Genel Bakış

Üst dizin: [Ana İndeks](index.md) | Kurallar: [AGENTS.md](AGENTS.md) | Günlük: [log.md](log.md) | Açık Sorular: [open-questions.md](open-questions.md)

## 1. Amaç ve Kapsam

Bu çalışma alanı, **NSCAD 2D CAD Geometric Kernel** (`nscad/`) deposunu ayrı bir geliştirme ortamı olarak incelemek, belgelemek ve üzerinde güvenli değişiklikler yapabilmek için kurulmuş **Google OKF uyumlu bir LLM Wiki + C++ AST Kod İndeksi + Obsidian Vault** sistemidir.

- **Katman 1 (`nscad/`, `raw/`)**: Salt-okunur gerçek kaynağı. Kod indeksleme `nscad/` içine hiçbir dosya yazmadan `/tmp/nscad-index-build` üzerinde gerçekleştirilir (`scripts/build_index.py:38`, `scripts/build_index.py:156-170`, `AGENTS.md:27`).
- **Katman 2 (`wiki/`, kök dosyalar)**: `index.md` üzerinden kademeli açılım (*progressive disclosure*) sağlayan birbirine bağlı Markdown bilgi grafiği.
- **Katman 3 (`scripts/`)**: `clang++` AST tabanlı fonksiyon çağrı grafiği, etki yarıçapı (blast radius) sorgu CLI'ı ve deterministik OKF linter'ı.

## 2. Başlangıç Gezinme Sırası

1. [index.md](index.md) — Tüm teknik indekslerin, modül kaynak kartlarının, varlıkların ve kavramların tek satırlık özetlerle kök kataloğu.
2. [wiki/index/codebase-inventory.md](wiki/index/codebase-inventory.md) — Dosya envanteri, satır sayıları ve derlenme durumu.
3. [wiki/index/call-graph.md](wiki/index/call-graph.md) ve `scripts/query_index.py` — Bir fonksiyon değiştiğinde statik olarak **en az hangi fonksiyonların ve testlerin** etkilendiğini görme.
4. [wiki/index/tolerance-map.md](wiki/index/tolerance-map.md), [wiki/index/math-callsites.md](wiki/index/math-callsites.md) ve [wiki/index/invariants-and-contracts.md](wiki/index/invariants-and-contracts.md) — Çekirdeğin sayısal sınırları ve matematiksel sözleşmeleri.

## 3. Orijinal `v1.1.0` CI Kalite Kapısı Referans Notu

> [!note] Kaynak Notu
> Bu çalışma alanındaki `nscad/` kopyasında `.github/workflows/kernel-ci.yml` dosyası yer almamaktadır. Aşağıdaki referans listesi, deponun orijinal `v1.1.0` sürümüne ait paylaşılan CI özet ekran görüntüsünden aktarılmıştır ve gelecekteki geliştirme çalışmalarında hedeflenen uyumluluk matrisini belgeler.

- **Derleyici ve Hedef Matrisi**:
  - `linux-gcc`
  - `linux-clang-libstdc++`
  - `linux-clang-libc++`
  - `macos-apple-clang`
  - `windows-msvc`
  - `wasm-emscripten (node)`
- **Doğrulayıcılar, Sanitizer'lar ve Kalite Kapıları**:
  - `asan-ubsan-float-cast` (ASan + UBSan + float-cast taşma denetimi)
  - `msan` (MemorySanitizer)
  - `valgrind`
  - `clang-tidy`
  - `fuzz-fixed-seed` ve `libfuzzer-json`
  - `domain-neutrality` (`nscad/tools/lint_domain_neutrality.sh`)
  - `coverage-gcovr`
  - `release`
