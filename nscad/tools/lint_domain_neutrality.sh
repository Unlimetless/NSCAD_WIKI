#!/usr/bin/env bash
# tools/lint_domain_neutrality.sh
# Domain Neutrality Guardrail (K-7.1, 2026-09-24)
#
# Strictly enforces the Kernel's North Star:
#   The kernel is pure mathematics and geometry (2D CAD engine).
#   Zero municipal, cadastral, architectural, or domain concepts
#   ("parcel", "building", "setback", "cadastre", "zoning", "wall", "room").
#   Universal engineering symbols (diameter, degree, plus-minus, m^2) are allowed.
#   Industry CAD acronym ODA (Open Design Alliance) is allowed.
#
# Hard-blocks with exit code 1 if any domain violation is detected.

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
KERNEL_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"

CYA='\033[0;36m'
RED='\033[0;31m'
GRN='\033[0;32m'
RST='\033[0m'

printf "${CYA}=== Domain Neutrality Guardrail (K-7.1) ===${RST}\n"
printf "Scanning include/, src/, tests/, tools/ and tests/**/*.json for municipal/cadastral/architectural domain leaks...\n\n"

python3 - "$KERNEL_DIR" "$@" << 'EOF'
import os
import re
import sys

KERNEL_DIR = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else os.getcwd()

# Prohibited domain terms (case-insensitive regex patterns)
DOMAIN_PATTERNS = [
    (r'\bparcel[s]?\b', 'Cadastral parcel (use geometric polygon/boundary)'),
    (r'\bbuilding[s]?\b', 'Architectural building term (use entity/mesh)'),
    (r'\bcadastr[a-z]*\b', 'Cadastral term (domain leak)'),
    (r'\bsetback[s]?\b', 'Zoning setback term (use geometric offset/margin)'),
    (r'\bmunicipal[a-z]*\b', 'Municipal term (domain leak)'),
    (r'\bzoning\b', 'Zoning term (domain leak)'),
    (r'\broom[s]?\b', 'Architectural room term (domain leak)'),
    (r'\bwall[s]?\b', 'Architectural wall term (domain leak)'),
    (r'\bdoor[s]?\b', 'Architectural door term (domain leak)'),
    (r'\bstaircase\b', 'Architectural stair term (domain leak)'),
    (r'\bstair[s]?\b', 'Architectural stair term (domain leak)'),
    (r'\bcorridor[s]?\b', 'Architectural corridor term (domain leak)'),
    (r'\bfurniture\b', 'Architectural furniture term (domain leak)'),
    (r'\bkitchen\b', 'Architectural room term (domain leak)'),
    (r'\bbathroom\b', 'Architectural room term (domain leak)'),
    (r'\bbedroom\b', 'Architectural room term (domain leak)'),
    (r'\bbalcony\b', 'Architectural balcony term (domain leak)'),
    (r'\bfacade\b', 'Architectural facade term (domain leak)'),
    (r'\broof[s]?\b', 'Architectural roof term (domain leak)'),
    (r'\bstorey[s]?\b', 'Architectural storey term (domain leak)'),
    (r'\bsalon\b', 'Architectural room term (domain leak)'),
    (r'\barchitectural\b', 'Architectural domain term (domain leak)'),
    (r'\bduvar\b', 'Non-English domain term (domain leak)'),
    (r'\bkapi\b', 'Non-English domain term (domain leak)'),
    (r'\bpencere\b', 'Non-English domain term (domain leak)'),
    (r'\boda\b', 'Non-English domain term (domain leak)'),
    (r'\bkat\b', 'Non-English domain term (domain leak)'),
    (r'\bmerdiven\b', 'Non-English domain term (domain leak)'),
    (r'\bkolon\b', 'Non-English domain term (domain leak)'),
    (r'\bkiris\b', 'Non-English domain term (domain leak)'),
    (r'\bdoseme\b', 'Non-English domain term (domain leak)'),
    (r'\bcati\b', 'Non-English domain term (domain leak)'),
    (r'\btarama\b', 'Non-English domain term (domain leak)'),
    (r'\bkesik\b', 'Non-English domain term (domain leak)'),
    (r'\bmimari\b', 'Non-English domain term (domain leak)'),
    (r'\byangin\b', 'Non-English domain term (domain leak)'),
    (r'\bkemer\b', 'Non-English domain term (domain leak)'),
    (r'\bbaslik\b', 'Non-English domain term (domain leak)'),
    (r'\byukseklik\b', 'Non-English domain term (domain leak)'),
    (r'\bbuyuk\b', 'Non-English domain term (domain leak)'),
    (r'\bgrup\b', 'Non-English domain term (domain leak)'),
    (r'\bolcu\b', 'Non-English domain term (domain leak)'),
    (r'\bgiriniz\b', 'Non-English domain term (domain leak)'),
    (r'\bzemin\b', 'Non-English domain term (domain leak)'),
    (r'\btavan\b', 'Non-English domain term (domain leak)'),
    (r'\bbina\b', 'Non-English domain term (domain leak)'),
    (r'\bkatman\b', 'Non-English domain term (domain leak)'),
    (r'\bcizgi\b', 'Non-English domain term (domain leak)'),
    (r'\byazi\b', 'Non-English domain term (domain leak)')
]

