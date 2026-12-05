# Changelog

All notable changes to Mach are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

## [1.1.0] - 2026-12-10

### Added

- Add explicit request binding sources through `Body<T>`, `Param<T, Name>`, and `Query<T, Name>`.
- Support combining multiple request binding sources in minimal API handlers and controller actions.
- Add first-class UUID support through `mach::uuid`, including v4 and v7 generation, parsing, validation, comparison, hashing, and JSON serialization and deserialization.
- Add support for UUIDs in route and query parameter binding.
- Add UUID route constraints through the `{name:uuid}` syntax.
- Support custom types in string conversion and parameter binding through a static `tryParse()` method returning `std::optional<T>`.
- Add 23 convenience getters for common HTTP request headers.
- Add 27 convenience getters for common HTTP response headers.
- Add 26 convenience setters for common HTTP response headers.
- Add 7 typed response header setter overloads for HTTP dates, durations, and method lists.
- Add media type and charset inspection methods to `Request` and `Response`, including JSON and form media type detection.
- Add numeric Content-Length inspection to `Request` and `Response`.
- Add authentication scheme and Bearer token inspection to `Request`.
- Add `setAttachment()` and `setInline()` to `Response`, with UTF-8 filename support, ASCII fallback generation, and filename validation.
- Add configurable HTTP request body, header, and target size limits.
- Add fluent application configuration methods to `AppBuilder`.
- Add SI and IEC byte-size literals.
- Automatically install the termination handler when building an application, with an option to disable it.
- Add automated cross-platform regression testing through GitHub Actions.
- Add automated website deployment upon publication of a new GitHub release.

### Changed

- Strengthen HTTP media type and charset parsing, including validation of malformed and duplicate charset parameters.
- Change `AppOptions::port` and the parameter type of `AppBuilder::port()` from `std::uint16_t` to `std::uint32_t`.
- Increase the minimum supported Boost version to 1.91.0 and update the fallback version to 1.92.0.
- Enforce C++20 consistently across the framework and fetched dependencies.
- Simplify the CMake testing infrastructure and eliminate redundant test registrations while preserving existing test coverage.
- Unify benchmark runner infrastructure, with configurable build and output directories.
- Organize published benchmark results by release version and document the benchmark environment for reproducibility.
- Record improved throughput and p99 latency across all seven standard framework benchmark workloads compared with v1.0.0, with peak measured throughput exceeding 300,000 requests per second.

### Deprecated

- Deprecate `mach::installTerminateHandler()` in favor of automatic termination handler installation during application construction.

### Fixed

- Prevent silent truncation of out-of-range port values supplied through `AppBuilder::port()` or `AppOptions::port`, ensuring that invalid values within the `std::uint32_t` range are rejected during application construction.
- Remove incorrect `noexcept` specifications from HTTP lookup methods that may allocate memory. Code explicitly relying on their non-throwing exception specifications may require adjustments.
- Respect the configured MSVC runtime during builds.
- Separate package generation from installation.
- Propagate the routing benchmark executable's application exit code.

## [1.0.0] - 2026-09-24

### Added

- Initial public release of Mach, a modern C++20 web framework.
- HTTP server built on Boost.Asio and Boost.Beast.
- Routing with typed parameters, constraints, and HTTP method handling.
- Controller-based and minimal API endpoint definitions.
- Dependency injection with singleton, scoped, and transient lifetimes.
- Middleware pipeline and exception handling.
- JSON serialization, deserialization, and request body binding.
- Request and response utilities, including cookies, CORS, and CSRF protection.
- Mach CLI for project creation, code generation, building, and running applications.
- Windows and Ubuntu installation packages.
- Documentation, examples, and performance benchmarks.

[Unreleased]: https://github.com/machframework/mach/compare/v1.1.0...HEAD
[1.1.0]: https://github.com/machframework/mach/compare/v1.0.0...v1.1.0
[1.0.0]: https://github.com/machframework/mach/releases/tag/v1.0.0
