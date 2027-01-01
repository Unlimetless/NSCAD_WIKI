---
type: index
title: "Open Questions and Lint Findings (open-questions.md)"
description: "File that collects questions left unanswered in wiki queries and the deterministic lint reports."
resource: "open-questions.md"
tags: [open-questions, lint, okf]
authored_by: "setup"
created: "2026-12-07"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

# Open Questions and Lint Report

Parent: [Main Index](index.md) | Rules: [AGENTS.md](AGENTS.md) | Overview: [overview.md](overview.md)

## Manual Open Questions

*(Questions whose answer could not be found in the wiki during query sessions are added here.)*

- `[RESOLVED in e84897a]` For `nscad::kernel::detail::exact::orient_sign` (`nscad/src/internal/exact_orient.hpp:71`), `ACT-INTERNAL-007` / `LES-INTERNAL-004` added direct production-symbol tests in `nscad/tests/internal/exact_predicates.cpp`; `python3 scripts/query_index.py --tests orient_sign` now reports `1` direct / `42` transitive tests.
- `lint_wiki.py` checks whether the source citation line ranges exceed the file boundary; however, it does not verify the content of line numbers that drift as the source code changes. Will an additional check (for example a symbol/content match) be added to verify that the cited line shows the correct code?
- The `stale-pages` check uses `datetime.date.today()` (`scripts/lint_wiki.py:657-674`); therefore the lint result can change depending on the date even if no file changes. Will this check be made date-independent?

## Deterministic Lint Findings

<!-- LINT-REPORT:START -->
- Files scanned: 85 | Errors: 0 | Warnings: 0
- All OKF, link, source reference and drift checks clean (`0 ERROR`, `0 WARNING`).
<!-- LINT-REPORT:END -->
