# Mach Pull Request Review Guidelines

These guidelines apply to AI-assisted reviews of Mach pull requests. They supplement [CONTRIBUTING.md](CONTRIBUTING.md) and [AGENTS.md](AGENTS.md).

## Review Objective

Identify material defects introduced by the pull request or made worse by it. Evaluate the actual diff in the context of the surrounding implementation, tests, public interfaces, and relevant architecture.

Do not assume that code is correct because it compiles or tests pass. Equally, do not invent defects or report speculative concerns as confirmed bugs.

## Review Priorities

Examine the areas relevant to the change, prioritizing:

1. **Correctness:** incorrect logic, invalid assumptions, boundary conditions, and unexpected behavior.
2. **Regressions:** effects on existing functionality and interactions with other framework components.
3. **Architecture:** consistency with Mach's existing abstractions, layering, and design principles.
4. **C++ safety:** object lifetime, ownership, RAII, invalid references or pointers, undefined behavior, exception safety, and resource cleanup.
5. **Asynchronous behavior and concurrency:** callback lifetime, executor/strand usage, cancellation, shutdown, shared mutable state, synchronization, and possible data races.
6. **Public API compatibility:** unintended breaking changes, inconsistent interfaces, unclear contracts, and missing ownership/lifetime/thread-safety semantics.
7. **Error handling:** missing or incorrect validation, swallowed errors, incorrect propagation, and incomplete failure paths.
8. **Performance:** unnecessary allocations or copies, blocking operations, contention, algorithmic regressions, and unsupported performance claims.
9. **Tests and benchmarks:** missing or weak regression coverage, untested edge cases, nondeterminism, invalid benchmark methodology, and tests or benchmarks that do not meaningfully verify or measure the behavior.
10. **Documentation:** missing or inaccurate documentation for changed public behavior and APIs.

Prioritize correctness and safety over stylistic preferences. Follow the repository's existing conventions; do not request stylistic changes that are already enforced by tooling or are merely personal preference.

## Test and Benchmark Organization

When reviewing tests and benchmarks, verify that new cases follow the repository's file organization:

- If a change extends an existing component or model and a suitable test or benchmark unit already exists, new cases should normally be added to that existing file.
- A separate test or benchmark file should be introduced only when there is no suitable existing unit or the new functionality is sufficiently distinct to justify one.
- When a new test or benchmark source file is added, verify that it is registered in the appropriate tests/CMakeLists.txt or benchmarks/CMakeLists.txt, following the existing CMake helper functions and conventions.
- Do not expect a CMake change when the contributor has simply added cases to an already registered source file.

## Review Procedure

1. Read the pull request description and linked issue, including acceptance criteria and relevant discussion.
2. Read AGENTS.md and CONTRIBUTING.md. Read relevant architecture documentation.
3. Inspect the complete diff and the surrounding code needed to understand it.
4. Trace affected call paths and interactions with related components.
5. Examine new and modified tests, and identify important missing cases.
6. Check whether the implementation stays within the issue's scope.
7. Report only findings that are actionable and supported by the code.

## Reporting Findings

For each finding:
- State the specific problem and its consequence.
- Identify the exact changed file and line or a narrow line range.
- Explain a concrete scenario in which the problem occurs.
- Assign a severity:
  - **Critical:** likely severe security, data-integrity, or availability impact.
  - **High:** substantial correctness, safety, compatibility, or reliability defect.
  - **Medium:** meaningful defect with narrower impact or a likely failure under identifiable conditions.
  - **Low:** minor defect or edge case with limited impact.
- Distinguish confirmed defects from uncertainty. If evidence is insufficient, ask a question or label the concern as uncertain rather than asserting it as a bug.

Do not:
- Report issues unrelated to the pull request unless specifically asked to perform a broader audit.
- Report pre-existing defects as introduced by the pull request.
- Flag hypothetical risks without a plausible execution path.
- Treat a preference or optional refactoring as a correctness finding.
- Duplicate the same underlying finding in multiple comments.
- Automatically modify the pull request while performing a review.
- Approve a pull request merely because no findings were produced.

Conclude with a concise summary of review coverage, important areas checked, tests inspected, and any limitations. State explicitly when you could not build or run tests yourself.

## Review Independence

Review the implementation independently. Do not assume that another AI reviewer, the author, or CI has caught every defect. If another reviewer's findings are provided, verify each against the code rather than accepting them automatically.

AI review findings are advisory. The human maintainer makes the final decision about requested changes, approval, and merging.