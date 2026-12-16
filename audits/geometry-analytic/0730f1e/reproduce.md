# Reproduce geometry-analytic

source_commit: 0730f1e (0730f1edb77cc13ee421e13155bc304918eae9c5, git log -1 --format=%h -- nscad).

Compiler: Apple clang version 21.0.0 (clang-2100.1.1.101), arch arm64, C++20.
Flags (from each evidence header): -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Wfloat-equal -Werror -ffp-contract=off -Wdouble-promotion -Wold-style-cast -Wnull-dereference -Wcast-align -Wimplicit-fallthrough -Wunreachable-code -Wextra-semi -Wcomma -Wshorten-64-to-32 -fno-exceptions -fno-rtti, plus -O0 or -O2.
Kernel archive and both opt-level libraries live under /tmp/nscad-evidence/0730f1edb77cc13ee421e13155bc304918eae9c5/. No binary is stored under audits/geometry-analytic/0730f1e/.

Driver sources written by hand under /tmp/ga-probes/ and copied by run_probe.py into evidence/src/:
- ga_meas.cpp
- ga_args.cpp
- ga_rest.cpp
- ga_caller.cpp

Reference specs (under /tmp/ga-probes/, never under evidence/):
- ga_ref.json
- ga_angles.json

## Commands

python3 scripts/run_probe.py --driver /tmp/ga-probes/ga_meas.cpp --evidence-dir audits/geometry-analytic/0730f1e/evidence --name ga_meas

python3 scripts/run_probe.py --driver /tmp/ga-probes/ga_args.cpp --evidence-dir audits/geometry-analytic/0730f1e/evidence --name ga_args

python3 scripts/run_probe.py --driver /tmp/ga-probes/ga_rest.cpp --evidence-dir audits/geometry-analytic/0730f1e/evidence --name ga_rest

python3 scripts/run_probe.py --driver /tmp/ga-probes/ga_caller.cpp --evidence-dir audits/geometry-analytic/0730f1e/evidence --name ga_caller

python3 scripts/ref_oracle.py --spec /tmp/ga-probes/ga_ref.json --evidence-dir audits/geometry-analytic/0730f1e/evidence --name ga_ref

python3 scripts/ref_oracle.py --spec /tmp/ga-probes/ga_angles.json --evidence-dir audits/geometry-analytic/0730f1e/evidence --name ga_angles

Each probe .commands.txt lists, in order: git archive of nscad at 0730f1edb77cc13ee421e13155bc304918eae9c5, cmake -S ... -B build-O0 with -DCMAKE_CXX_FLAGS=-O0, cmake --build ... --target kernel, /usr/bin/c++ of the driver against libnscad_kernel.a, the probe binary (timeout 60s), then the same four steps for -O2. See evidence/ga_meas.commands.txt, evidence/ga_args.commands.txt, evidence/ga_rest.commands.txt and evidence/ga_caller.commands.txt.

## Observed outputs

All four probes: status EXIT 0 at -O0 and -O2, compare result IDENTICAL.
- ga_meas stdout lines 13-233. Shallow lines and segments return 0 and keep the sentinel. Clear 20 m crossing returns (50000000, 0). Past-long segment hits and clamps to (100000000, 0) with t=1.0000005000000001. Past-short misses with t=1.00006103515625. Circle-circle near-tangent count 1. Line-circle matching near-tangent count 2 and w^2 error 0. Bulge -1 midpoint (0.5, 0.5) while is_angle_on_arc of that midpoint is 0 and intersect_line_arc returns (0.5, -0.5). normalize_angle(1e7) = 2.7075436367120531. Clip of a NaN box returns intersects 1 and exit (2, 0.5). segments_overlap of an Inf or NaN endpoint returns 1. closest of +Inf returns (1, 0). extend of (0,0)-(1e200,1e200) by 1 returns the inputs. tessellate_bulge at R from chord 2e8, error 1e-9, returns 17 points and sagitta 481527.33278033137.
- ga_args stdout lines 13-753. Per-argument classes for every public Geometry function, plus the quarter-bulge block at lines 746-753 (midpoint above the chord, is_angle_on_arc of the midpoint is 0).
- ga_rest stdout lines 13-37. intersect_line_arc p2 and center classes, and tessellate_polyline error classes. Non-finite p2 or center: false, count 0, sentinel 7.25 kept. Polyline error 1e-9 on the unit chord returns n=258.
- ga_caller stdout lines 13-14. tessellate_polyline of (0,0)-(2e8,0), bulge 1, error 1e-9 returns 17 points with both endpoints exact.

Reference:
- ga_ref.ref.txt: 41 cases; 46 WITHIN, 5 OUTSIDE, 2 MATCH, 1 MISMATCH. OUTSIDE: past-long x by 50 m; circle-circle near count MISMATCH (ref 2, measured 1) and left_y by 1.72633 m; gap left_y and right_y by 1.25e-5 m; normalize_angle(1e7) mod 2pi by 3.89817e-10 rad. The same 1e7 value matches the rounded double 2pi (ulp 0).
- ga_angles.ref.txt: mpmath 1.3.0. Positive sweep, start angle and arc length WITHIN (ulp 0). Negative sweep OUTSIDE by 2pi because the oracle prints +pi against the kernel's -pi. That OUTSIDE is the oracle sign, not a kernel miss: bulge_arc direction for bulge=-1 is cw and the midpoint matches.

## Evidence stems

ga_meas, ga_args, ga_rest, ga_caller, ga_ref, ga_angles.
