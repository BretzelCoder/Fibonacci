include(FetchContent)

# Link the MSVC runtime the same way as the project (dynamic CRT) to avoid mismatches.
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)

FetchContent_Declare(googletest
    URL https://github.com/google/googletest/releases/download/v1.18.0/googletest-1.18.0.tar.gz
    URL_HASH SHA256=6e3191c1455468b3fc35a417fb565c1c5071aee1b7e7f85e30cf48a98d37d8b5
    DOWNLOAD_EXTRACT_TIMESTAMP ON
    EXCLUDE_FROM_ALL
    SYSTEM)
FetchContent_MakeAvailable(googletest)

add_executable(fibonacci_tests
    algorithm_test.cpp
    cli_test.cpp
    fibonacci_cache_test.cpp
    memoized_algorithm_test.cpp
    report_test.cpp
    service_test.cpp)
target_link_libraries(fibonacci_tests PRIVATE fibonacci_core fibonacci_options GTest::gtest_main GTest::gmock)

include(GoogleTest)
gtest_discover_tests(fibonacci_tests)
