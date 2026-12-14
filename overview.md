---
type: concept
title: "NSCAD LLM Wiki Overview"
description: "General map of the OKF-compliant LLM Wiki and AST code index built to develop the nscad 2D CAD kernel independently."
resource: "nscad/README.md"
tags: [overview, architecture, ci-reference, okf]
authored_by: "setup"
created: "2026-12-07"
updated: "2026-12-07"
source_commit: "8b747d5"
human_approved: false
---

# NSCAD LLM Wiki Overview

Parent: [Main Index](index.md) | Rules: [AGENTS.md](AGENTS.md) | Log: [log.md](log.md) | Open Questions: [open-questions.md](open-questions.md)

## 1. Purpose and Scope

This workspace is a **Google OKF-compliant LLM Wiki + C++ AST Code Index + Obsidian Vault** system, set up to examine and document the **NSCAD 2D CAD Geometric Kernel** (`nscad/`) repository as a separate development environment and to make safe changes on it.

- **Layer 1 (`nscad/`, `raw/`)**: Read-only source of truth. Code indexing is performed on `/tmp/nscad-index-build` without writing any file into `nscad/` (`scripts/build_index.py:38`, `scripts/build_index.py:156-170`, `AGENTS.md:27`).
- **Layer 2 (`wiki/`, root files)**: Interlinked Markdown knowledge graph that provides progressive disclosure (*gradual unfolding*) through `index.md`.
- **Layer 3 (`scripts/`)**: `clang++` AST based function call graph, a blast radius query CLI and a deterministic OKF linter.

## 2. Initial Navigation Order

1. [index.md](index.md) - Root catalog of all technical indexes, module source cards, entities and concepts with one-line summaries.
2. [wiki/index/codebase-inventory.md](wiki/index/codebase-inventory.md) - File inventory, line counts and compile status.
3. [wiki/index/call-graph.md](wiki/index/call-graph.md) and `scripts/query_index.py` - See statically **at least which functions and tests** are affected when a function changes.
4. [wiki/index/tolerance-map.md](wiki/index/tolerance-map.md), [wiki/index/math-callsites.md](wiki/index/math-callsites.md) and [wiki/index/invariants-and-contracts.md](wiki/index/invariants-and-contracts.md) - The kernel's numeric limits and mathematical contracts.

## 3. Original `v1.1.0` CI Quality Gate Reference Note

> [!note] Source Note
> The `nscad/` copy in this workspace does not contain the `.github/workflows/kernel-ci.yml` file. The reference list below is transcribed from the shared CI summary screenshot of the repository's original `v1.1.0` release and documents the compatibility matrix targeted in future development work.

- **Compiler and Target Matrix**:
  - `linux-gcc`
  - `linux-clang-libstdc++`
  - `linux-clang-libc++`
  - `macos-apple-clang`
  - `windows-msvc`
  - `wasm-emscripten (node)`
- **Verifiers, Sanitizers and Quality Gates**:
  - `asan-ubsan-float-cast` (ASan + UBSan + float-cast overflow check)
  - `msan` (MemorySanitizer)
  - `valgrind`
  - `clang-tidy`
  - `fuzz-fixed-seed` and `libfuzzer-json`
  - `domain-neutrality` (`nscad/tools/lint_domain_neutrality.sh`)
  - `coverage-gcovr`
  - `release`
