cmake_minimum_required(VERSION 3.20)
project(RTSEngine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)
include(CTest)
option(RTS_BUILD_TRACY "Build separate instrumented runners" OFF)
option(RTS_BUILD_BENCHMARKS "Build Google Benchmark targets" OFF)
set(RTS_EXPERIMENT "" CACHE STRING "One experiment folder, e.g. 001-entity-storage")

if(NOT RTS_EXPERIMENT STREQUAL "")
    if(NOT RTS_EXPERIMENT MATCHES "^[0-9][0-9][0-9]-[a-z0-9][a-z0-9-]*$"
       OR NOT EXISTS "${PROJECT_SOURCE_DIR}/experiments/${RTS_EXPERIMENT}/CMakeLists.txt")
        message(FATAL_ERROR "Unknown experiment: ${RTS_EXPERIMENT}")
    endif()
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        message(FATAL_ERROR "Use dev, debug or sanitized for experiments")
    endif()
endif()

FetchContent_Declare(cli11
    GIT_REPOSITORY https://github.com/CLIUtils/CLI11.git
    GIT_TAG v2.5.0 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(cli11)

if(RTS_BUILD_TRACY)
    set(TRACY_ENABLE ON CACHE BOOL "" FORCE)
    FetchContent_Declare(tracy
        GIT_REPOSITORY https://github.com/wolfpld/tracy.git
        GIT_TAG v0.14.1 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(tracy)
endif()

set(core_sources
    src/movement/movement.cpp
    src/helpers/helpers.cpp
    src/workloads/workload.cpp
    src/simulation/simulation.cpp
    src/config/config.cpp)

function(rts_core_library target)
    add_library(${target} STATIC ${core_sources})
    target_include_directories(${target} PUBLIC src)
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    target_link_libraries(${target} PUBLIC CLI11::CLI11)
endfunction()

rts_core_library(rts_core)
if(RTS_BUILD_TRACY)
    rts_core_library(rts_core_tracy)
    target_compile_definitions(rts_core_tracy PUBLIC RTS_ENABLE_TRACY=1)
    target_link_libraries(rts_core_tracy PUBLIC Tracy::TracyClient)
endif()

if(RTS_BUILD_BENCHMARKS)
    set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
    set(BENCHMARK_ENABLE_GTEST_TESTS OFF CACHE BOOL "" FORCE)
    set(BENCHMARK_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(googlebenchmark
        GIT_REPOSITORY https://github.com/google/benchmark.git
        GIT_TAG v1.9.5 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(googlebenchmark)
    add_library(rts_benchmark_support STATIC benchmarks/support/workload.cpp)
    target_include_directories(rts_benchmark_support PUBLIC benchmarks)
    target_link_libraries(rts_benchmark_support PUBLIC rts_core benchmark::benchmark_main)
endif()

include(cmake/RtsTargets.cmake)
rts_add_targets(rts rts_core "${PROJECT_BINARY_DIR}/engine"
    src/main.cpp tests/movement_test.cpp benchmarks/movement_bench.cpp)

if(NOT RTS_EXPERIMENT STREQUAL "")
    add_subdirectory("experiments/${RTS_EXPERIMENT}")
endif()
