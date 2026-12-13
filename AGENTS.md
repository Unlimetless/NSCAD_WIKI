---
type: index
title: "AGENTS.md — NSCAD LLM Wiki Şeması ve OKF Kuralları"
description: "Üç katmanlı LLM Wiki mimarisi, Google OKF sayfa kimlik kartı ve Ingest/Query/Lint bakım kuralları."
resource: "AGENTS.md"
tags: [schema, okf, llm-wiki, governance]
authored_by: "setup"
created: "2026-12-07"
updated: "2026-12-13"
source_commit: "8b747d5"
human_approved: false
---

# AGENTS.md — NSCAD LLM Wiki Şeması ve OKF Kuralları

Üst dizin: [Ana İndeks](index.md) | Genel Bakış: [Genel Bakış](overview.md) | Günlük: [log.md](log.md) | Açık Sorular: [open-questions.md](open-questions.md)

Bu belge, bu depo kökündeki (`NSCAD_WIKI`) **Karpathy LLM Wiki + Google OKF (Open Knowledge Format) + C++ AST Kod İndeksi** yapısının tek kural dosyasıdır.

---

## 1. Üç Katmanlı Mimari

1. **Katman 1 — Değiştirilmez Gerçek Kaynağı (`nscad/`, `raw/`)**
   - `nscad/`: C++20 2B CAD geometrik çekirdek kaynak kodu (`include/`, `src/`, `tests/`, `tools/`, `cmake/`).
   - `raw/`: Dış makaleler (`papers/`), ham notlar (`notes/`) ve görsel ekler (`assets/`).
   - **Kural**: `raw/` dosyaları üzerine yazılmaz. Wiki kurulumu ve indeksleme işlemlerinde `nscad/` salt-okunurdur.

2. **Katman 2 — OKF Uyumlu Derlenmiş Bilgi Grafiği (`wiki/` ve kök dosyalar)**
   - `index.md`: Kök katalog (`okf_version: "0.3"`). Tüm sayfaları tek satırlık `description` ile listeler (*progressive disclosure*).
   - `overview.md`: Wiki'nin amacı, çekirdek özeti ve haritası.
   - `log.md`: Frontmatter **taşımaz**; kayıtlar silinmez (`no-delete`), en yeni kayıt en üstte olacak şekilde yalnızca `## YYYY-MM-DD` (ISO 8601) başlıkları altında tutulur.
   - `open-questions.md`: Cevabı bulunamayan sorular ve `scripts/lint_wiki.py --sync-open-questions` çıktısının yazıldığı yer.
   - `wiki/index/`: Script tarafından üretilen deterministik kod indeksleri (`codebase-inventory`, `symbol-index`, `dependency-graph`, `call-graph`, `tolerance-map`, `math-callsites`, `test-coverage-map`) ve değişmezler matrisi (`invariants-and-contracts`).
   - `wiki/sources/`: Modül kaynak kartları (`mod-*.md`) ve ileride `raw/` kaynaklarından derlenecek özet sayfalar.
   - `wiki/entities/`: AST/sembol grafiğinde **2 veya daha fazla modülden** referanslanan somut C++ varlıkları.
   - `wiki/concepts/`: **2 veya daha fazla modülü** ilgilendiren çekirdek kavramlar.
   - `wiki/notes/`: Çoklu sayfa sorgu oturumlarından üretilen kalıcı sentezler.

3. **Katman 3 — Deterministik Otomasyon (`scripts/`)**
   - `scripts/build_index.py`: İzole `/tmp/nscad-index-build` üzerinde CMake + `clang++` AST çalıştırarak `wiki/_generated/codebase_index.json`, `wiki/index/*.md` ve `wiki/sources/mod-*.md` dosyalarını üretir.
   - `scripts/query_index.py`: `codebase_index.json` üzerinden 0 token ile çağrı zinciri, etki yarıçapı (`--impact`), tolerans (`--tolerance`) ve test kapsamı (`--tests`) sorgular.
   - `scripts/lint_wiki.py`: OKF şemasını, bağlantıları, yetim sayfaları, kaynak satır atıflarını ve kod tabanı sapmasını (`drift`) denetler. **Hiçbir sayfayı otomatik düzeltmez, yalnızca raporlar.**
   - `scripts/unit_backlog.py`, `scripts/archive_audit.py`, `scripts/close_audit_meta.py` (with the shared helper `scripts/nscad_wiki_lib.py`): deterministic audit-pipeline steps, 0 tokens. `unit_backlog.py --unit <slug>` lists the `OPEN` backlog items that target the unit's files (read-only); `archive_audit.py --mode p12|plan` archives the Phase 1+2 reports and the Phase 3 plan (Sections 6 and 7); `close_audit_meta.py` does the Phase 4b backlog, plan and `audits/units.json` updates. The pipeline builds the index with `python3 scripts/build_index.py --workers 6`.

---

## 2. Google OKF Sayfa Kimlik Kartı Sözleşmesi

Ayrılmış dosyalar (`index.md` altındaki alt dizin indeksleri ve `log.md`) hariç tüm `wiki/` ve belge sayfaları geçerli YAML frontmatter ile başlar:

```yaml
---
type: source | entity | concept | index | note
title: "Okunabilir Başlık"
description: "Progressive disclosure için tek cümlelik özet."
resource: "nscad/..."
tags: [etiket-1, etiket-2]
authored_by: "build_index.py"
created: "YYYY-MM-DD"
updated: "YYYY-MM-DD"
source_commit: "<nscad git short hash>"
human_approved: false
---
```

- **İnsan Onayı Kuralı (`human_approved`)**: Scriptler ve ajanlar yeni/otomatik sayfalarda her zaman `human_approved: false` yazar; yalnızca insan onaylayıp `human_approved: true` yapabilir. Bir sayfanın frontmatter'ında `human_approved: true` varsa script veya ajan o sayfanın üzerine yazmaz.
- **Deterministik Tarih Kuralı**: Otomatik üretilen sayfalarda `updated` ve `source_commit` değerleri sistem saatinden değil `git log -1 -- nscad` çıktısından alınır; böylece aynı makine ve toolchain'de art arda çalıştırmalar **0 byte fark** verir.
- **Otomatik Blok Koruması**: `wiki/sources/mod-*.md` dosyalarındaki `<!-- AUTO-GENERATED:START -->` ve `<!-- AUTO-GENERATED:END -->` işaretçileri arasındaki içerik `build_index.py` tarafından güncellenir; işaretçilerin altındaki `## Sentez` notları korunur.

---

## 3. Zorunlu Kaynak Atıfları ve Link Biçimi

- `wiki/sources/`, `wiki/entities/` ve `wiki/concepts/` altındaki **Ana İddialar** maddelerinde her iddia `sembol + nscad/<yol>:<satır>` biçiminde doğrulanabilir kaynak referansı taşır. Kaynağı olmayan iddia cümlesi eklenmez.
- Tüm iç bağlantılar standart göreli Markdown linki (`[Başlık](yol/dosya.md)`) olarak yazılır; Obsidian, Git ve OKF araçlarıyla %100 taşınabilirdir.

---

## 4. Temel Wiki İşlemleri (`Ingest`, `Query`, `Lint`)

1. **`Ingest`**: `raw/` içine yeni bir kaynak eklendiğinde kaynak okunur (değiştirilmez), `wiki/sources/` altına özet sayfası eklenir, 2+ kaynakta geçen varlık/kavramlar `wiki/entities/` ve `wiki/concepts/` altında güncellenir, [index.md](index.md) ve [log.md](log.md) işlenir.
2. **`Query` (Progressive Disclosure)**: C++ dosyalarını taramadan önce [index.md](index.md) okunur; etki analizi veya çağrı zinciri için önce `python3 scripts/query_index.py` çalıştırılır, ardından yalnızca gereken `nscad/` satır aralığı okunur. Cevabı bulunamayan sorular [open-questions.md](open-questions.md) dosyasına eklenir.
3. **`Lint`**: `python3 scripts/lint_wiki.py --strict` çalıştırılır. Linter sayfaları sessizce düzenlemez; bulguları raporlar ve `--sync-open-questions` ile [open-questions.md](open-questions.md) içine işler.

---

## 5. Yasak Komutlar ve Dosya Değişikliği Kuralı

- Bu repoda şu komutların çalıştırılması kesinlikle yasaktır: `python3 -c`, `python3 -` (stdin), Python'a verilen heredoc (`<<`) veya here-string (`<<<`), `node -e`, `sed -i`, `perl -i` ve `--no-verify`.
- Dosya değişikliği yalnızca editör (dosya düzenleme aracı) ile veya `scripts/` altındaki gerçek bir script dosyası çalıştırılarak yapılır.

---

## 6. Denetim Çıktıları (`audits/`)

- Repo kökündeki `audits/` dizini, 1. Bölüm'deki üç wiki katmanından (`nscad/`+`raw/`, `wiki/`, `scripts/`) bağımsızdır; `lint_wiki.py` tarafından taranmaz ve `build_index.py` tarafından değiştirilmez.
- Dizin yapısı `audits/<konu>/<source_commit>/` biçimindedir (ör. `audits/mod-policy/8b747d5/`). Var olan bir klasörün üzerine asla yazılmaz; aynı `source_commit` üzerinde yeniden denetim yapılırsa ardışık sonek kullanılır (`8b747d5-2`, `8b747d5-3`, ...).
- Çapraz sorgu aşamasının onaylı çıktıları (`verify.md`, `verdict.md`), ait oldukları mevcut `audits/<konu>/<source_commit>/` klasörüne var olan dosyaların üzerine yazılmadan eklenir (aynı arşiv üzerinde çapraz sorgu tekrarlanırsa mevcut dosyaların üzerine yazılmaz, `verify-2.md` / `verdict-2.md` soneki kullanılır).
- Denetim ve çapraz sorgu ajanları çalışma sırasında repoya yazmaz; geçici çıktıları `/tmp/nscad-audit/<konu>/` altına üretir. Once `gate_phase.py post-p2` passes, moving the outputs into the permanent archive (report `.md` files and evidence source files; compiled binaries excluded) and rewriting the `/tmp` paths inside the reports are done without a human gate by the deterministic script `python3 scripts/archive_audit.py --mode p12` (a real script under `scripts/`, per Section 5).
- Onaylı her denetim arşivi (`audits/<konu>/<source_commit>/`), ilgili `wiki/sources/mod-<konu>.md` kartında `<!-- AUTO-GENERATED:END -->` işaretçisinin altındaki manuel `## Onaylı Denetimler` bölümüne göreli Markdown bağlantılarıyla (`internal.md`, `research.md`, `reproduce.md` ve tamamlandıkça `verify.md`, `verdict.md`) bağlanır (Faz 1 arşivleme adımının ayrılmaz parçası olarak hemen aynı adımda eklenir, Faz 2 beklenmez). Bu bölüm `build_index.py` tarafından korunur ve `lint_wiki.py` bozuk bağlantı denetiminden geçer. Yeniden denetimlerde tarafsızlığı korumak için iç denetçi ajanları `audits/` altındaki hiçbir dosyayı açmaz.

