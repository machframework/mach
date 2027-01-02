cmake_minimum_required(VERSION 3.26)

project(
    Mach
    VERSION 1.1.0
    DESCRIPTION "A modern C++ web framework"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(MACH_BUILD_TESTS "Build Mach tests" ON)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# -------------------------
# Dependencies
# -------------------------
include(cmake/Dependencies.cmake)

# -------------------------
# Core library
# -------------------------
add_library(mach
    # -------------------------
    # Server
    # -------------------------
    src/server/BeastListener.cpp
    src/server/BeastSession.cpp
    src/server/Server.cpp
    src/server/distributors/RoundRobinDistributor.cpp

    # -------------------------
    # HTTP
    # -------------------------
    src/http/AuthorizationHeader.cpp
    src/http/ContentDisposition.cpp
    src/http/ContentLength.cpp
    src/http/Context.cpp
    src/http/MediaType.cpp
    src/http/Request.cpp
    src/http/Response.cpp

    # -------------------------
    # Adapters
    # -------------------------
    src/adapter/inbound/BeastRequestAdapter.cpp
    src/adapter/outbound/BeastResponseAdapter.cpp

    # -------------------------
    # Application
    # -------------------------
    src/application/Runtime.cpp

    # -------------------------
    # Routing
    # -------------------------
    src/routing/RouteConstraint.cpp
    src/routing/RouteTrie.cpp
    src/routing/Router.cpp
    src/routing/RoutingMiddleware.cpp

    # -------------------------
    # Application API
    # -------------------------
    src/app/App.cpp
    src/app/AppBuilder.cpp

    # -------------------------
    # Dispatching
    # -------------------------
    src/dispatching/Dispatcher.cpp

    # -------------------------
    # Dependency Injection
    # -------------------------
    src/di/Container.cpp
    src/di/Scope.cpp

    # -------------------------
    # Middleware
    # -------------------------
    src/middleware/MiddlewarePipeline.cpp
    src/middleware/Next.cpp

    # -------------------------
    # Controllers
    # -------------------------
    src/controllers/ControllerBase.cpp

    # -------------------------
    # Exceptions
    # -------------------------
    src/exceptions/BadRequestException.cpp
    src/exceptions/ConflictException.cpp
    src/exceptions/ExceptionMiddleware.cpp
    src/exceptions/ForbiddenException.cpp
    src/exceptions/HttpException.cpp
    src/exceptions/NotFoundException.cpp
    src/exceptions/UnauthorizedException.cpp

    # -------------------------
    # Diagnostics
    # -------------------------
    src/diagnostics/TerminateHandler.cpp

    # -------------------------
    # Logging
    # -------------------------
    src/logging/Logger.cpp

    # -------------------------
    # Validation
    # -------------------------
    src/validation/ValidationResult.cpp
    src/validation/ValidationUtils.cpp
    src/validation/Validator.cpp

    # -------------------------
    # Utilities
    # -------------------------
    src/utility/HttpDate.cpp
    src/utility/StringUtils.cpp

    # -------------------------
    # CORS
    # -------------------------
    src/cors/CorsBuilder.cpp
    src/cors/CorsMiddleware.cpp

    # -------------------------
    # CSRF
    # -------------------------
    src/csrf/CsrfBuilder.cpp
    src/csrf/CsrfMiddleware.cpp

    # -------------------------
    # Results
    # -------------------------
    src/results/Results.cpp

    # -------------------------
    # Types
    # -------------------------
    src/types/uuid.cpp
)

if(MSVC)
    target_compile_options(mach PRIVATE /bigobj)
endif()

set_target_properties(mach PROPERTIES
    DEBUG_POSTFIX "d"
)

add_library(Mach::Mach ALIAS mach)

set_target_properties(mach PROPERTIES
    EXPORT_NAME Mach
    CXX_EXTENSIONS NO
)

target_compile_features(mach
    PUBLIC
        cxx_std_20
)

target_include_directories(mach
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${MACH_BOOST_INCLUDE_DIR}
)

target_link_libraries(mach
    PUBLIC
        nlohmann_json::nlohmann_json
        fmt::fmt
    PRIVATE
        spdlog::spdlog
)

if(WIN32)
    target_link_libraries(mach
        PRIVATE
            bcrypt
            ws2_32
            mswsock
    )
endif()

# Boost.Asio requires the target Windows version to be declared.
# This definition has no effect on non-Windows platforms.
if(WIN32)
    target_compile_definitions(mach
        PUBLIC
            _WIN32_WINNT=0x0A00
    )
endif()

# -------------------------
# Installation
# -------------------------
if(MACH_CAN_INSTALL)

    set(
        MACH_CMAKE_INSTALL_DIR
        "${CMAKE_INSTALL_LIBDIR}/cmake/Mach"
    )

    set(MACH_VCPKG_TRIPLET "${VCPKG_TARGET_TRIPLET}")

    install(
        TARGETS mach
        EXPORT MachTargets

        RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
        LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"

        INCLUDES DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
    )

    install(
        DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/include/mach"
        DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
    )

    install(
        EXPORT MachTargets
        FILE MachTargets.cmake
        NAMESPACE Mach::
        DESTINATION "${MACH_CMAKE_INSTALL_DIR}"
    )

    if(WIN32)
    set(
        MACH_DEPENDENCY_INSTALL_DIR
        "dependencies/${VCPKG_TARGET_TRIPLET}"
    )
    elseif(UNIX AND NOT APPLE)
        set(
            MACH_DEPENDENCY_INSTALL_DIR
            "${CMAKE_INSTALL_LIBDIR}/mach/dependencies/${VCPKG_TARGET_TRIPLET}"
        )
    endif()

    configure_package_config_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/MachConfig.cmake.in"
        "${CMAKE_CURRENT_BINARY_DIR}/MachConfig.cmake"
        INSTALL_DESTINATION "${MACH_CMAKE_INSTALL_DIR}"
    )

    write_basic_package_version_file(
        "${CMAKE_CURRENT_BINARY_DIR}/MachConfigVersion.cmake"
        VERSION "${PROJECT_VERSION}"
        COMPATIBILITY SameMajorVersion
    )

    install(
        FILES
            "${CMAKE_CURRENT_BINARY_DIR}/MachConfig.cmake"
            "${CMAKE_CURRENT_BINARY_DIR}/MachConfigVersion.cmake"
        DESTINATION "${MACH_CMAKE_INSTALL_DIR}"
    )

endif()

option(
    MACH_BUILD_PACKAGE
    "Enable Mach standalone package generation"
    OFF
)

if(MACH_CAN_INSTALL AND MACH_BUILD_PACKAGE)

    set(
        MACH_CLI_EXECUTABLE
        ""
        CACHE FILEPATH
        "Path to the prebuilt Mach CLI executable"
    )

    include(cmake/Packaging.cmake)

endif()

# -------------------------
# Optional components
# -------------------------
option(MACH_BUILD_EXAMPLES "Build Mach examples" ON)
option(MACH_BUILD_BENCHMARKS "Build Mach benchmarks" ON)

if(MACH_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

if(MACH_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(MACH_BUILD_BENCHMARKS)
    message(STATUS "Building Mach benchmarks")
    add_subdirectory(benchmarks)
endif()
