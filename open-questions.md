---
type: index
title: "Açık Sorular ve Lint Bulguları (open-questions.md)"
description: "Wiki sorgularında cevapsız kalan soruların ve deterministik lint raporlarının toplandığı dosya."
resource: "open-questions.md"
tags: [open-questions, lint, okf]
authored_by: "setup"
created: "2026-12-07"
updated: "2026-12-07"
source_commit: "8b747d5"
human_approved: false
---

# Açık Sorular ve Lint Raporu

Üst dizin: [Ana İndeks](index.md) | Kurallar: [AGENTS.md](AGENTS.md) | Genel Bakış: [overview.md](overview.md)

## Manuel Açık Sorular

*(Sorgu oturumlarında cevabı wiki'de bulunamayan sorular buraya eklenir.)*

- `nscad::kernel::detail::exact::orient_sign` (`nscad/src/internal/exact_orient.hpp:56`) için AST taramasında `0` doğrudan / `41` geçişli test görünüyor (`python3 scripts/query_index.py --impact orient_sign`); ayrı bir doğrudan birim testi eklenecek mi?
- `lint_wiki.py` kaynak atfı satır aralıklarının dosya sınırını aşıp aşmadığını denetliyor; ancak kaynak kod değiştikçe kayan satır numaralarının içeriğini doğrulamıyor. Atıf yapılan satırın doğru kodu gösterdiğini doğrulayan ek bir kontrol (örneğin sembol/içerik eşleşmesi) eklenecek mi?
- `stale-pages` kontrolü `datetime.date.today()` kullanıyor (`scripts/lint_wiki.py:366-378`); bu yüzden hiçbir dosya değişmese bile lint sonucu tarihe bağlı olarak değişebilir. Bu kontrol tarihten bağımsız hale getirilecek mi?

## Deterministik Lint Bulguları

<!-- LINT-REPORT:START -->
- Taranan dosya: 84 | Hata: 0 | Uyarı: 0
- Tüm OKF, bağlantı, kaynak atıfı ve drift kontrolleri temiz (`0 ERROR`, `0 WARNING`).
<!-- LINT-REPORT:END -->
