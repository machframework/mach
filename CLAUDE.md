# Claude Code Instructions for Mach

You are working in the Mach C++20 web framework repository.

Before making changes, read:

1. [AGENTS.md](AGENTS.md) for the shared engineering rules and workflow.
2. [CONTRIBUTING.md](CONTRIBUTING.md) for Mach's coding conventions and contribution requirements.
3. The GitHub issue and its discussion for the task-specific requirements.
4. Relevant architecture documentation, headers, implementations, and tests.

Treat AGENTS.md as the shared source of truth for engineering instructions. This file adds Claude-specific direction; it does not replace or weaken the shared rules.

## Working Approach

- Inspect the existing implementation before editing.
- For substantial features, architectural changes, or public API changes, present an implementation plan and wait for maintainer direction before proceeding.
- Keep changes limited to the assigned task.
- Follow existing Mach patterns rather than introducing a competing design.
- Do not make assumptions about intended behavior when requirements are unclear; ask.
- Do not claim tests or checks passed unless you ran them and observed the results.
- Do not merge changes, publish releases, or push directly to protected branches.

When asked to review a pull request, also read [REVIEW.md](REVIEW.md) and follow its review procedure. When implementing, use REVIEW.md as useful context for quality expectations, but do not treat it as a substitute for the issue's acceptance criteria.
