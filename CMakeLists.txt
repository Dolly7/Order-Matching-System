cmake_minimum_required(VERSION 3.15)
project(order_matching_engine CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")

include_directories(include)

add_executable(demo src/main.cpp)

add_executable(benchmark benchmark/benchmark.cpp)

enable_testing()
add_executable(unit_tests tests/test_matching_engine.cpp)
add_test(NAME unit_tests COMMAND unit_tests)
