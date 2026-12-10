cmake_minimum_required(VERSION 3.14)
project(MatchingEngine CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_library(orderbook src/OrderBook.cpp src/ReplayEngine.cpp)
target_include_directories(orderbook PUBLIC src)


add_executable(matching_engine src/main.cpp)
target_link_libraries(matching_engine PRIVATE orderbook)

include(FetchContent)
FetchContent_Declare(googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.15.2)
FetchContent_MakeAvailable(googletest)

enable_testing()
add_executable(test_orderbook tests/test_orderbook.cpp)
target_link_libraries(test_orderbook PRIVATE orderbook GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(test_orderbook)


find_package(benchmark QUIET)
if(benchmark_FOUND)
    add_executable(bench_orderbook benchmarks/bench_orderbook.cpp)
    target_link_libraries(bench_orderbook PRIVATE orderbook benchmark::benchmark)
else()
    message(STATUS "Google Benchmark not found - skipping benchmark")
endif()

add_executable(latency_bench benchmarks/latency_bench.cpp)
target_link_libraries(latency_bench PRIVATE orderbook)