compiled_patterns = [(re.compile(pat, re.IGNORECASE), reason) for pat, reason in DOMAIN_PATTERNS]
IDENT = re.compile(r'[A-Za-z_][A-Za-z0-9_]*')
CAMEL = re.compile(r'[A-Z]+(?=[A-Z][a-z])|[A-Z]?[a-z]+|[A-Z]+|[0-9]+')

def identifier_subwords(line):
    words = []
    for ident in IDENT.findall(line):
        for piece in ident.split('_'):
            if piece:
                words.extend(CAMEL.findall(piece))
    return words

TARGET_DIRS = sys.argv[2:] if len(sys.argv) > 2 else ["include", "src", "tests", "tools"]
EXTENSIONS = {".h", ".hpp", ".cpp"}

violations = []

for d in TARGET_DIRS:
    scan_dir = os.path.join(KERNEL_DIR, d)
    if not os.path.isdir(scan_dir):
        continue
    for root, _, files in os.walk(scan_dir):
        for f in files:
            path = os.path.join(root, f)
            rel_path = os.path.relpath(path, KERNEL_DIR)
            ext = os.path.splitext(f)[1].lower()
            json_seed = ext == ".json" and rel_path.startswith("tests" + os.sep)
            if ext not in EXTENSIONS and not json_seed:
                continue

            with open(path, "r", encoding="utf-8", errors="ignore") as fp:
                for line_no, line in enumerate(fp, 1):
                    # Whitelist ODA acronym (Open Design Alliance)
                    scrubbed = re.sub(r'\bODA\b', '___', line)
                    subwords = identifier_subwords(scrubbed)

                    for regex, reason in compiled_patterns:
                        m = regex.search(scrubbed)
                        if m is None:
                            for word in subwords:
                                m = regex.search(word)
                                if m:
                                    break
                        if m:
                            matched_text = m.group(0)
                            violations.append({
                                "file": rel_path,
                                "line": line_no,
                                "match": matched_text,
                                "reason": reason,
                                "content": line.strip()
                            })

if violations:
    print(f"\033[0;31m[FAIL] Found {len(violations)} domain neutrality violation(s):\033[0m\n")
    for v in violations:
        print(f"  \033[0;31m{v['file']}:{v['line']}\033[0m: matched '{v['match']}' ({v['reason']})")
        print(f"    --> {v['content']}\n")
    print("\033[0;31mDomain Neutrality check failed! Pure mathematics/geometry kernel cannot contain domain concepts.\033[0m")
    sys.exit(1)
else:
    print("\033[0;32m[PASS] Domain Neutrality check passed. 100% pure geometric kernel.\033[0m")
    sys.exit(0)
EOF
