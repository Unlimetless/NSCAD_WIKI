# Yeniden Üretilebilirlik Notu — `mod-policy` (`8b747d5-2`)

Bu dosya, [internal.md](internal.md) içindeki C++ kanıtlarının derleme ve çalıştırma komutlarını belgeler.

- `policy_audit.cpp` dosyası ek bir stub başlığa ihtiyaç duymaz (yalnızca `-Inscad/include`).
- `kernel_umbrella.cpp` ve `umbrella_semantic.cpp` dosyaları CMake çıktısı olan `nscad/version.hpp` başlığına ihtiyaç duyar; bu çalıştırmada `stub/` yalnızca `nscad/version.hpp` sağladığı için `-Inscad/include` birinci, `-I.../stub` ikinci sırada verilmiştir.

---

## 1. Denetimdeki Birebir Komutlar

Aşağıdaki komutlar, iç denetçi tarafından yazılan [internal.md](internal.md) raporunun `## Reproduce` bölümündeki kayıttan birebir alınmıştır:

1. `policy_audit.cpp`:
   ```sh
   clang++ -std=c++20 -ffp-contract=off -fno-fast-math -fno-exceptions -fno-rtti -O2 -Wall -Wextra \
     -I/Users/ibrahim/NSCAD_WIKI/nscad/include \
     -o /tmp/policy_audit_bin /tmp/nscad-audit/mod-policy/policy_audit.cpp
   /tmp/policy_audit_bin > /tmp/nscad-audit/mod-policy/policy_audit.out.txt
   ```

2. `kernel_umbrella.cpp`:
   ```sh
   clang++ -std=c++20 -ffp-contract=off -fno-fast-math -fno-exceptions -fno-rtti -O2 -Wall -Wextra \
     -I/Users/ibrahim/NSCAD_WIKI/nscad/include \
     -I/tmp/nscad-audit/mod-policy/stub \
     -o /tmp/kernel_umbrella_bin /tmp/nscad-audit/mod-policy/kernel_umbrella.cpp
   /tmp/kernel_umbrella_bin
   ```

3. `umbrella_semantic.cpp` (`-c` derleme kontrolü, `internal.md:241`):
   ```sh
   clang++ -std=c++20 -ffp-contract=off -fno-fast-math -fno-exceptions -fno-rtti -O2 -Wall -Wextra -c \
     -I/Users/ibrahim/NSCAD_WIKI/nscad/include \
     -I/tmp/nscad-audit/mod-policy/stub \
     /tmp/nscad-audit/mod-policy/umbrella_semantic.cpp -o /tmp/umbrella_semantic.o
   ```

---

## 2. Kalıcı Arşiv İçin Uyarlanmış Komutlar (`audits/mod-policy/8b747d5-2/`)

Yukarıdaki komutlarla aynı bayraklar ve `-I` sırası korunarak dosya yolları repo kökündeki `audits/mod-policy/8b747d5-2/` ve göreli `nscad/` yollarına uyarlanmıştır. Derlenmiş ikili ve çıktı dosyaları repoyu kirletmemek için `/tmp/nscad-repro-mod-policy-2/` altına yazılır (repo kökünden çalıştırılır):

```sh
mkdir -p /tmp/nscad-repro-mod-policy-2

clang++ -std=c++20 -ffp-contract=off -fno-fast-math -fno-exceptions -fno-rtti -O2 -Wall -Wextra \
  -Inscad/include \
  -o /tmp/nscad-repro-mod-policy-2/policy_audit_bin audits/mod-policy/8b747d5-2/policy_audit.cpp
/tmp/nscad-repro-mod-policy-2/policy_audit_bin > /tmp/nscad-repro-mod-policy-2/policy_audit.out.txt
diff -u audits/mod-policy/8b747d5-2/policy_audit.out.txt /tmp/nscad-repro-mod-policy-2/policy_audit.out.txt

clang++ -std=c++20 -ffp-contract=off -fno-fast-math -fno-exceptions -fno-rtti -O2 -Wall -Wextra \
  -Inscad/include \
  -Iaudits/mod-policy/8b747d5-2/stub \
  -o /tmp/nscad-repro-mod-policy-2/kernel_umbrella_bin audits/mod-policy/8b747d5-2/kernel_umbrella.cpp
/tmp/nscad-repro-mod-policy-2/kernel_umbrella_bin

clang++ -std=c++20 -ffp-contract=off -fno-fast-math -fno-exceptions -fno-rtti -O2 -Wall -Wextra -c \
  -Inscad/include \
  -Iaudits/mod-policy/8b747d5-2/stub \
  audits/mod-policy/8b747d5-2/umbrella_semantic.cpp -o /tmp/nscad-repro-mod-policy-2/umbrella_semantic.o
```
