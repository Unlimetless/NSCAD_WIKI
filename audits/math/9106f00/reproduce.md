# Reproduction Note -- `math` (`9106f00`)

This file documents the exact compile, run, and oracle commands for the evidence in [internal.md](internal.md) (source commit `9106f00`).

- Sources archived under `audits/math/9106f00/` (no compiled binaries): `measure_math.cpp`, `ref_oracle.py`, `fp_canary.cpp`, and `stub/nscad/version.hpp`.
- Include order: pass `nscad/include` first, `nscad/src` second, and `stub` LAST. `stub` supplies only `nscad/version.hpp` (included via `angle_reduce.hpp` -> `geometry.hpp`) so it must stay last and never shadow any real `nscad` header.

---

## 1. Original Phase 1 Audit Commands

Copied verbatim from the Phase 1 internal audit run under `/tmp/nscad-audit/math/` and `/tmp/nscad-audit-bin-math/`:

1. Shipping-flag measurement (`-ffp-contract=off`) and 80-digit decimal oracle:
   ```sh
   clang++ -std=c++20 -O2 -ffp-contract=off \
     -I/Users/ibrahim/NSCAD_WIKI/nscad/include \
     -I/Users/ibrahim/NSCAD_WIKI/nscad/src \
     -I/tmp/nscad-audit/math/stub \
     /tmp/nscad-audit/math/measure_math.cpp \
     /Users/ibrahim/NSCAD_WIKI/nscad/src/math/Hypot.cpp \
     /Users/ibrahim/NSCAD_WIKI/nscad/src/math/TrigArc.cpp \
     /Users/ibrahim/NSCAD_WIKI/nscad/src/math/TrigInverse.cpp \
     /Users/ibrahim/NSCAD_WIKI/nscad/src/math/TrigSinCos.cpp \
     /Users/ibrahim/NSCAD_WIKI/nscad/src/math/TrigTan.cpp \
     -o /tmp/nscad-audit-bin-math/measure_math_off

   /tmp/nscad-audit-bin-math/measure_math_off /tmp/nscad-audit-bin-math/samples.tsv
   python3 /tmp/nscad-audit/math/ref_oracle.py /tmp/nscad-audit-bin-math/samples.tsv
   ```

2. Contraction comparison (`-ffp-contract=on`):
   ```sh
   clang++ -std=c++20 -O2 -ffp-contract=on \
     -I/Users/ibrahim/NSCAD_WIKI/nscad/include \
     -I/Users/ibrahim/NSCAD_WIKI/nscad/src \
     -I/tmp/nscad-audit/math/stub \
     /tmp/nscad-audit/math/measure_math.cpp \
     /Users/ibrahim/NSCAD_WIKI/nscad/src/math/Hypot.cpp \
     /Users/ibrahim/NSCAD_WIKI/nscad/src/math/TrigArc.cpp \
     /Users/ibrahim/NSCAD_WIKI/nscad/src/math/TrigInverse.cpp \
     /Users/ibrahim/NSCAD_WIKI/nscad/src/math/TrigSinCos.cpp \
     /Users/ibrahim/NSCAD_WIKI/nscad/src/math/TrigTan.cpp \
     -o /tmp/nscad-audit-bin-math/measure_math_on

   /tmp/nscad-audit-bin-math/measure_math_on -
   ```

3. FP contraction canaries:
   ```sh
   clang++ -std=c++20 -O2 -ffp-contract=off /tmp/nscad-audit/math/fp_canary.cpp -o /tmp/nscad-audit-bin-math/canary_off
   clang++ -std=c++20 -O2 -ffp-contract=on /tmp/nscad-audit/math/fp_canary.cpp -o /tmp/nscad-audit-bin-math/canary_on
   clang++ -std=c++20 -O2 -ffp-contract=on -DNSCAD_AUDIT_GUARD /tmp/nscad-audit/math/fp_canary.cpp -o /tmp/nscad-audit-bin-math/canary_guard_on
   clang++ -std=c++20 -O2 -ffp-contract=fast /tmp/nscad-audit/math/fp_canary.cpp -o /tmp/nscad-audit-bin-math/canary_fast
   clang++ -std=c++20 -O2 -ffp-contract=fast -DNSCAD_AUDIT_GUARD /tmp/nscad-audit/math/fp_canary.cpp -o /tmp/nscad-audit-bin-math/canary_guard_fast
   ```

