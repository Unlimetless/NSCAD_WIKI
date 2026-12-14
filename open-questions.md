---
type: index
title: "Open Questions and Lint Findings (open-questions.md)"
description: "File that collects questions left unanswered in wiki queries and the deterministic lint reports."
resource: "open-questions.md"
tags: [open-questions, lint, okf]
authored_by: "setup"
created: "2026-12-07"
updated: "2026-12-07"
source_commit: "8b747d5"
human_approved: false
---

# Open Questions and Lint Report

Parent: [Main Index](index.md) | Rules: [AGENTS.md](AGENTS.md) | Overview: [overview.md](overview.md)

## Manual Open Questions

*(Questions whose answer could not be found in the wiki during query sessions are added here.)*

- For `nscad::kernel::detail::exact::orient_sign` (`nscad/src/internal/exact_orient.hpp:56`), the AST scan shows `0` direct / `41` transitive tests (`python3 scripts/query_index.py --impact orient_sign`); will a separate direct unit test be added?
- `lint_wiki.py` checks whether the source citation line ranges exceed the file boundary; however, it does not verify the content of line numbers that drift as the source code changes. Will an additional check (for example a symbol/content match) be added to verify that the cited line shows the correct code?
- The `stale-pages` check uses `datetime.date.today()` (`scripts/lint_wiki.py:366-378`); therefore the lint result can change depending on the date even if no file changes. Will this check be made date-independent?

## Deterministic Lint Findings

<!-- LINT-REPORT:START -->
- Files scanned: 85 | Errors: 0 | Warnings: 0
- All OKF, link, source reference and drift checks clean (`0 ERROR`, `0 WARNING`).
<!-- LINT-REPORT:END -->
