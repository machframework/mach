# GitHub Copilot Instructions for Mach

These instructions apply to GitHub Copilot features operating in this repository, including the coding agent and pull request code review where supported.

Before implementing a task, inspect and follow:

- [AGENTS.md](../AGENTS.md) for shared AI engineering instructions.
- [CONTRIBUTING.md](../CONTRIBUTING.md) for the project's coding conventions.
- The relevant GitHub issue, discussion, and acceptance criteria.
- Relevant architecture documentation and existing implementation/tests.

For pull request reviews, also follow [REVIEW.md](../REVIEW.md).

## General Expectations

- Treat AGENTS.md and CONTRIBUTING.md as the authoritative shared engineering guidance. Do not invent or silently change project conventions.
- Inspect surrounding code before proposing or making changes.
- Keep implementation within the issue's scope. Avoid unrelated refactoring and unnecessary dependencies.
- Preserve existing public API behavior unless the task explicitly authorizes a change.
- Follow the existing C++20, Boost.Asio/Beast, CMake, vcpkg, and Catch2 patterns used by the repository.
- Pay particular attention to ownership, lifetime, asynchronous operation safety, error handling, thread safety, and cross-platform behavior.
- Add or update meaningful tests for changed behavior and regression tests for bug fixes where practical.
- Use the repository's CI workflows and build configuration to determine appropriate checks.
- Never claim a build, test, benchmark, or platform check passed unless it was actually run and observed.
- Clearly disclose checks that could not be run and any remaining uncertainty.
- Do not push directly to main or release branches, merge pull requests, or publish releases.

For substantial features, architectural changes, or public API changes, present an implementation plan and wait for maintainer direction before proceeding.

When reviewing a pull request, focus on actionable defects introduced or worsened by the change. Provide precise file/line references, explain impact and reproduction conditions, distinguish confirmed defects from uncertainty, and avoid speculative or purely stylistic findings.