---

## 2. Archived Replay Commands (`audits/math/9106f00/`)

Run from the repository root (`NSCAD_WIKI`). Flags and include order match Section 1; all compiled binaries and outputs are written strictly under `/tmp/nscad-repro-math-9106f00/` so the repository stays clean:

```sh
mkdir -p /tmp/nscad-repro-math-9106f00

clang++ -std=c++20 -O2 -ffp-contract=off \
  -Inscad/include \
  -Inscad/src \
  -Iaudits/math/9106f00/stub \
  audits/math/9106f00/measure_math.cpp \
  nscad/src/math/Hypot.cpp \
  nscad/src/math/TrigArc.cpp \
  nscad/src/math/TrigInverse.cpp \
  nscad/src/math/TrigSinCos.cpp \
  nscad/src/math/TrigTan.cpp \
  -o /tmp/nscad-repro-math-9106f00/measure_math_off

/tmp/nscad-repro-math-9106f00/measure_math_off /tmp/nscad-repro-math-9106f00/samples.tsv
python3 audits/math/9106f00/ref_oracle.py /tmp/nscad-repro-math-9106f00/samples.tsv

clang++ -std=c++20 -O2 -ffp-contract=on \
  -Inscad/include \
  -Inscad/src \
  -Iaudits/math/9106f00/stub \
  audits/math/9106f00/measure_math.cpp \
  nscad/src/math/Hypot.cpp \
  nscad/src/math/TrigArc.cpp \
  nscad/src/math/TrigInverse.cpp \
  nscad/src/math/TrigSinCos.cpp \
  nscad/src/math/TrigTan.cpp \
  -o /tmp/nscad-repro-math-9106f00/measure_math_on

# Note: passing "-" (Section 1 verbatim) leaves tsv=nullptr in measure_math.cpp:614 and triggers
# SIGSEGV (exit 139) at measure_math.cpp:580 after flushing the first 4096 bytes (reproducing
# the original Phase 1 measure_on.txt byte for byte). Passing a writable path exits 0 cleanly:
/tmp/nscad-repro-math-9106f00/measure_math_on /tmp/nscad-repro-math-9106f00/samples_on.tsv

clang++ -std=c++20 -O2 -ffp-contract=off audits/math/9106f00/fp_canary.cpp -o /tmp/nscad-repro-math-9106f00/canary_off
clang++ -std=c++20 -O2 -ffp-contract=on audits/math/9106f00/fp_canary.cpp -o /tmp/nscad-repro-math-9106f00/canary_on
clang++ -std=c++20 -O2 -ffp-contract=on -DNSCAD_AUDIT_GUARD audits/math/9106f00/fp_canary.cpp -o /tmp/nscad-repro-math-9106f00/canary_guard_on
clang++ -std=c++20 -O2 -ffp-contract=fast audits/math/9106f00/fp_canary.cpp -o /tmp/nscad-repro-math-9106f00/canary_fast
clang++ -std=c++20 -O2 -ffp-contract=fast -DNSCAD_AUDIT_GUARD audits/math/9106f00/fp_canary.cpp -o /tmp/nscad-repro-math-9106f00/canary_guard_fast

/tmp/nscad-repro-math-9106f00/canary_off
/tmp/nscad-repro-math-9106f00/canary_on
/tmp/nscad-repro-math-9106f00/canary_guard_on
/tmp/nscad-repro-math-9106f00/canary_fast
/tmp/nscad-repro-math-9106f00/canary_guard_fast
```
