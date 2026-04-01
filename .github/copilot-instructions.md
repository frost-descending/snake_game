---
name: copilot-instructions
visibility: public
---

# Workspace Copilot Instructions

## Purpose

This file configures project-level guidance for GitHub Copilot Chat in this repository. It is intentionally lightweight because this project is currently a single-file C learning workspace.

## When to Use

- New tasks related to C code in `test.c`
- Environment setup and build/test commands
- Project conventions for style and tooling

## Recommended Workflow

1. Discover existing conventions
   - No existing `.github/copilot-instructions.md`, `AGENTS.md` or other agent customization files currently exist in this repository.
   - If new conventions are added later, update this file and/or add dedicated files under `.github/`.

2. Explore the codebase
   - `test.c` is the only source file.
   - No build system or CI config is present; common commands are below.

3. Generate or merge
   - Create or update `.github/copilot-instructions.md` for global behavior.
   - Use `AGENTS.md` only if a custom multi-stage agent workflow is needed.

4. Iterate
   - Ask for confirmation before broad behavior changes.
   - Propose `*.instructions.md` under `.github/instructions/` for area-specific rules when repository grows.

## Build/Test Snippets

- Compile: `gcc -std=c17 -Wall -Wextra -o test test.c`
- Run: `./test`
- (Future) Add `Makefile` or `CMakeLists.txt` once started as a real project.

## Notes

- This is a mono-file learning sandbox; there is no CI yet.
- If you add `.github/workflows/` actions, keep this file updated with relevant commands and policy details.

## Example Prompts

- "Refactor `test.c` to use functions and improve readability."
- "Add input validation to the command-line parser in `test.c`."
- "Suggest a minimal `Makefile` for building `test.c` with debug flags."

## Next Agent Customization Ideas

- `.github/AGENTS.md`: define focused agents (e.g., `c-formatter`, `c-debugger`).
- `.github/instructions/*.instructions.md`: applyTo `**/*.c`, with style conventions and prechecks.
