#!/bin/bash
set -eu
ROOT="/Users/ibrahim/NSCAD_WIKI/nscad"
STUB="/tmp/nscad-audit/transform2d/include"
OUT="/tmp/nscad-audit/transform2d"
INC=(-I "$STUB" -I "$ROOT/include" -I "$ROOT/src")
KERN=(
  -std=c++20 -ffp-contract=off -fno-exceptions -fno-rtti
  -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow
  -Wfloat-equal -Werror -Wdouble-promotion -Wold-style-cast
  -Wnull-dereference -Wcast-align -Wimplicit-fallthrough
  -Wunreachable-code -Wextra-semi -Wcomma -Wshorten-64-to-32
)
DRV=(-std=c++20 -ffp-contract=off -fno-exceptions -fno-rtti)
compile_one() {
  local opt="$1"
  clang++ "${KERN[@]}" "$opt" "${INC[@]}" -c "$ROOT/src/geometry/Transform2D.cpp" -o "$OUT/Transform2D${opt}.o"
  clang++ "${KERN[@]}" "$opt" "${INC[@]}" -c "$ROOT/src/geometry/Bounds.cpp" -o "$OUT/Bounds${opt}.o"
  clang++ "${KERN[@]}" "$opt" "${INC[@]}" -c "$ROOT/src/math/TrigSinCos.cpp" -o "$OUT/TrigSinCos${opt}.o"
  clang++ "${DRV[@]}" "$opt" "${INC[@]}" "$OUT/driver.cpp" \
    "$OUT/Transform2D${opt}.o" "$OUT/Bounds${opt}.o" "$OUT/TrigSinCos${opt}.o" -o "$OUT/driver${opt}"
}
compile_one -O2
compile_one -O0
echo COMPILE_OK
