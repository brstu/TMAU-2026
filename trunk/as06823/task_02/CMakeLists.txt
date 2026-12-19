
cmake_minimum_required(VERSION 3.20)

project(TMAU_Task_02 LANGUAGES CXX)

# ============================================================
# C++ configuration
# ============================================================

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

option(ENABLE_COVERAGE "Enable GCC coverage instrumentation" ON)

include(CTest)
include(FetchContent)

# ============================================================
# Google Test
# ============================================================

set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(gtest_build_tests OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

FetchContent_MakeAvailable(googletest)

# ============================================================
# Common project library
# ============================================================

add_library(task02_core INTERFACE)

target_include_directories(
    task02_core
    INTERFACE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

# ============================================================
# GCC coverage instrumentation
# ============================================================

if(ENABLE_COVERAGE)

    if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        message(FATAL_ERROR
            "Coverage is configured for GCC only. "
            "Current compiler: ${CMAKE_CXX_COMPILER_ID}"
        )
    endif()

    message(STATUS "GCC coverage instrumentation: ON")

    target_compile_options(
        task02_core
        INTERFACE
            --coverage
            -O0
            -g
            -fprofile-abs-path
    )

    target_link_options(
        task02_core
        INTERFACE
            --coverage
    )

endif()

# ============================================================
# Main application
# ============================================================

add_executable(
    task02
    src/main.cpp
)

target_link_libraries(
    task02
    PRIVATE
        task02_core
)

# ============================================================
# Google Test executable
# ============================================================

add_executable(
    task02_tests

    test/test_models.cpp
    test/test_signals.cpp
    test/test_simulation.cpp
    test/test_stability.cpp
)

target_link_libraries(
    task02_tests
    PRIVATE
        task02_core
        GTest::gtest_main
)

# ============================================================
# Test registration
# ============================================================

if(BUILD_TESTING)

    add_test(
        NAME task02_tests
        COMMAND task02_tests
    )

    set_tests_properties(
        task02_tests
        PROPERTIES
            WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    )

endif()

# ============================================================
# Configuration information
# ============================================================

message(STATUS "")
message(STATUS "==============================================")
message(STATUS "             TMAU TASK 02")
message(STATUS "==============================================")
message(STATUS "Compiler: ${CMAKE_CXX_COMPILER}")
message(STATUS "Compiler ID: ${CMAKE_CXX_COMPILER_ID}")
message(STATUS "C++ standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Coverage: ${ENABLE_COVERAGE}")
message(STATUS "Google Test: enabled")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "==============================================")
message(STATUS "")
