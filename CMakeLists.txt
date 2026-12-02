cmake_minimum_required(VERSION 3.20)

project(RTSEngine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)

option(RTS_ENABLE_TRACY "Enable Tracy profiling" OFF)
option(RTS_BUILD_BENCHMARKS "Build RTS benchmarks" OFF)


# ==================== RTS Core ====================

add_library(rts_core STATIC
    src/movement/movement.cpp
    src/helpers/helpers.cpp
    src/workloads/workload.cpp
    src/simulation/simulation.cpp
    src/config/config.cpp
)

target_include_directories(rts_core PUBLIC src)

target_compile_options(rts_core PRIVATE
    -Wall -Wextra -Wpedantic
)
FetchContent_Declare(
    cli11
    GIT_REPOSITORY https://github.com/CLIUtils/CLI11.git
    GIT_TAG v2.5.0
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(cli11)

target_link_libraries(rts_core PUBLIC CLI11::CLI11)

# ==================== RTS Executable ====================

add_executable(rts src/main.cpp)

target_link_libraries(rts PRIVATE rts_core)

target_compile_options(rts PRIVATE
    -Wall -Wextra -Wpedantic
)


# ==================== Tracy ====================

if(RTS_ENABLE_TRACY)
    set(TRACY_ENABLE ON CACHE BOOL "" FORCE)

    FetchContent_Declare(
        tracy
        GIT_REPOSITORY https://github.com/wolfpld/tracy.git
        GIT_TAG v0.14.1
        GIT_SHALLOW TRUE
    )

    FetchContent_MakeAvailable(tracy)

    target_compile_definitions(rts_core PUBLIC
        RTS_ENABLE_TRACY=1
    )

    target_link_libraries(rts_core PUBLIC
        Tracy::TracyClient
    )
endif()


# ==================== Google Benchmark ====================

if(RTS_BUILD_BENCHMARKS)
    set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
    set(BENCHMARK_ENABLE_GTEST_TESTS OFF CACHE BOOL "" FORCE)
    set(BENCHMARK_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)

    FetchContent_Declare(
        googlebenchmark
        GIT_REPOSITORY https://github.com/google/benchmark.git
        GIT_TAG v1.9.5
        GIT_SHALLOW TRUE
    )

    FetchContent_MakeAvailable(googlebenchmark)

    add_executable(rts_bench
        benchmarks/movement_bench.cpp
    )

    target_link_libraries(rts_bench PRIVATE
        rts_core
        benchmark::benchmark_main
    )
endif()



include(CTest)

if(BUILD_TESTING)
    add_executable(rts_tests
        tests/movement_test.cpp
    )

    target_link_libraries(rts_tests PRIVATE rts_core)

    add_test(NAME MovementTests COMMAND rts_tests)
endif()