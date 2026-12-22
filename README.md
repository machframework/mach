# Mach

![C++20](https://img.shields.io/badge/C%2B%2B-20-blue)
[![GitHub Release](https://img.shields.io/github/v/release/machframework/mach)](https://github.com/machframework/mach/releases/latest)
[![License](https://img.shields.io/github/license/machframework/mach)](https://github.com/machframework/mach/blob/main/LICENSE)
[![Windows CI](https://github.com/machframework/mach/actions/workflows/ci-windows.yml/badge.svg?branch=main)](https://github.com/machframework/mach/actions/workflows/ci-windows.yml)
[![Linux CI](https://github.com/machframework/mach/actions/workflows/ci-linux.yml/badge.svg?branch=main)](https://github.com/machframework/mach/actions/workflows/ci-linux.yml)
[![Open in GitHub Codespaces](https://github.com/codespaces/badge.svg)](https://github.com/codespaces/new?hide_repo_select=true&ref=main&repo=machframework/mach)

**A modern, high-performance C++20 web framework.**

Mach brings expressive, type-safe HTTP API development to modern C++—with minimal APIs, automatic request binding, validation, middleware, dependency injection, and a high-performance server built on Boost.Asio and Boost.Beast.

## See Mach in action

A complete endpoint can be written with typed JSON body binding and a strongly typed response:

```cpp
#include <string>

#include <mach/mach.hpp>

struct CreateUserRequest {
    std::string name;
    int age;
};
MACH_DEFINE_JSON(CreateUserRequest, name, age)

struct UserProfile {
    std::string name;
    int age;
    bool adult;
};
MACH_DEFINE_JSON(UserProfile, name, age, adult)

int main() {
    mach::AppBuilder builder;
    auto app = builder.build();
    app.mapPost("/users", [](mach::Body<CreateUserRequest> body) {
        return mach::ok(UserProfile{
            .name = body->name, .age = body->age, .adult = body->age >= 18});
    });
    return app.run();
}
```

The framework handles JSON deserialization, handler argument binding, and response serialization. No manual request parsing or JSON plumbing is needed in the endpoint.

## Performance

Mach v1.1.0 achieves:

- **300,000+ requests per second** in peak benchmark measurements.
- **250,000+ requests per second** in median throughput across all seven standard framework benchmark workloads.
- Improved throughput, average latency, and p99 latency across all seven standard workloads compared with Mach v1.0.0.

Results are workload- and environment-dependent. See the [benchmark results and methodology](https://machframework.dev/benchmarks/) for the measured workloads, environment, and limitations.

## Get started

### Try Mach in your browser

Open this repository in [GitHub Codespaces](https://github.com/codespaces/new?hide_repo_select=true&ref=main&repo=machframework/mach) to get a preconfigured C++20 environment. No local compiler or dependency installation is required. Codespaces usage is subject to each visitor's GitHub account quota and billing; see [GitHub's current included usage](https://docs.github.com/en/billing/concepts/product-billing/github-codespaces).

### Install locally

Download the latest installation packages from the [GitHub Releases](https://github.com/machframework/mach/releases/latest) page.

**Windows:** Download and run the latest Mach `.msi` installer. Mach supports Windows 10 and later (x64) with MSVC.

**Ubuntu:** Install the latest `.deb` package:

```bash
sudo apt install ./mach_1.1.0_amd64.deb
```

Mach supports Ubuntu 24.04 and later (x64) with GCC 13.3+ or Clang 17.0.6+. SHA-256 checksums are provided alongside the installation packages.

### Create and run an application

```bash
mach new hello-mach
cd hello-mach
mach run
```

See the [Installation Guide](https://machframework.dev/getting-started/installation/) for prerequisites and detailed instructions.

## Features

- High-performance HTTP server built on Boost.Asio and Boost.Beast
- Minimal APIs and controllers
- Flexible routing with typed route constraints
- Automatic request binding from JSON bodies, route parameters, and query parameters
- JSON serialization and deserialization
- First-class UUID support
- Comprehensive HTTP request and response convenience APIs
- Configurable HTTP request limits
- SI and IEC byte-size literals
- Declarative request validation
- Middleware
- CORS and CSRF protection
- Centralized error handling
- Fluent application configuration
- Built-in logging
- CMake integration
- Command-line tooling for creating, building, and running projects

## Examples

The [examples directory](examples/) contains focused, buildable applications demonstrating:

- [Hello world](examples/hello_world/main.cpp)
- [Request body binding](examples/body_binding/main.cpp)
- [Query parameter binding](examples/query_parameters/main.cpp)
- [Typed routing](examples/routing/main.cpp)
- [Controllers](examples/controllers/main.cpp)
- [Middleware](examples/middleware/main.cpp)
- [Dependency injection](examples/dependency_injection/main.cpp)
- [Validation](examples/validation/main.cpp)

See [examples/README.md](examples/README.md) for build and run instructions.

## Platforms

| Platform | Toolchain  | Support   |
| -------- | ---------- | --------- |
| Windows  | MSVC       | Supported |
| Ubuntu   | GCC, Clang | Supported |

Mach is continuously tested across supported platforms and toolchains through GitHub Actions. Additional platforms and toolchains may be supported in future releases.

## Documentation

Full documentation, guides, tutorials, and the API reference are available at **[machframework.dev](https://machframework.dev)**.

## Contributing

Contributions, feedback, and ideas are welcome.

- See the [Contributing Guidelines](CONTRIBUTING.md) to get started.
- Report bugs and suggest features through [GitHub Issues](https://github.com/machframework/mach/issues).
- Ask questions and share ideas in [GitHub Discussions](https://github.com/machframework/mach/discussions).

## License

Mach is licensed under the [MIT License](LICENSE).
