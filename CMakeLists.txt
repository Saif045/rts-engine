cmake_minimum_required(VERSION 3.20)

project(RTSEngine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(rts
    src/main.cpp
)

target_compile_options(rts PRIVATE
    -Wall -Wextra -Wpedantic
)



option(RTS_ENABLE_TRACY "Enable Tracy profiling" OFF)

if(RTS_ENABLE_TRACY)
target_compile_definitions(rts PRIVATE RTS_ENABLE_TRACY=1)
    include(FetchContent)

    set(TRACY_ENABLE ON CACHE BOOL "" FORCE)

    FetchContent_Declare(
        tracy
        GIT_REPOSITORY https://github.com/wolfpld/tracy.git
        GIT_TAG v0.14.1
        GIT_SHALLOW TRUE
    )

    FetchContent_MakeAvailable(tracy)
    target_link_libraries(rts PRIVATE Tracy::TracyClient)
endif()