---

## 7. Aksiyon Takibi (`actions/`)

- Repo kökündeki `actions/` dizini (`actions/backlog.md`), 1. Bölüm'deki üç wiki katmanından ve 6. Bölüm'deki değişmez `audits/` kanıt arşivinden bağımsızdır; `lint_wiki.py` tarafından taranmaz ve `build_index.py` tarafından değiştirilmez.
- `actions/backlog.md`, tüm modüllerden süzülen tek merkezi yapılacaklar listesidir. Her onaylı çapraz sorgu sonrasında (`verdict.md` arşivlendikten sonra), ilgili modülden çıkan `DEFECT`, karar gerektiren `DESIGN_DECISION` ve `TEST_GAP` maddeleri kararlı kimliklerle (`ACT-<MODUL>-001`, ...) buraya eklenir; her satır hedef `nscad/<yol>:<satır>` konumuna, kaynak `verdict.md` dosyasına ve ilgili `wiki/sources/mod-<konu>.md` kartına göreli Markdown bağlantısı verir.
- Durum yaşam döngüsü: `OPEN` → `APPROVED` → `FIXED (<commit>)` veya `WONTFIX`.
- Denetim ve çapraz sorgu ajanları `actions/` altındaki hiçbir dosyaya yazmaz. `actions/backlog.md` is changed only by the deterministic scripts `scripts/archive_audit.py` (adds rows from `verdict.md` with autonomous statuses: in-unit `DEFECT`/`TEST_GAP` -> `APPROVED`, out-of-unit -> `OPEN`, in-unit `DESIGN_DECISION` from the orchestrator's decisions file; `--mode plan` sets the planned rows to `APPROVED`) and `scripts/close_audit_meta.py` (sets fixed rows to `FIXED (<commit>)`, completes the plan, marks the unit `AUDITED` in `audits/units.json`); the owner's explicit approval of the Phase 3 plan is required before any `nscad/` edit.
- Faz 4 (Uygulama) düzeltmeleri asıl `Unlimetless/nscad` deposuna değil, bu depodaki ikiz `NSCAD_WIKI/nscad/` kopyasına uygulanır ve derleme/test doğrulamaları repo dışındaki `/tmp/` altında yürütülür (`nscad/` içine `build/` bırakılmaz). Denetim, çapraz sorgu ve indeksleme ajanları için `nscad/` salt-okunur kalmaya devam eder; `nscad/` yalnızca sahibin açık onayıyla Faz 4 uygulamasında düzenlenir.

---

## 8. Yapay Zeka Eğitim Kaynağı Disiplini

- `NSCAD_WIKI` içindeki doğrulanmış `audits/` ve `actions/` çıktıları (ve Faz 5 ile depo köküne eklenen, aktif [lessons.md](lessons.md)), `nscad`, `format` ve web sistemi kesinleştikten sonra yapay zeka eğitimi (fine-tuning, LoRA, MoE uzmanlaştırma) için hammadde kaynak olarak kullanılacaktır.
- Bu nedenle tüm arşiv raporları (`internal.md`, `research.md`, `verify.md`, `verdict.md`), düzeltme planları (`actions/plan-*.md`), aksiyon kayıtları (`actions/backlog.md`) ve ders kayıtları ([lessons.md](lessons.md)) saf ASCII İngilizce, doğrulanabilir kaynak/satır atıflı, biçim açısından tutarlı, tekrarlanabilir ve gürültüsüz (dolgu metin, kanıtsız yorum veya gereksiz çıktı olmadan) tutulmak zorundadır.
- [lessons.md](lessons.md), `audits/` ve `actions/` içindeki doğrulanmış bulguları değişmez kimlikli (`LES-<MODUL>-NNN`) derslere damıtır; denetim ve plan ajanları yeni bir birime başlamadan önce okur. `python3 scripts/lint_wiki.py --strict`, dosyanın [index.md](index.md) üzerinden Obsidian grafiğine bağlı olduğunu (`[artifact-orphan]`), saf ASCII olduğunu (`[lessons-non-ascii]`) ve bağlantılarının kırık olmadığını (`[broken-links]`) mekanik olarak doğrular.
