#!/usr/bin/env bash
# tools/lint_srp.sh
# Responsibility-aware lint (v0.4.0 follow-up, 2026-09-11).
#
# Single Responsibility Principle (SRP-primary, line-count secondary):
#   1. Each .cpp file should declare its responsibility in a header comment
#      block at the top of the file.
#   2. Each file should own EXACTLY ONE responsibility.
#   3. Line count is a soft-rail signal, not a hard rule.
#
# What this script does:
#   - Parses the first ~15 lines of every .cpp file looking for a
#     "responsibility" comment (// ... ) and reports it.
#   - Reports file size vs soft-rail (200 = INFO, 350 = WARN).
#   - Lists which files have NO clear responsibility declaration.
#   - Prints a PR review checklist.
#
# What this script does NOT do:
#   - Detect mixed responsibilities (that requires human review of the body).
#   - Hard-block on anything (always exit 0; SRP is a human judgment call).
#
# Skip build/, dist/, .git/, third_party/.

set -euo pipefail

# Location-independent: resolve the kernel root (same pattern as
# lint_domain_neutrality.sh). CI runners may invoke this script from the
# repository root; cd-ing into KERNEL_DIR keeps the scan paths, the
# whitelist matching, and the kernel-relative output format stable from
# any working directory.
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
KERNEL_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
cd "$KERNEL_DIR"

INFO_THRESHOLD=200
WARN_THRESHOLD=350

# [v0.5.0 KSPRINT-10] Optional whitelist of files exempt from the soft-rail
# warning (e.g. legacy code accepted under a documented exception). One
# path per line; lines starting with '#' are comments. Use
#   --whitelist tools/srp_whitelist.txt
# from the kernel/ directory.
WHITELIST_FILE=""
while [[ $# -gt 0 ]]; do
    case "$1" in
        --whitelist) WHITELIST_FILE="$2"; shift 2 ;;
        *) shift ;;
    esac
done

is_whitelisted() {
    local target="$1"
    [[ -n "$WHITELIST_FILE" && -f "$WHITELIST_FILE" ]] && grep -q "^[[:space:]]*${target}[[:space:]]*$" "$WHITELIST_FILE" 2>/dev/null
}

RED=$'\033[0;31m'
YEL=$'\033[0;33m'
GRN=$'\033[0;32m'
CYA=$'\033[0;36m'
RST=$'\033[0m'

# Counters
WARN_COUNT=0
INFO_COUNT=0
UNDECLARED=0
DECLARED=0

printf "${CYA}=== SRP / Responsibility Lint (v0.4.0+) ===${RST}\n"
printf "${CYA}Single Responsibility Principle (SRP-primary, line-count secondary).${RST}\n\n"

# Files under src/ - production code only (tests have separate lint)
FILES=$(find src -type f \
    \( -name '*.cpp' -o -name '*.hpp' \) \
    -not -path '*/build/*' -not -path '*/dist/*' 2>/dev/null | sort)

if [[ -z "$FILES" ]]; then
    printf "${RED}No source files found.${RST}\n"
    exit 0
fi

printf "${CYA}%s | %4s | %s${RST}\n" "File" "Lines" "Responsibility (from header)"
printf "${CYA}%s | %s | %s${RST}\n" "----" "-----" "--------------------------------"

for f in $FILES; do
    [[ ! -f "$f" ]] && continue
    lines=$(wc -l < "$f")

    # Extract responsibility: look for the first 15 non-empty header lines.
    # A responsibility comment typically looks like:
    #   // NSCAD 2D CAD Kernel - <RESPONSIBILITY>.
    #   // Some descriptive line about the responsibility.
    responsibility=$(awk '
        NR <= 15 && /^\/\// {
            sub(/^\/\/ */, "")
            gsub(/^NSCAD 2D CAD Kernel .*[---] */, "")
            gsub(/^PHASE [A-Z]\.[0-9].*[---] */, "")
            if (length($0) > 0) { print; exit }
        }
    ' "$f" | head -c 60)

    if [[ -z "$responsibility" ]]; then
        printf "${RED}%-50s${RST} | %4d | ${RED}<<NO DECLARATION>>${RST}\n" "$f" "$lines"
        UNDECLARED=$((UNDECLARED + 1))
    else
        DECLARED=$((DECLARED + 1))
        if [[ "$lines" -gt "$WARN_THRESHOLD" ]]; then
            if is_whitelisted "$f"; then
                # [v0.5.0 KSPRINT-10] Soft-rail warn is exempt per whitelist.
                printf "%-50s | ${CYA}%4d${RST} | %s ${CYA}(whitelisted)${RST}\n" \
                       "$f" "$lines" "$responsibility"
                INFO_COUNT=$((INFO_COUNT + 1))  # count as informational, not a warn
            else
                printf "%-50s | ${YEL}%4d${RST} | %s\n" "$f" "$lines" "$responsibility"
                WARN_COUNT=$((WARN_COUNT + 1))
            fi
        elif [[ "$lines" -gt "$INFO_THRESHOLD" ]]; then
            printf "%-50s | %4d | %s\n" "$f" "$lines" "$responsibility"
            INFO_COUNT=$((INFO_COUNT + 1))
        else
            printf "${GRN}%-50s${RST} | %4d | %s\n" "$f" "$lines" "$responsibility"
        fi
    fi
done

# Summary
printf "\n${CYA}=== Summary ===${RST}\n"
printf "Files scanned:     %d\n" "$(echo "$FILES" | wc -l)"
printf "Declared:          %d ${GRN}OK${RST}\n" "$DECLARED"
if [[ "$UNDECLARED" -gt 0 ]]; then
    printf "Undeclared:        %d ${RED}FIX${RST} (add a responsibility comment)\n" "$UNDECLARED"
else
    printf "Undeclared:        0 ${GRN}OK${RST}\n"
fi
if [[ "$WARN_COUNT" -gt 0 ]]; then
    printf "Soft-rail warns:   %d ${YEL}review SRP per Section4.1${RST}\n" "$WARN_COUNT"
else
    printf "Soft-rail warns:   0 ${GRN}OK${RST}\n"
fi
if [[ "$INFO_COUNT" -gt 0 ]]; then
    printf "Mature files:      %d (mature but not over soft-rail)\n" "$INFO_COUNT"
fi

# PR review checklist
printf "\n${CYA}=== PR Review Checklist (per Section4.5) ===${RST}\n"
cat <<'EOF'
1. Does the file's responsibility match its function set?
2. Did the new code fit an existing responsibility, or does it warrant
   a new file?
3. If a file grew past 350 lines, did you identify the second
   responsibility and split it out?
4. If you split, did the new file get its own header responsibility
   comment?
EOF

# Always exit 0 - SRP is a human judgment, not a hard rule
exit 0

