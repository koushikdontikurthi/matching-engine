cmake_minimum_required(VERSION 3.10)
project(MatchingEngine)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_BUILD_TYPE Release)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g")

add_executable(matching_engine src/OrderBook.cpp src/ReplayEngine.cpp src/main.cpp)
target_include_directories(matching_engine PRIVATE src)

add_executable(test_orderbook src/OrderBook.cpp src/ReplayEngine.cpp tests/test_orderbook.cpp)
target_include_directories(test_orderbook PRIVATE src)

find_package(benchmark REQUIRED)

add_executable(bench_orderbook src/OrderBook.cpp src/ReplayEngine.cpp benchmarks/bench_orderbook.cpp)
target_include_directories(bench_orderbook PRIVATE src)
target_link_libraries(bench_orderbook benchmark::benchmark pthread)