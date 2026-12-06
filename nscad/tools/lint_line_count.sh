#!/usr/bin/env bash
# tools/lint_line_count.sh
# Soft-rail file size warning (v0.4.0 follow-up, 2026-09-11).
#
# Single Responsibility Principle (SRP-primary, line-count secondary):
#   - 200+ lines: [INFO] - file is "mature"; review responsibility header
#   - 350+ lines: [WARN] - strong signal that SRP may be violated; check Section4.1
#   - This script NEVER hard-blocks (always exit 0). The 350-line cap was
#     demoted from HARD rule to soft-rail because it caught the symptom
#     (file size) but missed the cause (mixed responsibilities).
#
# For responsibility-aware linting, see tools/lint_srp.sh.
#
# Skip build/, dist/, .git/, third_party/.

set -euo pipefail

# Location-independent: resolve the kernel root (same pattern as
# lint_domain_neutrality.sh). CI runners may invoke this script from the
# repository root; cd-ing into KERNEL_DIR keeps the scan paths and the
# kernel-relative output format stable from any working directory.
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
KERNEL_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
cd "$KERNEL_DIR"

INFO_THRESHOLD=200
WARN_THRESHOLD=350
WARN_COUNT=0
INFO_COUNT=0

# Files under src/, include/, tests/ - code only.
# Use find (no globstar - works on macOS bash 3.2+).
FILES=$(find src include tests -type f \
    \( -name '*.cpp' -o -name '*.hpp' -o -name '*.h' \) \
    -not -path '*/build/*' -not -path '*/dist/*' -not -path '*/CMakeFiles/*' 2>/dev/null || true)

for f in $FILES; do
    [[ ! -f "$f" ]] && continue
    lines=$(wc -l < "$f")
    if [[ "$lines" -gt "$WARN_THRESHOLD" ]]; then
        printf '  [WARN] %s: %d lines (>%d soft-rail) - review SRP per Section4.1\n' \
            "$f" "$lines" "$WARN_THRESHOLD"
        WARN_COUNT=$((WARN_COUNT + 1))
    elif [[ "$lines" -gt "$INFO_THRESHOLD" ]]; then
        printf '  [INFO] %s: %d lines (>%d) - file is mature\n' \
            "$f" "$lines" "$INFO_THRESHOLD"
        INFO_COUNT=$((INFO_COUNT + 1))
    fi
done

printf '\nLine-count soft-rail summary: %d warnings, %d info notes. Always exit 0.\n' \
    "$WARN_COUNT" "$INFO_COUNT"

# SRP-primary rule: NEVER hard-block. This script only reports.
exit 0


