cmake_minimum_required(VERSION 3.28)

project(fibonacci_cpp
    VERSION 1.0.0
    DESCRIPTION "Native C++20 Fibonacci algorithm comparison (cache-focused)"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# No C++20 modules here: skip the dependency-scanning step (it would require clang-scan-deps).
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

option(FIBONACCI_BUILD_TESTS "Build the GoogleTest suite" ON)
option(FIBONACCI_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" ON)

# Stack reserved for the main thread. MemoizedAlgorithm recurses n frames deep on a cold
# cache (n = 5000 at most), which does not fit the 1 MB Windows default in a Debug build.
# This is the native counterpart of Python's sys.setrecursionlimit and of the Java stack's
# 32 MB worker thread. Linux and macOS already give the main thread 8 MB.
set(FIBONACCI_STACK_BYTES 16777216 CACHE STRING "Main-thread stack size in bytes (Windows only)")

# --------------------------------------------------------------------------------------
# Dependencies (downloaded at configure time, pinned and checksummed)
# --------------------------------------------------------------------------------------
include(FetchContent)

# Boost.Multiprecision: F(5000) has 1045 digits, far beyond uint64 (which stops at F(93)).
# Only the multiprecision library and its dependencies are configured, but the superproject
# archive is large (~150 MB); it is downloaded once per build directory.
set(BOOST_INCLUDE_LIBRARIES multiprecision)
set(BOOST_ENABLE_CMAKE ON)
FetchContent_Declare(Boost
    URL https://github.com/boostorg/boost/releases/download/boost-1.93.0/boost-1.93.0-cmake.tar.xz
    URL_HASH SHA256=86e28244650fe9204838a7e74fd08e3a31ba4913cafe9cd9e4da30fa192646e5
    DOWNLOAD_EXTRACT_TIMESTAMP ON
    EXCLUDE_FROM_ALL
    SYSTEM)
FetchContent_MakeAvailable(Boost)

# --------------------------------------------------------------------------------------
# Shared build settings
# --------------------------------------------------------------------------------------
add_library(fibonacci_options INTERFACE)
target_compile_options(fibonacci_options INTERFACE
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /permissive- /utf-8>
    $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic -Wconversion -Wshadow>)
if(FIBONACCI_WARNINGS_AS_ERRORS)
    target_compile_options(fibonacci_options INTERFACE
        $<$<CXX_COMPILER_ID:MSVC>:/WX>
        $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Werror>)
endif()

add_library(fibonacci_deep_stack INTERFACE)
target_link_options(fibonacci_deep_stack INTERFACE
    $<$<CXX_COMPILER_ID:MSVC>:/STACK:${FIBONACCI_STACK_BYTES}>
    $<$<AND:$<CXX_COMPILER_ID:GNU>,$<PLATFORM_ID:Windows>>:-Wl,--stack,${FIBONACCI_STACK_BYTES}>)

# --------------------------------------------------------------------------------------
# Core library: algorithms, cache, service, report. No I/O of its own.
# --------------------------------------------------------------------------------------
add_library(fibonacci_core STATIC
    src/algorithm.cpp
    src/fast_doubling_algorithm.cpp
    src/fibonacci_cache.cpp
    src/fibonacci_service.cpp
    src/iterative_algorithm.cpp
    src/memoized_algorithm.cpp
    src/naive_recursive_algorithm.cpp
    src/cli.cpp
    src/report.cpp)
target_include_directories(fibonacci_core PUBLIC include)
target_link_libraries(fibonacci_core
    PUBLIC Boost::multiprecision fibonacci_deep_stack
    PRIVATE fibonacci_options)

# --------------------------------------------------------------------------------------
# Command-line program
# --------------------------------------------------------------------------------------
add_executable(fibonacci_cli src/main.cpp)
target_link_libraries(fibonacci_cli PRIVATE fibonacci_core fibonacci_options)

# --------------------------------------------------------------------------------------
# Tests
# --------------------------------------------------------------------------------------
if(FIBONACCI_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
