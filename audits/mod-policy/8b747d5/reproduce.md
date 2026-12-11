# Yeniden Üretilebilirlik Notu — `mod-policy` (`8b747d5`)

Bu dosya, [internal.md](internal.md) içindeki C++ kanıtlarının derleme ve çalıştırma komutlarını belgeler.

- `umbrella.cpp`, `audit.cpp` ve `followup.cpp` dosyaları CMake çıktısı olan `nscad/version.hpp` başlığına ihtiyaç duyduğu için **`stub/` klasörü `-I` sırasıyla `nscad/include` klasöründen önce aranmalıdır** (`-I.../stub` → `-I.../nscad/include`).

---

## 1. Oturum Kaydındaki Birebir Komutlar

Aşağıdaki komutlar, iç denetçi (`t44`) oturum kaydından (`~/.grok/agent-host/sessions/45cc9a2e-c6eb-4fe7-94c1-4c8f69cfc7ff/session.sqlite`) salt-okunur `strings`/`grep` ile birebir alınmıştır:

1. `umbrella.cpp` söz dizimi kontrolü *(kayıtta, eksik `Bounds.cpp` nedeniyle başarısız olan ilk `audit.cpp` bağlama denemesiyle `&&` üzerinden tek komutta çalıştırılmıştı; `umbrella.cpp` kısmı `UMBRELLA_SYNTAX_OK` ile geçmişti)*:
   ```sh
   c++ -std=c++20 -fsyntax-only -fno-exceptions -fno-rtti -ffp-contract=off -I/tmp/nscad-audit/mod-policy/stub -I/Users/ibrahim/NSCAD_WIKI/nscad/include /tmp/nscad-audit/mod-policy/umbrella.cpp && echo UMBRELLA_SYNTAX_OK
   ```

2. `audit.cpp` (geçen son derleme ve çalıştırma komutu):
   ```sh
   c++ -std=c++20 -O2 -fno-exceptions -fno-rtti -ffp-contract=off -Wl,-dead_strip -I/tmp/nscad-audit/mod-policy/stub -I/Users/ibrahim/NSCAD_WIKI/nscad/include -I/Users/ibrahim/NSCAD_WIKI/nscad/src /tmp/nscad-audit/mod-policy/audit.cpp /Users/ibrahim/NSCAD_WIKI/nscad/src/geometry/Transform2D.cpp /Users/ibrahim/NSCAD_WIKI/nscad/src/geometry/Bounds.cpp -o /tmp/nscad-audit/mod-policy/audit && /tmp/nscad-audit/mod-policy/audit
   ```

3. `followup.cpp` (derleme ve çalıştırma komutu):
   ```sh
   c++ -std=c++20 -O2 -fno-exceptions -fno-rtti -ffp-contract=off -Wl,-dead_strip -I/tmp/nscad-audit/mod-policy/stub -I/Users/ibrahim/NSCAD_WIKI/nscad/include -I/Users/ibrahim/NSCAD_WIKI/nscad/src /tmp/nscad-audit/mod-policy/followup.cpp /Users/ibrahim/NSCAD_WIKI/nscad/src/geometry/Transform2D.cpp /Users/ibrahim/NSCAD_WIKI/nscad/src/geometry/Bounds.cpp -o /tmp/nscad-audit/mod-policy/followup && /tmp/nscad-audit/mod-policy/followup
   ```

---

## 2. Kalıcı Arşiv İçin Uyarlanmış Komutlar (`audits/mod-policy/8b747d5/`)

Yukarıdaki komutlarla aynı bayraklar ve `-I` sırası (`stub/` → `nscad/include`) korunarak yalnızca dosya yolları repo kökündeki `audits/mod-policy/8b747d5/` ve göreli `nscad/` yollarına uyarlanmıştır. Derlenmiş ikili dosyalar repoyu kirletmemek için `/tmp/nscad-repro-mod-policy/` altına yazılır (repo kökünden çalıştırılır):

```sh
mkdir -p /tmp/nscad-repro-mod-policy

c++ -std=c++20 -fsyntax-only -fno-exceptions -fno-rtti -ffp-contract=off \
  -Iaudits/mod-policy/8b747d5/stub -Inscad/include \
  audits/mod-policy/8b747d5/umbrella.cpp && echo UMBRELLA_SYNTAX_OK

c++ -std=c++20 -O2 -fno-exceptions -fno-rtti -ffp-contract=off -Wl,-dead_strip \
  -Iaudits/mod-policy/8b747d5/stub -Inscad/include -Inscad/src \
  audits/mod-policy/8b747d5/audit.cpp \
  nscad/src/geometry/Transform2D.cpp nscad/src/geometry/Bounds.cpp \
  -o /tmp/nscad-repro-mod-policy/audit && /tmp/nscad-repro-mod-policy/audit

c++ -std=c++20 -O2 -fno-exceptions -fno-rtti -ffp-contract=off -Wl,-dead_strip \
  -Iaudits/mod-policy/8b747d5/stub -Inscad/include -Inscad/src \
  audits/mod-policy/8b747d5/followup.cpp \
  nscad/src/geometry/Transform2D.cpp nscad/src/geometry/Bounds.cpp \
  -o /tmp/nscad-repro-mod-policy/followup && /tmp/nscad-repro-mod-policy/followup
```
