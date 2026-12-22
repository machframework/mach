# Mach examples

These examples are small, buildable applications that demonstrate individual Mach features. They are registered with the root CMake project.

## Build

From the repository root:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DMACH_BUILD_EXAMPLES=ON \
  -DMACH_BUILD_TESTS=OFF \
  -DMACH_BUILD_BENCHMARKS=OFF

cmake --build build --target mach_quick_start mach_body_binding mach_query_parameters
```

If you are using the provided GitHub Codespaces environment, the project is configured automatically when the Codespace is created.

## Quick start: a typed JSON endpoint

Source: [quick_start/main.cpp](quick_start/main.cpp)

Run `./build/examples/mach_quick_start` (on Windows, run `build\\examples\\mach_quick_start.exe`). It registers `POST /users`, binds the JSON request body directly to a C++ type, and serializes a typed response.

```bash
curl -X POST http://localhost:3143/users \
  -H "Content-Type: application/json" \
  -d '{"name":"Ada","age":36}'
```

## Request body binding

Source: [body_binding/main.cpp](body_binding/main.cpp)

Run `./build/examples/mach_body_binding` (on Windows, run `build\\examples\\mach_body_binding.exe`). It demonstrates the same body-binding mechanism with a focused request/response model.

## Query parameter binding

Source: [query_parameters/main.cpp](query_parameters/main.cpp)

Run `./build/examples/mach_query_parameters` (on Windows, run `build\\examples\\mach_query_parameters.exe`) and try:

```bash
curl "http://localhost:3143/search?q=mach&page=2"
```

## More examples

- [Hello world](hello_world/main.cpp)
- [Typed routing](routing/main.cpp)
- [Controllers](controllers/main.cpp)
- [Middleware](middleware/main.cpp)
- [Dependency injection](dependency_injection/main.cpp)
- [Validation](validation/main.cpp)
- [Cookies](cookies/main.cpp)
- [CORS](cors/main.cpp)
- [CSRF](csrf/main.cpp)
- [Error handling](error_handling/main.cpp)
- [Exceptions](exceptions/main.cpp)
