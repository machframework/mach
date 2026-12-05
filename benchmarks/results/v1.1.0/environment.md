# Mach v1.1.0 — Benchmark Environment

## General

- Date: December 5, 2026
- Mach version: 1.1.0
- Git commit: `324ec0a38e19ee93c7beb427bcb251e669ce25e9`

## Hardware

- CPU: Intel Core i7-13620H
- Architecture: x86-64
- Physical cores: 10 (6 P-cores, 4 E-cores)
- Logical processors: 16
- Maximum CPU frequency: 4.90 GHz
- L3 cache: 24 MiB
- Usable memory: 30 GiB
- Swap: 8 GiB
- NUMA nodes: 1

## Operating System

- Distribution: Ubuntu 24.04.4 LTS (Noble Numbat)
- Kernel: 7.0.0-34-generic
- CPU frequency governor: `powersave`
- Open file descriptor limit: 65,536

## Toolchain

| Component | Version |
|---|---|
| GCC | 13.3.0 |
| CMake | 4.4.3 |
| Python | 3.12.3 |
| wrk | 4.1.0 (epoll) |
| Build generator | Ninja |
| Build configuration | Release |

## Dependencies

vcpkg revision: `9d7f79f56ae1a9b4704d6a7fb8237e347a974133`

Target triplet: `x64-linux`

| Dependency | Version |
|---|---|
| Boost.Asio | 1.91.0 |
| Boost.Beast | 1.91.0 |
| Boost.UUID | 1.91.0 |
| fmt | 12.2.0#1 |
| nlohmann/json | 3.12.0#2 |
| spdlog | 1.17.0#1 |

## Build Configuration

```bash
cmake --preset release \
  -B build/benchmark-release \
  -DCMAKE_TOOLCHAIN_FILE="$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" \
  -DMACH_BUILD_BENCHMARKS=ON \
  -DMACH_BUILD_TESTS=OFF \
  -DMACH_BUILD_EXAMPLES=OFF

cmake --build build/benchmark-release --parallel 8
```

## Benchmark Configuration

- Transport: HTTP over TCP
- Server address: `127.0.0.1:3143`
- Load generator and benchmark server run on the same machine.
- All benchmark suites execute sequentially.
- Default benchmark workloads, durations, concurrency configurations and repetition counts are retained.
- Official measurements exclude smoke-test results.

## Benchmark Suites

| Suite | Measured runs |
|---|---:|
| Binding | 4 |
| Request | 42 |
| Routing | 72 |
| Pipeline | 84 |
| Pipeline stability | 18 |
| Framework | 38 |
| **Total** | **258** |

## Comparability

The benchmark workloads and measurement parameters are retained from the existing benchmark suite to support historical performance comparisons.

Differences in dependencies, operating system versions and system conditions may influence results. The CPU frequency governor used for previous releases has not been verified.
