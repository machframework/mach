#!/usr/bin/env bash
set -euo pipefail

cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DMACH_BUILD_EXAMPLES=ON \
  -DMACH_BUILD_TESTS=OFF \
  -DMACH_BUILD_BENCHMARKS=OFF \
  -DFETCHCONTENT_SOURCE_DIR_BOOST=/opt/boost-src

echo
echo "Mach is configured. Build an example with:"
echo "  cmake --build build --target mach_body_binding"
