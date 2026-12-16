# Mach

![C++20](https://img.shields.io/badge/C%2B%2B-20-blue)
[![GitHub Release](https://img.shields.io/github/v/release/machframework/mach)](https://github.com/machframework/mach/releases/latest)
[![License](https://img.shields.io/github/license/machframework/mach)](https://github.com/machframework/mach/blob/main/LICENSE)
[![Windows CI](https://github.com/machframework/mach/actions/workflows/ci-windows.yml/badge.svg?branch=main)](https://github.com/machframework/mach/actions/workflows/ci-windows.yml)
[![Linux CI](https://github.com/machframework/mach/actions/workflows/ci-linux.yml/badge.svg?branch=main)](https://github.com/machframework/mach/actions/workflows/ci-linux.yml)

A modern C++ web framework.

Mach is a fast, lightweight web framework for building HTTP APIs in modern C++. It provides routing, controllers, request binding, validation, middleware, security utilities, configuration, logging, and more through a clean, type-safe API.

## Installation

Download the latest installation packages from the [GitHub Releases](https://github.com/machframework/mach/releases/latest) page.

### Windows

Download and run the latest Mach `.msi` installer.

Mach supports **Windows 10 and later (x64)** with **MSVC**.

To build Mach applications, you will need:

- CMake 3.20 or later
- MSVC C++ Build Tools with C++20 support
- Windows SDK

The Mach CLI also requires the Microsoft Visual C++ Redistributable.

### Ubuntu

Install the latest Mach `.deb` package:

```bash
sudo apt install ./mach_1.1.0_amd64.deb
```

Mach supports **Ubuntu 24.04 and later (x64)** with **GCC 13.3+ or Clang 17.0.6+**.

To build Mach applications, install the required development tools:

```bash
sudo apt update
sudo apt install build-essential cmake
```

SHA-256 checksums are provided alongside the installation packages for integrity verification.

See the [Installation Guide](https://machframework.dev/getting-started/installation/) for detailed installation instructions.

## Quick Start

Create a new Mach project:

```bash
mach new hello-mach
cd hello-mach
```

Build and run it:

```bash
mach run
```

A minimal Mach application looks like this:

```cpp
#include <mach/mach.hpp>

int main() {
    mach::AppBuilder builder;
    auto app = builder.build();

    app.mapGet("/", [] {
        return mach::ok("Hello from Mach!");
    });

    app.mapGet("/old-path", [] {
        return mach::Redirect("/");
    });

    return app.run();
}
```

## Features

- High-performance HTTP server built for modern C++
- Minimal APIs and controllers
- Flexible routing with typed route constraints
- Automatic request binding from bodies, route parameters, and query parameters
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

## Platforms

| Platform | Toolchain  | Support   |
| -------- | ---------- | --------- |
| Windows  | MSVC       | Supported |
| Ubuntu   | GCC, Clang | Supported |

Mach is continuously tested across supported platforms and toolchains through GitHub Actions.

Additional platforms and toolchains may be supported in future releases.

## Documentation

Full documentation, guides, tutorials, and the API reference are available at:

**https://machframework.dev**

## Benchmarks

Mach is designed to provide high HTTP throughput while keeping its API simple and expressive.

Mach v1.1.0 achieves:

- **300,000+ requests per second** in peak benchmark measurements.
- **250,000+ requests per second** in median throughput across all seven standard framework benchmark workloads.
- Improved throughput, average latency, and p99 latency across all seven standard workloads compared with Mach v1.0.0.

Results are workload- and environment-dependent.

See the [Benchmarks](https://machframework.dev/benchmarks/) documentation for detailed results, methodology, benchmark environment, and limitations.

## Contributing

Contributions, feedback, and ideas are welcome.

- See the [Contributing Guidelines](CONTRIBUTING.md) to get started.
- Report bugs and suggest features through [GitHub Issues](https://github.com/machframework/mach/issues).
- Ask questions and share ideas in [GitHub Discussions](https://github.com/machframework/mach/discussions).

## License

Mach is licensed under the [MIT License](LICENSE).
