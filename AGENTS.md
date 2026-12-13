# AI Agent Instructions

These instructions apply to AI coding agents working in the Mach repository. Follow them together with [CONTRIBUTING.md](CONTRIBUTING.md), the relevant source code, tests, and architecture documentation.

## Before Starting Work

1. Read this file and the applicable contribution guidelines.
2. Read the complete GitHub issue and its discussion. Treat its objective, scope, requirements, and acceptance criteria as the task specification.
3. Inspect the existing implementation and tests before proposing or making changes.
4. Identify the affected components, existing abstractions, relevant public APIs, and potential cross-component effects.
5. For substantial features, architectural changes, or public API changes, present a concise implementation plan and wait for maintainer direction before implementing. For smaller tasks, proceed when the requirements are sufficiently clear.
6. If requirements conflict or are ambiguous, ask for clarification rather than inventing project decisions.

## Project Context

Mach is a cross-platform C++20 web framework. Its core networking architecture uses Boost.Asio and Boost.Beast. The project uses CMake, vcpkg, nlohmann/json, fmt, spdlog, and Catch2.

The framework includes HTTP handling, routing, request binding, Minimal APIs, controllers, dependency injection, middleware, validation, CORS, CSRF, results, logging, and application lifecycle components.

Before extending a subsystem, trace its existing implementation and call paths. Prefer extending established Mach abstractions over creating parallel mechanisms.

## Engineering Requirements

- Follow the detailed conventions in CONTRIBUTING.md and the repository's .clang-format configuration.
- Preserve the C++20 requirement and supported platform/compiler compatibility.
- Preserve existing public API behavior and compatibility unless the issue explicitly authorizes a change.
- Keep public interfaces separate from internal implementation details. Code in mach::detail is internal.
- Prefer simple, maintainable solutions consistent with existing patterns. Avoid unrelated refactoring, unnecessary abstractions, and unnecessary dependencies.
- Follow existing ownership, lifetime, error-handling, and asynchronous execution patterns.
- Do not introduce blocking work into asynchronous execution paths.
- Ensure objects captured by asynchronous operations remain alive for the required duration.
- Consider thread safety, cancellation, error paths, and shutdown behavior when touching shared or asynchronous state.
- Avoid unnecessary allocations, copies, synchronization, and shared ownership, especially in request-processing paths. Do not sacrifice correctness for speculative optimization.
- Do not claim performance improvements without reproducible measurements.

## File Organization and Extension

- Before creating a new source, header, test, or benchmark file, inspect the relevant directory and its CMake registration. Prefer extending an existing, fitting file over creating another file.
- When adding tests for an extension or modification to an existing component/model, add the test cases to that component's existing test unit/file if one is already appropriate. Do not create a separate test file merely to isolate the new cases.
- Apply the same principle to benchmarks: when measuring an extension or modification to an existing component/model, add the benchmark case to the existing, relevant benchmark unit/file if one is already appropriate.
- Create a new test or benchmark file only when no existing file is a suitable home, or when the new functionality is sufficiently distinct to warrant its own unit. Keep the repository's existing directory and naming conventions.
- Whenever a new test or benchmark source file is necessary, register it in the appropriate tests/CMakeLists.txt or benchmarks/CMakeLists.txt using the project's existing helper functions and conventions. A file that is not registered will not be built or run as intended.
- Do not add a new CMake target or registration when extending an existing registered test or benchmark file; update CMake only when the build configuration actually needs to change.

## Build and Tests

- Inspect the repository's current CI workflows and CMake configuration for authoritative build and test commands.
- Mach uses Catch2 and CTest. Run the relevant tests and add regression tests for bug fixes where practical.
- Add tests for new behavior, including meaningful edge cases and failure paths.
- Keep tests deterministic and consistent with the existing test organization.
- Consider both Windows and Linux when changing shared or platform-sensitive code.
- Do not claim that a build, test suite, benchmark, or platform check passed unless you actually ran it and observed the result.
- If the environment prevents a check, state that clearly in the pull request.

## Scope and Git Workflow

- Implement only what the issue requests. Do not silently expand scope.
- Do not modify unrelated files or reformat unrelated code.
- Do not change release versions, changelogs, packaging, or public documentation unless required by the issue.
- Work on a dedicated feature branch and submit changes through a pull request.
- Do not push directly to main or release branches.
- Do not merge pull requests, publish releases, or change repository settings.
- Do not mark work complete while known acceptance criteria remain unmet.

## Pull Request Handoff

The pull request should explain:
- What changed and why.
- Which issue it addresses.
- Important design decisions or trade-offs.
- Tests and checks actually performed, including platform/toolchain.
- Known limitations, unverified behavior, and remaining concerns.

Keep the diff focused and make it straightforward for a maintainer to review.