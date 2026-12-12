cmake_minimum_required(VERSION 3.20)
project(task_03_variant6 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)
include(FetchContent)

add_library(pid_core
    src/Models.cpp
    src/PIDController.cpp
    src/Simulation.cpp
)
target_include_directories(pid_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
if(MSVC)
    target_compile_options(pid_core PRIVATE /W4 /utf-8)
else()
    target_compile_options(pid_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(task_03 src/main.cpp)
target_link_libraries(task_03 PRIVATE pid_core)

option(BUILD_TESTING "Build unit tests" ON)
if(BUILD_TESTING)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
    add_executable(unit_tests test/test_pid.cpp test/test_models.cpp test/test_simulation.cpp)
    target_link_libraries(unit_tests PRIVATE pid_core GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(unit_tests)
endif()